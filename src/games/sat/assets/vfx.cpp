#include <std_include.hpp>
#include "vfx.hpp"

namespace zonetool::sat
{
	using enum particle_module_field_kind;

	particle_module_layout get_module_layout(const std::uint16_t type)
	{
		switch (type)
		{
		case 0x0: return {0x30, {{{curves, 0x18, 2}}}};
		case 0x1: return {0x90, {{{curve, 0x70}, {curve, 0x80}}}};
		case 0x2: return {0x160, {{{linked_assets, 0x8}, {curves, 0xD0, 1}}}};
		case 0x3: case 0x9: case 0xA: case 0x13: case 0x19: case 0x1E: case 0x28: case 0x2C: case 0x37: return {0x10};
		case 0x4: return {0x30, {{{linked_assets, 0x10}}}};
		case 0x5: return {0x20, {{{dismemberment_type, 0x18}}}};
		case 0x6: return {0x80, {{{curves, 0x50, 4}, {linked_assets, 0x68}}}};
		case 0x7: return {0x60, {{{compute_data, 0x0}}}};
		case 0x8: case 0xD: case 0x15: case 0x18: case 0x27: case 0x31: case 0x34: case 0x3B: case 0x42: return {0x30};
		case 0xB: return {0x50};
		case 0xC: return {0x20, {{{curves, 0x18, 1}}}};
		case 0x10: return {0xB0, {{{light, 0x10}}}};
		case 0x11: return {0x120, {{{linked_assets, 0x10}}}};
		case 0x12: return {0x30, {{{curves, 0x8, 2}, {linked_assets, 0x20}}}};
		case 0x14: case 0x17: case 0x1F: case 0x2A: case 0x3A: return {0x20, {{{linked_assets, 0x10}}}};
		case 0x16: case 0x1A: case 0x1B: case 0x29: case 0x2D: return {0x20};
		case 0x1C: return {0x70, {{{curve, 0x50}, {curve, 0x60}}}};
		case 0x1D: return {0x60, {{{linked_assets, 0x50}}}};
		case 0x20: return {0x20, {{{curves, 0x10, 1}}}};
		case 0x21: case 0x23: return {0x60, {{{curves, 0x50, 6}}}};
		case 0x22: return {0x60, {{{curves, 0x50, 5}}}};
		case 0x24: return {0x60, {{{linked_assets, 0x30}, {vectors, 0x40}, {curves, 0x50, 3}}}};
		case 0x25: return {0x70, {{{curve, 0x40}, {curves, 0x50, 6}}}};
		case 0x26: return {0x40, {{{curves, 0x38, 4}}}};
		case 0x2B: return {0x90};
		case 0x2E: return {0x60, {{{curves, 0x10, 8}}}};
		case 0x2F: return {0x20, {{{curves, 0x8, 4}}}};
		case 0x30: return {0x30, {{{curves, 0x8, 8}}}};
		case 0x32: case 0x35: case 0x38: case 0x3D: case 0x43: case 0x44: case 0x46: return {0x20, {{{curves, 0x8, 2}}}};
		case 0x33: return {0x40, {{{curves, 0x8, 10}}}};
		case 0x36: return {0x50, {{{curves, 0x30, 6}}}};
		case 0x39: return {0x30, {{{curves, 0x8, 2}}}};
		case 0x3C: case 0x3E: return {0x30, {{{curves, 0x8, 6}}}};
		case 0x3F: return {0x30, {{{curves, 0x18, 2}}}};
		case 0x40: return {0x40, {{{curves, 0x8, 12}}}};
		case 0x41: case 0x47: return {0x50, {{{curves, 0x8, 6}}}};
		case 0x45: return {0x40, {{{curves, 0x18, 7}}}};
		case 0x48: return {0x30, {{{curves, 0x18, 4}}}};
		case 0x4A: case 0x4B: return {0x70, {{{linked_assets, 0x50}}}};
		case 0x49: case 0x4C: case 0x4D: case 0x4E: case 0x4F: case 0x50: return {0x80, {{{linked_assets, 0x50}}}};
		default: return {};
		}
	}

