#pragma once

#include <bit>
#include <cmath>
#include <immintrin.h>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		class triangle_bvh
		{
		public:
			explicit triangle_bvh(std::vector<float> triangles);

			std::size_t size() const
			{
				return tri_count_;
			}

			bool any_in_box(const float lo[3], const float hi[3]) const;

			float last_crossing(const double a[3], const double b[3], double t_min, double t_max) const;

			template <typename Opaque>
			bool blocked(const double a[3], const double b[3], const double t_min, const double t_max, Opaque&& opaque) const
			{
				if (nodes_.empty())
				{
					return false;
				}

				const ray_data r = make_ray(a, b);
				double root_t0 = 0.0, root_t1 = 0.0;
				if (!intersect_aabb(nodes_[0], r, t_min, t_max, root_t0, root_t1))
				{
					return false;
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

				std::uint32_t stack[stack_size];
				auto top = 0u;
				stack[top++] = 0;

				while (top)
				{
					const auto& n = nodes_[stack[--top]];
					if (!n.count)
					{
						const auto left = n.first;
						const auto right = left + 1;
						double l0 = 0.0, l1 = 0.0, r0 = 0.0, r1 = 0.0;
						const bool hl = intersect_aabb(nodes_[left], r, t_min, t_max, l0, l1);
						const bool hr = intersect_aabb(nodes_[right], r, t_min, t_max, r0, r1);
						if (hl && hr)
						{
							if (l0 < r0)
							{
								stack[top++] = right;
								stack[top++] = left;
							}
							else
							{
								stack[top++] = left;
								stack[top++] = right;
							}
						}
						else if (hl)
						{
							stack[top++] = left;
						}
						else if (hr)
						{
							stack[top++] = right;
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
							alignas(32) double u_arr[4];
							alignas(32) double v_arr[4];
							_mm256_store_pd(u_arr, u);
							_mm256_store_pd(v_arr, v);
							while (bits)
							{
								const auto lane = std::countr_zero(static_cast<unsigned int>(bits));
								bits &= bits - 1;
								if (opaque(pkt.id[lane], u_arr[lane], v_arr[lane]))
								{
									return true;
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
							if (hit > t_min && hit < t_max && opaque(pkt.id[lane], u, v))
							{
								return true;
							}
						}
#endif
					}
				}
				return false;
			}

		private:
			static constexpr std::uint32_t max_depth = 250;
			static constexpr std::uint32_t stack_size = max_depth + 2;

			struct node
			{
				float lo[3];
				float hi[3];
				std::uint32_t first;
				std::uint32_t count;
			};

			struct alignas(16) tri_packet4
			{
				float v0x[4], v0y[4], v0z[4];
				float v1x[4], v1y[4], v1z[4];
				float v2x[4], v2y[4], v2z[4];
				std::uint32_t id[4];
				std::uint32_t count;
				std::uint32_t pad[3];
			};

			struct ray_data
			{
				double a[3];
				double d[3];
				double inv[3];
				bool zero[3];
				bool neg[3];
			};

			static ray_data make_ray(const double a[3], const double b[3]) noexcept
			{
				ray_data r{};
				for (auto k = 0; k < 3; k++)
				{
					r.a[k] = a[k];
					r.d[k] = b[k] - a[k];
					r.zero[k] = (r.d[k] == 0.0);
					r.neg[k] = (r.d[k] < 0.0);
					r.inv[k] = r.zero[k] ? 0.0 : (1.0 / r.d[k]);
				}
				return r;
			}

			static bool intersect_aabb(const node& n, const ray_data& r, const double t_min, const double t_max,
				double& out_t0, double& out_t1) noexcept
			{
				auto t0 = t_min;
				auto t1 = t_max;
				for (auto k = 0; k < 3; k++)
				{
					if (r.zero[k])
					{
						if (r.a[k] < n.lo[k] || r.a[k] > n.hi[k])
						{
							return false;
						}
						continue;
					}
					const double lo_v = r.neg[k] ? static_cast<double>(n.hi[k]) : static_cast<double>(n.lo[k]);
					const double hi_v = r.neg[k] ? static_cast<double>(n.lo[k]) : static_cast<double>(n.hi[k]);
					const double n0 = (lo_v - r.a[k]) * r.inv[k];
					const double n1 = (hi_v - r.a[k]) * r.inv[k];
					t0 = std::max(t0, n0);
					t1 = std::min(t1, n1);
					if (t0 > t1)
					{
						return false;
					}
				}
				out_t0 = t0;
				out_t1 = t1;
				return true;
			}

			std::size_t tri_count_ = 0;
			std::vector<node> nodes_;
			std::vector<tri_packet4> packets_;
		};
	}
}
