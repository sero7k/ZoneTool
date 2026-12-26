#include <std_include.hpp>
#include "world_cut.hpp"

#include <numbers>
#include <sstream>

namespace zonetool::t7::world_cut
{
	namespace
	{
		struct plane
		{
			float normal[3];
		};

		float dot(const float* a, const float* b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		class visibility
		{
		public:
			explicit visibility(const view& camera) : camera_(camera)
			{
				const auto yaw = to_radians(camera.yaw);
				const auto pitch = to_radians(camera.pitch);
				const float forward[]{std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), -std::sin(pitch)};
				const float left[]{-std::sin(yaw), std::cos(yaw), 0.0f};
				const float up[]{std::sin(pitch) * std::cos(yaw), std::sin(pitch) * std::sin(yaw), std::cos(pitch)};

				const auto half_width = std::tan(to_radians(camera.fov) / 2.0f);
				const auto half_height = half_width * 9.0f / 16.0f;
				this->planes_ = {make_side(forward, left, half_width, 1.0f), make_side(forward, left, half_width, -1.0f),
					make_side(forward, up, half_height, 1.0f), make_side(forward, up, half_height, -1.0f)};
			}

			bool sees(const float* mins, const float* maxs, const bool check_size) const
			{
				float offset[3];
				float half[3];
				auto outside = 0.0f;
				for (auto i = 0; i < 3; i++)
				{
					half[i] = (maxs[i] - mins[i]) / 2.0f;
					offset[i] = (maxs[i] + mins[i]) / 2.0f - this->camera_.eye[i];
					const auto gap = std::max(std::abs(offset[i]) - half[i], 0.0f);
					outside += gap * gap;
				}

				if (outside <= this->camera_.keep_radius * this->camera_.keep_radius)
				{
					return true;
				}

				for (const auto& side : this->planes_)
				{
					const auto reach = std::abs(side.normal[0]) * half[0] + std::abs(side.normal[1]) * half[1] + std::abs(side.normal[2]) * half[2];
					if (dot(side.normal, offset) < -reach)
					{
						return false;
					}
				}

				return !check_size || std::sqrt(dot(half, half)) >= this->camera_.min_size * std::sqrt(outside);
			}

		private:
			static float to_radians(const float degrees)
			{
				return degrees * std::numbers::pi_v<float> / 180.0f;
			}

			static plane make_side(const float* forward, const float* side, const float half_size, const float sign)
			{
				plane result{};
				for (auto i = 0; i < 3; i++)
				{
					result.normal[i] = forward[i] * half_size - side[i] * sign;
				}

				return result;
			}

			view camera_;
			std::array<plane, 4> planes_{};
		};

		std::vector<bool> cut_surfaces(GfxWorld* world, const visibility& eye)
		{
			auto& dpvs = world->dpvs;
			std::vector<bool> seen(world->surfaceCount);
			for (auto i = 0; i < world->surfaceCount; i++)
			{
				seen[i] = eye.sees(&dpvs.surfaces[i].bounds[0][0], &dpvs.surfaces[i].bounds[1][0], false);
			}

			const std::array<unsigned int, 5> list_ends{dpvs.gbufferSurfsEnd, dpvs.gbufferDecalSurfsEnd, dpvs.litForwardSurfsEnd,
				dpvs.litTransSurfsEnd, static_cast<unsigned int>(world->surfaceCount)};
			auto begin = 0u;
			for (const auto end : list_ends)
			{
				auto stand_in = begin;
				while (stand_in < end && !seen[stand_in])
				{
					stand_in++;
				}

				stand_in = stand_in < end ? stand_in : begin;
				for (auto i = begin; i < end; i++)
				{
					if (!seen[i])
					{
						dpvs.surfaces[i].material = dpvs.surfaces[stand_in].material;
						if (i < dpvs.staticSurfaceCount && stand_in < dpvs.staticSurfaceCount)
						{
							dpvs.surfaceMaterials[i] = dpvs.surfaceMaterials[stand_in];
						}
					}
				}

				begin = std::max(begin, end);
			}

			return seen;
		}

