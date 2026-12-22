#include <std_include.hpp>

#include <numeric>

#include "../include.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"
#include "material.hpp"

#include <h1/assets/xmodel.hpp>
#include <h1/assets/xsurface.hpp>

namespace zonetool::iw7::converter::h1::xmodel
{
	namespace
	{
		namespace target = zonetool::h1;

		std::unordered_set<std::string> dumped_models;

		template <typename T>
		T* make_stub(const char* name, utils::memory::allocator& allocator)
		{
			const auto stub = allocator.allocate<T>();
			stub->name = name;
			return stub;
		}

		bool is_skinned(const XModel* asset)
		{
			for (auto i = 0; i < asset->numLods; i++)
			{
				const auto* surfs = asset->lodInfo[i].modelSurfs;
				for (auto j = 0; surfs && surfs->surfs && j < surfs->numsurfs; j++)
				{
					if (surfs->surfs[j].flags & SURF_FLAG_SKINNED)
					{
						return true;
					}
				}
			}

			return false;
		}

		unsigned short convert_flags(const int flags)
		{
			unsigned short result = 0;
			if (flags & XMODEL_FLAG_ANIMATED_VERTS) result |= target::XMODEL_FLAG_ANIMATED_VERTS;
			if (flags & XMODEL_FLAG_REACTIVE_MOTION) result |= target::XMODEL_FLAG_REACTIVEMOTION;
			return result;
		}

		target::XModelCollSurf_s convert_coll_surf(const XModelCollSurf_s& surf)
		{
			target::XModelCollSurf_s new_surf{};
			std::memcpy(&new_surf.bounds, &surf.bounds, sizeof(new_surf.bounds));
			new_surf.boneIdx = surf.boneIdx;
			new_surf.contents = surf.contents;
			new_surf.surfFlags = static_cast<int>(convert_surface_flags(surf.surfFlags));
			return new_surf;
		}

		target::XModelCollSurf_s merge_bone_coll_surfs(const XModel* asset, const XRigidVertList& list)
		{
			target::XModelCollSurf_s new_surf{};
			new_surf.boneIdx = list.boneOffsetIndex;
			auto found = false;
			float mins[3]{};
			float maxs[3]{};
			for (auto i = 0; list.collisionTree && i < asset->numCollSurfs; i++)
			{
				const auto surf = convert_coll_surf(asset->collSurfs[i]);
				if (surf.boneIdx != new_surf.boneIdx || !surf.contents)
				{
					continue;
				}

				for (auto axis = 0; axis < 3; axis++)
				{
					const auto min = surf.bounds.midPoint[axis] - surf.bounds.halfSize[axis];
					const auto max = surf.bounds.midPoint[axis] + surf.bounds.halfSize[axis];
					mins[axis] = found ? std::min(mins[axis], min) : min;
					maxs[axis] = found ? std::max(maxs[axis], max) : max;
				}

				new_surf.contents |= surf.contents;
				new_surf.surfFlags = found ? new_surf.surfFlags : surf.surfFlags;
				found = true;
			}

			for (auto axis = 0; axis < 3; axis++)
			{
				new_surf.bounds.midPoint[axis] = (mins[axis] + maxs[axis]) * 0.5f;
				new_surf.bounds.halfSize[axis] = (maxs[axis] - mins[axis]) * 0.5f;
			}

			return new_surf;
		}

		void convert_coll_surfs(const XModel* asset, const std::vector<bool>& drawn, target::XModel* new_asset, utils::memory::allocator& allocator)
		{
			if (!asset->collSurfs || !asset->numCollSurfs)
			{
				return;
			}

			std::vector<target::XModelCollSurf_s> coll_surfs;
			if (new_asset->collLod < 0)
			{
				std::transform(asset->collSurfs, asset->collSurfs + asset->numCollSurfs, std::back_inserter(coll_surfs), convert_coll_surf);
			}
			else
			{
				const auto& lod = asset->lodInfo[new_asset->collLod];
				const auto surf_count = std::min<int>(lod.numsurfs, lod.modelSurfs->numsurfs);
				const auto* surfs = lod.modelSurfs->surfs;
				const auto list_count = std::accumulate(surfs, surfs + surf_count, 0, [](const int count, const XSurface& surf)
				{
					return count + surf.rigidVertListCount;
				});

				auto list_index = 0; // h1 reads one per rigid vert list (0x1405DA130)
				for (auto i = 0; i < surf_count; i++)
				{
					for (auto j = 0; j < surfs[i].rigidVertListCount; j++, list_index++)
					{
						if (drawn[lod.surfIndex + i])
						{
							coll_surfs.push_back(list_count == asset->numCollSurfs ? convert_coll_surf(asset->collSurfs[list_index])
								: merge_bone_coll_surfs(asset, surfs[i].rigidVertLists[j]));
						}
					}
				}
			}

			new_asset->numCollSurfs = static_cast<unsigned short>(coll_surfs.size());
			new_asset->collSurfs = allocator.allocate_array<target::XModelCollSurf_s>(coll_surfs.size());
			std::ranges::copy(coll_surfs, new_asset->collSurfs);
		}

