#pragma once

namespace zonetool::iw7::converter::h1::sound_zones
{
	class table_builder
	{
	public:
		explicit table_builder(const SndBank& bank);

		void add_zone(const ZoneDef& zone, const std::string& name);
		std::string csv() const;

	private:
		using rows = std::vector<std::vector<std::string>>;

		std::string add_filter(const ZoneDef& zone);
		std::string add_reverb(const ZoneDef& zone);
		std::string add_ambience(const ZoneDef& zone);

		const SndBank& bank_;
		const ReverbDef* default_reverb_{};
		std::unordered_set<std::string> names_;
		rows zones_;
		rows filters_;
		rows reverbs_;
		rows components_;
		rows ambiences_;
	};

	std::optional<std::string> find(const std::string& name);
	bool has_map_zone();
	void dump();
}
