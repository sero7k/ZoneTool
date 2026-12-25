#include <std_include.hpp>
#include "reflection_probes.hpp"
#include "probe_volumes.hpp"
#include "../gfxworld/surfaces.hpp"

#include <formats/light_grid.hpp>
#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/parallel.hpp>
#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_mesh.hpp>

namespace zonetool::t7::converter::h1::world_light
{
	namespace
	{
		namespace gfximage = zonetool::iw7::converter::h1::gfximage;

		constexpr auto cube_size = 128u;
		constexpr auto cube_levels = 8u;
		constexpr auto supersample = 4u;

		const GfxReflectionProbeArray& get_probe_array(const GfxWorld* world, const unsigned int volume)
		{
			return world->sunVolumes[volume].reflectionProbes[iw7::map::lighting_state()];
		}

		float get_blend_weight(const GfxConfig_ProbeBlend& blend, const vector3& position)
		{
			const auto offset = position - to_vector(blend.origin);
			const vector3 local{dot(offset, to_vector(blend.rotation[0])), dot(offset, to_vector(blend.rotation[1])), dot(offset, to_vector(blend.rotation[2]))};
			auto weight = 1.0f;
			if (blend.faceCount)
			{
				for (auto i = 0u; i < std::min<unsigned int>(blend.faceCount, std::size(blend.faces)); i++)
				{
					const auto distance = dot(local, to_vector(blend.faces[i])) - blend.faces[i][3] + (blend.negative ? 0.0f : blend.blends[i]);
					weight *= std::clamp(distance / std::max(blend.blends[i], 0.1f), 0.0f, 1.0f);
				}

				return weight;
			}

			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto value = get_axis(local, axis);
				weight *= std::clamp((blend.size_max[axis] + blend.blend_maxs[axis] - value) / std::max(blend.blend_maxs[axis], 0.01f), 0.0f, 1.0f);
				weight *= std::clamp((blend.size_min[axis] + blend.blend_mins[axis] + value) / std::max(blend.blend_mins[axis], 0.01f), 0.0f, 1.0f);
			}

			return weight;
		}

		float get_probe_weight(const GfxReflectionProbeArray& array, const GfxReflectionProbe& probe, const vector3& position)
		{
			auto added = 0.0f;
			auto kept = 1.0f;
			for (auto i = 0u; i < probe.numBlends; i++)
			{
				const auto& blend = array.blends[probe.firstBlend + i];
				const auto weight = get_blend_weight(blend, position);
				if (blend.negative)
				{
					kept *= 1.0f - weight;
				}
				else
				{
					added = std::max(added, weight);
				}
			}

			return added * kept * probe.exploderFade[0];
		}

		float get_volume(const GfxConfig_Probe& config)
		{
			auto volume = 1.0f;
			for (auto axis = 0u; axis < 3; axis++)
			{
				volume *= config.size_min[axis] + config.size_max[axis];
			}

			return volume;
		}

		float get_specular_limit(const float gloss)
		{
			const auto roughness = 1.0f - gloss;
			return std::max({1.26816f, 4.568405f * std::exp2(6.85741f - 10.0f * roughness),
				4.854045f * std::exp2(7.085f - 5.0f * roughness - 50.397625f * roughness * roughness)});
		}

		float get_mean_light(const light_scene& scene, const vector3& position)
		{
			std::array<vector3, light_grid::basis_dir_count> normals;
			std::array<vector3, light_grid::basis_dir_count> light{};
			std::ranges::transform(light_grid::basis_dirs, normals.begin(), [](const auto& direction) { return to_vector(direction); });
			scene.diffuse(position, normals, light);
			auto sum = 0.0f;
			for (const auto& value : light)
			{
				sum += get_luminance(value);
			}

			return sum / (static_cast<float>(light.size()) * iw7::map::bo3_light_scale);
		}

		using axis_light = std::array<vector3, 6>; // of the directions of the cube faces

		axis_light get_axis_light(const light_scene& scene, const vector3& position, const float mean_light)
		{
			static const std::array<vector3, 6> axes{vector3{1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -1.0f}};
			axis_light light{};
			scene.diffuse(position, axes, light);
			for (auto& value : light)
			{
				value = value * (1.0f / iw7::map::bo3_light_scale);
				value = {std::max(value.x, 0.1f * mean_light), std::max(value.y, 0.1f * mean_light), std::max(value.z, 0.1f * mean_light)};
			}

			return light;
		}

