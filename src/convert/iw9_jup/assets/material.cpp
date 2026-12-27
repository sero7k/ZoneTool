#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"

#include <iw9/zone/loader.hpp>

#include <game.hpp>
#include <io/game_files.hpp>

namespace zonetool::jup
{
	const game& definition();
}

namespace zonetool::iw9::converter::jup::material
{
	namespace
	{
		namespace target = zonetool::jup;

		// TODO: replace the stock JUP techsets with a native techset port
		const std::pair<const char*, const char*> control_maps[] =
		{
			{"mp_fort", "mp_jup_fort"},
			{"mp_shipment_iw9", "mp_jup_shipment_iw9"},
			{"mp_m_alley", "mp_jup_m_alley"},
			{"mp_luxury", "mp_jup_luxury"},
			{"mp_m_exhibit", "mp_jup_m_exhibit"},
			{"ingame_shared_mp", "ingame_shared_mp"},
			{"global_shared_mp", "global_shared_mp"},
		};

		using constant_value = std::array<float, 4>;

		template <typename T>
		struct slot_value
		{
			unsigned char slot;
			T value;
		};

		using texture_slot = slot_value<std::uint64_t>;
		using constant_slot = slot_value<constant_value>;

		using slot_moves = std::map<unsigned char, std::map<unsigned char, int>>;

		template <typename T>
		struct slot_votes
		{
			slot_moves moves;
			std::set<unsigned char> source_slots;
			std::map<unsigned char, std::map<T, int>> target_values;
		};

		struct control_material
		{
			std::uint64_t techset;
			std::vector<texture_slot> textures;
			std::vector<constant_slot> constants;
			std::string signature;
			std::string slot_signature;
			std::array<char, sizeof(target::Material::unknown48)> unknown48;
		};

		struct techset_route
		{
			std::uint64_t techset;
			std::array<char, sizeof(target::Material::unknown48)> unknown48;
			std::map<unsigned char, unsigned char> texture_slots;
			std::map<unsigned char, unsigned char> constant_slots;
			std::map<unsigned char, std::uint64_t> default_textures;
			std::map<unsigned char, constant_value> default_constants;
		};

		struct control_routes
		{
			std::unordered_map<std::uint64_t, techset_route> techsets;
			std::unordered_map<std::string, std::uint64_t> full_signatures;
			std::unordered_map<std::string, std::uint64_t> slot_signatures;
		};

		std::unordered_set<std::uint64_t> used_techsets;
		std::unordered_set<std::uint64_t> dumped_materials;

		std::uint64_t hash_value(const std::uint64_t hash)
		{
			return hash & 0x7FFFFFFFFFFFFFFF;
		}

		std::uint64_t union_asset_hash(const Material* material)
		{
			if (material->unknown10 == MATERIAL_UNKNOWN10_DECAL_VOLUME)
			{
				return material->decalVolumeMaterial ? hash_value(material->decalVolumeMaterial->name.value) : 0;
			}

			return material->techniqueSet ? hash_value(material->techniqueSet->name.value) : 0;
		}

		std::uint64_t union_asset_hash(const target::Material* material)
		{
			if (material->unknown10 == target::MATERIAL_UNKNOWN10_DECAL_VOLUME)
			{
				return material->decalVolumeMaterial ? hash_value(material->decalVolumeMaterial->name.value) : 0;
			}

			return material->techniqueSet ? hash_value(material->techniqueSet->name.value) : 0;
		}

		constant_value to_constant_value(const vec4_t& value)
		{
			return {value[0], value[1], value[2], value[3]};
		}

		std::string slot_signature(const Material* material)
		{
			std::string signature;
			for (auto i = 0; material->textureTable && i < material->textureCount; i++)
			{
				signature.push_back(static_cast<char>(material->textureTable[i].index));
			}

			signature.push_back('|');
			for (auto i = 0; material->constantTable && i < material->constantCount; i++)
			{
				signature.push_back(static_cast<char>(material->constantTable[i].index));
			}

			return signature;
		}

		std::string full_signature(const Material* material)
		{
			return std::format("{}|{}|{}|{}|{}|{}|{}|{}|{}", slot_signature(material), static_cast<unsigned int>(material->unknown10), material->cameraRegion,
				material->sortKey, material->unknown16, material->unknown17, std::string_view(material->unknown40, sizeof(material->unknown40)),
				material->unknown58, material->unknown5C);
		}

