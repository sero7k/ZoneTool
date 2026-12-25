#include <std_include.hpp>
#include "wind.hpp"

#include <t7/surface_shader.hpp>
#include <t7_iw7/shader_eval.hpp>
#include <t7_iw7/assets/navmesh.hpp>

namespace zonetool::t7::converter::h1::wind
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;
		namespace shader_eval = stage::shader_eval;

		struct weather
		{
			float speed = 0.0f;
			std::array<float, 2> direction{};
		};

		weather current;
		std::unordered_map<const Material*, std::optional<shader_join::vertex_wind>> found;
		std::array<std::uint32_t, 2> moving{};

		bool contains(const GfxWorld* world, const GfxWeatherGrimeVolume& volume, const std::array<float, 3>& point) // 0x141CEAA90
		{
			const auto planes = std::span(world->weatherGrimeVolumePlanes + volume.planeStart, volume.planeCount);
			return std::ranges::none_of(planes, [&](const vec4_t& plane)
			{
				return plane[0] * point[0] + plane[1] * point[1] + plane[2] * point[2] + plane[3] > 0.0f;
			});
		}

		const shader_eval::cbuffer_variable* find_variable(const shader_eval::program& program, const char* buffer, const char* name)
		{
			const auto* desc = program.find_cbuffer(buffer);
			const auto variable = desc ? std::ranges::find(desc->variables, name, &shader_eval::cbuffer_variable::name) : decltype(desc->variables.begin()){};
			return desc && variable != desc->variables.end() ? &*variable : nullptr;
		}

		bool reads(const shader_eval::program& program, const char* buffer, const shader_eval::cbuffer_variable* variable)
		{
			constexpr std::uint32_t binding_buffer = 0;
			const auto* bound = variable ? program.find_binding(buffer, binding_buffer) : nullptr;
			return bound && std::ranges::any_of(program.instructions(), [&](const shader_eval::instruction& instruction)
			{
				return std::ranges::any_of(instruction.operands, [&](const shader_eval::operand& operand)
				{
					return operand.kind == shader_eval::operand_kind::cbuffer && operand.index[0] == bound->bind_point && operand.index[1] == variable->offset / 16;
				});
			});
		}

		bool reads_vertex_color(const MaterialPixelShader* shader)
		{
			const auto program = shader_eval::program::parse(shader->prog.loadDef.program, shader->prog.loadDef.programSize);
			const auto* color = program->find_input("COLOR", 0);
			return color && std::ranges::any_of(program->instructions(), [&](const shader_eval::instruction& instruction)
			{
				return std::ranges::any_of(instruction.operands, [&](const shader_eval::operand& operand)
				{
					return operand.kind == shader_eval::operand_kind::input && operand.index[0] == color->reg
						&& std::ranges::any_of(operand.swizzle, [&](const std::uint8_t component) { return component < 3 && (color->mask >> component & 1); });
				});
			});
		}

		class constants
		{
		public:
			constants(const Material* asset, const std::uint32_t technique, const shader_eval::program& program)
				: program_(program)
			{
				for (const auto* buffer : asset->constantBufferInfo.constantBuffers[technique].vsStatic)
				{
					if (buffer && buffer->deviceSlot == 0 && buffer->data.loadDef.initData)
					{
						this->data_ = {reinterpret_cast<const char*>(buffer->data.loadDef.initData), buffer->data.loadDef.initDataSize};
						break;
					}
				}
			}

			template <std::size_t Count>
			std::array<float, Count> read(const char* name) const
			{
				std::array<float, Count> result{};
				const auto* variable = find_variable(this->program_, "$Globals", name);
				if (!variable || variable->offset + sizeof(result) > this->data_.size())
				{
					throw std::runtime_error(std::format("the vertex shader has no value for \"{}\"", name));
				}

				std::memcpy(result.data(), this->data_.data() + variable->offset, sizeof(result));
				return result;
			}

		private:
			const shader_eval::program& program_;
			std::string_view data_;
		};

		std::optional<shader_join::vertex_wind> read(const Material* asset)
		{
			const auto surface = surface_shader::find(asset);
			const auto lit = surface ? std::nullopt : surface_shader::find_forward(asset);
			if (!surface && !lit)
			{
				return {};
			}

			const auto technique = surface ? surface->technique : lit->technique;
			const auto* vertex = asset->techniqueSet->techniques[technique]->drawMethods[0].vertexShader;
			if (!vertex || !vertex->prog.loadDef.program || !vertex->prog.loadDef.programSize)
			{
				return {};
			}

			const auto program = shader_eval::program::parse(vertex->prog.loadDef.program, vertex->prog.loadDef.programSize);
			const constants values(asset, technique, *program);
			shader_join::vertex_wind result{};
			if (reads(*program, "$Globals", find_variable(*program, "$Globals", "wind1Parms")))
			{
				const auto flag = values.read<2>("flagParams");
				result.motion = shader_join::wind_motion::flag;
				result.flag = flag;
				result.waves = {values.read<2>("wind1Parms"), values.read<2>("wind2Parms"), values.read<2>("wind3Parms")};
				return result;
			}

			if (current.speed == 0.0f || !reads(*program, "LightingGlobals", find_variable(*program, "LightingGlobals", "weather")))
			{
				return {};
			}

			result.color_scale = values.read<2>("vertexColorScale");
			result.speed = current.speed;
			result.direction = current.direction;
			return result;
		}
	}

	const GfxWeatherGrimeVolume* find_main_volume(const map_source& source)
	{
		const auto* world = source.gfx_world;
		const std::span volumes(world->weatherGrimeVolumes, world->weatherGrimeVolumeCount);
		std::vector<std::uint32_t> counts(volumes.size());
		for (const auto& point : source.navmesh ? stage::navmesh::get_walk_mesh(source.navmesh).vertices : std::vector<std::array<float, 3>>{})
		{
			const auto volume = std::ranges::find_if(volumes, [&](const GfxWeatherGrimeVolume& candidate) { return contains(world, candidate, point); });
			if (volume != volumes.end())
			{
				counts[volume - volumes.begin()]++;
			}
		}

		const GfxWeatherGrimeVolume* result = nullptr;
		for (auto i = 0u; i < volumes.size(); i++) // a volume that is off only keeps the wind out of a room
		{
			if (volumes[i].enabled && (!result || counts[i] > counts[result - volumes.data()]))
			{
				result = &volumes[i];
			}
		}

		return result;
	}

	void read_weather(const map_source& source)
	{
		const auto* volume = find_main_volume(source);
		if (!volume)
		{
			ZONETOOL_INFO("Wind: no weather volume of the map is on, its foliage stands still");
			return;
		}

		const auto angle = volume->windDirection * std::numbers::pi_v<float> / 180.0f; // 0x141CF0060
		current = {volume->windSpeed, {std::sin(angle), std::cos(angle)}};
		if (const auto count = std::ranges::count_if(std::span(source.gfx_world->weatherGrimeVolumes, source.gfx_world->weatherGrimeVolumeCount), &GfxWeatherGrimeVolume::enabled); count > 1)
		{
			ZONETOOL_WARNING("GfxWorld \"%s\" has %zu places with their own weather, the map gets one", source.gfx_world->name, static_cast<std::size_t>(count));
		}

		ZONETOOL_INFO("Wind: speed %g, direction %g, from one of %u weather volumes", volume->windSpeed, volume->windDirection, source.gfx_world->weatherGrimeVolumeCount);
	}

	std::optional<shader_join::vertex_wind> find(const Material* asset, const bool model)
	{
		const auto [entry, inserted] = found.try_emplace(asset);
		if (inserted)
		{
			try
			{
				entry->second = read(asset);
				if (entry->second)
				{
					moving[entry->second->motion == shader_join::wind_motion::flag]++;
				}
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("Material \"%s\" does not move in the wind: %s", asset->name, e.what());
			}
		}

		auto result = entry->second;
		if (!result || model)
		{
			return result;
		}

		if (std::string_view(asset->name).starts_with("wc/")) // no copy of a model
		{
			return {};
		}

		const auto surface = surface_shader::find(asset);
		const auto* pixel = surface ? surface->shader : surface_shader::find_forward(asset)->shader;
		if (result->motion == shader_join::wind_motion::foliage && reads_vertex_color(pixel)) // the copy has no room for the wind
		{
			ZONETOOL_WARNING("Material \"%s\" shows its vertex color, copies of its models stand still", asset->name);
			return {};
		}

		result->world = true;
		return result;
	}

	void finish()
	{
		ZONETOOL_INFO("Wind: %u foliage materials, %u flag materials", moving[0], moving[1]);
	}

	void clear()
	{
		current = {};
		found.clear();
		moving = {};
	}
}