	namespace
	{
		template <typename Walk>
		void walk_linked_asset(Walk& walk, const std::uint16_t module_type, ParticleLinkedAssetDef& asset)
		{
			switch (module_type)
			{
			case 0x2:
			case 0x1D:
			case 0x49:
			case 0x4A:
			case 0x4B:
			case 0x4C:
			case 0x4D:
			case 0x4E:
			case 0x4F:
			case 0x50:
				walk.asset(ASSET_TYPE_VFX, asset.particleSystem);
				break;
			case 0x4:
			case 0x11:
				walk.asset(ASSET_TYPE_MATERIAL, asset.material);
				break;
			case 0x6:
				walk.asset(ASSET_TYPE_LENSFLARE, asset.lensFlare);
				break;
			case 0x12:
				walk.asset(ASSET_TYPE_MAYHEM, asset.mayhem);
				break;
			case 0x14:
			case 0x24:
				walk.asset(ASSET_TYPE_XMODEL, asset.model);
				break;
			case 0x17:
				walk.asset(ASSET_TYPE_PARTICLE_SIM_ANIMATION, asset.particleSim);
				break;
			case 0x2A:
				walk.asset(ASSET_TYPE_VECTORFIELD, asset.vectorField);
				break;
			case 0x3A:
				walk.asset(ASSET_TYPE_PHYSICS_FX_PIPELINE, asset.physicsFXData.physicsFXPipeline);
				walk.asset(ASSET_TYPE_PHYSICS_FX_SHAPE, asset.physicsFXData.physicsFXShape);
				break;
			default:
				break;
			}
		}

		template <typename Walk>
		void walk_linked_assets(Walk& walk, const std::uint16_t module_type, ParticleLinkedAssetListDef& list)
		{
			if (const auto assets = walk.shared_array(list.assetList, list.numAssets, 7))
			{
				for (auto i = 0; i < list.numAssets; i++)
				{
					walk_linked_asset(walk, module_type, assets[i]);
				}
			}
		}

		template <typename Walk>
		void walk_curve(Walk& walk, ParticleCurveDef& curve)
		{
			walk.shared_array(curve.controlPoints, curve.numControlPoints, 15);
		}

