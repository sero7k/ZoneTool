#pragma once

namespace zonetool::t7
{
	typedef uint32_t contents_t;
	typedef unsigned char byte;
	typedef uint16_t ushort;
	typedef uint32_t uint;
	typedef float vec_t;
	typedef vec_t vec2_t[2];
	typedef vec_t vec3_t[3];
	typedef vec_t vec4_t[4];
	typedef int qboolean;
	typedef ushort StaticModelIndex;
	typedef __int64 intptr_t_0;
	typedef float float3[3];
	typedef float float4[4];
	typedef float float2[2];
	typedef int32_t StreamWrappedHandle;
	typedef byte visdata_t;
	typedef byte visdata_t;
	typedef uint uint3[3];
	typedef byte byte16;
	typedef uint32_t ScrString_t;
	typedef uint16_t r_index_t;

#pragma pack(push, 1)
	struct XPakHeader
	{
		std::uint32_t magic;
		std::uint16_t unknown4;
		std::uint16_t version;
		std::uint64_t unknown8;
		std::uint64_t size;
		std::uint64_t fileCount;
		std::uint64_t dataOffset;
		std::uint64_t dataSize;
		std::uint64_t hashCount;
		std::uint64_t hashOffset;
		std::uint64_t hashSize;
		std::uint64_t unknown48;
		std::uint64_t unknown50;
		std::uint64_t unknown58;
		std::uint64_t indexCount;
		std::uint64_t indexOffset;
		std::uint64_t indexSize;
	};

	struct XPakHashEntry
	{
		std::uint64_t key;
		std::uint64_t offset;
		std::uint64_t size;
	};

	struct XPakBlockHeader
	{
		std::uint32_t count;
		std::uint32_t offset;
		std::uint32_t commands[30];
	};
#pragma pack(pop)

	enum XPakBlockType : std::uint8_t
	{
		XPAK_BLOCK_RAW = 0x0,
		XPAK_BLOCK_LZ4 = 0x3,
		XPAK_BLOCK_SKIP = 0xCF,
	};

	struct Material;
	struct GfxImage;
	struct XModel;

	struct cplane_s
	{
		vec3_t normal;
		float dist;
		byte type;
		byte signbits;
		byte pad[2];
	};

	typedef cplane_s cplane_t;
	typedef Material* MaterialHandle;
	typedef GfxImage* GfxImagePtr;
	typedef XModel* XModelPtr;

	enum XModelLod : uint8_t
	{
		XMODEL_LOD_NONE = 0xFF,
		XMODEL_LOD_0 = 0x0,
		XMODEL_LOD_1 = 0x1,
		XMODEL_LOD_2 = 0x2,
		XMODEL_LOD_3 = 0x3,
		XMODEL_LOD_4 = 0x4,
		XMODEL_LOD_5 = 0x5,
		XMODEL_LOD_6 = 0x6,
		XMODEL_LOD_7 = 0x7,
		XMODEL_LOD_COUNT = 0x8,
		XMODEL_LOD_LOW = 0x0,
		XMODEL_LOD_HIGH = 0x7,
	};


	enum XAssetType : std::int32_t
	{
		ASSET_TYPE_PHYSPRESET = 0x0,
		ASSET_TYPE_PHYSCONSTRAINTS = 0x1,
		ASSET_TYPE_DESTRUCTIBLEDEF = 0x2,
		ASSET_TYPE_XANIMPARTS = 0x3,
		ASSET_TYPE_XMODEL = 0x4,
		ASSET_TYPE_XMODELMESH = 0x5,
		ASSET_TYPE_MATERIAL = 0x6,
		ASSET_TYPE_COMPUTE_SHADER_SET = 0x7,
		ASSET_TYPE_TECHNIQUE_SET = 0x8,
		ASSET_TYPE_IMAGE = 0x9,
		ASSET_TYPE_SOUND = 0xA,
		ASSET_TYPE_SOUND_PATCH = 0xB,
		ASSET_TYPE_CLIPMAP = 0xC,
		ASSET_TYPE_COMWORLD = 0xD,
		ASSET_TYPE_GAMEWORLD = 0xE,
		ASSET_TYPE_MAP_ENTS = 0xF,
		ASSET_TYPE_GFXWORLD = 0x10,
		ASSET_TYPE_LIGHT_DEF = 0x11,
		ASSET_TYPE_LENSFLARE_DEF = 0x12,
		ASSET_TYPE_UI_MAP = 0x13,
		ASSET_TYPE_FONT = 0x14,
		ASSET_TYPE_FONTICON = 0x15,
		ASSET_TYPE_LOCALIZE_ENTRY = 0x16,
		ASSET_TYPE_WEAPON = 0x17,
		ASSET_TYPE_WEAPONDEF = 0x18,
		ASSET_TYPE_WEAPON_VARIANT = 0x19,
		ASSET_TYPE_WEAPON_FULL = 0x1A,
		ASSET_TYPE_CGMEDIA = 0x1B,
		ASSET_TYPE_PLAYERSOUNDS = 0x1C,
		ASSET_TYPE_PLAYERFX = 0x1D,
		ASSET_TYPE_SHAREDWEAPONSOUNDS = 0x1E,
		ASSET_TYPE_ATTACHMENT = 0x1F,
		ASSET_TYPE_ATTACHMENT_UNIQUE = 0x20,
		ASSET_TYPE_WEAPON_CAMO = 0x21,
		ASSET_TYPE_CUSTOMIZATION_TABLE = 0x22,
		ASSET_TYPE_CUSTOMIZATION_TABLE_FE_IMAGES = 0x23,
		ASSET_TYPE_CUSTOMIZATION_TABLE_COLOR = 0x24,
		ASSET_TYPE_SNDDRIVER_GLOBALS = 0x25,
		ASSET_TYPE_FX = 0x26,
		ASSET_TYPE_TAGFX = 0x27,
		ASSET_TYPE_NEW_LENSFLARE_DEF = 0x28,
		ASSET_TYPE_IMPACT_FX = 0x29,
		ASSET_TYPE_IMPACT_SOUND = 0x2A,
		ASSET_TYPE_PLAYER_CHARACTER = 0x2B,
		ASSET_TYPE_AITYPE = 0x2C,
		ASSET_TYPE_CHARACTER = 0x2D,
		ASSET_TYPE_XMODELALIAS = 0x2E,
		ASSET_TYPE_RAWFILE = 0x2F,
		ASSET_TYPE_STRINGTABLE = 0x30,
		ASSET_TYPE_STRUCTURED_TABLE = 0x31,
		ASSET_TYPE_LEADERBOARD = 0x32,
		ASSET_TYPE_DDL = 0x33,
		ASSET_TYPE_GLASSES = 0x34,
		ASSET_TYPE_TEXTURELIST = 0x35,
		ASSET_TYPE_SCRIPTPARSETREE = 0x36,
		ASSET_TYPE_KEYVALUEPAIRS = 0x37,
		ASSET_TYPE_VEHICLEDEF = 0x38,
		ASSET_TYPE_ADDON_MAP_ENTS = 0x39,
		ASSET_TYPE_TRACER = 0x3A,
		ASSET_TYPE_SLUG = 0x3B,
		ASSET_TYPE_SURFACEFX_TABLE = 0x3C,
		ASSET_TYPE_SURFACESOUNDDEF = 0x3D,
		ASSET_TYPE_FOOTSTEP_TABLE = 0x3E,
		ASSET_TYPE_ENTITYFXIMPACTS = 0x3F,
		ASSET_TYPE_ENTITYSOUNDIMPACTS = 0x40,
		ASSET_TYPE_ZBARRIER = 0x41,
		ASSET_TYPE_VEHICLEFXDEF = 0x42,
		ASSET_TYPE_VEHICLESOUNDDEF = 0x43,
		ASSET_TYPE_TYPEINFO = 0x44,
		ASSET_TYPE_SCRIPTBUNDLE = 0x45,
		ASSET_TYPE_SCRIPTBUNDLELIST = 0x46,
		ASSET_TYPE_RUMBLE = 0x47,
		ASSET_TYPE_BULLETPENETRATION = 0x48,
		ASSET_TYPE_LOCDMGTABLE = 0x49,
		ASSET_TYPE_AIMTABLE = 0x4A,
		ASSET_TYPE_ANIMSELECTORTABLESET = 0x4B,
		ASSET_TYPE_ANIMMAPPINGTABLE = 0x4C,
		ASSET_TYPE_ANIMSTATEMACHINE = 0x4D,
		ASSET_TYPE_BEHAVIORTREE = 0x4E,
		ASSET_TYPE_BEHAVIORSTATEMACHINE = 0x4F,
		ASSET_TYPE_TTF = 0x50,
		ASSET_TYPE_SANIM = 0x51,
		ASSET_TYPE_LIGHT_DESCRIPTION = 0x52,
		ASSET_TYPE_SHELLSHOCK = 0x53,
		ASSET_TYPE_XCAM = 0x54,
		ASSET_TYPE_BG_CACHE = 0x55,
		ASSET_TYPE_TEXTURE_COMBO = 0x56,
		ASSET_TYPE_FLAMETABLE = 0x57,
		ASSET_TYPE_BITFIELD = 0x58,
		ASSET_TYPE_ATTACHMENT_COSMETIC_VARIANT = 0x59,
		ASSET_TYPE_MAPTABLE = 0x5A,
		ASSET_TYPE_MAPTABLE_LOADING_IMAGES = 0x5B,
		ASSET_TYPE_MEDAL = 0x5C,
		ASSET_TYPE_MEDALTABLE = 0x5D,
		ASSET_TYPE_OBJECTIVE = 0x5E,
		ASSET_TYPE_OBJECTIVE_LIST = 0x5F,
		ASSET_TYPE_UMBRA_TOME = 0x60,
		ASSET_TYPE_NAVMESH = 0x61,
		ASSET_TYPE_NAVVOLUME = 0x62,
		ASSET_TYPE_BINARYHTML = 0x63,
		ASSET_TYPE_LASER = 0x64,
		ASSET_TYPE_BEAM = 0x65,
		ASSET_TYPE_STREAMER_HINT = 0x66,
		ASSET_TYPE_COUNT = 0x67,
	};

	enum XFileBlock
	{
		XFILE_BLOCK_TEMP = 0x0,
		XFILE_BLOCK_RUNTIME_VIRTUAL = 0x1,
		XFILE_BLOCK_RUNTIME_PHYSICAL = 0x2,
		XFILE_BLOCK_DELAY_VIRTUAL = 0x3,
		XFILE_BLOCK_DELAY_PHYSICAL = 0x4,
		XFILE_BLOCK_VIRTUAL = 0x5,
		XFILE_BLOCK_PHYSICAL = 0x6,
		XFILE_BLOCK_STREAMER_RESERVE = 0x7,
		XFILE_BLOCK_STREAMER = 0x8,
		XFILE_BLOCK_MEMMAPPED = 0x9,
		MAX_XFILE_COUNT = 0xA,
	};

	struct KeyValuePair
	{
		std::uint64_t unknown0;
		const char* value;
	};

	struct KeyValuePairs
	{
		const char* name;
		std::int32_t numVariables;
		KeyValuePair* keyValuePairs;
	};

	struct LocalizeEntry
	{
		const char* value;
		const char* name;
	};

	struct RawFile
	{
		const char* name;
		std::int32_t len;
		const char* buffer;
	};

	struct ScriptParseTree
	{
		const char* name;
		std::int32_t len;
		std::uint8_t* buffer;
	};

	enum BGCacheTypes : std::uint32_t
	{
		BGCACHE_XMODEL = 2,
		BGCACHE_RUMBLE = 9,
		BGCACHE_XCAM = 11,
		BGCACHE_DESTRUCTIBLEDEF = 12,
		BGCACHE_SERVER_FX = 24,
		BGCACHE_CLIENT_FX = 27,
	};

	struct BGCacheInfo
	{
		BGCacheTypes type;
		char name[0x80];
	};

	struct BGCache
	{
		const char* name;
		BGCacheInfo* defs;
		std::int32_t defCount;
	};

	using scr_string_t = std::uint32_t;

	struct SndAlias
	{
		const char* name;
		std::uint32_t id;
		char unknownC[4];
		const char* subtitle;
		const char* secondaryName;
		std::uint32_t secondaryId;
		char unknown24[4];
		const char* unknown28;
		char unknown30[4];
		scr_string_t animName;
		std::uint32_t assetId;
		char unknown3C[4];
		const char* assetFileName;
		char unknown48[8];
		const char* unknown50;
		char unknown58[8];
		const char* unknown60;
		std::uint32_t flags;
		std::uint32_t curveFlags; // 6 bits each: dry max at 2, wet max, dry min, wet min
		char unknown70[0x2C];
		float reverbSend;
		float centerSend;
		float volMin;
		float volMax;
		float envelopPercentage;
		std::uint16_t fluxTime;
		std::uint16_t startDelay;
		std::uint16_t pitchMin;
		std::uint16_t pitchMax;
		std::uint16_t distMin;
		std::uint16_t distMaxDry;
		std::uint16_t distMaxWet;
		std::uint16_t envelopMin;
		std::uint16_t envelopMax;
		std::uint16_t lpfDistMin;
		std::uint16_t lpfDistMax;
		std::int16_t fadeIn;
		std::int16_t fadeOut;
		std::int16_t dopplerScale;
		std::uint8_t priorityThresholdMin;
		std::uint8_t priorityThresholdMax;
		std::uint8_t probability;
		std::uint8_t occlusion;
		std::uint8_t priorityMin;
		std::uint8_t priorityMax;
		std::uint8_t pan;
		std::uint8_t limitCount;
		std::uint8_t entityLimitCount;
		std::uint8_t duckGroup;
		std::uint8_t bus;
		std::uint8_t volumeGroup;
	};

	assert_sizeof(SndAlias, 0xD8);

	enum SndAliasFlags : std::uint32_t
	{
		SND_ALIAS_LOOPING = 0x1,
		SND_ALIAS_3D = 0x2,
		SND_ALIAS_DISTANCE_LPF = 0x10,
		SND_ALIAS_DOPPLER = 0x20,
		SND_ALIAS_PAUSEABLE = 0x40,
		SND_ALIAS_TIMESCALE = 0x200,
		SND_ALIAS_STORAGE_LOADED = 0x1000,
		SND_ALIAS_LIMIT_TYPE_SHIFT = 18,
		SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT = 20,
		SND_ALIAS_RANDOMIZE_SHIFT = 22,
		SND_ALIAS_CONTINUOUS_PAN = 0x40000000, // curveFlags
	};

	enum SndBus : std::uint8_t
	{
		SND_BUS_FX = 0,
		SND_BUS_VOICE = 1,
		SND_BUS_HDRFX = 3,
		SND_BUS_UI = 4,
		SND_BUS_MUSIC = 5,
	};

	struct SndAliasList
	{
		const char* name;
		std::uint32_t id;
		char unknownC[4];
		SndAlias* head;
		std::int32_t count;
		char unknown1C[4];
		float radius;
		char unknown24[4];
	};

	enum snd_asset_bank_constants : std::uint32_t
	{
		SND_ASSET_BANK_MAGIC = 0x23585532,
		SND_ASSET_BANK_VERSION = 0xF,
		SND_ASSET_FORMAT_FLAC = 8,
	};

	struct SndAssetBankHeader
	{
		std::uint32_t magic;
		std::uint32_t version;
		std::uint32_t entrySize;
		std::uint32_t checksumSize;
		std::uint32_t dependencySize;
		std::uint32_t entryCount;
		std::uint32_t dependencyCount;
		std::uint32_t unknown1C;
		std::uint64_t fileSize;
		std::uint64_t entryOffset;
		std::uint64_t checksumOffset;
		std::uint8_t checksum[16];
		char dependencies[8][0x40];
		std::uint64_t unknownHashOffset;
		std::uint64_t nameOffset;
		char zoneName[0x40];
		char platform[8];
		char language[4];
	};

#pragma pack(push, 4)
	struct SndAssetBankEntry
	{
		std::uint32_t id;
		std::uint32_t size;
		std::uint32_t frameCount;
		std::uint32_t unknownC;
		std::uint64_t offset;
		std::uint8_t frameRateIndex;
		std::uint8_t channelCount;
		std::uint8_t looping;
		std::uint8_t format;
		std::uint8_t unknown1C[4];
		std::uint16_t unknown20;
		std::uint16_t unknown22;
	};
#pragma pack(pop)

	struct SndReverb
	{
		char name[0x40];
		std::uint32_t id;
		float values[23];
	};

	assert_sizeof(SndReverb, 0xA0);

	struct SndBankUnknown50
	{
		char unknown0[0x60];
		std::uint8_t* unknown60;
		std::uint8_t* unknown68;
		char unknown70[0x18];
	};

	struct SndRoomContext
	{
		std::uint32_t type;
		std::uint32_t value;
	};

	struct SndRoom
	{
		char name[0x40];
		std::uint32_t id;
		std::uint32_t defaultRoom;
		std::uint32_t reverbId;
		char reverb[0x40];
		char unknown8C[0x88];
		float dryLevel;
		float wetLevel;
		std::uint32_t toneId;
		char duck[0x40];
		std::uint32_t duckId;
		SndRoomContext entityContexts[3];
		SndRoomContext globalContext;
	};

	assert_sizeof(SndRoom, 0x184);

	struct SndBankUnknown70
	{
		char data[8];
	};

	struct SndBankUnknownEntry
	{
		char data[0x8C];
	};

	struct SndBankUnknownGroup
	{
		char unknown0[0x15C];
		std::int32_t entryCount;
		SndBankUnknownEntry* entries;
		char unknown168[0x18];
	};

	struct SndBankUnknownSet
	{
		char unknown0[0x44];
		std::int32_t groupCount;
		SndBankUnknownGroup* groups;
	};

	struct SndBank
	{
		const char* name;
		const char* zone;
		const char* language;
		const char* unknown18;
		std::int32_t aliasCount;
		SndAliasList* alias;
		std::uint32_t* aliasIndex;
		std::int32_t reverbCount;
		SndReverb* reverbs;
		std::int32_t unknown48Count;
		SndBankUnknown50* unknown50;
		std::int32_t roomCount;
		SndRoom* rooms;
		std::int32_t unknown68Count;
		SndBankUnknown70* unknown70;
		char unknown78[0x22028];
		std::int32_t unknown220A0Count;
		SndBankUnknownSet* unknown220A8;
	};

#pragma pack(push, 4)
	struct SndAssetBankHeader
	{
		std::uint32_t magic;
		std::uint32_t version;
		std::uint32_t entrySize;
		std::uint32_t checksumSize;
		std::uint32_t dependencySize;
		std::uint32_t entryCount;
		std::uint32_t dependencyCount;
		std::uint32_t buildVersion;
		std::uint64_t fileSize;
		std::uint64_t entryOffset;
		std::uint64_t checksumOffset;
		std::uint8_t checksumChecksum[16];
		char dependencies[8][64];
	};

	enum SndAssetFormat : std::uint8_t
	{
		SND_ASSET_FORMAT_FLAC = 8,
	};

	struct SndAssetBankEntry
	{
		std::uint32_t id;
		std::uint32_t size;
		std::uint32_t frameCount;
		std::uint32_t unknownC;
		std::uint64_t offset;
		std::uint8_t frameRateIndex;
		std::uint8_t channelCount;
		std::uint8_t looping;
		std::uint8_t format;
		std::uint8_t unknown1C[8];
	};
#pragma pack(pop)

	enum GfxCameraRegion : int8_t
	{
		CAMERA_REGION_GBUFFER_DEPTH_HACK = 0x0,
		CAMERA_REGION_GBUFFER_DEPTH_HACK_DECAL = 0x1,
		CAMERA_REGION_GBUFFER = 0x2,
		CAMERA_REGION_GBUFFER_DECAL = 0x3,
		CAMERA_REGION_LIT_OPAQUE = 0x4,
		CAMERA_REGION_LIT_TRANS = 0x5,
		CAMERA_REGION_LIT_TRANS_POST_RESOLVE = 0x6,
		CAMERA_REGION_LIT_POST_RESOLVE = 0x7,
		CAMERA_REGION_EMISSIVE_FX = 0x8,
		CAMERA_REGION_DEPTH_HACK_SSS = 0x9,
		CAMERA_REGION_FORWARD_SSS = 0xA,
		CAMERA_REGION_DEPTH_HACK = 0xB,
		CAMERA_REGION_DEPTH_HACK_TRANS = 0xC,
		CAMERA_REGION_DEPTH_HACK_POST_BLUR = 0xD,
		CAMERA_REGION_SONAR = 0xE,
		CAMERA_REGION_OIT = 0xF,
		CAMERA_REGION_COUNT = 0x10,
		CAMERA_REGION_NONE = 0x10,
	};

	struct GfxConstantBuffer
	{
		void* buffer1;
		void* buffer2;
		void* buffer3;
		void* buffer4;
		void* buffer5;
	};

	struct GfxStaticConstantBufferLoadDef
	{
		byte* initData;
		uint initDataSize;
	};

	struct MaterialStaticConstantBufferData
	{
		GfxConstantBuffer buffer;
		GfxStaticConstantBufferLoadDef loadDef;
	};

	struct MaterialStaticConstantBuffer
	{
		MaterialStaticConstantBufferData data;
		const char* name;
		uint deviceSlot;
	};

	struct MaterialTechniqueConstantBuffer
	{
		MaterialStaticConstantBuffer* dsStatic[2];
		MaterialStaticConstantBuffer* vsStatic[2];
		MaterialStaticConstantBuffer* psStatic[2];
	};

	struct MaterialConstantBufferInfo
	{
		MaterialTechniqueConstantBuffer constantBuffers[12];
	};

	struct MaterialConstantDef
	{
		uint nameHash;
		char name[12];
		vec4_t literal;
	};


	struct GfxDrawSurfFields
	{
		unsigned __int64 useSiegeTextures : 1;
		unsigned __int64 objectId : 18;
		unsigned __int64 lateDepthSort : 8;
		unsigned __int64 materialSortedIndex : 16;
		unsigned __int64 decalSurfSort : 6;
		unsigned __int64 earlyDepthSort : 15;
	};

	union GfxSortKey
	{
		GfxDrawSurfFields fields;
		uint64_t packed;
	};

	struct MaterialInfo
	{
		const char* name;
		uint32_t gameFlags;
		byte layerSortDecal;
		byte pad2;
		byte textureAtlasRowCount;
		byte textureAtlasColumnCount;
		GfxSortKey drawSurf;
		uint64_t surfaceTypeBits;
		uint32_t layeredSurfaceTypes;
		uint32_t surfaceFlags;
		contents_t contents;
	};

	typedef uint16_t GfxSamplerState;

	struct MaterialSamplerDef
	{
		uint nameHash;
		GfxSamplerState samplerState;
	};

	typedef void* GfxBlendStatePtr;

	typedef void* GfxDepthStencilStatePtr;

	typedef void* GfxRasterizerStatePtr;

	struct GfxStateMap
	{
		struct Blend
		{
			unsigned __int32 valid : 1;
			unsigned __int32 enabled : 1;
			unsigned __int32 rgbSrc : 4;
			unsigned __int32 rgbOp : 3;
			unsigned __int32 rgbDst : 4;
			unsigned __int32 alphaSrc : 4;
			unsigned __int32 alphaOp : 3;
			unsigned __int32 alphaDst : 4;
			unsigned __int32 writeMask : 4;
		};

		struct Depth
		{
			unsigned __int32 write : 1;
			unsigned __int32 test : 3;
		};

		struct Stencil
		{
			unsigned __int32 enable : 1;
			unsigned __int32 passOp : 3;
			unsigned __int32 failOp : 3;
			unsigned __int32 zFailOp : 3;
			unsigned __int32 func : 3;
			unsigned __int32 mask : 8;
		};

		struct Primitive
		{
			unsigned __int32 mrtBlending : 1;
			unsigned __int32 cullMode : 2;
			unsigned __int32 polygonOffset : 2;
			unsigned __int32 wireframe : 1;
			unsigned __int32 depthClipEnable : 1;
		};

