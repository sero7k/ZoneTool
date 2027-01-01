#pragma once
#include "material.hpp"

namespace zonetool::t9::converter::t7::xmodel
{
	using triangle_uvs = std::array<std::array<float, 2>, 3>;
	using triangle_callback = std::function<void(const float* a, const float* b, const float* c, const triangle_uvs& uvs, const Material* material)>;

	struct model_surface
	{
		const Material* material;
		std::vector<std::array<float, 3>> positions;
		std::vector<XSurfaceVertex> vertices;
		std::vector<std::uint16_t> indices;
	};

	struct model_variant
	{
		XModel model;
		std::vector<XModelLodMaterials> lod_materials;
		std::vector<std::vector<Material*>> materials;
	};

	struct attached_model // in the space of the model that holds it
	{
		const XModel* model;
		scr_string_t tag;
		std::array<float, 3> origin;
		DirectX::XMFLOAT4 rotation;
	};

	struct bone_turn // from the rest pose, in the space of the model
	{
		DirectX::XMFLOAT4 rotation;
		DirectX::XMFLOAT3 origin;
	};

	using bone_turns = std::map<scr_string_t, std::array<float, 3>>;
	using model_pose = std::map<scr_string_t, bone_turn>; // the bones that do not rest

	struct model_part
	{
		const XModel* model;
		std::vector<std::uint32_t> bone_map; // T9 bone to the bone of the converted model
		std::array<float, 3> origin{};
		DirectX::XMFLOAT4 rotation{0.0f, 0.0f, 0.0f, 1.0f};
	};

	struct kept_bone
	{
		std::string name;
		const DObjAnimMat* rest;
	};

	struct physical_options // a model that moves or breaks
	{
		float scale = 1.0f;
		std::vector<kept_bone> bones; // after the root, all children of it
		std::vector<std::uint32_t> bone_map; // T9 bone to the bone of the converted model
		const XModel* wreck = nullptr;
		std::uint32_t wreck_bone = 0;
		std::vector<attached_model> attachments; // besides those of the model
		std::vector<attached_model> wreck_attachments;
		std::string preset;
		std::map<std::uint32_t, std::uint32_t> attached_bones; // T9 names of bones that only an attachment has
	};

	using collision_reader = std::function<void(zonetool::t7::XModel& converted, const XModel* source, utils::memory::allocator& allocator)>;

	void limit_lods(const std::vector<const XModel*>& models);
	void set_collision_reader(collision_reader reader); // for models without a T9 collision asset
	const XModel* apply_overrides(const XModel* asset, material::override_list overrides);
	const XModel* apply_place_tint(const XModel* asset, const float* origin);
	std::vector<model_surface> read_surfaces(const XModel* asset, bool lowest_detail);
	std::uint32_t pack_unit(const std::array<float, 3>& v);
	std::array<float, 3> unpack_unit(std::uint32_t packed);
	const XModel* find_loaded_model(const XModel* model);
	const DObjAnimMat* find_tag(const XModel* model, scr_string_t tag);
	attached_model attach(const XModel* model, scr_string_t tag, const DObjAnimMat* rest, const float* origin, const float* angles);
	std::vector<attached_model> find_attachments(const XModel* model);
	std::vector<model_part> find_parts(const XModel* model); // with all attachments
	bone_turns find_turned_bones(std::span<const XModel* const> models, const std::map<std::string, std::array<float, 3>>& turns);
	model_pose make_pose(const XModel* model, const bone_turns& turns);
	bool follows_pose(const XModel* model, const model_pose& pose);
	bool for_each_triangle(const XModel* asset, const triangle_callback& callback, const model_pose& pose = {});
	bool has_sea(const XModel* asset);
	bool is_water(const XModel* asset);
	enum class sight_view
	{
		hip,
		aimed,
		thermal,
	};

	bool dump(const XModel* asset);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name, const XSkeleton* skeleton, const physical_options* physics = nullptr,
		std::uint32_t siege_parts = 0, const model_pose& pose = {}, bool is_weapon = false, sight_view view = sight_view::hip, std::uint32_t copies = 1, float cull_scale = 1.0f);
	bool dump_repeated(const XModel* asset, const std::string& output_name, std::uint32_t copies, float cull_scale);
	const XSkeleton* find_skeleton(const XModel* asset);
	void check_skeletons(const std::vector<const XModel*>& models);
	std::uint32_t count_bones(const XSkeleton* skeleton);
	std::optional<std::uint32_t> get_parent(const XSkeleton* skeleton, std::uint32_t bone);
	bool dump_physical(const XModel* asset, const std::string& output_name, const physical_options& options);
	bool dump_siege(const XModel* asset, const std::string& output_name, std::uint32_t part_count);
	bool dump_animated(const XModel* asset, const std::string& output_name);
	bool dump_posed(const XModel* asset, const std::string& output_name, const model_pose& pose);
	bool dump_weapon(const XModel* asset, const std::string& output_name, sight_view view);
}
