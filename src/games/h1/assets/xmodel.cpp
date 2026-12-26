#include "std_include.hpp"
#include "xmodel.hpp"

#include <assets/cast_dump.hpp>

#include <utils/flags.hpp>

namespace zonetool::h1
{
	void xmodel::add_script_string(scr_string_t* ptr, const char* str)
	{
		for (std::uint32_t i = 0; i < this->script_strings.size(); i++)
		{
			if (this->script_strings[i].first == ptr)
			{
				return;
			}
		}
		this->script_strings.push_back(std::pair<scr_string_t*, const char*>(ptr, str));
	}

	const char* xmodel::get_script_string(scr_string_t* ptr)
	{
		for (std::uint32_t i = 0; i < this->script_strings.size(); i++)
		{
			if (this->script_strings[i].first == ptr)
			{
				return this->script_strings[i].second;
			}
		}
		return nullptr;
	}

	namespace
	{
		// rotation (quat x y z w) and translation of a bone in model space
		struct bone_pose
		{
			float quat[4];
			float trans[3];
		};

		void quat_rotate(const float* q, const float* v, float* out)
		{
			// out = q * v * q^-1
			const float x = q[0], y = q[1], z = q[2], w = q[3];
			const float tx = 2.0f * (y * v[2] - z * v[1]);
			const float ty = 2.0f * (z * v[0] - x * v[2]);
			const float tz = 2.0f * (x * v[1] - y * v[0]);
			out[0] = v[0] + w * tx + (y * tz - z * ty);
			out[1] = v[1] + w * ty + (z * tx - x * tz);
			out[2] = v[2] + w * tz + (x * ty - y * tx);
		}

		void quat_multiply(const float* a, const float* b, float* out)
		{
			const float x = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
			const float y = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
			const float z = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
			const float w = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
			out[0] = x; out[1] = y; out[2] = z; out[3] = w;
		}

		// pose * point
		void transform_point(const bone_pose& pose, const float* v, float* out)
		{
			quat_rotate(pose.quat, v, out);
			out[0] += pose.trans[0];
			out[1] += pose.trans[1];
			out[2] += pose.trans[2];
		}

		bone_pose combine(const bone_pose& parent, const bone_pose& local)
		{
			bone_pose result{};
			quat_multiply(parent.quat, local.quat, result.quat);
			transform_point(parent, local.trans, result.trans);
			return result;
		}

		bool is_identity(const bone_pose& pose)
		{
			return std::abs(pose.quat[0]) < 1e-5f && std::abs(pose.quat[1]) < 1e-5f && std::abs(pose.quat[2]) < 1e-5f;
		}

		std::uint32_t rotate_packed_unit_vec(const float* quat, const std::uint32_t packed)
		{
			float value[3]{};
			for (auto i = 0; i < 3; i++)
			{
				value[i] = static_cast<float>((packed >> (i * 10)) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
			}

			float rotated[3]{};
			quat_rotate(quat, value, rotated);

			std::uint32_t result = packed & 0xC0000000;
			for (auto i = 0; i < 3; i++)
			{
				const auto component = static_cast<std::uint32_t>(std::floor((std::clamp(rotated[i], -1.0f, 1.0f) + 1.0f) * 0.5f * 1023.0f + 0.5f));
				result |= (component & 0x3FF) << (i * 10);
			}
			return result;
		}

		void add_bone_to_part_bits(int* part_bits, const int bone)
		{
			part_bits[bone >> 5] |= static_cast<int>(0x80000000u >> (bone & 31));
		}

		// model space pose of every bone, from the root base poses and the local tag transforms
		std::vector<bone_pose> model_poses(const XModel* model)
		{
			std::vector<bone_pose> poses(model->numBones);
			for (auto i = 0; i < model->numBones; i++)
			{
				if (i < model->numRootBones || !model->parentList)
				{
					std::memcpy(poses[i].quat, model->baseMat[i].quat, sizeof(float) * 4);
					std::memcpy(poses[i].trans, model->baseMat[i].trans, sizeof(float) * 3);
					continue;
				}

				const auto child = i - model->numRootBones;
				bone_pose local{};
				local.quat[0] = static_cast<float>(model->tagAngles[child].x) / 32767.0f;
				local.quat[1] = static_cast<float>(model->tagAngles[child].y) / 32767.0f;
				local.quat[2] = static_cast<float>(model->tagAngles[child].z) / 32767.0f;
				local.quat[3] = static_cast<float>(model->tagAngles[child].base) / 32767.0f;
				local.trans[0] = model->tagPositions[child].x;
				local.trans[1] = model->tagPositions[child].y;
				local.trans[2] = model->tagPositions[child].z;
				poses[i] = combine(poses[i - model->parentList[child]], local);
			}
			return poses;
		}

		template <typename T>
		T* grow(zone_memory* mem, const T* source, const std::size_t old_count, const std::size_t new_count)
		{
			auto* result = mem->allocate<T>(new_count);
			if (source && old_count)
			{
				std::memcpy(result, source, sizeof(T) * old_count);
			}
			return result;
		}
	}

	std::unordered_map<std::string, XModelSurfs*>& xmodel::generated_surfs()
	{
		static std::unordered_map<std::string, XModelSurfs*> surfs;
		return surfs;
	}

