#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class compute_shader : public walked_asset<compute_shader, ComputeShader, ASSET_TYPE_COMPUTESHADER>
	{
	public:
		static constexpr auto folder = "computeshader";
		static constexpr auto extension = ".computeshaderb";

		template <typename Walk>
		static void walk(Walk walk, ComputeShader& asset);
	};

	class lib_shader : public walked_asset<lib_shader, MaterialLibShader, ASSET_TYPE_LIBSHADER>
	{
	public:
		static constexpr auto folder = "libshader";
		static constexpr auto extension = ".libshaderb";

		template <typename Walk>
		static void walk(Walk walk, MaterialLibShader& asset);
	};

	extern template class walked_asset<compute_shader, ComputeShader, ASSET_TYPE_COMPUTESHADER>;
	extern template class walked_asset<lib_shader, MaterialLibShader, ASSET_TYPE_LIBSHADER>;
}