		control_material make_control_material(const Material* material)
		{
			control_material control{};
			control.techset = union_asset_hash(material);
			control.signature = full_signature(material);
			control.slot_signature = slot_signature(material);
			for (auto i = 0; material->textureTable && i < material->textureCount; i++)
			{
				const auto& texture = material->textureTable[i];
				control.textures.push_back({texture.index, texture.image ? hash_value(texture.image->name.value) : 0});
			}

			for (auto i = 0; material->constantTable && i < material->constantCount; i++)
			{
				const auto& constant = material->constantTable[i];
				control.constants.push_back({constant.index, to_constant_value(constant.literal)});
			}

			return control;
		}

		control_material make_control_material(const target::Material* material)
		{
			control_material control{};
			control.techset = union_asset_hash(material);
			std::memcpy(control.unknown48.data(), material->unknown48, control.unknown48.size());
			for (auto i = 0; material->unknown28 && i < material->unknown18Count; i++)
			{
				const auto entry = material->unknown28[i];
				const auto* image = material->textureTable[entry >> 8];
				control.textures.push_back({static_cast<unsigned char>(entry & 0xFF), image ? hash_value(image->name.value) : 0});
			}

			for (auto i = 0; material->unknown38 && i < material->unknown38Count; i++)
			{
				const auto entry = material->unknown38[i];
				control.constants.push_back({static_cast<unsigned char>(entry & 0xFF), to_constant_value(material->constantTable[entry >> 8])});
			}

			return control;
		}

		std::unordered_map<std::uint64_t, control_material> load_iw9_materials(const char* zone_name)
		{
			std::unordered_map<std::uint64_t, control_material> materials;
			const auto path = game_files::find_zone(zone_name);
			if (!path)
			{
				ZONETOOL_WARNING("IW9 control zone \"%s\" is missing", zone_name);
				return materials;
			}

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = zonetool::iw9::load_zone(*path);
			if (!zone)
			{
				return materials;
			}

			for (const auto& asset : zone->assets)
			{
				if (asset.referenced || asset.type != ASSET_TYPE_MATERIAL)
				{
					continue;
				}

				const auto* material = static_cast<const Material*>(asset.header);
				materials.emplace(hash_value(material->name.value), make_control_material(material));
			}

			return materials;
		}

		std::unordered_map<std::uint64_t, control_material> load_jup_materials(const char* zone_name)
		{
			std::unordered_map<std::uint64_t, control_material> materials;
			const auto path = game_files::find_zone(zone_name);
			if (!path)
			{
				ZONETOOL_WARNING("JUP control zone \"%s\" is missing", zone_name);
				return materials;
			}

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = target::load_zone(*path);
			if (!zone)
			{
				return materials;
			}

			for (const auto& asset : zone->assets)
			{
				if (asset.referenced || asset.type != target::ASSET_TYPE_MATERIAL)
				{
					continue;
				}

				const auto* material = static_cast<const target::Material*>(asset.header);
				materials.emplace(hash_value(material->name.value), make_control_material(material));
			}

			return materials;
		}

		template <typename T>
		std::optional<T> majority(const std::map<T, int>& votes)
		{
			const auto best = std::ranges::max_element(votes, {}, [](const auto& vote) { return vote.second; });
			if (best == votes.end())
			{
				return {};
			}

			return best->first;
		}

		template <typename T>
		void vote_slots(slot_votes<T>& votes, const std::vector<slot_value<T>>& source, const std::vector<slot_value<T>>& converted)
		{
			std::map<T, int> source_counts;
			for (const auto& source_slot : source)
			{
				source_counts[source_slot.value]++;
			}

			std::map<T, int> converted_counts;
			for (const auto& converted_slot : converted)
			{
				converted_counts[converted_slot.value]++;
			}

			for (const auto& source_slot : source)
			{
				votes.source_slots.emplace(source_slot.slot);
				for (const auto& converted_slot : converted)
				{
					if (source_slot.value != converted_slot.value)
					{
						continue;
					}

					if (source_slot.slot != converted_slot.slot
						&& (source_counts[source_slot.value] > 1 || converted_counts[converted_slot.value] > 1))
					{
						continue;
					}

					votes.moves[source_slot.slot][converted_slot.slot]++;
				}
			}

			for (const auto& converted_slot : converted)
			{
				votes.target_values[converted_slot.slot][converted_slot.value]++;
			}
		}

