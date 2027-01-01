#include <std_include.hpp>
#include "face_tree.hpp"

namespace zonetool::h1::converter::t7::navmesh
{
	namespace
	{
		using geometry::box;

		constexpr auto inner_node = 0x80;
		constexpr auto box_scale = 226.0f; // the stock tree of mp_sector holds all 496 faces with it

		std::uint8_t find_step(const float distance, const float extent)
		{
			for (auto step = 15; step > 0; step--)
			{
				if (static_cast<float>(step * step) * extent / box_scale <= distance)
				{
					return static_cast<std::uint8_t>(step);
				}
			}

			return 0;
		}

		class tree_maker
		{
		public:
			explicit tree_maker(const std::vector<box>& faces) : faces_(faces)
			{
			}

			std::vector<zonetool::t7::hkcdStaticTreeNode6> make(const box& domain)
			{
				std::vector<std::uint32_t> all(this->faces_.size());
				std::iota(all.begin(), all.end(), 0u);
				if (!all.empty())
				{
					this->add(all, domain);
				}

				return std::move(this->nodes_);
			}

		private:
			const std::vector<box>& faces_;
			std::vector<zonetool::t7::hkcdStaticTreeNode6> nodes_;

			void add(const std::span<std::uint32_t> faces, const box& parent)
			{
				box bounds;
				std::ranges::for_each(faces, [&](const std::uint32_t face) { bounds.include(this->faces_[face]); });
				const auto index = this->nodes_.size();
				auto& node = this->nodes_.emplace_back();
				box stored;
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto extent = parent.max[axis] - parent.min[axis];
					const auto low = find_step(bounds.min[axis] - parent.min[axis], extent);
					const auto high = find_step(parent.max[axis] - bounds.max[axis], extent);
					node.xyz[axis] = static_cast<std::uint8_t>(low << 4 | high);
					stored.min[axis] = parent.min[axis] + static_cast<float>(low * low) * extent / box_scale;
					stored.max[axis] = parent.max[axis] - static_cast<float>(high * high) * extent / box_scale;
				}

				if (faces.size() == 1)
				{
					this->set_data(index, 0, faces[0]);
					return;
				}

				const auto get_size = [&](const int axis) { return bounds.max[axis] - bounds.min[axis]; };
				const auto axis = get_size(0) > get_size(1) ? 0 : 1;
				const auto half = faces.size() / 2;
				std::ranges::nth_element(faces, faces.begin() + static_cast<std::ptrdiff_t>(half), {}, [&](const std::uint32_t face) { return this->faces_[face].min[axis] + this->faces_[face].max[axis]; });
				this->add(faces.first(half), stored);
				const auto second = this->nodes_.size() - index;
				this->add(faces.subspan(half), stored);
				this->set_data(index, inner_node, static_cast<std::uint32_t>(second / 2)); // the first child is the next node
			}

			void set_data(const std::size_t index, const int flags, const std::uint32_t data)
			{
				auto& node = this->nodes_[index];
				node.hiData = static_cast<std::uint8_t>(flags | data >> 16);
				node.loData[0] = static_cast<std::uint8_t>(data);
				node.loData[1] = static_cast<std::uint8_t>(data >> 8);
			}
		};
	}

	std::vector<zonetool::t7::hkcdStaticTreeNode6> make_face_tree(const std::vector<box>& faces, const box& domain)
	{
		return tree_maker(faces).make(domain);
	}
}
