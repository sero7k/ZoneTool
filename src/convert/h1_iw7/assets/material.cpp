#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"

#include <iw7/assets/material.hpp>

#include "gfximage.hpp"
#include "techset.hpp"

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace material
		{
			namespace
			{
				std::string clean_name(const std::string& name)
				{
					auto new_name = name;

					for (auto i = 0u; i < name.size(); i++)
					{
						switch (new_name[i])
						{
						case '*':
							new_name[i] = '_';
							break;
						}
					}

					return new_name;
				}

				enum MaterialType_ : std::uint8_t
				{
					MTL_TYPE_DEFAULT = 0x0, // ""
					MTL_TYPE_MODEL = 1, // "m"
					MLT_TYPE_MODEL_UNK2 = 2,
					MTL_TYPE_MODEL_UNK3 = 3,
					MTL_TYPE_MODEL_UNK4 = 4,
					MTL_TYPE_MODEL_UNK5 = 5,
					MTL_TYPE_MODEL_UNK6 = 6,
					MTL_TYPE_MODEL_UNK7 = 7,
					MTL_TYPE_MODEL_UNK8 = 8,
					MTL_TYPE_MODEL_UNK9 = 9,
					MTL_TYPE_MODEL_UNK10 = 10,
					MTL_TYPE_MODEL_UNK11 = 11,
					MTL_TYPE_MODEL_UNK12 = 12,
					MTL_TYPE_MODEL_UNK13 = 13,
					MTL_TYPE_MODEL_UNK14 = 14,
					MTL_TYPE_MODEL_UNK15 = 15,
					MTL_TYPE_MODEL_LMAP = 16, // "ml"
					MTL_TYPE_MODEL_LMAP_VERTCOL = 17, // "mlc"
					MTL_TYPE_MODEL_UNK18 = 18,
					MTL_TYPE_MODEL_UNK19 = 19,
					MTL_TYPE_MODEL_UNK20 = 20,
					MTL_TYPE_MODEL_UNK21 = 21,
					MTL_TYPE_MODEL_IMPACT = 22, // "mim"
					MTL_TYPE_MODEL_SELFVIS = 23, // "mo"
					MTL_TYPE_MODEL_VERTCOL_SELFVIS = 24, // "mco"
					MTL_TYPE_MODEL_VERTLIT_SELFVIS = 25, // "mvo"
					MTL_TYPE_MODEL_VERTLIT_VERTCOL_SELFVIS = 26, // "mvco"
					MTL_TYPE_MODEL_UNK27 = 27,
					MTL_TYPE_MODEL_SECONDUV_SELFVIS = 28, // "m2o"
					MTL_TYPE_MODEL_SECONDUV_VERTCOL_SELFVIS = 29, // "m2co"
					MTL_TYPE_MODEL_UNK30 = 30, // "mop"
					MTL_TYPE_MODEL_UNK31 = 31, // "m2op"
					MTL_TYPE_MODEL_UNK32 = 32,
					MTL_TYPE_MODEL_UNK33 = 33,
					MTL_TYPE_MODEL_UNK34 = 34,
					MTL_TYPE_MODEL_UNK35 = 35,
					MTL_TYPE_MODEL_UNK36 = 36,
					MTL_TYPE_MODEL_UNK37 = 37, // "mopw"
					MTL_TYPE_MODEL_UNK38 = 38, // "m2opw"
					MTL_TYPE_MODEL_UNK39 = 39, // "m2copw"
					MTL_TYPE_MODEL_UNK40 = 40, // "mcopw"
					MTL_TYPE_MODEL_UNK41 = 41, // "mvopw"
					MTL_TYPE_MODEL_UNK42 = 42,
					MTL_TYPE_MODEL_UNK43 = 43,
					MTL_TYPE_MODEL_SUBDIV = 44, // "ms"
					MTL_TYPE_MODEL_UNK45 = 45,
					MTL_TYPE_MODEL_UNK46 = 46,
					MTL_TYPE_MODEL_UNK47 = 47, // "msa"
					MTL_TYPE_MODEL_UNK48 = 48,
					MTL_TYPE_MODEL_UNK49 = 49,
					MTL_TYPE_MODEL_UNK50 = 50,
					MTL_TYPE_MODEL_UNK51 = 51,
					MTL_TYPE_MODEL_UNK52 = 52,
					MTL_TYPE_MODEL_SUBDIV_VERTCOL_SELFVIS = 53, // "msco"
					MTL_TYPE_MODEL_UNK54 = 54, // "mszo"
					MTL_TYPE_MODEL_UNK55 = 55, // "msvo"
					MTL_TYPE_MODEL_UNK56 = 56, // "msvco"
					MTL_TYPE_MODEL_SUBDIV_SELFVIS = 57, // "mso"
					MTL_TYPE_MODEL_UNK58 = 58, // "msop"
					MTL_TYPE_MODEL_UNK59 = 59,
					MTL_TYPE_MODEL_UNK60 = 60,
					MTL_TYPE_MODEL_UNK61 = 61,
					MTL_TYPE_MODEL_UNK62 = 62,
					MTL_TYPE_MODEL_UNK63 = 63, // "msopw"
					MTL_TYPE_MODEL_UNK64 = 64, // "mscopw"
					MTL_TYPE_MODEL_UNK65 = 65,
					MTL_TYPE_MODEL_UNK66 = 66,
					MTL_TYPE_MODEL_UNK67 = 67,
					MTL_TYPE_WORLD = 68, // "w"
					MTL_TYPE_WORLD_VERTCOL = 69, // "wc"
					MTL_TYPE_WORLD_IMPACT = 70, // "wim"
					MTL_TYPE_EFFECT_LMAP = 71, // "el"
					MTL_TYPE_EFFECT_VERTLIT = 72, // "ev"
					MTL_TYPE_EFFECT_QUAD = 73, // "eq"
				};

				enum techset_map_type_e
				{
					t_regular,
					t_color_tint,
					t_count,
				};

				enum techset_map_type_effect_e
				{
					te_regular,
					te_vertlit,
					te_count,
				};

				struct techset_map_s
				{
					std::string techset[techset_map_type_e::t_count];
				};

				struct techset_map_effect_s
				{
					std::string techset[techset_map_type_effect_e::te_count];
				};

				// pa0 = packed

				std::unordered_map<std::string, techset_map_s> mapped_techsets =
				{
					{"m_l_sm_lmpb_reactivemotion_t0c0n0_nfwpf_sst_smt",  {"mo_l_sm_atest_i0c0"}},
					{"m_l_sm_lmpb_reactivemotion_t0c0sd0_nfwpf_dsl",  {"mo_l_sm_atest_i0c0"}},
					{"m_l_sm_lmpb_reactivemotion_t0c0n0sd0om0_nfwpf_sst_smt_dsl",  {"mo_l_sm_atest_i0c0s0n0"}},

					{"m_l_sm_r0c0_nfwpf",                      {"mo_l_sm_replace_i0c0"}},
					{"m_l_sm_r0c0_nfwpf_nocast",               {"mo_l_sm_replace_i0c0"}},
					{"m_l_sm_r0c0n0_nfwpf",                    {"mo_l_sm_replace_i0c0n0"}},
					{"m_l_sm_r0c0n0sd0_nfwpf",                 {"mo_l_sm_replace_i0c0s0n0"}},
					{"m_l_sm_r0c0sd0_nfwpf",                   {"mo_l_sm_replace_i0c0s0"}},

					{"mc_l_sm_r0c0_nfwpf",                     {"mo_l_sm_replace_i0c0"}},
					{"mc_l_sm_r0c0sd0_nfwpf",                  {"mo_l_sm_replace_i0c0n0"}},
					{"mc_l_sm_r0c0n0sd0_nfwpf",                {"mo_l_sm_replace_i0c0s0n0"}},

					{"mc_unlit",                               {"mo_unlit_replace_lin", "mo_unlit_replace_lin_ct"}},

					{"wc_tools_r0c0ct0",                       {"w_tools_r0c0"}}, // wc_tools_r0c0
					{"tools_cso_hss_b0c0ct0",                  {"unlit_add_lin_ct_nofog_ndw"}},
					{"tools_hss_b0c0ct0",                      {"unlit_add_lin_ct_nofog_ndw"}},

					{"mc_shadowcaster",                        {"m_shadowcaster"}},
					{"mc_shadowcaster_atest",                  {"m_shadowcaster"}},
					{"m_shadowcaster",                         {"m_shadowcaster"}},
					{"ml_shadowcaster",                        {"m_shadowcaster"}},
					{"wc_shadowcaster",                        {"w_shadowcaster"}},
					
					{"wc_sky_cso_nfwpf",                       {"w_sky"}},

					{"laser_hdr_uvscale",                      {"laser_hdr|_evc_nofog"}},
					{"laser_hdr",                              {"laser_hdr|_evc_nofog"}},

					{"wc_unlit_multiply_lin_ndw_nfwpf",        {"wc_unlit_multiply_lin_ndw"}},
					{"wc_unlit_multiply_lin_ndw_cltrans",      {"wc_unlit_multiply_lin_ndw"}},
					{"wc_unlit_add_lin_ndw_nfwpf",             {"wc_unlit_add_lin_ndw"}},

					{"wc_unlit_blend_lin_ndw_ua_cltrans",      {"wc_unlit_blend_lin_ndw_ua"}},

					{"wc_l_sm_r0c0_nfwpf",                     {"w_l_sm_replace_i0c0"}},
					{"wc_l_sm_r0c0sd0_nfwpf",                  {"w_l_sm_replace_i0c0s0"}},
					{"wc_l_sm_r0c0n0sd0_nfwpf",                {"w_l_sm_replace_i0c0s0n0"}},
					{"wc_l_sm_r0c0n0sd0p0_nfwpf",              {"w_l_sm_replace_i0c0s0n0"}},

					{"wc_l_sm_lmpb_r0c0_nfwpf",                {"w_l_sm_replace_i0c0"}},
					{"wc_l_sm_lmpb_r0c0n0_nfwpf",              {"w_l_sm_replace_i0c0n0"}},
					{"wc_l_sm_lmpb_r0c0sd0_nfwpf",             {"w_l_sm_replace_i0c0s0"}},
					{"wc_l_sm_lmpb_r0c0n0sd0_nfwpf",           {"w_l_sm_replace_i0c0s0n0"}},
					{"wc_l_sm_lmpb_r0c0n0sd0ct0_nfwpf",        {"w_l_sm_replace_i0c0s0n0"}},
					{"wc_l_sm_lmpb_r0c0n0sd0om0_nfwpf",        {"w_l_sm_replace_i0c0s0n0"}},
					{"wc_l_sm_lmpb_r0c0d0n0sd0_nfwpf",         {"w_l_sm_replace_i0c0s0n0"}},
					{"wc_l_sm_lmpb_r0c0q0n0sd0_nfwpf",         {"w_l_sm_replace_i0c0s0n0"}},
					{"wc_l_sm_lmpb_r0c0n0sd0sr0_nfwpf",        {"w_l_sm_replace_i0c0s0n0"}},
					{"wc_l_sm_lmpb_r0c0q0n0sd0om0_nfwpf",      {"w_l_sm_replace_i0c0s0n0"}},

					{"wc_l_sm_ndw_b0c0_nfwpf_frt_aat",         {"wc_l_sm_ndw_blend_i0c0"}},
					{"wc_l_sm_ndw_b0c0ct0_nfwpf_frt_aat",      {"wc_l_sm_ndw_blend_i0c0"}},
					{"wc_l_sm_ndw_b0c0sd0_cltrans",            {"wc_l_sm_ndw_blend_i0c0s0"}},
					{"wc_l_sm_ndw_b0c0n0_nfwpf_frt_aat",       {"wc_l_sm_ndw_blend_i0c0n0"}},
					{"wc_l_sm_ndw_b0c0n0sd0_nfwpf_frt_aat",    {"wc_l_sm_ndw_blend_i0c0s0n0"}},

					{"m_l_sm_lmpb_ndw_b0c0n0sd0_nfwpf",         {"mo_l_sm_ndw_blend_i0c0s0n0"}},
					{"m_l_sm_lmpb_ndw_b0c0n0sd0om0_nfwpf",      {"mo_l_sm_ndw_blend_i0c0s0n0"}},
					{"m_l_sm_lmpb_ndw_b0c0n0sd0sr0_cltrans",    {"mo_l_sm_ndw_blend_i0c0s0n0"}},
					{"m_l_sm_heat_ndw_b0c0sd0p0_cltrans",       {"mo_l_sm_ndw_blend_i0c0s0"}},
					{"mce_effect_zf_falloff_add_ndw_ua",        {"mo_effect_zfeather_falloff_add_lin_ndw_ua_uvd_nocast"}},
					{"mce_effect_zf_add_ndw_hilite_z_edges",    {"mo_effect_zfeather_add_lin_ndw_ua_uvd_nocast"}},
					{"post_spritelight",                        {"eq_effect_add_lin_ndw_nocast"}}, // TODO: unproven blend
					{"m_l_sm_heat_ndw_b0c0sd0_cltrans",         {"mo_l_sm_ndw_blend_i0c0s0"}},
					{"m_l_sm_lmpb_ndw_b0c0n0sd0sr0_cltrans_sst",{"mo_l_sm_ndw_blend_i0c0s0n0"}},
					{"m_l_sm_lmpb_ndw_b0c0sd0_cltrans_sst",     {"mo_l_sm_ndw_blend_i0c0s0"}},
					{"m_l_sm_lmpb_ndw_ba0c0n0sd0_cltrans",      {"mo_l_sm_ndw_blendadd_i0c0s0n0"}},
					{"m_l_sm_lmpb_ndw_b0c0n0sd0_cltrans",       {"mo_l_sm_ndw_blend_i0c0s0n0"}},
					{"m_l_sm_lmpb_ndw_b0c0n0sd0om0_cltrans",    {"mo_l_sm_ndw_blend_i0c0s0n0"}},
					{"m_l_sm_lmpb_ndw_ba0c0n0sd0sr0om0_cltrans",{"mo_l_sm_ndw_blendadd_i0c0s0n0"}},
					{"m_l_sm_lmpb_ndw_b0c0n0sd0om0fo0_cltrans", {"mo_l_sm_ndw_blend_i0c0s0n0"}},

					{"wc_l_sm_lmpb_ndw_b0c0_nfwpf_frt_aat",               {"wc_l_sm_ndw_blend_i0c0"}},
					{"wc_l_sm_lmpb_ndw_b0c0sd0_nfwpf_frt_aat",            {"wc_l_sm_ndw_blend_i0c0s0"}},
					{"wc_l_sm_lmpb_ndw_b0c0n0_nfwpf_frt_aat",             {"wc_l_sm_ndw_blend_i0c0n0"}},
					{"wc_l_sm_lmpb_ndw_b0c0n0sd0_nfwpf_frt_aat",          {"wc_l_sm_ndw_blend_i0c0s0n0"}},
					{"wc_l_sm_lmpb_ndw_b0c0n0sd0om0_nfwpf_frt_aat",       {"wc_l_sm_ndw_blend_i0c0s0o0n0"}},
					{"wc_l_sm_lmpb_ndw_b0c0n0sd0om0_cltrans",             {"wc_l_sm_ndw_blend_i0c0s0o0n0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0z0n0sd0_nfwpf",              {"wc_l_sm_ndw_blend_i0c0s0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0z0n0sd0om0_nfwpf",           {"wc_l_sm_ndw_blend_i0c0s0o0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0z0n0sd0_nfwpf_frt_aat",      {"wc_l_sm_ndw_blend_i0c0s0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0z0n0sd0om0_nfwpf_frt_aat",   {"wc_l_sm_ndw_blend_i0c0s0o0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0n0sd0_nfwpf_frt_aat",        {"wc_l_sm_ndw_blend_i0c0s0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0n0sd0om0_nfwpf_frt_aat",     {"wc_l_sm_ndw_blend_i0c0s0o0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0ha0c0v0n0sd0ct0_nfwpf_frt_aat",  {"wc_l_sm_ndw_blend_i0c0s0n0v0p0"}},
					
					{"wc_l_sm_lmpb_ndw_b0c0v0d0n0sd0om0_nfwpf_frt_aat",   {"wc_l_sm_ndw_blend_i0c0s0o0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0c0n0sd0sr0ct0om0_nfwpf_frt_aat", {"wc_l_sm_ndw_blend_i0c0s0o0n0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0n0sd0sr0om0_nfwpf_frt_aat",  {"wc_l_sm_ndw_blend_i0c0s0o0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0ha0c0v0n0sd0_nfwpf_frt_aat",     {"wc_l_sm_ndw_blend_i0c0s0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0ha0c0n0sd0_nfwpf_frt_aat",       {"wc_l_sm_ndw_blend_i0c0s0n0"}},
					{"wc_l_sm_lmpb_ndw_b0ha0c0_nfwpf_frt_aat",            {"wc_l_sm_ndw_blend_i0c0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0sd0_nfwpf_frt_aat",          {"wc_l_sm_ndw_blend_i0c0s0n0v0p0"}},
					{"wc_l_sm_lmpb_ndw_b0c0v0n0sd0sr0_nfwpf_frt_aat",     {"wc_l_sm_ndw_blend_i0c0s0n0v0p0"}},
					

					{"wc_l_sm_ndw_ua_b0c0_cltrans_nocast",     {"wc_l_ndw_ua_blend_i0c0_nocast"}},

					{"wc_l_sm_lmpb_t0c0n0sd0_nfwpf",           {"wc_l_sm_ndw_blend_i0c0s0n0"}}, // ->blend
					{"wc_l_sm_lmpb_t0c0n0sd0_nfwpf_dsl",       {"wc_l_sm_ndw_blend_i0c0s0n0"}}, // ->blend, dsl?
				};

				std::unordered_map<std::string, techset_map_effect_s> mapped_techsets_effect =
				{
					{"effect",                                 {"eq_effect_blend_lin_ndw_nocast", "ev_effect_blend_lin_ct_ndw_nocast"}},
				};
					
				std::unordered_map<std::uint8_t, std::uint8_t> mapped_camera_regions =
				{
					{zonetool::h1::CAMERA_REGION_LIT_OPAQUE, 0},
					{zonetool::h1::CAMERA_REGION_LIT_OPAQUE_SSS, 1},
					{zonetool::h1::CAMERA_REGION_LIT_DECAL, 2},
					{zonetool::h1::CAMERA_REGION_LIT_TRANS, 3},
					{zonetool::h1::CAMERA_REGION_EMISSIVE, 4},
					{zonetool::h1::CAMERA_REGION_DEPTH_HACK, 4},
					{zonetool::h1::CAMERA_REGION_NONE, 4},
				};

				std::unordered_map<std::uint8_t, std::uint8_t> mapped_sort_keys =
				{
					{0, 0},     // opaque sss
					{1, 1},     // opaque ambient
					{2, 2},     // opaque
					{3, 3},     // sky
					{4, 4},     // ?
					{5, 3},
					{7, 7},		// decal bottom 1
					{8, 8},		// decal bottom 2
					{9, 9},		// decal bottom 3
					{10, 10},	// decal static
					{11, 11},	// decal mid 1
					{12, 12},	// decal mid 2
					{13, 13},	// decal mid 3
					{14, 14},	// decal effect
					{15, 15},	// decal top 1
					{16, 16},	// decal top 2
					{17, 17},	// decal top 3
					{18, 18},   // ? (trans begin)
					{19, 19},   // ?
					{20, 2},    // cloth translucency
					{22, 19},   // TODO: unproven, S1 bowl water
					{26, 25},   // window inside
					{27, 26},   // window outside
					{28, 27},   // cloud 1
					{29, 28},   // cloud 2
					{30, 29},   // cloud 3
					{31, 30},   // blend 1
					{32, 31},   // blend 2
					{33, 32},   // blend 3
					{35, 2},    // gun emissive (2 for now)
					{36, 2},    // gun blend (2 for now)
					{37, 2},    // gun depth hack (2 for now)
					{38, 2},    // shadowcaster
					{43, 35},
					{46, 2},    // mdao?
					{48, 24},   // distort
					{49, 35},   // effect post light sprite?
					{51, 33},   // effect ?
					{52, 34},   // effect 1
					{53, 35},   // effect 2/autosort
					{54, 36},   // effect 3
					{55, 38},   // ?
					{56, 38},   // ?
					{57, 35},   // effect ?
					{59, 35},   // effect ?
					{60, 41},   // 2d
				};

				std::unordered_map<std::uint8_t, std::uint8_t> mapped_material_types =
				{
					{zonetool::h1::MaterialType::MTL_TYPE_DEFAULT, MaterialType_::MTL_TYPE_DEFAULT},
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL, MaterialType_::MTL_TYPE_MODEL_SELFVIS},
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_EFFECT, MaterialType_::MLT_TYPE_MODEL_UNK2}, // ??
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_VERTCOL, MaterialType_::MTL_TYPE_MODEL_VERTCOL_SELFVIS},
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_VERTCOL_EFFECT, MaterialType_::MTL_TYPE_MODEL_UNK4}, // ??
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_VERTLIT, MaterialType_::MTL_TYPE_MODEL_VERTLIT_SELFVIS},
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_VERTLIT_VERTCOL, MaterialType_::MTL_TYPE_MODEL_VERTLIT_VERTCOL_SELFVIS},
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_LMAP, MaterialType_::MTL_TYPE_MODEL_LMAP},
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_LMAP_VERTCOL, MaterialType_::MTL_TYPE_MODEL_LMAP_VERTCOL},
					{zonetool::h1::MaterialType::MTL_TYPE_MODEL_UNK25, MaterialType_::MTL_TYPE_MODEL_SELFVIS},

					{zonetool::h1::MaterialType::MTL_TYPE_WORLD, MaterialType_::MTL_TYPE_WORLD},
					{zonetool::h1::MaterialType::MTL_TYPE_WORLD_VERTCOL, MaterialType_::MTL_TYPE_WORLD_VERTCOL},
				};

				// TODO: stock IW7 effect techsets by feature, replace with a native port
				const std::unordered_set<std::string> stock_effect_techsets =
				{
					"eq_effect_add_lin_ct_ndw_nocast", "eq_effect_add_lin_ct_nofog_ndw_nocast",
					"eq_effect_add_lin_eyeoffset_ndw_nocast", "eq_effect_add_lin_ndw_nocast",
					"eq_effect_add_lin_nofog_ndw_nocast", "eq_effect_add_tab_lin_ct_ndw_nocast",
					"eq_effect_add_tab_lin_ndw_nocast", "eq_effect_blend_lin_ct_ndw_nocast",
					"eq_effect_blend_lin_ndw_nocast", "eq_effect_blend_lin_nofog_ndw_nocast",
					"eq_effect_blend_tab_lin_eyeoffset_ndw_nocast", "eq_effect_blend_tab_lin_ndw_nocast",
					"eq_effect_falloff_add_lin_ct_nofog_ndw_nocast", "eq_effect_falloff_blend_lin_ndw_nocast",
					"eq_effect_zfeather_add_lin_ct_eyeoffset_ndw_nocast", "eq_effect_zfeather_add_lin_ct_ndw_nocast",
					"eq_effect_zfeather_add_lin_ct_ndw_uvd_nocast", "eq_effect_zfeather_add_lin_ct_nofog_eyeoffset_ndw_nocast",
					"eq_effect_zfeather_add_lin_ct_nofog_ndw_nocast", "eq_effect_zfeather_add_lin_eyeoffset_ndw_nocast",
					"eq_effect_zfeather_add_lin_ndw_nocast", "eq_effect_zfeather_add_lin_ndw_uvd_nocast",
					"eq_effect_zfeather_add_lin_nofog_eyeoffset_ndw_nocast", "eq_effect_zfeather_add_lin_nofog_ndw_nocast",
					"eq_effect_zfeather_add_tab_lin_ct_ndw_nocast", "eq_effect_zfeather_add_tab_lin_ct_nofog_ndw_nocast",
					"eq_effect_zfeather_add_tab_lin_eyeoffset_ndw_nocast", "eq_effect_zfeather_add_tab_lin_ndw_nocast",
					"eq_effect_zfeather_add_tab_lin_nofog_ndw_nocast", "eq_effect_zfeather_blend_lin_ct_ndw_nocast",
					"eq_effect_zfeather_blend_lin_ct_ndw_uvd_nocast", "eq_effect_zfeather_blend_lin_ct_nofog_ndw_nocast",
					"eq_effect_zfeather_blend_lin_eyeoffset_ndw_nocast", "eq_effect_zfeather_blend_lin_ndw_nocast",
					"eq_effect_zfeather_blend_lin_ndw_uvd_nocast", "eq_effect_zfeather_blend_lin_nofog_eyeoffset_ndw_nocast",
					"eq_effect_zfeather_blend_lin_nofog_ndw_nocast", "eq_effect_zfeather_blend_lin_nofog_ndw_ua_nocast",
					"eq_effect_zfeather_blend_tab_lin_ct_ndw_nocast", "eq_effect_zfeather_blend_tab_lin_eyeoffset_ndw_nocast",
					"eq_effect_zfeather_blend_tab_lin_ndw_nocast", "eq_effect_zfeather_falloff_add_lin_ct_ndw_nocast",
					"eq_effect_zfeather_falloff_add_lin_ct_nofog_ndw_nocast", "eq_effect_zfeather_falloff_add_lin_ndw_nocast",
					"eq_effect_zfeather_falloff_add_lin_nofog_eyeoffset_ndw_nocast", "eq_effect_zfeather_falloff_add_lin_nofog_ndw_nocast",
					"eq_effect_zfeather_falloff_add_tab_lin_ct_ndw_nocast", "eq_effect_zfeather_falloff_blend_lin_eyeoffset_ndw_nocast",
					"eq_effect_zfeather_falloff_blend_lin_ndw_nocast", "eq_effect_zfeather_falloff_blend_lin_nofog_ndw_nocast",
					"eq_effect_zfeather_falloff_blend_tab_lin_ct_ndw_nocast", "eq_effect_zfeather_falloff_blend_tab_lin_eyeoffset_ndw_nocast",
					"eq_effect_zfeather_falloff_blend_tab_lin_ndw_nocast", "eq_effect_zfeather_outdoor_add_lin_ndw_nocast",
					"eq_effect_zfeather_outdoor_blend_lin_ct_ndw_nocast", "eq_effect_zfeather_outdoor_blend_lin_ndw_nocast",
					"eq_effect_zfeather_outdoor_blend_tab_lin_ndw_nocast",
					"eq_effectunlit_blend_lin_ct_ndw_nocast_evc",
					"eq_effectunlit_blend_lin_ndw_nocast",
					"eq_effectunlit_blend_lin_ndw_nocast_evc",
					"eq_effectunlit_blend_tab_lin_ct_ndw_nocast_evc",
					"eq_effectunlit_blend_tab_lin_eyeoffset_ndw_nocast_evc",
					"eq_effectunlit_falloff_blend_lin_ct_ndw_nocast_evc",
					"eq_effectunlit_zfeather_blend_lin_ct_eyeoffset_ndw_nocast_evc",
					"eq_effectunlit_zfeather_blend_lin_ct_ndw_nocast",
					"eq_effectunlit_zfeather_blend_lin_ct_ndw_nocast_evc",
					"eq_effectunlit_zfeather_blend_lin_ct_nofog_ndw_nocast",
					"eq_effectunlit_zfeather_blend_lin_ndw_nocast",
					"eq_effectunlit_zfeather_blend_lin_ndw_nocast_evc",
					"eq_effectunlit_zfeather_blend_lin_ndw_uvd_nocast",
					"eq_effectunlit_zfeather_blend_tab_lin_ct_eyeoffset_ndw_nocast_evc",
					"eq_effectunlit_zfeather_blend_tab_lin_ct_ndw_nocast",
					"eq_effectunlit_zfeather_blend_tab_lin_ct_ndw_nocast_evc",
					"eq_effectunlit_zfeather_blend_tab_lin_eyeoffset_ndw_nocast",
					"eq_effectunlit_zfeather_blend_tab_lin_ndw_nocast",
					"eq_effectunlit_zfeather_blend_tab_lin_ndw_nocast_evc",
					"eq_effectunlit_zfeather_falloff_blend_lin_ct_ndw_nocast_evc",
					"eq_effectunlit_zfeather_falloff_blend_lin_ndw_nocast",
					"eq_effectunlit_zfeather_falloff_blend_tab_lin_ct_ndw_nocast",
					"eq_effectunlit_zfeather_falloff_blend_tab_lin_ct_ndw_nocast_evc",
					"eq_effectunlit_zfeather_falloff_blend_tab_lin_ndw_nocast",
					"particle_cloud_add_ct_lin", "particle_cloud_blend_ct_lin", "particle_cloud_outdoor_add_ct_lin",
					"particle_cloud_spark_add_ct_lin", "particle_cloud_spark_blend_ct_lin", "particle_cloud_spark_outdoor_blend_ct_lin",
				};

				std::string find_effect_techset(const std::string& techset, const bool force_unlit_effect = false)
				{
					const auto tokens = utils::string::split(techset, '_');
					const auto has = [&](const char* token)
					{
						return std::find(tokens.begin(), tokens.end(), token) != tokens.end();
					};
					const std::string blend = has("add") ? "add" : "blend";

					if (techset.starts_with("distortion_"))
					{
						return "eq_distortion_"s + (has("shade") ? "shade" : "scale") + (has("zf") ? "_zfeather" : "");
					}

					if (techset.starts_with("wc_effect_"))
					{
						return "wc_unlit_" + blend + "_lin_ct_ndw";
					}

					if (techset.starts_with("particle_cloud_"))
					{
						const auto spark = has("spark") || has("sparkf");
						for (const auto outdoor : { has("outdoor"), false })
						{
							const auto name = "particle_cloud"s + (spark ? "_spark" : "") + (outdoor ? "_outdoor" : "") + "_" + blend + "_ct_lin";
							if (stock_effect_techsets.contains(name))
							{
								return name;
							}
						}
						return "particle_cloud_" + blend + "_ct_lin";
					}

					if (!techset.starts_with("effect_"))
					{
						return {};
					}

					auto zfeather = has("zf");
					auto falloff = has("falloff") || has("gtfalloff");
					auto outdoor = has("outdoor");
					auto tab = has("tab");
					auto nofog = has("nofog");
					auto eyeoffset = has("eo");
					auto uvd = has("uvd");
					auto ua = has("ua");

					const bool use_unlit = force_unlit_effect && blend != "add";
					const auto build = [&](const bool color_tint, const bool evc)
					{
						std::string name = use_unlit ? "eq_effectunlit" : "eq_effect";
						if (zfeather) name += "_zfeather";
						if (falloff) name += "_falloff";
						if (outdoor) name += "_outdoor";
						name += "_" + blend;
						if (tab) name += "_tab";
						name += "_lin";
						if (color_tint) name += "_ct";
						if (nofog) name += "_nofog";
						if (eyeoffset) name += "_eyeoffset";
						name += "_ndw";
						if (uvd) name += "_uvd";
						if (ua) name += "_ua";
						name += "_nocast";
						if (evc) name += "_evc";
						return name;
					};

					const std::array<bool*, 8> drop_order{&outdoor, &ua, &uvd, &eyeoffset, &nofog, &tab, &falloff, &zfeather};
					for (auto dropped = 0u; dropped <= drop_order.size(); dropped++)
					{
						if (dropped)
						{
							*drop_order[dropped - 1] = false;
						}

						for (const auto color_tint : { false, true })
						{
							for (const auto evc : { false, true })
							{
								if (!use_unlit && evc) continue;
								if (const auto name = build(color_tint, evc); stock_effect_techsets.contains(name))
								{
									if (dropped)
									{
										ZONETOOL_WARNING("effect techset \"%s\" has no full IW7 match, using \"%s\"", techset.data(), name.data());
									}
									return name;
								}
							}
						}
					}

					return {};
				}

				// TODO: replace with proven techset/material mapping
				std::string fallback_techset(const std::string& techset, const bool force_unlit_effect = false)
				{
					if (techset == "2d" || techset.starts_with("2d_"))
					{
						return "2d";
					}
					if (techset.find("shadowcaster") != std::string::npos)
					{
						return (techset.starts_with("w_") || techset.starts_with("wc_")) ? "w_shadowcaster" : "m_shadowcaster";
					}
					if (techset.starts_with("wc_ocean_"))
					{
						return techset.find("foam") != std::string::npos ? "wc_h1_ocean_foam" : "wc_h1_ocean";
					}
					if (techset.starts_with("wc_water"))
					{
						return "w_l_sm_replace_i0c0s0n0";
					}
					if (techset.starts_with("mc_ocean_") || techset.starts_with("mc_water"))
					{
						return "mo_l_sm_replace_i0c0s0n0";
					}
					if (techset.starts_with("wc_sky"))
					{
						return "w_sky";
					}
					if (const auto effect = find_effect_techset(techset, force_unlit_effect); !effect.empty())
					{
						return effect;
					}
					if (techset.starts_with("effect") || techset.starts_with("particle") ||
						techset.starts_with("distortion") || techset.starts_with("cloud") ||
						techset.starts_with("radialblur_sprite") || techset.starts_with("post_light") || techset.starts_with("post_spritelight"))
					{
						if (techset.find("_add") != std::string::npos)
						{
							return "eq_effect_add_lin_ndw_nocast";
						}
						return force_unlit_effect ? "eq_effectunlit_blend_lin_ndw_nocast" : "eq_effect_blend_lin_ndw_nocast";
					}

					const bool is_world = techset.starts_with("w_") || techset.starts_with("wc_") || techset.starts_with("l_sm_");
					const bool is_model = techset.starts_with("m_") || techset.starts_with("mc_") ||
						techset.starts_with("mv_") || techset.starts_with("mvc_") ||
						techset.starts_with("ml_") || techset.starts_with("mlc_") || techset.starts_with("me_") ||
						techset.starts_with("mce_") || techset.starts_with("ms_");
					if (!is_world && !is_model)
					{
						return {};
					}

					if (techset.find("unlit") != std::string::npos)
					{
						if (techset.find("multiply") != std::string::npos)
						{
							return is_world ? "wc_unlit_multiply_lin_ndw" : "mo_unlit_blend_lin_ndw";
						}
						if (techset.find("add") != std::string::npos)
						{
							return is_world ? "wc_unlit_add_lin_ndw" : "mo_unlit_add_lin_ndw";
						}
						if (techset.find("blend") != std::string::npos)
						{
							return is_world ? "wc_unlit_blend_lin_ndw" : "mo_unlit_blend_lin_ndw";
						}
						if (is_world && techset.find("atest") != std::string::npos)
						{
							return "wc_unlit_atest_lin";
						}
						return is_world ? "wc_unlit_replace_lin" : "mo_unlit_replace_lin";
					}

					if (is_model && techset.find("_flag") != std::string::npos)
					{
						const bool is_atest = techset.find("_t0") != std::string::npos;
						if (is_atest)
						{
							if (techset.find("wv0wv1wv2") != std::string::npos || techset.find("wv0wv1") != std::string::npos)
							{
								return "mco_l_sm_flagext_wv0wv1wv2_atest_i0c0s0n0pa0";
							}
							if (techset.find("flagext") != std::string::npos)
							{
								return "mco_l_sm_flagext_wv0wv1wv2_atest_i0c0s0n0pa0";
							}
							return "mco_l_sm_flag_atest_i0c0s0n0pa0";
						}
						if (techset.find("wv0wv1") != std::string::npos)
						{
							return "mco_l_sm_flagext_wv0wv1_replace_i0c0s0n0";
						}
						if (techset.find("wv0") != std::string::npos)
						{
							return "mco_l_sm_flagext_wv0_replace_i0c0s0n0p0";
						}
						return "mco_l_sm_flag_replace_i0c0s0n0";
					}

					const bool has_c0 = (techset.find("c0") != std::string::npos) || (techset.find("c1") != std::string::npos);
					const bool has_s0 = (techset.find("sd0") != std::string::npos) || (techset.find("s0") != std::string::npos) ||
						(techset.find("sld0") != std::string::npos) || (techset.find("sl1") != std::string::npos);
					const bool has_n0 = (techset.find("n0") != std::string::npos) || (techset.find("nl0") != std::string::npos) ||
						(techset.find("nl1") != std::string::npos);

					std::string ch = "i0";
					if (has_c0) ch += "c0";
					if (has_s0) ch += "s0";
					if (has_n0) ch += "n0";
					if (ch == "i0") ch = "i0c0";

					const bool is_blendadd = (techset.find("_ba0") != std::string::npos);
					const bool is_blend = (techset.find("_ndw") != std::string::npos) ||
						(techset.find("_b0") != std::string::npos) ||
						is_blendadd ||
						(techset.find("_im") != std::string::npos);
					const bool is_atest = (techset.find("_t0") != std::string::npos) && !is_blend;
					const bool has_misv = techset.find("_misv") != std::string::npos;

					if (is_world)
					{
						if (is_blendadd && has_s0)
						{
							return "wc_l_sm_ndw_blendadd_i0c0s0_nop";
						}
						if (is_blend && techset.find("v0") != std::string::npos)
						{
							return techset.find("om0") != std::string::npos ? "wc_l_sm_ndw_blend_i0c0s0o0n0v0p0" : "wc_l_sm_ndw_blend_i0c0s0n0v0p0";
						}
						if (is_blend || is_atest)
						{
							return "wc_l_sm_ndw_blend_" + ch;
						}
						if (has_misv)
						{
							if (has_s0) return "w_l_sm_replace_i0c0s0e0";
							if (has_n0) return "w_l_sm_replace_i0c0n0e0";
							return "w_l_sm_replace_i0c0e0";
						}
						return has_n0 ? "w_l_sm_replace_i0c0s0n0" : "w_l_sm_replace_i0c0s0";
					}

					if (has_misv && !is_blend)
					{
						if (is_atest)
						{
							return (!has_s0 && !has_n0) ? "mo_l_sm_atest_i0c0e0" : "mo_l_sm_atest_i0c0s0n0e0pa0";
						}
						if (has_s0) return "mo_l_sm_replace_i0c0s0n0e0_nocast";
						return "mo_l_sm_replace_i0c0e0";
					}

					if ((techset.starts_with("ml_") || techset.starts_with("mlc_")) && !is_blend)
					{
						return is_atest ? "ml_l_sm_atest_i0c0s0o0n0pa0" : "ml_l_sm_replace_i0c0s0o0n0";
					}
					if ((techset.starts_with("mv_") || techset.starts_with("mvc_")) && !is_blend && !is_atest)
					{
						return "mvo_l_sm_replace_i0c0s0o0n0";
					}

					if (is_blend)
					{
						const bool has_vcol = techset.starts_with("mc_") || techset.starts_with("mce_") || techset.starts_with("mv");
						if (is_blendadd)
						{
							if (has_vcol && has_s0 && !has_n0)
							{
								return "mco_l_sm_ndw_blendadd_i0c0s0";
							}
							if (!has_vcol)
							{
								if (has_s0 && has_n0) return "mo_l_sm_ndw_blendadd_i0c0s0n0";
								if (has_s0) return "mo_l_sm_ndw_blendadd_i0c0s0";
								if (has_n0) return "mo_l_sm_ndw_blendadd_i0c0n0";
								return "mo_l_sm_ndw_blendadd_i0c0";
							}
						}
						return (has_vcol ? "mco_l_sm_ndw_blend_" : "mo_l_sm_ndw_blend_") + ch;
					}
					if (is_atest)
					{
						return "mo_l_sm_atest_" + ch;
					}
					return "mo_l_sm_replace_" + ch;
				}

				std::string get_mapped_techset(const std::string& techset, const bool color_tint, bool* result, const bool force_unlit_effect = false)
				{
					const auto it = mapped_techsets.find(techset);
					if (it != mapped_techsets.end())
					{
						auto tech = it->second.techset[color_tint ? techset_map_type_e::t_color_tint : techset_map_type_e::t_regular];
						return tech.empty() ? it->second.techset[techset_map_type_e::t_regular] : tech;
					}

					if (const auto fallback = fallback_techset(techset, force_unlit_effect); !fallback.empty())
					{
						return fallback;
					}

					*result = false;
					return "2d";
				}

				std::string get_mapped_techset_effect(const std::string& techset, const bool vertlit, bool* result)
				{
					const auto it = mapped_techsets_effect.find(techset);
					if (it != mapped_techsets_effect.end())
					{
						auto tech = it->second.techset[vertlit ? techset_map_type_effect_e::te_vertlit : techset_map_type_effect_e::te_regular];
						return tech.empty() ? it->second.techset[techset_map_type_effect_e::te_regular] : tech;
					}

					*result = false;
					return "2d";
				}

				std::string get_iw7_techset(const std::string& techset, const bool is_effect, const bool color_tint, const bool vertlit, bool* result, const bool force_unlit_effect = false)
				{
					if (is_effect)
					{
						return get_mapped_techset_effect(techset, vertlit, result);
					}
					else
					{
						return get_mapped_techset(techset, color_tint, result, force_unlit_effect);
					}
				}

				struct layer_features
				{
					bool specular;
					bool normal;
					bool reveal;
					bool occlusion;
					bool detail;
					bool packed;
					bool packed_alpha;
				};

				struct layered_techset
				{
					std::string name;
					std::vector<layer_features> layers;
				};

				const std::vector<std::string> packed_layered_world_techsets =
				{
					"w_l_sm_blend_b0c0s0nl0p0_b1c1s1nl1v1p1",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1v1p1",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1pa1_b2c2s2nl2v2p2",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1v1p1_b2c2s2nl2pa2",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1v1p1_b2c2s2nl2v2p2",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1pa1_b2c2s2nl2pa2_b3c3s3nl3v3p3",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1pa1_b2c2s2nl2v2p2_b3c3s3nl3pa3",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1pa1_b2c2s2nl2v2p2_b3c3s3nl3v3p3",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1v1p1_b2c2s2nl2pa2_b3c3s3nl3pa3",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1v1p1_b2c2s2nl2pa2_b3c3s3nl3v3p3",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1v1p1_b2c2s2nl2v2pa2_b3c3s3nl3pa3",
					"w_l_sm_replace_r0c0s0nl0p0_b1c1s1nl1v1p1_b2c2s2nl2v2p2_b3c3s3nl3v3p3",
				};

				// TODO: stock IW7 unpacked layered world techsets, replace with a native port
				const std::vector<std::string> unpacked_layered_world_techsets =
				{
					"w_l_sm_blend_b0c0_b1c1", "w_l_sm_blend_b0c0_b1c1sl1",
					"w_l_sm_blend_b0c0_b1c1sl1ol1", "w_l_sm_blend_b0c0_b1c1sl1vl1",
					"w_l_sm_blend_b0c0nl0_b1c1", "w_l_sm_blend_b0c0nl0_b1c1nl1",
					"w_l_sm_blend_b0c0sl0_b1c1", "w_l_sm_blend_b0c0sl0_b1c1nl1vl1",
					"w_l_sm_blend_b0c0sl0_b1c1sl1", "w_l_sm_blend_b0c0sl0_b1c1sl1nl1",
					"w_l_sm_blend_b0c0sl0_b1c1sl1ol1", "w_l_sm_blend_b0c0sl0_b1c1sl1vl1",
					"w_l_sm_blend_b0c0sl0nl0_b1c1sl1nl1", "w_l_sm_blend_b0c0sl0ol0_b1c1",
					"w_l_sm_blend_b0c0sl0ol0_b1c1nl1", "w_l_sm_blend_b0c0sl0ol0_b1c1sl1",
					"w_l_sm_blend_b0c0sl0ol0_b1c1sl1ol1", "w_l_sm_blend_b0c0sl0ol0_b1c1sl1vl1",
					"w_l_sm_replace_r0c0_b1c1", "w_l_sm_replace_r0c0_b1c1nl1vl1",
					"w_l_sm_replace_r0c0_b1c1sl1", "w_l_sm_replace_r0c0_b1c1sl1nl1vl1",
					"w_l_sm_replace_r0c0_b1c1sl1ol1", "w_l_sm_replace_r0c0_b1c1sl1vl1",
					"w_l_sm_replace_r0c0nl0_b1c1", "w_l_sm_replace_r0c0nl0_b1c1_b2c2",
					"w_l_sm_replace_r0c0nl0_b1c1_b2c2sl2", "w_l_sm_replace_r0c0nl0_b1c1_b2c2sl2ol2",
					"w_l_sm_replace_r0c0nl0_b1c1nl1", "w_l_sm_replace_r0c0nl0_b1c1nl1vl1",
					"w_l_sm_replace_r0c0nl0_b1c1nl1vl1_b2c2nl2", "w_l_sm_replace_r0c0nl0_b1c1sl1",
					"w_l_sm_replace_r0c0nl0_b1c1sl1ol1", "w_l_sm_replace_r0c0nl0_b1c1sl1ol1_b2c2",
					"w_l_sm_replace_r0c0nl0_b1c1sl1ol1_b2c2_b3c3sl3ol3", "w_l_sm_replace_r0c0nl0_b1c1sl1ol1_b2c2sl2ol2",
					"w_l_sm_replace_r0c0nl0_b1c1sl1ol1_b2c2sl2ol2_b3c3sl3ol3", "w_l_sm_replace_r0c0nl0_b1c1sl1vl1",
					"w_l_sm_replace_r0c0sl0_b1c1", "w_l_sm_replace_r0c0sl0_b1c1_b2c2",
					"w_l_sm_replace_r0c0sl0_b1c1_b2c2sl2", "w_l_sm_replace_r0c0sl0_b1c1nl1",
					"w_l_sm_replace_r0c0sl0_b1c1nl1_b2c2nl2", "w_l_sm_replace_r0c0sl0_b1c1nl1vl1",
					"w_l_sm_replace_r0c0sl0_b1c1sl1", "w_l_sm_replace_r0c0sl0_b1c1sl1nl1",
					"w_l_sm_replace_r0c0sl0_b1c1sl1nl1_b2c2nl2vl2", "w_l_sm_replace_r0c0sl0_b1c1sl1nl1vl1",
					"w_l_sm_replace_r0c0sl0_b1c1sl1nl1vl1_b2c2sl2", "w_l_sm_replace_r0c0sl0_b1c1sl1ol1",
					"w_l_sm_replace_r0c0sl0_b1c1sl1ol1_b2c2sl2ol2", "w_l_sm_replace_r0c0sl0_b1c1sl1ol1_b2c2sl2ol2_b3c3sl3ol3",
					"w_l_sm_replace_r0c0sl0_b1c1sl1ol1nl1", "w_l_sm_replace_r0c0sl0_b1c1sl1vl1",
					"w_l_sm_replace_r0c0sl0_b1c1sl1vl1_b2c2", "w_l_sm_replace_r0c0sl0_b1c1sl1vl1ql1",
					"w_l_sm_replace_r0c0sl0nl0_b1c1", "w_l_sm_replace_r0c0sl0nl0_b1c1_b2c2sl2vl2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1nl1", "w_l_sm_replace_r0c0sl0nl0_b1c1nl1_b2c2nl2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1nl1vl1", "w_l_sm_replace_r0c0sl0nl0_b1c1nl1vl1_b2c2sl2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1", "w_l_sm_replace_r0c0sl0nl0_b1c1sl1_b2c2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1_b2c2nl2vl2", "w_l_sm_replace_r0c0sl0nl0_b1c1sl1_b2c2sl2nl2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1nl1", "w_l_sm_replace_r0c0sl0nl0_b1c1sl1nl1_b2c2sl2nl2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1nl1vl1", "w_l_sm_replace_r0c0sl0nl0_b1c1sl1nl1vl1_b2c2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1ol1", "w_l_sm_replace_r0c0sl0nl0_b1c1sl1ol1_b2c2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1ol1_b2c2_b3c3sl3vl3", "w_l_sm_replace_r0c0sl0nl0_b1c1sl1ol1_b2c2sl2",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1ol1_b2c2sl2vl2", "w_l_sm_replace_r0c0sl0nl0_b1c1sl1ol1nl1",
					"w_l_sm_replace_r0c0sl0nl0_b1c1sl1vl1ql1", "w_l_sm_replace_r0c0sl0nl0_b1c1vl1_b2c2nl2",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1_b2c2",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1_b2c2sl2nl2vl2", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1nl1",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1nl1_b2c2sl2nl2vl2", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1_b2c2sl2", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1nl1",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1nl1_b2c2sl2nl2", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1nl1_b2c2sl2nl2_b3c3sl3nl3",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1nl1vl1", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1nl1vl1_b2c2sl2vl2",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1ol1", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1ol1_b2c2",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1ol1_b2c2sl2nl2vl2", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1ol1_b2c2sl2ol2",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1ol1nl1", "w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1vl1",
					"w_l_sm_replace_r0c0sl0nl0ql0_b1c1sl1vl1ql1_b2c2sl2vl2", "w_l_sm_replace_r0c0sl0ol0_b1c1",
					"w_l_sm_replace_r0c0sl0ol0_b1c1_b2c2nl2", "w_l_sm_replace_r0c0sl0ol0_b1c1_b2c2sl2ol2",
					"w_l_sm_replace_r0c0sl0ol0_b1c1nl1", "w_l_sm_replace_r0c0sl0ol0_b1c1nl1vl1",
					"w_l_sm_replace_r0c0sl0ol0_b1c1sl1", "w_l_sm_replace_r0c0sl0ol0_b1c1sl1_b2c2sl2nl2",
					"w_l_sm_replace_r0c0sl0ol0_b1c1sl1nl1", "w_l_sm_replace_r0c0sl0ol0_b1c1sl1ol1",
					"w_l_sm_replace_r0c0sl0ol0_b1c1sl1ol1_b2c2nl2vl2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1_b2c2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1_b2c2sl2",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1_b2c2sl2ol2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1_b2c2sl2vl2",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1nl1", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1nl1_b2c2nl2",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1nl1vl1", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2_b3c3sl3", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2nl2",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2ol2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2ol2_b3c3",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2ol2_b3c3sl3ol3", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2ol2_b3c3sl3vl3",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1_b2c2sl2vl2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1nl1",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1nl1_b2c2sl2nl2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1nl1vl1",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1nl1vl1_b2c2sl2vl2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1_b2c2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1_b2c2_b3c3sl3",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1_b2c2sl2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1_b2c2sl2_b3c3sl3vl3",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1_b2c2sl2ol2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1_b2c2sl2ol2_b3c3sl3",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1_b2c2sl2vl2", "w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1ol1nl1",
					"w_l_sm_replace_r0c0sl0ol0nl0_b1c1sl1vl1", "w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1",
					"w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1_b2c2", "w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1_b2c2_b3c3",
					"w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1nl1", "w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1",
					"w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1_b2c2sl2", "w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1nl1",
					"w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1nl1_b2c2", "w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1nl1_b2c2sl2nl2",
					"w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1nl1_b2c2sl2nl2_b3c3", "w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1ol1",
					"w_l_sm_replace_r0c0sl0ol0nl0ql0_b1c1sl1ol1nl1vl1ql1", "w_l_sm_replace_r0c0sl0ql0_b1c1",
					"w_l_sm_replace_r0c0sl0ql0_b1c1sl1ol1", "w_l_sm_replace_r0c0sl0ql0_b1c1sl1ol1_b2c2sl2ol2",
					"w_l_sm_replace_r0c0sl0ql0_b1c1sl1vl1",
				};

				std::optional<std::vector<std::string>> split_layer_tokens(const std::string_view group)
				{
					std::vector<std::string> tokens;
					std::string token;
					for (const auto c : group)
					{
						if (c >= 'a' && c <= 'z')
						{
							token.push_back(c);
						}
						else if (c >= '0' && c <= '9' && !token.empty())
						{
							tokens.push_back(token);
							token.clear();
						}
						else
						{
							return {};
						}
					}

					if (!token.empty() || tokens.empty())
					{
						return {};
					}

					return tokens;
				}

				std::optional<std::pair<bool, std::vector<layer_features>>> parse_layers(const std::string& techset, const std::size_t max_layers)
				{
					const auto groups = utils::string::split(techset, '_');
					const auto base = std::find_if(groups.begin(), groups.end(), [](const std::string& group)
					{
						return group.starts_with("r0") || group.starts_with("b0");
					});

					std::vector<layer_features> layers;
					for (auto group = base; group != groups.end() && layers.size() < max_layers; ++group)
					{
						const auto tokens = split_layer_tokens(*group);
						if (!tokens || (group != base && !group->starts_with('b')))
						{
							break;
						}

						auto& layer = layers.emplace_back();
						for (const auto& token : *tokens)
						{
							layer.specular |= token == "s" || token == "sl" || token == "sd" || token == "sld";
							layer.normal |= token == "n" || token == "nl" || token == "nal" || token == "nbl";
							layer.reveal |= token == "v" || token == "vl";
							layer.occlusion |= token == "ol" || token == "o";
							layer.detail |= token == "ql";
							layer.packed |= token == "p" || token == "pa";
							layer.packed_alpha |= token == "pa";
						}
					}

					if (layers.size() < 2)
					{
						return {};
					}

					return std::make_pair(base->starts_with('b'), layers);
				}

				float score_layers(const std::vector<layer_features>& source, const std::vector<layer_features>& target)
				{
					auto score = 0.0f;
					for (auto i = 0u; i < source.size(); i++)
					{
						const auto& from = source[i];
						const auto& to = target[i];
						score -= from.reveal != to.reveal ? 6.0f : 0.0f;
						score -= from.normal && !to.normal ? 4.0f : 0.0f;
						score -= from.specular && !to.specular ? 4.0f : 0.0f;
						score -= !from.normal && to.normal ? 1.0f : 0.0f;
						score -= !from.specular && to.specular ? 1.0f : 0.0f;
						score -= to.occlusion ? 0.25f : 0.0f;
						score -= to.detail ? 1.0f : 0.0f;
					}

					return score;
				}

				std::optional<layered_techset> find_layered_world_techset(const std::string& techset)
				{
					if (!techset.starts_with("l_sm_"))
					{
						return {};
					}

					const auto source = parse_layers(techset, 4);
					if (!source || source->second[0].reveal)
					{
						return {};
					}

					std::optional<layered_techset> best;
					auto best_score = 0.0f;
					const bool needs_reveal = std::any_of(source->second.begin() + 1, source->second.end(),
						[](const layer_features& l) { return l.reveal; });
					if (needs_reveal)
					{
						for (const auto& name : packed_layered_world_techsets)
						{
							const auto target = parse_layers(name, 4);
							if (!target || target->first != source->first || target->second.size() != source->second.size())
							{
								continue;
							}

							const auto score = score_layers(source->second, target->second);
							if (!best || score > best_score)
							{
								best = layered_techset{name, target->second};
								best_score = score;
							}
						}
						if (best)
						{
							return best;
						}
					}
					for (const auto& name : unpacked_layered_world_techsets)
					{
						const auto target = parse_layers(name, 4);
						if (!target || target->first != source->first || target->second.size() != source->second.size())
						{
							continue;
						}

						const auto score = score_layers(source->second, target->second);
						if (!best || score > best_score)
						{
							best = layered_techset{name, target->second};
							best_score = score;
						}
					}

					return best;
				}

				const float* find_constant(const Material* asset, const unsigned int hash)
				{
					for (auto i = 0; i < asset->constantCount; i++)
					{
						if (asset->constantTable[i].nameHash == hash)
						{
							return asset->constantTable[i].literal;
						}
					}

					return nullptr;
				}

				const MaterialTextureDef* find_texture(const Material* asset, const unsigned int hash)
				{
					for (auto i = 0; i < asset->textureCount; i++)
					{
						if (asset->textureTable[i].nameHash == hash && asset->textureTable[i].u.image && asset->textureTable[i].u.image->name)
						{
							return &asset->textureTable[i];
						}
					}

					return nullptr;
				}

				bool is_legacy_specular_material(const Material* asset, const std::string_view techset)
				{
					return techset.find("lmpb") == std::string_view::npos && !find_texture(asset, 3447584578u);
				}

				float get_env_map_min(const Material* asset)
				{
					const auto* env_parms = find_constant(asset, 1033475292u);
					return env_parms ? std::clamp(env_parms[0], 0.0f, 1.0f) : 0.04f;
				}

				float get_h1_reveal_sharpness(const Material* asset, const std::size_t layer)
				{
					const std::array<unsigned int, 4> reveal_hashes{2355617493u, 425965892u, 425965895u, 425965894u};
					const auto* literal = find_constant(asset, reveal_hashes[layer]);
					return literal && literal[0] > 0.0f ? literal[0] : 4.0f;
				}

				float get_reveal_sharpness(const float h1_sharpness)
				{
					const auto midpoint = std::sqrt((0.5f + 0.5f / h1_sharpness) * 0.5f);
					return 1.0f / (4.0f * midpoint * h1_sharpness * (std::sqrt(midpoint) + std::sqrt(1.0f - midpoint)));
				}

				ordered_json get_layered_constant_table(const Material* asset, const layered_techset& techset)
				{
					const std::array<unsigned int, 4> color_tint_hashes{3054254906u, 2006164043u, 2006164040u, 2006164041u};
					const std::array<unsigned int, 4> reflection_hashes{3344177073u, 2983661024u, 2983661027u, 2983661026u};
					const std::array<unsigned int, 4> reveal_hashes{2355617493u, 425965892u, 425965895u, 425965894u};
					const std::array<unsigned int, 2> detail_hashes{148072969u, 591440664u};
					const std::array<const char*, 4> color_tint_names{"colorTint", "colorTint1", "colorTint2", "colorTint3"};

					ordered_json table = json::array();
					const auto add = [&](const char* name, const unsigned int hash, const std::array<float, 4>& literal)
					{
						ordered_json constant;
						constant["name"] = name;
						constant["nameHash"] = hash;
						constant["literal"] = literal;
						table.push_back(constant);
					};
					const auto source_literal = [&](const unsigned int hash, const std::array<float, 4>& fallback)
					{
						const auto* literal = find_constant(asset, hash);
						return literal ? std::array<float, 4>{literal[0], literal[1], literal[2], literal[3]} : fallback;
					};

					for (auto i = 0u; i < techset.layers.size(); i++)
					{
						const auto& layer = techset.layers[i];
						add(color_tint_names[i], color_tint_hashes[i], source_literal(color_tint_hashes[i], {1.0f, 1.0f, 1.0f, 1.0f}));
						if (layer.specular)
						{
							add("reflectionRa", reflection_hashes[i], source_literal(reflection_hashes[i], {8096.0f, 0.0f, 0.0f, 0.0f}));
						}
						if (layer.reveal)
						{
							if (layer.packed)
							{
								add("revealParams", reveal_hashes[i], {get_reveal_sharpness(get_h1_reveal_sharpness(asset, i)), 0.5f, 0.0f, 0.0f});
							}
							else
							{
								add("revealParams", reveal_hashes[i], {get_reveal_sharpness(get_h1_reveal_sharpness(asset, i)), 0.0f, 0.0f, 0.0f});
							}
						}
						if (layer.detail && i < detail_hashes.size())
						{
							add(i ? "detailScale1" : "detailScale", detail_hashes[i], source_literal(detail_hashes[i], {1.0f, 1.0f, 0.0f, 0.0f}));
						}
					}

					std::sort(table.begin(), table.end(), [](const ordered_json& a, const ordered_json& b)
					{
						return a["nameHash"].get<std::size_t>() < b["nameHash"].get<std::size_t>();
					});

					return table;
				}

				ordered_json get_layered_texture_table(const Material* asset, const layered_techset& techset)
				{
					const std::array<unsigned int, 4> color_hashes{2695565377u, 3054311504u, 3054311507u, 3054311506u};
					const std::array<unsigned int, 4> normal_hashes{1507003663u, 2486480606u, 2486480605u, 2486480604u};
					const std::array<unsigned int, 4> specular_hashes{887934131u, 3532022562u, 3532022561u, 3532022560u};
					const std::array<unsigned int, 4> reveal_hashes{886589909u, 3487663172u, 3487663175u, 3487663174u};
					const std::array<unsigned int, 4> occlusion_hashes{2771134132u, 1253113093u, 1253113094u, 1253113095u};
					const std::array<unsigned int, 2> detail_hashes{3948059469u, 1436943580u};
					const std::array<unsigned int, 4> h1_occ_hashes{1610742065u, 1614880608u, 1614880611u, 1614880610u};

					ordered_json table = json::array();
					const auto add = [&](const unsigned int hash, const unsigned char semantic, const char first, const std::size_t layer, const std::string& image)
					{
						const auto* source = find_texture(asset, hash);
						ordered_json texture;
						texture["image"] = image;
						texture["semantic"] = semantic;
						texture["samplerState"] = source ? source->samplerState : 19;
						texture["lastCharacter"] = layer ? '0' + static_cast<int>(layer) : static_cast<int>('p');
						texture["firstCharacter"] = static_cast<int>(first);
						texture["typeHash"] = hash;
						table.push_back(texture);
					};
					const auto source_image = [&](const unsigned int hash, const char* fallback) -> std::string
					{
						const auto* source = find_texture(asset, hash);
						return source ? source->u.image->name : fallback;
					};

					if (techset.layers[0].occlusion && !techset.layers[0].packed)
					{
						add(occlusion_hashes[0], zonetool::iw7::TS_SPECULAR_OCCLUSION_MAP, 's', 0, source_image(h1_occ_hashes[0], "$white"));
					}
					const MaterialTextureDef* inherited_occ = nullptr;
					for (auto i = 0u; i < techset.layers.size(); i++)
					{
						if (i < h1_occ_hashes.size())
						{
							if (const auto* layer_occ = find_texture(asset, h1_occ_hashes[i]))
							{
								inherited_occ = layer_occ;
							}
						}
						const auto& layer = techset.layers[i];
						if (layer.packed)
						{
							const auto* col = find_texture(asset, color_hashes[i]);
							const auto* nml = find_texture(asset, normal_hashes[i]);
							const auto* spec = find_texture(asset, specular_hashes[i]);
							const auto* occ = inherited_occ;
							const auto packed = gfximage::dump_packed(col ? col->u.image : nullptr, nml ? nml->u.image : nullptr,
								spec ? spec->u.image : nullptr, occ ? occ->u.image : nullptr);
							add(color_hashes[i], zonetool::iw7::TS_COLOR_SPECULAR_MAP, 'c', i, packed ? packed->color_specular : source_image(color_hashes[i], "$white"));
							add(normal_hashes[i], zonetool::iw7::TS_NORMAL_OCCLUSSION_GLOSS_MAP, 'n', i, packed ? packed->normal_gloss : "$identitynormalmap");
							if (layer.reveal)
							{
								const auto* reveal = find_texture(asset, reveal_hashes[i]);
								add(occlusion_hashes[i], zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP, 's', i, reveal
									? gfximage::dump_packed_reveal(col ? col->u.image : nullptr, reveal->u.image, get_h1_reveal_sharpness(asset, i))
									: (packed ? packed->alpha : "$white"));
							}
							else if (layer.packed_alpha)
							{
								add(occlusion_hashes[i], zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP, 's', i,
									packed ? packed->alpha : "$white");
							}
							continue;
						}
						add(color_hashes[i], zonetool::iw7::TS_COLOR_MAP, 'c', i, source_image(color_hashes[i], "$white"));
						add(normal_hashes[i], zonetool::iw7::TS_NORMAL_MAP, 'n', i, layer.normal ? source_image(normal_hashes[i], "$identitynormalmap") : "$identitynormalmap");
						if (layer.specular)
						{
							const auto* spec = find_texture(asset, specular_hashes[i]);
							const auto spec_name = spec && asset->techniqueSet && asset->techniqueSet->name && is_legacy_specular_material(asset, source_techset_name(asset))
								? gfximage::dump_legacy_specular(spec->u.image, get_env_map_min(asset))
								: source_image(specular_hashes[i], "$zero");
							add(specular_hashes[i], zonetool::iw7::TS_SPECULAR_MAP, 's', i, spec_name);
						}
						if (layer.reveal)
						{
							const auto* reveal = find_texture(asset, reveal_hashes[i]);
							add(reveal_hashes[i], zonetool::iw7::TS_COLOR_MAP, 'r', i, reveal
								? gfximage::dump_reveal(reveal->u.image, get_h1_reveal_sharpness(asset, i)) : "$white");
						}
						if (layer.occlusion && i)
						{
							add(occlusion_hashes[i], zonetool::iw7::TS_SPECULAR_OCCLUSION_MAP, 's', i, i < h1_occ_hashes.size() ? source_image(h1_occ_hashes[i], "$white") : "$white");
						}
						if (layer.detail && i < detail_hashes.size())
						{
							add(detail_hashes[i], zonetool::iw7::TS_NORMAL_MAP, 'd', i, "$identitynormalmap");
						}
					}

					std::sort(table.begin(), table.end(), [](const ordered_json& a, const ordered_json& b)
					{
						return a["typeHash"].get<std::size_t>() < b["typeHash"].get<std::size_t>();
					});

					return table;
				}

				ordered_json get_effect_constant_table(const Material* asset, const std::string& techset)
				{
					ordered_json table = json::array();
					const auto add = [&](const char* name, const unsigned int hash, const std::array<float, 4>& literal)
					{
						ordered_json constant;
						constant["name"] = name;
						constant["nameHash"] = hash;
						constant["literal"] = literal;
						table.push_back(constant);
					};
					const auto source_literal = [&](const unsigned int hash, const std::array<float, 4>& fallback)
					{
						const auto* literal = find_constant(asset, hash);
						return literal ? std::array<float, 4>{literal[0], literal[1], literal[2], literal[3]} : fallback;
					};
					const auto has = [&](const char* feature)
					{
						return techset.find(feature) != std::string::npos;
					};

					if (techset.starts_with("eq_distortion_"))
					{
						add("distortionSc", 4084951315u, source_literal(4084951315u, {1.0f, 1.0f, 0.0f, 0.0f}));
						return table;
					}

					add("colorTint", 3054254906u, source_literal(3054254906u, {1.0f, 1.0f, 1.0f, 1.0f}));
					if (techset.starts_with("particle_cloud_"))
					{
						return table;
					}

					add("textureAtlas", 1128936273u, {static_cast<float>(asset->info.textureAtlasColumnCount),
						static_cast<float>(asset->info.textureAtlasRowCount), 1.0f, 1.0f});
					if (has("_zfeather"))
					{
						const auto feather = source_literal(1300144692u, {0.1f, 10.0f, 0.0f, 0.0f});
						add("featherParms", 1300144692u, {feather[0], feather[1], feather[1], 0.0f});
					}
					if (has("_eyeoffset"))
					{
						add("eyeOffsetPar", 135446697u, source_literal(135446697u, {0.0f, 0.0f, 0.0f, 0.0f}));
					}
					if (has("_tab"))
					{
						add("atlasBlendPa", 1921794295u, source_literal(1921794295u, {0.0f, 0.0f, 0.0f, 0.0f}));
					}
					if (has("_falloff"))
					{
						add("falloffBegin", 1023779314u, source_literal(1023779314u, {1.0f, 1.0f, 1.0f, 1.0f}));
						add("falloffEndCo", 1797105402u, source_literal(1797105402u, {0.5f, 0.5f, 0.5f, 0.5f}));
						add("falloffParms", 3185466613u, source_literal(3185466613u, {0.0f, 0.0f, 0.0f, 0.0f}));
					}
					if (has("_uvd"))
					{
						add("uvDistortPar", 730571196u, source_literal(730571196u, {0.0f, 0.0f, 1.0f, 1.0f}));
						add("uvDistortPar", 2634012942u, source_literal(2634012942u, {0.0f, 0.0f, 0.0f, 0.0f}));
					}
					if (has("_ua"))
					{
						add("uvAnimParms", 1894494101u, source_literal(1894494101u, {0.0f, 0.0f, 0.0f, 0.0f}));
					}

					std::sort(table.begin(), table.end(), [](const ordered_json& a, const ordered_json& b)
					{
						return a["nameHash"].get<std::size_t>() < b["nameHash"].get<std::size_t>();
					});

					return table;
				}

				bool is_glass_def_material(const char* name)
				{
					auto found = false;
					db_enum_assets(ASSET_TYPE_FXWORLD, [&](void* header)
					{
						const auto* world = static_cast<FxWorld*>(header);
						for (auto i = 0u; i < world->glassSys.defCount && !found; i++)
						{
							const auto& def = world->glassSys.defs[i];
							found = (def.material && !std::strcmp(def.material->name, name))
								|| (def.materialShattered && !std::strcmp(def.materialShattered->name, name));
						}
					});
					return found;
				}

				std::uint8_t convert_sortkey(const std::uint8_t sort_key)
				{
					if (mapped_sort_keys.find(sort_key) != mapped_sort_keys.end())
					{
						return mapped_sort_keys[sort_key];
					}

					ZONETOOL_FATAL("Unknown sort key: %d", sort_key);
					return sort_key;
				}

				std::uint8_t convert_camera_region(const std::uint8_t camera_region)
				{
					if (mapped_camera_regions.find(camera_region) != mapped_camera_regions.end())
					{
						return mapped_camera_regions[camera_region];
					}

					ZONETOOL_FATAL("Unknown camera region: %d", camera_region);
					return camera_region;
				}

				std::uint8_t convert_material_type(const std::uint8_t material_type)
				{
					if (mapped_material_types.find(material_type) != mapped_material_types.end())
					{
						return mapped_material_types[material_type];
					}

					ZONETOOL_FATAL("Unknown material type: %d", material_type);
					return material_type;
				}
			}

#define MATERIAL_DUMP_STRING(entry) \
	matdata[#entry] = std::string(asset->entry);

#define MATERIAL_DUMP(entry) \
	matdata[#entry] = asset->entry;

#define MATERIAL_DUMP_INFO(entry) \
	matdata[#entry] = asset->info.entry;

			void dump_json(zonetool::h1::Material* asset, const bool force_unlit_effect = false, const char* name_override = nullptr)
			{
				const char* out_name = name_override ? name_override : asset->name;
				auto c_name = clean_name(out_name);

				const auto path = "materials\\"s + c_name + ".json"s;
				auto file = zonetool::filesystem::file(path);

				ordered_json matdata;

				matdata["name"] = std::string(out_name);

				std::string techset;
				std::string iw7_techset;
				std::optional<layered_techset> layered;
				std::optional<gfximage::packed_images> packed_images_opt;
				bool is_packed_pa0 = false;
				bool is_packed_v0p0 = false;
				bool is_packed_p0 = false;
				bool is_native_ocean = false;
				if (asset->techniqueSet)
				{
					techset = source_techset_name(asset);
					bool result = true;
					iw7_techset = get_iw7_techset(techset, false, true, false, &result, force_unlit_effect);
					if (!result)
					{
						ZONETOOL_ERROR("Not dumping material \"%s\" : Unknown techset \"%s\"", asset->name, techset.c_str());
						return;
					}

					layered = find_layered_world_techset(techset);
					if (layered)
					{
						iw7_techset = layered->name;
					}

					if (iw7_techset.starts_with("mo_") && is_glass_def_material(asset->name))
					{
						iw7_techset = "m_" + iw7_techset.substr(3); // glass pieces have no self-vis data
					}

					if (iw7_techset.find("_unlit_") != std::string::npos && iw7_techset.find("_ct") == std::string::npos)
					{
						bool wants_ct = techset.find("_ct") != std::string::npos;
						for (unsigned char i = 0; i < asset->constantCount && !wants_ct; i++)
						{
							const auto h = asset->constantTable[i].nameHash;
							if (h == 3379990750u && asset->constantTable[i].literal[0] > 0.0f
								&& std::fabs(asset->constantTable[i].literal[0] - 1.0f) > 1e-3f)
							{
								wants_ct = true;
							}
							else if (h == 3054254906u)
							{
								const auto* lit = asset->constantTable[i].literal;
								if (std::fabs(lit[0] - 1.0f) > 1e-3f || std::fabs(lit[1] - 1.0f) > 1e-3f || std::fabs(lit[2] - 1.0f) > 1e-3f)
								{
									wants_ct = true;
								}
							}
						}

						if (wants_ct)
						{
							const bool has_src_ua = techset.find("_ua") != std::string::npos;
							if (iw7_techset == "wc_unlit_replace_lin")
							{
								iw7_techset = "wc_unlit_replace_lin_ct";
							}
							else if (iw7_techset == "wc_unlit_atest_lin")
							{
								iw7_techset = "wc_unlit_atest_lin_ct";
							}
							else if (iw7_techset == "wc_unlit_add_lin_ndw")
							{
								iw7_techset = has_src_ua ? "wc_unlit_add_lin_ct_ndw_ua" : "wc_unlit_add_lin_ct_ndw";
							}
							else if (iw7_techset == "wc_unlit_blend_lin_ndw")
							{
								iw7_techset = has_src_ua ? "wc_unlit_blend_lin_ct_ndw_ua" : "wc_unlit_blend_lin_ct_ndw";
							}
							else if (iw7_techset == "mo_unlit_replace_lin")
							{
								const bool has_vcol = techset.starts_with("mc_") || techset.starts_with("mvc_") || techset.starts_with("mlc_");
								iw7_techset = has_vcol ? "mco_unlit_replace_lin_ct" : "mo_unlit_replace_lin_ct";
							}
							else if (iw7_techset == "mo_unlit_add_lin_ndw")
							{
								iw7_techset = "mo_unlit_add_lin_ct_ndw";
							}
							else if (iw7_techset == "mo_unlit_blend_lin_ndw")
							{
								iw7_techset = "mo_unlit_blend_lin_ct_ndw";
							}
						}
					}

					if (iw7_techset == "wc_h1_ocean")
					{
						const auto native_name = techset::native_ocean_techset_name(techset);
						is_native_ocean = techset::dump_native_ocean_techset(asset->techniqueSet, native_name);
						if (is_native_ocean)
						{
							iw7_techset = native_name;
						}
					}

					const bool is_effect_ts = iw7_techset.starts_with("eq_") || iw7_techset.starts_with("particle_cloud_");
					const bool is_ocean_ts = is_native_ocean || iw7_techset == "wc_h1_ocean" || iw7_techset == "wc_h1_ocean_foam";
					is_packed_pa0 = !layered && !is_ocean_ts && !is_effect_ts && iw7_techset.find("pa0") != std::string::npos;
					is_packed_v0p0 = !layered && !is_ocean_ts && !is_effect_ts && iw7_techset.find("v0p0") != std::string::npos;
					is_packed_p0 = !layered && !is_ocean_ts && !is_effect_ts && !is_packed_pa0 && !is_packed_v0p0 && iw7_techset.find("p0") != std::string::npos;
					const bool wants_packed = techset.find("_reactivemotion_t0") != std::string::npos || is_packed_pa0 || is_packed_v0p0 || is_packed_p0;

					if (wants_packed)
					{
						const auto* color = find_texture(asset, 2695565377u);
						const auto* normal = find_texture(asset, 1507003663u);
						const auto* specular = find_texture(asset, 887934131u);
						const auto* occlusion = find_texture(asset, 1610742065u);
						packed_images_opt = gfximage::dump_packed(color ? color->u.image : nullptr, normal ? normal->u.image : nullptr,
							specular ? specular->u.image : nullptr, occlusion ? occlusion->u.image : nullptr);
						if (packed_images_opt && techset.find("_reactivemotion_t0") != std::string::npos)
						{
							iw7_techset = "mo_l_sm_reactivemotion_atest_i0c0s0n0pa0"; // TODO: stock IW7 techset, replace with a native port
							is_packed_pa0 = true;
						}
					}

					matdata["techniqueSet->name"] = iw7_techset;
					matdata["techniqueSet->og_name"] = techset;
					if (!is_native_ocean)
					{
						techset::use_stock_techset(iw7_techset);
					}
				}

				auto sort_key = convert_sortkey(asset->info.sortKey);
				auto camera_region = convert_camera_region(asset->cameraRegion);
				const bool is_shadowcaster = (iw7_techset == "m_shadowcaster" || iw7_techset == "w_shadowcaster");
				const bool is_custom_ocean = is_native_ocean || iw7_techset == "wc_h1_ocean" || iw7_techset == "wc_h1_ocean_foam";
				const bool is_ocean = !is_custom_ocean && (techset.starts_with("wc_ocean_") || techset.starts_with("wc_water")
					|| techset.starts_with("mc_ocean_") || techset.starts_with("mc_water"));
				if (is_custom_ocean && !is_native_ocean)
				{
					techset::dump_ocean_techsets();
					camera_region = 0;
					sort_key = 2;
				}
				else if (is_shadowcaster)
				{
					camera_region = 11;
				}
				else if (is_ocean)
				{
					camera_region = 0;
					sort_key = 2;
				}
				else if (iw7_techset.find("wc_l_sm_ndw_blend_") != std::string::npos)
				{
					if (camera_region == 0)
					{
						camera_region = 3;
						if (sort_key < 10)
						{
							sort_key = 24;
						}
					}
				}
				else if (iw7_techset.starts_with("eq_distortion_"))
				{
					sort_key = 36;
				}
				else if (iw7_techset.starts_with("particle_cloud_"))
				{
					sort_key = 30;
				}

				const bool is_effect = iw7_techset.starts_with("eq_") || iw7_techset.starts_with("particle_cloud_");

				auto material_type = convert_material_type(asset->materialType);
				if (iw7_techset == "2d") material_type = MaterialType_::MTL_TYPE_DEFAULT;
				else if (iw7_techset.starts_with("w_")) material_type = MaterialType_::MTL_TYPE_WORLD;
				else if (iw7_techset.starts_with("wc_")) material_type = MaterialType_::MTL_TYPE_WORLD_VERTCOL;
				else if (iw7_techset.starts_with("m_")) material_type = MaterialType_::MTL_TYPE_MODEL;
				else if (iw7_techset.starts_with("ml_")) material_type = MaterialType_::MTL_TYPE_MODEL_LMAP;
				else if (iw7_techset.starts_with("mo_")) material_type = MaterialType_::MTL_TYPE_MODEL_SELFVIS;
				else if (iw7_techset.starts_with("mvo_")) material_type = MaterialType_::MTL_TYPE_MODEL_VERTLIT_SELFVIS;
				else if (iw7_techset.starts_with("mco_")) material_type = MaterialType_::MTL_TYPE_MODEL_VERTCOL_SELFVIS;
				else if (iw7_techset.starts_with("eq_")) material_type = MaterialType_::MTL_TYPE_EFFECT_QUAD;
				else if (iw7_techset.starts_with("particle_cloud_")) material_type = MaterialType_::MTL_TYPE_EFFECT_LMAP;

				matdata["gameFlags"] = asset->info.gameFlags; // convert
				matdata["unkFlags"] = 0; // h1 has no unkFlags
				matdata["sortKey"] = sort_key;
				matdata["renderFlags"] = is_effect && !iw7_techset.starts_with("eq_distortion_") ? 1 : asset->info.renderFlags;

				matdata["textureAtlasRowCount"] = asset->info.textureAtlasRowCount;
				matdata["textureAtlasColumnCount"] = asset->info.textureAtlasColumnCount;
				matdata["textureAtlasFrameBlend"] = asset->info.textureAtlasFrameBlend;
				matdata["textureAtlasAsArray"] = asset->info.textureAtlasAsArray;

				matdata["surfaceTypeBits"] = asset->info.surfaceTypeBits; // convert
				// hashIndex;

				matdata["stateFlags"] = asset->stateFlags; // same

				matdata["cameraRegion"] = camera_region;
				matdata["materialType"] = material_type;
				matdata["assetFlags"] = asset->assetFlags;

				const bool is_lit_techset = iw7_techset.find("_l_sm_") != std::string::npos;
				const bool is_unlit_techset = iw7_techset.starts_with("unlit_") || iw7_techset.find("_unlit_") != std::string::npos;
				const bool has_detail_map = iw7_techset.find("d0") != std::string::npos;
				const bool has_falloff = iw7_techset.find("falloff") != std::string::npos;
				const bool has_ua = iw7_techset.find("_ua") != std::string::npos;
				const bool has_flag = iw7_techset.find("_flag") != std::string::npos;
				const bool has_reveal = [&]
				{
					for (auto position = iw7_techset.find("v0"); position != std::string::npos; position = iw7_techset.find("v0", position + 1))
					{
						if (!position || iw7_techset[position - 1] != 'w')
						{
							return true;
						}
					}

					return false;
				}();

				const bool is_unlit_ct_techset = is_unlit_techset && iw7_techset.find("_ct") != std::string::npos;
				float unlit_hdr_scale = 1.0f;
				if (is_unlit_ct_techset)
				{
					for (unsigned char i = 0; i < asset->constantCount; i++)
					{
						if (asset->constantTable[i].nameHash == 3379990750u && asset->constantTable[i].literal[0] > 0.0f)
						{
							unlit_hdr_scale = asset->constantTable[i].literal[0];
							break;
						}
					}
				}

				ordered_json constant_table = json::array();
				std::vector<std::pair<std::uint32_t, std::array<float, 4>>> ocean_constants;
				for (int i = 0; i < asset->constantCount && techset != "2d" && !is_shadowcaster; i++)
				{
					ordered_json table;
					std::string constant_name = asset->constantTable[i].name;
					const auto constant_hash = asset->constantTable[i].nameHash;

					if (constant_name.size() > 12)
					{
						constant_name.resize(12);
					}

					const bool keep_lit = constant_name == "colorTint"
						|| (has_detail_map && constant_name == "detailScale")
						|| (has_reveal && constant_name == "revealParams")
						|| (has_flag && constant_name.starts_with("flag"));
					if (is_custom_ocean)
					{
						static constexpr std::array<std::uint32_t, 17> ocean_hashes{
							105790181u, 1033475292u, 1053693182u, 1069609438u,
							1192193178u, 1192193179u, 1668524960u, 1668524961u,
							2639530239u, 2748500635u, 2855173199u, 3044320614u,
							3346571058u, 3348684887u, 3379990750u, 3654906817u,
							3754247760u,
						};
						if (!std::ranges::binary_search(ocean_hashes, constant_hash))
						{
							continue;
						}
					}
					else if (constant_hash == 1033475292
						|| (is_lit_techset && !keep_lit)
						|| (is_unlit_ct_techset && constant_hash == 3379990750u)
						|| (is_unlit_techset && !has_falloff && (constant_name == "falloffBegin" || constant_name == "falloffEndCo" || constant_name == "falloffParms"))
						|| (is_unlit_techset && !has_ua && constant_name == "uvAnimParms")
						|| (is_unlit_techset && (constant_name == "revealParams" || constant_name == "displacement" || constant_name == "detailScale" || constant_name.starts_with("envMapParms"))))
					{
						continue;
					}

					table["name"] = constant_name.data();
					table["nameHash"] = constant_hash;

					nlohmann::json literal_entry;

					if (is_packed_v0p0 && constant_hash == 2355617493u)
					{
						const auto s = get_reveal_sharpness(get_h1_reveal_sharpness(asset, 0));
						literal_entry[0] = s;
						literal_entry[1] = 0.5f;
						literal_entry[2] = 0.0f;
						literal_entry[3] = 0.0f;
					}
					else if (is_unlit_ct_techset && constant_hash == 3054254906u)
					{
						literal_entry[0] = asset->constantTable[i].literal[0] * unlit_hdr_scale;
						literal_entry[1] = asset->constantTable[i].literal[1] * unlit_hdr_scale;
						literal_entry[2] = asset->constantTable[i].literal[2] * unlit_hdr_scale;
						literal_entry[3] = asset->constantTable[i].literal[3];
					}
					else
					{
						literal_entry[0] = asset->constantTable[i].literal[0];
						literal_entry[1] = asset->constantTable[i].literal[1];
						literal_entry[2] = asset->constantTable[i].literal[2];
						literal_entry[3] = asset->constantTable[i].literal[3];
					}

					table["literal"] = literal_entry;

					constant_table[constant_table.size()] = table;
					if (is_custom_ocean)
					{
						ocean_constants.emplace_back(constant_hash, std::array<float, 4>{
							asset->constantTable[i].literal[0], asset->constantTable[i].literal[1],
							asset->constantTable[i].literal[2], asset->constantTable[i].literal[3]});
					}
				}

				std::sort(constant_table.begin(), constant_table.end(),
					[](const ordered_json& a, const ordered_json& b)
					{
						return a["nameHash"].get<std::size_t>() < b["nameHash"].get<std::size_t>();
					});

#define CONSTANT_TABLE_ADD_IF_NOT_FOUND(CONST_NAME, CONST_HASH, LITERAL_1, LITERAL_2, LITERAL_3, LITERAL_4) \
				{ \
				bool has_const = false; \
				std::size_t insert_position = constant_table.size(); \
				for (std::size_t i = 0; i < constant_table.size(); i++) \
				{ \
					if (constant_table[i]["nameHash"].get<std::size_t>() == CONST_HASH) \
					{ \
						has_const = true; \
						break; \
					} \
					if (constant_table[i]["nameHash"].get<std::size_t>() > CONST_HASH) \
					{ \
						insert_position = i; \
						break; \
					} \
				} \
				if (!has_const) \
				{ \
					ordered_json table; \
					table["name"] = CONST_NAME; \
					table["nameHash"] = CONST_HASH; \
					nlohmann::json literal_entry; \
					literal_entry[0] = LITERAL_1; \
					literal_entry[1] = LITERAL_2; \
					literal_entry[2] = LITERAL_3; \
					literal_entry[3] = LITERAL_4; \
					table["literal"] = literal_entry; \
					constant_table.insert(constant_table.begin() + insert_position, table); \
				} \
				}

				if (!is_shadowcaster && !is_custom_ocean)
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("colorTint", 3054254906, unlit_hdr_scale, unlit_hdr_scale, unlit_hdr_scale, 1.0f);
				}
				if (iw7_techset == "w_shadowcaster")
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("uvScale", 3809220315u, 1.0f, 1.0f, 0.0f, 0.0f);
				}

				if (!is_custom_ocean && iw7_techset.find("s0") != std::string::npos)
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("reflectionRa", 3344177073u, 8096.0f, 0.0f, 0.0f, 0.0f);
				}
				if (!is_custom_ocean && iw7_techset.find("e0") != std::string::npos)
				{
					float emissive_scale = 1.0f;
					for (unsigned char i = 0; i < asset->constantCount; i++)
					{
						if (asset->constantTable[i].nameHash == 2025487071u)
						{
							emissive_scale = asset->constantTable[i].literal[0];
							break;
						}
					}
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("emissiveParm", 3944623239u, emissive_scale, 0.0f, 0.0f, 0.0f);
				}
				if (is_packed_v0p0)
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("revealParams", 2355617493u,
						get_reveal_sharpness(get_h1_reveal_sharpness(asset, 0)), 0.5f, 0.0f, 0.0f);
				}
				if (iw7_techset.find("_lin") != std::string::npos)
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("textureAtlas", 1128936273u,
						static_cast<float>(asset->info.textureAtlasColumnCount), static_cast<float>(asset->info.textureAtlasRowCount), 1.0f, 1.0f);
				}
				if (iw7_techset.find("wv1") != std::string::npos)
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("flagWave1Par", 3390076645u, 0.0f, 0.0f, 0.0f, 0.0f);
				}
				if (iw7_techset.find("wv2") != std::string::npos)
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("flagWave2Par", 3279639942u, 0.0f, 0.0f, 0.0f, 0.0f);
				}
				if (iw7_techset.find("ssvsc") != std::string::npos)
				{
					CONSTANT_TABLE_ADD_IF_NOT_FOUND("ssvscParms", 2882456914u, 0.0f, 0.0f, 0.0f, 0.0f);
				}
				if (is_custom_ocean)
				{
					constexpr std::array<std::pair<const char*, std::uint32_t>, 17> ocean_defaults{{
						{"oceanUVAnimP", 105790181u}, {"envMapParms", 1033475292u}, {"oceanSpecPar", 1053693182u},
						{"oceanFoamPar", 1069609438u}, {"oceanUVAnimP", 1192193178u}, {"oceanUVAnimP", 1192193179u},
						{"oceanUVAnimP", 1668524960u}, {"oceanUVAnimP", 1668524961u}, {"oceanAmplitu", 2639530239u},
						{"oceanSeconda", 2748500635u}, {"oceanMiscPar", 2855173199u}, {"oceanImageSi", 3044320614u},
						{"oceanVtxDisp", 3346571058u}, {"oceanImageSi", 3348684887u}, {"hdrColorParm", 3379990750u},
						{"oceanImageSi", 3654906817u}, {"oceanFoamWei", 3754247760u},
					}};
					for (const auto& [oname, ohash] : ocean_defaults)
					{
						CONSTANT_TABLE_ADD_IF_NOT_FOUND(oname, ohash, 0.0f, 0.0f, 0.0f, 0.0f);
						if (std::ranges::none_of(ocean_constants, [&](const auto& e) { return e.first == ohash; }))
						{
							ocean_constants.emplace_back(ohash, std::array<float, 4>{0.0f, 0.0f, 0.0f, 0.0f});
						}
					}
				}

				matdata["constantTable"] = constant_table;

				if (is_custom_ocean)
				{
					std::ranges::sort(ocean_constants, {}, [](const auto& entry) { return entry.first; });
					if (is_native_ocean)
					{
						techset::dump_native_ocean_material_data(asset, iw7_techset, c_name, ocean_constants);
					}
					else
					{
						techset::dump_ocean_material_data(iw7_techset, c_name, ocean_constants);
					}
				}

				if (iw7_techset == "w_sky" || iw7_techset == "m_shadowcaster")
					matdata["constantTable"] = nullptr;

				ordered_json material_images = json::array();
				std::string ocean_normal_image;
				const auto* detail_texture = !layered && !packed_images_opt && !has_detail_map && techset.find("r0c0d0") != std::string::npos
					? find_texture(asset, 3948059469u) : nullptr;
				const auto* detail_base = detail_texture ? find_texture(asset, 2695565377u) : nullptr;
				const auto detail_color = detail_base
					? gfximage::dump_detail_color(detail_base->u.image, detail_texture->u.image, !techset.starts_with("w"))
					: std::string{};
				if (packed_images_opt)
				{
					const auto add_packed = [&](const std::string& image_name, const unsigned char semantic, const char first, const unsigned int hash)
					{
						ordered_json image;
						image["image"] = image_name;
						image["semantic"] = semantic;
						image["samplerState"] = 19;
						image["lastCharacter"] = 'p';
						image["firstCharacter"] = first;
						image["typeHash"] = hash;
						material_images.push_back(image);
					};

					add_packed(packed_images_opt->normal_gloss, zonetool::iw7::TS_NORMAL_OCCLUSSION_GLOSS_MAP, 'n', 1507003663u);
					add_packed(packed_images_opt->color_specular, zonetool::iw7::TS_COLOR_SPECULAR_MAP, 'c', 2695565377u);
					if (is_packed_pa0)
					{
						add_packed(packed_images_opt->alpha, zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP, 's', 2771134132u);
					}
					else if (is_packed_v0p0)
					{
						const auto* col = find_texture(asset, 2695565377u);
						const auto* reveal = find_texture(asset, 886589909u);
						add_packed(reveal
							? gfximage::dump_packed_reveal(col ? col->u.image : nullptr, reveal->u.image, get_h1_reveal_sharpness(asset, 0))
							: "$white",
							zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP, 's', 2771134132u);
					}
					if (iw7_techset.find("e0") != std::string::npos)
					{
						if (const auto* ems = find_texture(asset, 878789447u); ems && ems->u.image && ems->u.image->name)
						{
							add_packed(ems->u.image->name, zonetool::iw7::TS_COLOR_MAP, 'e', 878789447u);
						}
					}
				}

				for (auto i = 0; i < asset->textureCount && !is_shadowcaster && !packed_images_opt; i++)
				{
					if (asset->textureTable[i].nameHash == 3447584578) // ~envbrdflut_ggx_16-rg
					{
						continue;
					}
					if (!layered && !is_custom_ocean && asset->textureTable[i].nameEnd >= '1' && asset->textureTable[i].nameEnd <= '7')
					{
						continue;
					}
					if (!detail_color.empty() && asset->textureTable[i].nameHash == 3948059469u)
					{
						continue;
					}
					if (!layered && !is_custom_ocean && !is_ocean)
					{
						const auto th = asset->textureTable[i].nameHash;
						if (th == 1610742065u && iw7_techset.find("o0") == std::string::npos)
						{
							continue;
						}
						if (th == 3948059469u && !iw7_techset.starts_with("laser") && iw7_techset.find("q0") == std::string::npos && iw7_techset.find("ql0") == std::string::npos)
						{
							continue;
						}
						if ((th == 567242324u || th == 1416455623u || th == 1660022931u) && iw7_techset.find("x0") == std::string::npos)
						{
							continue;
						}
						if (th == 887934131u && iw7_techset.find("s0") == std::string::npos && iw7_techset.find("sl0") == std::string::npos)
						{
							continue;
						}
						if (th == 1507003663u && iw7_techset.find("n0") == std::string::npos && iw7_techset.find("nl0") == std::string::npos)
						{
							continue;
						}
						if (th == 886589909u && iw7_techset.find("v0") == std::string::npos && iw7_techset.find("vl0") == std::string::npos)
						{
							continue;
						}
						if (asset->textureTable[i].semantic == 17 && iw7_techset.find("e0") == std::string::npos && iw7_techset.find("em") == std::string::npos)
						{
							continue;
						}
					}
					if (is_custom_ocean)
					{
						const auto th = asset->textureTable[i].nameHash;
						const bool keep_ocean_tex = th == 2100898151u || th == 2289643064u || th == 2360956214u || th == 2695565377u
							|| (iw7_techset == "wc_h1_ocean_foam" && th == 3231078207u);
						if (!keep_ocean_tex)
						{
							continue;
						}
					}
					else if (is_ocean)
					{
						if (asset->textureTable[i].nameHash == 2289643064u && asset->textureTable[i].u.image && asset->textureTable[i].u.image->name)
						{
							ocean_normal_image = asset->textureTable[i].u.image->name;
						}
						if (asset->textureTable[i].nameHash != 2695565377u && asset->textureTable[i].nameHash != 1507003663u && asset->textureTable[i].nameHash != 887934131u)
						{
							continue;
						}
					}

					ordered_json image;
					if (!detail_color.empty() && asset->textureTable[i].nameHash == 2695565377u)
					{
						image["image"] = detail_color;
					}
					else if (is_lit_techset && !is_custom_ocean && !is_ocean && asset->textureTable[i].nameHash == 887934131u
						&& asset->textureTable[i].u.image && asset->textureTable[i].u.image->name
						&& is_legacy_specular_material(asset, techset))
					{
						image["image"] = gfximage::dump_legacy_specular(asset->textureTable[i].u.image, get_env_map_min(asset));
					}
					else if (asset->textureTable[i].u.image && asset->textureTable[i].u.image->name)
					{
						image["image"] = asset->textureTable[i].u.image->name;
					}
					else
					{
						ZONETOOL_WARNING("material %s has an empty image, assigning default...", asset->name);
						image["image"] = "default";
					}

					if (is_lit_techset && !is_custom_ocean && !packed_images_opt && iw7_techset.find("o0") != std::string::npos && asset->textureTable[i].nameHash == 1610742065u)
					{
						image["semantic"] = 9;
						image["samplerState"] = 19;
						image["lastCharacter"] = 'p';
						image["firstCharacter"] = 's';
						image["typeHash"] = 2771134132u;
					}
					else
					{
						image["semantic"] = static_cast<unsigned char>(gfximage::convert_semantic(asset->textureTable[i].semantic));
						image["samplerState"] = asset->textureTable[i].samplerState;
						image["lastCharacter"] = asset->textureTable[i].nameEnd;
						image["firstCharacter"] = asset->textureTable[i].nameStart;
						image["typeHash"] = asset->textureTable[i].nameHash;
					}

					// add image data to material
					material_images.push_back(image);
				}

				std::sort(material_images.begin(), material_images.end(),
					[](const ordered_json& a, const ordered_json& b)
					{
						return a["typeHash"].get<std::size_t>() < b["typeHash"].get<std::size_t>();
					});

#define IMAGE_ADD_IF_NOT_FOUND(IMAGE, SEMANTIC, SAMPLER_STATE, LAST_CHARACTER, FIRST_CHARACTER, HASH) \
				{ \
				bool has_image = false; \
				std::size_t insert_position = material_images.size(); \
				for (std::size_t i = 0; i < material_images.size(); i++) \
				{ \
					if (material_images[i]["typeHash"].get<std::size_t>() == HASH) \
					{ \
						has_image = true; \
						break; \
					} \
					if (material_images[i]["typeHash"].get<std::size_t>() > HASH) \
					{ \
						insert_position = i; \
						break; \
					} \
				} \
				if (!has_image) \
				{ \
					ordered_json image; \
					image["image"] = IMAGE; \
					image["semantic"] = SEMANTIC; \
					image["samplerState"] = SAMPLER_STATE; \
					image["lastCharacter"] = LAST_CHARACTER; \
					image["firstCharacter"] = FIRST_CHARACTER; \
					image["typeHash"] = HASH; \
					material_images.insert(material_images.begin() + insert_position, image); \
				} \
				}

				if (!is_shadowcaster && !packed_images_opt && has_reveal)
				{
					IMAGE_ADD_IF_NOT_FOUND("$identitynormalmap", 16, 19, 112, 115, 2771134132);
				}
				if (!is_shadowcaster && !packed_images_opt && iw7_techset.find("pa0") != std::string::npos)
				{
					IMAGE_ADD_IF_NOT_FOUND("$identitynormalmap", 16, 20, 112, 115, 2771134132);
				}
				if (is_ocean)
				{
					IMAGE_ADD_IF_NOT_FOUND("$white", 2, 19, 112, 99, 2695565377u);
					IMAGE_ADD_IF_NOT_FOUND(ocean_normal_image.empty() ? "$identitynormalmap" : ocean_normal_image.c_str(), 5, 1, 112, 110, 1507003663u);
					IMAGE_ADD_IF_NOT_FOUND("$gray", 8, 19, 112, 115, 887934131u);
				}
				else if (is_custom_ocean)
				{
					IMAGE_ADD_IF_NOT_FOUND("$identitynormalmap", 5, 19, 112, 111, 2289643064u);
				}
				else if (is_lit_techset && !is_custom_ocean)
				{
					IMAGE_ADD_IF_NOT_FOUND("$white", 2, 19, 112, 99, 2695565377u);
					IMAGE_ADD_IF_NOT_FOUND("$identitynormalmap", 5, 1, 112, 110, 1507003663u);
					if (iw7_techset.find("s0") != std::string::npos && !packed_images_opt)
					{
						IMAGE_ADD_IF_NOT_FOUND("$zero", 8, 19, 112, 115, 887934131u);
					}
					if (iw7_techset.find("o0") != std::string::npos && !packed_images_opt)
					{
						IMAGE_ADD_IF_NOT_FOUND("$white", 9, 19, 112, 115, 2771134132u);
					}
					if (iw7_techset.find("e0") != std::string::npos)
					{
						IMAGE_ADD_IF_NOT_FOUND("$black", zonetool::iw7::TS_COLOR_MAP, 19, 112, 101, 878789447u);
					}
				}
				else if (iw7_techset == "2d" || is_unlit_techset || iw7_techset.starts_with("eq_effect_") || iw7_techset.starts_with("w_tools_"))
				{
					IMAGE_ADD_IF_NOT_FOUND("$white", 2, 19, 112, 99, 2695565377u);
				}
				if (is_shadowcaster)
				{
					IMAGE_ADD_IF_NOT_FOUND("shadow", 2, 19, 112, 99, 2695565377u);
				}

				std::sort(material_images.begin(), material_images.end(),
					[](const ordered_json& a, const ordered_json& b)
					{
						return a["typeHash"].get<std::size_t>() < b["typeHash"].get<std::size_t>();
					});

				matdata["textureTable"] = material_images;

				if (layered)
				{
					matdata["constantTable"] = get_layered_constant_table(asset, *layered);
					matdata["textureTable"] = get_layered_texture_table(asset, *layered);
				}
				else if (is_effect || iw7_techset.starts_with("mo_effect_"))
				{
					matdata["constantTable"] = get_effect_constant_table(asset, iw7_techset);
				}

				ordered_json sub_materials = json::array();
				const auto sub_count = layered ? asset->layerCount : std::min<unsigned char>(asset->layerCount, 1);
				for (auto i = 0; i < sub_count; i++)
				{
					if (asset->subMaterials && asset->subMaterials[i])
					{
						sub_materials.push_back(asset->subMaterials[i]);
					}
				}
				matdata["subMaterials"] = sub_materials;

				auto str = matdata.dump(4, ' ', true, nlohmann::detail::error_handler_t::replace);

				matdata.clear();

				file.open("wb");
				file.write(str);
				file.close();
			}

			zonetool::iw7::Material* convert(zonetool::h1::Material* asset, utils::memory::allocator& allocator)
			{
				auto techset_name = std::string(asset->name);

				const auto new_asset = allocator.allocate<zonetool::iw7::Material>();

				REINTERPRET_CAST_SAFE(name);

				new_asset->info.gameFlags = asset->info.gameFlags;
				new_asset->info.unkFlags = 0;
				new_asset->info.sortKey = convert_sortkey(asset->info.sortKey);
				new_asset->info.textureAtlasRowCount = asset->info.textureAtlasRowCount;
				new_asset->info.textureAtlasColumnCount = asset->info.textureAtlasColumnCount;
				new_asset->info.textureAtlasFrameBlend = asset->info.textureAtlasFrameBlend;
				new_asset->info.textureAtlasAsArray = asset->info.textureAtlasAsArray;
				new_asset->info.renderFlags = asset->info.renderFlags;
				COPY_VALUE_CAST(info.drawSurf);
				COPY_VALUE_CAST(info.surfaceTypeBits);
				new_asset->info.hashIndex = asset->info.hashIndex;

				if (techset_name == "2d")
				{
					new_asset->info.renderFlags |= 0x1;
				}

				std::memset(new_asset->stateBitsEntry, 0xFF, zonetool::iw7::MaterialTechniqueType::TECHNIQUE_COUNT);
				for (auto i = 0; i < zonetool::h1::MaterialTechniqueType::TECHNIQUE_COUNT; i++)
				{
					if (converter::iw7::techset::technique_index_map.contains(i))
					{
						new_asset->stateBitsEntry[converter::iw7::techset::technique_index_map[i]] = asset->stateBitsEntry[i];
					}
				}

				new_asset->textureCount = asset->textureCount;
				new_asset->constantCount = asset->constantCount;
				new_asset->stateBitsCount = asset->stateBitsCount;
				new_asset->stateFlags = asset->stateFlags;
				new_asset->cameraRegion = convert_camera_region(asset->cameraRegion);
				new_asset->materialType = convert_material_type(asset->materialType);
				new_asset->layerCount = asset->layerCount;
				new_asset->assetFlags = asset->assetFlags;

				new_asset->techniqueSet = allocator.manual_allocate<zonetool::iw7::MaterialTechniqueSet>(sizeof(char*));
				new_asset->techniqueSet->name = allocator.duplicate_string(game::add_source_postfix(asset->techniqueSet->name, game::h1));
				
				new_asset->textureTable = allocator.allocate_array<zonetool::iw7::MaterialTextureDef>(new_asset->textureCount);
				for (auto i = 0; i < new_asset->textureCount; i++)
				{
					new_asset->textureTable[i].nameHash = asset->textureTable[i].nameHash;
					new_asset->textureTable[i].nameStart = asset->textureTable[i].nameStart;
					new_asset->textureTable[i].nameEnd = asset->textureTable[i].nameEnd;
					new_asset->textureTable[i].samplerState = asset->textureTable[i].samplerState;
					new_asset->textureTable[i].semantic = static_cast<unsigned char>(gfximage::convert_semantic(asset->textureTable[i].semantic));
					new_asset->textureTable[i].image = allocator.allocate<zonetool::iw7::GfxImage>();
					new_asset->textureTable[i].image->name = asset->textureTable[i].u.image->name;
				}

				REINTERPRET_CAST_SAFE(constantTable);
				
				new_asset->stateBitsTable = allocator.allocate_array<zonetool::iw7::GfxStateBits>(new_asset->stateBitsCount);
				for (auto i = 0; i < new_asset->stateBitsCount; i++)
				{
					new_asset->stateBitsTable[i].loadBits[0] = asset->stateBitsTable[i].loadBits[0];
					new_asset->stateBitsTable[i].loadBits[1] = asset->stateBitsTable[i].loadBits[1];
					new_asset->stateBitsTable[i].loadBits[2] = asset->stateBitsTable[i].loadBits[3];

					new_asset->stateBitsTable[i].loadBits[3] = asset->stateBitsTable[i].loadBits[4];
					new_asset->stateBitsTable[i].loadBits[4] = asset->stateBitsTable[i].loadBits[5];

					new_asset->stateBitsTable[i].depthStencilState[0] = asset->stateBitsTable[i].depthStencilState[0]; // ?
					new_asset->stateBitsTable[i].depthStencilState[1] = asset->stateBitsTable[i].depthStencilState[0]; // ?
					new_asset->stateBitsTable[i].depthStencilState[2] = asset->stateBitsTable[i].depthStencilState[0];
					new_asset->stateBitsTable[i].depthStencilState[3] = asset->stateBitsTable[i].depthStencilState[1];
					new_asset->stateBitsTable[i].depthStencilState[4] = asset->stateBitsTable[i].depthStencilState[2];
					new_asset->stateBitsTable[i].depthStencilState[5] = asset->stateBitsTable[i].depthStencilState[3]; // ?
					new_asset->stateBitsTable[i].depthStencilState[6] = asset->stateBitsTable[i].depthStencilState[7]; // ?
					new_asset->stateBitsTable[i].depthStencilState[7] = asset->stateBitsTable[i].depthStencilState[8]; // ?
					new_asset->stateBitsTable[i].depthStencilState[8] = asset->stateBitsTable[i].depthStencilState[9]; // ?
					new_asset->stateBitsTable[i].depthStencilState[9] = asset->stateBitsTable[i].depthStencilState[0]; // ??
					new_asset->stateBitsTable[i].depthStencilState[10] = new_asset->stateBitsTable[i].depthStencilState[0];
					new_asset->stateBitsTable[i].depthStencilState[11] = new_asset->stateBitsTable[i].depthStencilState[1];
					new_asset->stateBitsTable[i].depthStencilState[12] = new_asset->stateBitsTable[i].depthStencilState[2];
					new_asset->stateBitsTable[i].depthStencilState[13] = new_asset->stateBitsTable[i].depthStencilState[3];//

					//std::memcpy(new_asset->stateBitsTable[i].loadBits, asset->stateBitsTable[i].loadBits, sizeof(int[6])); // convert needed?
					//std::memcpy(new_asset->stateBitsTable[i].depthStencilState, asset->stateBitsTable[i].depthStencilState, sizeof(char[10])); // maybe wrong
					new_asset->stateBitsTable[i].zone = asset->stateBitsTable[i].zone;
					new_asset->stateBitsTable[i].blendState = asset->stateBitsTable[i].blendState;
					new_asset->stateBitsTable[i].rasterizerState = asset->stateBitsTable[i].rasterizerState;
				}

				new_asset->constantBufferIndex = allocator.allocate_array<unsigned char>(zonetool::iw7::MaterialTechniqueType::TECHNIQUE_COUNT);
				std::memset(new_asset->constantBufferIndex, 0xFF, zonetool::iw7::MaterialTechniqueType::TECHNIQUE_COUNT);
				for (auto i = 0; i < zonetool::h1::MaterialTechniqueType::TECHNIQUE_COUNT; i++)
				{
					if (converter::iw7::techset::technique_index_map.contains(i))
					{
						new_asset->constantBufferIndex[converter::iw7::techset::technique_index_map[i]] = asset->constantBufferIndex[i];
					}
				}

				REINTERPRET_CAST_SAFE(constantBufferTable);
				new_asset->constantBufferCount = asset->constantBufferCount;

				REINTERPRET_CAST_SAFE(subMaterials);

				return new_asset;
			}

			std::optional<layered_vld_info> get_layered_world_vld_info(const zonetool::h1::Material* asset)
			{
				if (!asset || !asset->techniqueSet || !asset->techniqueSet->name)
				{
					return {};
				}

				const auto layered = find_layered_world_techset(std::string(source_techset_name(asset)));
				if (!layered)
				{
					return {};
				}

				layered_vld_info info{};
				info.layer_count = static_cast<std::uint8_t>(layered->layers.size());
				for (const auto& layer : layered->layers)
				{
					if (layer.normal)
					{
						info.normal_count++;
					}
				}
				return info;
			}

			void dump(zonetool::h1::Material* asset, const bool force_unlit_effect, const char* name_override)
			{
				dump_json(asset, force_unlit_effect, name_override);
			}

			void dump(zonetool::h1::Material* asset)
			{
				dump_json(asset, false, nullptr);

				//utils::memory::allocator allocator;
				//const auto converted_asset = convert(asset, allocator);
				//zonetool::iw7::material::dump(converted_asset);
			}
		}
	}
}
