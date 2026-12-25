#include <std_include.hpp>

#include <iw7_h1/include.hpp>
#include <iw7_h1/assets/gfxworld/light_grid.hpp>

#include "light_grid.hpp"
#include "surface_lights.hpp"
#include "../comworld.hpp"
#include "../effects/sprite_light.hpp"

#include <t7_iw7/assets/world_material.hpp>
#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/parallel.hpp>

namespace zonetool::t7::converter::h1::world_light
{
	namespace
	{
		namespace stage = zonetool::iw7::converter::h1::gfxworld;

		constexpr light_grid::palette_config palette_config{0, 0, 23};
		constexpr auto direction_count = light_grid::basis_dir_count;

		using direction_colors = std::array<vector3, direction_count>;
		using model_vertices = std::unordered_map<const XModel*, std::vector<model_vertex>>;

		const std::array<vector3, direction_count>& get_directions()
		{
			static const auto directions = []
			{
				std::array<vector3, direction_count> result;
				std::ranges::transform(light_grid::basis_dirs, result.begin(), [](const auto& direction) { return to_vector(direction); });
				return result;
			}();
			return directions;
		}

		light_grid::palette_sh to_palette(const direction_colors& colors)
		{
			float probe[light_grid::probe_sh_count];
			light_grid::palette_sh result{};
			light_grid::project_probe_sh(reinterpret_cast<const float(*)[3]>(colors.data()), probe);
			light_grid::probe_sh_to_palette(probe, result);
			return result;
		}

		light_grid::palette_sh sample_light(const target::ComWorld* world, const light_scene& scene, const std::span<const std::uint16_t> lights,
			const vector3& position)
		{
			direction_colors colors{};
			scene.diffuse(position, get_directions(), colors);
			for (const auto index : lights)
			{
				const auto to_light = normalize(to_vector(world->primaryLights[index].origin) - position);
				surface_lights::add_light(world, index, scene, position, to_light, get_directions(), colors);
			}

			return to_palette(colors);
		}

		bool is_similar(const light_grid::palette_sh& a, const light_grid::palette_sh& b)
		{
			const auto limit = 0.03f * std::max({a.coeffs[0][0], a.coeffs[0][1], a.coeffs[0][2]});
			for (auto i = 0u; i < std::size(a.coeffs); i++)
			{
				for (auto channel = 0u; channel < 3; channel++)
				{
					if (std::abs(a.coeffs[i][channel] - b.coeffs[i][channel]) > limit)
					{
						return false;
					}
				}
			}

			return true;
		}

		float get_light_reach(const std::uint16_t index, const target::ComPrimaryLight& light, const vector3& position)
		{
			const auto to_light = normalize(to_vector(light.origin) - position);
			return surface_lights::get_level(light, position, to_light) * get_luminance(to_vector(light.color)) * comworld::get_image_level(index, {position.x, position.y, position.z});
		}

		std::vector<std::uint16_t> find_lights(const target::ComWorld* com_world, const light_scene& scene, const vector3& position)
		{
			std::vector<std::pair<float, std::uint16_t>> order;
			for (std::uint16_t i = 2; com_world && i < com_world->primaryLightCount; i++)
			{
				const auto& light = com_world->primaryLights[i];
				if (light.type == target::GFX_LIGHT_TYPE_SPOT || light.type == target::GFX_LIGHT_TYPE_OMNI)
				{
					if (const auto reach = get_light_reach(i, light, position); reach > 0.0f)
					{
						order.emplace_back(reach, i);
					}
				}
			}

			std::ranges::sort(order, std::greater{});
			std::vector<std::uint16_t> result;
			const vector3 up{0.0f, 0.0f, 1.0f};
			if (scene.has_sun() && (scene.sees_sun(position, up) || scene.sees_sun(position + up * 32.0f, up)))
			{
				result.push_back(1);
			}

			for (const auto& light : order)
			{
				const auto& source = com_world->primaryLights[light.second];
				if (!surface_lights::is_shadowed(source, scene, position, normalize(to_vector(source.origin) - position)))
				{
					result.push_back(light.second);
				}
			}

			return result; // brightest first
		}

