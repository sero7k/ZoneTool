#include <std_include.hpp>
#include "vfx.hpp"

namespace zonetool::jup
{
	namespace
	{
		particle_module_layout get_module_layout(const std::uint16_t type)
		{
			switch (type)
			{
			case 0: return {0x30, 0x10, 2};
			case 1: return {0x90, 0x70, 2};
			case 2: return {0x150, 0xD0, 1, 0x8, true};
			case 3: case 4: case 6: case 0x10: case 0x16: case 0x17: case 0x1B: case 0x26: case 0x31: return {0x10};
			case 5: return {0x30, 0, 0, 0x10};
			case 7: return {0x90, 0x50, 4};
			case 8: return {0x40};
			case 9: return {0x60};
			case 0xA: return {0x50};
			case 0xB: case 0x12: case 0x15: case 0x2B: case 0x2E: case 0x35: case 0x3C: return {0x30};
			case 0xC: case 0xD: return {0x60, 0, 0, 0x8};
			case 0xE: return {0x110, 0, 0, 0x10};
			case 0xF: return {0x40, 0x10, 2, 0x30};
			case 0x11: case 0x14: case 0x1C: case 0x34: return {0x20, 0, 0, 0x10};
			case 0x13: case 0x18: case 0x24: case 0x28: return {0x20};
			case 0x19: return {0x70, 0x50, 2};
			case 0x1A: return {0x60, 0, 0, 0x50};
			case 0x1D: return {0x20, 0x10, 1};
			case 0x1E: return {0xC0, 0x50, 6};
			case 0x1F: return {0xA0, 0x50, 5};
			case 0x20: return {0xB0, 0x50, 6};
			case 0x21: return {0x80, 0x40, 4, 0x30, true};
			case 0x22: return {0xB0, 0x40, 7};
			case 0x23: return {0x80, 0x40, 4};
			case 0x25: return {0x30, 0, 0, 0x20};
			case 0x27: return {0xA0};
			case 0x29: return {0xB0, 0x10, 8};
			case 0x2A: return {0x90, 0x10, 8};
			case 0x2C: case 0x30: case 0x32: case 0x37: case 0x39: case 0x3D: case 0x3F: case 0x40: return {0x30, 0x10, 2};
			case 0x2D: return {0xB0, 0x10, 10};
			case 0x2F: return {0x90, 0x30, 6};
			case 0x33: return {0x40, 0x10, 2};
			case 0x36: case 0x38: return {0x70, 0x10, 6};
			case 0x3B: case 0x3E: return {0x90, 0x10, 6};
			case 0x3A: return {0xD0, 0x10, 12};
			case 0x41: return {0x50, 0x10, 4};
			case 0x42: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49: return {0x80, 0, 0, 0x50};
			case 0x43: case 0x44: return {0x70, 0, 0, 0x50};
			default: return {};
			}
		}

