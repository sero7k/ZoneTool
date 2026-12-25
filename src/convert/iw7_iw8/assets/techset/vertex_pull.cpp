#include <std_include.hpp>

#include "../../include.hpp"
#include "vertex_pull.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	namespace
	{

		bool is_model(const geometry type)
		{
			return type == geometry::static_model || type == geometry::dynamic_model || type == geometry::glass_piece;
		}

		pull_temps allocate_temps(shader_stage& stage)
		{
			const auto first = add_temps(stage.instructions(), 30);
			return
			{
				.position = first,
				.coords = first + 1,
				.color = first + 2,
				.normal = first + 3,
				.tangent = first + 4,
				.world = first + 5,
				.relative = first + 8,
				.surface = first + 9,
				.frame = first + 10,
				.rotation = first + 11,
				.scratch = first + 12,
				.products = first + 13,
				.tables = first + 16,
				.probe_params = first + 17,
				.vertex = first + 18,
				.visibility = first + 19,
				.probe_indices = first + 20,
				.probe_weights = first + 21,
				.layer_coords = first + 22,
				.layer_transforms = first + 24,
				.second_color = first + 28,
				.lightmap_coords = first + 29,
			};
		}

		operand_t to_literal(const float value)
		{
			return asm_::l(value, value, value, value);
		}

		operand_t to_literal(const std::uint32_t value)
		{
			return dxbc::uint_literals(value, value, value, value);
		}

		void emit_rotation_rows(alys::shader::assembler& a, const pull_temps& temps) // world rows from the rotation quaternion
		{
			const auto q = asm_::r(temps.rotation);
			const auto squares = asm_::r(temps.products);
			const auto sides = asm_::r(temps.products + 1); // xy, xz, yz
			const auto turns = asm_::r(temps.products + 2); // zw, yw, xw
			const auto rows = std::to_array({asm_::r(temps.world), asm_::r(temps.world + 1), asm_::r(temps.world + 2)});

			a.mul(squares.select("xyz"), q.select("xyzx"), q.select("xyzx"));
			a.mul(sides.select("xyz"), q.select("xxyx"), q.select("yzzy"));
			a.mul(turns.select("xyz"), q.select("zyxz"), q.select("wwww"));
			for (const auto& value : {squares, sides, turns})
			{
				a.add(value.select("xyz"), value.select("xyzx"), value.select("xyzx"));
			}

			a.mov(rows[0].select("xyz"), squares.select("zzyz"));
			a.add(squares.select("xyz"), squares.select("yxxy").neg(), to_literal(1.0f));
			a.add(squares.select("xyz"), rows[0].select("xyzx").neg(), squares.select("xyzx"));

			a.mov(rows[0].select("x"), squares.select("x"));
			a.add(rows[0].select("y"), sides.select("x"), turns.select("x").neg());
			a.add(rows[0].select("z"), sides.select("y"), turns.select("y"));
			a.add(rows[1].select("x"), sides.select("x"), turns.select("x"));
			a.mov(rows[1].select("y"), squares.select("y"));
			a.add(rows[1].select("z"), sides.select("z"), turns.select("z").neg());
			a.add(rows[2].select("x"), sides.select("y"), turns.select("y").neg());
			a.add(rows[2].select("y"), sides.select("z"), turns.select("z"));
			a.mov(rows[2].select("z"), squares.select("z"));
		}

		void emit_tangent_frame(alys::shader::assembler& a, const pull_temps& temps) // frame.x: packed quaternion
		{
			const auto frame = asm_::r(temps.frame);
			const auto rotation = asm_::r(temps.rotation);
			const auto scratch = asm_::r(temps.scratch);
			const auto normal = asm_::r(temps.normal);
			const auto tangent = asm_::r(temps.tangent);

			a.ubfe(scratch.select("xyz"), dxbc::uint_literals(10, 10, 9, 0), dxbc::uint_literals(0, 10, 20, 0), frame.select("xxxx"));
			a.utof(scratch.select("xyz"), scratch.select("xyzx"));
			a.mad(scratch.select("xyz"), scratch.select("xyzx"), asm_::l(2.0f / 1023.0f, 2.0f / 1023.0f, 2.0f / 511.0f, 0.0f), to_literal(-1.0f));
			a.mul(scratch.select("xyz"), scratch.select("xyzx"), to_literal(0.707107f));
			a.dp3(scratch.select("w"), scratch.select("xyzx"), scratch.select("xyzx"));
			a.min(scratch.select("w"), scratch.select("w"), asm_::l(1.0f));
			a.add(scratch.select("w"), scratch.select("w").neg(), asm_::l(1.0f));
			a.sqrt(scratch.select("w"), scratch.select("w"));

			a.ushr(frame.select("w"), frame.select("x"), dxbc::uint_literal(30)); // index of the largest component
			a.ieq(frame.select("yzw"), frame.select("wwww"), dxbc::uint_literals(0, 0, 1, 2));
			a.movc(rotation.select("xyzw"), frame.select("wwww"), scratch.select("xywz"), scratch.select("xyzw"));
			a.movc(rotation.select("xyzw"), frame.select("zzzz"), scratch.select("xwyz"), rotation.select("xyzw"));
			a.movc(rotation.select("xyzw"), frame.select("yyyy"), scratch.select("wxyz"), rotation.select("xyzw"));
			emit_rotation_rows(a, temps);

			for (auto i = 0u; i < 3; i++)
			{
				const auto component = alys::shader::component_x + i;
				const auto row = asm_::r(temps.world + i);
				a.mad(normal.select(component), row.select("z"), asm_::l(0.5f), asm_::l(0.5f)); // the IW7 streams are unorm
				a.mad(tangent.select(component), row.select("x"), asm_::l(0.5f), asm_::l(0.5f));
			}

			a.and_(tangent.select("w"), frame.select("x"), dxbc::uint_literal(1u << 29));
			a.movc(tangent.select("w"), tangent.select("w"), asm_::l(1.0f), asm_::l(0.0f));
			a.mov(normal.select("w"), asm_::l(0.0f));
		}

		void emit_world_origin(alys::shader::assembler& a, const pull_temps& temps) // scratch.xyz: fixed point origin
		{
			const auto scratch = asm_::r(temps.scratch);
			const auto relative = asm_::r(temps.relative);
			const auto offset = constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_CAMERA_OFFSET});

			a.iadd(relative.select("xyz"), scratch.select("xyzx"), offset.select("xyzx").neg());
			a.itof(relative.select("xyz"), relative.select("xyzx"));
			a.mul(relative.select("xyz"), relative.select("xyzx"), to_literal(1.0f / 4096.0f));
			a.itof(scratch.select("xyz"), scratch.select("xyzx"));
			for (auto i = 0u; i < 3; i++)
			{
				a.mul(asm_::r(temps.world + i).select("w"), scratch.select(alys::shader::component_x + i), asm_::l(1.0f / 4096.0f));
			}
		}

		void emit_unorm_bytes(alys::shader::assembler& a, const std::uint32_t temp) // from x
		{
			const auto value = asm_::r(temp);
			a.ubfe(value.select("xyzw"), to_literal(8u), dxbc::uint_literals(0, 8, 16, 24), value.select("xxxx"));
			a.utof(value.select("xyzw"), value.select("xyzw"));
			a.mul(value.select("xyzw"), value.select("xyzw"), to_literal(1.0f / 255.0f));
		}

		void emit_world_layers(alys::shader::assembler& a, const pull_temps& temps, const std::uint32_t vertex_id) // surface.z: address of the coordinates
		{
			const auto surface = asm_::r(temps.surface);
			const auto id = asm_::v(vertex_id).select("x");
			const auto draw = constant_operand({IW8_BUFFER_WORLD_DRAW, 0}).select("x");
			const auto vertex_data = asm_::t(IW8_TEXTURE_WORLD_VERTEX_DATA);
			for (auto i = 0u; i < 2; i++)
			{
				a.iadd(surface.select("w"), surface.select("z"), dxbc::uint_literal(8 + i * 16));
				a.ld_raw(asm_::r(temps.layer_coords + i).select("xyzw"), surface.select("w"), vertex_data.select("xyzw"));
			}

			const auto load_word = [&](const std::uint32_t temp, const std::uint32_t index)
			{
				a.ld_structured(surface.select("w"), draw, dxbc::uint_literal(SURFACE_NORMAL_TRANSFORMS + index * 4), asm_::t(IW8_TEXTURE_WORLD_SURFACES).select("xxxx"));
				a.imad(surface.select("w"), id, dxbc::uint_literal(4), surface.select("w"));
				a.ld_raw(asm_::r(temp).select("x"), surface.select("w"), vertex_data.select("x"));
				emit_unorm_bytes(a, temp);
			};

			for (auto i = 0u; i < 4; i++)
			{
				load_word(temps.layer_transforms + i, i);
			}

			load_word(temps.second_color, WORLD_SECOND_COLOR_INDEX);
			a.mov(asm_::r(temps.second_color).select("xyzw"), asm_::r(temps.second_color).select("zyxw"));
		}

		void emit_world_vertex(alys::shader::assembler& a, const pull_temps& temps, const std::uint32_t vertex_id)
		{
			const auto surface = asm_::r(temps.surface);
			const auto scratch = asm_::r(temps.scratch);
			const auto coords = asm_::r(temps.coords);
			const auto color = asm_::r(temps.color);
			const auto id = asm_::v(vertex_id).select("x");
			const auto draw = constant_operand({IW8_BUFFER_WORLD_DRAW, 0}).select("x");
			const auto vertex_data = asm_::t(IW8_TEXTURE_WORLD_VERTEX_DATA);

			a.ld_structured(surface.select("xyzw"), draw, dxbc::uint_literal(SURFACE_POSITIONS), asm_::t(IW8_TEXTURE_WORLD_SURFACES).select("xyzw"));
			a.imad(scratch.select("x"), id, dxbc::uint_literal(12), surface.select("x"));
			a.ld_raw(asm_::r(temps.position).select("xyz"), scratch.select("x"), asm_::t(IW8_TEXTURE_WORLD_POSITIONS).select("xyzx"));
			a.mov(asm_::r(temps.position).select("w"), asm_::l(1.0f));

			a.imad(scratch.select("x"), id, dxbc::uint_literal(8), surface.select("z"));
			a.ld_raw(coords.select("zw"), scratch.select("x"), vertex_data.select("xxxy"));
			a.imad(scratch.select("x"), id, dxbc::uint_literal(4), surface.select("w"));
			a.ld_raw(color.select("x"), scratch.select("x"), vertex_data.select("x"));
			emit_unorm_bytes(a, temps.color);
			a.mov(asm_::r(temps.lightmap_coords).select("xyzw"), coords.select("zwzw"));

			a.imad(scratch.select("x"), id, dxbc::uint_literal(4), surface.select("y"));
			a.ld_raw(asm_::r(temps.frame).select("x"), scratch.select("x"), vertex_data.select("x"));

			a.ld_structured(surface.select("x"), draw, dxbc::uint_literal(SURFACE_LAYER_COUNT), asm_::t(IW8_TEXTURE_WORLD_SURFACES).select("x"));
			a.ld_structured(surface.select("y"), draw, dxbc::uint_literal(SURFACE_COORDS), asm_::t(IW8_TEXTURE_WORLD_SURFACES).select("x"));
			a.ishl(surface.select("x"), surface.select("x"), dxbc::uint_literal(3));
			a.imad(surface.select("z"), id, surface.select("x"), surface.select("y"));
			a.ld_raw(coords.select("xy"), surface.select("z"), vertex_data.select("xyxx"));
			emit_world_layers(a, temps, vertex_id);
			emit_tangent_frame(a, temps);
		}

		void emit_world_matrix(alys::shader::assembler& a, const pull_temps& temps, const bool brush)
		{
			const auto scratch = asm_::r(temps.scratch);
			for (auto i = 0u; i < 3; i++)
			{
				const auto row = asm_::r(temps.world + i);
				if (brush)
				{
					const auto source = constant_operand({IW8_BUFFER_PER_PRIM, i});
					a.mov(row.select("xyz"), source.select("xyzx"));
					a.mov(scratch.select(alys::shader::component_x + i), source.select("w"));
				}
				else
				{
					a.mov(row.select("xyz"), asm_::l(i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f, 0.0f));
				}
			}

			if (!brush)
			{
				a.mov(scratch.select("xyz"), to_literal(0u));
			}

			emit_world_origin(a, temps);
		}

		void emit_packed_position(alys::shader::assembler& a, const alys::shader::operand_proxy& position, const alys::shader::operand_proxy& packed)
		{
			a.and_(position.select("x"), packed.select("x"), dxbc::uint_literal(0x1FFFFF));
			a.ushr(position.select("y"), packed.select("x"), dxbc::uint_literal(21));
			a.bfi(position.select("y"), dxbc::uint_literal(10), dxbc::uint_literal(11), packed.select("y"), position.select("y"));
			a.ubfe(position.select("z"), dxbc::uint_literal(21), dxbc::uint_literal(10), packed.select("y"));
			a.utof(position.select("xyz"), position.select("xyzx"));
			a.div(position.select("xyz"), position.select("xyzx"), to_literal(2097151.0f));
			a.mul(position.select("xyz"), position.select("xyzx"), to_literal(2.0f)); // no mad, the depth prepass is bit exact
			a.add(position.select("xyz"), position.select("xyzx"), to_literal(-1.0f));
		}

		void emit_model_vertex(alys::shader::assembler& a, const pull_temps& temps, const std::uint32_t vertex_id, const model_draws draws)
		{
			const auto surface = asm_::r(temps.surface); // x: instance, y: surface, z: vertex
			const auto scratch = asm_::r(temps.scratch);
			const auto position = asm_::r(temps.position);
			const auto frame = asm_::r(temps.frame);
			const auto rotation = asm_::r(temps.rotation);
			const auto id = asm_::v(vertex_id).select("x");
			const auto vertices = asm_::t(IW8_TEXTURE_SMODEL_VERTICES);
			const auto surfaces = asm_::t(IW8_TEXTURE_SMODEL_SURFACES);
			const auto instances = asm_::t(IW8_TEXTURE_SMODEL_INSTANCES);

			a.ushr(scratch.select("x"), id, dxbc::uint_literal(16));
			a.imad(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(16), dxbc::uint_literal(draws));
			a.ld_raw(surface.select("xyz"), scratch.select("x"), asm_::t(IW8_TEXTURE_SMODEL_DRAWS).select("xyzx"));
			a.and_(surface.select("y"), surface.select("y"), dxbc::uint_literal(0xFFFF));
			a.ubfe(scratch.select("x"), dxbc::uint_literal(10), dxbc::uint_literal(6), id);
			a.iadd(scratch.select("x"), scratch.select("x"), surface.select("z"));
			a.ishl(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(2));
			a.ld_raw(scratch.select("x"), scratch.select("x"), asm_::t(IW8_TEXTURE_SMODEL_CLUSTERS).select("x"));
			a.ishl(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(6));
			a.and_(scratch.select("y"), id, dxbc::uint_literal(63));
			a.or_(surface.select("z"), scratch.select("x"), scratch.select("y"));

			a.ishl(scratch.select("x"), surface.select("z"), dxbc::uint_literal(3));
			a.ld_raw(frame.select("xy"), scratch.select("x"), vertices.select("xyxx"));
			emit_packed_position(a, position, frame);
			a.ld_structured(scratch.select("xyzw"), surface.select("y"), dxbc::uint_literal(0), surfaces.select("xyzw"));
			a.mul(position.select("xyz"), position.select("xyzx"), scratch.select("wwww"));
			a.add(position.select("xyz"), position.select("xyzx"), scratch.select("xyzx"));
			a.mov(position.select("w"), asm_::l(1.0f));

			a.imad(scratch.select("xy"), surface.select("zzzz"), to_literal(12u), dxbc::uint_literals(MODEL_POOL_TANGENT_FRAMES, MODEL_POOL_COORDS, 0, 0));
			a.ld_raw(asm_::r(temps.coords).select("x"), scratch.select("y"), vertices.select("x"));
			a.ushr(asm_::r(temps.coords).select("y"), asm_::r(temps.coords).select("x"), dxbc::uint_literal(16));
			a.f16tof32(asm_::r(temps.coords).select("xy"), asm_::r(temps.coords).select("xyxx"));
			a.mov(asm_::r(temps.coords).select("zw"), to_literal(0.0f));
			a.ld_raw(frame.select("x"), scratch.select("x"), vertices.select("x"));
			emit_tangent_frame(a, temps);
		}

		void emit_model_matrix(alys::shader::assembler& a, const pull_temps& temps)
		{
			const auto surface = asm_::r(temps.surface);
			const auto scratch = asm_::r(temps.scratch);
			const auto rotation = asm_::r(temps.rotation);
			const auto instances = asm_::t(IW8_TEXTURE_SMODEL_INSTANCES);

			a.ld_structured(rotation.select("xy"), surface.select("x"), dxbc::uint_literal(12), instances.select("xyxx"));
			a.ushr(rotation.select("zw"), rotation.select("xxxy"), to_literal(16u));
			a.and_(rotation.select("xy"), rotation.select("xyxx"), to_literal(0xFFFFu));
			a.utof(rotation.select("xyzw"), rotation.select("xzyw"));
			a.div(rotation.select("xyzw"), rotation.select("xyzw"), to_literal(65535.0f));
			a.mul(rotation.select("xyzw"), rotation.select("xyzw"), to_literal(2.0f));
			a.add(rotation.select("xyzw"), rotation.select("xyzw"), to_literal(-1.0f));
			emit_rotation_rows(a, temps);

			a.ld_structured(scratch.select("w"), surface.select("x"), dxbc::uint_literal(20), instances.select("xxxx"));
			for (auto i = 0u; i < 3; i++)
			{
				const auto row = asm_::r(temps.world + i);
				a.mul(row.select("xyz"), row.select("xyzx"), scratch.select("wwww"));
			}

			a.ld_structured(scratch.select("xyz"), surface.select("x"), dxbc::uint_literal(0), instances.select("xyzx"));
			emit_world_origin(a, temps);
		}

		void emit_data_load(alys::shader::assembler& a, const std::uint32_t value, const std::uint32_t texel,
			const alys::shader::operand_proxy::with_components& index)
		{
			a.ushr(asm_::r(texel).select("y"), index, dxbc::uint_literal(12));
			a.and_(asm_::r(texel).select("x"), index, dxbc::uint_literal(MODEL_DATA_WIDTH - 1));
			a.mov(asm_::r(texel).select("zw"), to_literal(0u));
			a.set_resource_dimension(asm_::texture2d);
			a.set_resource_return_type(asm_::t_uint, asm_::t_uint, asm_::t_uint, asm_::t_uint);
			a.ld_indexable(asm_::r(value).select("xyzw"), asm_::r(texel).select("xyzw"), asm_::t(LOCAL_SLOT_MODEL_DATA).select("xyzw"));
		}

		void emit_model_data(alys::shader::assembler& a, const pull_temps& temps, const std::uint32_t vertex_id)
		{
			const auto surface = asm_::r(temps.surface);
			const auto scratch = asm_::r(temps.scratch);
			const auto tables = asm_::r(temps.tables);
			const auto vertex = asm_::r(temps.vertex);
			const auto color = asm_::r(temps.color);
			const auto weights = asm_::r(temps.probe_weights);

			emit_data_load(a, temps.tables, temps.scratch, dxbc::uint_literal(0));
			a.iadd(scratch.select("w"), tables.select(std::string(1, "xyzw"[MODEL_DATA_INSTANCES])), surface.select("x"));
			emit_data_load(a, temps.probe_params, temps.scratch, scratch.select("w"));
			a.iadd(scratch.select("w"), tables.select(std::string(1, "xyzw"[MODEL_DATA_SURFACES])), surface.select("y"));
			emit_data_load(a, temps.vertex, temps.scratch, scratch.select("w"));
			a.and_(scratch.select("w"), asm_::v(vertex_id).select("x"), dxbc::uint_literal(0xFFFF));
			a.iadd(scratch.select("w"), scratch.select("w"), vertex.select("x"));
			emit_data_load(a, temps.vertex, temps.scratch, scratch.select("w"));

			a.mov(color.select("x"), vertex.select("x"));
			emit_unorm_bytes(a, temps.color);
			a.mov(asm_::r(temps.visibility).select("xyzw"), vertex.select("yyyy"));
			a.ubfe(asm_::r(temps.probe_indices).select("xyzw"), to_literal(8u), dxbc::uint_literals(0, 8, 16, 24), vertex.select("zzzz"));
			a.mov(weights.select("x"), vertex.select("w"));
			emit_unorm_bytes(a, temps.probe_weights);
		}

		void replace_model_probes(shader_stage& stage, const pull_temps& temps)
		{
			if (const auto params = find_code_constant(stage, CONST_SRC_CODE_SH_PROBE_PARAMS))
			{
				redirect_constant(stage.instructions(), *params, temps.probe_params);
			}

			const auto work = add_temps(stage.instructions(), 2);
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D11_SB_OPCODE_LD_RAW || !reads_resource(instruction, IW7_SLOT_MODEL_PROBES))
				{
					return false;
				}

				a.ushr(asm_::r(work).select("w"), instruction.operands[1], dxbc::uint_literal(4));
				a.iadd(asm_::r(work).select("w"), asm_::r(work).select("w"), asm_::r(temps.tables).select(std::string(1, "xyzw"[MODEL_DATA_PROBES])));
				emit_data_load(a, work + 1, work, asm_::r(work).select("w"));
				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], work + 1));
				return true;
			});
		}

		void emit_dynamic_vertex(alys::shader::assembler& a, const pull_temps& temps, const std::uint32_t vertex_id, const model_draws draws)
		{
			const auto surface = asm_::r(temps.surface); // x: bone, y: flags, z: cluster, w: skinned vertex
			const auto scratch = asm_::r(temps.scratch);
			const auto position = asm_::r(temps.position);
			const auto frame = asm_::r(temps.frame);
			const auto coords = asm_::r(temps.coords);
			const auto visibility = asm_::r(temps.visibility);
			const auto id = asm_::v(vertex_id).select("x");
			const auto vertices = asm_::t(IW8_TEXTURE_SMODEL_VERTICES);
			const auto skinned = asm_::t(IW8_TEXTURE_SKINNED_VERTICES);
			const auto bounds = asm_::cb(IW8_BUFFER_PER_PRIM, 0);

			a.ushr(scratch.select("x"), id, dxbc::uint_literal(16));
			a.imad(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(16), dxbc::uint_literal(draws));
			a.ld_raw(surface.select("xyzw"), scratch.select("x"), asm_::t(IW8_TEXTURE_SMODEL_DRAWS).select("xyzw"));
			a.ubfe(scratch.select("x"), dxbc::uint_literal(10), dxbc::uint_literal(6), id);
			a.iadd(scratch.select("x"), scratch.select("x"), surface.select("z"));
			a.ishl(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(2));
			a.ld_raw(scratch.select("x"), scratch.select("x"), asm_::t(IW8_TEXTURE_SMODEL_CLUSTERS).select("x"));
			a.ishl(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(6));
			a.and_(scratch.select("y"), id, dxbc::uint_literal(63));
			a.or_(surface.select("z"), scratch.select("x"), scratch.select("y"));

			a.imad(scratch.select("x"), surface.select("z"), dxbc::uint_literal(12), dxbc::uint_literal(MODEL_POOL_VISIBILITY));
			a.ld_raw(scratch.select("xyz"), scratch.select("x"), vertices.select("xyzx"));
			a.ushr(coords.select("y"), scratch.select("z"), dxbc::uint_literal(16));
			a.mov(coords.select("x"), scratch.select("z"));
			a.f16tof32(coords.select("xy"), coords.select("xyxx"));
			a.mov(coords.select("zw"), to_literal(0.0f));
			a.mov(visibility.select("xyzw"), scratch.select("xxxx"));
			a.mov(frame.select("z"), scratch.select("y"));

			a.and_(scratch.select("w"), surface.select("y"), dxbc::uint_literal(MODEL_DRAW_SKINNED));
			a.if_nz(scratch.select("w"));
			a.and_(scratch.select("x"), id, dxbc::uint_literal(0xFFFF));
			a.iadd(scratch.select("x"), scratch.select("x"), surface.select("w"));
			a.ishl(scratch.select("xy"), scratch.select("xxxx"), dxbc::uint_literals(3, 2, 0, 0));
			a.ld_raw(frame.select("xy"), scratch.select("x"), skinned.select("xyxx"));
			a.iadd(scratch.select("xy"), scratch.select("yyyy"), dxbc::uint_literals(SKINNED_POOL_VISIBILITY, SKINNED_POOL_TANGENT_FRAMES, 0, 0));
			a.ld_raw(visibility.select("x"), scratch.select("x"), skinned.select("x"));
			a.mov(visibility.select("yzw"), visibility.select("xxxx"));
			a.ld_raw(frame.select("z"), scratch.select("y"), skinned.select("x"));
			a.else_();
			a.ishl(scratch.select("x"), surface.select("z"), dxbc::uint_literal(3));
			a.ld_raw(frame.select("xy"), scratch.select("x"), vertices.select("xyxx"));
			a.endif();

			emit_packed_position(a, position, frame);
			a.mul(position.select("xyz"), position.select("xyzx"), bounds.select("wwww"));
			a.add(position.select("xyz"), position.select("xyzx"), bounds.select("xyzx"));
			a.mov(position.select("w"), asm_::l(1.0f));
			a.mov(frame.select("x"), frame.select("z"));
			emit_tangent_frame(a, temps);
		}

		std::uint32_t get_first_matrix_row(const model_motion motion)
		{
			return motion == model_motion::skinned ? 3 : 2;
		}

		alys::shader::operand_proxy model_row(const std::uint32_t address, const std::uint32_t row)
		{
			const auto buffer = asm_::create_operand<D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER>(IW8_BUFFER_PER_PRIM);
			return buffer[asm_::r(address).select("x") + row];
		}

		void emit_dynamic_matrix(alys::shader::assembler& a, const pull_temps& temps, const model_motion motion)
		{
			const auto surface = asm_::r(temps.surface);
			const auto first = get_first_matrix_row(motion);
			a.ishl(surface.select("x"), surface.select("x"), dxbc::uint_literal(motion == model_motion::none ? 2 : 3));
			for (auto i = 0u; i < 3; i++)
			{
				const auto row = model_row(temps.surface, first + i);
				a.mov(asm_::r(temps.world + i).select("xyz"), row.select("xyzx"));
				a.mov(asm_::r(temps.scratch).select(alys::shader::component_x + i), row.select("w"));
			}

			emit_world_origin(a, temps);
		}

		void emit_dynamic_color(alys::shader::assembler& a, const pull_temps& temps, const std::uint32_t vertex_id, const model_draws draws)
		{
			const auto scratch = asm_::r(temps.scratch);
			const auto id = asm_::v(vertex_id).select("x");

			a.ushr(scratch.select("x"), id, dxbc::uint_literal(16));
			a.imad(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(4), dxbc::uint_literal(draws + MODEL_DRAWS_COLOR_PAGES));
			a.ld_raw(scratch.select("x"), scratch.select("x"), asm_::t(IW8_TEXTURE_SMODEL_DRAWS).select("x"));
			a.ubfe(scratch.select("y"), dxbc::uint_literal(8), dxbc::uint_literal(8), id);
			a.iadd(scratch.select("x"), scratch.select("x"), scratch.select("y"));
			a.ishl(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(2));
			a.ld_raw(scratch.select("x"), scratch.select("x"), asm_::t(IW8_TEXTURE_SMODEL_COLOR_OFFSETS).select("x"));
			a.ishl(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(10));
			a.and_(scratch.select("y"), id, dxbc::uint_literal(0xFF));
			a.ishl(scratch.select("y"), scratch.select("y"), dxbc::uint_literal(2));
			a.iadd(scratch.select("x"), scratch.select("x"), scratch.select("y"));
			a.ld_raw(asm_::r(temps.color).select("x"), scratch.select("x"), asm_::t(IW8_TEXTURE_SMODEL_COLORS).select("x"));
			emit_unorm_bytes(a, temps.color);
		}

		void emit_dynamic_data(alys::shader::assembler& a, const pull_temps& temps)
		{
			a.mov(asm_::r(temps.color).select("xyzw"), to_literal(1.0f));
			a.mov(asm_::r(temps.probe_indices).select("xyzw"), to_literal(0u));
			a.mov(asm_::r(temps.probe_weights).select("xyzw"), asm_::l(1.0f, 0.0f, 0.0f, 0.0f));
			a.mov(asm_::r(temps.probe_params).select("xyzw"), dxbc::uint_literals(0, 0, 4, std::bit_cast<std::uint32_t>(1.0f)));
		}

		void emit_volume_probe(alys::shader::assembler& a, const pull_temps& temps, const alys::shader::operand_proxy::with_components& grid,
			const std::uint32_t work, const std::uint32_t rows) // 13 temps, 4 rows
		{
			const auto point = asm_::r(work);
			const auto plane = asm_::r(work + 1);
			const auto color = asm_::r(work + 2);
			const auto value = asm_::r(work + 3);
			const auto coefficients = work + 4; // rgb each
			const auto planes = asm_::t(LOCAL_SLOT_LIGHT_GRID_PLANES);
			const auto transforms = asm_::t(LOCAL_SLOT_LIGHT_GRID_TRANSFORMS);
			const auto sampler = asm_::s(IW8_SAMPLER_BILINEAR_CLAMP);

			const auto sample = [&](const alys::shader::operand_proxy& dest, const alys::shader::operand_proxy& coords, const std::uint32_t slot)
			{
				a.set_resource_dimension(asm_::texture3d);
				a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
				a.sample_l_indexable(dest.select("xyzw"), coords.select("xyzx"), asm_::t(slot).select("xyzw"), sampler, asm_::l(0.0f));
			};

			for (auto i = 0u; i < 3; i++)
			{
				a.dp4(value.select(alys::shader::component_x + i), asm_::r(temps.position).select("xyzw"), asm_::r(temps.world + i).select("xyzw"));
			}

			a.mov(value.select("w"), asm_::l(1.0f));
			for (auto i = 0u; i < 3; i++)
			{
				a.ld_structured(plane.select("xyzw"), grid, dxbc::uint_literal(i * 16), planes.select("xyzw"));
				a.dp4_sat(point.select(alys::shader::component_x + i), plane.select("xyzw"), value.select("xyzw"));
			}

			a.ld_structured(plane.select("xyz"), grid, dxbc::uint_literal(0), transforms.select("xyzx"));
			a.ld_structured(value.select("xyz"), grid, dxbc::uint_literal(16), transforms.select("xyzx"));
			a.mad(point.select("xyz"), point.select("xyzx"), plane.select("xyzx"), value.select("xyzx"));

			sample(color, point, IW8_TEXTURE_LIGHT_GRID_COLOR);
			a.mov(asm_::r(coefficients).select("xyz"), color.select("xyzx"));
			for (auto tile = 0u; tile < 6; tile++)
			{
				a.mad(plane.select("xyz"), point.select("xyzx"), asm_::l(0.5f, 1.0f / 3.0f, 1.0f, 0.0f),
					asm_::l((tile % 2) * 0.5f, (tile / 2) / 3.0f, 0.0f, 0.0f));
				sample(value, plane, IW8_TEXTURE_LIGHT_GRID_SH);
				a.mad(value.select("xyzw"), value.select("xyzw"), to_literal(2.0f), to_literal(-1.0f));
				for (auto component = 0u; component < 4; component++)
				{
					const auto entry = tile * 4 + component;
					const auto channel = std::string(1, "xyz"[entry % 3]);
					const auto coefficient = light_grid_coefficient_order[entry / 3];
					const auto dest = asm_::r(coefficients + coefficient).select(channel);
					a.mul(dest, value.select(std::string(1, "xyzw"[component])), color.select(channel));
					a.mul(dest, asm_::r(coefficients + coefficient).select(channel), asm_::l(std::sqrt(coefficient < 4 ? 3.0f : 5.0f)));
				}
			}

			for (auto i = 0u; i < 16; i++)
			{
				const auto dest = asm_::r(rows + i / 4).select(std::string(1, "xyzw"[i % 4]));
				if (i > 13)
				{
					a.mov(dest, dxbc::uint_literal(0));
					continue;
				}

				const auto load = [&](const std::string& component, const std::uint32_t index)
				{
					if (index == 27) // sky visibility
					{
						a.mov(value.select(component), asm_::l(1.0f));
						return;
					}

					a.mov(value.select(component), asm_::r(coefficients + index % 9).select(std::string(1, "xyz"[index / 9])));
				};

				load("x", i * 2);
				load("y", i * 2 + 1);
				a.f32tof16(value.select("xy"), value.select("xyxx"));
				a.imad(dest, value.select("y"), dxbc::uint_literal(0x10000), value.select("x"));
			}
		}

		void replace_dynamic_probes(shader_stage& stage, const pull_temps& temps, const alys::shader::operand_proxy::with_components& grid) // the IW7 model probe comes from the light grid volume
		{
			if (const auto params = find_code_constant(stage, CONST_SRC_CODE_SH_PROBE_PARAMS))
			{
				redirect_constant(stage.instructions(), *params, temps.probe_params);
			}

			const auto rows = add_temps(stage.instructions(), 4);
			const auto work = add_temps(stage.instructions(), 13);
			stage.resources.emplace(LOCAL_SLOT_LIGHT_GRID_PLANES,
				resource_binding{zonetool::iw8::MTL_ARG_CODE_BUFFER, zonetool::iw8::BUFFER_SRC_CODE_LIGHT_GRID_VOLUME_PLANES});
			stage.resources.emplace(LOCAL_SLOT_LIGHT_GRID_TRANSFORMS,
				resource_binding{zonetool::iw8::MTL_ARG_CODE_BUFFER, zonetool::iw8::BUFFER_SRC_CODE_LIGHT_GRID_VOLUME_TRANSFORMS});
			stage.add_prologue([&](auto& a)
			{
				emit_volume_probe(a, temps, grid, work, rows);
			});

			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D11_SB_OPCODE_LD_RAW || !reads_resource(instruction, IW7_SLOT_MODEL_PROBES))
				{
					return false;
				}

				const auto row = asm_::r(work);
				const auto selected = asm_::r(work + 1);
				a.ubfe(row.select("w"), dxbc::uint_literal(2), dxbc::uint_literal(4), instruction.operands[1]);
				a.ieq(row.select("xyz"), row.select("wwww"), dxbc::uint_literals(1, 2, 3, 0));
				a.movc(selected.select("xyzw"), row.select("xxxx"), asm_::r(rows + 1).select("xyzw"), asm_::r(rows).select("xyzw"));
				a.movc(selected.select("xyzw"), row.select("yyyy"), asm_::r(rows + 2).select("xyzw"), selected.select("xyzw"));
				a.movc(selected.select("xyzw"), row.select("zzzz"), asm_::r(rows + 3).select("xyzw"), selected.select("xyzw"));
				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], work + 1));
				return true;
			});
		}

		void add_motion_outputs(shader_stage& stage, const std::uint32_t output, const pull_temps& temps, const model_motion motion)
		{
			const auto work = add_temps(stage.instructions(), 3);
			const auto position = asm_::r(work);
			const auto relative = asm_::r(work + 1);
			const auto address = asm_::r(work + 2);
			for (auto i = 0u; i < 2; i++)
			{
				stage.program.add_output("TEXCOORD", 14 + i, "xyzw", output + i, alys::shader::NONE, alys::shader::format_float, "");
				stage.declare([&](auto& a)
				{
					a.dcl_output(asm_::o(output + i).select("xyzw"));
				});
			}

			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_RET)
				{
					return false;
				}

				for (auto i = 0u; i < 3; i++)
				{
					a.dp3(relative.select(alys::shader::component_x + i), asm_::r(temps.position).select("xyzx"), asm_::r(temps.world + i).select("xyzx"));
				}

				a.add(relative.select("xyz"), relative.select("xyzx"), asm_::r(temps.relative).select("xyzx"));
				a.mov(relative.select("w"), asm_::l(1.0f));
				for (auto i = 0u; i < 4; i++)
				{
					a.dp4(asm_::o(output).select(alys::shader::component_x + i), relative.select("xyzw"),
						constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_VIEW_PROJECTION + i}).select("xyzw"));
				}

				a.mov(position.select("xyzw"), asm_::r(temps.position).select("xyzw"));
				if (motion == model_motion::skinned)
				{
					const auto bounds = asm_::cb(IW8_BUFFER_PER_PRIM, 0);
					a.ftou(address.select("x"), asm_::cb(IW8_BUFFER_PER_PRIM, 2).select("w"));
					a.and_(address.select("y"), asm_::v(0).select("x"), dxbc::uint_literal(0xFFFF));
					a.iadd(address.select("x"), address.select("x"), address.select("y"));
					a.ishl(address.select("x"), address.select("x"), dxbc::uint_literal(3));
					a.ld_raw(address.select("xy"), address.select("x"), asm_::t(IW8_TEXTURE_PREVIOUS_POSITIONS).select("xyxx"));
					emit_packed_position(a, position, address);
					a.mul(position.select("xyz"), position.select("xyzx"), bounds.select("wwww"));
					a.add(position.select("xyz"), position.select("xyzx"), bounds.select("xyzx"));
				}

				for (auto i = 0u; i < 3; i++)
				{
					const auto component = alys::shader::component_x + i;
					const auto row = model_row(temps.surface, get_first_matrix_row(motion) + 4 + i);
					a.iadd(address.select("x"), row.select("w"), constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_PREVIOUS_CAMERA_OFFSET}).select(component).neg());
					a.itof(address.select("x"), address.select("x"));
					a.dp3(relative.select(component), position.select("xyzx"), row.select("xyzx"));
					a.mad(relative.select(component), address.select("x"), asm_::l(1.0f / 4096.0f), relative.select(component));
				}

				for (auto i = 0u; i < 4; i++)
				{
					a.dp4(asm_::o(output + 1).select(alys::shader::component_x + i), relative.select("xyzw"),
						constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_PREVIOUS_VIEW_PROJECTION + i}).select("xyzw"));
				}

				a.ret();
				return true;
			});
		}

		bool has_stream(const MaterialVertexDeclaration* decl, const std::uint8_t source, const std::uint8_t dest)
		{
			return decl && std::ranges::any_of(std::span(decl->routing.data).first(decl->streamCount), [&](const MaterialStreamRouting& routing)
			{
				return routing.source == source && routing.dest == dest;
			});
		}

		std::uint32_t find_input_temp(const dxbc::signature_element& element, const geometry type, const MaterialVertexDeclaration* decl, const pull_temps& temps)
		{
			const auto name = std::format("{}{}", element.name, element.semantic_index);
			if (!is_model(type) && name == "TEXCOORD9")
			{
				return temps.layer_transforms + 2;
			}

			if (!is_model(type) && name == "TEXCOORD10")
			{
				return temps.layer_transforms + 3;
			}

			const std::map<std::string, std::uint32_t> inputs =
			{
				{"POSITION0", temps.position},
				{"SV_POSITION0", temps.position},
				{"COLOR0", temps.color},
				{"TEXCOORD0", temps.coords},
				{"NORMAL0", temps.normal},
				{"COLOR1", temps.second_color},
				{"TEXCOORD2", has_stream(decl, STREAM_SRC_LIGHTMAP_COORDS, STREAM_DST_TEXCOORD_2) ? temps.lightmap_coords : temps.tangent},
				{"TEXCOORD3", temps.layer_coords},
				{"TEXCOORD4", temps.layer_coords + 1},
				{"TEXCOORD5", temps.layer_transforms},
				{"TEXCOORD6", temps.layer_transforms + 1},
				{"TEXCOORD7", temps.visibility},
				{"TEXCOORD8", temps.probe_indices},
				{"TEXCOORD9", temps.probe_weights},
				{"TEXCOORD11", temps.scratch}, // displacement weights, flatten_displacement removes their use
				{"TEXCOORD13", temps.scratch},
			};

			if (name == "TEXCOORD1" && has_stream(decl, STREAM_SRC_TANGENT, STREAM_DST_TEXCOORD_1))
			{
				return temps.tangent;
			}

			const auto entry = inputs.find(name);
			if (entry == inputs.end())
			{
				throw std::runtime_error(utils::string::va("vertex input \"%s\" has no IW8 data", name.data()));
			}

			return entry->second;
		}

		void flatten_displacement(shader_stage& stage) // TODO: IW8 has no displacement for these surfaces
		{
			std::set<std::uint32_t> slots;
			for (const auto& [group, arg] : stage.source_args)
			{
				if (arg.type == MTL_ARG_MATERIAL_TEXTURE)
				{
					slots.emplace(arg.dest);
				}
			}

			if (slots.empty())
			{
				return;
			}

			std::set<std::uint32_t> hashes = {hash_name("displacement")};
			for (auto layer = 0u; layer < 4; layer++)
			{
				hashes.emplace(hash_name(std::format("displacement{}", layer).data()));
			}

			auto& instructions = stage.instructions();
			rewrite(instructions, [&](auto& a, const instruction_t& instruction)
			{
				if (std::ranges::none_of(slots, [&](const std::uint32_t slot) { return dxbc::is_sample(instruction, slot); }))
				{
					return false;
				}

				a.mov(instruction.operands[0], to_literal(0.0f));
				return true;
			});

			std::erase_if(stage.source_args, [&](const source_arg& source)
			{
				const auto& arg = source.arg;
				const auto displacement = arg.type == MTL_ARG_MATERIAL_CONST ? hashes.contains(arg.u.nameHash)
					: arg.type == MTL_ARG_CODE_CONST && (arg.u.codeConst.index == CONST_SRC_CODE_TESSELLATION_PARMS || arg.u.codeConst.index == CONST_SRC_CODE_TESSELLATION_PARMS2
						|| arg.u.codeConst.index == CONST_SRC_CODE_TRANSPOSE_PROJECTION_MATRIX || arg.u.codeConst.index == CONST_SRC_CODE_INVERSE_TRANSPOSE_WORLD_VIEW_MATRIX0);
				if (displacement)
				{
					const auto count = arg.type == MTL_ARG_MATERIAL_CONST ? 1u : arg.u.codeConst.rowCount;
					for (auto row = 0u; row < count; row++)
					{
						replace_constant(instructions, {source.group, arg.dest + row}, literal_row{});
					}
				}

				return displacement || arg.type == MTL_ARG_MATERIAL_TEXTURE || arg.type == MTL_ARG_MATERIAL_SAMPLER;
			});
		}

		bool is_row(const operand_t& operand, const constant_row& constant)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == constant.buffer
				&& operand.indices[1].value.uint32 == constant.row;
		}

		void replace_eye_relative_origin(shader_stage& stage, const constant_row& world, const pull_temps& temps)
		{
			const auto eye_offset = find_code_constant(stage, CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET);
			if (!eye_offset)
			{
				return;
			}

			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_ADD)
				{
					return false;
				}

				for (auto i = 0u; i < 3; i++)
				{
					const constant_row row{world.buffer, world.row + i};
					if ((is_row(instruction.operands[1], *eye_offset) && is_row(instruction.operands[2], row))
						|| (is_row(instruction.operands[2], *eye_offset) && is_row(instruction.operands[1], row)))
					{
						a.mov(instruction.operands[0], asm_::r(temps.relative).select(std::string(4, "xyz"[i])));
						return true;
					}
				}

				return false;
			});
		}

		void replace_world_matrix(shader_stage& stage, const pull_temps& temps)
		{
			const auto world = find_code_constant(stage, CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0);
			if (!world)
			{
				return;
			}

			replace_eye_relative_origin(stage, *world, temps);
			for (auto i = 0u; i < 3; i++)
			{
				redirect_constant(stage.instructions(), {world->buffer, world->row + i}, temps.world + i);
			}

			replace_constant(stage.instructions(), {world->buffer, world->row + 3}, float_row(0.0f, 0.0f, 0.0f, 1.0f));
			std::erase_if(stage.source_args, [](const source_arg& source)
			{
				return source.arg.type == MTL_ARG_CODE_CONST && source.arg.u.codeConst.index == CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0;
			});
		}

		void replace_world_projection(shader_stage& stage, const pull_temps& temps) // needs the world rows
		{
			const auto source = find_code_constant(stage, CONST_SRC_CODE_TRANSPOSE_WORLD_VIEW_PROJECTION_MATRIX0);
			if (!source)
			{
				return;
			}

			const auto rows = add_temps(stage.instructions(), 4);
			stage.add_prologue([&](auto& a)
			{
				for (auto i = 0u; i < 4; i++)
				{
					const auto row = asm_::r(rows + i);
					const auto view = constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_VIEW_PROJECTION + i});
					a.mul(row.select("xyz"), view.select("xxxx"), asm_::r(temps.world).select("xyzx"));
					a.mad(row.select("xyz"), view.select("yyyy"), asm_::r(temps.world + 1).select("xyzx"), row.select("xyzx"));
					a.mad(row.select("xyz"), view.select("zzzz"), asm_::r(temps.world + 2).select("xyzx"), row.select("xyzx"));
					a.dp3(row.select("w"), view.select("xyzx"), asm_::r(temps.relative).select("xyzx"));
					a.add(row.select("w"), row.select("w"), view.select("w"));
				}
			});

			for (auto i = 0u; i < 4; i++)
			{
				redirect_constant(stage.instructions(), {source->buffer, source->row + i}, rows + i);
			}

			std::erase_if(stage.source_args, [](const source_arg& entry)
			{
				return entry.arg.type == MTL_ARG_CODE_CONST && entry.arg.u.codeConst.index == CONST_SRC_CODE_TRANSPOSE_WORLD_VIEW_PROJECTION_MATRIX0;
			});
		}

		void remove_reactive_motion(shader_stage& stage) // TODO: IW8 has no reactive motion grid
		{
			for (auto& instruction : stage.instructions())
			{
				if (dxbc::is_declaration(instruction))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == IW7_BUFFER_REACTIVE_MOTION)
					{
						operand = to_literal(0.0f);
					}
				}
			}

			remove_unused_declarations(stage.instructions());
		}

		bool writes_component(const operand_t& operand, const std::uint32_t component)
		{
			return operand.components.mask & 1u << component;
		}

		std::uint32_t get_literal(const operand_t& operand, const std::uint32_t component)
		{
			const auto scalar = operand.components.type != D3D10_SB_OPERAND_4_COMPONENT;
			return operand.immediate_values[scalar ? 0 : component].uint32;
		}

		std::uint32_t get_component(const operand_t& operand, const std::uint32_t component) // source component for a destination component
		{
			return operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE ? operand.components.names[0] : operand.components.names[component];
		}

		void track_quad_address(const instruction_t& instruction, quad_address& address)
		{
			struct result
			{
				std::pair<std::uint32_t, std::uint32_t> dest;
				std::optional<std::uint32_t> index;
				std::optional<std::uint32_t> offset;
			};

			std::vector<result> results;
			const auto type = instruction.opcode.type;
			const auto dest_operand = type == D3D10_SB_OPCODE_IMUL || type == D3D10_SB_OPCODE_UMUL ? 1u : 0u;
			for (auto i = 0u; i < instruction.operands.size() && dxbc::is_destination(instruction.operands[i]); i++)
			{
				const auto& dest = instruction.operands[i];
				if (dest.type != D3D10_SB_OPERAND_TYPE_TEMP)
				{
					continue;
				}

				for (auto component = 0u; component < 4; component++)
				{
					if (!writes_component(dest, component))
					{
						continue;
					}

					auto& entry = results.emplace_back(result{{dest.indices[0].value.uint32, component}});
					if (i != dest_operand)
					{
						continue;
					}

					const auto& source = instruction.operands[dest_operand + 1];
					if (type == D3D10_SB_OPCODE_USHR && source.type == D3D10_SB_OPERAND_TYPE_INPUT)
					{
						entry.index = 1u;
						continue;
					}

					if (source.type != D3D10_SB_OPERAND_TYPE_TEMP)
					{
						continue;
					}

					const auto found = address.indices.find({source.indices[0].value.uint32, get_component(source, component)});
					const auto stored = address.offsets.find({source.indices[0].value.uint32, get_component(source, component)});
					if (type == D3D10_SB_OPCODE_MOV)
					{
						entry.index = found != address.indices.end() ? std::optional(1u) : std::nullopt;
						entry.offset = stored != address.offsets.end() ? std::optional(stored->second) : std::nullopt;
					}
					else if (found != address.indices.end() && (type == D3D10_SB_OPCODE_IMUL || type == D3D10_SB_OPCODE_UMUL || type == D3D10_SB_OPCODE_IMAD || type == D3D10_SB_OPCODE_UMAD))
					{
						if (get_literal(instruction.operands[dest_operand + 2], component) == QUAD_STRIDE)
						{
							entry.offset = dest_operand ? 0u : get_literal(instruction.operands[3], component);
						}
					}
				}
			}

			for (const auto& [dest, index, offset] : results)
			{
				address.indices.erase(dest);
				address.offsets.erase(dest);
				if (index)
				{
					address.indices.emplace(dest, *index);
				}

				if (offset)
				{
					address.offsets.emplace(dest, *offset);
				}
			}
		}

		void replace_quad_loads(shader_stage& stage, const std::uint32_t rows)
		{
			quad_address address;
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D11_SB_OPCODE_LD_RAW || !reads_resource(instruction, IW7_SLOT_EFFECT_QUADS))
				{
					track_quad_address(instruction, address);
					return false;
				}

				const auto& source = instruction.operands[1];
				const auto offset = address.offsets.find({source.indices[0].value.uint32, source.components.names[0]});
				if (offset == address.offsets.end())
				{
					throw std::runtime_error("effect quad address is not a constant");
				}

				const auto dest = asm_::r(instruction.operands[0].indices[0].value.uint32);
				const auto is_output = instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT;
				const auto output = asm_::o(instruction.operands[0].indices[0].value.uint32);
				for (auto component = 0u; component < 4; component++)
				{
					if (!writes_component(instruction.operands[0], component))
					{
						continue;
					}

					const auto dword = offset->second / 4 + get_component(instruction.operands[2], component);
					const std::string mask(1, "xyzw"[component]);
					const auto value = asm_::r(rows + dword / 4).select(std::string(4, "xyzw"[dword % 4]));
					a.mov(is_output ? output.select(mask) : dest.select(mask), value);
				}

				track_quad_address(instruction, address);
				return true;
			});
		}

		void emit_gamma_color(alys::shader::assembler& a, const alys::shader::operand_proxy& color) // sub_1BA3AB0 squares it
		{
			a.sqrt(color.select("xyz"), color.select("xyzx").abs());
		}

		void emit_effect_matrix(alys::shader::assembler& a, const pull_temps& temps)
		{
			for (auto i = 0u; i < 3; i++)
			{
				a.mov(asm_::r(temps.world + i).select("xyzw"), asm_::l(i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f, 0.0f));
			}

			a.mov(asm_::r(temps.relative).select("xyz"), constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_CAMERA_POSITION}).select("xyzx").neg());
		}

		void add_material_constants(shader_stage& stage)
		{
			for (const auto& [group, arg] : stage.source_args)
			{
				if (arg.type == MTL_ARG_MATERIAL_CONST)
				{
					stage.material_constants.emplace(arg.dest, arg.u.nameHash);
				}
			}
		}

		void emit_frame_offset(alys::shader::assembler& a, const std::uint32_t dest, const std::uint32_t frame, const std::string& component) // IW7 stores it in a unit vector
		{
			const auto value = asm_::r(dest);
			a.mov(value.select("x"), asm_::r(frame).select(component));
			a.mad(value.select("z"), value.select("x").neg(), value.select("x"), asm_::l(1.0f));
			a.sqrt(value.select("z"), value.select("z").abs());
			a.mov(value.select("yw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.mad(value.select("xyzw"), value.select("xyzw"), asm_::l(0.5f, 0.5f, 0.5f, 0.5f), asm_::l(0.5f, 0.5f, 0.5f, 0.5f));
		}

		void emit_next_frame(alys::shader::assembler& a, const alys::shader::operand_proxy& scratch, const alys::shader::operand_proxy& size,
			const alys::shader::operand_proxy& indexing, const alys::shader::operand_proxy& result) // scratch.x: frame, result.xy: offset of the next frame
		{
			a.iadd(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(1));
			a.and_(scratch.select("y"), scratch.select("x"), indexing.select("y"));
			a.ieq(scratch.select("x"), scratch.select("x"), indexing.select("x"));
			a.add(scratch.select("zw"), size.select("zzzw"), asm_::l(0.0f, 0.0f, -1.0f, -1.0f));
			a.movc(result.select("x"), scratch.select("y"), size.select("z"), scratch.select("z"));
			a.movc(scratch.select("x"), scratch.select("x"), scratch.select("w"), size.select("w"));
			a.movc(result.select("y"), scratch.select("y"), asm_::l(0.0f), scratch.select("x"));
		}

		void emit_effect_vertex(alys::shader::assembler& a, shader_stage& stage, const bool atlas, const pull_temps& temps)
		{
			const auto position = asm_::r(temps.position);
			const auto color = asm_::r(temps.color);
			const auto scratch = asm_::r(temps.scratch);
			const auto packed = asm_::v(EFFECT_INPUT_COLOR);

			a.mov(position.select("xyz"), asm_::v(EFFECT_INPUT_POSITION).select("xyzx"));
			a.mov(asm_::r(temps.coords).select("xyzw"), asm_::v(EFFECT_INPUT_COORDS).select("xyxx"));
			a.mov(asm_::r(temps.normal).select("xyzw"), asm_::v(EFFECT_INPUT_NORMAL).select("xyzz"));
			a.mov(asm_::r(temps.tangent).select("xyzw"), asm_::v(EFFECT_INPUT_TANGENT).select("xyzz"));
			a.and_(color.select("xz"), packed.select("xxyy"), dxbc::uint_literal(0xFFFF));
			a.ushr(color.select("yw"), packed.select("xxyy"), dxbc::uint_literal(16));
			a.f16tof32(color.select("xyzw"), color.select("xyzw"));
			emit_gamma_color(a, color);
			a.ishl(position.select("w"), packed.select("w"), dxbc::uint_literal(16));

			if (!atlas)
			{
				emit_effect_matrix(a, temps);
				return;
			}

			const auto size = constant_operand({IW8_BUFFER_MATERIAL, add_material_constant(stage, atlas_size_name)});
			const auto indexing = constant_operand({IW8_BUFFER_MATERIAL, add_material_constant(stage, atlas_indexing_name)});
			a.mad(scratch.select("xyz"), asm_::v(EFFECT_INPUT_TANGENT).select("xyzx"), asm_::l(2.0f, 2.0f, 2.0f, 0.0f), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
			a.dp3(scratch.select("w"), scratch.select("xyzx"), scratch.select("xyzx"));
			a.rsq(scratch.select("w"), scratch.select("w"));
			a.mul(scratch.select("xy"), scratch.select("wwww"), scratch.select("xyxx")); // frame, blend
			a.f32tof16(scratch.select("y"), scratch.select("y"));
			a.or_(position.select("w"), position.select("w"), scratch.select("y"));

			a.iadd(scratch.select("z"), indexing.select("x"), dxbc::uint_literal(0xFFFFFFFF));
			a.utof(scratch.select("z"), scratch.select("z"));
			a.mul(scratch.select("x"), scratch.select("x"), scratch.select("z"));
			a.ftou(scratch.select("x"), scratch.select("x"));
			emit_next_frame(a, scratch, size, indexing, asm_::r(temps.frame));
			emit_frame_offset(a, temps.normal, temps.frame, "x");
			emit_frame_offset(a, temps.tangent, temps.frame, "y");
			emit_effect_matrix(a, temps);
		}

		void convert_simple_inputs(shader_stage& stage, const geometry type, const pull_temps& temps)
		{
			for (auto& input : stage.program.get_signatures()[alys::shader::chunk_isgn])
			{
				if (std::string_view(input.name) == "SV_POSITION")
				{
					input.name = "POSITION";
				}
			}

			replace_world_matrix(stage, temps);
			if (type == geometry::sun_sprite)
			{
				stage.add_prologue([&](auto& a)
				{
					emit_effect_matrix(a, temps);
				});
				return;
			}

			stage.prim_constant = zonetool::iw8::CONST_SRC_CODE_WORLD_MATRIX;
			stage.add_prologue([&](auto& a)
			{
				for (auto i = 0u; i < 3; i++)
				{
					const auto row = constant_operand({IW8_BUFFER_PER_PRIM, i});
					a.mov(asm_::r(temps.world + i).select("xyz"), row.select("xyzx"));
					a.mov(asm_::r(temps.scratch).select(alys::shader::component_x + i), row.select("w"));
				}

				emit_world_origin(a, temps);
			});
		}

		void convert_mesh_inputs(shader_stage& stage, const pull_temps& temps)
		{
			add_material_constants(stage);
			auto& instructions = stage.instructions();
			auto& inputs = stage.program.get_signatures()[alys::shader::chunk_isgn];
			const std::map<std::string, std::uint32_t> sources =
			{
				{"SV_POSITION0", temps.position},
				{"COLOR0", temps.color},
				{"TEXCOORD0", temps.coords},
				{"NORMAL0", temps.normal},
				{"TEXCOORD1", temps.tangent},
				{"TEXCOORD2", temps.lightmap_coords},
			};

			for (const auto& element : inputs)
			{
				if (!element.rw_mask)
				{
					continue;
				}

				const auto source = sources.find(std::format("{}{}", element.name, element.semantic_index));
				if (source == sources.end())
				{
					throw std::runtime_error(utils::string::va("effect vertex input \"%s%u\" has no IW8 data", element.name.data(), element.semantic_index));
				}

				replace_input(instructions, element.register_, source->second);
			}

			std::erase_if(instructions, [](const instruction_t& instruction)
			{
				return dxbc::is_input_declaration(instruction);
			});

			const auto offset_scale = 0x3A802008u; // 1 / 1023, only the frame offsets use it
			const auto atlas = std::ranges::any_of(instructions, [&](const instruction_t& instruction)
			{
				return std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
				{
					return operand.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32 && operand.immediate_values[0].uint32 == offset_scale;
				});
			});

			const auto lightmapped = std::ranges::any_of(inputs, [](const auto& element)
			{
				return element.rw_mask && element.semantic_index == 2;
			});

			inputs.clear();
			const auto add_input = [&](const char* name, const std::string& mask, const std::uint32_t index)
			{
				stage.program.add_input(name, 0, mask, index, alys::shader::NONE, alys::shader::format_float, mask);
				stage.declare([&](auto& a)
				{
					a.dcl_input(asm_::v(index).select(mask));
				});
			};

			add_input("POSITION", "xyz", EFFECT_INPUT_POSITION);
			add_input("COLOR", "xyzw", EFFECT_INPUT_COLOR);
			add_input("TEXCOORD", "xy", EFFECT_INPUT_COORDS);
			add_input("NORMAL", "xyz", EFFECT_INPUT_NORMAL);
			add_input("TANGENT", "xyz", EFFECT_INPUT_TANGENT);
			if (lightmapped)
			{
				add_input("LIGHTING_TEXCOORD", "xy", EFFECT_INPUT_LIGHTING_COORDS);
				stage.add_prologue([&](auto& a)
				{
					a.mov(asm_::r(temps.lightmap_coords).select("xy"), asm_::v(EFFECT_INPUT_LIGHTING_COORDS).select("xyxx"));
				});
			}

			replace_world_matrix(stage, temps);
			stage.add_prologue([&](auto& a)
			{
				emit_effect_vertex(a, stage, atlas, temps);
			});

			replace_world_projection(stage, temps);
		}

		void emit_quad(alys::shader::assembler& a, shader_stage& stage, const std::uint32_t rows, const pull_temps& temps)
		{
			const auto scratch = asm_::r(temps.scratch);
			const auto frame = asm_::r(temps.frame);
			const auto flags = asm_::r(temps.surface);
			const auto coords = asm_::r(rows + QUAD_COORDS);
			const auto next = asm_::r(rows + QUAD_FRAME);
			const auto quads = asm_::t(LOCAL_SLOT_QUADS);
			const auto size = constant_operand({IW8_BUFFER_MATERIAL, add_material_constant(stage, atlas_size_name)});
			const auto indexing = constant_operand({IW8_BUFFER_MATERIAL, add_material_constant(stage, atlas_indexing_name)});

			a.ushr(scratch.select("w"), asm_::v(0).select("x"), dxbc::uint_literal(2));
			a.ld_structured(asm_::r(rows + QUAD_POSITION).select("xyzw"), scratch.select("w"), dxbc::uint_literal(0), quads.select("xyzw"));
			a.ld_structured(asm_::r(rows + QUAD_NORMAL).select("xyzw"), scratch.select("w"), dxbc::uint_literal(16), quads.select("xyzw"));
			a.ld_structured(asm_::r(rows + QUAD_RIGHT).select("xyzw"), scratch.select("w"), dxbc::uint_literal(32), quads.select("xyzw"));
			a.ld_structured(asm_::r(rows + QUAD_UP).select("xyzw"), scratch.select("w"), dxbc::uint_literal(48), quads.select("xyzw"));
			a.ld_structured(frame.select("xyzw"), scratch.select("w"), dxbc::uint_literal(80), quads.select("xyzw"));
			a.ld_structured(asm_::r(rows + QUAD_COLOR).select("xyzw"), scratch.select("w"), dxbc::uint_literal(96), quads.select("xyzw"));
			a.ld_structured(asm_::r(rows + QUAD_EXTENTS).select("xy"), scratch.select("w"), dxbc::uint_literal(112), quads.select("xyxx"));

			a.and_(flags.select("xy"), asm_::r(rows + QUAD_NORMAL).select("wwww"), dxbc::uint_literals(1, 2, 0, 0));
			a.and_(flags.select("z"), asm_::r(rows + QUAD_RIGHT).select("w"), dxbc::uint_literal(0xFFFF));
			a.ld_structured(asm_::r(rows + QUAD_NORMAL).select("w"), scratch.select("w"), dxbc::uint_literal(76), quads.select("xxxx"));
			emit_gamma_color(a, asm_::r(rows + QUAD_COLOR));
			a.mov(asm_::r(rows + QUAD_RIGHT).select("w"), frame.select("w"));
			a.mov(asm_::r(rows + QUAD_UP).select("w"), frame.select("z"));

			a.and_(scratch.select("x"), flags.select("z"), indexing.select("y"));
			a.ushr(scratch.select("y"), flags.select("z"), indexing.select("z"));
			a.utof(scratch.select("xy"), scratch.select("xyxx"));
			a.mul(coords.select("xy"), scratch.select("xyxx"), size.select("zwzz"));
			a.mov(coords.select("zw"), size.select("zzzw"));
			a.add(scratch.select("xy"), coords.select("xyxx"), coords.select("zwzz"));
			a.movc(coords.select("xy"), flags.select("xyxx"), scratch.select("xyxx"), coords.select("xyxx"));
			a.movc(coords.select("zw"), flags.select("xxxy"), coords.select("zzzw").neg(), coords.select("zzzw"));

			a.mov(scratch.select("x"), flags.select("z"));
			emit_next_frame(a, scratch, size, indexing, next);
			a.mov(next.select("zw"), frame.select("xxxy"));

			emit_effect_matrix(a, temps);
		}

		void convert_quad_inputs(shader_stage& stage, const pull_temps& temps)
		{
			add_material_constants(stage);
			if (!collect_usage(stage.instructions()).textures.contains(IW7_SLOT_EFFECT_QUADS))
			{
				throw std::runtime_error("effect has no quad data");
			}

			const auto rows = add_temps(stage.instructions(), QUAD_ROW_COUNT);
			replace_quad_loads(stage, rows);
			replace_world_matrix(stage, temps);
			stage.resources.emplace(LOCAL_SLOT_QUADS, resource_binding{zonetool::iw8::MTL_ARG_CODE_BUFFER, CODE_BUFFER_EFFECT_QUADS});
			stage.declare([&](auto& a)
			{
				a.dcl_resource_structured(asm_::t(LOCAL_SLOT_QUADS), 128);
			});

			stage.add_prologue([&](auto& a)
			{
				emit_quad(a, stage, rows, temps);
			});

			replace_world_projection(stage, temps);
		}

		void emit_glass_vertex(alys::shader::assembler& a, const pull_temps& temps, const std::uint32_t vertex_id)
		{
			const auto surface = asm_::r(temps.surface); // x: light grid
			const auto scratch = asm_::r(temps.scratch);
			const auto coords = asm_::r(temps.coords);
			const auto id = asm_::v(vertex_id).select("x");
			const auto vertices = asm_::t(LOCAL_SLOT_GLASS_VERTICES);

			a.ld_structured(scratch.select("xyzw"), id, dxbc::uint_literal(0), vertices.select("xyzw"));
			a.mov(asm_::r(temps.position).select("xyz"), scratch.select("xyzx"));
			a.mov(asm_::r(temps.position).select("w"), asm_::l(1.0f));
			a.ushr(coords.select("y"), scratch.select("w"), dxbc::uint_literal(16));
			a.mov(coords.select("x"), scratch.select("w"));
			a.f16tof32(coords.select("xy"), coords.select("xyxx"));
			a.mov(coords.select("zw"), to_literal(0.0f));
			a.ld_structured(scratch.select("xyz"), id, dxbc::uint_literal(16), vertices.select("xyzx"));
			a.mov(asm_::r(temps.frame).select("x"), scratch.select("x"));
			a.mov(surface.select("x"), scratch.select("z"));
			a.mov(asm_::r(temps.visibility).select("xyzw"), dxbc::uint_literals(~0u, ~0u, ~0u, ~0u));
			emit_tangent_frame(a, temps);
		}

		void declare_light_grid(alys::shader::assembler& a)
		{
			a.dcl_resource_structured(asm_::t(LOCAL_SLOT_LIGHT_GRID_PLANES), 64);
			a.dcl_resource_structured(asm_::t(LOCAL_SLOT_LIGHT_GRID_TRANSFORMS), 32);
			a.dcl_resource(asm_::t(IW8_TEXTURE_LIGHT_GRID_COLOR), asm_::texture3d, dxbc::float4_type);
			a.dcl_resource(asm_::t(IW8_TEXTURE_LIGHT_GRID_SH), asm_::texture3d, dxbc::float4_type);
			a.dcl_sampler(asm_::s(IW8_SAMPLER_BILINEAR_CLAMP), asm_::mode_default);
		}

		void declare_buffers(shader_stage& stage, const geometry type)
		{
			stage.declare([&](auto& a)
			{
				if (type == geometry::dynamic_model)
				{
					a.dcl_constantbuffer(asm_::cb(IW8_BUFFER_PER_PRIM, MODEL_BUFFER_ROWS), asm_::dynamic_indexed);
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_DRAWS));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_VERTICES));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_CLUSTERS));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_COLORS));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_COLOR_OFFSETS));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SKINNED_VERTICES));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_PREVIOUS_POSITIONS));
					declare_light_grid(a);
				}
				else if (type == geometry::glass_piece)
				{
					a.dcl_resource_structured(asm_::t(LOCAL_SLOT_GLASS_VERTICES), 28);
					declare_light_grid(a);
				}
				else if (type == geometry::static_model)
				{
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_DRAWS));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_VERTICES));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_SMODEL_CLUSTERS));
					a.dcl_resource_structured(asm_::t(IW8_TEXTURE_SMODEL_SURFACES), 32);
					a.dcl_resource_structured(asm_::t(IW8_TEXTURE_SMODEL_INSTANCES), 24);
					a.dcl_resource(asm_::t(LOCAL_SLOT_MODEL_DATA), asm_::texture2d, dxbc::uint4_type);
				}
				else
				{
					a.dcl_resource_structured(asm_::t(IW8_TEXTURE_WORLD_SURFACES), SURFACE_STRIDE);
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_WORLD_POSITIONS));
					a.dcl_resource_raw(asm_::t(IW8_TEXTURE_WORLD_VERTEX_DATA));
				}

				a.dcl_input_sgv(asm_::v(0).select("x"), asm_::vertex_id);
			});
		}

		void add_normal_output(shader_stage& stage, const std::uint32_t output, const pull_temps& temps)
		{
			const auto normal = asm_::r(temps.normal);
			const auto scratch = asm_::r(temps.scratch);
			stage.program.add_output("NORMAL", 0, "xyz", output, alys::shader::NONE, alys::shader::format_float, "w");
			stage.declare([&](auto& a)
			{
				a.dcl_output(asm_::o(output).select("xyz"));
			});

			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_RET)
				{
					return false;
				}

				a.mad(scratch.select("xyz"), normal.select("xyzx"), to_literal(2.0f), to_literal(-1.0f));
				for (auto i = 0u; i < 3; i++)
				{
					a.dp3(asm_::o(output).select(alys::shader::component_x + i), scratch.select("xyzx"), asm_::r(temps.world + i).select("xyzx"));
				}

				a.ret();
				return true;
			});
		}
	}

	void convert_vertex_inputs(shader_stage& stage, const geometry type, const MaterialVertexDeclaration* decl, const std::optional<std::uint32_t> normal_output,
		const model_motion motion, const model_draws draws)
	{
		const auto temps = allocate_temps(stage);
		if (type == geometry::effect_quad)
		{
			convert_quad_inputs(stage, temps);
			return;
		}

		if (type == geometry::sun_sprite || type == geometry::interface_2d)
		{
			convert_simple_inputs(stage, type, temps);
			return;
		}

		if (type == geometry::effect_mesh)
		{
			convert_mesh_inputs(stage, temps);
			return;
		}

		remove_reactive_motion(stage);
		flatten_displacement(stage);
		auto& instructions = stage.instructions();
		auto& inputs = stage.program.get_signatures()[alys::shader::chunk_isgn];
		auto colored = false;
		for (const auto& element : inputs)
		{
			if (element.rw_mask)
			{
				colored |= type == geometry::dynamic_model && element.name == "COLOR" && !element.semantic_index;
				replace_input(instructions, element.register_, find_input_temp(element, type, decl, temps));
			}
		}

		std::erase_if(instructions, [](const instruction_t& instruction)
		{
			return dxbc::is_input_declaration(instruction);
		});

		inputs.clear();
		stage.program.add_input("SV_VertexID", 0, "x", 0, alys::shader::VERTID, alys::shader::format_uint, "x");
		replace_world_matrix(stage, temps);
		if (type == geometry::static_model)
		{
			replace_model_probes(stage, temps);
			stage.resources.emplace(LOCAL_SLOT_MODEL_DATA, resource_binding{zonetool::iw8::MTL_ARG_MATERIAL_TEXTURE, hash_name(model_data_name)});
		}

		if (type == geometry::glass_piece)
		{
			stage.resources.emplace(LOCAL_SLOT_GLASS_VERTICES,
				resource_binding{zonetool::iw8::MTL_ARG_CODE_BUFFER, zonetool::iw8::BUFFER_SRC_CODE_GLASS_VERTICES});
		}

		const auto lit = (type == geometry::dynamic_model || type == geometry::glass_piece) && dxbc::declares_resource(instructions, IW7_SLOT_MODEL_PROBES);
		declare_buffers(stage, type);
		stage.add_prologue([&](auto& a)
		{
			if (type == geometry::dynamic_model)
			{
				emit_dynamic_vertex(a, temps, 0, draws);
				emit_dynamic_matrix(a, temps, motion);
				emit_dynamic_data(a, temps);
				if (colored)
				{
					emit_dynamic_color(a, temps, 0, draws);
				}
			}
			else if (type == geometry::glass_piece)
			{
				emit_glass_vertex(a, temps, 0);
				emit_effect_matrix(a, temps);
				emit_dynamic_data(a, temps);
			}
			else if (type == geometry::static_model)
			{
				emit_model_vertex(a, temps, 0, draws);
				emit_model_data(a, temps, 0);
				emit_model_matrix(a, temps);
			}
			else
			{
				emit_world_vertex(a, temps, 0);
				emit_world_matrix(a, temps, type == geometry::brush);
			}
		});
		if (lit)
		{
			replace_dynamic_probes(stage, temps, type == geometry::glass_piece ? asm_::r(temps.surface).select("x") : asm_::cb(IW8_BUFFER_PER_PRIM, 1).select("y"));
		}

		replace_world_projection(stage, temps);
		if (normal_output)
		{
			add_normal_output(stage, *normal_output, temps);
			if (motion != model_motion::none)
			{
				add_motion_outputs(stage, *normal_output + 1, temps, motion);
			}
		}
	}

	void make_precise(instruction_list& instructions)
	{
		for (auto& instruction : instructions)
		{
			if (!dxbc::is_declaration(instruction) && !instruction.operands.empty() && dxbc::is_destination(instruction.operands[0]))
			{
				instruction.opcode.controls |= 0xF << 8;
			}
		}
	}
}
