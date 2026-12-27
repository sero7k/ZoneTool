#include <std_include.hpp>
#include "particle_simulation.hpp"

namespace zonetool::t10::converter::sat::vfx
{
	namespace
	{
		using enum particle_module_field_kind;

		template <typename T, typename S, typename Convert>
		T* convert_shared(const S* source, const std::size_t count, utils::memory::allocator& allocator, converted_arrays& arrays, Convert convert)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto key = std::make_tuple(static_cast<const void*>(source), count, sizeof(T));
			if (const auto entry = arrays.find(key); entry != arrays.end())
			{
				return static_cast<T*>(entry->second);
			}

			auto* result = convert_array<T>(source, count, allocator, convert);
			arrays.emplace(key, result);
			return result;
		}

		std::uint64_t convert_state_flags(const std::uint64_t flags)
		{
			constexpr std::pair<int, int> bits[]
			{
				{1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6}, {7, 7}, {8, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}, {13, 13}, {14, 14},
				{15, 59}, {16, 15}, {17, 16}, {18, 17}, {19, 18}, {20, 19}, {21, 20}, {22, 21}, {23, 22}, {24, 57}, {25, 23}, {26, 53},
				{27, 25}, {29, 27}, {30, 28}, {31, 29}, {32, 30}, {34, 32}, {35, 33}, {36, 35}, {37, 36}, {40, 39}, {41, 40}, {42, 41},
				{43, 42}, {44, 43}, {45, 24}, {46, 62}, {47, 44}, {49, 58}, {50, 46}, {53, 49}, {54, 34}, {56, 51},
			};

			std::uint64_t result = 0;
			auto remaining = flags;
			for (const auto& [source_bit, target_bit] : bits)
			{
				result |= (flags >> source_bit & 1) << target_bit;
				remaining &= ~(1ull << source_bit);
			}

			if (remaining)
			{
				ZONETOOL_WARNING("particle state flags 0x%llX have no SAT equivalent", remaining);
			}
			return result;
		}

		std::uint16_t convert_graph_input(const std::uint16_t input)
		{
			switch (input)
			{
			case 0: return 0;
			case 11: return 14;
			case 12: return 15;
			default:
				ZONETOOL_WARNING("particle graph input %u has no proven SAT equivalent", input);
				return input;
			}
		}

		std::uint16_t convert_module_type(const std::uint16_t type)
		{
			static constexpr std::pair<std::uint16_t, std::uint16_t> types[]
			{
				{0x0, 0x0}, {0x1, 0x1}, {0x2, 0x2}, {0x3, 0x3}, {0x5, 0x4}, {0x6, 0x5}, {0x7, 0x6}, {0x8, 0x7},
				{0x9, 0x8}, {0xA, 0xB}, {0xB, 0xC}, {0xC, 0xD}, {0xD, 0x10}, {0xE, 0x10}, {0xF, 0x11}, {0x10, 0x12},
				{0x11, 0x13}, {0x12, 0x14}, {0x14, 0x15}, {0x15, 0x16}, {0x16, 0x17}, {0x17, 0x18}, {0x18, 0x19}, {0x19, 0x1A},
				{0x1A, 0x1B}, {0x1B, 0x1C}, {0x1C, 0x1D}, {0x1D, 0x1E}, {0x1E, 0x1F}, {0x1F, 0x20}, {0x20, 0x21}, {0x21, 0x22},
				{0x22, 0x23}, {0x23, 0x24}, {0x24, 0x25}, {0x25, 0x26}, {0x26, 0x27}, {0x27, 0x28}, {0x28, 0x29}, {0x29, 0x2A},
				{0x2A, 0x2B}, {0x2B, 0x2D}, {0x2C, 0x2E}, {0x2D, 0x30}, {0x2E, 0x31}, {0x2F, 0x32}, {0x30, 0x33}, {0x32, 0x34},
				{0x33, 0x36}, {0x34, 0x35}, {0x35, 0x37}, {0x36, 0x38}, {0x37, 0x39}, {0x38, 0x3A}, {0x39, 0x3B}, {0x3A, 0x3C},
				{0x3B, 0x3D}, {0x3C, 0x3E}, {0x3D, 0x3F}, {0x3E, 0x40}, {0x3F, 0x41}, {0x40, 0x42}, {0x41, 0x43}, {0x42, 0x47},
				{0x43, 0x45}, {0x44, 0x46}, {0x45, 0x48}, {0x46, 0x49}, {0x47, 0x4A}, {0x48, 0x4B}, {0x49, 0x4C}, {0x4A, 0x4D},
				{0x4B, 0x4E}, {0x4C, 0x4F}, {0x4D, 0x50},
			};

			const auto entry = std::ranges::find(types, type, &std::pair<std::uint16_t, std::uint16_t>::first);
			if (entry == std::end(types))
			{
				ZONETOOL_FATAL("particle module type 0x%X has no SAT equivalent", type);
			}
			return entry->second;
		}

