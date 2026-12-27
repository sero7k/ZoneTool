#include <std_include.hpp>

#include "../include.hpp"
#include "spline.hpp"

namespace zonetool::t9::converter::t7::spline
{
	namespace
	{
		using vector = std::array<float, 3>;

		const auto curve_steps = 64u;

		vector scale(const vector& a, const float value)
		{
			return {a[0] * value, a[1] * value, a[2] * value};
		}

		vector add(const vector& a, const vector& b)
		{
			return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
		}

		float dot(const vector& a, const vector& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		vector cross(const vector& a, const vector& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		vector normalize(const vector& a)
		{
			const auto length = std::sqrt(dot(a, a));
			return length > 0.0f ? scale(a, 1.0f / length) : a;
		}

		vector rotate_to_world(const GfxWorldSplineNode& node, const vector& local)
		{
			vector result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				result[axis] = local[0] * node.nodeToWorld[0][axis] + local[1] * node.nodeToWorld[1][axis] + local[2] * node.nodeToWorld[2][axis];
			}

			return result;
		}

		vector get_position(const GfxWorldSplineNode& node, const float t)
		{
			vector local{};
			for (auto axis = 0; axis < 3; axis++)
			{
				local[axis] = node.curve[0][axis] + t * (node.curve[1][axis] + t * (node.curve[2][axis] + t * node.curve[3][axis]));
			}

			return add(rotate_to_world(node, local), {node.origin[0], node.origin[1], node.origin[2]});
		}

		vector get_direction(const GfxWorldSplineNode& node, const float t)
		{
			vector local{};
			for (auto axis = 0; axis < 3; axis++)
			{
				local[axis] = node.curve[1][axis] + t * (2.0f * node.curve[2][axis] + t * 3.0f * node.curve[3][axis]);
			}

			return normalize(rotate_to_world(node, local));
		}

		std::array<vector, 3> get_model_axes(const std::uint32_t axis) // along the spline, left, up
		{
			switch (axis)
			{
			case GFX_SPLINE_MODEL_AXIS_NEGATIVE_X:
				return {{{-1.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
			case GFX_SPLINE_MODEL_AXIS_Y:
				return {{{0.0f, 1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
			case GFX_SPLINE_MODEL_AXIS_NEGATIVE_Y:
				return {{{0.0f, -1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
			case GFX_SPLINE_MODEL_AXIS_Z:
				return {{{0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}}};
			case GFX_SPLINE_MODEL_AXIS_NEGATIVE_Z:
				return {{{0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}}};
			default:
				return {{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
			}
		}
	}

	const GfxWorldSplineModel* find_model(const GfxWorld* world, const std::uint32_t index)
	{
		const auto* models = world->draw.buffers[GFX_WORLD_BUFFER_SPLINE_MODELS];
		return models && models->data && models->stride == sizeof(GfxWorldSplineModel) && index < models->count
			? reinterpret_cast<const GfxWorldSplineModel*>(models->data) + index : nullptr;
	}

	const GfxWorldSplineModel* find_decal_model(const GfxWorld* world, const std::uint32_t index)
	{
		const auto* models = world->draw.buffers[GFX_WORLD_BUFFER_SPLINE_DECALS];
		return models && models->data && models->stride == sizeof(GfxWorldSplineDecalModel) && index < models->count
			? &(reinterpret_cast<const GfxWorldSplineDecalModel*>(models->data) + index)->model : nullptr;
	}

	deformer::deformer(const GfxWorld* world, const GfxWorldSplineModel* entry)
	{
		const auto* spline_nodes = world->draw.buffers[GFX_WORLD_BUFFER_SPLINE_NODES];
		if (!entry || !spline_nodes || !spline_nodes->data || spline_nodes->stride != sizeof(GfxWorldSplineNode) || entry->firstNode >= entry->endNode
			|| entry->endNode > spline_nodes->count || entry->length <= 0.0f)
		{
			return;
		}

		this->model = entry;
		this->nodes = reinterpret_cast<const GfxWorldSplineNode*>(spline_nodes->data) + entry->firstNode;
		for (auto i = 0u; i < entry->endNode - entry->firstNode; i++)
		{
			auto& steps = this->distances.emplace_back(1, 0.0f);
			auto previous = get_position(this->nodes[i], 0.0f);
			for (auto step = 1u; step <= curve_steps; step++)
			{
				const auto position = get_position(this->nodes[i], static_cast<float>(step) / curve_steps);
				const auto delta = add(position, scale(previous, -1.0f));
				steps.emplace_back(steps.back() + std::sqrt(dot(delta, delta)));
				previous = position;
			}
		}
	}

	vertex deformer::apply(const vertex& source) const
	{
		const auto axes = get_model_axes(this->model->axis);
		const auto scaled = scale(source.position, this->model->scale);
		const auto distance = this->model->distance + (dot(scaled, axes[0]) - this->model->start) * this->model->curveLength / this->model->length;

		auto index = 0u;
		while (index + 1 < this->distances.size() && distance > this->nodes[index + 1].distance)
		{
			index++;
		}

		const auto& node = this->nodes[index];
		const auto& steps = this->distances[index];
		const auto fraction = node.length > 0.0f ? (distance - node.distance) / node.length : 0.0f;
		const auto inside = std::clamp(fraction, 0.0f, 1.0f);
		const auto target_distance = inside * steps.back();
		const auto next = std::clamp<std::size_t>(std::ranges::upper_bound(steps, target_distance) - steps.begin(), 1, steps.size() - 1);
		const auto step_length = steps[next] - steps[next - 1];
		const auto t = (static_cast<float>(next - 1) + (step_length > 0.0f ? (target_distance - steps[next - 1]) / step_length : 0.0f)) / curve_steps;

		const auto forward = get_direction(node, t);
		const vector node_left{node.nodeToWorld[1][0], node.nodeToWorld[1][1], node.nodeToWorld[1][2]};
		const auto upright = std::abs(forward[2]) > 0.98f ? add(node_left, scale(forward, -dot(node_left, forward))) : cross({0.0f, 0.0f, 1.0f}, forward);
		const auto level_left = normalize(upright);
		const auto level_up = cross(forward, level_left);
		const auto roll = node.roll[0] + t * (node.roll[1] + t * (node.roll[2] + t * node.roll[3]));
		const auto left = add(scale(level_left, std::cos(roll)), scale(level_up, -std::sin(roll)));
		const auto up = add(scale(level_left, std::sin(roll)), scale(level_up, std::cos(roll)));

		const auto turn = [&](const vector& value)
		{
			return add(add(scale(forward, dot(value, axes[0])), scale(left, dot(value, axes[1]))), scale(up, dot(value, axes[2])));
		};

		const auto offset = add(scale(left, dot(scaled, axes[1]) + this->model->leftOffset), scale(up, dot(scaled, axes[2]) + this->model->upOffset));
		const auto overshoot = scale(forward, (fraction - inside) * node.length);
		return {add(add(get_position(node, t), overshoot), offset), normalize(turn(source.normal)), normalize(turn(source.tangent))};
	}
}
