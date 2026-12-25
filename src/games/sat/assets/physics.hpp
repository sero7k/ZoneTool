#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class physics_sfx_event : public asset_interface
	{
	private:
		std::string name_;
		PhysicsSFXEventAsset* asset_ = nullptr;

	public:
		PhysicsSFXEventAsset* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, PhysicsSFXEventAsset* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(PhysicsSFXEventAsset* asset);
	};

	class physics_vfx_event : public asset_interface
	{
	private:
		std::string name_;
		PhysicsVFXEventAsset* asset_ = nullptr;

	public:
		PhysicsVFXEventAsset* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, PhysicsVFXEventAsset* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(PhysicsVFXEventAsset* asset);
	};

	class physics_asset : public asset_interface
	{
	private:
		std::string name_;
		PhysicsAsset* asset_ = nullptr;

	public:
		PhysicsAsset* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, PhysicsAsset* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(PhysicsAsset* asset);
	};

	class ragdoll_asset : public asset_interface
	{
	private:
		std::string name_;
		RagdollAsset* asset_ = nullptr;

	public:
		RagdollAsset* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, RagdollAsset* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(RagdollAsset* asset);
	};

	class physics_fx_shape : public asset_interface
	{
	private:
		std::string name_;
		PhysicsFXShape* asset_ = nullptr;

	public:
		PhysicsFXShape* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, PhysicsFXShape* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(PhysicsFXShape* asset);
	};

	class physics_fx_pipeline : public walked_asset<physics_fx_pipeline, PhysicsFXPipeline, ASSET_TYPE_PHYSICS_FX_PIPELINE>
	{
	public:
		static constexpr auto folder = "physicsfxpipeline";
		static constexpr auto extension = ".physicsfxpipelineb";

		template <typename Walk>
		static void walk(Walk walk, PhysicsFXPipeline& asset);
	};

	class script_brush_model : public walked_asset<script_brush_model, ScriptBrushModelDef, ASSET_TYPE_SCRIPTBRUSHMODEL>
	{
	public:
		static constexpr auto folder = "scriptbrushmodel";
		static constexpr auto extension = ".scriptbrushmodelb";

		template <typename Walk>
		static void walk(Walk walk, ScriptBrushModelDef& asset);
	};

	extern template class walked_asset<physics_fx_pipeline, PhysicsFXPipeline, ASSET_TYPE_PHYSICS_FX_PIPELINE>;
	extern template class walked_asset<script_brush_model, ScriptBrushModelDef, ASSET_TYPE_SCRIPTBRUSHMODEL>;
}
