#pragma once

namespace zonetool::iw8::converter::iw9::fxworld
{
	zonetool::iw9::FxWorld* convert(FxWorld* asset, utils::memory::allocator& allocator);
	void dump(FxWorld* asset);
	void dump(FxWorldTransientZone* asset);
}
