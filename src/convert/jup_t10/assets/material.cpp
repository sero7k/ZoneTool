#include <std_include.hpp>

#include "../include.hpp"
#include "gfximage.hpp"
#include "material.hpp"
#include "techset_pairs.hpp"

#include <formats/xpak.hpp>
#include <io/game_files.hpp>
#include <jup/zone/loader.hpp>
#include <t10/xpak.hpp>
#include <utils/io.hpp>

namespace zonetool::jup::converter::t10::material
{
	namespace
	{
		namespace target = zonetool::t10;

		constexpr std::uint64_t xhash_value_mask = 0x7FFFFFFFFFFFFFFFull;

		std::uint64_t bare_hash(const std::uint64_t hash)
		{
			return hash & xhash_value_mask;
		}

		constexpr std::uint64_t jup_minimap_techset = 0x64804a97dad66dc8ull;
		constexpr std::uint64_t t10_minimap_techset = 0x59f1326d1bc11867ull;
		constexpr std::uint64_t jup_shadow_techset = 0x298a319b2739262eull;
		constexpr std::uint64_t t10_shadow_techset = 0x7b145432098ef071ull;
		constexpr std::uint64_t default_black_image = 0x4a882744bc523875ull;
		constexpr std::uint64_t default_white_image = 0x3c29eeff15212c37ull;
		constexpr std::uint32_t ts_flag_lit = 0x8u;
		constexpr std::uint32_t ts_flag_alpha_test = 0x20u;
		constexpr std::uint32_t ts_flag_backface_cull = 0x0C00u;
		constexpr std::uint32_t ts_flag_extra_features = 0x00017000u;

		bool is_tint_mask_slot(const unsigned char slot)
		{
			return slot == 0x57 || slot == 0x65 || slot == 0x73 || slot == 0x81;
		}

		const std::unordered_set<std::uint64_t> bo6_global_default_images = {
			0x4a882744bc523875ull,
			0x3c29eeff15212c37ull,
			0x5c2d1c3e952cb190ull,
			0x69bdf91e5df876f5ull,
			0x51618a6ea1648506ull,
			0x5c1a5cb2642a714eull,
		};

		const std::array<std::string, 9> jup_common_zones = {
			"code_post_gfx",
			"global_stream_mp",
			"ingame_base_mp",
			"global_shared_mp",
			"global",
			"ingame_shared_mp",
			"ingame_mp",
			"global_base_mp",
			"ingame",
		};

		struct slot_table
		{
			std::map<unsigned char, unsigned char> index_of_slot;
			std::map<unsigned char, std::vector<unsigned char>> slots_of_index;
		};

		slot_table read_slots(const unsigned short* entries, const unsigned char count)
		{
			slot_table table;
			for (auto i = 0; entries && i < count; i++)
			{
				const auto index = static_cast<unsigned char>(entries[i] >> 8);
				const auto slot = static_cast<unsigned char>(entries[i] & 0xFF);
				table.index_of_slot.try_emplace(slot, index);
				table.slots_of_index[index].emplace_back(slot);
			}

			return table;
		}

		std::set<unsigned char> slot_set(const unsigned short* entries, const unsigned char count)
		{
			std::set<unsigned char> slots;
			for (const auto& [slot, index] : read_slots(entries, count).index_of_slot)
			{
				slots.emplace(slot);
			}

			return slots;
		}

		int draw_bucket(const unsigned char camera_region, const unsigned char sort_key)
		{
			if (camera_region != 0)
			{
				return 2;
			}

			return sort_key >= 6 ? 1 : 0;
		}

		int layer_count(const std::set<unsigned char>& tex_slots, const std::set<unsigned char>& const_slots)
		{
			auto max_layer = 0;
			for (const auto slot : tex_slots)
			{
				if (slot >= 0x52 && slot < 0x52 + 0x0E * 4)
				{
					max_layer = std::max(max_layer, static_cast<int>((slot - 0x52) / 0x0E) + 1);
				}
			}

			for (const auto slot : const_slots)
			{
				if (slot >= 0x67 && slot < 0x67 + 0x0A * 4)
				{
					max_layer = std::max(max_layer, static_cast<int>((slot - 0x67) / 0x0A) + 1);
				}
			}

			return max_layer;
		}

		bool is_decal_volume(const Material* asset)
		{
			return asset->unknown10 == MATERIAL_UNKNOWN10_DECAL_VOLUME;
		}

		struct material_profile
		{
			bool sky;
			bool effect;
			bool world;
			bool model;
			bool lit;
			bool vblend;
			bool two_sided;
			bool alpha_test;
			std::uint32_t ts_extra;
			int bucket;
			int layers;
			std::set<unsigned char> tex_slots;
			std::set<unsigned char> const_slots;
		};

		void apply_techset_flags(material_profile& prof, const std::uint32_t ts_flags)
		{
			if (prof.bucket == 0 && !prof.sky && (ts_flags & ts_flag_lit) != 0)
			{
				prof.two_sided = (ts_flags & ts_flag_backface_cull) == 0;
				prof.alpha_test = (ts_flags & ts_flag_alpha_test) != 0;
				prof.ts_extra = ts_flags & ts_flag_extra_features;
			}
		}

		struct donor_candidate
		{
			const target::Material* material;
			material_profile profile;
		};

		const std::array<std::string, 4> donor_zones = {
			"mp_t10_nuketown",
			"mp_t10_sm_eclipse",
			"mp_t10_sm_vorkuta_mine",
			"mp_t10_sm_blitz",
		};

		const std::array<std::string, 12> techset_only_zones = {
			"global_stream_cfwd_mp",
			"mp_t10_canals",
			"mp_t10_dealership",
			"mp_t10_hideout",
			"mp_t10_island",
			"mp_t10_radar",
			"mp_t10_rm_firingrange2",
			"mp_t10_sm_bullet",
			"mp_t10_sm_capital",
			"mp_t10_sm_nomad",
			"mp_t10_sm_reserve",
			"mp_t10_vorkuta",
		};