		voxel_light sample_voxel(const target::ComWorld* world, const light_scene& scene, const vector3& position)
		{
			auto lights = find_lights(world, scene, position);
			const auto count = std::min<std::size_t>(lights.size(), 4);
			voxel_light result{sample_light(world, scene, std::span(lights).subspan(count), position)};
			result.has_baked_lights = lights.size() > count;
			lights.resize(count);
			std::ranges::sort(lights);
			result.lights = std::move(lights);
			return result;
		}

		std::vector<model_vertex> read_vertices(const XModel* model)
		{
			std::vector<model_vertex> result;
			const auto meshes = iw7::xmodel::lod_meshes(model);
			if (!meshes.empty())
			{
				std::vector<std::array<float, 6>> vertices;
				iw7::xmodel_mesh::model_space_vertices(meshes.front().first, vertices);
				for (const auto& vertex : vertices)
				{
					result.push_back({to_vector(vertex.data()), normalize(to_vector(vertex.data() + 3))});
				}
			}

			return result;
		}

		vector3 rotate(const gfxworld::placed_model& model, const vector3& value)
		{
			return to_vector(model.axis[0]) * value.x + to_vector(model.axis[1]) * value.y + to_vector(model.axis[2]) * value.z;
		}

		template <typename Visit>
		void for_each_solid_triangle(const gfxworld::world_build& build, Visit&& visit)
		{
			for (const auto& surface : build.surfaces)
			{
				if (surface.is_sky || !iw7::world_material::model_blocks_sun(surface.source_material))
				{
					continue;
				}

				for (auto i = 0u; i + 2 < surface.indices.size(); i += 3)
				{
					visit(std::array{to_vector(surface.vertices[surface.indices[i]].xyz), to_vector(surface.vertices[surface.indices[i + 1]].xyz),
						to_vector(surface.vertices[surface.indices[i + 2]].xyz)});
				}
			}

			for (const auto& model : build.models)
			{
				const auto meshes = iw7::xmodel::lod_meshes(model.model);
				if (meshes.empty())
				{
					continue;
				}

				const auto& [mesh, materials] = meshes.back();
				for (auto i = 0u; i < materials.size(); i++)
				{
					if (!iw7::world_material::model_blocks_sun(materials[i]))
					{
						continue;
					}

					const auto corners = iw7::xmodel_mesh::placed_triangles(mesh, i, model.origin, model.axis, model.scale);
					for (auto first = std::size_t{}; first + 8 < corners.size(); first += 9)
					{
						visit(std::array{to_vector(&corners[first]), to_vector(&corners[first + 3]), to_vector(&corners[first + 6])});
					}
				}
			}
		}

		vector3 get_voxel_position(const std::array<int, 3>& voxel)
		{
			return {static_cast<float>(voxel[0] - 4096) * 32.0f, static_cast<float>(voxel[1] - 4096) * 32.0f, static_cast<float>(voxel[2] - 2048) * 64.0f};
		}

		std::vector<vector3> find_lit_blocks(const gfxworld::world_build& build, const light_scene& scene)
		{
			auto boxes = scene.get_detailed_boxes();
			for (auto& bounds : boxes)
			{
				bounds = {bounds.mins - vector3{128.0f, 128.0f, 128.0f}, bounds.maxs + vector3{128.0f, 128.0f, 128.0f}};
			}

			std::set<std::array<int, 3>> blocks;
			for_each_solid_triangle(build, [&](const std::array<vector3, 3>& corners)
			{
				const auto longest = std::max({length(corners[1] - corners[0]), length(corners[2] - corners[1]), length(corners[0] - corners[2])});
				const auto steps = std::max(1, static_cast<int>(std::ceil(longest / 64.0f)));
				for (auto i = 0; i <= steps; i++)
				{
					for (auto j = 0; i + j <= steps; j++)
					{
						const auto u = static_cast<float>(i) / static_cast<float>(steps);
						const auto v = static_cast<float>(j) / static_cast<float>(steps);
						const auto position = corners[0] + (corners[1] - corners[0]) * u + (corners[2] - corners[0]) * v;
						const auto is_detailed = boxes.empty() || std::ranges::any_of(boxes, [&](const box& bounds)
						{
							return zonetool::iw7::converter::h1::map_data::get_distance_to(bounds, position) == 0.0f;
						});

						if (is_detailed)
						{
							blocks.insert({static_cast<int>(std::floor(position.x / 128.0f)), static_cast<int>(std::floor(position.y / 128.0f)),
								static_cast<int>(std::floor(position.z / 128.0f))});
						}
					}
				}
			});

			std::vector<vector3> result;
			for (const auto& block : blocks)
			{
				result.push_back(vector3{static_cast<float>(block[0]), static_cast<float>(block[1]), static_cast<float>(block[2])} * 128.0f
					+ vector3{64.0f, 64.0f, 64.0f});
			}

			return result;
		}

