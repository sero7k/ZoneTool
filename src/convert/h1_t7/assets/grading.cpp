#include <std_include.hpp>
#include "geometry.hpp"
#include "grading.hpp"
#include "image.hpp"
#include "stock.hpp"
#include "text_file.hpp"

namespace zonetool::h1::converter::t7::grading
{
	namespace
	{
		namespace target = zonetool::t7;

		using geometry::vec3;

		constexpr auto table_size = 32u;
		constexpr auto band_count = 32u; // stock page, one table for each volume

		struct film_settings
		{
			float contrast;
			float brightness;
			float desaturation;
			float desaturation_dark;
			vec3 light;
			vec3 medium;
			vec3 dark;
		};

		struct tone_curve
		{
			float exposure;
			float black;
			float white;
			float crossover;
			float shoulder;
			float toe;
		};

		std::optional<film_settings> read_film(const std::string& map_name)
		{
			const auto text = text_file::read_rawfile(std::format("vision/{}.vision", map_name));
			if (text.empty())
			{
				return {};
			}

			static const std::regex pair(R"re((\w+)\s+"([^"]*)")re");
			std::map<std::string, std::string> values;
			for (std::sregex_iterator match(text.begin(), text.end(), pair), end; match != end; ++match)
			{
				values[(*match)[1].str()] = (*match)[2].str();
			}

			const auto number = [&](const std::string& key, const float missing)
			{
				const auto found = values.find(key);
				return found != values.end() ? std::strtof(found->second.data(), nullptr) : missing;
			};
			const auto color = [&](const std::string& key)
			{
				vec3 result{1.0f, 1.0f, 1.0f};
				if (const auto found = values.find(key); found != values.end())
				{
					std::istringstream(found->second) >> result[0] >> result[1] >> result[2];
				}

				return result;
			};
			if (number("r_filmEnable", 0.0f) == 0.0f)
			{
				return film_settings{1.0f, 0.0f, 0.0f, 0.0f, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}};
			}

			return film_settings{number("r_filmContrast", 1.0f), number("r_filmBrightness", 0.0f), number("r_filmDesaturation", 0.0f), number("r_filmDesaturationDark", 0.0f),
				color("r_filmLightTint"), color("r_filmMediumTint"), color("r_filmDarkTint")};
		}

		struct veil_law // color = scene x picture + glow x blurred picture (h1_1.4 0x140083A10, 0x1400EEA40)
		{
			float scene;
			float glow;
		};

		veil_law read_veil(const std::map<std::string, std::string>& values)
		{
			const auto number = [&](const std::string& key, const float fallback)
			{
				const auto found = values.find(key);
				return found != values.end() ? std::strtof(found->second.data(), nullptr) : fallback;
			};
			return number("veil", 0.0f) != 0.0f ? veil_law{number("veilbackgroundstrength", 1.0f), number("veilstrength", 0.0f)} : veil_law{1.0f, 0.0f};
		}

		std::optional<tone_curve> read_tone(const std::string& map_name)
		{
			const auto values = text_file::read_table(std::format("maps/createart/{}_lightsets_hdr.csv", map_name));
			if (!values.contains("tonemapwhite"))
			{
				return {};
			}

			const auto number = [&](const std::string& key)
			{
				return std::strtof(values.at(key).data(), nullptr);
			};
			return tone_curve{std::exp2(number("tonemaplightexposureadjust")) * read_veil(values).scene, number("tonemapblack"), number("tonemapwhite"), number("tonemapcrossover"), number("tonemapshoulder"), number("tonemaptoe")}; // TODO: dark maps, the curve over the light
		}

		float get_target_signal(const float exposed) // tone curve of BO3, place in the table
		{
			const auto x = std::clamp(std::log2(exposed + 0.00873f) * 0.072703f + 0.598206f, 0.0f, 1.0f);
			return std::clamp(((((7.712947f * x - 19.311527f) * x + 14.275167f) * x - 2.490045f) * x + 0.878083f) * x - 0.06691f, 0.0f, 1.0f);
		}

		float get_exposed_value(const float signal)
		{
			auto low = 0.0f;
			auto high = 64.0f;
			for (auto i = 0; i < 48; i++)
			{
				const auto middle = (low + high) * 0.5f;
				(get_target_signal(middle) < signal ? low : high) = middle;
			}

			return (low + high) * 0.5f;
		}

		float take_back_glow(const float signal, const veil_law& veil) // exposed value without what the screen blend of BO3 adds too much on bright surfaces
		{
			constexpr auto surface = 0.05f, usual_light = 0.1f; // the blend is right on this surface, see set_veil
			const auto exposed = get_exposed_value(signal), glow = usual_light * veil.glow / veil.scene;
			const auto before = get_target_signal(surface);
			const auto amount = (get_target_signal(surface + glow) - before) / (1.0f - before);
			return signal > amount ? std::min(exposed, get_exposed_value((signal - amount) / (1.0f - amount)) + glow) : exposed;
		}

		float apply_curve(const tone_curve& tone, const float exposed) // sub_9E020, tonemap_blur_filmic
		{
			const auto shoulder = std::pow(tone.shoulder, 0.25f);
			const auto toe = tone.toe * tone.toe;
			const auto range = (1.0f - toe) * (tone.crossover - tone.black);
			const auto middle = range / ((1.0f - shoulder) * (tone.white - tone.crossover) + range);
			const auto value = exposed < tone.crossover ? middle * (1.0f - toe) * (exposed - tone.black) / (tone.crossover - (1.0f - toe) * tone.black - toe * exposed)
				: middle + (1.0f - middle) * (exposed - tone.crossover) / (shoulder * exposed + (1.0f - shoulder) * tone.white - tone.crossover);
			return std::clamp(value, 0.0f, 1.0f);
		}

		float to_screen(const float light)
		{
			return light <= 0.0031308f ? light * 12.92f : 1.055f * std::pow(light, 1.0f / 2.4f) - 0.055f;
		}

		float to_table_signal(const float screen) // the table holds rec. 709, the screen shows sRGB
		{
			const auto light = screen <= 0.04045f ? screen / 12.92f : std::pow((screen + 0.055f) / 1.055f, 2.4f);
			return light < 0.018f ? light * 4.5f : 1.099f * std::pow(light, 0.45f) - 0.099f;
		}

		vec3 apply_film(const film_settings& film, const vec3& color) // postfx_color2
		{
			const auto luma = color[0] * 0.299f + color[1] * 0.587f + color[2] * 0.114f;
			const auto gray = std::lerp(film.desaturation_dark, film.desaturation, luma);
			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				const auto tint = film.dark[i] + (2.0f * (film.medium[i] - film.dark[i]) + (film.light[i] + film.dark[i] - 2.0f * film.medium[i]) * luma) * luma;
				result[i] = std::clamp(std::lerp(color[i], luma, gray) * tint * film.contrast + film.brightness + 0.5f - 0.5f * film.contrast, 0.0f, 1.0f);
			}

			return result;
		}