	// xmodel\<name>.composite.json: {"base": "<xmodel>", "parts": ["<xmodel>", ...], "material_suffix": "_camo" (optional)}
	// Builds <name> from the base model with the geometry of the parts merged in. Used for guns that the
	// source game assembles from parts at runtime (AW loot weapons): a part's root bone (tag_range,
	// tag_loot, tag_scope...) is a bone of the base model, and the part goes where that bone is.
	// Parts must be rigid (no skinned verts). Bones of a part that the base lacks (tag_flash) are added.
	XModel* xmodel::parse_composite(const std::string& name, const std::string& path, zone_memory* mem)
	{
		auto file = filesystem::file(path);
		file.open("rb");
		const auto bytes = file.read_bytes(file.size());
		file.close();

		const auto data = nlohmann::json::parse(bytes);
		const auto base_name = data["base"].get<std::string>();

		auto* base = this->parse(base_name, mem);
		if (!base)
		{
			ZONETOOL_FATAL("composite xmodel \"%s\": base model \"%s\" not found", name.data(), base_name.data());
		}

		ZONETOOL_INFO("Parsing composite xmodel \"%s\" (base \"%s\", %zu parts)...", name.data(), base_name.data(), data["parts"].size());

		std::vector<XModel*> parts;
		for (const auto& part_name : data["parts"])
		{
			auto* part = this->parse(part_name.get<std::string>(), mem);
			if (!part)
			{
				ZONETOOL_FATAL("composite xmodel \"%s\": part \"%s\" not found", name.data(), part_name.get<std::string>().data());
			}
			parts.emplace_back(part);
		}

		// a part can hang off a bone that another part adds (tag_damage on the barrel part):
		// order the parts so that every root bone exists when its part is merged
		{
			std::vector<std::string> known;
			for (auto i = 0; i < base->numBones; i++)
			{
				known.emplace_back(this->get_script_string(&base->boneNames[i]));
			}

			std::vector<XModel*> ordered;
			while (!parts.empty())
			{
				const auto itr = std::ranges::find_if(parts, [&](XModel* part)
				{
					return std::ranges::find(known, std::string(this->get_script_string(&part->boneNames[0]))) != known.end();
				});

				if (itr == parts.end())
				{
					ZONETOOL_FATAL("composite xmodel \"%s\": no bone \"%s\" for part \"%s\"", name.data(),
						this->get_script_string(&parts.front()->boneNames[0]), parts.front()->name);
				}

				for (auto b = 0; b < (*itr)->numBones; b++)
				{
					known.emplace_back(this->get_script_string(&(*itr)->boneNames[b]));
				}
				ordered.emplace_back(*itr);
				parts.erase(itr);
			}
			parts = std::move(ordered);
		}

		// bones
		std::vector<std::string> bone_names;
		for (auto i = 0; i < base->numBones; i++)
		{
			bone_names.emplace_back(this->get_script_string(&base->boneNames[i]));
		}

		const auto find_bone = [&](const std::string& bone) -> int
		{
			const auto itr = std::ranges::find(bone_names, bone);
			return itr == bone_names.end() ? -1 : static_cast<int>(itr - bone_names.begin());
		};

		const auto base_poses = model_poses(base);
		std::vector<bone_pose> poses = base_poses;

		struct added_bone
		{
			int parent;
			XModelAngle angle;
			XModelTagPos pos;
			unsigned char part_class;
			XBoneInfo info;
		};
		std::vector<added_bone> added;

		std::vector<std::vector<int>> part_bone_map(parts.size());
		std::vector<bone_pose> part_offsets(parts.size());

		for (auto p = 0u; p < parts.size(); p++)
		{
			auto* part = parts[p];
			if (part->numRootBones != 1)
			{
				ZONETOOL_FATAL("composite xmodel \"%s\": part \"%s\" has %d root bones, 1 is supported", name.data(), part->name, part->numRootBones);
			}

			const std::string root = this->get_script_string(&part->boneNames[0]);
			const auto root_index = find_bone(root);
			if (root_index < 0)
			{
				ZONETOOL_FATAL("composite xmodel \"%s\": base model has no bone \"%s\" for part \"%s\"", name.data(), root.data(), part->name);
			}

			// part space -> model space: put the part root where the base bone is
			const auto part_poses = model_poses(part);
			bone_pose inverse_root{};
			inverse_root.quat[0] = -part_poses[0].quat[0];
			inverse_root.quat[1] = -part_poses[0].quat[1];
			inverse_root.quat[2] = -part_poses[0].quat[2];
			inverse_root.quat[3] = part_poses[0].quat[3];
			float negated[3]{-part_poses[0].trans[0], -part_poses[0].trans[1], -part_poses[0].trans[2]};
			quat_rotate(inverse_root.quat, negated, inverse_root.trans);
			part_offsets[p] = combine(poses[root_index], inverse_root);

			auto& map = part_bone_map[p];
			map.resize(part->numBones);
			map[0] = root_index;

			for (auto b = 1; b < part->numBones; b++)
			{
				const std::string bone = this->get_script_string(&part->boneNames[b]);
				const auto existing = find_bone(bone);
				if (existing >= 0)
				{
					map[b] = existing;
					continue;
				}

				const auto child = b - part->numRootBones;
				added_bone entry{};
				entry.parent = map[b - part->parentList[child]];
				entry.angle = part->tagAngles[child];
				entry.pos = part->tagPositions[child];
				entry.part_class = part->partClassification ? part->partClassification[b] : 0;
				entry.info = part->boneInfo ? part->boneInfo[b] : XBoneInfo{};
				added.emplace_back(entry);

				map[b] = static_cast<int>(bone_names.size());
				bone_names.emplace_back(bone);
				poses.emplace_back(combine(part_offsets[p], part_poses[b]));
			}
		}

		std::optional<lens_opening> opening;
		auto opening_bone = -1;
		if (data.contains("sight_opening"))
		{
			const auto values = data["sight_opening"].get<std::array<float, 4>>();
			opening = lens_opening{{values[0], values[1], values[2]}, values[3]};
			added_bone entry{};
			entry.angle = {0, 0, 0, std::numeric_limits<short>::max()};
			auto pose = poses.front();

			// same place as the sight's bone of that name, the game merges the two
			auto* sight = this->parse(data["sight"].get<std::string>(), mem);
			if (!sight)
			{
				ZONETOOL_FATAL("composite xmodel \"%s\": sight \"%s\" not found", name.data(), data["sight"].get<std::string>().data());
			}

			for (auto b = 1; b < sight->numBones; b++)
			{
				const auto child = b - sight->numRootBones;
				if (std::string(this->get_script_string(&sight->boneNames[b])) != "tag_scope_ads_off" || b != sight->parentList[child])
				{
					continue;
				}

				const auto root = find_bone(this->get_script_string(&sight->boneNames[0]));
				if (root >= 0)
				{
					const auto sight_poses = model_poses(sight);
					entry.parent = root;
					entry.angle = sight->tagAngles[child];
					entry.pos = sight->tagPositions[child];
					pose = combine(poses[root], sight_poses[b]);
				}
			}

			added.emplace_back(entry);
			opening_bone = static_cast<int>(bone_names.size());
			bone_names.emplace_back("tag_scope_ads_off"); // hidden while aiming (0x1400D3B40)
			poses.emplace_back(pose);
		}

		const auto bone_count = bone_names.size();
		if (bone_count > 128)
		{
			ZONETOOL_FATAL("composite xmodel \"%s\": %zu bones, the limit is 128", name.data(), bone_count);
		}

		auto* asset = mem->allocate<XModel>();
		std::memcpy(asset, base, sizeof(XModel));
		asset->name = mem->duplicate_string(name);

		const auto old_bones = base->numBones;
		const auto child_count = bone_count - base->numRootBones;
		const auto old_child_count = old_bones - base->numRootBones;
		asset->numBones = static_cast<unsigned char>(bone_count);
		asset->boneNames = mem->allocate<scr_string_t>(bone_count);
		for (auto i = 0u; i < bone_count; i++)
		{
			this->add_script_string(&asset->boneNames[i], mem->duplicate_string(bone_names[i]));
		}

		asset->parentList = grow(mem, base->parentList, old_child_count, child_count);
		asset->tagAngles = grow(mem, base->tagAngles, old_child_count, child_count);
		asset->tagPositions = grow(mem, base->tagPositions, old_child_count, child_count);
		asset->partClassification = grow(mem, base->partClassification, old_bones, bone_count);
		asset->baseMat = grow(mem, base->baseMat, old_bones, bone_count);
		asset->boneInfo = grow(mem, base->boneInfo, old_bones, bone_count);

		for (auto i = 0u; i < added.size(); i++)
		{
			const auto bone = old_bones + i;
			const auto child = bone - base->numRootBones;
			asset->parentList[child] = static_cast<unsigned char>(bone - added[i].parent);
			asset->tagAngles[child] = added[i].angle;
			asset->tagPositions[child] = added[i].pos;
			asset->partClassification[bone] = added[i].part_class;
			asset->boneInfo[bone] = added[i].info;

			auto& mat = asset->baseMat[bone];
			std::memcpy(mat.quat, poses[bone].quat, sizeof(mat.quat));
			std::memcpy(mat.trans, poses[bone].trans, sizeof(mat.trans));
			mat.transWeight = 2.0f;
		}

		// surfaces, per lod
		std::vector<Material*> materials;
		std::vector<unsigned short> inv_radius;
		xsurface surface_loader;

		for (auto lod = 0; lod < base->numLods; lod++)
		{
			auto* base_surfs = surface_loader.parse(base->lodInfo[lod].modelSurfs->name, mem);
			if (!base_surfs)
			{
				ZONETOOL_FATAL("composite xmodel \"%s\": surfaces \"%s\" not found", name.data(), base->lodInfo[lod].modelSurfs->name);
			}

			std::vector<XSurface> surfs(base_surfs->surfs, base_surfs->surfs + base_surfs->numsurfs);
			for (auto i = 0; i < base->lodInfo[lod].numsurfs; i++)
			{
				materials.emplace_back(base->materialHandles[base->lodInfo[lod].surfIndex + i]);
				inv_radius.emplace_back(base->invHighMipRadius ? base->invHighMipRadius[base->lodInfo[lod].surfIndex + i] : 0);
			}

			for (auto p = 0u; p < parts.size(); p++)
			{
				auto* part = parts[p];
				const auto part_lod = std::min(lod, static_cast<int>(part->numLods) - 1);
				auto* part_surfs = surface_loader.parse(part->lodInfo[part_lod].modelSurfs->name, mem);
				if (!part_surfs)
				{
					ZONETOOL_FATAL("composite xmodel \"%s\": surfaces \"%s\" not found", name.data(), part->lodInfo[part_lod].modelSurfs->name);
				}

				const auto& offset = part_offsets[p];
				const auto& map = part_bone_map[p];

				for (auto s = 0; s < part_surfs->numsurfs; s++)
				{
					XSurface surf = part_surfs->surfs[s];
					if (surf.blendShapesCount)
					{
						ZONETOOL_FATAL("composite xmodel \"%s\": part \"%s\" uses blend shapes", name.data(), part->name);
					}

					// subdivision is a render detail level: the merged surface goes without it
					surf.subdiv = nullptr;
					surf.subdivLevelCount = 0;

					// verts: part space -> model space
					auto* verts = mem->allocate<GfxPackedVertex>(surf.vertCount);
					if (surf.flags & 8)
					{
						// reactive motion verts: the merged model has no reactive motion parts, keep them as plain verts
						for (auto v = 0; v < surf.vertCount; v++)
						{
							const auto& motion = surf.verts0.packedMotionVerts0[v];
							std::memcpy(verts[v].xyz, motion.xyz, sizeof(motion.xyz));
							verts[v].binormalSign = motion.binormalSignAndHeight < 0.0f ? -1.0f : 1.0f;
							verts[v].color.packed = 0xFFFFFFFF;
							verts[v].texCoord = motion.texCoord;
							verts[v].normal = motion.normal;
							verts[v].tangent = motion.tangent;
						}
						surf.flags &= ~8;
					}
					else
					{
						std::memcpy(verts, surf.verts0.packedVerts0, sizeof(GfxPackedVertex) * surf.vertCount);
					}
					const auto rotate = !is_identity(offset);
					for (auto v = 0; v < surf.vertCount; v++)
					{
						float position[3]{};
						transform_point(offset, verts[v].xyz, position);
						std::memcpy(verts[v].xyz, position, sizeof(position));
						if (rotate)
						{
							verts[v].normal.packed = rotate_packed_unit_vec(offset.quat, verts[v].normal.packed);
							verts[v].tangent.packed = rotate_packed_unit_vec(offset.quat, verts[v].tangent.packed);
						}
					}
					surf.verts0.packedVerts0 = verts;

					if (surf.unknown0)
					{
						auto* positions = mem->allocate<UnknownXSurface0>(surf.vertCount);
						std::memcpy(positions, surf.unknown0, sizeof(UnknownXSurface0) * surf.vertCount);
						for (auto v = 0; v < surf.vertCount; v++)
						{
							float position[3]{};
							transform_point(offset, positions[v].xyz, position);
							std::memcpy(positions[v].xyz, position, sizeof(position));
							if (rotate)
							{
								positions[v].normal.packed = rotate_packed_unit_vec(offset.quat, positions[v].normal.packed);
							}
						}
						surf.unknown0 = positions;
					}

					// rigid lists: part bones -> model bones
					std::memset(surf.partBits, 0, sizeof(surf.partBits));
					auto* lists = mem->allocate<XRigidVertList>(surf.rigidVertListCount);
					for (auto l = 0; l < surf.rigidVertListCount; l++)
					{
						lists[l] = surf.rigidVertLists[l];
						if (lists[l].boneOffset / 64u >= map.size())
						{
							ZONETOOL_FATAL("composite xmodel \"%s\": part \"%s\" has a rigid bone out of range", name.data(), part->name);
						}
						const auto bone = map[lists[l].boneOffset / 64];
						lists[l].boneOffset = static_cast<unsigned short>(bone * 64);
						lists[l].collisionTree = nullptr;
						add_bone_to_part_bits(surf.partBits, bone);
					}
					surf.rigidVertLists = lists;

					// skinned verts: per vert with n bones the stream holds bone0, bone1, weight1, bone2, weight2...
					// (bones as offsets, index * 64); the table holds the bone indices of every vert
					std::size_t blend_size = 0;
					for (auto k = 0; k < 8; k++)
					{
						blend_size += static_cast<std::size_t>(surf.blendVertCounts[k]) * (1 + 2 * k);
					}

					if (blend_size && surf.blendVerts)
					{
						auto* blend = mem->allocate<XBlendInfo>(blend_size);
						std::memcpy(blend, surf.blendVerts, sizeof(XBlendInfo) * blend_size);

						std::size_t pos = 0;
						for (auto k = 0; k < 8; k++)
						{
							for (auto v = 0; v < surf.blendVertCounts[k]; v++)
							{
								for (auto influence = 0; influence <= k; influence++)
								{
									auto& blend_offset = blend[pos + (influence == 0 ? 0 : 2 * influence - 1)];
									if (blend_offset / 64u >= map.size())
									{
										ZONETOOL_FATAL("composite xmodel \"%s\": part \"%s\" has a blend bone out of range", name.data(), part->name);
									}
									const auto bone = map[blend_offset / 64];
									blend_offset = static_cast<XBlendInfo>(bone * 64);
									add_bone_to_part_bits(surf.partBits, bone);
								}
								pos += 1 + 2 * k;
							}
						}
						surf.blendVerts = blend;
					}

					if (surf.blendVertsTable)
					{
						auto* table = mem->allocate<BlendVertsUnknown>(surf.vertCount);
						std::memcpy(table, surf.blendVertsTable, sizeof(BlendVertsUnknown) * surf.vertCount);
						for (auto v = 0; v < surf.vertCount; v++)
						{
							const auto influences = table[v].blendVertCountIndex;
							for (auto influence = 0; influence < influences && influence < 8; influence++)
							{
								if (table[v].b[influence] < map.size())
								{
									table[v].b[influence] = static_cast<unsigned short>(map[table[v].b[influence]]);
								}
							}
						}
						surf.blendVertsTable = table;
					}

					surfs.emplace_back(surf);

					materials.emplace_back(part->materialHandles[part->lodInfo[part_lod].surfIndex + s]);
					inv_radius.emplace_back(part->invHighMipRadius ? part->invHighMipRadius[part->lodInfo[part_lod].surfIndex + s] : 0);
				}
			}

			const auto whole_count = opening ? surfs.size() : 0u;
			const auto first_material = materials.size() - surfs.size();
			for (auto i = 0u; i < whole_count; i++)
			{
				auto seen = surfs[i];
				auto kept = surfs[i];
				seen.triIndices = mem->allocate<Face>(seen.triCount);
				kept.triIndices = mem->allocate<Face>(kept.triCount);
				auto seen_count = 0;
				for (auto t = 0; t < kept.triCount; t++)
				{
					const auto* corners = reinterpret_cast<const std::uint16_t*>(&surfs[i].triIndices[t]);
					const auto* verts = surfs[i].verts0.packedVerts0;
					const auto shown = opening->shows({verts[corners[0]].xyz, verts[corners[1]].xyz, verts[corners[2]].xyz});
					std::memcpy(shown ? &seen.triIndices[t] : &kept.triIndices[t], corners, sizeof(Face));
					seen_count += shown ? 1 : 0;
				}

				if (!seen_count)
				{
					continue;
				}

				seen.triIndices2 = mem->allocate<Face>(seen.triCount);
				kept.triIndices2 = mem->allocate<Face>(kept.triCount);
				std::memcpy(seen.triIndices2, seen.triIndices, sizeof(Face) * seen.triCount);
				std::memcpy(kept.triIndices2, kept.triIndices, sizeof(Face) * kept.triCount);
				add_bone_to_part_bits(seen.partBits, opening_bone);
				surfs[i] = kept;
				surfs.emplace_back(seen);
				materials.emplace_back(materials[first_material + i]);
				inv_radius.emplace_back(inv_radius[first_material + i]);
			}

			auto* merged = mem->allocate<XModelSurfs>();
			merged->name = mem->duplicate_string(utils::string::va("%s_lod%d", name.data(), lod));
			merged->numsurfs = static_cast<unsigned short>(surfs.size());
			merged->surfs = mem->allocate<XSurface>(surfs.size());
			std::ranges::copy(surfs, merged->surfs);
			for (const auto& surf : surfs)
			{
				for (auto bits = 0; bits < 8; bits++)
				{
					merged->partBits[bits] |= surf.partBits[bits];
				}
			}
			generated_surfs()[merged->name] = merged;

			auto& info = asset->lodInfo[lod];
			info.surfIndex = static_cast<unsigned short>(materials.size() - surfs.size());
			info.numsurfs = static_cast<unsigned short>(surfs.size());
			info.modelSurfs = merged;
			std::memcpy(info.partBits, merged->partBits, sizeof(info.partBits));
		}

		if (materials.size() > 255)
		{
			ZONETOOL_FATAL("composite xmodel \"%s\": %zu surfaces, the limit is 255", name.data(), materials.size());
		}

		// "material_suffix": use <material><suffix> instead of a part's material where materials\<material><suffix>.json
		// exists (H1 draws a weapon camo only on materials named *_camo, like the HMW guns' materials)
		if (data.contains("material_suffix"))
		{
			const auto suffix = data["material_suffix"].get<std::string>();
			for (auto& material : materials)
			{
				if (!material || !material->name)
				{
					continue;
				}

				const auto renamed = std::string(material->name) + suffix;
				if (!filesystem::file("materials\\"s + renamed + ".json").exists())
				{
					continue;
				}

				auto* copy = mem->allocate<Material>();
				*copy = *material;
				copy->name = mem->duplicate_string(renamed);
				material = copy;
			}
		}

		asset->numsurfs = static_cast<unsigned char>(materials.size());
		asset->materialHandles = mem->allocate<Material*>(materials.size());
		std::ranges::copy(materials, asset->materialHandles);
		asset->invHighMipRadius = mem->allocate<unsigned short>(inv_radius.size());
		std::ranges::copy(inv_radius, asset->invHighMipRadius);

		// bounds: grow the base bounds by the parts
		float mins[3], maxs[3];
		for (auto i = 0; i < 3; i++)
		{
			mins[i] = base->bounds.midPoint[i] - base->bounds.halfSize[i];
			maxs[i] = base->bounds.midPoint[i] + base->bounds.halfSize[i];
		}
		for (auto p = 0u; p < parts.size(); p++)
		{
			for (auto corner = 0; corner < 8; corner++)
			{
				float point[3]{};
				for (auto i = 0; i < 3; i++)
				{
					const auto sign = (corner >> i) & 1 ? 1.0f : -1.0f;
					point[i] = parts[p]->bounds.midPoint[i] + sign * parts[p]->bounds.halfSize[i];
				}
				float moved[3]{};
				transform_point(part_offsets[p], point, moved);
				for (auto i = 0; i < 3; i++)
				{
					mins[i] = std::min(mins[i], moved[i]);
					maxs[i] = std::max(maxs[i], moved[i]);
				}
			}
		}
		float radius_squared = 0.0f;
		for (auto i = 0; i < 3; i++)
		{
			asset->bounds.midPoint[i] = (mins[i] + maxs[i]) * 0.5f;
			asset->bounds.halfSize[i] = (maxs[i] - mins[i]) * 0.5f;
			const auto extent = std::max(std::abs(mins[i]), std::abs(maxs[i]));
			radius_squared += extent * extent;
		}
		asset->radius = std::max(base->radius, std::sqrt(radius_squared));

		return asset;
	}

