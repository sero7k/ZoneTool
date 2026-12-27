#include <std_include.hpp>
#include "xmodel_cast.hpp"
#include "../xpak.hpp"

#include <formats/cast/cast_writer.hpp>

namespace zonetool::sat
{
	namespace
	{
		constexpr auto raw_index_delta_bits = 16u;

		class bit_reader
		{
		public:
			bit_reader(const std::string& data, const std::size_t offset)
				: data_(data), bit_(offset * 8)
			{
			}

			std::uint32_t read(const std::uint32_t width)
			{
				if (this->bit_ + width > this->data_.size() * 8)
				{
					throw std::runtime_error("the packed indices ran out");
				}

				auto value = 0u;
				for (auto i = 0u; i < width; i++, this->bit_++)
				{
					value |= ((static_cast<std::uint8_t>(this->data_[this->bit_ / 8]) >> (this->bit_ % 8)) & 1u) << i;
				}

				return value;
			}

			int read_signed(const std::uint32_t width)
			{
				const auto magnitude = static_cast<int>(this->read(width - 1));
				return this->read(1) ? -magnitude : magnitude;
			}

		private:
			const std::string& data_;
			std::size_t bit_;
		};

		struct influence
		{
			std::uint32_t bone;
			float weight;
		};

		std::string read_shared_data(const XSurfaceShared* shared)
		{
			if (!shared)
			{
				throw std::runtime_error("the surfaces have no vertex data");
			}

			if (shared->resident.flags & XSURFACE_SHARED_DATA_RESIDENT)
			{
				return std::string(shared->data.residentData, shared->resident.size);
			}

			auto data = xpak::read(shared->streamKey);
			if (!data)
			{
				throw std::runtime_error("the vertex data is not in a local xpak");
			}

			return std::move(*data);
		}

		template <typename T>
		const T* data_at(const std::string& data, const std::uint32_t offset, const std::size_t count)
		{
			if (offset > data.size() || count * sizeof(T) > data.size() - offset)
			{
				throw std::runtime_error("a surface section is out of bounds");
			}

			return reinterpret_cast<const T*>(data.data() + offset);
		}

		std::vector<float> read_positions(const std::string& data, const XSurface& surface)
		{
			const auto packed = data_at<std::uint64_t>(data, surface.sharedXyzDataOffset, surface.vertCount);
			const auto& bounds = surface.surfBounds;
			const auto scale = surface.xyzScale > 0.0f ? surface.xyzScale : std::ranges::max(bounds.halfSize);

			std::vector<float> positions;
			for (auto i = 0u; i < surface.vertCount; i++)
			{
				for (auto axis = 0u; axis < 3; axis++)
				{
					const auto value = static_cast<float>((packed[i] >> (21 * axis)) & 0x1FFFFF) / 2097151.0f;
					positions.emplace_back((value * 2.0f - 1.0f) * scale + bounds.midPoint[axis]);
				}
			}

			return positions;
		}

		std::vector<float> read_texcoords(const std::string& data, const XSurface& surface)
		{
			const auto packed = data_at<std::uint16_t>(data, surface.sharedTexCoordDataOffset, surface.vertCount * 2u);

			std::vector<float> texcoords;
			for (auto i = 0u; i < surface.vertCount * 2u; i++)
			{
				texcoords.emplace_back(half_float::half_to_float(packed[i]));
			}

			return texcoords;
		}

