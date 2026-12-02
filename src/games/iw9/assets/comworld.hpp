#pragma once
#include "../iw9.hpp"
#include "sndasset.hpp"

namespace zonetool::iw9
{
	class com_world : public asset_interface
	{
	private:
		std::string name_;
		ComWorld* asset_ = nullptr;

	public:
		ComWorld* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, ComWorld* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(ComWorld* asset);
	};

	class vhm_data : public asset_interface
	{
	private:
		std::string name_;
		VHMData* asset_ = nullptr;

	public:
		VHMData* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, VHMData* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(VHMData* asset);
	};
}
