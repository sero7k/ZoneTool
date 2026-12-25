#include <std_include.hpp>

#include "../include.hpp"
#include "physics_fx.hpp"
#include "havok.hpp"

#include <iw8/assets/physics.hpp>

namespace zonetool::iw7::converter::iw8::physics_fx
{
	namespace
	{
		namespace target = zonetool::iw8;

		target::PhysicsFXPipeline* convert(const PhysicsFXPipeline* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::PhysicsFXPipeline>();
			result->name = asset->name;
			result->numParticlesPerInstance = asset->maxParticles;
			result->callbackImpulseThreshold = 1.0f;

			for (const auto& effect : std::span(asset->effects, asset->numEffects))
			{
				switch (effect.type)
				{
				case PHYSICS_FX_EFFECT_SOLVE_SPHERE_CONTACTS:
				case PHYSICS_FX_EFFECT_SOLVE_CONVEX_CONTACTS:
					result->friction = effect.u.solveContacts.friction;
					result->restitution = effect.u.solveContacts.restitution;
					break;
				case PHYSICS_FX_EFFECT_INTEGRATE:
				{
					const auto& integrate = effect.u.integrate;
					if (integrate.linearDamping != 0.0f || integrate.angularDamping != 0.0f)
					{
						result->integrator.type = target::Types_PhysicsFXPipelineIntegrator_LinAngDamping;
						result->integrator.u.linVelDampingIntegrator.linearDamping = integrate.linearDamping;
						result->integrator.u.linVelDampingIntegrator.angularDamping = integrate.angularDamping;
					}
					break;
				}
				case PHYSICS_FX_EFFECT_COLLISION_FLAGS:
					result->particleParticleCollisions = effect.u.collisionFlags.particleCollisions;
					break;
				default:
					break;
				}
			}

			return result;
		}

		template <typename T>
		const T* find_loaded(const XAssetType type, const T* asset, const void* data)
		{
			return data ? asset : static_cast<const T*>(db_find_asset(type, asset->name));
		}
	}

	void dump(PhysicsFXPipeline* asset)
	{
		if (!mark_dumped(ASSET_TYPE_PHYSICS_FX_PIPELINE, asset->name))
		{
			return;
		}

		const auto source = find_loaded(ASSET_TYPE_PHYSICS_FX_PIPELINE, asset, asset->effects);
		if (!source || !source->effects)
		{
			ZONETOOL_WARNING("physicsfxpipeline \"%s\" is not loaded, not converted", asset->name);
			return;
		}

		utils::memory::allocator allocator;
		target::physics_fx_pipeline::dump(convert(source, allocator));
		add_csv_row(target::type_to_string(target::ASSET_TYPE_PHYSICS_FX_PIPELINE), asset->name);
	}

	void dump(PhysicsFXShape* asset)
	{
		if (!mark_dumped(ASSET_TYPE_PHYSICS_FX_SHAPE, asset->name))
		{
			return;
		}

		const auto source = find_loaded(ASSET_TYPE_PHYSICS_FX_SHAPE, asset, asset->points);
		if (!source || !source->points)
		{
			ZONETOOL_WARNING("physicsfxshape \"%s\" is not loaded, not converted", asset->name);
			return;
		}

		auto havok_data = havok::convert_fx_shape(source);

		target::PhysicsFXShape converted{};
		converted.name = asset->name;
		converted.havokData = havok_data.data();
		converted.havokDataSize = static_cast<unsigned int>(havok_data.size());
		target::physics_fx_shape::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_PHYSICS_FX_SHAPE), asset->name);
	}
}
