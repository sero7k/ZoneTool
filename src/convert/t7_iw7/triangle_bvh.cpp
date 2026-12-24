#include <std_include.hpp>
#include "triangle_bvh.hpp"
#include "parallel.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace
		{
			constexpr std::uint32_t leaf_triangles = 4;
			constexpr std::uint32_t bins = 16;
			constexpr std::uint32_t subtree_triangles = 1u << 17;
		}

		triangle_bvh::triangle_bvh(std::vector<float> triangles)
			: tri_count_(triangles.size() / 9)
		{
			const auto count = static_cast<std::uint32_t>(tri_count_);
			if (!count)
			{
				return;
			}

			std::vector<std::uint32_t> order(count);
			std::vector<float> centre(static_cast<std::size_t>(count) * 3);
			std::vector<float> box(static_cast<std::size_t>(count) * 6);
			for (auto i = 0u; i < count; i++)
			{
				order[i] = i;
				const auto* t = &triangles[static_cast<std::size_t>(i) * 9];
				for (auto k = 0; k < 3; k++)
				{
					const auto lo = std::min({ t[k], t[3 + k], t[6 + k] });
					const auto hi = std::max({ t[k], t[3 + k], t[6 + k] });
					box[i * 6 + k] = lo;
					box[i * 6 + 3 + k] = hi;
					centre[i * 3 + k] = (lo + hi) * 0.5f;
				}
			}

			struct task
			{
				std::uint32_t node, first, count, depth;
			};
			const auto build = [&](std::vector<node>& nodes, const task& root, std::vector<task>* subtrees)
			{
				std::vector<task> stack{ root };
				while (!stack.empty())
				{
					const auto [index, first, n, depth] = stack.back();
					stack.pop_back();
					if (depth > max_depth)
					{
						throw std::runtime_error("triangle bvh: the tree grew deeper than its traversal stack");
					}
					if (subtrees && n <= subtree_triangles)
					{
						subtrees->push_back({ index, first, n, depth });
						continue;
					}

					float lo[3] = { FLT_MAX, FLT_MAX, FLT_MAX }, hi[3] = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
					float clo[3] = { FLT_MAX, FLT_MAX, FLT_MAX }, chi[3] = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
					for (auto i = first; i < first + n; i++)
					{
						const auto t = order[i];
						for (auto k = 0; k < 3; k++)
						{
							lo[k] = std::min(lo[k], box[t * 6 + k]);
							hi[k] = std::max(hi[k], box[t * 6 + 3 + k]);
							clo[k] = std::min(clo[k], centre[t * 3 + k]);
							chi[k] = std::max(chi[k], centre[t * 3 + k]);
						}
					}
					auto& out = nodes[index];
					std::memcpy(out.lo, lo, sizeof(lo));
					std::memcpy(out.hi, hi, sizeof(hi));

					auto axis = 0;
					for (auto k = 1; k < 3; k++)
					{
						if (chi[k] - clo[k] > chi[axis] - clo[axis])
						{
							axis = k;
						}
					}
					const auto extent = chi[axis] - clo[axis];
					if (n <= leaf_triangles || !(extent > 0.0f))
					{
						out.first = first;
						out.count = n;
						continue;
					}

					struct bin
					{
						float lo[3] = { FLT_MAX, FLT_MAX, FLT_MAX }, hi[3] = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
						std::uint32_t count = 0;
					};
					bin b[bins];
					const auto bin_of = [&](const std::uint32_t t)
					{
						const auto x = (centre[t * 3 + axis] - clo[axis]) / extent * static_cast<float>(bins);
						return std::min(bins - 1, static_cast<std::uint32_t>(std::max(0.0f, x)));
					};
					for (auto i = first; i < first + n; i++)
					{
						const auto t = order[i];
						auto& target = b[bin_of(t)];
						target.count++;
						for (auto k = 0; k < 3; k++)
						{
							target.lo[k] = std::min(target.lo[k], box[t * 6 + k]);
							target.hi[k] = std::max(target.hi[k], box[t * 6 + 3 + k]);
						}
					}
					const auto area = [](const float* l, const float* h)
					{
						const float d[3] = { h[0] - l[0], h[1] - l[1], h[2] - l[2] };
						return d[0] * d[1] + d[1] * d[2] + d[2] * d[0];
					};
					float left_area[bins], right_area[bins];
					std::uint32_t left_count[bins], right_count[bins];
					{
						bin acc{};
						for (auto i = 0u; i < bins; i++)
						{
							acc.count += b[i].count;
							for (auto k = 0; k < 3; k++)
							{
								acc.lo[k] = std::min(acc.lo[k], b[i].lo[k]);
								acc.hi[k] = std::max(acc.hi[k], b[i].hi[k]);
							}
							left_count[i] = acc.count;
							left_area[i] = acc.count ? area(acc.lo, acc.hi) : 0.0f;
						}
					}
					{
						bin acc{};
						for (auto i = bins; i-- > 0;)
						{
							acc.count += b[i].count;
							for (auto k = 0; k < 3; k++)
							{
								acc.lo[k] = std::min(acc.lo[k], b[i].lo[k]);
								acc.hi[k] = std::max(acc.hi[k], b[i].hi[k]);
							}
							right_count[i] = acc.count;
							right_area[i] = acc.count ? area(acc.lo, acc.hi) : 0.0f;
						}
					}
					auto best = bins;
					auto best_cost = FLT_MAX;
					for (auto i = 0u; i + 1 < bins; i++)
					{
						if (!left_count[i] || !right_count[i + 1])
						{
							continue;
						}
						const auto cost = left_area[i] * static_cast<float>(left_count[i]) + right_area[i + 1] * static_cast<float>(right_count[i + 1]);
						if (cost < best_cost)
						{
							best_cost = cost;
							best = i;
						}
					}

					auto middle = first;
					if (best < bins)
					{
						middle = static_cast<std::uint32_t>(std::partition(order.begin() + first, order.begin() + first + n,
							[&](const std::uint32_t t) { return bin_of(t) <= best; }) - order.begin());
					}
					if (middle == first || middle == first + n)
					{
						middle = first + n / 2;
						std::nth_element(order.begin() + first, order.begin() + middle, order.begin() + first + n,
							[&](const std::uint32_t l, const std::uint32_t r) { return centre[l * 3 + axis] < centre[r * 3 + axis]; });
					}

					const auto left = static_cast<std::uint32_t>(nodes.size());
					nodes.push_back({});
					nodes.push_back({});
					nodes[index].first = left;
					nodes[index].count = 0;
					stack.push_back({ left, first, middle - first, depth + 1 });
					stack.push_back({ left + 1, middle, first + n - middle, depth + 1 });
				}
			};
			std::vector<task> subtrees;
			nodes_.push_back({});
			build(nodes_, { 0, 0, count, 0 }, &subtrees);
			std::vector<std::vector<node>> parts(subtrees.size());
			parallel_for(static_cast<std::uint32_t>(subtrees.size()), [&](const std::uint32_t i, std::uint32_t)
			{
				parts[i].push_back({});
				build(parts[i], { 0, subtrees[i].first, subtrees[i].count, subtrees[i].depth }, nullptr);
			});
			for (auto i = 0u; i < subtrees.size(); i++)
			{
				const auto offset = static_cast<std::uint32_t>(nodes_.size()) - 1;
				for (auto& n : parts[i])
				{
					n.first += n.count ? 0 : offset;
				}
				nodes_[subtrees[i].node] = parts[i][0];
				nodes_.insert(nodes_.end(), parts[i].begin() + 1, parts[i].end());
				parts[i] = {};
			}

			std::size_t total_packets = 0;
			for (const auto& n : nodes_)
			{
				if (n.count)
				{
					total_packets += (n.count + 3u) / 4u;
				}
			}
			packets_.reserve(total_packets);

			for (auto& n : nodes_)
			{
				if (!n.count)
				{
					continue;
				}
				const auto first_pkt = static_cast<std::uint32_t>(packets_.size());
				const auto end = n.first + n.count;
				for (auto i = n.first; i < end; i += 4)
				{
					tri_packet4 pkt{};
					const auto lanes = std::min<std::uint32_t>(4u, end - i);
					pkt.count = lanes;
					for (auto lane = 0u; lane < lanes; lane++)
					{
						const auto id = order[i + lane];
						const auto* t = &triangles[static_cast<std::size_t>(id) * 9];
						pkt.v0x[lane] = t[0]; pkt.v0y[lane] = t[1]; pkt.v0z[lane] = t[2];
						pkt.v1x[lane] = t[3]; pkt.v1y[lane] = t[4]; pkt.v1z[lane] = t[5];
						pkt.v2x[lane] = t[6]; pkt.v2y[lane] = t[7]; pkt.v2z[lane] = t[8];
						pkt.id[lane] = id;
					}
					packets_.push_back(pkt);
				}
				n.first = first_pkt;
				n.count = static_cast<std::uint32_t>(packets_.size()) - first_pkt;
			}
		}

		bool triangle_bvh::any_in_box(const float lo[3], const float hi[3]) const
		{
			if (nodes_.empty())
			{
				return false;
			}
			std::uint32_t stack[stack_size];
			auto top = 0u;
			stack[top++] = 0;
			while (top)
			{
				const auto& n = nodes_[stack[--top]];
				if (n.lo[0] > hi[0] || n.hi[0] < lo[0] || n.lo[1] > hi[1] || n.hi[1] < lo[1] || n.lo[2] > hi[2] || n.hi[2] < lo[2])
				{
					continue;
				}
				if (!n.count)
				{
					stack[top++] = n.first;
					stack[top++] = n.first + 1;
					continue;
				}
				for (auto pi = n.first; pi < n.first + n.count; pi++)
				{
					const auto& pkt = packets_[pi];
					for (auto lane = 0u; lane < pkt.count; lane++)
					{
						const bool inside =
							std::min({ pkt.v0x[lane], pkt.v1x[lane], pkt.v2x[lane] }) <= hi[0] &&
							std::max({ pkt.v0x[lane], pkt.v1x[lane], pkt.v2x[lane] }) >= lo[0] &&
							std::min({ pkt.v0y[lane], pkt.v1y[lane], pkt.v2y[lane] }) <= hi[1] &&
							std::max({ pkt.v0y[lane], pkt.v1y[lane], pkt.v2y[lane] }) >= lo[1] &&
							std::min({ pkt.v0z[lane], pkt.v1z[lane], pkt.v2z[lane] }) <= hi[2] &&
							std::max({ pkt.v0z[lane], pkt.v1z[lane], pkt.v2z[lane] }) >= lo[2];
						if (inside)
						{
							return true;
						}
					}
				}
			}
			return false;
		}

		float triangle_bvh::last_crossing(const double a[3], const double b[3], const double t_min, const double t_max) const
		{
			if (nodes_.empty())
			{
				return -1.0f;
			}

			const ray_data r = make_ray(a, b);
			double root_t0 = 0.0, root_t1 = 0.0;
			if (!intersect_aabb(nodes_[0], r, t_min, t_max, root_t0, root_t1))
			{
				return -1.0f;
			}

#ifdef __AVX2__
			const __m256d ax = _mm256_set1_pd(r.a[0]);
			const __m256d ay = _mm256_set1_pd(r.a[1]);
			const __m256d az = _mm256_set1_pd(r.a[2]);
			const __m256d dx = _mm256_set1_pd(r.d[0]);
			const __m256d dy = _mm256_set1_pd(r.d[1]);
			const __m256d dz = _mm256_set1_pd(r.d[2]);
			const __m256d v_tmin = _mm256_set1_pd(t_min);
			const __m256d v_tmax = _mm256_set1_pd(t_max);
			const __m256d v_eps = _mm256_set1_pd(1e-12);
			const __m256d v_zero = _mm256_setzero_pd();
			const __m256d v_one = _mm256_set1_pd(1.0);
			const __m256d v_abs_mask = _mm256_set1_pd(-0.0);
#endif

			struct stack_entry
			{
				std::uint32_t idx;
				double t1;
			};

			auto best = -1.0;
			stack_entry stack[stack_size];
			auto top = 0u;
			stack[top++] = { 0u, root_t1 };

			while (top)
			{
				const auto [idx, entry_t1] = stack[--top];
				if (entry_t1 <= best)
				{
					continue;
				}
				const auto& n = nodes_[idx];
				if (!n.count)
				{
					const auto lo_t = std::max(t_min, best);
					const auto left = n.first;
					const auto right = left + 1;
					double l0 = 0.0, l1 = 0.0, r0 = 0.0, r1 = 0.0;
					const bool hl = intersect_aabb(nodes_[left], r, lo_t, t_max, l0, l1) && l1 > best;
					const bool hr = intersect_aabb(nodes_[right], r, lo_t, t_max, r0, r1) && r1 > best;
					if (hl && hr)
					{
						if (l1 > r1)
						{
							stack[top++] = { right, r1 };
							stack[top++] = { left, l1 };
						}
						else
						{
							stack[top++] = { left, l1 };
							stack[top++] = { right, r1 };
						}
					}
					else if (hl)
					{
						stack[top++] = { left, l1 };
					}
					else if (hr)
					{
						stack[top++] = { right, r1 };
					}
					continue;
				}

				for (auto pi = n.first; pi < n.first + n.count; pi++)
				{
					const auto& pkt = packets_[pi];
#ifdef __AVX2__
					const __m256d v0x = _mm256_cvtps_pd(_mm_load_ps(pkt.v0x));
					const __m256d v0y = _mm256_cvtps_pd(_mm_load_ps(pkt.v0y));
					const __m256d v0z = _mm256_cvtps_pd(_mm_load_ps(pkt.v0z));
					const __m256d e1x = _mm256_sub_pd(_mm256_cvtps_pd(_mm_load_ps(pkt.v1x)), v0x);
					const __m256d e1y = _mm256_sub_pd(_mm256_cvtps_pd(_mm_load_ps(pkt.v1y)), v0y);
					const __m256d e1z = _mm256_sub_pd(_mm256_cvtps_pd(_mm_load_ps(pkt.v1z)), v0z);
					const __m256d e2x = _mm256_sub_pd(_mm256_cvtps_pd(_mm_load_ps(pkt.v2x)), v0x);
					const __m256d e2y = _mm256_sub_pd(_mm256_cvtps_pd(_mm_load_ps(pkt.v2y)), v0y);
					const __m256d e2z = _mm256_sub_pd(_mm256_cvtps_pd(_mm_load_ps(pkt.v2z)), v0z);

					const __m256d px = _mm256_fmsub_pd(dy, e2z, _mm256_mul_pd(dz, e2y));
					const __m256d py = _mm256_fmsub_pd(dz, e2x, _mm256_mul_pd(dx, e2z));
					const __m256d pz = _mm256_fmsub_pd(dx, e2y, _mm256_mul_pd(dy, e2x));

					const __m256d det = _mm256_fmadd_pd(e1x, px, _mm256_fmadd_pd(e1y, py, _mm256_mul_pd(e1z, pz)));
					const __m256d abs_det = _mm256_andnot_pd(v_abs_mask, det);
					__m256d mask = _mm256_cmp_pd(abs_det, v_eps, _CMP_GE_OQ);
					const int valid_mask = (1 << pkt.count) - 1;
					if ((_mm256_movemask_pd(mask) & valid_mask) == 0)
					{
						continue;
					}

					const __m256d inv_det = _mm256_div_pd(v_one, det);
					const __m256d sx = _mm256_sub_pd(ax, v0x);
					const __m256d sy = _mm256_sub_pd(ay, v0y);
					const __m256d sz = _mm256_sub_pd(az, v0z);

					const __m256d u = _mm256_mul_pd(_mm256_fmadd_pd(sx, px, _mm256_fmadd_pd(sy, py, _mm256_mul_pd(sz, pz))), inv_det);
					mask = _mm256_and_pd(mask, _mm256_and_pd(_mm256_cmp_pd(u, v_zero, _CMP_GE_OQ), _mm256_cmp_pd(u, v_one, _CMP_LE_OQ)));
					if ((_mm256_movemask_pd(mask) & valid_mask) == 0)
					{
						continue;
					}

					const __m256d qx = _mm256_fmsub_pd(sy, e1z, _mm256_mul_pd(sz, e1y));
					const __m256d qy = _mm256_fmsub_pd(sz, e1x, _mm256_mul_pd(sx, e1z));
					const __m256d qz = _mm256_fmsub_pd(sx, e1y, _mm256_mul_pd(sy, e1x));

					const __m256d v = _mm256_mul_pd(_mm256_fmadd_pd(dx, qx, _mm256_fmadd_pd(dy, qy, _mm256_mul_pd(dz, qz))), inv_det);
					mask = _mm256_and_pd(mask, _mm256_and_pd(_mm256_cmp_pd(v, v_zero, _CMP_GE_OQ), _mm256_cmp_pd(_mm256_add_pd(u, v), v_one, _CMP_LE_OQ)));
					if ((_mm256_movemask_pd(mask) & valid_mask) == 0)
					{
						continue;
					}

					const __m256d hit = _mm256_mul_pd(_mm256_fmadd_pd(e2x, qx, _mm256_fmadd_pd(e2y, qy, _mm256_mul_pd(e2z, qz))), inv_det);
					mask = _mm256_and_pd(mask, _mm256_and_pd(_mm256_cmp_pd(hit, v_tmin, _CMP_GT_OQ), _mm256_cmp_pd(hit, v_tmax, _CMP_LT_OQ)));
					int bits = _mm256_movemask_pd(mask) & valid_mask;
					if (bits)
					{
						alignas(32) double hit_arr[4];
						_mm256_store_pd(hit_arr, hit);
						while (bits)
						{
							const auto lane = std::countr_zero(static_cast<unsigned int>(bits));
							bits &= bits - 1;
							if (hit_arr[lane] > best)
							{
								best = hit_arr[lane];
							}
						}
					}
#else
					for (auto lane = 0u; lane < pkt.count; lane++)
					{
						const double v0[3] = { pkt.v0x[lane], pkt.v0y[lane], pkt.v0z[lane] };
						const double e1[3] = { pkt.v1x[lane] - v0[0], pkt.v1y[lane] - v0[1], pkt.v1z[lane] - v0[2] };
						const double e2[3] = { pkt.v2x[lane] - v0[0], pkt.v2y[lane] - v0[1], pkt.v2z[lane] - v0[2] };
						const double p[3] = { r.d[1] * e2[2] - r.d[2] * e2[1], r.d[2] * e2[0] - r.d[0] * e2[2], r.d[0] * e2[1] - r.d[1] * e2[0] };
						const auto det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2];
						if (std::fabs(det) < 1e-12)
						{
							continue;
						}
						const auto inv_det = 1.0 / det;
						const double s[3] = { r.a[0] - v0[0], r.a[1] - v0[1], r.a[2] - v0[2] };
						const auto u = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) * inv_det;
						if (u < 0.0 || u > 1.0)
						{
							continue;
						}
						const double q[3] = { s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0] };
						const auto v = (r.d[0] * q[0] + r.d[1] * q[1] + r.d[2] * q[2]) * inv_det;
						if (v < 0.0 || u + v > 1.0)
						{
							continue;
						}
						const auto hit = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) * inv_det;
						if (hit > t_min && hit < t_max && hit > best)
						{
							best = hit;
						}
					}
#endif
				}
			}
			return static_cast<float>(best);
		}
	}
}
