#pragma once

namespace zonetool::t9::converter::t7::spline
{
	struct vertex
	{
		std::array<float, 3> position;
		std::array<float, 3> normal;
		std::array<float, 3> tangent;
	};

	const GfxWorldSplineModel* find_model(const GfxWorld* world, std::uint32_t index);
	const GfxWorldSplineModel* find_decal_model(const GfxWorld* world, std::uint32_t index);

	class deformer
	{
	public:
		deformer(const GfxWorld* world, const GfxWorldSplineModel* entry);

		explicit operator bool() const
		{
			return this->nodes != nullptr;
		}

		vertex apply(const vertex& source) const;

	private:
		const GfxWorldSplineModel* model = nullptr;
		const GfxWorldSplineNode* nodes = nullptr;
		std::vector<std::vector<float>> distances;
	};
}