		Blend blend[8];
		Depth depth;
		Stencil stencilFront;
		Stencil stencilBack;
		Primitive primitive;
		byte stencilRef;
		GfxBlendStatePtr blendState;
		GfxDepthStencilStatePtr depthStencilState;
		GfxDepthStencilStatePtr depthStencilState_reverseDepthTest;
		GfxDepthStencilStatePtr depthStencilState_replaceStencil;
		GfxRasterizerStatePtr rasterizerState;
		GfxRasterizerStatePtr rasterizerState_reverseCull;
		GfxRasterizerStatePtr rasterizerState_depthClipDisable;
	};

	enum GfxPrimitiveType : int32_t
	{
		kPrimitiveTypeNone = 0x0,
		kPrimitiveTypePointList = 0x1,
		kPrimitiveTypeLineList = 0x2,
		kPrimitiveTypeLineStrip = 0x3,
		kPrimitiveTypeTriList = 0x4,
		kPrimitiveTypeTriFan = 0x5,
		kPrimitiveTypeTriStrip = 0x6,
		kPrimitiveTypePatch = 0x9,
		kPrimitiveTypeLineListAdjacency = 0xA,
		kPrimitiveTypeLineStripAdjacency = 0xB,
		kPrimitiveTypeTriListAdjacency = 0xC,
		kPrimitiveTypeTriStripAdjacency = 0xD,
		kPrimitiveTypeRectList = 0x11,
		kPrimitiveTypeLineLoop = 0x12,
		kPrimitiveTypeQuadList = 0x13,
		kPrimitiveTypeQuadStrip = 0x14,
		kPrimitiveTypePolygon = 0x15,
	};

	struct GfxDomainShaderLoadDef
	{
		byte* program;
		uint programSize;
		uint microCodeCrc;
	};

	struct MaterialDomainShaderProgram
	{
		void* ps;
		GfxDomainShaderLoadDef loadDef;
	};

	struct MaterialDomainShader
	{
		const char* name;
		const char* extraDef;
		MaterialDomainShaderProgram prog;
	};

	enum MaterialDrawMethodType : uint8_t
	{
		MATERIAL_DRAW_METHOD_SHIP = 0x0,
		MATERIAL_DRAW_METHOD_DEBUG = 0x1,
		MATERIAL_DRAW_METHOD_COUNT = 0x2,
		MATERIAL_DRAW_METHOD_VENDOR_COUNT = 0x2,
		MATERIAL_DRAW_METHOD_VENDOR_VALID_COUNT = 0x2,
		MATERIAL_DRAW_METHOD_DEFAULT = 0x0,
		MATERIAL_DRAW_METHOD_INVALID = 0xFF,
	};

	struct GfxGeometryShaderLoadDef
	{
		byte* program;
		uint programSize;
		uint microCodeCrc;
	};

	struct MaterialGeometryShaderProgram
	{
		void* ps;
		GfxGeometryShaderLoadDef loadDef;
	};

	struct MaterialGeometryShader
	{
		const char* name;
		const char* extraDef;
		MaterialGeometryShaderProgram prog;
	};

	struct GfxHullShaderLoadDef
	{
		byte* program;
		uint programSize;
		uint microCodeCrc;
	};

	struct MaterialHullShaderProgram
	{
		void* ps;
		GfxHullShaderLoadDef loadDef;
	};

	struct MaterialHullShader
	{
		const char* name;
		const char* extraDef;
		MaterialHullShaderProgram prog;
	};

	struct GfxLocalShaderLoadDef
	{
		byte* program;
		uint programSize;
		uint microCodeCrc;
	};

	struct MaterialLocalShaderProgram
	{
		void* ps;
		GfxLocalShaderLoadDef loadDef;
	};

	struct MaterialLocalShader
	{
		const char* name;
		const char* extraDef;
		MaterialLocalShaderProgram prog;
	};

	struct GfxPixelShaderLoadDef
	{
		byte* program;
		uint programSize;
		uint microCodeCrc;
	};

	struct MaterialPixelShaderProgram
	{
		void* ps;
		GfxPixelShaderLoadDef loadDef;
	};

	struct MaterialPixelShader
	{
		const char* name;
		const char* extraDef;
		MaterialPixelShaderProgram prog;
	};

	struct MaterialArgumentCodeConst
	{
		unsigned __int16 index;
		byte firstRow;
		byte rowCount;
	};

	union MaterialArgumentDef
	{
		const float* literalConst;
		MaterialArgumentCodeConst codeConst;
		uint codeTexture;
		GfxSamplerState samplerState;
		uint nameHash;
	};

	enum MaterialShaderArgumentType : std::uint16_t
	{
		MTL_ARG_MATERIAL_PIXEL_TEXTURE = 0x201,
	};

	struct MaterialShaderArgument
	{
		unsigned __int16 type;
		unsigned __int16 location;
		unsigned __int16 size;
		unsigned __int16 buffer;
		MaterialArgumentDef u;
	};

	enum MaterialShaderPipeline : int32_t
	{
		SHADER_PIPELINE_NONE = 0x0,
		SHADER_PIPELINE_VS_PS = 0x1,
		SHADER_PIPELINE_LS_HS_VS_PS = 0x2,
		SHADER_PIPELINE_LS_HS_ES_GS_VS_PS = 0x3,
		SHADER_PIPELINE_ES_GS_VS_PS = 0x4,
	};

	struct VertexDeclaration
	{
		char __pad0[16];
	};

	struct MaterialVertexDeclaration
	{
		char __pad0[24];
		VertexDeclaration data[6];
	};

	struct GfxVertexShaderLoadDef
	{
		byte* program;
		uint programSize;
		uint microCodeCrc;
	};

	struct MaterialVertexShaderProgram
	{
		void* vs;
		GfxVertexShaderLoadDef loadDef;
	};

	struct MaterialVertexShader
	{
		const char* name;
		const char* extraDef;
		MaterialVertexShaderProgram prog;
	};

	struct MaterialDrawMethod
	{
		MaterialShaderPipeline pipeline;
		MaterialVertexDeclaration* vertexDecl;
		GfxPrimitiveType primitiveType;
		uint32_t indexCount;
		MaterialVertexShader* vertexShader;
		MaterialPixelShader* pixelShader;
		MaterialGeometryShader* geometryShader;
		MaterialLocalShader* localShader;
		MaterialHullShader* hullShader;
		MaterialDomainShader* domainShader;

		byte stableArgCount;
		byte materialType;
		MaterialDrawMethodType drawMethodType;
		MaterialShaderArgument* args;
	};

	struct MaterialTechnique
	{
		const char* name;
		MaterialDrawMethod drawMethods[8];
		GfxStateMap* stateMap;
	};

	struct MaterialTechniqueSet
	{
		const char* name;
		uint renderFlags;
		MaterialTechnique* techniques[12];
	};

	enum GfxImageCategory : byte
	{
		IMG_CATEGORY_UNKNOWN = 0x0,
		IMG_CATEGORY_AUTO_GENERATED = 0x1,
		IMG_CATEGORY_LIGHTMAP = 0x2,
		IMG_CATEGORY_LOAD_FROM_FILE = 0x3,
		IMG_CATEGORY_RAW = 0x4,
		IMG_CATEGORY_RENDERTARGET = 0x5,
		IMG_CATEGORY_TEMP = 0x6,
	};

	enum GfxImageSemantic : int8_t
	{
		IMG_SEMANTIC_UNKNOWN = 0x0,
		IMG_SEMANTIC_2D = 0x1,
		IMG_SEMANTIC_DIFFUSE_MAP = 0x2,
		IMG_SEMANTIC_EFFECT_MAP = 0x3,
		IMG_SEMANTIC_NORMAL_MAP = 0x4,
		IMG_SEMANTIC_SPECULAR_MASK = 0x5,
		IMG_SEMANTIC_SPECULAR_MAP = 0x6,
		IMG_SEMANTIC_GLOSS_MAP = 0x7,
		IMG_SEMANTIC_OCCLUSION_MAP = 0x8,
		IMG_SEMANTIC_REVEAL_MAP = 0x9,
		IMG_SEMANTIC_MULTIPLE_MASK = 0xA,
		IMG_SEMANTIC_THICKNESS_MAP = 0xB,
		IMG_SEMANTIC_CAMO_MAP = 0xC,
		IMG_SEMANTIC_ONE_CHANNEL = 0xD,
		IMG_SEMANTIC_TWO_CHANNEL = 0xE,
		IMG_SEMANTIC_EMBLEM = 0xF,
		IMG_SEMANTIC_CUSTOM = 0x10,
		IMG_SEMANTIC_LUT_TPAGE = 0x11,
		IMG_SEMANTIC_LIGHT_COOKIE = 0x12,
		IMG_SEMANTIC_HDR = 0x13,
		IMG_SEMANTIC_EYE_CAUSTIC = 0x14,
		IMG_SEMANTIC_COUNT = 0x15,
	};

	enum GfxPixelFormat : int32_t
	{
		GFX_PF_INVALID = 0x0,
		GFX_PF_UNKNOWN = 0x0,
		GFX_PF_D24S8 = 0x1,
		GFX_PF_D24FS8 = 0x2,
		GFX_PF_A8 = 0x3,
		GFX_PF_R8_UN = 0x4,
		GFX_PF_R8_UI = 0x5,
		GFX_PF_D16 = 0x6,
		GFX_PF_R16_UN = 0x7,
		GFX_PF_R16_UI = 0x8,
		GFX_PF_R16F = 0x9,
		GFX_PF_R8G8_UN = 0xA,
		GFX_PF_R8G8_SNORM = 0xB,
		GFX_PF_B5G6R5 = 0xC,
		GFX_PF_B4G4R4A4 = 0xD,
		GFX_PF_D32F = 0xE,
		GFX_PF_R32F = 0xF,
		GFX_PF_R16G16_UN = 0x10,
		GFX_PF_R16G16_SNORM = 0x11,
		GFX_PF_R16G16F = 0x12,
		GFX_PF_R9G9B9E5 = 0x13,
		GFX_PF_R8G8B8A8 = 0x14,
		GFX_PF_R8G8B8A8_SNORM = 0x15,
		GFX_PF_B8G8R8A8 = 0x16,
		GFX_PF_R8G8B8A8_SRGB = 0x17,
		GFX_PF_R10G10B10A2 = 0x18,
		GFX_PF_B10G10R10A2 = 0x19,
		GFX_PF_R11G11B10F = 0x1A,
		GFX_PF_R32G32F = 0x1B,
		GFX_PF_R16G16B16A16_UN = 0x1C,
		GFX_PF_R16G16B16A16F = 0x1D,
		GFX_PF_R32G32B32A32F = 0x1E,
		GFX_PF_BC1 = 0x1F,
		GFX_PF_BC1_SRGB = 0x20,
		GFX_PF_BC2 = 0x21,
		GFX_PF_BC2_SRGB = 0x22,
		GFX_PF_BC3 = 0x23,
		GFX_PF_BC3_SRGB = 0x24,
		GFX_PF_BC4 = 0x25,
		GFX_PF_BC5 = 0x26,
		GFX_PF_BC6_UH = 0x27,
		GFX_PF_BC6_SH = 0x28,
		GFX_PF_BC7 = 0x29,
		GFX_PF_BC7_SRGB = 0x2A,
		GFX_PF_R32G32B32A32_UN = 0x2B,
		GFX_PF_R32_UI = 0x2C,
		GFX_PF_R32G32_UI = 0x2D,
	};

	struct GfxImageStreamLevelCountAndSize
	{
		uint levelCount : 4;
		uint pixelSize : 28;
	};

	struct XPakEntryInfo
	{
		uint64_t key;
		int64_t offset;
		uint64_t size;
		unsigned __int64 xpakIndex : 5;
		unsigned __int64 compressed : 1;
		unsigned __int64 valid : 1;
		unsigned __int64 adjacentLeftType : 3;
		unsigned __int64 adjacentRightType : 3;
		unsigned __int64 adjacentLeft : 18;
		unsigned __int64 adjacentRight : 18;
		unsigned __int64 padding : 15;
	};

	struct GfxStreamedPartInfo
	{
		GfxImageStreamLevelCountAndSize levelCountAndSize;
		uint16_t width;
		uint16_t height;
		XPakEntryInfo xpakEntry;
	};

	struct GfxTexture
	{
		uint64_t data;
	};

	enum MapType : byte
	{
		MAPTYPE_NONE = 0x0,
		MAPTYPE_2D = 0x1,
		MAPTYPE_2D_ARRAY = 0x2,
		MAPTYPE_3D = 0x3,
		MAPTYPE_CUBE = 0x4,
		MAPTYPE_CUBE_ARRAY = 0x5,
		MAPTYPE_COUNT = 0x6,
	};

	struct GfxImage
	{
		GfxStreamedPartInfo streamedParts[4];
		byte streamedPartCount;
		GfxImageSemantic semantic;
		MapType mapType;
		GfxImageCategory category;
		byte useFallback;
		char __pad0[3];
		GfxTexture texture;
		GfxTexture fallbackTexture;
		unsigned int flags;
		bool delayLoadPixels;
		char __pad1[2];
		byte levelCount1;
		unsigned __int16 width1;
		unsigned __int16 height1;
		unsigned __int16 width;
		unsigned __int16 height;
		unsigned __int16 depth;
		int alignment;
		byte levelCount;
		byte fallbackLevel;
		byte streaming;
		byte* pixels;
		byte* fallbackPixels;
		uint totalSize;
		uint fallbackSize;
		std::uint32_t format;
		const char* name;
		unsigned int hash;
	};

	struct MaterialTextureDef
	{
		GfxImage* image;
		uint nameHash;
		vec2_t uvScale;
		byte texSizeShift[2];
		uint16_t uvOffset[3];
		uint16_t usage;
		byte isMatureContent;
	};

	struct Material
	{
		union
		{
			MaterialInfo info;
			const char* name;
		};
		MaterialConstantBufferInfo constantBufferInfo;
		byte textureCount;
		byte samplerCount;
		byte constantCount;
		GfxCameraRegion cameraRegion;
		MaterialTechniqueSet* techniqueSet;
		MaterialTextureDef* textureTable;
		MaterialSamplerDef* samplerTable;
		MaterialConstantDef* constantTable;
		Material* enemyMaterial;
	};

	struct TextureComboMaterial
	{
		Material* material;
		char unknown8[8];
	};

	struct TextureComboEntry
	{
		char unknown0[8];
		TextureComboMaterial* materials;
		std::int32_t materialCount;
		char unknown14[4];
		GfxImage* image;
		char unknown20[0x10];
	};

	struct TextureComboImage
	{
		char unknown0[0x10];
		GfxImage* image;
	};

	struct TextureCombo
	{
		const char* name;
		TextureComboEntry* entries;
		std::int32_t entryCount;
		char unknown14[4];
		TextureComboImage images[4];
		char unknown78[8];
	};

	struct FxEffectDef;
	struct FxImpactTable;
	struct SoundsImpactTable;
	struct XModel;
















	struct XModel;



	typedef int16_t BoneIndex;

	struct cbrushside_t
	{
		cplane_t* plane;
		contents_t cflags;
		int sflags;
	};

	struct BrushWrapper
	{
		vec3_t mins;
		contents_t contents;
		vec3_t maxs;
		uint numsides;
		cbrushside_t* sides;
		contents_t axial_cflags[2][3];
		int axial_sflags[2][3];
		uint numverts;
		vec3_t* verts;
		cplane_t* planes;
	};

	struct PhysGeomInfo
	{
		BrushWrapper* brush;
		int type;
		vec3_t orientation[3];
		vec3_t offset;
		vec3_t halfLengths;
	};

	struct PhysGeomList
	{
		uint count;
		PhysGeomInfo* geoms;
		contents_t contents;
	};

	struct Collmap
	{
		PhysGeomList* geomList;
		BoneIndex boneIndex;
	};

	struct DObjAnimMat
	{
		vec4_t quat;
		vec3_t trans;
		float transWeight;
	};

	enum AttachPointType : int32_t
	{
		ATTACH_POINT_WORLD = 0x0,
		ATTACH_POINT_DYNENT = 0x1,
		ATTACH_POINT_ENT = 0x2,
		ATTACH_POINT_BONE = 0x3,
	};

	enum ConstraintType : int32_t
	{
		CONSTRAINT_NONE = 0x0,
		CONSTRAINT_POINT = 0x1,
		CONSTRAINT_DISTANCE = 0x2,
		CONSTRAINT_HINGE = 0x3,
		CONSTRAINT_ACTUATOR = 0x4,
		CONSTRAINT_FAKE_SHAKE = 0x5,
		CONSTRAINT_LAUNCH = 0x6,
		CONSTRAINT_ANTENNA = 0x7,
		CONSTRAINT_ROPE = 0x8,
		CONSTRAINT_LIGHT = 0x9,
		NUM_CONSTRAINT_TYPES = 0xA,
	};

	struct PhysConstraint
	{
		ScrString_t targetname;
		ConstraintType type;
		AttachPointType attach_point_type1;
		int target_index1;
		ScrString_t target_ent1;
		ScrString_t target_bone1;
		AttachPointType attach_point_type2;
		int target_index2;
		ScrString_t target_ent2;
		ScrString_t target_bone2;
		vec3_t offset;
		vec3_t pos;
		vec3_t pos2;
		vec3_t dir;
		int flags;
		int timeout;
		int min_health;
		int max_health;
		float distance;
		float damp;
		float power;
		vec3_t force_scale;
		float misc_scale;
		float minAngle;
		float maxAngle;
		float minAngleYaw;
		float maxAngleYaw;
		MaterialHandle material;
		int model;
		int slice_count;
		float gravity;
		bool useAntennaXAxis;
		__int64 constraintHandle;
		int rope_index;
		int centity_num[5];
	};

	struct PhysConstraints
	{
		const char* name;
		uint count;
		PhysConstraint data[8];
	};

	typedef const FxEffectDef* FxEffectDefHandle;

	struct PhysPreset
	{
		const char* name;
		int flags;
		float mass;
		float bounce;
		float friction;
		float damping_linear;
		float damping_angular;
		float bulletForceScale;
		float explosiveForceScale;
		const char* sndAliasPrefix;
		int canFloat;
		float gravityScale;
		vec3_t centerOfMassOffset;
		vec3_t buoyancyBoxMin;
		vec3_t buoyancyBoxMax;
		FxEffectDef* trailFX;
		FxImpactTable* impactFX;
		SoundsImpactTable* impactSounds;
	};

	struct XBoneInfo
	{
		vec3_t bounds[2];
		vec3_t offset;
		float radiusSquared;
		byte collmap;
	};

	struct XModelAngle
	{
		short x;
		short y;
		short z;
		short w;
	};

	struct XModelCollTri_s
	{
		vec4_t plane;
		vec4_t svec;
		vec4_t tvec;
	};

	typedef XModelCollTri_s XModelCollTri;

	struct XModelCollSurf_s
	{
		XModelCollTri* collTris;
		int numCollTris;
		vec3_t mins;
		vec3_t maxs;
		BoneIndex boneIdx;
		contents_t contents;
		int surfFlags;
	};

	typedef XModelCollSurf_s XModelCollSurf;

	typedef int XPartBits[12];

	struct XSurfaceCollisionLeaf
	{
		uint16_t triangleBeginIndex;
	};

	struct XSurfaceCollisionAabb
	{
		uint16_t mins[3];
		uint16_t maxs[3];
	};

	struct XSurfaceCollisionNode
	{
		XSurfaceCollisionAabb aabb;
		uint16_t childBeginIndex;
		uint16_t childCount;
	};

	struct XSurfaceCollisionTree
	{
		vec3_t trans;
		vec3_t scale;
		uint32_t nodeCount;
		XSurfaceCollisionNode* nodes;
		uint32_t leafCount;
		XSurfaceCollisionLeaf* leafs;
	};

	struct XRigidVertList
	{
		unsigned __int16 boneOffset;
		unsigned __int16 vertCount;
		unsigned __int16 triOffset;
		unsigned __int16 triCount;
		XSurfaceCollisionTree* collisionTree;
	};

	enum XSurfaceFlags : uint16_t
	{
		XSURFACE_FLAG_SKINNED = 0x2,
		XSURFACE_FLAG_SIEGE = 0x8,

		XSURFACE_FLAG_STREAMED = 0x20,
		XSURFACE_FLAG_BLENDED = 0x80,
	};

	struct GfxStreamVertex
	{
		uint8_t Color[4];
		uint16_t UVUPosition;
		uint16_t UVVPosition;
		int32_t VertexNormal;
		int32_t VertexTangent;
	};

	struct GfxStreamWeight
	{
		uint8_t WeightVal1;
		uint8_t WeightVal2;
		uint8_t WeightVal3;
		uint8_t WeightVal4;
		uint16_t WeightID1;
		uint16_t WeightID2;
		uint16_t WeightID3;
		uint16_t WeightID4;
	};

	struct GfxStreamFace
	{
		uint16_t Index1;
		uint16_t Index2;
		uint16_t Index3;
	};

	enum XSurfaceSharedFlags : uint32_t
	{
		XSURFACE_SHARED_STREAMED = 0x1,
		XSURFACE_SHARED_RESIDENT = 0x2,
		XSURFACE_SHARED_RIGID = 0x8,
	};

	struct XSurfaceShared
	{
		uint32_t flags;
		uint32_t vertCount;
		uint32_t skinVertCount;
		uint32_t indexCount;
		byte* data;
		uint32_t dataSize;
		uint32_t posOffset;
		uint32_t vertsOffset;
		uint32_t indicesOffset;
		uint32_t skinWeightsOffset;
		void* vbPos;
		void* vbVerts;
		void* vbSkinWeights;
		void* ibIndices;
	};

	struct XSurface
	{
		byte tileMode;
		byte vertListCount;
		XSurfaceFlags flags;
		unsigned __int16 vertCount;
		unsigned __int16 triCount;
		uint32_t baseVertOffset;
		uint32_t baseIndexOffset;
		XSurfaceShared* shared;
		XRigidVertList* vertList;
		XPartBits partBits;
		uint64_t unk;
		const char* name;
	};

	struct XModelMesh
	{
		const char* name;
		uint nameHash;
		XPartBits partBits;
		byte numSurfs;
		float avgRenderTriArea;
		float avgCollisionTriArea;
		XPakEntryInfo xpakEntry;
		XSurface* surfs;
		XSurfaceShared* shared;
	};

	struct XModelMeshMaterials
	{
		ushort numMaterials;
		Material** materials;
		vec_t* himipInvSqRadii;
	};

	struct XModelTagPos
	{
		float x;
		float y;
		float z;
		char unknownC[4];
	};

	typedef uint64_t XModelUsage;

	struct XSubmodel
	{
		XModel* model;
		ScrString_t boneName;
		vec3_t trans;
		vec3_t rot;
	};

	struct XModel
	{
		const char* name;
		byte numBones;
		byte numRootBones;
		uint16_t numCosmeticBones;
		ScrString_t* boneNames;
		byte* parentList;
		XModelAngle* tagAngles;
		XModelTagPos* tagPositions;
		byte* partClassification;
		DObjAnimMat* baseMat;

		byte numLods;
		XModelLod highestShadowLod;
		XModelLod highestRenderLod;
		float areaScale;
		float cullOutRadius;

		float lodAreaScale[3];
		float lodCullScale[3];
		float averageTriArea[8];

		XModelLod lodCap[2];
		XModelMesh* meshes[8];
		XModelMeshMaterials* meshMaterials;
		XModelUsage usage;
		XModelCollSurf* collSurfs;
		int numCollSurfs;
		contents_t contents;
		XBoneInfo* boneInfo;
		float radius;
		vec3_t mins;
		vec3_t maxs;
		XModelMesh* collLod;
		byte numCollmaps;
		byte useMe;
		int flags;
		char __pad1[8];
		PhysPreset* physPreset;
		Collmap* collmaps;
		PhysConstraints* physConstraints;
		int numSubmodels;
		XSubmodel* submodels;
		uint nameHash;
		XPartBits combinedPartBits;
	};

	struct Bounds
	{
		vec3_t midPoint;
		vec3_t halfSize;
	};