		void convert_curve(target::ParticleCurveDef& curve, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			curve.controlPoints = convert_shared<target::ParticleCurveControlPointDef>(curve.controlPoints, curve.numControlPoints, allocator, arrays,
				[](const auto& from, auto& to)
			{
				to = from;
			});
		}

		template <typename Curve>
		target::ParticleCurveDef* convert_curves(const Curve* curves, const std::size_t count, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			return convert_shared<target::ParticleCurveDef>(curves, count, allocator, arrays, [&](const auto& from, auto& to)
			{
				copy_field(to, from);
				convert_curve(to, allocator, arrays);
			});
		}

		target::ParticleLinkedAssetListDef convert_linked_assets(const ParticleLinkedAssetListDef& source, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			target::ParticleLinkedAssetListDef result{};
			result.numAssets = source.numAssets;
			result.assetList = convert_shared<target::ParticleLinkedAssetDef>(source.assetList, source.numAssets, allocator, arrays, [](const auto& from, auto& to)
			{
				copy_field(to.physicsFXData, from.physicsFXData);
			});
			return result;
		}

		template <typename T>
		T& get_module_field(std::uint8_t* data, const particle_module_field& field)
		{
			return *reinterpret_cast<T*>(data + field.offset);
		}

		void convert_module_field(std::uint8_t* data, const particle_module_field& field, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			switch (field.kind)
			{
			case linked_assets:
				get_module_field<target::ParticleLinkedAssetListDef>(data, field) =
					convert_linked_assets(get_module_field<ParticleLinkedAssetListDef>(data, field), allocator, arrays);
				break;
			case curve:
				convert_curve(get_module_field<target::ParticleCurveDef>(data, field), allocator, arrays);
				break;
			case curves:
			{
				auto& module_curves = get_module_field<target::ParticleCurveDef*>(data, field);
				module_curves = convert_curves(module_curves, field.count, allocator, arrays);
				break;
			}
			default:
				break;
			}
		}

		void convert_module(const ParticleModuleInitDecal& source, target::ParticleModuleInitDecal& result, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			result.flags = source.flags;
			copy_field(result.unknown4, source.unknown4);
			result.decalFlags = source.decalFlags | 8;
			copy_field(result.unknown20, source.unknown20);
			result.linkedAssets.numAssets = source.linkedAssets.numAssets;
			result.linkedAssets.assetList = convert_shared<target::ParticleLinkedAssetDef>(source.linkedAssets.assetList, source.linkedAssets.numAssets,
				allocator, arrays, [](const auto& from, auto& to)
			{
				const auto& materials = from.decal.materials;
				const auto is_first = [&](const Material* material)
				{
					return !material || !materials[0] || material->name.value == materials[0]->name.value;
				};
				if (!std::ranges::all_of(materials, is_first))
				{
					ZONETOOL_WARNING("a particle decal uses more than one material, SAT keeps the first");
				}
				to.material = reference<target::Material>(materials[0]);
			});
		}

		target::ParticleModuleCompute* convert_compute_module(const ParticleModuleCompute& source, const ParticleEmitterDef& emitter,
			const ParticleStateDef& state, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate<target::ParticleModuleCompute>();
			result->flags = source.flags;
			result->mode = source.mode | 4;
			result->unknown8 = source.unknownC;
			result->unknownC = source.unknown10;
			result->unknown10 = source.unknown8;
			copy_field(result->unknown14, source.unknown14);
			result->unknown5C = source.unknown30;
			if (source.data)
			{
				convert_simulation(emitter, state, source, *result, allocator);
			}
			return result;
		}