		std::size_t cut_models(GfxWorld* world, const visibility& eye)
		{
			auto& dpvs = world->dpvs;
			std::vector<bool> seen(dpvs.smodelCount);
			XModel* stand_in = nullptr;
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				const auto& inst = dpvs.smodelDrawInsts[i];
				seen[i] = !inst.hidden && eye.sees(&inst.mins[0], &inst.maxs[0], true);
				if (seen[i] && !stand_in && !inst.sanim)
				{
					stand_in = inst.model;
				}
			}

			if (!stand_in)
			{
				throw std::runtime_error("the camera of the cut sees no static model");
			}

			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				if (!seen[i])
				{
					auto& inst = dpvs.smodelDrawInsts[i];
					inst.model = stand_in;
					inst.hidden = 1;
					inst.posedBones = nullptr;
					inst.numPosedBones = 0;
					inst.sanim = nullptr;
				}
			}

			return std::ranges::count(seen, true);
		}

		void cut_decals(GfxWorld* world, const visibility& eye)
		{
			auto kept = 0u;
			Material* stand_in = nullptr;
			std::vector<GfxVolumeDecal*> unseen;
			for (auto i = 0u; i < world->volumeDecalCount; i++)
			{
				auto& decal = world->volumeDecals[i];
				float mins[3];
				float maxs[3];
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = decal.localToWld[3][axis] - decal.boundSphereRadius;
					maxs[axis] = decal.localToWld[3][axis] + decal.boundSphereRadius;
				}

				if (eye.sees(mins, maxs, false))
				{
					kept++;
					stand_in = decal.material;
				}
				else
				{
					unseen.emplace_back(&decal);
				}
			}

			for (auto* decal : unseen)
			{
				decal->hidden = true;
				decal->material = stand_in ? stand_in : world->volumeDecals[0].material;
			}

			ZONETOOL_INFO("cut: %u of %u volume decals in view", kept, world->volumeDecalCount);
		}

		void cut_material_memory(GfxWorld* world)
		{
			std::unordered_set<const Material*> used;
			for (auto i = 0; i < world->surfaceCount; i++)
			{
				used.insert(world->dpvs.surfaces[i].material);
			}

			const auto end = std::remove_if(world->materialMemory, world->materialMemory + world->materialMemoryCount, [&used](const MaterialMemory& entry)
			{
				return !used.contains(entry.material);
			});
			const auto count = static_cast<int>(end - world->materialMemory);
			ZONETOOL_INFO("cut: %d of %d world materials stay", count, world->materialMemoryCount);
			world->materialMemoryCount = count;
		}
	}

	view parse_view(const std::string& text)
	{
		view camera{};
		std::istringstream stream(text);
		if (!(stream >> camera.eye[0] >> camera.eye[1] >> camera.eye[2] >> camera.yaw >> camera.pitch >> camera.fov >> camera.keep_radius >> camera.min_size))
		{
			throw std::runtime_error(std::format("cut_world \"{}\": x y z yaw pitch fov keep_radius min_size", text));
		}

		return camera;
	}

	void cut(GfxWorld* world, const view& camera)
	{
		const visibility eye(camera);
		const auto surfaces = cut_surfaces(world, eye);
		const auto models = cut_models(world, eye);
		cut_decals(world, eye);
		cut_material_memory(world);

		std::unordered_set<const XModel*> used;
		for (auto i = 0u; i < world->dpvs.smodelCount; i++)
		{
			used.insert(world->dpvs.smodelDrawInsts[i].model);
		}

		ZONETOOL_INFO("cut: %zu of %d surfaces and %zu of %u static models in view, %zu different models", static_cast<std::size_t>(std::ranges::count(surfaces, true)),
			world->surfaceCount, models, world->dpvs.smodelCount, used.size());
		ZONETOOL_INFO("cut: %d brush models, dynents %u %u, %u sun volumes, %d umbra tomes", world->modelCount, world->dpvsDyn.dynEntClientCount[0],
			world->dpvsDyn.dynEntClientCount[1], world->sunVolumeCount, world->umbraNumTomes);
	}

	void rename_level(const XAsset& asset, const char* name, const char* base_name)
	{
		if (asset.type == ASSET_TYPE_GFXWORLD)
		{
			auto* world = static_cast<GfxWorld*>(asset.header);
			world->name = name;
			world->baseName = base_name;
		}
		else if (asset.type == ASSET_TYPE_COMWORLD)
		{
			static_cast<ComWorld*>(asset.header)->name = name;
		}
	}
}
