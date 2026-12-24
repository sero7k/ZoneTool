#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	enum class particle_module_field_kind
	{
		none,
		linked_assets,
		curve,
		curves,
		light,
		dismemberment_type,
		compute_data,
		vectors,
	};

	struct particle_module_field
	{
		particle_module_field_kind kind;
		std::uint16_t offset;
		std::uint8_t count;
	};

	struct particle_module_layout
	{
		std::uint16_t size;
		std::array<particle_module_field, 3> fields;
	};

	particle_module_layout get_module_layout(std::uint16_t type);

	class vfx : public walked_asset<vfx, ParticleSystemDef, ASSET_TYPE_VFX>
	{
	public:
		static constexpr auto folder = "vfx";
		static constexpr auto extension = ".vfxb";

		template <typename Walk>
		static void walk(Walk walk, ParticleSystemDef& asset);
	};

	extern template class walked_asset<vfx, ParticleSystemDef, ASSET_TYPE_VFX>;

	class vector_field : public walked_asset<vector_field, VectorField, ASSET_TYPE_VECTORFIELD>
	{
	public:
		static constexpr auto folder = "vectorfield";
		static constexpr auto extension = ".vectorfieldb";

		template <typename Walk>
		static void walk(Walk walk, VectorField& asset);
	};

	extern template class walked_asset<vector_field, VectorField, ASSET_TYPE_VECTORFIELD>;

	class footstep_vfx : public walked_asset<footstep_vfx, FootstepVFX, ASSET_TYPE_FOOTSTEP_VFX>
	{
	public:
		static constexpr auto folder = "footstepvfx";
		static constexpr auto extension = ".footstepvfxb";

		template <typename Walk>
		static void walk(Walk walk, FootstepVFX& asset);
	};

	extern template class walked_asset<footstep_vfx, FootstepVFX, ASSET_TYPE_FOOTSTEP_VFX>;
}
