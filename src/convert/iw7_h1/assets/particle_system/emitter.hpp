#pragma once

namespace zonetool::iw7::converter::h1::particle_system
{
	struct emitter_source
	{
		const ParticleEmitterDef* emitter;
		const ParticleStateDef* state;
		std::unordered_map<int, const ParticleModuleTypeDef*> modules;

		template <typename T>
		const T* find(const ParticleModuleType type, T ParticleModuleTypeDef::* data) const
		{
			const auto module = this->modules.find(type);
			return module != this->modules.end() ? &(module->second->*data) : nullptr;
		}
	};

	struct sample_range
	{
		float base;
		float amplitude;
	};

	emitter_source read_emitter(const ParticleEmitterDef* emitter);
	float curve_value(const ParticleCurveDef& curve, float time);
	sample_range curve_range(const ParticleCurveDef& first, const ParticleCurveDef& second, unsigned int flags, float time);
	void add_curve_times(std::vector<float>& times, std::span<const ParticleCurveDef> curves);
	int find_interval_count(const std::vector<float>& times);
}
