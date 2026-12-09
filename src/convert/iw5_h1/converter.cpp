#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>

#include "assets/image.hpp"
#include "assets/material.hpp"
#include "assets/sound.hpp"
#include "assets/weapon.hpp"
#include "assets/xanim.hpp"
#include "assets/xmodel.hpp"
#include "assets/xsurface.hpp"

namespace zonetool::convert::iw5_h1
{
	namespace
	{
		template <typename S>
		S* header_as(void* header)
		{
			return static_cast<S*>(header);
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::iw5;
			namespace target = zonetool::iw5::converter::h1;

			switch (type)
			{
			case source::ASSET_TYPE_XANIMPARTS:
				target::xanim_parts::dump(header_as<source::XAnimParts>(header));
				break;
			case source::ASSET_TYPE_XMODEL:
				target::xmodel::dump(header_as<source::XModel>(header));
				break;
			case source::ASSET_TYPE_XMODEL_SURFS:
				target::xsurface::dump(header_as<source::XModelSurfs>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				target::material::dump(header_as<source::Material>(header));
				break;
			case source::ASSET_TYPE_IMAGE:
				target::image::dump(header_as<source::GfxImage>(header));
				break;
			case source::ASSET_TYPE_SOUND:
				target::sound::dump(header_as<source::snd_alias_list_t>(header));
				break;
			case source::ASSET_TYPE_LOADED_SOUND:
				target::sound::dump_loaded(header_as<source::LoadedSound>(header));
				break;
			case source::ASSET_TYPE_WEAPON:
				target::weapon::dump(header_as<source::WeaponCompleteDef>(header));
				break;
			case source::ASSET_TYPE_ATTACHMENT:
				target::attachment::dump(header_as<source::WeaponAttachment>(header));
				break;
			default:
				break;
			}
		}
	}

	const converter& definition()
	{
		static const converter iw5_h1
		{
			.source = "iw5",
			.target = "h1",
			.dump_asset = dump_asset,
		};

		return iw5_h1;
	}
}
