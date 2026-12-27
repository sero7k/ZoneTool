#include <std_include.hpp>
#include "gfxumbratome.hpp"
#include "records.hpp"
#include "static_model_order.hpp"

#include "core/formats/umbra_tome.hpp"

namespace zonetool::t10::converter::sat::gfxumbratome
{
	namespace
	{
		std::optional<tome_view> get_view(const SndAssetData& data)
		{
			using header_t = ::umbra_tome::UmbraTomeHeader;
			if (!data.data || data.size < sizeof(GfxUmbraTomeData) + sizeof(header_t))
			{
				return {};
			}

			const auto* tome = data.data + sizeof(GfxUmbraTomeData);
			const auto size = data.size - sizeof(GfxUmbraTomeData);
			const auto& header = *records<header_t>(tome);
			const auto fits = [&](const std::size_t offset, const std::size_t bytes)
			{
				return offset && offset + bytes <= size;
			};

			tome_view view{};
			view.object_count = header.objectCount;
			if (!fits(header.objectBounds, view.object_count * sizeof(ExtentBounds)))
			{
				return {};
			}

			view.bounds = records<ExtentBounds>(tome + header.objectBounds);
			view.id_count = view.object_count;
			if (header.userIDStarts)
			{
				if (!fits(header.userIDStarts, (view.object_count + 1ull) * sizeof(unsigned int)))
				{
					return {};
				}

				view.id_starts = records<unsigned int>(tome + header.userIDStarts);
				view.id_count = view.id_starts[view.object_count];
			}

			if (!fits(header.userIDs, view.id_count * sizeof(unsigned int)))
			{
				return {};
			}

			view.ids_offset = sizeof(GfxUmbraTomeData) + header.userIDs;
			return view;
		}

		unsigned int convert_id(const GfxWorldData* world, const static_model_order::order& order, const unsigned int id)
		{
			const auto& surfaces = world->surfaces;
			const auto index = id & UMBRA_USER_ID_INDEX_MASK;
			switch (id & UMBRA_USER_ID_TYPE_MASK)
			{
			case UMBRA_USER_ID_SMODEL_COLLECTION:
				return target::UMBRA_USER_ID_SMODEL_COLLECTION | static_model_order::target_collection(order, index);
			case UMBRA_USER_ID_LOD_SURFACE:
				return surfaces.unknown160 && index < surfaces.unknown140Count ? target::UMBRA_USER_ID_SURFACE | surfaces.unknown160[index] : id;
			default:
				return id;
			}
		}
	}

	std::vector<object> get_objects(const GfxUmbraTome* asset)
	{
		const auto view = get_view(asset->data);
		if (!view)
		{
			return {};
		}

		std::vector<object> objects;
		objects.reserve(view->id_count);
		const auto* ids = records<unsigned int>(asset->data.data + view->ids_offset);
		for (auto i = 0u; i < view->object_count; i++)
		{
			const auto first = view->id_starts ? view->id_starts[i] : i;
			const auto last = view->id_starts ? view->id_starts[i + 1] : i + 1;
			for (auto j = first; j < last; j++)
			{
				auto& object = objects.emplace_back();
				object.id = ids[j];
				object.bounds = view->bounds[i];
			}
		}

		return objects;
	}

	void dump(GfxUmbraTome* asset)
	{
		utils::memory::allocator allocator;
		const auto name = xhash_name(asset->name);

		target::GfxUmbraTome converted{};
		copy_field(converted.name, asset->name);
		copy_field(converted.data, asset->data);

		const auto view = get_view(asset->data);
		const auto* world = static_model_order::find_world();
		if (!view || !world)
		{
			ZONETOOL_WARNING("umbra tome \"%s\": the object ids are not converted", name.data());
			dump_target<target::gfx_umbra_tome>(target::ASSET_TYPE_GFXUMBRATOME, &converted);
			return;
		}

		auto* data = allocator.allocate_array<std::uint8_t>(asset->data.size);
		std::memcpy(data, asset->data.data, asset->data.size);
		const auto& order = static_model_order::get(world);
		auto* ids = raw<unsigned int>(data + view->ids_offset);
		for (auto i = 0u; i < view->id_count; i++)
		{
			ids[i] = convert_id(world, order, ids[i]);
		}

		converted.data.data = data;
		dump_target<target::gfx_umbra_tome>(target::ASSET_TYPE_GFXUMBRATOME, &converted);
	}
}
