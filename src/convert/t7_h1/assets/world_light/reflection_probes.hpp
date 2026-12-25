#pragma once

#include "../gfxworld.hpp"
#include "light_scene.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	struct probe_source
	{
		unsigned int volume;
		unsigned int index; // 0: global probe of the sun volume
		const GfxReflectionProbe* probe;
	};

	class probe_lookup
	{
	public:
		probe_lookup(const map_source& source, const light_scene& scene);

		const std::vector<probe_source>& probes() const;
		std::vector<std::pair<unsigned int, unsigned int>> sources_of(unsigned char probe) const; // sun volume, T7 probe
		unsigned char find(const vector3& position) const;
		bool reaches(unsigned char probe, const vector3& position) const;

	private:
		void sort_by_rank();

		const GfxWorld* world_;
		const light_scene& scene_;
		std::vector<probe_source> probes_;
		std::map<std::pair<unsigned int, unsigned int>, unsigned char> index_of_; // sun volume, T7 probe
	};

	namespace reflection_probes
	{
		void build(gfxworld::world_build& build, const light_scene& scene, const probe_lookup& lookup);
	}
}