		// TODO: stock T10 techsets by name; replace with a native techset port
		class donor_table
		{
		public:
			donor_table()
			{
				std::unordered_map<std::uint64_t, const target::Material*> t10_materials;
				for (const auto& zone_name : donor_zones)
				{
					const auto techsets = load_t10_zone("techsets_" + zone_name);
					for (const auto& asset : techsets.zone->assets)
					{
						if (!asset.referenced && asset.type == target::ASSET_TYPE_TECHNIQUE_SET)
						{
							const auto* ts = static_cast<const target::MaterialTechniqueSet*>(asset.header);
							this->techset_flags_.try_emplace(bare_hash(ts->name.value), static_cast<std::uint32_t>(ts->unknown8));
						}
					}

					const auto& zone = this->zones_.emplace_back(load_t10_zone(zone_name));
					for (const auto& asset : zone.zone->assets)
					{
						if (!asset.referenced && asset.type == target::ASSET_TYPE_IMAGE)
						{
							this->image_owners_.try_emplace(bare_hash(static_cast<const target::GfxImage*>(asset.header)->name.value), zone.db.get());
						}

						if (!asset.referenced && asset.type == target::ASSET_TYPE_GFXWORLD && zone_name == "mp_t10_sm_blitz")
						{
							const auto* world = static_cast<const target::GfxWorld*>(asset.header);
							if (world && world->data && world->data->weather.volumeCount && world->data->volumeLighting && world->data->volumeLighting[0])
							{
								this->blitz_pbg_ = world->data->volumeLighting[0];
							}
						}

						if (!asset.referenced && asset.type == target::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE && !this->impact_table_)
						{
							this->impact_table_ = static_cast<const target::ImpactTypeToImpactFxTable*>(asset.header);
						}

						if (!asset.referenced && asset.type == target::ASSET_TYPE_SURFACE_FX && !this->surface_fx_)
						{
							this->surface_fx_ = static_cast<const target::SurfaceFxTable*>(asset.header);
						}

						if (!asset.referenced && asset.type == target::ASSET_TYPE_MATERIAL)
						{
							const auto* material = static_cast<const target::Material*>(asset.header);
							if (material->unknown10 != target::MATERIAL_UNKNOWN10_DECAL_VOLUME && material->techniqueSet)
							{
								this->techset_counts_[bare_hash(material->techniqueSet->name.value)]++;
								t10_materials.try_emplace(bare_hash(material->name.value), material);
							}
						}
					}
				}

				for (const auto& [name, material] : t10_materials)
				{
					material_profile prof{};
					prof.sky = (material->unknownC & target::SURFACE_FLAG_SKY) != 0;
					prof.effect = (material->unknown10 & target::MATERIAL_UNKNOWN10_EFFECT) != 0;
					prof.world = (material->unknown10 & target::MATERIAL_UNKNOWN10_WORLD) != 0;
					prof.model = (material->unknown10 & target::MATERIAL_UNKNOWN10_MODEL) != 0;
					prof.lit = (material->unknown10 & target::MATERIAL_UNKNOWN10_LIT) != 0;
					prof.vblend = (material->unknown10 & target::MATERIAL_UNKNOWN10_VERTEX_BLEND) != 0;
					prof.bucket = draw_bucket(material->unknown18[0], material->unknown18[1]);
					apply_techset_flags(prof, this->techset_flags(material->techniqueSet->name.value));
					prof.tex_slots = slot_set(material->unknown30, material->unknown30Count);
					prof.const_slots = slot_set(material->unknown40, material->unknown40Count);
					prof.layers = layer_count(prof.tex_slots, prof.const_slots);
					this->candidates_.emplace_back(donor_candidate{material, std::move(prof)});
				}

				std::ranges::sort(this->candidates_, {}, [](const donor_candidate& entry) { return entry.material->name.value; });
				this->materials_ = std::move(t10_materials);
			}

			const target::Material* find_same_name(const std::uint64_t name) const
			{
				const auto entry = this->materials_.find(bare_hash(name));
				return entry != this->materials_.end() ? entry->second : nullptr;
			}

			const target::Material* find_by_techset(const std::uint64_t techset) const
			{
				const auto key = bare_hash(techset);
				for (const auto& candidate : this->candidates_)
				{
					if (bare_hash(candidate.material->techniqueSet->name.value) == key)
					{
						return candidate.material;
					}
				}

				return nullptr;
			}

			const std::vector<donor_candidate>& candidates() const
			{
				return this->candidates_;
			}

			int techset_count(const std::uint64_t techset) const
			{
				const auto entry = this->techset_counts_.find(bare_hash(techset));
				return entry != this->techset_counts_.end() ? entry->second : 0;
			}

			std::uint32_t techset_flags(const std::uint64_t techset) const
			{
				const auto entry = this->techset_flags_.find(bare_hash(techset));
				return entry != this->techset_flags_.end() ? entry->second : 0u;
			}

			bool owns_image(const std::uint64_t name) const
			{
				return this->image_owners_.contains(bare_hash(name));
			}

			database* image_owner(const std::uint64_t name) const
			{
				const auto entry = this->image_owners_.find(bare_hash(name));
				return entry != this->image_owners_.end() ? entry->second : nullptr;
			}

			const target::GfxWorldWeatherVolumeLighting* blitz_pbg() const
			{
				return this->blitz_pbg_;
			}

			const target::ImpactTypeToImpactFxTable* impact_table() const
			{
				return this->impact_table_;
			}

			const target::SurfaceFxTable* surface_fx() const
			{
				return this->surface_fx_;
			}

		private:
			std::vector<t10_zone> zones_;
			std::unordered_map<std::uint64_t, database*> image_owners_;
			std::unordered_map<std::uint64_t, int> techset_counts_;
			std::unordered_map<std::uint64_t, std::uint32_t> techset_flags_;
			std::vector<donor_candidate> candidates_;
			std::unordered_map<std::uint64_t, const target::Material*> materials_;
			const target::GfxWorldWeatherVolumeLighting* blitz_pbg_{};
			const target::ImpactTypeToImpactFxTable* impact_table_{};
			const target::SurfaceFxTable* surface_fx_{};
		};

		const donor_table& donors()
		{
			static const donor_table table;
			return table;
		}

		struct minimap_record
		{
			std::uint64_t orig_name;
			const target::Material* donor;
			std::uint64_t image_hash;
			unsigned int contents;
			unsigned int surface_flags;
			unsigned char camera_region;
			unsigned char sort_key;
			unsigned char unknown16;
			unsigned char unknown17;
			unsigned char unknown1D[3];
		};

		std::set<std::uint64_t> used_techsets;
		std::map<std::uint64_t, target::GfxImage*> donor_images;
		std::unordered_set<std::uint64_t> referenced_source_images;
		std::map<std::uint64_t, std::set<unsigned int>> layer_masks;
		std::map<std::uint64_t, std::uint64_t> external_materials;
		std::optional<minimap_record> minimap_info;

		std::uint64_t request_external_material(const std::uint64_t name, const std::uint64_t target_name)
		{
			return external_materials.try_emplace(name, target_name).first->second;
		}

		template <typename T>
		T* name_reference(const std::uint64_t name, utils::memory::allocator& allocator)
		{
			auto* reference = allocator.allocate<T>();
			reference->name.value = name;
			return reference;
		}

		void copy_common_fields(const Material* asset, target::Material& converted)
		{
			converted.name.value = asset->name.value;
			converted.unknown8 = convert_contents(asset->contents);
			converted.unknownC = asset->surfaceFlags;
			converted.unknown18[0] = asset->cameraRegion;
			converted.unknown18[1] = asset->sortKey;
			converted.unknown18[2] = asset->unknown16;
			converted.unknown18[3] = asset->unknown17;
			std::memcpy(converted.unknown25, asset->unknown1D, sizeof(converted.unknown25));
			converted.unknown20 = asset->unknown1A;
		}

