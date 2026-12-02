#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class clip_map : public asset_interface
	{
	private:
		std::string name_;
		clipMap_t* asset_ = nullptr;

	public:
		clipMap_t* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, clipMap_t* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(clipMap_t* asset);
	};
}