		vector3 get_light(const axis_light& light, const vector3& direction) // the joined shaders do the same
		{
			return light[direction.x < 0.0f ? 1 : 0] * (direction.x * direction.x) + light[direction.y < 0.0f ? 3 : 2] * (direction.y * direction.y)
				+ light[direction.z < 0.0f ? 5 : 4] * (direction.z * direction.z);
		}

		float get_box_reach(const GfxConfig_Probe& config, const vector3& direction) // 1 / distance from the probe to its box (546f6b1eda)
		{
			auto reach = 0.0f;
			for (const auto& plane : config.wldClipPlanes)
			{
				const auto normal = to_vector(plane);
				const auto height = std::abs(dot(normal, to_vector(config.origin)) - plane[3]);
				reach = std::max(reach, -dot(normal, direction) / std::max(height, 1.0f));
			}

			return reach;
		}

		vector3 get_texel_direction(const unsigned int face, const unsigned int index, const unsigned int size)
		{
			float direction[3];
			iw7::probe_lighting::face_direction(face, (static_cast<float>(index % size) + 0.5f) / static_cast<float>(size) * 2.0f - 1.0f,
				(static_cast<float>(index / size) + 0.5f) / static_cast<float>(size) * 2.0f - 1.0f, direction);
			return normalize(to_vector(direction));
		}

		vector3 filter_texel(const iw7::probe_lighting::probe_cube& cube, const float (*rotation)[3], const float level, const unsigned int face,
			const unsigned int x, const unsigned int y, const unsigned int size)
		{
			vector3 sum{};
			for (auto i = 0u; i < supersample * supersample; i++)
			{
				const auto s = (static_cast<float>(x) + (static_cast<float>(i % supersample) + 0.5f) / supersample) / static_cast<float>(size) * 2.0f - 1.0f;
				const auto t = (static_cast<float>(y) + (static_cast<float>(i / supersample) + 0.5f) / supersample) / static_cast<float>(size) * 2.0f - 1.0f;
				float raw_direction[3];
				iw7::probe_lighting::face_direction(face, s, t, raw_direction);
				auto direction = normalize(to_vector(raw_direction));
				if (rotation)
				{
					direction = {dot(direction, to_vector(rotation[0])), dot(direction, to_vector(rotation[1])), dot(direction, to_vector(rotation[2]))};
				}

				vector3 color;
				cube.sample(level, &direction.x, &color.x);
				sum = sum + color;
			}

			return sum * (1.0f / (supersample * supersample));
		}

		std::optional<DirectX::ScratchImage> convert_probe(const probe_source& source, const std::vector<std::uint8_t>& data, const GfxImage* cubes,
			const light_scene& scene)
		{
			const auto position = to_vector(source.probe->config.origin);
			const auto mean_light = std::max(get_mean_light(scene, position), 1e-4f);
			DirectX::ScratchImage image;
			if (FAILED(image.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, cube_size, cube_size, 1, cube_levels)))
			{
				return {};
			}

			const auto cube = iw7::probe_lighting::decode_probe_cube(cubes, data.data(), data.size(), source.index);
			const auto is_local = source.index != 0;
			const auto* rotation = is_local ? source.probe->config.rotation : nullptr;
			const auto exposure = source.probe->exposure;
			const auto axis_light = get_axis_light(scene, position, mean_light);
			for (auto level = 0u; level < cube_levels - 1; level++)
			{
				const auto gloss = std::clamp((1.0f - static_cast<float>(level) / 6.0f) * 16.0f / 17.0f, 0.0f, 1.0f); // H1 level 6 - 6 * gloss
				const auto source_level = 5.0f * (1.0f - gloss) + (is_local ? std::numbers::sqrt2_v<float> - 0.8448f : 0.0f);
				const auto scale = is_local ? exposure : std::lerp(mean_light, exposure, gloss);
				const auto limit_scale = get_specular_limit(gloss);
				const auto size = cube_size >> level;
				for (auto face = 0u; face < 6; face++)
				{
					auto* pixel = reinterpret_cast<float*>(image.GetImage(level, face, 0)->pixels);
					for (auto i = 0u; i < size * size; i++, pixel += 4)
					{
						const auto direction = get_texel_direction(face, i, size);
						const auto light = get_light(axis_light, direction);
						const auto limit = limit_scale * get_luminance(light);
						auto color = filter_texel(cube, rotation, source_level, face, i % size, i / size, size) * scale;
						if (is_local)
						{
							color = color * (limit / (limit + get_luminance(color)));
						}

						pixel[0] = std::clamp(color.x / light.x, 0.0f, 65024.0f); // H1 multiplies the cube with the baked light of this direction
						pixel[1] = std::clamp(color.y / light.y, 0.0f, 65024.0f);
						pixel[2] = std::clamp(color.z / light.z, 0.0f, 65024.0f);
						pixel[3] = is_local ? get_box_reach(source.probe->config, direction) : 0.0f;
					}
				}
			}