		void dump_decal_volume(const Material* asset, utils::memory::allocator& allocator)
		{
			target::Material converted{};
			copy_common_fields(asset, converted);
			converted.unknown10 = target::MATERIAL_UNKNOWN10_DECAL_VOLUME;
			std::memcpy(&converted.bufferLayout, asset->unknown48, sizeof(converted.bufferLayout));
			if (asset->decalVolumeMaterial)
			{
				converted.decalVolumeMaterial = name_reference<target::GfxDecalVolumeMaterial>(asset->decalVolumeMaterial->name.value, allocator);
			}

			target::material::dump(&converted);
		}

		std::optional<unsigned char> convert_texture_slot(const unsigned char slot)
		{
			if (slot < 0x14)
			{
				return static_cast<unsigned char>(0x52 + 0x0E * (slot & 3) + (slot >> 2));
			}

			if (slot >= 0x1E && slot < 0x2A)
			{
				const auto layered = slot - 0x1E;
				return static_cast<unsigned char>(0x52 + 0x0E * (layered & 3) + 5 + (layered >> 2));
			}

			if (slot == 0x4A || slot == 0x55 || (slot >= 0x57 && slot <= 0x5C))
			{
				return static_cast<unsigned char>(slot - 0x2C);
			}

			switch (slot)
			{
			case 0x14:
				return 0x00;
			case 0x15:
				return 0x01;
			case 0x16:
				return 0x02;
			case 0x1B:
				return 0x03;
			case 0x1C:
				return 0x04;
			case 0x1D:
				return 0x05;
			case 0x2E:
				return 0x06;
			case 0x42:
				return 0x18;
			case 0x43:
				return 0x19;
			case 0x44:
				return 0x1A;
			case 0x54:
				return 0x28;
			}

			return {};
		}

		std::optional<unsigned char> convert_constant_slot(const unsigned char slot)
		{
			if (slot < 0x1C)
			{
				return static_cast<unsigned char>(0x67 + 0x0A * (slot & 3) + (slot >> 2));
			}

			if (slot == 0x63 || (slot >= 0x66 && slot <= 0x6A))
			{
				return static_cast<unsigned char>(slot - 0x2A);
			}

			switch (slot)
			{
			case 0x20:
				return 0x04;
			case 0x24:
				return 0x08;
			case 0x27:
				return 0x0B;
			case 0x28:
				return 0x0D;
			case 0x29:
				return 0x0E;
			case 0x2A:
				return 0x0F;
			case 0x30:
				return 0x15;
			case 0x31:
				return 0x16;
			case 0x32:
				return 0x17;
			case 0x33:
				return 0x18;
			case 0x34:
				return 0x19;
			case 0x37:
				return 0x1B;
			case 0x38:
				return 0x1C;
			case 0x39:
				return 0x1D;
			case 0x3A:
				return 0x1E;
			case 0x40:
				return 0x24;
			case 0x60:
				return 0x35;
			case 0x61:
				return 0x36;
			case 0x62:
				return 0x37;
			}

			return {};
		}

		using constant_bits = std::array<std::uint32_t, 4>;

		std::uint32_t convert_bit(const std::uint32_t value, const std::uint32_t from, const std::uint32_t to)
		{
			return (value & from) ? to : 0u;
		}

		target::MaterialUnknown10 convert_flags(const std::uint32_t flags)
		{
			return static_cast<target::MaterialUnknown10>((flags & 0x6) | convert_bit(flags, 0x2000, 0x800) | convert_bit(flags, 0x4000, 0x1000)
				| convert_bit(flags, 0x8000, 0x2000) | convert_bit(flags, 0x10000, 0x4000) | convert_bit(flags, 0x20000, 0x8000)
				| convert_bit(flags, 0x80000, 0x20000) | convert_bit(flags, 0x100000, 0x40000) | convert_bit(flags, 0x200000, 0x100000)
				| convert_bit(flags, 0x400000, 0x200000));
		}

		// TODO: techset specific bits; a native techset port replaces them
		constant_bits convert_global_flags(const constant_bits& source, const std::uint64_t jup_techset, const std::uint64_t t10_techset)
		{
			static const std::unordered_set<std::uint64_t> jup_bit_d2_4 = {
				0x7101a2356846635bull, 0x65c4da0dd2af3d30ull, 0x7803534c67fbab48ull, 0x2bcbe527e39201d4ull,
			};
			static const std::unordered_set<std::uint64_t> t10_bit_d2_c = {
				0x58ea14506e6f9a06ull, 0x4c2c8c7e2e7a1907ull, 0x7e05a49188e70258ull,
			};
			static const std::unordered_set<std::uint64_t> jup_bit_d1_800000 = {
				0x1d72a171eee1c37dull, 0x65c4da0dd2af3d30ull, 0x2090e91bc5e6767full, 0x7803534c67fbab48ull,
				0x5b05d81facf4b23bull, 0x6408466090d74671ull, 0x607f9778994affa9ull, 0x71cc3bc6ab7003c0ull,
			};

			constant_bits result{0, 0, 0x3F80, 0};
			result[0] = (source[0] & 0x1F) | ((source[1] & 0x40) ? 0x180 : 0x80) | convert_bit(source[0], 0x40, 0x20000)
				| convert_bit(source[0], 0x20000, 0x40000) | (source[0] & 0x03C00000) << 1
				| convert_bit(source[0], 0x40000000, 0x20000000) | convert_bit(source[1], 0x2, 0x80000000);
			result[1] = convert_bit(source[1], 0x4, 0x1) | convert_bit(source[1], 0x8, 0x2) | convert_bit(source[1], 0x10, 0x4)
				| convert_bit(source[1], 0x20, 0x8) | convert_bit(source[1], 0x40, 0x10) | convert_bit(source[1], 0x80, 0x20)
				| convert_bit(source[1], 0x20000, 0x800) | convert_bit(source[1], 0x80000, 0x4000);

			if (jup_bit_d2_4.contains(jup_techset))
			{
				result[2] |= 0x4;
			}

			if (t10_bit_d2_c.contains(t10_techset))
			{
				result[2] |= 0xC;
			}

			if (jup_bit_d1_800000.contains(jup_techset))
			{
				result[1] |= 0x800000;
			}

			return result;
		}

		std::map<unsigned char, constant_bits> read_constants(const Material* asset)
		{
			std::map<unsigned char, constant_bits> constants;
			for (const auto& [slot, index] : read_slots(asset->unknown38, asset->unknown38Count).index_of_slot)
			{
				if (index < asset->constantCount)
				{
					std::memcpy(constants[slot].data(), asset->constantTable[index], sizeof(constant_bits));
				}
			}

			return constants;
		}

