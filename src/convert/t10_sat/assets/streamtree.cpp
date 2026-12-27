#include <std_include.hpp>
#include "streamtree.hpp"
#include "records.hpp"
#include "static_model_order.hpp"
#include "streamed_data.hpp"

#include <t10/xpak.hpp>

namespace zonetool::t10::converter::sat::streamtree
{
	namespace
	{
		std::uint64_t get_key(const GfxShaderLoadDef& load_def)
		{
			return load_def.programSize | static_cast<std::uint64_t>(load_def.flags) << 32;
		}

		target::GfxShaderLoadDef convert_volumes(const GfxShaderLoadDef& source)
		{
			if (const auto key = get_key(source); key && !(source.flags & SHADER_LOAD_DEF_RESIDENT) && !streamed_data::dump_entry(key))
			{
				ZONETOOL_WARNING("stream tree volumes %016llX are not in the T10 xpak files", key);
				return {};
			}

			target::GfxShaderLoadDef result{};
			copy_field(result, source);
			return result;
		}

		target::StreamMtlImgInfo* convert_infos(const unsigned char* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			return raw<target::StreamMtlImgInfo>(copy_records<target::StreamMtlImgInfo>(source, count, allocator));
		}

		template <typename T>
		std::span<const T> read_records(std::string_view& data, const std::size_t count)
		{
			const std::span<const T> result{records<T>(data.data()), count};
			data.remove_prefix(count * sizeof(T));
			return result;
		}

		template <typename T>
		void write_records(std::string& data, const std::span<const T> items)
		{
			data.append(records<char>(items.data()), items.size_bytes());
		}

		std::optional<std::string> convert_cell_data(std::string_view source)
		{
			if (source.size() < sizeof(GfxStreamGridCell))
			{
				return {};
			}

			const auto header = read_records<GfxStreamGridCell>(source, 1);
			const auto& counts = header.front();
			const auto range_count = static_cast<std::size_t>(counts.xmodelCount) + counts.collectionRangeCount;
			const auto size = counts.nodeCount * sizeof(GfxStreamGridNode) + range_count * sizeof(GfxStreamGridEntry) +
				counts.sphereCount * (sizeof(GfxStreamGridSphere) + sizeof(unsigned char)) + counts.sphereIndexCount * sizeof(unsigned short);
			if (source.size() < size)
			{
				return {};
			}

			const auto nodes = read_records<GfxStreamGridNode>(source, counts.nodeCount);
			std::vector<target::StreamTreeGridEntry> entries;
			for (const auto& xmodel : read_records<GfxStreamGridEntry>(source, counts.xmodelCount))
			{
				entries.emplace_back(xmodel.count, xmodel.index); // swapped in SAT
			}

			for (const auto& range : read_records<GfxStreamGridEntry>(source, counts.collectionRangeCount))
			{
				entries.emplace_back(range.index, range.count);
			}

			std::string result;
			write_records(result, header);
			write_records(result, nodes);
			write_records(result, std::span<const target::StreamTreeGridEntry>(entries));
			write_records(result, read_records<GfxStreamGridSphere>(source, counts.sphereCount));
			write_records(result, read_records<unsigned short>(source, counts.sphereIndexCount));
			write_records(result, read_records<unsigned char>(source, counts.sphereCount));
			result.resize((result.size() + 15) & ~std::size_t{15});
			return result;
		}

		target::GfxShaderLoadDef convert_cell(const GfxShaderLoadDef& source, utils::memory::allocator& allocator)
		{
			const auto key = get_key(source);
			if (!key)
			{
				return {};
			}

			const auto resident = (source.flags & SHADER_LOAD_DEF_RESIDENT) != 0;
			const auto data = resident ? std::string(source.program, source.programSize) : xpak::read(key);
			const auto converted = data ? convert_cell_data(*data) : std::nullopt;
			if (!converted)
			{
				ZONETOOL_WARNING("stream tree cell %016llX cannot be converted", key);
				return {};
			}

			target::GfxShaderLoadDef result{};
			if (resident)
			{
				result.program = allocator.duplicate_string(*converted);
				result.programSize = static_cast<unsigned int>(converted->size());
				result.flags = target::SHADER_LOAD_DEF_RESIDENT;
				return result;
			}

			const auto target_key = streamed_data::dump(*converted);
			result.programSize = static_cast<unsigned int>(target_key);
			result.flags = static_cast<target::GfxShaderLoadDefFlags>(target_key >> 32);
			return result;
		}

