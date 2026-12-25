#include <std_include.hpp>
#include "xmodel.hpp"
#include "material.hpp"
#include "siege_props.hpp"
#include "xanim.hpp"
#include "xmodel/collision.hpp"
#include "xmodel/skeleton.hpp"
#include "xmodel/surface_split.hpp"
#include "xmodel/surface_states.hpp"
#include "mapents/destructibles.hpp"

#include <h1/assets/xmodel.hpp>
#include <iw7_h1/assets/xsurface.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/material.hpp>
#include <t7_iw7/assets/xmodel.hpp>

namespace zonetool::t7::converter::h1::xmodel
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;
		namespace xsurface = zonetool::iw7::converter::h1::xsurface;

		struct model_lod
		{
			const XModelMesh* mesh;
			const zonetool::iw7::XModelSurfs* surfs; // same mesh data as H1
			std::vector<const Material*> materials;
			std::vector<float> mip_radii;
			float distance;
		};

		std::unordered_map<std::string, std::string> names;
		std::uint32_t converted_models;

		std::string digit_suffix(const int digit)
		{
			return digit ? std::format("_digit_{}", digit) : "";
		}

		template <typename T>
		T* make_stub(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* stub = allocator.allocate<T>();
			stub->name = allocator.duplicate_string(name);
			return stub;
		}

		const XModel* find_model(const XModel* asset)
		{
			return asset->name[0] == ',' ? stage::find_asset<XModel>(ASSET_TYPE_XMODEL, asset->name + 1) : asset;
		}

		bool is_loaded(const zonetool::iw7::XModelSurfs* surfs)
		{
			return surfs && surfs->surfs && std::ranges::all_of(std::span(surfs->surfs, surfs->numsurfs), [](const zonetool::iw7::XSurface& surface)
			{
				return surface.verts0.packedVerts0 && surface.triIndices;
			});
		}

		void scale_mesh(const zonetool::iw7::XModelSurfs* surfs, const float scale)
		{
			for (const auto& surface : std::span(surfs->surfs, surfs->numsurfs))
			{
				for (auto& vertex : std::span(surface.verts0.packedVerts0, surface.vertCount))
				{
					std::ranges::transform(vertex.xyz, vertex.xyz, [&](const float value) { return value * scale; });
				}
			}
		}

		void split_damage_states(model_lod& lod, const std::vector<int>& bone_states, utils::memory::allocator& allocator) // H1 leaves out a surface with a hidden bone (0x658D10)
		{
			const auto parts = surface_split::split(lod.surfs, bone_states, allocator);
			if (parts.sources.size() > std::numeric_limits<unsigned char>::max())
			{
				ZONETOOL_WARNING("XModelSurfs \"%s\" keeps surfaces that join damage states, the split needs %zu and H1 allows 255", lod.surfs->name, parts.sources.size());
				return;
			}

			const auto materials = std::exchange(lod.materials, {});
			const auto mip_radii = std::exchange(lod.mip_radii, {});
			lod.surfs = parts.surfs;
			for (const auto source : parts.sources)
			{
				lod.materials.emplace_back(materials[source]);
				lod.mip_radii.emplace_back(mip_radii[source]);
			}
		}

		std::vector<int> get_bone_states(const XModel* asset, const skeleton::bone_map& bones)
		{
			const auto stages = mapents::destructibles::get_bone_stages(asset);
			if (stages.empty())
			{
				return {};
			}

			std::map<std::set<int>, int> states;
			std::vector<int> bone_states;
			const auto count = bones.empty() ? static_cast<std::size_t>(asset->numBones) + asset->numCosmeticBones : bones.to_bo3.size();
			for (auto i = 0u; i < count; i++)
			{
				const auto* bone_name = SL_ConvertToString(asset->boneNames[bones.empty() ? i : bones.to_bo3[i]]);
				const auto entry = stages.find(bone_name ? bone_name : "");
				const auto state = states.try_emplace(entry == stages.end() ? std::set<int>{} : entry->second, static_cast<int>(states.size())).first;
				bone_states.emplace_back(state->second);
			}

			return bone_states;
		}

		std::vector<model_lod> get_lods(const XModel* asset, const float mesh_scale, const skeleton::bone_map& bones, const std::vector<int>& bone_states,
			utils::memory::allocator& allocator)
		{
			const auto meshes = stage::xmodel::lod_meshes(asset);
			if (meshes.empty())
			{
				return {};
			}

			const auto count = stage::xmodel::lod_count(asset);
			if (meshes.size() != count)
			{
				throw std::runtime_error(std::format("{} of {} LODs have a mesh", meshes.size(), count));
			}

			const auto mip_radii = stage::xmodel::himip_inv_sq_radii(asset);
			std::vector<model_lod> lods;
			std::size_t surface_count = 0;
			for (auto i = 0u; i < count; i++)
			{
				const auto& [mesh, materials] = meshes[i];
				if (surface_count + materials.size() > std::numeric_limits<unsigned char>::max())
				{
					surface_count += materials.size();
					ZONETOOL_WARNING("XModel \"%s\" keeps %u of %u LODs, H1 allows 255 surfaces", asset->name, i, count);
					break;
				}

				auto* surfs = stage::xmodel_mesh::convert(mesh, allocator, {}, bones);
				if (!is_loaded(surfs))
				{
					throw std::runtime_error(std::format("the mesh of LOD {} is not loaded", i));
				}

				surface_states::separate_rigid(surfs);
				if (mesh_scale != 1.0f)
				{
					scale_mesh(surfs, mesh_scale);
				}

				model_lod lod{mesh, surfs, materials, mip_radii[i], stage::xmodel::lod_dist(asset, i)};
				if (!bone_states.empty())
				{
					split_damage_states(lod, bone_states, allocator);
				}

				surface_count += lod.materials.size();
				if (surface_count > std::numeric_limits<unsigned char>::max())
				{
					ZONETOOL_WARNING("XModel \"%s\" keeps %u of %u LODs, its damage states need more than the 255 surfaces of H1", asset->name, i, count);
					break;
				}

				lods.emplace_back(std::move(lod));
			}

			if (lods.empty())
			{
				throw std::runtime_error(std::format("LOD 0 has {} surfaces", surface_count));
			}

			lods.back().distance = stage::xmodel::lod_dist(asset, count - 1); // cull distance (XModelGetLodForDist 0x140531FF0)
			return lods;
		}

		int find_collision_lod(const XModel* asset, const std::vector<model_lod>& lods)
		{
			if (lods.empty() || (!asset->collLod && !(asset->contents && asset->numCollSurfs)))
			{
				return -1;
			}

			const auto lod = std::ranges::find(lods, asset->collLod, &model_lod::mesh);
			return static_cast<int>(lod == lods.end() ? lods.size() - 1 : std::distance(lods.begin(), lod));
		}

		void convert_surfaces(const std::vector<model_lod>& lods, const std::string& suffix, const int digit, target::XModel* new_asset, utils::memory::allocator& allocator)
		{
			std::vector<target::Material*> materials;
			std::vector<unsigned short> mip_radii;
			auto vertex_count = 0u;
			for (auto i = 0u; i < lods.size(); i++)
			{
				const auto& lod = lods[i];
				const std::vector kinds(lod.surfs->numsurfs, xsurface::surface_kind::stock);
				auto surfs = *lod.surfs;
				const auto name = stage::xmodel::iw7_name(surfs.name);
				surfs.name = name.data();

				auto& info = new_asset->lodInfo[i];
				info.dist = lod.distance;
				info.numsurfs = surfs.numsurfs;
				info.surfIndex = static_cast<unsigned short>(materials.size());
				info.modelSurfs = make_stub<target::XModelSurfs>(xsurface::dump(&surfs, suffix, vertex_count, kinds), allocator);
				std::memcpy(info.partBits, surfs.partBits, sizeof(info.partBits));

				for (const auto& surface : std::span(surfs.surfs, surfs.numsurfs))
				{
					vertex_count += surface.vertCount;
				}

				for (auto j = 0u; j < lod.materials.size(); j++)
				{
					auto material_name = stage::material::get_converted_name(const_cast<Material*>(lod.materials[j]));
					if (digit && material::count_digits(lod.materials[j]))
					{
						material_name += digit_suffix(digit);
					}

					if (!material_name.empty() && has_module("materials"))
					{
						material::use(lod.materials[j], material_name, true, digit);
					}

					materials.emplace_back(make_stub<target::Material>(material_name.empty() ? "$default" : material_name, allocator));
					mip_radii.emplace_back(stage::xmodel::inv_high_mip_radius(lod.mip_radii[j]));
				}
			}

			new_asset->numLods = static_cast<char>(lods.size());
			new_asset->numsurfs = static_cast<unsigned char>(materials.size());
			new_asset->materialHandles = allocator.allocate_array<target::Material*>(materials.size());
			new_asset->invHighMipRadius = allocator.allocate_array<unsigned short>(mip_radii.size());
			std::ranges::copy(materials, new_asset->materialHandles);
			std::ranges::copy(mip_radii, new_asset->invHighMipRadius);
		}

		void convert(const XModel* asset, const std::string& name, const float mesh_scale, const int digit)
		{
			utils::memory::allocator allocator;
			const auto bones = skeleton::map_bones(asset);
			const auto lods = get_lods(asset, mesh_scale, bones, get_bone_states(asset, bones), allocator);

			auto* new_asset = allocator.allocate<target::XModel>();
			new_asset->name = name.data();
			new_asset->scale = 1.0f;
			skeleton::convert(asset, bones, new_asset, allocator);
			const auto is_own_mesh = !bones.empty() || mesh_scale != 1.0f || std::ranges::any_of(lods, [](const model_lod& lod)
			{
				return lod.surfs->numsurfs != lod.mesh->numSurfs;
			});
			convert_surfaces(lods, is_own_mesh ? "_" + name : "", digit, new_asset, allocator);

			const auto is_skinned = std::ranges::any_of(lods, [](const model_lod& lod)
			{
				return std::ranges::any_of(std::span(lod.surfs->surfs, lod.surfs->numsurfs), [](const zonetool::iw7::XSurface& surface)
				{
					return (surface.flags & zonetool::iw7::SURF_FLAG_SKINNED) != 0;
				});
			});
			new_asset->lodRampType = is_skinned ? target::XMODEL_LOD_RAMP_SKINNED : target::XMODEL_LOD_RAMP_RIGID;
			new_asset->collLod = static_cast<char>(find_collision_lod(asset, lods));
			new_asset->radius = asset->radius;
			for (auto axis = 0; axis < 3; axis++)
			{
				new_asset->bounds.midPoint[axis] = (asset->mins[axis] + asset->maxs[axis]) * 0.5f;
				new_asset->bounds.halfSize[axis] = (asset->maxs[axis] - asset->mins[axis]) * 0.5f;
			}

			std::vector<const zonetool::iw7::XModelSurfs*> surfs;
			std::vector<const Material*> materials;
			for (const auto& lod : lods)
			{
				surfs.emplace_back(lod.surfs);
				materials.insert(materials.end(), lod.materials.begin(), lod.materials.end());
			}

			collision::convert_surfaces(asset, surfs, materials, new_asset, allocator);
			collision::convert_physics(asset, new_asset, allocator);
			target::xmodel::dump(new_asset);
			add_csv_row("xmodel", name);
			converted_models++;
		}

		void use_scene_anims(const MapEnts* map_ents)
		{
			if (!map_ents || !map_ents->entityString)
			{
				return;
			}

			const std::string text(map_ents->entityString, strnlen(map_ents->entityString, map_ents->numEntityChars));
			for (const auto& entity : stage::map_entities::parse(text))
			{
				for (const auto& spawn : stage::map::auto_run_scene(entity))
				{
					use(spawn.model);
					xanim::use(spawn.anim, true);
				}
			}
		}
	}

	std::string use(const XModel* asset, const float mesh_scale, const int digit)
	{
		if (!asset || !asset->name)
		{
			return {};
		}

		const auto name = stage::xmodel::iw7_name(asset->name) + digit_suffix(digit);
		const auto [entry, inserted] = names.try_emplace(name, name);
		if (!inserted || !has_module("models"))
		{
			return entry->second;
		}

		try
		{
			const auto* model = find_model(asset);
			if (!model)
			{
				throw std::runtime_error("its zone is not loaded");
			}

			convert(model, name, mesh_scale, digit);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("XModel \"%s\" is not converted: %s", name.data(), e.what());
			entry->second.clear();
		}

		return entry->second;
	}

	std::vector<std::string> use_digits(const XModel* asset)
	{
		const auto* model = asset ? find_model(asset) : nullptr;
		if (!model)
		{
			return {};
		}

		const auto lods = stage::xmodel::lod_meshes(model);
		const auto shows_digit = !lods.empty() && std::ranges::any_of(lods.front().second, [](const Material* material) { return material::count_digits(material) == 1; });
		std::vector<std::string> result;
		for (auto digit = 0; shows_digit && digit < 10; digit++)
		{
			result.push_back(use(model, 1.0f, digit));
		}

		return result;
	}

	void finish(const map_source& source)
	{
		use_scene_anims(source.map_ents);
		if (const auto* world = source.gfx_world)
		{
			for (const auto& inst : std::span(world->dpvs.smodelDrawInsts, world->dpvs.smodelCount))
			{
				if (!siege_props::is_animated(source, inst))
				{
					use(inst.model);
				}
			}
		}

		for (const auto* model : stage::map::placed_entity_models(source.map_ents))
		{
			use(model);
		}

		ZONETOOL_INFO("XModels: %u of %zu converted", converted_models, names.size());
	}

	void clear()
	{
		names.clear();
		converted_models = 0;
		collision::clear();
	}
}