		std::array<bool, 4> find_used_layers(const std::map<unsigned char, constant_bits>& constants)
		{
			const auto flags = constants.find(0x24);
			std::array<bool, 4> used{true, true, true, true};
			for (unsigned char layer = 1; layer < used.size(); layer++)
			{
				used[layer] = flags != constants.end() ? (flags->second[0] & (0x400u << layer)) != 0 : constants.contains(layer);
			}

			return used;
		}

		bool has_layer_masks(const std::map<unsigned char, constant_bits>& constants)
		{
			const auto flags = constants.find(0x24);
			return flags != constants.end() && (flags->second[0] & 0x80);
		}

		constant_bits make_material_constant(const Material* asset, const std::map<unsigned char, constant_bits>& constants)
		{
			const auto soft_fade = constants.find(0x35);
			return {0, 0, soft_fade != constants.end() ? soft_fade->second[0] : 0, (asset->surfaceFlags >> 19) & 0x3F};
		}

		void write_textures(target::Material& converted, const std::vector<std::pair<unsigned char, std::uint64_t>>& textures,
			utils::memory::allocator& allocator)
		{
			std::vector<std::uint64_t> images;
			converted.unknown30Count = static_cast<unsigned char>(textures.size());
			converted.unknown30 = allocator.allocate_array<unsigned short>(textures.size());
			for (auto i = 0u; i < textures.size(); i++)
			{
				const auto& [slot, image] = textures[i];
				const auto index = std::ranges::find(images, image) - images.begin();
				if (index == static_cast<std::ptrdiff_t>(images.size()))
				{
					images.emplace_back(image);
				}

				converted.unknown30[i] = static_cast<unsigned short>(index << 8 | slot);
			}

			converted.textureCount = static_cast<unsigned char>(images.size());
			converted.textureTable = allocator.allocate_array<target::GfxImage*>(images.size());
			for (auto i = 0u; i < images.size(); i++)
			{
				converted.textureTable[i] = images[i] ? name_reference<target::GfxImage>(images[i], allocator) : nullptr;
			}
		}

		void write_constants(target::Material& converted, const std::vector<std::pair<unsigned char, constant_bits>>& constants,
			utils::memory::allocator& allocator)
		{
			std::vector<constant_bits> values;
			converted.unknown40Count = static_cast<unsigned char>(constants.size());
			converted.unknown40 = allocator.allocate_array<unsigned short>(constants.size());
			for (auto i = 0u; i < constants.size(); i++)
			{
				const auto& [slot, value] = constants[i];
				const auto index = std::ranges::find(values, value) - values.begin();
				if (index == static_cast<std::ptrdiff_t>(values.size()))
				{
					values.emplace_back(value);
				}

				converted.unknown40[i] = static_cast<unsigned short>(index << 8 | slot);
			}

			converted.constantCount = static_cast<unsigned char>(values.size());
			converted.constantTable = allocator.allocate_array<vec4_t>(values.size());
			std::memcpy(converted.constantTable, values.data(), values.size() * sizeof(vec4_t));
		}

		std::set<unsigned char> converted_slot_set(const unsigned short* entries, const unsigned char count,
			std::optional<unsigned char>(*convert_slot)(unsigned char))
		{
			std::set<unsigned char> slots;
			for (const auto slot : slot_set(entries, count))
			{
				if (const auto target_slot = convert_slot(slot))
				{
					slots.emplace(*target_slot);
				}
			}

			return slots;
		}

		material_profile make_jup_profile(const Material* asset)
		{
			material_profile prof{};
			prof.sky = (asset->surfaceFlags & SURFACE_FLAG_SKY) != 0;
			prof.effect = (asset->unknown10 & MATERIAL_UNKNOWN10_EFFECT) != 0;
			prof.world = (asset->unknown10 & MATERIAL_UNKNOWN10_WORLD) != 0;
			prof.model = (asset->unknown10 & MATERIAL_UNKNOWN10_MODEL) != 0;
			prof.lit = (asset->unknown10 & MATERIAL_UNKNOWN10_LIT) != 0;
			prof.vblend = (asset->unknown10 & MATERIAL_UNKNOWN10_VERTEX_BLEND) != 0;
			prof.bucket = draw_bucket(asset->cameraRegion, asset->sortKey);
			const auto ts_flags = asset->techniqueSet ? static_cast<std::uint32_t>(asset->techniqueSet->unknown8) : 0u;
			apply_techset_flags(prof, ts_flags);
			prof.tex_slots = converted_slot_set(asset->unknown28, asset->unknown18Count, convert_texture_slot);
			prof.const_slots = converted_slot_set(asset->unknown38, asset->unknown38Count, convert_constant_slot);
			prof.layers = layer_count(prof.tex_slots, prof.const_slots);
			return prof;
		}

		bool matches_domain(const material_profile& src, const material_profile& cand, const bool require_bucket)
		{
			if (cand.sky != src.sky || cand.effect != src.effect || cand.world != src.world || cand.model != src.model)
			{
				return false;
			}

			if (cand.lit != src.lit)
			{
				return false;
			}

			if (require_bucket && cand.bucket != src.bucket)
			{
				return false;
			}

			if (require_bucket && src.bucket == 0 && !src.sky &&
				(cand.two_sided != src.two_sided || cand.alpha_test != src.alpha_test))
			{
				return false;
			}

			return true;
		}

		int score_candidate(const material_profile& src, const donor_candidate& entry, const donor_table& table)
		{
			const auto& cand = entry.profile;
			auto score = 0;

			if (cand.layers == src.layers)
			{
				score += 1000;
			}
			else
			{
				score -= 200 * std::abs(cand.layers - src.layers);
			}

			if (src.world && cand.vblend == src.vblend)
			{
				score += 200;
			}

			if (cand.tex_slots == src.tex_slots && cand.const_slots == src.const_slots)
			{
				score += 400;
			}

			auto matched_tex = 0;
			for (const auto slot : src.tex_slots)
			{
				if (cand.tex_slots.contains(slot))
				{
					matched_tex++;
				}
			}

			const auto missing_tex = static_cast<int>(src.tex_slots.size()) - matched_tex;
			auto kept_owned = 0;
			auto kept_global = 0;
			const auto* mat = entry.material;
			for (auto i = 0; mat->unknown30 && i < mat->unknown30Count; i++)
			{
				const auto slot = static_cast<unsigned char>(mat->unknown30[i] & 0xFF);
				if (src.tex_slots.contains(slot))
				{
					continue;
				}

				const auto idx = mat->unknown30[i] >> 8;
				const auto* img = idx < mat->textureCount ? mat->textureTable[idx] : nullptr;
				if (img && table.owns_image(img->name.value))
				{
					kept_owned++;
				}
				else
				{
					kept_global++;
				}
			}

			auto matched_const = 0;
			for (const auto slot : src.const_slots)
			{
				if (cand.const_slots.contains(slot))
				{
					matched_const++;
				}
			}

			score += 25 * matched_tex - 30 * missing_tex - 40 * kept_owned - 5 * kept_global;
			score += 2 * matched_const;
			if (cand.ts_extra != src.ts_extra)
			{
				score -= 250;
			}
			score += std::min(table.techset_count(mat->techniqueSet->name.value), 80);
			return score;
		}

