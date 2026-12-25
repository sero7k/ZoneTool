#include <std_include.hpp>
#include "vfx.hpp"
#include <utils/flags.hpp> // TEMPDEBUG

namespace zonetool::t10
{
	using enum particle_module_field_kind;

	particle_module_layout get_module_layout(const std::uint16_t type) // sub_28910A0
	{
		switch (type)
		{
		case 0x0: return {0x30, {{{curves, 0x18, 2}}}};
		case 0x1: return {0x90, {{{curve, 0x70}, {curve, 0x80}}}};
		case 0x2: return {0x160, {{{linked_assets, 0x8}, {curves, 0xD0, 1}}}};
		case 0x3: case 0x4: case 0x6: case 0x11: case 0x13: case 0x18: case 0x19: case 0x1D: case 0x27: case 0x35: return {0x10};
		case 0x5: return {0x30, {{{linked_assets, 0x10}}}};
		case 0x7: return {0x70, {{{curves, 0x50, 4}}}};
		case 0x8: return {0x50, {{{compute_data, 0x40}}}};
		case 0x9: return {0x40};
		case 0xA: return {0x50};
		case 0xB: return {0x20, {{{curves, 0x18, 1}}}};
		case 0xC: case 0x14: case 0x17: case 0x26: case 0x2E: case 0x32: case 0x39: case 0x40: return {0x30};
		case 0xD: return {0x70, {{{linked_assets, 0x8}, {gobo, 0x60}, {gobo_data, 0x68}}}};
		case 0xE: return {0x80, {{{linked_assets, 0x8}, {gobo, 0x70}, {gobo_data, 0x78}}}};
		case 0xF: return {0x110, {{{linked_assets, 0x10}}}};
		case 0x10: return {0x30, {{{curves, 0x8, 2}, {linked_assets, 0x20}}}};
		case 0x12: case 0x16: case 0x1E: case 0x29: case 0x38: return {0x20, {{{linked_assets, 0x10}}}};
		case 0x15: case 0x1A: case 0x28: case 0x2B: return {0x20};
		case 0x1B: return {0x70, {{{curve, 0x50}, {curve, 0x60}}}};
		case 0x1C: return {0x60, {{{linked_assets, 0x50}}}};
		case 0x1F: return {0x20, {{{curves, 0x10, 1}}}};
		case 0x20: case 0x22: return {0x60, {{{curves, 0x50, 6}}}};
		case 0x21: return {0x60, {{{curves, 0x50, 5}}}};
		case 0x23: return {0x60, {{{linked_assets, 0x30}, {vectors, 0x40}, {curves, 0x50, 3}}}};
		case 0x24: return {0x70, {{{curve, 0x40}, {curves, 0x50, 6}}}};
		case 0x25: return {0x40, {{{curves, 0x38, 4}}}};
		case 0x2A: return {0x90};
		case 0x2C: return {0x60, {{{curves, 0x10, 8}}}};
		case 0x2D: return {0x30, {{{curves, 0x8, 8}}}};
		case 0x30: return {0x40, {{{curves, 0x8, 10}}}};
		case 0x33: return {0x50, {{{curves, 0x30, 6}}}};
		case 0x2F: case 0x31: case 0x34: case 0x36: case 0x3B: case 0x41: case 0x44: return {0x20, {{{curves, 0x8, 2}}}};
		case 0x37: return {0x30, {{{curves, 0x8, 2}}}};
		case 0x3A: case 0x3C: return {0x30, {{{curves, 0x8, 6}}}};
		case 0x3D: return {0x30, {{{curves, 0x18, 2}}}};
		case 0x3E: return {0x40, {{{curves, 0x8, 12}}}};
		case 0x3F: case 0x42: return {0x50, {{{curves, 0x8, 6}}}};
		case 0x43: return {0x30, {{{curves, 0x18, 3}}}};
		case 0x45: return {0x30, {{{curves, 0x18, 4}}}};
		case 0x47: case 0x48: return {0x70, {{{linked_assets, 0x50}}}};
		case 0x46: case 0x49: case 0x4A: case 0x4B: case 0x4C: case 0x4D: return {0x80, {{{linked_assets, 0x50}}}};
		default: return {};
		}
	}

	namespace
	{
		template <typename Walk>
		void walk_linked_asset(Walk& walk, const std::uint16_t module_type, ParticleLinkedAssetDef& asset) // sub_288DFD0
		{
			switch (module_type)
			{
			case 0x2:
			case 0x1C:
			case 0x46:
			case 0x47:
			case 0x48:
			case 0x49:
			case 0x4A:
			case 0x4B:
			case 0x4C:
			case 0x4D:
				walk.asset(ASSET_TYPE_VFX, asset.particleSystem);
				break;
			case 0x5:
				for (auto& material : asset.decal.materials)
				{
					walk.asset(ASSET_TYPE_MATERIAL, material);
				}
				break;
			case 0xD:
			case 0xE:
				walk.asset(ASSET_TYPE_LIGHT_DEF, asset.lightDef);
				break;
			case 0xF:
				walk.asset(ASSET_TYPE_MATERIAL, asset.material);
				break;
			case 0x10:
				walk.asset(ASSET_TYPE_MAYHEM, asset.mayhem);
				break;
			case 0x12:
			case 0x23:
				walk.asset(ASSET_TYPE_XMODEL, asset.model);
				break;
			case 0x16:
				walk.asset(ASSET_TYPE_PARTICLE_SIM_ANIMATION, asset.particleSim);
				break;
			case 0x29:
				walk.asset(ASSET_TYPE_VECTORFIELD, asset.vectorField);
				break;
			case 0x38:
				walk.asset(ASSET_TYPE_PHYSICS_FX_PIPELINE, asset.physicsFXData.physicsFXPipeline);
				walk.asset(ASSET_TYPE_PHYSICS_FX_SHAPE, asset.physicsFXData.physicsFXShape);
				break;
			default:
				break;
			}
		}