		void convert_module(const ParticleModuleUnknown9& source, target::ParticleModuleUnknown8& result, utils::memory::allocator&, converted_arrays&)
		{
			result.flags = source.flags;
			copy_field(result.unknown4, source.unknown8);
			copy_field(result.unknown10, source.unknown18);
			result.unknown28 = static_cast<unsigned short>(source.unknown4);
			for (auto i = 0; i < 6; i++)
			{
				result.options |= static_cast<unsigned short>(source.options[i] << i);
			}
			result.unknown2D = source.unknown14 != 0;
		}

		template <typename Source>
		void convert_light(const Source& source, target::ParticleModuleInitLight& result)
		{
			result.flags = source.flags & ~0x800;
			result.unknown4 = 1;
			result.light.gobo = reference<target::Gobo>(source.gobo);
			result.light.goboData = source.goboData;
			if (source.linkedAssets.assetList && source.linkedAssets.numAssets)
			{
				result.light.lightDef = reference<target::GfxLightDef>(source.linkedAssets.assetList->lightDef);
			}
			result.bulbRadius = 0.5f / 255.0f;
			result.cosHalfFovOuter = std::cos(source.fovOuter);
			result.lightFlags = 0x800;
			result.unknown74 = -1;
			result.unknown94[0] = 1.0f;
			result.unknown94[1] = 1.0f;
			result.unknownA8 = !source.unknown4;
			result.unknownAD = true;
			if (!source.unknown6)
			{
				result.lightFlags |= 0x200;
				result.unknownA6 = true;
				result.unknownA7 = true;
			}
		}

		void convert_module(const ParticleModuleInitLightOmni& source, target::ParticleModuleInitLight& result, utils::memory::allocator&, converted_arrays&)
		{
			convert_light(source, result);
			result.unknown30[0] = source.unknown30[1];
			result.unknown30[1] = source.unknown30[2];
			result.unknown30[2] = source.unknown30[3];
			result.unknown30[3] = source.unknown30[0];
			result.radius = std::max(source.radius, 1.0f);
			result.cosHalfFovInner = std::cos(source.fovOuter * 0.7f);
			result.unknown58 = -1.0f;
			result.unknown60 = source.unknown4C;
			result.unknown64 = 8.0f;
			copy_field(result.unknown68, source.unknown40);
			result.intensity = source.intensity == 0.5f ? 0.2f : source.intensity;
			copy_field(result.unknown80, source.unknown50);
			result.lightType = target::GFX_LIGHT_TYPE_OMNI;
		}

		void convert_module(const ParticleModuleInitLightSpot& source, target::ParticleModuleInitLight& result, utils::memory::allocator&, converted_arrays&)
		{
			convert_light(source, result);
			result.unknown30[0] = source.unknown2C[0];
			result.unknown30[1] = source.unknown2C[1];
			result.unknown30[2] = source.unknown38[1];
			result.unknown30[3] = source.unknown38[0];
			result.radius = std::max(source.radius, 1.0f);
			result.cosHalfFovInner = std::cos(source.fovInner);
			result.unknown60 = source.unknown58;
			result.unknown64 = source.unknown54;
			copy_field(result.unknown68, source.unknown48);
			result.intensity = source.intensity;
			result.unknown7C = std::cos(source.unknown34);
			copy_field(result.unknown80, source.unknown60);
			result.lightType = target::GFX_LIGHT_TYPE_SPOT;
		}

		template <typename T>
		const T* find_loaded_asset(const XAssetType type, const T* asset)
		{
			const auto* loaded = asset ? static_cast<const T*>(db_find_asset(type, xhash_name(asset->name))) : nullptr;
			return loaded ? loaded : asset;
		}

