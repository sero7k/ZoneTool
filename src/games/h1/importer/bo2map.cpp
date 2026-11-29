#include "std_include.hpp"
#include "bo2map.hpp"
#include <array>

#include "../assets/gfxworld.hpp"
#include "../assets/clipmap.hpp"
#include "../assets/comworld.hpp"
#include "../assets/mapents.hpp"
#include "../assets/physworld.hpp"
#include "../assets/fxworld.hpp"
#include "../assets/glassworld.hpp"
#include "../assets/stringtable.hpp"

#include "../physworld_generator.hpp"

#include <DirectXTex.h>

#include <algorithm>
#include <cfloat>
#include <cstdlib>
#include <cmath>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <fstream>
#include <sstream>

// Black Ops II -> H1 map, FIRST PASS (untested in game).
//
// What is converted for real: the drawn world (placed models are already
// flattened into it by the Rust exporter) as GfxWorld surfaces and vertices,
// the collision (built from the same triangles, as the IW7 converter does),
// the sun as the one primary light, the spawn and script entities, one
// placeholder material per Black Ops II material.
// What is STUBBED (as in the IW7 converter): lightmaps (one placeholder pair, whose pixels the port script
// fills, and the map's own coordinates when it writes <stem>.h1lmuv), reflection probes (probe 0 map-wide plus <stem>.probes), light grid (1 node, colour from <stem>.grid or 56 directions from <stem>.grid56),
// vis data (zeroed), sky (none), static models (none: they are in the world).
// The BSP/cell structure is one cell with one aabb tree whose children are
// 2048-unit grid cells of surfaces.

namespace zonetool::h1::importer
{
	namespace
	{
		struct reader
		{
			const std::vector<unsigned char>& b;
			size_t at = 0;

			bool ok(size_t n) const { return at + n <= b.size(); }
			std::uint32_t u()
			{
				std::uint32_t v = 0;
				if (ok(4)) std::memcpy(&v, &b[at], 4);
				at += 4;
				return v;
			}
			float f()
			{
				float v = 0;
				if (ok(4)) std::memcpy(&v, &b[at], 4);
				at += 4;
				return v;
			}
			std::uint16_t h()
			{
				std::uint16_t v = 0;
				if (ok(2)) std::memcpy(&v, &b[at], 2);
				at += 2;
				return v;
			}
			std::uint8_t c()
			{
				const auto v = static_cast<std::uint8_t>(ok(1) ? b[at] : 0);
				at += 1;
				return v;
			}
			std::string s()
			{
				const auto n = u();
				std::string out;
				if (ok(n)) out.assign(reinterpret_cast<const char*>(&b[at]), n);
				at += n;
				return out;
			}
		};

		enum kind : std::uint32_t
		{
			K_OPAQUE = 0,
			K_ALPHATEST = 1,
			K_DECAL = 2,
			K_BLEND = 3,
			K_GLASS = 4,
			K_WATER = 5,
			K_SKIP = 6,
		};

		struct material_in
		{
			std::string name;
			std::uint32_t kind;
			std::string h1_name; // wc/bo2_<...>
			std::string col, nrm, spc; // real Black Ops II picture names (images\\<name>.dds), empty = none
		};

		struct vertex_in
		{
			float xyz[3];
			float normal[3];
			float tangent[4];
			float uv[2];
			unsigned char rgba[4];
			float lmap[2] = {0.5f, 0.5f}; // H1 lightmap coordinate (<stem>.h1lmuv), else the centre
		};

		struct surface_in
		{
			std::uint32_t material;
			std::uint32_t base_vertex;
			std::uint32_t vertex_count;
			std::uint32_t first_index;
			std::uint32_t tri_count;
			float mins[3];
			float maxs[3];
			int probe = -1;
		};

		struct probe_volume_in
		{
			unsigned int probe;
			float origin[3];
			float axes[3][3];
			float extent_pos[3];
			float extent_neg[3];
		};

		struct map_in
		{
			std::string name;
			float mins[3], maxs[3];
			float sun_toward[3], sun_colour[3], ambient[3];
			std::vector<material_in> materials;
			std::vector<vertex_in> vertices;
			std::vector<std::uint16_t> indices;
			std::vector<surface_in> surfaces;
			// <stem>.probes: one "x y z" line per Black Ops II reflection probe (probe images
			// _reflection_probe1.. come with the lightmap); probe 0 stays the map-wide one.
			std::vector<std::array<float, 3>> probes;
			// <stem>.probevols: "probe ox oy oz r00 .. r22 +x +y +z -x -y -z" per line, a box (rows: world to box axes) per probe
			std::vector<probe_volume_in> probe_volumes;
			// <stem>.grid: "r g b" flat light grid colour for models (default 0.5 grey)
			float grid[3] = {0.5f, 0.5f, 0.5f};
			// <stem>.grid56: optional 56 "r g b" lines, the light in each of the light grid's
			// 56 directions (the 4x4x4 lattice shell, x fastest), e.g. Black Ops II's SH grid
			// evaluated there; overrides the flat colour so models get directional light.
			std::vector<std::array<float, 3>> grid56;
			// <stem>.col: optional Black Ops II collision (codlegacyclient t6_col_dump: the clip map's mesh,
			// world brushes and static model boxes); used instead of the render triangles when present.
			std::string col_path;
			// <stem>.lgrid: optional per-area light grid (bake/lightgrid.py): one L2 harmonic per
			// 128 x 128 x 64 block; replaces the single-node grid so models take local light. BO2_NO_LGRID=1 skips it.
			std::string lgrid_path;
		};

		void read_probes_and_grid(const std::string& stem_path, map_in& m)
		{
			{
				std::ifstream f(stem_path + ".probes");
				float x, y, z;
				while (f >> x >> y >> z) m.probes.push_back({x, y, z});
				if (m.probes.size() > 200) m.probes.resize(200);
				if (!m.probes.empty()) ZONETOOL_INFO("importmap: %zu reflection probes", m.probes.size());
			}
			{
				std::ifstream f(stem_path + ".probevols");
				probe_volume_in v{};
				while (f >> v.probe >> v.origin[0] >> v.origin[1] >> v.origin[2]
					>> v.axes[0][0] >> v.axes[0][1] >> v.axes[0][2] >> v.axes[1][0] >> v.axes[1][1] >> v.axes[1][2] >> v.axes[2][0] >> v.axes[2][1] >> v.axes[2][2]
					>> v.extent_pos[0] >> v.extent_pos[1] >> v.extent_pos[2] >> v.extent_neg[0] >> v.extent_neg[1] >> v.extent_neg[2])
				{
					if (v.probe >= 1 && v.probe <= m.probes.size()) m.probe_volumes.push_back(v);
				}
				if (!m.probe_volumes.empty()) ZONETOOL_INFO("importmap: %zu reflection probe volumes", m.probe_volumes.size());
			}
			{
				std::ifstream f(stem_path + ".grid");
				float r, g, b;
				if (f >> r >> g >> b) { m.grid[0] = r; m.grid[1] = g; m.grid[2] = b; ZONETOOL_INFO("importmap: light grid colour %.3f %.3f %.3f", r, g, b); }
			}
			{
				std::ifstream f(stem_path + ".grid56");
				float r, g, b;
				std::vector<std::array<float, 3>> v;
				while (v.size() < 56 && f >> r >> g >> b) v.push_back({r, g, b});
				if (v.size() == 56) { m.grid56 = v; ZONETOOL_INFO("importmap: directional light grid (56 directions)"); }
			}
			if (std::filesystem::exists(stem_path + ".col")) m.col_path = stem_path + ".col";
			if (std::filesystem::exists(stem_path + ".lgrid")) m.lgrid_path = stem_path + ".lgrid";
		}

		struct lgrid_block
		{
			float sh[9][3];
		};

		std::vector<unsigned char> encode_palette_entry(const float (&sh)[9][3])
		{
			std::vector<unsigned char> out;
			int exponent[3];
			for (int c = 0; c < 3; c++)
			{
				float m = std::max(sh[0][c], 0.0f) * 1.004f;
				for (int j = 1; j < 9; j++) m = std::max(m, std::abs(sh[j][c]) * 1.004f);
				exponent[c] = std::clamp(static_cast<int>(std::ceil(std::log2(std::max(m, 1e-3f)))), -8, 23);
			}
			const auto header = static_cast<unsigned short>(((exponent[0] + 8) << 10) | ((exponent[1] + 8) << 5) | (exponent[2] + 8));
			out.push_back(static_cast<unsigned char>(header & 0xFF));
			out.push_back(static_cast<unsigned char>(header >> 8));
			for (int c = 0; c < 3; c++)
			{
				const float scale = std::ldexp(1.0f, exponent[c]);
				out.push_back(static_cast<unsigned char>(std::clamp(std::lround(std::max(sh[0][c], 0.0f) * 256.0f / scale), 0L, 255L)));
				for (int j = 1; j < 9; j++)
				{
					out.push_back(static_cast<unsigned char>(std::clamp(std::lround((sh[j][c] + scale) * 128.0f / scale), 0L, 255L)));
				}
			}
			return out;
		}

		class bit_writer
		{
		public:
			void put(unsigned int value, int bits)
			{
				for (int b = 0; b < bits; b++, this->position++)
				{
					if ((this->position >> 3) >= this->bytes.size()) this->bytes.push_back(0);
					if ((value >> b) & 1) this->bytes[this->position >> 3] |= static_cast<unsigned char>(1u << (this->position & 7));
				}
			}

			void align()
			{
				this->position = (this->position + 7) & ~7u;
				while ((this->position >> 3) > this->bytes.size()) this->bytes.push_back(0);
			}

			std::vector<unsigned char> bytes;
			unsigned int position = 0;
		};