		const target::Material* find_best_with_techset(const material_profile& src, const std::uint64_t techset)
		{
			const auto& table = donors();
			const target::Material* best{};
			auto best_score = std::numeric_limits<int>::min();
			for (const auto& entry : table.candidates())
			{
				if (bare_hash(entry.material->techniqueSet->name.value) != techset)
				{
					continue;
				}

				const auto score = score_candidate(src, entry, table);
				if (score > best_score)
				{
					best_score = score;
					best = entry.material;
				}
			}

			return best;
		}

		const target::Material* find_best_in_domain(const material_profile& src, const bool require_bucket)
		{
			const auto& table = donors();
			const target::Material* best{};
			auto best_score = std::numeric_limits<int>::min();

			for (const auto& entry : table.candidates())
			{
				if (!matches_domain(src, entry.profile, require_bucket))
				{
					continue;
				}

				const auto score = score_candidate(src, entry, table);
				if (score > best_score)
				{
					best_score = score;
					best = entry.material;
				}
			}

			return best;
		}

		const target::Material* find_donor(const Material* asset)
		{
			if (!asset->techniqueSet)
			{
				return nullptr;
			}

			const auto& table = donors();
			if (bare_hash(asset->techniqueSet->name.value) == jup_minimap_techset)
			{
				if (const auto* minimap = table.find_by_techset(t10_minimap_techset))
				{
					return minimap;
				}
			}

			const auto src = make_jup_profile(asset);
			if (const auto* same = table.find_same_name(asset->name.value))
			{
				material_profile cand{};
				cand.sky = (same->unknownC & target::SURFACE_FLAG_SKY) != 0;
				cand.world = (same->unknown10 & target::MATERIAL_UNKNOWN10_WORLD) != 0;
				cand.model = (same->unknown10 & target::MATERIAL_UNKNOWN10_MODEL) != 0;
				cand.lit = (same->unknown10 & target::MATERIAL_UNKNOWN10_LIT) != 0;
				cand.bucket = draw_bucket(same->unknown18[0], same->unknown18[1]);
				apply_techset_flags(cand, table.techset_flags(same->techniqueSet->name.value));
				if (matches_domain(src, cand, true))
				{
					return same;
				}
			}

			if (const auto techset = techset_pairs::find_surface(bare_hash(asset->techniqueSet->name.value)))
			{
				if (const auto* best = find_best_with_techset(src, *techset))
				{
					return best;
				}
			}

			if (const auto* best = find_best_in_domain(src, true))
			{
				return best;
			}

			if (const auto* best = find_best_in_domain(src, false))
			{
				return best;
			}

			const target::Material* fallback{};
			auto best_score = std::numeric_limits<int>::min();
			for (const auto& entry : table.candidates())
			{
				if (entry.profile.sky != src.sky)
				{
					continue;
				}

				const auto score = score_candidate(src, entry, table);
				if (score > best_score)
				{
					best_score = score;
					fallback = entry.material;
				}
			}

			return fallback;
		}

		std::map<unsigned char, std::uint64_t> convert_textures(const Material* asset)
		{
			std::map<unsigned char, std::uint64_t> images;
			for (const auto& [slot, index] : read_slots(asset->unknown28, asset->unknown18Count).index_of_slot)
			{
				const auto target_slot = convert_texture_slot(slot);
				if (target_slot && index < asset->textureCount)
				{
					const auto* image = asset->textureTable[index];
					images.try_emplace(*target_slot, image ? bare_hash(image->name.value) : 0ull);
				}
			}

			return images;
		}

		std::uint64_t find_texture(const Material* asset, const unsigned char slot)
		{
			const auto slots = read_slots(asset->unknown28, asset->unknown18Count).index_of_slot;
			const auto entry = slots.find(slot);
			if (entry == slots.end() || entry->second >= asset->textureCount || !asset->textureTable[entry->second])
			{
				return 0;
			}

			return bare_hash(asset->textureTable[entry->second]->name.value);
		}

		void reference_source_image(const std::uint64_t image)
		{
			if (image)
			{
				referenced_source_images.emplace(image);
			}
		}

		std::uint64_t get_layer_mask(const std::uint64_t image, const unsigned char layer)
		{
			if (layer == 1)
			{
				return image;
			}

			layer_masks[image].emplace(layer - 1);
			return gfximage::get_channel_name(image, layer - 1);
		}

		void dump_effect(const Material* asset, const techset_pairs::effect_pair& pair, utils::memory::allocator& allocator)
		{
			target::Material converted{};
			copy_common_fields(asset, converted);
			converted.unknown10 = convert_flags(asset->unknown10 & ~MATERIAL_UNKNOWN10_GPU_PARTICLE);
			converted.unknown23[0] = -1;
			converted.techniqueSet = name_reference<target::MaterialTechniqueSet>(pair.t10, allocator);
			used_techsets.emplace(pair.t10);

			const auto images = convert_textures(asset);
			for (const auto& image : images | std::views::values)
			{
				reference_source_image(image);
			}

			write_textures(converted, {images.begin(), images.end()}, allocator);

			const auto jup_constants = read_constants(asset);
			std::map<unsigned char, constant_bits> constants;
			for (const auto& [slot, value] : jup_constants)
			{
				if (const auto target_slot = convert_constant_slot(slot))
				{
					constants.try_emplace(*target_slot, value);
				}
			}

			if (const auto layer = constants.find(0x69); layer != constants.end())
			{
				layer->second[0] |= 0x80000000;
			}

			if (jup_constants.contains(0x61))
			{
				constants[0x38] = {};
			}
			else
			{
				constants[0x08] = {pair.global_flags, 0, 0, 0};
				constants[0x6E] = make_material_constant(asset, jup_constants);
			}

			write_constants(converted, {constants.begin(), constants.end()}, allocator);

			converted.layerTextureCount = static_cast<unsigned char>(std::distance(images.lower_bound(0x52), images.end()));
			converted.layerConstantCount = static_cast<unsigned char>(std::distance(constants.lower_bound(0x67), constants.end()));
			converted.bufferLayout.unknown0 = pair.buffer_layout[0];
			converted.bufferLayout.unknown4 = pair.buffer_layout[1];
			converted.bufferLayout.unknown10 = pair.buffer_layout[2];
			converted.bufferLayout.unknown14 = pair.buffer_layout[3];
			converted.bufferLayout.unknown1C = pair.buffer_layout[4];
			converted.bufferLayout.unknown20 = pair.buffer_layout[5];
			converted.bufferLayout.layerCount = 1;
			converted.bufferLayout.bufferSize = pair.buffer_layout[6];
			target::material::dump(&converted);
		}

