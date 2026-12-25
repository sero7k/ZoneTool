#include <std_include.hpp>

#include "../include.hpp"
#include "gfxworld.hpp"
#include "comworld.hpp"
#include "gfximage.hpp"
#include "material.hpp"
#include "techset.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"
#include "gfxworld/light_grid.hpp"
#include "gfxworld/vertex_ranges.hpp"
#include "gfxworld/world_models.hpp"
#include "map_data/map_data.hpp"
#include "map_data/texture.hpp"
#include "material/decal_order.hpp"

#include <h1/assets/gfxworld.hpp>

#include <utils/umbra/tome.hpp>

#include <bit>

namespace zonetool::iw7::converter::h1::gfxworld
{
	namespace
	{
		namespace target = zonetool::h1;

		constexpr std::size_t transient_zone_count = 32;

		enum surface_range
		{
			range_lit_opaque,
			range_lit_opaque_sss,
			range_lit_decal,
			range_lit_trans,
			range_shadow_caster,
			range_emissive,
			range_count,
		};

		struct world_vert_format
		{
			std::uint8_t stride;
			std::uint8_t uv_count;
			std::uint8_t rot_count;
		};

		constexpr world_vert_format world_vert_formats[] =
		{
			{  0,0,0}, {  8,1,0}, { 12,1,0}, { 16,1,0}, { 12,1,1}, { 16,1,1}, { 20,1,1}, { 16,2,0},
			{ 20,2,0}, { 24,2,0}, { 28,2,0}, { 20,2,1}, { 24,2,1}, { 28,2,1}, { 32,2,1}, { 24,2,2},
			{ 28,2,2}, { 32,2,2}, { 36,2,2}, { 24,3,0}, { 28,3,0}, { 32,3,0}, { 36,3,0}, { 40,3,0},
			{ 28,3,1}, { 32,3,1}, { 36,3,1}, { 40,3,1}, { 44,3,1}, { 32,3,2}, { 36,3,2}, { 40,3,2},
			{ 44,3,2}, { 48,3,2}, { 36,3,3}, { 40,3,3}, { 44,3,3}, { 48,3,3}, { 52,3,3}, { 36,4,0},
			{ 40,4,0}, { 44,4,0}, { 48,4,0}, { 52,4,0}, { 60,4,0}, { 40,4,1}, { 44,4,1}, { 48,4,1},
			{ 52,4,1}, { 56,4,1}, { 64,4,1}, { 44,4,2}, { 48,4,2}, { 52,4,2}, { 56,4,2}, { 60,4,2},
			{ 68,4,2}, { 48,4,3}, { 52,4,3}, { 56,4,3}, { 60,4,3}, { 64,4,3}, { 72,4,3}, { 52,4,4},
			{ 56,4,4}, { 60,4,4}, { 64,4,4}, { 68,4,4}, { 76,4,4}, { 44,5,0}, { 48,5,0}, { 52,5,0},
			{ 56,5,0}, { 60,5,0}, { 68,5,0}, { 72,5,0}, { 48,5,1}, { 52,5,1}, { 56,5,1}, { 60,5,1},
			{ 64,5,1}, { 72,5,1}, { 76,5,1}, { 52,5,2}, { 56,5,2}, { 60,5,2}, { 64,5,2}, { 68,5,2},
			{ 76,5,2}, { 80,5,2}, { 56,5,3}, { 60,5,3}, { 64,5,3}, { 68,5,3}, { 72,5,3}, { 80,5,3},
			{ 84,5,3}, { 60,5,4}, { 64,5,4}, { 68,5,4}, { 72,5,4}, { 76,5,4}, { 84,5,4}, { 88,5,4},
			{ 52,6,0}, { 56,6,0}, { 60,6,0}, { 64,6,0}, { 68,6,0}, { 76,6,0}, { 80,6,0}, { 84,6,0},
			{ 56,6,1}, { 60,6,1}, { 64,6,1}, { 68,6,1}, { 72,6,1}, { 80,6,1}, { 84,6,1}, { 88,6,1},
			{ 60,6,2}, { 64,6,2}, { 68,6,2}, { 72,6,2}, { 76,6,2}, { 84,6,2}, { 88,6,2}, { 92,6,2},
			{ 64,6,3}, { 68,6,3}, { 72,6,3}, { 76,6,3}, { 80,6,3}, { 88,6,3}, { 92,6,3}, { 96,6,3},
			{ 68,6,4}, { 72,6,4}, { 76,6,4}, { 80,6,4}, { 84,6,4}, { 92,6,4}, { 96,6,4}, {100,6,4},
			{ 60,7,0}, { 64,7,0}, { 68,7,0}, { 72,7,0}, { 76,7,0}, { 84,7,0}, { 88,7,0}, { 92,7,0},
			{ 96,7,0}, { 64,7,1}, { 68,7,1}, { 72,7,1}, { 76,7,1}, { 80,7,1}, { 88,7,1}, { 92,7,1},
			{ 96,7,1}, {100,7,1}, { 68,7,2}, { 72,7,2}, { 76,7,2}, { 80,7,2}, { 84,7,2}, { 92,7,2},
			{ 96,7,2}, {100,7,2}, {104,7,2}, { 72,7,3}, { 76,7,3}, { 80,7,3}, { 84,7,3}, { 88,7,3},
			{ 96,7,3}, {100,7,3}, {104,7,3}, {108,7,3}, { 76,7,4}, { 80,7,4}, { 84,7,4}, { 88,7,4},
			{ 92,7,4}, {100,7,4}, {104,7,4}, {108,7,4}, {112,7,4}, { 68,8,0}, { 72,8,0}, { 76,8,0},
			{ 80,8,0}, { 84,8,0}, { 92,8,0}, { 96,8,0}, {100,8,0}, {104,8,0}, { 72,8,1}, { 76,8,1},
			{ 80,8,1}, { 84,8,1}, { 88,8,1}, { 96,8,1}, {100,8,1}, {104,8,1}, {108,8,1}, { 76,8,2},
			{ 80,8,2}, { 84,8,2}, { 88,8,2}, { 92,8,2}, {100,8,2}, {104,8,2}, {108,8,2}, {112,8,2},
			{ 80,8,3}, { 84,8,3}, { 88,8,3}, { 92,8,3}, { 96,8,3}, {104,8,3}, {108,8,3}, {112,8,3},
			{116,8,3}, { 84,8,4}, { 88,8,4}, { 92,8,4}, { 96,8,4}, {100,8,4}, {108,8,4}, {112,8,4},
			{116,8,4}, {120,8,4},
		};

		constexpr std::array<float, 16> iw7_lod_scales{0.25f, 0.285714f, 0.333333f, 0.4f, 0.5f, 0.571429f, 0.666667f, 0.8f, 0.888889f, 1.0f,
			1.14286f, 1.33333f, 1.6f, 2.0f, 2.66667f, 4.0f};
		constexpr std::array<float, 16> h1_lod_scales{0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f, 1.0f, 1.125f, 1.25f, 1.5f, 1.75f, 2.0f,
			2.5f, 3.0f, 3.5f, 4.0f};

		GfxWorld* pending_world = nullptr;
		merged_world pending_merged_world{};
		std::vector<std::array<std::string, 2>> dumped_lightmaps;
		utils::memory::allocator merge_allocator;
		std::array<GfxWorldTransientZone*, transient_zone_count> loaded_transient_zones{};
		std::array<std::uint32_t, transient_zone_count> transient_vertex_base{};
		std::map<std::pair<const Material*, techset::native::usage>, material::used_material> world_materials;
		std::unordered_map<const XModel*, static_model> static_models;

		struct reflection_probe
		{
			float origin[3];
			unsigned int cube;
		};

		std::vector<reflection_probe> probes;

		template <typename To, typename From>
		To* retype(From* data)
		{
			static_assert(sizeof(To) == sizeof(From));
			return reinterpret_cast<To*>(data);
		}

		template <typename T>
		T* allocate_zeroed(utils::memory::allocator& allocator, const std::size_t count)
		{
			return count ? allocator.allocate_array<T>(count) : nullptr;
		}

		template <typename T>
		std::unordered_map<std::string, T*>& stubs()
		{
			static std::unordered_map<std::string, T*> stubs;
			return stubs;
		}

		void clear_stubs()
		{
			stubs<target::Material>().clear();
			stubs<target::XModel>().clear();
			stubs<target::GfxImage>().clear();
		}

		template <typename T>
		T* make_stub(const std::string& name, utils::memory::allocator& allocator)
		{
			auto& stub = stubs<T>()[name];
			if (!stub)
			{
				stub = allocator.allocate<T>();
				stub->name = allocator.duplicate_string(name);
			}

			return stub;
		}

		techset::native::usage get_surface_usage(const merged_world& source, const unsigned int surface)
		{
			return source.is_model_surface(surface) ? techset::native::usage::world_model : techset::native::usage::world;
		}

		const material::used_material& get_world_material(const Material* material, const techset::native::usage usage)
		{
			static const material::used_material missing{"$default", false};
			const auto used = world_materials.find({material, usage});
			return used != world_materials.end() ? used->second : missing;
		}

		const static_model& get_static_model(const XModel* model)
		{
			static const static_model missing{"void", false, false};
			const auto entry = static_models.find(model);
			return entry != static_models.end() ? entry->second : missing;
		}

		surface_range get_surface_range(const std::string& material)
		{
			const auto region = material::find_camera_region(material);
			if (!region)
			{
				return range_lit_opaque;
			}

			switch (*region)
			{
			case target::CAMERA_REGION_LIT_OPAQUE:
				return range_lit_opaque;
			case target::CAMERA_REGION_LIT_OPAQUE_SSS:
				return range_lit_opaque_sss;
			case target::CAMERA_REGION_LIT_DECAL:
				return range_lit_decal;
			case target::CAMERA_REGION_EMISSIVE:
				return range_emissive;
			case target::CAMERA_REGION_NONE:
				return range_shadow_caster;
			default:
				return range_lit_trans;
			}
		}