		bool build_light_grid(const std::string& path, zonetool::h1::GfxLightGrid& grid, utils::memory::allocator& allocator)
		{
			std::ifstream f(path, std::ios::binary);
			char magic[8]{};
			int block_min[3]{};
			unsigned int dims[3]{};
			float fallback[9][3]{};
			f.read(magic, 8);
			f.read(reinterpret_cast<char*>(block_min), sizeof(block_min));
			f.read(reinterpret_cast<char*>(dims), sizeof(dims));
			f.read(reinterpret_cast<char*>(fallback), sizeof(fallback));
			if (!f || std::memcmp(magic, "H1LGRD01", 8) != 0 || !dims[0] || !dims[1] || !dims[2])
			{
				ZONETOOL_WARNING("importmap: %s is not a light grid file", path.c_str());
				return false;
			}
			const unsigned int largest = std::max({ dims[0], dims[1], dims[2] });
			const int depth = 6; // 128 blocks a side, the depth the IW7 -> H1 converter's grid runs at in game
			if (largest > (1u << (depth + 1)))
			{
				ZONETOOL_WARNING("importmap: light grid of %u x %u x %u blocks is too large", dims[0], dims[1], dims[2]);
				return false;
			}

			std::vector<unsigned char> palette_bits;
			std::vector<int> palette_address;
			std::map<std::vector<unsigned char>, unsigned int> palette_index;
			const auto add_entry = [&](const float (&sh)[9][3]) -> unsigned int
			{
				auto bytes = encode_palette_entry(sh);
				const auto found = palette_index.find(bytes);
				if (found != palette_index.end()) return found->second;
				if (palette_address.size() >= 0xFFFF) return 0;
				const auto index = static_cast<unsigned int>(palette_address.size());
				palette_address.push_back(static_cast<int>(palette_bits.size()));
				palette_bits.insert(palette_bits.end(), bytes.begin(), bytes.end());
				palette_index.emplace(std::move(bytes), index);
				return index;
			};
			add_entry(fallback); // missingGridColorIndex 0

			std::map<unsigned int, unsigned int> blocks; // x | y << 10 | z << 20 -> palette index
			unsigned int overflow = 0;
			for (unsigned int z = 0; z < dims[2]; z++)
				for (unsigned int y = 0; y < dims[1]; y++)
					for (unsigned int x = 0; x < dims[0]; x++)
					{
						float present = 0.0f;
						lgrid_block block{};
						f.read(reinterpret_cast<char*>(&present), sizeof(present));
						f.read(reinterpret_cast<char*>(block.sh), sizeof(block.sh));
						if (!f)
						{
							ZONETOOL_WARNING("importmap: %s is truncated", path.c_str());
							return false;
						}
						if (present <= 0.0f) continue;
						const auto index = add_entry(block.sh);
						if (!index) overflow++;
						blocks[x | (y << 10) | (z << 20)] = index;
					}
			if (blocks.empty()) return false;

			const auto key_shift = [](unsigned int key, int shift)
			{
				return ((key & 0x3FF) >> shift) | ((((key >> 10) & 0x3FF) >> shift) << 10) | ((((key >> 20) & 0x3FF) >> shift) << 20);
			};
			const auto child_key = [](unsigned int key, unsigned int octant)
			{
				const unsigned int x = ((key & 0x3FF) << 1) | (octant & 1);
				const unsigned int y = (((key >> 10) & 0x3FF) << 1) | ((octant >> 1) & 1);
				const unsigned int z = (((key >> 20) & 0x3FF) << 1) | ((octant >> 2) & 1);
				return x | (y << 10) | (z << 20);
			};

			// level k node key = block >> (depth - k + 1); the level-depth nodes hold the leaf records (R_LightgridLookup 0x6d8120)
			std::vector<std::set<unsigned int>> levels(depth + 2);
			for (const auto& [key, index] : blocks)
			{
				for (int k = 0; k <= depth; k++) levels[k].insert(key_shift(key, depth - k + 1));
				levels[depth + 1].insert(key);
			}

			bit_writer leaves;
			std::map<unsigned int, unsigned int> leaf_offset;
			unsigned int leaf_blocks = 0;
			for (const auto leaf : levels[depth])
			{
				leaf_offset[leaf] = leaves.position >> 3;
				std::vector<unsigned int> present;
				for (unsigned int octant = 0; octant < 8; octant++)
				{
					if (blocks.count(child_key(leaf, octant))) present.push_back(octant);
				}
				leaves.put(0, 8);
				for (std::size_t i = 0; i < present.size(); i++) leaves.put(3, 7); // block size in bytes
				leaves.align();
				for (const auto octant : present)
				{
					leaves.put(0x02, 8); // block flags: colour value follows
					leaves.put(blocks[child_key(leaf, octant)] + 1, 16); // raw index = value - 1 (R_DecodeLeafIndexRaw 0x69e5f0)
					leaves.align();
				}
				leaf_blocks += static_cast<unsigned int>(present.size());
			}

			std::vector<unsigned int> nodes = { 0 };
			std::vector<unsigned int> level_keys = { 0 };
			std::vector<unsigned int> level_index = { 0 };
			for (int k = 0; k <= depth; k++)
			{
				std::vector<unsigned int> next_keys, next_index;
				for (std::size_t i = 0; i < level_keys.size(); i++)
				{
					unsigned int mask = 0;
					std::vector<unsigned int> children;
					for (unsigned int octant = 0; octant < 8; octant++)
					{
						const auto child = child_key(level_keys[i], octant);
						if (!levels[k + 1].count(child)) continue;
						mask |= 1u << octant;
						children.push_back(child);
					}
					if (k == depth)
					{
						nodes[level_index[i]] = (mask << 24) | (leaf_offset[level_keys[i]] & 0xFFFFFF);
						continue;
					}
					nodes[level_index[i]] = (mask << 24) | static_cast<unsigned int>(nodes.size());
					for (const auto child : children)
					{
						next_keys.push_back(child);
						next_index.push_back(static_cast<unsigned int>(nodes.size()));
						nodes.push_back(0);
					}
				}
				level_keys = std::move(next_keys);
				level_index = std::move(next_index);
			}

			const int blocks_per_side = 1 << (depth + 1);
			for (auto i = 0; i < 3; i++)
			{
				auto& tree = grid.tree[i];
				tree.index = static_cast<unsigned char>(i);
				tree.maxDepth = static_cast<unsigned char>(depth);
				tree.nodeCount = static_cast<int>(nodes.size());
				tree.leafCount = static_cast<int>(leaf_blocks);
				tree.coordMinGridSpace[0] = block_min[0];
				tree.coordMinGridSpace[1] = block_min[1];
				tree.coordMinGridSpace[2] = block_min[2];
				tree.coordMaxGridSpace[0] = block_min[0] + blocks_per_side * 4 - 1;
				tree.coordMaxGridSpace[1] = block_min[1] + blocks_per_side * 4 - 1;
				tree.coordMaxGridSpace[2] = block_min[2] + blocks_per_side - 1;
				tree.coordHalfSizeGridSpace[0] = blocks_per_side * 2;
				tree.coordHalfSizeGridSpace[1] = blocks_per_side * 2;
				tree.coordHalfSizeGridSpace[2] = blocks_per_side / 2;
				tree.defaultColorIndexBitCount = 16;
				tree.defaultLightIndexBitCount = 10;
				tree.p_nodeTable = allocator.allocate_array<unsigned int>(nodes.size());
				std::memcpy(tree.p_nodeTable, nodes.data(), nodes.size() * sizeof(unsigned int));
				tree.leafTableSize = static_cast<int>(leaves.bytes.size());
				tree.p_leafTable = allocator.allocate_array<unsigned char>(leaves.bytes.size());
				std::memcpy(tree.p_leafTable, leaves.bytes.data(), leaves.bytes.size());
			}

			grid.paletteEntryCount = static_cast<unsigned int>(palette_address.size());
			grid.paletteEntryAddress = allocator.allocate_array<int>(palette_address.size());
			std::memcpy(grid.paletteEntryAddress, palette_address.data(), palette_address.size() * sizeof(int));
			grid.paletteBitstreamSize = static_cast<unsigned int>(palette_bits.size());
			grid.paletteBitstream = allocator.allocate_array<unsigned char>(palette_bits.size());
			std::memcpy(grid.paletteBitstream, palette_bits.data(), palette_bits.size());
			grid.rangeExponent8BitsEncoding = 23; // every channel in the 8-bit form (R_GetLightgridColorsFromIndices 0x6d66a0)
			grid.rangeExponent12BitsEncoding = 23;
			grid.rangeExponent16BitsEncoding = 23;
			grid.missingGridColorIndex = 0;
			ZONETOOL_INFO("importmap: light grid %u blocks (%u x %u x %u), depth %d, %zu nodes, %zu palette entries%s", leaf_blocks, dims[0], dims[1], dims[2], depth, nodes.size(), palette_address.size(), overflow ? " (palette full, some blocks on the fallback)" : "");
			return true;
		}