		std::set<std::array<int, 3>> find_effect_voxels(const map_source& source)
		{
			auto places = effects::read_placements(source);
			std::ranges::move(effects::read_scene_placements(source), std::back_inserter(places));
			std::set<std::array<int, 3>> voxels;
			const auto add = [&](const vector3& position)
			{
				for (auto corner = 0; corner < 8; corner++) // the 8 that a lookup reads (0x14062EC30)
				{
					voxels.insert({static_cast<int>(std::floor(position.x / 32.0f)) + 4096 + (corner & 1),
						static_cast<int>(std::floor(position.y / 32.0f)) + 4096 + (corner >> 1 & 1),
						static_cast<int>(std::floor(position.z / 64.0f)) + 2048 + (corner >> 2)});
				}
			};

			for (const auto& place : places)
			{
				add({place.origin[0], place.origin[1], place.origin[2]});
				const auto* effect = iw7::find_asset<FxEffectDef>(ASSET_TYPE_FX, place.effect.data());
				const auto count = effect && effect->elemDefs ? effect->elemDefCountLooping + effect->elemDefCountOneShot + effect->elemDefCountEmission : 0;
				for (auto i = 0; i < count; i++)
				{
					const auto& elem = effect->elemDefs[i];
					if (!elem.visSamples || !elem.velSamples)
					{
						continue;
					}

					const auto path = effects::sample_sprite(&elem, place);
					for (auto k = std::size_t{}; k < path.size(); k++)
					{
						const auto end = to_vector(path[k].origin.data());
						const auto start = k ? to_vector(path[k - 1].origin.data()) : end;
						const auto steps = std::clamp(static_cast<int>(std::ceil(length(end - start) / 32.0f)), 1, 256);
						for (auto step = 1; step <= steps; step++)
						{
							add(start + (end - start) * (static_cast<float>(step) / static_cast<float>(steps)));
						}
					}
				}
			}

			return voxels;
		}

		void add_effect_voxels(const gfxworld::world_build& build, const light_scene& scene, light_palette& palette, std::vector<light_grid::grid_sample>& samples)
		{
			auto voxels = find_effect_voxels(build.source);
			std::erase_if(voxels, [](const std::array<int, 3>& voxel)
			{
				return std::ranges::min(voxel) < 0 || voxel[0] > 8191 || voxel[1] > 8191 || voxel[2] > 4095;
			});

			for (const auto& sample : samples)
			{
				voxels.erase({sample.grid_pos[0], sample.grid_pos[1], sample.grid_pos[2]});
			}

			const std::vector<std::array<int, 3>> places(voxels.begin(), voxels.end());
			std::vector<voxel_light> lights(places.size());
			const auto* com_world = comworld::get(build.source);
			iw7::parallel_for(static_cast<std::uint32_t>(places.size()), [&](const std::uint32_t index, std::uint32_t)
			{
				const auto position = get_voxel_position(places[index]);
				lights[index] = {sample_light(scene, position), find_lights(com_world, scene, position)};
			});

			auto last_color = 0u;
			for (auto i = std::size_t{}; i < places.size(); i++)
			{
				const std::array neighbors{last_color};
				last_color = palette.add(lights[i].color, neighbors);
				auto& sample = samples.emplace_back();
				std::ranges::transform(places[i], sample.grid_pos, [](const int value) { return static_cast<unsigned short>(value); });
				sample.value.color_index = last_color;
				sample.value.light_index = comworld::get_light_env(build.source, lights[i].lights);
			}

			ZONETOOL_INFO("light grid: %zu voxels for effects outside the play area", places.size());
		}

