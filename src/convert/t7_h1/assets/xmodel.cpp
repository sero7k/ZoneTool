#include <std_include.hpp>
#include "xmodel.hpp"
#include "material.hpp"
#include "siege_props.hpp"
#include "xanim.hpp"
#include "clipmap/surface_flags.hpp"
#include "xmodel/collision.hpp"
#include "xmodel/skeleton.hpp"
#include "xmodel/surfaces.hpp"
#include "xmodel/surface_split.hpp"
#include "mapents/destructibles.hpp"
#include "xmodel/surface_states.hpp"

#include <h1/assets/xmodel.hpp>
#include <iw7_h1/assets/collision_models.hpp>
#include <iw7_h1/assets/xmodel.hpp>
#include <iw7_h1/assets/xsurface.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/material.hpp>
#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_collision.hpp>

namespace zonetool::t7::converter::h1::xmodel
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;
		namespace xsurface = zonetool::iw7::converter::h1::xsurface;
		using zonetool::iw7::converter::h1::clipmap::collision_level;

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
		std::unordered_map<std::string, skeleton::bone_map> scene_bones;
		std::unordered_set<std::string> static_props;
		std::unordered_set<std::string> traced_models;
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
					const auto first_overlay = lod.materials.size() - lod.overlays.size();
					auto material_name = j < first_overlay ? stage::material::get_converted_name(const_cast<Material*>(lod.materials[j])) : lod.overlays[j - first_overlay];
					if (digit && j < first_overlay && material::count_digits(lod.materials[j]))
					{
						material_name += digit_suffix(digit);
					}

					if (!material_name.empty() && j < first_overlay && has_module("materials"))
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

		std::optional<collision_level> dump_collision_level(const std::string& name, const XModel* asset, const std::vector<model_lod>& lods, utils::memory::allocator& allocator)
		{
			constexpr std::size_t max_triangles = 0x4000;
			clipmap::material_table materials;
			std::vector<zonetool::iw7::converter::h1::clipmap::collision_triangle> triangles;
			for (const auto& source : stage::xmodel_collision::triangles(const_cast<XModel*>(asset)))
			{
				if (source.bone)
				{
					return {};
				}

				const auto material = materials.get_shot(source.contents, source.source_flags);
				if (materials.materials()[material].contents)
				{
					triangles.push_back({{source.verts[0], source.verts[1], source.verts[2]}, material});
				}
			}

			const auto drawn = lods.size() + (lods.size() == 1 ? 1 : 0);
			auto surfaces = materials.materials().size() + (lods.size() == 1 ? lods.front().materials.size() : 0);
			for (const auto& lod : lods)
			{
				surfaces += lod.materials.size();
			}

			if (triangles.empty() || triangles.size() > max_triangles || drawn >= std::size(target::XModel{}.lodInfo) || surfaces > std::numeric_limits<unsigned char>::max())
			{
				return {};
			}

			return zonetool::iw7::converter::h1::clipmap::dump_collision_level(name + "_coll", triangles, materials.materials(), allocator);
		}

		void insert_collision_level(const collision_level& level, target::XModel* asset, utils::memory::allocator& allocator) // before the last level, which has the cull distance (0x5DC430)
		{
			std::vector levels(asset->lodInfo, asset->lodInfo + asset->numLods);
			std::vector<std::vector<target::Material*>> materials;
			std::vector<std::vector<unsigned short>> mip_radii;
			for (const auto& info : levels)
			{
				materials.emplace_back(asset->materialHandles + info.surfIndex, asset->materialHandles + info.surfIndex + info.numsurfs);
				mip_radii.emplace_back(asset->invHighMipRadius + info.surfIndex, asset->invHighMipRadius + info.surfIndex + info.numsurfs);
			}

			if (levels.size() == 1)
			{
				levels.insert(levels.begin(), levels.front());
				levels.front().dist = 0.0f;
				materials.push_back(materials.front());
				mip_radii.push_back(mip_radii.front());
			}

			target::XModelLodInfo info{};
			info.numsurfs = level.surfs->numsurfs;
			info.modelSurfs = make_stub<target::XModelSurfs>(level.surfs->name, allocator);
			info.partBits[0] = level.surfs->partBits[0];
			const auto place = levels.size() - 1;
			levels.insert(levels.begin() + place, info);
			materials.insert(materials.begin() + place, std::vector(info.numsurfs, make_stub<target::Material>("$default", allocator)));
			mip_radii.insert(mip_radii.begin() + place, std::vector(info.numsurfs, zonetool::iw7::converter::h1::xmodel::pack_inv_radius(asset->radius)));

			std::vector<target::Material*> all_materials;
			std::vector<unsigned short> all_mip_radii;
			for (std::size_t i = 0; i < levels.size(); i++)
			{
				levels[i].surfIndex = static_cast<unsigned short>(all_materials.size());
				asset->lodInfo[i] = levels[i];
				all_materials.insert(all_materials.end(), materials[i].begin(), materials[i].end());
				all_mip_radii.insert(all_mip_radii.end(), mip_radii[i].begin(), mip_radii[i].end());
			}

			asset->numLods = static_cast<char>(levels.size());
			asset->collLod = static_cast<char>(place);
			asset->numsurfs = static_cast<unsigned char>(all_materials.size());
			asset->materialHandles = zonetool::iw7::converter::h1::clipmap::copy_vector(all_materials, allocator);
			asset->invHighMipRadius = zonetool::iw7::converter::h1::clipmap::copy_vector(all_mip_radii, allocator);
			asset->numCollSurfs = static_cast<unsigned short>(level.coll_surfs.size());
			asset->collSurfs = zonetool::iw7::converter::h1::clipmap::copy_vector(level.coll_surfs, allocator);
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
					bone = static_cast<target::scr_string_t>(SL_GetString((name + "_attach").data()));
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

		void convert(const std::string& name, const XModel* base, const std::string& root, const additions& added, const float mesh_scale, const int digit)
		{
			utils::memory::allocator allocator;
			auto* new_asset = allocator.allocate<target::XModel>();
			new_asset->name = name.data();
			new_asset->scale = 1.0f;

			std::vector<model_lod> lods;
			model_bounds bounds;
			const auto is_merged = !base || !added.parts.empty() || !added.overlays.empty() || !added.hidden_bones.empty();
			auto is_own_mesh = is_merged || mesh_scale != 1.0f;
			if (base)
			{
				const auto scene = scene_bones.find(base->name);
				const auto bones = scene == scene_bones.end() ? skeleton::map_bones(base) : scene->second;
				lods = get_lods(base, mesh_scale, bones, get_bone_states(base, bones), allocator);
				skeleton::convert(base, bones, new_asset, allocator);
				bounds.add(base, {});
				new_asset->radius = base->radius;
				is_own_mesh = is_own_mesh || !bones.empty() || std::ranges::any_of(lods, [](const model_lod& lod) { return lod.surfs->numsurfs != lod.mesh->numSurfs; });
				if (is_merged && base->numSubmodels)
				{
					ZONETOOL_WARNING("XModel \"%s\": %d submodels are left out", name.data(), base->numSubmodels);
				}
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
				rename_bones(skeleton, added.taken_bones);
				const auto part_lods = get_lods(model, 1.0f, shift_bones(model, new_asset->numBones), {}, allocator);
				const auto place = skeleton::attach(new_asset, skeleton, parent, part.place, allocator);
				for (const auto& lod : part_lods)
				{
					surfaces::move(lod.surfs, place);
				}

				add_lods(lods, part_lods, allocator);

				const auto distance = std::hypot(part.place.position[0], part.place.position[1], part.place.position[2]);
				bounds.add(model, part.place.position);
				new_asset->radius = std::max(new_asset->radius, distance + model->radius);
			}

			if (!added.hidden_bones.empty())
			{
				split_surfaces(lods, new_asset, added.hidden_bones, allocator);
			}

			if (!added.overlays.empty())
			{
				add_overlays(lods, added.overlays, allocator);
			}

			limit_surfaces(name, lods);

			convert_surfaces(lods, is_own_mesh ? "_" + name : "", digit, new_asset, allocator);

			const auto is_skinned = std::ranges::any_of(lods, [](const model_lod& lod)
			{
				return std::ranges::any_of(std::span(lod.surfs->surfs, lod.surfs->numsurfs), [](const zonetool::iw7::XSurface& surface)
				{
					return (surface.flags & zonetool::iw7::SURF_FLAG_SKINNED) != 0;
				});
			});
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
				const auto is_static = !is_merged && mesh_scale == 1.0f && static_props.contains(base->name);
				if (const auto level = is_static ? dump_collision_level(name, base, lods, allocator) : std::nullopt)
				{
					insert_collision_level(*level, new_asset, allocator);
					traced_models.insert(name);
				}

				if (new_asset->physCollmap)
				{
					physics_models.insert(name);
				}
			}

			target::xmodel::dump(new_asset);
			add_csv_row("xmodel", name);
			converted_models++;
		}

		std::string dump(const std::string& name, const XModel* base, const std::string& root, const additions& added, const float mesh_scale = 1.0f,
			const int digit = 0)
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

				convert(name, model, root, added, mesh_scale, digit);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("XModel \"%s\" is not converted: %s", name.data(), e.what());
				entry->second.clear();
			}

			return entry->second;
		}

		void convert_part(const XModel* asset, const std::string& name, const std::set<std::string>& bone_names, const std::string& origin_bone, const PhysPreset* preset)
		{
			utils::memory::allocator allocator;
			const auto bones = skeleton::map_bones(asset);
			const auto bone_count = bones.empty() ? static_cast<std::size_t>(asset->numBones + asset->numCosmeticBones) : bones.to_bo3.size();
			std::vector<unsigned int> states(bone_count);
			const float* origin = nullptr;
			for (std::size_t i = 0; i < bone_count; i++)
			{
				const auto source = bones.empty() ? i : bones.to_bo3[i];
				const std::string bone = SL_ConvertToString(asset->boneNames[source]);
				states[i] = bone_names.contains(bone);
				origin = bone == origin_bone ? asset->baseMat[source].trans : origin;
			}

			if (!origin)
			{
				throw std::runtime_error(std::format("it has no bone {}", origin_bone));
			}

			auto lods = get_lods(asset, 1.0f, bones, {}, allocator);
			std::erase_if(lods, [&](model_lod& lod)
			{
				auto* surfs = allocator.allocate<zonetool::iw7::XModelSurfs>();
				*surfs = *lod.surfs;
				lod.surfs = surfs;
				return !surface_states::take_out(surfs, lod.materials, lod.mip_radii, states, origin, allocator);
			});
			if (lods.empty())
			{
				throw std::runtime_error("its bones have no mesh");
			}

			auto* new_asset = allocator.allocate<target::XModel>();
			new_asset->name = name.data();
			new_asset->scale = 1.0f;
			new_asset->collLod = -1;
			new_asset->lodRampType = target::XMODEL_LOD_RAMP_RIGID;
			skeleton::make_root(asset, new_asset, allocator);
			convert_surfaces(lods, "_" + name, 0, new_asset, allocator);
			new_asset->bounds = collision::get_bounds(*lods.front().surfs);
			new_asset->radius = std::hypot(std::abs(new_asset->bounds.midPoint[0]) + new_asset->bounds.halfSize[0],
				std::abs(new_asset->bounds.midPoint[1]) + new_asset->bounds.halfSize[1], std::abs(new_asset->bounds.midPoint[2]) + new_asset->bounds.halfSize[2]);
			new_asset->boneInfo->bounds = new_asset->bounds;
			new_asset->boneInfo->radiusSquared = new_asset->radius * new_asset->radius;
			collision::make_box(preset, new_asset, allocator);
			physics_models.insert(name);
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

	void merge_scene_bones(const MapEnts* map_ents)
	{
		std::unordered_map<const XModel*, std::vector<XAnimParts*>> anims;
		for (const auto& entity : stage::map_entities::parse(map_ents ? map_ents->entityString : ""))
		{
			for (const auto& spawn : stage::map::auto_run_scene(entity))
			{
				const auto* model = spawn.model ? find_model(spawn.model) : nullptr;
				if (model && spawn.anim && model->numBones + model->numCosmeticBones > 64 && !model->numSubmodels)
				{
					auto& used = anims[model];
					if (std::ranges::find(used, spawn.anim) == used.end())
					{
						used.emplace_back(spawn.anim);
					}
				}
			}
		}

		for (const auto& [model, used] : anims)
		{
			scene_bones.emplace(model->name, skeleton::merge_still_bones(model, used));
		}
	}

	std::string use(const XModel* asset, const float mesh_scale, const int digit)
	{
		return asset && asset->name ? dump(stage::xmodel::iw7_name(asset->name) + digit_suffix(digit), asset, "", {}, mesh_scale, digit) : "";
	}

	std::string use_merged(const std::string& name, const XModel* base, const additions& added)
	{
		return dump(name, base, "", added);
	}

	std::string use_attached(const std::string& name, const std::string& root, const additions& added)
	{
		return dump(name, nullptr, root, added);
	}

	void use_static_props(const clipMap_t* clip_map)
	{
		for (const auto& prop : std::span(clip_map ? clip_map->staticModelList : nullptr, clip_map ? clip_map->numStaticModels : 0))
		{
			if (prop.xmodel && prop.xmodel->name)
			{
				static_props.emplace(prop.xmodel->name + (prop.xmodel->name[0] == ',' ? 1 : 0));
			}
		}
	}

	std::string find_traced(const XModel* asset)
	{
		const auto name = stage::xmodel::iw7_name(asset->name);
		return traced_models.contains(name) ? name : "";
	}

	bool has_physics(const std::string& name)
	{
		return physics_models.contains(name);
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

	std::string use_bones(const XModel* asset, const std::set<std::string>& bones, const std::string& origin_bone, const PhysPreset* preset)
	{
		const auto* model = asset && asset->name ? find_model(asset) : nullptr;
		if (!model)
		{
			return {};
		}

		const auto name = stage::xmodel::iw7_name(model->name) + "_" + origin_bone;
		const auto [entry, inserted] = names.try_emplace(name, name);
		if (!inserted || !has_module("models"))
		{
			return entry->second;
		}

		try
		{
			convert_part(model, name, bones, origin_bone, preset);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_INFO("XModel \"%s\" has no part to throw off: %s", name.data(), e.what());
			entry->second.clear();
		}

		return entry->second;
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
		scene_bones.clear();
		static_props.clear();
		traced_models.clear();
		converted_models = 0;
		collision::clear();
	}
}
