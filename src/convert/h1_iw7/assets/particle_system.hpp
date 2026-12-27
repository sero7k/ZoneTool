#pragma once

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace particle_system
		{
			enum class size_channel
			{
				none,
				width,
				height,
				scale,
			};

			struct emitter_build
			{
				const FxElemDef* elem;
				utils::memory::allocator* allocator;
				unsigned int system_flags;
				std::uint64_t state_flags;
				unsigned int emitter_flags;
				unsigned short test_module_count;
				bool ray_cast;
				std::vector<zonetool::iw7::ParticleModuleDef> modules;
			};

			std::string asset_name(const std::string& effect_name);
			std::string port_createfx(const std::string& fx_source, const std::string& createfx_source);
			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator);
			void dump(FxEffectDef* asset);
			void mark_dumped_model(const char* name);
			void mark_dumped_surfs(const char* name);
			void mark_dumped_material(const char* name);
			void mark_dumped_image(const char* name);
			void require_model(const char* name);
			void require_surfs(const char* name);
			void require_material(const char* name);
			void require_image(const char* name);
			void set_sky_intensity(float sky_intensity);
			void finish();
			void clear();
		}
	}
}