		void dump_layer_masks(const GfxImage* image)
		{
			const auto entry = layer_masks.find(bare_hash(image->name.value));
			if (entry == layer_masks.end())
			{
				return;
			}

			std::erase_if(entry->second, [&](const unsigned int channel) { return gfximage::dump_channel(image, channel); });
			if (entry->second.empty())
			{
				layer_masks.erase(entry);
			}
		}

		const techset_pairs::effect_pair* find_effect_pair(const Material* asset)
		{
			if (!(asset->unknown10 & MATERIAL_UNKNOWN10_EFFECT) || !asset->techniqueSet)
			{
				return nullptr;
			}

			return techset_pairs::find_effect(bare_hash(asset->techniqueSet->name.value));
		}

		bool is_shadow_caster(const Material* asset)
		{
			return asset->techniqueSet && bare_hash(asset->techniqueSet->name.value) == jup_shadow_techset;
		}

		void dump_shadow_caster(const Material* asset, utils::memory::allocator& allocator)
		{
			target::Material converted{};
			copy_common_fields(asset, converted);
			converted.unknown10 = target::MATERIAL_UNKNOWN10_MODEL;
			converted.unknown23[0] = -1;
			converted.techniqueSet = name_reference<target::MaterialTechniqueSet>(t10_shadow_techset, allocator);
			converted.bufferLayout.layerCount = 1;
			converted.bufferLayout.bufferSize = 0x28;
			used_techsets.emplace(t10_shadow_techset);
			target::material::dump(&converted);
		}

		void dump_lit(const Material* asset, utils::memory::allocator& allocator)
		{
			const auto name = get_asset_name(ASSET_TYPE_MATERIAL, asset);
			const auto* donor_material = find_donor(asset);
			if (!donor_material)
			{
				ZONETOOL_WARNING("material \"%s\" has no T10 donor techset", name.data());
				return;
			}

			auto converted = *donor_material;
			copy_common_fields(asset, converted);
			converted.techniqueSet = name_reference<target::MaterialTechniqueSet>(bare_hash(donor_material->techniqueSet->name.value), allocator);
			used_techsets.emplace(bare_hash(donor_material->techniqueSet->name.value));

			auto source_images = convert_textures(asset);
			if (asset->techniqueSet && bare_hash(asset->techniqueSet->name.value) == jup_minimap_techset)
			{
				minimap_record rec{};
				rec.orig_name = bare_hash(asset->name.value);
				rec.donor = donor_material;
				rec.image_hash = find_texture(asset, 0x55);
				rec.contents = asset->contents;
				rec.surface_flags = asset->surfaceFlags;
				rec.camera_region = asset->cameraRegion;
				rec.sort_key = asset->sortKey;
				rec.unknown16 = asset->unknown16;
				rec.unknown17 = asset->unknown17;
				std::memcpy(rec.unknown1D, asset->unknown1D, sizeof(rec.unknown1D));
				minimap_info = rec;
			}

			const auto jup_constants = read_constants(asset);
			const auto used_layers = find_used_layers(jup_constants);
			const auto masks = has_layer_masks(jup_constants) ? find_texture(asset, 0x32) : 0ull;
			for (unsigned char layer = 1; masks && layer < used_layers.size(); layer++)
			{
				source_images[static_cast<unsigned char>(0x5C + 0x0E * layer)] = used_layers[layer] ? get_layer_mask(masks, layer) : default_white_image;
			}

			std::vector<std::pair<unsigned char, std::uint64_t>> textures;
			for (auto i = 0; i < donor_material->unknown30Count; i++)
			{
				const auto slot = static_cast<unsigned char>(donor_material->unknown30[i] & 0xFF);
				auto* donor_image = donor_material->textureTable[donor_material->unknown30[i] >> 8];
				auto image = donor_image ? bare_hash(donor_image->name.value) : 0ull;

				const auto source = source_images.find(slot);
				if (source != source_images.end())
				{
					image = source->second;
					if (image == default_black_image && is_tint_mask_slot(slot))
					{
						image = default_white_image;
					}

					reference_source_image(image);
					source_images.erase(source);
				}
				else if (image)
				{
					if (donors().owns_image(image))
					{
						ZONETOOL_WARNING("material \"%s\" keeps donor image hash_%016llx in slot 0x%02X", name.data(), image, slot);
					}

					donor_images.try_emplace(image, donor_image);
				}

				textures.emplace_back(slot, image);
			}

			write_textures(converted, textures, allocator);
			for (const auto& [slot, image] : source_images)
			{
				const auto layer = slot >= 0x52 ? (slot - 0x52) / 0x0E : 0;
				if (image && !bo6_global_default_images.contains(image) && used_layers[layer])
				{
					ZONETOOL_WARNING("material \"%s\": T10 techset has no texture slot 0x%02X, image hash_%016llx is lost", name.data(), slot, image);
				}
			}

			std::map<unsigned char, constant_bits> source_constants;
			for (const auto& [slot, value] : jup_constants)
			{
				if (const auto target_slot = convert_constant_slot(slot))
				{
					source_constants.try_emplace(*target_slot, value);
				}
			}

			const auto jup_techset = bare_hash(asset->techniqueSet->name.value);
			const auto t10_techset = bare_hash(donor_material->techniqueSet->name.value);
			std::vector<std::pair<unsigned char, constant_bits>> constants;
			for (auto i = 0; i < donor_material->unknown40Count; i++)
			{
				const auto slot = static_cast<unsigned char>(donor_material->unknown40[i] & 0xFF);
				constant_bits value;
				std::memcpy(value.data(), donor_material->constantTable[donor_material->unknown40[i] >> 8], sizeof(value));

				const auto source = source_constants.find(slot);
				const auto has_source = source != source_constants.end();
				if (has_source)
				{
					const auto donor_value = value;
					value = source->second;
					if (slot == 0x08)
					{
						value = convert_global_flags(value, jup_techset, t10_techset);
					}
					else if (slot == 0x15)
					{
						value[3] = donor_value[3];
					}
				}

				if (slot >= 0x67 && slot < 0x67 + 0x0A * 4)
				{
					const auto is_used = used_layers[(slot - 0x67) / 0x0A];
					switch ((slot - 0x67) % 0x0A)
					{
					case 0:
						value[1] = (value[1] & ~(has_source ? 0x404u : 0x400u)) | (is_used ? 0x400u : 0u);
						break;
					case 2:
						value[0] |= 0x80000000;
						break;
					case 6:
						value[3] = 0x38003C00;
						break;
					case 7:
						value = make_material_constant(asset, jup_constants);
						break;
					case 8:
						value = {0x3800, 0x781E03C0, 0, 0x3C003C00};
						break;
					}
				}

				source_constants.erase(slot);
				constants.emplace_back(slot, value);
			}

			write_constants(converted, constants, allocator);
			for (const auto& [slot, value] : source_constants)
			{
				const auto layer = slot >= 0x67 ? (slot - 0x67) / 0x0A : 0;
				if (value != constant_bits{} && used_layers[layer])
				{
					ZONETOOL_WARNING("material \"%s\": T10 techset has no constant slot 0x%02X", name.data(), slot);
				}
			}

			converted.unknown10 = convert_flags(asset->unknown10);
			target::material::dump(&converted);
		}
	}

