#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class fx_world : public asset_interface
	{
	private:
		std::string name_;
		FxWorld* asset_ = nullptr;

	public:
		FxWorld* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, FxWorld* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(FxWorld* asset);
	};

	class fx_world_transient_zone : public asset_interface
	{
	private:
		std::string name_;
		FxWorldTransientZone* asset_ = nullptr;

	public:
		FxWorldTransientZone* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, FxWorldTransientZone* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(FxWorldTransientZone* asset);
	};

	class water_system : public asset_interface
	{
	private:
		std::string name_;
		WaterSystem* asset_ = nullptr;

	public:
		WaterSystem* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, WaterSystem* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(WaterSystem* asset);
	};

	class water_vis : public asset_interface
	{
	private:
		std::string name_;
		WaterVis* asset_ = nullptr;

	public:
		WaterVis* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, WaterVis* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(WaterVis* asset);
	};

	class scriptable_variant : public asset_interface
	{
	private:
		std::string name_;
		ScriptableVariant* asset_ = nullptr;

	public:
		ScriptableVariant* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, ScriptableVariant* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(ScriptableVariant* asset);
	};

	class map_voxelized_state_format : public asset_interface
	{
	private:
		std::string name_;
		MapVoxelizedStateFormat* asset_ = nullptr;

	public:
		MapVoxelizedStateFormat* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, MapVoxelizedStateFormat* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(MapVoxelizedStateFormat* asset);
	};
}