		template <typename Walk>
		void walk_linked_assets(Walk& walk, const std::uint16_t module_type, ParticleLinkedAssetListDef& list) // sub_288E150
		{
			if (const auto assets = walk.keyed(list.assetList, list.numAssets, 7))
			{
				for (auto i = 0; i < list.numAssets; i++)
				{
					walk_linked_asset(walk, module_type, assets[i]);
				}
			}
		}

		template <typename Walk>
		void walk_curve(Walk& walk, ParticleCurveDef& curve) // sub_2893620
		{
			walk.keyed(curve.controlPoints, curve.numControlPoints, 15);
		}

		template <typename Walk>
		void walk_curves(Walk& walk, ParticleCurveDef*& field, const std::size_t count) // sub_288DB50
		{
			if (const auto curves = walk.keyed(field, count, 15))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_curve(walk, curves[i]);
				}
			}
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
			case gobo:
				walk.asset(ASSET_TYPE_GOBO, *reinterpret_cast<Gobo**>(address));
				break;
			case gobo_data:
				walk.array(*reinterpret_cast<std::uint8_t**>(address), 0x40, 3);
				break;
			case compute_data:
			{
				auto& compute = *reinterpret_cast<ParticleModuleCompute*>(data);
				walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
				walk.keyed(compute.data, compute.dataSize, 3);
				walk.keep_temp(compute.data, compute.dataSize);
				walk.pop_stream();
				break;
			}
			case vectors:
			{
				auto& vectors_data = *reinterpret_cast<vec4_t**>(address);
				walk.keyed(vectors_data, *reinterpret_cast<unsigned int*>(address + 8), 3);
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

			const auto data = walk.keyed(module.moduleData, layout.size, 15);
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
			const auto states = walk.keyed(emitter.stateDefs, emitter.numStates, 15);
			if (!states)
			{
				return;
			}

			for (auto i = 0; i < emitter.numStates; i++)
			{
				if (const auto groups = walk.keyed(states[i].moduleGroupDefs, 3, 15)) // sub_288E930
				{
					for (auto j = 0; j < 3; j++)
					{
						if (const auto modules = walk.keyed(groups[j].moduleDefs, groups[j].numModules, 15))
						{
							for (auto k = 0; k < groups[j].numModules; k++)
							{
								walk_module_data(walk, modules[k]);
								walk.keyed(modules[k].unknown8, modules[k].numUnknown8, 1);
							}
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_emitter(Walk& walk, ParticleEmitterDef& emitter) // sub_288DC50
		{
			if (const auto properties = walk.keyed(emitter.properties, 1, 15))
			{
				walk_curve(walk, properties->fadeCurveDef); // sub_288DA30
			}

			walk_states(walk, emitter);
			walk.keyed(emitter.unknown50, emitter.numUnknown50, 1);
			walk.array(emitter.unknown58, emitter.numUnknown58, 3);
		}

		template <typename Walk>
		void walk_graph_expression(Walk& walk, ParticleGraphExpression& expression) // sub_28A0CB0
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
					if (const auto node = walk.array(nodes[i], 1, 7)) // sub_28A0AC0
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
		void walk_graph(Walk& walk, ParticleSystemGraph& graph) // sub_2893740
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
	void vfx::walk(Walk walk, ParticleSystemDef& asset) // sub_28932F0
	{
		trace_walk = utils::flags::has_flag("trace_walk"); // TEMPDEBUG
		if (const auto emitters = walk.keyed(asset.emitterDefs, asset.numEmitters, 15))
		{
			for (auto i = 0; i < asset.numEmitters; i++)
			{
				walk_emitter(walk, emitters[i]);
			}
		}

		walk.keyed_script_strings(asset.scriptStrings, asset.numScriptStrings);
		walk_graph(walk, asset.graph);
	}

	template <typename Walk>
	void walk_vector_sub_fields(Walk walk, VectorField& asset)
	{
		if (const auto fields = walk.keyed(asset.subFields, asset.numSubFields, 15)) // sub_28B1340
		{
			for (auto i = 0u; i < asset.numSubFields; i++)
			{
				const auto& entries = fields[i].numEntries;
				walk.keyed(fields[i].linearData, entries[0] * entries[1] * entries[2], 3);
			}
		}
	}

	template <typename Walk>
	void walk_vector_field_image(Walk walk, VectorField& asset)
	{
		if (const auto image = walk.array(asset.image, 1, 7)) // sub_28B17D0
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
			write_asset(zone, buf, ASSET_TYPE_VFX, effect.particleSystemDef);
		}

		for (auto& effect : dest->smallFootstepVFX)
		{
			write_asset(zone, buf, ASSET_TYPE_VFX, effect.particleSystemDef);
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