	unsigned int convert_contents(const unsigned int contents)
	{
		return contents == 0x2C73B6C0 ? 0x2E73B6C0 : contents;
	}

	void dump(Material* asset)
	{
		utils::memory::allocator allocator;
		if (is_decal_volume(asset))
		{
			dump_decal_volume(asset, allocator);
		}
		else if (const auto* pair = find_effect_pair(asset))
		{
			dump_effect(asset, *pair, allocator);
		}
		else if (is_shadow_caster(asset))
		{
			dump_shadow_caster(asset, allocator);
		}
		else
		{
			dump_lit(asset, allocator);
		}

		add_csv_row(target::type_to_string(target::ASSET_TYPE_MATERIAL), get_asset_name(ASSET_TYPE_MATERIAL, asset));
	}

	void dump(GfxDecalVolumeMaterial* asset)
	{
		constexpr std::array<int, 6> source_channels{0, 1, 2, 4, 3, 5};

		target::GfxDecalVolumeMaterial converted{};
		converted.name.value = asset->name.value;
		utils::memory::allocator allocator;
		for (auto i = 0u; i < source_channels.size(); i++)
		{
			const auto* image = asset->channels[source_channels[i]];
			converted.channels[i] = image ? name_reference<target::GfxImage>(image->name.value, allocator) : nullptr;
		}

		converted.flags = asset->flags;
		converted.packedColorTint = asset->packedColorTint;
		converted.unknown64 = asset->unknown64;
		converted.alphaDissolveParms = asset->alphaDissolveParms;
		converted.emissiveScale = asset->emissiveScale;
		converted.unknown6E = asset->unknown72;
		converted.packedDisplacementScaleAndBias = asset->packedDisplacementScaleAndBias;
		converted.displacementCutoffDistance = asset->displacementCutoffDistance;
		converted.displacementCutoffFalloff = asset->displacementCutoffFalloff;
		converted.packedTemperatureBaseAndScale = asset->packedTemperatureBaseAndScale;
		converted.textureAtlasRowCount = asset->textureAtlasRowCount;
		converted.textureAtlasColumnCount = asset->textureAtlasColumnCount;
		converted.unknown82 = asset->unknown86;
		converted.unknown83 = asset->unknown87;

		target::decal_volume_material::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_DECAL_VOLUME_MATERIAL),
			target::get_asset_name(target::ASSET_TYPE_DECAL_VOLUME_MATERIAL, &converted));
	}

	std::uint64_t reference_effect_material(const Material* asset, const bool is_gpu)
	{
		const auto name = bare_hash(asset->name.value);
		if (asset->techniqueSet || asset->decalVolumeMaterial)
		{
			return name;
		}

		if (techset_pairs::is_missing_in_t10(name))
		{
			return request_external_material(name, name);
		}

		if (is_gpu)
		{
			return request_external_material(name, target::xhash(std::format("hash_{:016x}_cpu", name)).value);
		}

		return name;
	}

	std::uint64_t reference_model_material(const Material* asset)
	{
		const auto name = bare_hash(asset->name.value);
		if (asset->techniqueSet || asset->decalVolumeMaterial)
		{
			return name;
		}

		return request_external_material(name, target::xhash(std::format("hash_{:016x}_model", name)).value);
	}

	void dump_missing_jup_materials()
	{
		for (const auto& zone_name : jup_common_zones)
		{
			if (external_materials.empty())
			{
				break;
			}

			const auto path = game_files::find_zone(zone_name);
			if (!path)
			{
				continue;
			}

			auto db = db_create();
			db_scope scope(*db);
			const auto zone = zonetool::jup::load_zone(*path, {}, [](const XAssetType type)
			{
				return type == ASSET_TYPE_MATERIAL;
			});

			for (const auto& loaded : zone->assets)
			{
				if (loaded.referenced || loaded.type != ASSET_TYPE_MATERIAL)
				{
					continue;
				}

				auto material = *static_cast<Material*>(loaded.header);
				const auto entry = external_materials.find(bare_hash(material.name.value));
				if (entry == external_materials.end())
				{
					continue;
				}

				ZONETOOL_INFO("material hash_%016llx comes from the JUP zone \"%s\"", entry->first, zone_name.data());
				material.name.value = entry->second;
				external_materials.erase(entry);
				dump(&material);
			}
		}

		for (const auto& name : external_materials | std::views::keys)
		{
			ZONETOOL_WARNING("JUP material hash_%016llx was not found in common zones", name);
		}

		external_materials.clear();
	}

	void dump_missing_jup_images()
	{
		db_enum_assets(ASSET_TYPE_IMAGE, [](void* header)
		{
			dump_layer_masks(static_cast<const GfxImage*>(header));
		});

		std::unordered_set<std::uint64_t> missing;
		for (const auto hash : referenced_source_images)
		{
			if (!gfximage::is_dumped(hash) && !bo6_global_default_images.contains(hash))
			{
				missing.emplace(hash);
			}
		}

		referenced_source_images.clear();
		std::erase_if(missing, [](const std::uint64_t image) { return gfximage::is_dumped(image); });
		if (missing.empty() && layer_masks.empty())
		{
			return;
		}

		const auto initial_count = missing.size();
		auto resolved = 0u;
		for (const auto& zone_name : jup_common_zones)
		{
			if (missing.empty() && layer_masks.empty())
			{
				break;
			}

			const auto path = game_files::find_zone(zone_name);
			if (!path)
			{
				continue;
			}

			auto db = db_create();
			db_scope scope(*db);
			const auto zone = zonetool::jup::load_zone(*path, {}, [](const XAssetType type)
			{
				return type == ASSET_TYPE_IMAGE;
			});

			for (const auto& loaded : zone->assets)
			{
				if (loaded.referenced || loaded.type != ASSET_TYPE_IMAGE)
				{
					continue;
				}

				auto* image = static_cast<GfxImage*>(loaded.header);
				dump_layer_masks(image);
				if (missing.erase(bare_hash(image->name.value)))
				{
					gfximage::dump(image);
					resolved++;
				}
			}
		}

		for (const auto& [image, channels] : layer_masks)
		{
			ZONETOOL_WARNING("layer mask hash_%016llx has no source pixels, %zu layers use the full weight", image, channels.size());
			for (const auto channel : channels)
			{
				gfximage::dump_white_channel(gfximage::get_channel_name(image, channel));
			}
		}

		layer_masks.clear();
		std::erase_if(missing, [](const std::uint64_t image) { return gfximage::is_dumped(image); });
		ZONETOOL_INFO("resolved %u of %zu external JUP common images", resolved, initial_count);
		for (const auto hash : missing)
		{
			ZONETOOL_WARNING("external JUP image hash_%016llx was not found in common zones", hash);
		}
	}

	void dump_minimap_alias(const std::string& zone_name)
	{
		if (!minimap_info)
		{
			return;
		}

		const auto alias_name = "compass_map_" + zone_name;
		const auto alias_hash = target::xhash(alias_name).value;
		if (alias_hash == minimap_info->orig_name)
		{
			minimap_info.reset();
			return;
		}

		utils::memory::allocator allocator;
		const auto* donor_material = minimap_info->donor;
		target::Material converted;
		std::memcpy(&converted, donor_material, sizeof(converted));
		converted.name.value = alias_hash;
		converted.unknown8 = convert_contents(minimap_info->contents);
		converted.unknownC = minimap_info->surface_flags;
		converted.unknown18[0] = minimap_info->camera_region;
		converted.unknown18[1] = minimap_info->sort_key;
		converted.unknown18[2] = minimap_info->unknown16;
		converted.unknown18[3] = minimap_info->unknown17;
		std::memcpy(converted.unknown25, minimap_info->unknown1D, sizeof(converted.unknown25));
		converted.techniqueSet = name_reference<target::MaterialTechniqueSet>(donor_material->techniqueSet->name.value, allocator);
		converted.textureCount = 1;
		converted.textureTable = allocator.allocate_array<target::GfxImage*>(1);
		converted.textureTable[0] = minimap_info->image_hash ? name_reference<target::GfxImage>(minimap_info->image_hash, allocator) : nullptr;
		converted.unknown30Count = 1;
		converted.unknown30 = allocator.allocate_array<unsigned short>(1);
		converted.unknown30[0] = 0x0029;
		converted.constantCount = 1;
		converted.constantTable = allocator.allocate_array<vec4_t>(1);
		converted.constantTable[0][0] = 1.0f;
		converted.constantTable[0][1] = 1.0f;
		converted.constantTable[0][2] = 1.0f;
		converted.constantTable[0][3] = 1.0f;
		converted.unknown40Count = 1;
		converted.unknown40 = allocator.allocate_array<unsigned short>(1);
		converted.unknown40[0] = 0x0035;

		target::material::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MATERIAL), target::get_asset_name(target::ASSET_TYPE_MATERIAL, &converted));
		minimap_info.reset();
	}

	const target::GfxWorldWeatherVolumeLighting* stock_pbg_baseline()
	{
		return donors().blitz_pbg();
	}

	const target::ImpactTypeToImpactFxTable* stock_impact_table()
	{
		return donors().impact_table();
	}

	const target::SurfaceFxTable* stock_surface_fx()
	{
		return donors().surface_fx();
	}

	bool find_jup_grading_clut(const std::string& clut_name, const std::function<void(const GfxGradingClut*)>& callback)
	{
		const auto target_hash = bare_hash(xhash_from_name(clut_name).value);
		const auto is_target = [&](const GfxGradingClut* clut)
		{
			const auto* image = clut->hdrClutImage;
			return bare_hash(clut->name.value) == target_hash && image && !(image->flags & IMG_FLAG_STREAMED) && image->pixels.residentData;
		};

		const GfxGradingClut* found{};
		db_enum_assets(ASSET_TYPE_GRADING_CLUT, [&](void* header)
		{
			const auto* clut = static_cast<const GfxGradingClut*>(header);
			if (!found && is_target(clut))
			{
				found = clut;
			}
		});

		if (found)
		{
			callback(found);
			return true;
		}

		for (const auto& zone_name : jup_common_zones)
		{
			const auto path = game_files::find_zone(zone_name);
			if (!path)
			{
				continue;
			}

			auto db = db_create();
			db_scope scope(*db);
			const auto zone = zonetool::jup::load_zone(*path, {}, [](const XAssetType type)
			{
				return type == ASSET_TYPE_GRADING_CLUT || type == ASSET_TYPE_IMAGE;
			});

			for (const auto& loaded : zone->assets)
			{
				if (!loaded.referenced && loaded.type == ASSET_TYPE_GRADING_CLUT && is_target(static_cast<const GfxGradingClut*>(loaded.header)))
				{
					callback(static_cast<const GfxGradingClut*>(loaded.header));
					return true;
				}
			}
		}

		return false;
	}

	void register_donor_image(target::GfxImage* image)
	{
		if (image)
		{
			if (const auto key = bare_hash(image->name.value))
			{
				donor_images.try_emplace(key, image);
			}
		}
	}

	void dump_donor_images()
	{
		if (donor_images.empty())
		{
			return;
		}

		const auto& table = donors();
		auto previous_files = game_files::exchange(target::definition().open_files(t10_folder()));
		const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

		for (const auto& [name, image] : donor_images)
		{
			const auto image_name = target::get_asset_name(target::ASSET_TYPE_IMAGE, image);
			auto* owner = table.image_owner(name);
			if (!owner)
			{
				add_csv_row(target::type_to_string(target::ASSET_TYPE_IMAGE), "," + image_name);
				continue;
			}

			db_scope scope(*owner);

			auto converted = *image;
			if ((converted.flags & target::IMG_FLAG_STREAMED) && converted.streams)
			{
				gfximage::trim_to_present_streams(converted, image_name, target::xpak::read);
			}

			target::gfx_image::dump(&converted);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_IMAGE), image_name);
		}

		donor_images.clear();
	}

	void dump_donor_techsets(const std::string& zone_name)
	{
		dump_donor_images();
		if (used_techsets.empty())
		{
			return;
		}

		std::string csv;
		std::vector<std::string> zones(donor_zones.begin(), donor_zones.end());
		std::ranges::copy_if(techset_only_zones, std::back_inserter(zones), [](const std::string& zone) { return has_t10_zone("techsets_" + zone); });
		for (const auto& donor_zone : zones)
		{
			if (used_techsets.empty())
			{
				break;
			}

			const auto techsets = load_t10_zone("techsets_" + donor_zone);
			for (const auto& loaded : techsets.zone->assets)
			{
				if (loaded.referenced || loaded.type != target::ASSET_TYPE_TECHNIQUE_SET)
				{
					continue;
				}

				auto* techset = static_cast<target::MaterialTechniqueSet*>(loaded.header);
				if (used_techsets.erase(bare_hash(techset->name.value)))
				{
					db_scope scope(*techsets.db);
					target::technique_set::dump(techset);
					csv += std::format("techset,{}\n", target::get_asset_name(target::ASSET_TYPE_TECHNIQUE_SET, techset));
				}
			}
		}

		for (const auto techset : used_techsets)
		{
			csv += std::format("techset,,hash_{:016x}\n", techset);
		}

		used_techsets.clear();
		filesystem::file file("techsets_" + zone_name + ".csv");
		file.open("wb");
		file.write(csv);
		file.close();
	}
}
