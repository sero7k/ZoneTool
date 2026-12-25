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

	struct BGCacheInfo
	{
		std::uint8_t data[0x84];
	};

	struct BGCache
	{
		const char* name;
		BGCacheInfo* defs;
		std::int32_t defCount;
	};

	using scr_string_t = std::uint32_t;

	enum SndAliasFlags : std::uint32_t
	{
		SND_ALIAS_LOOPING = 1 << 0,
		SND_ALIAS_3D = 1 << 1,
		SND_ALIAS_DISTANCE_LPF = 1 << 4,
	};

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
		scr_string_t unknown34;
		std::uint32_t assetId;
		char unknown3C[4];
		const char* assetFileName;
		char unknown48[8];
		const char* unknown50;
		char unknown58[8];
		const char* unknown60;
		std::uint32_t flags;
		std::uint32_t curveFlags; // 6 bits each: dry max at 2, wet max, dry min, wet min
		std::uint32_t unknown70;
		std::uint32_t contexts[4][2]; // type and value
		char unknown94[8];
		float reverbSend;
		float centerSend;
		float volMin;
		float volMax;
		float envelopPercentage;
		char unknownB0[4];
		std::uint16_t pitchMin;
		std::uint16_t pitchMax;
		std::uint16_t distMin;
		std::uint16_t distMaxDry;
		std::uint16_t distMaxWet;
		std::uint16_t envelopMin;
		std::uint16_t envelopMax;
		std::uint16_t lpfDistMin;
		std::uint16_t lpfDistMax;
		std::uint16_t fadeIn;
		std::uint16_t fadeOut;
		char unknownCA[4];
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

	struct SndAliasList
	{
		const char* name;
		char unknown8[8];
		SndAlias* head;
		std::int32_t count;
		char unknown1C[0xC];
	};

	struct SndReverbEarly // sub_14226A910
	{
		float preDelay;
		float lowPass;
		float diffusion;
		float feedback;
		float delay;
		float gain;
	};

	struct SndReverbLate // sub_14226B4F0
	{
		float lowPass;
		float diffusion;
		float gain;
		float width;
		float highPass;
		float decay;
		float modulation;
		float delay;
	};

	struct SndReverb
	{
		char name[64];
		std::uint32_t id;
		float gain;
		SndReverbEarly early;
		SndReverbLate nearField;
		SndReverbLate farField;
	};

	struct SndBankUnknown50
	{
		char unknown0[0x60];
		std::uint8_t* unknown60;
		std::uint8_t* unknown68;
		char unknown70[0x18];
	};

	struct SndAmbientRoom
	{
		char name[64];
		std::uint32_t id;
		std::uint32_t isDefault;
		std::uint32_t reverbId;
		char reverbName[64];
		char unknown8C[0x88];
		float dryLevel;
		float wetLevel;
		std::uint32_t loopId;
		char duckName[64];
		std::uint32_t duckId;
		std::uint32_t contexts[4][2];
	};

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
		std::int32_t ambientRoomCount;
		SndAmbientRoom* ambientRooms;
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
		CAMERA_REGION_NOT_DRAWN = 0x11,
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

	enum MaterialGameFlags : uint32_t
	{
		MATERIAL_GAMEFLAG_CASTS_SHADOW = 0x40,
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

	enum MaterialTechniqueSlot : uint
	{
		TECHNIQUE_GBUFFER = 3,
		TECHNIQUE_LIT = 6,
	};

	enum MaterialTechniqueSetFlags : uint
	{
		TECHSET_FLAG_DEFERRED = 0x2,
		TECHSET_FLAG_DECAL = 0x8,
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

	enum MaterialTextureUsage
	{
		MATERIAL_TEXTURE_NORMAL = 0x2,
		MATERIAL_TEXTURE_OCCLUSION = 0x4,
		MATERIAL_TEXTURE_GLOSS = 0x8,
		MATERIAL_TEXTURE_CAMO_MASK = 0x40,
		MATERIAL_TEXTURE_CAMO_DETAIL = 0x800,
		MATERIAL_TEXTURE_CAMO_BASE_NORMAL = 0x1000,
		MATERIAL_TEXTURE_CAMO_BASE_OCCLUSION = 0x2000,
		MATERIAL_TEXTURE_CAMO_BASE_GLOSS = 0x4000,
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

	enum PhysGeomType : int
	{
		PHYS_GEOM_BRUSH = 2,
		PHYS_GEOM_CYLINDER = 3,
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

	enum PhysPresetFlags
	{
		PHYSPRESET_DEFAULT = 0x1,
	};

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

		XSURFACE_FLAG_STREAMED = 0x20,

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

	enum LensflareScaleType : std::uint32_t
	{
		LENSFLARE_SCREEN_SCALE = 0,
		LENSFLARE_WORLD_SCALE = 1,
	};

	enum FxElemDefFlags : std::uint32_t
	{
		FX_ELEM_SPAWN_RELATIVE_TO_EFFECT = 0x2,
		FX_ELEM_SPAWN_FRUSTUM_CULL = 0x4,
		FX_ELEM_RUNNER_USES_RAND_ROT = 0x8,
		FX_ELEM_SPAWN_OFFSET_SPHERE = 0x10,
		FX_ELEM_SPAWN_OFFSET_CYLINDER = 0x20,
		FX_ELEM_SPAWN_OFFSET_MASK = 0x30,
		FX_ELEM_RUN_RELATIVE_TO_SPAWN = 0x40,
		FX_ELEM_RUN_RELATIVE_TO_EFFECT = 0x80,
		FX_ELEM_RUN_RELATIVE_TO_OFFSET = 0xC0,
		FX_ELEM_RUN_RELATIVE_TO_CAMERA = 0x100,
		FX_ELEM_RUN_MASK = 0x1C0,
		FX_ELEM_USE_COLLISION = 0x200,
		FX_ELEM_DIE_ON_TOUCH = 0x400,
		FX_ELEM_DRAW_PAST_FOG = 0x800,
		FX_ELEM_DRAW_WITH_VIEWMODEL = 0x1000,
		FX_ELEM_BLOCK_SIGHT = 0x2000,
		FX_ELEM_USE_ITEM_CLIP = 0x4000,
		FX_ELEM_USE_OCCLUSION_QUERY = 0x8000,
		FX_ELEM_INHERIT_EFFECT_MOVEMENT = 0x10000,
		FX_ELEM_USE_ATTRACTOR = 0x40000,
		FX_ELEM_USE_ROTATION_AXIS = 0x800000,
		FX_ELEM_HAS_VELOCITY_GRAPH_LOCAL = 0x1000000,
		FX_ELEM_HAS_VELOCITY_GRAPH_WORLD = 0x2000000,
		FX_ELEM_HAS_GRAVITY = 0x4000000,
		FX_ELEM_USE_MODEL_PHYSICS = 0x8000000,
		FX_ELEM_NONUNIFORM_SCALE = 0x10000000,
	};

	enum FxElemAtlasBehavior : std::uint8_t
	{
		FX_ATLAS_START_RANDOM = 0x1,
		FX_ATLAS_START_INDEXED = 0x2,
		FX_ATLAS_START_RANGE = 0x3,
		FX_ATLAS_START_MASK = 0x3,
		FX_ATLAS_PLAY_OVER_LIFE = 0x4,
		FX_ATLAS_LOOP_ONLY_N_TIMES = 0x8,
		FX_ATLAS_BLEND_FRAMES = 0x10,
		FX_ATLAS_REVERSE = 0x20,
		FX_ATLAS_ENABLED = 0x80,
	};

	enum FxElemExtraFlags : std::int32_t
	{
		FX_ELEM_DRAW_FOR_FRIENDS = 0x8, // 0x1414B85D0
		FX_ELEM_DRAW_FOR_ENEMIES = 0x10,
		FX_ELEM_UNDERWATER = 0x40, // 0x141510F60
		FX_ELEM_ABOVE_WATER = 0x80,
		FX_ELEM_EMIT_BY_DENSITY = 0x800, // 0x141507790
		FX_ELEM_ATTACHED_BY_DENSITY = 0x1000, // 0x14150FD70
		FX_ELEM_LENSFLARE_OCCLUDED_BY_GEOMETRY = 0x2000,
		FX_ELEM_LENSFLARE_OCCLUDED_BY_PARTICLES = 0x4000,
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
		char unknownC[0x9C];
		LensflareScaleType scaleType;
		LensflareGradient scaleGradient;
		float scaleX;
		char unknownE4[0xC];
		float scaleY;
		char unknownF4[0xC];
		LensflareGradient colorGradient;
		char unknown134[0x10];
		float color[3];
		LensflareDistanceRamp distanceRamps[2];
		float distanceScale;
		float distanceBias;
		float distancePower;
		char unknown16C[0x3C];
		GfxDynamicBuffer buffer;
		GfxImage* image;
		float colorIntensity;
		float grimeIntensity;
	};

	struct NewLensflareDef
	{
		const char* name;
		NewLensflareElement* elements;
		std::uint8_t* unknown10;
		std::uint8_t* unknown18;
		GfxDynamicBuffer buffer20;
		GfxDynamicBuffer buffer58;
		std::uint16_t elementCount;
		std::uint16_t unknown18Count;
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
		float pos[2];
		float normal[2];
		float texCoord;
	};

	struct FxTrailDef
	{
		int scrollTimeMsec;
		int repeatDist;
		int splitDist;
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
		char unknown8[0x88];
	};

	struct RumbleInfo
	{
		const char* name;
		char unknown8[8];
		RumbleGraph* unknown10;
		RumbleGraph* unknown18;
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

	union FxElemVisuals
	{
		const void* anonymous;
		Material* material;
		XModel* model;
		FxEffectDefRef effectDef;
		FxElemSound soundName;
		LightDescription* lightDescription;
		GfxLightDef* lightDef;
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

	struct FxElemVec3Range
	{
		float base[3];
		float amplitude[3];
	};

	struct FxElemVelStateInFrame
	{
		FxElemVec3Range velocity;
		FxElemVec3Range totalDelta;
	};

	struct FxElemVelStateSample
	{
		FxElemVelStateInFrame local;
		FxElemVelStateInFrame world;
	};

	struct FxElemVisualState
	{
		std::uint8_t color[4];
		float rotationDelta;
		float rotationTotal;
		float size[2];
		float scale;
		float intensity;
		float lightRadius;
		float lightFov;
		float childScale; // 0x1414FFE50
	};

	struct FxElemVisStateSample
	{
		FxElemVisualState base;
		FxElemVisualState amplitude;
	};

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
		FxFloatRange* inheritSamples;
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

	struct ScriptBundle
	{
		const char* name;
		scr_string_t type;
		char unknownC[4];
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
		char unknown8[4];
		float halfThickness;
		char unknown10[0x18];
		Material* material;
		Material* materialCracked;
		Material* materialShard;
		const char* crackSound;
		const char* shatterSound;
		const char* string50;
		FxEffectDef* fx58;
		FxEffectDef* fx60;
	};

	struct Glass
	{
		GlassDef* def;
		char unknown8[8];
		float origin[3];
		float angles[3];
		float mins[3];
		float maxs[3];
		char unknown40;
		std::uint8_t vertCount;
		char unknown42[6];
		float (*verts)[2];
		float axis[3][3];
		float center[3];
		float texCoordScale;
		char unknown84[4];
	};

	struct Glasses
	{
		const char* name;
		std::uint32_t glassCount;
		char unknownC[4];
		Glass* glasses;
		std::uint8_t* unknown18;
		std::uint32_t unknown18Size;
		char unknown24[4];
		std::uint8_t* unknown28;
		std::uint32_t unknown28Size;
		char unknown34[0x24];
	};

	enum DestructibleStageFlags : std::uint32_t
	{
		DESTRUCTIBLE_STAGE_WAITS_FOR_PARENT = 0x4, // 0x142375DB8
	};

	struct DestructibleStage
	{
		scr_string_t bones[5];
		float breakHealth; // of the piece health
		float maxTime;
		std::uint32_t flags;
		FxEffectDef* fx20;
		scr_string_t unknown28;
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
		std::uint8_t parent; // 255: none
		char unknown349[3];
		float parentDamagePercent;
		float bulletDamageScale;
		float explosiveDamageScale;
		float meleeDamageScale;
		float impactDamageScale;
		char unknown360[8];
		PhysConstraints* physConstraints;
		int health;
		char unknown374[4];
		const char* string378;
		FxEffectDef* fx380;
		const char* string388;
		scr_string_t unknown390;
		char unknown394[0x34];
	};

	struct DestructibleDef
	{
		const char* name;
		XModel* model8;
		XModel* model10;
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
		XModel* modelAds;
		const char* tag;
		float offset[3];
		float angles[3];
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







	struct PathNodeConstant
	{
		char unknown0[0x10];
		scr_string_t unknown10[5];
		char unknown24[0x2C];
		std::uint16_t linkCount;
		char unknown52[6];
		char* links;
		char unknown60[0x18];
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

	enum DynEntityFlags
	{
		DYNENT_FLAG_PHYSICS = 0x20,
		DYNENT_FLAG_DESTRUCTIBLE = 0x40,
	};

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
	enum weapType_t : std::int32_t
	{
		WEAPTYPE_BULLET = 0,
		WEAPTYPE_GRENADE = 1,
		WEAPTYPE_PROJECTILE = 2,
	};

	enum weapClass_t : std::int32_t
	{
		WEAPCLASS_RIFLE = 0,
		WEAPCLASS_MG = 1,
		WEAPCLASS_SMG = 2,
		WEAPCLASS_SPREAD = 3,
		WEAPCLASS_PISTOL = 4,
		WEAPCLASS_GRENADE = 5,
		WEAPCLASS_ROCKETLAUNCHER = 6,
		WEAPCLASS_PISTOL_SPREAD = 13,
	};

	enum playerAnimType_t : std::int32_t
	{
		PLAYERANIMTYPE_SNIPER = 15,
	};

	enum ImpactType : std::int32_t
	{
		IMPACT_TYPE_NONE = 0,
		IMPACT_TYPE_BULLET_SMALL = 1,
		IMPACT_TYPE_BULLET_LARGE = 2,
		IMPACT_TYPE_BULLET_AP = 3,
		IMPACT_TYPE_BULLET_EXPLODE = 4,
		IMPACT_TYPE_SHOTGUN = 5,
		IMPACT_TYPE_GRENADE_BOUNCE = 6,
		IMPACT_TYPE_GRENADE_EXPLODE = 7,
		IMPACT_TYPE_RIFLE_GRENADE = 8,
		IMPACT_TYPE_ROCKET_EXPLODE = 9,
		IMPACT_TYPE_ROCKET_EXPLODE_XTREME = 10,
		IMPACT_TYPE_PROJECTILE_DUD = 11,
		IMPACT_TYPE_MORTAR_SHELL = 12,
		IMPACT_TYPE_TANK_SHELL = 13,
		IMPACT_TYPE_BOLT = 14,
		IMPACT_TYPE_BLADE = 15,
	};

	enum weapFireType_t : std::int32_t
	{
		WEAPON_FIRETYPE_FULLAUTO = 0,
		WEAPON_FIRETYPE_SINGLESHOT = 1,
		WEAPON_FIRETYPE_BURSTFIRE = 2,
		WEAPON_FIRETYPE_AUTOBURSTFIRE = 3,
	};

	enum weapAnimFiles_t : std::int32_t
	{
		WEAP_ANIM_IDLE = 1,
		WEAP_ANIM_EMPTY_IDLE = 2,
		WEAP_ANIM_FIRE = 4,
		WEAP_ANIM_HOLD_FIRE = 7,
		WEAP_ANIM_LASTSHOT = 10,
		WEAP_ANIM_RECHAMBER = 11,
		WEAP_ANIM_MELEE_SWIPE = 12,
		WEAP_ANIM_MELEE_MISS = 13,
		WEAP_ANIM_MELEE_FATAL = 21,
		WEAP_ANIM_RELOAD = 40,
		WEAP_ANIM_RELOAD_EMPTY = 41,
		WEAP_ANIM_RELOAD_START = 42,
		WEAP_ANIM_RELOAD_END = 43,
		WEAP_ANIM_RAISE = 50,
		WEAP_ANIM_FIRST_RAISE = 51,
		WEAP_ANIM_DROP = 52,
		WEAP_ANIM_ALT_RAISE = 53,
		WEAP_ANIM_ALT_DROP = 54,
		WEAP_ANIM_QUICK_RAISE = 57,
		WEAP_ANIM_QUICK_DROP = 58,
		WEAP_ANIM_EMPTY_RAISE = 59,
		WEAP_ANIM_EMPTY_DROP = 60,
		WEAP_ANIM_SPRINT_IN = 72,
		WEAP_ANIM_SPRINT_LOOP = 73,
		WEAP_ANIM_SPRINT_OUT = 74,
		WEAP_ANIM_MANTLE_WALL_IN = 96,
		WEAP_ANIM_MANTLE_WALL_IN_LOW = 98,
		WEAP_ANIM_MANTLE_OVER = 100,
		WEAP_ANIM_DETONATE = 103,
		WEAP_ANIM_ADS_FIRE = 104,
		WEAP_ANIM_ADS_LASTSHOT = 106,
		WEAP_ANIM_ADS_RECHAMBER = 108,
		WEAP_ANIM_ADS_UP = 173,
		WEAP_ANIM_ADS_DOWN = 174,
		WEAP_ANIM_JUMP = 177,
		WEAP_ANIM_JUMP_LAND = 179,
		WEAP_ANIM_WALK = 183,
		NUM_WEAP_ANIMS = 197,
	};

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
		const char* displayName;
		int attachmentIndex;
		int attachmentType;
		char unknown18[0x1C];
		bool silenced;
		bool dualMag;
		bool laserSight;
		bool infrared;
		char unknown38[0x4];
		float damageRangeScale;
		float damageScale[6];
		float damageRangeScales[6];
		char unknown70[0x30];
		float aimAssistRangeScale;
		float aimAssistRangeAdsScale;
		char unknownA8[0x8];
		float adsTurnRateScalar;
		char unknownB4[0x10];
		float adsFocalLength1;
		float adsFStop1;
		float adsFocalLength2;
		float adsFStop2;
		float adsFocalLength3;
		float adsFStop3;
		float adsZoomFov1;
		float adsZoomFov2;
		float adsZoomFov3;
		float adsZoomInFrac;
		float adsZoomOutFrac;
		float adsTransInTimeScale;
		float adsTransOutTimeScale;
		float adsRecoilReductionRate;
		float adsRecoilReductionLimit;
		float adsViewKickCenterSpeedScale;
		float adsIdleAmountScale;
		char unknown108[0x18];
		int swayOverride;
		float swayMaxAngle;
		float swayLerpSpeed;
		float swayPitchScale;
		float swayYawScale;
		float swayHorizScale;
		float swayVertScale;
		int adsSwayOverride;
		float adsSwayMaxAngle;
		float adsSwayLerpSpeed;
		float adsSwayTransitionSpeed;
		float adsSwayPitchScale;
		float adsSwayYawScale;
		float adsSwayHorizScale;
		float adsSwayVertScale;
		float adsMoveSpeedScale;
		float adsFiringSpeedScale;
		char unknown164[0x8];
		float hipSpreadMinScale;
		float hipSpreadMaxScale;
		char unknown174[0x14];
		float fireTimeScale;
		float burstDelayTimeScale;
		float reloadTimeScale;
		float reloadEmptyTimeScale;
		float reloadAddTimeScale;
		float reloadEmptyAddTimeScale;
		float reloadQuickTimeScale;
		float reloadQuickEmptyTimeScale;
		float reloadQuickAddTimeScale;
		float reloadQuickEmptyAddTimeScale;
		int perks[3];
		char unknown1BC[0x4];
		float clipSizeScale;
		char unknown1C4[0x14];
		const char* reticleWidget;
		char unknown1E0[0x40];
	};

	struct AttachmentUniqueCosmetic
	{
		int attachmentIndex;
		char unknown4[0x4];
		AttachmentCosmeticVariant* cosmeticVariant;
		CosmeticVariantModel viewModels[2];
		CosmeticVariantModel worldModels[2];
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
		scr_string_t* hideTags;
		AttachmentUniqueCosmetic cosmetics[2];
		XModel** attachViewModel;
		XModel** attachWorldModel;
		const char** attachViewModelTag;
		const char** attachWorldModelTag;
		float attachViewModelOffset[5][3];
		float attachWorldModelOffset[5][3];
		float attachViewModelRotation[5][3];
		float attachWorldModelRotation[5][3];
		WeaponCamo* camo;
		bool disableBaseWeaponAttachment;
		bool disableBaseWeaponClip;
		bool overrideBaseWeaponAttachmentOffsets;
		char unknown363[0x1D];
		GfxImage* image380;
		GfxImage* image388;
		char unknown390[0x28];
		const char** szXAnims;
		char unknown3C0[0x20];
		char* locationDamageMultipliers;
		char unknown3E8[0x38];
		const char* fireSound;
		const char* fireSoundPlayer;
		const char* fireBurstSound;
		const char* fireBurstSoundPlayer;
		const char* loopFireSound;
		const char* loopFireSoundPlayer;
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
		const char* killcamStartFireSound;
		const char* killcamStartFireSoundPlayer;
		const char* crackSound;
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
		FxEffectDef* viewFlashEffect;
		FxEffectDef* worldFlashEffect;
		char unknown538[0x18];
		TracerDef* tracerType;
		TracerDef* enemyTracerType;
		LaserDef* laserType;
		LaserDef* laserTypeWorld;
		char unknown570[0x2D0];
	};

	struct WeaponDef
	{
		const char* szOverlayName;
		XModel* gunModel;
		XModel* viewDamagedModel1;
		XModel* viewDamagedModel2;
		XModel* viewDamagedModel3;
		XModel* frontendModel;
		scr_string_t viewmodelTag;
		scr_string_t persistentViewModelTag1;
		scr_string_t persistentWorldModelTag1;
		scr_string_t stowedModelTag;
		scr_string_t worldModelTagRight;
		scr_string_t worldModelTagLeft;
		char unknown48[0x8];
		XModel* handModel;
		const char* modeName;
		AttachmentCosmeticVariant** attachmentCosmeticVariants;
		playerAnimType_t playerAnimType;
		weapType_t weaponType;
		weapClass_t weaponClass;
		int penetrateType;
		ImpactType impactType;
		int inventoryType;
		weapFireType_t fireType;
		int clipType;
		int barrelType;
		char unknown8C[0x204];
		XCam* cacWeaponXCam;
		XCam* cacAttachmentsXCam;
		XCam* weaponIconXCam;
		char unknown2A8[0x8];
		const char* parentWeaponName;
		int jamFireTime;
		int overheatWeapon;
		float overheatRate;
		float cooldownRate;
		float overheatEndVal;
		bool coolWhileFiring;
		bool fuelTankWeapon;
		char unknown2CE[0x2];
		float tankLifeTime;
		int offhandClass;
		int offhandSlot;
		int stance;
		FxEffectDef* viewFlashEffect;
		FxEffectDef* worldFlashEffect;
		FxEffectDef* barrelCooldownEffect;
		int barrelCooldownMinCount;
		char unknown2FC[0x4];
		FxEffectDef* viewPersistentEffect1;
		TagFxSet* viewPersistentEffectSet;
		FxEffectDef* worldPersistentEffect1;
		TagFxSet* worldPersistentEffectSet;
		TagFxSet* enemyDeathFxSet;
		float viewFlashOffset[3];
		float worldFlashOffset[3];
		char unknown340[0x10];
		SharedWeaponSounds* sharedWeaponSounds;
		const char* projectileSound;
		const char* projectileFireSound;
		const char* pullbackSound;
		const char* pullbackSoundPlayer;
		const char* fireSound;
		const char* fireSoundPlayer;
		const char* fireBurstSound;
		const char* fireBurstSoundPlayer;
		const char* suppressedRapidFireBurstSound;
		const char* suppressedRapidFireBurstSoundPlayer;
		const char* loopFireSound;
		const char* loopFireSoundPlayer;
		const char* loopFireSoundLeft;
		const char* loopFireSoundPlayerLeft;
		const char* loopFireEndSound;
		const char* loopFireEndSoundPlayer;
		const char* suppressedRapidLoopFireSound;
		const char* suppressedRapidLoopFireSoundPlayer;
		const char* startFireSound;
		const char* stopFireSound;
		const char* killcamStartFireSound;
		const char* startFireSoundPlayer;
		const char* stopFireSoundPlayer;
		const char* killcamStartFireSoundPlayer;
		const char* lastShotSound;
		const char* lastShotSoundPlayer;
		const char* emptyFireSound;
		const char* emptyFireSoundPlayer;
		const char* crackSound;
		const char* whizbySound;
		const char* holdFireSound;
		const char* holdFireSoundPlayer;
		const char* chargeShotMaxSound;
		const char* chargeShotMaxSoundPlayer;
		float crackSoundRange;
		float crackSoundAngle;
		float whizbyRange;
		char unknown474[0x5C];
		TagFxSet* tagFXFirstPersonOn;
		TagFxSet* tagFXFirstPersonOnAlt;
		TagFxSet* tagFXFirstPersonLoop;
		TagFxSet* tagFXFirstPersonOff;
		TagFxSet* tagFXThirdPersonOn;
		TagFxSet* tagFXThirdPersonOnAlt;
		TagFxSet* tagFXThirdPersonLoop;
		TagFxSet* tagFXThirdPersonOff;
		GfxImage* gadgetIconAvailable;
		GfxImage* gadgetIconUnavailable;
		GfxImage* gadgetEnemyTypeIcon;
		const char* fireDelayStartSound;
		const char* fireDelayStartSoundPlayer;
		const char* rechamberSound;
		const char* rechamberSoundPlayer;
		const char* reloadSound;
		const char* reloadSoundPlayer;
		const char* reloadEmptySound;
		const char* reloadEmptySoundPlayer;
		const char* reloadStartSound;
		const char* reloadStartSoundPlayer;
		const char* reloadEndSound;
		const char* reloadEndSoundPlayer;
		const char* rotateLoopSound;
		const char* rotateLoopSoundPlayer;
		const char* rotateStopSound;
		const char* rotateStopSoundPlayer;
		const char* deploySound;
		const char* deploySoundPlayer;
		const char* finishDeploySound;
		const char* finishDeploySoundPlayer;
		const char* breakdownSound;
		const char* breakdownSoundPlayer;
		const char* finishBreakdownSound;
		const char* finishBreakdownSoundPlayer;
		const char* detonateSound;
		const char* detonateSoundPlayer;
		const char* overheatSound;
		const char* overheatSoundPlayer;
		const char* adsZoomSound;
		const char* adsZoomOutSound;
		const char* shellCasing;
		const char* shellCasingPlayer;
		const char* lockOnStartSound;
		const char* lockOnFinishSound;
		const char* lockOnLostSound;
		const char* lockOnNeededFireSound;
		const char* weaponSwitchCancelSound;
		const char* standMountedWeapdef;
		const char* crouchMountedWeapdef;
		const char* proneMountedWeapdef;
		char unknown668[0x10];
		FxEffectDef* viewShellEjectEffect;
		FxEffectDef* worldShellEjectEffect;
		FxEffectDef* viewLastShotEjectEffect;
		FxEffectDef* worldLastShotEjectEffect;
		FxEffectDef* viewFireDelayStartEffect;
		FxEffectDef* worldFireDelayStartEffect;
		float viewShellEjectOffset[3];
		float worldShellEjectOffset[3];
		float viewShellEjectRotation[3];
		float worldShellEjectRotation[3];
		GfxImage* reticleCenter;
		GfxImage* reticleSide;
		int reticleCenterSize;
		int reticleSideSize;
		int reticleMinOfs;
		int activeReticleType;
		float standMove[3];
		float standRot[3];
		float duckedOfs[3];
		float duckedMove[3];
		float duckedSprintOfs[3];
		float duckedSprintRot[3];
		char unknown740[0x4];
		float sprintOfs[3];
		float sprintRot[3];
		char unknown75C[0x4];
		float lowReadyOfs[3];
		float lowReadyRot[3];
		float rideOfs[3];
		float rideRot[3];
		float dtpOfs[3];
		float dtpRot[3];
		char unknown7A8[0x4];
		float mantleOfs[3];
		float mantleRot[3];
		float slideOfs[3];
		float slideRot[3];
		char unknown7DC[0x18];
		float duckedRot[3];
		float proneOfs[3];
		float proneMove[3];
		float proneRot[3];
		float strafeMove[3];
		float strafeRot[3];
		float posMoveRate;
		float posProneMoveRate;
		float standMoveMinSpeed;
		float duckedMoveMinSpeed;
		float proneMoveMinSpeed;
		float posRotRate;
		float posProneRotRate;
		float standRotMinSpeed;
		float duckedRotMinSpeed;
		float proneRotMinSpeed;
		char unknown864[0x14];
		XModel* worldModel;
		XModel* worldDamagedModel1;
		XModel* worldDamagedModel2;
		XModel* worldDamagedModel3;
		XModel* stowedModel;
		XModel* worldClipModel;
		XModel* rocketModel;
		XModel* mountedModel;
		XModel* worldGlowingModel;
		char unknown8C0[0x8];
		GfxImage* fireTypeIcon;
		const char* fireTypeString;
		GfxImage* hudIcon;
		int hudIconRatio;
		char unknown8E4[0x4];
		GfxImage* ammoCounterIcon;
		int ammoCounterIconRatio;
		int ammoCounterClip;
		int startAmmo;
		int maxAmmo;
		int shotCount;
		char unknown904[0x4];
		const char* sharedAmmoCapName;
		char unknown910[0x4];
		int sharedAmmoCap;
		bool unlimitedAmmo;
		bool ammoCountClipRelative;
		char unknown91A[0xE];
		int damage[6];
		float maxDamageRange[6];
		char unknown958[0x30];
		int minPlayerDamage;
		int damageDuration;
		int damageInterval;
		int playerDamage;
		char unknown998[0x8];
		int meleeDamage;
		char unknown9A4[0x10];
		scr_string_t explosionTag;
		int fireDelay;
		int meleeDelay;
		char unknown9C0[0xC];
		int meleeChargeDelay;
		char unknown9D0[0x4];
		int detonateDelay;
		char unknown9D8[0x4];
		int spinUpTime;
		int spinDownTime;
		float spinRate;
		const char* spinLoopSound;
		const char* spinLoopSoundPlayer;
		const char* startSpinSound;
		const char* startSpinSoundPlayer;
		const char* stopSpinSound;
		const char* stopSpinSoundPlayer;
		bool applySpinPitch;
		char unknownA19[0x3];
		int fireTime;
		int lastFireTime;
		int rechamberTime;
		int rechamberBoltTime;
		char unknownA2C[0x4];
		int holdFireTime;
		char unknownA34[0x18];
		int detonateTime;
		int meleeTime;
		char unknownA54[0x4];
		int burstFireDelay;
		char unknownA5C[0x14];
		int meleeChargeTime;
		char unknownA74[0x54];
		int reloadShowRocketTime;
		char unknownACC[0x4];
		int reloadAddTime;
		int reloadEmptyAddTime;
		int reloadQuickAddTime;
		int reloadQuickEmptyAddTime;
		char unknownAE0[0x10];
		int reloadStartTime;
		int reloadStartAddTime;
		int reloadEndTime;
		int dropTime;
		int raiseTime;
		int altDropTime;
		char unknownB08[0x4];
		int quickDropTime;
		int quickRaiseTime;
		int firstRaiseTime;
		int emptyRaiseTime;
		int emptyDropTime;
		char unknownB20[0xC];
		int sprintInTime;
		int sprintLoopTime;
		int sprintOutTime;
		char unknownB38[0x14];
		int lowReadyInTime;
		int lowReadyLoopTime;
		int lowReadyOutTime;
		int contFireInTime;
		int contFireLoopTime;
		int contFireOutTime;
		char unknownB64[0xC];
		int crawlInTime;
		int crawlForwardTime;
		int crawlBackTime;
		int crawlRightTime;
		int crawlLeftTime;
		int crawlOutFireTime;
		int crawlOutTime;
		int slideInTime;
		char unknownB90[0x90];
		int deployTime;
		int breakdownTime;
		int fuseTime;
		int aiFuseTime;
		float lockOnRadius;
		char unknownC34[0x4];
		float lockOnSpeed;
		bool requireLockonToFire;
		bool noAdsWhenMagEmpty;
		bool avoidDropCleanup;
		char unknownC3F[0x39];
		const char* reticleWidget;
		GfxImage* reticleSeekingLockOn;
		GfxImage* reticleLockOn;
		char unknownC90[0x28];
		const char* luigiLockOnWidget;
		const char* lockonSeekerSearchSound;
		char unknownCC8[0x8];
		const char* lockonSeekerLockedSound;
		char unknownCD8[0x8];
		const char* lockonTargetLockedSound;
		char unknownCE8[0x8];
		const char* lockonTargetFiredOnSound;
		char unknownCF8[0x20];
		GfxImage* reticleGrapple;
		scr_string_t grappleStartTag;
		char unknownD24[0xC];
		int stackFire;
		float stackFireSpread;
		float stackFireAccuracyDecay;
		char unknownD3C[0x4];
		const char* stackSound;
		char unknownD48[0x10];
		float autoAimRange;
		float aimAssistRange;
		char unknownD60[0xC];
		bool mountableWeapon;
		char unknownD6D[0xF];
		float aimPadding;
		float enemyCrosshairRange;
		bool crosshairColorChange;
		char unknownD85[0x3];
		float moveSpeedScale;
		float adsMoveSpeedScale;
		char unknownD90[0x18];
		float sprintDurationScale;
		char unknownDAC[0x4];
		int adsOverlayReticle;
		int adsOverlayInterface;
		float adsOverlayWidth;
		float adsOverlayHeight;
		float adsBobFactor;
		float adsViewBobMult;
		bool holdBreathToSteady;
		char unknownDC9[0x3];
		float hipSpreadStandMin;
		float hipSpreadDuckedMin;
		float hipSpreadProneMin;
		float hipSpreadSlideMin;
		float hipSpreadMax;
		float hipSpreadDuckedMax;
		float hipSpreadProneMax;
		float hipSpreadSlideMax;
		float hipSpreadDecayRate;
		float hipSpreadFireAdd;
		float hipSpreadTurnAdd;
		float hipSpreadMoveAdd;
		float hipSpreadSprintAdd;
		float hipSpreadDuckedDecay;
		float hipSpreadProneDecay;
		float hipSpreadSlideDecay;
		float hipReticleSidePos;
		float adsIdleAmount;
		float hipIdleAmount;
		float adsIdleSpeed;
		float hipIdleSpeed;
		char unknownE20[0x4];
		float idleCrouchFactor;
		float idleProneFactor;
		float gunMaxPitch;
		float gunMaxYaw;
		float swayMaxAngle;
		float swayLerpSpeed;
		float swayPitchScale;
		float swayYawScale;
		float swayHorizScale;
		float swayVertScale;
		float swayShellShockScale;
		float adsSwayMaxAngle;
		float adsSwayLerpSpeed;
		char unknownE58[0x4];
		float adsSwayPitchScale;
		float adsSwayYawScale;
		bool sharedAmmo;
		bool rifleBullet;
		bool armorPiercing;
		bool airburstWeapon;
		bool boltAction;
		bool useAltTagFlash;
		bool useAntiLagRewind;
		bool isCarriedKillstreakWeapon;
		bool aimDownSight;
		char unknownE6D[0x1];
		bool rechamberWhileAds;
		bool reloadWhileAds;
		float adsViewErrorMin;
		float adsViewErrorMax;
		bool cookOffHold;
		char unknownE79[0x7];
		bool clipOnly;
		bool canUseInVehicle;
		char unknownE82[0x3];
		bool noDropsOrRaises;
		char unknownE86[0x2];
		bool cancelAutoHolsterWhenEmpty;
		bool suppressAmmoReserveDisplay;
		bool laserSight;
		bool hideThirdPerson;
		bool dualWield;
		bool explodeOnGround;
		bool throwBack;
		char unknownE8F[0x2];
		bool retrievable;
		bool dieOnRespawn;
		bool noThirdPersonDropsOrRaises;
		bool continuousFire;
		bool noPing;
		bool forceBounce;
		char unknownE97[0x1];
		bool useDroppedModelAsStowed;
		bool noQuickDropWhenEmpty;
		bool keepCrosshairWhenADS;
		bool altWeaponAdsOnly;
		bool altWeaponDisableSwitching;
		char unknownE9D[0x5B];
		int burstCount;
		char unknownEFC[0xC];
		GfxImage* killIcon;
		int killIconRatio;
		bool flipKillIcon;
		char unknownF15[0x3];
		GfxImage* impactKillIcon;
		GfxImage* indicatorIcon;
		int indicatorIconRatio;
		char unknownF2C[0x4];
		Objective* weaponHeadObjective;
		Objective* crateObjective;
		char unknownF40[0x4];
		bool noPartialReload;
		bool segmentedReload;
		bool noADSAutoReload;
		char unknownF47[0x1];
		int reloadAmmoAdd;
		int reloadStartAdd;
		const char* grenadeWeapon;
		const char* DualWieldWeapon;
		char unknownF60[0x8];
		int dropAmmoMin;
		int dropAmmoMax;
		int dropClipAmmoMin;
		int dropClipAmmoMax;
		int shotsBeforeRechamber;
		bool blocksProne;
		bool showIndicator;
		char unknownF7E[0x2];
		int isRollingGrenade;
		char unknownF84[0xC];
		int isValuable;
		int isTacticalInsertion;
		bool isReviveWeapon;
		bool bUseRigidBodyOnVehicle;
		char unknownF9A[0x12];
		int explosionRadiusMin;
		char unknownFB0[0x4];
		int explosionInnerDamage;
		int explosionRadius;
		char unknownFBC[0x4];
		int explosionOuterDamage;
		char unknownFC4[0x20];
		float indicatorRadius;
		float damageConeAngle;
		int projectileSpeed;
		int projectileSpeedUp;
		int projectileSpeedRelativeUp;
		int projectileSpeedForward;
		char unknownFFC[0x4];
		int projectileActivateDist;
		char unknown1004[0x4];
		float timeToAccelerate;
		float projectileCurvature;
		XModel* projectileModel;
		XModel* projectileModelEnemy;
		int projExplosionType;
		char unknown1024[0x4];
		FxEffectDef* projExplosionEffect;
		FxEffectDef* projExplosionEffectPlayer;
		bool projExplosionEffectForceNormalUp;
		char unknown1039[0x7];
		FxEffectDef* projExplosionEffect2;
		bool projExplosionEffect2ForceNormalUp;
		char unknown1049[0x7];
		FxEffectDef* projExplosionEffect3;
		bool projExplosionEffect3ForceNormalUp;
		char unknown1059[0x7];
		FxEffectDef* projExplosionEffect4;
		bool projExplosionEffect4ForceNormalUp;
		char unknown1069[0x7];
		FxEffectDef* projExplosionEffect5;
		bool projExplosionEffect5ForceNormalUp;
		char unknown1079[0x7];
		FxEffectDef* projDudEffect;
		const char* projExplosionSound;
		const char* projExplosionSoundPlayer;
		const char* projSmokeStartSound;
		const char* projSmokeLoopSound;
		const char* projSmokeEndSound;
		const char* projDudSound;
		const char* mortarShellSound;
		const char* tankShellSound;
		char unknown10C8[0x1];
		bool projImpactExplode;
		char unknown10CA[0x3];
		bool bulletImpactExplode;
		char unknown10CE[0x2];
		int stickiness;
		char unknown10D4[0x4];
		int rotateType;
		bool plantable;
		bool hasDetonator;
		bool timedDetonation;
		char unknown10DF[0x31];
		bool noCrumpleMissile;
		char unknown1111[0x17];
		bool rotate;
		bool keepRolling;
		bool holdButtonToThrow;
		bool offhandHoldIsCancelable;
		bool freezeMovementWhenFiring;
		char unknown112D[0x3];
		float lowAmmoWarningThreshold;
		bool bDisallowAtMatchStart;
		char unknown1135[0x13];
		const char* splitWeapon;
		char unknown1150[0x4];
		int meleeChargeRange;
		char unknown1158[0x11];
		bool useAsMelee;
		char unknown116A[0x2A];
		bool isCameraSensor;
		bool isLaserSensor;
		bool isHoldUseGrenade;
		char unknown1197[0x1];
		char* parallelBounce;
		char* perpendicularBounce;
		char unknown11A8[0x10];
		FxEffectDef* projTrailEffect;
		int guidedMissileType;
		char unknown11C4[0x4];
		float maxSteeringAccel;
		char unknown11CC[0x4];
		int projIgnitionDelay;
		char unknown11D4[0x4];
		FxEffectDef* projIgnitionEffect;
		const char* projIgnitionSound;
		char unknown11E8[0x8];
		const char* projtileRepulsedSound;
		char unknown11F8[0x4];
		float adsAimPitch;
		float adsCrosshairInFrac;
		float adsCrosshairOutFrac;
		int adsGunKickReducedKickBullets;
		float adsGunKickReducedKickPercent;
		float adsGunKickPitchMin;
		float adsGunKickPitchMax;
		float adsGunKickYawMin;
		float adsGunKickYawMax;
		float adsGunKickAccel;
		float adsGunKickSpeedMax;
		float adsGunKickSpeedDecay;
		float adsGunKickStaticDecay;
		float adsViewKickPitchMin;
		float adsViewKickPitchMax;
		float adsViewKickMinMagnitude;
		float adsViewKickYawMin;
		float adsViewKickYawMax;
		float adsRecoilReductionRate;
		float adsRecoilReductionLimit;
		float adsRecoilReturnRate;
		char unknown1250[0x8];
		float adsSpread;
		char unknown125C[0xC];
		int hipGunKickReducedKickBullets;
		float hipGunKickReducedKickPercent;
		float hipGunKickPitchMin;
		float hipGunKickPitchMax;
		float hipGunKickYawMin;
		float hipGunKickYawMax;
		float hipGunKickAccel;
		float hipGunKickSpeedMax;
		float hipGunKickSpeedDecay;
		float hipGunKickStaticDecay;
		float hipViewKickPitchMin;
		float hipViewKickPitchMax;
		float hipViewKickMinMagnitude;
		float hipViewKickYawMin;
		float hipViewKickYawMax;
		char unknown12A4[0x8];
		float adsViewKickCenterDuckedScale;
		float adsViewKickCenterProneScale;
		float antiQuickScopeTime;
		float antiQuickScopeScale;
		float antiQuickScopeSpreadMultiplier;
		float antiQuickScopeSpreadMax;
		float antiQuickScopeSwayFactor;
		float fightDist;
		float maxDist;
		const char* aiVsAiAccuracyGraph;
		const char* aiVsPlayerAccuracyGraph;
		char* accuracyGraphKnots0;
		char* accuracyGraphKnots1;
		char* originalAccuracyGraphKnots0;
		char* originalAccuracyGraphKnots1;
		std::uint32_t accuracyGraphKnotCount0;
		std::uint32_t accuracyGraphKnotCount1;
		char unknown1308[0xC];
		float leftArc;
		float rightArc;
		float topArc;
		float bottomArc;
		float accuracy;
		float aiSpread;
		float playerSpread;
		char unknown1330[0x18];
		const char* useHintString;
		const char* dropHintString;
		char unknown1358[0x8];
		float horizViewJitter;
		float vertViewJitter;
		float cameraShakeScale;
		float cameraShakeDuration;
		float cameraShakeRadius;
		float explosionCameraShakeScale;
		float explosionCameraShakeDuration;
		float explosionCameraShakeRadius;
		const char* script;
		float destabilizationRateTime;
		float destabilizationCurvatureMax;
		int destabilizeDistance;
		char unknown1394[0x1C];
		char* locationDamageMultipliers;
		RumbleInfo* fireRumble;
		RumbleInfo* fireDelayRumble;
		RumbleInfo* meleeImpactRumble;
		RumbleInfo* reloadRumble;
		RumbleInfo* explosionRumble;
		RumbleInfo* holdFireRumble;
		RumbleInfo* chargeShotMaxLoopRumble;
		TracerDef* tracerType;
		TracerDef* enemyTracerType;
		TracerDef* underwaterTracerType;
		LaserDef* laserType;
		LaserDef* laserTypeWorld;
		float adsDofStart;
		float adsDofEnd;
		char unknown1420[0x8];
		float scanSpeed;
		float scanAccel;
		int scanPauseTime;
		char unknown1434[0x4];
		FlameTable* flameTableFirstPerson;
		FlameTable* flameTableThirdPerson;
		BeamDef* flameBeamFirstPerson;
		BeamDef* flameBeamThirdPerson;
		BeamDef* flameBeamFirstPersonUnderWater;
		BeamDef* flameBeamThirdPersonUnderWater;
		FxEffectDef* tagFx_preparationEffect;
		FxEffectDef* tagFlash_preparationEffect;
		FxEffectDef* underwaterExplosionSurfaceFX0;
		FxEffectDef* underwaterExplosionSurfaceFX1;
		FxEffectDef* underwaterExplosionSurfaceFX2;
		char unknown1490[0x14];
		bool doGibbing;
		char unknown14A5[0x3];
		int damageType;
		float maxGibDistance;
		char unknown14B0[0x8];
		int altScopeADSTransInTime;
		int altScopeADSTransOutTime;
		char unknown14C0[0x4];
		int introFireTime;
		int introFireLength;
		char unknown14CC[0x4];
		FxEffectDef* meleeSwipeEffect;
		FxEffectDef* meleePowerEffect;
		FxEffectDef* meleePowerEffectLeft;
		FxEffectDef* meleeJukeViewEffect;
		FxEffectDef* meleeJukeWorldEffect;
		FxEffectDef* meleeImpactEffect;
		FxEffectDef* meleeImpactNoBloodEffect;
		const char* throwBackType;
		WeaponCamo* camo;
		FxEffectDef* movementDirectionFinalImpactEffect;
		FxImpactTable* normalImpactsFxTable;
		FxImpactTable* exitImpactsFxTable;
		FxImpactTable* bounceImpactsFXTable;
		FxImpactTable* dudImpactsFXTable;
		SoundsImpactTable* normalImpactsSoundsTable;
		SoundsImpactTable* exitImpactsSoundsTable;
		SoundsImpactTable* bounceImpactsSoundsTable;
		SoundsImpactTable* dudImpactsSoundsTable;
		char unknown1560[0x8];
		const char* hackerTriggerOriginTag;
		char unknown1570[0x8];
		ScriptBundle* aiTurretAnims;
		ScriptBundle* playerTurretAnims;
		const char* spawnInfluencer;
		char unknown1590[0x24];
		float customFloat0;
		float customFloat1;
		float customFloat2;
		char unknown15C0[0xC];
		bool customBool0;
		char unknown15CD[0x3];
		bool customBool1;
		char unknown15D1[0x3];
		bool customBool2;
		char unknown15D5[0x13];
		ScriptBundle* killcambundle;
	};

	struct WeaponVariantDef
	{
		const char* name;
		const char* baseName;
		char unknown10[0x8];
		WeaponDef* weapDef;
		const char* displayName;
		const char* altWeapon;
		const char* attachmentUnique;
		WeaponAttachment** attachments;
		WeaponAttachmentUnique** attachmentUniques;
		const char** szXAnims;
		scr_string_t* hideTags;
		XModel** attachViewModel;
		XModel** attachWorldModel;
		const char** attachViewModelTag;
		const char** attachWorldModelTag;
		float attachViewModelOffset[5][3];
		float attachWorldModelOffset[5][3];
		float attachViewModelRotation[5][3];
		float attachWorldModelRotation[5][3];
		float stowedModelOffsets[3];
		float stowedModelRotation[3];
		char unknown180[0x10];
		bool ignoreAttachments;
		char unknown191[0x3];
		int clipSize;
		int reloadTime;
		int reloadEmptyTime;
		int reloadQuickTime;
		int reloadQuickEmptyTime;
		char unknown1A8[0x10];
		int adsTransInTime;
		int adsTransOutTime;
		int altRaiseTime;
		char unknown1C4[0xC];
		const char* ammoDisplayName;
		const char* ammoName;
		char unknown1E0[0x8];
		const char* clipName;
		char unknown1F0[0x4];
		float aimAssistRangeAds;
		float adsSwayHorizScale;
		float adsSwayVertScale;
		char unknown200[0x8];
		float adsViewKickCenterSpeed;
		float hipViewKickCenterSpeed;
		char unknown210[0x1C];
		float adsFocalLength1;
		float adsFStop1;
		float adsFocalLength2;
		float adsFStop2;
		float adsFocalLength3;
		float adsFStop3;
		float adsZoomFov1;
		float adsZoomFov2;
		float adsZoomFov3;
		float adsZoomInFrac;
		float adsZoomOutFrac;
		float adsOverlayAlphaScale;
		char unknown25C[0x10];
		bool silenced;
		bool dualMag;
		bool infrared;
		bool tvguided;
		char unknown270[0x10];
		bool antiQuickScope;
		char unknown281[0x7];
		GfxImage* adsOverlayShader;
		GfxImage* adsOverlayShaderLowRes;
		GfxImage* dpadIcon;
		int dpadIconRatio;
		bool noAmmoOnDpadIcon;
		char unknown2A5[0x3];
		float ikLeftHandIdlePos[3];
		float ikLeftHandOffset[3];
		float ikLeftHandRotation[3];
		bool usingLeftHandProneIK;
		char unknown2CD[0x3];
		float ikLeftHandProneOffset[3];
		float ikLeftHandProneRotation[3];
		float ikLeftHandUiViewerOffset[3];
		float ikLeftHandUiViewerRotation[3];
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

	struct LightDescription
	{
		const char* name;
		GfxConfig_Light config;
		char unknown238[8];
	};

	struct ComPrimaryLight
	{
		GfxConfig_Light config;
		int cookieIndex;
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
		float weatherTiling;
		vec3_t weatherTint;
		vec3_t weatherTint2;
		char __pad0[4];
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

	enum GfxStaticModelFlags : uint16_t
	{
		STATIC_MODEL_CASTS_NO_SHADOW = 0x1,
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

	enum GfxSurfaceFlags : byte
	{
		SURFACE_CASTS_SHADOW = 0x1,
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
		char __pad0[4];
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
		char unknown0[8];
		GfxInteractiveWaveWaterEntry20 entry;
		const char* name;
	};

	struct GfxInteractiveWaveWaterData
	{
		float height; // 0x141D24B30
		float mins[3];
		float maxs[3];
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

	struct SAnimUnknown10
	{
		char* unknown0;
		std::uint16_t* unknown8;
		std::uint16_t* unknown10;
		char* unknown18;
		char* unknown20;
		char* unknown28;
		std::uint32_t unknown0Count;
		std::uint32_t unknown8Count;
		std::uint32_t unknown10Count;
		char unknown3C[4];
	};

	struct SAnimUnknown8
	{
		StreamWrappedBuffer stream;
		char unknown40[0x18];
		std::uint32_t pivotRowSize;
		std::uint32_t rotationRowSize;
		std::uint32_t translationRowSize;
		std::uint32_t pivotOffset; // float4 of each bone
		std::uint32_t rotationOffset; // half4 of each bone and frame, turns around the pivot
		std::uint32_t translationOffset; // half4 of each bone and frame
		std::uint32_t boneCount;
		std::uint32_t frameCount;
		std::uint32_t dataSize;
		std::uint32_t rotationFormat; // DXGI
		std::uint32_t translationFormat;
		std::uint32_t unknown84;
	};

	struct SAnimUnknown18
	{
		char unknown0[8];
		scr_string_t name;
	};

	struct SAnimUnknown20
	{
		char unknown0[0x10];
		scr_string_t unknown10[3];
	};

	struct SAnim
	{
		const char* name;
		SAnimUnknown8* frames;
		SAnimUnknown10* unknown10;
		SAnimUnknown18* unknown18;
		SAnimUnknown20* unknown20;
		vec3_t mins;
		vec3_t maxs;
		char unknown40[0x14];
		std::uint32_t unknown28Count;
		char unknown58[8];
		scr_string_t unknown60;
		char unknown64[2];
		std::uint16_t unknown18Count;
		char unknown68[4];
		std::uint16_t unknown20Count;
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
	static_assert(offsetof(SndAmbientRoom, loopId) == 0x11C);
	static_assert(sizeof(SndAmbientRoom) == 0x184);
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
		int type; // 1: a beam that fades
		char unknownC[0x4];
		Material* material;
		int drawInterval;
		float speed;
		float beamLength;
		float beamWidth;
		float screwRadius;
		float screwDist;
		float fadeTime; // 0x142470AC4
		float fadeScale; // of the width at the end
		float texRepeatRate;
		int unknown3C;
		float unknown40;
		float colors[5][4];
		char unknown94[0x4];
	};

	enum WeaponCamoFlags
	{
		WEAPON_CAMO_BASE_NORMAL = 0x2,
		WEAPON_CAMO_BASE_OCCLUSION = 0x4,
		WEAPON_CAMO_BASE_GLOSS = 0x8,
	};

	struct WeaponCamoBaseMaterial
	{
		Material* material;
		GfxImage* image;
	};

	struct WeaponCamoMaterial
	{
		int flags;
		char unknown4[0x4];
		Material* material;
		float offset[2];
		float scale[2];
		float rotation;
		float normalBlend;
		float glossBlend;
		float unknown2C;
		GfxImage* image;
		float detailStrength;
		float detailScale[2];
		float unknown44;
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
		char name[64];
		char parent[64];
		std::uint32_t id;
		std::uint32_t parentIndex;
		char unknown88[4];
		float levels[4];
	};

	struct SndCurve
	{
		char name[64];
		std::uint32_t id;
		float points[8][2];
	};

	struct SndPan
	{
		char name[0x40];
		std::uint32_t id;
		float front;
		float back;
		float surround;
		float center;
		float lfe;
		float left;
		float right;
	}; static_assert(sizeof(SndPan) == 0x60);

	struct SndDriverGlobals
	{
		const char* name;
		std::uint32_t volumeGroupCount;
		char unknownC[4];
		SndVolumeGroup* volumeGroups;
		std::uint32_t curveCount;
		char unknown1C[4];
		SndCurve* curves;
		std::uint32_t panCount;
		char unknown2C[4];
		SndPan* pans;
		std::uint32_t unknown40Count;
		char unknown3C[4];
		std::uint8_t* unknown40;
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
	static_assert(sizeof(SndVolumeGroup) == 0x9C);
	static_assert(sizeof(SndCurve) == 0x84);
	static_assert(sizeof(SndReverb) == 0xA0);
	static_assert(offsetof(SndAmbientRoom, loopId) == 0x11C);
	static_assert(sizeof(SndAmbientRoom) == 0x184);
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
	static_assert(offsetof(NewLensflareElement, scaleX) == 0xE0);
	static_assert(offsetof(NewLensflareElement, color) == 0x144);
	static_assert(offsetof(NewLensflareElement, distancePower) == 0x168);
	static_assert(offsetof(NewLensflareElement, buffer) == 0x1A8);
	static_assert(sizeof(NewLensflareElement) == 0x1F0);
	static_assert(offsetof(NewLensflareDef, buffer58) == 0x58);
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
	static_assert(offsetof(Glass, vertCount) == 0x41);
	static_assert(offsetof(Glass, axis) == 0x50);
	static_assert(sizeof(Glass) == 0x88);
	static_assert(sizeof(Glasses) == 0x58);
	static_assert(offsetof(DestructibleStage, breakEffect) == 0x30);
	static_assert(sizeof(DestructibleStage) == 0x78);
	static_assert(offsetof(DestructiblePiece, physConstraints) == 0x368);
	static_assert(offsetof(DestructiblePiece, unknown390) == 0x390);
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
	static_assert(sizeof(GfxInteractiveWaveWaterEntry20) == 0x20);
	static_assert(sizeof(GfxInteractiveWaveWaterEntry30) == 0x30);
	static_assert(sizeof(GfxInteractiveWaveWaterData) == 0x88);
	static_assert(sizeof(GfxInteractiveWaveWater) == 0xC0);
	static_assert(sizeof(SAnimUnknown10) == 0x40);
	static_assert(sizeof(SAnimUnknown8) == 0x88);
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