	struct TriggerModel
	{
		contents_t contents;
		ushort hullCount;
		ushort firstHull;
	};

	struct TriggerHull
	{
		Bounds bounds;
		contents_t contents;
		ushort slabCount;
		ushort firstSlab;
	};

	struct TriggerSlab
	{
		vec3_t dir;
		float midPoint;
		float halfSize;
	};

	struct MapTriggers
	{
		std::uint32_t count;
		TriggerModel* models;
		std::uint32_t hullCount;
		TriggerHull* hulls;
		std::uint32_t slabCount;
		TriggerSlab* slabs;
	};

	struct MapEnts
	{
		const char* name;
		char* entityString;
		std::int32_t numEntityChars;
		MapTriggers trigger;
	};

	struct TTFDef
	{
		const char* name;
		std::int32_t fileLen;
		const char* file;
		char unknown18[0x20008];
	};

	union XAnimTransFrames
	{
		std::uint8_t(*_1)[3];
		std::uint16_t(*_2)[3];
	};

	union XAnimDynamicIndices
	{
		std::uint8_t _1[1];
		std::uint16_t _2[1];
	};

	struct XAnimPartTransFrames
	{
		float mins[3];
		float size[3];
		XAnimTransFrames frames;
		XAnimDynamicIndices indices;
	};

	union XAnimPartTransData
	{
		XAnimPartTransFrames frames;
		float frame0[3];
	};

	struct XAnimPartTrans
	{
		std::uint16_t size;
		std::uint8_t smallTrans;
		char unknown3[5];
		XAnimPartTransData u;
	};

	struct XAnimDeltaPartQuatDataFrames2
	{
		std::int16_t(*frames)[2];
		XAnimDynamicIndices indices;
	};

	union XAnimDeltaPartQuatData2
	{
		XAnimDeltaPartQuatDataFrames2 frames;
		std::int16_t frame0[2];
	};

	struct XAnimDeltaPartQuat2
	{
		std::uint16_t size;
		char unknown2[6];
		XAnimDeltaPartQuatData2 u;
	};

	struct XAnimDeltaPartQuatDataFrames
	{
		std::int16_t(*frames)[4];
		XAnimDynamicIndices indices;
	};

	union XAnimDeltaPartQuatData
	{
		XAnimDeltaPartQuatDataFrames frames;
		std::int16_t frame0[4];
	};

	struct XAnimDeltaPartQuat
	{
		std::uint16_t size;
		char unknown2[6];
		XAnimDeltaPartQuatData u;
	};

	struct XAnimDeltaPart
	{
		XAnimPartTrans* trans;
		XAnimDeltaPartQuat2* quat2;
		XAnimDeltaPartQuat* quat;
	};



	typedef uint16_t UnsignedShort;

	struct XAnimIKPitchBone
	{
		UnsignedShort index;
		vec3_t rotation;
		vec3_t translation;
	};

	struct XAnimIKPitchLayer
	{
		float angle;
		unsigned __int16 numBones;
		unsigned __int16 bonesStart;
	};

	union XAnimIndices
	{
		byte* _1;
		ushort* _2;
		void* data;
	};

	struct XAnimNotifyInfo
	{
		ScrString_t type;
		float time;
		ScrString_t param1;
		ScrString_t param2;
	};

	struct XAnimParts
	{
		const char* name;
		uint32_t randomDataByteCount;
		uint32_t dataShortCount;
		uint32_t extraChannelDataCount;
		uint32_t dataByteCount;
		uint32_t dataIntCount;
		uint32_t randomDataIntCount;
		unsigned __int16 numframes;
		unsigned __int16 numBones;
		bool bLoop;
		bool bLoopSync;
		bool bDelta;
		bool bDelta3D;
		bool bLeftHandGripIK;
		bool bHasBoneMask;
		bool bExtraChannel;
		uint streamedFileSize;
		uint16_t boneCount[10];
		byte assetType;
		bool pad;
		uint randomDataShortCount;
		uint indexCount;
		float framerate;
		float frequency;
		float primedLength;
		float loopEntryTime;
		uint numIKPitchLayers;
		uint numIKPitchBones;
		ScrString_t* names;
		byte* dataByte;
		__int16* dataShort;
		int* dataInt;
		__int16* randomDataShort;
		byte* randomDataByte;
		int* randomDataInt;
		byte* extraChannelData;
		XAnimIndices indices;
		XAnimIKPitchLayer* ikPitchLayers;
		XAnimIKPitchBone* ikPitchBones;
		XAnimNotifyInfo* notify;
		byte notifyCount;
		XAnimNotifyInfo* startupNotify;
		byte startupNotifyCount;
		XAnimNotifyInfo* shutdownNotify;
		byte shutdownNotifyCount;
		XAnimDeltaPart* deltaPart;
	};

	enum BoneCountTypes
	{
		NoneRotatedBoneCount,
		TwoDRotatedBoneCount,
		NormalRotatedBoneCount,
		TwoDStaticRotatedBoneCount,
		NormalStaticRotatedBoneCount,
		NormalTranslatedBoneCount,
		PreciseTranslatedBoneCount,
		StaticTranslatedBoneCount,
		NoneTranslatedBoneCount,
		TotalBoneCount
	};

	struct LightDescription;


	struct GfxDynamicBuffer
	{
		std::uint8_t* data;
		std::uint32_t stride;
		std::uint32_t count;
		char unknown10[0x28];
	};

	struct NewLensflareSpread // value of a quad: base + step * index + random
	{
		float base;
		float step;
		float random;
		std::uint32_t seed;
	};

	struct NewLensflarePlace
	{
		NewLensflareSpread spread;
		std::uint32_t flags;
	};

	enum LensflareScaleType : std::uint32_t
	{
		LENSFLARE_SCREEN_SCALE = 0,
		LENSFLARE_WORLD_SCALE = 1,
	};

	enum LensflareType : std::uint32_t
	{
		LENSFLARE_DIRECTIONAL = 1,
		LENSFLARE_RADIAL = 2,
	};

	enum LensflareGradientMode : std::uint32_t
	{
		LENSFLARE_GRADIENT_NONE = 0,
		LENSFLARE_GRADIENT_SPRITE_TO_SCREEN = 1,
		LENSFLARE_GRADIENT_SPRITE_TO_SCREEN_X = 2,
		LENSFLARE_GRADIENT_SPRITE_TO_SCREEN_Y = 3,
		LENSFLARE_GRADIENT_SPRITE_TO_SOURCE = 4,
		LENSFLARE_GRADIENT_SOURCE_TO_SCREEN = 5,
		LENSFLARE_GRADIENT_SOURCE_TO_SCREEN_X = 6,
		LENSFLARE_GRADIENT_SOURCE_TO_SCREEN_Y = 7,
	};

	enum LensflareGradientMixMode : std::uint32_t
	{
		LENSFLARE_GRADIENT_MULTIPLY = 0,
		LENSFLARE_GRADIENT_ADD = 1,
		LENSFLARE_GRADIENT_MIN = 2,
		LENSFLARE_GRADIENT_MAX = 3,
	};

	struct LensflareDistanceRamp
	{
		float slope;
		float offset;
	};

	struct LensflareGradient
	{
		LensflareGradientMode modes[2];
		LensflareGradientMixMode mixMode;
		float radialPosBegin[2];
		float radialPosEnd[2];
		float innerValue[2];
		float outerValue[2];
		float power[2];
	};

	struct NewLensflareElement
	{
		const char* name;
		std::uint32_t count;
		char unknownC[0x4];
		NewLensflarePlace position[2];
		char unknown38[0x34];
		NewLensflarePlace offset[2];
		NewLensflareSpread turn;
		std::uint32_t flags;
		LensflareScaleType scaleType;
		LensflareGradient scaleGradient;
		NewLensflareSpread size[2];
		LensflareGradient colorGradient;
		float intensity;
		char unknown138[0xC];
		float color[3];
		LensflareDistanceRamp distanceRamps[2];
		float distanceScale;
		float distanceBias;
		float distancePower;
		char unknown16C[0x34];
		float tilt;
		char unknown1A4[0x4];
		GfxDynamicBuffer buffer;
		GfxImage* image;
		float colorIntensity;
		float grimeIntensity;
	};

	struct NewLensflareGradient
	{
		std::uint32_t mode;
		float values[10];
	};

	struct NewLensflareLook
	{
		std::uint32_t flags;
		float screenShare;
		float pictureShare;
		float tilt;
		float turnScale[2];
		float turnOffset[2];
		NewLensflareGradient offset;
		NewLensflareGradient size;
		NewLensflareGradient brightness;
		NewLensflareGradient turn;
	};

	struct NewLensflareQuad
	{
		float position[2];
		float unknown8[2];
		float offset[2];
		float axes[2][2];
		std::uint32_t element;
		float size[2];
		float color[3];
	};

	struct NewLensflareDef
	{
		const char* name;
		NewLensflareElement* elements;
		NewLensflareLook* looks;
		NewLensflareQuad* quads;
		GfxDynamicBuffer quadBuffer;
		GfxDynamicBuffer lookBuffer;
		std::uint16_t elementCount;
		std::uint16_t quadCount;
		char unknown94[4];
		GfxImage* image;
		LensflareType type;
		char unknownA4[4];
	};

	struct FxNamedReference
	{
		const char* name;
		std::uint32_t hash;
		char unknownC[4];
	};

	struct GfxLightDef;





	struct FxTrailVertex
	{
		char data[0x14];
	};

	struct FxTrailDef
	{
		int scrollTimeMsec;
		int repeatDist;
		int unknown8;
		float fadeInDist;
		float fadeOutDist;
		std::uint32_t vertCount;
		FxTrailVertex* verts;
		std::uint32_t indCount;
		char unknown24[4];
		std::uint16_t* inds;
	};

	union FxElemExtendedDefPtr
	{
		void* unknownDef;
		void* spotLightDef;
		FxTrailDef* trailDef;
		std::uint8_t* unknownA;
		LightDescription* lightDescription;
		NewLensflareDef* lensflareDef;
	};



	enum FxElemFlags
	{
		FX_ELEM_UNKNOWN_2 = 0x2,
		FX_ELEM_UNKNOWN_80 = 0x80,
		FX_ELEM_HAS_GRAVITY = 0x4000000,
		FX_ELEM_UNKNOWN_20000000 = 0x20000000, // on every stock light element
	};

	enum FxElemExtraFlags : std::int32_t
	{
		FX_ELEM_EXTRA_CLIENT_BRIGHTNESS = 0x400,
		FX_ELEM_LENSFLARE_OCCLUDED_BY_GEOMETRY = 0x2000,
		FX_ELEM_LENSFLARE_OCCLUDED_BY_PARTICLES = 0x4000,
	};

	enum FxElemType : std::uint8_t
	{
		FX_ELEM_TYPE_SPRITE_BILLBOARD = 0,
		FX_ELEM_TYPE_SPRITE_ORIENTED = 1,
		FX_ELEM_TYPE_SPRITE_ROTATED = 2,
		FX_ELEM_TYPE_TAIL = 3,
		FX_ELEM_TYPE_LINE = 4,
		FX_ELEM_TYPE_TRAIL = 5,
		FX_ELEM_TYPE_CLOUD = 6,
		FX_ELEM_TYPE_MODEL = 7,
		FX_ELEM_TYPE_OMNI_LIGHT = 8,
		FX_ELEM_TYPE_UNKNOWN_9 = 9,
		FX_ELEM_TYPE_SPOT_LIGHT = 10,
		FX_ELEM_TYPE_SOUND = 11,
		FX_ELEM_TYPE_LENS_FLARE = 12,
		FX_ELEM_TYPE_DECAL = 13,
		FX_ELEM_TYPE_RUNNER = 14,
		FX_ELEM_TYPE_UNKNOWN_15 = 15,
		FX_ELEM_TYPE_UNKNOWN_16 = 16,
	};

	struct VehicleFxDef
	{
		const char* name;
		const char* unknown8;
		char unknown10[8];
		FxEffectDef* unknown18[0x28];
		FxEffectDef* unknown158[0x28];
		FxEffectDef* unknown298[0x28];
	};

	struct RumbleGraph
	{
		const char* name;
		float knots[16][2];
		std::uint16_t knotCount;
	};

	struct RumbleInfo
	{
		const char* name;
		int duration;
		float range;
		RumbleGraph* highRumbleGraph;
		RumbleGraph* lowRumbleGraph;
		char unknown20[0x1C];
		scr_string_t unknown3C;
	};

	struct VehicleSoundName
	{
		const char* name;
		char unknown8[0x20];
	};

	struct VehicleEngineSounds
	{
		char unknown0[0x50];
		VehicleSoundName unknown50[5];
		VehicleSoundName unknown118[5];
		char unknown1E0[0x88];
		const char* unknown268;
		char unknown270[0x18];
		const char* unknown288;
		char unknown290[0x18];
		const char* unknown2A8;
		char unknown2B0[0x10];
	};

	struct VehicleSoundEntry
	{
		char unknown0[8];
		const char* name;
		char unknown10[8];
	};

	struct VehicleSurfaceSound
	{
		const char* name;
		VehicleSoundName* unknown8;
		const char* unknown10;
		char unknown18[8];
		const char* unknown20;
		scr_string_t unknown28;
		char unknown2C[4];
	};

	struct VehicleSoundRef
	{
		const char* name;
		char unknown8[8];
	};

	struct VehicleSoundDef
	{
		const char* name;
		VehicleEngineSounds engine;
		const char* unknown2C8;
		char unknown2D0[0x10];
		VehicleSoundEntry unknown2E0[0x28];
		VehicleSoundName unknown6A0[0x14];
		VehicleSurfaceSound unknown9C0[0x14];
		VehicleSoundRef unknownD80[0x28];
	};

	struct ShellshockParams
	{
		const char* name;
		char unknown8[0x38];
		const char* unknown40;
		const char* unknown48;
		char unknown50[0x40];
		const char* unknown90;
		char unknown98[0x18];
	};

	struct BitField
	{
		const char* name;
		char unknown8[4];
		std::uint32_t rowCount;
		std::uint32_t columnCount;
		char unknown14[4];
		std::uint64_t* bits;
	};

	union FxEffectDefRef
	{
		const char* name;
		const FxEffectDef* handle;
	};

	struct FxElemAtlas
	{
		byte behavior;
		byte index;
		byte fps;
		byte loopCount;
		byte colIndexBits;
		byte rowIndexBits;
		byte indexRange;
	};

	struct FxIntRange
	{
		int base;
		int amplitude;
	};

	union FxElemDefUnion
	{
		FxIntRange cloudDensityRange;
	};

	struct FxElemMarkVisuals
	{
		Material* materials[3];
	};

	struct FxElemSound
	{
		const char* sound;
		unsigned int soundAlias;
		byte pad[4];
	};

	struct FxElemLensFlareVisual
	{
		std::uint8_t guid[16];
		float direction[3];
		float radius; // of the occlusion disc
	};

	union FxElemVisuals
	{
		const void* anonymous;
		Material* material;
		XModel* model;
		FxEffectDefRef effectDef;
		FxElemSound soundName;
		LightDescription* lightDescription;
		GfxLightDef* lightDef;
		FxElemLensFlareVisual lensFlare;
		char editorEffectName[64];
	};

	union FxElemDefVisuals
	{
		FxElemMarkVisuals* markArray;
		FxElemVisuals* array;
		FxElemVisuals instance;
	};

	struct FxFloatRange
	{
		float base;
		float amplitude;
	};

	struct FxSpawnDefLooping
	{
		int intervalMsec;
		int count;
		FxIntRange spawnCount;
	};

	struct FxSpawnDefOneShot
	{
		FxIntRange count;
	};

	union FxSpawnDef
	{
		FxSpawnDefLooping looping;
		FxSpawnDefOneShot oneShot;
	};

	struct FxElemVelStateSample
	{
		char data[0x60];
	};

	struct FxElemVisualState
	{
		std::uint8_t color[4];
		float rotationDelta;
		float rotationTotal;
		float size[2];
		float scale;
		float emissive;
		float lightRadius;
		float lightAngle;
		float unknown24;
	};

	struct FxElemVisStateSample
	{
		FxElemVisualState base;
		FxElemVisualState amplitude;
	};

	static_assert(sizeof(FxElemVisStateSample) == 0x50);

	struct FxElemDef
	{
		int flags;
		int extraFlags;
		FxSpawnDef spawn;
		FxFloatRange spawnRange;
		FxFloatRange fadeInRange;
		FxFloatRange fadeOutRange;
		float spawnFrustumCullRadius;
		FxIntRange spawnDelayMsec;
		FxIntRange lifeSpanMsec;
		FxFloatRange spawnOrigin[3];
		FxFloatRange spawnOffsetRadius;
		FxFloatRange spawnOffsetHeight;
		byte spawnOffsetAxis;
		byte pad_6d[3];
		FxFloatRange spawnAngles[3];
		FxFloatRange angularVelocity[3];
		FxFloatRange initialRotation;
		unsigned int rotationAxis;
		FxFloatRange gravity;
		FxFloatRange reflectionFactor;
		FxElemAtlas atlas;
		byte pad_bf[1];
		float windInfluence;
		byte elemType;
		byte visualCount;
		byte velIntervalCount;
		byte inhIntervalCount;
		byte attIntervalCount;
		byte visStateIntervalCount;
		byte pad_ce[2];
		FxElemVelStateSample* velSamples;
		void* inheritSamples;
		FxElemVisStateSample* visSamples;
		void* attSamples;
		FxElemDefVisuals visuals;
		FxElemDefVisuals computeVisuals;
		float collMins[3];
		float collMaxs[3];
		float attractorLocalPosition[3];
		byte pad_194[4];
		FxEffectDefRef effectOnImpact;
		FxEffectDefRef effectOnDeath;
		FxEffectDefRef effectEmitted;
		FxFloatRange emitDist;
		FxFloatRange emitDistVariance;
		FxFloatRange emitDensity;
		float emitSizeForDensity;
		byte pad_1cc[4];
		FxEffectDefRef effectAttached;
		FxFloatRange attachedDensity;
		float attachedSizeForDensity;
		byte pad_1e4[4];
		FxElemExtendedDefPtr extended;
		byte displacement;
		byte lightingFrac;
		byte depthMultiplier;
		byte pad_1f3[1];
		unsigned short alphaFadeTimeMsec;
		unsigned short maxWindStrength;
		unsigned short spawnIntervalAtMaxWind;
		unsigned short lifespanAtMaxWind;
		FxElemDefUnion u;
		byte pad_204[4];
		FxElemSound spawnSound;
		FxElemSound followSound;
		float billboardPivot[2];
		float alphaDissolve;
		float zFeather;
		unsigned int falloffBeginAngle;
		unsigned int falloffEndAngle;
		float hdrScale;
		float levelsInputMin;
		float levelsInputMax;
		float levelsOutputMin;
		float levelsOutputMax;
		float desaturationAmount;
		bool useOldHDRScale;
		byte pad_259[1];
		unsigned short libDefIndex;
		unsigned short libVisualIndex;
		byte pad_25e[2];
	};

	struct FxEffectDef
	{
		const char* name;
		int flags;
		short elemDefCountLooping;
		short elemDefCountOneShot;
		short elemDefCountEmission;
		byte pad_12[2];
		int totalSize;
		int msecLoopingLife;
		int msecNonLoopingLife;
		FxElemDef* elemDefs;
		float boundingBoxDim[3];
		float boundingBoxCentre[3];
		float occlusionQueryDepthBias;
		int occlusionQueryFadeIn;
		int occlusionQueryFadeOut;
		FxFloatRange occlusionQueryScaleRange;
		byte pad_54[4];
		FxElemSound loopedSound;
		byte normalsShape;
		byte pad_69[3];
		float normalsOffset[3];
		float normalsNormal[3];
		int gpuMsecLife;
		unsigned short libDefIndex;
		byte pad_8a[6];
	};

	struct XCamUnknown48
	{
		scr_string_t name;
		std::uint32_t count;
		std::uint8_t* data;
	};

	struct XCamUnknown50
	{
		scr_string_t name;
		char unknown4[4];
		std::uint32_t count;
		char unknownC[4];
		std::uint8_t* data;
		char unknown18[8];
	};

	struct XCamUnknown60
	{
		scr_string_t name;
		char unknown4[4];
	};

	struct XCam
	{
		const char* name;
		const char* unknown8;
		char unknown10[8];
		std::uint32_t unknown50Count;
		std::uint32_t unknown58Count;
		char unknown20[4];
		std::uint32_t unknown60Count;
		char unknown28[0x20];
		XCamUnknown48* unknown48;
		XCamUnknown50* unknown50;
		std::uint8_t* unknown58;
		XCamUnknown60* unknown60;
		XAnimNotifyInfo* notify;
		std::uint8_t notifyCount;
		char unknown71[7];
		XAnimNotifyInfo* notify78;
		std::uint8_t notify78Count;
		char unknown81[7];
		XAnimNotifyInfo* notify88;
		std::uint8_t notify88Count;
		char unknown91[0x17];
	};

	struct StringTableCell
	{
		const char* string;
		char unknown8[8];
	};

	struct StringTable
	{
		const char* name;
		std::int32_t columnCount;
		std::int32_t rowCount;
		StringTableCell* values;
		std::int16_t* cellIndex;
	};

	struct SurfaceFxTable
	{
		const char* name;
		FxEffectDef* fx[40];
	};

	struct SurfaceSoundDef
	{
		const char* name;
		char unknown8[0xA0];
	};

	struct FootstepTableDef
	{
		const char* name;
		SurfaceSoundDef* sounds[7];
	};

	struct EntitySoundImpacts
	{
		const char* name;
		char unknown8[0x108];
	};

	struct SoundsImpactTable
	{
		const char* name;
		SurfaceSoundDef* surfaceSound;
		EntitySoundImpacts* entitySound10;
		EntitySoundImpacts* entitySound18;
	};

	struct ZBarrierBoard
	{
		XModel* boardModel;
		XModel* alternateBoardModel;
		XModel* upgradedBoardModel;
		const char* tearAnim;
		const char* boardAnim;
		FxEffectDef* repairFx[2];
		float repairFxOffset[2][3];
		std::uint32_t repairSound;
		std::uint32_t repairHoverSound;
		std::int32_t pauseAndRepeatRepairSound;
		float pauseBetweenRepSoundsMin;
		float pauseBetweenRepSoundsMax;
		scr_string_t zombieTearAnimState;
		scr_string_t zombieTearAnimSubState;
		std::int32_t numRepsToTear;
	};

	struct ZBarrierDef
	{
		const char* name;
		std::uint32_t generalRepairSounds[2];
		std::uint32_t upgradedGeneralRepairSounds[2];
		std::int32_t useDelayBetweenGeneralRepSounds;
		float delayBetweenGeneralRepSounds;
		std::int32_t earthquakeOnRepair;
		float earthquakeMinScale;
		float earthquakeMaxScale;
		float earthquakeMinDuration;
		float earthquakeMaxDuration;
		float earthquakeRadius;
		char unknown38[4];
		std::int32_t autoHideOpenPieces;
		std::int32_t taunts;
		std::int32_t reachThroughAttacks;
		scr_string_t zombieTauntAnimState;
		scr_string_t zombieReachThroughAnimState;
		std::int32_t numAttackSlots;
		float attackSpotHorzOffset;
		XModel* collisionModel;
		ZBarrierBoard boards[6];
	};

	enum ScriptBundleValueType : std::uint32_t
	{
		SCRIPTBUNDLE_VALUE_STRING = 0,
		SCRIPTBUNDLE_VALUE_INT = 1,
		SCRIPTBUNDLE_VALUE_XANIM = 3,
		SCRIPTBUNDLE_VALUE_XANIM_2 = 4,
		SCRIPTBUNDLE_VALUE_XMODEL = 6,
		SCRIPTBUNDLE_VALUE_SURFACEFX_TABLE = 0xA,
		SCRIPTBUNDLE_VALUE_XCAM = 0xD,
		SCRIPTBUNDLE_VALUE_IMAGE = 0xF,
	};