		target::GfxImage* dump_table(const std::string& name, const tone_curve& tone, const veil_law& veil, const film_settings& film, utils::memory::allocator& allocator)
		{
			constexpr auto target_key = 0.18f;
			std::array<float, table_size> inputs{};
			for (auto i = 0u; i < table_size; i++)
			{
				const auto exposed = take_back_glow(static_cast<float>(i) / (table_size - 1), veil) * tone.exposure / target_key;
				inputs[i] = to_screen(apply_curve(tone, exposed));
			}

			auto* image = allocator.allocate<target::GfxImage>();
			image->name = allocator.duplicate_string(name);
			image->hash = image::hash_name(name);
			image->semantic = target::IMG_SEMANTIC_LUT_TPAGE;
			image->mapType = target::MAPTYPE_2D;
			image->category = target::IMG_CATEGORY_LOAD_FROM_FILE;
			image->width = image->width1 = table_size * table_size;
			image->height = image->height1 = table_size * band_count;
			image->depth = 1;
			image->levelCount = image->levelCount1 = 1;
			image->alignment = 16;
			image->format = DXGI_FORMAT_R10G10B10A2_UNORM;

			const auto band_texels = static_cast<std::size_t>(table_size) * table_size * table_size;
			auto* texels = allocator.allocate_array<std::uint32_t>(band_texels * band_count);
			for (auto i = std::size_t{}; i < band_texels; i++)
			{
				const auto x = i % image->width, y = i / image->width;
				const auto color = apply_film(film, {inputs[x % table_size], inputs[y], inputs[x / table_size]});
				texels[i] = 3u << 30;
				for (auto c = 0; c < 3; c++)
				{
					texels[i] |= static_cast<std::uint32_t>(std::lround(to_table_signal(color[c]) * 1023.0f)) << (c * 10);
				}
			}

			for (auto band = 1u; band < band_count; band++)
			{
				std::copy_n(texels, band_texels, texels + band * band_texels);
			}

			image->pixels = reinterpret_cast<target::byte*>(texels);
			image->totalSize = static_cast<std::uint32_t>(band_texels * band_count * sizeof(std::uint32_t));
			write_asset(target::ASSET_TYPE_IMAGE, image, name);
			return image;
		}
	}