		std::vector<light_grid::grid_sample> sample_voxels(const gfxworld::world_build& build, const light_scene& scene, light_palette& palette)
		{
			auto blocks = find_lit_blocks(build, scene);
			if (blocks.empty())
			{
				return {};
			}

			std::vector<zonetool::iw7::GfxGpuLightGridProbePosition> positions(blocks.size());
			for (auto i = 0u; i < blocks.size(); i++)
			{
				std::memcpy(positions[i].origin, &blocks[i].x, sizeof(positions[i].origin));
			}

			zonetool::iw7::GfxLightGridProbeData covered{};
			covered.probeCount = static_cast<unsigned int>(positions.size());
			covered.probePositions = positions.data();
			const stage::voxel_grid grid(covered);
			stage::solid_cells cells(grid);
			for_each_solid_triangle(build, [&](const std::array<vector3, 3>& corners)
			{
				cells.add(corners);
			});

			const auto* com_world = comworld::get(build.source);
			const auto width = grid.count()[0];
			const auto layer_size = static_cast<std::size_t>(width) * grid.count()[1];
			std::vector<unsigned int> colors(layer_size);
			std::vector<light_grid::grid_sample> samples;
			auto cut_voxels = 0u;
			for (auto z = 0; z < grid.count()[2]; z++)
			{
				std::vector<std::optional<voxel_light>> layer(layer_size);
				iw7::parallel_for(static_cast<std::uint32_t>(grid.count()[1]), [&](const std::uint32_t row, std::uint32_t)
				{
					for (auto x = 0; x < width; x++)
					{
						const std::array voxel{x, static_cast<int>(row), z};
						if (grid.has_near_probe(voxel))
						{
							const auto position = grid.get_position(voxel);
							layer[static_cast<std::size_t>(row) * width + x] = sample_voxel(com_world, scene, position);
						}
					}
				});

				const auto lower_colors = std::exchange(colors, std::vector<unsigned int>(layer_size));
				for (auto i = 0; i < static_cast<int>(layer_size); i++)
				{
					if (!layer[i])
					{
						continue;
					}

					const std::array voxel{i % width, i / width, z};
					const std::array neighbors{voxel[0] ? colors[i - 1] : 0, voxel[1] ? colors[i - width] : 0, lower_colors[i]};
					colors[i] = palette.add(layer[i]->color, neighbors);

					cut_voxels += layer[i]->has_baked_lights;
					auto& sample = samples.emplace_back();
					std::ranges::transform(grid.get_coordinates(voxel), sample.grid_pos, [](const int value) { return static_cast<unsigned short>(value); });
					sample.value.color_index = colors[i];
					sample.value.light_index = comworld::get_light_env(build.source, layer[i]->lights);
					sample.value.trace_low = cells.has_solid(voxel, -1, 1);
					sample.value.trace_high = cells.has_solid(voxel, -3, 0);
				}
			}

			if (cut_voxels)
			{
				ZONETOOL_WARNING("light grid: %u of %zu voxels see more than 4 lights, the weakest are baked without shadows of moving objects", cut_voxels, samples.size());
			}

			return samples;
		}