		unsigned short* make_inv_high_mip_radius(const XModel* asset, const std::vector<bool>& drawn, const std::optional<std::ptrdiff_t> reticle_index,
			utils::memory::allocator& allocator)
		{
			const auto inv_radius = half_float::float_to_half(asset->radius > 0.0f ? 1.0f / asset->radius : 1.0f);
			const auto values = allocator.allocate_array<unsigned short>(drawn.size() + 1);
			auto count = 0;
			for (auto i = 0u; i < drawn.size(); i++)
			{
				if (reticle_index && count == *reticle_index)
				{
					values[count++] = inv_radius;
				}

				if (drawn[i])
				{
					values[count++] = asset->invHighMipRadius ? asset->invHighMipRadius[i] : inv_radius;
				}
			}

			if (reticle_index && count == *reticle_index)
			{
				values[count] = inv_radius;
			}

			return values;
		}

		int get_lod_count(const XModel* asset)
		{
			auto surf_count = 0;
			for (auto i = 0; i < asset->numLods; i++)
			{
				const auto& lod = asset->lodInfo[i];
				if (lod.surfIndex != surf_count || surf_count + lod.numsurfs > std::numeric_limits<unsigned char>::max())
				{
					return i;
				}

				surf_count += lod.numsurfs;
			}

			return asset->numLods;
		}

		int get_surf_count(const XModel* asset, const int lod_count)
		{
			auto surf_count = 0;
			for (auto i = 0; i < lod_count; i++)
			{
				surf_count += asset->lodInfo[i].numsurfs;
			}

			return surf_count;
		}

		std::vector<bool> get_drawn_surfs(const XModel* asset, const int lod_count)
		{
			std::vector<bool> drawn(get_surf_count(asset, lod_count), true);
			for (auto i = 0; asset->materialHandles && i < lod_count; i++)
			{
				const auto& lod = asset->lodInfo[i];
				auto drawn_count = 0;
				for (auto j = lod.surfIndex; j < lod.surfIndex + lod.numsurfs; j++)
				{
					const auto* material = asset->materialHandles[j];
					drawn[j] = !material || material::has_h1_techset(material->name);
					drawn_count += drawn[j];
				}

				for (auto j = lod.surfIndex; j < lod.surfIndex + lod.numsurfs; j++)
				{
					if (!drawn_count)
					{
						drawn[j] = true;
					}
					else if (!drawn[j])
					{
						ZONETOOL_WARNING("XModel \"%s\": surface %d with material \"%s\" has no H1 techset and is removed", asset->name, j, asset->materialHandles[j]->name);
					}
				}
			}

			return drawn;
		}

		void dump_lod_surfs(const XModel* asset, const std::vector<bool>& drawn, const target::XSurface* reticle)
		{
			auto vertex_lighting_index = 0u;
			for (auto i = 0; i < get_lod_count(asset); i++)
			{
				const auto& lod = asset->lodInfo[i];
				const auto* surfs = lod.modelSurfs;
				std::vector<bool> lod_drawn(surfs->numsurfs, true);
				std::copy_n(drawn.begin() + lod.surfIndex, std::min<int>(lod.numsurfs, surfs->numsurfs), lod_drawn.begin());
				xsurface::dump(surfs, vertex_lighting_index, lod_drawn, i == 0 ? reticle : nullptr);
				for (auto j = 0; j < surfs->numsurfs; j++)
				{
					vertex_lighting_index += lod_drawn[j] ? surfs->surfs[j].vertCount : 0;
				}

				vertex_lighting_index += i == 0 && reticle ? reticle->vertCount : 0;
			}
		}