		template <typename T>
		void add_slot_moves(slot_moves& moves, const slot_votes<T>& votes)
		{
			for (const auto& [slot, targets] : votes.moves)
			{
				for (const auto& [target, count] : targets)
				{
					moves[slot][target] += count;
				}
			}
		}

		template <typename T>
		void make_slot_route(const slot_votes<T>& votes, const slot_moves& shared_moves, std::map<unsigned char, unsigned char>& slots, std::map<unsigned char, T>& defaults)
		{
			std::set<unsigned char> mapped;
			for (const auto slot : votes.source_slots)
			{
				std::vector<std::pair<int, unsigned char>> candidates;
				if (const auto moved = votes.moves.find(slot); moved != votes.moves.end())
				{
					for (const auto& [target, count] : moved->second)
					{
						candidates.emplace_back(count * 2 + (target == slot), target);
					}
				}
				else if (const auto shared = shared_moves.find(slot); shared != shared_moves.end() && votes.target_values.contains(*majority(shared->second)))
				{
					candidates.emplace_back(1, *majority(shared->second));
				}
				else if (votes.target_values.contains(slot))
				{
					candidates.emplace_back(1, slot);
				}

				std::ranges::sort(candidates, std::greater{});
				for (const auto& [score, target] : candidates)
				{
					if (mapped.emplace(target).second)
					{
						slots.emplace(slot, target);
						break;
					}
				}
			}

			for (const auto& [slot, values] : votes.target_values)
			{
				if (!mapped.contains(slot))
				{
					defaults.emplace(slot, *majority(values));
				}
			}
		}

		void add_routes(control_routes& routes, const std::unordered_map<std::uint64_t, control_material>& source,
			const std::unordered_map<std::uint64_t, control_material>& converted)
		{
			std::unordered_map<std::uint64_t, std::map<std::uint64_t, int>> techset_votes;
			for (const auto& [name, material] : source)
			{
				if (const auto found = converted.find(name); found != converted.end())
				{
					techset_votes[material.techset][found->second.techset]++;
				}
			}

			std::unordered_map<std::uint64_t, std::uint64_t> pairs;
			for (const auto& [techset, votes] : techset_votes)
			{
				pairs.emplace(techset, *majority(votes));
			}

			struct techset_votes
			{
				slot_votes<std::uint64_t> textures;
				slot_votes<constant_value> constants;
				const control_material* target_material;
			};

			std::unordered_map<std::uint64_t, techset_votes> votes;
			for (const auto& [name, material] : source)
			{
				const auto found = converted.find(name);
				if (found == converted.end() || pairs[material.techset] != found->second.techset)
				{
					continue;
				}

				auto& vote = votes[material.techset];
				vote.target_material = &found->second;
				vote_slots(vote.textures, material.textures, found->second.textures);
				vote_slots(vote.constants, material.constants, found->second.constants);
			}

			slot_moves texture_moves;
			slot_moves constant_moves;
			for (const auto& [techset, vote] : votes)
			{
				add_slot_moves(texture_moves, vote.textures);
				add_slot_moves(constant_moves, vote.constants);
			}

			for (const auto& [techset, vote] : votes)
			{
				if (routes.techsets.contains(techset))
				{
					continue;
				}

				techset_route route{};
				route.techset = vote.target_material->techset;
				route.unknown48 = vote.target_material->unknown48;
				make_slot_route(vote.textures, texture_moves, route.texture_slots, route.default_textures);
				make_slot_route(vote.constants, constant_moves, route.constant_slots, route.default_constants);
				routes.techsets.emplace(techset, std::move(route));
			}

			for (const auto& [name, material] : source)
			{
				if (routes.techsets.contains(material.techset))
				{
					routes.full_signatures.emplace(material.signature, material.techset);
					routes.slot_signatures.emplace(material.slot_signature, material.techset);
				}
			}
		}

		control_routes load_routes()
		{
			control_routes routes;
			for (const auto& [source_zone, target_zone] : control_maps)
			{
				const auto source = load_iw9_materials(source_zone);

				std::unordered_map<std::uint64_t, control_material> converted;
				{
					auto previous_files = game_files::exchange(target::definition().open_files(jup_folder()));
					const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });
					converted = load_jup_materials(target_zone);
				}

