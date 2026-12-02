#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class material : public asset_interface
	{
	private:
		std::string name_;
		Material* asset_ = nullptr;

	public:
		Material* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, Material* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(Material* asset);
	};

	class material_animation_params : public asset_interface
	{
	private:
		std::string name_;
		MaterialAnimationParams* asset_ = nullptr;

	public:
		MaterialAnimationParams* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, MaterialAnimationParams* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(MaterialAnimationParams* asset);
	};

	class material_tint_animation_params : public asset_interface
	{
	private:
		std::string name_;
		MaterialTintAnimationParams* asset_ = nullptr;

	public:
		MaterialTintAnimationParams* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, MaterialTintAnimationParams* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(MaterialTintAnimationParams* asset);
	};

	class material_uv_animation_params : public asset_interface
	{
	private:
		std::string name_;
		MaterialUVAnimationParams* asset_ = nullptr;

	public:
		MaterialUVAnimationParams* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, MaterialUVAnimationParams* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(MaterialUVAnimationParams* asset);
	};

	class material_camo_animation_params : public asset_interface
	{
	private:
		std::string name_;
		MaterialCamoAnimationParams* asset_ = nullptr;

	public:
		MaterialCamoAnimationParams* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, MaterialCamoAnimationParams* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(MaterialCamoAnimationParams* asset);
	};

	class material_animation : public asset_interface
	{
	private:
		std::string name_;
		MaterialAnimation* asset_ = nullptr;

	public:
		MaterialAnimation* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, MaterialAnimation* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(MaterialAnimation* asset);
	};

	std::size_t get_technique_count(const MaterialTechniqueSet* asset);
	std::optional<std::uint32_t> get_technique_type(const MaterialTechniqueSet* asset, std::size_t masked_index);

	class technique_set : public asset_interface
	{
	private:
		std::string name_;
		MaterialTechniqueSet* asset_ = nullptr;

	public:
		MaterialTechniqueSet* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, MaterialTechniqueSet* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(MaterialTechniqueSet* asset);
	};

	template <typename T, XAssetType Type>
	class material_shader : public asset_interface
	{
	private:
		std::string name_;
		T* asset_ = nullptr;

	public:
		T* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, T* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(T* asset);
	};

	using vertex_shader = material_shader<MaterialVertexShader, ASSET_TYPE_VERTEXSHADER>;
	using hull_shader = material_shader<MaterialHullShader, ASSET_TYPE_HULLSHADER>;
	using domain_shader = material_shader<MaterialDomainShader, ASSET_TYPE_DOMAINSHADER>;
	using pixel_shader = material_shader<MaterialPixelShader, ASSET_TYPE_PIXELSHADER>;

	extern template class material_shader<MaterialVertexShader, ASSET_TYPE_VERTEXSHADER>;
	extern template class material_shader<MaterialHullShader, ASSET_TYPE_HULLSHADER>;
	extern template class material_shader<MaterialDomainShader, ASSET_TYPE_DOMAINSHADER>;
	extern template class material_shader<MaterialPixelShader, ASSET_TYPE_PIXELSHADER>;
}