	union ScriptBundleValue
	{
		void* anonymous;
		GfxImage* image;
		XAnimParts* anim;
		XCam* xcam;
		XModel* model;
		SurfaceFxTable* surfaceFx;
	};

	struct ScriptBundleKVP
	{
		scr_string_t key;
		scr_string_t value;
		ScriptBundleValueType type;
		char unknownC[4];
		ScriptBundleValue asset;
	};

	struct ScriptBundleObject
	{
		std::uint32_t kvpCount;
		char unknown4[4];
		ScriptBundleKVP* kvps;
	};

	enum ScriptBundleScope : std::uint32_t
	{
		SCRIPTBUNDLE_SCOPE_SERVER = 0,
		SCRIPTBUNDLE_SCOPE_CLIENT = 1,
	};

	struct ScriptBundle
	{
		const char* name;
		scr_string_t type;
		ScriptBundleScope scope;
		std::uint32_t kvpCount;
		char unknown14[4];
		ScriptBundleKVP* kvps;
		std::uint32_t objectCount;
		char unknown24[4];
		ScriptBundleObject* objects;
	};

	struct GlassDef
	{
		const char* name;
		char unknown8[0x20];
		Material* material28;
		Material* material30;
		Material* material38;
		const char* string40;
		const char* string48;
		const char* string50;
		FxEffectDef* fx58;
		FxEffectDef* fx60;
	};

	struct Glass
	{
		GlassDef* def;
		std::uint32_t index;
		std::uint32_t brushModel;
		vec3_t origin;
		vec3_t angles;
		vec3_t mins;
		vec3_t maxs;
		std::uint8_t unknown40;
		std::uint8_t outlineCount;
		std::uint8_t unknown42;
		char __pad0[5];
		vec2_t* outline;
		char unknown50[0x38];
	};

	struct Glasses
	{
		const char* name;
		std::uint32_t glassCount;
		char unknownC[4];
		Glass* glasses;
		std::uint8_t* physicalMemory;
		std::uint32_t physicalMemorySize;
		char unknown24[4];
		std::uint8_t* virtualMemory;
		std::uint32_t virtualMemorySize;
		std::uint32_t limits[9];
	};

	struct DestructibleStage // sub_142379930, sub_14237A290
	{
		scr_string_t showBone;
		scr_string_t cosmeticBones[4];
		float breakHealth;
		float maxTime;
		std::uint32_t flags;
		FxEffectDef* effect;
		scr_string_t effectTag;
		scr_string_t unknown2C;
		FxEffectDef* breakEffect;
		scr_string_t breakEffectTag;
		char unknown3C[4];
		const char* breakSound;
		const char* breakNotify;
		const char* loopSound;
		XModel* spawnModels[3];
		PhysPreset* physPreset;
	};

	struct DestructiblePiece
	{
		DestructibleStage stages[7];
		std::uint8_t parentPiece;
		char unknown349[3];
		float parentDamage;
		float bulletDamageScale;
		float explosiveDamageScale;
		float meleeDamageScale;
		float impactDamageScale;
		float entityDamageScale;
		char unknown364[4];
		PhysConstraints* physConstraints;
		std::int32_t health;
		char unknown374[4];
		const char* damageSound;
		FxEffectDef* burnEffect;
		const char* burnSound;
		scr_string_t label;
		XPartBits stageBones; // hidden before the present stage is shown (sub_14237B5F0)
		char unknown3C4[4];
	};

	struct DestructibleDef
	{
		const char* name;
		XModel* model;
		XModel* unknown10;
		std::uint32_t pieceCount;
		char unknown1C[4];
		DestructiblePiece* pieces;
		char unknown28[8];
	};

	struct XModelAlias
	{
		const char* name;
		XModel* models[50];
	};

	struct CharacterModelPair
	{
		XModel* model;
		XModelAlias* alias;
	};

	struct CharacterModelEntry
	{
		XModel* model;
		char unknown8[8];
	};

	struct Character
	{
		const char* name;
		char unknown8[8];
		ScriptBundle* bundles[10];
		CharacterModelPair pair60;
		CharacterModelPair pair70;
		XModelAlias* alias80;
		CharacterModelPair pair88;
		CharacterModelPair pair98;
		XModel* modelA8;
		XModel* modelB0;
		XModel* modelB8;
		XModelAlias* aliasC0;
		CharacterModelPair pairsC8[8];
		CharacterModelEntry models148[17];
		const char* string258;
		const char* string260;
		char unknown268[8];
	};

	struct AimTableEntry
	{
		const char* string;
		scr_string_t unknown8;
		char unknownC[0x14];
	};

	struct AimTable
	{
		const char* name;
		scr_string_t unknown8;
		char unknownC[4];
		AimTableEntry entries[25];
	};

	struct AnimSelectorColumn
	{
		scr_string_t unknown0;
		scr_string_t unknown4;
		char unknown8[0x10];
	};

	struct AnimSelectorValue
	{
		scr_string_t unknown0;
		char unknown4[4];
	};

	struct AnimSelectorRow
	{
		AnimSelectorValue* values;
		std::uint32_t valueCount;
		char unknownC[4];
	};

	struct AnimSelectorTable
	{
		scr_string_t name;
		char unknown4[4];
		AnimSelectorColumn* columns;
		std::uint32_t columnCount;
		char unknown14[4];
		AnimSelectorRow* rows;
		std::uint32_t rowCount;
		char unknown24[0x34];
	};

	struct AnimSelectorTableSet
	{
		const char* name;
		AnimSelectorTable* tables;
		std::uint32_t tableCount;
		char unknown14[4];
	};

	struct AnimMappingTableEntry
	{
		scr_string_t name;
		char unknown4[4];
		scr_string_t* animNames;
		std::uint32_t animCount;
		char unknown14[4];
	};

	struct AnimMappingTable
	{
		const char* name;
		AnimMappingTableEntry* entries;
		std::uint32_t entryCount;
		char unknown14[4];
	};

	struct AnimStateUnknown8
	{
		scr_string_t name;
		char unknown4[4];
		std::uint32_t* values;
		std::uint32_t valueCount;
		char unknown14[4];
	};

	struct AnimState
	{
		scr_string_t name;
		scr_string_t unknown4;
		char unknown8[0xC];
		scr_string_t unknown14[7];
		std::uint32_t* values;
		std::uint32_t valueCount;
		char unknown3C[4];
	};

	struct AnimStateTransition
	{
		scr_string_t name;
		scr_string_t unknown4;
		char unknown8[0xC];
		scr_string_t unknown14[7];
	};

	struct AnimStateMachine
	{
		const char* name;
		AnimStateUnknown8* unknown8;
		std::uint32_t unknown8Count;
		char unknown14[4];
		AnimState* states;
		std::uint32_t stateCount;
		char unknown24[4];
		AnimStateTransition* transitions;
		std::uint32_t transitionCount;
		char unknown34[4];
	};

	struct BehaviorStateEvent
	{
		char unknown0[4];
		scr_string_t unknown4;
		char unknown8[8];
	};

	struct BehaviorState
	{
		scr_string_t unknown0[7];
		char unknown1C[4];
		BehaviorStateEvent* events;
		std::uint32_t eventCount;
		char unknown2C[4];
	};

	struct BehaviorStateMachine
	{
		const char* name;
		BehaviorState* states;
		std::uint32_t stateCount;
		char unknown14[4];
		BehaviorState* unknown18;
	};

	struct BehaviorTreeNode
	{
		scr_string_t name;
		char unknown4[0xC];
		std::uint32_t* values;
		std::uint32_t valueCount;
		char unknown1C[4];
		BehaviorStateMachine* stateMachine;
		scr_string_t unknown28[6];
		char unknown40[8];
	};

	struct BehaviorTree
	{
		const char* name;
		BehaviorTreeNode* nodes;
		std::uint32_t nodeCount;
		char unknown14[4];
		std::uint32_t* unknown18;
		std::uint32_t unknown18Count;
		char unknown24[4];
	};

	struct AITypeUnknown828
	{
		char unknown0[4];
		scr_string_t names[64];
	};

	struct AIType
	{
		const char* name;
		const char* string8;
		const char* string10;
		char unknown18[8];
		scr_string_t unknown20[4];
		std::uint32_t unknown20Count;
		scr_string_t unknown34;
		char unknown38[0x120];
		scr_string_t unknown158[100];
		scr_string_t unknown2E8[4];
		char unknown2F8[4];
		scr_string_t unknown2FC;
		char unknown300[0x1C];
		scr_string_t unknown31C;
		scr_string_t unknown320;
		char unknown324[4];
		scr_string_t unknown328;
		scr_string_t unknown32C;
		char unknown330[0x30];
		FootstepTableDef* footstepTable;
		char unknown368[8];
		SurfaceFxTable* surfaceFxTable;
		char unknown378[0x48];
		scr_string_t unknown3C0;
		char unknown3C4[0xF4];
		Character* characters[8];
		std::uint32_t characterCount;
		char unknown4FC[4];
		BehaviorTree* behaviorTree;
		AnimStateMachine* animStateMachine;
		AnimSelectorTableSet* animSelectorTableSet;
		char unknown518[8];
		AnimMappingTable* animMappingTables[3];
		AimTable* aimTable;
		ScriptBundle* bundle540;
		ScriptBundle* bundles548[5];
		ScriptBundle* bundle570;
		scr_string_t unknown578;
		scr_string_t unknown57C;
		ScriptBundle* bundle580;
		scr_string_t unknown588[128];
		char unknown788[4];
		scr_string_t unknown78C[32];
		char unknown80C[4];
		scr_string_t unknown810;
		char unknown814[4];
		const char* string818;
		GfxImage* image;
		AITypeUnknown828 unknown828;
		char unknown92C[4];
	};

	struct CosmeticVariantModel
	{
		XModel* model;
		XModel* model8;
		const char* string10;
		char unknown18[0x18];
	};

	struct CosmeticVariant
	{
		CosmeticVariantModel models[2];
		CosmeticVariantModel models60[2];
		const char* stringC0;
		const char* stringC8;
		const char* stringD0;
		GfxImage* image;
	};

	struct AttachmentCosmeticVariant
	{
		const char* name;
		CosmeticVariant* variants;
		std::uint32_t variantCount;
		char unknown14[4];
	};

	struct hkVector4
	{
		float v[4];
	};

	struct hkAabb
	{
		hkVector4 min;
		hkVector4 max;
	};

	template <typename T>
	struct hkArray
	{
		T* data;
		std::int32_t size;
		std::uint32_t capacityAndFlags;
	};

	struct hkReferencedObject
	{
		void* vtable;
		std::uint16_t memSizeAndFlags;
		std::int16_t referenceCount;
		char __pad0[4];
	};

	struct hkStringObject : hkReferencedObject
	{
		const char* string;
	};

	struct hkcdStaticTreeNode6
	{
		std::uint8_t xyz[3];
		std::uint8_t hiData;
		std::uint8_t loData[2];
	};

	struct hkcdStaticTreeStorage6
	{
		hkArray<hkcdStaticTreeNode6> nodes;
		hkAabb domain;
	};

	struct hkcdStaticAabbTree : hkReferencedObject
	{
		char unknown10[8];
		hkcdStaticTreeStorage6* tree;
	};

	enum hkaiNavMeshEdgeFlags : std::uint8_t
	{
		HKAI_EDGE_ORIGINAL = 0x4,
		HKAI_EDGE_USER = 0x10,
	};

	struct hkaiNavMeshFace
	{
		std::int32_t startEdgeIndex;
		std::int32_t startUserEdgeIndex;
		std::int16_t numEdges;
		std::int16_t numUserEdges;
		std::int16_t clusterIndex;
		std::uint16_t padding;
	};

	struct hkaiNavMeshEdge
	{
		std::int32_t a;
		std::int32_t b;
		std::uint32_t oppositeEdge;
		std::uint32_t oppositeFace;
		std::uint8_t flags;
		std::uint8_t paddingByte;
		std::uint16_t userEdgeCost;
	};

	struct hkaiNavMeshFaceData
	{
		std::uint32_t material;
		std::uint32_t unknown4;
	};

	struct hkaiNavMesh : hkReferencedObject
	{
		hkArray<hkaiNavMeshFace> faces;
		hkArray<hkaiNavMeshEdge> edges;
		hkArray<hkVector4> vertices;
		hkArray<void> streamingSets;
		hkArray<hkaiNavMeshFaceData> faceData;
		hkArray<std::uint32_t> edgeData;
		std::int32_t faceDataStriding;
		std::int32_t edgeDataStriding;
		std::uint8_t flags;
		char __pad1[7];
		hkAabb aabb;
		float erosionRadius;
		char __pad2[4];
		std::uint64_t userData;
	};

	struct hkaiStaticTreeNavMeshQueryMediator : hkReferencedObject
	{
		hkcdStaticAabbTree* tree;
		hkaiNavMesh* navMesh;
	};

	struct hkaiUserEdgePair
	{
		float x[4]; // A0 A1 B0 B1
		float y[4];
		float z[4];
		std::uint32_t instanceUid[2];
		std::uint32_t face[2];
		std::int32_t userData[2]; // path nodes
		std::uint16_t cost[2]; // upper half of a float
		std::uint8_t direction;
		char __pad0[3];
	};

	static_assert(sizeof(hkaiUserEdgePair) == 0x50);

	struct hkaiUserEdgePairArray : hkReferencedObject
	{
		hkArray<hkaiUserEdgePair> pairs;
	};

	struct hkaiNavMeshClearanceCacheSeeder : hkReferencedObject
	{
		hkArray<void> caches;
	};

	struct hkaiDirectedGraphNode
	{
		std::int32_t startEdgeIndex;
		std::int32_t numEdges;
	};

	struct hkaiDirectedGraphEdge
	{
		std::uint16_t cost;
		std::uint16_t flags;
		std::uint32_t target;
	};

	struct hkaiDirectedGraphExplicitCost : hkReferencedObject
	{
		hkArray<hkVector4> positions;
		hkArray<hkaiDirectedGraphNode> nodes;
		hkArray<hkaiDirectedGraphEdge> edges;
		hkArray<std::uint32_t> nodeData;
		hkArray<std::uint32_t> edgeData;
		std::int32_t nodeDataStriding;
		std::int32_t edgeDataStriding;
		hkArray<void> streamingSets;
	};

	struct hkaiNavMeshSimplificationSettings
	{
		char unknown0[0x80];
		hkArray<hkVector4> userVertices;
		bool saveInputSnapshot;
		char __pad0[7];
		const char* snapshotFilename;
	};

	struct hkaiNavMeshGenerationSettings : hkReferencedObject
	{
		float characterHeight;
		char __pad1[0xC];
		hkVector4 up;
		char unknown30[0x60];
		char regionPruningSettings[0x10];
		hkArray<hkVector4> regionSeedPoints;
		hkArray<void> regionConnections;
		std::uint8_t wallClimbingSettings[2];
		char __pad2[0xE];
		hkAabb boundsAabb;
		hkArray<void*> carvers;
		hkArray<void*> painters;
		void* painterOverlapCallback;
		std::uint32_t defaultConstructionProperties;
		char __pad3[4];
		hkArray<void> materialMap;
		bool fixupOverlappingTriangles;
		char unknown131[0x1B];
		std::uint8_t characterWidthUsage;
		bool enableSimplification;
		char __pad4[2];
		hkaiNavMeshSimplificationSettings simplificationSettings;
		std::int32_t carvedMaterial;
		std::int32_t carvedCuttingMaterial;
		char unknown1F8[0x10];
		hkArray<void> overrideSettings;
		char __pad5[8];
	};

	struct hkaiNavVolumeGenerationSettings : hkReferencedObject
	{
		hkAabb volumeAabb;
		float maxHorizontalRange;
		float maxVerticalRange;
		char __pad1[8];
		hkVector4 up;
		float characterHeight;
		float characterDepth;
		float characterWidth;
		float cellWidth;
		std::uint8_t resolutionRoundingMode;
		std::uint16_t maxChunkSize[3];
		bool doGreedyMergeAfterCombine;
		char __pad2[7];
		void* chunkDomainCallback;
		float border;
		bool useBorderCells;
		char __pad3[3];
		float nodeWeight;
		float edgeWeight;
		bool estimateNewEdges;
		char __pad4[3];
		std::int32_t iterationsStabilizationThreshold;
		float iterationsStabilizationFraction;
		std::int32_t maxMergingIterations;
		std::int32_t randomSeed;
		float multiplier;
		bool useSimpleFirstMergePass;
		char __pad5[3];
		float minRegionVolume;
		float minDistanceToSeedPoints;
		char __pad6[4];
		hkArray<hkVector4> regionSeedPoints;
		std::int32_t defaultConstructionInfo[3];
		char __pad7[4];
		hkArray<void> materialMap;
		hkArray<void*> carvers;
		hkArray<void*> painters;
		bool saveInputSnapshot;
		char __pad8[7];
		const char* snapshotFilename;
	};

	struct hkaiNavVolumeCell
	{
		std::uint16_t min[3];
		std::int16_t numEdges;
		std::uint16_t max[3];
		std::int32_t startEdgeIndex;
		std::int32_t data;
	};

	struct hkaiNavVolumeEdge
	{
		std::uint16_t userEdgeInfoIndex;
		std::uint8_t flags;
		std::uint32_t oppositeCell;
	};

	struct hkaiNavVolume : hkReferencedObject
	{
		hkArray<hkaiNavVolumeCell> cells;
		hkArray<hkaiNavVolumeEdge> edges;
		hkArray<void> userEdgeInfos;
		hkArray<std::int32_t> userEdgeData;
		hkArray<void> streamingSets;
		hkAabb aabb;
		hkVector4 quantizationScale;
		hkVector4 quantizationOffset;
		std::int32_t res[3];
		std::int32_t userEdgeDataStriding;
		std::uint64_t userData;
		char __pad1[8];
	};

	struct hkaiAabbTreeNavVolumeMediator : hkReferencedObject
	{
		hkaiNavVolume* navVolume;
		hkcdStaticAabbTree* tree;
	};

	struct HavokBlob
	{
		std::uint32_t size;
		char unknown4[4];
		char* data;
	};

	struct NavMeshData
	{
		const char* name;
		HavokBlob blobs[6];
	};

	struct NavVolume
	{
		const char* name;
		HavokBlob data[4];
	};

	struct SharedWeaponSounds
	{
		const char* name;
		SurfaceSoundDef* surfaceSound8;
		SurfaceSoundDef* surfaceSound10;
		EntitySoundImpacts* impacts[13];
		char unknown80[0x70];
	};







	enum PathNodeType : std::uint32_t
	{
		NODE_PATHNODE = 1,
		NODE_NEGOTIATION_BEGIN = 17,
		NODE_NEGOTIATION_END = 18,
	};

	struct PathNodeConstant
	{
		PathNodeType type;
		std::uint32_t spawnflags;
		char unknown8[8];
		scr_string_t targetname;
		scr_string_t unknown14[2];
		scr_string_t target;
		scr_string_t animscript;
		char unknown24[0xC];
		float origin[3];
		float yaw;
		float forward[2];
		std::int32_t unknown48[2];
		std::uint16_t linkCount;
		char unknown52[6];
		char* links;
		char unknown60[8];
		std::int32_t partner;
		float costModifier;
		char unknown70[8];
	};

	struct PathNode
	{
		PathNodeConstant constant;
		char unknown78[0x68];
	};

	struct PathBaseNode
	{
		char data[0x10];
	};

	struct PathNodeTreeNodes
	{
		std::uint32_t nodeCount;
		char unknown4[4];
		std::uint16_t* nodes;
	};

	struct PathNodeTree
	{
		std::int32_t axis;
		float dist;
		union
		{
			PathNodeTree* child[2];
			PathNodeTreeNodes s;
		} u;
	};

	struct PathData
	{
		std::uint32_t nodeCount;
		char unknown4[4];
		PathNode* nodes;
		PathBaseNode* basenodes;
		std::uint32_t visBytes;
		char unknown1C[4];
		std::uint8_t* pathVis;
		std::uint32_t smoothBytes;
		char unknown2C[4];
		std::uint8_t* smoothCache;
		std::uint32_t nodeTreeCount;
		char unknown3C[4];
		PathNodeTree* nodeTrees;
	};

	struct GameWorld
	{
		const char* name;
		PathData path;
	};



















	struct GfxPortal;
































	struct ClipMaterial
	{
		const char* name;
		int surfaceFlags;
		contents_t contentFlags;
	};

	struct cLeafBrushNodeChildren_t
	{
		float dist;
		float range;
		unsigned __int16 childOffset[2];
	};

	struct cLeafBrushNodeLeaf_t
	{
		unsigned __int16* brushes;
	};

	union cLeafBrushNodeData_t
	{
		cLeafBrushNodeLeaf_t leaf;
		cLeafBrushNodeChildren_t children;
	};

	struct cLeafBrushNode_s
	{
		byte axis;
		__int16 leafBrushCount;
		contents_t contents;
		cLeafBrushNodeData_t data;
	};

	typedef cLeafBrushNode_s cLeafBrushNode_t;

	struct cbrush_t
	{
		vec3_t mins;
		contents_t contents;
		vec3_t maxs;
		uint numsides;
		cbrushside_t* sides;
		contents_t axial_cflags[2][3];
		int axial_sflags[2][3];
		uint numverts;
		vec3_t* verts;

		char __unknown[8];
	};

	struct ClipInfo
	{
		int planeCount;
		cplane_t* planes;
		uint numMaterials;
		ClipMaterial* materials;
		uint numBrushSides;
		cbrushside_t* brushsides;
		uint leafbrushNodesCount;
		cLeafBrushNode_t* leafbrushNodes;
		uint numLeafBrushes;
		unsigned __int16* leafbrushes;
		uint numBrushVerts;
		vec3_t* brushVerts;
		uint nuinds;
		uint* uinds;
		unsigned __int16 numBrushes;
		cbrush_t* brushes;
		Bounds* brushBounds;
		contents_t* brushContents;
	};

	union CollisionAabbTreeIndex
	{
		int firstChildIndex;
		int partitionIndex;
	};

	struct CollisionAabbTree
	{
		vec3_t origin;
		unsigned __int16 materialIndex;
		unsigned __int16 childCount;
		vec3_t halfSize;
		CollisionAabbTreeIndex u;
	};

	struct CollisionPartition
	{
		byte triCount;
		int firstTri;
		int nuinds;
		int fuind;
	};

	typedef int FxUniqueHandle;

	enum LocalClientNum_t : __int32
	{

		LOCAL_CLIENT_0 = 0x0,
		LOCAL_CLIENT_FIRST = 0x0,
		LOCAL_CLIENT_KEYBOARD_AND_MOUSE = 0x0,
		LOCAL_CLIENT_1 = 0x1,
		LOCAL_CLIENT_2 = 0x2,
		LOCAL_CLIENT_3 = 0x3,
		LOCAL_CLIENT_COUNT = 0x4,
	};

	typedef LocalClientNum_t LocalClientNum_t_0;

	struct LocalClientFxUniqueHandle
	{
		LocalClientNum_t_0 localClient;
		FxUniqueHandle fxHandle;
	};

	struct DynEntityClient
	{
		intptr_t_0 physObjId;
		ushort flags;
		int health;
		ushort burnTime;
		ushort fadeTime;
		int physicsStartTime;
		LocalClientFxUniqueHandle fxHandles[10];
		int numFxHandles;

		char __unverified_pad[24];
	};

	struct DynEntityColl
	{
		ushort sector;
		ushort nextEntInSector;
		vec3_t linkMins;
		vec3_t linkMaxs;
		contents_t contents;
	};

	struct GfxPlacement
	{
		vec4_t quat;
		vec3_t origin;
	};

	typedef uint32_t SndStringHash;

	typedef SndStringHash SndAliasId;

	struct DynEntityDef
	{
		GfxPlacement pose;
		XModel* xModel;
		XModel* destroyedxModel;
		ushort brushModel;
		ushort physicsBrushModel;
		FxEffectDefHandle destroyFx;
		SndAliasId destroySound;
		FxEffectDefHandle rattleFx;
		SndAliasId rattleSound;
		FxEffectDefHandle splashUpFx[3];
		PhysPreset* physPreset;
		__int16 physConstraints[4];
		int health;
		int flags;
		contents_t contents;
		ScrString_t targetname;
		ScrString_t target;
	};