		template <typename Walk>
		void walk_curves(Walk& walk, ParticleCurveDef*& field, const std::size_t count)
		{
			if (const auto curves = walk.shared_array(field, count, 15))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_curve(walk, curves[i]);
				}
			}
		}

		template <typename Walk>
		void walk_light(Walk& walk, ParticleModuleLight& light)
		{
			walk.asset(ASSET_TYPE_GOBO, light.gobo);
			walk.array(light.goboData, 0x40, 3);
			walk.asset(ASSET_TYPE_MOVIE, light.movie);
			walk.asset(ASSET_TYPE_LIGHT_DEF, light.lightDef);
		}

		template <typename Walk>
		void walk_compute(Walk& walk, ParticleModuleCompute& compute)
		{
			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.shared_array(compute.simulationData, compute.simulationDataSize, 3);
			walk.keep_temp(compute.simulationData, compute.simulationDataSize);
			walk.pop_stream();

			walk.shared_array(compute.simulationScales, compute.simulationScalesSize, 0);

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.shared_array(compute.unknown40, compute.unknown40Size, 3);
			walk.keep_temp(compute.unknown40, compute.unknown40Size);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_module_field(Walk& walk, const std::uint16_t type, std::uint8_t* data, const particle_module_field& field)
		{
			auto* const address = data + field.offset;
			switch (field.kind)
			{
			case linked_assets:
				walk_linked_assets(walk, type, *reinterpret_cast<ParticleLinkedAssetListDef*>(address));
				break;
			case curve:
				walk_curve(walk, *reinterpret_cast<ParticleCurveDef*>(address));
				break;
			case curves:
				walk_curves(walk, *reinterpret_cast<ParticleCurveDef**>(address), field.count);
				break;
			case light:
				walk_light(walk, *reinterpret_cast<ParticleModuleLight*>(address));
				break;
			case dismemberment_type:
				walk.asset(ASSET_TYPE_DISMEMBERMENTTYPE, *reinterpret_cast<DismembermentType**>(address));
				break;
			case compute_data:
				walk_compute(walk, *reinterpret_cast<ParticleModuleCompute*>(address));
				break;
			case vectors:
			{
				auto& list = *reinterpret_cast<ParticleModuleVectors*>(address);
				walk.shared_array(list.vectors, list.count, 3);
				break;
			}
			default:
				break;
			}
		}

		template <typename Walk>
		void walk_module_data(Walk& walk, ParticleModuleDef& module)
		{
			const auto type = module.moduleType;
			const auto layout = get_module_layout(type);
			if (!layout.size)
			{
				return;
			}

			const auto data = walk.shared_array(module.moduleData, layout.size, 15, type);
			if (!data)
			{
				return;
			}

			for (const auto& field : layout.fields)
			{
				walk_module_field(walk, type, data, field);
			}
		}

		template <typename Walk>
		void walk_states(Walk& walk, ParticleEmitterDef& emitter)
		{
			const auto states = walk.shared_array(emitter.stateDefs, emitter.numStates, 15);
			if (!states)
			{
				return;
			}

			for (auto i = 0; i < emitter.numStates; i++)
			{
				if (const auto groups = walk.shared_array(states[i].moduleGroupDefs, 3, 15))
				{
					for (auto j = 0; j < 3; j++)
					{
						if (const auto modules = walk.shared_array(groups[j].moduleDefs, groups[j].numModules, 15))
						{
							for (auto k = 0; k < groups[j].numModules; k++)
							{
								walk_module_data(walk, modules[k]);
								walk.shared_array(modules[k].unknown8, modules[k].numUnknown8, 1);
							}
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_emitter(Walk& walk, ParticleEmitterDef& emitter)
		{
			if (const auto properties = walk.shared_array(emitter.properties, 1, 15))
			{
				walk_curve(walk, properties->fadeCurveDef);
			}

			walk_states(walk, emitter);
			walk.shared_array(emitter.unknown50, emitter.numUnknown50, 1);
			walk.array(emitter.unknown58, emitter.numUnknown58, 3);
		}

		template <typename Walk>
		void walk_graph_expression(Walk& walk, ParticleGraphExpression& expression)
		{
			walk.array(expression.unknown0, expression.numUnknown0, 3);

			if (const auto strings = walk.array(expression.strings, expression.numStrings, 7))
			{
				for (auto i = 0; i < expression.numStrings; i++)
				{
					walk.string(strings[i]);
				}
			}

			if (const auto nodes = walk.array(expression.nodes, expression.numNodes, 7))
			{
				for (auto i = 0; i < expression.numNodes; i++)
				{
					if (const auto node = walk.array(nodes[i], 1, 7))
					{
						auto& data = reinterpret_cast<std::uint8_t*&>(node->data);
						if (node->type == 1)
						{
							walk.array(data, 0x10 * node->count, 3);
						}
						else if (node->type == 2)
						{
							walk.array(data, 0x20 * node->count, 3);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_graph(Walk& walk, ParticleSystemGraph& graph)
		{
			walk.array(graph.unknown0, graph.numUnknown0, 1);
			walk.array(graph.unknown8, graph.numUnknown8, 1);
			walk.array(graph.unknown10, graph.numUnknown0, 1);
			walk.array(graph.unknown18, graph.numUnknown8, 1);

			if (const auto nodes = walk.array(graph.nodes, graph.numNodes, 7))
			{
				for (auto i = 0; i < graph.numNodes; i++)
				{
					auto& data = nodes[i].data;
					walk_graph_expression(walk, data.expression);
					walk.array(data.unknown20, data.numUnknown20, 3);
					walk.array(data.unknown28, data.numUnknown28, 1);

					auto& outputs = nodes[i].outputs;
					walk.array(outputs.unknown0, outputs.numUnknown0, 1);
					walk.array(outputs.unknown8, outputs.numUnknown8, 1);
				}
			}
		}
	}

	template <typename Walk>
	void vfx::walk(Walk walk, ParticleSystemDef& asset)
	{
		if (const auto emitters = walk.shared_array(asset.emitterDefs, asset.numEmitters, 15))
		{
			for (auto i = 0; i < asset.numEmitters; i++)
			{
				walk_emitter(walk, emitters[i]);
			}
		}

		walk.script_strings(asset.scriptStrings, asset.numScriptStrings);
		walk_graph(walk, asset.graph);
	}

	template <typename Walk>
	void walk_vector_sub_fields(Walk walk, VectorField& asset)
	{
		if (const auto fields = walk.shared_array(asset.subFields, asset.numSubFields, 15))
		{
			for (auto i = 0u; i < asset.numSubFields; i++)
			{
				const auto& entries = fields[i].numEntries;
				walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
				walk.shared_array(fields[i].linearData, entries[0] * entries[1] * entries[2], 3);
				walk.pop_stream();
			}
		}
	}

	template <typename Walk>
	void walk_vector_field_image(Walk walk, VectorField& asset)
	{
		if (const auto image = walk.array(asset.image, 1, 7))
		{
			walk.asset(ASSET_TYPE_IMAGE, image->image);
			walk.array(image->data, image->image ? image->image->numElements : 0, 3);
		}
	}

	template <typename Walk>
	void vector_field::walk(Walk walk, VectorField& asset)
	{
		if (asset.type == 0)
		{
			walk_vector_sub_fields(walk, asset);
		}
		else if (asset.type == 1)
		{
			walk_vector_field_image(walk, asset);
		}
	}

	template <typename Walk>
	void footstep_vfx::walk(Walk walk, FootstepVFX& asset)
	{
		for (auto& effect : asset.footstepVFX)
		{
			walk.asset(ASSET_TYPE_VFX, effect.particleSystemDef);
		}

		for (auto& effect : asset.smallFootstepVFX)
		{
			walk.asset(ASSET_TYPE_VFX, effect.particleSystemDef);
		}
	}

	template class walked_asset<vfx, ParticleSystemDef, ASSET_TYPE_VFX>;
	template class walked_asset<vector_field, VectorField, ASSET_TYPE_VECTORFIELD>;
	template class walked_asset<footstep_vfx, FootstepVFX, ASSET_TYPE_FOOTSTEP_VFX>;
}