		std::array<GfxWorldTransientZone*, transient_zone_count> get_transient_zones(const GfxWorld* asset)
		{
			auto zones = std::to_array(asset->draw.transientZones);
			std::ranges::replace_if(zones, [](const GfxWorldTransientZone* zone)
			{
				return zone && !zone->vd.vertices;
			}, nullptr);
			return zones;
		}

		void convert_vertices(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::GfxWorldVertex) == sizeof(GfxWorldVertex));
			const auto zones = get_transient_zones(asset);
			for (auto i = 0u; i < transient_zone_count; i++)
			{
				transient_vertex_base[i] = world->draw.vertexCount;
				if (zones[i])
				{
					world->draw.vertexCount += zones[i]->vertexCount;
				}
			}

			world->draw.vd.vertices = allocate_zeroed<target::GfxWorldVertex>(allocator, world->draw.vertexCount);
			for (auto i = 0u; i < transient_zone_count; i++)
			{
				if (zones[i] && zones[i]->vd.vertices)
				{
					std::memcpy(world->draw.vd.vertices + transient_vertex_base[i], zones[i]->vd.vertices, zones[i]->vertexCount * sizeof(GfxWorldVertex));
				}
			}

			world->draw.indexCount = asset->draw.indexCount;
			world->draw.indices = asset->draw.indices;
		}

		class layer_data_builder
		{
		public:
			explicit layer_data_builder(const std::array<GfxWorldTransientZone*, transient_zone_count>& zones)
			{
				for (auto i = 0u; i < transient_zone_count; i++)
				{
					if (zones[i] && zones[i]->vld.data)
					{
						this->zone_offsets_[i] = static_cast<unsigned int>(this->data.size());
						this->data.insert(this->data.end(), zones[i]->vld.data, zones[i]->vld.data + zones[i]->vertexLayerDataSize);
					}
				}
			}

			unsigned int native_offset(const unsigned int zone, const GfxSurface& surface) const
			{
				return this->zone_offsets_[zone] + surface.tris.vertexLayerData;
			}

			unsigned int add(const GfxWorldTransientZone* zone, const GfxSurface& surface)
			{
				if (!zone || !zone->vld.data || !surface.material || !surface.material->techniqueSet || !surface.material->techniqueSet->name)
				{
					return 0;
				}

				const auto format_index = material::find_world_vert_format(surface.material->name);
				if (!format_index || format_index >= std::size(world_vert_formats))
				{
					return 0;
				}

				const auto& format = world_vert_formats[format_index];
				const auto layers = techset::get_world_layers(surface.material->techniqueSet->name);
				const auto uv_count = layers.layer_count > 1 ? layers.layer_count - 1u : 0u;
				const auto rot_count = layers.normal_count > 1 ? layers.normal_count - 1u : 0u;
				const auto source_stride = uv_count * 8u + rot_count * 4u;
				const auto source_offset = surface.tris.vertexLayerData;
				const auto vertex_count = surface.tris.vertexCount;
				if (source_offset + static_cast<std::size_t>(vertex_count) * source_stride > zone->vertexLayerDataSize)
				{
					this->overflow_surfaces++;
					return 0;
				}

				const layer_key key{zone, source_offset, vertex_count, format_index, source_stride};
				if (const auto cached = this->offsets_.find(key); cached != this->offsets_.end())
				{
					return cached->second;
				}

				const auto offset = static_cast<unsigned int>(this->data.size());
				this->data.resize(offset + static_cast<std::size_t>(vertex_count) * format.stride);
				for (auto vertex = 0u; vertex < vertex_count; vertex++)
				{
					const auto* source = zone->vld.data + source_offset + static_cast<std::size_t>(vertex) * source_stride;
					auto* dest = this->data.data() + offset + static_cast<std::size_t>(vertex) * format.stride;
					for (auto uv = 0u; uv < format.uv_count && uv < uv_count; uv++)
					{
						std::memcpy(dest + uv * 8u, source + uv * 8u, 8u);
					}

					for (auto rot = 0u; rot < format.rot_count; rot++)
					{
						std::uint32_t value = 0xFE7F7FFEu;
						if (rot < rot_count)
						{
							std::memcpy(&value, source + uv_count * 8u + rot * 4u, 4u);
						}

						std::memcpy(dest + format.uv_count * 8u + rot * 4u, &value, 4u);
					}
				}

				this->offsets_.emplace(key, offset);
				this->layered_surfaces++;
				return offset;
			}

			std::vector<unsigned char> data;
			unsigned int layered_surfaces{};
			unsigned int overflow_surfaces{};

		private:
			using layer_key = std::tuple<const GfxWorldTransientZone*, unsigned int, unsigned int, unsigned int, unsigned int>;
			std::map<layer_key, unsigned int> offsets_;
			std::array<unsigned int, transient_zone_count> zone_offsets_{};
		};

		float get_max_edge_length(const target::GfxWorld* world, const target::srfTriangles_t& surface)
		{
			auto max_length = 0.0f;
			const auto indices = world->draw.indices + surface.baseIndex;
			for (auto tri = 0u; tri < surface.triCount; tri++)
			{
				for (auto edge = 0u; edge < 3; edge++)
				{
					const auto a = surface.firstVertex + indices[tri * 3 + edge];
					const auto b = surface.firstVertex + indices[tri * 3 + (edge + 1) % 3];
					if (a >= world->draw.vertexCount || b >= world->draw.vertexCount)
					{
						continue;
					}

					const auto& pa = world->draw.vd.vertices[a].xyz;
					const auto& pb = world->draw.vd.vertices[b].xyz;
					max_length = std::max(max_length, std::hypot(pa[0] - pb[0], pa[1] - pb[1], pa[2] - pb[2]));
				}
			}

			return max_length;
		}

		std::uint16_t get_sun_light_env(const target::GfxWorld* world)
		{
			const auto* com_world = comworld::source_world();
			const auto has_sun = com_world && world->lastSunPrimaryLightIndex >= 1 && world->primaryLightCount > 1
				&& com_world->primaryLights[1].type == GFX_LIGHT_TYPE_DIR;
			return comworld::get_light_env(has_sun ? std::vector<std::uint16_t>{1} : std::vector<std::uint16_t>{});
		}

		unsigned char find_reflection_probe(const float* origin)
		{
			auto best = 0u;
			auto best_distance = std::numeric_limits<float>::max();
			for (auto i = 1u; i < probes.size(); i++)
			{
				const auto& probe = probes[i].origin;
				const auto distance = std::pow(probe[0] - origin[0], 2.0f) + std::pow(probe[1] - origin[1], 2.0f) + std::pow(probe[2] - origin[2], 2.0f);
				if (distance < best_distance)
				{
					best = i;
					best_distance = distance;
				}
			}

			return static_cast<unsigned char>(best);
		}

		unsigned char get_surface_probe(const material::used_material& used, const bool is_model_surface, const float* origin,
			std::unordered_map<std::string, unsigned char>& native_probes)
		{
			if (!used.native)
			{
				return find_reflection_probe(origin);
			}

			if (is_model_surface)
			{
				return 0; // no impact marks (0x1405E8990)
			}

			return native_probes.try_emplace(used.name, find_reflection_probe(origin)).first->second; // joins draws (0x14059DAA0)
		}

		unsigned char convert_surface_flags(const GfxWorld* asset, const unsigned char flags, const surface_range range)
		{
			if (!(flags & GFX_SURFACE_CASTS_SUN_SHADOW))
			{
				return 0;
			}

			if (range == range_lit_decal || range == range_lit_trans)
			{
				return target::GFX_SURFACE_CASTS_SUN_SHADOW; // partition bit sorts by distance (0x14059D5C0)
			}

			const auto partition_count = asset->dpvs.sunShadowOptCount;
			const auto partitions = (flags & GFX_SURFACE_SUN_SHADOW_OPT_MASK) >> 3;
			const auto in_partition = !partition_count || (partitions & ((1u << partition_count) - 1));
			return static_cast<unsigned char>(target::GFX_SURFACE_CASTS_SUN_SHADOW | (in_partition ? target::GFX_SURFACE_SUN_SHADOW_OPT_PARTITION_0 : 0));
		}

		void set_single_layer_mip_radius(const Material* material, target::GfxSurfaceBounds& bounds)
		{
			const auto* loaded = material ? static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, material->name)) : nullptr;
			if (loaded && loaded->layerCount > 1)
			{
				const auto count = std::min<std::size_t>(loaded->layerCount, std::size(bounds.invHighMipRadius));
				bounds.invHighMipRadius[0] = *std::min_element(bounds.invHighMipRadius, bounds.invHighMipRadius + count);
			}
		}

		void set_binormal_signs(target::GfxWorld* world, const target::srfTriangles_t& tris)
		{
			for (const auto index : std::span(world->draw.indices + tris.baseIndex, tris.triCount * 3u)) // vertexCount includes neighbours
			{
				if (tris.firstVertex + index < world->draw.vertexCount)
				{
					auto& vertex = world->draw.vd.vertices[tris.firstVertex + index];
					vertex.binormalSign = xsurface::get_binormal_sign(vertex.tangent.packed);
				}
			}
		}

		void set_surface_ranges(target::GfxWorldDpvsStatic& dpvs, const std::array<unsigned int, range_count>& range_sizes)
		{
			std::array<unsigned int*, range_count> begins
			{
				&dpvs.litOpaqueSurfsBegin, &dpvs.unkSurfsBegin, &dpvs.litDecalSurfsBegin,
				&dpvs.litTransSurfsBegin, &dpvs.shadowCasterSurfsBegin, &dpvs.emissiveSurfsBegin,
			};

			auto begin = 0u;
			for (auto range = 0u; range < range_count; range++)
			{
				*begins[range] = begin;
				begin += range_sizes[range];
				begins[range][1] = begin;
			}
		}

		std::vector<unsigned int> convert_surfaces(const merged_world& source, target::GfxWorld* world, const unsigned int lightmap_count,
			utils::memory::allocator& allocator)
		{
			const auto* asset = source.world;
			auto& dpvs = world->dpvs;
			const auto surfaces = asset->dpvs.surfaces;
			const auto bounds = asset->dpvs.surfacesBounds;
			const auto zones = get_transient_zones(asset);

			std::vector<surface_range> ranges(dpvs.staticSurfaceCount);
			std::array<unsigned int, range_count> range_sizes{};
			for (auto i = 0u; i < dpvs.staticSurfaceCount; i++)
			{
				ranges[i] = get_surface_range(get_world_material(surfaces[i].material, get_surface_usage(source, i)).name);
				range_sizes[ranges[i]]++;
			}

			std::vector<unsigned int> order(dpvs.staticSurfaceCount);
			std::iota(order.begin(), order.end(), 0u);
			std::stable_sort(order.begin(), order.end(), [&](const unsigned int a, const unsigned int b)
			{
				return ranges[a] < ranges[b];
			});

			std::vector<unsigned int> new_index(world->surfaceCount);
			std::iota(new_index.begin(), new_index.end(), 0u);
			for (auto i = 0u; i < order.size(); i++)
			{
				new_index[order[i]] = i;
			}

			auto native_surfaces = 0u;
			std::unordered_map<std::string, unsigned char> native_probes;
			const auto sun_env = get_sun_light_env(world);
			layer_data_builder layer_data(zones);
			dpvs.surfaces = allocator.allocate_array<target::GfxSurface>(world->surfaceCount);
			dpvs.surfacesBounds = allocator.allocate_array<target::GfxSurfaceBounds>(world->surfaceCount);
			for (auto i = 0u; i < world->surfaceCount; i++)
			{
				const auto& surface = surfaces[i];
				const auto zone = surface.transientZone < transient_zone_count ? surface.transientZone : 0u;
				const auto& used = get_world_material(surface.material, get_surface_usage(source, i));
				auto& new_surface = dpvs.surfaces[new_index[i]];
				new_surface.tris.vertexLayerData = used.native ? layer_data.native_offset(zone, surface) : layer_data.add(zones[zone], surface);
				new_surface.tris.firstVertex = transient_vertex_base[zone] + surface.tris.firstVertex;
				new_surface.tris.unk = -1;
				new_surface.tris.vertexCount = surface.tris.vertexCount;
				new_surface.tris.triCount = surface.tris.triCount;
				new_surface.tris.baseIndex = surface.tris.baseIndex;
				new_surface.tris.maxEdgeLength = get_max_edge_length(world, new_surface.tris);
				new_surface.material = make_stub<target::Material>(used.name, allocator);
				new_surface.laf.fields.lightmapIndex = surface.lightmapIndex < lightmap_count ? surface.lightmapIndex : 0x1F;
				new_surface.laf.fields.reflectionProbeIndex = get_surface_probe(used, source.is_model_surface(i), bounds[i].bounds.midPoint, native_probes);
				const auto is_unlit = surface.material && surface.material->techniqueSet && surface.material->techniqueSet->name
					&& std::string_view(surface.material->techniqueSet->name).find("_unlit_") != std::string_view::npos;
				new_surface.laf.fields.primaryLightEnvIndex = used.native || !is_unlit ? sun_env : 0;
				new_surface.laf.fields.flags = convert_surface_flags(asset, surface.flags, i < ranges.size() ? ranges[i] : range_lit_opaque);

				auto& new_bounds = dpvs.surfacesBounds[new_index[i]];
				new_bounds = std::bit_cast<target::GfxSurfaceBounds>(bounds[i]);
				if (used.native)
				{
					set_single_layer_mip_radius(surface.material, new_bounds);
					native_surfaces++;
				}
				else
				{
					set_binormal_signs(world, new_surface.tris);
				}
			}

			world->draw.vertexLayerDataSize = static_cast<unsigned int>(layer_data.data.size());
			world->draw.vld.data = allocate_zeroed<unsigned char>(allocator, layer_data.data.size());
			if (!layer_data.data.empty())
			{
				std::memcpy(world->draw.vld.data, layer_data.data.data(), layer_data.data.size());
			}

			set_surface_ranges(dpvs, range_sizes);

			dpvs.sortedSurfIndex = allocator.allocate_array<unsigned int>(dpvs.staticSurfaceCount);
			for (auto i = 0u; i < dpvs.staticSurfaceCount; i++)
			{
				dpvs.sortedSurfIndex[i] = new_index[asset->dpvs.sortedSurfIndex[i]];
			}

			ZONETOOL_INFO("GfxWorld surfaces: %u opaque, %u decal, %u trans, %u shadow caster, %u emissive, %u brush, %u of %u with native shaders",
				range_sizes[range_lit_opaque] + range_sizes[range_lit_opaque_sss], range_sizes[range_lit_decal], range_sizes[range_lit_trans],
				range_sizes[range_shadow_caster], range_sizes[range_emissive], world->surfaceCount - dpvs.staticSurfaceCount, native_surfaces, world->surfaceCount);
			ZONETOOL_INFO("GfxWorld vertex layer data: %u layered surfaces with stock shaders, %u surfaces out of range, %zu bytes",
				layer_data.layered_surfaces, layer_data.overflow_surfaces, layer_data.data.size());

			return new_index;
		}

		target::GfxShadowGeometry* convert_shadow_geometry(const GfxShadowGeometry* source, const unsigned int count,
			const std::vector<unsigned int>& new_index, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto geometry = retype<const target::GfxShadowGeometry>(source);
			const auto new_geometry = allocator.allocate_array<target::GfxShadowGeometry>(count);
			for (auto i = 0u; i < count; i++)
			{
				new_geometry[i] = geometry[i];
				new_geometry[i].sortedSurfIndex = allocate_zeroed<unsigned int>(allocator, geometry[i].surfaceCount);
				for (auto j = 0u; j < geometry[i].surfaceCount; j++)
				{
					new_geometry[i].sortedSurfIndex[j] = new_index[geometry[i].sortedSurfIndex[j]];
				}
			}

			return new_geometry;
		}

		target::GfxShadowGeometry* make_shadow_geometry(const target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			std::vector<unsigned short> sun_casters;
			for (auto i = 0u; i < world->dpvs.smodelCount; i++)
			{
				if (world->dpvs.smodelDrawInsts[i].sunShadowFlags)
				{
					sun_casters.emplace_back(static_cast<unsigned short>(i));
				}
			}

			const auto geometry = allocate_zeroed<target::GfxShadowGeometry>(allocator, world->primaryLightCount);
			for (auto light = 0u; light < world->primaryLightCount; light++)
			{
				if (light && light <= world->lastSunPrimaryLightIndex)
				{
					geometry[light].smodelCount = static_cast<unsigned short>(sun_casters.size());
					geometry[light].smodelIndex = allocate_zeroed<unsigned short>(allocator, sun_casters.size());
					std::ranges::copy(sun_casters, geometry[light].smodelIndex);
				}
				else if (world->shadowGeomOptimized)
				{
					geometry[light].smodelCount = world->shadowGeomOptimized[light].smodelCount; // the game adds the surfaces (0x1405D2D50)
					geometry[light].smodelIndex = world->shadowGeomOptimized[light].smodelIndex;
				}
			}

			return geometry;
		}

		std::uint16_t get_lod_scale_index(const unsigned short iw7_flags)
		{
			const auto scale = get_lod_scale(iw7_flags);
			const auto nearest = std::ranges::min_element(h1_lod_scales, {}, [&](const float value)
			{
				return std::abs(value - scale);
			});

			return static_cast<std::uint16_t>(nearest - h1_lod_scales.begin());
		}

		void set_native_lighting(const GfxWorld* asset, const unsigned int index, target::GfxWorldDpvsStatic& dpvs)
		{
			const auto& source = asset->dpvs.smodelDrawInsts[index];
			auto& inst = dpvs.smodelDrawInsts[index];
			inst.flags |= target::STATIC_MODEL_FLAG_LIGHTMAP_LIGHTING;
			if (source.model->numReactiveMotionParts && (source.flags & STATIC_MODEL_FLAG_REACTIVEMOTION))
			{
				inst.flags |= target::STATIC_MODEL_FLAG_REACTIVEMOTION;
				inst.reactiveMotionCullDist = inst.cullDist ? inst.cullDist : std::numeric_limits<std::uint16_t>::max();
				inst.reactiveMotionLOD = 6;
			}

			const auto probe_range = map_data::get_model_lighting(asset, index);
			auto& lighting = dpvs.smodelLightingInsts[index].modelLightmapInfo;
			lighting.scale[0] = static_cast<float>(probe_range.first_probe);
			lighting.scale[1] = static_cast<float>(probe_range.probe_count);
			lighting.offset[0] = 0.0f;
			lighting.offset[1] = 2.0f; // static model
			lighting.lightmapIndex = 0;
		}

		void set_stock_lighting(const GfxWorld* asset, const unsigned int index, target::GfxWorldDpvsStatic& dpvs)
		{
			const auto& source = asset->dpvs.smodelDrawInsts[index];
			auto& inst = dpvs.smodelDrawInsts[index];
			inst.flags |= target::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING;
			inst.reflectionProbeIndex = find_reflection_probe(asset->dpvs.smodelInsts[index].lightingOrigin);
			if (source.model && source.model->numReactiveMotionParts && (source.flags & STATIC_MODEL_FLAG_REACTIVEMOTION))
			{
				inst.flags |= target::STATIC_MODEL_FLAG_REACTIVEMOTION | target::STATIC_MODEL_FLAG_ANIMATED_VERTS;
				inst.reactiveMotionCullDist = inst.cullDist ? inst.cullDist : std::numeric_limits<std::uint16_t>::max();
				inst.reactiveMotionLOD = 6;
			}
		}

		void limit_marked_models(target::GfxWorldDpvsStatic& dpvs)
		{
			std::vector<std::pair<float, unsigned int>> marked_models;
			auto stock_count = 0u;
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				if (dpvs.smodelDrawInsts[i].flags & target::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING)
				{
					stock_count++;
				}
				else if (dpvs.smodelDrawInsts[i].flags & target::STATIC_MODEL_FLAG_ALLOW_FXMARK)
				{
					const auto& half_size = dpvs.smodelInsts[i].bounds.halfSize;
					marked_models.emplace_back(std::hypot(half_size[0], half_size[1], half_size[2]), i);
				}
			}

			const auto handle_count = 4096u; // sub_1405EEF40
			if (stock_count > handle_count)
			{
				ZONETOOL_WARNING("GfxWorld has %u static models with stock shaders, H1 can light %u in one view", stock_count, handle_count);
			}

			const auto mark_count = handle_count - std::min(stock_count, handle_count);
			if (marked_models.size() <= mark_count)
			{
				return;
			}

			std::ranges::sort(marked_models, std::greater{});
			for (auto i = mark_count; i < marked_models.size(); i++)
			{
				dpvs.smodelDrawInsts[marked_models[i].second].flags &= ~target::STATIC_MODEL_FLAG_ALLOW_FXMARK;
			}

			ZONETOOL_INFO("GfxWorld static models: impact marks only on the %u largest of %zu models", mark_count, marked_models.size());
		}

		void convert_static_models(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			auto& dpvs = world->dpvs;
			const auto sun_env = get_sun_light_env(world);
			std::unordered_set<std::string> missing_models;

			dpvs.smodelInsts = retype<target::GfxStaticModelInst>(asset->dpvs.smodelInsts);
			dpvs.smodelDrawInsts = allocate_zeroed<target::GfxStaticModelDrawInst>(allocator, dpvs.smodelCount);
			dpvs.smodelLightingInsts = allocate_zeroed<target::GfxStaticModelLighting>(allocator, dpvs.smodelCount);

			auto native_models = 0u;
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				const auto& inst = asset->dpvs.smodelDrawInsts[i];
				const auto& model = get_static_model(inst.model);
				if (!model.converted && missing_models.insert(model.name).second)
				{
					ZONETOOL_WARNING("static model %u: xmodel \"%s\" is not converted, h1 draws its default model", i, model.name.data());
				}

				auto& new_inst = dpvs.smodelDrawInsts[i];
				new_inst.placement = std::bit_cast<target::GfxPackedPlacement>(inst.placement);
				new_inst.model = make_stub<target::XModel>(model.name, allocator);
				new_inst.flags = static_cast<unsigned short>(get_lod_scale_index(inst.flags)
					| (inst.flags & (STATIC_MODEL_FLAG_NO_CAST_SHADOW | STATIC_MODEL_FLAG_ALLOW_FXMARK)));
				new_inst.cullDist = inst.cullDist;
				new_inst.staticModelId = static_cast<unsigned short>(i);
				new_inst.firstMtlSkinIndex = inst.firstMtlSkinIndex;
				new_inst.primaryLightEnvIndex = sun_env;
				const auto in_partition = !asset->dpvs.sunShadowOptCount || inst.sunShadowFlags;
				new_inst.sunShadowFlags = in_partition && !(inst.flags & STATIC_MODEL_FLAG_NO_CAST_SHADOW) ? 1 : 0;

				if (model.native)
				{
					set_native_lighting(asset, i, dpvs);
					native_models++;
				}
				else
				{
					set_stock_lighting(asset, i, dpvs);
				}
			}

			limit_marked_models(dpvs);
			dpvs.lodData = allocator.allocate_array<unsigned int>(dpvs.smodelCount + 1);
			std::iota(dpvs.lodData + 1, dpvs.lodData + dpvs.smodelCount + 1, 0u); // umbra smodel id -> index (0x14009BF08)
			ZONETOOL_INFO("GfxWorld static models: %u of %u with native shaders", native_models, dpvs.smodelCount);
		}

		void allocate_vis_data(target::GfxWorldDpvsStatic& dpvs, utils::memory::allocator& allocator)
		{
			const auto smodel_words = dpvs.smodelVisDataCount;
			const auto surface_words = dpvs.surfaceVisDataCount;

			for (auto& data : dpvs.smodelVisData) data = allocate_zeroed<unsigned int>(allocator, smodel_words);
			for (auto& data : dpvs.smodelUnknownVisData) data = allocate_zeroed<unsigned int>(allocator, smodel_words);
			for (auto& data : dpvs.surfaceVisData) data = allocate_zeroed<unsigned int>(allocator, surface_words);
			for (auto& data : dpvs.surfaceUnknownVisData) data = allocate_zeroed<unsigned int>(allocator, surface_words);
			for (auto& data : dpvs.smodelUmbraVisData) data = allocate_zeroed<unsigned int>(allocator, smodel_words + 1);
			for (auto& data : dpvs.surfaceUmbraVisData) data = allocate_zeroed<unsigned int>(allocator, surface_words);

			dpvs.unknownSModelVisData1 = allocate_zeroed<unsigned int>(allocator, smodel_words); // 1.4 0x1405AB020
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				const auto& inst = dpvs.smodelDrawInsts[i];
				if ((inst.flags & target::STATIC_MODEL_FLAG_REACTIVEMOTION) && inst.reactiveMotionLOD)
				{
					dpvs.unknownSModelVisData1[i >> 5] |= 0x80000000u >> (i & 31);
				}
			}

			dpvs.unknownSModelVisData2 = allocate_zeroed<unsigned int>(allocator, 2 * smodel_words);
			dpvs.tessellationCutoffVisData = allocate_zeroed<unsigned int>(allocator, surface_words);
			dpvs.surfaceCastsSunShadow = allocate_zeroed<unsigned int>(allocator, surface_words);
			dpvs.surfaceCastsSunShadowOpt = allocate_zeroed<unsigned int>(allocator, dpvs.sunShadowOptCount * dpvs.sunSurfVisDataCount);
			dpvs.surfaceDeptAndSurf = allocate_zeroed<target::GfxDepthAndSurf>(allocator, dpvs.staticSurfaceCount);

			const auto constant_buffer = allocator.allocate<char>();
			dpvs.constantBuffersLit = allocate_zeroed<target::GfxWorldDpvsVoid>(allocator, dpvs.smodelCount);
			dpvs.constantBuffersAmbient = allocate_zeroed<target::GfxWorldDpvsVoid>(allocator, dpvs.smodelCount);
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				dpvs.constantBuffersLit[i] = constant_buffer;
				dpvs.constantBuffersAmbient[i] = constant_buffer;
			}
		}

		std::vector<unsigned int> convert_dpvs(const merged_world& source, target::GfxWorld* world, const unsigned int lightmap_count, utils::memory::allocator& allocator)
		{
			const auto* asset = source.world;
			auto& dpvs = world->dpvs;
			dpvs.smodelCount = asset->dpvs.smodelCount;
			dpvs.staticSurfaceCount = asset->dpvs.staticSurfaceCount;
			dpvs.smodelVisDataCount = asset->dpvs.smodelVisDataCount;
			dpvs.surfaceVisDataCount = asset->dpvs.surfaceVisDataCount;
			dpvs.sunShadowOptCount = 1;
			dpvs.sunSurfVisDataCount = (dpvs.surfaceVisDataCount + 31) & ~31u;

			const auto new_index = convert_surfaces(source, world, lightmap_count, allocator);
			join_vertex_ranges(world, allocator);
			world->shadowGeomOptimized = convert_shadow_geometry(asset->shadowGeomOptimized, world->primaryLightCount, new_index, allocator);

			convert_static_models(asset, world, allocator);
			world->shadowGeom = make_shadow_geometry(world, allocator);

			allocate_vis_data(dpvs, allocator);
			dpvs.surfaceMaterials = allocate_zeroed<target::GfxDrawSurf>(allocator, world->surfaceCount);
			return new_index;
		}

		void add_reflection_probes(const GfxWorld* asset)
		{
			const auto& data = asset->draw.reflectionProbeData;
			probes.clear();
			for (auto i = 0u; i < data.reflectionProbeCount && probes.size() < 254; i++)
			{
				const auto& probe = data.reflectionProbes[i];
				if (!probe.probeInstances || !probe.probeInstanceCount || probe.probeInstances[0] >= data.reflectionProbeInstanceCount)
				{
					continue;
				}

				reflection_probe new_probe{};
				std::memcpy(new_probe.origin, probe.origin, sizeof(new_probe.origin));
				new_probe.cube = data.reflectionProbeInstances[probe.probeInstances[0]].probeImageIndex;
				probes.push_back(new_probe);
			}

			float center[3]{};
			if (!probes.empty())
			{
				for (const auto& probe : probes)
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						center[axis] += probe.origin[axis] / static_cast<float>(probes.size());
					}
				}
			}
			else
			{
				std::memcpy(center, asset->bounds.midPoint, sizeof(center));
			}

			auto center_probe = probes.empty() ? reflection_probe{} : probes[0];
			for (const auto& probe : probes)
			{
				const auto distance = [&](const reflection_probe& value)
				{
					return std::pow(value.origin[0] - center[0], 2.0f) + std::pow(value.origin[1] - center[1], 2.0f) + std::pow(value.origin[2] - center[2], 2.0f);
				};

				if (distance(probe) < distance(center_probe))
				{
					center_probe = probe;
				}
			}

			probes.insert(probes.begin(), center_probe);
		}

		void fill_missing_probe_mips(DirectX::ScratchImage& image)
		{
			const auto& metadata = image.GetMetadata();
			for (auto face = 0u; face < 6; face++)
			{
				for (auto mip = 1u; mip < metadata.mipLevels; mip++)
				{
					const auto* level = image.GetImage(mip, face, 0);
					auto* pixels = reinterpret_cast<float*>(level->pixels);
					auto max_val = 0.0f;
					for (auto i = 0u; i < level->width * level->height; i++)
					{
						max_val = std::max({max_val, pixels[i * 4], pixels[i * 4 + 1], pixels[i * 4 + 2]});
					}

					if (max_val > 1e-6f)
					{
						continue;
					}

					const auto* prev = image.GetImage(mip - 1, face, 0);
					const auto* src = reinterpret_cast<const float*>(prev->pixels);
					for (auto y = 0u; y < level->height; y++)
					{
						for (auto x = 0u; x < level->width; x++)
						{
							float sum[3]{};
							auto count = 0u;
							for (auto dy = 0u; dy < 2 && y * 2 + dy < prev->height; dy++)
							{
								for (auto dx = 0u; dx < 2 && x * 2 + dx < prev->width; dx++)
								{
									const auto* s = src + ((y * 2 + dy) * prev->width + (x * 2 + dx)) * 4;
									for (auto c = 0; c < 3; c++) sum[c] += s[c];
									count++;
								}
							}

							auto* dst = pixels + (y * level->width + x) * 4;
							const auto inv = count ? 1.0f / static_cast<float>(count) : 0.0f;
							for (auto c = 0; c < 3; c++) dst[c] = sum[c] * inv;
							dst[3] = 1.0f;
						}
					}
				}
			}
		}

		void normalize_reflection_probe(DirectX::ScratchImage& image)
		{
			const auto& metadata = image.GetMetadata();
			for (auto face = 0u; face < 6; face++)
			{
				for (auto mip = 0u; mip < metadata.mipLevels; mip++)
				{
					const auto* level = image.GetImage(mip, face, 0);
					auto* pixels = reinterpret_cast<float*>(level->pixels);
					for (auto i = 0u; i < level->width * level->height; i++)
					{
						for (auto c = 0; c < 3; c++)
						{
							pixels[i * 4 + c] = std::clamp(pixels[i * 4 + c], 0.0f, 32.0f);
						}
					}
				}
			}

			auto luminance = 0.0;
			auto texels = 0u;
			for (auto face = 0u; face < 6; face++)
			{
				const auto* pixels = reinterpret_cast<const float*>(image.GetImage(0, face, 0)->pixels);
				for (auto i = 0u; i < metadata.width * metadata.height; i++)
				{
					luminance += pixels[i * 4] * 0.299 + pixels[i * 4 + 1] * 0.587 + pixels[i * 4 + 2] * 0.114;
					texels++;
				}
			}

			if (luminance <= 0.0)
			{
				return;
			}

			const auto scale = static_cast<float>(0.38 * texels / luminance);
			for (auto face = 0u; face < 6; face++)
			{
				for (auto mip = 0u; mip < metadata.mipLevels; mip++)
				{
					const auto* level = image.GetImage(mip, face, 0);
					auto* pixels = reinterpret_cast<float*>(level->pixels);
					for (auto i = 0u; i < level->width * level->height; i++)
					{
						pixels[i * 4] *= scale;
						pixels[i * 4 + 1] *= scale;
						pixels[i * 4 + 2] *= scale;
					}
				}
			}
		}

		std::optional<std::string> dump_reflection_probe(const DirectX::ScratchImage& cubes, const unsigned int cube, const unsigned int index)
		{
			const auto& metadata = cubes.GetMetadata();
			if ((cube + 1) * 6 > metadata.arraySize)
			{
				return {};
			}

			DirectX::ScratchImage image;
			if (FAILED(image.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, metadata.width, metadata.height, 1, metadata.mipLevels)))
			{
				return {};
			}

			for (auto face = 0u; face < 6; face++)
			{
				for (auto mip = 0u; mip < metadata.mipLevels; mip++)
				{
					const auto* source = cubes.GetImage(mip, cube * 6 + face, 0);
					const auto* dest = image.GetImage(mip, face, 0);
					std::memcpy(dest->pixels, source->pixels, std::min(source->slicePitch, dest->slicePitch));
				}
			}

			fill_missing_probe_mips(image);
			normalize_reflection_probe(image);
			return gfximage::dump_chain(std::format("*reflection_probe{}", index), image, DXGI_FORMAT_R11G11B10_FLOAT, target::TS_FUNCTION,
				target::IMG_CATEGORY_AUTO_GENERATED);
		}

		void convert_reflection_probes(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			auto& draw = world->draw;
			const auto* array_image = asset->draw.reflectionProbeData.reflectionProbeArrayImage;
			const auto cubes = array_image ? gfximage::read_rgba(array_image) : std::nullopt;
			if (!cubes || probes.empty())
			{
				ZONETOOL_WARNING("GfxWorld \"%s\" has no readable reflection probes", asset->name);
				return;
			}

			draw.reflectionProbeCount = static_cast<unsigned int>(probes.size());
			draw.reflectionProbes = allocator.allocate_array<target::GfxImage*>(probes.size());
			draw.reflectionProbeOrigins = allocator.allocate_array<target::GfxReflectionProbe>(probes.size());
			draw.reflectionProbeTextures = allocator.allocate_array<target::GfxRawTexture>(probes.size());
			for (auto i = 0u; i < probes.size(); i++)
			{
				const auto name = dump_reflection_probe(*cubes, probes[i].cube, i);
				draw.reflectionProbes[i] = make_stub<target::GfxImage>(name.value_or("$black"), allocator);
				std::memcpy(draw.reflectionProbeOrigins[i].origin, probes[i].origin, sizeof(probes[i].origin));
			}

			ZONETOOL_INFO("GfxWorld reflection probes: %zu from %zu cubes", probes.size(), cubes->GetMetadata().arraySize / 6);
		}

		bool is_inside(const float* point, const Bounds& bounds)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				if (std::abs(point[axis] - bounds.midPoint[axis]) > bounds.halfSize[axis])
				{
					return false;
				}
			}

			return true;
		}

		void convert_cells(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::GfxPortal) == sizeof(GfxPortal));
			const auto zones = get_transient_zones(asset);
			const auto cell_count = static_cast<unsigned int>(world->dpvsPlanes.cellCount);
			world->cells = allocate_zeroed<target::GfxCell>(allocator, cell_count);
			world->aabbTreeCounts = allocate_zeroed<target::GfxCellTreeCount>(allocator, cell_count);
			world->aabbTrees = allocate_zeroed<target::GfxCellTree>(allocator, cell_count);
			for (auto i = 0u; i < cell_count; i++)
			{
				const auto& cell = asset->cells[i];
				auto& new_cell = world->cells[i];
				new_cell.bounds = std::bit_cast<target::Bounds>(cell.bounds);
				new_cell.portalCount = cell.portalCount;
				new_cell.portals = retype<target::GfxPortal>(cell.portals);

				std::vector<unsigned char> cell_probes;
				for (auto probe = 1u; probe < probes.size(); probe++)
				{
					if (is_inside(probes[probe].origin, cell.bounds))
					{
						cell_probes.push_back(static_cast<unsigned char>(probe));
					}
				}

				if (cell_probes.empty() && probes.size() > 1)
				{
					cell_probes.push_back(find_reflection_probe(cell.bounds.midPoint));
				}

				new_cell.reflectionProbeCount = static_cast<unsigned char>(std::min<std::size_t>(cell_probes.size(), 255));
				new_cell.reflectionProbes = allocate_zeroed<unsigned char>(allocator, new_cell.reflectionProbeCount);
				std::copy_n(cell_probes.begin(), new_cell.reflectionProbeCount, new_cell.reflectionProbes);

				const auto* info = asset->cellTransientInfos ? &asset->cellTransientInfos[i] : nullptr;
				const auto* zone = info && info->transientZone < transient_zone_count ? zones[info->transientZone] : nullptr;
				if (!zone || info->aabbTreeIndex >= zone->cellCount)
				{
					ZONETOOL_WARNING("GfxWorld \"%s\" cell %u has no aabb tree", asset->name, i);
					continue;
				}

				const auto tree_count = zone->aabbTreeCounts[info->aabbTreeIndex].aabbTreeCount;
				const auto* trees = zone->aabbTrees[info->aabbTreeIndex].aabbTree;
				world->aabbTreeCounts[i].aabbTreeCount = tree_count;
				world->aabbTrees[i].aabbTree = allocate_zeroed<target::GfxAabbTree>(allocator, tree_count);
				for (auto j = 0; j < tree_count; j++)
				{
					auto& tree = world->aabbTrees[i].aabbTree[j];
					tree.bounds = std::bit_cast<target::Bounds>(trees[j].bounds);
					tree.childrenOffset = trees[j].childrenOffset / static_cast<int>(sizeof(GfxAabbTree)) * static_cast<int>(sizeof(target::GfxAabbTree));
					tree.childCount = trees[j].childCount;
					tree.smodelIndexCount = trees[j].smodelIndexCount;
					tree.smodelIndexes = trees[j].smodelIndexes;
					tree.startSurfIndex = static_cast<int>(trees[j].startSurfIndex);
					tree.surfaceCount = trees[j].surfaceCount;
				}
			}
		}

		bool copy_lightmap_channels(const GfxImage* source, const DirectX::Image& dest, const unsigned int first_channel, const unsigned int channel_count)
		{
			const auto pixels = gfximage::read_rgba(source);
			if (!pixels)
			{
				return false;
			}

			const auto& image = *pixels->GetImage(0, 0, 0);
			for (auto y = 0u; y < dest.height; y++)
			{
				const auto* source_row = reinterpret_cast<const float*>(image.pixels + y * image.height / dest.height * image.rowPitch);
				auto* dest_row = dest.pixels + y * dest.rowPitch;
				for (auto x = 0u; x < dest.width; x++)
				{
					const auto* texel = source_row + x * image.width / dest.width * 4;
					for (auto channel = 0u; channel < channel_count; channel++)
					{
						dest_row[x * 4 + first_channel + channel] = static_cast<std::uint8_t>(std::lround(std::clamp(texel[channel], 0.0f, 1.0f) * 255.0f));
					}
				}
			}

			return true;
		}

		std::optional<std::string> convert_lightmap_primary(const GfxImage* sun_visibility, const GfxImage* direction)
		{
			DirectX::ScratchImage image;
			if (FAILED(image.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, direction->width, direction->height, 1, 1)))
			{
				return {};
			}

			std::memset(image.GetPixels(), 0xFF, image.GetPixelsSize());
			const auto& dest = *image.GetImage(0, 0, 0);
			if (!copy_lightmap_channels(sun_visibility, dest, 0, 1) || !copy_lightmap_channels(direction, dest, 1, 2))
			{
				return {};
			}

			return gfximage::dump_texture(sun_visibility->name, image, target::MAPTYPE_2D);
		}

		void dump_lightmaps(const GfxWorld* asset)
		{
			for (auto i = 0u; i < asset->draw.lightMapCount && i < 0x1F; i++)
			{
				const auto* lightmap = asset->draw.lightMaps[i];
				if (!lightmap || !lightmap->textures[0] || !lightmap->textures[1] || !lightmap->textures[2])
				{
					break;
				}

				const auto primary = convert_lightmap_primary(lightmap->textures[0], lightmap->textures[2]);
				const auto secondary = gfximage::dump_native(lightmap->textures[1]);
				if (!primary || !secondary)
				{
					ZONETOOL_WARNING("GfxWorld \"%s\" lightmap %u is not converted", asset->name, i);
					break;
				}

				dumped_lightmaps.push_back({*primary, *secondary});
			}

			if (dumped_lightmaps.empty())
			{
				return;
			}

			if (dumped_lightmaps.size() > 1)
			{
				ZONETOOL_WARNING("GfxWorld \"%s\" has %zu lightmaps, refractive surfaces use the first", asset->name, dumped_lightmaps.size());
			}

			map_data::register_texture("lightmapPrimary", dumped_lightmaps.front()[0], map_data::SAMPLER_LINEAR);
			map_data::register_texture("lightmapSecondary", dumped_lightmaps.front()[1], map_data::SAMPLER_LINEAR);
		}

		unsigned int convert_lightmaps(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			auto& draw = world->draw;
			std::vector<target::GfxLightmapArray> lightmaps;
			for (const auto& [primary, secondary] : dumped_lightmaps)
			{
				if (lightmaps.empty())
				{
					const auto* lightmap = asset->draw.lightMaps[0];
					draw.lightmapParameters.lightmapWidthPrimary = lightmap->textures[2]->width;
					draw.lightmapParameters.lightmapHeightPrimary = lightmap->textures[2]->height;
					draw.lightmapParameters.lightmapWidthSecondary = lightmap->textures[1]->width;
					draw.lightmapParameters.lightmapHeightSecondary = lightmap->textures[1]->height / 2;
					draw.lightmapParameters.lightmapModelUnitsPerTexel = 8;
				}

				lightmaps.push_back({make_stub<target::GfxImage>(primary, allocator), make_stub<target::GfxImage>(secondary, allocator)});
			}

			draw.lightmapCount = static_cast<int>(lightmaps.size());
			draw.lightmaps = allocate_zeroed<target::GfxLightmapArray>(allocator, lightmaps.size());
			std::ranges::copy(lightmaps, draw.lightmaps);
			draw.lightmapPrimaryTextures = allocate_zeroed<target::GfxRawTexture>(allocator, lightmaps.size());
			draw.lightmapSecondaryTextures = allocate_zeroed<target::GfxRawTexture>(allocator, lightmaps.size());
			ZONETOOL_INFO("GfxWorld lightmaps: %zu of %u", lightmaps.size(), asset->draw.lightMapCount);
			return static_cast<unsigned int>(lightmaps.size());
		}

		void convert_brush_models(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			world->modelCount = asset->modelCount;
			world->models = allocate_zeroed<target::GfxBrushModel>(allocator, world->modelCount);
			for (auto i = 0; i < world->modelCount; i++)
			{
				const auto& model = asset->models[i];
				auto& new_model = world->models[i];
				new_model.writable.bounds = std::bit_cast<target::Bounds>(model.writable.bounds);
				new_model.writable.quat[3] = 1.0f;
				new_model.bounds = std::bit_cast<target::Bounds>(model.bounds);
				new_model.radius = model.radius;
				new_model.startSurfIndex = model.startSurfIndex;
				new_model.surfaceCount = model.surfaceCount;
				new_model.mdaoVolumeIndex = -1;
			}
		}

		Bounds get_sky_bounds(const target::GfxWorld* world, const target::GfxSky& sky)
		{
			float mins[3]{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
			float maxs[3]{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
			for (auto i = 0; i < sky.skySurfCount; i++)
			{
				const auto sorted = static_cast<unsigned int>(sky.skyStartSurfs[i]);
				if (sorted >= world->dpvs.staticSurfaceCount)
				{
					continue;
				}

				const auto& bounds = world->dpvs.surfacesBounds[world->dpvs.sortedSurfIndex[sorted]].bounds;
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = std::min(mins[axis], bounds.midPoint[axis] - bounds.halfSize[axis]);
					maxs[axis] = std::max(maxs[axis], bounds.midPoint[axis] + bounds.halfSize[axis]);
				}
			}

			Bounds result{};
			for (auto axis = 0; axis < 3 && mins[axis] <= maxs[axis]; axis++)
			{
				result.midPoint[axis] = (mins[axis] + maxs[axis]) * 0.5f;
				result.halfSize[axis] = (maxs[axis] - mins[axis]) * 0.5f;
			}

			return result;
		}

		void convert_skies(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			world->skyCount = asset->skyCount;
			world->skies = allocate_zeroed<target::GfxSky>(allocator, world->skyCount);
			for (auto i = 0; i < world->skyCount; i++)
			{
				const auto& sky = asset->skies[i];
				auto& new_sky = world->skies[i];
				new_sky.skySurfCount = sky.skySurfCount;
				new_sky.skyStartSurfs = sky.skyStartSurfs;
				new_sky.skySamplerState = sky.skySamplerState;
				new_sky.bounds = std::bit_cast<target::Bounds>(get_sky_bounds(world, new_sky));
				if (sky.skyImage)
				{
					new_sky.skyImage = make_stub<target::GfxImage>(material::dump_sky_image(sky.skyImage).value_or(sky.skyImage->name), allocator);
				}
			}
		}

		void convert_materials(const GfxWorld* asset, target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			world->materialMemoryCount = asset->materialMemoryCount;
			world->materialMemory = allocate_zeroed<target::MaterialMemory>(allocator, world->materialMemoryCount);
			for (auto i = 0; i < world->materialMemoryCount; i++)
			{
				const auto& memory = asset->materialMemory[i];
				world->materialMemory[i].memory = memory.memory;
				if (memory.material)
				{
					world->materialMemory[i].material = make_stub<target::Material>(get_world_material(memory.material, techset::native::usage::world).name, allocator);
				}
			}

			const auto stub_material = [&](const Material* material) -> target::Material*
			{
				return material ? make_stub<target::Material>(material->name, allocator) : nullptr;
			};

			world->sun = std::bit_cast<target::sunflare_t>(asset->sun);
			world->sun.spriteMaterial = stub_material(asset->sun.spriteMaterial);
			world->sun.flareMaterial = stub_material(asset->sun.flareMaterial);

			if (asset->outdoorImage)
			{
				world->outdoorImage = make_stub<target::GfxImage>(gfximage::dump(asset->outdoorImage).value_or(asset->outdoorImage->name), allocator);
			}
		}

		void allocate_runtime_data(target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			const auto cell_count = static_cast<unsigned int>(world->dpvsPlanes.cellCount);
			const auto cell_words = (cell_count + 31) >> 5;
			const auto& client_counts = world->dpvsDyn.dynEntClientCount;
			const auto& word_counts = world->dpvsDyn.dynEntClientWordCount;
			const auto shadow_light_count = world->primaryLightCount - world->lastSunPrimaryLightIndex;

			world->dpvsPlanes.sceneEntCellBits = allocate_zeroed<unsigned int>(allocator, cell_count << 9);
			world->cellCasterBits = allocate_zeroed<unsigned int>(allocator, cell_count * cell_words);
			world->cellHasSunLitSurfsBits = allocate_zeroed<unsigned int>(allocator, cell_words);
			world->sceneDynModel = allocate_zeroed<target::GfxSceneDynModel>(allocator, client_counts[0]);
			world->sceneDynBrush = allocate_zeroed<target::GfxSceneDynBrush>(allocator, client_counts[1]);
			world->primaryLightEntityShadowVis = allocate_zeroed<unsigned int>(allocator, (shadow_light_count << 13) - 0x2000);
			world->primaryLightDynEntShadowVis[0] = allocate_zeroed<unsigned int>(allocator, client_counts[0] * (shadow_light_count - 1));
			world->primaryLightDynEntShadowVis[1] = allocate_zeroed<unsigned int>(allocator, client_counts[1] * (shadow_light_count - 1));
			world->nonSunPrimaryLightForModelDynEnt = allocate_zeroed<unsigned short>(allocator, client_counts[0]);

			for (auto client = 0u; client < 2; client++)
			{
				world->dpvsDyn.dynEntCellBits[client] = allocate_zeroed<unsigned int>(allocator, word_counts[client] * cell_count);
				for (auto& data : world->dpvsDyn.dynEntVisData[client])
				{
					data = allocate_zeroed<unsigned char>(allocator, 32 * word_counts[client]);
				}
			}
		}

		void disable_empty_light_grid_trees(target::GfxLightGrid& grid)
		{
			for (auto& tree : grid.tree)
			{
				if (tree.nodeCount)
				{
					continue;
				}

				for (auto axis = 0; axis < 3; axis++)
				{
					tree.coordMinGridSpace[axis] = 0x10000;
					tree.coordMaxGridSpace[axis] = 0;
				}
			}
		}

		void set_neutral_light_grid(target::GfxLightGrid& grid, const unsigned int last_sun_light, utils::memory::allocator& allocator)
		{
			constexpr unsigned short neutral_color[3]{0x4173, 0x41FE, 0x426E};
			for (auto i = 0u; i < std::size(grid.defaultLightGridColors.rgb); i++)
			{
				std::memcpy(grid.skyLightGridColors.rgb[i], neutral_color, sizeof(neutral_color));
				std::memcpy(grid.defaultLightGridColors.rgb[i], neutral_color, sizeof(neutral_color));
			}

			grid.lastSunPrimaryLightIndex = last_sun_light;
			grid.stageCount = 1;
			grid.stageLightingContrastGain = allocator.allocate<float>();
			*grid.stageLightingContrastGain = 0.3f;
		}

		bool is_finite(const float* v)
		{
			return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
		}

		std::optional<utils::umbra::tome_model> make_umbra_model(const target::GfxWorld* world, const target::srfTriangles_t& tris)
		{
			const auto& draw = world->draw;
			if (!tris.triCount || !tris.vertexCount || !draw.vd.vertices || !draw.indices
				|| tris.firstVertex + tris.vertexCount > draw.vertexCount || tris.baseIndex + tris.triCount * 3u > draw.indexCount)
			{
				return {};
			}

			utils::umbra::tome_model model;
			std::vector<int> remap(tris.vertexCount, -1);
			model.indices.reserve(tris.triCount * 3u);
			for (auto i = 0u; i < tris.triCount * 3u; i++)
			{
				const auto index = draw.indices[tris.baseIndex + i];
				if (index >= tris.vertexCount)
				{
					return {};
				}

				if (remap[index] == -1)
				{
					const auto* xyz = draw.vd.vertices[tris.firstVertex + index].xyz;
					if (!is_finite(xyz))
					{
						return {};
					}

					remap[index] = static_cast<int>(model.vertices.size() / 3);
					model.vertices.insert(model.vertices.end(), xyz, xyz + 3);
				}

				model.indices.push_back(static_cast<std::uint32_t>(remap[index]));
			}

			return model;
		}

		utils::umbra::scene_view_volume get_view_volume(const GfxWorld* asset)
		{
			const auto& probe_data = asset->lightGrid.probeData;
			utils::umbra::scene_view_volume result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				result.mins[axis] = std::numeric_limits<float>::max();
				result.maxs[axis] = -std::numeric_limits<float>::max();
			}

			for (auto i = 0u; probe_data.probePositions && i < probe_data.probeCount; i++)
			{
				const auto* origin = probe_data.probePositions[i].origin;
				if (!is_finite(origin))
				{
					continue;
				}

				for (auto axis = 0; axis < 3; axis++)
				{
					result.mins[axis] = std::min(result.mins[axis], origin[axis]);
					result.maxs[axis] = std::max(result.maxs[axis], origin[axis]);
				}
			}

			if (result.mins[0] > result.maxs[0])
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					result.mins[axis] = -262144.0f;
					result.maxs[axis] = 262144.0f;
				}
			}

			return result;
		}

		std::unordered_set<unsigned int> get_model_surfaces(const merged_world& source, const std::vector<unsigned int>& new_index)
		{
			const auto first = new_index.begin() + source.first_model_surface;
			return {first, first + source.model_surface_count};
		}

		void generate_umbra_tome(target::GfxWorld* world, const utils::umbra::scene_view_volume& view_volume,
			const std::unordered_set<unsigned int>& model_surfaces, utils::memory::allocator& allocator)
		{
			namespace umbra = utils::umbra;
			constexpr auto box_target = umbra::SCENE_OBJECT_TARGET | umbra::SCENE_OBJECT_VOLUME;

			const auto& dpvs = world->dpvs;
			if (umbra::find_generator().empty())
			{
				ZONETOOL_WARNING("umbra: umbra-tomegen.exe not found, GfxWorld \"%s\" has no tome", world->name);
				return;
			}

			umbra::tome_input input;
			input.name = world->baseName ? world->baseName : "world";

			input.view_volumes.push_back(view_volume);

			const float scene_mins[3]{-262144.0f, -262144.0f, -262144.0f};
			const float scene_maxs[3]{262144.0f, 262144.0f, 262144.0f};
			const auto view_box_model = input.add_box_model(scene_mins, scene_maxs);

			std::unordered_set<unsigned int> sky_surfaces;
			for (auto i = 0; i < world->skyCount; i++)
			{
				const auto& sky = world->skies[i];
				for (auto j = 0; j < sky.skySurfCount; j++)
				{
					sky_surfaces.insert(static_cast<unsigned int>(sky.skyStartSurfs[j]));
				}
			}

			const auto add_box = [&](const target::Bounds& bounds, const std::uint32_t user_id)
			{
				float mins[3]{}, maxs[3]{};
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = bounds.midPoint[axis] - bounds.halfSize[axis];
					maxs[axis] = bounds.midPoint[axis] + bounds.halfSize[axis];
				}

				const auto model = is_finite(mins) && is_finite(maxs) ? input.add_box_model(mins, maxs) : view_box_model;
				input.objects.push_back({model, user_id, box_target});
			};

			auto surfaces = 0u, occluders = 0u;
			for (auto sorted = 0u; sorted < dpvs.staticSurfaceCount; sorted++)
			{
				const auto surface_index = dpvs.sortedSurfIndex[sorted];
				const auto user_id = umbra::USER_ID_SURFACE | sorted;
				if (model_surfaces.contains(surface_index))
				{
					add_box(dpvs.surfacesBounds[surface_index].bounds, user_id);
					continue;
				}

				const auto& surface = dpvs.surfaces[surface_index];
				auto model = sky_surfaces.contains(sorted) ? std::nullopt : make_umbra_model(world, surface.tris);
				if (!model)
				{
					input.objects.push_back({view_box_model, user_id, box_target});
					continue;
				}

				input.models.emplace_back(std::move(*model));
				auto flags = static_cast<std::uint32_t>(umbra::SCENE_OBJECT_TARGET);
				if (surface.material && surface.material->name && material::is_occluder(surface.material->name))
				{
					flags |= umbra::SCENE_OBJECT_OCCLUDER;
					occluders++;
				}

				input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), user_id, flags});
				surfaces++;
			}

			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				add_box(dpvs.smodelInsts[i].bounds, umbra::USER_ID_SMODEL | (i + 1));
			}

			const auto log = [](const std::string& line)
			{
				ZONETOOL_INFO("umbra: %s", line.data());
			};

			umbra::tome_result result;
			for (auto attempt = 0; attempt < 2; attempt++)
			{
				if (!umbra::generate_tome(input, result, log))
				{
					ZONETOOL_WARNING("umbra: %s, GfxWorld \"%s\" has no tome", result.error.data(), world->name);
					return;
				}

				const auto ids = umbra::read_user_ids(result.data.data(), result.data.size());
				const std::unordered_set<std::uint32_t> present(ids.begin(), ids.end());
				std::vector<std::uint32_t> dropped;
				const umbra::tome_object* always_visible = nullptr;
				for (auto& object : input.objects)
				{
					if (!present.contains(object.user_id))
					{
						dropped.push_back(object.user_id);
						object.model = view_box_model;
						object.flags = box_target;
					}
					else if (object.model == view_box_model)
					{
						always_visible = &object;
					}
				}

				if (dropped.empty())
				{
					break;
				}

				ZONETOOL_WARNING("umbra: optimizer dropped %zu of %zu targets", dropped.size(), input.objects.size());
				if (always_visible && umbra::add_user_ids(result.data, dropped, always_visible->user_id))
				{
					umbra::inspect_tome(result.data.data(), result.data.size(), result.stats);
					ZONETOOL_INFO("umbra: added the dropped targets to an always visible object");
					break;
				}
				if (attempt)
				{
					ZONETOOL_WARNING("umbra: targets still missing after retry, GfxWorld \"%s\" has no tome", world->name);
					return;
				}
			}

			const auto& stats = result.stats;
			if (stats.version != 0x12 || stats.object_count <= 0)
			{
				ZONETOOL_WARNING("umbra: tome version 0x%X with %d objects is not usable in h1", stats.version, stats.object_count);
				return;
			}

			ZONETOOL_INFO("umbra: tome 0x%X, %u bytes, %d objects, %d tiles, %u cells, %u portals, %u surfaces (%u occluders), %zu model surfaces, %u smodels, "
				"view volume (%g %g %g) - (%g %g %g) in %.1fs", stats.version, stats.size, stats.object_count, stats.tile_count, stats.cell_count,
				stats.portal_count, surfaces, occluders, model_surfaces.size(), dpvs.smodelCount, view_volume.mins[0], view_volume.mins[1], view_volume.mins[2],
				view_volume.maxs[0], view_volume.maxs[1], view_volume.maxs[2], result.generation_seconds);

			world->umbraTomeSize = static_cast<unsigned int>(result.data.size());
			world->umbraTomeData = allocator.allocate_array<char>(result.data.size());
			std::memcpy(world->umbraTomeData, result.data.data(), result.data.size());
		}

		bool is_in_world(const target::Bounds& bounds)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				if (!(std::abs(bounds.midPoint[axis]) + bounds.halfSize[axis] <= 131072.0f))
				{
					return false;
				}
			}

			return true;
		}

		target::Bounds get_shadow_bounds(const target::GfxWorld* world)
		{
			std::vector<target::Bounds> casters; // depth range of the sun shadow maps (sub_14060F1E0)
			for (auto i = 0u; i < world->dpvs.staticSurfaceCount; i++)
			{
				if (world->dpvs.surfaces[i].laf.fields.flags & target::GFX_SURFACE_SUN_SHADOW_OPT_PARTITION_0)
				{
					casters.emplace_back(world->dpvs.surfacesBounds[i].bounds);
				}
			}

			for (auto i = 0u; i < world->dpvs.smodelCount; i++)
			{
				if (world->dpvs.smodelDrawInsts[i].sunShadowFlags)
				{
					casters.emplace_back(world->dpvs.smodelInsts[i].bounds);
				}
			}

			std::erase_if(casters, [](const target::Bounds& bounds)
			{
				return !is_in_world(bounds);
			});

			if (casters.empty())
			{
				return world->bounds;
			}

			target::Bounds result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				auto min = std::numeric_limits<float>::max();
				auto max = std::numeric_limits<float>::lowest();
				for (const auto& bounds : casters)
				{
					min = std::min(min, bounds.midPoint[axis] - bounds.halfSize[axis]);
					max = std::max(max, bounds.midPoint[axis] + bounds.halfSize[axis]);
				}

				result.midPoint[axis] = (min + max) * 0.5f;
				result.halfSize[axis] = (max - min) * 0.5f;
			}

			return result;
		}

		target::GfxWorld* convert(const merged_world& source, utils::memory::allocator& allocator)
		{
			auto* asset = source.world;
			const auto world = allocator.allocate<target::GfxWorld>();
			world->name = allocator.duplicate_string(convert_map_name(asset->name));
			world->baseName = allocator.duplicate_string(convert_map_name(asset->baseName));
			world->bspVersion = asset->bspVersion;
			world->planeCount = asset->planeCount;
			world->nodeCount = asset->nodeCount;
			world->surfaceCount = asset->surfaceCount;
			world->lastSunPrimaryLightIndex = asset->lastSunPrimaryLightIndex;
			world->primaryLightCount = asset->primaryLightCount;
			world->sortKeyLitDecal = 7;
			world->sortKeyEffectDecal = 43;
			world->sortKeyTopDecal = 17;
			world->sortKeyEffectAuto = 53;
			world->sortKeyDistortion = 48;
			world->sortKeyHair = 18;
			world->sortKeyEffectBlend = 33;

			world->dpvsPlanes.cellCount = asset->dpvsPlanes.cellCount;
			world->dpvsPlanes.planes = retype<target::cplane_s>(asset->dpvsPlanes.planes);
			world->dpvsPlanes.nodes = asset->dpvsPlanes.nodes;

			add_reflection_probes(asset);
			convert_reflection_probes(asset, world, allocator);
			convert_cells(asset, world, allocator);
			convert_vertices(asset, world, allocator);
			const auto lightmap_count = convert_lightmaps(asset, world, allocator);

			set_neutral_light_grid(world->lightGrid, world->lastSunPrimaryLightIndex, allocator);
			convert_brush_models(asset, world, allocator);
			world->bounds = std::bit_cast<target::Bounds>(asset->bounds);
			world->checksum = asset->checksum;
			convert_materials(asset, world, allocator);
			std::memcpy(world->outdoorLookupMatrix, asset->outdoorLookupMatrix, sizeof(world->outdoorLookupMatrix));
			world->lightRegion = retype<target::GfxLightRegion>(asset->lightRegion);

			const auto new_index = convert_dpvs(source, world, lightmap_count, allocator);
			convert_skies(asset, world, allocator);
			world->shadowBounds = get_shadow_bounds(world);
			convert_light_grid(asset, world, allocator);
			disable_empty_light_grid_trees(world->lightGrid);
			world->primaryLightEnvCount = comworld::get_light_env_count();
			allocate_runtime_data(world, allocator);
			generate_umbra_tome(world, get_view_volume(asset), get_model_surfaces(source, new_index), allocator);

			world->mapVtxChecksum = asset->mapVtxChecksum;
			if (asset->heroOnlyLightCount)
			{
				ZONETOOL_WARNING("GfxWorld \"%s\" has %u hero only lights that are not converted", asset->name, asset->heroOnlyLightCount);
			}

			world->fogTypesAllowed = target::FOG_NORMAL | target::FOG_DFOG;
			return world;
		}

		void add_static_model(const XModel* model)
		{
			if (!model || static_models.contains(model))
			{
				return;
			}

			const auto* loaded = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, model->name));
			const auto native_name = xmodel::dump_static(loaded ? loaded : model);
			static_models.emplace(model, static_model{native_name.value_or(model->name), native_name.has_value(), xmodel::is_dumped(model->name)});
		}

		void add_world_material(const Material* material, const techset::native::usage usage)
		{
			if (material && !world_materials.contains({material, usage}))
			{
				world_materials.emplace(std::pair(material, usage), material::use(material, usage));
			}
		}

		void add_loaded_transient_zones(GfxWorld* world)
		{
			for (auto i = 0u; i < transient_zone_count; i++)
			{
				if (loaded_transient_zones[i])
				{
					world->draw.transientZones[i] = loaded_transient_zones[i];
				}
			}
		}

		void add_com_world(const GfxWorld* world)
		{
			auto* com_world = static_cast<ComWorld*>(db_find_asset(ASSET_TYPE_COMWORLD, world->name));
			if (com_world && !comworld::source_world())
			{
				comworld::dump(com_world);
			}
		}

		void add_reactive_probe_tuples(const GfxWorld* world)
		{
			auto last_tuple = 0u;
			std::unordered_set<std::string_view> models;
			for (const auto& inst : std::span(world->dpvs.smodelDrawInsts, world->dpvs.smodelCount))
			{
				if (!inst.model || !models.emplace(inst.model->name).second)
				{
					continue;
				}

				if (const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, inst.model->name)))
				{
					last_tuple = std::max(last_tuple, xmodel::add_reactive_probe_tuples(model));
				}
			}

			if (last_tuple > std::numeric_limits<std::uint16_t>::max())
			{
				ZONETOOL_WARNING("GfxWorld \"%s\": the vertex color of models with reactive motion holds 65536 of %u probe tuples", world->name, last_tuple + 1);
			}
		}

		Material* use_scene_copy_request(utils::memory::allocator& allocator)
		{
			if (!material::has_refracting_effect())
			{
				return nullptr;
			}

			const auto used = material::use_scene_copy_request();
			auto* request = allocator.allocate<Material>();
			request->name = allocator.duplicate_string(used.name);
			world_materials.emplace(std::pair(request, techset::native::usage::world_model), used);
			return request;
		}

		void reference_world_assets(const merged_world& source)
		{
			const auto* world = source.world;
			for (auto i = 0u; i < world->dpvs.smodelCount; i++)
			{
				add_static_model(world->dpvs.smodelDrawInsts[i].model);
			}

			for (auto i = 0u; i < world->surfaceCount; i++)
			{
				add_world_material(world->dpvs.surfaces[i].material, get_surface_usage(source, i));
			}

			for (auto i = 0; i < world->materialMemoryCount; i++)
			{
				add_world_material(world->materialMemory[i].material, techset::native::usage::world);
			}

			for (const auto* material : {world->sun.spriteMaterial, world->sun.flareMaterial})
			{
				if (material)
				{
					material::dump_used(material->name);
				}
			}
		}
	}

	float get_lod_scale(const unsigned short iw7_flags)
	{
		return iw7_lod_scales[iw7_flags & STATIC_MODEL_FLAG_SCALE_MODIFIER_MASK];
	}

	void dump(GfxWorld* asset)
	{
		pending_world = asset;
	}

	void add_transient_zone(GfxWorldTransientZone* zone)
	{
		if (zone->transientZoneIndex >= transient_zone_count)
		{
			ZONETOOL_WARNING("GfxWorldTransientZone \"%s\" has no valid transient zone index", zone->name);
			return;
		}

		loaded_transient_zones[zone->transientZoneIndex] = zone;
	}

	void reference_assets()
	{
		if (pending_world)
		{
			add_loaded_transient_zones(pending_world);
			add_com_world(pending_world);
			map_data::build(pending_world, comworld::source_world());
			material::decal_order::build(pending_world);
			dump_lightmaps(pending_world);
			add_reactive_probe_tuples(pending_world); // 16 bit tuple index
			pending_merged_world = merge_static_models(pending_world, use_scene_copy_request(merge_allocator), merge_allocator);
			reference_world_assets(pending_merged_world);
		}

		xmodel::finish(); // queues materials
	}

	void finish()
	{
		if (!pending_world)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto world = convert(pending_merged_world, allocator);
		target::gfx_world::dump(world);
		add_csv_row("gfx_map", world->name);
		map_data::finish();
		material::decal_order::clear();
		clear_stubs();
		probes.clear();
		world_materials.clear();
		static_models.clear();
		pending_merged_world = {};
		dumped_lightmaps.clear();
		merge_allocator.clear();
		pending_world = nullptr;
		loaded_transient_zones = {};
	}
}