	typedef unsigned __int16 DynEntityId;

	struct GfxEntityPreFrame
	{
		uint activePartBits[12];
		int modelCount;
		int numBones;
		int numCosmeticBones;
		int boneArrayOffset;
	};

	struct DynEntityPose
	{
		GfxPlacement pose;
		float radius;
		GfxEntityPreFrame prevFrame;
		char __unverified_pad[8];
	};

	struct DynEntityServer
	{
		ushort flags;
		int health;
	};

	struct cLeaf_s
	{
		uint firstCollAabbIndex;
		uint collAabbCount;
		contents_t brushContents;
		contents_t terrainContents;
		vec3_t mins;
		vec3_t maxs;
		intptr_t_0 leafBrushNode;
		int cluster;
	};

	typedef cLeaf_s cLeaf_t;

	struct cNode_t
	{
		cplane_t* plane;
		int children[2];
	};

	struct cStaticModelWritable
	{
		unsigned __int16 nextModelInWorldSector;
	};

	struct cStaticModel_s
	{
		cStaticModelWritable writable;
		XModel* xmodel;
		contents_t contents;
		vec3_t origin;
		vec3_t invScaledAxis[3];
		vec3_t absmin;
		vec3_t absmax;
		DObjAnimMat* boneMtxs;
		int numBoneMtxs;
		ScrString_t targetname;
	};

	typedef cStaticModel_s cStaticModel_t;

	struct cmodel_t
	{
		vec3_t mins;
		vec3_t maxs;
		float radius;
		ClipInfo* info;
		cLeaf_t leaf;
	};

	enum rope_constraint_e : __int32
	{
		ROPE_PAIR_CONSTRAINT = 0x0,
		ROPE_WORLD_CONSTRAINT = 0x1,
		ROPE_DENTITY_CONSTRAINT = 0x2,
		ROPE_CENTITY_CONSTRAINT = 0x3,
	};

	struct constraint_t
	{
		vec3_t p;
		rope_constraint_e type;
		int entity_index;
		ScrString_t bone_name_hash;
		byte pi1;
		byte pi2;
	};

	struct par_t
	{
		vec3_t p;
		vec3_t p0;
		vec3_t p_prev;
		int flags;
	};

	struct rope_frame_verts_t
	{
		int num_verts;
		vec3_t v[60];
	};

	struct rope_client_verts_t
	{
		rope_frame_verts_t frame_verts[2];
		unsigned int frame_index;
	};

	struct rope_t
	{
		par_t m_particles[30];
		constraint_t m_constraints[35];
		int m_entity_anchors[3];
		int m_num_particles;
		int m_num_constraints;
		int m_num_entity_anchors;
		int m_num_draw_verts;
		rope_client_verts_t m_client_verts;
		vec3_t m_min;
		vec3_t m_max;
		vec3_t m_start;
		vec3_t m_end;
		qboolean m_in_use;
		qboolean m_visible;
		qboolean m_dist_constraint;
		int m_flags;
		MaterialHandle m_material;
		float m_seglen;
		float m_length;
		float m_width;
		float m_scale;
		vec3_t m_force_scale;
		int m_health;
		int m_frame;
		int m_stable_count;
		int m_static_rope;
		int m_model;
		int m_slice_count;
	};

	struct clipMap_t
	{
		const char* name;
		qboolean isInUse;
		ClipInfo info;
		ClipInfo* pInfo;
		uint numStaticModels;
		cStaticModel_t* staticModelList;
		uint numNodes;
		cNode_t* nodes;
		uint numLeafs;
		cLeaf_t* leafs;
		uint vertCount;
		vec3_t* verts;
		int triCount;
		uint* triIndices;
		byte* triEdgeIsWalkable;
		int partitionCount;
		CollisionPartition* partitions;
		int aabbTreeCount;
		CollisionAabbTree* aabbTrees;
		uint numSubModels;
		cmodel_t* cmodels;
		int numClusters;
		int clusterBytes;
		byte* visibility;
		qboolean vised;
		MapEnts* mapEnts;
		cbrush_t* box_brush;
		cmodel_t box_model;
		DynEntityId originalDynEntCount;
		DynEntityId dynEntCount[4];
		DynEntityDef* dynEntDefList[2];
		DynEntityPose* dynEntPoseList[2];
		DynEntityClient* dynEntClientList[2];
		DynEntityServer* dynEntServerList[2];
		DynEntityColl* dynEntCollList[4];
		int num_constraints;
		PhysConstraint* constraints;
		int max_ropes;
		rope_t* ropes;
		ScrString_t miscModelTargetnameGroups[32];
		unsigned int checksum;
	};

	struct WeaponDef;
	struct WeaponAttachment;
	struct WeaponAttachmentUnique;
	struct TagFxSet;
	struct Objective;
	struct RumbleInfo;
	struct TracerDef;
	struct LaserDef;
	struct FlameTable;
	struct BeamDef;
	struct WeaponCamo;

	struct TagFxEntry
	{
		FxEffectDef* fx0;
		FxEffectDef* fx8[11];
		scr_string_t scr60;
		char unknown64[0xC];
	};

	struct TagFxSet
	{
		const char* name;
		std::uint32_t entryCount;
		char unknownC[4];
		TagFxEntry* entries;
	};

	struct WeaponAttachment
	{
		const char* name;
		const char* string8;
		char unknown10[0x1C8];
		const char* string1D8;
		char unknown1E0[0x40];
	};

	struct AttachmentUniqueCosmetic
	{
		char unknown0[0x8];
		AttachmentCosmeticVariant* cosmeticVariant8;
		CosmeticVariantModel models[2];
		CosmeticVariantModel models70[2];
		const char* stringD0;
		const char* stringD8;
		const char* stringE0;
		GfxImage* imageE8;
	};

	struct WeaponAttachmentUnique
	{
		const char* name;
		const char* string8;
		const char* string10;
		GfxImage* image18;
		GfxImage* image20;
		char unknown28[0x18];
		const char* string40;
		char unknown48[0x8];
		const char* string50;
		char unknown58[0x8];
		scr_string_t* scr60;
		AttachmentUniqueCosmetic cosmetics[2];
		XModel** models248;
		XModel** models250;
		const char** strings258;
		const char** strings260;
		char unknown268[0xF0];
		WeaponCamo* camo358;
		char unknown360[0x20];
		GfxImage* image380;
		GfxImage* image388;
		char unknown390[0x28];
		const char** strings3B8;
		char unknown3C0[0x20];
		char* unknown3E0;
		char unknown3E8[0x38];
		const char* string420;
		const char* string428;
		const char* string430;
		const char* string438;
		const char* string440;
		const char* string448;
		const char* string450;
		const char* string458;
		const char* string460;
		const char* string468;
		const char* string470;
		const char* string478;
		const char* string480;
		const char* string488;
		const char* string490;
		const char* string498;
		const char* string4A0;
		const char* string4A8;
		const char* string4B0;
		const char* string4B8;
		const char* string4C0;
		const char* string4C8;
		const char* string4D0;
		const char* string4D8;
		const char* string4E0;
		const char* string4E8;
		const char* string4F0;
		const char* string4F8;
		const char* string500;
		const char* string508;
		const char* string510;
		const char* string518;
		char unknown520[0x8];
		FxEffectDef* fx528;
		FxEffectDef* fx530;
		char unknown538[0x18];
		TracerDef* tracer550;
		TracerDef* tracer558;
		LaserDef* laser560;
		LaserDef* laser568;
		char unknown570[0x2D0];
	};

	struct WeaponDef
	{
		const char* name;
		XModel* model8;
		XModel* model10;
		XModel* model18;
		XModel* model20;
		XModel* model28;
		scr_string_t scr30;
		scr_string_t scr34;
		scr_string_t scr38;
		scr_string_t scr3C;
		scr_string_t scr40;
		scr_string_t scr44;
		char unknown48[0x8];
		XModel* model50;
		const char* string58;
		AttachmentCosmeticVariant** cosmeticVariants60;
		char unknown68[0x228];
		XCam* xcam290;
		XCam* xcam298;
		XCam* xcam2A0;
		char unknown2A8[0x8];
		const char* string2B0;
		char unknown2B8[0x28];
		FxEffectDef* fx2E0;
		FxEffectDef* fx2E8;
		FxEffectDef* fx2F0;
		char unknown2F8[0x8];
		FxEffectDef* fx300;
		TagFxSet* tagFx308;
		FxEffectDef* fx310;
		TagFxSet* tagFx318;
		TagFxSet* tagFx320;
		char unknown328[0x28];
		SharedWeaponSounds* sounds350;
		const char* string358;
		const char* string360;
		const char* string368;
		const char* string370;
		const char* string378;
		const char* string380;
		const char* string388;
		const char* string390;
		const char* string398;
		const char* string3A0;
		const char* string3A8;
		const char* string3B0;
		const char* string3B8;
		const char* string3C0;
		const char* string3C8;
		const char* string3D0;
		const char* string3D8;
		const char* string3E0;
		const char* string3E8;
		const char* string3F0;
		const char* string3F8;
		const char* string400;
		const char* string408;
		const char* string410;
		const char* string418;
		const char* string420;
		const char* string428;
		const char* string430;
		const char* string438;
		const char* string440;
		const char* string448;
		const char* string450;
		const char* string458;
		const char* string460;
		char unknown468[0x68];
		TagFxSet* tagFx4D0[4];
		TagFxSet* tagFx4F0[4];
		GfxImage* image510;
		GfxImage* image518;
		GfxImage* image520;
		const char* string528;
		const char* string530;
		const char* string538;
		const char* string540;
		const char* string548;
		const char* string550;
		const char* string558;
		const char* string560;
		const char* string568;
		const char* string570;
		const char* string578;
		const char* string580;
		const char* string588;
		const char* string590;
		const char* string598;
		const char* string5A0;
		const char* string5A8;
		const char* string5B0;
		const char* string5B8;
		const char* string5C0;
		const char* string5C8;
		const char* string5D0;
		const char* string5D8;
		const char* string5E0;
		const char* string5E8;
		const char* string5F0;
		const char* string5F8;
		const char* string600;
		const char* string608;
		const char* string610;
		const char* string618;
		const char* string620;
		const char* string628;
		const char* string630;
		const char* string638;
		const char* string640;
		const char* string648;
		const char* string650;
		const char* string658;
		const char* string660;
		char unknown668[0x10];
		FxEffectDef* fx678;
		FxEffectDef* fx680;
		FxEffectDef* fx688;
		FxEffectDef* fx690;
		FxEffectDef* fx698;
		FxEffectDef* fx6A0;
		char unknown6A8[0x30];
		GfxImage* image6D8;
		GfxImage* image6E0;
		char unknown6E8[0x190];
		XModel* model878;
		XModel* model880;
		XModel* model888;
		XModel* model890;
		XModel* model898;
		XModel* model8A0;
		XModel* model8A8;
		XModel* model8B0;
		XModel* model8B8;
		char unknown8C0[0x8];
		GfxImage* image8C8;
		const char* string8D0;
		GfxImage* image8D8;
		char unknown8E0[0x8];
		GfxImage* image8E8;
		char unknown8F0[0x18];
		const char* string908;
		char unknown910[0xA4];
		scr_string_t scr9B4;
		char unknown9B8[0x30];
		const char* string9E8;
		const char* string9F0;
		const char* string9F8;
		const char* stringA00;
		const char* stringA08;
		const char* stringA10;
		char unknownA18[0x260];
		const char* stringC78;
		GfxImage* imageC80;
		GfxImage* imageC88;
		char unknownC90[0x28];
		const char* stringCB8;
		const char* stringCC0;
		char unknownCC8[0x8];
		const char* stringCD0;
		char unknownCD8[0x8];
		const char* stringCE0;
		char unknownCE8[0x8];
		const char* stringCF0;
		char unknownCF8[0x20];
		GfxImage* imageD18;
		scr_string_t scrD20;
		char unknownD24[0x1C];
		const char* stringD40;
		char unknownD48[0x1C0];
		GfxImage* imageF08;
		char unknownF10[0x8];
		GfxImage* imageF18;
		GfxImage* imageF20;
		char unknownF28[0x8];
		Objective* objectiveF30;
		Objective* objectiveF38;
		char unknownF40[0x10];
		const char* stringF50;
		const char* stringF58;
		char unknownF60[0xB0];
		XModel* model1010;
		XModel* model1018;
		char unknown1020[0x8];
		FxEffectDef* fx1028;
		FxEffectDef* fx1030;
		char unknown1038[0x8];
		FxEffectDef* fx1040;
		char unknown1048[0x8];
		FxEffectDef* fx1050;
		char unknown1058[0x8];
		FxEffectDef* fx1060;
		char unknown1068[0x8];
		FxEffectDef* fx1070;
		char unknown1078[0x8];
		FxEffectDef* fx1080;
		const char* string1088;
		const char* string1090;
		const char* string1098;
		const char* string10A0;
		const char* string10A8;
		const char* string10B0;
		const char* string10B8;
		const char* string10C0;
		char unknown10C8[0x80];
		const char* string1148;
		char unknown1150[0x48];
		char* unknown1198;
		char* unknown11A0;
		char unknown11A8[0x10];
		FxEffectDef* fx11B8;
		char unknown11C0[0x18];
		FxEffectDef* fx11D8;
		const char* string11E0;
		char unknown11E8[0x8];
		const char* string11F0;
		char unknown11F8[0xD8];
		const char* string12D0;
		const char* string12D8;
		char* unknown12E0;
		char* unknown12E8;
		char* unknown12F0;
		char* unknown12F8;
		std::uint32_t unknown1300Count;
		std::uint32_t unknown1304Count;
		char unknown1308[0x40];
		const char* string1348;
		const char* string1350;
		char unknown1358[0x28];
		const char* string1380;
		char unknown1388[0x28];
		char* unknown13B0;
		RumbleInfo* rumble13B8;
		RumbleInfo* rumble13C0;
		RumbleInfo* rumble13C8;
		RumbleInfo* rumble13D0;
		RumbleInfo* rumble13D8;
		RumbleInfo* rumble13E0;
		RumbleInfo* rumble13E8;
		TracerDef* tracer13F0;
		TracerDef* tracer13F8;
		TracerDef* tracer1400;
		LaserDef* laser1408;
		LaserDef* laser1410;
		char unknown1418[0x20];
		FlameTable* flameTable1438;
		FlameTable* flameTable1440;
		BeamDef* beam1448;
		BeamDef* beam1450;
		BeamDef* beam1458;
		BeamDef* beam1460;
		FxEffectDef* fx1468;
		FxEffectDef* fx1470;
		FxEffectDef* fx1478[3];
		char unknown1490[0x40];
		FxEffectDef* fx14D0;
		FxEffectDef* fx14D8;
		FxEffectDef* fx14E0;
		FxEffectDef* fx14E8;
		FxEffectDef* fx14F0;
		FxEffectDef* fx14F8;
		FxEffectDef* fx1500;
		const char* string1508;
		WeaponCamo* camo1510;
		FxEffectDef* fx1518;
		FxImpactTable* impactFx1520;
		FxImpactTable* impactFx1528;
		FxImpactTable* impactFx1530;
		FxImpactTable* impactFx1538;
		SoundsImpactTable* impactSound1540;
		SoundsImpactTable* impactSound1548;
		SoundsImpactTable* impactSound1550;
		SoundsImpactTable* impactSound1558;
		char unknown1560[0x8];
		const char* string1568;
		char unknown1570[0x8];
		ScriptBundle* bundle1578;
		ScriptBundle* bundle1580;
		const char* string1588;
		char unknown1590[0x58];
		ScriptBundle* bundle15E8;
	};

	struct WeaponVariantDef
	{
		const char* name;
		const char* string8;
		char unknown10[0x8];
		WeaponDef* weapDef;
		const char* string20;
		const char* string28;
		const char* string30;
		WeaponAttachment** attachments38;
		WeaponAttachmentUnique** attachmentUniques40;
		const char** strings48;
		scr_string_t* scr50;
		XModel** models58;
		XModel** models60;
		const char** strings68;
		const char** strings70;
		char unknown78[0x158];
		const char* string1D0;
		const char* string1D8;
		char unknown1E0[0x8];
		const char* string1E8;
		char unknown1F0[0x98];
		GfxImage* image288;
		GfxImage* image290;
		GfxImage* image298;
		char unknown2A0[0x60];
	};


	struct ComLightTriggerData
	{
		int delayOn;
		int delayOff;
		int fadeIn;
		int fadeOut;
		ushort primaryLightIndex;
		bool reversed;
	};

	struct ComLightExploder
	{
		int nameHash;
		int triggerCount;
		ComLightTriggerData* triggerData;
	};

	enum surface_flags : std::uint32_t
	{
		SURF_LADDER = 0x8000000,
	};

	enum contents_flags : std::uint32_t
	{
		CONTENTS_SOLID = 0x1,
		CONTENTS_GLASS = 0x10,
		CONTENTS_MISSILE_CLIP = 0x80,
		CONTENTS_BULLET_CLIP = 0x2000,
		CONTENTS_PLAYER_MASK = 0x2818011,
	};

	enum LightType : __int32
	{
		LIGHT_TYPE_NONE = 0x0,
		LIGHT_TYPE_DIR = 0x1,
		LIGHT_TYPE_SPOT = 0x2,
		LIGHT_TYPE_OMNI = 0x4,
		LIGHT_TYPE_ALL_MASK = 0x7,
	};

	enum ShadowQuality : __int32
	{
		SHADOW_QUALITY_NONE = 0x1,
		SHADOW_QUALITY_SST_ONLY = 0x2,
		SHADOW_QUALITY_HARD = 0x3,
		SHADOW_QUALITY_PCSS = 0x4,
		SHADOW_QUALITY_INVALID = 0x0,
	};

	enum ShadowResolutionScaleType : __int32
	{
		SHADOW_DS_4_0X = 0x0,
		SHADOW_DS_2_0X = 0x1,
		SHADOW_DS_1_0X = 0x2,
		SHADOW_DS_0_5X = 0x3,
		SHADOW_DS_COUNT = 0x4,
	};

	enum ShadowUpdateType : __int32
	{
		SHADOW_UPDATE_ALWAYS_NOCACHE = 0x0,
		SHADOW_UPDATE_ALWAYS = 0x1,
		SHADOW_UPDATE_NEVER = 0x2,
	};






	struct GfxConfig_Light
	{
		vec4_t nonSunShadowTransform[4];
		LightType type;
		uint guid;
		vec3_t origin;
		float dAttenuation;
		vec3_t _color;
		float specScale;
		float cut_on;
		float cut_off;
		float near_edge;
		float far_edge;
		bool mCullingUseCutOffRadius;
		float mCullingFalloff;
		float mCullingCutoff;
		ShadowQuality shadowQuality;
		bool probeOnly;
		bool mExcludeNeverUpdateFromDedicated;
		bool mShadowUseFxAxis;
		float pcss_min;
		float pcss_max;
		float mShadowPenumbraRadius;
		ShadowUpdateType shadowUpdate;
		vec3_t wldDir;
		vec4_t wldClipPlanes[6];
		float spotRotation;
		float cosHalfFov;
		float cosHalfCull;
		float roundness;
		vec4_t superellipse;
		float ortho_effect;
		float orthoDist;
		float finalCosHalfFov;
		float bulbRadius;
		vec4_t bulbDirAndLength;
		uint lightPriority;
		float cullRadius;
		uint shadowPriority;
		ShadowResolutionScaleType mShadowResolutionScale;
		uint lightStateMask;
		bool exploderDisabled;
		float exploderFade;
		bool volumetric;
		bool volumetricCookies;
		uint volumetricSampleCount;
		float volumetricIntensityScale;
		vec4_t cookieTransform[2];
		char lightDefName[64];
		float cookieAngle;
		float cookieRotation;
		vec2_t cookieScale;
		vec2_t cookieScroll;
		vec2_t cookieOffset;
		vec3_t wldCullMin;
		vec3_t wldCullMax;
		int umbraId;
		vec3_t mAxisFromFx[3];
	};

	struct ComPrimaryLight
	{
		GfxConfig_Light config;
		int cookieIndex;
	};

	struct LightDescription
	{
		const char* name;
		ComPrimaryLight light;
		char unknown23C[4];
	};

	struct ComProbeTriggerData
	{
		int probeID;
		int volumeID;
		int delayOn;
		int delayOff;
		int fadeIn;
		int fadeOut;
		bool reversed;
	};

	struct ComProbeExploder
	{
		int nameHash;
		int triggerCount;
		ComProbeTriggerData* triggerData;
	};

	struct ComUmbraGate
	{
		const char* name;
		int umbraId;
		int gateIndex;
	};

	struct ComUmbraVolume
	{
		vec3_t min;
		vec3_t max;
	};

	struct ComWorldVolumeSet
	{
		const char* name;
		uint boundsCount;
		ComUmbraVolume* bounds;
		uint bounds2Count;
		ComUmbraVolume* bounds2;
		float unknown[6];
		uint indexCount;
		uint* indices;
	};


	struct ComWorld
	{
		const char* name;
		qboolean isInUse;
		uint primaryLightCount;
		ComPrimaryLight* primaryLights;
		uint lightExploderCount;
		ComLightExploder* lightExploders;
		uint sunVolumeCount;
		uint* sunVolumeProbeCount;
		uint probeCount;
		uint* probeGuids;
		uint probeExploderCount;
		ComProbeExploder* probeExploders;
		uint volumeSetCount;
		ComWorldVolumeSet* volumeSets;
		uint volumeSet2Count;
		ComWorldVolumeSet* volumeSets2;
		uint umbraGateCount;
		ComUmbraGate* umbraGates;
	};

	struct GfxBrushModelWritable
	{
		vec3_t mins;
		vec_t padding1;
		vec3_t maxs;
		int prevFrameBoneArrayOffset;
	};

	struct GfxBrushModel
	{
		GfxBrushModelWritable writable;
		vec3_t bounds[2];
		uint surfaceCount;
		uint startSurfIndex;
	};

	struct GfxCameraLens
	{
		uint32_t cFlags;
		float minfocalLength;
		float maxfocalLength;
		float minfstop;
		float maxfstop;
		float minfocusDistance;
		float maxfocusDistance;
		float opticalLength;
		float abbe;
		float distortionK1;
		float distortionK2;
		float distortionK3;
		float distortionKS;
		char name[32];
	};



	struct GfxAabbTree
	{
		vec3_t mins;
		vec3_t maxs;
		ushort childCount;
		ushort surfaceCount;
		ushort startSurfIndex;
		ushort smodelIndexCount;
		StaticModelIndex* smodelIndexes;
		intptr_t_0 childrenOffset;
	};

	struct DpvsPlane
	{
		vec4_t coeffs;
		byte side[3];
		byte pad;
	};

	struct GfxCell;

	struct GfxPortalWritable
	{
		bool isQueued;
		bool isAncestor;
		byte recursionDepth;
		byte hullPointCount;
		vec2_t* hullPoints;
		GfxPortal* queuedParent;
	};

	struct GfxPortal
	{
		GfxPortalWritable writable;
		DpvsPlane plane;
		GfxCell* cell;
		vec3_t* vertices;
		byte vertexCount;
		vec3_t hullAxis[2];
		vec3_t bounds[2];
	};

	struct GfxCell
	{
		vec3_t mins;
		vec3_t maxs;
		int aabbTreeCount;
		GfxAabbTree* aabbTree;
		int portalCount;
		GfxPortal* portals;
	};

	struct GfxConfig_LightAttenuationVolume
	{
		vec4_t planes[8];
		vec3_t color;
		uint planeCount;
	};

	struct GfxExposureVolume
	{
		int priority;
		vec3_t angles;
		int planeStart;
		int planeCount;
		float blends[6];
		uint16_t evmin[4];
		uint16_t evmax[4];
		uint16_t evcmp[4];
		float exposure[4];
		float adaptation[4];
		uint8_t bankMask;
	};

