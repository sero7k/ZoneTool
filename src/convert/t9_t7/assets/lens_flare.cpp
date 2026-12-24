#include <std_include.hpp>

#include "../include.hpp"
#include "../look.hpp"
#include "comworld.hpp"
#include "image.hpp"
#include "lens_flare.hpp"

#include <random>

namespace zonetool::t9::converter::t7::lens_flare
{
	namespace
	{
		namespace target = zonetool::t7;

		const Klf* find_sun_flare(const Lighting* lighting)
		{
			for (auto i = 0u; lighting && lighting->volumes && i < lighting->volumeCount; i++)
			{
				const auto* klf = lighting->volumes[i].modelRefs[0].klf;
				const auto* loaded = klf ? static_cast<const Klf*>(db_find_asset(ASSET_TYPE_KLF, klf->name)) : nullptr;
				klf = loaded ? loaded : klf;
				if (klf && klf->entries && klf->records && klf->entryCount)
				{
					return klf;
				}
			}

			return nullptr;
		}

		std::vector<float> make_values(const KlfSpread& spread, const std::uint32_t count) // TODO: the generator of Cold War is not known, the places of random quads differ
		{
			std::mt19937 generator(spread.seed);
			std::vector<float> values(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto random = static_cast<float>(generator()) / static_cast<float>(std::mt19937::max());
				values[i] = spread.base + spread.step * static_cast<float>(i) + spread.random * random;
			}

			return values;
		}

		target::NewLensflareSpread convert(const KlfSpread& source)
		{
			return {source.base, source.step, source.random, source.seed};
		}

		target::NewLensflarePlace convert(const KlfPlace& source)
		{
			return {convert(source.spread), source.flags};
		}

		target::NewLensflareGradient convert(const KlfGradient& source)
		{
			target::NewLensflareGradient converted{source.mode};
			std::ranges::copy(source.values, converted.values);
			return converted;
		}

		bool is_equal(const KlfGradient& first, const KlfGradient& second)
		{
			return first.mode == second.mode && std::ranges::equal(first.values, second.values);
		}

		target::GfxImage* reference_image(const std::optional<std::string>& name, utils::memory::allocator& allocator)
		{
			if (!name)
			{
				return nullptr;
			}

			auto* image = allocator.allocate<target::GfxImage>();
			image->name = allocator.duplicate_string(*name);
			return image;
		}

		target::NewLensflareElement convert_element(const KlfEntry& source, const KlfRecord& record, utils::memory::allocator& allocator)
		{
			target::NewLensflareElement converted{};
			converted.name = source.name ? allocator.duplicate_string(source.name) : nullptr;
			converted.count = source.quadCount;
			converted.turn = {source.turnBase, source.turnStep, source.turnRandom, source.turnSeed};
			for (auto axis = 0; axis < 2; axis++)
			{
				converted.position[axis] = convert(source.position[axis]);
				converted.offset[axis] = convert(source.offset[axis]);
				converted.size[axis] = convert(source.size[axis]);
			}

			converted.flags = source.flags[0];
			converted.scaleType = static_cast<target::LensflareScaleType>(source.flags[1]);
			converted.scaleGradient.modes[0] = static_cast<target::LensflareGradientMode>(source.flags[2]);
			std::ranges::copy(source.color, converted.color);
			for (auto i = 0; i < 2; i++)
			{
				converted.distanceRamps[i] = {source.distanceCurve[i * 2], source.distanceCurve[i * 2 + 1]};
			}

			converted.distanceScale = source.distanceCurve[4];
			converted.distanceBias = source.distanceCurve[5];
			converted.distancePower = source.distanceCurve[6];
			converted.intensity = source.intensity * get_look().lens_flare;
			converted.tilt = record.tilt;
			converted.image = source.image ? reference_image(image::dump_flare(source.image, record.pictureDesaturation, {record.pivot[0] * 2.0f, record.pivot[1] * 2.0f}, record.pictureShare == 0.0f), allocator) : nullptr;
			return converted;
		}

		target::NewLensflareLook convert_look(const KlfRecord& source, const bool wide, const std::string& name)
		{
			if (!is_equal(source.size[0], source.size[1])) // TODO: BO3 has one size curve for both axes
			{
				ZONETOOL_WARNING("lens flare \"%s\": the size curve of the %s axis is used for both", name.data(), wide ? "x" : "y");
			}

			target::NewLensflareLook look{};
			look.flags = source.flags;
			look.screenShare = source.scale;
			look.pictureShare = source.pictureShare;
			look.tilt = source.tilt;
			std::ranges::copy(source.turnScale, look.turnScale);
			std::ranges::copy(source.turnOffset, look.turnOffset);
			look.offset = convert(source.offset[0]);
			look.size = convert(source.size[wide ? 0 : 1]);
			look.brightness = convert(source.brightness);
			look.turn = convert(source.turn);
			return look;
		}

