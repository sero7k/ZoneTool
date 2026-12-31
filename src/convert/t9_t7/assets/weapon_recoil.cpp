#include <std_include.hpp>
#include "weapon_recoil.hpp"

namespace zonetool::t9::converter::t7::weapon_recoil
{
	namespace
	{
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

		std::uint32_t get_shot_count(const WeaponTunables& source) // of one trigger pull, after a pause T9 starts the list again (sub_7FF6E0646310)
		{
			return source.fireType == 0 ? static_cast<std::uint32_t>(source.entryCount) + 1 : static_cast<std::uint32_t>(std::max(source.burstCount, 1));
		}

		std::vector<float> get_source_climb(const WeaponTunables& source, const float scale) // highest view after each shot, sub_7FF6E394D740
		{
			const auto shot_steps = static_cast<std::uint32_t>(std::lround(get_interval(source) / step));
			const auto kick_time = std::max(source.fireTime * 0.001f * source.kickTimeScale, step);
			std::vector<float> climb(get_shot_count(source));
			angles view{};
			angles kick{};
			angles slowing{};
			auto highest = 0.0f;
			auto return_speed = 0.0f;
			auto return_accel = 0.0f;
			for (auto i = 0u; i < shot_steps * climb.size(); i++)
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

				highest = std::clamp(view[0], highest, highest_climb);
				climb[i / shot_steps] = highest;
			}

			return climb;
		}

		float get_kept_kick(const reduction& reduced, const std::uint32_t shot) // sub_1426D2B20
		{
			return 1.0f - std::min(reduced.rate * static_cast<float>(shot), reduced.limit);
		}

		std::vector<float> get_target_climb(const std::size_t shot_count, const float kick, const reduction& reduced, const float center_speed, const float interval) // sub_1410D1C20
		{
			std::vector<float> climbs(shot_count);
			const auto shot_steps = static_cast<std::uint32_t>(std::lround(interval / step));
			auto view = 0.0f;
			auto speed = 0.0f;
			auto climb = 0.0f;
			for (auto i = 0u; i < shot_steps * climbs.size(); i++)
			{
				const auto shot = i / shot_steps;
				speed = i % shot_steps == 0 ? kick * get_kept_kick(reduced, shot) : speed;
				if (view != 0.0f || speed != 0.0f)
				{
					speed -= std::copysign(center_speed * step, view != 0.0f ? view : speed);
					const auto next = view + speed * step * (view * speed < 0.0f ? 0.06f : 1.0f);
					const auto is_over = next * view < 0.0f || next == 0.0f;
					view = is_over ? 0.0f : std::min(next, highest_climb);
					speed = is_over ? 0.0f : speed;
					climb = std::max(climb, view);
				}

				climbs[shot] = climb;
			}

			return climbs;
		}

		float get_difference(const std::vector<float>& source, const std::vector<float>& target)
		{
			auto difference = 0.0f;
			for (auto i = 0u; i < source.size(); i++)
			{
				const auto part = (target[i] - source[i]) / std::max(source[i], 1.0f);
				difference += part * part / static_cast<float>(i + 1); // the first shots count most
			}

			return difference;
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

	std::optional<view_kick> convert(const WeaponTunables& source, const float center_speed, const float scale, const bool is_aimed) // TODO: the order of the kicks, BO3 has only a range
	{
		if (!source.hasKickList || !source.entries || !source.entryCount || center_speed <= 0.0f || get_interval(source) < step)
		{
			return {};
		}

		const auto climb = get_source_climb(source, scale);
		if (climb.back() < 0.01f)
		{
			return view_kick{};
		}

		const auto last_step = is_aimed && get_shot_count(source) > 1 ? 20 : 0;
		auto best_kick = 0.0f;
		auto best_difference = std::numeric_limits<float>::max();
		reduction best{};
		for (auto i = 0; i <= last_step; i++)
		{
			for (auto k = i ? 1 : 0; k <= (i ? 12 : 0); k++)
			{
				const reduction reduced{k ? 0.01f * std::pow(1.4f, static_cast<float>(k - 1)) : 0.0f, static_cast<float>(i) * 0.025f};
				for (auto kick = 5.0f; kick < 250.0f; kick *= 1.02f)
				{
					const auto difference = get_difference(climb, get_target_climb(climb.size(), kick, reduced, center_speed, get_interval(source)));
					if (difference < best_difference)
					{
						best_difference = difference;
						best_kick = kick;
						best = reduced;
					}
				}
			}
		}

		const auto target_climb = get_target_climb(climb.size(), best_kick, best, center_speed, get_interval(source));
		const auto middle = climb.size() / 2;
		ZONETOOL_INFO("view climb %s after shot 1, %zu, %zu: %.2f %.2f %.2f degrees in T9, %.2f %.2f %.2f in BO3", is_aimed ? "aimed" : "from the hip", middle + 1, climb.size(),
			climb.front(), climb[middle], climb.back(), target_climb.front(), target_climb[middle], target_climb.back());

		std::vector<float> pitch;
		std::vector<float> yaw;
		for (auto i = 0u; i < std::min(static_cast<std::uint32_t>(source.entryCount), get_shot_count(source)); i++) // BO3 turns speed into angle by its square
		{
			const auto kick = get_kick(source, source.entries[i], scale);
			const auto kept = get_kept_kick(best, i);
			pitch.push_back(std::copysign(std::sqrt(std::abs(kick[0])), kick[0]) / kept);
			yaw.push_back(std::copysign(std::sqrt(std::abs(kick[1])), kick[1]) / kept);
		}

		const auto mean = std::accumulate(pitch.begin(), pitch.end(), 0.0f) / static_cast<float>(pitch.size());
		if (mean <= 0.0f)
		{
			return {};
		}

		const auto factor = best_kick / mean;
		const auto [pitch_min, pitch_max] = get_range(pitch);
		const auto [yaw_min, yaw_max] = get_range(yaw);
		return view_kick{pitch_min * factor, pitch_max * factor, yaw_min * factor, yaw_max * factor, best};
	}
}
