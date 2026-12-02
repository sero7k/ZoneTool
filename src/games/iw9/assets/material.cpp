#include <std_include.hpp>
#include "material.hpp"

namespace zonetool::iw9
{
	namespace
	{
		template <typename Walk>
		void walk_technique(Walk& walk, MaterialTechnique& technique)
		{
			walk.array(technique.pipelineStates, technique.pipelineStateInputLayoutCount * technique.renderTargetFormatCount, 7);
			walk.array(technique.inputLayout, 1, 0);
			walk.asset(ASSET_TYPE_VERTEXSHADER, technique.vertexShader);
			walk.asset(ASSET_TYPE_HULLSHADER, technique.hullShader);
			walk.asset(ASSET_TYPE_DOMAINSHADER, technique.domainShader);
			walk.asset(ASSET_TYPE_PIXELSHADER, technique.pixelShader);
			walk.array(technique.renderTargetFormats, technique.renderTargetFormatCount, 0);
			walk.array(technique.args, technique.argCount, 1);
		}

		template <typename Walk>
		void walk_material(Walk walk, Material& asset)
		{
			if (asset.unknown10 == MATERIAL_UNKNOWN10_DECAL_VOLUME)
			{
				walk.asset(ASSET_TYPE_DECAL_VOLUME_MATERIAL, asset.decalVolumeMaterial);
			}
			else
			{
				walk.asset(ASSET_TYPE_TECHNIQUE_SET, asset.techniqueSet);
			}

			if (const auto textures = walk.array(asset.textureTable, asset.textureCount, 7))
			{
				for (auto i = 0; i < asset.textureCount; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, textures[i].image);
				}
			}

			walk.array(asset.constantTable, asset.constantCount, 15);
		}

		template <typename Walk>
		void walk_technique_set(Walk walk, MaterialTechniqueSet& asset)
		{
			const auto count = get_technique_count(&asset);
			if (const auto techniques = walk.array(asset.maskedTechniques, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					if (const auto technique = walk.array(techniques[i], 1, 7))
					{
						walk_technique(walk, *technique);
					}
				}
			}
		}

		template <typename Walk>
		void walk_material_tint_animation_params(Walk walk, MaterialTintAnimationParams& asset)
		{
			for (auto& list : asset.keyLists)
			{
				walk.array(list.keys, list.numKeys, 3);
			}
		}

		template <typename Walk>
		void walk_material_uv_animation_params(Walk walk, MaterialUVAnimationParams& asset)
		{
			for (auto& list : asset.keyLists)
			{
				walk.array(list.keys, list.numKeys, 3);
			}
		}

		template <typename Walk>
		void walk_material_camo_animation_params(Walk walk, MaterialCamoAnimationParams& asset)
		{
			if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
			{
				for (auto i = 0; i < asset.numEntries; i++)
				{
					walk.asset(ASSET_TYPE_CAMO, entries[i].camo);
				}
			}
		}

		template <typename Walk>
		void walk_material_animation(Walk walk, MaterialAnimation& asset)
		{
			walk.asset(ASSET_TYPE_MATERIALANIMATIONPARAMS, asset.unknown8);
			walk.asset(ASSET_TYPE_MATERIALANIMATIONPARAMS, asset.unknown10);
			walk.asset(ASSET_TYPE_MATERIALANIMATIONPARAMS, asset.unknown18);
			walk.asset(ASSET_TYPE_MATERIALTINTANIMATIONPARAMS, asset.unknown20);
			walk.asset(ASSET_TYPE_MATERIALANIMATIONPARAMS, asset.unknown28);
			walk.asset(ASSET_TYPE_MATERIALTINTANIMATIONPARAMS, asset.unknown30);
			walk.asset(ASSET_TYPE_MATERIALANIMATIONPARAMS, asset.unknown38);
			walk.asset(ASSET_TYPE_MATERIALUVANIMATIONPARAMS, asset.unknown40);
			walk.asset(ASSET_TYPE_MATERIALANIMATIONPARAMS, asset.unknown48);
			walk.asset(ASSET_TYPE_MATERIALCAMOANIMATIONPARAMS, asset.unknown50);
		}

		template <typename Walk, typename T>
		void walk_shader(Walk walk, T& asset)
		{
			walk.string(asset.debugName);
			walk.array(asset.prog.loadDef.program, asset.prog.loadDef.programSize, 3);
		}