		void convert_tree(const GfxWorldShaders& source, target::StreamTree& result, utils::memory::allocator& allocator)
		{
			result.nodes = convert_array<target::StreamTreeNode>(source.loadDefs, source.loadDefCount, allocator,
				[&](const GfxWorldShaderLoadDef& from, target::StreamTreeNode& to)
			{
				to.volumes = convert_volumes(from.loadDef);
				to.infos = convert_infos(from.unknown10, from.unknown1CCount + from.unknown1ECount, allocator);
				copy_field(to.childNodes, from.unknown18);
				to.mtlInfoCount = from.unknown1CCount;
				to.imgInfoCount = from.unknown1ECount;

				GfxStreamNodeBounds bounds{};
				copy_field(bounds, from.unknown20);
				to.transientZone = bounds.transientZone;
				to.unused = bounds.unused;
				copy_field(to.aabb, bounds.aabb);
				to.minLomipInvSqRadiiOfChildren = bounds.minLomipInvSqRadiiOfChildren;
			});
			result.materials = reference<target::Material>(source.materials);
			result.images = reference<target::GfxImage>(source.images);
			result.nodeCount = source.loadDefCount;
			result.materialCount = source.materialCount;
			result.imageCount = source.imageCount;

			GfxStreamTreeInfo info{};
			copy_field(info, source.unknown44);
			result.largeMtlGroup.volumes = convert_volumes(source.loadDef);
			result.largeMtlGroup.infos = convert_infos(source.unknown38, source.unknown40Count + source.unknown42Count, allocator);
			result.largeMtlGroup.mtlInfoCount = source.unknown40Count;
			result.largeMtlGroup.imgInfoCount = source.unknown42Count;
			result.largeMtlGroup.transientZone = info.transientZone;
			result.largeMtlGroup.unused = info.unused;
			result.memorySize = info.memorySize;
			copy_field(result.mins, info.mins);
			copy_field(result.maxs, info.maxs);
		}

		void convert_grid(const GfxWorldModelResources& source, target::StreamTreeGrid& result, const static_model_order::order& order, utils::memory::allocator& allocator)
		{
			result.cells = convert_array<target::GfxShaderLoadDef>(source.loadDefs, source.loadDefCount, allocator,
				[&](const GfxShaderLoadDef& from, target::GfxShaderLoadDef& to)
			{
				to = convert_cell(from, allocator);
			});
			result.materials = reference<target::Material>(source.materials);
			result.images = reference<target::GfxImage>(source.images);
			result.xmodels = reference<target::XModel>(source.models);
			result.smodelCollectionIndices = convert_array<unsigned int>(source.unknown20, source.unknown58Count, allocator,
				[&](const unsigned short from, unsigned int& to)
			{
				to = static_model_order::target_collection(order, from);
			});

			GfxStreamGridInfo info{};
			copy_field(info, source.unknown28);
			copy_field(result.bounds, info.bounds);
			result.version = info.version;

			GfxStreamGridSize size{};
			copy_field(size, source.unknown48);
			result.cellCount = source.loadDefCount;
			result.rowCount = size.rowCount;
			result.columnCount = size.columnCount;
			result.materialCount = source.materialCount;
			result.imageCount = source.imageCount;
			result.xmodelCount = source.modelCount;
			result.smodelCollectionIndexCount = source.unknown58Count;
		}
	}

	void dump(const GfxWorldData* world)
	{
		utils::memory::allocator allocator;
		const auto& order = static_model_order::get(world);

		target::StreamTreeAsset result{};
		copy_field(result.name, world->name);
		convert_tree(world->shaders, result.tree, allocator);
		convert_grid(world->unknown6560, result.grids[0], order, allocator);
		convert_grid(world->unknown65C0, result.grids[1], order, allocator);
		dump_target<target::stream_tree_asset>(target::ASSET_TYPE_STREAMTREEASSET, &result);
	}
}