	struct GfxGenericVolume
	{
		int type;
		int planeStart;
		int planeCount;
	};


	struct GfxLightCorona
	{
		vec3_t origin;
		float radius;
		vec3_t color;
		float intensity;
	};



	struct GfxConfig_LitFogBank
	{
		float3 extcolor;
		float4 suncoloroverride;
		float basedist;
		float halfdist;
		float baseheight;
		float halfheight;
		float probebakelitfogdensityscaler;
		float distribution;
		float albedo;
		float densityScaler;
		float probeContributionScaler;
		float sunintensityscale;
		float maxlitsunfogdistance;
		float maxlitomnispotfogdistance;
	};

	struct GfxLitFogVolume
	{
		char __pad0[8];
		vec3_t mins;
		vec3_t maxs;
		vec3_t ambientColor;
		uint16_t control;
		uint16_t priority;
		uint scriptid;
		float fogtime;
		GfxConfig_LitFogBank bank[4];
	};

	struct GfxLutVolume
	{
		vec3_t mins;
		uint32_t control;
		vec3_t maxs;
		float blends[6];
		float lutTransitionTime;
		uint32_t lutIndex;
	};


	struct GfxConfig_SST
	{
		vec4_t wldToPinTransform[4];
		float2 dimensionInTiles;
		float inchesPerTexel;
		float spanInInches;
		float yaw;
		float pitch;
	};

	struct GfxStructuredBuffer
	{
		char pad[8];
	};

	struct GfxShadowTreeBuffer
	{
		byte* elements;
		uint32_t elementStrideBytes;
		uint32_t elementCount;
		GfxStructuredBuffer buffer;
		char unknown18[0x20];
	};


	enum StreamWrappedMode : __int8
	{
		SWM_RESIDENT = 0x0,
		SWM_STREAMED = 0x1,
	};

	enum StreamWrappedType : __int8
	{
		SWT_PROBE_ARRAY = 0x0,
		SWT_PROBE_VOLUME = 0x1,
		SWT_SST = 0x2,
		SWT_UNCOMP_SIEGE = 0x3,
		SWT_SKY_BOX = 0x4,
	};

	struct StreamWrappedBuffer
	{
		StreamWrappedHandle handle;
		XPakEntryInfo xpakEntry;
		const char* name;
		StreamWrappedType type;
		StreamWrappedMode mode;
		uint dataSize;
		byte* data;
	};

	struct GfxStreamedShadowTreeBuffer
	{
		StreamWrappedBuffer elements;
		uint32_t* mipByteOffsets;
		uint32_t* mipElementCounts;
		uint32_t totalElementCount;
		uint32_t mipCount;
		uint32_t mipDropTarget;
		uint32_t mipDropCurrent;
		GfxStructuredBuffer buffer;
		char unknown68[0x20];
		GfxShadowTreeBuffer* fallback;
	};

	typedef GfxStreamedShadowTreeBuffer* GfxStreamedShadowTreeBufferPtr;

	struct GfxOutdoorForState
	{
		GfxConfig_SST sst;
		GfxStreamedShadowTreeBufferPtr outdoorTree;
		float pitch;
		float yaw;
	};

	struct GfxOutdoorVolume
	{
		int planeStart;
		int planeCount;
		GfxOutdoorForState state[4];
	};

	struct GfxBoneArrayInfo
	{
		int boneArrayOffset;
		int prevFrameBoneArrayOffset;
	};


	struct GfxSceneDynModel : GfxBoneArrayInfo
	{
	};


	struct GfxVisArray
	{
		uint visDataCount;
		visdata_t* visData;
	};

	struct GfxSkyDynamicIntensity
	{
		float angle0;
		float angle1;
		float factor0;
		float factor1;
	};

	struct GfxGlobalLightSettings
	{
		float pitch;
		float yaw;
		float3 color;
		float intensity;
		float specScale;
		float penumbra_inches;
		char skyboxmodel[64];
		bool shadow;
		byte unknown61;
		float evcmp;
		float evmin;
		float evmax;
		int unknown70;
		float sunCookieIntensity;
		char sunCookieLightDefName[64];
		float sunCookieScale;
		float sunCookieAngle;
		float sunCookieRotation;
		float2 sunCookieOffset;
		float2 sunCookieScroll;
		uint sunCookieIndex;
		float sunVolumetricCookieIntensity;
		char unused[24];
	};


	struct GfxConfig_Sun
	{
		float shadowSplitDistance;
		float shadowBiasScale;
		float transitionTime;
		bool streamLighting;
		uint lightStateMask;
		float3 globalProbeCenter;
		float3 globalProbeFill;
		uint maxGridDimension;
		uint3 gridDimensions;
		GfxGlobalLightSettings settings[4];
	};

	struct GfxExposureProbeBlend
	{
		vec3_t pos;
		vec3_t size;
		vec3_t blendMins;
		vec3_t blendMaxs;
		vec3_t angles;
		uint numFaces;
		vec4_t* faces;
		bool negative;
	};

	struct GfxExposureProbe
	{
		vec3_t pos;
		vec3_t size;
		vec3_t angles;
		float value;
		uint16_t dX;
		uint16_t dY;
		uint16_t dZ;
		uint16_t* pData;
		uint16_t numBlends;
		GfxExposureProbeBlend* blends;
		bool priority;
		char unknown49[7];
	};

	struct GfxExposureGrid
	{
		uint32_t nProbe;
		float baseValue;
		GfxExposureProbe* pEprobe;
	};

	struct GfxMinMaxTree
	{
		int mip0Width;
		int mip0Height;
		float2 sstTexScale;
		uint sstMinMaxCount;
		ushort* sstMaxCPU;
		GfxImagePtr sstMaxGPU;
		float treeMax;
	};

	struct GfxConfig_SSTMultiRes
	{
		uint mipDrop;
		uint rootOffsets[3];
		GfxConfig_SST uniformMip;
	};

	struct GfxMultiResSST
	{
		GfxConfig_SSTMultiRes config;
		GfxStreamedShadowTreeBufferPtr shadowTree;
	};

	struct GfxProbeVolumeTextures
	{
		GfxImagePtr X;
		GfxImagePtr Y;
		GfxImagePtr Z;
		StreamWrappedBuffer* pixelData;
	};

	struct GfxConfig_ProbeBlend
	{
		float3 origin;
		float3 rotation[3];
		float3 size_min;
		float3 size_max;
		float3 blend_mins;
		float3 blend_maxs;
		uint faceCount;
		vec4_t faces[24];
		float blends[24];
		float3 cullOrigin;
		float cullRadius;
		float evcomp;
		bool negative;
	};

	struct GfxConfig_Probe
	{
		float3 origin;
		float3 rotation[3];
		float3 size_min;
		float3 size_max;
		float3 cullOrigin;
		float cullRadius;
		float resolution;
		uint grid_density;
		uint3 gridDim;
		float evcomp;
		float brightnessAdjust;
		float ao_range;
		float ao_strength;
		float ao_strength_double_sided;
		float ao_power;
		bool inpaint_occluded_rays;
		uint adaptQuality;
		uint planeCount;
		vec4_t wldClipPlanes[6];
		uint guid;
		bool isDynamic;
		bool isVolumetric;
		bool isOverride;
		uint debug_render_index_x;
		uint debug_render_index_y;
		uint debug_render_index_z;
		uint debug_render_phase;
		uint debugLineIndex;
	};

	struct GfxReflectionProbe
	{
		float exposure;
		vec3_t avgCubeColor;
		vec3_t volumeCoordMul;
		vec3_t volumeCoordAdd;
		uint16_t firstBlend;
		uint16_t numBlends;
		GfxConfig_Probe config;

		float exploderFade[2];
		bool exploderDisabled[2];
		int umbraId;
	};

	struct GfxReflectionProbeArray
	{
		StreamWrappedBuffer* pixelData;
		GfxImagePtr probeImages;
		GfxReflectionProbe* configs;
		GfxConfig_ProbeBlend* blends;
		uint localReflectionProbeCount;
		uint probeBlendsCount;
	};

	struct GfxSkyBoxImage
	{
		GfxImagePtr image;
		StreamWrappedBuffer pixelData;
	};


	struct GfxSkyBox
	{
		XModelPtr model;
		float rotation;
		float size;
		GfxSkyBoxImage* image;
	};

	struct GfxSkyColorSet
	{
		vec4_t skyMatrix[3]; // w: sun pitch, sun yaw, cone scale
		vec4_t sunMatrix[3]; // w: cone bias, view pitch, view yaw
		vec4_t skyViewGain; // w: view cone scale
		vec4_t sunViewGain; // w: view cone bias
	};

	struct GfxVBLOOMGPU
	{
		vec4_t vRGB1;
		vec4_t vLUM1;
		vec4_t vRGB2;
		vec4_t vLUM2;
		vec4_t vRGB3;
		vec4_t vLUM3;
		vec4_t vRGB4;
		vec4_t vLUM4;
		vec4_t vRGB5;
		vec4_t vLUM5;
		vec4_t vLIB;
		vec4_t vLIW;
		vec4_t vLIG;
		vec4_t vLOB;
		vec4_t vLOW;
		vec4_t vMXR;
		vec4_t vMXG;
		vec4_t vMXB;
		char nLVI[32];
	};

	struct GfxBloomVolume
	{
		vec4_t planes[6];
		float edgeScale[6];
		float weight;
		uint lightingStateMask;
		vec4_t unknown80;
		GfxVBLOOMGPU bloom;
	};

	struct GfxVCOLORGPU
	{
		vec4_t vLumaM;
		vec4_t vRangeM;
		vec4_t vRangeA;
		vec4_t vMtxSR;
		vec4_t vMtxSG;
		vec4_t vMtxSB;
		vec4_t vMtxMR;
		vec4_t vMtxMG;
		vec4_t vMtxMB;
		vec4_t vMtxHR;
		vec4_t vMtxHG;
		vec4_t vMtxHB;
		vec4_t vMixR;
		vec4_t vMixG;
		vec4_t vMixB;
		char nLVI[32];
	};

	struct GfxSunVolume
	{
		int planeStart;
		int planeCount;
		uint lightExportFlags;
		uint lightingStateMask;
		GfxConfig_Sun sun;
		GfxMultiResSST multiResSST[4];
		GfxMinMaxTree sstMinMaxs[4];
		uint lightCount;
		ushort* lights;
		GfxReflectionProbeArray reflectionProbes[4];
		GfxProbeVolumeTextures probeVolumes[4];
		GfxSkyBox skyboxes[4];
		GfxExposureGrid exposureGrid[4];
		uint16_t idxLUT;
		uint16_t idxSKY;
		GfxVBLOOMGPU vbloomSUN[4];
		GfxVCOLORGPU vcolorSUN[4];
	};

	struct GfxUmbraParameterVolume
	{
		vec3_t min;
		vec3_t max;
		int priority;
		float distanceScale;
		float accurateOcclusionThreshold;
		int minimumContributionThreshold;
	};


	struct GfxUmbraTome
	{
		uint tomeSize;
		byte16* tome;
		void* tomePtr;
		uint numParameterVolumes;
		GfxUmbraParameterVolume* parameterVolumes;
	};



	struct GfxVolumeDecal
	{
		vec3_t localToWld[4];
		vec3_t wldToLocal[4];
		vec3_t halfExtents;
		vec3_t edgeFeather;
		vec4_t revealTextureUV;
		vec4_t uvBaseAndScale;
		MaterialHandle material;
		uint decalSort;
		float boundSphereRadius;
		float himipInvSqRadius;
		ScrString_t targetName;
		bool hidden;
	};

	struct GfxVolumePlane
	{
		vec4_t plane;
	};

	struct GfxWeatherGrimeVolume
	{
		int planeStart;
		int planeCount;
		bool enabled;
		float rain;
		float windDirection;
		float windSpeed;
		float weatherPitch;
		float weatherYaw;
		float weatherPitch2;
		float weatherYaw2;
		float weatherTiling; // sub_141CF0060
		vec3_t weatherTint;
		vec3_t weatherTint2;
		GfxImage* weatherGlossMap;
		GfxImage* weatherColorMap;
		GfxImage* weatherNormalMap;
		GfxImage* weatherGlossMap2;
		GfxImage* weatherColorMap2;
		GfxImage* weatherNormalMap2;
	};

	struct GfxVisDynamic
	{
		GfxVisArray visArray[2];
	};

	struct GfxWorldDpvsDynamic
	{
		uint dynEntClientCount[2];
		GfxVisDynamic dynEntVisData[4];
		GfxVisDynamic umbraDynEntVisData;
	};


	struct GfxWorldDpvsPlanes
	{
		int cellCount;
		cplane_t* planes;
		uint* nodes;
		uint* sceneEntCellBits;
	};

	struct GfxPackedPlacement
	{
		vec3_t origin;
		vec3_t axis[3];
		float scale;
	};

	struct GfxStaticModelBone
	{
		vec4_t m[3];
		vec4_t extra;
	};

	enum GfxStaticModelFlags : std::uint16_t
	{
		STATIC_MODEL_NO_SHADOW = 0x1, // sub_141C80B10, sub_141C96B70
	};

	struct GfxStaticModelDrawInst
	{
		GfxPackedPlacement placement;
		vec3_t center;
		vec3_t mins;
		vec3_t maxs;
		XModel* model;
		uint16_t flags;
		int16_t umbraGateId;
		float invScaleSq;
		uint smid;
		ScrString_t targetname;
		byte hidden;
		GfxStaticModelBone* posedBones;
		uint numPosedBones;
		float scaledRadius;
		union
		{

			void* sanim;
		};
		XModelLod cachedLod[4];
	};

	struct srfTriangles_t
	{
		vec3_t mins;
		int vertexDataOffset0;
		vec3_t maxs;
		int vertexDataOffset1;
		int firstVertex;
		vec_t himipRadiusInvSq;
		unsigned __int16 vertexCount;
		unsigned __int16 triCount;
		int baseIndex;
	};

	enum
	{
		MAX_DECAL_SORT = 63, // drawn first (sub_141CA0360)
	};

	struct GfxSurface
	{
		srfTriangles_t tris;
		vec3_t bounds[2];
		Material* material;
		byte flags;
		byte decalSort;
		char __pad0[14];
	};

	struct GfxWorldDpvsStatic
	{
		int smodelUpdateFrame;
		uint smodelCount;
		uint staticSurfaceCount;
		uint gbufferSurfsBegin;
		uint gbufferSurfsEnd;
		uint gbufferDecalSurfsBegin;
		uint gbufferDecalSurfsEnd;
		uint litForwardSurfsBegin;
		uint litForwardSurfsEnd;
		uint litTransSurfsBegin;
		uint litTransSurfsEnd;
		GfxVisArray smodelVisData[4];
		GfxVisArray surfaceVisData[4];
		GfxVisArray volDecalVisData[4];
		GfxVisArray smodelVisDataCameraSaved;
		GfxVisArray surfaceVisDataCameraSaved;
		ushort* sortedSurfIndex;
		ushort* umbraIdToSmodelIndex;
		uint semiStaticModelCount;
		uint fullyStaticModelCount;
		ushort* semiStaticModelList;
		ushort* fullyStaticModelList;
		GfxSurface* surfaces;
		GfxStaticModelDrawInst* smodelDrawInsts;
		GfxSortKey* surfaceMaterials;
		GfxVisArray surfaceCastsSunShadow;
		GfxVisArray surfaceCastsShadow;
		GfxVisArray smodelCastsShadow;
	};

	struct GfxIndexBuffer
	{
		char pad[8];
	};

	struct GfxVertexBuffer
	{
		char pad[8];
	};

	struct GfxWorldVertexData0
	{
		byte* data;
		GfxVertexBuffer vb;
	};

	struct GfxWorldVertexData1
	{
		byte* data;
		GfxVertexBuffer vb;
	};


	struct GfxWorldDraw
	{
		int cookieCount;
		GfxImagePtr cookieArray;
		uint vertexCount;
		uint vertexDataSize0;
		GfxWorldVertexData0 vd0;
		uint vertexDataSize1;
		GfxWorldVertexData1 vd1;
		int indexCount;
		r_index_t* indices;
		GfxIndexBuffer indexBuffer;
	};

	struct GfxWorldFogModifierVolume
	{
		uint32_t control;
		uint16_t minX;
		uint16_t minY;
		uint16_t minZ;
		uint16_t maxX;
		uint16_t maxY;
		uint16_t maxZ;
		uint32_t controlEx;
		float transitionTime;
		float depthScale;
		float heightScale;
		vec4_t colorAdjust;
	};

	struct GfxConfig_FogBank
	{
		float3 _fogcolor;
		float fogopacity;
		float fogintensity;
		float basedist;
		float halfdist;
		float baseheight;
		float halfheight;
		float skyhalfheightoffset;
		float probebakeworldfogdensityscaler;
		float3 _sunfogcolor;
		float sunfogopacity;
		float sunfogintensity;
		float sunfoginner;
		float sunfogouter;
		float sunPitchOffset;
		float sunYawOffset;
		float3 _atmospherefogcolor;
		float atmospherefogdensity;
		float3 _atmospherehazecolor;
		float atmospherehazebasedist;
		float atmospherehazefadedist;
		float atmospherehazedensity;
		float atmospherehazespread;
		float atmosphereinscatterstrength;
		float atmosphereextinctionstrength;
		float atmospheresunstrength;
		float atmospherepbramount;
		float worldfogskysize;
	};

	struct GfxWorldFogVolume
	{
		int planeStart;
		int planeCount;
		vec3_t mins;
		vec3_t maxs;
		float fogTransitionTime;
		uint32_t controlEx;
		uint lightingStateMask;
		uint unknown2C;
		GfxConfig_FogBank bank[4];
	};

	struct GfxStreamingAabbTree
	{
		vec4_t mins;
		vec4_t maxs;
		float maxStreamingDistance;
		unsigned int firstItem;
		unsigned __int16 firstChild;
		unsigned __int16 childCount;
		unsigned __int16 smodelCount;
		unsigned __int16 surfaceCount;
	};

	struct GfxWorldStreamInfo
	{
		int aabbTreeCount;
		GfxStreamingAabbTree* aabbTrees;
		int leafRefCount;
		int* leafRefs;
	};

	struct GfxInteractiveWaveWaterEntry20
	{
		std::uint64_t* data;
		std::uint32_t count;
		char unknownC[0x14];
	};

	struct GfxInteractiveWaveWaterEntry30
	{
		std::uint64_t* data;
		std::uint32_t count;
		char unknownC[0x1C];
		const char* name;
	};

	struct GfxInteractiveWaveWaterData
	{
		char unknown0[0x1C];
		std::uint32_t unknown20Count;
		char* unknown20;
		std::uint32_t unknown30Count;
		char unknown2C[4];
		GfxInteractiveWaveWaterEntry20* unknown30;
		std::uint32_t unknown40Count;
		char unknown3C[4];
		GfxInteractiveWaveWaterEntry30* unknown40;
		Material* material;
		const char* name;
		char unknown58[0x30];
	};

	struct GfxInteractiveWaveWaterName
	{
		char unknown0[0x40];
		const char* name;
	};

	struct GfxInteractiveWaveWater
	{
		GfxInteractiveWaveWaterData unknown0;
		std::uint32_t unknown90Count;
		char unknown8C[4];
		GfxInteractiveWaveWaterName* unknown90;
		char unknown98[0x28];
	};

	struct GfxWorldWaterDisk
	{
		int totalWaterCount;
		int interactiveWaveWaterCount;
		GfxInteractiveWaveWater* interactiveWaveWaters;
		int gridMemSize;
		int gridCount;
		byte* gridMem;
	};

	struct MaterialMemory
	{
		Material* material;
		int memory;
	};

	struct Occluder
	{
		uint flags;
		char name[16];
		vec3_t points[4];
	};

	struct SiegeAutoPlay
	{
		uint smid;
		uint worldSanimIndex;
		float timeOffset;
		ScrString_t shotName;
		uint16_t flags;
	};

	struct WorldSpawnConfig
	{

		float fogTransitionTime;
		GfxConfig_FogBank defaultFog;
		uint32_t expEvAuto;
		uint16_t numSpotShadowSlices;
		uint16_t numOmniShadowSlices;
	};

	struct GfxSiegeAnimCompressed
	{
		char* parts;
		std::uint16_t* rotationTimes;
		std::uint16_t* translationTimes;
		char* rotationKeys;
		char* translationKeys;
		char* pivots;
		std::uint32_t partCount;
		std::uint32_t rotationKeyCount;
		std::uint32_t translationKeyCount;
		char unknown3C[4];
	};

	struct GfxSiegeAnimUncompressed // pivots, then a row of rotations and a row of translations for each frame
	{
		StreamWrappedBuffer stream;
		void* views[3];
		std::uint32_t pivotPitch;
		std::uint32_t rotationPitch;
		std::uint32_t translationPitch;
		std::uint32_t pivotOffset;
		std::uint32_t rotationOffset;
		std::uint32_t translationOffset;
		std::uint32_t partCount;
		std::uint32_t frameCount;
		std::uint32_t dataSize;
		std::uint32_t rotationFormat;
		std::uint32_t translationFormat;
		std::uint32_t unknown84;
	};

	struct GfxSiegeAnimShot
	{
		std::uint16_t startFrame;
		std::uint16_t endFrame;
		std::uint32_t unknown4;
		scr_string_t name;
	};

	struct GfxSiegeAnimEvent
	{
		char unknown0[0x10];
		scr_string_t unknown10[3];
	};

	struct SAnim
	{
		const char* name;
		GfxSiegeAnimUncompressed* uncompressed;
		GfxSiegeAnimCompressed* compressed;
		GfxSiegeAnimShot* shots;
		GfxSiegeAnimEvent* events;
		float mins[3];
		float maxs[3];
		float center[3];
		float radiusSquared;
		std::uint32_t unknown50;
		std::uint32_t partCount;
		std::uint32_t frameCount;
		float rate;
		scr_string_t unknown60;
		std::uint16_t flags;
		std::uint16_t shotCount;
		char unknown68[4];
		std::uint16_t eventCount;
		char unknown6E[2];
	};

	struct GfxWorld
	{
		const char* name;
		const char* baseName;
		int planeCount;
		int nodeCount;
		int surfaceCount;
		GfxWorldStreamInfo streamInfo;
		WorldSpawnConfig worldSpawnConfig;
		uint coronaCount;
		GfxLightCorona* coronas;
		uint sunVolumeCount;
		GfxSunVolume* sunVolumes;
		uint sunVolumePlanesCount;
		vec4_t* sunVolumePlanes;
		uint outdoorVolumeCount;
		GfxOutdoorVolume* outdoorVolumes;
		uint outdoorVolumePlanesCount;
		vec4_t* outdoorVolumePlanes;
		uint exposureVolumeCount;
		GfxExposureVolume* exposureVolumes;
		uint exposureVolumePlaneCount;
		vec4_t* exposureVolumePlanes;
		uint worldFogVolumeCount;
		GfxWorldFogVolume* worldFogVolumes;
		uint worldFogVolumePlaneCount;
		vec4_t* worldFogVolumePlanes;
		uint worldFogModifierVolumeCount;
		GfxWorldFogModifierVolume* worldFogModifierVolumes;
		uint worldFogModifierVolumePlaneCount;
		GfxVolumePlane* worldFogModifierVolumePlanes;
		uint lutVolumeCount;
		GfxLutVolume* lutVolumes;
		uint lutVolumePlaneCount;
		GfxVolumePlane* lutVolumePlanes;
		uint weatherGrimeVolumeCount;
		GfxWeatherGrimeVolume* weatherGrimeVolumes;
		uint weatherGrimeVolumePlaneCount;
		vec4_t* weatherGrimeVolumePlanes;
		uint genericVolumeCount;
		GfxGenericVolume* genericVolumes;
		uint genericVolumePlaneCount;
		vec4_t* genericVolumePlanes;
		uint unknown1F0Count;
		char* unknown1F0;
		uint unknown200Count;
		vec4_t* unknown200;
		uint attenuationVolumeCount;
		GfxConfig_LightAttenuationVolume* attenuationVolumes;
		GfxSkyDynamicIntensity skyDynIntensity;
		GfxWorldDpvsPlanes dpvsPlanes;
		int cellBitsCount;
		GfxCell* cells;
		GfxWorldDraw draw;
		int modelCount;
		GfxBrushModel* models;
		vec3_t mins;
		vec3_t maxs;
		unsigned int checksum;
		int materialMemoryCount;
		MaterialMemory* materialMemory;
		uint* cellCasterBits;
		GfxSceneDynModel* sceneDynModel;
		GfxWorldDpvsStatic dpvs;
		GfxWorldDpvsDynamic dpvsDyn;
		const Material* coronaMaterial;
		const Material* ropeMaterial;
		const Material* lutMaterial;
		const Material* lutMaterialALT;
		uint numOccluders;
		Occluder* occluders;
		uint lightingFlags;
		int lightingQuality;
		int umbraNumTomes;
		GfxUmbraTome* umbraTomes;