		void light_model(const target::ComWorld* world, gfxworld::placed_model& model, const std::vector<model_vertex>& vertices, const light_scene& scene,
			light_grid::palette_sh& color)
		{
			direction_colors sum{};
			std::array<float, direction_count> weights{};
			auto lit = 0u;
			auto facing_sun = 0u;
			const auto count = std::min<std::size_t>(vertices.size(), 24);
			for (auto i = 0u; i < count; i++)
			{
				const auto& vertex = vertices[i * vertices.size() / count];
				const auto normal = normalize(rotate(model, vertex.normal));
				const auto position = to_vector(model.origin) + rotate(model, vertex.position) * model.scale;
				direction_colors light{};
				scene.diffuse(position, get_directions(), light);
				for (const auto index : model.baked_lights)
				{
					surface_lights::add_light(world, index, scene, position, normal, get_directions(), light);
				}

				for (auto k = 0u; k < direction_count; k++)
				{
					const auto facing = std::max(dot(normal, get_directions()[k]), 0.0f);
					const auto weight = facing * facing + 0.02f;
					sum[k] = sum[k] + light[k] * weight;
					weights[k] += weight;
				}

				if (scene.has_sun() && dot(normal, scene.sun_direction()) > 0.0f)
				{
					facing_sun++;
					lit += scene.sees_sun(position, normal);
				}
			}

			if (!count)
			{
				scene.diffuse(to_vector(model.lighting_origin), get_directions(), sum);
				weights.fill(1.0f);
				facing_sun = 1;
				lit = scene.sees_sun(to_vector(model.lighting_origin), {0.0f, 0.0f, 1.0f});
			}

			for (auto k = 0u; k < direction_count; k++)
			{
				sum[k] = sum[k] * (1.0f / weights[k]);
			}

			color = to_palette(sum);
			model.lighting.ambientLightingInfo.primaryLightWeight = !model.sees_sun ? model.light_visibility : facing_sun ? static_cast<float>(lit) / static_cast<float>(facing_sun) : 0.0f;
		}

		void light_models(gfxworld::world_build& build, const light_scene& scene, light_palette& palette)
		{
			model_vertices vertices;
			for (const auto& model : build.models)
			{
				if (!vertices.contains(model.model))
				{
					vertices.emplace(model.model, read_vertices(model.model));
				}
			}

			std::vector<light_grid::palette_sh> colors(build.models.size());
			iw7::parallel_for(static_cast<std::uint32_t>(build.models.size()), [&](const std::uint32_t index, std::uint32_t)
			{
				auto& model = build.models[index];
				light_model(comworld::get(build.source), model, vertices.at(model.model), scene, colors[index]);
			});

			for (auto i = 0u; i < build.models.size(); i++)
			{
				build.models[i].lighting_flags = target::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING | target::STATIC_MODEL_FLAG_ANIMATED_VERTS; // 0x1405EEDC0
				build.models[i].lighting.ambientLightingInfo.colorIndex = palette.add(colors[i]);
			}
		}

		light_grid::tree_data build_tree(const std::string& map, const std::vector<light_grid::grid_sample>& samples)
		{
			try
			{
				return light_grid::build_tree(samples, 7);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("GfxWorld \"%s\": %s, the light grid has no voxels", map.data(), e.what());
				return light_grid::build_tree({}, 7);
			}
		}

		void write_tree(const light_grid::tree_data& tree, target::GfxLightGridTree& result, utils::memory::allocator& allocator)
		{
			result.maxDepth = tree.max_depth;
			result.nodeCount = static_cast<int>(tree.node_table.size());
			result.leafCount = tree.leaf_count;
			std::ranges::copy(tree.coord_min_grid_space, result.coordMinGridSpace);
			std::ranges::copy(tree.coord_max_grid_space, result.coordMaxGridSpace);
			std::ranges::copy(tree.coord_half_size_grid_space, result.coordHalfSizeGridSpace);
			result.defaultColorIndexBitCount = tree.default_color_index_bit_count;
			result.defaultLightIndexBitCount = tree.default_light_index_bit_count;
			result.p_nodeTable = allocator.allocate_array<unsigned int>(tree.node_table.size());
			std::ranges::copy(tree.node_table, result.p_nodeTable);
			result.leafTableSize = static_cast<int>(tree.leaf_table.size());
			if (!tree.leaf_table.empty())
			{
				result.p_leafTable = allocator.allocate_array<unsigned char>(tree.leaf_table.size());
				std::ranges::copy(tree.leaf_table, result.p_leafTable);
			}
		}

		void set_default_colors(const light_grid::palette_sh& fallback, target::GfxLightGrid& grid)
		{
			float colors[direction_count][3];
			light_grid::evaluate(fallback, colors);
			for (auto direction = 0u; direction < direction_count; direction++)
			{
				for (auto channel = 0u; channel < 3; channel++)
				{
					grid.skyLightGridColors.rgb[direction][channel] = half_float::float_to_half(colors[direction][channel]);
					grid.defaultLightGridColors.rgb[direction][channel] = grid.skyLightGridColors.rgb[direction][channel];
				}
			}
		}