				add_routes(routes, source, converted);
			}

			return routes;
		}

		const control_routes& routes()
		{
			static const auto routes = load_routes();
			return routes;
		}

		const techset_route* find_route(const Material* asset)
		{
			const auto& control = routes();
			auto techset = union_asset_hash(asset);
			if (!control.techsets.contains(techset))
			{
				if (const auto found = control.full_signatures.find(full_signature(asset)); found != control.full_signatures.end())
				{
					techset = found->second;
				}
				else if (const auto slots = control.slot_signatures.find(slot_signature(asset)); slots != control.slot_signatures.end())
				{
					techset = slots->second;
				}
			}

			const auto route = control.techsets.find(techset);
			return route == control.techsets.end() ? nullptr : &route->second;
		}

		target::GfxImage* image_reference(const std::uint64_t hash, utils::memory::allocator& allocator)
		{
			const auto image = allocator.allocate<target::GfxImage>();
			image->name.value = hash;
			return image;
		}

		void convert_textures(const Material* asset, const techset_route& route, target::Material* converted, utils::memory::allocator& allocator)
		{
			std::map<unsigned char, std::uint64_t> slots(route.default_textures);
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				const auto& texture = asset->textureTable[i];
				const auto slot = route.texture_slots.find(texture.index);
				if (slot == route.texture_slots.end())
				{
					ZONETOOL_WARNING("material \"%s\": texture slot %u has no JUP slot and is dropped", xhash_name(asset->name).data(), texture.index);
					continue;
				}

				slots[slot->second] = texture.image ? hash_value(texture.image->name.value) : 0;
			}

			std::vector<std::uint64_t> images;
			std::vector<unsigned short> entries;
			for (const auto& [slot, image] : slots)
			{
				auto index = std::ranges::find(images, image) - images.begin();
				if (index == static_cast<std::ptrdiff_t>(images.size()))
				{
					images.push_back(image);
				}

				entries.push_back(static_cast<unsigned short>((index << 8) | slot));
			}

			converted->unknown18Count = static_cast<unsigned char>(entries.size());
			converted->unknown28 = allocator.allocate_array<unsigned short>(entries.size());
			std::ranges::copy(entries, converted->unknown28);
			converted->textureCount = static_cast<unsigned char>(images.size());
			converted->textureTable = allocator.allocate_array<target::GfxImage*>(images.size());
			for (std::size_t i = 0; i < images.size(); i++)
			{
				converted->textureTable[i] = image_reference(images[i], allocator);
			}
		}

		constant_value repack_constant_28(const vec4_t& literal, const constant_value& jup_default) // TODO: survey only (1787 of 1907)
		{
			const auto source = std::bit_cast<std::array<std::uint32_t, 4>>(to_constant_value(literal));
			auto packed = std::bit_cast<std::array<std::uint32_t, 4>>(jup_default);
			packed[0] = (packed[0] & 0xFC000000) | ((source[1] & 0xFFFF) << 6) | (source[3] & 0x3F);
			return std::bit_cast<constant_value>(packed);
		}

		constant_value repack_constant(const unsigned char index, const vec4_t& literal) // TODO: survey only
		{
			auto packed = std::bit_cast<std::array<std::uint32_t, 4>>(to_constant_value(literal));
			if (index <= 3)
			{
				packed[0] = (packed[0] & 0x7FFFF) | ((packed[0] >> 19) << 20);
			}

			if (index >= 1 && index <= 3)
			{
				packed[1] <<= 2;
			}

			if (index >= 4 && index <= 7 && (packed[2] & 0xFF00))
			{
				packed[2] += 0x100;
			}

			return std::bit_cast<constant_value>(packed);
		}

		void convert_constants(const Material* asset, const techset_route& route, target::Material* converted, utils::memory::allocator& allocator)
		{
			std::map<unsigned char, constant_value> slots(route.default_constants);
			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				const auto& constant = asset->constantTable[i];
				const auto slot = route.constant_slots.find(constant.index);
				if (slot == route.constant_slots.end() && constant.index == 28 && slots.contains(36))
				{
					slots[36] = repack_constant_28(constant.literal, slots[36]);
					continue;
				}

				if (slot == route.constant_slots.end())
				{
					ZONETOOL_WARNING("material \"%s\": constant slot %u has no JUP slot and is dropped", xhash_name(asset->name).data(), constant.index);
					continue;
				}

				slots[slot->second] = repack_constant(constant.index, constant.literal);
			}

			std::vector<constant_value> values;
			std::vector<unsigned short> entries;
			for (const auto& [slot, value] : slots)
			{
				auto index = std::ranges::find(values, value) - values.begin();
				if (index == static_cast<std::ptrdiff_t>(values.size()))
				{
					values.push_back(value);
				}

				entries.push_back(static_cast<unsigned short>((index << 8) | slot));
			}

			converted->unknown38Count = static_cast<unsigned char>(entries.size());
			converted->unknown38 = allocator.allocate_array<unsigned short>(entries.size());
			std::ranges::copy(entries, converted->unknown38);
			converted->constantCount = static_cast<unsigned char>(values.size());
			converted->constantTable = allocator.allocate_array<vec4_t>(values.size());
			for (std::size_t i = 0; i < values.size(); i++)
			{
				std::ranges::copy(values[i], converted->constantTable[i]);
			}
		}
	}

	zonetool::jup::Material* convert(Material* asset, utils::memory::allocator& allocator)
	{
		const auto* route = find_route(asset);
		if (!route)
		{
			ZONETOOL_WARNING("material \"%s\": no JUP techset for \"%s\"", xhash_name(asset->name).data(),
				xhash_name({union_asset_hash(asset)}).data());
			return nullptr;
		}

		const auto converted = allocator.allocate<target::Material>();
		converted->name.value = asset->name.value;
		converted->contents = asset->contents;
		converted->surfaceFlags = asset->surfaceFlags;
		converted->unknown10 = static_cast<target::MaterialUnknown10>(asset->unknown10);
		converted->cameraRegion = asset->cameraRegion;
		converted->sortKey = asset->sortKey;
		converted->unknown16 = asset->unknown16;
		converted->unknown17 = asset->unknown17;
		converted->unknown1A = asset->unknown1A;
		converted->unknown1D[0] = static_cast<char>(asset->textureAtlasRowCount);
		converted->unknown1D[1] = static_cast<char>(asset->textureAtlasColumnCount);
		if (converted->unknown10 == target::MATERIAL_UNKNOWN10_DECAL_VOLUME)
		{
			converted->decalVolumeMaterial = allocator.allocate<target::GfxDecalVolumeMaterial>();
			converted->decalVolumeMaterial->name.value = route->techset;
		}
		else
		{
			converted->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			converted->techniqueSet->name.value = route->techset;
			used_techsets.emplace(route->techset);
		}

		convert_textures(asset, *route, converted, allocator);
		convert_constants(asset, *route, converted, allocator);
		std::memcpy(converted->unknown48, route->unknown48.data(), route->unknown48.size());
		return converted;
	}

	void dump(Material* asset)
	{
		if (!dumped_materials.emplace(hash_value(asset->name.value)).second)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		if (!converted)
		{
			return;
		}

		target::material::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MATERIAL), target::asset_name_string(converted->name));
	}

	void dump_control_techsets()
	{
		dumped_materials.clear();
		if (used_techsets.empty())
		{
			return;
		}

		auto previous_files = game_files::exchange(target::definition().open_files(jup_folder()));
		const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

		for (const auto& control_map : control_maps)
		{
			const auto path = game_files::find_zone("techsets_"s + control_map.second);
			if (!path)
			{
				continue;
			}

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = target::load_zone(*path);
			if (!zone)
			{
				continue;
			}

			for (const auto& asset : zone->assets)
			{
				auto* techset = static_cast<target::MaterialTechniqueSet*>(asset.header);
				if (asset.referenced || asset.type != target::ASSET_TYPE_TECHNIQUE_SET || !used_techsets.erase(hash_value(techset->name.value)))
				{
					continue;
				}

				target::technique_set::dump(techset);
				add_csv_row(target::type_to_string(target::ASSET_TYPE_TECHNIQUE_SET), target::asset_name_string(techset->name));
			}
		}

		for (const auto techset : used_techsets)
		{
			add_csv_row(target::type_to_string(target::ASSET_TYPE_TECHNIQUE_SET), ","s + target::xhash_name({techset}));
		}

		used_techsets.clear();
	}
}
