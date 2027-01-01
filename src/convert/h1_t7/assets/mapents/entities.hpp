#pragma once
#include "../../include.hpp"

namespace zonetool::h1::converter::t7::mapents
{
	using vector = std::array<float, 3>;

	class entity
	{
	public:
		entity() = default;
		entity(std::initializer_list<std::pair<std::string, std::string>> keys);

		const std::string& get(std::string_view key) const; // empty without the key
		bool is(std::string_view key, std::string_view value) const;
		void set(const std::string& key, const std::string& value);
		void erase(std::string_view key);
		vector get_vector(std::string_view key) const;
		std::string make_text() const;

	private:
		std::vector<std::pair<std::string, std::string>> keys_;
	};

	std::string make_text(const vector& value);
	float get_distance(const vector& a, const vector& b);
	std::vector<entity> read_entities(const MapEnts* asset);
}
