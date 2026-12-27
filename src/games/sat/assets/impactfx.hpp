#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class surface_fx : public asset_interface
	{
	private:
		std::string name_;
		SurfaceFxTable* asset_ = nullptr;

	public:
		SurfaceFxTable* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, SurfaceFxTable* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(SurfaceFxTable* asset);
	};

	class impact_fx_table : public walked_asset<impact_fx_table, ImpactFxTable, ASSET_TYPE_IMPACTFXTABLE>
	{
	public:
		static constexpr auto folder = "impactfxtable";
		static constexpr auto extension = ".impactfxtableb";

		template <typename Walk>
		static void walk(Walk walk, ImpactFxTable& asset);
	};

	class impact_type_to_impact_fx_table : public walked_asset<impact_type_to_impact_fx_table, ImpactTypeToImpactFxTable, ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE>
	{
	public:
		static constexpr auto folder = "impacttypetoimpactfxtable";
		static constexpr auto extension = ".impacttypetoimpactfxtableb";

		template <typename Walk>
		static void walk(Walk walk, ImpactTypeToImpactFxTable& asset);
	};

	extern template class walked_asset<impact_fx_table, ImpactFxTable, ASSET_TYPE_IMPACTFXTABLE>;
	extern template class walked_asset<impact_type_to_impact_fx_table, ImpactTypeToImpactFxTable, ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE>;
}
