#include <std_include.hpp>
#include "xmodel.hpp"
#include "material.hpp"
#include "siege_props.hpp"
#include "xanim.hpp"
#include "xmodel/collision.hpp"
#include "xmodel/skeleton.hpp"
#include "xmodel/surfaces.hpp"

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
			zonetool::iw7::XModelSurfs* surfs; // same mesh data as H1
			std::vector<const Material*> materials;
			std::vector<float> mip_radii;
			float distance;
			std::vector<std::string> overlays; // the materials of the last surfaces
		};

		std::unordered_map<std::string, std::string> names;
		std::unordered_set<std::string> physics_models;
		std::uint32_t converted_models;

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

		std::vector<model_lod> get_lods(const XModel* asset, const float mesh_scale, const skeleton::bone_map& bones, utils::memory::allocator& allocator)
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
				surface_count += materials.size();
				if (surface_count > std::numeric_limits<unsigned char>::max())
				{
					ZONETOOL_WARNING("XModel \"%s\" keeps %u of %u LODs, H1 allows 255 surfaces", asset->name, i, count);
					break;
				}

				auto* surfs = stage::xmodel_mesh::convert(mesh, allocator, {}, bones);
				if (!is_loaded(surfs))
				{
					throw std::runtime_error(std::format("the mesh of LOD {} is not loaded", i));
				}

				if (mesh_scale != 1.0f)
				{
					scale_mesh(surfs, mesh_scale);
				}

				lods.emplace_back(mesh, surfs, materials, mip_radii[i], stage::xmodel::lod_dist(asset, i));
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

		void convert_surfaces(const std::vector<model_lod>& lods, const std::string& suffix, target::XModel* new_asset, utils::memory::allocator& allocator)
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
					const auto is_overlay = j >= lod.materials.size() - lod.overlays.size();
					const auto material_name = is_overlay ? lod.overlays[j - (lod.materials.size() - lod.overlays.size())]
						: stage::material::get_converted_name(const_cast<Material*>(lod.materials[j]));
					if (!is_overlay && !material_name.empty() && has_module("materials"))
					{
						material::use(lod.materials[j], material_name, true);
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

		skeleton::bone_map shift_bones(const XModel* asset, const int first)
		{
			skeleton::bone_map bones;
			for (auto i = 0; i < asset->numBones + asset->numCosmeticBones; i++)
			{
				bones.to_iw7.emplace_back(static_cast<std::uint16_t>(first + i));
				bones.to_bo3.emplace_back(static_cast<std::uint16_t>(i));
			}

			return bones;
		}

		void add_lods(std::vector<model_lod>& lods, const std::vector<model_lod>& added, utils::memory::allocator& allocator)
		{
			if (lods.empty())
			{
				lods = added;
				return;
			}

			for (auto i = 0u; i < lods.size() && !added.empty(); i++)
			{
				auto& lod = lods[i];
				const auto& source = added[std::min<std::size_t>(i, added.size() - 1)];
				auto* surfs = allocator.allocate<zonetool::iw7::XModelSurfs>();
				*surfs = *lod.surfs;
				surfs->numsurfs = static_cast<unsigned short>(lod.surfs->numsurfs + source.surfs->numsurfs);
				surfs->surfs = allocator.allocate_array<zonetool::iw7::XSurface>(surfs->numsurfs);
				std::copy_n(lod.surfs->surfs, lod.surfs->numsurfs, surfs->surfs);
				std::copy_n(source.surfs->surfs, source.surfs->numsurfs, surfs->surfs + lod.surfs->numsurfs);
				for (auto j = 0u; j < std::size(surfs->partBits); j++)
				{
					surfs->partBits[j] |= source.surfs->partBits[j];
				}

				lod.surfs = surfs;
				lod.materials.insert(lod.materials.end(), source.materials.begin(), source.materials.end());
				lod.mip_radii.insert(lod.mip_radii.end(), source.mip_radii.begin(), source.mip_radii.end());
			}
		}

		void add_overlays(std::vector<model_lod>& lods, const std::vector<overlay>& overlays, utils::memory::allocator& allocator)
		{
			for (auto& lod : lods)
			{
				const auto count = static_cast<std::size_t>(lod.surfs->numsurfs);
				std::vector<zonetool::iw7::XSurface> surfaces(lod.surfs->surfs, lod.surfs->surfs + count);
				for (const auto& [below, material] : overlays)
				{
					for (auto i = 0u; i < count; i++)
					{
						if (std::string_view(lod.materials[i]->name) == below->name)
						{
							surfaces.emplace_back(surfaces[i]);
							lod.materials.emplace_back(lod.materials[i]);
							lod.mip_radii.emplace_back(lod.mip_radii[i]);
							lod.overlays.emplace_back(material);
						}
					}
				}

				auto* surfs = allocator.allocate<zonetool::iw7::XModelSurfs>();
				*surfs = *lod.surfs;
				surfs->numsurfs = static_cast<unsigned short>(surfaces.size());
				surfs->surfs = allocator.allocate_array<zonetool::iw7::XSurface>(surfaces.size());
				std::ranges::copy(surfaces, surfs->surfs);
				lod.surfs = surfs;
			}
		}

		void split_surfaces(std::vector<model_lod>& lods, const target::XModel* asset, const std::set<std::string>& hidden_bones, utils::memory::allocator& allocator)
		{
			std::set<int> bones;
			for (auto i = 0; i < asset->numBones; i++)
			{
				if (hidden_bones.contains(SL_ConvertToString(asset->boneNames[i])))
				{
					bones.emplace(i);
				}
			}

			for (auto& lod : lods)
			{
				const auto pieces = surfaces::split(lod.surfs, bones, allocator);
				const auto materials = std::exchange(lod.materials, {});
				const auto mip_radii = std::exchange(lod.mip_radii, {});
				lod.surfs->numsurfs = static_cast<unsigned short>(pieces.size());
				lod.surfs->surfs = allocator.allocate_array<zonetool::iw7::XSurface>(pieces.size());
				for (auto i = 0u; i < pieces.size(); i++)
				{
					lod.surfs->surfs[i] = pieces[i].surface;
					lod.materials.emplace_back(materials[pieces[i].source]);
					lod.mip_radii.emplace_back(mip_radii[pieces[i].source]);
				}
			}
		}

		void add_tag_group(std::vector<model_lod>& lods, target::XModel* asset, const std::string& name, const std::set<std::string>& tags, utils::memory::allocator& allocator)
		{
			std::vector<int> bones;
			for (const auto& tag : tags)
			{
				if (const auto bone = skeleton::find_bone(asset, tag); bone >= 0)
				{
					bones.emplace_back(bone);
				}
			}

			auto* root = allocator.allocate<target::XModel>();
			root->name = asset->name;
			skeleton::make_root(root, name, allocator);
			const auto group = static_cast<int>(asset->numBones);
			skeleton::attach(asset, root, 0, {}, skeleton::shown::always, allocator);
			for (auto& lod : lods)
			{
				for (auto& surface : std::span(lod.surfs->surfs, lod.surfs->numsurfs))
				{
					surfaces::add_part_bit(surface, bones, group);
				}
			}
		}

		void limit_surfaces(const std::string& name, std::vector<model_lod>& lods)
		{
			std::size_t count = 0;
			const auto last = std::ranges::find_if(lods, [&](const model_lod& lod)
			{
				count += lod.materials.size();
				return count > std::numeric_limits<unsigned char>::max();
			});

			if (last == lods.end())
			{
				return;
			}

			if (last == lods.begin())
			{
				throw std::runtime_error(std::format("LOD 0 has {} surfaces", count));
			}

			ZONETOOL_WARNING("XModel \"%s\" keeps %zu of %zu LODs, H1 allows 255 surfaces", name.data(), static_cast<std::size_t>(last - lods.begin()), lods.size());
			std::prev(last)->distance = lods.back().distance;
			lods.erase(last, lods.end());
		}

		void rename_bones(target::XModel* asset, const std::set<std::string>& taken_bones)
		{
			for (auto& bone : std::span(asset->boneNames, asset->numBones))
			{
				const std::string name = SL_ConvertToString(bone);
				if (taken_bones.contains(name))
				{
					bone = static_cast<target::scr_string_t>(SL_GetString((name + skeleton::taken_suffix).data()));
				}
			}
		}

		struct model_bounds
		{
			std::array<float, 3> mins{FLT_MAX, FLT_MAX, FLT_MAX};
			std::array<float, 3> maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};

			void add(const XModel* asset, const std::array<float, 3>& offset)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					this->mins[axis] = std::min(this->mins[axis], asset->mins[axis] + offset[axis]);
					this->maxs[axis] = std::max(this->maxs[axis], asset->maxs[axis] + offset[axis]);
				}
			}
		};

		void convert(const std::string& name, const XModel* base, const std::string& root, const additions& added)
		{
			utils::memory::allocator allocator;
			auto* new_asset = allocator.allocate<target::XModel>();
			new_asset->name = name.data();
			new_asset->scale = 1.0f;

			std::vector<model_lod> lods;
			model_bounds bounds;
			auto is_remapped = !base || !added.parts.empty() || !added.overlays.empty() || !added.hidden_bones.empty() || added.mesh_scale != 1.0f;
			if (base)
			{
				const auto bones = skeleton::map_bones(base);
				is_remapped = is_remapped || !bones.empty();
				lods = get_lods(base, added.mesh_scale, bones, allocator);
				skeleton::convert(base, bones, new_asset, allocator);
				bounds.add(base, {});
				new_asset->radius = base->radius;
			}
			else
			{
				skeleton::make_root(new_asset, root, allocator);
			}

			for (const auto& part : added.parts)
			{
				const auto* model = find_model(part.model);
				if (!model)
				{
					throw std::runtime_error(std::format("the zone of its part \"{}\" is not loaded", part.model->name));
				}

				const auto parent = part.bone.empty() ? 0 : skeleton::find_bone(new_asset, part.bone);
				if (parent < 0)
				{
					throw std::runtime_error(std::format("it has no bone \"{}\" for its part \"{}\"", part.bone, model->name));
				}

				auto* skeleton = allocator.allocate<target::XModel>();
				skeleton->name = model->name;
				skeleton::convert(model, {}, skeleton, allocator);
				if (part.state != skeleton::shown::always)
				{
					skeleton->boneNames[0] = static_cast<target::scr_string_t>(SL_GetString(part.state == skeleton::shown::hip ? skeleton::hip_bone : skeleton::ads_bone));
				}

				rename_bones(skeleton, added.taken_bones);
				const auto part_lods = get_lods(model, 1.0f, shift_bones(model, new_asset->numBones), allocator);
				const auto place = skeleton::attach(new_asset, skeleton, parent, part.place, part.state, allocator);
				for (const auto& lod : part_lods)
				{
					surfaces::move(lod.surfs, place);
				}

				add_lods(lods, part_lods, allocator);

				const auto distance = std::hypot(part.place.position[0], part.place.position[1], part.place.position[2]);
				bounds.add(model, part.place.position);
				new_asset->radius = std::max(new_asset->radius, distance + model->radius);
			}

			for (const auto& [bone, second_name] : added.second_names)
			{
				const auto parent = skeleton::find_bone(new_asset, bone);
				if (parent >= 0 && skeleton::find_bone(new_asset, second_name) < 0)
				{
					auto* copy = allocator.allocate<target::XModel>();
					copy->name = new_asset->name;
					skeleton::make_root(copy, second_name, allocator);
					skeleton::attach(new_asset, copy, parent, {}, skeleton::shown::always, allocator);
				}
			}

			if (!added.hidden_bones.empty())
			{
				split_surfaces(lods, new_asset, added.hidden_bones, allocator);
			}

			for (const auto& [group, tags] : added.tag_groups)
			{
				add_tag_group(lods, new_asset, group, tags, allocator);
			}

			if (is_remapped)
			{
				for (auto& lod : lods)
				{
					for (auto& surface : std::span(lod.surfs->surfs, lod.surfs->numsurfs))
					{
						surfaces::make_rigid(surface, allocator);
					}
				}
			}

			if (!added.overlays.empty())
			{
				add_overlays(lods, added.overlays, allocator);
			}

			limit_surfaces(name, lods);

			convert_surfaces(lods, is_remapped ? "_" + name : "", new_asset, allocator);

			const auto is_skinned = std::ranges::any_of(lods, stage::xmodel_mesh::skinned, &model_lod::mesh);
			new_asset->lodRampType = is_skinned ? target::XMODEL_LOD_RAMP_SKINNED : target::XMODEL_LOD_RAMP_RIGID;
			new_asset->collLod = static_cast<char>(base ? find_collision_lod(base, lods) : -1);
			for (auto axis = 0; axis < 3; axis++)
			{
				new_asset->bounds.midPoint[axis] = (bounds.mins[axis] + bounds.maxs[axis]) * 0.5f;
				new_asset->bounds.halfSize[axis] = (bounds.maxs[axis] - bounds.mins[axis]) * 0.5f;
			}

			if (base)
			{
				std::vector<const zonetool::iw7::XModelSurfs*> surfs;
				std::vector<const Material*> materials;
				for (const auto& lod : lods)
				{
					surfs.emplace_back(lod.surfs);
					materials.insert(materials.end(), lod.materials.begin(), lod.materials.end());
				}

				collision::convert_surfaces(base, surfs, materials, new_asset, allocator);
				collision::convert_physics(base, new_asset, allocator);
				if (new_asset->physCollmap)
				{
					physics_models.insert(name);
				}
			}

			target::xmodel::dump(new_asset);
			add_csv_row("xmodel", name);
			converted_models++;
		}

		std::string dump(const std::string& name, const XModel* base, const std::string& root, const additions& added)
		{
			const auto [entry, inserted] = names.try_emplace(name, name);
			if (!inserted || !has_module("models"))
			{
				return entry->second;
			}

			try
			{
				const auto* model = base ? find_model(base) : nullptr;
				if (base && !model)
				{
					throw std::runtime_error("its zone is not loaded");
				}

				convert(name, model, root, added);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("XModel \"%s\" is not converted: %s", name.data(), e.what());
				entry->second.clear();
			}

			return entry->second;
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

	std::string use(const XModel* asset, const float mesh_scale)
	{
		return asset && asset->name ? dump(stage::xmodel::iw7_name(asset->name), asset, "", {.mesh_scale = mesh_scale}) : "";
	}

	std::string use_merged(const std::string& name, const XModel* base, const additions& added)
	{
		return dump(name, base, "", added);
	}

	std::string use_attached(const std::string& name, const std::string& root, const additions& added)
	{
		return dump(name, nullptr, root, added);
	}

	bool has_physics(const std::string& name)
	{
		return physics_models.contains(name);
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
		physics_models.clear();
		converted_models = 0;
		collision::clear();
	}
}
