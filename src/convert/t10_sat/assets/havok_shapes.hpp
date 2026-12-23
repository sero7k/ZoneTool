#pragma once

#include "havok_mesh.hpp"

namespace zonetool::t10::converter::sat::havok
{
	class shape_converter
	{
	public:
		shape_converter(const tree_reader& source, bool is_physics_asset);

		void convert(node& value);

	private:
		void convert_record(node& record);
		void convert_convex_shape(node& shape) const;
		void convert_mesh_shape(node& shape) const;
		void convert_compound_shape(node& shape) const;
		void convert_compressed_mesh(node& shape) const;
		void convert_simd_tree(node& tree) const;
		void convert_physics_asset(node& asset) const;
		void convert_system_data(node& system) const;
		void convert_body(node& body) const;

		const tree_reader& source_;
		bool is_physics_asset_;
		std::unordered_set<const node*> visited_;
	};
}