		target::XSurface* make_reticle_surface(const int bone, const float* center, const float half_size, utils::memory::allocator& allocator)
		{
			const float corners[4][2]{{-half_size, -half_size}, {-half_size, half_size}, {half_size, half_size}, {half_size, -half_size}};

			auto* surface = allocator.allocate<target::XSurface>();
			surface->vertCount = 4;
			surface->triCount = 2;
			surface->verts0.packedVerts0 = allocator.allocate_array<target::GfxPackedVertex>(4);
			surface->unknown0 = allocator.allocate_array<target::UnknownXSurface0>(4);
			surface->blendVertsTable = allocator.allocate_array<target::BlendVertsUnknown>(4);
			for (auto i = 0; i < 4; i++)
			{
				float normal[3]{-1.0f, 0.0f, 0.0f};
				float tangent[3]{0.0f, 1.0f, 0.0f};
				float tex_coord[2]{0.5f + 0.5f * corners[i][0] / half_size, 0.5f + 0.5f * corners[i][1] / half_size};

				auto& vertex = surface->verts0.packedVerts0[i];
				vertex.xyz[0] = center[0];
				vertex.xyz[1] = center[1] + corners[i][0];
				vertex.xyz[2] = center[2] + corners[i][1];
				vertex.binormalSign = -1.0f;
				vertex.color.packed = 0xFFFFFFFF;
				vertex.texCoord.packed = PackedVec::Vec2PackTexCoords(tex_coord);
				vertex.normal.packed = PackedVec::Vec3PackUnitVec_H1(normal);
				vertex.tangent.packed = PackedVec::Vec3PackUnitVec_H1(tangent);

				std::memcpy(surface->unknown0[i].xyz, vertex.xyz, sizeof(vertex.xyz));
				surface->unknown0[i].normal.packed = vertex.normal.packed;
			}

			surface->triIndices = allocator.allocate_array<target::Face>(2);
			surface->triIndices[0] = {0, 2, 1};
			surface->triIndices[1] = {0, 3, 2};
			surface->triIndices2 = allocator.allocate_array<target::Face>(2);
			std::memcpy(surface->triIndices2, surface->triIndices, 2 * sizeof(target::Face));

			surface->rigidVertListCount = 1;
			surface->rigidVertLists = allocator.allocate<target::XRigidVertList>();
			surface->rigidVertLists->boneOffset = static_cast<unsigned short>(bone * 64);
			surface->rigidVertLists->vertCount = 4;
			surface->rigidVertLists->triCount = 2;
			surface->partBits[bone >> 5] = static_cast<int>(0x80000000u >> (bone & 31));
			return surface;
		}

		target::XSurface* make_model_reticle_surface(const XModel* asset, const reticle_surface& reticle, const int surf_count,
			utils::memory::allocator& allocator)
		{
			for (auto i = 0; asset->baseMat && i < asset->numBones + asset->numClientBones; i++)
			{
				if (reticle.bone == SL_ConvertToString(asset->boneNames[i]))
				{
					if (surf_count >= std::numeric_limits<unsigned char>::max())
					{
						break;
					}

					return make_reticle_surface(i, asset->baseMat[i].trans, reticle.half_size, allocator);
				}
			}

			ZONETOOL_WARNING("XModel \"%s\": reticle surface on bone \"%s\" is not added", asset->name, reticle.bone.data());
			return nullptr;
		}

