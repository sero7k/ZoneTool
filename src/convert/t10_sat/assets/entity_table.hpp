#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::entity_table
{
	target::MapEntsEntityTable convert(const MapEntsEntityTable& source, utils::memory::allocator& allocator);
}