	float meter_law::get_exposure(const float light) const
	{
		constexpr auto to_level = 2.35f;
		const auto ev = light + to_ev;
		auto level = this->levels.front();
		for (std::size_t i = 1; i < this->evs.size(); i++)
		{
			if (ev > this->evs[i - 1])
			{
				level = std::lerp(this->levels[i - 1], this->levels[i], std::min((ev - this->evs[i - 1]) / (this->evs[i] - this->evs[i - 1]), 1.0f));
			}
		}

		return light - level + to_level;
	}

	float meter_law::get_usual_light() const
	{
		return (this->evs[1] + this->evs[2]) * 0.5f - to_ev;
	}

	std::optional<meter_law> read_meter_law(const std::string& map_name)
	{
		const auto values = text_file::read_table(std::format("maps/createart/{}_lightsets_hdr.csv", map_name));
		meter_law law{};
		constexpr std::array names{"dark", "mid", "light"};
		for (std::size_t i = 0; i < names.size(); i++)
		{
			const auto ev = values.find(std::format("tonemap{}ev", names[i])), level = values.find(std::format("tonemap{}exposureadjust", names[i]));
			if (ev == values.end() || level == values.end())
			{
				return {};
			}

			law.evs[i] = std::strtof(ev->second.data(), nullptr);
			law.levels[i] = std::strtof(level->second.data(), nullptr);
		}

		return law.evs[0] < law.evs[1] && law.evs[1] < law.evs[2] ? std::optional(law) : std::nullopt;
	}