	XModel* xmodel::parse(std::string name, zone_memory* mem)
	{
		const auto composite_path = "xmodel\\"s + name + ".composite.json";
		if (filesystem::file(composite_path).exists())
		{
			return this->parse_composite(name, composite_path, mem);
		}

		const auto path = "xmodel\\"s + name + ".xmb";

		assetmanager::reader read(mem);
		if (!read.open(path))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing xmodel \"%s\"...", name.data());

		// asset
		auto* asset = read.read_single<XModel>();
		asset->name = read.read_string();

		// tags
		asset->boneNames = read.read_array<scr_string_t>();
		for (unsigned char i = 0; i < asset->numBones; i++)
		{
			this->add_script_string(&asset->boneNames[i], read.read_string());
		}

		// basic info
		asset->parentList = read.read_array<unsigned char>();
		asset->tagAngles = read.read_array<XModelAngle>();
		asset->tagPositions = read.read_array<XModelTagPos>();
		asset->partClassification = read.read_array<unsigned char>();
		asset->baseMat = read.read_array<DObjAnimMat>();
		asset->reactiveMotionParts = read.read_array<ReactiveMotionModelPart>();
		asset->reactiveMotionTweaks = read.read_single<ReactiveMotionModelTweaks>();
		asset->collSurfs = read.read_array<XModelCollSurf_s>();
		asset->boneInfo = read.read_array<XBoneInfo>();
		asset->invHighMipRadius = read.read_array<unsigned short>();

