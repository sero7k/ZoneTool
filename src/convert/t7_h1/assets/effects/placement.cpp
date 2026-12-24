#include <std_include.hpp>
#include "placement.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/map_entities.hpp>
#include <t7_iw7/assets/xanim.hpp>

#include <DirectXMath.h>

#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		using iw7::map_entities::entity;

		constexpr auto deepest_water = 256.0f; // the effects of the stock maps are up to 158 below the surface

		std::array<float, 3> read_vector(const entity& ent, const char* key)
		{
			std::array<float, 3> result{};
			if (const auto* text = ent.get(key))
			{
				std::istringstream stream(*text);
				stream >> result[0] >> result[1] >> result[2];
			}

			return result;
		}

		int read_number(const std::string* text)
		{
			return text ? std::atoi(text->data()) : 0;
		}

		std::map<std::string, std::string> read_exploder_fields(const std::string& text) // the name comes last and can hold spaces
		{
			std::map<std::string, std::string> fields;
			for (auto at = std::size_t{0}; at < text.size();)
			{
				const auto equals = text.find('=', at);
				if (equals == std::string::npos)
				{
					break;
				}

				const auto key = text.substr(at, equals - at);
				const auto end = key == "name" ? text.size() : std::min(text.find(' ', equals), text.size());
				fields[key] = text.substr(equals + 1, end - equals - 1);
				at = end + 1;
			}

			return fields;
		}

		std::vector<exploder> read_exploders(const entity& ent)
		{
			std::vector<exploder> result;
			const auto count = read_number(ent.get("exploder_count"));
			for (auto i = 0; i < count; i++)
			{
				const auto* text = ent.get(std::format("exploder_index_{}", i));
				auto fields = text ? read_exploder_fields(*text) : std::map<std::string, std::string>{};
				if (!fields["name"].empty())
				{
					result.push_back({fields["name"], fields["snd"], std::atoi(fields["don"].data()), fields["off"] == "1"});
				}
			}

			return result;
		}

		std::array<float, 3> make_angles(const DirectX::XMMATRIX& rotation)
		{
			DirectX::XMFLOAT3X3 axis;
			DirectX::XMStoreFloat3x3(&axis, rotation);
			return
			{
				DirectX::XMConvertToDegrees(-std::asin(std::clamp(axis._13, -1.0f, 1.0f))),
				DirectX::XMConvertToDegrees(std::atan2(axis._12, axis._11)),
				DirectX::XMConvertToDegrees(std::atan2(axis._23, axis._33)),
			};
		}

		DirectX::XMMATRIX make_transform(const std::array<float, 3>& origin, const std::array<float, 3>& angles)
		{
			float axis[3][3];
			iw7::map::angles_to_axis(angles.data(), axis);
			return DirectX::XMMATRIX(
				axis[0][0], axis[0][1], axis[0][2], 0.0f,
				axis[1][0], axis[1][1], axis[1][2], 0.0f,
				axis[2][0], axis[2][1], axis[2][2], 0.0f,
				origin[0], origin[1], origin[2], 1.0f);
		}

		DirectX::XMMATRIX make_transform(const float (&origin)[3], const float (&quat)[4])
		{
			const auto rotation = DirectX::XMMatrixRotationQuaternion(DirectX::XMVectorSet(quat[0], quat[1], quat[2], quat[3]));
			return DirectX::XMMatrixMultiply(rotation, DirectX::XMMatrixTranslation(origin[0], origin[1], origin[2]));
		}

		void add_scene_effect(const iw7::map::scene_spawn& spawn, const iw7::map::scene_effect& effect, const DirectX::XMMATRIX& scene,
			std::vector<placement>& result)
		{
			constexpr auto seconds_between = 0.5f;
			const auto& bone = spawn.model->baseMat[iw7::map::bone_index(spawn.model, effect.tag)];
			const float bone_origin[3]{bone.trans[0], bone.trans[1], bone.trans[2]};
			const float bone_quat[4]{bone.quat[0], bone.quat[1], bone.quat[2], bone.quat[3]};
			const auto on_model = make_transform(bone_origin, bone_quat);
			const auto length = effect.endless && iw7::xanim::has_root_motion(spawn.anim) ? spawn.anim->numframes / spawn.anim->framerate : 0.0f;
			for (auto time = effect.time; time <= std::max(length, effect.time); time += seconds_between)
			{
				const auto root = iw7::xanim::root_at(spawn.anim, time * spawn.anim->framerate);
				const auto world = DirectX::XMMatrixMultiply(DirectX::XMMatrixMultiply(on_model, make_transform(root.origin, root.quat)), scene);
				DirectX::XMFLOAT3 origin;
				DirectX::XMStoreFloat3(&origin, world.r[3]);
				result.push_back({.effect = effect.name, .origin = {origin.x, origin.y, origin.z}, .angles = make_angles(world)});
			}
		}
	}

	bool is_underwater(const map_source& source, const std::array<float, 3>& origin) // 0x141D24600
	{
		const auto* world = source.gfx_world;
		const auto waters = world && world->water.interactiveWaveWaters
			? std::span<const GfxInteractiveWaveWater>(world->water.interactiveWaveWaters, world->water.interactiveWaveWaterCount) : std::span<const GfxInteractiveWaveWater>{};
		return std::ranges::any_of(waters, [&](const GfxInteractiveWaveWater& water)
		{
			const auto& box = water.unknown0;
			const auto depth = box.height - origin[2]; // the box is the surface alone
			return origin[0] >= box.mins[0] && origin[0] <= box.maxs[0] && origin[1] >= box.mins[1] && origin[1] <= box.maxs[1]
				&& depth > 0.0f && depth < deepest_water;
		});
	}

	std::vector<placement> read_placements(const map_source& source)
	{
		std::vector<placement> result;
		for (const auto& ent : iw7::map_entities::parse(source.map_ents->entityString))
		{
			const auto* effect = ent.is("classname", "fx") ? ent.get("fxdef") : nullptr;
			if (!effect || effect->empty())
			{
				continue;
			}

			const auto origin = read_vector(ent, "origin");
			const auto* modes = ent.get("script_gameobjectname"); // 0x140208E80
			result.push_back(
			{
				.effect = *effect,
				.variant = {.underwater = is_underwater(source, origin)},
				.origin = origin,
				.angles = read_vector(ent, "angles"),
				.delay_ms = read_number(ent.get("delay")),
				.exploders = read_exploders(ent),
				.game_modes = modes ? utils::string::split(*modes, ' ') : std::vector<std::string>{},
			});
		}

		return result;
	}

	std::vector<placement> read_scene_placements(const map_source& source)
	{
		std::vector<placement> result;
		for (const auto& ent : iw7::map_entities::parse(source.map_ents->entityString))
		{
			const auto scene = make_transform(read_vector(ent, "origin"), read_vector(ent, "angles"));
			for (const auto& spawn : iw7::map::auto_run_scene(ent))
			{
				for (const auto& effect : iw7::map::scene_effects(spawn))
				{
					add_scene_effect(spawn, effect, scene, result);
				}
			}
		}

		return result;
	}
}