	void set_veil(const std::string& map_name, target::GfxVBLOOMGPU& bloom)
	{
		const auto law = read_veil(text_file::read_table(std::format("maps/createart/{}_lightsets_hdr.csv", map_name)));
		const std::array<float*, 5> weights{bloom.vRGB1, bloom.vRGB2, bloom.vRGB3, bloom.vRGB4, bloom.vRGB5};
		for (auto* row : {bloom.vLUM1, bloom.vLUM2, bloom.vLUM3, bloom.vLUM4, bloom.vLUM5, bloom.vLOB})
		{
			std::fill_n(row, 3, 0.0f);
		}

		for (auto* row : weights)
		{
			std::fill_n(row, 3, 0.0f);
		}

		if (law.glow <= 0.0f || law.scene <= 0.0f)
		{
			return;
		}

		const auto get_amount = [&](const float light) // BO3 adds the bloom as a screen over the place in the table (bloom_apply_lut), right for a surface in the shade
		{
			constexpr auto surface = 0.05f;
			const auto before = get_target_signal(surface);
			const auto amount = (get_target_signal(surface + light * law.glow / law.scene) - before) / (1.0f - before);
			return amount < 0.081f ? amount / 4.5f : std::pow((amount + 0.099f) / 1.099f, 1.0f / 0.45f);
		};
		const auto get_knee = [](const float light, const float scale) { return light * scale / (1.0f + light * scale); };
		constexpr auto low = 0.05f, high = 0.5f, brightest = 16.0f;
		const auto largest = get_amount(brightest);
		const auto steepness = std::log(get_amount(low) / largest) / std::log(get_amount(high) / largest);
		auto input_scale = 0.001f;
		for (auto step = 1000.0f; step > 0.001f; step *= 0.5f)
		{
			const auto scale = input_scale + step;
			input_scale = std::log(get_knee(low, scale)) < steepness * std::log(get_knee(high, scale)) ? input_scale : scale;
		}

		constexpr std::array shares{0.0f, 0.05f, 0.1f, 0.25f, 0.6f}; // the glow of MWR spreads over 8 to 17 % of the picture, measured on mp_crash
		const std::array<float*, 5> radius_rows{bloom.vLIB, bloom.vLIW, bloom.vLIG, bloom.vLOB, bloom.vLOW};
		for (auto i = 0u; i < shares.size(); i++)
		{
			std::fill_n(weights[i], 3, shares[i]);
			radius_rows[i][3] = std::exp2(i + 1.0f) * std::pow(std::numbers::phi_v<float>, static_cast<float>(i)) * std::numbers::sqrt3_v<float>; // BO3 blurs with a box
		}

		const auto power = std::log(get_amount(high) / largest) / std::log(get_knee(high, input_scale));
		bloom.vRGB1[3] = input_scale; // rows as in t9_t7 set_bloom
		bloom.vLUM1[3] = 0.2126f;
		bloom.vRGB2[3] = 0.7152f;
		bloom.vLUM2[3] = 0.0722f;
		bloom.vRGB3[3] = 1.0f;
		bloom.vLUM3[3] = 1.0f;
		std::fill_n(bloom.vLIB, 3, 0.0f);
		std::fill_n(bloom.vLIW, 3, 1.0f);
		std::fill_n(bloom.vLIG, 3, power);
		std::fill_n(bloom.vLOW, 3, std::sqrt(largest));
		for (auto* row : {bloom.vMXR, bloom.vMXG, bloom.vMXB})
		{
			std::fill_n(row, 3, 0.0f);
		}

		bloom.vMXR[0] = bloom.vMXG[1] = bloom.vMXB[2] = 1.0f;
		ZONETOOL_INFO("veil \"%s\": picture x %g + glow x %g, scale %g power %g, light 0.05 0.5 16 adds %g %g %g", map_name.data(), law.scene, law.glow, input_scale, power, get_amount(low), get_amount(high), largest);
	}

	void dump(const map_source& map)
	{
		const auto* source = static_cast<const target::Material*>(stock::find_first(target::ASSET_TYPE_MATERIAL, [](const void* header)
		{
			const auto* material = static_cast<const target::Material*>(header);
			return material->info.name && std::string_view(material->info.name) == "luts_t7_default" && material->textureCount == 1 && material->textureTable[0].image && material->techniqueSet;
		}));
		auto* picture = source ? source->textureTable[0].image : nullptr;
		if (!picture || !picture->name || (picture->name[0] != ',' && (picture->streamedPartCount || !picture->pixels)))
		{
			ZONETOOL_WARNING("grading \"%s\": no stock BO3 grade, the map has none", map.name.data());
			return;
		}

		utils::memory::allocator allocator;
		const auto name = "luts_" + map.name;
		auto* converted = allocator.allocate<target::Material>();
		*converted = *source;
		converted->info.name = allocator.duplicate_string(name);
		converted->enemyMaterial = nullptr;
		const auto film = read_film(map.name);
		const auto tone = read_tone(map.name);
		if (film && tone)
		{
			converted->textureTable = allocator.allocate<target::MaterialTextureDef>();
			*converted->textureTable = source->textureTable[0];
			picture = dump_table("img_luts_" + map.name, *tone, read_veil(text_file::read_table(std::format("maps/createart/{}_lightsets_hdr.csv", map.name))), *film, allocator);
			converted->textureTable->image = picture;
		}
		else
		{
			ZONETOOL_WARNING("grading \"%s\": %s is missing, the map keeps the stock BO3 grade", map.name.data(), film ? "the lightset" : "the vision file");
			if (picture->name[0] != ',')
			{
				write_asset(target::ASSET_TYPE_IMAGE, picture, picture->name);
			}
		}

		const std::string techset = source->techniqueSet->name;
		if (techset[0] != ',' && mark_written(target::ASSET_TYPE_TECHNIQUE_SET, techset))
		{
			write_asset(target::ASSET_TYPE_TECHNIQUE_SET, source->techniqueSet, techset);
		}

		write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
		ZONETOOL_INFO("grading \"%s\": techset \"%s\", picture \"%s\"", map.name.data(), techset.data(), picture->name);
	}
}
