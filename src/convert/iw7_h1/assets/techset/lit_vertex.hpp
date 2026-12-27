#pragma once

#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	bool reads_model_probes(shader_stage& stage);
	void patch_self_visibility(shader_stage& stage);
	void patch_reactive_motion(shader_stage& stage, bool keep);
	void patch_static_model_lighting(shader_stage& stage, bool probe_tuple, bool color_tuple);
	void patch_world_model_lighting(shader_stage& stage, bool probe_tuple);
	void patch_dynamic_model_lighting(shader_stage& stage, bool probe_tuple);
}