		bool umbraTomeIncludesLightsAndFx;
		int umbraNumTomes2;
		GfxUmbraTome* umbraTomes2;
		uint numSiegeAnims;
		SAnim** siegeAnims;
		uint numSiegeAnimsAutoPlay;
		SiegeAutoPlay* siegeAnimsAutoPlay;
		uint lensPackCount;
		GfxCameraLens* lensPackData;
		uint litFogVolumeCount;
		GfxLitFogVolume* litFogVolumes;
		uint unknown5C0Count;
		char* unknown5C0;
		uint volumeDecalCount;
		GfxVolumeDecal* volumeDecals;
		GfxImagePtr volumeDecalRevealTexture;
		GfxWorldWaterDisk water;
		GfxSkyColorSet skyColorSets[32];
		char unknown1600[0x10];
		std::uint32_t unknown1618Count;
		char unknown1614[0x4];
		char* unknown1618;
		std::uint32_t unknown1628Count;
		char unknown1624[0x4];
		char* unknown1628;
		std::uint32_t unknown1638Count;
		char unknown1634[0x4];
		char* unknown1638;
		GfxVBLOOMGPU vbloom[4];
		std::uint32_t unknown1B48Count;
		char unknown1B44[0x4];
		char* unknown1B48;
		std::uint32_t bloomVolumeCount;
		char unknown1B54[0x4];
		GfxBloomVolume* bloomVolumes;
		std::uint32_t fallbackBloomVolumeCount;
		char unknown1B64[0x4];
		GfxBloomVolume* fallbackBloomVolumes;
		char unknown1B70[0x10];
		std::uint32_t unknown1B88Count;
		char unknown1B84[0x4];
		char* unknown1B88;
		std::uint32_t unknown1B98Count;
		char unknown1B94[0x4];
		char* unknown1B98;
		std::uint32_t unknown1BA8Count;
		char unknown1BA4[0x4];
		char* unknown1BA8;
		GfxVCOLORGPU vcolor[4];
		std::uint32_t unknown1FF8Count;
		char unknown1FF4[0x4];
		char* unknown1FF8;
		std::uint32_t unknown2008Count;
		char unknown2004[0x4];
		char* unknown2008;
		std::uint32_t unknown2018Count;
		char unknown2014[0x4];
		char* unknown2018;
		std::uint32_t unknown2028Count;
		char unknown2024[0x4];
		char* unknown2028;
		std::uint32_t unknown2038Count;
		char unknown2034[0x4];
		char* unknown2038;
	};

	struct GfxLightDef
	{
		const char* name;
		float angle;
		float rotation;
		float2 offset;
		float2 scroll;
		GfxImage* gfxImage;
	};

	struct ScriptStringList
	{
		std::int32_t count;
		const char** strings;
	};

	struct XAsset
	{
		XAssetType type;
		void* header;
	};

	struct XAssetList
	{
		ScriptStringList stringList;
		std::int32_t dependCount;
		const char** depends;
		std::int32_t assetCount;
		XAsset* assets;
	};

	static_assert(sizeof(SndAssetBankHeader) == 0x2A8);
	static_assert(sizeof(SndAssetBankEntry) == 0x24);
	static_assert(sizeof(KeyValuePair) == 0x10);
	static_assert(sizeof(KeyValuePairs) == 0x18);
	static_assert(sizeof(LocalizeEntry) == 0x10);
	static_assert(sizeof(RawFile) == 0x18);
	static_assert(sizeof(ScriptParseTree) == 0x18);
	static_assert(sizeof(SndAssetBankHeader) == 0x248);
	static_assert(sizeof(SndAssetBankEntry) == 0x24);
	static_assert(sizeof(BGCacheInfo) == 0x84);
	static_assert(sizeof(BGCache) == 0x18);
	static_assert(sizeof(SndAlias) == 0xD8);
	static_assert(sizeof(SndAliasList) == 0x28);
	static_assert(sizeof(SndBankUnknown50) == 0x88);
	static_assert(sizeof(SndBankUnknownGroup) == 0x180);
	static_assert(sizeof(SndBankUnknownSet) == 0x50);
	static_assert(offsetof(SndBank, unknown220A8) == 0x220A8);
	static_assert(sizeof(SndBank) == 0x220B0);
	static_assert(offsetof(GfxImage, streaming) == 0xD2);
	static_assert(offsetof(GfxImage, name) == 0xF8);
	static_assert(sizeof(GfxImage) == 0x108);
	static_assert(sizeof(MaterialVertexShader) == 0x28);
	static_assert(sizeof(MaterialPixelShader) == 0x28);
	static_assert(sizeof(MaterialDrawMethod) == 0x58);
	static_assert(sizeof(GfxStateMap) == 0x70);
	static_assert(offsetof(MaterialTechnique, stateMap) == 0x2C8);
	static_assert(sizeof(MaterialTechnique) == 0x2D0);
	static_assert(sizeof(MaterialTechniqueSet) == 0x70);
	static_assert(sizeof(MaterialStaticConstantBuffer) == 0x48);
	static_assert(sizeof(MaterialTechniqueConstantBuffer) == 0x30);
	static_assert(sizeof(MaterialTextureDef) == 0x20);
	static_assert(sizeof(MaterialSamplerDef) == 0x8);
	static_assert(sizeof(MaterialConstantDef) == 0x20);
	static_assert(sizeof(MaterialShaderArgument) == 0x10);
	static_assert(offsetof(Material, textureCount) == 0x270);
	static_assert(offsetof(Material, techniqueSet) == 0x278);
	static_assert(sizeof(Material) == 0x2A0);
	static_assert(sizeof(TextureComboEntry) == 0x30);
	static_assert(sizeof(TextureCombo) == 0x80);
	static_assert(sizeof(PhysPreset) == 0x78);
	static_assert(offsetof(PhysConstraint, material) == 0x98);
	static_assert(sizeof(PhysConstraint) == 0xD0);
	static_assert(sizeof(PhysConstraints) == 0x690);
	static_assert(sizeof(XSurfaceShared) == 0x50);
	static_assert(sizeof(XSurfaceCollisionTree) == 0x38);
	static_assert(sizeof(XSurfaceCollisionNode) == 0x10);
	static_assert(sizeof(XRigidVertList) == 0x10);
	static_assert(sizeof(XSurface) == 0x60);
	static_assert(offsetof(XModelMesh, numSurfs) == 0x3C);
	static_assert(sizeof(XModelMesh) == 0x78);
	static_assert(sizeof(XModelMeshMaterials) == 0x18);
	static_assert(sizeof(XModelCollSurf_s) == 0x30);
	static_assert(sizeof(XModelCollTri_s) == 0x30);
	static_assert(sizeof(XBoneInfo) == 0x2C);
	static_assert(sizeof(Collmap) == 0x10);
	static_assert(sizeof(PhysGeomList) == 0x18);
	static_assert(sizeof(cbrushside_t) == 0x10);
	static_assert(offsetof(BrushWrapper, numverts) == 0x58);
	static_assert(sizeof(BrushWrapper) == 0x70);
	static_assert(sizeof(PhysGeomInfo) == 0x48);
	static_assert(sizeof(XSubmodel) == 0x28);
	static_assert(sizeof(XPakHeader) == 0x78);
	static_assert(sizeof(XPakBlockHeader) == 0x80);
	static_assert(sizeof(XModelTagPos) == 0x10);
	static_assert(sizeof(DObjAnimMat) == 0x20);
	static_assert(offsetof(XModel, meshes) == 0x88);
	static_assert(offsetof(XModel, boneInfo) == 0xE8);
	static_assert(offsetof(XModel, flags) == 0x11C);
	static_assert(offsetof(XModel, submodels) == 0x148);
	static_assert(sizeof(XModel) == 0x188);
	static_assert(sizeof(MapTriggers) == 0x30);
	static_assert(sizeof(BitField) == 0x20);
	struct VehicleDefUnknown850
	{
		char unknown0[0xB8];
		const char* unknownB8;
		char unknownC0[0xB8];
	};

	struct VehicleDef
	{
		const char* name;
		char unknown8[0x4];
		scr_string_t unknownC;
		scr_string_t unknown10;
		scr_string_t unknown14;
		scr_string_t unknown18;
		char unknown1C[0xA4];
		scr_string_t unknownC0;
		char unknownC4[0x15C];
		const char* unknown220;
		char unknown228[0x30];
		const char* unknown258[4];
		char unknown278[0xC8];
		const char* unknown340[7];
		char unknown378[0x20];
		const char* unknown398[3];
		char unknown3B0[0x10];
		const char* unknown3C0;
		char unknown3C8[0x8];
		VehicleSoundDef* soundDef;
		char unknown3D8[0x8];
		const char* unknown3E0;
		char unknown3E8[0x14];
		scr_string_t unknown3FC[4];
		scr_string_t unknown40C[4];
		char unknown41C[0x40];
		scr_string_t unknown45C;
		scr_string_t unknown460[4];
		XModel* unknown470[4];
		scr_string_t unknown490[4];
		XModel* unknown4A0[4];
		scr_string_t unknown4C0[4];
		char unknown4D0[0x4];
		scr_string_t unknown4D4[4];
		char unknown4E4[0x24];
		XModel* unknown508;
		XModel* unknown510;
		XModel* unknown518;
		XModel* unknown520;
		char unknown528[0x8];
		FxEffectDef* unknown530;
		scr_string_t unknown538;
		scr_string_t unknown53C;
		VehicleFxDef* fxDef;
		FxEffectDef* unknown548;
		scr_string_t unknown550;
		char unknown554[0x4];
		const char* unknown558;
		FxEffectDef* unknown560[4];
		scr_string_t unknown580[4];
		char unknown590[0x10];
		const char* unknown5A0;
		char unknown5A8[0x10];
		const char* unknown5B8;
		char unknown5C0[0x40];
		const char* unknown600;
		Material* unknown608;
		scr_string_t unknown610;
		char unknown614[0x4];
		const char* unknown618;
		char unknown620[0x8];
		const char* unknown628;
		char unknown630[0x8];
		const char* unknown638;
		char unknown640[0x8];
		const char* unknown648;
		char unknown650[0x8];
		const char* unknown658;
		char unknown660[0x8];
		const char* unknown668;
		char unknown670[0x8];
		const char* unknown678;
		char unknown680[0x8];
		const char* unknown688;
		char unknown690[0x8];
		const char* unknown698;
		char unknown6A0[0x8];
		const char* unknown6A8;
		char unknown6B0[0x8];
		const char* unknown6B8;
		char unknown6C0[0x8];
		const char* unknown6C8;
		char unknown6D0[0x8];
		const char* unknown6D8;
		char unknown6E0[0x28];
		RumbleInfo* unknown708;
		char unknown710[8];
		RumbleInfo* unknown718;
		RumbleInfo* unknown720;
		char unknown728[0x128];
		VehicleDefUnknown850 unknown850;
		char unknown9C8[0x10];
		ScriptBundle* unknown9D8;
		ScriptBundle* unknown9E0;
		ScriptBundle* unknown9E8;
		ScriptBundle* unknown9F0;
		AnimStateMachine* animStateMachine;
		AnimSelectorTableSet* animSelectorTableSet;
		AnimMappingTable* animMappingTable;
		char unknownA10[0x50];
		const char* unknownA60;
		char unknownA68[0x18];
		SurfaceSoundDef* surfaceSoundDef;
		SurfaceFxTable* surfaceFxTable;
		DestructibleDef* destructibleDef;
		GfxImage* unknownA98;
		char unknownAA0[0x8];
	};

	struct EntityFxImpact
	{
		FxEffectDef* fx[6];
	};

	struct EntityFxImpacts
	{
		const char* name;
		EntityFxImpact impacts[11];
	};

	struct ScriptBundleList
	{
		const char* name;
		char unknown8[4];
		scr_string_t unknownC;
		std::uint32_t bundleCount;
		char unknown14[4];
		ScriptBundle** bundles;
	};

	struct Objective
	{
		const char* name;
		int type;
		char unknownC[0x24];
		GfxImage* unknown30;
		const char* unknown38;
		const char* unknown40;
		const char* unknown48;
		GfxImage* unknown50;
		const char* unknown58;
		std::uint32_t kvpCount;
		char unknown64[4];
		ScriptBundleKVP* kvps;
	};

	struct ObjectiveList
	{
		const char* name;
		std::uint32_t objectiveCount;
		char unknownC[4];
		Objective** objectives;
	};

	struct ImpactFx
	{
		const char* name;
		SurfaceFxTable* surfaceFxTable;
		EntityFxImpacts* entityFxImpacts;
	};

	struct TracerDef
	{
		const char* name;
		char unknown8[8];
		Material* material;
		char unknown18[0x80];
	};

	struct WeaponCamoBaseMaterial
	{
		Material* material;
		GfxImage* image;
	};

	struct WeaponCamoMaterial
	{
		char unknown0[8];
		Material* material;
		char unknown10[0x20];
		GfxImage* image;
		char unknown38[0x10];
	};

	struct WeaponCamoMaterialSet
	{
		std::uint16_t baseMaterialCount;
		char unknown2[6];
		WeaponCamoBaseMaterial* baseMaterials;
		char unknown10[8];
		WeaponCamoMaterial materials[3];
		char unknownF0[0x48];
	};

	struct WeaponCamoSet
	{
		std::uint32_t materialSetCount;
		char unknown4[4];
		WeaponCamoMaterialSet* materialSets;
	};

	struct WeaponCamo
	{
		const char* name;
		WeaponCamoSet* camoSets;
		std::uint32_t camoSetCount;
		char unknown14[4];
	};

	struct Medal
	{
		const char* name;
		const char* unknown8;
		GfxImage* images[4];
	};

	struct MedalTable
	{
		const char* name;
		std::uint32_t medalCount;
		char unknownC[4];
		Medal** medals;
	};

	struct PlayerSounds
	{
		const char* name;
		SurfaceSoundDef* unknown8[5];
		char unknown30[0x18];
		SurfaceSoundDef* unknown48[5];
		char unknown70[0x160];
		SurfaceSoundDef* unknown1D0[14];
		SurfaceSoundDef* unknown240[5];
		char unknown268[8];
		SurfaceSoundDef* unknown270;
		char unknown278[0x160];
		SurfaceSoundDef* unknown3D8[14];
	};

	struct LaserDef
	{
		const char* name;
		Material* material;
		char unknown10[0x28];
		FxEffectDef* effect;
		char unknown40[0x30];
	};

	struct PlayerFx
	{
		const char* name;
		FxEffectDef* unknown8;
		SurfaceFxTable* surfaceFxTables[9];
		FxEffectDef* unknown58[8];
	};

	struct FlameTable
	{
		char unknown0[0x1B0];
		const char* name;
		Material* materials[8];
		const char* unknown1F8[4];
	};

	struct CustomizationTableColor
	{
		const char* name;
		const char* unknown8;
		char unknown10[0x10];
		std::uint32_t materialSetCount;
		char unknown24[4];
		WeaponCamoMaterialSet* materialSets;
	};

	struct CustomizationColorSet
	{
		std::uint32_t colorCount;
		char unknown4[4];
		CustomizationTableColor** colors;
	};

	struct CustomizationOption
	{
		const char* name;
		const char* unknown8;
		GfxImage* image;
		XModel* models[11];
		std::uint32_t colorSetCount;
		char unknown74[4];
		CustomizationColorSet* colorSets;
		char unknown80[8];
		ScriptBundle* scriptBundle;
		PlayerFx* playerFx;
		char unknown98[4];
		std::uint32_t kvpCount;
		ScriptBundleKVP* kvps;
	};

	struct CustomizationCharacter
	{
		const char* unknown0[6];
		ScriptBundle* scriptBundle;
		GfxImage* unknown38;
		const char* unknown40[6];
		GfxImage* unknown70;
		GfxImage* unknown78;
		const char* unknown80[2];
		const char* unknown90[2];
		GfxImage* unknownA0;
		std::uint32_t unknownA8Count;
		char unknownAC[4];
		CustomizationOption* unknownB0;
		std::uint32_t unknownB8Count;
		char unknownBC[4];
		CustomizationOption* unknownC0;
		char unknownC8[8];
		const char* unknownD0;
		XCam* xcam;
		XAnimParts* anim;
		XModel* unknownE8;
		std::uint32_t kvpCount;
		char unknownF4[4];
		ScriptBundleKVP* kvps;
		PlayerSounds* playerSounds;
		PlayerFx* playerFx;
		FootstepTableDef* footstepTables[5];
		XModel* unknown138;
		XModel* unknown140;
		const char* unknown148;
		const char* unknown150;
		char unknown158[8];
		const char* unknown160[12];
	};

	struct CustomizationHead
	{
		const char* name;
		const char* unknown8;
		GfxImage* image;
		XModel* model;
		char unknown20[4];
		std::uint32_t kvpCount;
		ScriptBundleKVP* kvps;
	};

	struct CustomizationTable
	{
		const char* name;
		std::uint32_t characterCount;
		char unknownC[4];
		CustomizationCharacter* characters;
		std::uint32_t headCount;
		char unknown1C[4];
		CustomizationHead* heads;
	};

	struct CustomizationFeImages
	{
		GfxImage* unknown0[6];
		GfxImage* unknown30[2];
		GfxImage* unknown40[2];
		GfxImage* unknown50[5];
	};

	struct CustomizationTableFeImages
	{
		const char* name;
		std::uint32_t imageSetCount;
		char unknownC[4];
		CustomizationFeImages* imageSets;
	};

	struct BeamDef
	{
		const char* name;
		Material* unknown8;
		Material* unknown10;
		char unknown18[0x258];
		FxEffectDef* effects[5];
		const char* unknown298;
		const char* unknown2A0;
		char unknown2A8[8];
	};

	struct MapTableEntry
	{
		const char* mapName;
		char unknown8[8];
		const char* unknown10[6];
		const char* unknown40[3];
		GfxImage* previewImage;
		const char* loadingImage;
		GfxImage* unknown68;
		GfxImage* unknown70;
		char unknown78[8];
		const char* unknown80[3];
		ObjectiveList* objectiveList;
		const char* unknownA0;
		ScriptBundleList* scriptBundleList;
		const char* unknownB0;
		char unknownB8[0x10];
		const char* unknownC8;
		GfxImage* unknownD0;
		char unknownD8[0xC];
		std::uint32_t kvpCount;
		ScriptBundleKVP* kvps;
		char unknownF0[8];
	};

	struct MapTable
	{
		const char* name;
		std::uint32_t entryCount;
		char unknownC[4];
		MapTableEntry* entries;
		char unknown18[0x10];
	};

	struct StreamerHintName
	{
		const char* name;
		char unknown8[0x10];
	};

	struct StreamerHintEntry
	{
		char unknown0[0x14];
		std::uint32_t unknown18Count;
		std::uint64_t* unknown18;
		std::uint32_t unknown28Count;
		char unknown24[4];
		std::uint16_t* unknown28;
		std::uint32_t unknown38Count;
		char unknown34[4];
		std::uint64_t* unknown38;
	};

	struct StreamerHint
	{
		const char* name;
		std::uint32_t nameCount;
		char unknownC[4];
		StreamerHintName* names;
		std::uint32_t entryCount;
		char unknown1C[4];
		StreamerHintEntry* entries;
	};

	struct SoundPatch
	{
		const char* name;
		std::uint32_t elementCount;
		char unknownC[4];
		std::uint32_t* elements;
	};

	struct LocDmgTable
	{
		const char* name;
		char unknown8[0x58];
	};

	struct MapTableLoadingImages
	{
		const char* name;
		std::uint32_t imageCount;
		char unknownC[4];
		GfxImage** images;
	};

	struct BulletPenetrationTable
	{
		const char* name;
		char unknown8[0x1E0];
	};

	struct DDLHashTable
	{
		std::uint64_t* list;
		std::uint32_t count;
		char unknownC[4];
	};

	struct DDLMember
	{
		const char* name;
		char unknown8[8];
		std::uint8_t* unknown10;
		char unknown18[0x30];
	};

	struct DDLStruct
	{
		const char* name;
		char unknown8[4];
		std::uint32_t memberCount;
		DDLMember* members;
		DDLHashTable hashTableUpper;
		DDLHashTable hashTableLower;
	};

	struct DDLEnum
	{
		const char* name;
		std::uint32_t memberCount;
		char unknownC[4];
		const char** members;
		DDLHashTable hashTable;
	};

	struct DDLDef
	{
		const char* name;
		char unknown8[0x18];
		DDLStruct* structs;
		std::uint32_t structCount;
		char unknown2C[4];
		DDLEnum* enums;
		std::uint32_t enumCount;
		char unknown3C[4];
		DDLDef* next;
		char unknown48[0x18];
	};

	struct DDLRoot
	{
		const char* name;
		DDLDef* ddlDef;
	};

	struct LbColumnDef
	{
		const char* name;
		char unknown8[0x10];
		const char* unknown18;
		char unknown20[0x10];
		const char* unknown30;
		char unknown38[8];
	};

	struct LeaderboardDef
	{
		const char* name;
		char unknown8[4];
		std::uint32_t columnCount;
		char unknown10[0x10];
		LbColumnDef* columns;
		char unknown28[8];
	};

	struct CgMediaTable
	{
		const char* name;
		Material* materials8[67];
		GfxImage* images220[3];
		Material* materials238[2];
		GfxImage* images248[2];
		Material* materials258[5];
		GfxImage* image280;
		Material* materials288[14];
		SurfaceFxTable* surfaceFxTable;
		FxEffectDef* effects[23];
		char unknown3B8[0x68];
	};

	struct FontIconEntry
	{
		const char* name;
		char unknown8[8];
		Material* material;
		char unknown18[0x10];
	};

	struct FontIconAlias
	{
		char unknown0[0xC];
	};

	struct FontIcon
	{
		const char* name;
		std::uint32_t entryCount;
		std::uint32_t aliasCount;
		FontIconEntry* entries;
		FontIconAlias* aliases;
	};

	struct ComputeShaderStage
	{
		char unknown0[8];
		std::uint8_t* program;
		std::uint32_t programSize;
		char unknown14[0x10];
		std::uint32_t argCount;
		MaterialShaderArgument* args;
		char unknown30[8];
	};

	struct ComputeShader
	{
		const char* name;
		const char* unknown8;
		ComputeShaderStage stages[8];
	};

	struct MaterialComputeShaderSet
	{
		const char* name;
		std::uint32_t shaderCount;
		char unknownC[4];
		ComputeShader** shaders;
	};

	struct SndVolumeGroup
	{
		char name[0x40];
		char unknown40[0x5C];
	};

	struct SndCurve
	{
		char name[0x40];
		char unknown40[0x44];
	};

	struct SndPan
	{
		char name[0x40];
		char unknown40[0x20];
	};

	struct SndDuckGroup
	{
		char name[0x40];
		std::uint32_t id;
	};

	assert_sizeof(SndVolumeGroup, 0x9C);
	assert_sizeof(SndCurve, 0x84);
	assert_sizeof(SndPan, 0x60);
	assert_sizeof(SndDuckGroup, 0x44);