			for (auto face = 0u; face < axis_light.size(); face++) // H1 reads the levels 0 to 6 only
			{
				const auto value = axis_light[face] * iw7::map::bo3_light_scale;
				const std::array<float, 4> pixel{value.x, value.y, value.z, get_axis(position, face / 2)};
				std::memcpy(image.GetImage(cube_levels - 1, face, 0)->pixels, pixel.data(), sizeof(pixel));
			}

			return image;
		}

		std::vector<unsigned int> find_parts(const gfxworld::world_surface& surface) // of each triangle: a vertex of its connected part
		{
			std::vector<unsigned int> parent(surface.vertices.size());
			std::iota(parent.begin(), parent.end(), 0u);
			const auto find = [&](unsigned int vertex)
			{
				while (parent[vertex] != vertex)
				{
					vertex = parent[vertex] = parent[parent[vertex]];
				}

				return vertex;
			};

			std::map<std::array<float, 3>, unsigned int> places;
			for (auto i = 0u; i < surface.vertices.size(); i++)
			{
				const auto& xyz = surface.vertices[i].xyz;
				parent[find(i)] = find(places.try_emplace({xyz[0], xyz[1], xyz[2]}, i).first->second);
			}

			for (auto i = 0u; i + 2 < surface.indices.size(); i += 3)
			{
				parent[find(surface.indices[i + 1])] = find(surface.indices[i]);
				parent[find(surface.indices[i + 2])] = find(surface.indices[i]);
			}

			std::vector<unsigned int> parts;
			for (auto i = 0u; i + 2 < surface.indices.size(); i += 3)
			{
				parts.push_back(find(surface.indices[i]));
			}

			return parts;
		}

		struct lit_triangle
		{
			unsigned int index;
			vector3 center;
			float area;
			unsigned char probe;
		};

		unsigned char get_largest(const std::vector<lit_triangle>& triangles)
		{
			std::map<unsigned char, float> areas;
			for (const auto& triangle : triangles)
			{
				areas[triangle.probe] += triangle.area;
			}

			return std::ranges::max_element(areas, {}, [](const auto& entry) { return entry.second; })->first;
		}

		lit_triangle make_triangle(const unsigned int index, const vector3& a, const vector3& b, const vector3& c, const probe_lookup& lookup)
		{
			const auto center = (a + b + c) * (1.0f / 3.0f);
			return {index, center, length(cross(b - a, c - a)), lookup.find(center)};
		}

		std::map<unsigned char, std::vector<unsigned int>> group_triangles(const gfxworld::world_surface& surface, const probe_lookup& lookup)
		{
			const auto parts = find_parts(surface);
			std::map<unsigned int, std::vector<lit_triangle>> triangles;
			for (auto i = 0u; i < parts.size(); i++)
			{
				triangles[parts[i]].push_back(make_triangle(i, to_vector(surface.vertices[surface.indices[i * 3]].xyz), to_vector(surface.vertices[surface.indices[i * 3 + 1]].xyz),
					to_vector(surface.vertices[surface.indices[i * 3 + 2]].xyz), lookup));
			}

			std::map<unsigned char, std::vector<unsigned int>> groups;
			for (auto& part : triangles | std::views::values)
			{
				while (!part.empty())
				{
					const auto probe = get_largest(part);
					std::erase_if(part, [&](const lit_triangle& triangle)
					{
						const auto is_reached = triangle.probe == probe || lookup.reaches(probe, triangle.center);
						if (is_reached)
						{
							groups[probe].push_back(triangle.index);
						}

						return is_reached;
					});
				}
			}

			return groups;
		}

		unsigned char find_model_probe(const gfxworld::placed_model& model, const probe_lookup& lookup)
		{
			std::vector<lit_triangle> triangles;
			const auto meshes = iw7::xmodel::lod_meshes(model.model);
			for (auto i = 0u; !meshes.empty() && i < meshes.front().second.size(); i++)
			{
				const auto corners = iw7::xmodel_mesh::placed_triangles(meshes.front().first, i, model.origin, model.axis, model.scale);
				for (auto first = std::size_t{}; first + 8 < corners.size(); first += 9)
				{
					triangles.push_back(make_triangle(0, to_vector(&corners[first]), to_vector(&corners[first + 3]), to_vector(&corners[first + 6]), lookup));
				}
			}

			return triangles.empty() ? lookup.find(to_vector(model.lighting_origin)) : get_largest(triangles);
		}

		template <typename T>
		T* copy_array(const std::vector<T>& values, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<T>(values.size());
			std::ranges::copy(values, result);
			return result;
		}

		convex_volume get_sun_volume(const GfxWorld* world, const unsigned int index)
		{
			convex_volume result;
			const auto& volume = world->sunVolumes[index];
			for (auto i = 0; i < volume.planeCount; i++)
			{
				const auto& plane = world->sunVolumePlanes[volume.planeStart + i];
				result.push_back({to_vector(plane), -plane[3]});
			}

			return result;
		}

		void write_probe_volumes(gfxworld::world_build& build, const probe_lookup& lookup) // models take the first probe that holds them (0x1405BA3C0)
		{
			const auto* source = build.source.gfx_world;
			auto& draw = build.world->draw;
			std::vector<target::cplane_s> planes;
			std::map<std::array<float, 4>, unsigned short> plane_index;
			const auto add_plane = [&](const probe_plane& plane)
			{
				const auto [entry, is_new] = plane_index.try_emplace({plane.normal.x, plane.normal.y, plane.normal.z, plane.distance},
					static_cast<unsigned short>(planes.size()));
				if (is_new)
				{
					planes.push_back({{plane.normal.x, plane.normal.y, plane.normal.z}, plane.distance, 3});
				}

				return entry->second;
			};

			for (auto i = 1u; i < draw.reflectionProbeCount; i++)
			{
				std::vector<target::GfxReflectionProbeVolume> volumes;
				for (const auto& [volume, index] : lookup.sources_of(static_cast<unsigned char>(i)))
				{
					const auto& array = get_probe_array(source, volume);
					const auto sun_volume = source->sunVolumeCount > 1 ? get_sun_volume(source, volume) : convex_volume{};
					for (auto part : index ? get_probe_volumes(array, array.configs[index]) : std::vector<convex_volume>(1))
					{
						part.insert(part.end(), sun_volume.begin(), sun_volume.end());
						std::vector<unsigned short> indices;
						std::ranges::transform(part, std::back_inserter(indices), add_plane);
						volumes.push_back({copy_array(indices, build.allocator), static_cast<unsigned int>(indices.size())});
					}
				}

				draw.reflectionProbeOrigins[i].probeVolumes = copy_array(volumes, build.allocator);
				draw.reflectionProbeOrigins[i].probeVolumeCount = static_cast<unsigned int>(volumes.size());
			}

			if (planes.size() > 0x10000)
			{
				throw std::runtime_error("too many planes of reflection probe volumes");
			}

			build.world->planeCount = static_cast<int>(planes.size());
			build.world->dpvsPlanes.planes = copy_array(planes, build.allocator);
			ZONETOOL_INFO("reflection probes: %zu planes of probe volumes", planes.size());
		}

		void select_surface_probes(gfxworld::world_build& build, const probe_lookup& lookup) // BO3 picks a probe per pixel, H1 per surface
		{
			const auto surface_count = build.surfaces.size();
			std::vector<std::map<unsigned char, std::vector<unsigned int>>> groups(surface_count);
			iw7::parallel_for(static_cast<std::uint32_t>(surface_count), [&](const std::uint32_t i, std::uint32_t)
			{
				if (!build.surfaces[i].is_sky)
				{
					groups[i] = group_triangles(build.surfaces[i], lookup);
				}
			});

			for (auto i = 0u; i < surface_count; i++)
			{
				if (groups[i].empty())
				{
					continue;
				}

				const auto source = build.surfaces[i];
				auto is_first = true;
				for (const auto& [probe, triangles] : groups[i])
				{
					auto part = groups[i].size() == 1 ? source : gfxworld::copy_triangles(source, triangles);
					part.reflection_probe = probe;
					if (is_first)
					{
						build.surfaces[i] = std::move(part);
					}
					else
					{
						build.surfaces.push_back(std::move(part));
					}

					is_first = false;
				}
			}

			ZONETOOL_INFO("reflection probes: %zu surfaces, %zu after the split", surface_count, build.surfaces.size());
			iw7::parallel_for(static_cast<std::uint32_t>(build.models.size()), [&](const std::uint32_t i, std::uint32_t)
			{
				build.models[i].reflection_probe = find_model_probe(build.models[i], lookup);
			});
		}
	}

	probe_lookup::probe_lookup(const map_source& source, const light_scene& scene)
		: world_(source.gfx_world)
		, scene_(scene)
	{
		std::map<unsigned int, unsigned char> shared;
		const auto add = [&](const unsigned int volume, const unsigned int index)
		{
			const auto& probe = get_probe_array(this->world_, volume).configs[index];
			const auto found = index && probe.config.guid ? shared.find(probe.config.guid) : shared.end();
			if (found != shared.end())
			{
				if (scene.find_volume(to_vector(probe.config.origin)) == volume)
				{
					this->probes_[found->second] = {volume, index, &probe};
				}

				this->index_of_[{volume, index}] = found->second;
				return true;
			}

			if (this->probes_.size() == 255)
			{
				return false;
			}

			const auto new_index = static_cast<unsigned char>(this->probes_.size());
			this->probes_.push_back({volume, index, &probe});
			this->index_of_[{volume, index}] = new_index;
			if (index && probe.config.guid)
			{
				shared.emplace(probe.config.guid, new_index);
			}

			return true;
		};

		const auto main_volume = iw7::map::main_sun_volume(this->world_);
		add(main_volume, 0);
		for (auto volume = 0u; volume < this->world_->sunVolumeCount; volume++)
		{
			if (volume != main_volume)
			{
				add(volume, 0);
			}
		}

		auto left_out = 0u;
		for (auto volume = 0u; volume < this->world_->sunVolumeCount; volume++)
		{
			const auto& array = get_probe_array(this->world_, volume);
			for (auto i = 1u; i <= array.localReflectionProbeCount; i++)
			{
				if (!array.configs[i].exploderDisabled[0] && !get_probe_volumes(array, array.configs[i]).empty() && !add(volume, i))
				{
					left_out++;
				}
			}
		}

		if (left_out)
		{
			ZONETOOL_WARNING("GfxWorld \"%s\": H1 holds 255 reflection probes, %u are left out", source.map.data(), left_out);
		}

		this->sort_by_rank();
	}

	void probe_lookup::sort_by_rank()
	{
		std::vector<unsigned char> order(this->probes_.size());
		std::iota(order.begin(), order.end(), static_cast<unsigned char>(0));
		std::ranges::stable_sort(order.begin() + 1, order.end(), {}, [&](const unsigned char i)
		{
			const auto& source = this->probes_[i];
			return std::tuple(source.index == 0, !source.probe->config.isOverride, get_volume(source.probe->config));
		});

		std::vector<probe_source> sorted;
		std::vector<unsigned char> new_index(order.size());
		for (const auto i : order)
		{
			new_index[i] = static_cast<unsigned char>(sorted.size());
			sorted.push_back(this->probes_[i]);
		}

		this->probes_ = std::move(sorted);
		for (auto& [source, index] : this->index_of_)
		{
			index = new_index[index];
		}
	}

	const std::vector<probe_source>& probe_lookup::probes() const
	{
		return this->probes_;
	}

	std::vector<std::pair<unsigned int, unsigned int>> probe_lookup::sources_of(const unsigned char probe) const
	{
		std::vector<std::pair<unsigned int, unsigned int>> result;
		for (const auto& [source, index] : this->index_of_)
		{
			if (index == probe)
			{
				result.push_back(source);
			}
		}

		return result;
	}

	unsigned char probe_lookup::find(const vector3& position) const
	{
		const auto volume = this->scene_.find_volume(position);
		const auto& array = get_probe_array(this->world_, volume);
		auto best = std::tuple(false, 0.5f, -std::numeric_limits<float>::max()); // override, weight, size
		const auto global = this->index_of_.find({volume, 0});
		auto result = global != this->index_of_.end() ? global->second : static_cast<unsigned char>(0);
		for (auto itr = this->index_of_.lower_bound({volume, 1}); itr != this->index_of_.end() && itr->first.first == volume; ++itr)
		{
			const auto& probe = array.configs[itr->first.second];
			const auto weight = get_probe_weight(array, probe, position);
			const auto rank = std::tuple(probe.config.isOverride, weight, -get_volume(probe.config));
			if (weight >= 0.5f && rank > best)
			{
				best = rank;
				result = itr->second;
			}
		}

		return result;
	}

	bool probe_lookup::reaches(const unsigned char probe, const vector3& position) const
	{
		const auto volume = this->scene_.find_volume(position);
		const auto& array = get_probe_array(this->world_, volume);
		auto is_reached = false;
		for (auto itr = this->index_of_.lower_bound({volume, 0}); itr != this->index_of_.end() && itr->first.first == volume; ++itr)
		{
			const auto& [source, index] = *itr;
			const auto weight = source.second ? get_probe_weight(array, array.configs[source.second], position) : 1.0f;
			if (index == probe)
			{
				is_reached |= weight > 0.0f;
			}
			else if (source.second && weight >= 1.0f && (!probe || index < probe)) // sorted by rank, 0 is the global one
			{
				return false;
			}
		}

		return is_reached;
	}

	void reflection_probes::build(gfxworld::world_build& build, const light_scene& scene, const probe_lookup& lookup)
	{
		const auto& probes = lookup.probes();
		auto& draw = build.world->draw;
		draw.reflectionProbeCount = static_cast<unsigned int>(probes.size());
		draw.reflectionProbes = build.allocator.allocate_array<target::GfxImage*>(probes.size());
		draw.reflectionProbeOrigins = build.allocator.allocate_array<target::GfxReflectionProbe>(probes.size());
		draw.reflectionProbeTextures = build.allocator.allocate_array<target::GfxRawTexture>(probes.size());
		for (auto i = 0u; i < probes.size(); i++)
		{
			draw.reflectionProbes[i] = build.allocator.allocate<target::GfxImage>();
			draw.reflectionProbes[i]->name = build.allocator.duplicate_string(std::format("*reflection_probe{}", i));
			std::ranges::copy(probes[i].probe->config.origin, draw.reflectionProbeOrigins[i].origin);
		}

		std::mutex dump_mutex;
		for (auto volume = 0u; volume < build.source.gfx_world->sunVolumeCount; volume++)
		{
			const auto& array = get_probe_array(build.source.gfx_world, volume);
			const auto data = iw7::probe_lighting::read_stream_buffer(array.pixelData, std::format("sun volume {} probe cubes", volume).data());
			iw7::parallel_for(static_cast<std::uint32_t>(probes.size()), [&](const std::uint32_t index, std::uint32_t)
			{
				if (probes[index].volume != volume)
				{
					return;
				}

				if (const auto image = convert_probe(probes[index], data, array.probeImages, scene))
				{
					std::lock_guard lock(dump_mutex);
					gfximage::dump_chain(draw.reflectionProbes[index]->name, *image, DXGI_FORMAT_R16G16B16A16_FLOAT, target::TS_FUNCTION,
						target::IMG_CATEGORY_AUTO_GENERATED);
				}
			});
		}

		write_probe_volumes(build, lookup);
		select_surface_probes(build, lookup);
		ZONETOOL_INFO("reflection probes: %zu cubes", probes.size());
	}
}
