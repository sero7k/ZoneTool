#include <std_include.hpp>
#include "siege_props.hpp"
#include "xmodel.hpp"

#include <h1/assets/xanim.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/map_entities.hpp>
#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_mesh.hpp>

namespace zonetool::t7::converter::h1::siege_props
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		using vec3 = std::array<float, 3>;
		using vec4 = std::array<float, 4>;

		constexpr auto frames_per_second = 30.0f;
		constexpr std::size_t max_anims = 208; // H1 has 255 for the map and the game (1.15 0x90D50)
		constexpr std::size_t max_props = 360; // H1 sends 1024 entities (1.15 0x55C9D0), a full lobby on Evac needs 540
		constexpr std::size_t skeleton_size = 262128; // of all objects in a frame (1.15 0x343200)
		constexpr std::size_t match_size = 128000; // 18 players on Evac beside its scene models
		constexpr std::size_t bone_size = 32;

		std::vector<std::unique_ptr<sway>> props;
		std::vector<placed_sway> placed;
		std::unordered_set<const GfxStaticModelDrawInst*> animated;
		bool is_read;

		bool is_loaded(const SAnim* anim)
		{
			if (!anim || !anim->name || !anim->uncompressed || !anim->uncompressed->stream.data)
			{
				return false;
			}

			const auto& frames = *anim->uncompressed;
			const auto fits = [&](const std::uint32_t offset, const std::uint64_t size) { return offset + size <= frames.dataSize; };
			const auto stream_size = static_cast<std::uint64_t>(frames.frameCount) * frames.boneCount * sizeof(std::uint16_t) * 4;
			return frames.dataSize <= frames.stream.dataSize && frames.boneCount && frames.boneCount < 254 && frames.frameCount > 1
				&& frames.rotationFormat == DXGI_FORMAT_R16G16B16A16_FLOAT && frames.translationFormat == DXGI_FORMAT_R16G16B16A16_FLOAT
				&& frames.rotationRowSize == frames.boneCount * sizeof(std::uint16_t) * 4 && frames.translationRowSize == frames.rotationRowSize
				&& fits(frames.pivotOffset, frames.boneCount * sizeof(vec4)) && fits(frames.rotationOffset, stream_size) && fits(frames.translationOffset, stream_size);
		}

		vec3 get_pivot(const SAnimUnknown8& frames, const std::uint32_t bone)
		{
			vec3 pivot{};
			std::memcpy(pivot.data(), frames.stream.data + frames.pivotOffset + bone * sizeof(vec4), sizeof(pivot));
			return pivot;
		}

		vec4 get_key(const SAnimUnknown8& frames, const std::uint32_t offset, const std::uint32_t bone, const std::uint32_t frame)
		{
			std::array<std::uint16_t, 4> key{};
			std::memcpy(key.data(), frames.stream.data + offset + (static_cast<std::size_t>(frame) * frames.boneCount + bone) * sizeof(key), sizeof(key));
			vec4 result{};
			std::ranges::transform(key, result.begin(), [](const std::uint16_t value) { return half_float::half_to_float(value); });
			return result;
		}

		vec4 get_key_at(const SAnimUnknown8& frames, const std::uint32_t offset, const std::uint32_t bone, const float time)
		{
			const auto frame = static_cast<std::uint32_t>(time);
			const auto a = get_key(frames, offset, bone, frame % frames.frameCount);
			const auto b = get_key(frames, offset, bone, (frame + 1) % frames.frameCount);
			const auto is_opposite = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0.0f && offset == frames.rotationOffset;
			vec4 result{};
			for (auto i = 0; i < 4; i++)
			{
				result[i] = std::lerp(a[i], is_opposite ? -b[i] : b[i], time - static_cast<float>(frame));
			}

			return result;
		}

		std::string get_scale_suffix(const float scale)
		{
			return scale == 1.0f ? "" : std::format("_s{}", std::lround(scale * 1000.0f));
		}

		std::string dump_anim(const SAnim* anim, const sway& prop, const std::string& name)
		{
			const auto& frames = *anim->uncompressed;
			const auto bone_count = frames.boneCount;
			constexpr auto max_count = static_cast<std::uint32_t>(std::numeric_limits<unsigned short>::max());
			const auto key_limit = std::min(256u, (max_count / bone_count - 1) / 2);
			const auto last_key = std::min(frames.frameCount, key_limit - 1); // the last key is the first one again

			std::vector<char> bytes;
			std::vector<short> counts;
			std::vector<int> ranges;
			std::vector<short> keys;
			const auto add_indices = [&]
			{
				counts.emplace_back(static_cast<short>(last_key));
				for (auto key = 0u; key <= last_key; key++)
				{
					bytes.emplace_back(static_cast<char>(key));
				}
			};

			const auto get_time = [&](const std::uint32_t key)
			{
				return static_cast<float>(key % last_key) * static_cast<float>(frames.frameCount) / static_cast<float>(last_key);
			};

			for (auto bone = 0u; bone < bone_count; bone++)
			{
				add_indices();
				vec4 previous{0.0f, 0.0f, 0.0f, 1.0f};
				for (auto key = 0u; key <= last_key; key++)
				{
					auto rotation = get_key_at(frames, frames.rotationOffset, bone, get_time(key));
					const auto length = std::sqrt(std::inner_product(rotation.begin(), rotation.end(), rotation.begin(), 0.0f));
					const auto sign = std::inner_product(rotation.begin(), rotation.end(), previous.begin(), 0.0f) < 0.0f ? -1.0f : 1.0f;
					for (auto& value : rotation)
					{
						value *= sign / length;
						keys.emplace_back(zonetool::QuatInt16::ToInt16(value));
					}

					previous = rotation;
				}
			}

			for (auto bone = 0u; bone < bone_count; bone++)
			{
				bytes.emplace_back(static_cast<char>(bone));
				add_indices();
				std::vector<vec3> positions;
				vec3 mins{FLT_MAX, FLT_MAX, FLT_MAX}, maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
				for (auto key = 0u; key <= last_key; key++)
				{
					const auto translation = get_key_at(frames, frames.translationOffset, bone, get_time(key));
					auto& position = positions.emplace_back();
					for (auto axis = 0; axis < 3; axis++)
					{
						position[axis] = translation[axis] * prop.scale; // H1 adds the rest position
						mins[axis] = std::min(mins[axis], position[axis]);
						maxs[axis] = std::max(maxs[axis], position[axis]);
					}
				}

				vec3 steps{};
				for (auto axis = 0; axis < 3; axis++)
				{
					ranges.emplace_back(std::bit_cast<int>(mins[axis]));
					steps[axis] = (maxs[axis] - mins[axis]) / static_cast<float>(max_count);
				}

				std::ranges::transform(steps, std::back_inserter(ranges), [](const float step) { return std::bit_cast<int>(step); });
				for (const auto& position : positions)
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto value = steps[axis] > 0.0f ? std::clamp((position[axis] - mins[axis]) / steps[axis], 0.0f, static_cast<float>(max_count)) : 0.0f;
						keys.emplace_back(static_cast<short>(static_cast<unsigned short>(std::lround(value))));
					}
				}
			}

			target::XAnimParts parts{};
			parts.name = name.data();
			parts.dataByteCount = static_cast<unsigned short>(bytes.size());
			parts.dataShortCount = static_cast<unsigned short>(counts.size());
			parts.dataIntCount = static_cast<unsigned short>(ranges.size());
			parts.randomDataShortCount = static_cast<unsigned int>(keys.size());
			parts.numframes = static_cast<unsigned short>(last_key);
			parts.flags = target::ANIM_LOOP;
			parts.boneCount[NormalRotatedBoneCount] = static_cast<unsigned char>(bone_count);
			parts.boneCount[PreciseTranslatedBoneCount] = static_cast<unsigned char>(bone_count);
			parts.boneCount[TotalBoneCount] = static_cast<unsigned char>(bone_count);
			parts.framerate = frames_per_second * static_cast<float>(last_key) / static_cast<float>(frames.frameCount);
			parts.frequency = frames_per_second / static_cast<float>(frames.frameCount);
			auto names = prop.bone_names;
			parts.names = reinterpret_cast<target::scr_string_t*>(names.data() + 1);
			parts.dataByte = bytes.data();
			parts.dataShort = counts.data();
			parts.dataInt = ranges.data();
			parts.randomDataShort = keys.data();
			target::xanim_parts::dump(&parts);
			add_csv_row("xanim", name);
			return name;
		}

		bool add_bone_bounds(const XModel* model, sway& prop)
		{
			auto is_valid = true;
			for (const auto& mesh : stage::xmodel::lod_meshes(model) | std::views::keys)
			{
				stage::xmodel_mesh::for_each_vertex(mesh, [&](const float* xyz, const stage::xmodel_mesh::vertex_bones& vertex)
				{
					for (const auto index : std::span(vertex.bone).first(vertex.count))
					{
						const auto bone = index + 1u;
						if (bone >= prop.bone_info.size())
						{
							is_valid = false;
							return;
						}

						auto& info = prop.bone_info[bone];
						auto distance = 0.0f;
						for (auto axis = 0; axis < 3; axis++)
						{
							const auto local = xyz[axis] * prop.scale - prop.base_mats[bone].trans[axis];
							info.bounds[0][axis] = std::min(info.bounds[0][axis], local);
							info.bounds[1][axis] = std::max(info.bounds[1][axis], local);
							distance += local * local;
						}

						info.radiusSquared = std::max(info.radiusSquared, distance);
					}
				});
			}

			return is_valid;
		}

		std::unique_ptr<sway> make(const XModel* model, const SAnim* anim, const float scale)
		{
			auto prop = std::make_unique<sway>();
			const auto& frames = *anim->uncompressed;
			prop->scale = scale;
			prop->bone_names.emplace_back(static_cast<ScrString_t>(SL_GetString("tag_origin")));
			auto& root = prop->base_mats.emplace_back();
			root.quat[3] = 1.0f;
			root.transWeight = 2.0f;
			prop->bone_info.emplace_back();
			for (auto bone = 0u; bone < frames.boneCount; bone++)
			{
				prop->bone_names.emplace_back(static_cast<ScrString_t>(SL_GetString(std::format("siege_{}", bone).data())));
				prop->parents.emplace_back(static_cast<unsigned char>(bone + 1));
				prop->angles.push_back({.w = 0x3C00}); // half float 1.0
				auto& mat = prop->base_mats.emplace_back();
				mat.quat[3] = 1.0f;
				mat.transWeight = 2.0f;
				const auto pivot = get_pivot(frames, bone);
				auto& info = prop->bone_info.emplace_back();
				for (auto axis = 0; axis < 3; axis++)
				{
					mat.trans[axis] = pivot[axis] * scale;
					prop->positions.emplace_back(mat.trans[axis]);
					info.bounds[0][axis] = FLT_MAX;
					info.bounds[1][axis] = -FLT_MAX;
				}
			}

			if (!add_bone_bounds(model, *prop))
			{
				ZONETOOL_WARNING("static model \"%s\" does not move, \"%s\" has only %u bones", model->name, anim->name, frames.boneCount);
				return nullptr;
			}

			for (auto& info : prop->bone_info)
			{
				if (info.bounds[0][0] > info.bounds[1][0])
				{
					std::memset(info.bounds, 0, sizeof(info.bounds));
				}
			}

			const auto* base_name = model->name[0] == ',' ? model->name + 1 : model->name;
			prop->name = std::format("{}_{}{}", base_name, frames.boneCount, get_scale_suffix(scale));
			auto& result = prop->model;
			result = *model;
			result.name = prop->name.data();
			result.numBones = static_cast<byte>(prop->bone_names.size());
			result.numRootBones = 1; // H1 puts the others at the origin (0x14051C430)
			result.numCosmeticBones = 0;
			result.boneNames = prop->bone_names.data();
			result.parentList = prop->parents.data();
			result.tagAngles = prop->angles.data();
			result.tagPositions = reinterpret_cast<decltype(result.tagPositions)>(prop->positions.data());
			result.partClassification = nullptr;
			result.baseMat = prop->base_mats.data();
			result.boneInfo = prop->bone_info.data();
			result.collSurfs = nullptr;
			result.numCollSurfs = 0;
			result.contents = {};
			result.collLod = nullptr;
			result.numCollmaps = 0;
			result.collmaps = nullptr;
			result.physPreset = nullptr;
			result.physConstraints = nullptr;
			result.numSubmodels = 0;
			result.submodels = nullptr;
			result.radius *= scale;
			std::ranges::transform(result.averageTriArea, result.averageTriArea, [&](const float area) { return area * scale * scale; });
			for (auto axis = 0; axis < 3; axis++)
			{
				result.mins[axis] = std::min(model->mins[axis], anim->mins[axis]) * scale;
				result.maxs[axis] = std::max(model->maxs[axis], anim->maxs[axis]) * scale;
			}

			return prop;
		}

		float spawn_distance(const std::vector<vec3>& spawns, const float* origin)
		{
			auto nearest = FLT_MAX;
			for (const auto& spawn : spawns)
			{
				nearest = std::min(nearest, std::hypot(spawn[0] - origin[0], spawn[1] - origin[1], spawn[2] - origin[2]));
			}

			return nearest;
		}

		std::vector<vec3> find_spawns(const map_source& source)
		{
			std::vector<vec3> spawns;
			for (const auto& ent : stage::map_entities::parse(source.map_ents ? source.map_ents->entityString : ""))
			{
				const auto* name = ent.get("classname");
				vec3 origin{};
				if (name && name->starts_with("mp_") && name->contains("spawn") && ent.get("origin")
					&& std::sscanf(ent.get("origin")->data(), "%f %f %f", &origin[0], &origin[1], &origin[2]) == 3)
				{
					spawns.emplace_back(origin);
				}
			}

			return spawns;
		}

		std::size_t count_object_bones(const map_source& source) // scenes and script models
		{
			std::size_t count = 0;
			for (const auto& ent : stage::map_entities::parse(source.map_ents ? source.map_ents->entityString : ""))
			{
				for (const auto& spawn : stage::map::auto_run_scene(ent))
				{
					count += spawn.model ? xmodel::count_scene_bones(spawn.model) : 0;
				}

				const auto* name = ent.is("classname", "script_model") ? ent.get("model") : nullptr;
				const auto* model = name ? stage::find_asset<XModel>(ASSET_TYPE_XMODEL, name->data()) : nullptr;
				count += model ? model->numBones : 0;
			}

			return count;
		}

		std::size_t get_max_bones(const map_source& source) // leaves a fifth of the skeleton memory free
		{
			const auto used = match_size + count_object_bones(source) * bone_size;
			const auto size = skeleton_size / 5 * 4;
			return size > used ? (size - used) / bone_size : 0;
		}

		void read(const map_source& source)
		{
			const auto* world = source.gfx_world;
			std::unordered_map<unsigned int, const GfxStaticModelDrawInst*> instances;
			for (const auto& inst : std::span(world->dpvs.smodelDrawInsts, world->dpvs.smodelCount))
			{
				if (inst.model && inst.model->name && !inst.hidden && !inst.numPosedBones)
				{
					instances.emplace(inst.smid, &inst);
				}
			}

			const std::span all_entries(world->siegeAnimsAutoPlay, world->siegeAnimsAutoPlay ? world->numSiegeAnimsAutoPlay : 0);
			std::vector entries(all_entries.begin(), all_entries.end());
			const auto count_bones = [&](const auto& entry) -> std::size_t
			{
				const auto* anim = entry.worldSanimIndex < world->numSiegeAnims ? world->siegeAnims[entry.worldSanimIndex] : nullptr;
				return is_loaded(anim) ? anim->uncompressed->boneCount + 2 : 0; // the root and the head of the skeleton
			};
			const auto max_bones = get_max_bones(source);
			const auto total_bones = std::transform_reduce(entries.begin(), entries.end(), std::size_t{}, std::plus{}, count_bones);
			if (entries.size() > max_props || total_bones > max_bones)
			{
				const auto spawns = find_spawns(source);
				std::ranges::stable_sort(entries, {}, [&](const auto& entry)
				{
					const auto inst = instances.find(entry.smid);
					return inst == instances.end() ? FLT_MAX : (spawn_distance(spawns, inst->second->placement.origin) + 200.0f) * static_cast<float>(count_bones(entry));
				});

				std::vector<std::remove_const_t<std::remove_pointer_t<decltype(world->siegeAnimsAutoPlay)>>> kept;
				std::size_t bones = 0;
				for (const auto& entry : entries)
				{
					if (const auto entry_bones = count_bones(entry); kept.size() < max_props && bones + entry_bones <= max_bones)
					{
						kept.emplace_back(entry);
						bones += entry_bones;
					}
				}

				ZONETOOL_WARNING("siege props: %zu of %zu props stand still, H1 has room for %zu props with %zu bones, small ones near the spawn points move",
					entries.size() - kept.size(), entries.size(), max_props, max_bones);
				entries = std::move(kept);
			}

			std::set<const SAnim*> waiting;
			for (const auto& entry : entries)
			{
				if (instances.contains(entry.smid) && entry.worldSanimIndex < world->numSiegeAnims && is_loaded(world->siegeAnims[entry.worldSanimIndex]))
				{
					waiting.insert(world->siegeAnims[entry.worldSanimIndex]);
				}
			}

			using key = std::tuple<const XModel*, const SAnim*, long>;
			std::map<key, const sway*> made;
			std::map<const SAnim*, std::map<long, std::string>> anim_names; // by scale
			std::size_t anim_count = 0;
			for (const auto& entry : entries)
			{
				const auto found = instances.find(entry.smid);
				const auto* anim = entry.worldSanimIndex < world->numSiegeAnims ? world->siegeAnims[entry.worldSanimIndex] : nullptr;
				if (found == instances.end())
				{
					ZONETOOL_WARNING("siege props: \"%s\" moves no static model, the model %u is hidden or posed", anim && anim->name ? anim->name : "", entry.smid);
					continue;
				}

				if (!is_loaded(anim))
				{
					ZONETOOL_WARNING("static model \"%s\" does not move, its animation \"%s\" is not loaded", found->second->model->name, anim && anim->name ? anim->name : "");
					continue;
				}

				const auto& inst = *found->second;
				const auto* model = inst.model->name[0] == ',' ? stage::find_asset<XModel>(ASSET_TYPE_XMODEL, inst.model->name + 1) : inst.model;
				const auto thousandths = std::lround(inst.placement.scale * 1000.0f);
				auto& scaled_names = anim_names[anim];
				if (!model || (scaled_names.empty() && anim_count >= max_anims))
				{
					ZONETOOL_WARNING("static model \"%s\" does not move, %s", inst.model->name, model ? "the map has too many animations for H1" : "its zone is not loaded");
					continue;
				}

				const auto [prop, is_new] = made.try_emplace({model, anim, thousandths});
				if (is_new)
				{
					if (auto made_prop = make(model, anim, static_cast<float>(thousandths) / 1000.0f); made_prop && !xmodel::use_with_root(&made_prop->model, made_prop->scale).empty())
					{
						waiting.erase(anim);
						if (!scaled_names.contains(thousandths) && (scaled_names.empty() || anim_count + waiting.size() < max_anims))
						{
							scaled_names[thousandths] = dump_anim(anim, *made_prop, anim->name + get_scale_suffix(made_prop->scale));
							anim_count++;
						}

						made_prop->anim = std::ranges::min_element(scaled_names, {}, [&](const auto& name) { return std::abs(name.first - thousandths); })->second;
						prop->second = props.emplace_back(std::move(made_prop)).get();
					}
				}

				if (!prop->second)
				{
					ZONETOOL_WARNING("static model \"%s\" does not move, its moving copy did not convert", model->name);
					continue;
				}

				placed.push_back({&inst, prop->second});
				animated.insert(&inst);
				instances.erase(found);
			}

			if (!placed.empty())
			{
				ZONETOOL_INFO("siege props: %zu static models move with %zu animations", placed.size(), anim_count);
			}
		}
	}

	const std::vector<placed_sway>& find(const map_source& source)
	{
		if (!std::exchange(is_read, true) && source.gfx_world && has_module("models") && has_module("entities") && has_module("scripts"))
		{
			read(source);
		}

		return placed;
	}

	bool is_animated(const map_source& source, const GfxStaticModelDrawInst& inst)
	{
		find(source);
		return animated.contains(&inst);
	}

	std::vector<std::string> anims(const map_source& source)
	{
		std::set<std::string> names;
		for (const auto& prop : find(source))
		{
			names.insert(prop.prop->anim);
		}

		return {names.begin(), names.end()};
	}

	void clear()
	{
		props.clear();
		placed.clear();
		animated.clear();
		is_read = false;
	}
}