	struct SndDriverGlobals
	{
		const char* name;
		std::uint32_t groupCount;
		char unknownC[4];
		SndVolumeGroup* groups;
		std::uint32_t curveCount;
		char unknown1C[4];
		SndCurve* curves;
		std::uint32_t panCount;
		char unknown2C[4];
		SndPan* pans;
		std::uint32_t duckGroupCount;
		char unknown3C[4];
		SndDuckGroup* duckGroups;
		std::uint32_t unknown50Count;
		char unknown4C[4];
		std::uint8_t* unknown50;
		std::uint32_t unknown60Count;
		char unknown5C[4];
		std::uint8_t* unknown60;
		std::uint32_t unknown70Count;
		char unknown6C[4];
		std::uint8_t* unknown70;
	};

	struct StructuredTableCell
	{
		char unknown0[8];
		const char* string;
		char unknown10[8];
	};

	struct StructuredTableHeader
	{
		const char* name;
		char unknown8[8];
	};

	struct StructuredTable
	{
		const char* name;
		char unknown8[4];
		std::uint32_t columnCount;
		std::uint32_t rowCount;
		char unknown14[4];
		StructuredTableCell* cells;
		std::uint32_t* unknown20;
		StructuredTableHeader* headers;
		std::uint32_t* unknown30;
	};

	static_assert(sizeof(ShellshockParams) == 0xB0);
	static_assert(sizeof(StructuredTableCell) == 0x18);
	static_assert(sizeof(StructuredTable) == 0x38);
	static_assert(sizeof(SndDriverGlobals) == 0x78);
	static_assert(offsetof(ComputeShaderStage, args) == 0x28);
	static_assert(sizeof(ComputeShaderStage) == 0x38);
	static_assert(sizeof(ComputeShader) == 0x1D0);
	static_assert(sizeof(MaterialComputeShaderSet) == 0x18);
	static_assert(sizeof(FontIconEntry) == 0x28);
	static_assert(sizeof(FontIconAlias) == 0xC);
	static_assert(sizeof(FontIcon) == 0x20);
	static_assert(offsetof(CgMediaTable, surfaceFxTable) == 0x2F8);
	static_assert(sizeof(CgMediaTable) == 0x420);
	static_assert(sizeof(DDLMember) == 0x48);
	static_assert(sizeof(DDLStruct) == 0x38);
	static_assert(sizeof(DDLEnum) == 0x28);
	static_assert(offsetof(DDLDef, next) == 0x40);
	static_assert(sizeof(DDLDef) == 0x60);
	static_assert(sizeof(DDLRoot) == 0x10);
	static_assert(sizeof(LbColumnDef) == 0x40);
	static_assert(offsetof(LeaderboardDef, columns) == 0x20);
	static_assert(sizeof(LeaderboardDef) == 0x30);
	static_assert(sizeof(MapTableLoadingImages) == 0x18);
	static_assert(sizeof(BulletPenetrationTable) == 0x1E8);
	static_assert(sizeof(StreamerHintName) == 0x18);
	static_assert(offsetof(StreamerHintEntry, unknown38) == 0x38);
	static_assert(sizeof(StreamerHintEntry) == 0x40);
	static_assert(sizeof(StreamerHint) == 0x28);
	static_assert(sizeof(SoundPatch) == 0x18);
	static_assert(sizeof(LocDmgTable) == 0x60);
	static_assert(sizeof(CustomizationFeImages) == 0x78);
	static_assert(sizeof(CustomizationTableFeImages) == 0x18);
	static_assert(offsetof(BeamDef, effects) == 0x270);
	static_assert(sizeof(BeamDef) == 0x2B0);
	static_assert(offsetof(MapTableEntry, unknownD0) == 0xD0);
	static_assert(offsetof(MapTableEntry, kvps) == 0xE8);
	static_assert(sizeof(MapTableEntry) == 0xF8);
	static_assert(sizeof(MapTable) == 0x28);
	static_assert(sizeof(CustomizationColorSet) == 0x10);
	static_assert(offsetof(CustomizationOption, kvps) == 0xA0);
	static_assert(sizeof(CustomizationOption) == 0xA8);
	static_assert(offsetof(CustomizationCharacter, kvps) == 0xF8);
	static_assert(offsetof(CustomizationCharacter, footstepTables) == 0x110);
	static_assert(sizeof(CustomizationCharacter) == 0x1C0);
	static_assert(sizeof(CustomizationHead) == 0x30);
	static_assert(sizeof(CustomizationTable) == 0x28);
	static_assert(sizeof(PlayerFx) == 0x98);
	static_assert(sizeof(FlameTable) == 0x218);
	static_assert(sizeof(CustomizationTableColor) == 0x30);
	static_assert(offsetof(PlayerSounds, unknown3D8) == 0x3D8);
	static_assert(sizeof(PlayerSounds) == 0x448);
	static_assert(sizeof(LaserDef) == 0x70);
	static_assert(sizeof(WeaponCamoMaterial) == 0x48);
	static_assert(offsetof(WeaponCamoMaterialSet, materials) == 0x18);
	static_assert(sizeof(WeaponCamoMaterialSet) == 0x138);
	static_assert(sizeof(WeaponCamoSet) == 0x10);
	static_assert(sizeof(WeaponCamo) == 0x18);
	static_assert(sizeof(Medal) == 0x30);
	static_assert(sizeof(MedalTable) == 0x18);
	static_assert(sizeof(Objective) == 0x70);
	static_assert(sizeof(ObjectiveList) == 0x18);
	static_assert(sizeof(ImpactFx) == 0x18);
	static_assert(sizeof(TracerDef) == 0x98);
	static_assert(sizeof(VehicleDefUnknown850) == 0x178);
	static_assert(offsetof(VehicleDef, unknown850) == 0x850);
	static_assert(offsetof(VehicleDef, unknownA98) == 0xA98);
	static_assert(sizeof(VehicleDef) == 0xAA8);
	static_assert(sizeof(EntityFxImpacts) == 0x218);
	static_assert(sizeof(ScriptBundleList) == 0x20);
	static_assert(sizeof(VehicleEngineSounds) == 0x2C0);
	static_assert(offsetof(VehicleSoundDef, unknown2E0) == 0x2E0);
	static_assert(offsetof(VehicleSoundDef, unknown6A0) == 0x6A0);
	static_assert(offsetof(VehicleSoundDef, unknown9C0) == 0x9C0);
	static_assert(offsetof(VehicleSoundDef, unknownD80) == 0xD80);
	static_assert(sizeof(VehicleSoundDef) == 0x1000);
	static_assert(sizeof(VehicleFxDef) == 0x3D8);
	static_assert(sizeof(RumbleGraph) == 0x90);
	static_assert(sizeof(RumbleInfo) == 0x40);
	static_assert(sizeof(TriggerModel) == 0x8);
	static_assert(sizeof(TriggerHull) == 0x20);
	static_assert(sizeof(TriggerSlab) == 0x14);
	static_assert(sizeof(MapEnts) == 0x48);
	static_assert(sizeof(TTFDef) == 0x20020);
	static_assert(offsetof(XAnimPartTransFrames, indices) == 0x20);
	static_assert(offsetof(XAnimPartTrans, u) == 8);
	static_assert(offsetof(XAnimDeltaPartQuat2, u) == 8);
	static_assert(offsetof(XAnimDeltaPartQuat, u) == 8);
	static_assert(offsetof(XAnimParts, numframes) == 0x20);
	static_assert(offsetof(XAnimParts, boneCount) == 0x30);
	static_assert(offsetof(XAnimParts, indexCount) == 0x4C);
	static_assert(offsetof(XAnimParts, numIKPitchLayers) == 0x60);
	static_assert(offsetof(XAnimParts, names) == 0x68);
	static_assert(offsetof(XAnimParts, notify) == 0xC0);
	static_assert(sizeof(XAnimNotifyInfo) == 0x10);
	static_assert(sizeof(XAnimIKPitchLayer) == 0x8);
	static_assert(sizeof(XAnimIKPitchBone) == 0x1C);
	static_assert(sizeof(XAnimParts) == 0xF8);
	static_assert(sizeof(LightDescription) == 0x240);
	static_assert(sizeof(GfxLightDef) == 0x28);
	static_assert(sizeof(GfxDynamicBuffer) == 0x38);
	static_assert(offsetof(NewLensflareElement, scaleType) == 0xA8);
	static_assert(offsetof(NewLensflareElement, colorGradient) == 0x100);
	static_assert(offsetof(NewLensflareElement, color) == 0x144);
	static_assert(offsetof(NewLensflareElement, distancePower) == 0x168);
	static_assert(offsetof(NewLensflareElement, buffer) == 0x1A8);
	static_assert(sizeof(NewLensflareElement) == 0x1F0);
	static_assert(offsetof(NewLensflareElement, offset) == 0x6C);
	static_assert(offsetof(NewLensflareElement, size) == 0xE0);
	static_assert(offsetof(NewLensflareElement, intensity) == 0x134);
	static_assert(offsetof(NewLensflareElement, color) == 0x144);
	static_assert(sizeof(NewLensflareLook) == 0xD0);
	static_assert(sizeof(NewLensflareQuad) == 0x40);
	static_assert(offsetof(NewLensflareDef, lookBuffer) == 0x58);
	static_assert(offsetof(NewLensflareDef, image) == 0x98);
	static_assert(sizeof(NewLensflareDef) == 0xA8);
	static_assert(sizeof(FxElemVisuals) == 0x40);
	static_assert(sizeof(FxElemSound) == 0x10);
	static_assert(sizeof(FxTrailDef) == 0x30);
	static_assert(offsetof(FxElemDef, elemType) == 0xC8);
	static_assert(offsetof(FxElemDef, visuals) == 0xF0);
	static_assert(offsetof(FxElemDef, computeVisuals) == 0x130);
	static_assert(offsetof(FxElemDef, effectOnImpact) == 0x198);
	static_assert(offsetof(FxElemDef, effectAttached) == 0x1D0);
	static_assert(offsetof(FxElemDef, extended) == 0x1E8);
	static_assert(offsetof(FxElemDef, spawnSound) == 0x208);
	static_assert(sizeof(FxElemDef) == 0x260);
	static_assert(offsetof(FxEffectDef, elemDefs) == 0x20);
	static_assert(offsetof(FxEffectDef, loopedSound) == 0x58);
	static_assert(sizeof(FxEffectDef) == 0x90);
	static_assert(offsetof(XCam, unknown50Count) == 0x18);
	static_assert(offsetof(XCam, unknown60Count) == 0x24);
	static_assert(offsetof(XCam, unknown48) == 0x48);
	static_assert(offsetof(XCam, notify88Count) == 0x90);
	static_assert(sizeof(XCam) == 0xA8);
	static_assert(sizeof(XCamUnknown50) == 0x20);
	static_assert(sizeof(StringTable) == 0x20);
	static_assert(sizeof(SurfaceFxTable) == 0x148);
	static_assert(sizeof(SurfaceSoundDef) == 0xA8);
	static_assert(sizeof(FootstepTableDef) == 0x40);
	static_assert(sizeof(EntitySoundImpacts) == 0x110);
	static_assert(sizeof(ZBarrierBoard) == 0x70);
	static_assert(sizeof(ZBarrierDef) == 0x300);
	static_assert(offsetof(ZBarrierDef, collisionModel) == 0x58);
	static_assert(sizeof(SoundsImpactTable) == 0x20);
	static_assert(sizeof(ScriptBundleKVP) == 0x18);
	static_assert(sizeof(ScriptBundle) == 0x30);
	static_assert(sizeof(GlassDef) == 0x68);
	static_assert(offsetof(Glass, outlineCount) == 0x41);
	static_assert(sizeof(Glass) == 0x88);
	static_assert(sizeof(Glasses) == 0x58);
	static_assert(sizeof(DestructibleStage) == 0x78);
	static_assert(offsetof(DestructiblePiece, physConstraints) == 0x368);
	static_assert(offsetof(DestructiblePiece, label) == 0x390);
	static_assert(sizeof(DestructiblePiece) == 0x3C8);
	static_assert(sizeof(DestructibleDef) == 0x30);
	static_assert(sizeof(XModelAlias) == 0x198);
	static_assert(offsetof(Character, pairsC8) == 0xC8);
	static_assert(offsetof(Character, models148) == 0x148);
	static_assert(offsetof(Character, string258) == 0x258);
	static_assert(sizeof(Character) == 0x270);
	static_assert(sizeof(AimTable) == 0x330);
	static_assert(sizeof(AnimSelectorTable) == 0x58);
	static_assert(sizeof(AnimSelectorTableSet) == 0x18);
	static_assert(sizeof(AnimMappingTableEntry) == 0x18);
	static_assert(sizeof(AnimState) == 0x40);
	static_assert(sizeof(AnimStateTransition) == 0x30);
	static_assert(sizeof(AnimStateMachine) == 0x38);
	static_assert(sizeof(BehaviorState) == 0x30);
	static_assert(sizeof(BehaviorStateMachine) == 0x20);
	static_assert(offsetof(BehaviorTreeNode, stateMachine) == 0x20);
	static_assert(sizeof(BehaviorTreeNode) == 0x48);
	static_assert(sizeof(BehaviorTree) == 0x28);
	static_assert(offsetof(AIType, unknown158) == 0x158);
	static_assert(offsetof(AIType, unknown31C) == 0x31C);
	static_assert(offsetof(AIType, footstepTable) == 0x360);
	static_assert(offsetof(AIType, unknown3C0) == 0x3C0);
	static_assert(offsetof(AIType, characters) == 0x4B8);
	static_assert(offsetof(AIType, characterCount) == 0x4F8);
	static_assert(offsetof(AIType, animMappingTables) == 0x520);
	static_assert(offsetof(AIType, unknown588) == 0x588);
	static_assert(offsetof(AIType, unknown78C) == 0x78C);
	static_assert(offsetof(AIType, unknown828) == 0x828);
	static_assert(sizeof(AIType) == 0x930);
	static_assert(sizeof(CosmeticVariant) == 0xE0);
	static_assert(sizeof(AttachmentCosmeticVariant) == 0x18);
	static_assert(sizeof(NavMeshData) == 0x68);
	static_assert(sizeof(hkcdStaticTreeStorage6) == 0x30);
	static_assert(sizeof(hkaiNavMesh) == 0xB0);
	static_assert(sizeof(hkaiDirectedGraphExplicitCost) == 0x78);
	static_assert(offsetof(hkaiNavMeshGenerationSettings, simplificationSettings) == 0x150);
	static_assert(offsetof(hkaiNavMeshGenerationSettings, overrideSettings) == 0x208);
	static_assert(sizeof(hkaiNavMeshGenerationSettings) == 0x220);
	static_assert(offsetof(hkaiNavVolumeGenerationSettings, chunkDomainCallback) == 0x70);
	static_assert(offsetof(hkaiNavVolumeGenerationSettings, minRegionVolume) == 0xA4);
	static_assert(sizeof(hkaiNavVolumeGenerationSettings) == 0x110);
	static_assert(sizeof(hkaiNavVolumeCell) == 0x18);
	static_assert(sizeof(hkaiNavVolume) == 0xC0);
	static_assert(sizeof(NavVolume) == 0x48);
	static_assert(sizeof(SharedWeaponSounds) == 0xF0);
	static_assert(sizeof(ComPrimaryLight) == 0x234);
	static_assert(sizeof(ComLightTriggerData) == 0x14);
	static_assert(sizeof(ComProbeTriggerData) == 0x1C);
	static_assert(sizeof(ComWorldVolumeSet) == 0x50);
	static_assert(offsetof(ComWorld, umbraGates) == 0x80);
	static_assert(sizeof(ComWorld) == 0x88);
	static_assert(offsetof(PathNodeConstant, linkCount) == 0x50);
	static_assert(sizeof(PathNodeConstant) == 0x78);
	static_assert(sizeof(PathNode) == 0xE0);
	static_assert(sizeof(PathNodeTree) == 0x18);
	static_assert(sizeof(PathData) == 0x48);
	static_assert(sizeof(GameWorld) == 0x50);
	static_assert(sizeof(StreamWrappedBuffer) == 0x40);
	static_assert(sizeof(GfxShadowTreeBuffer) == 0x38);
	static_assert(offsetof(GfxStreamedShadowTreeBuffer, mipCount) == 0x54);
	static_assert(offsetof(GfxStreamedShadowTreeBuffer, fallback) == 0x88);
	static_assert(sizeof(GfxStreamedShadowTreeBuffer) == 0x90);
	static_assert(sizeof(GfxExposureProbe) == 0x50);
	static_assert(sizeof(GfxExposureProbeBlend) == 0x50);
	static_assert(sizeof(GfxMinMaxTree) == 0x30);
	static_assert(sizeof(GfxReflectionProbe) == 0x148);
	static_assert(sizeof(GfxConfig_ProbeBlend) == 0x25C);
	static_assert(offsetof(GfxSunVolume, multiResSST) == 0x420);
	static_assert(offsetof(GfxSunVolume, reflectionProbes) == 0x6B0);
	static_assert(offsetof(GfxSunVolume, exposureGrid) == 0x830);
	static_assert(sizeof(GfxSunVolume) == 0x11B8);
	static_assert(sizeof(GfxOutdoorVolume) == 0x1A8);
	static_assert(sizeof(GfxWeatherGrimeVolume) == 0x78);
	static_assert(sizeof(GfxStreamingAabbTree) == 0x30);
	static_assert(sizeof(GfxLightCorona) == 0x20);
	static_assert(sizeof(GfxExposureVolume) == 0x6C);
	static_assert(sizeof(GfxWorldFogVolume) == 0x270);
	static_assert(sizeof(GfxWorldFogModifierVolume) == 0x30);
	static_assert(sizeof(GfxLutVolume) == 0x3C);
	static_assert(sizeof(GfxBloomVolume) == 0x1D0);
	static_assert(sizeof(GfxGenericVolume) == 0xC);
	static_assert(sizeof(GfxConfig_LightAttenuationVolume) == 0x90);
	static_assert(sizeof(cplane_t) == 0x14);
	static_assert(sizeof(GfxAabbTree) == 0x30);
	static_assert(sizeof(GfxCell) == 0x38);
	static_assert(offsetof(GfxPortal, cell) == 0x30);
	static_assert(offsetof(GfxPortal, vertexCount) == 0x40);
	static_assert(sizeof(GfxPortal) == 0x78);
	static_assert(sizeof(GfxWorldDraw) == 0x58);
	static_assert(sizeof(GfxBrushModel) == 0x40);
	static_assert(sizeof(MaterialMemory) == 0x10);
	static_assert(offsetof(GfxWorldDpvsStatic, sortedSurfIndex) == 0x110);
	static_assert(offsetof(GfxWorldDpvsStatic, surfaceCastsSunShadow) == 0x150);
	static_assert(sizeof(GfxWorldDpvsStatic) == 0x180);
	static_assert(offsetof(GfxSurface, material) == 0x48);
	static_assert(sizeof(GfxSurface) == 0x60);
	static_assert(offsetof(GfxStaticModelDrawInst, model) == 0x58);
	static_assert(offsetof(GfxStaticModelDrawInst, targetname) == 0x6C);
	static_assert(offsetof(GfxStaticModelDrawInst, posedBones) == 0x78);
	static_assert(offsetof(GfxStaticModelDrawInst, numPosedBones) == 0x80);
	static_assert(sizeof(GfxStaticModelDrawInst) == 0x98);
	static_assert(sizeof(GfxStaticModelBone) == 0x40);
	static_assert(sizeof(GfxWorldDpvsDynamic) == 0xA8);
	static_assert(sizeof(Occluder) == 0x44);
	static_assert(sizeof(GfxUmbraTome) == 0x28);
	static_assert(sizeof(SiegeAutoPlay) == 0x14);
	static_assert(sizeof(GfxCameraLens) == 0x54);
	static_assert(sizeof(GfxLitFogVolume) == 0x168);
	static_assert(offsetof(GfxVolumeDecal, material) == 0x98);
	static_assert(offsetof(GfxVolumeDecal, targetName) == 0xAC);
	static_assert(sizeof(GfxVolumeDecal) == 0xB8);
	static_assert(sizeof(GfxInteractiveWaveWaterData) == 0x88);
	static_assert(sizeof(GfxInteractiveWaveWater) == 0xC0);
	static_assert(sizeof(GfxSiegeAnimCompressed) == 0x40);
	static_assert(sizeof(GfxSiegeAnimUncompressed) == 0x88);
	static_assert(sizeof(SAnim) == 0x70);
	static_assert(offsetof(GfxWorld, streamInfo) == 0x20);
	static_assert(offsetof(GfxWorld, coronas) == 0xE0);
	static_assert(offsetof(GfxWorld, dpvsPlanes) == 0x228);
	static_assert(offsetof(GfxWorld, dpvs) == 0x2F8);
	static_assert(offsetof(GfxWorld, dpvsDyn) == 0x478);
	static_assert(offsetof(GfxWorld, siegeAnims) == 0x580);
	static_assert(offsetof(GfxWorld, water) == 0x5E0);
	static_assert(offsetof(GfxWorld, vbloom) == 0x1640);
	static_assert(offsetof(GfxWorld, fallbackBloomVolumes) == 0x1B68);
	static_assert(offsetof(GfxWorld, vcolor) == 0x1BB0);
	static_assert(offsetof(GfxWorld, unknown2038) == 0x2038);
	static_assert(sizeof(GfxWorld) == 0x2040);
	static_assert(sizeof(cLeafBrushNode_s) == 0x18);
	static_assert(sizeof(cbrush_t) == 0x70);
	static_assert(sizeof(cbrushside_t) == 0x10);
	static_assert(sizeof(ClipMaterial) == 0x10);
	static_assert(sizeof(cNode_t) == 0x10);
	static_assert(sizeof(cLeaf_s) == 0x38);
	static_assert(sizeof(CollisionPartition) == 0x10);
	static_assert(sizeof(CollisionAabbTree) == 0x20);
	static_assert(offsetof(ClipInfo, brushes) == 0x78);
	static_assert(sizeof(ClipInfo) == 0x90);
	static_assert(sizeof(cStaticModel_s) == 0x70);
	static_assert(sizeof(cmodel_t) == 0x60);
	static_assert(offsetof(DynEntityDef, physPreset) == 0x70);
	static_assert(sizeof(DynEntityDef) == 0x98);
	static_assert(sizeof(DynEntityPose) == 0x68);
	static_assert(sizeof(DynEntityClient) == 0x88);
	static_assert(sizeof(DynEntityServer) == 0x8);
	static_assert(sizeof(DynEntityColl) == 0x20);
	static_assert(sizeof(PhysConstraint) == 0xD0);
	static_assert(sizeof(rope_t) == 0xED0);
	static_assert(offsetof(clipMap_t, pInfo) == 0xA0);
	static_assert(offsetof(clipMap_t, triEdgeIsWalkable) == 0xF8);
	static_assert(offsetof(clipMap_t, visibility) == 0x138);
	static_assert(offsetof(clipMap_t, mapEnts) == 0x148);
	static_assert(offsetof(clipMap_t, box_model) == 0x158);
	static_assert(offsetof(clipMap_t, dynEntCount) == 0x1BA);
	static_assert(offsetof(clipMap_t, dynEntDefList) == 0x1C8);
	static_assert(offsetof(clipMap_t, dynEntCollList) == 0x208);
	static_assert(offsetof(clipMap_t, constraints) == 0x230);
	static_assert(offsetof(clipMap_t, miscModelTargetnameGroups) == 0x248);
	static_assert(sizeof(clipMap_t) == 0x2D0);
	static_assert(sizeof(TagFxEntry) == 0x70);
	static_assert(sizeof(TagFxSet) == 0x18);
	static_assert(sizeof(WeaponAttachment) == 0x220);
	static_assert(sizeof(AttachmentUniqueCosmetic) == 0xF0);
	static_assert(sizeof(WeaponAttachmentUnique) == 0x840);
	static_assert(sizeof(WeaponDef) == 0x15F0);
	static_assert(sizeof(WeaponVariantDef) == 0x300);
	static_assert(sizeof(XAsset) == 0x10);
	static_assert(sizeof(XAssetList) == 0x30);
}