		template <typename Walk>
		void walk_linked_asset(Walk& walk, const std::uint16_t module_type, ParticleLinkedAssetDef& asset)
		{
			switch (module_type)
			{
			case 2:
			case 0x1A:
			case 0x42:
			case 0x43:
			case 0x44:
			case 0x45:
			case 0x46:
			case 0x47:
			case 0x48:
			case 0x49:
				walk.asset(ASSET_TYPE_VFX, asset.particleSystem);
				break;
			case 5:
				for (auto& material : asset.decal.materials)
				{
					walk.asset(ASSET_TYPE_MATERIAL, material);
				}
				break;
			case 0xC:
			case 0xD:
				walk.asset(ASSET_TYPE_LIGHT_DEF, asset.lightDef);
				break;
			case 0xE:
				walk.asset(ASSET_TYPE_MATERIAL, asset.material);
				break;
			case 0xF:
				walk.asset(ASSET_TYPE_MAYHEM, asset.mayhem);
				break;
			case 0x11:
			case 0x21:
				walk.asset(ASSET_TYPE_XMODEL, asset.model);
				break;
			case 0x14:
				walk.asset(ASSET_TYPE_PARTICLE_SIM_ANIMATION, asset.particleSim);
				break;
			case 0x1C:
				walk.string(asset.sound);
				break;
			case 0x25:
				walk.asset(ASSET_TYPE_VECTORFIELD, asset.vectorField);
				break;
			case 0x34:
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
			if (const auto assets = walk.array(list.assetList, list.numAssets, 7))
			{
				for (auto i = 0; i < list.numAssets; i++)
				{
					walk_linked_asset(walk, module_type, assets[i]);
				}
			}
		}

		template <typename Walk>
		void walk_curves(Walk& walk, ParticleCurveDef* curves, const std::size_t count)
		{
			for (auto i = 0u; i < count; i++)
			{
				walk.array(curves[i].controlPoints, curves[i].numControlPoints, 15);
			}
		}

		template <typename Walk>
		void walk_module_data(Walk& walk, ParticleModuleDef& module)
		{
			const auto type = module.moduleType;
			const auto layout = get_module_layout(type);
			const auto data = walk.array(module.moduleData, layout.size, 15);
			if (!data)
			{
				return;
			}

			const auto curves = reinterpret_cast<ParticleCurveDef*>(data + layout.curves_offset);
			const auto linked_assets = reinterpret_cast<ParticleLinkedAssetListDef*>(data + layout.linked_assets_offset);
			if (layout.linked_assets_offset && layout.linked_assets_first)
			{
				walk_linked_assets(walk, type, *linked_assets);
			}

			walk_curves(walk, curves, layout.curve_count);

			if (layout.linked_assets_offset && !layout.linked_assets_first)
			{
				walk_linked_assets(walk, type, *linked_assets);
			}

			if (type == 8)
			{
				auto& compute = *reinterpret_cast<ParticleModuleCompute*>(data);
				walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
				walk.array(compute.data, compute.dataSize, 0);
				walk.keep_temp(compute.data, compute.dataSize);
				walk.pop_stream();
			}
		}

		template <typename Walk>
		void walk_emitter(Walk& walk, ParticleEmitterDef& emitter)
		{
			if (const auto states = walk.array(emitter.stateDefs, emitter.numStates, 15))
			{
				for (auto i = 0; i < emitter.numStates; i++)
				{
					if (const auto groups = walk.array(states[i].moduleGroupDefs, 3, 15))
					{
						for (auto j = 0; j < 3; j++)
						{
							if (const auto modules = walk.array(groups[j].moduleDefs, groups[j].numModules, 15))
							{
								for (auto k = 0; k < groups[j].numModules; k++)
								{
									walk_module_data(walk, modules[k]);
									walk.array(modules[k].unknown8, modules[k].numUnknown8, 1);
								}
							}
						}
					}
				}
			}

			walk.array(emitter.fadeCurveDef.controlPoints, emitter.fadeCurveDef.numControlPoints, 15);
			walk.array(emitter.unknown98, emitter.numUnknown98, 1);
			walk.array(emitter.unknownA0, emitter.numUnknownA0, 3);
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
		if (const auto emitters = walk.array(asset.emitterDefs, asset.numEmitters, 15))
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
	void vector_field::walk(Walk walk, VectorField& asset)
	{
		if (const auto fields = walk.array(asset.subFields, asset.numSubFields, 15))
		{
			for (auto i = 0u; i < asset.numSubFields; i++)
			{
				const auto& entries = fields[i].numEntries;
				walk.array(fields[i].linearData, entries[0] * entries[1] * entries[2], 3);
			}
		}
	}

	template class walked_asset<vfx, ParticleSystemDef, ASSET_TYPE_VFX>;
	template class walked_asset<vector_field, VectorField, ASSET_TYPE_VECTORFIELD>;

	void footstep_vfx::read(zone_reader& reader, FootstepVFX* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);

		for (auto& effect : asset->footstepVFX)
		{
			reader.read_asset(ASSET_TYPE_VFX, effect.particleSystemDef);
		}

		for (auto& effect : asset->smallFootstepVFX)
		{
			reader.read_asset(ASSET_TYPE_VFX, effect.particleSystemDef);
		}
		reader.pop_stream();
	}

	void footstep_vfx::write(zone_base* zone, zone_buffer* buf)
	{
		auto* dest = buf->write(this->asset_);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);

		for (auto& effect : dest->footstepVFX)
		{
			write_asset(zone, ASSET_TYPE_VFX, effect.particleSystemDef);
		}

		for (auto& effect : dest->smallFootstepVFX)
		{
			write_asset(zone, ASSET_TYPE_VFX, effect.particleSystemDef);
		}
		buf->pop_stream();
	}

	void footstep_vfx::dump(FootstepVFX* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("footstepvfx\\"s + xhash_name(asset->name) + ".footstepvfxb"))
		{
			return;
		}

		dump.dump_single(asset);
		for (const auto& effect : asset->footstepVFX)
		{
			dump.dump_asset(effect.particleSystemDef);
		}

		for (const auto& effect : asset->smallFootstepVFX)
		{
			dump.dump_asset(effect.particleSystemDef);
		}
		dump.close();
	}

	FootstepVFX* footstep_vfx::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("footstepvfx\\"s + name + ".footstepvfxb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing footstepvfx \"%s\"...", name.data());

		auto* asset = read.read_single<FootstepVFX>();
		asset->name = parsed_asset_hash(asset->name, name);
		for (auto& effect : asset->footstepVFX)
		{
			parse_asset(read, effect.particleSystemDef);
		}

		for (auto& effect : asset->smallFootstepVFX)
		{
			parse_asset(read, effect.particleSystemDef);
		}
		read.close();
		return asset;
	}

	void footstep_vfx::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<FootstepVFX>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void footstep_vfx::load_depending(zone_base* zone)
	{
		if (this->referenced())
		{
			return;
		}

		for (const auto& effect : this->asset_->footstepVFX)
		{
			add_asset(zone, ASSET_TYPE_VFX, effect.particleSystemDef);
		}

		for (const auto& effect : this->asset_->smallFootstepVFX)
		{
			add_asset(zone, ASSET_TYPE_VFX, effect.particleSystemDef);
		}
	}

	std::string footstep_vfx::name()
	{
		return this->name_;
	}

	std::int32_t footstep_vfx::type()
	{
		return ASSET_TYPE_FOOTSTEP_VFX;
	}
}
