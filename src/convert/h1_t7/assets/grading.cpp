#include <std_include.hpp>
#include "grading.hpp"
#include "stock.hpp"

namespace zonetool::h1::converter::t7::grading
{
	void dump(const map_source& map) // TODO: stock BO3 default grade, convert the grading of MWR
	{
		namespace target = zonetool::t7;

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
		if (picture->name[0] != ',')
		{
			write_asset(target::ASSET_TYPE_IMAGE, picture, picture->name);
		}

		const std::string techset = source->techniqueSet->name;
		if (techset[0] != ',' && mark_written(target::ASSET_TYPE_TECHNIQUE_SET, techset))
		{
			write_asset(target::ASSET_TYPE_TECHNIQUE_SET, source->techniqueSet, techset);
		}

		write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
		ZONETOOL_INFO("grading \"%s\": stock BO3 grade, techset \"%s\", picture \"%s\"", map.name.data(), techset.data(), picture->name);
	}
}
