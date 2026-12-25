#include <std_include.hpp>
#include "sun_casters.hpp"
#include "../xmodel.hpp"

#include <t7_iw7/parallel.hpp>
#include <t7_iw7/assets/xmodel.hpp>

namespace zonetool::t7::converter::h1::world_light::sun_casters
{
	namespace
	{
		constexpr auto sample_spacing = 8.0f; // as the lamps of long triangles
		constexpr auto max_steps = 256u;

		class shade
		{
		public:
			shade(const gfxworld::world_build& build, const light_scene& scene)
				: scene_(scene)
				, models_(build.source.gfx_world->dpvs.smodelCount)
				, surfaces_(build.source.gfx_world->surfaceCount)
			{
				for (auto i = 0u; i < this->models_.size(); i++)
				{
					this->models_[i] = is_drawn(build.source.gfx_world->dpvs.smodelDrawInsts[i]);
				}

				for (const auto& surface : build.surfaces)
				{
					if (surface.source_surface && surface.casts_sun_shadow)
					{
						this->surfaces_.at(*surface.source_surface) = true;
					}
				}
			}

			bool covers(const vector3& position) const
			{
				return this->scene_.is_shaded(position, [&](const std::uint32_t owner)
				{
					return owner & light_scene::world_owner ? this->surfaces_.at(owner & ~light_scene::world_owner) : this->models_.at(owner);
				});
			}

			const vector3& sun_direction() const
			{
				return this->scene_.sun_direction();
			}

		private:
			static bool is_drawn(const GfxStaticModelDrawInst& inst) // H1 has no shadow of a model material that is not drawn
			{
				if (!inst.model || !inst.model->name || inst.hidden || inst.model->name[0] == '*' || xmodel::use(inst.model).empty())
				{
					return false;
				}

				const auto meshes = iw7::xmodel::lod_meshes(inst.model);
				return !meshes.empty() && std::ranges::all_of(meshes.front().second, [](const Material* material)
				{
					return material && material->cameraRegion != CAMERA_REGION_NOT_DRAWN;
				});
			}

			const light_scene& scene_;
			std::vector<bool> models_;
			std::vector<bool> surfaces_;
		};

		bool is_sunlit(const shade& shade, const vector3& a, const vector3& b, const vector3& c)
		{
			const auto longest_edge = std::max({length(b - a), length(c - b), length(a - c)});
			if (longest_edge > sample_spacing * max_steps)
			{
				return true;
			}

			const auto steps = std::max(1u, static_cast<unsigned int>(std::ceil(longest_edge / sample_spacing)));
			const auto step_b = (b - a) * (1.0f / steps);
			const auto step_c = (c - a) * (1.0f / steps);
			const auto normal = normalize(cross(b - a, c - a));
			const auto outward = dot(normal, shade.sun_direction()) < 0.0f ? normal * -1.0f : normal;
			for (auto i = 0u; i <= steps; i++)
			{
				for (auto k = 0u; i + k <= steps; k++)
				{
					const auto position = a + step_b * static_cast<float>(i) + step_c * static_cast<float>(k);
					if (!shade.covers(position) || !shade.covers(position + outward))
					{
						return true;
					}
				}
			}

			return false;
		}

		bool is_sunlit(const shade& shade, const gfxworld::world_surface& surface)
		{
			const auto position = [&](const std::size_t index) { return to_vector(surface.vertices[surface.indices[index]].xyz); };
			for (std::size_t i = 0; i + 2 < surface.indices.size(); i += 3)
			{
				if (is_sunlit(shade, position(i), position(i + 1), position(i + 2)))
				{
					return true;
				}
			}

			return false;
		}

		bool is_sunlit(const shade& shade, const gfxworld::placed_model& model)
		{
			const auto meshes = iw7::xmodel::lod_meshes(model.model);
			if (meshes.empty() || model.lighting.ambientLightingInfo.primaryLightWeight > 0.0f)
			{
				return true;
			}

			const auto& [mesh, materials] = meshes.front();
			constexpr float center[3]{};
			for (auto i = 0u; i < materials.size(); i++)
			{
				std::vector<zonetool::iw7::GfxPackedVertex> vertices;
				std::vector<zonetool::iw7::Face> faces;
				if (!iw7::xmodel_mesh::append_placed(mesh, i, {}, model.origin, model.axis, model.scale, center, vertices, faces))
				{
					return true;
				}

				for (const auto& face : faces)
				{
					if (is_sunlit(shade, to_vector(vertices[face.v1].xyz), to_vector(vertices[face.v2].xyz), to_vector(vertices[face.v3].xyz)))
					{
						return true;
					}
				}
			}

			return false;
		}

		template <typename T>
		std::pair<std::size_t, std::size_t> mark(const shade& shade, std::vector<T>& objects, bool T::* casts_shadow)
		{
			iw7::parallel_for(static_cast<std::uint32_t>(objects.size()), [&](const std::uint32_t index, std::uint32_t)
			{
				auto& object = objects[index];
				object.is_sunlit = !(object.*casts_shadow) || is_sunlit(shade, object);
			});

			const auto casters = std::ranges::count_if(objects, casts_shadow);
			const auto shaded = std::ranges::count_if(objects, [](const T& object) { return !object.is_sunlit; });
			return {static_cast<std::size_t>(casters), static_cast<std::size_t>(shaded)};
		}
	}

	void find(gfxworld::world_build& build, const light_scene& scene)
	{
		if (!scene.has_sun())
		{
			return;
		}

		const shade shade(build, scene);
		const auto models = mark(shade, build.models, &gfxworld::placed_model::casts_shadow);
		const auto surfaces = mark(shade, build.surfaces, &gfxworld::world_surface::casts_sun_shadow);
		ZONETOOL_INFO("GfxWorld sun shadow: %zu of %zu models and %zu of %zu surfaces lie in the shade of others and cast none", models.second, models.first,
			surfaces.second, surfaces.first);
	}
}