		void add_quads(const KlfEntry& source, const KlfRecord& record, const std::uint32_t element, std::vector<target::NewLensflareQuad>& quads)
		{
			const auto count = source.quadCount;
			const std::array position{make_values(source.position[0].spread, count), make_values(source.position[1].spread, count)};
			const std::array offset{make_values(source.offset[0].spread, count), make_values(source.offset[1].spread, count)};
			const std::array size{make_values(source.size[0], count), make_values(source.size[1], count)};
			const auto turn = make_values({source.turnBase, source.turnStep, source.turnRandom, source.turnSeed}, count);
			for (auto i = 0u; i < count; i++)
			{
				auto& quad = quads.emplace_back();
				const auto cosine = std::cos(turn[i]);
				const auto sine = std::sin(turn[i]);
				quad.axes[0][0] = cosine;
				quad.axes[0][1] = -sine;
				quad.axes[1][0] = sine;
				quad.axes[1][1] = cosine;
				quad.element = element;
				for (auto axis = 0; axis < 2; axis++)
				{
					quad.position[axis] = position[axis][i];
					quad.offset[axis] = offset[axis][i];
					quad.size[axis] = size[axis][i] * (1.0f + std::abs(record.pivot[axis] * 2.0f)); // the picture holds the free half
				}

				for (auto c = 0; c < 3; c++)
				{
					quad.color[c] = source.color[c] * source.intensity * get_look().lens_flare;
				}
			}
		}

		template <typename T>
		target::GfxDynamicBuffer make_buffer(T* data, const std::size_t count)
		{
			target::GfxDynamicBuffer buffer{};
			buffer.data = reinterpret_cast<std::uint8_t*>(data);
			buffer.stride = sizeof(T);
			buffer.count = static_cast<std::uint32_t>(count);
			return buffer;
		}

		float get_screen_desaturation(const Klf& klf) // BO3 has one screen picture for all elements
		{
			auto sum = 0.0f;
			for (auto i = 0u; i < klf.entryCount; i++)
			{
				sum += klf.records[i].screenDesaturation;
			}

			return sum / static_cast<float>(klf.entryCount);
		}
	}

	std::string dump(const Klf* klf)
	{
		if (!klf || !klf->entries || !klf->records || !klf->entryCount)
		{
			return {};
		}

		const std::string name = klf->name;
		if (!mark_written(target::ASSET_TYPE_NEW_LENSFLARE_DEF, name))
		{
			return name;
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::NewLensflareDef>();
		converted->name = allocator.duplicate_string(name);
		converted->elementCount = klf->entryCount;
		converted->elements = allocator.allocate_array<target::NewLensflareElement>(klf->entryCount);
		converted->looks = allocator.allocate_array<target::NewLensflareLook>(klf->entryCount);
		std::vector<target::NewLensflareQuad> quads;
		for (auto i = 0u; i < klf->entryCount; i++)
		{
			const auto& entry = klf->entries[i];
			const auto& record = klf->records[i];
			const auto first = quads.size();
			add_quads(entry, record, i, quads);

			auto& element = converted->elements[i] = convert_element(entry, record, allocator);
			auto* element_quads = allocator.allocate_array<target::NewLensflareQuad>(entry.quadCount);
			std::copy(quads.begin() + first, quads.end(), element_quads);
			element.buffer = make_buffer(element_quads, entry.quadCount);
			converted->looks[i] = convert_look(record, entry.size[0].base >= entry.size[1].base, name);
		}

		converted->quadCount = static_cast<std::uint16_t>(quads.size());
		converted->quads = allocator.allocate_array<target::NewLensflareQuad>(quads.size());
		std::ranges::copy(quads, converted->quads);
		converted->quadBuffer = make_buffer(converted->quads, quads.size());
		converted->lookBuffer = make_buffer(converted->looks, klf->entryCount);
		converted->image = klf->image ? reference_image(image::dump_flare(klf->image, get_screen_desaturation(*klf), {}, false), allocator) : nullptr;
		converted->type = target::LENSFLARE_RADIAL;
		write_asset(target::ASSET_TYPE_NEW_LENSFLARE_DEF, converted, name);
		ZONETOOL_INFO("lens flare \"%s\": %u elements, %zu quads", name.data(), klf->entryCount, quads.size());
		return name;
	}

	std::string dump_sun(const Districts* districts)
	{
		return dump(find_sun_flare(comworld::find_lighting(districts)));
	}
}
