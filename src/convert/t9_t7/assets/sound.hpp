#pragma once

namespace zonetool::t9::converter::t7::sound
{
	std::string add_alias(XHash hash, bool looping = false, const std::string& user = {});
	bool add_alias(const std::string& name); // keeps the name, false when Cold War has no such alias
	void dump(const std::vector<const SndBank*>& banks, const EntityList* entities, const TriggerList* triggers, const Glasses* glasses, const std::string& map_name);
}