		const GfxImage* get_color_map(const Material& material)
		{
			for (const auto slot : {0x52, 0x19})
			{
				for (auto i = 0u; material.textureTable && i < material.unknown30Count; i++)
				{
					if ((material.unknown30[i] & 0xFF) == slot)
					{
						return find_loaded_asset(ASSET_TYPE_IMAGE, material.textureTable[material.unknown30[i] >> 8]);
					}
				}
			}
			return nullptr;
		}

		void convert_module(const ParticleModuleInitMaterial& source, target::ParticleModuleInitMaterial& result, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			copy_field(result.unknown0, source.unknown0);
			result.linkedAssets = convert_linked_assets(source.linkedAssets, allocator, arrays);
			copy_field(result.unknown20, source.unknown20);
			result.unknown7C = source.unknown7C;
			copy_field(result.unknown80, source.unknown80);
			result.unknownDC = source.unknownDC & ~4;
			std::copy_n(source.unknownE0, std::size(result.unknownE0), result.unknownE0);
			if (!source.linkedAssets.numAssets)
			{
				return;
			}

			result.unknownF0 = 1.0f;
			result.unknownF4 = source.unknown7C == 0.025f ? 0.0f : 36.0f;

			const auto* material = find_loaded_asset(ASSET_TYPE_MATERIAL, source.linkedAssets.assetList->material);
			const auto* color_map = material ? get_color_map(*material) : nullptr;
			const auto has_size = color_map && color_map->width && color_map->height;
			result.textureWidth = has_size ? color_map->width : 256;
			result.textureHeight = has_size ? color_map->height : 256;
		}

		void convert_module(const ParticleModuleUnknown19& source, target::ParticleModuleUnknown1A& result, utils::memory::allocator&, converted_arrays&)
		{
			result.flags = source.flags;
			result.unknown4 = static_cast<std::uint8_t>(source.unknown4 > 3 ? source.unknown4 + 1 : source.unknown4);
			std::copy_n(source.options, std::size(result.options), result.options);
			result.unknownC = source.unknownC;
		}

		void convert_module(const ParticleModuleUnknown43& source, target::ParticleModuleUnknown45& result, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			copy_field(result.unknown0, source.unknown0);
			result.unknown11 = source.unknown10;
			std::ranges::copy(source.unknown20, result.unknown20);
			std::fill_n(result.unknown20 + 3, 4, 1.0f);

			if (!source.curves)
			{
				return;
			}

			result.curves = allocator.allocate_array<target::ParticleCurveDef>(7);
			for (auto i = 0; i < 3; i++)
			{
				copy_field(result.curves[i], source.curves[i]);
				convert_curve(result.curves[i], allocator, arrays);
			}

			auto& last_curve = result.curves[2];
			if (!last_curve.numControlPoints)
			{
				last_curve.numControlPoints = 2;
				last_curve.controlPoints = allocator.allocate_array<target::ParticleCurveControlPointDef>(2);
				last_curve.controlPoints[0] = {.time = 0.0f, .value = 1.0f};
				last_curve.controlPoints[1] = {.time = 1.0f, .value = 1.0f, .invTimeDelta = 1.0f};
			}
		}

		void clear_minimum_angles(target::ParticleModuleAngleGraph& module)
		{
			for (auto& angle : module.scales)
			{
				if (angle == 0.017453292f)
				{
					angle = 0.0f;
				}
			}
		}

		template <typename Source, typename Target>
		void convert_shared_module(const Source* source, Target*& result, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			result = convert_shared<Target>(source, 1, allocator, arrays, [&](const Source& from, Target& to)
			{
				convert_module(from, to, allocator, arrays);
			});
		}

		std::uint8_t* copy_module_data(const ParticleModuleDef& module, const std::uint16_t target_type, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			const auto layout = get_module_layout(module.moduleType);
			const auto size = target::get_module_layout(target_type).size;
			const auto key = std::make_tuple(static_cast<const void*>(module.moduleData), std::size_t{1}, std::size_t{size});
			if (const auto entry = arrays.find(key); entry != arrays.end())
			{
				return static_cast<std::uint8_t*>(entry->second);
			}

			auto* result = allocator.allocate_array<std::uint8_t>(size);
			std::copy_n(module.moduleData, layout.size, result);
			for (const auto& field : layout.fields)
			{
				convert_module_field(result, field, allocator, arrays);
			}

			arrays.emplace(key, result);
			return result;
		}