		target::XModel* convert(const XModel* asset, const std::vector<bool>& drawn, const target::XSurface* reticle, const char* reticle_material,
			utils::memory::allocator& allocator)
		{
			const auto bone_count = asset->numBones + asset->numClientBones;
			const auto lod_count = get_lod_count(asset);
			if (bone_count > std::numeric_limits<unsigned char>::max() || !lod_count)
			{
				ZONETOOL_WARNING("XModel \"%s\" has too many bones (%d) or surfaces (%d)", asset->name, bone_count, asset->numsurfs);
				return nullptr;
			}

			if (lod_count < asset->numLods)
			{
				ZONETOOL_WARNING("XModel \"%s\" keeps %d of %d lods, H1 allows 255 surfaces (%d)", asset->name, lod_count, asset->numLods, asset->numsurfs);
			}

			const auto new_asset = allocator.allocate<target::XModel>();
			new_asset->name = asset->name;
			new_asset->numBones = static_cast<unsigned char>(bone_count);
			new_asset->numRootBones = asset->numRootBones;
			new_asset->numsurfs = static_cast<unsigned char>(std::count(drawn.begin(), drawn.end(), true) + (reticle ? 1 : 0));
			new_asset->numReactiveMotionParts = asset->numReactiveMotionParts;
			new_asset->lodRampType = is_skinned(asset) ? target::XMODEL_LOD_RAMP_SKINNED : target::XMODEL_LOD_RAMP_RIGID;
			new_asset->scale = asset->scale;
			std::memcpy(new_asset->noScalePartBits, asset->noScalePartBits, sizeof(new_asset->noScalePartBits));

			new_asset->boneNames = reinterpret_cast<target::scr_string_t*>(asset->boneNames);
			new_asset->parentList = asset->parentList;
			new_asset->tagAngles = reinterpret_cast<target::XModelAngle*>(asset->tagAngles);
			new_asset->tagPositions = reinterpret_cast<target::XModelTagPos*>(asset->tagPositions);
			new_asset->partClassification = asset->partClassification;
			new_asset->baseMat = reinterpret_cast<target::DObjAnimMat*>(asset->baseMat);
			new_asset->reactiveMotionParts = reinterpret_cast<target::ReactiveMotionModelPart*>(asset->reactiveMotionParts);
			new_asset->reactiveMotionTweaks = reinterpret_cast<target::ReactiveMotionModelTweaks*>(asset->reactiveMotionTweaks);
			new_asset->reactiveMotionLOD = asset->numReactiveMotionParts ? 6 : 0;

			const auto lod0_count = std::count(drawn.begin(), drawn.begin() + asset->lodInfo[0].numsurfs, true);
			std::vector<target::Material*> materials;
			for (auto i = 0u; i < drawn.size(); i++)
			{
				if (drawn[i])
				{
					const auto material = asset->materialHandles ? asset->materialHandles[i] : nullptr;
					materials.push_back(make_stub<target::Material>(material ? material->name : "$default", allocator));
				}
			}

			if (reticle)
			{
				materials.insert(materials.begin() + lod0_count, make_stub<target::Material>(reticle_material, allocator));
			}

			new_asset->materialHandles = allocator.allocate_array<target::Material*>(new_asset->numsurfs);
			std::copy(materials.begin(), materials.end(), new_asset->materialHandles);

			auto surf_index = 0;
			for (auto i = 0; i < lod_count; i++)
			{
				const auto& lod = asset->lodInfo[i];
				auto& new_lod = new_asset->lodInfo[i];
				new_lod.dist = lod.dist;
				new_lod.numsurfs = static_cast<unsigned short>(std::count(drawn.begin() + lod.surfIndex, drawn.begin() + lod.surfIndex + lod.numsurfs, true));
				new_lod.surfIndex = static_cast<unsigned short>(surf_index);
				std::memcpy(new_lod.partBits, lod.partBits, sizeof(new_lod.partBits));
				if (i == 0 && reticle)
				{
					new_lod.numsurfs++;
				}

				surf_index += new_lod.numsurfs;
				new_lod.modelSurfs = make_stub<target::XModelSurfs>(lod.modelSurfs->name, allocator);
			}

			new_asset->lodInfo[lod_count - 1].dist = asset->lodInfo[asset->numLods - 1].dist; // cull distance (XModelGetLodForDist 0x140531FF0)
			new_asset->numLods = static_cast<char>(lod_count);
			new_asset->collLod = static_cast<char>(asset->collLod >= lod_count && asset->collLod < asset->numLods ? lod_count - 1 : asset->collLod);
			new_asset->flags = convert_flags(asset->flags);
			convert_coll_surfs(asset, drawn, new_asset, allocator);
			new_asset->contents = asset->contents;
			new_asset->boneInfo = reinterpret_cast<target::XBoneInfo*>(asset->boneInfo);
			new_asset->radius = asset->radius;
			std::memcpy(&new_asset->bounds, &asset->bounds, sizeof(new_asset->bounds));
			new_asset->invHighMipRadius = make_inv_high_mip_radius(asset, drawn, reticle ? std::optional(lod0_count) : std::nullopt, allocator);
			new_asset->memUsage = asset->memUsage;

			return new_asset;
		}
	}