		// surfaces
		asset->materialHandles = read.read_array<Material*>();
		for (unsigned char i = 0; i < asset->numsurfs; i++)
		{
			asset->materialHandles[i] = read.read_asset<Material>();
		}

		// lods
		for (auto i = 0; i < 6; i++)
		{
			asset->lodInfo[i].modelSurfs = read.read_asset<XModelSurfs>();
		}

		// subassets
		asset->physPreset = read.read_asset<PhysPreset>();
		asset->physCollmap = read.read_asset<PhysCollmap>();

		// weights
		asset->blendShapeWeightNames = read.read_array<scr_string_t>();
		for (unsigned short i = 0; i < asset->numberOfBlendShapeWeights; i++)
		{
			this->add_script_string(&asset->blendShapeWeightNames[i], read.read_string());
		}

		// blendshape
		asset->blendShapeWeightMaps = read.read_array<BlendShapeWeightMap>();

		// mdao
		asset->mdaoVolumes = read.read_array<MdaoVolume>();
		for (auto i = 0; i < asset->mdaoVolumeCount; i++)
		{
			asset->mdaoVolumes[i].volumeData = read.read_asset<GfxImage>();
		}

		// extra models
		asset->compositeModels = read.read_array<XModel*>();
		for (char i = 0; i < asset->numCompositeModels; i++)
		{
			asset->compositeModels[i] = read.read_asset<XModel>();
		}