		void read_tangent_frames(const std::string& data, const XSurface& surface, std::vector<float>& normals, std::vector<float>& tangents)
		{
			const auto packed = data_at<std::uint32_t>(data, surface.sharedTangentFrameDataOffset, surface.vertCount);
			for (auto i = 0u; i < surface.vertCount; i++)
			{
				const auto component = [&](const std::uint32_t shift, const std::uint32_t mask)
				{
					return (static_cast<float>((packed[i] >> shift) & mask) * 2.0f / static_cast<float>(mask) - 1.0f) * std::numbers::sqrt2_v<float> * 0.5f;
				};

				const float remaining[3]{component(0, 0x3FF), component(10, 0x3FF), component(20, 0x1FF)};
				const auto length = remaining[0] * remaining[0] + remaining[1] * remaining[1] + remaining[2] * remaining[2];
				const auto largest = packed[i] >> 30;

				float q[4]{};
				for (auto j = 0u, next = 0u; j < 4; j++)
				{
					q[j] = j == largest ? std::sqrt(1.0f - std::min(length, 1.0f)) : remaining[next++];
				}

				normals.insert(normals.end(), {2.0f * (q[1] * q[3] + q[0] * q[2]), 2.0f * (q[1] * q[2] - q[0] * q[3]),
					1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1])});
				tangents.insert(tangents.end(), {1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2]), 2.0f * (q[2] * q[3] + q[0] * q[1]),
					2.0f * (q[0] * q[2] - q[1] * q[3])});
			}
		}

		std::vector<std::uint32_t> read_faces(const std::string& data, const XSurface& surface)
		{
			const auto clusters = data_at<XSurfaceTriCluster>(data, surface.sharedTriClusterDataOffset, surface.triClusterCount);

			std::vector<std::uint32_t> faces;
			for (auto i = 0u; i < surface.triClusterCount; i++)
			{
				const auto& cluster = clusters[i];
				const auto vert_count = cluster.lastVert + 1u;
				const auto vert_list = data_at<std::uint16_t>(data,
					surface.sharedVertListDataOffset + static_cast<std::uint32_t>(cluster.vertListOffset * sizeof(std::uint16_t)), vert_count);
				const auto index_bits = std::max(1u, static_cast<std::uint32_t>(std::bit_width(cluster.lastVert)));

				bit_reader reader(data, static_cast<std::size_t>(surface.sharedPackedIndexDataOffset) + cluster.packedIndexOffset);
				for (auto j = 0u; j <= cluster.lastTri; j++)
				{
					std::uint32_t indices[3]{reader.read(index_bits)};
					for (auto corner = 1u; corner < 3; corner++)
					{
						indices[corner] = cluster.indexDeltaBits == raw_index_delta_bits ? reader.read(index_bits)
							: indices[0] + reader.read_signed(cluster.indexDeltaBits);
					}

					if (std::ranges::any_of(indices, [&](const auto index) { return index >= vert_count || vert_list[index] >= surface.vertCount; }))
					{
						throw std::runtime_error("a cluster index is out of bounds");
					}

					faces.insert(faces.end(), {vert_list[indices[0]], vert_list[indices[2]], vert_list[indices[1]]});
				}
			}

			return faces;
		}

		std::vector<std::vector<influence>> read_influences(const std::string& data, const XSurface& surface)
		{
			std::vector<std::vector<influence>> influences;
			if (surface.flags & SURF_FLAG_SKINNED)
			{
				const auto blend = data_at<XSurfaceBlendVert>(data, surface.sharedBlendVertsDataOffset, surface.blendVertSize / sizeof(XSurfaceBlendVert));
				std::size_t offset{};
				for (auto bone_count = 1u; bone_count <= std::size(surface.blendVertCounts); bone_count++)
				{
					const auto vert_count = surface.blendVertCounts[bone_count - 1];
					if ((offset + vert_count * bone_count) * sizeof(XSurfaceBlendVert) > surface.blendVertSize)
					{
						throw std::runtime_error("the blend verts ran out");
					}

					for (auto i = 0u; i < vert_count; i++)
					{
						auto& vertex = influences.emplace_back(1, influence{blend[offset + i].bone, 1.0f});
						for (auto bone = 1u; bone < bone_count; bone++)
						{
							const auto& entry = blend[offset + bone * vert_count + i];
							const auto weight = static_cast<float>(entry.weight) / 65535.0f;
							vertex.emplace_back(influence{entry.bone, weight});
							vertex[0].weight -= weight;
						}
					}

					offset += vert_count * bone_count;
				}
			}
			else
			{
				for (auto i = 0u; surface.rigidVertLists && i < surface.rigidVertListCount; i++)
				{
					const auto& list = surface.rigidVertLists[i];
					influences.insert(influences.end(), list.vertCount, {influence{list.boneIndexOffset, 1.0f}});
				}
			}

			influences.resize(surface.vertCount, {influence{0, 1.0f}});
			return influences;
		}

		void write_weights(cast::writer_node& mesh, const std::vector<std::vector<influence>>& influences)
		{
			std::size_t max_count = 0;
			for (const auto& vertex : influences)
			{
				max_count = std::max(max_count, vertex.size());
			}

			std::vector<std::uint32_t> bones(influences.size() * max_count);
			std::vector<float> weights(influences.size() * max_count);
			for (std::size_t i = 0; i < influences.size(); i++)
			{
				for (std::size_t j = 0; j < influences[i].size(); j++)
				{
					bones[i * max_count + j] = influences[i][j].bone;
					weights[i * max_count + j] = influences[i][j].weight;
				}
			}

			mesh.add_byte("mi", static_cast<std::uint8_t>(max_count));
			mesh.add_integer_array("wb", bones);
			mesh.add_float_array("wv", weights);
			mesh.add_string("sm", "linear");
		}

		void write_mesh(cast::writer_node& model_node, const std::string& data, const XSurface& surface, const std::uint64_t material,
			const std::string& name)
		{
			auto& mesh = model_node.add_child(cast::id_mesh);
			mesh.add_string("n", name);
			if (material)
			{
				mesh.add_integer64("m", material);
			}

			std::vector<float> normals;
			std::vector<float> tangents;
			read_tangent_frames(data, surface, normals, tangents);

			mesh.add_vector3_array("vp", read_positions(data, surface));
			mesh.add_vector3_array("vn", normals);
			mesh.add_vector3_array("vt", tangents);
			mesh.add_byte("ul", 1);
			mesh.add_vector2_array("u0", read_texcoords(data, surface));

			if (surface.flags & SURF_FLAG_VERTCOL)
			{
				const auto colors = data_at<std::uint32_t>(data, surface.sharedColorDataOffset, surface.vertCount);
				mesh.add_byte("cl", 1);
				mesh.add_integer_array("c0", std::vector<std::uint32_t>(colors, colors + surface.vertCount));
			}

			mesh.add_integer_array("f", read_faces(data, surface));
			write_weights(mesh, read_influences(data, surface));
		}

		void write_skeleton(cast::writer_node& model_node, const XModelSkeleton* skeleton)
		{
			auto& skeleton_node = model_node.add_child(cast::id_skeleton);
			const auto bone_count = skeleton->numBones + skeleton->numClientBones;
			for (auto i = 0; i < bone_count; i++)
			{
				auto& bone = skeleton_node.add_child(cast::id_bone);
				bone.add_string("n", skeleton->boneNames ? std::format("bone_{:016x}", skeleton->boneNames[i]) : std::format("bone_{}", i));

				const auto& base = skeleton->baseMat[i];
				if (i < skeleton->numRootBones || !skeleton->parentList || !skeleton->trans || !skeleton->quats)
				{
					bone.add_integer32("p", 0xFFFFFFFF);
					bone.add_vector3_array("lp", {base.trans[0], base.trans[1], base.trans[2]});
					bone.add_vector4_array("lr", {base.quat[0], base.quat[1], base.quat[2], base.quat[3]});
					continue;
				}

				const auto child = i - skeleton->numRootBones;
				const auto trans = &skeleton->trans[child * 3];
				const auto quat = &skeleton->quats[child * 4];
				bone.add_integer32("p", static_cast<std::uint32_t>(i - skeleton->parentList[child]));
				bone.add_vector3_array("lp", {trans[0], trans[1], trans[2]});
				bone.add_vector4_array("lr", {QuatInt16::ToFloat(quat[0]), QuatInt16::ToFloat(quat[1]), QuatInt16::ToFloat(quat[2]),
					QuatInt16::ToFloat(quat[3])});
			}
		}

		std::vector<std::uint64_t> write_materials(cast::writer_node& model_node, const XModel* model, const XModelLodInfo& lod)
		{
			std::vector<std::uint64_t> materials(lod.numsurfs);
			for (auto i = 0u; model->materialHandles && i < lod.numsurfs && lod.surfIndex + i < model->numsurfs; i++)
			{
				if (const auto material = model->materialHandles[lod.surfIndex + i])
				{
					auto& node = model_node.add_child(cast::id_material);
					node.add_string("n", xhash_name(material->name));
					node.add_string("t", "pbr");
					materials[i] = node.hash();
				}
			}

			return materials;
		}

		void write_lod(cast::writer_node& root, const XModel* model, const std::string& name, const unsigned int index)
		{
			const auto& lod = model->lodInfo[index];
			const auto surfs = lod.modelSurfs;
			const auto data = read_shared_data(surfs->shared);

			auto& model_node = root.add_child(cast::id_model);
			model_node.add_string("n", std::format("{}_lod{}", name, index));
			if (index + 1 < model->numLods)
			{
				model_node.add_float("ld", lod.dist);
			}

			if (model->skeleton && model->skeleton->baseMat)
			{
				write_skeleton(model_node, model->skeleton);
			}

			const auto materials = write_materials(model_node, model, lod);
			for (auto i = 0u; i < std::min(lod.numsurfs, surfs->numsurfs); i++)
			{
				write_mesh(model_node, data, surfs->surfs[i], materials[i], std::format("{}_lod{}_surf{}", name, index, i));
			}
		}
	}

	void dump_xmodel_cast(const XModel* model)
	{
		const std::string name = model->name;

		cast::writer writer;
		auto& metadata = writer.root().add_child(cast::id_metadata);
		metadata.add_string("a", "zonetool");
		metadata.add_string("s", name);
		metadata.add_string("up", "z");

		auto lods_written = 0;
		for (auto i = 0u; model->lodInfo && i < model->numLods; i++)
		{
			if (!model->lodInfo[i].modelSurfs || !model->lodInfo[i].modelSurfs->surfs)
			{
				continue;
			}

			try
			{
				write_lod(writer.root(), model, name, i);
				lods_written++;
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("CAST XModel \"%s\" lod %u: %s", name.data(), i, e.what());
			}
		}

		const auto path = "xmodel\\" + asset_file_name(name) + ".cast";
		if (lods_written && !writer.write(path))
		{
			ZONETOOL_ERROR("CAST XModel \"%s\": cannot write \"%s\"", name.data(), path.data());
		}
	}
}
