#include <std_include.hpp>
#include "postfx.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_post_fx_bundle_unknown10(zone_reader& reader, PostFxBundleUnknown10& value)
		{
			const auto unknown10 = reader.read_array(value.unknown10, 7, value.unknown10Count);
			for (auto i = 0ull; unknown10 && i < value.unknown10Count; i++)
			{
				for (auto& pointer : unknown10[i].unknown8)
				{
					reader.read_asset(ASSET_TYPE_MATERIAL, pointer);
				}
				reader.read_array(unknown10[i].unknown28, 7, unknown10[i].unknown28Count);
			}

			const auto unknown18 = reader.read_array(value.unknown18, 7, value.unknown18Count);
			for (auto i = 0ull; unknown18 && i < value.unknown18Count; i++)
			{
				reader.read_array(unknown18[i].unknown8, 3, unknown18[i].unknown8Count);
			}

			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown20);
		}

		void read_render_override_bundle_unknown20(zone_reader& reader, RenderOverrideBundleUnknown20& value)
		{
			const auto unknown10 = reader.read_array(value.unknown10, 7, value.unknown10Count);
			for (auto i = 0ull; unknown10 && i < value.unknown10Count; i++)
			{
				for (auto& pointer : unknown10[i].unknown8)
				{
					reader.read_asset(ASSET_TYPE_MATERIAL, pointer);
				}
				reader.read_array(unknown10[i].unknown28, 7, unknown10[i].unknown28Count);
			}

			const auto unknown18 = reader.read_array(value.unknown18, 7, value.unknown18Count);
			for (auto i = 0ull; unknown18 && i < value.unknown18Count; i++)
			{
				reader.read_array(unknown18[i].unknown8, 3, unknown18[i].unknown8Count);
			}

			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown20);
		}
	}

	void post_fx_bundle::read(zone_reader& reader, PostFxBundle* asset)
	{
		read_post_fx_bundle_unknown10(reader, asset->unknown10);
	}

	void render_override_bundle::read(zone_reader& reader, RenderOverrideBundle* asset)
	{
		for (auto& entry : asset->unknown20)
		{
			read_render_override_bundle_unknown20(reader, entry);
		}
	}
}