		// skeletonscript subasset
		asset->skeletonScript = read.read_asset<SkeletonScript>();

		// bone physics
		asset->bonePhysics = read.read_array<XPhysBoneInfo>();
		for (char i = 0; i < asset->numBonePhysics; i++)
		{
			asset->bonePhysics[i].physPreset = read.read_asset<PhysPreset>();
			asset->bonePhysics[i].physContraint = read.read_asset<PhysConstraint>();
			asset->bonePhysics[i].physCollmap = read.read_asset<PhysCollmap>();
		}

		read.close();

		return asset;
	}

	void xmodel::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<typename std::remove_reference<decltype(*this->asset_)>::type>();
			this->asset_->name = mem->duplicate_string(name);
			return;
		}

		this->asset_ = this->parse(name, mem);
		if (!this->asset_)
		{
			this->asset_ = db_find_x_asset_header_copy<XModel>(XAssetType(this->type()), this->name_.data(), mem).model;
			if (!this->asset_)
			{
				return;
			}

			auto* asset = this->asset_;

			auto* original_scriptstrings = asset->boneNames;
			asset->boneNames = mem->allocate<scr_string_t>(asset->numBones);
			for (unsigned char i = 0; i < asset->numBones; i++)
			{
				this->add_script_string(&asset->boneNames[i], SL_ConvertToString(original_scriptstrings[i]));
			}

			auto* original_weights = asset->blendShapeWeightNames;
			asset->blendShapeWeightNames = mem->allocate<scr_string_t>(asset->numberOfBlendShapeWeights);
			for (unsigned char i = 0; i < asset->numberOfBlendShapeWeights; i++)
			{
				this->add_script_string(&asset->blendShapeWeightNames[i], SL_ConvertToString(original_weights[i]));
			}
		}
	}

	void xmodel::prepare(zone_buffer* buf, zone_memory* mem)
	{
		// fixup scriptstrings
		auto* xmodel = this->asset_;

		// name bonenames
		if (xmodel->boneNames)
		{
			for (unsigned char i = 0; i < xmodel->numBones; i++)
			{
				xmodel->boneNames[i] = static_cast<scr_string_t>(buf->write_scriptstring(
					this->get_script_string(&xmodel->boneNames[i])));
			}
		}

		// name weights
		if (xmodel->blendShapeWeightNames)
		{
			for (unsigned short i = 0; i < xmodel->numberOfBlendShapeWeights; i++)
			{
				xmodel->blendShapeWeightNames[i] = static_cast<scr_string_t>(
					buf->write_scriptstring(this->get_script_string(&xmodel->blendShapeWeightNames[i])));
			}
		}
	}

	void xmodel::load_depending(zone_base* zone)
	{
		auto* data = this->asset_;

		// Materials
		for (unsigned char i = 0; i < data->numsurfs; i++)
		{
			if (data->materialHandles[i])
			{
				zone->add_asset_of_type(ASSET_TYPE_MATERIAL, data->materialHandles[i]->name);
			}
		}

		// XSurfaces
		for (auto i = 0; i < 6; i++)
		{
			if (data->lodInfo[i].modelSurfs)
			{
				zone->add_asset_of_type(ASSET_TYPE_XMODEL_SURFS, data->lodInfo[i].modelSurfs->name);
			}
		}

		// PhysCollmap
		if (data->physCollmap)
		{
			zone->add_asset_of_type(ASSET_TYPE_PHYSCOLLMAP, data->physCollmap->name);
		}

		// PhysPreset
		if (data->physPreset)
		{
			zone->add_asset_of_type(ASSET_TYPE_PHYSPRESET, data->physPreset->name);
		}

		// GfxImage
		if (data->mdaoVolumes)
		{
			for (auto i = 0; i < data->mdaoVolumeCount; i++)
			{
				zone->add_asset_of_type(ASSET_TYPE_IMAGE, data->mdaoVolumes[i].volumeData->name);
			}
		}

		// Sub XModels
		if (data->compositeModels)
		{
			for (char i = 0; i < data->numCompositeModels; i++)
			{
				zone->add_asset_of_type(ASSET_TYPE_XMODEL, data->compositeModels[i]->name);
			}
		}

		// SkeletonScript
		if (data->skeletonScript)
		{
			zone->add_asset_of_type(ASSET_TYPE_SKELETON_SCRIPT, data->skeletonScript->name);
		}

		// Bone Physics
		if (data->bonePhysics)
		{
			for (unsigned char i = 0; i < data->numBonePhysics; i++)
			{
				if (data->bonePhysics[i].physPreset)
				{
					zone->add_asset_of_type(ASSET_TYPE_PHYSPRESET, data->bonePhysics[i].physPreset->name);
				}
				if (data->bonePhysics[i].physContraint)
				{
					zone->add_asset_of_type(ASSET_TYPE_PHYSCONSTRAINT, data->bonePhysics[i].physContraint->name);
				}
				if (data->bonePhysics[i].physCollmap)
				{
					zone->add_asset_of_type(ASSET_TYPE_PHYSCOLLMAP, data->bonePhysics[i].physCollmap->name);
				}
			}
		}
	}

	std::string xmodel::name()
	{
		return this->name_;
	}

	std::int32_t xmodel::type()
	{
		return ASSET_TYPE_XMODEL;
	}

	void xmodel::read(zone_reader& reader, XModel* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		reader.read_string(asset->name);

		const auto child_bone_count = asset->numBones - asset->numRootBones;
		if (const auto bone_names = reader.read_array(asset->boneNames, 3, asset->numBones))
		{
			reader.read_script_strings(bone_names, asset->numBones);
		}

		reader.read_array(asset->parentList, 0, child_bone_count);
		reader.read_array(asset->tagAngles, 1, child_bone_count);
		reader.read_array(asset->tagPositions, 3, child_bone_count);
		reader.read_array(asset->partClassification, 0, asset->numBones);
		reader.read_array(asset->baseMat, 3, asset->numBones);
		reader.read_array(asset->reactiveMotionParts, 15, asset->numReactiveMotionParts);
		reader.read_single(asset->reactiveMotionTweaks, 15);

		if (const auto materials = reader.read_array(asset->materialHandles, 7, asset->numsurfs))
		{
			for (auto i = 0; i < asset->numsurfs; i++)
			{
				reader.read_asset(ASSET_TYPE_MATERIAL, materials[i]);
			}
		}

		for (auto& lod : asset->lodInfo)
		{
			reader.read_asset(ASSET_TYPE_XMODEL_SURFS, lod.modelSurfs);
		}

		reader.read_array(asset->collSurfs, 3, asset->numCollSurfs);
		reader.read_array(asset->boneInfo, 3, asset->numBones);
		reader.read_array(asset->invHighMipRadius, 1, asset->numsurfs);

		if (const auto weight_names = reader.read_array(asset->blendShapeWeightNames, 3, asset->numberOfBlendShapeWeights))
		{
			reader.read_script_strings(weight_names, asset->numberOfBlendShapeWeights);
		}

		reader.read_array(asset->blendShapeWeightMaps, 3, asset->numberOfBlendShapeWeightMaps);
		reader.read_asset(ASSET_TYPE_PHYSPRESET, asset->physPreset);
		reader.read_asset(ASSET_TYPE_PHYSCOLLMAP, asset->physCollmap);

		if (const auto volumes = reader.read_array(asset->mdaoVolumes, 3, asset->mdaoVolumeCount))
		{
			for (auto i = 0; i < asset->mdaoVolumeCount; i++)
			{
				reader.read_asset(ASSET_TYPE_IMAGE, volumes[i].volumeData);
			}
		}

		if (const auto models = reader.read_array(asset->compositeModels, 7, asset->numCompositeModels))
		{
			for (auto i = 0; i < asset->numCompositeModels; i++)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, models[i]);
			}
		}

		reader.read_asset(ASSET_TYPE_SKELETON_SCRIPT, asset->skeletonScript);

		if (const auto bone_physics = reader.read_array(asset->bonePhysics, 3, asset->numBonePhysics))
		{
			for (auto i = 0; i < asset->numBonePhysics; i++)
			{
				reader.read_asset(ASSET_TYPE_PHYSPRESET, bone_physics[i].physPreset);
				reader.read_asset(ASSET_TYPE_PHYSCONSTRAINT, bone_physics[i].physContraint);
				reader.read_asset(ASSET_TYPE_PHYSCOLLMAP, bone_physics[i].physCollmap);
			}
		}

		reader.pop_stream();
	}


	void xmodel::write(zone_base* zone, zone_buffer* buf)
	{
		auto data = this->asset_;
		auto dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);

		dest->name = buf->write_str(this->name());

		if (data->boneNames)
		{
			buf->align(3);
			buf->write(data->boneNames, data->numBones);
			buf->clear_pointer(&dest->boneNames);
		}

		if (data->parentList)
		{
			buf->align(0);
			buf->write(data->parentList, (data->numBones - data->numRootBones));
			buf->clear_pointer(&dest->parentList);
		}

		if (data->tagAngles)
		{
			buf->align(1);
			buf->write(data->tagAngles, (data->numBones - data->numRootBones));
			buf->clear_pointer(&dest->tagAngles);
		}

		if (data->tagPositions)
		{
			buf->align(3);
			buf->write(data->tagPositions, (data->numBones - data->numRootBones));
			buf->clear_pointer(&dest->tagPositions);
		}

		if (data->partClassification)
		{
			buf->align(0);
			buf->write(data->partClassification, data->numBones);
			buf->clear_pointer(&dest->partClassification);
		}

		if (data->baseMat)
		{
			buf->align(3);
			buf->write(data->baseMat, data->numBones);
			buf->clear_pointer(&dest->baseMat);
		}

		if (data->reactiveMotionParts)
		{
			buf->align(15);
			buf->write(data->reactiveMotionParts, data->numReactiveMotionParts);
			buf->clear_pointer(&dest->reactiveMotionParts);
		}

		if (data->reactiveMotionTweaks)
		{
			buf->align(15);
			buf->write(data->reactiveMotionTweaks);
			buf->clear_pointer(&dest->reactiveMotionTweaks);
		}

		buf->inc_stream(5, 4 * data->numsurfs);
		if (data->materialHandles)
		{
			buf->align(7);
			auto* dest_materials = buf->write(data->materialHandles, data->numsurfs);
			for (unsigned char i = 0; i < data->numsurfs; i++)
			{
				dest_materials[i] = reinterpret_cast<Material*>(zone->get_asset_pointer(
					ASSET_TYPE_MATERIAL, data->materialHandles[i]->name));
			}
		}

		for (auto i = 0; i < 6; i++)
		{
			if (!data->lodInfo[i].modelSurfs) continue;
			dest->lodInfo[i].modelSurfs = reinterpret_cast<XModelSurfs*>(zone->get_asset_pointer(
				ASSET_TYPE_XMODEL_SURFS, data->lodInfo[i].modelSurfs->name));
		}

		if (data->collSurfs)
		{
			buf->align(3);
			buf->write(data->collSurfs, data->numCollSurfs);
			buf->clear_pointer(&dest->collSurfs);
		}

		if (data->boneInfo)
		{
			buf->align(3);
			buf->write(data->boneInfo, data->numBones);
			buf->clear_pointer(&dest->boneInfo);
		}

		if (data->invHighMipRadius)
		{
			buf->align(1);
			buf->write(data->invHighMipRadius, data->numsurfs);
			buf->clear_pointer(&dest->invHighMipRadius);
		}

		if (data->blendShapeWeightNames)
		{
			buf->align(3);
			buf->write(data->blendShapeWeightNames, data->numberOfBlendShapeWeights);
			buf->clear_pointer(&dest->blendShapeWeightNames);
		}

		if (data->blendShapeWeightMaps)
		{
			buf->align(3);
			buf->write(data->blendShapeWeightMaps, data->numberOfBlendShapeWeightMaps);
			buf->clear_pointer(&dest->blendShapeWeightMaps);
		}

		if (data->physPreset)
		{
			dest->physPreset = reinterpret_cast<PhysPreset*>(zone->get_asset_pointer(
				ASSET_TYPE_PHYSPRESET, data->physPreset->name));
		}

		if (data->physCollmap)
		{
			dest->physCollmap = reinterpret_cast<PhysCollmap*>(zone->get_asset_pointer(
				ASSET_TYPE_PHYSCOLLMAP, data->physCollmap->name));
		}

		if (data->mdaoVolumes)
		{
			buf->align(3);
			auto* dest_mdaoVolumes = buf->write(data->mdaoVolumes, data->mdaoVolumeCount);
			for (unsigned short i = 0; i < data->mdaoVolumeCount; i++)
			{
				dest_mdaoVolumes[i].volumeData = reinterpret_cast<GfxImage*>(zone->get_asset_pointer(
					ASSET_TYPE_IMAGE, data->mdaoVolumes[i].volumeData->name));
			}
			buf->clear_pointer(&dest->mdaoVolumes);
		}

		if (data->compositeModels)
		{
			buf->align(7);
			auto* dest_compositeModels = buf->write(data->compositeModels, data->numCompositeModels);
			for (char i = 0; i < data->numCompositeModels; i++)
			{
				dest_compositeModels[i] = reinterpret_cast<XModel*>(zone->get_asset_pointer(
					ASSET_TYPE_XMODEL, data->compositeModels[i]->name));
			}
			buf->clear_pointer(&dest->compositeModels);
		}

		if (data->skeletonScript)
		{
			dest->skeletonScript = reinterpret_cast<SkeletonScript*>(zone->get_asset_pointer(
				ASSET_TYPE_SKELETON_SCRIPT, data->skeletonScript->name));
		}

		if (data->bonePhysics)
		{
			buf->align(3);
			auto* dest_bonePhysics = buf->write(data->bonePhysics, data->numBonePhysics);
			for (unsigned char i = 0; i < data->numBonePhysics; i++)
			{
				if (data->bonePhysics[i].physPreset)
				{
					dest_bonePhysics[i].physPreset = reinterpret_cast<PhysPreset*>(zone->get_asset_pointer(
						ASSET_TYPE_PHYSPRESET, data->bonePhysics[i].physPreset->name));
				}
				if (data->bonePhysics[i].physContraint)
				{
					dest_bonePhysics[i].physContraint = reinterpret_cast<PhysConstraint*>(zone->get_asset_pointer(
						ASSET_TYPE_PHYSCONSTRAINT, data->bonePhysics[i].physContraint->name));
				}
				if (data->bonePhysics[i].physCollmap)
				{
					dest_bonePhysics[i].physCollmap = reinterpret_cast<PhysCollmap*>(zone->get_asset_pointer(
						ASSET_TYPE_PHYSCOLLMAP, data->bonePhysics[i].physCollmap->name));
				}
			}
			buf->clear_pointer(&dest->bonePhysics);
		}

		buf->pop_stream();
	}

	void xmodel::dump(XModel* asset)
	{
		if (utils::flags::has_flag("castdump"))
		{
			cast_dump::dump_xmodel(asset);
		}

		const auto path = "xmodel\\"s + asset->name + ".xmb";

		assetmanager::dumper dump;
		if (!dump.open(path))
		{
			return;
		}

		// asset
		dump.dump_single(asset);
		dump.dump_string(asset->name);

		// tags
		dump.dump_array(asset->boneNames, asset->numBones);
		for (unsigned char i = 0; i < asset->numBones; i++)
		{
			dump.dump_string(SL_ConvertToString(asset->boneNames[i]));
		}

		// basic info
		dump.dump_array(asset->parentList, asset->numBones - asset->numRootBones);
		dump.dump_array(asset->tagAngles, asset->numBones - asset->numRootBones);
		dump.dump_array(asset->tagPositions, asset->numBones - asset->numRootBones);
		dump.dump_array(asset->partClassification, asset->numBones);
		dump.dump_array(asset->baseMat, asset->numBones);
		dump.dump_array(asset->reactiveMotionParts, asset->numReactiveMotionParts);
		dump.dump_single(asset->reactiveMotionTweaks);
		dump.dump_array(asset->collSurfs, asset->numCollSurfs);
		dump.dump_array(asset->boneInfo, asset->numBones);
		dump.dump_array(asset->invHighMipRadius, asset->numsurfs);

		// surfaces
		dump.dump_array(asset->materialHandles, asset->numsurfs);
		for (unsigned char i = 0; i < asset->numsurfs; i++)
		{
			dump.dump_asset(asset->materialHandles[i]);
		}

		// lods
		for (auto i = 0; i < 6; i++)
		{
			dump.dump_asset(asset->lodInfo[i].modelSurfs);
		}

		// physics subassets
		dump.dump_asset(asset->physPreset);
		dump.dump_asset(asset->physCollmap);

		// weights
		dump.dump_array(asset->blendShapeWeightNames, asset->numberOfBlendShapeWeights);
		for (unsigned short i = 0; i < asset->numberOfBlendShapeWeights; i++)
		{
			dump.dump_string(SL_ConvertToString(asset->blendShapeWeightNames[i]));
		}

		// blendshapeweights
		dump.dump_array(asset->blendShapeWeightMaps, asset->numberOfBlendShapeWeightMaps);

		// mdao
		dump.dump_array(asset->mdaoVolumes, asset->mdaoVolumeCount);
		for (auto i = 0; i < asset->mdaoVolumeCount; i++)
		{
			dump.dump_asset(asset->mdaoVolumes[i].volumeData);
		}

		// extra models
		dump.dump_array(asset->compositeModels, asset->numCompositeModels);
		for (char i = 0; i < asset->numCompositeModels; i++)
		{
			dump.dump_asset(asset->compositeModels[i]);
		}

		// skeletonscript subasset
		dump.dump_asset(asset->skeletonScript);

		// bone physics
		dump.dump_array(asset->bonePhysics, asset->numBonePhysics);
		for (char i = 0; i < asset->numBonePhysics; i++)
		{
			dump.dump_asset(asset->bonePhysics[i].physPreset);
			dump.dump_asset(asset->bonePhysics[i].physContraint);
			dump.dump_asset(asset->bonePhysics[i].physCollmap);
		}

		dump.close();
	}
}