		void convert_module_data(const ParticleModuleDef& source, target::ParticleModuleDef& result, const ParticleEmitterDef& emitter,
			const ParticleStateDef& state, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			switch (source.moduleType)
			{
			case PARTICLE_MODULE_INIT_DECAL:
				convert_shared_module(source.decal, result.decal, allocator, arrays);
				break;
			case PARTICLE_MODULE_COMPUTE:
				result.compute = convert_compute_module(*source.compute, emitter, state, allocator);
				break;
			case 0x9:
				convert_shared_module(source.module9, result.module8, allocator, arrays);
				break;
			case PARTICLE_MODULE_INIT_LIGHT_OMNI:
				convert_shared_module(source.lightOmni, result.light, allocator, arrays);
				break;
			case PARTICLE_MODULE_INIT_LIGHT_SPOT:
				convert_shared_module(source.lightSpot, result.light, allocator, arrays);
				break;
			case PARTICLE_MODULE_INIT_MATERIAL:
				convert_shared_module(source.material, result.material, allocator, arrays);
				break;
			case 0x19:
				convert_shared_module(source.module19, result.module1A, allocator, arrays);
				break;
			case 0x3C:
				result.moduleData = copy_module_data(source, result.moduleType, allocator, arrays);
				clear_minimum_angles(*result.angleGraph);
				break;
			case 0x43:
				convert_shared_module(source.module43, result.module45, allocator, arrays);
				break;
			default:
				result.moduleData = copy_module_data(source, result.moduleType, allocator, arrays);
				break;
			}
		}

		using target_binding = unsigned short[5];

		target_binding* convert_bindings(const unsigned int* bindings, const std::size_t count, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			return convert_shared<target_binding>(bindings, count, allocator, arrays, [](const unsigned int from, target_binding& to)
			{
				to[0] = static_cast<unsigned short>(from);
				to[1] = static_cast<unsigned short>(from >> 16);
				to[3] = 0xFFFF;
			});
		}

		std::ptrdiff_t get_module_order(const unsigned int type)
		{
			static constexpr unsigned int order[]
			{
				0x20, 0x1, 0x4, 0x6, 0x7, 0x8, 0x10, 0x14, 0x16, 0x1D, 0x28, 0x29, 0x11, 0x0, 0x13,
				0x2A, 0x1A, 0x18, 0x1B, 0x3, 0x19, 0x1C, 0x15, 0x21, 0xD, 0x1E, 0x22, 0x23, 0x25, 0x26,
				0x1F, 0x47, 0x2E, 0x39, 0x34, 0x36, 0x35, 0x37, 0x30, 0x31, 0x33, 0x38, 0x43, 0x45, 0x3D,
				0x3E, 0x3F, 0x46, 0x48, 0x41, 0x32, 0x3A, 0x3B, 0x42, 0x49, 0x4B, 0x4D, 0x4F,
			};
			const auto position = std::ranges::find(order, type);
			return position == std::end(order) ? -1 : position - order;
		}

		void sort_modules(const std::span<target::ParticleModuleDef> modules)
		{
			std::vector<std::pair<std::ptrdiff_t, target::ParticleModuleDef>> ordered;
			for (const auto& module : modules)
			{
				const auto order = get_module_order(module.moduleType);
				ordered.emplace_back(order < 0 && !ordered.empty() ? ordered.back().first : order, module);
			}

			std::ranges::stable_sort(ordered, {}, [](const auto& entry) { return entry.first; });
			std::ranges::copy(ordered | std::views::values, modules.begin());
		}

		void convert_module_group(const ParticleModuleGroupDef& source, target::ParticleModuleGroupDef& result, const ParticleEmitterDef& emitter,
			const ParticleStateDef& state, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			result.disabled = source.disabled;
			result.numModules = source.numModules;
			result.moduleDefs = convert_array<target::ParticleModuleDef>(source.moduleDefs, source.numModules, allocator, [&](const auto& from, auto& to)
			{
				to.moduleType = convert_module_type(from.moduleType);
				to.numUnknown8 = from.numUnknown8;
				to.unknown11 = from.unknown11;
				copy_field(to.unknown14, from.unknown14);
				to.unknown8 = convert_bindings(from.unknown8, from.numUnknown8, allocator, arrays);
				if (from.moduleData)
				{
					convert_module_data(from, to, emitter, state, allocator, arrays);
				}
			});
			if (result.moduleDefs)
			{
				sort_modules({result.moduleDefs, static_cast<std::size_t>(result.numModules)});
			}
		}

