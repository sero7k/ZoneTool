#pragma once
#include "../t10.hpp"

namespace zonetool::t10
{
	enum class particle_module_field_kind
	{
		none,
		linked_assets,
		curve,
		curves,
		gobo,
		gobo_data,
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

	class footstep_vfx : public asset_interface
	{
	private:
		std::string name_;
		FootstepVFX* asset_ = nullptr;

	public:
		FootstepVFX* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, FootstepVFX* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(FootstepVFX* asset);
	};
}
