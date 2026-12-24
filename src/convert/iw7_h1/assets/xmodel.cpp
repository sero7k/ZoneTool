#include <std_include.hpp>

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

		std::vector<queued_model> queued_models;
		std::unordered_map<std::string, std::size_t> queue_indices;
		std::unordered_set<std::string> dumped_reticles;
		const std::string static_suffix = "_sm";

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

		bool is_drawn(const model_surface& surface)
		{
			return surface.kind != xsurface::surface_kind::removed;
		}

		Bounds get_bounds(const std::span<const GfxPackedVertex> vertices)
		{
			Bounds bounds{};
			for (auto i = 0; i < 3 && !vertices.empty(); i++)
			{
				const auto [low, high] = std::ranges::minmax(vertices | std::views::transform([&](const GfxPackedVertex& vertex)
				{
					return vertex.xyz[i];
				}));
				bounds.midPoint[i] = (low + high) * 0.5f;
				bounds.halfSize[i] = (high - low) * 0.5f + 0.001f;
			}

			return bounds;
		}

		std::vector<rigid_list> get_rigid_lists(const XModel* asset, const std::vector<model_surface>& surfaces, const int lod_index)
		{
			std::vector<rigid_list> lists;
			const auto& lod = asset->lodInfo[lod_index];
			for (auto i = 0; i < std::min<int>(lod.numsurfs, lod.modelSurfs->numsurfs); i++)
			{
				const auto& surface = lod.modelSurfs->surfs[i];
				const auto index = lod.surfIndex + i;
				const auto* vertices = surface.verts0.packedVerts0;
				for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
				{
					lists.push_back({get_bounds({vertices, list.vertCount}), list.boneOffsetIndex, asset->materialHandles ? asset->materialHandles[index] : nullptr, is_drawn(surfaces[index])});
					vertices += list.vertCount;
				}
			}

			return lists;
		}

		bool has_coll_surf_for_each_list(const XModel* asset, const std::vector<rigid_list>& lists)
		{
			if (!asset->collSurfs || asset->numCollSurfs != lists.size())
			{
				return false;
			}

			return std::equal(lists.begin(), lists.end(), asset->collSurfs, [](const rigid_list& list, const XModelCollSurf_s& surf)
			{
				const auto is_close = [](const float left, const float right) { return std::abs(left - right) < 0.1f; };
				return std::ranges::equal(list.bounds.midPoint, surf.bounds.midPoint, is_close) && std::ranges::equal(list.bounds.halfSize, surf.bounds.halfSize, is_close);
			});
		}

		XModelCollSurf_s find_coll_surf(const XModel* asset, const Material* material)
		{
			const auto* loaded = find_material(material);
			const auto type = loaded && loaded->info.surfaceTypeBits ? std::countr_zero(static_cast<std::uint64_t>(loaded->info.surfaceTypeBits)) + 1 : 0;
			const std::span surfs(asset->collSurfs, asset->collSurfs ? asset->numCollSurfs : 0);
			const auto surf = std::ranges::find_if(surfs, [&](const XModelCollSurf_s& entry)
			{
				return (entry.surfFlags >> 19 & 0x3F) == type;
			});
			if (surf != surfs.end())
			{
				return *surf;
			}

			const auto is_glass = convert_surface_type(type) == target::SURF_TYPE_GLASS;
			const auto contents = asset->contents & static_cast<int>(is_glass ? PHYSICS_CONTENTS_GLASS : PHYSICS_CONTENTS_SOLID);
			return {.contents = contents ? contents : asset->contents, .surfFlags = type << 19};
		}

		void convert_coll_surfs(const XModel* asset, target::XModel* new_asset, const std::vector<model_surface>& surfaces, const bool has_reticle,
			utils::memory::allocator& allocator)
		{
			if (new_asset->collLod < 0 || new_asset->collLod >= new_asset->numLods)
			{
				return;
			}

			const auto lists = get_rigid_lists(asset, surfaces, new_asset->collLod);
			const auto is_ordered = has_coll_surf_for_each_list(asset, lists);
			new_asset->collSurfs = allocator.allocate_array<target::XModelCollSurf_s>(lists.size() + 1);
			for (auto i = 0u; i < lists.size(); i++)
			{
				if (!lists[i].drawn)
				{
					continue;
				}

				const auto source = is_ordered ? asset->collSurfs[i] : find_coll_surf(asset, lists[i].material);
				auto& surf = new_asset->collSurfs[new_asset->numCollSurfs++]; // one for each rigid list (0x14052FD60)
				std::memcpy(&surf.bounds, &lists[i].bounds, sizeof(surf.bounds));
				surf.boneIdx = lists[i].bone;
				surf.contents = source.contents;
				surf.surfFlags = static_cast<int>(convert_surface_flags(source.surfFlags));
			}

			new_asset->numCollSurfs += has_reticle && !new_asset->collLod ? 1 : 0;
		}

		int get_drawn_count(const std::vector<model_surface>& surfaces, const int first, const int count)
		{
			return static_cast<int>(std::count_if(surfaces.begin() + first, surfaces.begin() + first + count, is_drawn));
		}

		unsigned short* make_inv_high_mip_radius(const XModel* asset, const std::vector<model_surface>& surfaces, const std::optional<int> reticle_index,
			utils::memory::allocator& allocator)
		{
			const auto inv_radius = half_float::float_to_half(asset->radius > 0.0f ? 1.0f / asset->radius : 1.0f);
			const auto values = allocator.allocate_array<unsigned short>(surfaces.size() + 1);
			auto count = 0;
			for (auto i = 0u; i < surfaces.size(); i++)
			{
				if (reticle_index && count == *reticle_index)
				{
					values[count++] = inv_radius;
				}

				if (is_drawn(surfaces[i]))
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

		bool has_reactive_motion(const Material* material)
		{
			const auto* asset = find_native_techset(material);
			return asset && techset::native::has_reactive_motion(asset);
		}

		bool has_techset(const Material* material)
		{
			const auto* asset = find_material(material)->techniqueSet;
			return asset && asset->name;
		}

		xsurface::surface_kind get_surface_kind(const Material* material, const bool is_native, const techset::native::usage usage)
		{
			if (!is_native)
			{
				return has_techset(material) && material::has_h1_techset(material->name) ? xsurface::surface_kind::stock : xsurface::surface_kind::removed;
			}

			if (usage != techset::native::usage::static_model)
			{
				return xsurface::surface_kind::native_dynamic;
			}

			return has_reactive_motion(material) ? xsurface::surface_kind::native_reactive : xsurface::surface_kind::native_static;
		}

		std::vector<model_surface> get_surfaces(const XModel* asset, const techset::native::usage usage)
		{
			const auto lod_count = get_lod_count(asset);
			std::vector<model_surface> surfaces(get_surf_count(asset, lod_count), {xsurface::surface_kind::stock, "$default"});
			for (auto i = 0; asset->materialHandles && i < lod_count; i++)
			{
				const auto& lod = asset->lodInfo[i];
				for (auto j = lod.surfIndex; j < lod.surfIndex + lod.numsurfs; j++)
				{
					if (const auto* material = asset->materialHandles[j])
					{
						const auto used = material::use(material, usage);
						surfaces[j] = {get_surface_kind(material, used.native, usage), used.name};
					}
				}

				const auto drawn_count = get_drawn_count(surfaces, lod.surfIndex, lod.numsurfs);
				for (auto j = lod.surfIndex; j < lod.surfIndex + lod.numsurfs; j++)
				{
					if (!drawn_count)
					{
						surfaces[j].kind = xsurface::surface_kind::stock;
					}
					else if (!is_drawn(surfaces[j]))
					{
						ZONETOOL_WARNING("XModel \"%s\": surface %d with material \"%s\" has no H1 techset and is removed", asset->name, j, asset->materialHandles[j]->name);
					}
				}
			}

			return surfaces;
		}

		bool has_native_surfaces_only(const std::vector<model_surface>& surfaces)
		{
			return std::none_of(surfaces.begin(), surfaces.end(), [](const model_surface& surface)
			{
				return surface.kind == xsurface::surface_kind::stock;
			});
		}

		std::vector<std::string> dump_lod_surfs(const XModel* asset, const std::string& suffix, const std::vector<model_surface>& surfaces,
			const target::XSurface* reticle)
		{
			std::vector<std::string> names;
			auto vertex_lighting_index = 0u;
			for (auto i = 0; i < get_lod_count(asset); i++)
			{
				const auto& lod = asset->lodInfo[i];
				const auto* surfs = lod.modelSurfs;
				std::vector<xsurface::surface_kind> kinds(surfs->numsurfs, xsurface::surface_kind::stock);
				for (auto j = 0; j < std::min<int>(lod.numsurfs, surfs->numsurfs); j++)
				{
					kinds[j] = surfaces[lod.surfIndex + j].kind;
				}

				names.emplace_back(xsurface::dump(surfs, suffix, vertex_lighting_index, kinds, i == 0 ? reticle : nullptr));
				for (auto j = 0; j < surfs->numsurfs; j++)
				{
					vertex_lighting_index += kinds[j] != xsurface::surface_kind::removed ? surfs->surfs[j].vertCount : 0;
				}

				vertex_lighting_index += i == 0 && reticle ? reticle->vertCount : 0;
			}

			return names;
		}

		target::XSurface* make_reticle_surface(const int bone, const float* center, const float half_size, utils::memory::allocator& allocator)
		{
			const float corners[4][2]{{-half_size, -half_size}, {-half_size, half_size}, {half_size, half_size}, {half_size, -half_size}};

			auto* surface = allocator.allocate<target::XSurface>();
			surface->vertCount = 4;
			surface->triCount = 2;
			surface->verts0.packedVerts0 = allocator.allocate_array<target::GfxPackedVertex>(4);
			surface->unknown0 = allocator.allocate_array<target::UnknownXSurface0>(4);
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

		bool can_convert(const XModel* asset)
		{
			const auto bone_count = asset->numBones + asset->numClientBones;
			const auto lod_count = get_lod_count(asset);
			if (bone_count > std::numeric_limits<unsigned char>::max() || !lod_count)
			{
				ZONETOOL_WARNING("XModel \"%s\" has too many bones (%d) or surfaces (%d)", asset->name, bone_count, asset->numsurfs);
				return false;
			}

			for (auto i = 0; i < lod_count; i++)
			{
				const auto* surfs = asset->lodInfo[i].modelSurfs;
				if (!surfs || !surfs->surfs)
				{
					ZONETOOL_WARNING("XModel \"%s\" has lod %d surfs that are not loaded", asset->name, i);
					return false;
				}
			}

			if (lod_count < asset->numLods)
			{
				ZONETOOL_WARNING("XModel \"%s\" keeps %d of %d lods, H1 allows 255 surfaces (%d)", asset->name, lod_count, asset->numLods, asset->numsurfs);
			}

			return true;
		}

		target::XModel* convert(const XModel* asset, const std::string& suffix, const std::vector<model_surface>& surfaces,
			const std::vector<std::string>& surfs_names, const target::XSurface* reticle, const char* reticle_material, utils::memory::allocator& allocator)
		{
			const auto lod_count = get_lod_count(asset);
			const auto new_asset = allocator.allocate<target::XModel>();
			new_asset->name = allocator.duplicate_string(asset->name + suffix);
			new_asset->numBones = static_cast<unsigned char>(asset->numBones + asset->numClientBones);
			new_asset->numRootBones = asset->numRootBones;
			new_asset->numsurfs = static_cast<unsigned char>(get_drawn_count(surfaces, 0, static_cast<int>(surfaces.size())) + (reticle ? 1 : 0));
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

			const auto lod0_count = get_drawn_count(surfaces, 0, asset->lodInfo[0].numsurfs);
			std::vector<target::Material*> materials;
			for (const auto& surface : surfaces)
			{
				if (is_drawn(surface))
				{
					materials.push_back(make_stub<target::Material>(allocator.duplicate_string(surface.material), allocator));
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
				new_lod.numsurfs = static_cast<unsigned short>(get_drawn_count(surfaces, lod.surfIndex, lod.numsurfs));
				new_lod.surfIndex = static_cast<unsigned short>(surf_index);
				std::memcpy(new_lod.partBits, lod.partBits, sizeof(new_lod.partBits));
				if (i == 0 && reticle)
				{
					new_lod.numsurfs++;
				}

				surf_index += new_lod.numsurfs;
				new_lod.modelSurfs = make_stub<target::XModelSurfs>(allocator.duplicate_string(surfs_names[i]), allocator);
			}

			new_asset->lodInfo[lod_count - 1].dist = asset->lodInfo[asset->numLods - 1].dist; // cull distance (XModelGetLodForDist 0x140531FF0)
			new_asset->numLods = static_cast<char>(lod_count);
			new_asset->collLod = static_cast<char>(asset->collLod >= lod_count && asset->collLod < asset->numLods ? lod_count - 1 : asset->collLod);
			new_asset->flags = convert_flags(asset->flags);
			convert_coll_surfs(asset, new_asset, surfaces, reticle, allocator);
			new_asset->contents = asset->contents;
			new_asset->boneInfo = reinterpret_cast<target::XBoneInfo*>(asset->boneInfo);
			new_asset->radius = asset->radius;
			std::memcpy(&new_asset->bounds, &asset->bounds, sizeof(new_asset->bounds));
			new_asset->invHighMipRadius = make_inv_high_mip_radius(asset, surfaces, reticle ? std::optional(lod0_count) : std::nullopt, allocator);
			new_asset->memUsage = asset->memUsage;

			return new_asset;
		}

		queued_model* queue(const XModel* asset)
		{
			if (const auto entry = queue_indices.find(asset->name); entry != queue_indices.end())
			{
				return &queued_models[entry->second];
			}

			if (!can_convert(asset))
			{
				return nullptr;
			}

			queue_indices.emplace(asset->name, queued_models.size());
			return &queued_models.emplace_back(queued_model{.asset = asset});
		}

		std::unordered_set<std::string> get_level_models()
		{
			std::unordered_set<std::string> names;
			if (const auto* strings = static_cast<const NetConstStrings*>(db_find_asset(ASSET_TYPE_NET_CONST_STRINGS, "ncs_mdl_level")))
			{
				for (auto i = 0u; i < strings->entryCount; i++)
				{
					names.emplace(strings->stringList[i]);
				}
			}

			return names;
		}

		void write(const XModel* asset, const std::string& suffix, const std::vector<model_surface>& surfaces, const std::optional<reticle_surface>& reticle)
		{
			utils::memory::allocator allocator;
			const auto drawn_count = get_drawn_count(surfaces, 0, static_cast<int>(surfaces.size()));
			const auto* extra_surface = reticle ? make_model_reticle_surface(asset, *reticle, drawn_count, allocator) : nullptr;
			const auto surfs_names = dump_lod_surfs(asset, suffix, surfaces, extra_surface);
			auto* converted = convert(asset, suffix, surfaces, surfs_names, extra_surface, extra_surface ? reticle->material.data() : nullptr, allocator);
			target::xmodel::dump(converted);
			add_csv_row("xmodel", converted->name);
		}
	}

	const Material* find_material(const Material* material)
	{
		const auto* loaded = material ? static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, material->name)) : nullptr;
		return loaded ? loaded : material;
	}

	const MaterialTechniqueSet* find_native_techset(const Material* material)
	{
		const auto* loaded = find_material(material);
		const auto* asset = loaded ? loaded->techniqueSet : nullptr;
		return asset && asset->name && techset::native::is_supported(asset) ? asset : nullptr;
	}

	void dump(XModel* asset, const reticle_surface* reticle)
	{
		if (auto* model = queue(asset); model && reticle)
		{
			model->reticle = *reticle;
		}
	}

	void dump_used(const std::string& name, const reticle_surface* reticle)
	{
		if (dumped_reticles.contains(name))
		{
			return;
		}

		const auto asset = static_cast<XModel*>(db_find_asset(ASSET_TYPE_XMODEL, name));
		if (!asset)
		{
			ZONETOOL_WARNING("XModel \"%s\" is not loaded", name.data());
			return;
		}

		dump(asset, reticle);
		if (auto* model = queue(asset))
		{
			model->is_dynamic = true;
		}
	}

	std::optional<std::string> dump_static(const XModel* asset)
	{
		auto* model = queue(asset);
		if (!model)
		{
			return std::nullopt;
		}

		if (!model->is_static)
		{
			model->is_static = true;
			model->static_surfaces = get_surfaces(asset, techset::native::usage::static_model);
		}

		if (has_native_surfaces_only(model->static_surfaces))
		{
			return asset->name + static_suffix;
		}

		model->is_dynamic = true;
		return std::nullopt;
	}

	void use_in_world(const XModel* asset)
	{
		if (auto* model = queue(asset))
		{
			model->is_world = true;
		}
	}

	std::uint32_t add_reactive_probe_tuples(const XModel* asset)
	{
		auto last_tuple = 0u;
		for (auto i = 0; asset->materialHandles && i < get_lod_count(asset); i++)
		{
			const auto& lod = asset->lodInfo[i];
			const auto* surfs = lod.modelSurfs;
			for (auto j = 0; surfs && surfs->surfs && j < std::min<int>(lod.numsurfs, surfs->numsurfs); j++)
			{
				if (!has_reactive_motion(asset->materialHandles[lod.surfIndex + j]))
				{
					continue;
				}

				for (auto vertex = 0; vertex < surfs->surfs[j].vertCount; vertex++)
				{
					last_tuple = std::max(last_tuple, xsurface::add_vertex_probe_tuple(surfs->surfs[j], vertex));
				}
			}
		}

		return last_tuple;
	}

	std::unordered_set<std::string> get_dynamic_models()
	{
		auto names = get_level_models();
		for (const auto& model : queued_models)
		{
			if (model.is_dynamic)
			{
				names.emplace(model.asset->name);
			}
		}

		return names;
	}

	bool is_dumped(const std::string& name)
	{
		return queue_indices.contains(name) || dumped_reticles.contains(name);
	}

	void finish()
	{
		const auto dynamic_models = get_dynamic_models();
		for (const auto& model : queued_models)
		{
			const auto has_static_variant = model.is_static && has_native_surfaces_only(model.static_surfaces);
			if (has_static_variant)
			{
				write(model.asset, static_suffix, model.static_surfaces, std::nullopt);
			}

			if ((!has_static_variant && !model.is_world) || dynamic_models.contains(model.asset->name))
			{
				write(model.asset, {}, get_surfaces(model.asset, techset::native::usage::dynamic_model), model.reticle);
			}
		}

		queued_models.clear();
		queue_indices.clear();
	}

	void dump_reticle(const std::string& name, const scr_string_t bone_name, const std::string& material, const float half_size, const float lod_dist)
	{
		if (!dumped_reticles.insert(name).second)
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