	void dump(XModel* asset, const reticle_surface* reticle)
	{
		if (dumped_models.contains(asset->name))
		{
			return;
		}

		const auto lod_count = get_lod_count(asset);
		for (auto i = 0; i < lod_count; i++)
		{
			const auto* surfs = asset->lodInfo[i].modelSurfs;
			if (!surfs || !surfs->surfs)
			{
				ZONETOOL_WARNING("XModel \"%s\" has lod %d surfs that are not loaded", asset->name, i);
				return;
			}
		}

		dumped_models.insert(asset->name);
		const auto drawn = get_drawn_surfs(asset, lod_count);
		for (auto i = 0; asset->materialHandles && i < get_surf_count(asset, lod_count); i++)
		{
			if (asset->materialHandles[i] && drawn[i])
			{
				material::dump_used(asset->materialHandles[i]->name);
			}
		}

		utils::memory::allocator allocator;
		const auto drawn_count = static_cast<int>(std::count(drawn.begin(), drawn.end(), true));
		const auto* extra_surface = reticle ? make_model_reticle_surface(asset, *reticle, drawn_count, allocator) : nullptr;
		dump_lod_surfs(asset, drawn, extra_surface);
		if (const auto converted = convert(asset, drawn, extra_surface, extra_surface ? reticle->material.data() : nullptr, allocator))
		{
			target::xmodel::dump(converted);
			add_csv_row("xmodel", asset->name);
		}
	}

	void dump_used(const std::string& name, const reticle_surface* reticle)
	{
		if (dumped_models.contains(name))
		{
			return;
		}

		if (const auto asset = static_cast<XModel*>(db_find_asset(ASSET_TYPE_XMODEL, name)))
		{
			dump(asset, reticle);
			return;
		}

		ZONETOOL_WARNING("XModel \"%s\" is not loaded", name.data());
	}

	bool is_dumped(const std::string& name)
	{
		return dumped_models.contains(name);
	}
	void dump_reticle(const std::string& name, const scr_string_t bone_name, const std::string& material, const float half_size, const float lod_dist)
	{
		if (!dumped_models.insert(name).second)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto surfs_name = allocator.duplicate_string(name + "_lod0");
		const float origin[3]{};
		auto* surface = make_reticle_surface(0, origin, half_size, allocator);

		auto* surfs = allocator.allocate<target::XModelSurfs>();
		surfs->name = surfs_name;
		surfs->surfs = surface;
		surfs->numsurfs = 1;
		surfs->partBits[0] = surface->partBits[0];
		target::xsurface::dump(surfs);

		const auto radius = half_size * std::sqrt(2.0f);
		auto* model = allocator.allocate<target::XModel>();
		model->name = allocator.duplicate_string(name);
		model->numBones = 1;
		model->numRootBones = 1;
		model->numsurfs = 1;
		model->lodRampType = target::XMODEL_LOD_RAMP_RIGID;
		model->scale = 1.0f;
		model->boneNames = allocator.allocate<target::scr_string_t>();
		*model->boneNames = static_cast<target::scr_string_t>(bone_name);
		model->partClassification = allocator.allocate<unsigned char>();
		model->baseMat = allocator.allocate<target::DObjAnimMat>();
		model->baseMat->quat[3] = 1.0f;
		model->baseMat->transWeight = 2.0f;
		model->materialHandles = allocator.allocate_array<target::Material*>(1);
		model->materialHandles[0] = make_stub<target::Material>(material.data(), allocator);
		model->lodInfo[0].dist = lod_dist;
		model->lodInfo[0].numsurfs = 1;
		model->lodInfo[0].modelSurfs = make_stub<target::XModelSurfs>(surfs_name, allocator);
		model->lodInfo[0].partBits[0] = surface->partBits[0];
		model->numLods = 1;
		model->boneInfo = allocator.allocate<target::XBoneInfo>();
		model->boneInfo->bounds.halfSize[1] = half_size;
		model->boneInfo->bounds.halfSize[2] = half_size;
		model->boneInfo->radiusSquared = radius * radius;
		model->radius = radius;
		model->bounds = model->boneInfo->bounds;
		model->invHighMipRadius = allocator.allocate<unsigned short>();
		*model->invHighMipRadius = half_float::float_to_half(1.0f / radius);
		target::xmodel::dump(model);
		add_csv_row("xmodel", name);
	}
}
