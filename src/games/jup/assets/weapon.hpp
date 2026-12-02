#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class weapon : public asset_interface
	{
	private:
		std::string name_;
		WeaponCompleteDef* asset_ = nullptr;
		script_string_map script_strings_;

	public:
		WeaponCompleteDef* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void prepare(zone_buffer* buf, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, WeaponCompleteDef* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(WeaponCompleteDef* asset);
	};

	class weapon_attachment : public walked_asset<weapon_attachment, WeaponAttachment, ASSET_TYPE_ATTACHMENT>
	{
	public:
		static constexpr auto folder = "attachment";
		static constexpr auto extension = ".attachmentb";

		template <typename Walk>
		static void walk(Walk walk, WeaponAttachment& asset);
	};

	class vfx_package : public walked_asset<vfx_package, WeaponVFXPackage, ASSET_TYPE_VFX_PACKAGE>
	{
	public:
		static constexpr auto folder = "vfxpkg";
		static constexpr auto extension = ".vfxpkgb";

		template <typename Walk>
		static void walk(Walk walk, WeaponVFXPackage& asset);
	};

	extern template class walked_asset<vfx_package, WeaponVFXPackage, ASSET_TYPE_VFX_PACKAGE>;
	extern template class walked_asset<weapon_attachment, WeaponAttachment, ASSET_TYPE_ATTACHMENT>;
}