		light_grid::palette_sh get_fallback(const std::vector<light_grid::grid_sample>& samples, const gfxworld::world_build& build, const light_scene& scene)
		{
			box bounds;
			for (const auto& sample : samples)
			{
				bounds.add(get_voxel_position({sample.grid_pos[0], sample.grid_pos[1], sample.grid_pos[2]}));
			}

			const auto center = bounds.is_empty() ? to_vector(build.source.gfx_world->mins) : bounds.center();
			return sample_light(nullptr, scene, {}, {center.x, center.y, bounds.is_empty() ? center.z : bounds.maxs.z});
		}
	}

	unsigned int light_palette::add(const light_grid::palette_sh& light, const std::span<const unsigned int> neighbors)
	{
		for (const auto neighbor : neighbors)
		{
			if (neighbor && is_similar(light, this->entries_[neighbor - 1]))
			{
				return neighbor;
			}
		}

		this->entries_.emplace_back(light);
		return this->size();
	}

	unsigned int light_palette::size() const
	{
		return static_cast<unsigned int>(this->entries_.size());
	}

	void light_palette::write(const light_grid::palette_sh& fallback, target::GfxLightGrid& grid, utils::memory::allocator& allocator) const
	{
		std::vector<int> addresses;
		std::vector<unsigned char> stream;
		addresses.push_back(light_grid::encode_palette_entry(palette_config, fallback, stream));
		addresses.push_back(light_grid::encode_palette_entry(palette_config, fallback, stream)); // sky_color
		for (const auto& entry : this->entries_ | std::views::drop(sky_color))
		{
			addresses.push_back(light_grid::encode_palette_entry(palette_config, entry, stream));
		}

		addresses.push_back(light_grid::encode_palette_entry(palette_config, fallback, stream));

		grid.tableVersion = 1;
		grid.paletteVersion = 1;
		grid.rangeExponent8BitsEncoding = palette_config.range_exp_8bits;
		grid.rangeExponent12BitsEncoding = palette_config.range_exp_12bits;
		grid.rangeExponent16BitsEncoding = palette_config.range_exp_16bits;
		grid.missingGridColorIndex = this->size() + 1;
		grid.paletteEntryCount = static_cast<unsigned int>(addresses.size());
		grid.paletteEntryAddress = allocator.allocate_array<int>(addresses.size());
		std::ranges::copy(addresses, grid.paletteEntryAddress);
		grid.paletteBitstreamSize = static_cast<unsigned int>(stream.size());
		grid.paletteBitstream = allocator.allocate_array<unsigned char>(stream.size());
		std::ranges::copy(stream, grid.paletteBitstream);
	}

	void voxel_lighting::build(gfxworld::world_build& build, const light_scene& scene)
	{
		light_palette palette;
		light_models(build, scene, palette);
		auto samples = sample_voxels(build, scene, palette);
		const auto fallback = get_fallback(samples, build, scene);
		add_effect_voxels(build, scene, palette, samples);

		auto& grid = build.world->lightGrid;
		grid.stageCount = 1;
		grid.stageLightingContrastGain = build.allocator.allocate<float>();
		*grid.stageLightingContrastGain = 0.3f;
		for (auto i = 0u; i < std::size(grid.tree); i++)
		{
			grid.tree[i] = {};
			grid.tree[i].index = static_cast<unsigned char>(i);
			std::ranges::fill(grid.tree[i].coordMinGridSpace, 0x10000); // empty
		}

		if (!samples.empty())
		{
			write_tree(build_tree(build.source.map, samples), grid.tree[0], build.allocator);
		}

		palette.write(fallback, grid, build.allocator);
		set_default_colors(fallback, grid);
		ZONETOOL_INFO("light grid: %zu voxels, %u palette entries (%zu static models), %d leaf bytes, %u palette bytes", samples.size(), palette.size(),
			build.models.size(), grid.tree[0].leafTableSize, grid.paletteBitstreamSize);
	}
}
