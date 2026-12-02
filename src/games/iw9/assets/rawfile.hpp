#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class rawfile : public asset_interface
	{
	private:
		std::string name_;
		RawFile* asset_ = nullptr;

	public:
		RawFile* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void prepare(zone_buffer* buf, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, RawFile* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(RawFile* asset);
	};

	class script_bundle : public walked_asset<script_bundle, ScriptBundle, ASSET_TYPE_SCRIPT_BUNDLE>
	{
	public:
		static constexpr auto folder = "scriptbundle";
		static constexpr auto extension = ".scriptbundleb";

		template <typename Walk>
		static void walk(Walk walk, ScriptBundle& asset);
	};

	extern template class walked_asset<script_bundle, ScriptBundle, ASSET_TYPE_SCRIPT_BUNDLE>;
}
