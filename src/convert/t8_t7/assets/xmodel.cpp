#include "std_include.hpp"
#include "xmodel.hpp"

#include <t8/assets/xmodel.hpp>

#include <DirectXMath.h>

namespace zonetool::t8::converter::t7::xmodel
{
	namespace
	{
		constexpr std::size_t resident_mesh_limit = 0x10000;

		struct model_bounds
		{
			float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX};
			float maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			float radius{};
		};

		struct converted_mesh
		{
			zonetool::t7::XModelMesh* mesh;
			std::vector<const Material*> materials;
			std::vector<float> himip_radii;
		};

		std::uint32_t count_bones(const XModel* asset)
		{
			return asset->boneCount + asset->cosmeticBoneCount;
		}

		bool is_siege(const XModel* asset)
		{
			return std::string_view(SL_ConvertToString(asset->boneNames[0])) == "fake_siege_bone";
		}

		void add_bones(zonetool::t7::XPartBits& bits, const std::uint32_t bone_count)
		{
			for (auto bone = 0u; bone < bone_count; bone++)
			{
				bits[bone / 32] |= static_cast<int>(0x80000000u >> (bone % 32));
			}
		}

		const Material* find_material(const XModel* asset, const std::size_t slot, const std::uint32_t entry)
		{
			if (!asset->meshMaterials || slot >= asset->lodCount || entry >= asset->meshMaterials[slot].materialCount)
			{
				return nullptr;
			}

			return asset->meshMaterials[slot].materials[entry];
		}

