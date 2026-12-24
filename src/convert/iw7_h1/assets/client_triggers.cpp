#include <std_include.hpp>

#include "../include.hpp"
#include "client_triggers.hpp"
#include "sound_zones.hpp"

#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1::client_triggers
{
	namespace
	{
		namespace target = zonetool::h1;

		int vision_types(const int type)
		{
			return type & (target::CLIENT_TRIGGER_VISIONSET | target::CLIENT_TRIGGER_LIGHTSET | target::CLIENT_TRIGGER_CLUT);
		}

		std::string trigger_text(const ClientTriggers& source, const short* offsets, const unsigned int index)
		{
			return offsets && offsets[index] >= 0 ? utils::string::to_lower(source.triggerString + offsets[index]) : "";
		}

		void set_vision(client_trigger& trigger, const std::string& name, const std::vector<map_art::map_vision>& visions)
		{
			const auto vision = std::ranges::find(visions, name, &map_art::map_vision::name);
			if (vision == visions.end())
			{
				ZONETOOL_WARNING("client triggers: \"vision/%s.vision\" is not loaded", name.data());
				return;
			}

			trigger.type |= target::CLIENT_TRIGGER_LIGHTSET;
			trigger.lightset = vision->name;

			if (std::ranges::any_of(visions, [&](const auto& other) { return other.fog != vision->fog; }))
			{
				trigger.type |= target::CLIENT_TRIGGER_VISIONSET;
				trigger.fog = vision->fog;
			}

			if (std::ranges::any_of(visions, [&](const auto& other) { return other.clut != vision->clut; }))
			{
				trigger.type |= target::CLIENT_TRIGGER_CLUT;
				trigger.clut = vision->clut;
			}
		}

		client_trigger read_trigger(const ClientTriggers& source, const unsigned int index, const std::vector<map_art::map_vision>& visions)
		{
			const auto& model = source.trigger.models[index];
			const auto* hulls = source.trigger.hulls + model.firstHull;
			client_trigger trigger
			{
				.hulls = {hulls, hulls + model.hullCount},
				.contents = model.contents,
				.origin = {source.origins[index][0], source.origins[index][1], source.origins[index][2]},
				.delay = source.scriptDelay[index],
				.blend_node = source.blendLookup[index],
			};

			const auto type = source.triggerType[index];
			if (type & CLIENT_TRIGGER_VISIONSET)
			{
				set_vision(trigger, trigger_text(source, source.visionSetTriggers, index), visions);
			}

			if (const auto zone = sound_zones::find(trigger_text(source, source.audioTriggers, index)); zone && type & CLIENT_TRIGGER_AUDIO)
			{
				trigger.type |= target::CLIENT_TRIGGER_AUDIO;
				trigger.audio = *zone;
			}

			if (const auto zone = sound_zones::find(trigger_text(source, source.npcTriggers, index)); zone && type & CLIENT_TRIGGER_AUDIO_NPC)
			{
				trigger.type |= target::CLIENT_TRIGGER_NPC;
				trigger.npc_audio = *zone;
			}

			if (type & CLIENT_TRIGGER_BLEND_VISION && visions.size() > 1)
			{
				trigger.type |= target::CLIENT_TRIGGER_BLEND_VISION;
			}

			if (type & CLIENT_TRIGGER_BLEND_AUDIO && sound_zones::has_map_zone())
			{
				trigger.type |= target::CLIENT_TRIGGER_BLEND_AUDIO;
			}

			return trigger;
		}

		bool same_vision(const client_trigger& a, const client_trigger& b)
		{
			return a.type == b.type && a.fog == b.fog && a.lightset == b.lightset && a.clut == b.clut && a.delay == b.delay;
		}

		bool touches(const client_trigger& a, const client_trigger& b)
		{
			const auto player_size = 72.0f;
			return std::ranges::any_of(a.hulls, [&](const TriggerHull& first)
			{
				return std::ranges::any_of(b.hulls, [&](const TriggerHull& second)
				{
					for (auto i = 0; i < 3; i++)
					{
						const auto distance = std::fabs(first.bounds.midPoint[i] - second.bounds.midPoint[i]);
						if (distance > first.bounds.halfSize[i] + second.bounds.halfSize[i] + player_size)
						{
							return false;
						}
					}

					return true;
				});
			});
		}

		bool merge(std::vector<client_trigger>& triggers, const client_trigger& trigger)
		{
			for (auto i = triggers.size(); i-- > 0;)
			{
				auto& other = triggers[i];
				if (same_vision(other, trigger))
				{
					other.hulls.insert(other.hulls.end(), trigger.hulls.begin(), trigger.hulls.end());
					return true;
				}

				if (vision_types(other.type) && touches(other, trigger))
				{
					return false;
				}
			}

			return false;
		}

		client_trigger make_map_trigger(const map_art::map_vision& vision, const int type)
		{
			TriggerHull hull{};
			hull.contents = 1;
			std::ranges::fill(hull.bounds.halfSize, 262144.0f);
			return
			{
				.hulls = {hull},
				.contents = 1,
				.type = type,
				.lightset = vision.name,
				.clut = vision.clut,
				.audio = get_map_name(),
				.delay = vision.blend_time,
				.blend_node = -1,
			};
		}

		void convert_blend_nodes(const MapEnts* source, target::MapEnts* converted, const std::vector<int>& indices, utils::memory::allocator& allocator)
		{
			const auto& blend = source->clientTriggerBlend;
			auto& new_blend = converted->clientTriggerBlend;
			new_blend.numClientTriggerBlendNodes = blend.numClientTriggerBlendNodes;
			new_blend.blendNodes = allocator.allocate_array<target::ClientTriggerBlendNode>(blend.numClientTriggerBlendNodes);
			const auto convert_index = [&](const unsigned short index)
			{
				const auto converted_index = index < indices.size() ? indices[index] : -1;
				return static_cast<unsigned short>(converted_index < 0 ? target::CLIENT_TRIGGER_BLEND_NO_TRIGGER : converted_index);
			};

			for (auto i = 0u; i < blend.numClientTriggerBlendNodes; i++)
			{
				const auto& node = blend.blendNodes[i];
				auto& new_node = new_blend.blendNodes[i];
				std::memcpy(new_node.pointA, node.pointA, sizeof(new_node.pointA));
				std::memcpy(new_node.pointB, node.pointB, sizeof(new_node.pointB));
				new_node.triggerA = convert_index(node.triggerA);
				new_node.triggerB = convert_index(node.triggerB);
			}
		}

		void write_triggers(const std::vector<client_trigger>& triggers, const MapTriggers& source, target::ClientTriggers& converted,
			utils::memory::allocator& allocator)
		{
			std::vector<target::TriggerHull> hulls;
			std::string strings;
			std::unordered_map<std::string, short> offsets;
			const auto add_string = [&](const std::string& text)
			{
				if (text.empty())
				{
					return static_cast<short>(-1);
				}

				const auto [entry, is_new] = offsets.try_emplace(text, static_cast<short>(strings.size()));
				if (is_new)
				{
					strings.append(text.data(), text.size() + 1);
				}

				return entry->second;
			};

			const auto count = triggers.size();
			converted.trigger.count = static_cast<unsigned int>(count);
			converted.trigger.models = allocator.allocate_array<target::TriggerModel>(count);
			converted.triggerType = allocator.allocate_array<short>(count);
			converted.origins = allocator.allocate_array<target::vec3_t>(count);
			converted.scriptDelay = allocator.allocate_array<float>(count);

			const auto make_indices = [&]
			{
				auto* indices = allocator.allocate_array<short>(count);
				std::fill_n(indices, count, static_cast<short>(-1));
				return indices;
			};

			converted.visionSetTriggers = make_indices();
			converted.lightSetTriggers = make_indices();
			converted.clutTriggers = make_indices();
			converted.audioTriggers = make_indices();
			converted.blendLookup = make_indices();
			converted.npcTriggers = make_indices();
			converted.contextTriggers = make_indices();
			converted.waterTriggers = make_indices();
			converted.unkTriggers = make_indices();

			for (std::size_t i = 0; i < count; i++)
			{
				const auto& trigger = triggers[i];
				auto& model = converted.trigger.models[i];
				model.contents = trigger.contents;
				model.hullCount = static_cast<unsigned short>(trigger.hulls.size());
				model.firstHull = static_cast<unsigned short>(hulls.size());
				for (const auto& hull : trigger.hulls)
				{
					auto& new_hull = hulls.emplace_back();
					std::memcpy(&new_hull.bounds, &hull.bounds, sizeof(new_hull.bounds));
					new_hull.contents = hull.contents;
					new_hull.slabCount = hull.slabCount;
					new_hull.firstSlab = hull.firstSlab;
				}

				converted.triggerType[i] = static_cast<short>(trigger.type);
				converted.visionSetTriggers[i] = add_string(trigger.fog);
				converted.lightSetTriggers[i] = add_string(trigger.lightset);
				converted.clutTriggers[i] = add_string(trigger.clut);
				converted.audioTriggers[i] = add_string(trigger.audio);
				converted.npcTriggers[i] = add_string(trigger.npc_audio);
				converted.blendLookup[i] = trigger.blend_node;
				converted.scriptDelay[i] = trigger.delay;
				std::ranges::copy(trigger.origin, converted.origins[i]);
			}

			converted.trigger.hullCount = static_cast<unsigned int>(hulls.size());
			converted.trigger.hulls = allocator.allocate_array<target::TriggerHull>(hulls.size());
			std::ranges::copy(hulls, converted.trigger.hulls);

			converted.trigger.slabCount = source.slabCount;
			converted.trigger.slabs = allocator.allocate_array<target::TriggerSlab>(source.slabCount);
			for (auto i = 0u; i < source.slabCount; i++)
			{
				std::memcpy(converted.trigger.slabs[i].dir, source.slabs[i].dir, sizeof(converted.trigger.slabs[i].dir));
				converted.trigger.slabs[i].midPoint = source.slabs[i].midPoint;
				converted.trigger.slabs[i].halfSize = source.slabs[i].halfSize;
			}

			converted.triggerStringLength = static_cast<unsigned int>(strings.size());
			converted.triggerString = allocator.allocate_array<char>(strings.size());
			std::ranges::copy(strings, converted.triggerString);
		}
	}

	void convert(const MapEnts* source, target::MapEnts* converted, utils::memory::allocator& allocator)
	{
		const auto& client = source->clientTrigger;
		const auto visions = map_art::map_visions();

		std::unordered_set<unsigned int> blended;
		for (auto i = 0u; i < source->clientTriggerBlend.numClientTriggerBlendNodes; i++)
		{
			blended.insert(source->clientTriggerBlend.blendNodes[i].triggerA);
			blended.insert(source->clientTriggerBlend.blendNodes[i].triggerB);
		}

		std::vector<client_trigger> triggers;
		std::vector<int> indices(client.trigger.count, -1);
		for (auto i = 0u; i < client.trigger.count; i++)
		{
			const auto trigger = read_trigger(client, i, visions);
			if (!trigger.type || trigger.hulls.empty())
			{
				continue;
			}

			const auto can_merge = trigger.type == vision_types(trigger.type) && !blended.contains(i);
			if (!can_merge || !merge(triggers, trigger))
			{
				indices[i] = static_cast<int>(triggers.size());
				triggers.emplace_back(trigger);
			}
		}

		const auto uses = [&](const int type)
		{
			return std::ranges::any_of(triggers, [&](const client_trigger& trigger) { return (trigger.type & type) != 0; });
		};

		const auto map_type = (uses(target::CLIENT_TRIGGER_LIGHTSET) ? target::CLIENT_TRIGGER_LIGHTSET : 0)
			| (uses(target::CLIENT_TRIGGER_CLUT) ? target::CLIENT_TRIGGER_CLUT : 0)
			| (sound_zones::has_map_zone() ? target::CLIENT_TRIGGER_AUDIO : 0);
		if (map_type)
		{
			if (triggers.size() > 255)
			{
				ZONETOOL_WARNING("client triggers: %zu of %zu dropped, H1 holds 256", triggers.size() - 255, triggers.size());
				triggers.resize(255);
			}

			auto map_trigger = make_map_trigger(visions.front(), map_type);
			for (const auto& trigger : triggers)
			{
				map_trigger.delay = std::max(map_trigger.delay, trigger.delay);
			}

			triggers.emplace_back(map_trigger);
		}

		if (triggers.empty())
		{
			return;
		}

		write_triggers(triggers, client.trigger, converted->clientTrigger, allocator);
		convert_blend_nodes(source, converted, indices, allocator);
		ZONETOOL_INFO("client triggers: %u converted to %zu with %u hulls, %zu visions", client.trigger.count, triggers.size(),
			converted->clientTrigger.trigger.hullCount, visions.size());
	}
}