		std::string shader_path(const std::string& name, const XAssetType type)
		{
			const auto extension =
				type == ASSET_TYPE_VERTEXSHADER ? ".vertexshaderb" :
				type == ASSET_TYPE_HULLSHADER ? ".hullshaderb" :
				type == ASSET_TYPE_DOMAINSHADER ? ".domainshaderb" : ".pixelshaderb";
			return "techsets\\shaders\\"s + asset_file_name(name) + extension;
		}
	}

	std::size_t get_technique_count(const MaterialTechniqueSet* asset)
	{
		std::size_t count = 0;
		for (const auto mask : asset->techniqueMask.mask)
		{
			count += std::popcount(mask);
		}

		return count;
	}

	std::optional<std::uint32_t> get_technique_type(const MaterialTechniqueSet* asset, const std::size_t masked_index)
	{
		std::size_t index = 0;
		for (auto type = 0u; type < std::size(asset->techniqueMask.mask) * 64; type++)
		{
			if (!(asset->techniqueMask.mask[type / 64] & (1ull << (type % 64))))
			{
				continue;
			}

			if (index++ == masked_index)
			{
				return type;
			}
		}

		return {};
	}

	void material::read(zone_reader& reader, Material* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void material::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void material::dump(Material* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("materials\\"s + asset_file_name(xhash_name(asset->name)) + ".materialb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_material(dump_walk{dump}, *asset);
		dump.close();
	}

	Material* material::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("materials\\"s + asset_file_name(name) + ".materialb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing material \"%s\"...", name.data());

		auto* asset = read.read_single<Material>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_material(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void material::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<Material>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void material::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_material(depend_walk{zone}, *this->asset_);
		}
	}

	std::string material::name()
	{
		return this->name_;
	}

	std::int32_t material::type()
	{
		return ASSET_TYPE_MATERIAL;
	}

	void technique_set::read(zone_reader& reader, MaterialTechniqueSet* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_technique_set(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void technique_set::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_technique_set(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void technique_set::dump(MaterialTechniqueSet* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("techsets\\"s + asset_file_name(xhash_name(asset->name)) + ".techsetb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_technique_set(dump_walk{dump}, *asset);
		dump.close();
	}

	MaterialTechniqueSet* technique_set::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("techsets\\"s + asset_file_name(name) + ".techsetb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing techset \"%s\"...", name.data());

		auto* asset = read.read_single<MaterialTechniqueSet>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_technique_set(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void technique_set::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MaterialTechniqueSet>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void technique_set::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_technique_set(depend_walk{zone}, *this->asset_);
		}
	}

	std::string technique_set::name()
	{
		return this->name_;
	}

	std::int32_t technique_set::type()
	{
		return ASSET_TYPE_TECHNIQUE_SET;
	}

	void material_animation_params::read(zone_reader&, MaterialAnimationParams*)
	{
	}

	void material_animation_params::write(zone_base*, zone_buffer* buf)
	{
		buf->write(this->asset_);
	}

	void material_animation_params::dump(MaterialAnimationParams* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("materialanimation\\"s + asset_file_name(xhash_name(asset->name)) + ".paramsb"))
		{
			return;
		}

		dump.dump_single(asset);
		dump.close();
	}

	MaterialAnimationParams* material_animation_params::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("materialanimation\\"s + asset_file_name(name) + ".paramsb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing material animation params \"%s\"...", name.data());

		auto* asset = read.read_single<MaterialAnimationParams>();
		asset->name = parsed_asset_hash(asset->name, name);
		read.close();
		return asset;
	}

	void material_animation_params::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MaterialAnimationParams>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void material_animation_params::load_depending(zone_base*)
	{
	}

	std::string material_animation_params::name()
	{
		return this->name_;
	}

	std::int32_t material_animation_params::type()
	{
		return ASSET_TYPE_MATERIALANIMATIONPARAMS;
	}

	void material_tint_animation_params::read(zone_reader& reader, MaterialTintAnimationParams* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_tint_animation_params(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void material_tint_animation_params::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_tint_animation_params(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void material_tint_animation_params::dump(MaterialTintAnimationParams* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("materialanimation\\"s + asset_file_name(xhash_name(asset->name)) + ".tintparamsb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_material_tint_animation_params(dump_walk{dump}, *asset);
		dump.close();
	}

	MaterialTintAnimationParams* material_tint_animation_params::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("materialanimation\\"s + asset_file_name(name) + ".tintparamsb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing material tint animation params \"%s\"...", name.data());

		auto* asset = read.read_single<MaterialTintAnimationParams>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_material_tint_animation_params(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void material_tint_animation_params::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MaterialTintAnimationParams>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void material_tint_animation_params::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_material_tint_animation_params(depend_walk{zone}, *this->asset_);
		}
	}

	std::string material_tint_animation_params::name()
	{
		return this->name_;
	}

	std::int32_t material_tint_animation_params::type()
	{
		return ASSET_TYPE_MATERIALTINTANIMATIONPARAMS;
	}

	void material_uv_animation_params::read(zone_reader& reader, MaterialUVAnimationParams* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_uv_animation_params(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void material_uv_animation_params::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_uv_animation_params(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void material_uv_animation_params::dump(MaterialUVAnimationParams* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("materialanimation\\"s + asset_file_name(xhash_name(asset->name)) + ".uvparamsb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_material_uv_animation_params(dump_walk{dump}, *asset);
		dump.close();
	}

	MaterialUVAnimationParams* material_uv_animation_params::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("materialanimation\\"s + asset_file_name(name) + ".uvparamsb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing material uv animation params \"%s\"...", name.data());

		auto* asset = read.read_single<MaterialUVAnimationParams>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_material_uv_animation_params(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void material_uv_animation_params::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MaterialUVAnimationParams>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void material_uv_animation_params::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_material_uv_animation_params(depend_walk{zone}, *this->asset_);
		}
	}

	std::string material_uv_animation_params::name()
	{
		return this->name_;
	}

	std::int32_t material_uv_animation_params::type()
	{
		return ASSET_TYPE_MATERIALUVANIMATIONPARAMS;
	}

	void material_camo_animation_params::read(zone_reader& reader, MaterialCamoAnimationParams* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_camo_animation_params(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void material_camo_animation_params::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_camo_animation_params(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void material_camo_animation_params::dump(MaterialCamoAnimationParams* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("materialanimation\\"s + asset_file_name(xhash_name(asset->name)) + ".camoparamsb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_material_camo_animation_params(dump_walk{dump}, *asset);
		dump.close();
	}

	MaterialCamoAnimationParams* material_camo_animation_params::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("materialanimation\\"s + asset_file_name(name) + ".camoparamsb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing material camo animation params \"%s\"...", name.data());

		auto* asset = read.read_single<MaterialCamoAnimationParams>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_material_camo_animation_params(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void material_camo_animation_params::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MaterialCamoAnimationParams>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void material_camo_animation_params::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_material_camo_animation_params(depend_walk{zone}, *this->asset_);
		}
	}

	std::string material_camo_animation_params::name()
	{
		return this->name_;
	}

	std::int32_t material_camo_animation_params::type()
	{
		return ASSET_TYPE_MATERIALCAMOANIMATIONPARAMS;
	}

	void material_animation::read(zone_reader& reader, MaterialAnimation* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_animation(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void material_animation::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_material_animation(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void material_animation::dump(MaterialAnimation* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("materialanimation\\"s + asset_file_name(xhash_name(asset->name)) + ".animationb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_material_animation(dump_walk{dump}, *asset);
		dump.close();
	}

	MaterialAnimation* material_animation::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("materialanimation\\"s + asset_file_name(name) + ".animationb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing material animation \"%s\"...", name.data());

		auto* asset = read.read_single<MaterialAnimation>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_material_animation(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void material_animation::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MaterialAnimation>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void material_animation::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_material_animation(depend_walk{zone}, *this->asset_);
		}
	}

	std::string material_animation::name()
	{
		return this->name_;
	}

	std::int32_t material_animation::type()
	{
		return ASSET_TYPE_MATERIALANIMATION;
	}

	template <typename T, XAssetType Type>
	void material_shader<T, Type>::read(zone_reader& reader, T* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_shader(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	template <typename T, XAssetType Type>
	void material_shader<T, Type>::write(zone_base* zone, zone_buffer* buf)
	{
		auto* dest = buf->write(this->asset_);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_shader(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	template <typename T, XAssetType Type>
	void material_shader<T, Type>::dump(T* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open(shader_path(xhash_name(asset->name), Type)))
		{
			return;
		}

		dump.dump_single(asset);
		walk_shader(dump_walk{dump}, *asset);
		dump.close();
	}

	template <typename T, XAssetType Type>
	T* material_shader<T, Type>::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open(shader_path(name, Type)))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing %s \"%s\"...", type_to_string(Type), name.data());

		auto* asset = read.read_single<T>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_shader(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	template <typename T, XAssetType Type>
	void material_shader<T, Type>::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<T>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	template <typename T, XAssetType Type>
	void material_shader<T, Type>::load_depending(zone_base*)
	{
	}

	template <typename T, XAssetType Type>
	std::string material_shader<T, Type>::name()
	{
		return this->name_;
	}

	template <typename T, XAssetType Type>
	std::int32_t material_shader<T, Type>::type()
	{
		return Type;
	}

	template class material_shader<MaterialVertexShader, ASSET_TYPE_VERTEXSHADER>;
	template class material_shader<MaterialHullShader, ASSET_TYPE_HULLSHADER>;
	template class material_shader<MaterialDomainShader, ASSET_TYPE_DOMAINSHADER>;
	template class material_shader<MaterialPixelShader, ASSET_TYPE_PIXELSHADER>;
}