		void add_bounds(model_bounds& bounds, const float (*positions)[3], const std::uint32_t count)
		{
			for (auto i = 0u; i < count; i++)
			{
				auto length = 0.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto value = positions[i][axis];
					bounds.mins[axis] = std::min(bounds.mins[axis], value);
					bounds.maxs[axis] = std::max(bounds.maxs[axis], value);
					length += value * value;
				}

				bounds.radius = std::max(bounds.radius, std::sqrt(length));
			}
		}

		float find_area(const float (*positions)[3], const std::uint16_t* indices, const std::uint32_t triangle_count)
		{
			auto area = 0.0f;
			for (auto i = 0u; i < triangle_count; i++)
			{
				const auto load = [&](const std::uint32_t corner)
				{
					return DirectX::XMLoadFloat3(reinterpret_cast<const DirectX::XMFLOAT3*>(positions[indices[i * 3 + corner]]));
				};

				const auto origin = load(0);
				const auto cross = DirectX::XMVector3Cross(DirectX::XMVectorSubtract(load(1), origin), DirectX::XMVectorSubtract(load(2), origin));
				area += DirectX::XMVectorGetX(DirectX::XMVector3Length(cross)) * 0.5f;
			}

			return area;
		}

		zonetool::t7::XSurfaceShared* convert_shared(const XSurface* surface, const std::string& data, zonetool::t7::XModelMesh* mesh,
			utils::memory::allocator& allocator)
		{
			const auto shared = allocator.allocate<zonetool::t7::XSurfaceShared>();
			shared->vertCount = surface->vertCount;
			shared->skinVertCount = surface->skinVertCount;
			shared->indexCount = surface->indexCount;
			shared->posOffset = surface->positionOffset;
			shared->vertsOffset = surface->vertexOffset;
			shared->skinWeightsOffset = surface->weightsOffset;
			shared->dataSize = static_cast<std::uint32_t>(data.size());
			shared->data = allocator.allocate_array<std::uint8_t>(data.size());
			shared->flags = surface->skinVertCount ? 0 : zonetool::t7::XSURFACE_SHARED_RIGID;

			if (data.size() >= resident_mesh_limit)
			{
				shared->flags |= zonetool::t7::XSURFACE_SHARED_STREAMED;
				mesh->xpakEntry.key = zonetool::t7::xpak::make_key(mesh->name);
				write_stream(mesh->xpakEntry.key, data);
			}
			else
			{
				shared->flags |= zonetool::t7::XSURFACE_SHARED_RESIDENT;
				std::memcpy(shared->data, data.data(), data.size());
			}

			return shared;
		}

		void convert_surface(const XModelMeshEntry& entry, zonetool::t7::XSurface& surface, const bool is_skinned, const std::uint32_t bone_count,
			utils::memory::allocator& allocator)
		{
			surface.vertCount = entry.vertCount;
			surface.triCount = entry.triCount;
			surface.baseVertOffset = entry.vertexStart;
			surface.baseIndexOffset = entry.indexStart;
			if (is_skinned)
			{
				surface.flags = static_cast<zonetool::t7::XSurfaceFlags>(zonetool::t7::XSURFACE_FLAG_SKINNED
					| zonetool::t7::XSURFACE_FLAG_STREAMED | zonetool::t7::XSURFACE_FLAG_BLENDED);
				add_bones(surface.partBits, bone_count);
				return;
			}

			surface.vertListCount = 1;
			surface.vertList = allocator.allocate<zonetool::t7::XRigidVertList>();
			surface.vertList->vertCount = entry.vertCount;
			surface.vertList->triCount = entry.triCount;
			surface.partBits[0] = static_cast<int>(0x80000000);
		}

		std::optional<converted_mesh> convert_mesh(const XModel* asset, const std::size_t slot, const std::string& name, model_bounds& bounds,
			utils::memory::allocator& allocator)
		{
			const auto source = asset->meshes[slot];
			const auto data = source && source->entries ? read_mesh_data(source) : std::nullopt;
			if (!data)
			{
				return {};
			}

			std::vector<const XModelMeshEntry*> entries;
			converted_mesh result{};
			for (auto i = 0u; i < source->entryCount && entries.size() < 0xFF; i++)
			{
				const auto& entry = source->entries[i];
				const auto material = find_material(asset, slot, i);
				if (material && entry.triCount && mesh_entry_fits(source->surface, *data, entry))
				{
					entries.push_back(&entry);
					result.materials.push_back(material);
					result.himip_radii.push_back(asset->meshMaterials[slot].himipInvSqRadii ? asset->meshMaterials[slot].himipInvSqRadii[i] : 0.0f);
				}
			}

			if (entries.empty())
			{
				return {};
			}

			const auto bone_count = count_bones(asset);
			const auto mesh = result.mesh = allocator.allocate<zonetool::t7::XModelMesh>();
			mesh->name = allocator.duplicate_string(name);
			add_bones(mesh->partBits, bone_count);
			mesh->shared = convert_shared(source->surface, *data, mesh, allocator);
			mesh->numSurfs = static_cast<std::uint8_t>(entries.size());
			mesh->surfs = allocator.allocate_array<zonetool::t7::XSurface>(entries.size());

			auto area = 0.0f;
			auto triangle_count = 0u;
			for (std::size_t i = 0; i < entries.size(); i++)
			{
				const auto& entry = *entries[i];
				convert_surface(entry, mesh->surfs[i], source->surface->skinVertCount != 0, bone_count, allocator);
				mesh->surfs[i].shared = mesh->shared;

				const auto positions = reinterpret_cast<const float(*)[3]>(data->data() + source->surface->positionOffset) + entry.vertexStart;
				add_bounds(bounds, positions, entry.vertCount);
				area += find_area(positions, reinterpret_cast<const std::uint16_t*>(data->data()) + entry.indexStart, entry.triCount);
				triangle_count += entry.triCount;
			}

			mesh->avgRenderTriArea = mesh->avgCollisionTriArea = area / static_cast<float>(triangle_count);
			return result;
		}

		void convert_skeleton(const XModel* asset, zonetool::t7::XModel* converted, utils::memory::allocator& allocator)
		{
			const auto bone_count = count_bones(asset);
			const auto child_count = bone_count - asset->rootBoneCount;
			converted->numBones = asset->boneCount;
			converted->numRootBones = asset->rootBoneCount;
			converted->numCosmeticBones = asset->cosmeticBoneCount;
			converted->boneNames = allocator.allocate_array<zonetool::t7::ScrString_t>(bone_count);
			converted->partClassification = allocator.allocate_array<std::uint8_t>(bone_count);
			converted->baseMat = allocator.allocate_array<zonetool::t7::DObjAnimMat>(bone_count);
			for (auto i = 0u; i < bone_count; i++)
			{
				converted->boneNames[i] = static_cast<zonetool::t7::ScrString_t>(asset->boneNames[i]);
				converted->partClassification[i] = asset->partClassification ? asset->partClassification[i] : std::uint8_t{};
				std::memcpy(&converted->baseMat[i], asset->baseMat[i], sizeof(converted->baseMat[i]));
			}

			converted->parentList = allocator.allocate_array<std::uint8_t>(child_count);
			converted->tagAngles = allocator.allocate_array<zonetool::t7::XModelAngle>(child_count);
			converted->tagPositions = allocator.allocate_array<zonetool::t7::XModelTagPos>(child_count);
			for (auto i = 0u; i < child_count; i++)
			{
				converted->parentList[i] = asset->parentList[i];
				converted->tagAngles[i] = {asset->quats[i][0], asset->quats[i][1], asset->quats[i][2], asset->quats[i][3]};
				converted->tagPositions[i] = {asset->trans[i][0], asset->trans[i][1], asset->trans[i][2]};
			}
		}

		void convert_materials(const converted_mesh& mesh, zonetool::t7::XModelMeshMaterials& materials, utils::memory::allocator& allocator)
		{
			const auto count = mesh.materials.size();
			materials.numMaterials = static_cast<std::uint16_t>(count);
			materials.materials = allocator.allocate_array<zonetool::t7::Material*>(count);
			materials.himipInvSqRadii = allocator.allocate_array<float>(count);
			for (std::size_t i = 0; i < count; i++)
			{
				materials.materials[i] = allocator.allocate<zonetool::t7::Material>();
				materials.materials[i]->info.name = allocator.duplicate_string(xhash_name(mesh.materials[i]->name));
				materials.himipInvSqRadii[i] = mesh.himip_radii[i];
			}
		}
	}

	void dump(const XModel* asset)
	{
		const auto name = xhash_name(asset->name);
		if (!asset->boneNames || !asset->baseMat || !mark_written(zonetool::t7::ASSET_TYPE_XMODEL, name))
		{
			return;
		}

		if (is_siege(asset))
		{
			ZONETOOL_WARNING("XModel \"%s\" is a siege model, it is not converted", name.data());
			return;
		}

		utils::memory::allocator allocator;
		model_bounds bounds;
		std::vector<converted_mesh> meshes;
		for (std::size_t slot = 0; slot < std::size(asset->meshes); slot++)
		{
			if (auto mesh = convert_mesh(asset, slot, std::format("{}_lod{}", name, meshes.size()), bounds, allocator))
			{
				meshes.emplace_back(std::move(*mesh));
			}
		}

		if (meshes.empty())
		{
			ZONETOOL_WARNING("XModel \"%s\" has no drawn mesh", name.data());
			return;
		}

		const auto converted = allocator.allocate<zonetool::t7::XModel>();
		converted->name = allocator.duplicate_string(name);
		convert_skeleton(asset, converted, allocator);

		const auto last_lod = static_cast<zonetool::t7::XModelLod>(meshes.size() - 1);
		converted->numLods = static_cast<std::uint8_t>(meshes.size());
		converted->highestShadowLod = zonetool::t7::XMODEL_LOD_0;
		converted->highestRenderLod = zonetool::t7::XMODEL_LOD_0;
		converted->lodCap[0] = std::min(last_lod, zonetool::t7::XMODEL_LOD_4);
		converted->lodCap[1] = last_lod;
		converted->areaScale = 1.0f;
		std::ranges::fill(converted->lodAreaScale, 1.0f);
		std::ranges::fill(converted->lodCullScale, 1.0f);

		converted->meshMaterials = allocator.allocate_array<zonetool::t7::XModelMeshMaterials>(meshes.size());
		for (std::size_t lod = 0; lod < meshes.size(); lod++)
		{
			converted->meshes[lod] = meshes[lod].mesh;
			converted->averageTriArea[lod] = meshes[lod].mesh->avgRenderTriArea;
			convert_materials(meshes[lod], converted->meshMaterials[lod], allocator);
			write_asset(zonetool::t7::ASSET_TYPE_XMODELMESH, meshes[lod].mesh, meshes[lod].mesh->name);
		}

		converted->boneInfo = allocator.allocate_array<zonetool::t7::XBoneInfo>(converted->numBones);
		for (auto i = 0; i < converted->numBones; i++)
		{
			std::memcpy(converted->boneInfo[i].bounds[0], bounds.mins, sizeof(bounds.mins));
			std::memcpy(converted->boneInfo[i].bounds[1], bounds.maxs, sizeof(bounds.maxs));
			converted->boneInfo[i].radiusSquared = bounds.radius * bounds.radius;
		}

		std::memcpy(converted->mins, bounds.mins, sizeof(bounds.mins));
		std::memcpy(converted->maxs, bounds.maxs, sizeof(bounds.maxs));
		converted->radius = bounds.radius;
		add_bones(converted->combinedPartBits, count_bones(asset));
		write_asset(zonetool::t7::ASSET_TYPE_XMODEL, converted, name);
	}
}
