#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class localize : public asset_interface
	{
	private:
		std::string name_;
		LocalizeEntry* asset_ = nullptr;

	public:
		void init(const std::string& name, zone_memory* mem) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, LocalizeEntry* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(LocalizeEntry* asset);
	};
}
