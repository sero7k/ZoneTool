#include <std_include.hpp>
#include "weapon_recoil.hpp"

namespace zonetool::t9::converter::t7::weapon_recoil
{
	namespace
	{
		constexpr auto compared_shots = 10u;

		using angles = std::array<float, 2>; // pitch, yaw

		const auto step = 0.005f;
		const auto highest_climb = 10.0f; // BO3 stops the view there (0x1410D1C20)

		float get_interval(const WeaponTunables& source)
		{
			return static_cast<float>(source.fireTime + (source.boltAction ? source.rechamberTime : 0)) * 0.001f;
		}

		angles get_kick(const WeaponTunables& source, const WeaponTunablesEntry& entry, const float scale) // degrees a second
		{
			return {entry.pitch * source.kickScale * source.kickPitchScale * scale, -entry.yaw * source.kickScale * source.kickYawScale * scale};
		}

		const WeaponTunablesEntry& get_entry(const WeaponTunables& source, const std::uint32_t shot)
		{
			const auto count = static_cast<std::uint32_t>(source.entryCount);
			if (shot < count)
			{
				return source.entries[shot];
			}

			const auto first = std::clamp(source.firstRepeatedKick, 1, static_cast<std::int32_t>(count)) - 1;
			const auto last = std::clamp(source.lastRepeatedKick, first + 1, static_cast<std::int32_t>(count));
			return source.entries[first + (shot - count) % (last - first)];
		}

		float get_source_climb(const WeaponTunables& source, const float scale) // sub_7FF6E394D740
		{
			const auto shot_steps = static_cast<std::uint32_t>(std::lround(get_interval(source) / step));
			const auto kick_time = std::max(source.fireTime * 0.001f * source.kickTimeScale, step);
			angles view{};
			angles kick{};
			angles slowing{};
			auto climb = 0.0f;
			auto return_speed = 0.0f;
			auto return_accel = 0.0f;
			for (auto i = 0u; i < shot_steps * compared_shots; i++)
			{
				if (i % shot_steps == 0)
				{
					kick = get_kick(source, get_entry(source, i / shot_steps), scale);
					slowing = {kick[0] / kick_time, kick[1] / kick_time};
					return_speed = source.kickReturnSpeed;
					return_accel = source.kickReturnAccel;
				}

				const auto returns = return_speed > 0.0f || return_accel > 0.0f;
				return_accel += returns ? source.kickReturnJerk * step : 0.0f;
				return_speed += returns ? return_accel * step : 0.0f;
				const auto distance = std::hypot(view[0], view[1]);
				const auto back = returns && distance > 0.0f ? return_speed / distance : 0.0f;
				const angles next{view[0] + (kick[0] - view[0] * back) * step, view[1] + (kick[1] - view[1] * back) * step};
				const auto is_over = view[0] * next[0] + view[1] * next[1] < 0.0f;
				view = is_over ? angles{} : next;
				kick = {kick[0] - slowing[0] * step, kick[1] - slowing[1] * step};
				if (is_over || (i % shot_steps + 1) * step >= kick_time)
				{
					kick = {};
					slowing = {};
				}

				climb = std::max(climb, view[0]);
			}

			return std::min(climb, highest_climb);
		}

		float get_target_climb(const float kick, const float center_speed, const float interval) // sub_1410D1C20
		{
			const auto shot_steps = static_cast<std::uint32_t>(std::lround(interval / step));
			auto view = 0.0f;
			auto speed = 0.0f;
			auto climb = 0.0f;
			for (auto i = 0u; i < shot_steps * compared_shots; i++)
			{
				speed = i % shot_steps == 0 ? kick : speed;
				if (view == 0.0f && speed == 0.0f)
				{
					continue;
				}

				speed -= std::copysign(center_speed * step, view != 0.0f ? view : speed);
				const auto move = speed * step * (view * speed < 0.0f ? 0.06f : 1.0f);
				const auto next = view + move;
				if (next * view < 0.0f || next == 0.0f)
				{
					view = 0.0f;
					speed = 0.0f;
					continue;
				}

				view = std::min(next, highest_climb);
				climb = std::max(climb, view);
			}

			return climb;
		}

		std::pair<float, float> get_range(const std::vector<float>& values) // even spread with the same mean and deviation
		{
			const auto count = static_cast<float>(values.size());
			const auto mean = std::accumulate(values.begin(), values.end(), 0.0f) / count;
			const auto variance = std::accumulate(values.begin(), values.end(), 0.0f, [&](const float sum, const float value) { return sum + (value - mean) * (value - mean); }) / count;
			const auto reach = std::sqrt(3.0f * variance);
			const auto [lowest, highest] = std::ranges::minmax(values);
			return {std::max(lowest, mean - reach), std::min(highest, mean + reach)};
		}
	}

	std::optional<kick_range> convert(const WeaponTunables& source, const float center_speed, const float scale) // TODO: the order of the kicks, BO3 has only a range
	{
		if (!source.hasKickList || !source.entries || !source.entryCount || center_speed <= 0.0f || get_interval(source) < step)
		{
			return {};
		}

		std::vector<float> pitch;
		std::vector<float> yaw;
		for (auto i = 0u; i < source.entryCount; i++) // BO3 turns speed into angle by its square
		{
			const auto kick = get_kick(source, source.entries[i], scale);
			pitch.push_back(std::copysign(std::sqrt(std::abs(kick[0])), kick[0]));
			yaw.push_back(std::copysign(std::sqrt(std::abs(kick[1])), kick[1]));
		}

		const auto mean = std::accumulate(pitch.begin(), pitch.end(), 0.0f) / static_cast<float>(pitch.size());
		if (mean <= 0.0f)
		{
			return {};
		}

		const auto climb = get_source_climb(source, scale);
		auto low = 0.0f;
		auto high = 100.0f;
		for (auto i = 0; i < 40; i++)
		{
			const auto middle = (low + high) * 0.5f;
			(get_target_climb(mean * middle, center_speed, get_interval(source)) < climb ? low : high) = middle;
		}

		const auto [pitch_min, pitch_max] = get_range(pitch);
		const auto [yaw_min, yaw_max] = get_range(yaw);
		return kick_range{pitch_min * high, pitch_max * high, yaw_min * high, yaw_max * high};
	}
}