		std::string safe_name(const std::string& in)
		{
			std::string out;
			for (const auto c : in)
			{
				out += (std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_');
			}
			if (out.size() > 56) out.resize(56);
			return out;
		}

		bool read_map(const std::string& path, map_in& m)
		{
			std::ifstream f(path, std::ios::binary);
			if (!f) return false;
			const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
			if (bytes.size() < 8 || std::memcmp(bytes.data(), "BO2H1M01", 8) != 0) return false;
			reader r{bytes, 8};
			m.name = r.s();
			for (auto& v : m.mins) v = r.f();
			for (auto& v : m.maxs) v = r.f();
			for (auto& v : m.sun_toward) v = r.f();
			for (auto& v : m.sun_colour) v = r.f();
			for (auto& v : m.ambient) v = r.f();
			const auto nm = r.u();
			std::unordered_map<std::string, int> seen;
			for (std::uint32_t i = 0; i < nm; i++)
			{
				material_in mat;
				mat.name = r.s();
				mat.kind = r.u();
				auto base = "wc/bo2_" + safe_name(mat.name);
				const auto n = seen[base]++;
				mat.h1_name = n ? base + "_" + std::to_string(n) : base;
				m.materials.push_back(std::move(mat));
			}
			const auto nv = r.u();
			m.vertices.resize(nv);
			for (auto& v : m.vertices)
			{
				for (auto& x : v.xyz) x = r.f();
				for (auto& x : v.normal) x = r.f();
				for (auto& x : v.tangent) x = r.f();
				for (auto& x : v.uv) x = r.f();
				for (auto& x : v.rgba) x = r.c();
			}
			const auto ni = r.u();
			m.indices.resize(ni);
			for (auto& i : m.indices) i = r.h();
			const auto ns = r.u();
			m.surfaces.resize(ns);
			for (auto& s : m.surfaces)
			{
				s.material = r.u();
				s.base_vertex = r.u();
				s.vertex_count = r.u();
				s.first_index = r.u();
				s.tri_count = r.u();
				for (auto& x : s.mins) x = r.f();
				for (auto& x : s.maxs) x = r.f();
			}
			return r.at <= bytes.size();
		}

		// The map's own lightmap coordinates (written with the lightmap images by the port script from the
		// Black Ops II lightmap): "H1LMUV01", u32 count, then a u, v float pair per vertex of the .h1map in
		// order. Vertices past the count (a sky box added later) keep the lightmap centre.
		void read_lmuv(const std::string& path, map_in& m)
		{
			std::ifstream f(path, std::ios::binary);
			if (!f) return;
			const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
			if (bytes.size() < 12 || std::memcmp(bytes.data(), "H1LMUV01", 8) != 0)
			{
				ZONETOOL_WARNING("importmap: %s is not an H1LMUV01 file", path.c_str());
				return;
			}
			std::uint32_t n = 0;
			std::memcpy(&n, bytes.data() + 8, 4);
			n = std::min<std::uint32_t>(n, static_cast<std::uint32_t>((bytes.size() - 12) / 8));
			n = std::min<std::uint32_t>(n, static_cast<std::uint32_t>(m.vertices.size()));
			for (std::uint32_t i = 0; i < n; i++)
			{
				std::memcpy(m.vertices[i].lmap, bytes.data() + 12 + static_cast<size_t>(i) * 8, 8);
			}
			ZONETOOL_INFO("importmap: lightmap coordinates for %u of %zu vertices", n, m.vertices.size());
		}

		// ---- materials: one placeholder per Black Ops II material ----

		std::string g_src_dir;
		std::unordered_set<std::string> g_copied;

		// Copies <src>/images/<name>.dds into the dump's images folder (once). Returns false when the picture is missing.
		bool copy_picture(const std::string& name)
		{
			if (name.empty()) return false;
			if (g_copied.count(name)) return true;
			std::ifstream f(g_src_dir + "images\\" + name + ".dds", std::ios::binary);
			if (!f) return false;
			std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
			if (bytes.size() < 128) return false;
			auto out = zonetool::filesystem::file("images\\"s + name + ".dds"s);
			out.open("wb");
			out.write(bytes);
			out.close();
			g_copied.insert(name);
			return true;
		}

		bool copy_normal_picture(const std::string& name)
		{
			if (name.empty()) return false;
			if (g_copied.count(name)) return true;
			std::ifstream f(g_src_dir + "images\\" + name + ".dds", std::ios::binary);
			if (!f) return false;
			const std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
			DirectX::TexMetadata meta{};
			DirectX::ScratchImage source;
			if (bytes.size() < 128 || FAILED(DirectX::LoadFromDDSMemory(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size(), DirectX::DDS_FLAGS_NONE, &meta, source)))
			{
				return copy_picture(name);
			}
			auto top = *source.GetImage(0, 0, 0);
			top.format = DirectX::MakeLinear(top.format);
			DirectX::ScratchImage work;
			const auto decoded = DirectX::IsCompressed(top.format)
				? DirectX::Decompress(top, DXGI_FORMAT_R32G32B32A32_FLOAT, work)
				: DirectX::Convert(top, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, work);
			if (FAILED(decoded))
			{
				ZONETOOL_WARNING("importmap: normal map %s not converted", name.c_str());
				return copy_picture(name);
			}
			const auto& image = *work.GetImage(0, 0, 0);
			for (auto y = 0u; y < image.height; y++)
			{
				auto* row = reinterpret_cast<float*>(image.pixels + y * image.rowPitch);
				for (auto x = 0u; x < image.width; x++)
				{
					auto* pixel = row + x * 4;
					const auto slope_u = pixel[0] - 0.5f;
					const auto slope_v = pixel[1] - 0.5f;
					pixel[0] = slope_v; // _iw6 lit ps reads 2 * .yx
					pixel[1] = slope_u;
					pixel[2] = 0.0f;
					pixel[3] = 1.0f;
				}
			}
			DirectX::ScratchImage mips;
			if (FAILED(DirectX::GenerateMipMaps(image, DirectX::TEX_FILTER_BOX, 0, mips)))
			{
				return copy_picture(name);
			}
			DirectX::ScratchImage compressed;
			if (FAILED(DirectX::Compress(mips.GetImages(), mips.GetImageCount(), mips.GetMetadata(), DXGI_FORMAT_BC5_SNORM,
				DirectX::TEX_COMPRESS_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, compressed)))
			{
				return copy_picture(name);
			}
			DirectX::Blob blob;
			if (FAILED(DirectX::SaveToDDSMemory(compressed.GetImages(), compressed.GetImageCount(), compressed.GetMetadata(), DirectX::DDS_FLAGS_NONE, blob)))
			{
				return copy_picture(name);
			}
			auto out = zonetool::filesystem::file("images\\"s + name + ".dds"s);
			out.open("wb");
			out.write(std::string(reinterpret_cast<const char*>(blob.GetBufferPointer()), blob.GetBufferSize()));
			out.close();
			g_copied.insert(name);
			return true;
		}

		void read_mats_tsv(const std::string& path, map_in& m)
		{
			std::ifstream f(path);
			if (!f) return;
			std::unordered_map<std::string, std::array<std::string, 3>> by_name;
			std::string line;
			while (std::getline(f, line))
			{
				if (!line.empty() && line.back() == '\r') line.pop_back();
				std::vector<std::string> c;
				std::stringstream lss(line);
				std::string t;
				while (std::getline(lss, t, '\t')) c.push_back(t);
				if (c.size() < 5) continue;
				auto fix = [](const std::string& v) { return v == "-" ? std::string() : v; };
				by_name[c[0]] = {fix(c[2]), fix(c[3]), fix(c[4])};
			}
			for (auto& mat : m.materials)
			{
				const auto it = by_name.find(mat.name);
				if (it == by_name.end()) continue;
				mat.col = it->second[0];
				mat.nrm = it->second[1];
				mat.spc = it->second[2];
			}
		}

		const char* alphatest_techset()
		{
			const char* name = std::getenv("BO2_ATEST_TECHSET");
			return name && *name ? name : nullptr;
		}

		bool draws_opaque(std::uint32_t k)
		{
			return k == K_OPAQUE || (k == K_ALPHATEST && alphatest_techset());
		}

		void write_material(const material_in& m)
		{
			const bool lit_alphatest = m.kind == K_ALPHATEST && alphatest_techset();
			const bool blended = m.kind == K_DECAL || m.kind == K_BLEND || m.kind == K_GLASS || (m.kind == K_ALPHATEST && !lit_alphatest);
			ordered_json j;
			j["name"] = m.h1_name;
			j["techniqueSet->name"] = blended ? "wc_l_sm_ndw_b0c0l0_cltrans_iw6" : (lit_alphatest ? alphatest_techset() : "wc_l_sm_r0c0n0s0l0_nfwpf_iw6");
			j["gameFlags"] = blended ? 22 : 82;
			j["sortKey"] = blended ? 31 : 2;
			j["renderFlags"] = 0;
			j["textureAtlasRowCount"] = 1;
			j["textureAtlasColumnCount"] = 1;
			j["textureAtlasFrameBlend"] = 0;
			j["textureAtlasAsArray"] = 0;
			j["surfaceTypeBits"] = blended ? 8 : 131072;
			j["cameraRegion"] = blended ? 3 : 0;
			j["materialType"] = 36;
			j["assetFlags"] = 0;

			ordered_json constants = ordered_json::array();
			if (!blended)
			{
				ordered_json env;
				env["name"] = "envMapParms";
				env["nameHash"] = 1033475292u;
				env["literal"] = {0.2, 1.0, 2.5, 2.0};
				constants.push_back(env);
			}
			ordered_json tint;
			tint["name"] = "colorTint";
			tint["nameHash"] = 3054254906u;
			tint["literal"] = {1.0, 1.0, 1.0, 1.0};
			constants.push_back(tint);
			if (!blended)
			{
				ordered_json refl;
				refl["name"] = "reflectionRa";
				refl["nameHash"] = 3344177073u;
				refl["literal"] = {8096.0, 0.0, 0.0, 0.0};
				constants.push_back(refl);
			}
			ordered_json bloom;
			bloom["name"] = "bloomParams";
			bloom["nameHash"] = 3733414975u;
			bloom["literal"] = {1.0, 0.0, 0.0, 0.0};
			constants.push_back(bloom);
			j["constantTable"] = constants;

			// Placeholder pictures: H1's own built-in ones (the Black Ops II pictures come later).
			ordered_json textures = ordered_json::array();
			if (!blended)
			{
				ordered_json spec;
				spec["image"] = (!m.spc.empty() && copy_picture(m.spc)) ? m.spc : "$black";
				spec["semantic"] = 8;
				spec["samplerState"] = 19;
				spec["lastCharacter"] = 112;
				spec["firstCharacter"] = 115;
				spec["typeHash"] = 887934131u;
				textures.push_back(spec);
			}
			ordered_json nml;
			nml["image"] = (!m.nrm.empty() && copy_normal_picture(m.nrm)) ? m.nrm : "$identitynormalmap";
			nml["semantic"] = 5;
			nml["samplerState"] = blended ? 1 : 19;
			nml["lastCharacter"] = 112;
			nml["firstCharacter"] = 110;
			nml["typeHash"] = 1507003663u;
			textures.push_back(nml);
			ordered_json col;
			col["image"] = (!m.col.empty() && copy_picture(m.col)) ? m.col : "$white";
			col["semantic"] = 2;
			col["samplerState"] = 19;
			col["lastCharacter"] = 112;
			col["firstCharacter"] = 99;
			col["typeHash"] = 2695565377u;
			textures.push_back(col);
			j["textureTable"] = textures;
			j["subMaterials"] = nullptr;

			const auto path = "materials\\"s + m.h1_name + ".json"s;
			auto file = zonetool::filesystem::file(path);
			const auto str = j.dump(4, ' ', true, nlohmann::detail::error_handler_t::replace);
			file.open("wb");
			file.write(str);
			file.close();
		}

		// ---- collision from triangles (the IW7 converter's builder) ----

		struct tri_t
		{
			float p[3][3];
			unsigned int mat;
			float c[3];
		};

		struct builder
		{
			std::vector<tri_t> tris;
			std::vector<zonetool::h1::CollisionAabbTree> nodes;
			std::vector<zonetool::h1::CollisionPartition> partitions;
			std::vector<float> verts;
			std::vector<unsigned short> tri_indices;
			bool overflow = false;
			unsigned long long dropped = 0;

			void bounds_of(const std::vector<unsigned int>& ids, float mn[3], float mx[3]) const
			{
				mn[0] = mn[1] = mn[2] = FLT_MAX;
				mx[0] = mx[1] = mx[2] = -FLT_MAX;
				for (const auto id : ids)
				{
					for (int v = 0; v < 3; v++)
					{
						for (int k = 0; k < 3; k++)
						{
							mn[k] = std::min(mn[k], tris[id].p[v][k]);
							mx[k] = std::max(mx[k], tris[id].p[v][k]);
						}
					}
				}
			}

			void set_bounds(unsigned int node, const float mn[3], const float mx[3])
			{
				for (int k = 0; k < 3; k++)
				{
					nodes[node].midPoint[k] = (mn[k] + mx[k]) * 0.5f;
					nodes[node].halfSize[k] = (mx[k] - mn[k]) * 0.5f;
				}
			}

			void make_leaf(unsigned int node, const std::vector<unsigned int>& ids, unsigned int mat)
			{
				std::unordered_map<unsigned long long, unsigned int> local;
				std::vector<unsigned int> local_verts;
				const auto base_count = static_cast<unsigned int>(verts.size() / 3);
				const auto seg = base_count / 1024;
				const auto seg_base = seg * 1024;

				if (seg > 255)
				{
					overflow = true;
					dropped += ids.size();
				}

				nodes[node].childCount = 0;
				nodes[node].materialIndex = static_cast<unsigned short>(mat);

				if (overflow)
				{
					zonetool::h1::CollisionPartition p{};
					p.triCount = 0;
					p.borderCount = 0;
					p.firstVertSegment = 255;
					p.firstTri = static_cast<int>(tri_indices.size() / 3);
					p.borders = nullptr;
					nodes[node].u.partitionIndex = static_cast<int>(partitions.size());
					partitions.push_back(p);
					return;
				}

				const auto first_tri = static_cast<int>(tri_indices.size() / 3);
				std::vector<unsigned short> idx;
				for (const auto id : ids)
				{
					for (int v = 0; v < 3; v++)
					{
						const auto* pt = tris[id].p[v];
						const auto qx = static_cast<long long>(std::llround(pt[0] * 64.0f));
						const auto qy = static_cast<long long>(std::llround(pt[1] * 64.0f));
						const auto qz = static_cast<long long>(std::llround(pt[2] * 64.0f));
						const unsigned long long key = (static_cast<unsigned long long>(qx & 0x1FFFFF) << 42) |
							(static_cast<unsigned long long>(qy & 0x1FFFFF) << 21) | static_cast<unsigned long long>(qz & 0x1FFFFF);
						const auto it = local.find(key);
						unsigned int gi;
						if (it == local.end())
						{
							gi = base_count + static_cast<unsigned int>(local_verts.size());
							local_verts.push_back(gi);
							local.emplace(key, gi);
							verts.push_back(pt[0]);
							verts.push_back(pt[1]);
							verts.push_back(pt[2]);
						}
						else
						{
							gi = it->second;
						}
						idx.push_back(static_cast<unsigned short>(gi - seg_base));
					}
				}
				for (const auto i : idx) tri_indices.push_back(i);

				zonetool::h1::CollisionPartition p{};
				p.triCount = static_cast<unsigned char>(ids.size());
				p.borderCount = 0;
				p.firstVertSegment = static_cast<unsigned char>(seg);
				p.firstTri = first_tri;
				p.borders = nullptr;
				nodes[node].u.partitionIndex = static_cast<int>(partitions.size());
				partitions.push_back(p);
			}

			void build(unsigned int node, std::vector<unsigned int> ids, unsigned int mat, int depth)
			{
				float mn[3], mx[3];
				bounds_of(ids, mn, mx);
				set_bounds(node, mn, mx);
				nodes[node].materialIndex = static_cast<unsigned short>(mat);

				if (ids.size() <= 255 || depth > 40)
				{
					if (ids.size() > 255)
					{
						const auto n = (ids.size() + 254) / 255;
						const auto first = static_cast<unsigned int>(nodes.size());
						nodes.resize(nodes.size() + n);
						nodes[node].childCount = static_cast<unsigned short>(n);
						nodes[node].u.firstChildIndex = static_cast<int>(first);
						for (size_t c = 0; c < n; c++)
						{
							std::vector<unsigned int> sub(ids.begin() + c * 255, ids.begin() + std::min(ids.size(), (c + 1) * 255));
							float smn[3], smx[3];
							bounds_of(sub, smn, smx);
							set_bounds(first + static_cast<unsigned int>(c), smn, smx);
							make_leaf(first + static_cast<unsigned int>(c), sub, mat);
						}
						return;
					}
					make_leaf(node, ids, mat);
					return;
				}

				int axis = 0;
				const float ext[3] = {mx[0] - mn[0], mx[1] - mn[1], mx[2] - mn[2]};
				if (ext[1] > ext[axis]) axis = 1;
				if (ext[2] > ext[axis]) axis = 2;
				const auto mid = ids.begin() + ids.size() / 2;
				std::nth_element(ids.begin(), mid, ids.end(), [&](unsigned int a, unsigned int b) { return tris[a].c[axis] < tris[b].c[axis]; });
				std::vector<unsigned int> left(ids.begin(), mid), right(mid, ids.end());
				ids.clear();
				ids.shrink_to_fit();

				const auto first = static_cast<unsigned int>(nodes.size());
				nodes.resize(nodes.size() + 2);
				nodes[node].childCount = 2;
				nodes[node].u.firstChildIndex = static_cast<int>(first);
				build(first, std::move(left), mat, depth + 1);
				build(first + 1, std::move(right), mat, depth + 1);
			}
		};

		unsigned int surface_type_for(const std::string& n)
		{
			static const std::pair<const char*, unsigned int> table[] = {
				{"grass", 10}, {"dirt", 6}, {"sand", 19}, {"gravel", 11}, {"mud", 15}, {"snow", 20}, {"ice", 12},
				{"wood", 22}, {"metal", 13}, {"grate", 14}, {"glass", 9}, {"brick", 2}, {"rock", 18}, {"stone", 18},
				{"plaster", 17}, {"carpet", 3}, {"cloth", 4}, {"fabric", 4}, {"paper", 16}, {"asphalt", 23},
				{"ceramic", 24}, {"tile", 24}, {"plastic", 25}, {"rubber", 26}, {"bark", 1}, {"foliage", 8},
				{"concrete", 5}, {"cement", 5}, {"deck", 13}, {"hull", 13}, {"ship", 13},
			};
			for (const auto& e : table)
			{
				if (n.find(e.first) != std::string::npos) return e.second;
			}
			return 5;
		}

		int h1_contents_from_bo2(int bo2)
		{
			std::uint32_t h1 = 0;
			for (const auto bit : {CONTENTS_SOLID, CONTENTS_PLAYERCLIP, CONTENTS_CLIPSHOT})
			{
				if (static_cast<std::uint32_t>(bo2) & bit) h1 |= bit;
			}
			return static_cast<int>(h1);
		}

		// Whether a surface is collidable: visible solid kinds only.
		bool solid(std::uint32_t k)
		{
			return k == K_OPAQUE || k == K_ALPHATEST;
		}

		zonetool::h1::clipMap_t* make_clipmap(const map_in& in, const std::vector<unsigned int>& order, utils::memory::allocator& allocator)
		{
			ZONETOOL_INFO("generating collision from the world triangles...");
			const auto h1_asset = allocator.allocate<zonetool::h1::clipMap_t>();
			h1_asset->name = allocator.duplicate_string("maps/mp/" + in.name + ".d3dbsp");
			h1_asset->isInUse = 0;

			builder b;
			std::vector<std::string> mat_names;
			std::unordered_map<std::uint32_t, unsigned int> mat_lookup;

			for (const auto surf_idx : order)
			{
				const auto& s = in.surfaces[surf_idx];
				if (s.material >= in.materials.size() || !solid(in.materials[s.material].kind)) continue;
				auto it = mat_lookup.find(s.material);
				unsigned int mi;
				if (it == mat_lookup.end())
				{
					mi = static_cast<unsigned int>(mat_names.size());
					mat_names.push_back(in.materials[s.material].name);
					mat_lookup.emplace(s.material, mi);
				}
				else
				{
					mi = it->second;
				}
				for (std::uint32_t t = 0; t < s.tri_count; t++)
				{
					tri_t tri{};
					tri.mat = mi;
					bool ok = true;
					for (int v = 0; v < 3; v++)
					{
						const auto ii = s.first_index + t * 3 + v;
						if (ii >= in.indices.size()) { ok = false; break; }
						const auto vi = static_cast<size_t>(s.base_vertex) + in.indices[ii];
						if (vi >= in.vertices.size()) { ok = false; break; }
						std::memcpy(tri.p[v], in.vertices[vi].xyz, sizeof(float) * 3);
					}
					if (!ok) continue;
					const float e1[3] = {tri.p[1][0] - tri.p[0][0], tri.p[1][1] - tri.p[0][1], tri.p[1][2] - tri.p[0][2]};
					const float e2[3] = {tri.p[2][0] - tri.p[0][0], tri.p[2][1] - tri.p[0][1], tri.p[2][2] - tri.p[0][2]};
					const float nx = e1[1] * e2[2] - e1[2] * e2[1], ny = e1[2] * e2[0] - e1[0] * e2[2], nz = e1[0] * e2[1] - e1[1] * e2[0];
					if (nx * nx + ny * ny + nz * nz < 1e-6f) continue;
					for (int k = 0; k < 3; k++) tri.c[k] = (tri.p[0][k] + tri.p[1][k] + tri.p[2][k]) / 3.0f;
					b.tris.push_back(tri);
				}
			}

			// Black Ops II's own collision, when exported: far fewer triangles than the render mesh (no budget cut),
			// stairs as the ramps and clip brushes the map was made with, props as boxes, and per-material contents
			// (0x1 solid, 0x10000 player clip, 0x2000 bullet-only clip...). Names get a contents suffix when not plain solid.
			std::unordered_map<std::string, int> col_contents;
			if (!in.col_path.empty() && !std::getenv("BO2_COL_RENDER"))
			{
				std::ifstream cf(in.col_path, std::ios::binary);
				char magic[8]{};
				cf.read(magic, 8);
				if (cf && std::memcmp(magic, "BO2COL01", 8) == 0)
				{
					const bool all_solid = std::getenv("BO2_COL_ALLSOLID") != nullptr;
					std::uint32_t nm = 0;
					cf.read(reinterpret_cast<char*>(&nm), 4);
					std::vector<std::string> cnames(nm);
					std::vector<int> ccont(nm);
					for (std::uint32_t i = 0; i < nm; i++)
					{
						std::uint16_t len = 0;
						cf.read(reinterpret_cast<char*>(&len), 2);
						std::string n(len, '\0');
						cf.read(n.data(), len);
						std::int32_t sfl = 0, cfl = 0;
						cf.read(reinterpret_cast<char*>(&sfl), 4);
						cf.read(reinterpret_cast<char*>(&cfl), 4);
						ccont[i] = all_solid ? (cfl != 0 ? static_cast<int>(CONTENTS_SOLID) : 0) : h1_contents_from_bo2(cfl);
						if (ccont[i] != 1 && ccont[i] != 0)
						{
							char suf[16];
							std::snprintf(suf, sizeof(suf), "_c%x", ccont[i]);
							n += suf;
						}
						cnames[i] = n;
					}
					std::uint32_t nt = 0;
					cf.read(reinterpret_cast<char*>(&nt), 4);
					b.tris.clear();
					mat_names.clear();
					std::unordered_map<std::string, unsigned int> name_idx;
					size_t skipped = 0;
					for (std::uint32_t t = 0; t < nt && cf; t++)
					{
						float p[9];
						std::uint16_t m = 0, src = 0;
						cf.read(reinterpret_cast<char*>(p), 36);
						cf.read(reinterpret_cast<char*>(&m), 2);
						cf.read(reinterpret_cast<char*>(&src), 2);
						if (m >= nm || ccont[m] == 0) { skipped++; continue; }
						bool too_far = false;
						for (int k = 0; k < 9; k++) if (std::fabs(p[k]) > 60000.0f) too_far = true;
						if (too_far) { skipped++; continue; }
						auto it = name_idx.find(cnames[m]);
						if (it == name_idx.end())
						{
							it = name_idx.emplace(cnames[m], static_cast<unsigned int>(mat_names.size())).first;
							mat_names.push_back(cnames[m]);
							col_contents[cnames[m]] = ccont[m];
						}
						tri_t tri{};
						tri.mat = it->second;
						std::memcpy(tri.p, p, sizeof(p));
						for (int k = 0; k < 3; k++) tri.c[k] = (tri.p[0][k] + tri.p[1][k] + tri.p[2][k]) / 3.0f;
						b.tris.push_back(tri);
					}
					ZONETOOL_INFO("collision from %s: %llu triangles (%llu skipped)", in.col_path.c_str(), static_cast<unsigned long long>(b.tris.size()), static_cast<unsigned long long>(skipped));
				}
			}

			ZONETOOL_INFO("collision triangles: %llu, materials: %llu", static_cast<unsigned long long>(b.tris.size()), static_cast<unsigned long long>(mat_names.size()));
			if (b.tris.empty() || mat_names.empty()) mat_names.push_back("default");

			// The clipmap vertex pool is limited to 256 segments of 1024 verts, so keep only
			// the largest triangles (floors, walls, decks) when the map exceeds the budget.
			{
				size_t tri_budget = 170000;
					if (const char* e = std::getenv("BO2_TRI_BUDGET")) tri_budget = static_cast<size_t>(std::strtoull(e, nullptr, 10));
				if (b.tris.size() > tri_budget)
				{
					auto area2 = [](const tri_t& t)
					{
						const float e1[3] = {t.p[1][0] - t.p[0][0], t.p[1][1] - t.p[0][1], t.p[1][2] - t.p[0][2]};
						const float e2[3] = {t.p[2][0] - t.p[0][0], t.p[2][1] - t.p[0][1], t.p[2][2] - t.p[0][2]};
						const float nx = e1[1] * e2[2] - e1[2] * e2[1], ny = e1[2] * e2[0] - e1[0] * e2[2], nz = e1[0] * e2[1] - e1[1] * e2[0];
						return nx * nx + ny * ny + nz * nz;
					};
					std::nth_element(b.tris.begin(), b.tris.begin() + tri_budget, b.tris.end(),
						[&](const tri_t& a, const tri_t& c) { return area2(a) > area2(c); });
					ZONETOOL_INFO("collision budget: dropping %llu smallest triangles", static_cast<unsigned long long>(b.tris.size() - tri_budget));
					b.tris.resize(tri_budget);
				}
			}

			// full extent of the solid world before the budget, used by BO2_COL_BOUNDS
			float full_mn[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, full_mx[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (const auto& v : in.vertices)
			{
				for (int k = 0; k < 3; k++)
				{
					if (std::fabs(v.xyz[k]) > 60000.0f) continue;
					full_mn[k] = std::min(full_mn[k], v.xyz[k]);
					full_mx[k] = std::max(full_mx[k], v.xyz[k]);
				}
			}

			// Keep only the materials that still own triangles: unused clip materials freeze the H1 server
			// (match clock and team select stop), seen on mp_carrier with 441 materials of which 91 had no triangles.
			if (!std::getenv("BO2_COL_NO_COMPACT") && !b.tris.empty())
			{
				std::vector<int> remap(mat_names.size(), -1);
				std::vector<std::string> kept;
				for (auto& t : b.tris)
				{
					if (remap[t.mat] < 0) { remap[t.mat] = static_cast<int>(kept.size()); kept.push_back(mat_names[t.mat]); }
					t.mat = static_cast<unsigned int>(remap[t.mat]);
				}
				ZONETOOL_INFO("collision materials compacted: %llu -> %llu", static_cast<unsigned long long>(mat_names.size()), static_cast<unsigned long long>(kept.size()));
				mat_names.swap(kept);
			}

			std::vector<std::vector<unsigned int>> groups(mat_names.size());
			for (unsigned int i = 0; i < b.tris.size(); i++) groups[b.tris[i].mat].push_back(i);
			std::vector<unsigned int> used;
			for (unsigned int m = 0; m < groups.size(); m++) if (!groups[m].empty()) used.push_back(m);

			b.nodes.resize(1 + used.size());
			b.nodes[0].childCount = static_cast<unsigned short>(used.size());
			b.nodes[0].u.firstChildIndex = 1;
			float wmn[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, wmx[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (size_t g = 0; g < used.size(); g++)
			{
				b.build(1 + static_cast<unsigned int>(g), std::move(groups[used[g]]), used[g], 0);
				for (int k = 0; k < 3; k++)
				{
					const auto& n = b.nodes[1 + g];
					wmn[k] = std::min(wmn[k], n.midPoint[k] - n.halfSize[k]);
					wmx[k] = std::max(wmx[k], n.midPoint[k] + n.halfSize[k]);
				}
			}
			if (used.size() > 2)
			{
				// Engine traversal keeps child ranges on a 63-entry stack: keep the fan-out at 2.
				unsigned int lvl_first = 1;
				auto lvl_count = static_cast<unsigned int>(used.size());
				while (lvl_count > 2)
				{
					const auto parents = (lvl_count + 1) / 2;
					const auto new_first = static_cast<unsigned int>(b.nodes.size());
					b.nodes.resize(b.nodes.size() + parents);
					for (unsigned int pi = 0; pi < parents; pi++)
					{
						const auto c0 = lvl_first + pi * 2;
						const auto cn = std::min(2u, lvl_count - pi * 2);
						float mn[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, mx[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
						for (unsigned int ci = 0; ci < cn; ci++)
						{
							const auto& cnode = b.nodes[c0 + ci];
							for (int k = 0; k < 3; k++)
							{
								mn[k] = std::min(mn[k], cnode.midPoint[k] - cnode.halfSize[k]);
								mx[k] = std::max(mx[k], cnode.midPoint[k] + cnode.halfSize[k]);
							}
						}
						auto& pn = b.nodes[new_first + pi];
						pn = {};
						b.set_bounds(new_first + pi, mn, mx);
						pn.materialIndex = 0;
						pn.childCount = static_cast<unsigned short>(cn);
						pn.u.firstChildIndex = static_cast<int>(c0);
					}
					lvl_first = new_first;
					lvl_count = parents;
				}
				b.nodes[0].childCount = static_cast<unsigned short>(lvl_count);
				b.nodes[0].u.firstChildIndex = static_cast<int>(lvl_first);
			}
			if (used.empty())
			{
				for (int k = 0; k < 3; k++) { wmn[k] = -16.0f; wmx[k] = 16.0f; }
				b.nodes.resize(1);
				b.nodes[0].childCount = 0;
				zonetool::h1::CollisionPartition p{};
				b.nodes[0].u.partitionIndex = 0;
				b.partitions.push_back(p);
				b.verts = {0, 0, 0};
				b.tri_indices = {};
			}
			if (std::getenv("BO2_COL_BOUNDS"))
			{
				for (int k = 0; k < 3; k++)
				{
					wmn[k] = std::min(wmn[k], full_mn[k] - 256.0f);
					wmx[k] = std::max(wmx[k], full_mx[k] + 256.0f);
				}
				ZONETOOL_INFO("collision world bounds: %f %f %f .. %f %f %f", wmn[0], wmn[1], wmn[2], wmx[0], wmx[1], wmx[2]);
			}
			for (int k = 0; k < 3; k++)
			{
				b.nodes[0].midPoint[k] = (wmn[k] + wmx[k]) * 0.5f;
				b.nodes[0].halfSize[k] = (wmx[k] - wmn[k]) * 0.5f;
			}

			ZONETOOL_INFO("collision: nodes %llu, partitions %llu, verts %llu, tris %llu%s",
				static_cast<unsigned long long>(b.nodes.size()), static_cast<unsigned long long>(b.partitions.size()),
				static_cast<unsigned long long>(b.verts.size() / 3), static_cast<unsigned long long>(b.tri_indices.size() / 3),
				b.overflow ? " (VERT SEGMENT OVERFLOW, geometry dropped)" : "");

			auto* info = &h1_asset->info;
			info->planeCount = 0;
			info->planes = nullptr;
			info->numMaterials = static_cast<unsigned int>(mat_names.size());
			info->materials = allocator.allocate_array<zonetool::h1::ClipMaterial>(info->numMaterials);
			for (unsigned int i = 0; i < info->numMaterials; i++)
			{
				info->materials[i].name = allocator.duplicate_string(mat_names[i]);
				info->materials[i].surfaceFlags = static_cast<int>(surface_type_for(mat_names[i]) << 20);
				const auto cc = col_contents.find(mat_names[i]);
				info->materials[i].contents = cc != col_contents.end() ? cc->second : 1;
			}

			info->bCollisionTree.leafbrushNodesCount = 1;
			info->bCollisionTree.leafbrushNodes = allocator.allocate_array<zonetool::h1::cLeafBrushNode_s>(1);
			info->bCollisionTree.numLeafBrushes = 0;
			info->bCollisionTree.leafbrushes = nullptr;

			info->pCollisionTree.aabbTreeCount = static_cast<int>(b.nodes.size());
			info->pCollisionTree.aabbTrees = allocator.allocate_array<zonetool::h1::CollisionAabbTree>(b.nodes.size());
			std::memcpy(info->pCollisionTree.aabbTrees, b.nodes.data(), b.nodes.size() * sizeof(zonetool::h1::CollisionAabbTree));

			info->sCollisionTree.numStaticModels = 0;
			info->sCollisionTree.smodelNodeCount = 1;
			info->sCollisionTree.smodelNodes = allocator.allocate_array<zonetool::h1::SModelAabbNode>(1);
			for (int k = 0; k < 3; k++)
			{
				info->sCollisionTree.smodelNodes[0].bounds.midPoint[k] = b.nodes[0].midPoint[k];
				info->sCollisionTree.smodelNodes[0].bounds.halfSize[k] = b.nodes[0].halfSize[k];
			}
			info->sCollisionTree.smodelNodes[0].firstChild = 0;
			info->sCollisionTree.smodelNodes[0].childCount = 0;

			info->bCollisionData.numBrushSides = 0;
			info->bCollisionData.brushSides = nullptr;
			info->bCollisionData.numBrushEdges = 0;
			info->bCollisionData.brushEdges = nullptr;
			info->bCollisionData.numBrushes = 0;
			info->bCollisionData.brushes = nullptr;
			info->bCollisionData.brushBounds = nullptr;
			info->bCollisionData.brushContents = nullptr;

			const auto vert_count = static_cast<unsigned int>(b.verts.size() / 3);
			info->pCollisionData.vertCount = vert_count;
			info->pCollisionData.verts = reinterpret_cast<zonetool::h1::vec3_t*>(allocator.allocate_array<float>(std::max<size_t>(vert_count, 1) * 3));
			std::memcpy(info->pCollisionData.verts, b.verts.data(), vert_count * sizeof(float) * 3);

			const auto tri_count = static_cast<int>(b.tri_indices.size() / 3);
			info->pCollisionData.triCount = tri_count;
			info->pCollisionData.triIndices = allocator.allocate_array<unsigned short>(std::max<size_t>(b.tri_indices.size(), 1));
			std::memcpy(info->pCollisionData.triIndices, b.tri_indices.data(), b.tri_indices.size() * sizeof(unsigned short));

			const size_t walk_bytes = (((static_cast<size_t>(tri_count) + 2 * static_cast<size_t>(tri_count)) + 31) >> 3) & 0x1FFFFFFC;
			info->pCollisionData.triEdgeIsWalkable = allocator.allocate_array<unsigned char>(std::max<size_t>(walk_bytes, 4));
			std::memset(info->pCollisionData.triEdgeIsWalkable, 0xFF, std::max<size_t>(walk_bytes, 4));

			info->pCollisionData.borderCount = 0;
			info->pCollisionData.borders = nullptr;
			info->pCollisionData.partitionCount = static_cast<int>(b.partitions.size());
			info->pCollisionData.partitions = allocator.allocate_array<zonetool::h1::CollisionPartition>(b.partitions.size());
			std::memcpy(info->pCollisionData.partitions, b.partitions.data(), b.partitions.size() * sizeof(zonetool::h1::CollisionPartition));

			info->sCollisionData.numStaticModels = 0;
			info->sCollisionData.staticModelList = nullptr;

			h1_asset->pInfo = &h1_asset->info;

			zonetool::h1::Bounds world{};
			for (int k = 0; k < 3; k++)
			{
				world.midPoint[k] = b.nodes[0].midPoint[k];
				world.halfSize[k] = b.nodes[0].halfSize[k];
			}

			h1_asset->numNodes = 1;
			h1_asset->nodes = allocator.allocate_array<zonetool::h1::cNode_t>(1);
			h1_asset->nodes[0].plane = allocator.allocate<zonetool::h1::cplane_s>();
			h1_asset->nodes[0].plane->normal[2] = 1.0f;
			h1_asset->nodes[0].plane->dist = 1.0e6f;
			h1_asset->nodes[0].plane->type = 2;
			h1_asset->nodes[0].children[0] = -2;
			h1_asset->nodes[0].children[1] = -2;

			h1_asset->numLeafs = 2;
			h1_asset->leafs = allocator.allocate_array<zonetool::h1::cLeaf_t>(2);
			h1_asset->leafs[1].firstCollAabbIndex = used.empty() ? 0 : 1; // per-material roots (CM_TraceThroughAabbTree 0x4CFFE0)
			h1_asset->leafs[1].collAabbCount = used.empty() ? 1 : static_cast<unsigned int>(used.size());
			h1_asset->leafs[1].brushContents = 0;
			h1_asset->leafs[1].terrainContents = 0;
			for (unsigned int i = 0; i < info->numMaterials; i++) h1_asset->leafs[1].terrainContents |= info->materials[i].contents;
			h1_asset->leafs[1].bounds = world;
			h1_asset->leafs[1].leafBrushNode = 0;

			h1_asset->numSubModels = 1;
			h1_asset->cmodels = allocator.allocate_array<zonetool::h1::cmodel_t>(1);
			h1_asset->cmodels[0].bounds = world;
			h1_asset->cmodels[0].radius = std::sqrt(world.halfSize[0] * world.halfSize[0] + world.halfSize[1] * world.halfSize[1] + world.halfSize[2] * world.halfSize[2]);
			h1_asset->cmodels[0].info = nullptr;
			h1_asset->cmodels[0].leaf = h1_asset->leafs[1];

			h1_asset->mapEnts = allocator.allocate<zonetool::h1::MapEnts>();
			h1_asset->mapEnts->name = h1_asset->name;

			h1_asset->stageCount = 1;
			h1_asset->stages = allocator.allocate_array<zonetool::h1::Stage>(1);
			h1_asset->stages[0].name = allocator.duplicate_string("unknown");
			h1_asset->stages[0].sunPrimaryLightIndex = 1; // view sun light (sub_6B0860, sub_1C71B0)
			h1_asset->stages[0].triggerIndex = 1024;
			h1_asset->stages[0].radiometricScale = 0.001f;
			h1_asset->checksum = 0;
			return h1_asset;
		}

		// ---- the visible world ----

		int probe_at(const map_in& in, const float (&p)[3])
		{
			int best = 0;
			auto best_size = FLT_MAX;
			for (const auto& v : in.probe_volumes)
			{
				const float d[3] = {p[0] - v.origin[0], p[1] - v.origin[1], p[2] - v.origin[2]};
				auto inside = true;
				for (int a = 0; a < 3 && inside; a++)
				{
					const auto l = d[0] * v.axes[a][0] + d[1] * v.axes[a][1] + d[2] * v.axes[a][2];
					inside = l <= v.extent_pos[a] && l >= -v.extent_neg[a];
				}
				if (!inside) continue;
				const auto size = (v.extent_pos[0] + v.extent_neg[0]) * (v.extent_pos[1] + v.extent_neg[1]) * (v.extent_pos[2] + v.extent_neg[2]);
				if (size < best_size)
				{
					best_size = size;
					best = static_cast<int>(v.probe);
				}
			}
			return best;
		}

		void split_surfaces_by_probe(map_in& in)
		{
			if (in.probe_volumes.empty()) return;
			const auto surface_count = in.surfaces.size();
			const auto vertex_count_before = in.vertices.size();
			size_t split = 0;
			for (size_t si = 0; si < surface_count; si++)
			{
				const auto s = in.surfaces[si];
				if (s.material >= in.materials.size()) continue;
				const auto kind = in.materials[s.material].kind;
				if (kind == K_SKIP || kind == K_WATER) continue;
				if (s.tri_count == 0 || s.vertex_count == 0 || s.vertex_count > 0xFFFF) continue;
				if (static_cast<size_t>(s.first_index) + s.tri_count * 3ull > in.indices.size()) continue;
				if (static_cast<size_t>(s.base_vertex) + s.vertex_count > in.vertices.size()) continue;

				std::vector<int> tri_probe(s.tri_count);
				auto valid = true;
				for (std::uint32_t t = 0; t < s.tri_count && valid; t++)
				{
					float c[3] = {0.0f, 0.0f, 0.0f};
					for (int k = 0; k < 3; k++)
					{
						const auto vi = in.indices[s.first_index + t * 3 + k];
						if (vi >= s.vertex_count) { valid = false; break; }
						const auto& v = in.vertices[static_cast<size_t>(s.base_vertex) + vi];
						for (int a = 0; a < 3; a++) c[a] += v.xyz[a] / 3.0f;
					}
					if (valid) tri_probe[t] = probe_at(in, c);
				}
				if (!valid) continue;

				std::map<int, std::vector<std::uint32_t>> groups;
				for (std::uint32_t t = 0; t < s.tri_count; t++) groups[tri_probe[t]].push_back(t);
				if (groups.size() == 1)
				{
					in.surfaces[si].probe = groups.begin()->first;
					continue;
				}

				split++;
				auto first_group = true;
				for (const auto& [probe, tris] : groups)
				{
					surface_in piece = s;
					piece.probe = probe;
					piece.base_vertex = static_cast<std::uint32_t>(in.vertices.size());
					piece.first_index = static_cast<std::uint32_t>(in.indices.size());
					piece.tri_count = static_cast<std::uint32_t>(tris.size());
					std::fill(std::begin(piece.mins), std::end(piece.mins), FLT_MAX);
					std::fill(std::begin(piece.maxs), std::end(piece.maxs), -FLT_MAX);
					std::unordered_map<std::uint16_t, std::uint16_t> remap;
					for (const auto t : tris)
					{
						for (int k = 0; k < 3; k++)
						{
							const auto vi = in.indices[s.first_index + t * 3 + k];
							auto it = remap.find(vi);
							if (it == remap.end())
							{
								const auto nv = static_cast<std::uint16_t>(remap.size());
								it = remap.emplace(vi, nv).first;
								const auto v = in.vertices[static_cast<size_t>(s.base_vertex) + vi];
								for (int a = 0; a < 3; a++)
								{
									piece.mins[a] = std::min(piece.mins[a], v.xyz[a]);
									piece.maxs[a] = std::max(piece.maxs[a], v.xyz[a]);
								}
								in.vertices.push_back(v);
							}
							in.indices.push_back(it->second);
						}
					}
					piece.vertex_count = static_cast<std::uint32_t>(remap.size());
					if (first_group) in.surfaces[si] = piece;
					else in.surfaces.push_back(piece);
					first_group = false;
				}
			}
			ZONETOOL_INFO("importmap: reflection probe volumes split %zu surfaces into %zu (%zu vertices added)",
				split, split + in.surfaces.size() - surface_count, in.vertices.size() - vertex_count_before);
		}

		unsigned int category(std::uint32_t k)
		{
			if (k == K_OPAQUE || k == K_ALPHATEST) return 0;
			if (k == K_DECAL) return 1;
			return 2; // blend, glass
		}

		zonetool::h1::GfxWorld* make_gfxworld(const map_in& in, const std::vector<unsigned int>& order, utils::memory::allocator& allocator)
		{
			auto* w = allocator.allocate<zonetool::h1::GfxWorld>();
			const auto map_name = "maps/mp/" + in.name + ".d3dbsp";
			w->name = allocator.duplicate_string(map_name);
			w->baseName = allocator.duplicate_string(in.name);
			w->bspVersion = 111;

			const auto surface_count = static_cast<unsigned int>(order.size());
			w->surfaceCount = surface_count;

			// One plane, one node, one cell.
			w->planeCount = 1;
			w->nodeCount = 1;
			w->skyCount = 0;
			w->skies = nullptr;
			{
				// The sky: surfaces of the material "bo2_sky" (a box the port script adds to the .h1map) drawn as H1's
				// sky, its cube picture being the material's colour picture in the .mats.tsv (a donor map's sky).
				std::vector<int> sky_surfs;
				std::string sky_image;
				float lo[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, hi[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
				for (unsigned int p = 0; p < surface_count; p++)
				{
					const auto& s = in.surfaces[order[p]];
					const auto& m = in.materials[s.material];
					if (m.name != "bo2_sky") continue;
					sky_surfs.push_back(static_cast<int>(p));
					if (sky_image.empty()) sky_image = m.col;
					for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], s.mins[k]); hi[k] = std::max(hi[k], s.maxs[k]); }
				}
				if (!sky_surfs.empty() && !sky_image.empty())
				{
					w->skyCount = 1;
					w->skies = allocator.allocate_array<zonetool::h1::GfxSky>(1);
					auto& sky = w->skies[0];
					sky.skySurfCount = static_cast<int>(sky_surfs.size());
					sky.skyStartSurfs = allocator.allocate_array<int>(sky_surfs.size());
					std::memcpy(sky.skyStartSurfs, sky_surfs.data(), sky_surfs.size() * sizeof(int));
					sky.skyImage = allocator.allocate<zonetool::h1::GfxImage>();
					sky.skyImage->name = allocator.duplicate_string(sky_image);
					sky.skySamplerState = 243;
					for (int k = 0; k < 3; k++)
					{
						sky.bounds.midPoint[k] = (lo[k] + hi[k]) * 0.5f;
						sky.bounds.halfSize[k] = (hi[k] - lo[k]) * 0.5f;
					}
					ZONETOOL_INFO("importmap %s: sky of %d surfaces, picture %s", in.name.c_str(), sky.skySurfCount, sky_image.c_str());
				}
			}
			w->lastSunPrimaryLightIndex = 1;
			w->primaryLightCount = 2;
			w->primaryLightEnvCount = 2;
			w->sortKeyLitDecal = 7;
			w->sortKeyEffectDecal = 43;
			w->sortKeyTopDecal = 17;
			w->sortKeyEffectAuto = 53;
			w->sortKeyDistortion = 48;
			w->sortKeyHair = 18;
			w->sortKeyEffectBlend = 33;

			w->dpvsPlanes.cellCount = 1;
			w->dpvsPlanes.planes = allocator.allocate_array<zonetool::h1::cplane_s>(1);
			w->dpvsPlanes.planes[0].normal[2] = 1.0f;
			w->dpvsPlanes.planes[0].dist = 1.0e6f;
			w->dpvsPlanes.planes[0].type = 2;
			w->dpvsPlanes.nodes = allocator.allocate_array<unsigned short>(1);
			w->dpvsPlanes.sceneEntCellBits = allocator.allocate_array<unsigned int>(1 << 9);

			// The aabb tree: a root over the whole world; its children are 2048-unit grid cells.
			struct cell_t
			{
				std::vector<unsigned int> surfaces; // positions in `order`
				float mn[3] = {FLT_MAX, FLT_MAX, FLT_MAX};
				float mx[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
			};
			std::unordered_map<unsigned long long, cell_t> grid;
			constexpr float CELL = 2048.0f;
			// Surfaces must be contiguous per cell: sort the output order by (category, cell).
			// (`order` is already sorted by category; the cell sort is stable inside it.)
			float wmn[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, wmx[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (const auto s : in.surfaces)
			{
				(void)s;
			}
			for (unsigned int p = 0; p < surface_count; p++)
			{
				const auto& s = in.surfaces[order[p]];
				for (int k = 0; k < 3; k++)
				{
					wmn[k] = std::min(wmn[k], s.mins[k]);
					wmx[k] = std::max(wmx[k], s.maxs[k]);
				}
			}
			if (surface_count == 0)
			{
				for (int k = 0; k < 3; k++) { wmn[k] = -16.0f; wmx[k] = 16.0f; }
			}
			zonetool::h1::Bounds world{};
			for (int k = 0; k < 3; k++)
			{
				world.midPoint[k] = (wmn[k] + wmx[k]) * 0.5f;
				world.halfSize[k] = (wmx[k] - wmn[k]) * 0.5f;
			}

			// Children: every run of up to 64 consecutive surfaces (they are already batched in space by the exporter).
			constexpr unsigned int RUN = 64;
			const auto child_count = surface_count == 0 ? 0u : (surface_count + RUN - 1) / RUN;
			(void)grid;
			(void)CELL;
			w->aabbTreeCounts = allocator.allocate_array<zonetool::h1::GfxCellTreeCount>(1);
			w->aabbTrees = allocator.allocate_array<zonetool::h1::GfxCellTree>(1);
			w->aabbTreeCounts[0].aabbTreeCount = static_cast<int>(1 + child_count);
			w->aabbTrees[0].aabbTree = allocator.allocate_array<zonetool::h1::GfxAabbTree>(1 + child_count);
			{
				auto& root = w->aabbTrees[0].aabbTree[0];
				std::memcpy(&root.bounds, &world, sizeof(world));
				root.startSurfIndex = 0;
				root.surfaceCount = static_cast<unsigned short>(std::min<unsigned int>(surface_count, 0xFFFF)); // sun-lit cell bits read the root range (sub_65F8B0)
				root.childCount = static_cast<unsigned short>(std::min<unsigned int>(child_count, 0xFFFF));
				root.childrenOffset = static_cast<int>(sizeof(zonetool::h1::GfxAabbTree));
				root.smodelIndexCount = 0;
				root.smodelIndexes = nullptr;
				for (unsigned int c = 0; c < child_count; c++)
				{
					auto& n = w->aabbTrees[0].aabbTree[1 + c];
					const auto first = c * RUN;
					const auto count = std::min(RUN, surface_count - first);
					float mn[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, mx[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
					for (unsigned int p = first; p < first + count; p++)
					{
						const auto& s = in.surfaces[order[p]];
						for (int k = 0; k < 3; k++)
						{
							mn[k] = std::min(mn[k], s.mins[k]);
							mx[k] = std::max(mx[k], s.maxs[k]);
						}
					}
					for (int k = 0; k < 3; k++)
					{
						n.bounds.midPoint[k] = (mn[k] + mx[k]) * 0.5f;
						n.bounds.halfSize[k] = (mx[k] - mn[k]) * 0.5f;
					}
					n.startSurfIndex = static_cast<int>(first);
					n.surfaceCount = static_cast<unsigned short>(count);
					n.childCount = 0;
					n.childrenOffset = 0;
					n.smodelIndexCount = 0;
					n.smodelIndexes = nullptr;
				}
			}

			w->cells = allocator.allocate_array<zonetool::h1::GfxCell>(1);
			std::memcpy(&w->cells[0].bounds, &world, sizeof(world));
			w->cells[0].portalCount = 0;
			w->cells[0].portals = nullptr;
			w->cells[0].reflectionProbeCount = 0;
			w->cells[0].reflectionProbes = nullptr;
			w->cells[0].reflectionProbeReferenceCount = 0;
			w->cells[0].reflectionProbeReferences = nullptr;
			w->portalGroupCount = 0;
			w->portalGroup = nullptr;
			w->portalDistanceAnchorCount = 0;
			w->portalDistanceAnchorsAndCloseDistSquared = nullptr;

			// Reflection probe and lightmap placeholders (images the port script copies in).
			{
				const auto np = static_cast<unsigned int>(1 + in.probes.size());
				w->draw.reflectionProbeCount = np;
				w->draw.reflectionProbes = allocator.allocate_array<zonetool::h1::GfxImage*>(np);
				w->draw.reflectionProbeOrigins = allocator.allocate_array<zonetool::h1::GfxReflectionProbe>(np);
				w->draw.reflectionProbeTextures = allocator.allocate_array<zonetool::h1::GfxRawTexture>(np);
				for (unsigned int i = 0; i < np; i++)
				{
					w->draw.reflectionProbes[i] = allocator.allocate<zonetool::h1::GfxImage>();
					w->draw.reflectionProbes[i]->name = allocator.duplicate_string(("*reflection_probe" + std::to_string(i)).c_str());
					if (i > 0) for (int k = 0; k < 3; k++) w->draw.reflectionProbeOrigins[i].origin[k] = in.probes[i - 1][k];
				}
				w->cells[0].reflectionProbeCount = static_cast<unsigned char>(std::min(np, 255u));
				w->cells[0].reflectionProbes = allocator.allocate_array<unsigned char>(np);
				for (unsigned int i = 0; i < np && i < 255; i++) w->cells[0].reflectionProbes[i] = static_cast<unsigned char>(i);
			}
			w->draw.reflectionProbeReferenceCount = 0;
			w->draw.reflectionProbeReferenceOrigins = nullptr;
			w->draw.reflectionProbeReferences = nullptr;

			w->draw.lightmapCount = 1;
			w->draw.lightmaps = allocator.allocate_array<zonetool::h1::GfxLightmapArray>(1);
			w->draw.lightmaps[0].primary = allocator.allocate<zonetool::h1::GfxImage>();
			w->draw.lightmaps[0].primary->name = allocator.duplicate_string("*lightmap0_primary");
			w->draw.lightmaps[0].secondary = allocator.allocate<zonetool::h1::GfxImage>();
			w->draw.lightmaps[0].secondary->name = allocator.duplicate_string("*lightmap0_secondary");
			w->draw.lightmapPrimaryTextures = allocator.allocate_array<zonetool::h1::GfxRawTexture>(1);
			w->draw.lightmapSecondaryTextures = allocator.allocate_array<zonetool::h1::GfxRawTexture>(1);
			w->draw.lightmapOverridePrimary = nullptr;
			w->draw.lightmapOverrideSecondary = nullptr;
			w->draw.lightmapParameters.lightmapWidthPrimary = 1024;
			w->draw.lightmapParameters.lightmapHeightPrimary = 1024;
			w->draw.lightmapParameters.lightmapWidthSecondary = 512;
			w->draw.lightmapParameters.lightmapHeightSecondary = 512;
			w->draw.lightmapParameters.lightmapModelUnitsPerTexel = 8;
			w->draw.trisType = 0;

			// Vertices: the surfaces' ranges, concatenated in draw order; indices rebased per surface.
			std::vector<std::uint32_t> first_vertex(surface_count);
			std::uint32_t total_vertices = 0;
			for (unsigned int p = 0; p < surface_count; p++)
			{
				first_vertex[p] = total_vertices;
				total_vertices += in.surfaces[order[p]].vertex_count;
			}
			w->draw.vertexCount = total_vertices;
			w->draw.vd.vertices = allocator.allocate_array<zonetool::h1::GfxWorldVertex>(std::max<std::uint32_t>(total_vertices, 1));
			w->draw.vertexLayerDataSize = 0;
			w->draw.vld.data = allocator.allocate_array<unsigned char>(4);

			std::uint32_t total_indices = 0;
			for (unsigned int p = 0; p < surface_count; p++) total_indices += in.surfaces[order[p]].tri_count * 3;
			w->draw.indexCount = total_indices;
			w->draw.indices = allocator.allocate_array<unsigned short>(std::max<std::uint32_t>(total_indices, 1));

			// Per surface, as stock H1 maps store them: the longest triangle edge (world units; the engine's
			// tessellation/displacement path reads it) and the texture density (texture units per world unit),
			// which stock vertices carry as the magnitude of binormalSign.
			std::vector<float> surf_max_edge(surface_count, 1.0f);
			std::vector<float> surf_density(surface_count, 1.0f / 64.0f);
			for (unsigned int p = 0; p < surface_count; p++)
			{
				const auto& s = in.surfaces[order[p]];
				double world_len = 0.0, uv_len = 0.0; float max_edge = 0.0f;
				for (std::uint32_t t = 0; t < s.tri_count; t++)
				{
					std::uint32_t vi[3];
					bool ok = true;
					for (int c = 0; c < 3; c++)
					{
						const auto ii = s.first_index + t * 3 + c;
						vi[c] = ii < in.indices.size() ? in.indices[ii] : 0;
						if (vi[c] >= s.vertex_count) ok = false;
					}
					if (!ok) continue;
					for (int c = 0; c < 3; c++)
					{
						const auto& va = in.vertices[static_cast<size_t>(s.base_vertex) + vi[c]];
						const auto& vb = in.vertices[static_cast<size_t>(s.base_vertex) + vi[(c + 1) % 3]];
						const float ex = va.xyz[0] - vb.xyz[0], ey = va.xyz[1] - vb.xyz[1], ez = va.xyz[2] - vb.xyz[2];
						const float el = std::sqrt(ex * ex + ey * ey + ez * ez);
						const float eu = va.uv[0] - vb.uv[0], ev = va.uv[1] - vb.uv[1];
						world_len += el;
						uv_len += std::sqrt(eu * eu + ev * ev);
						if (el > max_edge) max_edge = el;
					}
				}
				if (max_edge > 0.0f) surf_max_edge[p] = max_edge;
				if (world_len > 0.0 && uv_len > 0.0)
				{
					surf_density[p] = static_cast<float>(std::clamp(uv_len / world_len, 1.0 / 4096.0, 1.0));
				}
			}

			std::uint32_t at_index = 0;
			for (unsigned int p = 0; p < surface_count; p++)
			{
				const auto& s = in.surfaces[order[p]];
				for (std::uint32_t k = 0; k < s.vertex_count; k++)
				{
					const auto& src = in.vertices[static_cast<size_t>(s.base_vertex) + k];
					auto& dst = w->draw.vd.vertices[first_vertex[p] + k];
					std::memcpy(dst.xyz, src.xyz, sizeof(dst.xyz));
					dst.binormalSign = src.tangent[3] < 0.0f ? -surf_density[p] : surf_density[p];
					for (int c = 0; c < 4; c++) dst.color.array[c] = src.rgba[c];
					dst.texCoord[0] = src.uv[0];
					dst.texCoord[1] = src.uv[1];
					dst.lmapCoord[0] = src.lmap[0];
					dst.lmapCoord[1] = src.lmap[1];
					float n[3] = {src.normal[0], src.normal[1], src.normal[2]};
					float t[3] = {src.tangent[0], src.tangent[1], src.tangent[2]};
					dst.normal.packed = zonetool::PackedVec::Vec3PackUnitVec_H1(n);
					dst.tangent.packed = zonetool::PackedVec::Vec3PackUnitVec_H1(t);
				}
				for (std::uint32_t k = 0; k < s.tri_count * 3; k++)
				{
					const auto ii = s.first_index + k;
					w->draw.indices[at_index + k] = ii < in.indices.size() ? in.indices[ii] : 0;
				}
				at_index += s.tri_count * 3;
			}
			w->draw.displacementParmsCount = 0;
			w->draw.displacementParms = nullptr;

			// Light grid: flat, one node (the IW7 converter's stub).
			w->lightGrid.hasLightRegions = false;
			w->lightGrid.useSkyForLowZ = false;
			w->lightGrid.lastSunPrimaryLightIndex = 0;
			w->lightGrid.colorCount = 1;
			w->lightGrid.colors = allocator.allocate_array<zonetool::h1::GfxLightGridColors>(1);
			w->lightGrid.entryCount = 1;
			w->lightGrid.entries = allocator.allocate_array<zonetool::h1::GfxLightGridEntry>(1);
			w->lightGrid.rawRowDataSize = 4;
			w->lightGrid.rawRowData = allocator.allocate_array<unsigned char>(4);
			w->lightGrid.rowDataStart = allocator.allocate_array<unsigned short>(1);
			w->lightGrid.missingGridColorIndex = 0;
			w->lightGrid.tableVersion = 0;
			w->lightGrid.paletteVersion = 0;
			w->lightGrid.stageCount = 1;
			w->lightGrid.stageLightingContrastGain = allocator.allocate_array<float>(1);
			w->lightGrid.stageLightingContrastGain[0] = 0.3f;
			for (unsigned int i = 0; i < 56; i++)
			{
				for (unsigned int j = 0; j < 3; j++)
				{
					const float c = in.grid56.size() == 56 ? in.grid56[i][j] : in.grid[j];
					w->lightGrid.colors[0].rgb[i][j] = zonetool::half_float::float_to_half(c);
					w->lightGrid.defaultLightGridColors.rgb[i][j] = zonetool::half_float::float_to_half(c);
					w->lightGrid.skyLightGridColors.rgb[i][j] = zonetool::half_float::float_to_half(c);
				}
			}
			for (auto i = 0; i < 3; i++)
			{
				auto& tree = w->lightGrid.tree[i];
				tree.index = static_cast<unsigned char>(i);
				tree.maxDepth = 0;
				tree.unused[0] = 0;
				tree.nodeCount = 1;
				tree.leafCount = 1;
				tree.p_nodeTable = allocator.allocate_array<unsigned int>(1);
				tree.leafTableSize = 4;
				tree.p_leafTable = allocator.allocate_array<unsigned char>(4);
			}
			if (!in.lgrid_path.empty() && std::getenv("BO2_NO_LGRID") == nullptr)
			{
				build_light_grid(in.lgrid_path, w->lightGrid, allocator);
			}

			// One brush model (the world).
			w->modelCount = 1;
			w->models = allocator.allocate_array<zonetool::h1::GfxBrushModel>(1);
			std::memcpy(&w->models[0].bounds, &world, sizeof(world));
			w->models[0].radius = std::sqrt(world.halfSize[0] * world.halfSize[0] + world.halfSize[1] * world.halfSize[1] + world.halfSize[2] * world.halfSize[2]);
			w->models[0].startSurfIndex = 0;
			w->models[0].surfaceCount = static_cast<unsigned short>(std::min<unsigned int>(surface_count, 0xFFFF));
			w->models[0].mdaoVolumeIndex = -1;

			std::memcpy(&w->bounds, &world, sizeof(world));
			std::memcpy(&w->shadowBounds, &world, sizeof(world));
			w->checksum = 0;
			w->materialMemoryCount = 0;
			w->materialMemory = nullptr;
			for (int i = 0; i < 4; i++) w->outdoorLookupMatrix[i][i] = 1.0f;
			w->outdoorImage = nullptr;

			// Runtime-block bit arrays the engine memsets at load.
			w->cellCasterBits = allocator.allocate_array<unsigned int>(1);
			w->cellHasSunLitSurfsBits = allocator.allocate_array<unsigned int>(1);
			w->sceneDynModel = nullptr;
			w->sceneDynBrush = nullptr;
			w->primaryLightEntityShadowVis = allocator.allocate_array<unsigned int>(0x800);
			w->primaryLightDynEntShadowVis[0] = nullptr;
			w->primaryLightDynEntShadowVis[1] = nullptr;
			w->nonSunPrimaryLightForModelDynEnt = nullptr;
			w->shadowGeom = allocator.allocate_array<zonetool::h1::GfxShadowGeometry>(w->primaryLightCount);
			w->shadowGeomOptimized = allocator.allocate_array<zonetool::h1::GfxShadowGeometry>(w->primaryLightCount);
			w->lightRegion = allocator.allocate_array<zonetool::h1::GfxLightRegion>(w->primaryLightCount);

			// dpvs
			{
				auto& d = w->dpvs;
				d.smodelCount = 0;
				d.subdivVertexLightingInfoCount = 0;
				d.subdivVertexLighting = nullptr;
				d.staticSurfaceCount = surface_count;

				// Category ranges (opaque, decal, translucent): `order` is sorted by category.
				unsigned int b0 = 0, b1 = 0, b2 = 0, e2 = surface_count;
				for (unsigned int p = 0; p < surface_count; p++)
				{
					const auto c = category(in.materials[in.surfaces[order[p]].material].kind);
					if (c == 0) b1 = p + 1;
					if (c <= 1) b2 = p + 1;
				}
				d.litOpaqueSurfsBegin = b0;
				d.litOpaqueSurfsEnd = b1;
				d.unkSurfsBegin = 0;
				d.unkSurfsEnd = 0;
				d.litDecalSurfsBegin = b1;
				d.litDecalSurfsEnd = b2;
				d.litTransSurfsBegin = b2;
				d.litTransSurfsEnd = e2;
				d.shadowCasterSurfsBegin = 0;
				d.shadowCasterSurfsEnd = 0;
				d.emissiveSurfsBegin = 0;
				d.emissiveSurfsEnd = 0;

				const auto vis_words = std::max<unsigned int>((surface_count + 31) >> 5, 1);
				d.smodelVisDataCount = 1;
				d.surfaceVisDataCount = vis_words;
				for (auto i = 0; i < 4; i++)
				{
					d.smodelVisData[i] = allocator.allocate_array<unsigned int>(1);
					d.surfaceVisData[i] = allocator.allocate_array<unsigned int>(vis_words);
					d.smodelUmbraVisData[i] = allocator.allocate_array<unsigned int>(1);
					d.surfaceUmbraVisData[i] = allocator.allocate_array<unsigned int>(vis_words);
				}
				for (auto i = 0; i < 27; i++)
				{
					d.smodelUnknownVisData[i] = allocator.allocate_array<unsigned int>(1);
					d.surfaceUnknownVisData[i] = allocator.allocate_array<unsigned int>(vis_words);
				}
				d.unknownSModelVisData1 = allocator.allocate_array<unsigned int>(1);
				d.unknownSModelVisData2 = allocator.allocate_array<unsigned int>(2);
				d.lodData = nullptr;
				d.tessellationCutoffVisData = allocator.allocate_array<unsigned int>(vis_words);

				d.sortedSurfIndex = allocator.allocate_array<unsigned int>(std::max<unsigned int>(surface_count, 1));
				for (unsigned int p = 0; p < surface_count; p++) d.sortedSurfIndex[p] = p;
				d.smodelInsts = nullptr;

				d.surfaces = allocator.allocate_array<zonetool::h1::GfxSurface>(std::max<unsigned int>(surface_count, 1));
				d.surfacesBounds = allocator.allocate_array<zonetool::h1::GfxSurfaceBounds>(std::max<unsigned int>(surface_count, 1));
				d.surfaceMaterials = allocator.allocate_array<zonetool::h1::GfxDrawSurf>(std::max<unsigned int>(surface_count, 1));

				std::unordered_map<std::uint32_t, zonetool::h1::Material*> material_ptrs;
				std::unordered_map<std::uint32_t, unsigned int> material_index;
				for (unsigned int p = 0; p < surface_count; p++)
				{
					const auto& s = in.surfaces[order[p]];
					auto& dst = d.surfaces[p];
					dst.tris.vertexLayerData = 0;
					dst.tris.firstVertex = first_vertex[p];
					dst.tris.maxEdgeLength = surf_max_edge[p];
					dst.tris.unk = -1;
					dst.tris.vertexCount = static_cast<unsigned short>(s.vertex_count);
					dst.tris.triCount = static_cast<unsigned short>(s.tri_count);
					// baseIndex: the surface's slice of the rebased index array
					std::uint32_t base = 0;
					(void)base;

					auto& mp = material_ptrs[s.material];
					if (!mp)
					{
						mp = allocator.allocate<zonetool::h1::Material>();
						mp->name = allocator.duplicate_string(in.materials[s.material].h1_name);
					}
					dst.material = mp;
					dst.laf.fields.lightmapIndex = 0;
					if (s.probe >= 0)
					{
						dst.laf.fields.reflectionProbeIndex = static_cast<unsigned char>(s.probe & 0xFF);
					}
					else
					{
						unsigned int best = 0; float bd = 3000.0f * 3000.0f;
						const float c[3] = {(s.mins[0] + s.maxs[0]) * 0.5f, (s.mins[1] + s.maxs[1]) * 0.5f, (s.mins[2] + s.maxs[2]) * 0.5f};
						for (size_t q = 0; q < in.probes.size(); q++)
						{
							const float px = in.probes[q][0] - c[0], py = in.probes[q][1] - c[1], pz = in.probes[q][2] - c[2];
							const float d2 = px * px + py * py + pz * pz;
							if (d2 < bd) { bd = d2; best = static_cast<unsigned int>(q + 1); }
						}
						dst.laf.fields.reflectionProbeIndex = static_cast<unsigned char>(best & 0xFF);
					}
					dst.laf.fields.primaryLightEnvIndex = 1; // env 1 = the sun
					// stock: opaque world surfaces carry GFX_SURFACE_CASTS_SUN_SHADOW
					dst.laf.fields.flags = (in.materials[s.material].kind == K_OPAQUE || in.materials[s.material].kind == K_ALPHATEST)
						? static_cast<unsigned char>(zonetool::h1::GFX_SURFACE_CASTS_SUN_SHADOW) : 0;
					{
						// An ocean surface (our sea or a map ocean material) is set up like the stock H1 ocean
						// (mp_bog_summer): the sun light env, surface flag 4.
						const std::string& mn = in.materials[s.material].h1_name;
						if (mn.find("ocean") != std::string::npos || (mn.size() >= 4 && mn.compare(mn.size() - 4, 4, "_sea") == 0))
						{
							dst.laf.fields.flags = 4;
						}
					}

					std::memcpy(&d.surfacesBounds[p].bounds.midPoint, &world.midPoint, 0); // set below
					for (int k = 0; k < 3; k++)
					{
						d.surfacesBounds[p].bounds.midPoint[k] = (s.mins[k] + s.maxs[k]) * 0.5f;
						d.surfacesBounds[p].bounds.halfSize[k] = (s.maxs[k] - s.mins[k]) * 0.5f;
					}

					const auto idx = material_index.emplace(s.material, static_cast<unsigned int>(material_index.size())).first->second;
					std::memset(&d.surfaceMaterials[p], 0, sizeof(d.surfaceMaterials[p]));
					d.surfaceMaterials[p].fields.objectId = static_cast<unsigned __int64>(p) & 0xFFFF;
					d.surfaceMaterials[p].fields.materialSortedIndex = static_cast<unsigned __int64>(idx) & 0x3FFF;
					d.surfaceMaterials[p].fields.primarySortKey = draws_opaque(in.materials[s.material].kind) ? 2u : 31u;
					d.surfaceMaterials[p].fields.tessellation = 0;
				}
				// baseIndex per surface
				{
					std::uint32_t at = 0;
					for (unsigned int p = 0; p < surface_count; p++)
					{
						d.surfaces[p].tris.baseIndex = at;
						at += in.surfaces[order[p]].tri_count * 3;
					}
				}

				d.surfaceCastsSunShadow = allocator.allocate_array<unsigned int>(vis_words);
				float caster_mins[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, caster_maxs[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
				for (unsigned int p = 0; p < surface_count; p++)
				{
					if (d.surfaces[p].laf.fields.flags & zonetool::h1::GFX_SURFACE_CASTS_SUN_SHADOW)
					{
						d.surfaceCastsSunShadow[p >> 5] |= 1u << (p & 31);
						const auto& caster = in.surfaces[order[p]];
						for (int k = 0; k < 3; k++)
						{
							caster_mins[k] = std::min(caster_mins[k], caster.mins[k]);
							caster_maxs[k] = std::max(caster_maxs[k], caster.maxs[k]);
						}
					}
				}
				if (caster_mins[0] <= caster_maxs[0])
				{
					for (int k = 0; k < 3; k++)
					{
						w->shadowBounds.midPoint[k] = (caster_mins[k] + caster_maxs[k]) * 0.5f;
						w->shadowBounds.halfSize[k] = (caster_maxs[k] - caster_mins[k]) * 0.5f;
					}
				}
				d.sunShadowOptCount = 0;
				d.sunSurfVisDataCount = 0;
				d.surfaceCastsSunShadowOpt = nullptr;
				d.smodelDrawInsts = nullptr;
				d.smodelLightingInsts = nullptr;
				d.surfaceDeptAndSurf = allocator.allocate_array<zonetool::h1::GfxDepthAndSurf>(std::max<unsigned int>(surface_count, 1));
				d.constantBuffersLit = nullptr;
				d.constantBuffersAmbient = nullptr;
				d.usageCount = 0;
			}

			for (int i = 0; i < 2; i++)
			{
				w->dpvsDyn.dynEntClientWordCount[i] = 0;
				w->dpvsDyn.dynEntClientCount[i] = 0;
				w->dpvsDyn.dynEntCellBits[i] = nullptr;
				for (int j = 0; j < 4; j++) w->dpvsDyn.dynEntVisData[i][j] = allocator.allocate_array<unsigned char>(4);
			}

			w->mapVtxChecksum = 0;
			w->heroOnlyLightCount = 0;
			w->heroOnlyLights = nullptr;
			w->fogTypesAllowed = zonetool::h1::FOG_NORMAL | zonetool::h1::FOG_DFOG;
			w->umbraTomeSize = 0;
			w->umbraTomeData = nullptr;
			std::memset(&w->umbraTomePtr, 0, sizeof(w->umbraTomePtr));
			w->mdaoVolumesCount = 0;
			w->mdaoVolumes = nullptr;
			w->useLightGridDefaultModelLightingLookup = true;
			w->useLightGridDefaultFXLightingLookup = true;
			std::memset(&w->lightGridDefaultModelLightingLookup, 0, sizeof(w->lightGridDefaultModelLightingLookup));
			std::memset(&w->lightGridDefaultFXLightingLookup, 0, sizeof(w->lightGridDefaultFXLightingLookup));
			w->buildInfo.bspCommandline = nullptr;
			w->buildInfo.lightCommandline = nullptr;
			w->buildInfo.bspTimestamp = nullptr;
			w->buildInfo.lightTimestamp = nullptr;
			return w;
		}

		zonetool::h1::ComWorld* make_comworld(const map_in& in, utils::memory::allocator& allocator)
		{
			auto* c = allocator.allocate<zonetool::h1::ComWorld>();
			c->name = allocator.duplicate_string("maps/mp/" + in.name + ".d3dbsp");
			c->isInUse = 0;
			c->primaryLightCount = 2;
			c->primaryLights = allocator.allocate_array<zonetool::h1::ComPrimaryLight>(c->primaryLightCount);
			auto& l = c->primaryLights[1]; // sun lights start at 1 (R_AnySunHasShadowMap)
			l.type = zonetool::h1::GFX_LIGHT_TYPE_DIR;
			l.canUseShadowMap = 0;
			l.physicallyBased = 0;
			l.exponent = 0;
			l.lightingState = 0;
			std::memcpy(l.color, in.sun_colour, sizeof(l.color));
			// TODO verify the direction convention against a working H1 map (toward the sun, as stored by Black Ops II).
			std::memcpy(l.dir, in.sun_toward, sizeof(l.dir));
			l.up[2] = 1.0f;
			l.cosHalfFovOuter = 0.0f;
			l.cosHalfFovInner = 0.0f;
			l.cosHalfFovExpanded = 0.0f;
			l.cucScaleVector[0] = l.cucScaleVector[1] = 1.0f;
			l.defName = nullptr;

			c->primaryLightEnvCount = 2;
			c->primaryLightEnvs = allocator.allocate_array<zonetool::h1::ComPrimaryLightEnv>(2);
			c->primaryLightEnvs[0].numIndices = 0;
			c->primaryLightEnvs[1].numIndices = 1;
			c->primaryLightEnvs[1].primaryLightIndices[0] = 1;
			return c;
		}

		zonetool::h1::MapEnts* make_mapents(const std::string& dir, const std::string& name, utils::memory::allocator& allocator)
		{
			auto* e = allocator.allocate<zonetool::h1::MapEnts>();
			e->name = allocator.duplicate_string("maps/mp/" + name + ".d3dbsp");
			std::string text = "{\n\"classname\" \"worldspawn\"\n}\n";
			std::ifstream f(dir + name + ".ents", std::ios::binary);
			if (f)
			{
				text.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
			}
			else
			{
				ZONETOOL_WARNING("no %s.ents next to the map: worldspawn only", name.c_str());
			}
			e->entityString = allocator.duplicate_string(text);
			e->numEntityChars = static_cast<int>(text.size());
			e->clientTrigger.trigger.count = 0;
			e->clientTrigger.numClientTriggerNodes = 0;
			e->splineList.splineCount = 0;
			e->spawnList.spawnsCount = 0;
			return e;
		}

		const std::pair<const char*, const char*> default_lightset[] =
		{
			{"sunenable", "1"},
			{"sunshadowscale", "1"},
			{"sunshadowscale_time", "0"},
			{"spotlimit", "4"},
			{"qualityspotshadow", "1"},
			{"usedsuncascadecount", "3"},
			{"sunsamplesizenear", "0.25"},
			{"sunsamplesizenear_time", "0"},
			{"sunfilterradius", "0.2"},
			{"sunfilterradius_time", "0"},
			{"spotfilterradius", "1.5"},
			{"spotfilterradius_time", "0"},
			{"specularcolorscale", "2"},
			{"specularcolorscale_time", "0"},
			{"diffusecolorscale", "1"},
			{"diffusecolorscale_time", "0"},
			{"veil", "0"},
			{"veilstrength", "0"},
			{"veilstrength_time", "0"},
			{"veilbackgroundstrength", "0"},
			{"veilbackgroundstrength_time", "0"},
			{"tonemap", "2"},
			{"tonemapauto", "1"},
			{"tonemapblend", "1"},
			{"tonemaplockautoexposureadjust", "0"},
			{"tonemapautoexposureadjust", "0"},
			{"tonemapautoexposureadjust_time", "0"},
			{"tonemapexposure", "-10"},
			{"tonemapexposure_time", "0"},
			{"tonemapexposureadjust", "0"},
			{"tonemapexposureadjust_time", "0"},
			{"tonemapmaxexposure", "-10"},
			{"tonemapmaxexposure_time", "0"},
			{"tonemapadaptspeed", "0.02"},
			{"tonemapadaptspeed_time", "0"},
			{"tonemapdarkev", "7.99214"},
			{"tonemapdarkev_time", "0.5"},
			{"tonemapmidev", "11.6215"},
			{"tonemapmidev_time", "0.5"},
			{"tonemaplightev", "15.0852"},
			{"tonemaplightev_time", "0.5"},
			{"tonemapdarkexposureadjust", "-1.78751"},
			{"tonemapdarkexposureadjust_time", "0.5"},
			{"tonemapmidexposureadjust", "-0.214723"},
			{"tonemapmidexposureadjust_time", "0.5"},
			{"tonemaplightexposureadjust", "1.47003"},
			{"tonemaplightexposureadjust_time", "0.5"},
			{"tonemapminexposureadjust", "-3.1699"},
			{"tonemapminexposureadjust_time", "0.5"},
			{"tonemapmaxexposureadjust", "2.3219"},
			{"tonemapmaxexposureadjust_time", "0.5"},
			{"tonemapwhite", "512"},
			{"tonemapwhite_time", "0"},
			{"tonemapshoulder", "0.96"},
			{"tonemapshoulder_time", "0.5"},
			{"tonemapcrossover", "3"},
			{"tonemapcrossover_time", "0"},
			{"tonemaptoe", "0.25"},
			{"tonemaptoe_time", "0"},
			{"tonemapblack", "0"},
			{"tonemapblack_time", "0"},
			{"aodiminish", "1"},
			{"aodiminish_time", "0"},
			{"ssaostrength", "0.45"},
			{"ssaostrength_time", "0"},
			{"ssaopower", "12"},
			{"ssaopower_time", "0"},
			{"ssaominstrengthdepth", "25"},
			{"ssaominstrengthdepth_time", "0"},
			{"ssaomaxstrengthdepth", "40"},
			{"ssaomaxstrengthdepth_time", "0"},
			{"hemiaostrength", "0.5"},
			{"hemiaostrength_time", "0"},
			{"hemiaopower", "1"},
			{"hemiaopower_time", "0"},
			{"hemiaorejectionfalloff", "0.5"},
			{"hemiaorejectionfalloff_time", "0"},
			{"mdao", "1"},
			{"mdaooccluderculldistance", "1000"},
			{"mdaooccluderculldistance_time", "0"},
			{"mdaooccluderfadeoutstartdistance", "900"},
			{"mdaooccluderfadeoutstartdistance_time", "0"},
			{"mdaocapsulestrength", "1"},
			{"mdaocapsulestrength_time", "0"},
			{"mdaovolumestrength", "1"},
			{"mdaovolumestrength_time", "0"},
			{"ssaowidth", "36"},
			{"ssaowidth_time", "0"},
			{"ssaogapfalloff", "0.25"},
			{"ssaogapfalloff_time", "0"},
			{"ssaogradientfalloff", "0.05"},
			{"ssaogradientfalloff_time", "0"},
			{"tessellationfactor", "60"},
			{"tessellationfactor_time", "0"},
			{"tessellationcutoffdistance", "960"},
			{"tessellationcutoffdistance_time", "0"},
			{"tessellationcutofffalloff", "320"},
			{"tessellationcutofffalloff_time", "0"},
			{"ssaomode", "1"},
			{"ssaofadedepth", "2500"},
			{"ssaofadedepth_time", "0"},
			{"ssaorejectdepth", "2500"},
			{"ssaorejectdepth_time", "0"},
		};

		std::string read_text_file(const std::string& path)
		{
			std::ifstream f(path, std::ios::binary);
			if (!f) return {};
			return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		}

		void write_lightsets(const std::string& dir, const std::string& stem, const std::string& name)
		{
			const auto table_name = "maps/createart/" + name + "_lightsets_hdr.csv";
			for (const auto& source : {dir + stem + ".lightsets.csv", dir + "lightsets.csv"})
			{
				const auto text = read_text_file(source);
				if (text.empty()) continue;
				const auto first_line = text.substr(0, text.find_first_of("\r\n"));
				if (first_line != "name," + name)
				{
					ZONETOOL_WARNING("importmap: %s starts with \"%s\", H1 applies only the light set named \"%s\"", source.c_str(), first_line.c_str(), name.c_str());
				}
				auto file = zonetool::filesystem::file(table_name);
				file.open("wb");
				file.write(text);
				file.close();
				ZONETOOL_INFO("importmap: light set %s from %s", table_name.c_str(), source.c_str());
				return;
			}

			utils::memory::allocator allocator;
			const auto table = allocator.allocate<zonetool::h1::StringTable>();
			table->name = allocator.duplicate_string(table_name);
			table->columnCount = 2;
			table->rowCount = static_cast<int>(std::size(default_lightset)) + 1;
			table->values = allocator.allocate_array<zonetool::h1::StringTableCell>(table->columnCount * table->rowCount);
			const auto set_cell = [&](const int row, const int column, const std::string& value)
			{
				auto& cell = table->values[row * table->columnCount + column];
				cell.string = allocator.duplicate_string(value);
				cell.hash = string_table_hash(cell.string);
			};
			set_cell(0, 0, "name");
			set_cell(0, 1, name);
			for (auto i = 0; i < static_cast<int>(std::size(default_lightset)); i++)
			{
				set_cell(i + 1, 0, default_lightset[i].first);
				set_cell(i + 1, 1, default_lightset[i].second);
			}
			zonetool::h1::string_table::dump(table);
			ZONETOOL_INFO("importmap: light set %s written with the default filmic tone map and auto exposure", table_name.c_str());
		}
	}

	bool import_bo2_map(const std::filesystem::path& h1map_file, const std::string& name_override)
	{
		const auto h1map_path = h1map_file.string();
		map_in in;
		if (!read_map(h1map_path, in))
		{
			ZONETOOL_ERROR("importmap: cannot read %s (not a BO2H1M01 file)", h1map_path.c_str());
			return false;
		}
		if (!name_override.empty()) in.name = name_override;
		filesystem::set_fastfile(in.name);
		{
			const auto sl = h1map_path.find_last_of("/\\");
			g_src_dir = sl == std::string::npos ? "" : h1map_path.substr(0, sl + 1);
			const auto dot = h1map_path.find_last_of('.');
			const auto stem_start = sl == std::string::npos ? 0 : sl + 1;
			const auto stem = h1map_path.substr(stem_start, (dot == std::string::npos || dot < stem_start ? h1map_path.size() : dot) - stem_start);
			g_copied.clear();
			read_mats_tsv(g_src_dir + stem + ".mats.tsv", in);
			read_lmuv(g_src_dir + stem + ".h1lmuv", in);
			read_probes_and_grid(g_src_dir + stem, in);
		}
		split_surfaces_by_probe(in);

		// Drawn surfaces only (no sky, tool or water), sorted by category (opaque, decal, translucent).
		std::vector<unsigned int> order;
		for (unsigned int i = 0; i < in.surfaces.size(); i++)
		{
			const auto& s = in.surfaces[i];
			if (s.material >= in.materials.size()) continue;
			const auto k = in.materials[s.material].kind;
			if (k == K_SKIP || k == K_WATER) continue;
			if (s.tri_count == 0 || s.vertex_count == 0 || s.vertex_count > 0xFFFF || s.tri_count > 0xFFFF) continue;
			order.push_back(i);
		}
		std::stable_sort(order.begin(), order.end(), [&](unsigned int a, unsigned int b)
		{
			return category(in.materials[in.surfaces[a].material].kind) < category(in.materials[in.surfaces[b].material].kind);
		});
		ZONETOOL_INFO("importmap %s: %llu of %llu surfaces drawn, %llu vertices, %llu materials",
			in.name.c_str(), static_cast<unsigned long long>(order.size()), static_cast<unsigned long long>(in.surfaces.size()),
			static_cast<unsigned long long>(in.vertices.size()), static_cast<unsigned long long>(in.materials.size()));

		// One placeholder material per Black Ops II material drawn.
		std::vector<bool> used(in.materials.size(), false);
		for (const auto i : order) used[in.surfaces[i].material] = true;
		{
			// The csv lines the port script adds to zone_source/<map>.csv.
			std::string list;
			for (size_t m = 0; m < in.materials.size(); m++)
			{
				if (!used[m]) continue;
				write_material(in.materials[m]);
				list += "material," + in.materials[m].h1_name + "\n";
			}
			auto file = zonetool::filesystem::file("maps\\mp\\" + in.name + ".materials.csv");
			file.open("wb");
			file.write(list);
			file.close();
		}

		utils::memory::allocator allocator;

		const auto world = make_gfxworld(in, order, allocator);
		zonetool::h1::gfx_world::dump(world);

		const auto clip = make_clipmap(in, order, allocator);
		zonetool::h1::clip_map::dump(clip);

		const auto pw = zonetool::h1::generator::physworld::generate(clip, allocator);
		zonetool::h1::phys_world::dump(pw);

		const auto com = make_comworld(in, allocator);
		zonetool::h1::com_world::dump(com);

		const auto fx = allocator.allocate<zonetool::h1::FxWorld>();
		fx->name = world->name;
		zonetool::h1::fx_world::dump(fx);

		const auto glass = allocator.allocate<zonetool::h1::GlassWorld>();
		glass->name = world->name;
		glass->g_glassData = allocator.allocate<zonetool::h1::G_GlassData>();
		zonetool::h1::glass_world::dump(glass);

		const auto slash = h1map_path.find_last_of("/\\");
		const std::string dir = slash == std::string::npos ? "" : h1map_path.substr(0, slash + 1);
		const auto ents = make_mapents(dir, in.name, allocator);
		zonetool::h1::map_ents::dump(ents);

		const auto dot = h1map_path.find_last_of('.');
		const auto stem = h1map_path.substr(dir.size(), (dot == std::string::npos || dot < dir.size() ? h1map_path.size() : dot) - dir.size());
		write_lightsets(dir, stem, in.name);

		ZONETOOL_INFO("importmap %s: done", in.name.c_str());
		return true;
	}
}
