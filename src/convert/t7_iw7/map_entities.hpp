#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::map_entities
	{
		struct key_value
		{
			std::string key;
			std::string value;
			bool quoted = true;
		};

		struct entity
		{
			std::vector<key_value> keys;

			const std::string* get(const std::string& key) const
			{
				for (const auto& kv : this->keys)
				{
					if (kv.key == key)
					{
						return &kv.value;
					}
				}
				return nullptr;
			}

			bool is(const std::string& key, const std::string& value) const
			{
				const auto* v = this->get(key);
				return v && *v == value;
			}

			void set(const std::string& key, const std::string& value)
			{
				for (auto& kv : this->keys)
				{
					if (kv.key == key)
					{
						kv.value = value;
						return;
					}
				}
				this->keys.push_back({ key, value, true });
			}

			void erase(const std::string& key)
			{
				std::erase_if(this->keys, [&](const auto& kv) { return kv.key == key; });
			}
		};

		inline constexpr auto physics_asset_key = "51961";

		struct joined_brush_model
		{
			unsigned int model = 0;
			unsigned int part = 0;
			std::array<float, 3> offset{};
		};

		struct ground_area
		{
			std::array<float, 2> mins{};
			std::array<float, 2> maxs{};
		};

		std::vector<entity> parse(const std::string& text);
		std::optional<ground_area> find_minimap_area(const std::vector<entity>& ents);
		std::string write(const std::vector<entity>& ents);

		void set_path_nodes(std::vector<entity> nodes);

		void set_script_models(std::vector<entity> models);

		void set_light_entities(std::vector<entity> lights);

		void keep_spawnable(std::vector<entity>& ents);

		std::vector<joined_brush_model> join_bomb_clips(std::vector<entity>& ents);
		void convert_game_modes(std::vector<entity>& ents, const std::vector<zonetool::iw7::TriggerModel>& triggers,
			const std::vector<zonetool::iw7::TriggerHull>& hulls);
	}
}
