#include <std_include.hpp>
#include "skeleton.hpp"

#include <iw7_h1/assets/rig/xanim_tracks.hpp>
#include <t7_iw7/assets/xanim.hpp>
#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_collision.hpp>
#include <formats/cast/bone_rig.hpp>

#include <numbers>

namespace zonetool::t7::converter::h1::xmodel::skeleton
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;
		namespace tracks = zonetool::iw7::converter::h1::xanim_tracks;

		constexpr auto max_bones = 254;
		constexpr auto max_motion = 0.1f; // units

		int get_bone_count(const XModel* asset)
		{
			return asset->numBones + asset->numCosmeticBones;
		}

		std::vector<int> get_parents(const XModel* asset)
		{
			std::vector<int> parents(get_bone_count(asset), -1);
			for (auto i = static_cast<int>(asset->numRootBones); i < get_bone_count(asset); i++)
			{
				const auto value = static_cast<int>(asset->parentList[i - asset->numRootBones]);
				parents[i] = i < asset->numBones ? i - value : value;
			}

			return parents;
		}

		template <typename F>
		void for_each_vertex(const XModel* asset, F&& callback)
		{
			for (const auto& mesh : stage::xmodel::lod_meshes(asset) | std::views::keys)
			{
				stage::xmodel_mesh::for_each_vertex(mesh, callback);
			}
		}

		std::vector<double> get_weights(const XModel* asset)
		{
			std::vector<double> weights(get_bone_count(asset));
			for_each_vertex(asset, [&](const float*, const stage::xmodel_mesh::vertex_bones& vertex)
			{
				for (auto i = 0u; i < vertex.count; i++)
				{
					if (vertex.bone[i] < weights.size())
					{
						weights[vertex.bone[i]] += vertex.weight[i];
					}
				}
			});

			return weights;
		}

		bool is_kept(const bone_map& bones, const int bone)
		{
			return bones.empty() || bones.to_bo3[bones(static_cast<std::uint16_t>(bone))] == bone;
		}

		void add_mesh_extents(const XModel* asset, const bone_map& bones, const target::XModel* new_asset, std::vector<bone_extent>& extents)
		{
			std::vector<stage::xmodel_collision::bone_frame> frames;
			for (auto i = 0; i < new_asset->numBones; i++)
			{
				zonetool::iw7::DObjAnimMat mat{};
				static_assert(sizeof(mat) == sizeof(new_asset->baseMat[i]));
				std::memcpy(&mat, &new_asset->baseMat[i], sizeof(mat));
				frames.emplace_back(stage::xmodel_collision::frame_of(mat));
			}

			for_each_vertex(asset, [&](const float* xyz, const stage::xmodel_mesh::vertex_bones& vertex)
			{
				const auto source = vertex.bone[0];
				if (source >= get_bone_count(asset) || (source < asset->numBones && is_kept(bones, source)))
				{
					return;
				}

				const auto bone = bones(source);
				const auto local = stage::xmodel_collision::to_bone(frames[bone], {xyz[0], xyz[1], xyz[2]});
				auto& extent = extents[bone];
				auto distance = 0.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					extent.mins[axis] = std::min(extent.mins[axis], local[axis]);
					extent.maxs[axis] = std::max(extent.maxs[axis], local[axis]);
					distance += local[axis] * local[axis];
				}

				extent.radius_squared = std::max(extent.radius_squared, distance);
			});
		}

		template <typename T>
		void append(T*& values, const std::size_t count, const T* added, const std::size_t added_count, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<T>(count + added_count);
			std::copy_n(values, count, result);
			std::copy_n(added, added_count, result + count);
			values = result;
		}

		bone_rig::transform get_transform(const target::DObjAnimMat& mat)
		{
			return {{mat.quat[0], mat.quat[1], mat.quat[2], mat.quat[3]}, {mat.trans[0], mat.trans[1], mat.trans[2]}};
		}

		cast::quat_t get_rotation(const std::array<float, 3>& angles) // AnglesToAxis
		{
			const auto about = [](const float degrees, const int axis)
			{
				const auto half = degrees * std::numbers::pi_v<float> / 360.0f;
				cast::quat_t rotation{{0.0f, 0.0f, 0.0f, std::cos(half)}};
				rotation.v[axis] = std::sin(half);
				return rotation;
			};

			return bone_rig::multiply(about(angles[1], 2), bone_rig::multiply(about(angles[0], 1), about(angles[2], 0)));
		}

		void convert_bone_info(const XModel* asset, const bone_map& bones, target::XModel* new_asset, utils::memory::allocator& allocator)
		{
			std::vector<bone_extent> extents(new_asset->numBones);
			for (auto i = 0; i < asset->numBones; i++)
			{
				if (!is_kept(bones, i))
				{
					continue;
				}

				const auto& info = asset->boneInfo[i];
				auto& extent = extents[bones(static_cast<std::uint16_t>(i))];
				std::copy_n(info.bounds[0], 3, extent.mins.begin());
				std::copy_n(info.bounds[1], 3, extent.maxs.begin());
				extent.radius_squared = info.radiusSquared;
			}

			if (asset->numCosmeticBones || !bones.empty())
			{
				add_mesh_extents(asset, bones, new_asset, extents);
			}

			new_asset->boneInfo = allocator.allocate_array<target::XBoneInfo>(new_asset->numBones);
			for (auto i = 0; i < new_asset->numBones; i++)
			{
				const auto& extent = extents[i];
				auto& info = new_asset->boneInfo[i];
				for (auto axis = 0; axis < 3 && extent.mins[axis] <= extent.maxs[axis]; axis++)
				{
					info.bounds.midPoint[axis] = (extent.mins[axis] + extent.maxs[axis]) * 0.5f;
					info.bounds.halfSize[axis] = (extent.maxs[axis] - extent.mins[axis]) * 0.5f;
				}

				info.radiusSquared = extent.radius_squared;
			}
		}

		bone_map make_map(const std::vector<int>& merged)
		{
			bone_map bones;
			bones.to_iw7.resize(merged.size());
			for (auto i = 0u; i < merged.size(); i++)
			{
				if (merged[i] < 0)
				{
					bones.to_iw7[i] = static_cast<std::uint16_t>(bones.to_bo3.size());
					bones.to_bo3.emplace_back(static_cast<std::uint16_t>(i));
				}
			}

			for (auto i = 0u; i < merged.size(); i++)
			{
				auto bone = static_cast<int>(i);
				while (merged[bone] >= 0)
				{
					bone = merged[bone];
				}

				bones.to_iw7[i] = bones.to_iw7[bone];
			}

			return bones;
		}

		bone_rig::transform get_local(const XModel* asset, const int parent, const int bone)
		{
			const auto get_world = [&](const int index) -> bone_rig::transform
			{
				const auto& mat = asset->baseMat[index];
				return {{mat.quat[0], mat.quat[1], mat.quat[2], mat.quat[3]}, {mat.trans[0], mat.trans[1], mat.trans[2]}};
			};
			return bone_rig::compose(bone_rig::invert(get_world(parent)), get_world(bone));
		}

		std::vector<float> get_radii(const XModel* asset) // of the mesh around each bone, negative without one
		{
			std::vector<float> radii(get_bone_count(asset), -1.0f);
			for_each_vertex(asset, [&](const float* xyz, const stage::xmodel_mesh::vertex_bones& vertex)
			{
				for (const auto bone : std::span(vertex.bone).first(vertex.count))
				{
					const auto& center = asset->baseMat[bone].trans;
					radii.at(bone) = std::max(radii.at(bone), std::hypot(xyz[0] - center[0], xyz[1] - center[1], xyz[2] - center[2]));
				}
			});

			return radii;
		}

		float get_motion(const tracks::bone_track& track, const bone_rig::transform& rest, const float radius) // units the mesh leaves its rest place
		{
			const cast::quat_t identity{{0.0f, 0.0f, 0.0f, 1.0f}};
			auto angle = 0.0f;
			auto distance = 0.0f;
			const auto add_rotation = [&](const cast::quat_t& rotation)
			{
				const auto& a = rotation.v;
				const auto& b = rest.rotation.v;
				const auto dot = std::abs(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]);
				angle = std::max(angle, 2.0f * std::acos(std::min(dot, 1.0f)));
			};

			if (track.rotation.empty())
			{
				add_rotation(identity);
			}

			for (const auto& rotation : track.rotation | std::views::values)
			{
				add_rotation(rotation);
			}

			for (const auto& translation : track.translation | std::views::values)
			{
				distance = std::max(distance, bone_rig::length(translation));
			}

			return distance + 2.0f * std::sin(angle * 0.5f) * radius;
		}
	}

	bone_map map_bones(const XModel* asset)
	{
		const auto count = get_bone_count(asset);
		if (count <= max_bones)
		{
			return {};
		}

		const auto parents = get_parents(asset);
		auto weights = get_weights(asset);
		std::vector<int> child_counts(count);
		for (const auto parent : parents)
		{
			if (parent >= 0)
			{
				child_counts[parent]++;
			}
		}

		std::vector<int> merged(count, -1);
		for (auto left = count; left > max_bones; left--)
		{
			auto lightest = -1;
			for (auto i = static_cast<int>(asset->numBones); i < count; i++)
			{
				const auto is_leaf = merged[i] < 0 && !child_counts[i] && parents[i] >= 0;
				if (is_leaf && (lightest < 0 || weights[i] < weights[lightest]))
				{
					lightest = i;
				}
			}

			if (lightest < 0)
			{
				throw std::runtime_error(std::format("{} bones, H1 allows {}", count, max_bones));
			}

			const auto parent = parents[lightest];
			merged[lightest] = parent;
			weights[parent] += weights[lightest];
			child_counts[parent]--;
		}

		const auto bones = make_map(merged);
		ZONETOOL_WARNING("XModel \"%s\": %d cosmetic bones are merged into their parents, H1 allows %d bones", asset->name, count - max_bones, max_bones);
		return bones;
	}

	bone_map merge_still_bones(const XModel* asset, const std::vector<XAnimParts*>& anims)
	{
		const auto count = get_bone_count(asset);
		const auto parents = get_parents(asset);
		auto radii = get_radii(asset);
		std::vector<int> child_counts(count);
		std::vector<std::vector<tracks::bone_track>> moves(count);
		std::unordered_map<std::string, int> indices;
		for (auto i = 0; i < count; i++)
		{
			indices.emplace(SL_ConvertToString(asset->boneNames[i]), i);
			if (parents[i] >= 0)
			{
				child_counts[parents[i]]++;
			}
		}

		utils::memory::allocator allocator;
		for (auto* anim : anims)
		{
			for (auto& track : tracks::decode(stage::xanim::convert(anim, allocator)))
			{
				if (const auto entry = indices.find(track.name); entry != indices.end())
				{
					moves[entry->second].emplace_back(std::move(track));
				}
			}
		}

		std::vector<int> merged(count, -1);
		for (auto i = count - 1; i >= 0; i--)
		{
			const auto parent = parents[i];
			if (parent < 0 || parent >= i || child_counts[i] || std::string_view(SL_ConvertToString(asset->boneNames[i])).starts_with("tag_"))
			{
				continue;
			}

			const auto rest = get_local(asset, parent, i);
			const auto is_still = std::ranges::all_of(moves[i], [&](const tracks::bone_track& track) { return get_motion(track, rest, radii[i]) <= max_motion; });
			if (radii[i] >= 0.0f && !is_still)
			{
				continue;
			}

			merged[i] = parent;
			child_counts[parent]--;
			if (radii[i] >= 0.0f)
			{
				radii[parent] = std::max(radii[parent], radii[i] + bone_rig::length(rest.position));
			}
		}

		const auto bones = make_map(merged);
		if (bones.to_bo3.size() > max_bones)
		{
			return map_bones(asset);
		}

		ZONETOOL_INFO("XModel \"%s\": keeps %zu of %d bones, the others never move", asset->name, bones.to_bo3.size(), count);
		return bones;
	}

	void make_root(const XModel* asset, target::XModel* new_asset, utils::memory::allocator& allocator)
	{
		new_asset->numBones = 1;
		new_asset->numRootBones = 1;
		new_asset->boneNames = allocator.allocate<target::scr_string_t>();
		*new_asset->boneNames = static_cast<target::scr_string_t>(asset->boneNames[0]);
		new_asset->partClassification = allocator.allocate<unsigned char>();
		new_asset->baseMat = allocator.allocate<target::DObjAnimMat>();
		new_asset->baseMat->quat[3] = 1.0f;
		new_asset->baseMat->transWeight = 2.0f;
		new_asset->boneInfo = allocator.allocate<target::XBoneInfo>();
	}

	void convert(const XModel* asset, const bone_map& bones, target::XModel* new_asset, utils::memory::allocator& allocator)
	{
		const auto count = bones.empty() ? get_bone_count(asset) : static_cast<int>(bones.to_bo3.size());
		const auto child_count = count - asset->numRootBones;
		const auto parents = get_parents(asset);
		new_asset->numBones = static_cast<unsigned char>(count);
		new_asset->numRootBones = asset->numRootBones;
		new_asset->boneNames = allocator.allocate_array<target::scr_string_t>(count);
		new_asset->partClassification = allocator.allocate_array<unsigned char>(count);
		new_asset->baseMat = allocator.allocate_array<target::DObjAnimMat>(count);
		new_asset->parentList = allocator.allocate_array<unsigned char>(child_count);
		new_asset->tagAngles = allocator.allocate_array<target::XModelAngle>(child_count);
		new_asset->tagPositions = allocator.allocate_array<target::XModelTagPos>(child_count);

		const auto* positions = reinterpret_cast<const vec3_t*>(asset->tagPositions);
		const auto pack_angle = [](const short value)
		{
			return zonetool::QuatInt16::ToInt16(half_float::half_to_float(value));
		};

		for (auto i = 0; i < count; i++)
		{
			const auto source = bones.empty() ? i : static_cast<int>(bones.to_bo3[i]);
			new_asset->boneNames[i] = static_cast<target::scr_string_t>(asset->boneNames[source]);
			new_asset->partClassification[i] = asset->partClassification && source < asset->numBones ? asset->partClassification[source] : 0;
			static_assert(sizeof(target::DObjAnimMat) == sizeof(DObjAnimMat));
			std::memcpy(&new_asset->baseMat[i], &asset->baseMat[source], sizeof(target::DObjAnimMat));
			if (i < asset->numRootBones)
			{
				continue;
			}

			const auto child = i - asset->numRootBones;
			const auto source_child = source - asset->numRootBones;
			const auto distance = i - static_cast<int>(bones(static_cast<std::uint16_t>(parents[source])));
			if (distance < 1 || distance > std::numeric_limits<unsigned char>::max())
			{
				throw std::runtime_error(std::format("the parent of bone {} is {} bones back", i, distance));
			}

			new_asset->parentList[child] = static_cast<unsigned char>(distance);
			const auto& angles = asset->tagAngles[source_child];
			new_asset->tagAngles[child] = {pack_angle(angles.x), pack_angle(angles.y), pack_angle(angles.z), pack_angle(angles.w)};
			if (positions)
			{
				new_asset->tagPositions[child] = {positions[source_child][0], positions[source_child][1], positions[source_child][2]};
			}
		}

		convert_bone_info(asset, bones, new_asset, allocator);
	}

	void make_root(target::XModel* new_asset, const std::string& bone, utils::memory::allocator& allocator)
	{
		new_asset->numBones = 1;
		new_asset->numRootBones = 1;
		new_asset->boneNames = allocator.allocate<target::scr_string_t>();
		new_asset->boneNames[0] = static_cast<target::scr_string_t>(SL_GetString(bone.data()));
		new_asset->partClassification = allocator.allocate<unsigned char>();
		new_asset->baseMat = allocator.allocate<target::DObjAnimMat>();
		new_asset->baseMat[0].quat[3] = 1.0f;
		new_asset->baseMat[0].transWeight = 2.0f;
		new_asset->boneInfo = allocator.allocate<target::XBoneInfo>();
	}

	int find_bone(const target::XModel* asset, const std::string& name)
	{
		for (auto i = 0; i < asset->numBones; i++)
		{
			if (name == SL_ConvertToString(asset->boneNames[i]))
			{
				return i;
			}
		}

		return -1;
	}

	bone_rig::transform attach(target::XModel* new_asset, const target::XModel* part, const int parent, const placement& place, utils::memory::allocator& allocator)
	{
		const auto count = new_asset->numBones;
		const auto total = count + part->numBones;
		if (part->numRootBones != 1 || total > max_bones)
		{
			throw std::runtime_error(std::format("\"{}\" has {} root bones and makes {} bones, H1 allows {}", part->name, part->numRootBones, total, max_bones));
		}

		const auto rotation = get_rotation(place.angles);
		const target::XModelAngle angles{QuatInt16::ToInt16(rotation.v[0]), QuatInt16::ToInt16(rotation.v[1]), QuatInt16::ToInt16(rotation.v[2]), QuatInt16::ToInt16(rotation.v[3])};
		const target::XModelTagPos position{place.position[0], place.position[1], place.position[2]};
		const auto distance = static_cast<unsigned char>(count - parent);

		const auto children = static_cast<std::size_t>(count - new_asset->numRootBones);
		const auto part_children = static_cast<std::size_t>(part->numBones - 1);
		append(new_asset->parentList, children, &distance, 1, allocator);
		append(new_asset->parentList, children + 1, part->parentList, part_children, allocator);
		append(new_asset->tagAngles, children, &angles, 1, allocator);
		append(new_asset->tagAngles, children + 1, part->tagAngles, part_children, allocator);
		append(new_asset->tagPositions, children, &position, 1, allocator);
		append(new_asset->tagPositions, children + 1, part->tagPositions, part_children, allocator);
		append(new_asset->boneNames, count, part->boneNames, part->numBones, allocator);
		append(new_asset->partClassification, count, part->partClassification, part->numBones, allocator);
		const auto placed = bone_rig::compose(get_transform(new_asset->baseMat[parent]), {rotation, {place.position[0], place.position[1], place.position[2]}});
		append(new_asset->baseMat, count, part->baseMat, part->numBones, allocator);
		for (auto i = static_cast<int>(count); i < total; i++)
		{
			auto& mat = new_asset->baseMat[i];
			const auto base = bone_rig::compose(placed, get_transform(mat));
			std::ranges::copy(base.rotation.v, mat.quat);
			std::ranges::copy(base.position.v, mat.trans);
		}

		append(new_asset->boneInfo, count, part->boneInfo, part->numBones, allocator);
		new_asset->numBones = static_cast<unsigned char>(total);
		return placed;
	}
}