		void convert_state(const ParticleStateDef& source, target::ParticleStateDef& result, const ParticleEmitterDef& emitter,
			utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			const auto is_omni_light = source.elementType == PARTICLE_ELEMENT_TYPE_LIGHT_OMNI;
			result.elementType = is_omni_light ? target::PARTICLE_ELEMENT_TYPE_LIGHT_SPOT : source.elementType; // one light type
			result.flags = convert_state_flags(source.flags);
			copy_field(result.pad, source.pad);
			result.moduleGroupDefs = convert_array<target::ParticleModuleGroupDef>(source.moduleGroupDefs, 3, allocator, [&](const auto& from, auto& to)
			{
				convert_module_group(from, to, emitter, source, allocator, arrays);
			});
		}

		void convert_properties(const ParticleEmitterProperties& source, target::ParticleEmitterProperties& result, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			copy_field(result, source);
			convert_curve(result.fadeCurveDef, allocator, arrays);

			const auto kept_flags = source.flags & 0xFFFFFFF;
			result.flags = kept_flags | (source.flags & ~kept_flags) << 1;
			result.unknown60 = source.unknown5C;
			result.unknown68 = source.unknown60;
		}

		void convert_emitter(const ParticleEmitterDef& source, target::ParticleEmitterDef& result, utils::memory::allocator& allocator, converted_arrays& arrays)
		{
			copy_field(result, source);
			result.properties = convert_shared<target::ParticleEmitterProperties>(source.properties, 1, allocator, arrays, [&](const auto& from, auto& to)
			{
				convert_properties(from, to, allocator, arrays);
			});
			result.stateDefs = convert_shared<target::ParticleStateDef>(source.stateDefs, source.numStates, allocator, arrays, [&](const auto& from, auto& to)
			{
				convert_state(from, to, source, allocator, arrays);
			});
			result.unknown50 = convert_bindings(source.unknown50, source.numUnknown50, allocator, arrays);
		}

		void convert_graph(const ParticleSystemGraph& source, target::ParticleSystemGraph& result, utils::memory::allocator& allocator)
		{
			copy_field(result, source);
			result.unknown0 = convert_array<unsigned short>(source.unknown0, source.numUnknown0, allocator, [](const auto from, auto& to)
			{
				to = convert_graph_input(from);
			});
			result.nodes = convert_array<target::ParticleGraphNode>(source.nodes, source.numNodes, allocator, [&](const auto& from, auto& to)
			{
				copy_field(to, from);
				to.data.unknown20 = convert_array<unsigned int>(from.data.unknown20, from.data.numUnknown20, allocator, [](const auto instruction, auto& target_instruction)
				{
					const auto is_input = (instruction & 7) == 2;
					const auto input = static_cast<std::uint16_t>((instruction & 0xFFFF) >> 3);
					target_instruction = is_input ? (instruction & 0xFFFF0007) | convert_graph_input(input) << 3 : instruction;
				});
			});
		}
	}

	void dump(ParticleSystemDef* asset)
	{
		utils::memory::allocator allocator;
		converted_arrays arrays;
		target::ParticleSystemDef result{};
		copy_field(result, *asset);
		result.version = 0;
		result.unknown18[4] = 0x2C; // sat version
		result.unknown48[0] &= ~1;
		result.emitterDefs = convert_shared<target::ParticleEmitterDef>(asset->emitterDefs, asset->numEmitters, allocator, arrays, [&](const auto& from, auto& to)
		{
			convert_emitter(from, to, allocator, arrays);
		});
		convert_graph(asset->graph, result.graph, allocator);

		dump_target<target::vfx>(target::ASSET_TYPE_VFX, &result);
	}
}
