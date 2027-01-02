#pragma once

namespace zonetool::t9
{
	enum XFileBlock : std::uint8_t
	{
		XFILE_BLOCK_TEMP = 0,
		XFILE_BLOCK_TEMP_PRELOAD = 1,
		XFILE_BLOCK_RUNTIME_VIRTUAL = 2,
		XFILE_BLOCK_RUNTIME_PHYSICAL = 3,
		XFILE_BLOCK_VIRTUAL = 4,
		XFILE_BLOCK_CPU_GPU_SHARE = 5,
		XFILE_BLOCK_PHYSICAL = 6,
		XFILE_BLOCK_STREAMER = 7,
		XFILE_BLOCK_STREAMER_CPU = 8,
		XFILE_BLOCK_MEMMAPPED = 9,
		XFILE_BLOCK_LOAD_TIME = 10,
		XFILE_BLOCK_TEMP_PRELOAD_SAVED_PTR = 11,
		XFILE_BLOCK_MESH = 12,
		MAX_XFILE_COUNT = 13,
	};

	enum XAssetType : std::uint8_t
	{
		ASSET_TYPE_ZONE = 0,
		ASSET_TYPE_ASSETLIST = 1,
		ASSET_TYPE_PHYSPRESET = 2,
		ASSET_TYPE_PHYSCONSTRAINTS = 3,
		ASSET_TYPE_DESTRUCTIBLEDEF = 4,
		ASSET_TYPE_XANIM = 5,
		ASSET_TYPE_XMODEL = 6,
		ASSET_TYPE_XCOLLISION = 7,
		ASSET_TYPE_XSKELETON = 8,
		ASSET_TYPE_XMODELMESH = 9,
		ASSET_TYPE_MATERIAL = 10,
		ASSET_TYPE_CSDEF = 11,
		ASSET_TYPE_COMPUTESHADERSET = 12,
		ASSET_TYPE_RTSDEF = 13,
		ASSET_TYPE_RAYTRACESHADERSET = 14,
		ASSET_TYPE_TECHSET = 15,
		ASSET_TYPE_IMAGE = 16,
		ASSET_TYPE_SOUND = 17,
		ASSET_TYPE_SOUND_BANK = 18,
		ASSET_TYPE_SOUND_ASSET = 19,
		ASSET_TYPE_SOUND_DUCK = 20,
		ASSET_TYPE_SOUND_ALIAS_MODIFIER = 21,
		ASSET_TYPE_SOUND_ACOUSTICS = 22,
		ASSET_TYPE_COL_MAP = 23,
		ASSET_TYPE_CLIP_MAP = 24,
		ASSET_TYPE_COM_MAP = 25,
		ASSET_TYPE_GAME_MAP = 26,
		ASSET_TYPE_GFX_MAP = 27,
		ASSET_TYPE_FONTICON = 28,
		ASSET_TYPE_LOCALIZEENTRY = 29,
		ASSET_TYPE_GESTURE = 30,
		ASSET_TYPE_GESTURETABLE = 31,
		ASSET_TYPE_CINEMATICMOTION = 32,
		ASSET_TYPE_WEAPON = 33,
		ASSET_TYPE_WEAPONFULL = 34,
		ASSET_TYPE_WEAPONFRONTEND = 35,
		ASSET_TYPE_WEAPONBLUEPRINT = 36,
		ASSET_TYPE_WEAPONSTYLESETTINGS = 37,
		ASSET_TYPE_WEAPONSECONDARYMOVEMENT = 38,
		ASSET_TYPE_WEAPONTUNABLES = 39,
		ASSET_TYPE_CGMEDIATABLE = 40,
		ASSET_TYPE_PLAYERSOUNDSTABLE = 41,
		ASSET_TYPE_PLAYERFXTABLE = 42,
		ASSET_TYPE_SHAREDWEAPONSOUNDS = 43,
		ASSET_TYPE_ATTACHMENT = 44,
		ASSET_TYPE_ATTACHMENTUNIQUE = 45,
		ASSET_TYPE_WEAPONCAMO = 46,
		ASSET_TYPE_WEAPONCAMOBINDING = 47,
		ASSET_TYPE_CUSTOMIZATIONTABLE = 48,
		ASSET_TYPE_CUSTOMIZATIONTABLEFRONTEND = 49,
		ASSET_TYPE_SNDDRIVERGLOBALS = 50,
		ASSET_TYPE_FX = 51,
		ASSET_TYPE_TAGFX = 52,
		ASSET_TYPE_KLF = 53,
		ASSET_TYPE_IMPACTSFXTABLE = 54,
		ASSET_TYPE_IMPACTSOUNDSTABLE = 55,
		ASSET_TYPE_AITYPE = 56,
		ASSET_TYPE_CHARACTER = 57,
		ASSET_TYPE_XMODELALIAS = 58,
		ASSET_TYPE_RAWFILE = 59,
		ASSET_TYPE_RAWFILEPREPROC = 60,
		ASSET_TYPE_RAWTEXTFILE = 61,
		ASSET_TYPE_ANIMTREE = 62,
		ASSET_TYPE_STRINGTABLE = 63,
		ASSET_TYPE_STRUCTUREDTABLE = 64,
		ASSET_TYPE_LEADERBOARDDEF = 65,
		ASSET_TYPE_DDL = 66,
		ASSET_TYPE_GLASSES = 67,
		ASSET_TYPE_SCRIPTPARSETREE = 68,
		ASSET_TYPE_SCRIPTPARSETREEDBG = 69,
		ASSET_TYPE_SCRIPT_USING = 70,
		ASSET_TYPE_SCRIPT_USING_CP = 71,
		ASSET_TYPE_SCRIPT_USING_MP = 72,
		ASSET_TYPE_SCRIPT_USING_WZ = 73,
		ASSET_TYPE_SCRIPT_USING_ZM = 74,
		ASSET_TYPE_KEYVALUEPAIRS = 75,
		ASSET_TYPE_VEHICLE = 76,
		ASSET_TYPE_TRACER = 77,
		ASSET_TYPE_SURFACEFXTABLE = 78,
		ASSET_TYPE_SURFACESOUNDDEF = 79,
		ASSET_TYPE_FOOTSTEPTABLE = 80,
		ASSET_TYPE_ENTITYFXIMPACTS = 81,
		ASSET_TYPE_ENTITYSOUNDIMPACTS = 82,
		ASSET_TYPE_ZBARRIER = 83,
		ASSET_TYPE_VEHICLEFXDEF = 84,
		ASSET_TYPE_VEHICLESOUNDDEF = 85,
		ASSET_TYPE_TYPEINFO = 86,
		ASSET_TYPE_SCRIPTBUNDLE = 87,
		ASSET_TYPE_SCRIPTBUNDLELIST = 88,
		ASSET_TYPE_RUMBLE = 89,
		ASSET_TYPE_BULLETPENETRATION = 90,
		ASSET_TYPE_LOCDMGTABLE = 91,
		ASSET_TYPE_AIMTABLE = 92,
		ASSET_TYPE_SHOOTTABLE = 93,
		ASSET_TYPE_PLAYERGLOBALTUNABLES = 94,
		ASSET_TYPE_OVERHEADCAMERATUNABLES = 95,
		ASSET_TYPE_ANIMSELECTORTABLE = 96,
		ASSET_TYPE_ANIMMAPPINGTABLE = 97,
		ASSET_TYPE_ANIMSTATEMACHINE = 98,
		ASSET_TYPE_BEHAVIORTREE = 99,
		ASSET_TYPE_BEHAVIORSTATEMACHINE = 100,
		ASSET_TYPE_TTF = 101,
		ASSET_TYPE_SANIM = 102,
		ASSET_TYPE_SHELLSHOCK = 103,
		ASSET_TYPE_STATUSEFFECT = 104,
		ASSET_TYPE_CINEMATIC_CAMERA = 105,
		ASSET_TYPE_CINEMATIC_SEQUENCE = 106,
		ASSET_TYPE_SPECTATE_CAMERA = 107,
		ASSET_TYPE_XCAM = 108,
		ASSET_TYPE_BGCACHE = 109,
		ASSET_TYPE_FLAMETABLE = 110,
		ASSET_TYPE_BITFIELD = 111,
		ASSET_TYPE_MAPTABLE = 112,
		ASSET_TYPE_MAPTABLEENTRY = 113,
		ASSET_TYPE_MAPTABLELIST = 114,
		ASSET_TYPE_OBJECTIVE = 115,
		ASSET_TYPE_OBJECTIVELIST = 116,
		ASSET_TYPE_NAVMESH = 117,
		ASSET_TYPE_NAVVOLUME = 118,
		ASSET_TYPE_LASER = 119,
		ASSET_TYPE_BEAM = 120,
		ASSET_TYPE_STREAMERHINT = 121,
		ASSET_TYPE_FLOWGRAPH = 122,
		ASSET_TYPE_POSTFXBUNDLE = 123,
		ASSET_TYPE_LUAFILE = 124,
		ASSET_TYPE_LUAFILEDEBUG = 125,
		ASSET_TYPE_RENDEROVERRIDEBUNDLE = 126,
		ASSET_TYPE_STATICLEVELFXLIST = 127,
		ASSET_TYPE_TRIGGERLIST = 128,
		ASSET_TYPE_PLAYERROLETEMPLATE = 129,
		ASSET_TYPE_PLAYERROLETEMPLATEFRONTEND = 130,
		ASSET_TYPE_PLAYERROLECATEGORYTABLE = 131,
		ASSET_TYPE_PLAYERROLECATEGORY = 132,
		ASSET_TYPE_CHARACTERBODYTYPE = 133,
		ASSET_TYPE_CHARACTERBODYTYPEFRONTEND = 134,
		ASSET_TYPE_PLAYEROUTFIT = 135,
		ASSET_TYPE_GAMETYPETABLE = 136,
		ASSET_TYPE_GAMETYPETABLEENTRY = 137,
		ASSET_TYPE_FEATURE = 138,
		ASSET_TYPE_FEATURETABLE = 139,
		ASSET_TYPE_UNLOCKABLEITEM = 140,
		ASSET_TYPE_UNLOCKABLEITEMTABLE = 141,
		ASSET_TYPE_ENTITYLIST = 142,
		ASSET_TYPE_PLAYLISTS = 143,
		ASSET_TYPE_PLAYLISTGLOBALSETTINGS = 144,
		ASSET_TYPE_PLAYLISTSCHEDULE = 145,
		ASSET_TYPE_MOTIONMATCHINGINPUT = 146,
		ASSET_TYPE_BLACKBOARD = 147,
		ASSET_TYPE_TACTICALQUERY = 148,
		ASSET_TYPE_PLAYERMOVEMENTTUNABLES = 149,
		ASSET_TYPE_HIERARCHICALTASKNETWORK = 150,
		ASSET_TYPE_RAGDOLL = 151,
		ASSET_TYPE_STORAGEFILE = 152,
		ASSET_TYPE_STORAGEFILELIST = 153,
		ASSET_TYPE_CHARMIXER = 154,
		ASSET_TYPE_STOREPRODUCT = 155,
		ASSET_TYPE_STORECATEGORY = 156,
		ASSET_TYPE_STORECATEGORYLIST = 157,
		ASSET_TYPE_RANK = 158,
		ASSET_TYPE_RANKTABLE = 159,
		ASSET_TYPE_PRESTIGE = 160,
		ASSET_TYPE_PRESTIGETABLE = 161,
		ASSET_TYPE_FIRSTPARTYENTITLEMENT = 162,
		ASSET_TYPE_FIRSTPARTYENTITLEMENTLIST = 163,
		ASSET_TYPE_ENTITLEMENT = 164,
		ASSET_TYPE_ENTITLEMENTLIST = 165,
		ASSET_TYPE_SKU = 166,
		ASSET_TYPE_LABELSTORE = 167,
		ASSET_TYPE_LABELSTORELIST = 168,
		ASSET_TYPE_CPU_OCCLUSION_DATA = 169,
		ASSET_TYPE_LIGHTING = 170,
		ASSET_TYPE_DISTRICTS = 171,
		ASSET_TYPE_STREAMERWORLD = 172,
		ASSET_TYPE_TALENT = 173,
		ASSET_TYPE_PLAYERTALENTTEMPLATE = 174,
		ASSET_TYPE_PLAYERANIMATION = 175,
		ASSET_TYPE_UNUSED = 176,
		ASSET_TYPE_TERRAINGFX = 177,
		ASSET_TYPE_HIGHLIGHTREELINFODEFINES = 178,
		ASSET_TYPE_HIGHLIGHTREELPROFILEWEIGHTING = 179,
		ASSET_TYPE_HIGHLIGHTREELSTARLEVELS = 180,
		ASSET_TYPE_DLOGEVENT = 181,
		ASSET_TYPE_RAWSTRING = 182,
		ASSET_TYPE_BALLISTICDESC = 183,
		ASSET_TYPE_STREAMKEY = 184,
		ASSET_TYPE_RENDERTARGETS = 185,
		ASSET_TYPE_DRAWNODES = 186,
		ASSET_TYPE_GROUPLODMODEL = 187,
		ASSET_TYPE_FXLIBRARYVOLUME = 188,
		ASSET_TYPE_ARENASEASONS = 189,
		ASSET_TYPE_SPRAYORGESTUREITEM = 190,
		ASSET_TYPE_SPRAYORGESTURELIST = 191,
		ASSET_TYPE_HWPLATFORM = 192,
		ASSET_TYPE_ATTACHMENTTABLE = 193,
		ASSET_TYPE_NAVINPUT = 194,
		ASSET_TYPE_UIMODELDATASTRUCT = 195,
		ASSET_TYPE_CRAFTICON = 196,
		ASSET_TYPE_CRAFTICONLIST = 197,
		ASSET_TYPE_CRAFTWEAPONSTICKER = 198,
		ASSET_TYPE_CRAFTWEAPONSTICKERLIST = 199,
		ASSET_TYPE_CRAFTBACKGROUND = 200,
		ASSET_TYPE_CRAFTBACKGROUNDLIST = 201,
		ASSET_TYPE_CRAFTMATERIAL = 202,
		ASSET_TYPE_CRAFTMATERIALLIST = 203,
		ASSET_TYPE_CRAFTCATEGORY = 204,
		ASSET_TYPE_CRAFTCATEGORYLIST = 205,
		ASSET_TYPE_CRAFTWEAPONICONTRANSFORM = 206,
		ASSET_TYPE_CRAFTWEAPONICONTRANSFORMLIST = 207,
		ASSET_TYPE_XANIMCURVE = 208,
		ASSET_TYPE_DYNMODEL = 209,
		ASSET_TYPE_VECTORFIELD = 210,
		ASSET_TYPE_WINDDEF = 211,
		ASSET_TYPE_VEHICLEASSEMBLY = 212,
		ASSET_TYPE_MILESTONE = 213,
		ASSET_TYPE_MILESTONETABLE = 214,
		ASSET_TYPE_TRIGGEREFFECTDESC = 215,
		ASSET_TYPE_TRIGGERACTIONS = 216,
		ASSET_TYPE_PLAYERSETTINGS = 217,
		ASSET_TYPE_COMPASSTUNABLES = 218,
		ASSET_TYPE_EXECUTION = 219,
		ASSET_TYPE_SCENARIO = 220,
		ASSET_TYPE_COUNT = 221,
	};

	union XAssetHeader
	{
		void* data;
	};

	struct XAsset
	{
		XAssetType type;
		XAssetHeader header;
	};

	struct XAssetList
	{
		std::int32_t stringCount;
		const char** strings;
		std::int32_t* unknown;
		std::int32_t assetCount;
		XAsset* assets;
	};

	assert_sizeof(XAsset, 0x10);
	assert_sizeof(XAssetList, 0x28);

	struct XHash
	{
		std::uint64_t value;
	};

	struct KeyValuePair
	{
		XHash key;
		const char* value;
	};

	struct KeyValuePairs
	{
		XHash name;
		std::int32_t numVariables;
		KeyValuePair* keyValuePairs;
	};

	assert_sizeof(KeyValuePair, 0x10);
	assert_sizeof(KeyValuePairs, 0x18);

	enum StreamKeyFlags : std::uint8_t
	{
		STREAM_KEY_FLAG_CPU = 0x1,
		STREAM_KEY_FLAG_RESIDENT = 0x2,
		STREAM_KEY_FLAG_PAGE_ALIGNED = 0x20,
	};

	struct StreamKey
	{
		XHash name;
		std::uint64_t xpakKey;
		char __pad0[0x10];
		std::uint8_t* data;
		char __pad1[0x8];
		std::uint32_t size;
		char __pad2[0x3];
		std::uint8_t flags;
	};

	struct SndValueArray
	{
		std::uint64_t* values;
		std::int32_t count;
	};

	struct SndAsset
	{
		XHash name;
		std::uint32_t frameCount;
		std::uint8_t frameRateIndex;
		std::uint8_t channelCount;
		std::uint8_t unknownE;
		std::uint8_t format;
		std::uint32_t unknown10;
		std::uint32_t payloadSize;
		std::uint32_t extraSize;
		std::uint8_t* extra;
		std::uint32_t dataSize;
		std::uint8_t* data;
		std::uint64_t streamHash;
		StreamKey* streamKey;
		char __pad2[0x10];
	};

	struct SndDuck
	{
		char __pad0[0x660];
	};

	struct SndAliasModifier
	{
		XHash name;
		char __pad0[0x8];
		SndValueArray curves[7];
		char __pad1[0x18];
	};

	struct SndAliasInfo
	{
		SndAliasModifier* modifier;
		char __pad0[0x48];
		std::uint32_t runtimeIndex;
		std::uint32_t flags;
		std::uint32_t curveFlags;
		std::uint32_t loopFlags;
		float reverbSend;
		float centerSend;
		char __pad1[0x4];
		float volumeMin;
		float volumeMax;
		float envelopeShare;
		char __pad2[0x18];
		std::uint16_t fluxTime;
		std::uint16_t startDelay;
		std::uint16_t pitchMin;
		std::uint16_t pitchMax;
		std::uint16_t distMin;
		std::uint16_t distMax;
		std::uint16_t distReverbMax;
		std::uint16_t envelopeMin;
		std::uint16_t envelopeMax;
		std::uint16_t lowPassMin;
		std::uint16_t lowPassMax;
		char __pad3[0x12];
		std::int16_t fadeIn;
		std::int16_t fadeOut;
		std::int16_t dopplerScale;
		char __pad4[0x2];
		std::uint8_t priorityThresholdMin;
		std::uint8_t priorityThresholdMax;
		std::uint8_t probability;
		std::uint8_t occlusion;
		std::uint8_t entityAngleLevel;
		std::uint8_t priorityMin;
		std::uint8_t priorityMax;
		std::uint8_t enemyPriorityBoost;
		std::uint8_t pan;
		std::uint8_t limitCount;
		std::uint8_t entityLimitCount;
		std::uint8_t duckGroup;
		std::uint8_t bus;
		std::uint8_t volumeGroup;
		char __pad5[0x2];
	};

	assert_sizeof(SndAliasInfo, 0xD0);

	enum SndAliasInfoFlags : std::uint32_t
	{
		SND_ALIAS_IN_WORLD = 0x2,
		SND_ALIAS_DISTANCE_LOW_PASS = 0x8,
		SND_ALIAS_DOPPLER = 0x20,
		SND_ALIAS_PAUSEABLE = 0x40,
		SND_ALIAS_TIMESCALE = 0x200,
		SND_ALIAS_LIMIT_TYPE_SHIFT = 19,
		SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT = 21,
		SND_ALIAS_RANDOMIZE_SHIFT = 23,
	};

	enum SndBus : std::uint8_t
	{
		SND_BUS_MUSIC = 9,
		SND_BUS_UI = 11,
		SND_BUS_HDRFX = 12,
		SND_BUS_FX = 13,
		SND_BUS_VOICE = 14,
	};

	enum SndAliasAsset
	{
		SND_ALIAS_ASSET_START = 0,
		SND_ALIAS_ASSET_LOOP = 1,
		SND_ALIAS_ASSET_STOP = 2,
	};

	struct SndAliasContext // rows of SndDriverGlobals::contexts, counted from 1
	{
		std::uint8_t type;
		std::uint8_t value;
	};

	struct SndAlias
	{
		XHash name;
		char __pad0[0x8];
		XHash secondary;
		char __pad3[0x8];
		SndAsset* assets[3];
		char __pad1[0x18];
		SndAliasInfo* info;
		SndAliasContext* contexts; // four
	};

	struct SndAliasList
	{
		XHash name;
		SndAlias* aliases;
		std::int32_t count;
		char __pad0[0xC];
	};

	struct SndIndexEntry
	{
		std::uint16_t value;
		std::uint16_t next;
	};

	struct SndRoom
	{
		XHash name;
		bool defaultRoom;
		char __pad0[0x7];
		XHash reverb;
		XHash nearReverb;
		XHash farReverb;
		float dryLevel;
		float wetLevel;
		float occlusion;
		float reverbAttenuation;
		XHash tone;
		XHash duck;
		XHash contexts[8]; // three entity contexts and the global one, type and value
	};

	assert_sizeof(SndRoom, 0x88);

	struct SndBankGroupValue
	{
		char __pad0[0x80];
	};

	struct SndBankGroupItem
	{
		char __pad0[0x108];
		std::uint32_t valueCount;
		SndBankGroupValue* values;
		char __pad1[0x8];
	};

	struct SndBankGroup
	{
		char __pad0[0x48];
		std::uint32_t itemCount;
		SndBankGroupItem* items;
	};

	struct SndAcousticsProbe
	{
		char __pad0[0x28];
		StreamKey* streamKey;
		char __pad1[0x10];
	};

	struct SndAcousticsData
	{
		std::int32_t size;
		std::uint8_t* data;
		std::int32_t probeCount;
		char __pad0[0x8];
		SndAcousticsProbe* probes;
		StreamKey* streamKey;
		char __pad1[0x8];
	};

	struct SndAcousticsRecord
	{
		char __pad0[0x54];
	};

	struct SndAcoustics
	{
		XHash name;
		const char* nameString;
		char __pad0[0x8];
		StreamKey* streamKey;
		char __pad1[0x8];
		SndAcousticsData acousticsData;
		char __pad2[0x20];
		SndValueArray values0[3];
		char __pad3[0x8];
		SndValueArray values1;
		char __pad4[0x18];
		SndValueArray values2[3];
		char __pad5[0x8];
		SndValueArray values3;
		char __pad6[0x8];
		SndValueArray values4;
		char __pad7[0x10];
		SndAcousticsRecord* records;
		std::int32_t recordCount;
	};

	struct SndVolumeGroup
	{
		XHash name;
		char __pad0[0x28];
	};

	struct SndCurve
	{
		XHash name;
		std::uint64_t* values;
		std::int32_t valueCount;
		char __pad1[0x4];
	};

	struct SndPan
	{
		XHash name;
		char __pad0[0x28];
	};

	struct SndContext
	{
		XHash name;
		char __pad0[0x8];
		XHash values[16];
		std::uint32_t valueCount;
		char __pad1[0x4];
	};

	assert_sizeof(SndContext, 0x98);

	struct SndDriverGlobals
	{
		XHash name;
		std::uint32_t groupCount;
		SndVolumeGroup* groups;
		std::uint32_t curveCount;
		SndCurve* curves;
		std::uint32_t panCount;
		SndPan* pans;
		std::uint32_t duckGroupCount;
		XHash* duckGroups;
		std::uint32_t contextCount;
		SndContext* contexts;
		std::uint32_t records4Count;
		std::uint8_t (*records4)[0xD8];
		std::uint32_t records5Count;
		std::uint8_t (*records5)[0x58];
		std::uint32_t records6Count;
		std::uint8_t (*records6)[0x188];
		std::uint32_t records7Count;
		std::uint8_t (*records7)[0x30];
		std::uint32_t records8Count;
		std::uint8_t (*records8)[0x20];
		std::uint32_t records9Count;
		std::uint8_t (*records9)[0x20];
		std::uint32_t modifierCount;
		SndAliasModifier** modifiers;
	};

	assert_sizeof(SndVolumeGroup, 0x30);
	assert_sizeof(SndCurve, 0x18);
	assert_sizeof(SndPan, 0x30);
	assert_sizeof(SndDriverGlobals, 0xC8);

	struct SndBank
	{
		XHash name;
		char __pad0[0x18];
		std::uint32_t aliasCount;
		SndAliasList* aliases;
		SndIndexEntry* aliasIndex;
		std::uint32_t duckCount;
		SndDuck** ducks;
		std::uint32_t roomCount;
		SndRoom* rooms;
		std::uint32_t groupCount;
		SndBankGroup* groups;
		SndAcoustics* acoustics;
	};

	enum GfxImageFlags : std::uint32_t
	{
		GFX_IMAGE_FLAG_STREAMED = 0x10,
	};

	enum GfxImageMapType : std::uint8_t
	{
		MAPTYPE_NONE = 0,
		MAPTYPE_2D = 1,
		MAPTYPE_2D_ARRAY = 2,
		MAPTYPE_3D = 3,
		MAPTYPE_CUBE = 4,
		MAPTYPE_CUBE_ARRAY = 5,
	};

	struct GfxImageStreamPart
	{
		std::uint64_t key;
		char __pad0[0x10];
		std::uint64_t packedEnd;
	};

	enum XPakMode : std::uint32_t
	{
		XPAK_MODE_XSUB = 2,
	};

	struct XPakSection
	{
		std::uint64_t count;
		std::uint64_t offset;
		std::uint64_t size;
	};

	struct XPakHeader
	{
		std::uint32_t magic;
		std::uint16_t unknown;
		std::uint16_t version;
		char __pad0[0x8];
		XPakMode mode;
		std::uint32_t xsubBits;
		char __pad1[0x10];
		std::uint32_t xsubCount;
		char __pad2[0x774];
		XPakSection index;
		char __pad3[0x48];
	};

#pragma pack(push, 1)
	struct XPakXSub
	{
		std::uint64_t key;
		std::uint16_t number;
		std::uint8_t flags;
	};
#pragma pack(pop)

	enum XPakEntryFlags : std::uint64_t
	{
		XPAK_ENTRY_COMPRESSED = 1,
	};

	struct XPakIndexEntry
	{
		std::uint64_t key;
		std::uint64_t packed;
	};

	enum XSubBlockType : std::uint32_t
	{
		XSUB_BLOCK_UNCOMPRESSED = 0,
		XSUB_BLOCK_SKIP = 1,
		XSUB_BLOCK_OODLE = 8,
		XSUB_BLOCK_OODLE_ALT = 9,
	};

	struct XSubBlock
	{
		std::uint32_t size : 24;
		XSubBlockType type : 8;
	};

	struct XSubChunkHeader
	{
		std::uint32_t blockCount;
		std::uint32_t outputOffset;
		XSubBlock blocks[30];
	};

	struct GfxImage
	{
		XHash name;
		std::uint8_t* firstPartData;
		char __pad0[0x18];
		std::uint8_t* pixels;
		GfxImageStreamPart* streamParts;
		char __pad1[0x58];
		std::uint32_t flags;
		char __pad2[0x4];
		std::uint32_t pixelSize;
		std::uint32_t format;
		std::uint16_t width;
		std::uint16_t height;
		std::uint16_t depth;
		char __pad3[0xF];
		GfxImageMapType mapType;
		std::uint8_t levelCount;
		char __pad4[0x1];
		std::uint8_t streamPartCount;
		char __pad5[0x17];
	};

	assert_sizeof(GfxImageStreamPart, 0x20);
	assert_offsetof(XPakHeader, xsubCount, 0x28);
	assert_offsetof(XPakHeader, index, 0x7A0);
	assert_sizeof(XPakHeader, 0x800);
	assert_sizeof(XPakXSub, 0xB);
	assert_sizeof(XSubBlock, 4);
	assert_sizeof(XSubChunkHeader, 0x80);
	assert_sizeof(GfxImage, 0xD0);

	using scr_string_t = std::uint32_t;

	struct XSkeletonExtraBone
	{
		scr_string_t name;
		std::uint32_t data;
	};

	struct XSkeletonExtraBoneInfo
	{
		char __pad0[0x28];
	};

	struct DObjAnimMat
	{
		float quat[4];
		float trans[3];
		float transWeight;
	};

	struct XSkeleton
	{
		XHash name;
		scr_string_t* boneNames;
		XSkeletonExtraBone* extraBones;
		std::uint16_t* parentList;
		std::int16_t (*quats)[4];
		float (*trans)[4];
		std::uint8_t* partClassification;
		DObjAnimMat* baseMat;
		XSkeletonExtraBoneInfo* extraBoneInfo;
		std::uint16_t numCosmeticBones; // last ones, with absolute parents
		std::uint16_t numBones;
		std::uint16_t numRootBones;
		char __pad0[0xA];
	};

	assert_sizeof(XSkeletonExtraBone, 0x8);
	assert_sizeof(DObjAnimMat, 0x20);
	assert_sizeof(XSkeleton, 0x58);

	struct LocalizeEntry
	{
		const char* value;
		XHash name;
	};

	assert_sizeof(LocalizeEntry, 0x10);

	struct RawFile
	{
		XHash name;
		std::int32_t len;
		char __pad0[0x4];
		const char* buffer;
	};

	struct ScriptParseTree
	{
		XHash name;
		std::uint8_t* buffer;
		std::int32_t len;
		char __pad0[0x4];
	};

	struct ScriptUsing
	{
		XHash name;
		char __pad0[0x10];
	};

	assert_sizeof(RawFile, 0x18);
	assert_sizeof(ScriptParseTree, 0x18);
	assert_sizeof(ScriptUsing, 0x18);

	struct SurfaceSoundDef
	{
		XHash name;
		char __pad0[0x140];
	};

	struct EntitySoundImpacts
	{
		XHash name;
		char __pad0[0x240];
	};

	struct ImpactSoundsTable
	{
		XHash name;
		SurfaceSoundDef* surfaceSoundDef;
		EntitySoundImpacts* entitySoundImpacts[4];
		char __pad0[0x8];
	};

	assert_sizeof(SurfaceSoundDef, 0x148);
	assert_sizeof(EntitySoundImpacts, 0x248);
	assert_sizeof(ImpactSoundsTable, 0x38);

	struct MaterialShaderProgram
	{
		char __pad0[0x8];
		std::uint8_t* bytecode;
		std::uint32_t bytecodeSize;
		char __pad1[0x4];
	};

	enum MaterialRasterFlags : std::uint32_t
	{
		RASTER_FLAG_CULL_BACK = 0x2,
	};

	struct MaterialShaderSetLayout
	{
		char __pad0[0x2C];
		std::uint32_t rasterFlags;
		char __pad1[0x8];
	};

	struct MaterialShaderSetInfo
	{
		char __pad0[0x20];
	};

	struct MaterialShaderSet
	{
		MaterialShaderSetLayout* layout;
		MaterialShaderSetInfo* info;
		MaterialShaderProgram* programs[6];
		char __pad0[0x10];
	};

	struct MaterialShaderArgument
	{
		char __pad0[0xC];
	};

	struct MaterialPassTable
	{
		char __pad0[0x4];
		std::int32_t entryCount;
		char __pad1[0x8];
		std::uint64_t* entries;
		std::uint8_t* table;
	};

	struct MaterialPass
	{
		char __pad0[0x1];
		std::uint8_t argCounts[2];
		char __pad1[0xB];
		std::uint8_t valueCount;
		char __pad2[0x1];
		MaterialShaderArgument* args;
		std::uint64_t* values;
		MaterialShaderSet* shaderSet;
		MaterialPassTable* table;
	};

	struct MaterialTechnique
	{
		XHash name;
		MaterialPass passes[2];
		char __pad0[0x6];
		std::uint8_t hashCount;
		char __pad1[0x1];
		std::uint64_t* hashes;
	};

	struct MaterialTechniqueSetInfo
	{
		const char* strings[3];
		char __pad0[0x8];
		std::uint64_t nameCount;
		const char** names;
	};

	enum MaterialTechniqueSetFlags : std::uint32_t
	{
		TECHSET_FLAG_ALPHA_TEST = 0x10,
		TECHSET_FLAG_OPAQUE_DEPTH = 0x10000,
		TECHSET_FLAG_TWO_SIDED = 0x800000,
	};

	struct MaterialTechniqueSet
	{
		XHash name;
		char __pad0[0x8];
		std::uint32_t flags;
		char __pad1[0x4];
		MaterialTechnique* techniques[17];
		MaterialTechniqueSetInfo* info;
	};

	assert_sizeof(MaterialShaderProgram, 0x18);
	assert_sizeof(MaterialShaderSetLayout, 0x38);
	assert_sizeof(MaterialShaderSet, 0x50);
	assert_sizeof(MaterialShaderArgument, 0xC);
	assert_sizeof(MaterialPassTable, 0x20);
	assert_sizeof(MaterialPass, 0x30);
	assert_sizeof(MaterialTechnique, 0x78);
	assert_sizeof(MaterialTechniqueSetInfo, 0x30);
	assert_sizeof(MaterialTechniqueSet, 0xA8);

	enum MaterialTextureSlot : std::uint32_t
	{
		TEXTURE_SLOT_COLOR_MAP = 0xA0AB1041,
		TEXTURE_SLOT_NORMAL_MAP = 0x59D30D0F,
		TEXTURE_SLOT_ROUGHNESS = 0xE9817F0D,
		TEXTURE_SLOT_ROUGHNESS_DETAIL2 = 0x5031EE8E,
		TEXTURE_SLOT_ROUGHNESS_DETAIL3 = 0x5031EE8F,
		TEXTURE_SLOT_AO_MAP = 0x07176BF2,
		TEXTURE_SLOT_SPEC_COLOR_MAP = 0xEC443804,
		TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL2 = 0x4ED66430,
		TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL3 = 0x4ED66431,
		TEXTURE_SLOT_EMISSIVE_MAP = 0x34614347,
		TEXTURE_SLOT_REVEAL_MAP = 0x34D849D5,
		TEXTURE_SLOT_FLOW_MAP = 0x06592A6E,
		TEXTURE_SLOT_PLACE_TINT_MASK = 0x40DDF127,
		TEXTURE_SLOT_COLOR_RAMP = 0x4E82BD61,
		TEXTURE_SLOT_NORMAL_MAP_HI = 0x1ACA7F0E,
		TEXTURE_SLOT_THICKNESS_MAP = 0x2335512A,
		TEXTURE_SLOT_SPEC_COLOR_MAP_THICK = 0xE86F76D9,
		TEXTURE_SLOT_MIX_MAP = 0x04429A80,
		TEXTURE_SLOT_MIX_MAP1 = 0x8C95EAB1,
		TEXTURE_SLOT_BREAK_UP_MAP = 0x08875EE6,
		TEXTURE_SLOT_TINT_MASK = 0x199A03D3,
		TEXTURE_SLOT_DETAIL_MAP = 0xEB529B4D,
		TEXTURE_SLOT_DETAIL_MAP1 = 0x55A604DC,
		TEXTURE_SLOT_DETAIL_MAP2 = 0x55A604DF,
		TEXTURE_SLOT_DETAIL_MAP3 = 0x55A604DE,
		TEXTURE_SLOT_DETAIL_NORMAL1 = 0x95DF2A73,
		TEXTURE_SLOT_DETAIL_NORMAL2 = 0x95DF2A70,
		TEXTURE_SLOT_DETAIL_NORMAL3 = 0x95DF2A71,
		TEXTURE_SLOT_DETAIL_NORMAL4 = 0x95DF2A76,
		TEXTURE_SLOT_DETAIL_NORMAL_MASK = 0xD4A24996,
		TEXTURE_SLOT_CUSTOMIZE_MASK = 0x9A97E4B1,
		TEXTURE_SLOT_CAMO_MASK = 0x77151208,
		TEXTURE_SLOT_CAMO_BODY_NORMAL = 0xC0F0BF5F,
		TEXTURE_SLOT_CAMO_BODY_ROUGHNESS = 0xB13E70DD,
		TEXTURE_SLOT_COLOR_MAP_DETAIL2 = 0x80951342,
		TEXTURE_SLOT_COLOR_MAP_DETAIL3 = 0x80951343,
		TEXTURE_SLOT_TINT_MASK1 = 0x4CDA7E02,
		TEXTURE_SLOT_DETAIL_COLOR_MAP = 0x3832C5B0,
		TEXTURE_SLOT_DETAIL_SOFTLIGHT_MAP = 0x5830E035,
		TEXTURE_SLOT_DETAIL_SOFTLIGHT_BASE_MAP = 0x23422AF1, // detailColorMapSoftlightDetail
		TEXTURE_SLOT_DETAIL_MASK_MAP = 0x3EDCE059,
		TEXTURE_SLOT_BASE_COLOR_MAP = 0x02BE9AF4,
		TEXTURE_SLOT_UNDER_COLOR_MAP = 0x52BD8CA8,
		TEXTURE_SLOT_DECAL_MAP = 0xD8BD9CD3,
		TEXTURE_SLOT_ALPHA_MAP = 0x0A301628,
		TEXTURE_SLOT_ALPHA_MAP_DETAIL2 = 0xC765B60B,
		TEXTURE_SLOT_ALPHA_MASK_MAP = 0x338272BC,
		TEXTURE_SLOT_EMISSIVE_MAP1 = 0xC089AC16,
		TEXTURE_SLOT_EMISSIVE_MAP0 = 0xC089AC15,
		TEXTURE_SLOT_EMISSIVE_MAP3 = 0xC089AC14,
		TEXTURE_SLOT_ALBEDO_RAMP = 0x23BA644F,
		TEXTURE_SLOT_EMISSIVE_RAMP = 0xC0838455,
		TEXTURE_SLOT_FOAM_BASE = 0xCCF4C850,
		TEXTURE_SLOT_THIN_FILM_MAP = 0xBA68F89F,
		TEXTURE_SLOT_SATURATION_MAP = 0x13817CC0,
		TEXTURE_SLOT_BASE_ALPHA_MAP = 0x4B36271D,
		TEXTURE_SLOT_ALPHA_MAP_DETAIL3 = 0xC765B60A,
		TEXTURE_SLOT_VELVETEEN_MASK = 0x6FB66F22,
		TEXTURE_SLOT_RETICLE_COLOR_MAP = 0xB607C0FE,
		TEXTURE_SLOT_RETICLE_DETAIL_MAP = 0x55A04772,
	};

	struct MaterialTextureDef
	{
		GfxImage* image;
		MaterialTextureSlot slot;
		float uvScale[2];
		std::uint32_t flags;
	};

	struct MaterialImageSetEntry
	{
		GfxImage* image;
		std::uint32_t instanceDataIndex;
		char __pad0[0x4];
	};

	struct MaterialImageSet
	{
		std::uint32_t* instanceData;
		MaterialImageSetEntry* entries;
		std::uint32_t instanceDataCount;
		std::uint32_t entryCount;
	};

	struct MaterialDataEntry
	{
		std::uint32_t offset;
		std::uint32_t size;
		char __pad0[0x4];
	};

	struct MaterialDataEntries
	{
		MaterialDataEntry* entries[8];
	};

	struct MaterialPhysicalData
	{
		char __pad0[0x28];
		MaterialDataEntries* entrySets[13];
		std::uint64_t dataSize;
		std::uint8_t* data;
	};

	struct MaterialRecord
	{
		char __pad0[0x18];
	};

	struct MaterialRecordTable
	{
		char __pad0[0x8];
		MaterialRecord* records;
		std::uint32_t recordCount;
		char __pad1[0x4];
		std::uint64_t* values;
		std::uint32_t valueCount;
		char __pad2[0x4];
	};

	struct MaterialEmbeddedRecord
	{
		char __pad0[0x20];
	};

	struct MaterialEmbeddedTechniqueSet
	{
		MaterialEmbeddedRecord* records;
		std::uint8_t recordCount;
		char __pad0[0x7];
		MaterialTechniqueSet* techniqueSet;
	};

	enum MaterialDrawList : std::uint8_t
	{
		DRAW_LIST_GBUFFER_DEPTH_HACK = 0x0,
		DRAW_LIST_GBUFFER_DEPTH_HACK_DECAL = 0x1,
		DRAW_LIST_GBUFFER = 0x2,
		DRAW_LIST_GBUFFER_DECAL = 0x6,
		DRAW_LIST_GBUFFER_NO_VOLUME_DECAL = 0x8,
		DRAW_LIST_LIT_OPAQUE = 0x9,
		DRAW_LIST_LIT_TRANS = 0xA,
		DRAW_LIST_LIT_TRANS_POST_RESOLVE = 0xB,
		DRAW_LIST_LIT_POST_RESOLVE = 0xC,
		DRAW_LIST_WATER = 0xE,
		DRAW_LIST_EMISSIVE_FX = 0xF,
		DRAW_LIST_DEPTH_HACK_SSS = 0x10,
		DRAW_LIST_FORWARD_SSS = 0x11,
		DRAW_LIST_HAIR = 0x12,
		DRAW_LIST_DEPTH_HACK = 0x13,
		DRAW_LIST_DEPTH_HACK_TRANS = 0x14,
		DRAW_LIST_DEPTH_HACK_POST_BLUR = 0x15,
		DRAW_LIST_SONAR = 0x16,
		DRAW_LIST_SONAR_UINT = 0x17,
		DRAW_LIST_SONAR_DEPTH_HACK = 0x18,
		DRAW_LIST_SONAR_UINT_DEPTH_HACK = 0x19,
		DRAW_LIST_OIT = 0x1A,
		DRAW_LIST_DEPTH_PRIME = 0x1B,
		DRAW_LIST_UNDERWATER = 0x1C,
		DRAW_LIST_NONE = 0x1D,
	};

	enum SurfaceType : std::uint32_t
	{
		SURFACE_TYPE_NONE = 0,
		SURFACE_TYPE_BARK = 1,
		SURFACE_TYPE_BRICK = 2,
		SURFACE_TYPE_CARPET = 3,
		SURFACE_TYPE_CLOTH = 4,
		SURFACE_TYPE_CONCRETE = 5,
		SURFACE_TYPE_DIRT = 6,
		SURFACE_TYPE_FLESH = 7,
		SURFACE_TYPE_FOLIAGE = 8,
		SURFACE_TYPE_GLASS = 9,
		SURFACE_TYPE_GRASS = 10,
		SURFACE_TYPE_GRAVEL = 11,
		SURFACE_TYPE_ICE = 12,
		SURFACE_TYPE_METAL = 13,
		SURFACE_TYPE_MUD = 14,
		SURFACE_TYPE_PAPER = 15,
		SURFACE_TYPE_PLASTER = 16,
		SURFACE_TYPE_ROCK = 17,
		SURFACE_TYPE_SAND = 18,
		SURFACE_TYPE_SNOW = 19,
		SURFACE_TYPE_WATER = 20,
		SURFACE_TYPE_WOOD = 21,
		SURFACE_TYPE_ASPHALT = 22,
		SURFACE_TYPE_CERAMIC = 23,
		SURFACE_TYPE_PLASTIC = 24,
		SURFACE_TYPE_RUBBER = 25,
		SURFACE_TYPE_CUSHION = 26,
		SURFACE_TYPE_FRUIT = 27,
		SURFACE_TYPE_PAINTED_METAL = 28,
		SURFACE_TYPE_PLAYER = 29,
		SURFACE_TYPE_TALL_GRASS = 30,
		SURFACE_TYPE_RIOT_SHIELD = 31,
		SURFACE_TYPE_METAL_THIN = 32,
		SURFACE_TYPE_METAL_HOLLOW = 33,
		SURFACE_TYPE_METAL_CATWALK = 34,
		SURFACE_TYPE_METAL_CAR = 35,
		SURFACE_TYPE_GLASS_CAR = 36,
		SURFACE_TYPE_GLASS_BULLETPROOF = 37,
		SURFACE_TYPE_WATER_SHALLOW = 38,
		SURFACE_TYPE_BODY_ARMOR = 39,
	};

	struct Material
	{
		XHash name;
		char __pad0[0x8];
		std::uint32_t overrideKey;
		char __pad14[0x5];
		std::uint8_t decalSort; // drawn from high to low (sub_7FF6E42631F0)
		std::uint8_t textureAtlasRowCount;
		std::uint8_t textureAtlasColumnCount;
		char __pad1C[0x3];
		std::uint8_t drawOrder; // used instead of decalSort when it is not 0, drawn from low to high
		std::uint32_t surfaceTypeBits;
		std::uint32_t contents;
		MaterialTechniqueSet* techniqueSet;
		MaterialTextureDef* textureTable;
		std::uint64_t* samplerTable;
		MaterialImageSet* imageSets[8];
		MaterialPhysicalData physicalData;
		MaterialRecordTable recordTable;
		std::uint8_t textureCount;
		std::uint8_t samplerCount;
		MaterialDrawList drawList;
		char __pad1[0x5];
		MaterialEmbeddedTechniqueSet* embeddedTechniqueSet;
	};

	assert_sizeof(MaterialTextureDef, 0x18);
	assert_sizeof(MaterialImageSetEntry, 0x10);
	assert_sizeof(MaterialImageSet, 0x18);
	assert_sizeof(MaterialDataEntries, 0x40);
	assert_sizeof(MaterialPhysicalData, 0xA0);
	assert_sizeof(MaterialRecordTable, 0x28);
	assert_sizeof(MaterialEmbeddedTechniqueSet, 0x18);
	assert_sizeof(Material, 0x158);

	enum XSurfaceFlags : std::uint32_t
	{
		XSURFACE_FLAG_STREAMED = 0x1,
		XSURFACE_FLAG_RIGID = 0x8,
		XSURFACE_FLAG_SECOND_UV = 0x40,
	};

	struct XSurfaceBoneRef
	{
		scr_string_t name;
		std::uint32_t value;
	};

	struct XSurfaceVertex
	{
		std::uint32_t color;
		std::uint16_t texCoord[2];
		std::uint32_t normal;
		std::uint32_t tangent;
	};

	struct XSurfaceVertexTwoUv
	{
		XSurfaceVertex vertex;
		std::uint16_t texCoord1[2];
		std::uint32_t tangent1;
	};

	struct XSurfaceWeights
	{
		std::uint8_t weights[4];
		std::uint16_t bones[4];
	};

	struct XSurface
	{
		std::uint32_t flags;
		std::uint32_t vertCount;
		std::uint32_t skinVertCount;
		std::uint32_t indexCount;
		char __pad1[0x10];
		std::uint8_t* meshData;
		std::uint32_t meshDataSize;
		std::uint32_t positionOffset;
		std::uint32_t vertexOffset;
		char __pad2[0x4];
		std::uint32_t weightsOffset;
		char __pad3[0x170];
		std::uint32_t boneCounts[2];
		scr_string_t name;
		scr_string_t* boneNames;
		XSurfaceBoneRef* boneRefs;
		std::uint64_t* boneData;
	};

	struct XModelExtents
	{
		char __pad0[0x60];
	};

	struct XModelMeshPart
	{
		char __pad0[0x20];
	};

	struct XModelMeshSection
	{
		char __pad0[0x18];
	};

	struct XModelMeshInfo
	{
		const char* name;
		std::uint16_t tripleCount;
		std::uint16_t partCount;
		std::uint16_t sectionCount;
		char __pad0[0x2];
		XModelMeshPart* parts;
		std::uint8_t (*triples)[3];
		XModelMeshSection* sections;
	};

	struct XModelMeshEntry
	{
		char __pad0[0x2];
		std::uint16_t vertCount;
		std::uint16_t triCount;
		std::uint16_t flags;
		std::uint32_t vertexStart;
		std::uint32_t indexStart;
		XSurface* surface;
		XModelMeshInfo* info;
		XModelExtents* extents;
		char __pad1[0x8];
	};

	struct XModelMesh
	{
		XHash name;
		XModelMeshEntry* entries;
		XSurface* surface;
		XModelExtents* extents;
		std::uint64_t streamKey;
		char __pad0[0x14];
		std::uint16_t entryCount;
		char __pad1[0x2];
	};

	assert_sizeof(XSurfaceVertex, 0x10);
	assert_sizeof(XSurfaceVertexTwoUv, 0x18);
	assert_sizeof(XSurfaceWeights, 0xC);
	assert_sizeof(XSurface, 0x1D0);
	assert_sizeof(XModelMeshInfo, 0x28);
	assert_sizeof(XModelMeshEntry, 0x30);
	assert_sizeof(XModelMesh, 0x40);

	struct PhysPreset;
	struct PhysConstraints;
	struct TriggerActions;

	struct XCollisionMesh
	{
		std::uint16_t (*indices)[3];
		std::uint8_t (*triangles)[3];
		std::uint32_t* values;
		std::uint8_t* data;
		std::uint32_t dataSize;
		std::uint16_t bone;
		std::uint16_t valueCount;
		std::uint16_t triangleCount;
		std::uint16_t indexCount;
		float mins[3];
		float maxs[3];
		std::uint32_t contents;
		std::uint32_t surfaceFlags;
		char __pad0[0x4];
	};

	struct XCollisionHullEdge
	{
		char __pad0[0x1C];
	};

	struct XCollisionHullFace
	{
		char __pad0[0xC];
	};

	struct XCollisionHullPoly
	{
		char __pad0[0x20];
	};

	struct XCollisionHullRecord
	{
		char __pad0[0x2C];
	};

	struct XCollisionHull
	{
		char __pad0[0x18];
		std::uint32_t planeCount;
		std::uint32_t vertexCount;
		std::uint32_t edgeCount;
		char __pad1[0x4];
		std::uint32_t faceCount;
		std::uint32_t faceIndexCount;
		std::uint32_t polyCount;
		char __pad2[0x4];
		std::uint32_t recordCount;
		char __pad3[0x4];
		float (*planes)[4];
		float (*vertices)[3];
		std::uint64_t* packedEdges;
		std::uint8_t* extraData;
		std::uint32_t extraDataSize;
		char __pad4[0x4];
		std::uint32_t* edgeValues1;
		std::uint32_t* edgeValues2;
		std::uint32_t* edgeValues3;
		XCollisionHullEdge* edges;
		XCollisionHullFace* faces;
		std::uint8_t* faceIndices;
		std::uint8_t* polyIndices;
		std::uint32_t polyIndexCount;
		char __pad5[0x4];
		XCollisionHullPoly* polys;
		XCollisionHullRecord* records;
	};

	struct XCollisionBvh
	{
		std::uint64_t* nodes;
		std::uint32_t* leaves;
		std::uint8_t* data;
		std::uint32_t nodeCount;
		std::uint32_t dataSize;
	};

	struct XCollisionShape
	{
		XCollisionHull* hull;
		XCollisionBvh* bvh;
		char __pad0[0x8];
	};

	struct XCollisionData
	{
		std::uint8_t* bytes;
		XCollisionMesh* meshes;
		XCollisionShape* shapes;
		char __pad0[0x8];
		std::uint16_t byteCount;
		std::uint16_t meshCount;
		std::uint8_t shapeCount;
		char __pad1[0x3];
	};

	struct XCollisionStream // followed by the arrays of XCollisionData in zone order
	{
		std::uint32_t dataSize;
		char __pad0[0x120];
		float radius;
		std::uint16_t byteCount;
		std::uint16_t meshCount;
		std::uint8_t shapeCount;
		char __pad1[0x3];
	};

	struct XCollision
	{
		XHash name;
		XSkeleton* skeleton;
		StreamKey* streamKey;
		XCollisionData* data;
		char __pad0[0x8];
		PhysPreset* physPreset;
		TriggerActions* triggerActions;
		PhysConstraints* physConstraints;
		char __pad1[0x20];
	};

	assert_sizeof(XCollisionMesh, 0x50);
	assert_sizeof(XCollisionHull, 0xB8);
	assert_sizeof(XCollisionBvh, 0x20);
	assert_sizeof(XCollisionShape, 0x18);
	assert_sizeof(XCollisionData, 0x28);
	assert_sizeof(XCollisionStream, 0x130);
	assert_sizeof(XCollision, 0x60);

	struct XModelLodMaterials
	{
		std::uint16_t count;
		char __pad0[0x6];
		Material** materials;
		Material** materials2;
		std::uint32_t* values;
	};

	struct XModel;

	struct XModelAttachment
	{
		XModel* model;
		scr_string_t tag;
		float origin[3];
		float angles[3];
		char __pad0[0x4];
	};

	struct XModel
	{
		XHash name;
		XSkeleton* skeleton;
		XCollision* collision;
		XModelAttachment* attachments;
		XModelMesh* meshes[8];
		XModelLodMaterials* lodMaterials;
		XModelExtents* extents;
		std::uint16_t numLods;
		std::uint8_t lodScaleIndex;
		char __pad0;
		float lodThresholds[8];
		float areaScale;
		float cullOutRadius;
		float areaScaleBias[3];
		float cullOutRadiusScaleBias[3];
		char __pad1[0x4];
		float mins[3];
		float maxs[3];
		char __pad2[0x8];
		float radius;
		char __pad3[0x2];
		std::int8_t attachmentCount;
		char __pad4[0x9];
	};

	assert_sizeof(XModelLodMaterials, 0x20);
	assert_sizeof(XModelAttachment, 0x28);
	assert_sizeof(XModel, 0xE8);
	assert_offsetof(XModel, radius, 0xD8);

	struct FxEffectDef;
	struct FxImpactTable;

	struct PhysPreset
	{
		XHash name;
		std::int32_t flags;
		float mass;
		float bounce;
		float friction;
		float damping_linear;
		float damping_angular;
		float bulletForceScale;
		float explosiveForceScale;
		std::int32_t canFloat;
		float gravityScale;
		float centerOfMassOffset[3];
		float buoyancyBoxMin[3];
		float buoyancyBoxMax[3];
		char __pad0[0x4];
		FxEffectDef* fx;
		FxImpactTable* impactFxTable;
		ImpactSoundsTable* impactSoundsTable;
	};

	struct Ragdoll
	{
		XHash name;
		char __pad0[0xB90];
		ImpactSoundsTable* impactSoundsTable;
		char __pad1[0x10];
	};

	struct XAnimCurve
	{
		XHash name;
		float (*keys)[3];
		std::uint32_t keyCount;
		char __pad0[0xC];
	};

	struct TriggerActions
	{
		char __pad0[0x58];
	};

	struct PhysConstraintMaterialRecord
	{
		scr_string_t name;
		char __pad0[0x14];
		std::uint64_t valueCount;
		std::uint64_t* values;
	};

	struct PhysConstraintMaterial
	{
		char __pad0[0xA0];
		Material* material;
		char __pad1[0x40];
		PhysConstraintMaterialRecord records[6];
		char __pad2[0x8];
	};

	struct PhysConstraintPoint
	{
		char __pad0[0x24];
	};

	struct PhysConstraintCurveRef
	{
		XAnimCurve* curve;
		char __pad0[0x10];
	};

	struct PhysConstraintCurves
	{
		char __pad0[0x78];
		std::int32_t pointCount;
		char __pad1[0x4];
		PhysConstraintPoint* points;
		char __pad2[0x10];
		PhysConstraintCurveRef curves1[3];
		char __pad3[0x8];
		PhysConstraintCurveRef curves2[3];
	};

	struct PhysConstraintPoints
	{
		scr_string_t name;
		char __pad0[0x4];
		std::uint32_t pointCount;
		char __pad1[0x4];
		PhysConstraintPoint* points;
		char __pad2[0x1C8];
	};

	enum PhysConstraintType : std::uint32_t
	{
		PHYS_CONSTRAINT_CURVES = 16,
		PHYS_CONSTRAINT_NAMES = 17,
		PHYS_CONSTRAINT_POINTS = 18,
	};

	struct PhysConstraint
	{
		PhysConstraintType type;
		char __pad0[0x4];
		union
		{
			PhysConstraintMaterial material;
			PhysConstraintCurves curves;
			PhysConstraintPoints points;
		};
	};

	struct PhysConstraintBodyName
	{
		scr_string_t name;
		std::uint32_t value;
	};

	struct PhysConstraintBodyInfo
	{
		char __pad0[0x50];
	};

	struct PhysConstraints
	{
		XHash name;
		std::uint32_t constraintCount;
		std::uint32_t bodyNameCount;
		Ragdoll* ragdoll;
		PhysConstraintBodyInfo* bodyInfos;
		PhysConstraint* constraints;
		PhysConstraintBodyName* bodyNames;
	};

	assert_sizeof(PhysPreset, 0x70);
	assert_sizeof(Ragdoll, 0xBB0);
	assert_sizeof(XAnimCurve, 0x20);
	assert_sizeof(TriggerActions, 0x58);
	assert_sizeof(PhysConstraintMaterialRecord, 0x28);
	assert_sizeof(PhysConstraintMaterial, 0x1E0);
	assert_sizeof(PhysConstraintCurves, 0x130);
	assert_sizeof(PhysConstraintPoints, 0x1E0);
	assert_sizeof(PhysConstraint, 0x1E8);
	assert_sizeof(PhysConstraints, 0x30);

	struct GfxBuffer
	{
		std::uint8_t* data;
		std::uint32_t stride;
		std::uint32_t count;
		char __pad0[0x28];
	};

	struct KlfSpread // value of a quad: base + step * index + random
	{
		float base;
		float step;
		float random;
		std::uint32_t seed;
	};

	struct KlfPlace
	{
		KlfSpread spread;
		std::uint32_t flags;
	};

	struct KlfEntry
	{
		const char* name;
		std::uint32_t quadCount;
		char __pad0[0x6C];
		KlfPlace position[2];
		char __pad1[0x68];
		KlfPlace offset[2];
		float turnBase;
		float turnStep;
		float turnRandom;
		float pivot[2];
		std::uint32_t turnSeed;
		std::uint32_t flags[3];
		char __pad2[0x6C];
		KlfSpread size[2];
		char __pad3[0x34];
		float intensity;
		char __pad4[0xC];
		float color[3];
		float distanceCurve[7];
		char __pad5[0x3C];
		GfxBuffer* buffer;
		GfxImage* image;
		char __pad6[0x30];
	};

	struct KlfGradient
	{
		std::uint32_t mode;
		float values[10];
	};

	struct KlfRecord
	{
		std::uint32_t flags;
		float scale; // share of the screen picture
		float unknown8[5];
		float pictureShare;
		float pictureDesaturation;
		float screenDesaturation;
		float tilt;
		float turnScale[2];
		float turnOffset[2];
		float pivot[2];
		std::uint32_t pivotMode;
		KlfGradient position[2];
		KlfGradient offset[2];
		KlfGradient size[2];
		KlfGradient brightness;
		KlfGradient turn;
	};

	struct Klf
	{
		const char* name;
		char __pad0[0x10];
		KlfEntry* entries;
		KlfRecord* records;
		std::uint64_t* values;
		GfxBuffer* buffer1;
		GfxBuffer* buffer2;
		std::uint16_t entryCount;
		std::uint16_t valueCount;
		char __pad1[0x4];
		GfxImage* image;
		char __pad2[0x8];
	};

	struct VectorField
	{
		XHash name;
		std::uint8_t* data;
		char __pad0[0x3C];
		std::uint32_t dataSize;
		char __pad1[0x8];
	};

	struct FxLightDef;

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
		FX_ELEM_TYPE_LIGHT = 8,
		FX_ELEM_TYPE_UNKNOWN_9 = 9,
		FX_ELEM_TYPE_SOUND = 10,
		FX_ELEM_TYPE_KLF = 11,
		FX_ELEM_TYPE_LIGHT_ANIMATION = 12,
		FX_ELEM_TYPE_DECAL = 13,
		FX_ELEM_TYPE_RUNNER = 14,
		FX_ELEM_TYPE_UNKNOWN_15 = 15,
		FX_ELEM_TYPE_UNKNOWN_16 = 16,
		FX_ELEM_TYPE_VECTOR_FIELD = 17,
	};

	union FxElemVisual
	{
		const void* anonymous;
		Material* material;
		XModel* model;
		FxEffectDef* effectDef;
		FxLightDef* lightDef;
		VectorField* vectorField;
	};

	struct FxElemVisualEntry
	{
		FxElemVisual visual;
		char __pad0[0x38];
	};

	struct FxElemDecalVisuals
	{
		Material* materials[2];
	};

	union FxElemVisuals
	{
		FxElemVisual instance;
		FxElemVisualEntry* array;
		FxElemDecalVisuals* decalArray;
	};

	struct FxTrailVertex
	{
		float pos[2];
		float normal[2];
		float texCoord;
	};

	struct FxTrailDef
	{
		std::int32_t scrollTimeMsec;
		std::int32_t repeatDist;
		std::int32_t splitDist;
		float fadeInDist;
		float fadeOutDist;
		std::int32_t vertCount;
		FxTrailVertex* verts;
		std::int32_t indCount;
		char __pad1[0x4];
		std::uint16_t* inds;
	};

	union FxElemExtendedDef
	{
		FxTrailDef* trailDef;
		FxLightDef* lightDef;
		Klf* klf;
	};

	struct FxElemVelSample
	{
		char __pad0[0x60];
	};

	struct FxElemVisSample
	{
		char __pad0[0x30];
	};

	struct FxElemRecord
	{
		char __pad0[0x78];
	};

	struct SurfaceFxTable;

	struct FxFloatRange
	{
		float base;
		float amplitude;
	};

	struct FxIntRange
	{
		std::int32_t base;
		std::int32_t amplitude;
	};

	struct FxSpawnDef
	{
		std::int32_t intervalMsec;
		std::int32_t count;
		FxIntRange spawnCount;
	};

	struct FxElemAtlas
	{
		std::uint8_t behavior;
		std::uint8_t index;
		std::uint8_t fps;
		std::uint8_t loopCount;
		std::uint8_t colIndexBits;
		std::uint8_t rowIndexBits;
		std::uint8_t entryCount[2];
	};

	struct FxCurveChannel
	{
		std::uint32_t startA;
		std::uint32_t startB;
		std::uint16_t keyCountA;
		std::uint16_t keyCountB;
	};

	enum FxTintGroup : std::uint32_t
	{
		EFFECT_TINT_MIST = 20,
	};

	enum FxCurveChannelIndex
	{
		FX_CHANNEL_COLOR = 0,
		FX_CHANNEL_ROTATION = 1,
		FX_CHANNEL_SIZE0 = 2,
		FX_CHANNEL_SIZE1 = 3,
		FX_CHANNEL_SCALE = 4,
		FX_CHANNEL_EMISSIVE = 5,
		FX_CHANNEL_LIGHT_RADIUS = 7,
		FX_CHANNEL_LIGHT_ANGLE = 8,
		FX_CHANNEL_COUNT = 12,
	};

	enum FxElemDefFlags : std::uint32_t
	{
		FX_ELEM_SECOND_DISTORTION_SORT = 0x4000000, // 0x7FF6E15E3A78, gravity in BO3
	};

	enum FxElemExtraFlags : std::uint32_t
	{
		FX_ELEM_EXTRA_SHARED_MASK = 0x3FF, // the BO3 bits
		FX_ELEM_EXTRA_UNKNOWN_400 = 0x400, // new in T9
		FX_ELEM_EXTRA_SHIFTED_MASK = 0x3FF800, // the BO3 bits, one place higher
		FX_ELEM_EXTRA_MIRROR_U = 0x18000000, // 0x7FF6E15EC4D3, always or at random
		FX_ELEM_EXTRA_MIRROR_V = 0x60000000, // 0x7FF6E15EC4F4
	};

	struct FxElemDef
	{
		FxElemVisuals visuals; // FX_ELEM_TYPE_KLF: guid of the klf
		char __pad0[0x8];
		float flareDirection[3];
		float flareRadius;
		char __pad10[0x20];
		FxElemVisuals secondaryVisuals;
		char __pad1[0x38];
		FxCurveChannel channels[FX_CHANNEL_COUNT];
		FxElemExtendedDef extended;
		FxElemVelSample* velSamples;
		std::uint64_t* samples2;
		std::uint64_t* samples3;
		FxElemVisSample* visSamples;
		std::uint32_t* values;
		FxElemRecord* records;
		XHash spawnSound;
		XHash followSound;
		union
		{
			std::uint64_t animation; // FX_ELEM_TYPE_LIGHT_ANIMATION
			FxIntRange cloudDensityRange; // FX_ELEM_TYPE_CLOUD
		};

		FxEffectDef* effects[4]; // on impact, on death, emitted, attached
		SurfaceFxTable* surfaceFxTable;
		FxSpawnDef spawn;
		std::int32_t flags;
		std::int32_t extraFlags;
		std::uint32_t unknown1A0;
		FxIntRange spawnDelayMsec;
		FxIntRange lifeSpanMsec;
		FxFloatRange spawnRange;
		FxFloatRange fadeInRange;
		FxFloatRange fadeOutRange;
		FxFloatRange spawnOrigin[3];
		FxFloatRange spawnOffsetRadius;
		FxFloatRange spawnOffsetHeight;
		FxFloatRange spawnAngles[3];
		FxFloatRange angularVelocity[3];
		FxFloatRange initialRotation;
		FxFloatRange gravity;
		FxFloatRange reflectionFactor;
		FxFloatRange emitDist;
		FxFloatRange emitDistVariance;
		FxFloatRange emitDensity;
		FxFloatRange attachedDensity;
		char __pad3[0x8];
		float collMins[3];
		float collMaxs[3];
		char __pad4[0x44];
		float billboardPivot[2];
		float alphaDissolve;
		float zFeather;
		char __pad5[0x8];
		std::uint32_t rotationAxis;
		std::uint32_t falloffBeginAngle;
		std::uint32_t falloffEndAngle;
		std::uint32_t tintIndex; // GfxWorldEffectTints.colors
		char __pad6[0x4];
		std::uint32_t valueCount;
		float spawnFrustumCullRadius;
		float emitSizeForDensity;
		float attachedSizeForDensity;
		float windInfluence;
		float hdrScale;
		float levelsInputMin;
		float levelsInputMax;
		float levelsOutputMin;
		float levelsOutputMax;
		float desaturationAmount;
		char __pad7[0x8];
		std::uint16_t alphaFadeTimeMsec;
		char __pad8[0x2];
		std::uint16_t spawnIntervalAtMaxWind;
		std::uint16_t lifespanAtMaxWind;
		FxElemType elemType;
		FxElemAtlas atlas;
		std::uint8_t unknown331;
		std::uint8_t visualCount;
		std::uint8_t velSampleCount;
		std::uint8_t sample2Count;
		std::uint8_t sample3Count;
		std::uint8_t visSampleCount;
		std::uint8_t recordCount;
		std::uint8_t displacement;
		std::uint8_t lightingFrac;
		std::uint8_t depthMultiplier;
		char __pad9[0x3];
		bool useOldHDRScale; // hdrScale is absolute light
		char __pad11[0x1];
	};

	static_assert(sizeof(FxElemDef) == 0x340);
	static_assert(offsetof(FxElemDef, useOldHDRScale) == 0x33E);
	static_assert(offsetof(FxElemDef, zFeather) == 0x2CC);
	static_assert(offsetof(FxElemDef, flareRadius) == 0x1C);
	static_assert(offsetof(FxElemDef, tintIndex) == 0x2E4);
	static_assert(offsetof(FxElemDef, hdrScale) == 0x300);
	static_assert(offsetof(FxElemDef, channels) == 0x80);
	static_assert(offsetof(FxElemDef, spawn) == 0x188);
	static_assert(offsetof(FxElemDef, reflectionFactor) == 0x234);
	static_assert(offsetof(FxElemDef, valueCount) == 0x2EC);
	static_assert(offsetof(FxElemDef, atlas) == 0x329);
	static_assert(offsetof(FxElemDef, spawnSound) == 0x148);
	static_assert(offsetof(FxElemDef, effects) == 0x160);
	static_assert(offsetof(FxElemDef, emitDist) == 0x23C);
	static_assert(offsetof(FxElemDef, collMins) == 0x264);
	static_assert(offsetof(FxElemDef, rotationAxis) == 0x2D8);
	static_assert(offsetof(FxElemDef, spawnFrustumCullRadius) == 0x2F0);
	static_assert(offsetof(FxElemDef, alphaFadeTimeMsec) == 0x320);

	struct FxEffectDef
	{
		XHash name;
		char __pad0[0xC];
		std::int32_t msecLoopingLife;
		std::int32_t msecNonLoopingLife;
		std::uint16_t elemDefCounts[3];
		char __pad1[0x6];
		FxElemDef* elemDefs;
		float boundingBoxDim[3];
		float boundingBoxCentre[3];
		char __pad2[0x48];
	};

	static_assert(sizeof(FxEffectDef) == 0x90);
	static_assert(offsetof(FxEffectDef, elemDefs) == 0x28);
	static_assert(offsetof(FxEffectDef, boundingBoxDim) == 0x30);

	struct SurfaceFxTable
	{
		XHash name;
		FxEffectDef* effects[40];
	};

	struct EntityFxImpactGroup
	{
		FxEffectDef* effects[6];
	};

	struct EntityFxImpacts
	{
		XHash name;
		EntityFxImpactGroup groups[12];
	};

	struct FxImpactTable
	{
		XHash name;
		SurfaceFxTable* surfaceFxTable;
		EntityFxImpacts* entityFxImpacts;
	};

	struct FxLibraryVolumeRecord4
	{
		char __pad0[0x30];
	};

	struct FxLibraryVolumeRecord5
	{
		char __pad0[0x20];
	};

	struct FxLibraryVolume
	{
		XHash name;
		std::uint64_t count1;
		std::uint64_t* values1;
		std::uint64_t count2;
		std::uint64_t* values2;
		std::uint64_t count3;
		std::uint64_t* values3;
		std::uint64_t count4;
		FxLibraryVolumeRecord4* values4;
		std::uint64_t count5;
		FxLibraryVolumeRecord5* values5;
		std::uint64_t count6;
		float (*values6)[3];
		std::uint64_t count7;
		std::uint32_t* values7;
		std::uint64_t count8;
		std::uint32_t* values8;
		std::uint64_t materialCount;
		Material** materials;
		std::uint64_t imageCount;
		GfxImage** images;
		std::uint64_t count11;
		float (*values11)[4];
		std::uint64_t count12;
		std::uint64_t* values12;
		char __pad0[0x128];
		std::uint32_t bufferSizes[4];
		std::uint8_t* buffers[4];
		char __pad1[0xC00];
	};

	struct GlassDef
	{
		XHash name;
		char unknown8[0x20];
		Material* materials[3];
		XHash sounds[3];
		FxEffectDef* effects[2];
	};

	struct GlassEntry
	{
		GlassDef* def;
		std::uint32_t index;
		std::uint16_t clipMesh[2];
		float origin[3];
		float angles[3];
		float mins[3];
		float maxs[3];
		float radius;
		std::uint8_t unknown44;
		std::uint8_t outlineCount;
		std::uint8_t unknown46;
		char __pad0[0x1];
		float (*outline)[2];
		char unknown50[0x38];
		char __pad1[0x8];
	};

	struct Glasses
	{
		XHash name;
		std::uint32_t entryCount;
		char __pad0[0x4];
		GlassEntry* entries;
		std::uint8_t* data;
		std::uint32_t dataSize;
		char __pad1[0x4];
		std::uint32_t limits[9];
		char __pad2[0x4];
	};

	enum TriggerEntryType : std::uint16_t
	{
		TRIGGER_ENTRY_TYPE_STRING = 2,
		TRIGGER_ENTRY_TYPE_VECTOR = 3,
		TRIGGER_ENTRY_TYPE_HASH = 4,
		TRIGGER_ENTRY_TYPE_FLOAT = 5,
		TRIGGER_ENTRY_TYPE_INT = 6,
	};

	union TriggerEntryValue
	{
		const char* string;
		float vector[3];
		XHash hash;
		float number;
		std::uint32_t integer;
	};

	struct TriggerEntry
	{
		const char* key;
		TriggerEntryValue value;
		TriggerEntryType type;
		char __pad0[0x6];
	};

	struct TriggerGroup
	{
		std::uint32_t entryCount;
		char __pad0[0x4];
		TriggerEntry* entries;
		std::int32_t clipModel;
		std::uint32_t unknown14;
		float origin[3];
		char __pad1[0xC];
	};

	struct TriggerModel
	{
		std::uint32_t contents;
		std::uint16_t hullCount;
		std::uint16_t firstHull;
	};

	struct TriggerHull
	{
		float midPoint[3];
		float halfSize[3];
		std::uint32_t contents;
		std::uint16_t slabCount;
		std::uint16_t firstSlab;
	};

	struct TriggerSlab
	{
		float dir[3];
		float midPoint;
		float halfSize;
	};

	struct TriggerList
	{
		XHash name;
		std::uint32_t modelCount;
		char __pad0[0x4];
		TriggerModel* models;
		std::uint32_t hullCount;
		char __pad1[0x4];
		TriggerHull* hulls;
		std::uint32_t slabCount;
		char __pad2[0x4];
		TriggerSlab* slabs;
		std::uint64_t groupCount;
		TriggerGroup* groups;
	};

	struct XAnimPartTransFrames
	{
		float mins[3];
		float size[3];
		union
		{
			std::uint8_t (*byteFrames)[3];
			std::uint16_t (*shortFrames)[3];
		} frames;
	};

	struct XAnimPartTrans
	{
		std::uint16_t size;
		std::uint8_t smallTrans;
		char __pad0[0x5];
		union
		{
			XAnimPartTransFrames frames;
			float frame0[3];
		} u;
	};

	struct XAnimDeltaPartQuat2
	{
		std::uint16_t size;
		char __pad0[0x6];
		union
		{
			std::int16_t (*frames)[2];
			std::int16_t frame0[2];
		} u;
	};

	struct XAnimDeltaPartQuat
	{
		std::uint16_t size;
		char __pad0[0x6];
		union
		{
			std::int16_t (*frames)[4];
			std::int16_t frame0[4];
		} u;
	};

	struct XAnimDeltaPart
	{
		XAnimPartTrans* trans;
		XAnimDeltaPartQuat2* quat2;
		XAnimDeltaPartQuat* quat;
	};

	struct XAnimRecord32
	{
		char __pad0[0x20];
	};

	struct XAnimNotify
	{
		union
		{
			XHash effect;
			XHash sound;
		};

		std::uint32_t text; // name of a rumble or of a notify
		std::uint32_t boneName;
		char __pad1[0x4];
		std::uint32_t type;
		float time;
		char __pad2[0x4];
	};

	struct XAnimRecord24
	{
		char __pad0[0x18];
	};

	struct XAnimBoneTrack
	{
		std::uint16_t count;
		char __pad0[0x6];
		std::uint16_t* indices;
		float (*values)[3];
	};

	struct XAnimExtraRecord
	{
		char __pad0[0x16];
	};

	struct XAnimExtra
	{
		XAnimExtraRecord* records;
		std::int32_t recordCount;
		char __pad0[0x5C];
	};

	struct XAnim
	{
		std::uint64_t* names;
		std::uint32_t* boneNames;
		XAnimBoneTrack* boneTracks;
		XAnimDeltaPart* deltaPart;
		XAnimRecord32* records1;
		std::uint64_t* values2;
		XAnimRecord24* records3;
		XAnimNotify* notifies;
		XAnimNotify* shutdownNotifies;
		XAnimNotify* startupNotifies;
		XAnimExtra* extra;
		std::uint8_t* dataByte;
		std::uint8_t* dataByte2;
		std::uint8_t* dataByte3;
		XHash name;
		std::uint32_t* dataInt;
		std::uint32_t* dataInt2;
		std::uint16_t* dataShort;
		std::uint16_t* dataShort2;
		std::uint8_t* indices;
		char __pad0[0x8];
		StreamKey* streamKey;
		float framerate;
		float frequency;
		char __pad1[0x8];
		std::uint32_t indexCount;
		std::uint32_t records1Count;
		std::uint32_t values2Count;
		std::uint32_t dataShort2Count;
		char __pad2[0x4];
		std::uint32_t dataByteCount;
		std::uint32_t dataIntCount;
		std::uint32_t dataShortCount;
		std::uint32_t dataByte2Count;
		std::uint32_t dataByte3Count;
		std::uint32_t dataInt2Count;
		std::uint16_t boneCounts[9];
		std::uint16_t boneNameCount;
		std::uint16_t notifyCount;
		char __pad4[0x2];
		std::uint16_t numframes;
		std::uint16_t nameCount;
		char __pad5[0x6];
		bool looping;
		char __pad7[0x2];
		std::uint8_t assetType;
		char __pad8[0x3];
		std::uint8_t records3Count;
		std::uint8_t shutdownNotifyCount;
		std::uint8_t startupNotifyCount;
		char __pad9[0x8];
	};

	struct DestructibleStageRecord
	{
		XHash name; // effect, sound alias or notify
		scr_string_t kind;
		scr_string_t unknownC;
		scr_string_t tag;
		scr_string_t unknown14;
	};

	struct DestructibleStage
	{
		XHash notify;
		PhysPreset* physPreset;
		DestructibleStageRecord* records;
		FxEffectDef* effect;
		scr_string_t names[6]; // shown bone, cosmetic bones
		float breakHealth;
		float maxTime;
		std::uint32_t flags;
		std::uint32_t recordCount;
	};

	struct DestructiblePiece
	{
		DestructibleStage stages[7];
		std::uint8_t parentPiece;
		char __pad0[0x3];
		float parentDamage;
		float damageScales[5]; // bullet, explosive, melee, impact, entity
		char __pad1[0xC];
		scr_string_t name;
		char __pad5[0x4];
		PhysConstraints* physConstraints;
		std::int32_t health;
		char __pad2[0xC];
		FxEffectDef* effect;
		char __pad3[0x8];
		scr_string_t name2;
		char __pad4[0x4];
	};

	struct DestructibleDef
	{
		XHash name;
		XModel* models[3];
		std::int32_t pieceCount;
		char __pad0[0x4];
		DestructiblePiece* pieces;
		char __pad1[0x8];
	};

	enum ScriptBundleKey : std::uint64_t
	{
		SCRIPT_BUNDLE_KEY_MODEL = 0x1DE543933E6E703A,
	};

	struct ScriptBundleKeyValue
	{
		std::uint64_t key;
		XHash hashValue;
		char __pad0[0x4];
		scr_string_t stringValue;
		char __pad1[0x8];
	};

	struct ScriptBundleObject;

	struct ScriptBundleObjectList
	{
		char __pad0[0x10];
		std::uint64_t objectCount;
		ScriptBundleObject* objects;
	};

	struct ScriptBundleObject
	{
		std::uint64_t keyValueCount;
		ScriptBundleKeyValue* keyValues;
		std::uint64_t listCount;
		ScriptBundleObjectList* lists;
	};

	struct ScriptBundle
	{
		XHash name;
		char __pad0[0x8];
		ScriptBundleObject object;
	};

	struct EntityList
	{
		XHash name;
		std::uint64_t groupCount;
		TriggerGroup* groups;
	};

	struct CpuOcclusionEntry
	{
		char __pad0[0x1C];
		scr_string_t name;
		std::uint64_t count1;
		std::uint32_t (*data1)[3];
		std::uint64_t count2;
		std::uint16_t* data2;
		std::uint64_t count3;
		std::uint16_t* data3;
	};

	struct CpuOcclusionRecord
	{
		char __pad0[0x28];
	};

	struct CpuOcclusionBuffer
	{
		std::uint64_t dataSize;
		std::uint8_t* data;
		std::uint64_t count1;
		std::uint32_t* data1;
		std::uint64_t count2;
		std::uint32_t* data2;
	};

	struct CpuOcclusionData
	{
		XHash name;
		std::uint64_t entryCount;
		CpuOcclusionEntry* entries;
		std::uint64_t records1Count;
		CpuOcclusionRecord* records1;
		std::uint64_t records2Count;
		CpuOcclusionRecord* records2;
		std::uint64_t nameCount;
		scr_string_t* names;
		CpuOcclusionBuffer buffer1;
		CpuOcclusionBuffer buffer2;
		std::uint8_t (*runtimeData1)[16];
		std::uint32_t* runtimeData2;
	};

	enum ComPrimaryLightType : std::uint32_t
	{
		COM_PRIMARY_LIGHT_TYPE_SPOT = 2,
		COM_PRIMARY_LIGHT_TYPE_AREA = 4,
	};

	struct ComPrimaryLight
	{
		float projection[16];
		ComPrimaryLightType type;
		std::uint8_t isBoxed;
		std::uint8_t coneEnabled;
		char __pad0[0x22];
		float origin[3];
		float dir[3];
		float widthAxis[3];
		float heightAxis[3];
		float boxAxes[3][3];
		float boxCenter[3];
		float color[3];
		char __pad2[0x8];
		float cosHalfFovOuter;
		float feather;
		float reflectorEfficiency;
		float radius;
		float fade;
		float apexOffset[2];
		float emitterSize[2];
		float boxMax[3];
		float boxMin[3];
		float boxMaxRamp[3];
		float boxMinRamp[3];
		char __pad4[0xC];
		float shadowNear;
		std::uint32_t shadowMapSize;
		std::uint32_t shadowMode; // 0 none
		char __pad4a[0x1C];
		float cookieTransform[2][4];
		char cookieName[64];
		float cookieAngle;
		float cookieRotation;
		float cookieScale[2];
		float cookieScroll[2];
		float cookieOffset[2];
		std::uint8_t castsShadow;
		std::uint8_t castsDynamicShadow;
		char __pad4c[0x1A];
		float lodFadeRange;
		float lodFadeStart;
		char __pad5[0x10];
		float boundsMin[3];
		float boundsMax[3];
		char __pad5b[0x2C];
		std::uint32_t lightState; // TODO: survey: 1 on 12 night lamps of mp_nuketown6, 0 in maps with one state
		float colorScale;
		char __pad5c[0x4];
		std::uint64_t animation; // FX_ELEM_TYPE_LIGHT_ANIMATION
		char __pad5d[0x30];
		GfxImage* image;
		char __pad6[0x8];
	};

	struct FxLightDef
	{
		XHash name;
		ComPrimaryLight light;
	};

	struct ComRecord20
	{
		char __pad0[0x14];
	};

	struct ComRecord28
	{
		char __pad0[0x1C];
	};

	template <typename T>
	struct ComRecordGroup
	{
		char __pad0[0x8];
		std::uint32_t recordCount;
		char __pad1[0x4];
		T* records;
	};

	struct ComWorld
	{
		XHash name;
		char __pad0[0x4];
		std::uint32_t primaryLightCount;
		ComPrimaryLight* primaryLights;
		std::uint32_t groups20Count;
		char __pad1[0x4];
		ComRecordGroup<ComRecord20>* groups20;
		std::uint32_t values1Count;
		char __pad2[0x4];
		std::uint32_t* values1;
		std::uint32_t values2Count;
		char __pad3[0x4];
		std::uint32_t* values2;
		std::uint32_t groups28Count;
		char __pad4[0x4];
		ComRecordGroup<ComRecord28>* groups28;
	};

	struct WindDef
	{
		XHash name;
		std::uint32_t unknown8;
		float unknownC;
		float direction; // radians
		float unknown14;
		float speed; // units a second
		char __pad0[0x64];
	};

	struct ZBarrierBoard
	{
		XModel* models[3];
		char __pad0[0x20];
		FxEffectDef* effects[2];
		char __pad1[0x40];
	};

	struct ZBarrier
	{
		XHash name;
		char __pad0[0x70];
		XModel* model;
		ZBarrierBoard boards[6];
	};

	assert_sizeof(ZBarrierBoard, 0x88);
	assert_sizeof(ZBarrier, 0x3B0);

	struct StreamerHintGroup
	{
		char __pad0[0x14];
		std::int32_t entryCount;
		std::uint32_t (*entries)[2];
		std::int32_t indexCount;
		char __pad1[0x4];
		std::uint16_t* indices;
		std::int32_t valueCount;
		char __pad2[0x4];
		std::uint32_t (*values)[2];
	};

	struct StreamerHint
	{
		XHash name;
		std::int32_t recordCount;
		char __pad0[0x4];
		std::uint8_t (*records)[0x18];
		std::int32_t groupCount;
		char __pad1[0x4];
		StreamerHintGroup* groups;
	};

	assert_sizeof(StreamerHintGroup, 0x40);
	assert_sizeof(StreamerHint, 0x28);

	struct FeatureTable
	{
		XHash name;
		char __pad0[0x8];
	};

	struct WeaponFrontend
	{
		XHash name;
		ScriptBundleObject bundle;
	};

	struct PlaylistInfo
	{
		char __pad0[0x18];
	};

	struct PlaylistSettingString
	{
		char __pad0[0x8];
		const char* string;
	};

	struct PlaylistSettingValue
	{
		char __pad0[0x10];
	};

	struct PlaylistSetting
	{
		char __pad0[0x10];
		const char* name;
		char __pad1[0x8];
		std::int32_t stringCount;
		PlaylistSettingString* strings;
		std::uint32_t valueCount;
		PlaylistSettingValue* values;
		char __pad2[0x8];
	};

	struct PlaylistSettingGroup
	{
		char __pad0[0x28];
		PlaylistSetting* settings;
		std::int32_t settingCount;
	};

	struct PlaylistString
	{
		char __pad0[0x10];
		const char* string;
	};

	struct PlaylistVariant
	{
		PlaylistInfo* info;
		PlaylistSettingGroup* settingGroup;
		char __pad0[0x8];
	};

	struct Playlist
	{
		char __pad0[0x28];
		const char* string0;
		GfxImage* images[6];
		char __pad1[0x58];
		const char* string1;
		char __pad2[0x38];
		PlaylistString* strings;
		std::int32_t stringCount;
		PlaylistSetting* settings;
		std::int32_t settingCount;
		PlaylistVariant* variants;
		std::int32_t variantCount;
		char __pad3[0x8];
		ScriptBundleObject bundle;
	};

	struct PlaylistSet
	{
		char __pad0[0x28];
		Playlist* playlists;
		std::int32_t playlistCount;
	};

	struct Playlists
	{
		XHash name;
		char __pad0[0x10];
		PlaylistInfo** infos;
		std::int32_t infoCount;
		PlaylistSettingGroup** settingGroups;
		std::int32_t settingGroupCount;
		PlaylistSet* sets;
		std::int32_t setCount;
	};

	assert_sizeof(WeaponFrontend, 0x28);
	assert_sizeof(PlaylistSetting, 0x48);
	assert_sizeof(PlaylistSettingGroup, 0x38);
	assert_sizeof(PlaylistString, 0x18);
	assert_sizeof(PlaylistVariant, 0x18);
	assert_sizeof(Playlist, 0x150);
	assert_sizeof(PlaylistSet, 0x38);
	assert_sizeof(Playlists, 0x48);

	struct PlaylistScheduleEntry
	{
		char __pad0[0x14];
		std::int32_t valueCount;
		std::uint64_t* values;
	};

	struct PlaylistSchedule
	{
		XHash name;
		char __pad0[0x18];
		std::int32_t entryCount;
		PlaylistScheduleEntry* entries;
	};

	struct ArenaSeasonName
	{
		char text[0x32];
	};

	struct ArenaSeason
	{
		char __pad0[0x8];
		ArenaSeasonName* seasonName;
		std::uint64_t* values;
		std::int32_t valueCount;
	};

	struct ArenaSeasonRange
	{
		char __pad0[0x10];
	};

	struct ArenaSeasons
	{
		XHash name;
		char __pad0[0x18];
		ArenaSeason* seasons;
		std::int32_t seasonCount;
		ArenaSeasonRange* ranges;
		std::int32_t rangeCount;
	};

	struct ScenarioItem
	{
		char __pad0[0xD0];
	};

	struct ScenarioGroup
	{
		char __pad0[0x18];
		std::uint64_t valueCount;
		std::uint64_t* values;
		char __pad1[0x8];
	};

	struct Scenario
	{
		XHash name;
		std::uint64_t itemCount;
		ScenarioItem* items;
		std::uint64_t groupCount;
		ScenarioGroup* groups;
	};

	assert_sizeof(PlaylistScheduleEntry, 0x20);
	assert_sizeof(PlaylistSchedule, 0x30);
	assert_sizeof(ArenaSeason, 0x20);
	assert_sizeof(ArenaSeasons, 0x40);
	assert_sizeof(ScenarioGroup, 0x30);
	assert_sizeof(Scenario, 0x28);

	struct RenderTargetNode
	{
		char __pad0[0x8];
		RenderTargetNode* next;
		char __pad1[0x20];
	};

	struct RenderTargetDef
	{
		char __pad0[0x18];
		RenderTargetDef* child;
		RenderTargetNode* nodes;
		char __pad1[0x28];
	};

	struct RenderTargetEntry
	{
		char __pad0[0x10];
		RenderTargetDef* def;
		std::uint64_t defCount;
		RenderTargetDef** defs;
	};

	struct RenderTargets
	{
		XHash name;
		std::uint64_t entryCount;
		RenderTargetEntry* entries;
	};

	assert_sizeof(RenderTargetNode, 0x30);
	assert_sizeof(RenderTargetDef, 0x50);
	assert_sizeof(RenderTargetEntry, 0x28);
	assert_sizeof(RenderTargets, 0x18);

	struct HwPlatformList
	{
		std::uint64_t count;
		std::uint8_t (*values)[0x10];
	};

	struct HwPlatform
	{
		XHash name;
		HwPlatformList lists[5];
		char __pad0[0x10];
	};

	assert_sizeof(HwPlatform, 0x68);

	struct RumbleGraph
	{
		XHash name;
		float knots[16][2];
		std::uint16_t knotCount;
	};

	struct RumbleInfo
	{
		XHash name;
		int duration;
		float range;
		RumbleGraph* highRumbleGraph;
		RumbleGraph* lowRumbleGraph;
		char __pad1[0x20];
		scr_string_t tagName;
		char __pad2[0x5C];
	};

	assert_sizeof(RumbleGraph, 0x90);
	assert_sizeof(RumbleInfo, 0xA0);

	struct BlackboardEntry
	{
		char __pad0[0x8];
		std::int32_t type;
		char __pad1[0x4];
		std::uint8_t* value;
		char __pad2[0x18];
		std::uint64_t* values;
		std::int32_t valueCount;
		char __pad3[0xC];
	};

	assert_sizeof(BlackboardEntry, 0x48);

	struct Blackboard
	{
		XHash name;
		BlackboardEntry* entries;
		std::int32_t entryCount;
		char __pad0[0x4];
	};

	assert_sizeof(Blackboard, 0x18);

	struct DDLMember
	{
		char __pad0[0x20];
	};

	struct DDLRecord
	{
		char __pad0[0x10];
	};

	struct DDLStruct
	{
		char __pad0[0xC];
		std::int32_t memberCount;
		DDLMember* members;
		DDLRecord* tableA;
		std::int32_t tableACount;
		char __pad1[0x4];
		DDLRecord* tableB;
		std::int32_t tableBCount;
		char __pad2[0x4];
	};

	assert_sizeof(DDLStruct, 0x38);

	struct DDLEnum
	{
		char __pad0[0x8];
		DDLRecord* members;
		std::int32_t memberCount;
		char __pad1[0x4];
		std::uint64_t* values;
		std::int16_t valueCount;
		char __pad2[0x6];
	};

	assert_sizeof(DDLEnum, 0x28);

	struct DDLDef
	{
		char __pad0[0x20];
		DDLStruct* structs;
		DDLEnum* enums;
		DDLDef* next;
		char __pad1[0x8];
		std::int32_t structCount;
		std::int32_t enumCount;
		char __pad2[0x10];
	};

	assert_sizeof(DDLDef, 0x58);

	struct DDLFile
	{
		XHash name;
		char __pad0[0x8];
		DDLDef* ddlDef;
	};

	assert_sizeof(DDLFile, 0x18);

	struct LightingImageRef
	{
		char __pad0[0x18];
		GfxImage* image;
		char __pad1[0x8];
	};

	struct LightingProbe
	{
		StreamKey* streamKey;
		std::uint32_t* values1;
		std::uint32_t* values2;
		char __pad0[0x4];
		std::uint32_t valueCount;
		char __pad1[0x30];
		LightingImageRef* imageRef1;
		GfxBuffer* buffer;
		LightingImageRef* imageRef2;
	};

	struct LightingProbeSlot
	{
		char __pad0[0x60];
		LightingProbe* probe;
		char __pad1[0x8];
	};

	struct LightingProbeSet
	{
		char __pad0[0x10];
		LightingProbeSlot slots[4];
	};

	struct LightingVolumeProbeSlot
	{
		char __pad0[0x70];
		LightingProbe* probe;
		char __pad1[0x8];
	};

	struct LightingProbeConfig
	{
		float origin[3];
		float rotation[3][3];
		float sizeMin[3];
		float sizeMax[3];
		float cullOrigin[3];
		float cullRadius;
		float resolution;
		std::uint32_t gridDensity;
		std::uint32_t gridDim[3];
		float evcomp;
		float brightnessAdjust;
		float aoRange;
		float aoStrength;
		float aoStrengthDoubleSided;
		float aoPower;
		bool inpaintOccludedRays;
		std::uint32_t planeCount;
		float clipPlanes[6][4];
		std::uint32_t guid;
		bool isDynamic;
		bool isVolumetric;
		bool isOverride;
		std::uint32_t debugIndex[3];
		std::uint32_t debugPhase;
		std::uint32_t debugLineIndex;
		std::uint32_t unknown108;
	};

	struct LightingReflectionProbe
	{
		float exposure;
		float avgCubeColor[3];
		float volumeCoordMul[3][3];
		float volumeCoordAdd[3][3];
		std::uint16_t firstBlend;
		std::uint16_t numBlends;
		LightingProbeConfig config;
		float exploderFade[2];
		bool exploderDisabled[2];
		std::int32_t umbraId;
	};

	struct LightingProbeBlend
	{
		float origin[3];
		float rotation[3][3];
		float sizeMin[3];
		float sizeMax[3];
		float blendMins[3];
		float blendMaxs[3];
		std::uint32_t faceCount;
		float faces[24][4];
		float blends[24];
		float cullOrigin[3];
		float cullRadius;
		float evcomp;
		bool negative;
	};

	struct LightingVolumeGroup
	{
		std::uint64_t imageCount;
		GfxImage** images;
		LightingReflectionProbe* probes;
		LightingProbeBlend* blends;
		CpuOcclusionBuffer buffer;
		std::uint32_t localProbeCount;
		std::uint32_t blendCount;
	};

	struct LightingImageTriple
	{
		GfxImage* images[3];
		char __pad0[0x8];
	};

	struct LightingImageTripleList
	{
		std::uint64_t tripleCount;
		LightingImageTriple* triples;
	};

	struct LightingModelRef
	{
		XModel* model;
		char __pad0[0x10];
		GfxImage* image;
		Klf* klf;
	};

	struct LightingGridCell // weight in the grid (0x7FF6E09135A0)
	{
		float origin[3];
		float halfSize[3];
		float blendMins[3];
		float blendMaxs[3];
		float angles[3];
		std::uint32_t planeCount;
		float (*planes)[4]; // in place of the box
		bool isNegative;
		char __pad0[0x7];
	};

	struct LightingGridPoint
	{
		std::uint16_t sh[4]; // mean, y, z, x
		std::uint32_t color;
	};

	struct LightingGrid
	{
		float origin[3];
		float halfSize[3];
		float angles[3];
		float exposureScale; // light that the exposure meter takes at the eye
		float radiusSquared;
		std::uint16_t sizeX;
		std::uint16_t sizeY;
		std::uint16_t sizeZ;
		std::uint16_t cellCount;
		char __pad0[0x4];
		LightingGridPoint* points;
		LightingGridCell* cells;
		bool isOverride;
		char __pad1[0x7];
	};

	struct LightingGridTableEntry
	{
		std::uint32_t first;
		std::uint32_t count;
	};

	struct LightingGridSet
	{
		std::uint32_t gridCount;
		char __pad0[0x4];
		LightingGrid* grids;
		float mins[3];
		float maxs[3];
		std::uint32_t tableSize;
		std::uint32_t valueCount;
		LightingGridTableEntry* table;
		std::uint32_t* values;
	};

	struct LightingAtmosphere
	{
		float unitsToMeters;
		float groundRadius;
		float topRadius;
		float altitudeOffset;
		char __pad0[0x10];
		float rayleighHeight;
		float mieHeight;
		char __pad1[0x84];
		float rayleighExtinction[9];
		float mieExtinction;
		char __pad2[0x28];
		float wavelengthToXyz[9][3];
		float xyzToRgb[3][3];
	};

	struct LightingSeaWater // CorePbrSeaWaterConstants (0x7FF6E453F7F0)
	{
		float scattering[3]; // per unit
		float level;
		float absorption[3];
		float phase;
		float ambientColor[3];
		float skyShare; // of the ambient colour
		float fogDistance;
		float fogColor[3];
		float depth;
		float bounds[4]; // x0, x1, y0, y1
		float sunColor[3];
		bool enabled;
		char __pad0[0x3];
	};

	assert_sizeof(LightingSeaWater, 0x64);

	struct LightingVolumeState
	{
		float sunShadowDistance;
		char __pad0[0x38];
		float sunYaw;
		float sunPitch;
		char __pad1[0x8];
		float sunColor[3];
		float sunIntensity;
		char __pad2[0x4C];
		float exposureWhite[3];
		float exposureAutoWhite; // share of the measured white
		float exposureEvMin;
		float exposureEvMax;
		float exposureCurveWeight;
		std::uint16_t exposureCompensation[256]; // halves, EV -32..32
		char __pad3[0x228];
		float sunCookieIntensity;
		char sunCookieName[64];
		float sunCookieScale;
		float sunCookieAngle;
		float sunCookieRotation;
		float sunCookieOffset[2];
		float sunCookieScroll[2];
		std::uint32_t sunCookieIndex; // set at load
		float sunVolumetricCookieIntensity;
		char __pad4[0x24];
		LightingAtmosphere atmosphere;
		char __pad5[0x20];
		float unknown724[17];
		LightingSeaWater seaWater;
		float unknown7CC[10];
		char __pad7[0x30];
	};

	struct LightingVolume
	{
		char __pad0[0x10];
		LightingVolumeState states[4];
		char __pad1[0x40];
		LightingVolumeProbeSlot probeSlots[4];
		GfxImage* images[4];
		std::uint32_t valueCount;
		char __pad2[0x4];
		std::uint16_t* values;
		CpuOcclusionBuffer occlusionBuffer;
		LightingVolumeGroup groups[4];
		LightingImageTripleList imageTripleLists[4];
		LightingModelRef modelRefs[4];
		LightingGridSet gridSets[4];
		char __pad3[0x20];
	};

	struct LightingImageSet
	{
		char __pad0[0x50];
		GfxImage* images[6];
	};

	struct LightingWindRef
	{
		char __pad0[0x20];
		WindDef* windDef;
	};

	struct LightingImageRecord
	{
		GfxImage* image;
		char __pad0[0x30];
	};

	struct LightingImagePairRecord
	{
		GfxImage* images[2];
		char __pad0[0x18];
		std::uint32_t valueCount;
		char __pad1[0x4];
		std::uint32_t* values;
	};

	struct LightingImageValuesRecord
	{
		GfxImage* image;
		char __pad0[0x8];
		std::uint32_t valueCount;
		char __pad1[0x4];
		std::uint32_t* values1;
		std::uint32_t* values2;
		std::uint32_t* values3;
	};

	struct LightingImageRecordLarge
	{
		GfxImage* image;
		char __pad0[0x78];
	};

	struct Lighting
	{
		XHash name;
		std::uint32_t primaryLightCount;
		char __pad0[0x4];
		ComPrimaryLight* primaryLights;
		std::uint32_t groups20Count;
		char __pad1[0x4];
		ComRecordGroup<ComRecord20>* groups20;
		std::uint32_t groups28Count;
		char __pad2[0x4];
		ComRecordGroup<ComRecord28>* groups28;
		std::uint32_t volumeCount;
		char __pad3[0x4];
		LightingVolume* volumes;
		std::uint32_t values1Count;
		char __pad4[0x4];
		std::uint8_t (*values1)[16];
		std::uint32_t* volumeValues;
		std::uint32_t values2Count;
		char __pad5[0x4];
		std::uint32_t* values2;
		GfxImage* images[4];
		std::uint32_t probeSetCount;
		char __pad6[0x4];
		LightingProbeSet* probeSets;
		std::uint32_t values3Count;
		char __pad7[0x4];
		std::uint8_t (*values3)[16];
		std::uint64_t records1Count;
		std::uint8_t (*records1)[0x270];
		std::uint64_t values4Count;
		std::uint8_t (*values4)[16];
		std::uint64_t imageSetCount;
		LightingImageSet* imageSets;
		std::uint64_t values5Count;
		std::uint8_t (*values5)[16];
		std::uint64_t records2Count;
		std::uint8_t (*records2)[0x28];
		std::uint64_t values6Count;
		std::uint8_t (*values6)[16];
		std::uint32_t records3Count;
		char __pad8[0x4];
		std::uint8_t (*records3)[0x90];
		std::uint64_t records4Count;
		std::uint8_t (*records4)[0xE0];
		char __pad9[0x18];
		std::uint64_t records5Count;
		std::uint8_t (*records5)[0x168];
		std::uint64_t values7Count;
		std::uint8_t (*values7)[16];
		std::uint32_t values8Count;
		char __pad10[0x4];
		std::uint8_t (*values8)[16];
		std::uint32_t imageRecordCount;
		char __pad11[0x4];
		LightingImageRecord* imageRecords;
		std::uint32_t imagePairRecordCount;
		char __pad12[0x4];
		LightingImagePairRecord* imagePairRecords;
		std::uint32_t imageValuesRecordCount;
		char __pad13[0x4];
		LightingImageValuesRecord* imageValuesRecords;
		std::uint32_t imageRecordLargeCount;
		char __pad14[0x4];
		LightingImageRecordLarge* imageRecordsLarge;
		std::uint64_t windRefCount;
		LightingWindRef* windRefs;
		std::uint64_t values9Count;
		std::uint8_t (*values9)[16];
	};

	struct TerrainMesh
	{
		std::uint8_t* data1;
		char __pad0[0x40];
		std::uint8_t* data2;
		char __pad1[0x1C];
		std::uint32_t data1Size;
		std::uint32_t data2Size;
		std::uint32_t valueCount;
		std::uint16_t* values;
		char __pad2[0x18];
		StreamKey* streamKey;
		char __pad3[0x38];
	};

	struct TerrainMeshMaterial
	{
		char __pad0[0x48];
		Material* material;
		char __pad1[0x10];
	};

	struct TerrainCellMaterial
	{
		char __pad0[0x48];
		Material* material;
		char __pad1[0x40];
	};

	struct TerrainCell
	{
		TerrainCellMaterial* cellMaterial;
		TerrainMesh mesh;
		char __pad0[0x80];
	};

	struct TerrainCellGrid
	{
		std::uint32_t sizeX;
		std::uint32_t sizeY;
		TerrainCell* cells;
	};

	struct TerrainCellGridList
	{
		std::uint32_t gridCount;
		char __pad0[0x4];
		TerrainCellGrid* grids;
	};

	enum TerrainLayerFlags : std::uint32_t
	{
		TERRAIN_LAYER_FLAG_SOFT_LIGHT_TINT = 0x100,
		TERRAIN_LAYER_FLAG_SOFT_LIGHT_COLOR = 0x200,
	};

	struct TerrainLayer
	{
		Material* material;
		std::uint8_t (*data)[0x16];
		float texCoordAxes[2][4];
		char __pad0[0xE];
		std::uint8_t unknown3E;
		char __pad1[0x21];
		std::uint32_t flags; // TerrainLayerFlags
		char __pad2[0x28];
		float perceptualRoughnessRange[2];
		float colorTint[3];
		char __pad3[0x90];
	};

	static_assert(offsetof(TerrainLayer, flags) == 0x60);
	static_assert(offsetof(TerrainLayer, perceptualRoughnessRange) == 0x8C);

	struct TerrainTile
	{
		std::uint32_t meshCount;
		char __pad0[0x4];
		TerrainMesh* meshes;
		TerrainMeshMaterial* meshMaterials;
		std::uint32_t indexCount;
		char __pad1[0x4];
		std::uint16_t* indices;
		char __pad2[0x18];
		TerrainCellGridList cellGrids;
		char __pad3[0x60];
		float mins[3];
		float maxs[3];
		std::uint32_t values1Count;
		char __pad4[0x4];
		std::uint32_t* values1;
		char __pad5[0x18];
		float cellSize; // of its regions and its layer indices
		char __pad6[0x14];
		std::uint64_t layerCount;
		TerrainLayer* layers;
		char __pad7[0x40];
		std::uint64_t values2Count;
		std::uint8_t (*values2)[8];
		GfxImage* image1;
		GfxImage* image2;
		GfxImage* image3;
		std::uint64_t imageCount;
		GfxImage** images;
		GfxImage* layerIndices; // R8_UINT
		GfxImage* image5;
		char __pad8[0x10];
		std::uint64_t values3Count;
		std::uint16_t* values3;
		GfxImage* groundColor;
		GfxImage* groundNormal;
		char __pad9[0x8];
	};

	static_assert(offsetof(TerrainTile, mins) == 0xB0);
	static_assert(offsetof(TerrainTile, cellSize) == 0xF0);
	static_assert(offsetof(TerrainTile, layerCount) == 0x108);

	struct TerrainRegionPart
	{
		float mins[3];
		float maxs[3];
		char __pad0[0x8];
		std::uint16_t bitCount;
		std::uint16_t width;
		std::uint16_t height;
		char __pad1[0x2];
		std::uint16_t* values;
		std::uint8_t* bits;
		std::uint8_t* data;
		char __pad2[0x4];
		std::uint16_t paletteCount;
		std::uint16_t bitsPerSample;
		std::uint32_t dataSize;
		char __pad3[0x4];
	};

	struct TerrainRegion
	{
		std::uint32_t partCount;
		std::uint32_t partCountX;
		std::uint32_t partCountY;
		char __pad0[0xC];
		TerrainRegionPart* parts;
		float mins[3];
		float maxs[3];
		char __pad1[0x2C];
		float heightStepsPerUnit;
		float origin[3];
		float cellSize;
		char __pad2[0x1C];
		float heightScale;
		std::uint8_t (**entries)[0x18];
		std::uint32_t entryCount;
		char __pad3[0xC];
	};

	struct TerrainRegionList
	{
		char __pad0[0x3C];
		std::uint32_t regionCount;
		TerrainRegion* regions;
	};

	struct TerrainBlend
	{
		char __pad0[0x68];
		std::uint64_t values1Count;
		std::uint32_t* values1;
		std::uint64_t values2Count;
		std::uint32_t* values2;
		char __pad1[0x48];
		GfxImage* image;
		char __pad2[0x28];
	};

	struct TerrainPatch
	{
		char __pad0[0x10];
		std::uint64_t valueCount;
		std::uint8_t (*values)[0x3C];
		char __pad1[0x58];
	};

	struct WeatherGrimeConsts
	{
		float rain;
		float windSpeed;
		float windDirSin;
		float windDirCos;
		float weatherTile;
		float weatherVector[3];
		float weatherVector2[3];
		float puddles;
		float weatherTint[3];
		float wetness;
		float weatherTint2[3];
		float coverage;
		float weatherRoughnessRange[2];
		float weatherRoughnessRange2[2];
	};

	struct WeatherGrimeImages
	{
		GfxImage* roughnessMap;
		GfxImage* colorMap;
		GfxImage* normalMap;
		GfxImage* roughnessMap2;
		GfxImage* colorMap2;
		GfxImage* normalMap2;
	};

	struct TerrainWeatherGrime
	{
		float wldOrigin[3];
		float wldSize[3];
		GfxImage* blendMap;
		GfxImage* indexMap; // layer 0 is none
		GfxBuffer* layers; // WeatherGrimeConsts
		std::uint64_t layerCount;
		WeatherGrimeImages* layerImages;
	};

	struct TerrainGfx
	{
		XHash name;
		std::uint32_t tileCount;
		char __pad0[0x4];
		TerrainTile* tiles;
		char __pad1[0x18];
		std::uint64_t imageCount;
		GfxImage** images;
		std::uint64_t values1Count;
		std::uint32_t* values1;
		char __pad2[0x48];
		TerrainRegionList* regionList;
		std::uint64_t values2Count;
		std::uint8_t (*values2)[64];
		std::uint64_t blendCount;
		TerrainBlend* blends;
		std::uint64_t patchCount;
		TerrainPatch* patches;
		std::uint64_t values3Count;
		std::uint8_t (*values3)[64];
		TerrainWeatherGrime weatherGrime;
		char __pad3[0x8];
	};

	struct StreamerKeyRef
	{
		char __pad0[0x8];
		StreamKey* streamKey;
		char __pad1[0x20];
	};

	struct StreamerBitGrid
	{
		std::uint64_t cellCount;
		std::uint8_t (*cells)[32];
		std::uint8_t* bits;
		char __pad0[0x4];
		std::uint32_t bitRows;
		std::uint32_t bitStride;
		char __pad1[0x4];
		std::uint64_t pairCount;
		std::uint32_t (*pairs)[2];
		std::uint64_t tripleCount;
		std::uint32_t (*triples)[3];
	};

	struct StreamerValueList
	{
		char __pad0[0x8];
		std::uint64_t valueCount;
		std::uint8_t (*values)[36];
	};

	struct StreamerValueLists
	{
		std::uint64_t listCount;
		StreamerValueList* lists;
	};

	struct StreamerSection
	{
		std::uint64_t keyCount;
		StreamerKeyRef* keys;
		StreamerBitGrid bitGrid;
		StreamerValueLists* valueLists;
		std::uint64_t materialCount;
		Material** materials;
		std::uint64_t imageCount;
		GfxImage** images;
		char __pad0[0x28];
	};

	struct StreamerModelEntry
	{
		XModel* model;
		char __pad0[0x8];
	};

	struct StreamerModelLodGroup
	{
		char __pad0[0x38];
		std::uint32_t valueCount;
		char __pad1[0x4];
		std::uint8_t (*values)[0x34];
	};

	struct StreamerModelLod
	{
		std::uint32_t groupCount;
		char __pad0[0x4];
		StreamerModelLodGroup* groups;
	};

	struct StreamerModelSet
	{
		std::uint32_t modelCount;
		char __pad0[0x4];
		StreamerModelEntry* models;
		StreamerModelLod* lods;
		std::uint8_t (*modelData)[32];
		char __pad1[0x8];
		StreamKey* streamKey;
	};

	struct StreamerCell
	{
		char __pad0[0x8];
		StreamerSection section;
		StreamerModelSet modelSet;
		char __pad1[0x20];
	};

	struct StreamerRangeList
	{
		char __pad0[0x18];
		std::uint64_t rangeCount;
		std::uint32_t (*ranges)[2];
	};

	struct StreamerRangeGroup
	{
		char __pad0[0x8];
		std::uint64_t listCount;
		StreamerRangeList* lists;
	};

	struct StreamerPairList
	{
		char __pad0[0x8];
		std::uint64_t pairCount;
		std::uint32_t (*pairs)[2];
	};

	struct StreamerWorld
	{
		XHash name;
		char __pad0[0x8];
		std::uint64_t groupCount;
		StreamerRangeGroup* groups;
		std::uint64_t pairListCount;
		StreamerPairList* pairLists;
		std::uint64_t values1Count;
		std::uint64_t* values1;
		std::uint64_t values2Count;
		std::uint8_t (*values2)[0x28];
		std::uint64_t cellCount;
		StreamerCell* cells;
		std::uint64_t values3Count;
		std::uint8_t (*values3)[32];
		std::uint64_t values4Count;
		std::uint64_t* values4;
		char __pad1[0x30];
		std::uint64_t modelCount;
		XModel** models;
		std::uint64_t dataSize;
		std::uint8_t* data;
		TerrainGfx* terrainGfx;
		Lighting* lighting;
	};

	struct DynModelStateEffect
	{
		FxEffectDef* effect;
		char __pad0[0x8];
		float weight;
		char __pad1[0x4];
	};

	struct DynModel
	{
		DynModelStateEffect stateEffects[5];
		FxEffectDef* effects1[3];
		FxEffectDef* effects2[3];
		ScriptBundleObject bundle;
		XModel* model1;
		XModel* model2;
		PhysPreset* physPreset;
		XHash name;
		char __pad0[0x1C];
		float maxDrawDistance;
		std::int32_t health;
		char __pad1[0x4];
		std::uint32_t flags;
		std::uint32_t contents;
		char __pad2[0x8];
	};

	struct ClipMapPartitionEntry
	{
		XCollision* collision;
		char __pad0[0x48];
	};

	struct ClipMapPartition
	{
		char __pad0[0x18];
		std::uint8_t* data;
		std::uint32_t dataSize;
		char __pad1[0x4];
		ClipMapPartitionEntry* entries;
		std::uint32_t entryCount;
		char __pad2[0xC];
	};

	struct ClipMapModelEntryList
	{
		std::uint8_t (*entries)[0x108];
		char __pad0[0x3C];
		std::uint16_t entryCount;
		char __pad1[0x2];
	};

	struct ClipMapModelData
	{
		std::uint8_t (*values1)[32];
		std::uint8_t (*values2)[64];
		std::uint8_t (*values3)[32];
		char __pad0[0x200];
	};

	struct ClipMapModel
	{
		char __pad0[0x18];
		std::uint8_t (*names)[0x390];
		ClipMapModelEntryList* entryList;
		char __pad1[0x18];
		XModel** models;
		std::uint16_t* modelValues;
		std::uint8_t (*values)[32];
		char __pad2[0x8];
		ClipMapModelData data;
		char __pad3[0x130];
		std::uint32_t* indices;
		std::uint32_t indexCount;
		char __pad4[0x1C];
		std::uint16_t dataCount2;
		char __pad5[0x6];
		std::int16_t dataCount1;
		std::uint8_t modelCount;
		std::uint8_t dataCount3;
		char __pad6[0x1];
		std::uint8_t valueCount;
		char __pad7[0x2];
	};

	struct ClipMapModelList
	{
		ClipMapModel** models;
		std::uint8_t (*values)[16];
		std::uint32_t modelCount;
		char __pad0[0x4];
	};

	struct ClipMapBrush
	{
		float mins[3];
		float maxs[3];
		std::uint32_t flags;
	};

	struct ClipMapBrushVertices
	{
		std::uint32_t firstVertex : 24;
		std::uint32_t vertexCount : 8;
	};

	struct ClipMapMeshLeaf
	{
		float mins[3];
		float maxs[3];
		std::uint32_t firstVertex : 23;
		std::uint32_t firstTriangleLow : 9;
		std::uint32_t firstTriangleHigh : 16;
		std::uint32_t unknown : 1;
		std::uint32_t triangleCount : 5;
		std::uint32_t surface : 10;
	};

	struct ClipMapMesh
	{
		float mins[3];
		float maxs[3];
		std::uint32_t planeCount;
		std::uint32_t brushVertexCount;
		std::uint32_t brushCount;
		char __pad1[0x4];
		std::uint32_t meshVertexCount;
		std::uint32_t meshIndexCount;
		std::uint32_t meshLeafCount;
		char __pad2[0x4];
		std::uint32_t count6;
		char __pad3[0x4];
		float (*planes)[4];
		float (*brushVertices)[3];
		std::uint64_t* bits;
		std::uint8_t* data1;
		std::uint32_t data1Size;
		char __pad4[0x4];
		std::uint32_t* brushFirstPlane;
		ClipMapBrushVertices* brushVertexRanges;
		std::uint32_t* values5;
		ClipMapBrush* brushes;
		float (*meshVertices)[3];
		std::uint8_t* meshIndices;
		std::uint8_t* data3;
		std::uint32_t data3Size;
		char __pad5[0x4];
		ClipMapMeshLeaf* meshLeaves;
		std::uint8_t (*values9)[0x2C];
	};

	struct ClipMapTable
	{
		std::uint64_t* values1;
		std::uint32_t* values2;
		std::uint8_t* data;
		std::uint32_t valueCount;
		std::uint32_t dataSize;
	};

	struct ClipMapDynModel
	{
		DynModel* dynModel;
		float quat[4];
		float origin[3];
		char __pad0[0x8];
		float scale;
		char __pad1[0x30];
	};

	struct ClipMap
	{
		XHash name;
		ClipMapPartition* partitions;
		std::uint32_t* partitionValues;
		ClipMapModel** models1;
		ClipMapModel** models2;
		ClipMapModelList* modelList;
		ClipMapMesh* meshes;
		ClipMapTable* table;
		XCollision** collisions;
		std::uint32_t* values1;
		std::uint16_t* values2;
		std::uint16_t dynModelCount;
		std::uint16_t runtimeCount;
		char __pad0[0x4];
		ClipMapDynModel* dynModels;
		std::uint8_t (*runtime1)[0xF8];
		std::uint8_t (*runtime2)[0x118];
		std::uint8_t (*runtime3)[0x1B8];
		std::uint8_t (*runtime4)[0x2C];
		std::uint8_t (*runtime5)[0x2C];
		PhysConstraint* constraints;
		std::uint8_t (*runtime6)[0x11A0];
		TerrainRegionList* regionList;
		std::uint32_t scriptStrings[0x40];
		std::uint32_t collisionCount;
		std::uint32_t models1Count;
		std::uint32_t models2Count;
		std::uint32_t meshCount;
		std::uint32_t values1Count;
		std::uint32_t values2Count;
		std::uint32_t constraintCount;
		std::uint32_t runtime6Count;
		char __pad1[0x6];
		std::uint16_t partitionCount;
		char __pad2[0x8];
	};

	struct NavMeshEntry
	{
		char __pad0[0x28];
		StreamKey* streamKey;
		char __pad1[0x10];
	};

	struct NavMesh
	{
		XHash name;
		StreamKey* streamKey1;
		char __pad0[0x10];
		std::uint32_t entryCount;
		char __pad1[0x4];
		NavMeshEntry* entries;
		char __pad2[0x18];
		StreamKey* streamKey2;
		char __pad3[0x18];
	};

	struct NavVolumeEntry
	{
		char __pad0[0x8];
		StreamKey* streamKey1;
		char __pad1[0x10];
		StreamKey* streamKey2;
		char __pad2[0x10];
	};

	struct NavVolume
	{
		XHash name;
		std::int32_t entryCount;
		char __pad0[0x4];
		NavVolumeEntry* entries;
	};

	struct GameMapEntity
	{
		std::uint8_t (*values)[12];
		char __pad0[0x6C];
		std::uint16_t valueCount;
		char __pad1[0x3A];
	};

	struct GameMapLinkValues
	{
		std::int32_t count;
		char __pad0[0x4];
		std::uint16_t* values;
	};

	union GameMapLinkData
	{
		void* pointers[2];
		GameMapLinkValues values;
	};

	struct GameMapLink
	{
		std::int32_t type;
		char __pad0[0x4];
		GameMapLinkData data;
	};

	struct GameMapData
	{
		char __pad0[0x4];
		std::uint32_t entityCount;
		GameMapEntity* entities;
		std::uint8_t (*runtimeData)[16];
		std::uint32_t dataSize;
		char __pad1[0x4];
		std::uint8_t* data;
		std::int32_t linkCount;
		char __pad2[0x4];
		GameMapLink* links;
	};

	struct GameMap
	{
		XHash name;
		GameMapData data;
		std::uint8_t (*grid1)[0x1A0008];
		std::uint8_t (*grid2)[0x1A0008];
	};

	struct SAnimData
	{
		std::uint8_t* data;
		char __pad0[0x68];
		std::uint32_t dataSize;
		char __pad1[0xC];
	};

	struct SAnimShot
	{
		std::uint16_t startFrame;
		std::uint16_t endFrame;
		std::uint32_t unknown4;
		scr_string_t name;
	};

	struct SAnim
	{
		const char* name;
		std::uint64_t nameHash;
		SAnimData* data;
		SAnimShot* shots;
		std::uint8_t (*events)[0x1C];
		float mins[3];
		float maxs[3];
		float center[3];
		float radiusSquared;
		std::uint32_t partCount;
		std::uint32_t frameCount;
		float rate;
		scr_string_t unknown5C;
		std::uint16_t flags;
		std::uint16_t shotCount;
		char __pad2[0x4];
		std::uint16_t eventCount;
		char __pad3[0x6];
	};

	struct XCamNotes
	{
		scr_string_t name;
		std::int32_t count;
		std::uint8_t (*values)[0x1C];
	};

	struct XCamKey
	{
		std::int32_t frame;
		float origin[3];
		float rotation[4];
		float fov; // vertical
		float focalLength;
		float focusDistance;
		float fStop;
	};

	assert_sizeof(XCamKey, 0x30);

	struct XCamTrack
	{
		char __pad0[0x8];
		scr_string_t name;
		char __pad1[0x4];
		std::int32_t keyCount;
		char __pad2[0x4];
		XCamKey* keys;
		float farZ;
		float nearZ;
	};

	struct XCamTarget
	{
		char __pad0[0x8];
		scr_string_t names[4];
		char __pad1[0x8];
	};

	struct XCam
	{
		XHash name;
		char __pad0[0x8];
		std::uint8_t flags[8];
		char __pad1[0x4];
		std::int32_t trackCount;
		std::int32_t frameCount;
		std::int32_t framerate;
		std::int32_t nameCount;
		float rotation[4]; // place that the keys belong to
		float origin[3];
		XCamNotes* notes;
		XCamTrack* tracks;
		std::uint8_t (*values1)[16];
		scr_string_t (*names)[2];
		XCamTarget* targets1;
		std::uint8_t target1Count;
		char __pad3[0x7];
		XCamTarget* targets2;
		std::uint8_t target2Count;
		char __pad4[0x7];
		XCamTarget* targets3;
		std::uint8_t target3Count;
		char __pad5[0x1F];
	};

	struct BGCacheInfo
	{
		std::uint64_t type;
		XHash name;
		std::uint64_t asset;
	};

	struct BGCache
	{
		XHash name;
		BGCacheInfo* infos;
		std::uint32_t infoCount;
		char __pad0[0x4];
	};

	template <typename T>
	struct GfxArray
	{
		std::uint32_t count;
		char __pad0[0x4];
		T* values;
	};

	template <typename T>
	struct GfxList
	{
		std::uint64_t count;
		T* values;
	};

	struct GroupLodModel
	{
		XHash name;
		XModel* model;
		GfxList<XModelMesh*> meshes;
		char __pad0[0x8];
	};

	struct GfxWorldGpuBuffer
	{
		void* data;
		std::uint32_t size;
		char __pad0[0x4];
		std::uint64_t resource;
	};

	struct GfxWorldVertex
	{
		std::uint32_t color;
		float texCoord[2];
		std::uint32_t normal;
		std::uint32_t tangent;
	};

	struct GfxWorldVertexData
	{
		char __pad0[0x8];
		GfxImage* image;
		std::uint32_t vertexCount;
		char __pad1[0x4];
		float (*positions)[3];
		GfxWorldGpuBuffer positionBuffer;
		GfxWorldVertex* vertices;
		GfxWorldGpuBuffer vertexBuffer;
		std::uint32_t indexCount;
		char __pad2[0x4];
		std::uint16_t* indices;
		GfxWorldGpuBuffer indexBuffer;
		char __pad3[0x28];
	};

	struct GfxWorldSurface
	{
		char __pad0[0xC];
		std::uint32_t baseVertex;
		char __pad1[0x16];
		std::uint16_t triCount;
		std::uint32_t baseIndex;
		char __pad2[0x1C];
		Material* material;
		std::uint32_t materialOverride; // first record, -1 for none
		char __pad3[0x4];
		std::uint32_t decalSort; // 0 keeps the one of the material (sub_7FF6E3ABB530)
		char __pad4[0x4];
	};

	struct GfxWorldMaterialOverride // a record without a material ends a list
	{
		std::uint32_t material; // Material.overrideKey
		std::uint32_t constant; // same hash as MaterialTextureSlot
		std::uint32_t unknown8;
		float value[4];
	};

	struct GfxWorldValueTable
	{
		char __pad0[0x8];
		GfxList<std::uint32_t> values;
	};

	struct GfxWorldDataTable
	{
		GfxList<std::uint8_t> data;
		GfxList<std::uint32_t> values1;
		GfxList<std::uint32_t> values2;
	};

	struct GfxWorldModelGroup
	{
		char __pad0[0x8];
		GfxList<std::uint32_t> values1;
		GfxList<std::uint32_t> values2;
		GfxList<ClipMapModel*> models;
		GfxList<XModel*> xmodels;
		char __pad1[0x8];
	};

	struct GfxWorldLodGroup
	{
		GroupLodModel* model;
		char __pad0[0x20];
		GfxList<std::uint8_t> data;
		char __pad1[0x10];
	};

	struct GfxWorldNamedValues
	{
		scr_string_t name;
		char __pad0[0x4];
		GfxList<std::uint32_t> values;
	};

	struct GfxWorldMaterialLists
	{
		GfxList<Material*> materials1;
		GfxList<Material*> materials2;
		char __pad0[0x8];
	};

	struct GfxWorldClutterInstance
	{
		std::uint16_t quat[4]; // half floats, the squared length is the scale
		float origin[3];
	};

	struct GfxWorldClutterRange
	{
		std::uint32_t firstInstance;
		std::uint32_t unknown4;
		std::uint32_t unknown8;
		std::uint32_t instanceCount;
		std::int32_t gridIndex; // -1 = placed instances
		std::int32_t unknown14;
		float mins[3];
		float maxs[3];
	};

	struct GfxWorldModelInstance // the clutter of the map: grass, plants, far trees
	{
		char __pad0[0x20];
		XModel* model1;
		XModel* model2;
		char __pad1[0x8];
		GfxList<GfxWorldMaterialLists> materialLists;
		GfxList<GfxWorldClutterRange> ranges;
		GfxList<std::uint8_t> runtimeData1;
		GfxList<std::uint8_t> runtimeData2;
		char __pad2[0x10];
	};

	enum GfxClutterPresetFlags : std::uint32_t
	{
		GFX_CLUTTER_PRESET_TURN = 0x1,
		GFX_CLUTTER_PRESET_ALIGN_UP = 0x2, // to the normal of the ground
		GFX_CLUTTER_PRESET_ALIGN_FORWARD = 0x4, // down the slope
		GFX_CLUTTER_PRESET_ALIGN_TURNED = 0x8,
	};

	struct GfxWorldClutterPreset // half floats
	{
		std::uint32_t flags;
		std::uint16_t scaleMin;
		std::uint16_t scaleMax;
		std::uint16_t heightMin;
		std::uint16_t heightMax;
		std::uint16_t anglesMin[3];
		std::uint16_t anglesMax[3];
		std::uint16_t anglesStep[3];
		std::uint16_t unknown1E;
	};

	struct GfxWorldImageEntry // a grid of clutter patches on a height map
	{
		GfxImage* image;
		float heightRange;
		float heightMin;
		float matrix[4][4]; // the last row is the centre
		float size[2];
		std::uint32_t unknown58;
		std::uint32_t firstMask;
		std::uint32_t preset;
		std::uint32_t patchCount[2];
		float patchSize[2]; // of the whole size
		float unknown74[2];
		std::uint32_t unitsPerTexel;
		float texelSize[2];
		std::uint32_t firstPoint;
		std::uint32_t unknown8C;
		GfxList<std::uint32_t> patchInstanceCounts;
	};

	struct GfxWorldEffectEntry
	{
		char __pad0[0x8];
		GfxList<std::uint8_t[24]> values1;
		FxEffectDef* effect;
		char __pad1[0x8];
		GfxList<std::uint8_t[12]> values2;
		char __pad2[0x68];
	};

	enum GfxClutterBuffer
	{
		GFX_CLUTTER_BUFFER_INSTANCES = 0,
		GFX_CLUTTER_BUFFER_PRESETS = 3,
		GFX_CLUTTER_BUFFER_POINTS = 4,
		GFX_CLUTTER_BUFFER_MASKS = 5, // 2048 bits for each patch, one for each point
	};

	struct GfxWorldModelData
	{
		char __pad0[0x18];
		GfxList<GfxWorldModelInstance> instances;
		GfxList<GfxWorldImageEntry> images;
		GfxList<GfxWorldEffectEntry> effects;
		GfxBuffer* buffers[6];
		GfxList<std::uint16_t> indices;
	};

	enum GfxWorldBuffer
	{
		GFX_WORLD_BUFFER_SPLINE_MODELS = 0,
		GFX_WORLD_BUFFER_SPLINE_DECALS = 1,
		GFX_WORLD_BUFFER_SPLINE_NODES = 2,
	};

	enum GfxSplineModelAxis
	{
		GFX_SPLINE_MODEL_AXIS_X = 0,
		GFX_SPLINE_MODEL_AXIS_NEGATIVE_X = 1,
		GFX_SPLINE_MODEL_AXIS_Y = 2,
		GFX_SPLINE_MODEL_AXIS_NEGATIVE_Y = 3,
		GFX_SPLINE_MODEL_AXIS_Z = 4,
		GFX_SPLINE_MODEL_AXIS_NEGATIVE_Z = 5,
	};

	struct GfxWorldSplineModel
	{
		float length;
		float curveLength;
		float start;
		char __pad0[0x8];
		float distance;
		float scale;
		float upOffset;
		float leftOffset;
		std::uint32_t firstNode;
		std::uint32_t endNode;
		std::uint32_t axis;
		char __pad1[0x10];
		float halfLength; // decals only
		char __pad2[0xC];
		float halfWidth;
		char __pad3[0x10];
	};

	struct GfxWorldSplineDecalModel
	{
		GfxWorldSplineModel model;
		char __pad0[0x24];
	};

	struct GfxWorldSplineNode
	{
		float distance;
		float length;
		float curve[4][3];
		char __pad0[0x24];
		float worldToNode[3][3];
		float nodeToWorld[3][3];
		float origin[3];
		float roll[4];
	};

	struct GfxWorldDrawData
	{
		char __pad0[0xC];
		std::uint32_t cellCount;
		char __pad1[0x30];
		GfxArray<std::uint8_t> runtimeBuffers[3][4];
		GfxWorldValueTable valueTables[3];
		GfxWorldDataTable dataTables[3];
		std::uint16_t* cellValues;
		std::uint32_t values1Count;
		std::uint32_t values2Count;
		std::uint32_t* values1;
		std::uint32_t* values2;
		std::uint32_t materialOverrideCount;
		char __pad2[0x4];
		GfxWorldSurface* surfaces;
		GfxList<std::uint8_t[12]> values4;
		GfxWorldModelGroup modelGroup;
		GfxWorldMaterialOverride* materialOverrides;
		std::uint64_t* runtimeCells;
		GfxArray<std::uint8_t> data1;
		GfxArray<std::uint8_t> data2;
		GfxBuffer* buffers[3];
		GfxWorldModelData* modelData;
		GfxList<GfxWorldLodGroup> lodGroups;
		GfxList<GroupLodModel*> lodModels;
		char __pad3[0x18];
		GfxList<std::uint8_t> data3;
		GfxList<GfxWorldNamedValues> namedValues;
	};

	struct GfxWorldRuntimeBuffers
	{
		std::uint32_t count;
		char __pad0[0x4];
		GfxArray<std::uint8_t> buffers[4];
		GfxArray<std::uint8_t> buffer;
	};

	struct GfxWorldAnimation
	{
		float quat[4];
		float origin[3];
		float scale;
		char __pad0[0x8];
		SAnim* anim;
		std::uint32_t modelIndex;
		float timeOffset;
		scr_string_t name1;
		scr_string_t name2;
		char __pad2[0x8];
	};

	struct GfxWorldVolumeDecal
	{
		float boundSphereRadius;
		float himipInvSqRadius;
		float unknown8;
		float localToWorld[4][3];
		float worldToLocal[4][3];
		float halfExtents[3];
		float edgeFeather[3];
		float revealTextureUV[4];
		float cornerU[4]; // (y-, z-), (y-, z+), (y+, z-), (y+, z+)
		float cornerV[4];
		char __pad0[0x4];
		Material* material1;
		Material* material2;
		std::uint32_t decalSort;
		scr_string_t name;
		char __pad1[0x8];
	};

	struct GfxWorldDecal
	{
		float halfExtents[3];
		float origin[3];
		float axes[2][2];
		char __pad0[0x20];
		Material* material;
		char __pad1[0x8];
	};

	struct GfxWorldSplineDecal
	{
		std::uint32_t splineModel;
		std::uint32_t unknown4;
		float halfExtents[3];
		float origin[3];
		Material* material;
		char __pad0[0x8];
	};

	struct GfxWorldProbeList
	{
		std::uint64_t* values;
		std::uint32_t count;
		char __pad0[0x14];
	};

	struct GfxWorldProbeIndexList
	{
		char __pad0[0x8];
		std::uint64_t* values;
		std::uint32_t count;
		char __pad1[0x14];
	};

	struct GfxWorldVolume
	{
		char __pad0[0x1C];
		std::uint32_t values1Count;
		std::uint8_t (*values1)[40];
		std::uint32_t probeListCount;
		char __pad1[0x4];
		GfxWorldProbeList* probeLists;
		std::uint32_t probeIndexListCount;
		char __pad2[0x4];
		GfxWorldProbeIndexList* probeIndexLists;
		Material* material;
		char __pad3[0x50];
	};

	struct GfxWorldVolumeEntry
	{
		GfxWorldVolume volume;
		std::uint32_t valueCount;
		char __pad0[0x4];
		std::uint8_t (*values)[0x48];
		char __pad1[0x28];
	};

	struct GfxWorldVolumeList
	{
		char __pad0[0x4];
		std::uint32_t entryCount;
		GfxWorldVolumeEntry* entries;
		GfxArray<std::uint8_t> runtimeData;
	};

	struct GfxWorldRuntimeGrid
	{
		std::uint32_t valueCount;
		std::uint32_t cellCount;
		std::uint16_t* values;
		std::uint32_t* cells;
	};

	struct GfxWorldVolumeCategory
	{
		std::uint16_t defaultRecords[4];
		char unknown08[0x40];
		std::uint32_t mask;
		std::uint16_t counts[4];
		std::uint32_t start;
	};

	enum GfxWorldVolumeFlags : std::uint32_t // light states 0..3, banks 4..11, categories
	{
		GFX_WORLD_VOLUME_BY_VIEW = 0x80000000, // times the cosine between the view and the way to the origin
	};

	struct GfxWorldVolumeHeader
	{
		std::uint32_t flags;
		float weights[15];
		std::uint16_t records[15];
		char __pad0[0x2];
	};

	struct GfxWorldConeVolume : GfxWorldVolumeHeader // 0x7FF6E453B110
	{
		float origin[3];
		float axis[3];
		float radiusSquared;
		float distanceScale;
		float distanceOffset;
		float angleScale;
		float angleOffset;
	};

	struct GfxWorldSphereVolume : GfxWorldVolumeHeader // 0x7FF6E453B560
	{
		float origin[3];
		float radiusSquared;
		float distanceScale;
		float distanceOffset;
	};

	struct GfxWorldCategoryVolume : GfxWorldVolumeHeader // weight: planes x fall-offs, smoothstep (0x7FF6E453AEA0)
	{
		float planes[6][4];
		float falloffs[6];
	};

	assert_sizeof(GfxWorldConeVolume, 0x8C);
	assert_sizeof(GfxWorldSphereVolume, 0x78);

	assert_sizeof(GfxWorldCategoryVolume, 0xD8);

	struct GfxWorldExposureRecord
	{
		float white[3];
		float autoWhite;
		float evMin;
		float evMax;
		float curveWeight;
		std::uint16_t compensation[256]; // halves, EV -32..32
		char __pad0[0x220];
	};

	assert_sizeof(GfxWorldExposureRecord, 0x43C);

	struct GfxWorldCellData
	{
		GfxWorldVolumeCategory categories[15];
		std::uint32_t values1Count;
		std::uint32_t values2Count;
		std::uint32_t values3Count;
		std::uint32_t values4Count;
		std::uint32_t values5Count;
		char __pad1[0x4];
		std::uint16_t* values1;
		GfxWorldConeVolume* coneVolumes; // kind 0, over kind 1
		GfxWorldSphereVolume* sphereVolumes; // kind 1, over kind 2
		GfxWorldCategoryVolume* boxVolumes; // kind 2, over kind 3
		GfxWorldCategoryVolume* outerVolumes; // kind 3
		std::uint32_t blockCounts[4];
		std::uint8_t (*blocks[4])[128];
	};

	struct GfxWorldModelRef
	{
		char __pad0[0x8];
		std::uint8_t* data1;
		XModel* model1;
		char __pad1[0x18];
		std::uint8_t* data2;
		char __pad2[0x8];
		XModel* model2;
		char __pad3[0x8];
	};

	struct GfxWorldToneTrim // BloomCBufferOld
	{
		float rows[253][4];
	};

	struct GfxWorldColorRecord // ColorCBufferOld
	{
		float rows[43][4];
	};

	struct GfxWorldEffectTints // fxOverrideBuffer of the sprite shaders
	{
		float colors[32][4];
	};

	struct GfxBrushModel // index is TriggerGroup.clipModel, entry 0 is the map
	{
		float mins[3];
		float maxs[3];
		std::uint32_t surfaceCount;
		std::uint32_t startSurfIndex;
		char __pad0[0x30];
	};

	static_assert(sizeof(GfxBrushModel) == 0x50);

	struct GfxWorldWaves // Elfouhaily spectrum (0x7FF6E4351FE0)
	{
		std::uint8_t enabled;
		std::uint32_t seed;
		float sizes[4]; // meters
		float windDirection; // radians
		float upwindDamping;
		float windSpeed; // meters per second
		float inverseAge;
		float amplitude;
		float choppiness[4];
		float timeOffset;
	};

	static_assert(sizeof(GfxWorldWaves) == 0x40);

	struct GfxWorld
	{
		XHash name;
		const char* baseName;
		std::int32_t surfaceCount;
		char __pad0[0x9C];
		GfxList<std::uint8_t[12]> values1;
		GfxList<std::uint8_t[16]> values2;
		GfxWorldVertexData vertexData;
		GfxArray<GfxBrushModel> brushModels;
		char __pad1[0x20];
		std::uint64_t* runtimeValues;
		GfxWorldDrawData draw;
		GfxWorldRuntimeBuffers runtimeBuffers;
		Material* materials[2];
		GfxImage* images1[6];
		GfxList<GfxWorldAnimation*> animations;
		GfxArray<std::uint8_t[0x54]> values4;
		GfxArray<GfxWorldVolumeDecal> volumeDecals;
		std::uint64_t* runtimeVolumeDecals;
		GfxImage* volumeDecalRevealTexture;
		char __pad2[0x18];
		GfxArray<GfxWorldDecal> decals;
		GfxArray<GfxWorldSplineDecal> splineDecals;
		std::uint8_t* data1;
		std::uint32_t data1Size;
		char __pad3[0x4];
		std::uint8_t* data2;
		std::uint32_t data2Size;
		char __pad4[0x54];
		GfxWorldVolumeList volumes;
		GfxWorldWaves waves;
		char __pad5[0x88];
		GfxWorldRuntimeGrid runtimeGrid;
		GfxWorldCellData cellData;
		char __pad6[0x1010];
		GfxArray<std::uint8_t[64]> values5;
		GfxArray<std::uint8_t[0xB0]> values6;
		GfxArray<std::uint8_t[0xB0]> values7;
		Lighting* lighting;
		StreamerWorld* streamerWorld;
		GfxList<GfxWorldModelRef> modelRefs;
		GfxArray<std::uint8_t[0x1BA]> values8;
		GfxArray<std::uint8_t[0xFF4]> values9;
		char __pad7[0x8];
		GfxImage* image3;
		GfxArray<std::uint8_t[0x344]> values10;
		GfxArray<GfxWorldToneTrim> toneTrims;
		GfxArray<GfxWorldColorRecord> colorRecords;
		GfxArray<GfxWorldEffectTints> effectTints;
		GfxArray<GfxWorldExposureRecord> exposureRecords;
		GfxArray<std::uint8_t[0x94]> values15;
		GfxArray<std::uint8_t[0x60]> values16;
		GfxArray<std::uint8_t[0x14]> values17;
		GfxArray<std::uint8_t[64]> blocks[15];
		GfxImage* images2[10];
	};

	struct StaticLevelFxTarget
	{
		const char* name;
		char __pad0[0x18];
	};

	struct StaticLevelFx
	{
		FxEffectDef* effect;
		float origin[3];
		float angles[3];
		std::int32_t startOffsetMsec;
		float scale;
		std::uint32_t flags;
		std::uint32_t unknown2C[3];
		std::uint32_t targetCount;
		char __pad1[0x4];
		const char* name;
		StaticLevelFxTarget* targets;
	};

	struct StaticLevelFxList
	{
		XHash name;
		std::uint32_t effectCount;
		char __pad0[0x4];
		StaticLevelFx* effects;
		std::uint32_t stringCount;
		char __pad1[0x4];
		const char** strings;
	};

	struct DistrictData
	{
		std::uint64_t* values1;
		std::uint32_t* values2;
		std::uint32_t* values3;
		std::uint32_t* values4;
		std::uint32_t count1;
		std::uint32_t count2;
	};

	enum DistrictStreamKey
	{
		DISTRICT_STREAM_KEY_STATIC_MODELS = 6,
	};

	struct District
	{
		char __pad0[0x38];
		StreamKey* streamKeys[10];
	};

	struct StaticModelStreamHeader
	{
		std::uint32_t dataSize;
		char __pad0[0x104];
		std::uint32_t firstInstance;
		std::uint32_t instanceCount;
		char __pad1[0x20];
	};

	enum StaticModelInstanceFlags
	{
		STATIC_MODEL_INSTANCE_NO_SHADOW = 0x4, // all trees of Standoff and Raid, they cast none in the game
	};

	struct StaticModelInstance
	{
		char __pad0[0x8];
		std::uint32_t group; // parts of one vehicle or lamp, 0 for none
		char __pad3[0x4];
		XHash model;
		std::uint32_t id;
		char __pad1[0x4];
		std::uint32_t materialOverride; // first record, -1 for none
		char __pad24[0x4];
		std::uint32_t deformationIndex;
		char __pad2[0xC];
		std::uint32_t flags;
		char __pad4[0x4];
	};

	struct StaticModelPlacement
	{
		float quat[4];
		float origin[3];
		float scale;
		float mins[3];
		float maxs[3];
		std::uint32_t index;
		float radius;
	};

	struct Districts
	{
		XHash name;
		GfxWorld* world;
		DistrictData data;
		char __pad0[0x8];
		std::uint64_t districtCount;
		District* districts;
		std::uint64_t refCount;
		void** refs;
	};

	assert_sizeof(GfxBuffer, 0x38);
	assert_sizeof(GfxWorldSplineModel, 0x64);
	assert_sizeof(GfxWorldSplineDecalModel, 0x88);
	assert_sizeof(GfxWorldSplineNode, 0xC0);
	assert_offsetof(KlfEntry, position, 0x78);
	assert_offsetof(KlfEntry, offset, 0x108);
	assert_offsetof(KlfEntry, pivot, 0x13C);
	assert_offsetof(KlfEntry, size, 0x1C0);
	assert_offsetof(KlfEntry, intensity, 0x214);
	assert_offsetof(KlfEntry, color, 0x224);
	assert_offsetof(KlfEntry, buffer, 0x288);
	assert_sizeof(KlfEntry, 0x2C8);
	assert_sizeof(KlfRecord, 0x1A8);
	assert_sizeof(Klf, 0x58);
	assert_sizeof(VectorField, 0x58);
	assert_sizeof(FxLightDef, 0x2B8);
	assert_sizeof(FxElemVisualEntry, 0x40);
	assert_sizeof(FxTrailDef, 0x30);
	assert_sizeof(FxElemDef, 0x340);
	assert_sizeof(FxEffectDef, 0x90);
	assert_sizeof(SurfaceFxTable, 0x148);
	assert_sizeof(EntityFxImpacts, 0x248);
	assert_sizeof(FxImpactTable, 0x18);
	assert_sizeof(FxLibraryVolume, 0xE20);
	assert_sizeof(GlassDef, 0x68);
	assert_sizeof(GlassEntry, 0x90);
	assert_sizeof(Glasses, 0x50);
	assert_sizeof(TriggerEntry, 0x20);
	assert_sizeof(TriggerGroup, 0x30);
	assert_sizeof(TriggerModel, 0x8);
	assert_sizeof(TriggerHull, 0x20);
	assert_sizeof(TriggerSlab, 0x14);
	assert_sizeof(TriggerList, 0x48);
	assert_sizeof(XAnimPartTransFrames, 0x20);
	assert_sizeof(XAnimExtraRecord, 0x16);
	assert_sizeof(XAnimBoneTrack, 0x18);
	assert_sizeof(XAnimExtra, 0x68);
	assert_sizeof(XAnim, 0x120);
	assert_sizeof(DestructibleStageRecord, 0x18);
	assert_sizeof(DestructibleStage, 0x48);
	assert_sizeof(DestructiblePiece, 0x258);
	assert_sizeof(DestructibleDef, 0x38);
	assert_sizeof(ScriptBundleKeyValue, 0x20);
	assert_sizeof(ScriptBundleObjectList, 0x20);
	assert_sizeof(ScriptBundleObject, 0x20);
	assert_sizeof(ScriptBundle, 0x30);
	assert_sizeof(EntityList, 0x18);
	assert_sizeof(CpuOcclusionEntry, 0x50);
	assert_sizeof(CpuOcclusionBuffer, 0x30);
	assert_sizeof(CpuOcclusionData, 0xB8);
	assert_sizeof(ComPrimaryLight, 0x2B0);
	assert_offsetof(ComPrimaryLight, coneEnabled, 0x45);
	assert_offsetof(ComPrimaryLight, radius, 0xE8);
	assert_offsetof(ComPrimaryLight, fade, 0xEC);
	assert_offsetof(ComPrimaryLight, shadowNear, 0x13C);
	assert_offsetof(ComPrimaryLight, shadowMode, 0x144);
	assert_offsetof(ComPrimaryLight, boundsMin, 0x218);
	assert_offsetof(ComPrimaryLight, colorScale, 0x260);
	assert_sizeof(ComRecordGroup<ComRecord20>, 0x18);
	assert_sizeof(ComWorld, 0x58);
	assert_sizeof(WindDef, 0x80);
	assert_sizeof(LightingImageRef, 0x28);
	assert_sizeof(LightingProbe, 0x68);
	assert_sizeof(LightingProbeSlot, 0x70);
	assert_sizeof(LightingProbeSet, 0x1D0);
	assert_sizeof(LightingVolumeProbeSlot, 0x80);
	assert_sizeof(LightingProbeConfig, 0x10C);
	assert_sizeof(LightingReflectionProbe, 0x178);
	assert_sizeof(LightingProbeBlend, 0x25C);
	assert_offsetof(LightingReflectionProbe, config, 0x5C);
	assert_offsetof(LightingReflectionProbe, umbraId, 0x174);
	assert_sizeof(LightingVolumeGroup, 0x58);
	assert_sizeof(LightingImageTriple, 0x20);
	assert_sizeof(LightingModelRef, 0x28);
	assert_sizeof(LightingGridCell, 0x50);
	assert_sizeof(LightingGridPoint, 0xC);
	assert_sizeof(LightingGridTableEntry, 0x8);
	assert_sizeof(LightingGrid, 0x50);
	assert_sizeof(LightingGridSet, 0x40);
	assert_sizeof(LightingVolumeState, 0x824);
	assert_sizeof(LightingVolume, 0x26A0);
	assert_sizeof(LightingImageSet, 0x80);
	assert_sizeof(LightingWindRef, 0x28);
	assert_sizeof(LightingImageRecord, 0x38);
	assert_sizeof(LightingImagePairRecord, 0x38);
	assert_sizeof(LightingImageValuesRecord, 0x30);
	assert_sizeof(LightingImageRecordLarge, 0x80);
	assert_sizeof(Lighting, 0x1D8);
	assert_sizeof(TerrainMesh, 0xD8);
	assert_sizeof(TerrainMeshMaterial, 0x60);
	assert_sizeof(TerrainCellMaterial, 0x90);
	assert_sizeof(TerrainCell, 0x160);
	assert_sizeof(TerrainCellGrid, 0x10);
	assert_sizeof(TerrainCellGridList, 0x10);
	assert_sizeof(TerrainLayer, 0x130);
	assert_sizeof(TerrainTile, 0x1D8);
	assert_sizeof(TerrainRegionPart, 0x50);
	assert_sizeof(TerrainRegion, 0xB0);
	assert_sizeof(TerrainRegionList, 0x48);
	assert_sizeof(TerrainBlend, 0x100);
	assert_sizeof(TerrainPatch, 0x78);
	assert_sizeof(WeatherGrimeConsts, 0x60);
	assert_sizeof(TerrainWeatherGrime, 0x40);
	assert_sizeof(TerrainGfx, 0x128);
	assert_sizeof(StreamerKeyRef, 0x30);
	assert_sizeof(StreamerBitGrid, 0x48);
	assert_sizeof(StreamerValueList, 0x18);
	assert_sizeof(StreamerSection, 0xA8);
	assert_sizeof(StreamerModelLodGroup, 0x48);
	assert_sizeof(StreamerModelLod, 0x10);
	assert_sizeof(StreamerModelSet, 0x30);
	assert_sizeof(StreamerCell, 0x100);
	assert_sizeof(StreamerRangeList, 0x28);
	assert_sizeof(StreamerRangeGroup, 0x18);
	assert_sizeof(StreamerPairList, 0x18);
	assert_sizeof(StreamerWorld, 0xE0);
	assert_sizeof(DynModel, 0x120);
	assert_sizeof(ClipMapPartitionEntry, 0x50);
	assert_sizeof(ClipMapPartition, 0x40);
	assert_sizeof(ClipMapModelEntryList, 0x48);
	assert_sizeof(ClipMapModelData, 0x218);
	assert_sizeof(ClipMapModel, 0x3E0);
	assert_sizeof(ClipMapModelList, 0x18);
	assert_sizeof(ClipMapMesh, 0xB8);
	assert_sizeof(ClipMapBrush, 0x1C);
	assert_sizeof(ClipMapBrushVertices, 0x4);
	assert_sizeof(ClipMapMeshLeaf, 0x20);
	assert_sizeof(ClipMapTable, 0x20);
	assert_sizeof(ClipMapDynModel, 0x60);
	assert_sizeof(ClipMap, 0x1D8);
	assert_sizeof(NavMeshEntry, 0x40);
	assert_sizeof(NavMesh, 0x68);
	assert_sizeof(NavVolumeEntry, 0x38);
	assert_sizeof(NavVolume, 0x18);
	assert_sizeof(GameMapEntity, 0xB0);
	assert_sizeof(GameMapLink, 0x18);
	assert_sizeof(GameMapData, 0x38);
	assert_sizeof(GameMap, 0x50);
	assert_sizeof(SAnimData, 0x80);
	assert_sizeof(SAnim, 0x70);
	assert_sizeof(XCamNotes, 0x10);
	assert_sizeof(XCamTrack, 0x28);
	assert_sizeof(XCamTarget, 0x20);
	assert_sizeof(XCam, 0xB0);
	assert_sizeof(BGCacheInfo, 0x18);
	assert_sizeof(BGCache, 0x18);
	assert_sizeof(GroupLodModel, 0x28);
	assert_sizeof(GfxWorldGpuBuffer, 0x18);
	assert_sizeof(GfxWorldVertex, 0x14);
	assert_sizeof(GfxWorldVertexData, 0xA8);
	assert_sizeof(GfxWorldSurface, 0x60);
	assert_sizeof(GfxWorldValueTable, 0x18);
	assert_sizeof(GfxWorldDataTable, 0x30);
	assert_sizeof(GfxWorldModelGroup, 0x50);
	assert_sizeof(GfxWorldLodGroup, 0x48);
	assert_sizeof(GfxWorldNamedValues, 0x18);
	assert_sizeof(GfxWorldMaterialLists, 0x28);
	assert_sizeof(GfxWorldClutterInstance, 0x14);
	assert_sizeof(GfxWorldClutterPreset, 0x20);
	assert_sizeof(GfxWorldClutterRange, 0x30);
	assert_sizeof(GfxWorldModelInstance, 0x88);
	assert_sizeof(GfxWorldImageEntry, 0xA0);
	assert_sizeof(GfxWorldEffectEntry, 0xA0);
	assert_sizeof(GfxWorldModelData, 0x88);
	assert_sizeof(GfxWorldDrawData, 0x310);
	assert_sizeof(GfxWorldRuntimeBuffers, 0x58);
	assert_sizeof(GfxWorldAnimation, 0x48);
	assert_sizeof(GfxWorldVolumeDecal, 0xD8);
	assert_sizeof(GfxWorldToneTrim, 0xFD0);
	assert_sizeof(GfxWorldColorRecord, 0x2B0);
	assert_sizeof(GfxWorldDecal, 0x58);
	assert_sizeof(GfxWorldSplineDecal, 0x30);
	assert_sizeof(GfxWorldProbeList, 0x20);
	assert_sizeof(GfxWorldProbeIndexList, 0x28);
	assert_sizeof(GfxWorldVolume, 0xA0);
	assert_sizeof(GfxWorldVolumeEntry, 0xD8);
	assert_sizeof(GfxWorldVolumeList, 0x20);
	assert_sizeof(GfxWorldRuntimeGrid, 0x18);
	assert_sizeof(GfxWorldVolumeCategory, 0x58);
	assert_sizeof(GfxWorldCellData, 0x598);
	assert_sizeof(GfxWorldModelRef, 0x50);
	assert_sizeof(GfxWorld, 0x1F28);
	assert_sizeof(StaticLevelFxTarget, 0x20);
	assert_sizeof(StaticLevelFx, 0x50);
	assert_sizeof(StaticLevelFxList, 0x28);
	assert_sizeof(DistrictData, 0x28);
	assert_sizeof(District, 0x88);
	assert_sizeof(Districts, 0x60);
	assert_sizeof(StaticModelStreamHeader, 0x130);
	assert_sizeof(StaticModelInstance, 0x40);
	assert_sizeof(StaticModelPlacement, 0x40);

	assert_sizeof(StreamKey, 0x38);
	assert_sizeof(SndValueArray, 0x10);
	assert_sizeof(SndAsset, 0x58);
	assert_sizeof(SndDuck, 0x660);
	assert_sizeof(SndAliasModifier, 0x98);
	assert_sizeof(SndAliasInfo, 0xD0);
	assert_sizeof(SndAlias, 0x60);
	assert_sizeof(SndAliasList, 0x20);
	assert_sizeof(SndBankGroupItem, 0x120);
	assert_sizeof(SndBankGroup, 0x58);
	assert_sizeof(SndAcousticsProbe, 0x40);
	assert_sizeof(SndAcousticsData, 0x38);
	assert_sizeof(SndAcoustics, 0x160);
	assert_sizeof(SndBank, 0x70);

	struct ValueArrayEntry
	{
		char __pad0[0x8];
	};

	assert_sizeof(ValueArrayEntry, 0x8);

	struct ValueArray
	{
		ValueArrayEntry* values;
		std::int32_t count;
		char __pad0[0x4];
	};

	assert_sizeof(ValueArray, 0x10);

	struct PostFxPassParam
	{
		char __pad0[0x18];
	};

	assert_sizeof(PostFxPassParam, 0x18);

	struct PostFxPass
	{
		char __pad0[0x8];
		Material* materials[3];
		char __pad1[0x6];
		std::uint8_t paramCount;
		char __pad2[0x9];
		PostFxPassParam* params;
	};

	assert_sizeof(PostFxPass, 0x38);

	struct PostFxGroupValue
	{
		char __pad0[0x18];
	};

	assert_sizeof(PostFxGroupValue, 0x18);

	struct PostFxGroup
	{
		char __pad0[0x1];
		std::uint8_t valueCount;
		char __pad1[0x6];
		PostFxGroupValue* values;
	};

	assert_sizeof(PostFxGroup, 0x10);

	struct PostFxData
	{
		char __pad0[0xE];
		std::uint8_t passCount;
		std::uint8_t groupCount;
		PostFxPass* passes;
		PostFxGroup* groups;
		GfxImage* image;
	};

	assert_sizeof(PostFxData, 0x28);

	struct PostFxBundle
	{
		XHash name;
		PostFxData data;
	};

	assert_sizeof(PostFxBundle, 0x30);

	struct RenderOverrideBundle
	{
		XHash name;
		char __pad0[0x8];
		PostFxData entries[3];
	};

	assert_sizeof(RenderOverrideBundle, 0x88);

	struct Gesture
	{
		XHash name;
		char __pad0[0x10];
		XAnim* anims[38];
		char __pad1[0xB8];
	};

	assert_sizeof(Gesture, 0x200);

	struct GestureTable
	{
		XHash name;
		Gesture* gestures[12];
		char __pad0[0x8];
	};

	assert_sizeof(GestureTable, 0x70);

	struct WeaponStyleData
	{
		char __pad0[0x54];
	};

	assert_sizeof(WeaponStyleData, 0x54);

	struct WeaponStyleSettings
	{
		XHash name;
		char __pad0[0x8];
		std::int32_t explosionRadiusMin;
		std::int32_t explosionInnerHeight;
		std::int32_t explosionInnerDamage;
		std::int32_t explosionRadius;
		std::int32_t explosionOuterHeight;
		std::int32_t explosionOuterDamage;
		char __pad9[0x18];
		std::int32_t damage[6];
		float damageRange[6];
		std::int32_t playerDamage;
		char __pad1[0x4];
		std::int32_t multishotBaseDamage[6];
		float multishotBaseDamageRange[6];
		char __pad6[0x8];
		WeaponStyleData* data;
		std::int32_t meleeDamage;
		std::int32_t meleeFromBehindDamage;
		std::int32_t meleePowerDamage;
		std::int32_t meleePowerDamageLeft;
		std::int32_t clipSize;
		char __pad3[0x4];
		std::int32_t startAmmo;
		std::int32_t maxAmmo;
		char __pad4[0x8];
		std::int32_t shotCount;
		char __pad7[0x48];
		float aimAssistRange;
		float aimAssistRangeAds;
		char __pad8[0x58];
		bool ammoCountClipRelative;
		char __pad5[0x43];
	};

	assert_sizeof(WeaponStyleSettings, 0x1D0);

	struct WeaponTunablesData
	{
		char __pad0[0xA0];
	};

	assert_sizeof(WeaponTunablesData, 0xA0);

	struct WeaponTunablesEntry // view kick of one shot
	{
		float pitch;
		float yaw;
		char __pad0[0x8];
	};

	assert_sizeof(WeaponTunablesEntry, 0x10);

	struct WeaponValueTables
	{
		char __pad0[0x58];
		ValueArray values0;
		char __pad1[0x30];
		ValueArray values1;
		char __pad2[0x58];
	};

	assert_sizeof(WeaponValueTables, 0x100);

	struct WeaponTunables
	{
		WeaponTunablesData* data0;
		WeaponTunablesData* data1;
		char __pad0[0x8];
		char* string0;
		char* string1;
		XHash displayName;
		XHash name;
		XHash ammoType;
		char __pad1[0x2FC];
		float powerRechargeRate; // percent per second
		char __pad64[0x150];
		std::int32_t offhandSlot; // lethal 1, tactical 2, health 5
		char __pad32[0x4];
		std::uint64_t entryCount;
		WeaponTunablesEntry* entries;
		char __pad2[0x50];
		std::int32_t firstRepeatedKick; // from 1
		std::int32_t lastRepeatedKick;
		char __pad40[0x4];
		float hipKickScale;
		char __pad41[0x4];
		float kickScale;
		float kickYawScale;
		float kickPitchScale;
		float kickTimeScale; // of the fire time
		char __pad42[0x10];
		float kickReturnSpeed;
		float kickReturnAccel;
		float kickReturnJerk;
		char __pad43[0x28];
		std::int32_t weapClass;
		char __pad3[0x4];
		std::int32_t fireType;
		std::int32_t inventoryType;
		char __pad4[0x4];
		std::int32_t lockonType;
		char __pad45[0x20];
		std::int32_t projExplosionType;
		char __pad46[0x8];
		std::int32_t stickiness;
		char __pad65[0x4];
		std::int32_t weaponType;
		char __pad47[0x10];
		WeaponValueTables valueTables;
		char __pad5[0x108];
		float hipGunMaxPitch;
		float hipGunMaxYaw;
		float hipGunKickAccel;
		float hipGunKickSpeedMax;
		float hipGunKickSpeedDecay;
		float hipGunKickStaticDecay;
		char __pad37[0x8];
		float adsGunMaxPitch;
		float adsGunMaxYaw;
		float adsGunKickAccel;
		float adsGunKickSpeedMax;
		float adsGunKickSpeedDecay;
		float adsGunKickStaticDecay;
		char __pad38[0x70];
		float adsMoveSpeedScale;
		char __pad6[0x124];
		float adsGunKickPitchMax;
		float adsGunKickPitchMin;
		float adsGunKickYawMax;
		float adsGunKickYawMin;
		char __pad7[0x2C];
		float adsViewKickCenterSpeed;
		float adsViewKickMinMagnitude;
		float adsViewKickPitchMax;
		float adsViewKickPitchMin;
		float adsViewKickYawMax;
		float adsViewKickYawMin;
		char __pad8[0x10];
		float adsZoom1FocalLength;
		float adsZoom1FStop;
		float adsZoom2FocalLength;
		float adsZoom2FStop;
		float adsZoom3FocalLength;
		float adsZoom3FStop;
		float adsZoomInFrac;
		float adsZoomOutFrac;
		char __pad9[0x24];
		float hipGunKickPitchMax;
		float hipGunKickPitchMin;
		float hipGunKickYawMax;
		float hipGunKickYawMin;
		float hipSpreadDecayRate;
		float hipSpreadDuckedDecay;
		float hipSpreadDuckedMin;
		float hipSpreadFireAdd;
		char __pad10[0x4];
		float hipSpreadMoveAdd;
		char __pad11[0x4];
		float hipSpreadProneDecay;
		float hipSpreadProneMin;
		char __pad12[0x4];
		float hipSpreadSlideDecay;
		float hipSpreadSlideMin;
		float hipSpreadSprintAdd;
		float hipSpreadStandMin;
		float hipSpreadTurnAdd;
		float hipViewKickCenterSpeed;
		float hipViewKickMinMagnitude;
		float hipViewKickPitchMax;
		float hipViewKickPitchMin;
		float hipViewKickYawMax;
		float hipViewKickYawMin;
		float firingSpeedScale;
		char __pad13[0xC4];
		float hipSpreadDuckedMax;
		char __pad14[0xC];
		float hipSpreadProneMax;
		char __pad15[0x4];
		float hipSpreadSlideMax;
		float hipSpreadMax;
		char __pad16[0x20];
		float lowAmmoWarningThreshold;
		char __pad17[0x38];
		float moveSpeedScale;
		char __pad18[0x4C];
		float projectileLifetime;
		char __pad48[0x19C];
		std::int32_t aifuseTime;
		char __pad49[0x34];
		std::int32_t burstCount;
		char __pad60[0x80];
		std::int32_t fuseTime;
		char __pad50[0x44];
		std::int32_t healTime;
		char __pad33[0xC];
		std::int32_t adsTransInTime;
		std::int32_t adsTransOutTime;
		char __pad19[0xC];
		std::int32_t burstFireDelay;
		char __pad61[0x18];
		std::int32_t detonateDelay;
		std::int32_t detonateTime;
		std::int32_t dropTime;
		char __pad20[0xC];
		std::int32_t emptyDropTime;
		std::int32_t emptyRaiseTime;
		std::int32_t fireDelay;
		char __pad21[0x4];
		std::int32_t fireTime;
		char __pad22[0xC];
		std::int32_t firstRaiseTime;
		char __pad23[0xC];
		std::int32_t holdFireTime;
		char __pad62[0x18];
		std::int32_t lastFireTime;
		std::int32_t meleeTime;
		std::int32_t meleeComboTimes[3];
		char __pad34[0xC];
		std::int32_t projectileSpeed;
		std::int32_t projectileSpeedForward;
		std::int32_t projectileSpeedRelativeUp;
		std::int32_t projectileSpeedUp;
		char __pad51[0x4];
		std::int32_t quickTossTime;
		std::int32_t raiseTime;
		char __pad24[0xC];
		std::int32_t rechamberBoltTime;
		std::int32_t rechamberTime;
		char __pad25[0x4];
		std::int32_t reloadAddTime;
		char __pad26[0x4];
		std::int32_t reloadEmptyAddTime;
		std::int32_t reloadEmptyTime;
		char __pad27[0x4];
		std::int32_t reloadEndTime;
		std::int32_t reloadQuickAddTime;
		std::int32_t reloadQuickEmptyAddTime;
		std::int32_t reloadQuickEmptyTime;
		std::int32_t reloadQuickTime;
		char __pad28[0x24];
		std::int32_t reloadStartAddTime;
		std::int32_t reloadStartTime;
		std::int32_t reloadTime;
		char __pad29[0x180];
		std::int32_t slideInTime;
		std::int32_t slideLoopTime;
		std::int32_t slideOutTime;
		char __pad35[0x14];
		std::int32_t superSprintInTime;
		std::int32_t superSprintLoopTime;
		std::int32_t superSprintOutTime;
		std::int32_t sprintInTime;
		std::int32_t sprintLoopTime;
		std::int32_t sprintOutTime;
		char __pad36[0xC1];
		bool adsFire;
		char __pad52[0x22];
		bool boltAction;
		char __pad30[0x26];
		bool explodeOnGround;
		char __pad63[0x39];
		bool projImpactExplode;
		bool projImpactExplodeNoSentients;
		char __pad53[0xE];
		bool silenced;
		char __pad31[0x5C];
		bool isRollingGrenade;
		char __pad66[0xA];
		bool hasThirdFlash; // effects0 slots 2 and 5 (0x7FF6E1A75340)
		char __pad39[0x51];
		bool hasKickList; // the min and max view kick are not read then (0x7FF6E394D740)
		char __pad44[0x24];
	};

	assert_sizeof(WeaponTunables, 0x1418);

	struct WeaponSecondaryMovementState
	{
		char __pad0[0x50];
	};

	assert_sizeof(WeaponSecondaryMovementState, 0x50);

	struct WeaponSecondaryMovementEntry
	{
		char __pad0[0x20];
	};

	assert_sizeof(WeaponSecondaryMovementEntry, 0x20);

	struct WeaponSecondaryMovement
	{
		XHash name;
		char __pad0[0xC0];
		std::int32_t stateCount0;
		char __pad1[0x4];
		WeaponSecondaryMovementState** states0;
		std::int32_t stateCount1;
		char __pad2[0x4];
		WeaponSecondaryMovementState** states1;
		std::int32_t entryCount0;
		char __pad3[0x4];
		WeaponSecondaryMovementEntry* entries0;
		std::int32_t entryCount1;
		char __pad4[0x4];
		WeaponSecondaryMovementEntry* entries1;
	};

	assert_sizeof(WeaponSecondaryMovement, 0x108);

	struct CinematicMotion
	{
		XHash name;
		char __pad0[0x100];
		ValueArray values0;
		char __pad1[0x38];
		ValueArray values1;
		char __pad2[0x68];
		ValueArray values2;
		char __pad3[0x38];
		ValueArray values3;
		char __pad4[0x50];
	};

	assert_sizeof(CinematicMotion, 0x270);

	struct TagFxEntry
	{
		FxEffectDef* effect;
		FxEffectDef* tagEffects[12];
		char __pad0[0x10];
	};

	assert_sizeof(TagFxEntry, 0x78);

	struct TagFx
	{
		XHash name;
		std::int32_t entryCount;
		char __pad0[0x4];
		TagFxEntry* entries;
	};

	assert_sizeof(TagFx, 0x18);

	struct Beam
	{
		XHash name;
		Material* material0;
		Material* material1;
		char __pad0[0x48];
		ValueArray values0;
		char __pad1[0x8];
		ValueArray values1;
		char __pad2[0x30];
		ValueArray values2;
		char __pad3[0x8];
		ValueArray values3;
		char __pad4[0x38];
		ValueArray values4;
		char __pad5[0x8];
		ValueArray values5;
		char __pad6[0x8];
		ValueArray values6;
		char __pad7[0x20];
		ValueArray values7;
		char __pad8[0x8];
		ValueArray values8;
		char __pad9[0x8];
		ValueArray values9;
		char __pad10[0x8];
		ValueArray values10;
		char __pad11[0x50];
		ValueArray values11;
		ValueArray values12;
		char __pad12[0x1D8];
		FxEffectDef* effects[6];
		char __pad13[0x38];
		ValueArray values13;
		char __pad14[0x8];
		ValueArray values14;
		char __pad15[0x8];
		ValueArray values15;
		char __pad16[0x8];
		ValueArray values16;
		char __pad17[0x10];
	};

	assert_sizeof(Beam, 0x4E8);

	struct Tracer
	{
		XHash name;
		std::uint64_t type;
		Material* material;
		std::int32_t drawInterval;
		char __pad0[0x4];
		float speed;
		char __pad1[0x4];
		float beamLength;
		float beamWidth;
		char __pad2[0x3C];
		float screwRadius;
		float screwDist;
		float fadeTime;
		float fadeScale;
		float texRepeatRate;
		char __pad3[0x4];
		float colors[5][4];
		char __pad4[0x4];
		Beam* beam;
		char __pad5[0x10];
		ValueArray values;
	};

	assert_sizeof(Tracer, 0x100);

	struct Laser
	{
		XHash name;
		Material* material;
		float beam[10];
		FxEffectDef* effect;
		float dot[12];
	};

	assert_sizeof(Laser, 0x70);

	struct FlameTable
	{
		XHash name;
		char __pad0[0x1B0];
		Material* materials[8];
		char __pad1[0x20];
	};

	assert_sizeof(FlameTable, 0x218);

	struct TriggerEffectDesc
	{
		XHash name;
		char __pad0[0x10];
	};

	assert_sizeof(TriggerEffectDesc, 0x18);

	struct BallisticDesc
	{
		XHash name;
		char __pad0[0x18];
	};

	assert_sizeof(BallisticDesc, 0x20);

	struct ShellShock
	{
		XHash name;
		char __pad0[0x70];
		char* string;
		char __pad1[0x18];
	};

	assert_sizeof(ShellShock, 0x98);

	struct StatusEffectData
	{
		char __pad0[0x28];
		PostFxBundle* postFxBundle0;
		PostFxBundle* postFxBundle1;
		TagFx* tagFx0;
		TagFx* tagFx1;
		TagFx* tagFx2;
		char __pad1[0x8];
		ScriptBundle* scriptBundle;
		char __pad2[0x18];
		RumbleInfo* rumble;
		char __pad3[0x30];
		Gesture* gesture;
		GestureTable* gestureTable;
		char __pad4[0x8];
	};

	assert_sizeof(StatusEffectData, 0xC8);

	struct StatusEffectFx
	{
		FxEffectDef* effect0;
		FxEffectDef* effect1;
		char __pad0[0x10];
	};

	assert_sizeof(StatusEffectFx, 0x20);

	struct StatusEffect
	{
		XHash name;
		char __pad0[0x10];
		ShellShock* shellShock;
		StatusEffectData data;
		char __pad1[0x80];
		GfxImage* image;
		char __pad2[0x30];
		StatusEffectFx fx;
		ValueArray values;
		char __pad3[0x40];
	};

	assert_sizeof(StatusEffect, 0x210);

	struct WeaponCamoLayer
	{
		Material* material;
		float translation[2];
		float scale[2];
		float rotation;
		float normalMapBlend;
		float glossMapBlend;
		char __pad0[0x4];
		GfxImage* image;
		char __pad1[0xC];
		std::uint16_t flags;
		std::uint16_t __pad2;
	};

	assert_sizeof(WeaponCamoLayer, 0x40);

	struct WeaponCamoEntry
	{
		Material** materials;
		GfxImage** images;
		WeaponCamoLayer* layers;
		std::uint16_t count;
		char __pad0[0x6];
	};

	assert_sizeof(WeaponCamoEntry, 0x20);

	struct WeaponCamo
	{
		XHash name;
		std::uint64_t entryCount;
		WeaponCamoEntry* entries;
		char __pad0[0x8];
	};

	assert_sizeof(WeaponCamo, 0x20);

	struct WeaponCamoBindingEntry
	{
		std::uint64_t materialCount;
		Material** materials;
		std::uint64_t indexCount;
		std::uint16_t* indices;
	};

	assert_sizeof(WeaponCamoBindingEntry, 0x20);

	struct WeaponCamoBinding
	{
		XHash name;
		std::uint64_t entryCount;
		WeaponCamoBindingEntry* entries;
		WeaponCamo* camo;
	};

	assert_sizeof(WeaponCamoBinding, 0x20);

	struct SharedWeaponSounds
	{
		XHash name;
		SurfaceSoundDef* surfaceSoundDef0;
		SurfaceSoundDef* surfaceSoundDef1;
		EntitySoundImpacts* entitySoundImpacts[9];
		char __pad0[0x120];
	};

	assert_sizeof(SharedWeaponSounds, 0x180);

	struct Objective
	{
		XHash name;
		char __pad0[0x38];
		char* string;
		char __pad1[0x78];
		GfxImage* image0;
		char __pad2[0x8];
		GfxImage* image1;
		char __pad3[0x20];
		GfxImage* image2;
		char __pad4[0x18];
		ScriptBundleObject bundle;
		char __pad5[0x8];
		GfxImage* image3;
		char __pad6[0x18];
	};

	assert_sizeof(Objective, 0x160);

	struct WeaponBlueprintEntry
	{
		char __pad0[0x8];
		GfxImage* image;
		XModel* models[12];
		WeaponCamoBinding* camoBinding;
	};

	assert_sizeof(WeaponBlueprintEntry, 0x78);

	struct WeaponBlueprint
	{
		XHash name;
		char __pad0[0x10];
		XModel* models[12];
		std::int32_t entryCount;
		char __pad1[0x4];
		WeaponBlueprintEntry* entries;
		char __pad2[0x8];
		XAnim** anims0;
		XAnim** anims1;
		FxEffectDef* effects0[5];
		TagFx* tagFx;
		FxImpactTable* impactTables[2];
		FxEffectDef* effects1[4];
		Tracer** tracers0;
		Tracer** tracers1;
		char __pad3[0x8];
		WeaponCamoBinding* camoBinding;
		ScriptBundle* scriptBundle;
		ScriptBundleObject bundle;
	};

	assert_sizeof(WeaponBlueprint, 0x148);

	struct AttachmentEntry
	{
		char __pad0[0x20];
	};

	assert_sizeof(AttachmentEntry, 0x20);

	struct Attachment
	{
		XHash name;
		char __pad18[0x10];
		std::int32_t attachmentType;
		char __pad48[0x2C];
		GfxImage* image;
		char __pad85[0x35];
		bool silenced;
		char __pad8C[0x6];
		bool dualMag;
		bool laserSight;
		bool infrared;
		char __pad94[0x5];
		float damageRangeScale;
		char __padA4[0xC];
		float damageScales[6];
		float damageRangeScales[6];
		float multishotBaseDamageScales[6];
		float multishotBaseDamageRangeScales[6];
		char __pad230[0x12C];
		float adsFlinchScalar;
		float adsFiringFlinchScalar;
		float adsTurnRateScalar;
		char __pad26C[0x30];
		float adsZoom1_focalLength;
		float adsZoom1_fStop;
		float adsZoom2_focalLength;
		float adsZoom2_fStop;
		float adsZoom3_focalLength;
		float adsZoom3_fStop;
		float adsZoomInFrac;
		float adsZoomOutFrac;
		float adsTransInTimeScale;
		float adsTransOutTimeScale;
		char __pad2A4[0x10];
		float adsIdleAmountScale;
		char __pad2C4[0x1C];
		float adsScopeBlurAmount;
		float adsScopeBlurStart;
		char __pad314[0x48];
		float adsMoveSpeedScale;
		float adsFiringSpeedScale;
		char __pad38C[0x8];
		float kickScale; // 0 is not set
		float kickYawScale;
		float kickPitchScale;
		char __pad3A0[0x5C];
		float hipSpreadMinScale;
		float hipSpreadMaxScale;
		char __pad3EC[0x58];
		float fireTimeScale;
		char __pad3F8[0x8];
		float burstDelayTimeScale;
		char __pad404[0x8];
		float reloadTimeScale;
		float reloadEmptyTimeScale;
		float reloadAddTimeScale;
		float reloadEmptyAddTimeScale;
		float reloadQuickTimeScale;
		float reloadQuickEmptyTimeScale;
		float reloadQuickAddTimeScale;
		float reloadQuickEmptyAddTimeScale;
		char __pad444[0x20];
		float clipSizeScale;
		std::int32_t clipSize;
		char __pad500[0xB4];
		RumbleInfo* rumble;
		StatusEffect* statusEffects[4];
		std::int32_t entryCount0;
		char __pad2[0x4];
		AttachmentEntry* entries0;
		std::int32_t entryCount1;
		char __pad3[0x4];
		AttachmentEntry* entries1;
		std::int32_t entryCount2;
		char __pad4[0x4];
		AttachmentEntry* entries2;
		char __pad580[0x28];
		float adsSwayMaxAngle;
		float adsSwayLerpSpeed;
		float adsSwayPitchScale;
		float adsSwayYawScale;
		float adsSwayHorizScale;
		float adsSwayVertScale;
		char __pad59C[0x4];
		float adsSwayTransitionLerpSpeed;
		char __pad5B8[0x18];
		ValueArray values0;
		char __pad6[0x30];
		ValueArray values1;
		char __pad65D[0x55];
		bool adsSwayOverride;
		char __pad820[0x1C2];
	};

	assert_sizeof(Attachment, 0x820);

	struct AttachmentModelSet
	{
		XModel* models[3];
	};

	assert_sizeof(AttachmentModelSet, 0x18);

	struct AttachmentModelPair
	{
		XModel* models[2];
	};

	assert_sizeof(AttachmentModelPair, 0x10);

	struct AttachmentUniqueView
	{
		char __pad0[0x8];
		std::int32_t modelAssociation;
		char __pad4[0x4];
		AttachmentModelSet viewModels[2];
		scr_string_t viewModelTags[2];
		float viewModelOrigins[2][3];
		float viewModelAngles[2][3];
		AttachmentModelSet worldModels[2];
		scr_string_t worldModelTags[2];
		float worldModelOrigins[2][3];
		float worldModelAngles[2][3];
		char __pad2[0x18];
		GfxImage* image;
		char __pad3[0x10];
	};

	assert_sizeof(AttachmentUniqueView, 0x110);

	enum WeaponEffect // sub_7FF6DD320F70
	{
		WEAPON_EFFECT_VIEW_GAS = 0,
		WEAPON_EFFECT_VIEW_SMOKE = 1,
		WEAPON_EFFECT_VIEW_UNKNOWN2 = 2,
		WEAPON_EFFECT_WORLD_GAS = 3,
		WEAPON_EFFECT_WORLD_SMOKE = 4,
		WEAPON_EFFECT_WORLD_UNKNOWN5 = 5,
	};

	enum AttachmentUniqueEffect
	{
		ATTACHMENT_UNIQUE_EFFECT_VIEW_GAS = 0,
		ATTACHMENT_UNIQUE_EFFECT_VIEW_SMOKE = 1,
		ATTACHMENT_UNIQUE_EFFECT_WORLD_GAS = 2,
		ATTACHMENT_UNIQUE_EFFECT_WORLD_SMOKE = 3,
	};

	struct AttachmentUnique
	{
		XHash name;
		char __pad0[0x18];
		GfxImage* images0[4];
		std::int32_t attachmentType;
		char __pad1[0x2C];
		scr_string_t* hideTags;
		scr_string_t* strings1;
		AttachmentUniqueView views[2];
		char __pad2[0x8];
		AttachmentModelPair attachViewModels[3];
		scr_string_t attachViewModelTags[3];
		float attachViewModelOrigins[3][3];
		float attachViewModelAngles[3][3];
		char __pad3[0x4];
		AttachmentModelPair attachWorldModels[3];
		scr_string_t attachWorldModelTags[3];
		float attachWorldModelOrigins[3][3];
		float attachWorldModelAngles[3][3];
		char __pad4[0x4];
		XModel* models[2];
		FxEffectDef* effect;
		WeaponCamo* camo;
		WeaponCamoBinding* camoBinding;
		bool disableBaseWeaponAttachment;
		bool disableBaseWeaponClip;
		char __pad5[0xA6];
		GfxImage* images1[2];
		char __pad6[0x70];
		XAnim** anims0;
		XAnim** anims1;
		char __pad7[0x40];
		Gesture** gestures;
		char __pad8[0x70];
		SharedWeaponSounds* sounds[2];
		XHash fireSound;
		XHash fireSoundPlayer;
		char __pad14[0x8];
		XHash fireBurstSound;
		XHash fireBurstSoundPlayer;
		char __pad18[0x8];
		XHash loopFireSound;
		XHash loopFireSoundPlayer;
		char __pad19[0x20];
		XHash loopFireEndSound;
		XHash loopFireEndSoundPlayer;
		char __pad20[0x38];
		XHash lastShotSound;
		XHash lastShotSoundPlayer;
		XHash killcamStartFireSound;
		XHash killcamStartFireSoundPlayer;
		XHash crackSound;
		char __pad15[0xA0];
		FxEffectDef* effects0[9];
		FxEffectDef* effect0;
		TagFx* tagFx0;
		TagFx* tagFx1;
		char __pad10[0x10];
		float viewFlashOffsets[2][3];
		float worldFlashOffsets[2][3];
		FxImpactTable* impactTables[4];
		FxEffectDef* effects1[4];
		char __pad11[0x38];
		Tracer** tracers0;
		Tracer** tracers1;
		Laser* lasers[3];
		char __pad12[0xC];
		float adsDofStart;
		float adsDofEnd;
		char __pad16[0x8];
		bool overrideLeftHandIK;
		bool overrideLeftHandProneIK;
		float ikLeftHandOffset[3];
		float ikLeftHandRotation[3];
		float ikLeftHandProneOffset[3];
		float ikLeftHandProneRotation[3];
		char __pad17[0x100];
		WeaponValueTables valueTables;
		char __pad13[0x310];
	};

	assert_sizeof(AttachmentUnique, 0xDF0);

	struct WeaponStyleEntry
	{
		char __pad0[0x8];
		WeaponStyleSettings* settings;
	};

	assert_sizeof(WeaponStyleEntry, 0x10);

	struct WeaponModelSet
	{
		char __pad0[0x8];
		XModel* model0;
		XModel* model1;
		FxEffectDef* effect;
		char __pad1[0x18];
	};

	assert_sizeof(WeaponModelSet, 0x38);

	struct WeaponStatusEffect
	{
		StatusEffect* statusEffect;
		char __pad0[0x18];
	};

	assert_sizeof(WeaponStatusEffect, 0x20);

	struct WeaponValueEntry
	{
		char __pad0[0x8];
	};

	assert_sizeof(WeaponValueEntry, 0x8);

	struct WeaponData
	{
		char __pad0[0x5DC];
	};

	assert_sizeof(WeaponData, 0x5DC);

	struct Weapon
	{
		XHash name;
		char __pad13[0x8];
		XHash displayName;
		char __pad0[0x38];
		XHash projectileSound;
		XHash projectileFireSound;
		char __pad19[0x18];
		XHash fireSound;
		XHash fireSoundPlayer;
		char __pad10[0x18];
		XHash fireBurstSound;
		XHash fireBurstSoundPlayer;
		char __pad14[0x18];
		XHash loopFireSound;
		XHash loopFireSoundPlayer;
		char __pad15[0x30];
		XHash loopFireEndSound;
		XHash loopFireEndSoundPlayer;
		char __pad16[0x18];
		XHash killcamStartFireSound;
		char __pad17[0x10];
		XHash killcamStartFireSoundPlayer;
		char __pad18[0x18];
		XHash emptyFireSound;
		XHash emptyFireSoundPlayer;
		char __pad11[0x18];
		XHash whizbySound;
		char __pad20[0x1C8];
		XHash shellCasing;
		XHash shellCasingPlayer;
		char __pad12[0xB0];
		XHash projExplosionSound;
		XHash projExplosionSoundPlayer;
		char __pad21[0x18];
		XHash projDudSound;
		char __pad22[0x8];
		XHash projRepulsedSound;
		char __pad23[0x68];
		XHash reticleWidget;
		XAnim** anims0;
		XAnim** anims1;
		scr_string_t* hideTags;
		scr_string_t* strings1;
		scr_string_t* strings2;
		XCam* cams[3];
		TagFx* tagFx0;
		WeaponValueEntry* values0;
		WeaponValueEntry* values1;
		WeaponValueEntry* values2;
		WeaponValueEntry* values3;
		WeaponValueEntry* values4;
		WeaponValueEntry* values5;
		Gesture** gestures;
		char __pad1[0x8];
		GestureTable** gestureTables;
		WeaponStatusEffect statusEffects[5];
		Tracer** tracers0;
		Tracer** tracers1;
		WeaponCamo* camo;
		WeaponCamoBinding* camoBinding;
		Attachment** attachments;
		AttachmentUnique** attachmentUniques;
		char __pad2[0x400];
		WeaponData* data;
		WeaponTunables* tunables;
		WeaponStyleEntry styles[9];
		WeaponBlueprint** blueprints;
		WeaponSecondaryMovement* secondaryMovement;
		CinematicMotion* cinematicMotion;
		XAnim* anims2[2];
		XModel* models0[2];
		XModel* model0;
		XModel* models1[3];
		scr_string_t modelTags1[3];
		float modelOrigins1[3][3];
		float modelAngles1[3][3];
		char __pad3[0x4];
		XModel* models2[3];
		scr_string_t modelTags2[3];
		float modelOrigins2[3][3];
		float modelAngles2[3][3];
		char __pad4[0x4];
		FxEffectDef* effects0[14];
		FxEffectDef* effect0;
		TagFx* tagFx1[3];
		FxEffectDef* effect1;
		SharedWeaponSounds* sounds[2];
		TagFx* tagFx2[4];
		TagFx* tagFx3[4];
		GfxImage* images0[5];
		char* string;
		FxEffectDef* effects2[6];
		GfxImage* images1[3];
		XModel* models3[6];
		GfxImage* images2[3];
		GfxImage* images3[2];
		Material* materials[5];
		GfxImage* images4[7];
		RumbleInfo* rumbles[15];
		Laser* lasers[3];
		FlameTable* flameTables[2];
		Beam* beams[7];
		GfxImage* images5[3];
		BallisticDesc* ballisticDesc;
		GfxImage* image0;
		Objective* objectives[2];
		XModel* models4[2];
		FxEffectDef* effects3[5];
		XModel* model5;
		FxEffectDef* effects4[2];
		FxEffectDef* effects5[13];
		TagFx* tagFx4[2];
		FxEffectDef* effect2;
		FxEffectDef* effects6[3];
		char __pad5[0x10];
		FxImpactTable* impactTables[5];
		ImpactSoundsTable* impactSoundsTables[5];
		ScriptBundle* scriptBundles0[6];
		GfxImage* images6[3];
		ScriptBundle* scriptBundle1;
		TriggerEffectDesc* triggerEffects[2];
		char __pad6[0x35C];
		std::int32_t blueprintCount;
		char __pad7[0x34];
		std::int32_t valueCount0;
		std::int32_t valueCount1;
		std::int32_t valueCount2;
		char __pad8[0xB8];
		WeaponModelSet modelSets[4];
		char __pad9[0x320];
	};

	assert_sizeof(Weapon, 0x1918);

	struct FontIconEntry
	{
		char __pad0[0x8];
		GfxImage* image;
		char __pad1[0x10];
	};

	assert_sizeof(FontIconEntry, 0x20);

	struct FontIconAlias
	{
		char __pad0[0xC];
	};

	assert_sizeof(FontIconAlias, 0xC);

	struct FontIcon
	{
		XHash name;
		std::int32_t entryCount;
		std::int32_t aliasCount;
		FontIconEntry* entries;
		FontIconAlias* aliases;
	};

	assert_sizeof(FontIcon, 0x20);

	struct RawTextFile
	{
		XHash name;
		std::int32_t length;
		char __pad0[0x4];
		char* buffer;
	};

	assert_sizeof(RawTextFile, 0x18);

	struct AnimTree
	{
		XHash name;
		char __pad0[0x8];
		std::int32_t size;
		char __pad1[0x4];
		char* data;
	};

	assert_sizeof(AnimTree, 0x20);

	struct FootstepEntry
	{
		std::int32_t surfaceSoundDefCount;
		char __pad0[0x4];
		SurfaceSoundDef** surfaceSoundDefs;
		std::int32_t hashCount;
		char __pad1[0x4];
		XHash* hashes;
		SndAliasModifier* modifier;
	};

	assert_sizeof(FootstepEntry, 0x28);

	struct FootstepTable
	{
		XHash name;
		FootstepEntry entries[9];
	};

	assert_sizeof(FootstepTable, 0x170);

	struct PlayerGlobalTunables;

	struct AimTable
	{
		XHash name;
		char __pad0[0x258];
	};

	assert_sizeof(AimTable, 0x260);

	struct ShootTable
	{
		XHash name;
		char __pad0[0x3E8];
	};

	assert_sizeof(ShootTable, 0x3F0);

	struct AnimSelectorColumn
	{
		char __pad0[0x18];
	};

	assert_sizeof(AnimSelectorColumn, 0x18);

	struct AnimSelectorCell
	{
		char __pad0[0x10];
	};

	assert_sizeof(AnimSelectorCell, 0x10);

	struct AnimSelectorRowData0
	{
		char __pad0[0x20];
	};

	assert_sizeof(AnimSelectorRowData0, 0x20);

	struct AnimSelectorRowData1
	{
		char __pad0[0x30];
	};

	assert_sizeof(AnimSelectorRowData1, 0x30);

	struct AnimSelectorRow
	{
		AnimSelectorCell* cells;
		std::int32_t cellCount;
		char __pad0[0x4];
		AnimSelectorRowData0* data0;
		AnimSelectorRowData1* data1;
	};

	assert_sizeof(AnimSelectorRow, 0x20);

	struct AnimSelectorDefault
	{
		char __pad0[0x10];
	};

	assert_sizeof(AnimSelectorDefault, 0x10);

	struct AnimSelector
	{
		char __pad0[0x8];
		AnimSelectorColumn* columns;
		std::int32_t columnCount;
		char __pad1[0x4];
		AnimSelectorRow* rows;
		std::int32_t rowCount;
		char __pad2[0x4];
		AnimSelectorDefault* defaultRow;
		char __pad3[0x38];
	};

	assert_sizeof(AnimSelector, 0x68);

	struct AnimSelectorTable
	{
		XHash name;
		AnimSelector* selectors;
		std::int32_t selectorCount;
		char __pad0[0x4];
	};

	assert_sizeof(AnimSelectorTable, 0x18);

	struct AnimMappingEntry
	{
		std::uint64_t animCount;
		XAnim** anims;
	};

	assert_sizeof(AnimMappingEntry, 0x10);

	struct AnimMappingTable
	{
		XHash name;
		XHash* hashes;
		AnimMappingEntry* entries;
		std::int32_t entryCount;
		char __pad0[0x4];
	};

	assert_sizeof(AnimMappingTable, 0x20);

	struct AnimState
	{
		char __pad0[0x10];
		std::int32_t* indices;
		std::int32_t indexCount;
		char __pad1[0x4];
	};

	assert_sizeof(AnimState, 0x20);

	struct AnimStateTransition
	{
		char __pad0[0x88];
		std::int32_t* indices;
		std::int32_t indexCount;
		char __pad1[0x4];
	};

	assert_sizeof(AnimStateTransition, 0x98);

	struct AnimStateParameter
	{
		char __pad0[0x80];
	};

	assert_sizeof(AnimStateParameter, 0x80);

	struct AnimStateMachine
	{
		XHash name;
		AnimState* states;
		std::int32_t stateCount;
		char __pad0[0x4];
		AnimStateTransition* transitions;
		std::int32_t transitionCount;
		char __pad1[0x4];
		AnimStateParameter* parameters;
		std::int32_t parameterCount;
		char __pad2[0x4];
	};

	assert_sizeof(AnimStateMachine, 0x38);

	struct BehaviorTransition
	{
		char __pad0[0x20];
	};

	assert_sizeof(BehaviorTransition, 0x20);

	struct BehaviorState
	{
		char __pad0[0x38];
		BehaviorTransition* transitions;
		std::uint32_t transitionCount;
		char __pad1[0x4];
	};

	assert_sizeof(BehaviorState, 0x48);

	struct BehaviorStateMachine
	{
		XHash name;
		BehaviorState* states;
		std::uint32_t stateCount;
		char __pad0[0x4];
	};

	assert_sizeof(BehaviorStateMachine, 0x18);

	struct BehaviorTreeNode
	{
		char __pad0[0x18];
		std::int32_t* children;
		std::uint32_t childCount;
		char __pad1[0x4];
		BehaviorStateMachine* stateMachine;
		char __pad2[0x50];
	};

	assert_sizeof(BehaviorTreeNode, 0x80);

	struct BehaviorTree
	{
		XHash name;
		BehaviorTreeNode* nodes;
		std::int32_t nodeCount;
		char __pad0[0x4];
		std::int32_t* roots;
		std::int32_t rootCount;
		char __pad1[0x4];
	};

	assert_sizeof(BehaviorTree, 0x28);

	struct StringTableCell
	{
		char* string;
		char __pad0[0x4];
		std::uint8_t type;
		char __pad1[0x3];
	};

	assert_sizeof(StringTableCell, 0x10);

	struct StringTable
	{
		XHash name;
		std::int32_t columnCount;
		std::int32_t rowCount;
		char __pad0[0x4];
		std::int32_t hashCount;
		StringTableCell* values;
		std::int32_t* cellIndices;
		std::int16_t* cellOrder;
		std::uint64_t* hashes;
	};

	assert_sizeof(StringTable, 0x38);

	struct StructuredTableCell
	{
		char* string;
		std::int32_t type;
		char __pad0[0x4];
	};

	assert_sizeof(StructuredTableCell, 0x10);

	struct StructuredTableProperty
	{
		char* name;
		char __pad0[0x8];
	};

	assert_sizeof(StructuredTableProperty, 0x10);

	struct StructuredTable
	{
		XHash name;
		char __pad0[0x4];
		std::int32_t propertyCount;
		std::int32_t entryCount;
		char __pad1[0x4];
		StructuredTableCell* cells;
		std::int32_t* cellIndices;
		StructuredTableProperty* properties;
		std::int32_t* propertyIndices;
	};

	assert_sizeof(StructuredTable, 0x38);

	struct ScriptBundleList
	{
		XHash name;
		char __pad0[0x4];
		std::uint32_t bundleCount;
		ScriptBundle** bundles;
	};

	assert_sizeof(ScriptBundleList, 0x18);

	struct XModelAlias
	{
		XHash name;
		XModel* models[50];
	};

	assert_sizeof(XModelAlias, 0x198);

	struct CharacterModelPair
	{
		XModelAlias* alias;
		XModel* model;
	};

	assert_sizeof(CharacterModelPair, 0x10);

	struct CharacterModelEntry
	{
		XModel* model;
		char __pad0[0x8];
	};

	assert_sizeof(CharacterModelEntry, 0x10);

	struct Character
	{
		XHash name;
		ScriptBundle* scriptBundles0[2];
		ScriptBundleList* scriptBundleList;
		ScriptBundle* scriptBundles1[8];
		XModel* model0;
		XModelAlias* alias0;
		XModel* model1;
		XModelAlias* aliases0[2];
		XModel* model2;
		XModelAlias* alias1;
		XModel* model3;
		XModelAlias* alias2;
		XModel* models0[3];
		CharacterModelPair modelPairs[8];
		XModelAlias* alias3;
		CharacterModelEntry modelEntries[17];
		Ragdoll* ragdoll;
		char* string0;
		char* string1;
		char __pad0[0x8];
		FxEffectDef* effects[2];
	};

	assert_sizeof(Character, 0x288);

	struct AIType
	{
		XHash name;
		char* string;
		char __pad0[0x20];
		Weapon* weapons0[4];
		char __pad1[0x448];
		Weapon* weapons1[4];
		char __pad2[0x8];
		Weapon* weapon;
		char __pad3[0xE8];
		FootstepTable* footstepTable;
		char __pad4[0x8];
		SurfaceFxTable* surfaceFxTables[2];
		char __pad5[0x88];
		ScriptBundle* scriptBundle0;
		char __pad6[0x138];
		Character* characters[8];
		char __pad7[0x8];
		BehaviorTree* behaviorTree;
		AnimStateMachine* animStateMachine;
		AnimSelectorTable* animSelectorTable;
		char __pad8[0x8];
		AnimMappingTable* animMappingTables[3];
		AimTable* aimTable;
		ShootTable* shootTable;
		ScriptBundle* scriptBundle1;
		ScriptBundle* scriptBundles0[5];
		ScriptBundle* scriptBundles1[3];
		char __pad9[0x18];
		ScriptBundle* scriptBundles2[2];
		char __pad10[0x928];
		GfxImage* image;
		char __pad11[0x18];
		ScriptBundle* scriptBundle2;
		char __pad12[0x110];
	};

	assert_sizeof(AIType, 0x12F8);

	struct VehicleFxDef
	{
		XHash name;
		char __pad0[0x8];
		FxEffectDef* effects0[40];
		FxEffectDef* effects1[40];
		FxEffectDef* effects2[40];
	};

	assert_sizeof(VehicleFxDef, 0x3D0);

	struct OverheadCameraKey
	{
		char __pad0[0x8];
	};

	assert_sizeof(OverheadCameraKey, 0x8);

	struct OverheadCameraValues
	{
		char __pad0[0x8];
		OverheadCameraKey* values0;
		std::int32_t valueCount0;
		char __pad1[0x4];
		OverheadCameraKey* values1;
		std::int32_t valueCount1;
		char __pad2[0x4];
		OverheadCameraKey* values2;
		std::int32_t valueCount2;
		char __pad3[0x4];
		OverheadCameraKey* values3;
		std::int32_t valueCount3;
		char __pad4[0x4];
	};

	assert_sizeof(OverheadCameraValues, 0x48);

	struct OverheadCameraTunables
	{
		XHash name;
		char __pad0[0x20];
		OverheadCameraValues values0;
		OverheadCameraValues values1;
		char __pad1[0x38];
		CinematicMotion* cinematicMotion;
	};

	assert_sizeof(OverheadCameraTunables, 0xF8);

	struct TTFKerningEntry
	{
		char __pad0[0xA];
	};

	assert_sizeof(TTFKerningEntry, 0xA);

	struct TTFGlyphEntry
	{
		char __pad0[0x6];
	};

	assert_sizeof(TTFGlyphEntry, 0x6);

	struct TTFDef
	{
		XHash name;
		char __pad0[0xC];
		std::int32_t fileSize;
		char* file;
		char __pad1[0x8];
		TTFDef* fallback0;
		TTFDef* fallback1;
		std::int32_t glyphCount;
		char __pad2[0x4];
		std::uint32_t* glyphs;
		GfxImage* image;
		TTFKerningEntry* kerningEntries;
		std::uint32_t kerningCount;
		char __pad3[0x4];
		TTFGlyphEntry* glyphEntries;
		std::uint32_t glyphEntryCount;
		char __pad4[0x4];
	};

	assert_sizeof(TTFDef, 0x70);

	struct CompassIconSet
	{
		GfxImage* images[3];
		char __pad0[0x18];
	};

	assert_sizeof(CompassIconSet, 0x30);

	struct CompassEntry
	{
		GfxImage* image;
		CompassIconSet iconSets[2];
	};

	assert_sizeof(CompassEntry, 0x68);

	struct CompassMapData
	{
		char __pad0[0x10];
		TTFDef* font;
		char __pad1[0x28];
		GfxImage* image0;
		char __pad2[0x18];
		GfxImage* image1;
		GfxImage* image2;
	};

	assert_sizeof(CompassMapData, 0x70);

	struct CompassTunables
	{
		XHash name;
		CompassMapData mapData;
		char __pad0[0x8];
		char* label0;
		char __pad1[0x8];
		char* label1;
		std::uint32_t entryCount;
		char __pad2[0x4];
		CompassEntry* entries;
	};

	assert_sizeof(CompassTunables, 0xA8);

	struct ObjectiveList
	{
		XHash name;
		std::uint32_t objectiveCount;
		char __pad0[0x4];
		Objective** objectives;
	};

	assert_sizeof(ObjectiveList, 0x18);

	struct MapTableCompassSet
	{
		GfxImage* images[3];
		char __pad0[0x28];
	};

	assert_sizeof(MapTableCompassSet, 0x40);

	struct MapTableEntry
	{
		char* name;
		char __pad0[0x20];
		char* string0;
		char __pad1[0x10];
		char* string1;
		char __pad2[0x20];
		GfxImage* previewImages[2];
		char __pad3[0x8];
		std::uint32_t compassSetCount;
		char __pad4[0x4];
		MapTableCompassSet* compassSets;
		char* string2;
		char* string3;
		ObjectiveList* objectiveList;
		char* string4;
		ScriptBundleList* scriptBundleList;
		char __pad5[0x18];
		char* string5;
		GfxImage* image;
		std::uint32_t stringCount0;
		char __pad6[0x4];
		char** strings0;
		char** strings1;
		std::uint32_t stringCount1;
		char __pad7[0x4];
		char** strings2;
		std::uint32_t stringCount2;
		char __pad8[0x4];
		char** strings3;
		char** strings4;
		char __pad9[0x10];
		PlayerGlobalTunables* playerGlobalTunables;
		OverheadCameraTunables* overheadCameraTunables[5];
		char __pad10[0x10];
		CompassTunables* compassTunables[2];
		char __pad11[0x10];
		ScriptBundleObject bundle;
		char __pad12[0x18];
	};

	assert_sizeof(MapTableEntry, 0x1C8);

	struct MapTable
	{
		XHash name;
		std::uint32_t entryCount;
		char __pad0[0x4];
		MapTableEntry** entries;
		std::uint32_t* entryIndices;
		char __pad1[0x8];
		XHash* hashes0;
		XHash* hashes1;
		char __pad2[0x4];
		std::uint32_t hashCount0;
		std::uint32_t hashCount1;
		char __pad3[0x4];
	};

	assert_sizeof(MapTable, 0x48);

	struct MapTableListSpan
	{
		std::uint64_t count;
		XHash* hashes;
	};

	assert_sizeof(MapTableListSpan, 0x10);

	struct MapTableList
	{
		XHash name;
		MapTableListSpan spans[8];
	};

	assert_sizeof(MapTableList, 0x88);

	struct PlayerTunableGroup
	{
		ValueArray values[7];
		char __pad0[0x10];
	};

	assert_sizeof(PlayerTunableGroup, 0x80);

	struct PlayerTunableValues0
	{
		ValueArray values[35];
		char __pad0[0x8];
	};

	assert_sizeof(PlayerTunableValues0, 0x238);

	struct PlayerTunableValues1
	{
		char __pad0[0x8];
		PlayerTunableGroup groups[2];
		ValueArray values[33];
	};

	assert_sizeof(PlayerTunableValues1, 0x318);

	struct PlayerTunableSet
	{
		PlayerTunableValues0 values0;
		PlayerTunableValues1 values1;
	};

	assert_sizeof(PlayerTunableSet, 0x550);

	struct PlayerGlobalTunables
	{
		XHash name;
		PlayerTunableSet sets[3];
		ValueArray values[5];
		CinematicMotion* cinematicMotions[3];
	};

	assert_sizeof(PlayerGlobalTunables, 0x1060);

	struct VehicleSoundParams
	{
		char* name;
		char __pad0[0x20];
	};

	assert_sizeof(VehicleSoundParams, 0x28);

	struct VehicleSoundAlias
	{
		char* name;
		char __pad0[0x20];
	};

	assert_sizeof(VehicleSoundAlias, 0x28);

	struct VehicleSoundEvent
	{
		char* name;
		VehicleSoundParams* params;
		char __pad0[0x8];
		scr_string_t tag0;
		scr_string_t tag1;
	};

	assert_sizeof(VehicleSoundEvent, 0x20);

	struct VehicleSoundDef
	{
		XHash name;
		char __pad0[0x310];
		char* string;
		char __pad1[0x290];
		VehicleSoundAlias aliases[20];
		VehicleSoundEvent events[20];
		char __pad2[0x140];
	};

	assert_sizeof(VehicleSoundDef, 0xC90);

	struct VehicleAssemblyImagePair
	{
		char __pad0[0x28];
		GfxImage* image0;
		GfxImage* image1;
		char __pad1[0x10];
	};

	assert_sizeof(VehicleAssemblyImagePair, 0x48);

	struct VehicleAssemblyTagModel // number plates
	{
		std::uint32_t tag;
		std::uint32_t modelList;
	};

	struct VehicleAssemblyPart
	{
		XHash preset;
		XHash localeSlot;
		XHash envSlot; // wet, snow, mud
		XModel* model;
		DestructibleDef* destructibleDef;
		std::uint64_t tagModelCount;
		VehicleAssemblyTagModel* tagModels;
		char __pad0[0x8];
	};

	assert_sizeof(VehicleAssemblyPart, 0x40);

	struct VehicleAssemblyMaterialSet
	{
		std::uint64_t indexCount;
		std::uint16_t* indices;
		std::uint64_t materialCount;
		Material** materials;
	};

	assert_sizeof(VehicleAssemblyMaterialSet, 0x20);

	struct VehicleAssemblyTag
	{
		float origin[3];
		float angles[3];
		scr_string_t name;
	};

	assert_sizeof(VehicleAssemblyTag, 0x1C);

	struct VehicleAssemblyModelList
	{
		std::uint64_t modelCount;
		XModel** models;
	};

	assert_sizeof(VehicleAssemblyModelList, 0x10);

	struct VehicleAssembly
	{
		XHash name;
		char __pad0[0x10];
		GfxImage* image;
		char __pad1[0x8];
		ScriptBundle* scriptBundle;
		std::uint64_t imagePairCount;
		VehicleAssemblyImagePair* imagePairs;
		std::uint64_t partCount0;
		VehicleAssemblyPart* parts0;
		std::uint64_t indexCount0;
		std::uint16_t* indices0;
		std::uint64_t destructiblePartCount;
		VehicleAssemblyPart* destructibleParts;
		std::uint64_t indexCount1;
		std::uint16_t* indices1;
		std::uint64_t wreckCount;
		VehicleAssemblyPart* wrecks;
		std::uint64_t materialSetCount;
		VehicleAssemblyMaterialSet* materialSets;
		std::uint64_t materialCount;
		Material** materials;
		char __pad2[0x8];
		std::uint64_t tagCount;
		VehicleAssemblyTag* tags;
		std::uint64_t modelListCount;
		VehicleAssemblyModelList* modelLists;
	};

	assert_sizeof(VehicleAssembly, 0xD8);

	struct VehicleTireFx
	{
		char __pad0[0x20];
		FxEffectDef* effect;
	};

	assert_sizeof(VehicleTireFx, 0x28);

	struct VehicleSurfaceFx
	{
		char __pad0[0x28];
		FxEffectDef* effect;
		SurfaceFxTable* surfaceFxTable;
		char __pad1[0x8];
	};

	assert_sizeof(VehicleSurfaceFx, 0x40);

	struct VehicleBundleEntry
	{
		char __pad0[0x20];
		ScriptBundle* scriptBundle;
		char __pad1[0x30];
	};

	assert_sizeof(VehicleBundleEntry, 0x58);

	struct VehicleSeat
	{
		char __pad0[0xC];
	};

	assert_sizeof(VehicleSeat, 0xC);

	struct VehicleCollision
	{
		ClipMapMesh* mesh;
		ClipMapTable* table;
		char __pad0[0x8];
	};

	assert_sizeof(VehicleCollision, 0x18);

	struct VehicleNamedString
	{
		char* name;
		char __pad0[0x8];
	};

	assert_sizeof(VehicleNamedString, 0x10);

	struct Vehicle
	{
		XHash name;
		char __pad0[0x158];
		ValueArray values0[5];
		char __pad1[0x10];
		ValueArray values1;
		char __pad2[0x4E0];
		VehicleTireFx tireFx[16];
		char __pad3[0x10];
		VehicleSurfaceFx surfaceFx[16];
		char __pad4[0x258];
		VehicleBundleEntry bundleEntries[5];
		CinematicMotion* cinematicMotion;
		char __pad5[0xA8];
		VehicleSoundDef* soundDefs[2];
		char __pad6[0x30];
		char* string0;
		char __pad7[0x40];
		VehicleSeat* seats;
		std::int32_t seatCount;
		char __pad8[0xA4];
		XModel* models[4];
		VehicleCollision* collisions[2];
		char __pad9[0x8];
		FxEffectDef* effect0;
		char __pad10[0x8];
		FxEffectDef* effect1;
		char __pad11[0x8];
		RumbleInfo* rumble0;
		FxEffectDef* effect2;
		char __pad12[0x8];
		VehicleFxDef* fxDef;
		VehicleFxDef* fxDefs[6];
		char __pad13[0x8];
		FxEffectDef* effect3;
		char __pad14[0x10];
		FxEffectDef* effect4;
		char __pad15[0x18];
		FxEffectDef* effect5;
		char __pad16[0x10];
		FxEffectDef* effects0[4];
		char __pad17[0x10];
		FxEffectDef* effects1[4];
		char __pad18[0x10];
		FxEffectDef* effects2[4];
		char __pad19[0x10];
		FxEffectDef* effects3[4];
		char __pad20[0x20];
		char* string1;
		char __pad21[0x10];
		RumbleInfo* rumble1;
		char* string2;
		char __pad22[0x48];
		GfxImage* image0;
		char __pad23[0x18];
		VehicleNamedString strings[19];
		char __pad24[0x8];
		char* string3;
		char __pad25[0x38];
		RumbleInfo* rumble2;
		char __pad26[0x8];
		RumbleInfo* rumbles[4];
		char __pad27[0x48];
		ValueArray values2;
		char __pad28[0x300];
		ScriptBundle* scriptBundles[6];
		AnimStateMachine* animStateMachine;
		AnimSelectorTable* animSelectorTable;
		AnimMappingTable* animMappingTable;
		char __pad29[0x8];
		SurfaceSoundDef* surfaceSoundDef;
		SurfaceFxTable* surfaceFxTable;
		DestructibleDef* destructibleDef;
		GfxImage* image1;
		GfxImage* image2;
		char __pad30[0x18];
		ValueArray values3[5];
		char __pad31[0x8];
		ValueArray values4[7];
		ScriptBundleObject bundle;
		VehicleAssembly* assembly;
	};

	assert_sizeof(Vehicle, 0x1C18);

	struct UnlockableItem
	{
		char* string;
		XHash name;
		char __pad0[0x28];
		GfxImage* images[6];
		char __pad1[0x70];
		std::uint32_t valueCount;
		char __pad2[0x4];
		std::uint32_t* values;
		std::uint32_t tagCount0;
		char __pad3[0x4];
		scr_string_t* tags0;
		std::uint32_t tagCount1;
		char __pad4[0x4];
		scr_string_t* tags1;
		char __pad5[0x10];
		ScriptBundleObject bundle;
	};

	assert_sizeof(UnlockableItem, 0x138);

	struct UnlockableItemTable
	{
		XHash name;
		char __pad0[0x4];
		std::uint32_t itemCount0;
		UnlockableItem** items0;
		char __pad1[0x20];
		std::uint32_t itemCount1;
		char __pad2[0x4];
		UnlockableItem** items1;
	};

	assert_sizeof(UnlockableItemTable, 0x48);

	struct MotionMatchingInput
	{
		XHash name;
		char __pad0[0x1A0];
	};

	assert_sizeof(MotionMatchingInput, 0x1A8);

	struct StorageFile
	{
		char* string;
		XHash name;
		char __pad0[0x8];
		char** fileNames;
		RawFile** files;
		char __pad1[0x4];
		std::uint32_t fileCount;
		char __pad2[0x20];
	};

	assert_sizeof(StorageFile, 0x50);

	struct StorageFileList
	{
		XHash name;
		std::uint32_t fileCount;
		char __pad0[0x4];
		StorageFile** files;
	};

	assert_sizeof(StorageFileList, 0x18);

	struct StoreProduct
	{
		XHash name;
		GfxImage* images[3];
		char* strings0[3];
		char __pad0[0x18];
		char* strings1[2];
		char __pad1[0x18];
		char* strings2[4];
	};

	assert_sizeof(StoreProduct, 0x98);

	struct StoreCategory
	{
		char* string;
		XHash name;
		GfxImage* image;
		char __pad0[0x8];
		std::uint64_t productCount;
		StoreProduct** products;
		char __pad1[0x8];
	};

	assert_sizeof(StoreCategory, 0x38);

	struct StoreCategoryList
	{
		XHash name;
		std::uint64_t categoryCount;
		StoreCategory** categories;
	};

	assert_sizeof(StoreCategoryList, 0x18);

	struct RankLevel
	{
		char __pad0[0x10];
	};

	assert_sizeof(RankLevel, 0x10);

	struct Rank
	{
		XHash name;
		char __pad0[0x28];
		GfxImage* images[2];
		std::uint64_t levelCount;
		RankLevel* levels;
	};

	assert_sizeof(Rank, 0x50);

	struct RankTable
	{
		XHash name;
		std::uint64_t rankCount;
		Rank** ranks;
	};

	assert_sizeof(RankTable, 0x18);

	struct Prestige
	{
		XHash name;
		char __pad0[0x20];
		GfxImage* images[2];
	};

	assert_sizeof(Prestige, 0x38);

	struct PrestigeTable
	{
		XHash name;
		std::uint64_t prestigeCount;
		Prestige** prestiges;
	};

	assert_sizeof(PrestigeTable, 0x18);

	struct FirstPartyEntitlement
	{
		XHash name;
		char* string;
		std::uint64_t idCount;
		char** ids;
	};

	assert_sizeof(FirstPartyEntitlement, 0x20);

	struct FirstPartyEntitlementList
	{
		XHash name;
		std::uint64_t entitlementCount;
		FirstPartyEntitlement** entitlements;
	};

	assert_sizeof(FirstPartyEntitlementList, 0x18);

	struct Entitlement
	{
		XHash name;
		char __pad0[0x8];
		FirstPartyEntitlement* firstPartyEntitlement;
		char __pad1[0x18];
		char* string;
		std::uint64_t valueCount;
		std::uint32_t* values;
	};

	assert_sizeof(Entitlement, 0x48);

	struct EntitlementList
	{
		XHash name;
		std::uint64_t entitlementCount;
		Entitlement** entitlements;
	};

	assert_sizeof(EntitlementList, 0x18);

	struct Sku
	{
		XHash name;
		char __pad0[0x8];
	};

	assert_sizeof(Sku, 0x10);

	struct LabelStore
	{
		XHash name;
		std::uint64_t skuCount;
		Sku** skus;
	};

	assert_sizeof(LabelStore, 0x18);

	struct LabelStoreList
	{
		XHash name;
		std::uint64_t storeCount;
		LabelStore** stores;
	};

	assert_sizeof(LabelStoreList, 0x18);

	struct MilestoneTier
	{
		char __pad0[0x10];
	};

	assert_sizeof(MilestoneTier, 0x10);

	struct Milestone
	{
		XHash name;
		char __pad0[0x8];
		std::uint64_t tierCount;
		MilestoneTier* tiers;
	};

	assert_sizeof(Milestone, 0x20);

	struct MilestoneTable
	{
		XHash name;
		std::uint64_t milestoneCount;
		Milestone** milestones;
	};

	assert_sizeof(MilestoneTable, 0x18);

	struct PlayerSettings
	{
		XHash name;
		char __pad0[0x8];
		std::uint32_t dataSize;
		char __pad1[0x4];
		std::uint8_t* data;
	};

	assert_sizeof(PlayerSettings, 0x20);

	struct BitField
	{
		XHash name;
		char __pad0[0x4];
		std::uint32_t rowCount;
		std::uint32_t columnCount;
		char __pad1[0x4];
		std::uint64_t* bits;
	};

	assert_sizeof(BitField, 0x20);

	struct TacticalQuery
	{
		XHash name;
		char __pad0[0x10];
		char* strings[9];
		char __pad1[0x548];
	};

	assert_sizeof(TacticalQuery, 0x5A8);

	struct RawString
	{
		XHash name;
		char* string;
	};

	assert_sizeof(RawString, 0x10);

	struct LeaderboardColumn
	{
		char* name;
		char __pad0[0x38];
	};

	assert_sizeof(LeaderboardColumn, 0x40);

	struct LeaderboardDef
	{
		XHash name;
		char __pad0[0x4];
		std::int32_t columnCount;
		char __pad1[0x10];
		LeaderboardColumn* columns;
		char __pad2[0x8];
	};

	assert_sizeof(LeaderboardDef, 0x30);

	struct CgMediaTable
	{
		XHash name;
		FootstepTable* footstepTables[10][4];
		SurfaceSoundDef* surfaceSoundDefs[2];
		Material* materials0[31];
		GfxImage* images[76];
		Material* materials1[7];
		SurfaceFxTable* surfaceFxTable;
		PhysPreset* physPreset;
		Beam* beam;
		FxEffectDef* effects[23];
		char __pad0[0xF0];
	};

	assert_sizeof(CgMediaTable, 0x6A8);

	struct BulletPenetration
	{
		XHash name;
		char __pad0[0x1E0];
	};

	assert_sizeof(BulletPenetration, 0x1E8);

	struct LocDmgTable
	{
		XHash name;
		char __pad0[0x58];
	};

	assert_sizeof(LocDmgTable, 0x60);

	struct CinematicCamera
	{
		XHash name;
		char __pad0[0x68];
	};

	assert_sizeof(CinematicCamera, 0x70);

	struct CinematicSequenceShot
	{
		CinematicCamera* camera;
		char __pad0[0x28];
	};

	assert_sizeof(CinematicSequenceShot, 0x30);

	struct CinematicSequence
	{
		XHash name;
		CinematicSequenceShot* shots;
		std::int32_t shotCount;
		char __pad0[0x4];
	};

	assert_sizeof(CinematicSequence, 0x18);

	struct SpectateCameraShot
	{
		CinematicCamera* camera;
		char __pad0[0x8];
	};

	assert_sizeof(SpectateCameraShot, 0x10);

	struct SpectateCameraEntry
	{
		char __pad0[0x20];
		std::int32_t shotCount;
		std::int32_t pointCount;
		char __pad1[0x8];
		SpectateCameraShot* shots;
		float (*points)[3];
	};

	assert_sizeof(SpectateCameraEntry, 0x40);

	struct SpectateCamera
	{
		XHash name;
		std::int32_t entryCount;
		char __pad0[0x4];
		SpectateCameraEntry* entries;
	};

	assert_sizeof(SpectateCamera, 0x18);

	struct HighlightReelSequence
	{
		CinematicSequence* sequence;
		char __pad0[0x8];
	};

	assert_sizeof(HighlightReelSequence, 0x10);

	struct HighlightReelSegment
	{
		char __pad0[0x28];
	};

	assert_sizeof(HighlightReelSegment, 0x28);

	struct HighlightReelInfo
	{
		char __pad0[0x60];
		std::int32_t sequenceCount;
		char __pad1[0x4];
		HighlightReelSequence* sequences;
		std::int32_t segmentCount;
		char __pad2[0x4];
		HighlightReelSegment* segments;
	};

	assert_sizeof(HighlightReelInfo, 0x80);

	struct HighlightReelInfoDefines
	{
		XHash name;
		std::int32_t infoCount;
		char __pad0[0x4];
		HighlightReelInfo* infos;
		HighlightReelInfo** infoPointers;
	};

	assert_sizeof(HighlightReelInfoDefines, 0x20);

	struct HighlightReelValue
	{
		char __pad0[0x8];
	};

	assert_sizeof(HighlightReelValue, 0x8);

	struct HighlightReelValueTable
	{
		XHash name;
		std::uint32_t valueCount;
		char __pad0[0x4];
		HighlightReelValue* values;
	};

	assert_sizeof(HighlightReelValueTable, 0x18);

	struct DLogEventField
	{
		char __pad0[0x28];
	};

	struct DLogEventFieldList
	{
		char __pad0[0x8];
		char* name;
		DLogEventField* fields;
		std::int32_t fieldCount;
		char __pad1[0x4];
	};

	struct DLogEventFieldListEntry
	{
		char __pad0[0x10];
		DLogEventFieldList* list;
		char __pad1[0x8];
	};

	struct DLogEventIntList
	{
		char __pad0[0x20];
		std::int32_t* values;
		std::int32_t valueCount;
		char __pad1[0x4];
	};

	struct DLogEventIntListEntry
	{
		char __pad0[0x8];
		DLogEventIntList* list;
		char __pad1[0x10];
	};

	struct DLogEvent
	{
		char* eventName;
		XHash name;
		char __pad0[0x8];
		char* description;
		char __pad1[0x8];
		DDLFile* ddl;
		DLogEventFieldListEntry* fieldLists;
		std::int32_t fieldListCount;
		char __pad2[0x4];
		DLogEventField* fields;
		std::int32_t fieldCount;
		char __pad3[0x4];
		DLogEventIntListEntry* intLists;
		std::int32_t intListCount;
		char __pad4[0xC];
	};

	assert_sizeof(DLogEventField, 0x28);
	assert_sizeof(DLogEventFieldList, 0x20);
	assert_sizeof(DLogEventFieldListEntry, 0x20);
	assert_sizeof(DLogEventIntList, 0x30);
	assert_sizeof(DLogEventIntListEntry, 0x20);
	assert_sizeof(DLogEvent, 0x68);

	struct ShaderProgramArg
	{
		char __pad0[0xC];
	};

	struct ShaderProgramImage
	{
		GfxImage* image;
		char __pad0[0x10];
	};

	struct ShaderProgram
	{
		char __pad0[0x8];
		std::uint8_t* bytecode;
		std::uint32_t bytecodeSize;
		char __pad1[0x18];
		std::uint32_t argCount;
		ShaderProgramArg* args;
		char __pad2[0x14];
		std::uint8_t imageCount;
		std::uint8_t valueCount;
		char __pad3[0x2];
		ShaderProgramImage* images;
		std::uint64_t* values;
	};

	struct ComputeShader
	{
		char __pad0[0x8];
		ShaderProgram programs[2];
	};

	struct ComputeShaderSet
	{
		XHash name;
		std::uint32_t shaderCount;
		char __pad0[0x4];
		ComputeShader** shaders;
	};

	struct RaytraceShaderLibrary
	{
		char __pad0[0x8];
		std::uint8_t* bytecode;
		std::uint32_t bytecodeSize;
		char __pad1[0x4];
	};

	struct RaytraceShaderHitGroup
	{
		char __pad0[0x8];
		char* name;
		char* entryName;
		char __pad1[0x128];
		ShaderProgram* program;
	};

	struct RaytraceShaderExport
	{
		char __pad0[0x8];
		char* name;
		char* entryName;
		char __pad1[0x128];
	};

	struct RaytraceShaderExportList
	{
		std::uint64_t count;
		RaytraceShaderExport* exports;
	};

	struct RaytraceShaderSymbol
	{
		char __pad0[0x8];
		char* name;
		char __pad1[0xB0];
	};

	struct RaytraceShaderStage
	{
		char __pad0[0x8];
		RaytraceShaderLibrary* library;
		char __pad1[0x18];
		std::uint64_t hitGroupCount;
		RaytraceShaderHitGroup* hitGroups;
		RaytraceShaderExportList exportLists[5];
		std::uint64_t symbolCount;
		RaytraceShaderSymbol* symbols;
	};

	struct RaytraceShader
	{
		char __pad0[0x8];
		RaytraceShaderStage stages[2];
	};

	struct RaytraceShaderSet
	{
		XHash name;
		std::uint32_t shaderCount;
		char __pad0[0x4];
		RaytraceShader** shaders;
	};

	assert_sizeof(ShaderProgramArg, 0xC);
	assert_sizeof(ShaderProgramImage, 0x18);
	assert_sizeof(ShaderProgram, 0x60);
	assert_sizeof(ComputeShader, 0xC8);
	assert_sizeof(ComputeShaderSet, 0x18);
	assert_sizeof(RaytraceShaderLibrary, 0x18);
	assert_sizeof(RaytraceShaderHitGroup, 0x148);
	assert_sizeof(RaytraceShaderExport, 0x140);
	assert_sizeof(RaytraceShaderSymbol, 0xC0);
	assert_sizeof(RaytraceShaderStage, 0x98);
	assert_sizeof(RaytraceShader, 0x138);
	assert_sizeof(RaytraceShaderSet, 0x18);

	struct GameTypeTableEntryValue
	{
		char __pad0[0x38];
	};

	assert_sizeof(GameTypeTableEntryValue, 0x38);

	struct GameTypeTableEntry
	{
		char* strings0[3];
		char __pad0[0x8];
		XHash name;
		char __pad1[0x58];
		char* string0;
		GfxImage* image;
		char __pad2[0x10];
		char* strings1[3];
		ScriptBundleObject bundle;
		char __pad3[0x8];
		std::int32_t dataSize;
		char __pad4[0x4];
		std::uint8_t* data;
		char __pad5[0x18];
		char* string1;
		char __pad6[0x50];
		std::uint32_t valueCount;
		char __pad7[0x4];
		GameTypeTableEntryValue* values;
		char __pad8[0x8];
	};

	assert_sizeof(GameTypeTableEntry, 0x178);

	struct GameTypeTable
	{
		XHash name;
		std::uint32_t entryCount;
		char __pad0[0x4];
		GameTypeTableEntry** entries;
		std::uint32_t* values;
		char __pad1[0x8];
	};

	assert_sizeof(GameTypeTable, 0x28);

	struct CraftIcon
	{
		char __pad0[0x8];
		GfxImage* image;
		XHash name;
		char __pad1[0x20];
	};

	assert_sizeof(CraftIcon, 0x38);

	struct CraftIconList
	{
		XHash name;
		char __pad0[0x8];
		std::uint64_t iconCount;
		CraftIcon** icons;
	};

	assert_sizeof(CraftIconList, 0x20);

	struct CraftWeaponSticker
	{
		char __pad0[0x8];
		GfxImage* image;
		XHash name;
		char __pad1[0x18];
		Material* material;
		char __pad2[0x8];
	};

	assert_sizeof(CraftWeaponSticker, 0x40);

	struct CraftWeaponStickerList
	{
		XHash name;
		char __pad0[0x8];
		std::uint64_t stickerCount;
		CraftWeaponSticker** stickers;
	};

	assert_sizeof(CraftWeaponStickerList, 0x20);

	struct CraftBackground
	{
		char __pad0[0x8];
		XHash name;
		GfxImage* image0;
		GfxImage* image1;
		char __pad1[0x40];
	};

	assert_sizeof(CraftBackground, 0x60);

	struct CraftBackgroundList
	{
		XHash name;
		char __pad0[0xE18];
		std::uint64_t backgroundCount;
		CraftBackground** backgrounds;
	};

	assert_sizeof(CraftBackgroundList, 0xE30);

	struct CraftMaterial
	{
		char __pad0[0x10];
		XHash name;
		char __pad1[0x8];
		GfxImage* image0;
		GfxImage* image1;
		Material* material;
	};

	assert_sizeof(CraftMaterial, 0x38);

	struct CraftMaterialList
	{
		XHash name;
		char __pad0[0x108];
		std::uint64_t materialCount;
		CraftMaterial** materials;
	};

	assert_sizeof(CraftMaterialList, 0x120);

	struct CraftCategory
	{
		char __pad0[0x8];
		XHash name;
		char __pad1[0x10];
	};

	assert_sizeof(CraftCategory, 0x20);

	struct CraftCategoryList
	{
		XHash name;
		char __pad0[0x10];
		std::uint64_t categoryCount0;
		CraftCategory** categories0;
		std::uint64_t categoryCount1;
		CraftCategory** categories1;
		std::uint64_t categoryCount2;
		CraftCategory** categories2;
	};

	assert_sizeof(CraftCategoryList, 0x48);

	struct CraftWeaponIconTransform
	{
		XHash name;
		char __pad0[0x48];
	};

	assert_sizeof(CraftWeaponIconTransform, 0x50);

	struct CraftWeaponIconTransformList
	{
		XHash name;
		char __pad0[0x8];
		CraftWeaponIconTransform* transforms[1024];
	};

	assert_sizeof(CraftWeaponIconTransformList, 0x2010);

	struct PlayerSoundsTable
	{
		XHash name;
		SurfaceSoundDef* soundDefs0[3];
		char __pad0[0x2F8];
		SurfaceSoundDef* soundDefs1[8];
		SurfaceSoundDef* soundDefs2[3];
		char __pad1[0x2E8];
		SurfaceSoundDef* soundDefs3[8];
	};

	assert_sizeof(PlayerSoundsTable, 0x698);

	struct PlayerFxTable
	{
		XHash name;
		SurfaceFxTable* surfaceFxTables[9];
		FxEffectDef* effects[7];
	};

	assert_sizeof(PlayerFxTable, 0x88);

	struct PlayerRoleCategory
	{
		XHash name;
		char __pad0[0x10];
		GfxImage* image;
		char __pad1[0x8];
		ScriptBundleObject bundle;
	};

	assert_sizeof(PlayerRoleCategory, 0x48);

	struct PlayerRoleCategoryTable
	{
		XHash name;
		std::uint32_t categoryCount;
		char __pad0[0x4];
		PlayerRoleCategory** categories;
	};

	assert_sizeof(PlayerRoleCategoryTable, 0x18);

	struct PlayerOutfitMaterialSlot
	{
		Material* material0;
		Material* material1;
		GfxImage* image;
	};

	assert_sizeof(PlayerOutfitMaterialSlot, 0x18);

	struct PlayerOutfitMaterialImage
	{
		Material* material;
		char __pad0[0x20];
		GfxImage* image;
		char __pad1[0x10];
	};

	assert_sizeof(PlayerOutfitMaterialImage, 0x40);

	struct PlayerOutfitMaterialImageSlot
	{
		PlayerOutfitMaterialImage* materialImage;
		std::uint64_t* values;
		std::uint8_t valueCount;
		char __pad0[0x7];
	};

	assert_sizeof(PlayerOutfitMaterialImageSlot, 0x18);

	struct PlayerOutfitMaterialGroup
	{
		char __pad0[0x20];
		PlayerOutfitMaterialSlot* materialSlots;
		std::uint16_t* materialIndices;
		PlayerOutfitMaterialImageSlot* materialImageSlots;
		std::uint16_t materialImageSlotCount;
		std::uint16_t materialSlotCount;
		char __pad1[0x4];
	};

	assert_sizeof(PlayerOutfitMaterialGroup, 0x40);

	struct PlayerOutfitMaterialSet
	{
		char __pad0[0x20];
		GfxImage* image;
		std::uint32_t indexCount;
		char __pad1[0x4];
		std::uint16_t* indices;
		std::uint32_t groupCount;
		char __pad2[0x4];
		PlayerOutfitMaterialGroup* groups;
		char __pad3[0x8];
	};

	assert_sizeof(PlayerOutfitMaterialSet, 0x50);

	struct PlayerOutfitPart
	{
		char __pad0[0x8];
		ScriptBundleList* bundleList;
		ScriptBundle* bundles[17];
		XModel* models[17];
		XModel* model;
		std::uint32_t materialCount;
		char __pad1[0x4];
		Material** materials;
		char __pad2[0x8];
	};

	assert_sizeof(PlayerOutfitPart, 0x140);

	struct PlayerOutfitModel
	{
		char __pad0[0x8];
		XModel* model;
		std::uint32_t materialCount0;
		char __pad1[0x4];
		Material** materials0;
		char __pad2[0x4];
		std::uint32_t materialCount1;
		Material** materials1;
		char __pad3[0x8];
	};

	assert_sizeof(PlayerOutfitModel, 0x38);

	struct PlayerOutfitBundleSet0
	{
		char __pad0[0x8];
		ScriptBundleList* bundleList;
		ScriptBundle* bundles[17];
		XModel* models0[17];
		XModel* models1[17];
		XModel* models2[6];
		char __pad1[0x8];
	};

	assert_sizeof(PlayerOutfitBundleSet0, 0x1E0);

	struct PlayerOutfitModelList
	{
		char __pad0[0x8];
		XModel* models[14];
		char __pad1[0x8];
	};

	assert_sizeof(PlayerOutfitModelList, 0x80);

	struct PlayerOutfitBundleSet1
	{
		char __pad0[0x8];
		ScriptBundleList* bundleList;
		ScriptBundle* bundles[17];
		XModel* models0[17];
		XModel* models1[17];
		XModel* models2[7];
		char __pad1[0x8];
	};

	assert_sizeof(PlayerOutfitBundleSet1, 0x1E8);

	struct PlayerOutfitIndexSet
	{
		std::uint32_t* values;
		std::uint16_t* indices;
		std::uint16_t valueCount;
		std::uint16_t indexCount;
		char __pad0[0x4];
	};

	assert_sizeof(PlayerOutfitIndexSet, 0x18);

	struct PlayerOutfitImageSet
	{
		char __pad0[0x30];
		GfxImage* image0;
		GfxImage* image1;
		char __pad1[0x20];
	};

	assert_sizeof(PlayerOutfitImageSet, 0x60);

	struct PlayerOutfit
	{
		XHash name;
		char __pad0[0x10];
		GfxImage* image;
		char __pad1[0x8];
		PlayerFxTable* fxTable;
		TagFx* tagFx;
		Ragdoll* ragdoll;
		FxEffectDef* effect;
		scr_string_t tag;
		char __pad2[0x8];
		std::uint32_t partCount;
		PlayerOutfitPart* parts;
		std::uint32_t modelCount;
		char __pad3[0x4];
		PlayerOutfitModel* models;
		std::uint32_t bundleSetCount0;
		char __pad4[0x4];
		PlayerOutfitBundleSet0* bundleSets0;
		std::uint32_t modelListCount;
		char __pad5[0x4];
		PlayerOutfitModelList* modelLists;
		std::uint32_t bundleSetCount1;
		char __pad6[0x4];
		PlayerOutfitBundleSet1* bundleSets1;
		std::uint32_t materialGroupCount;
		char __pad7[0x4];
		PlayerOutfitMaterialGroup* materialGroups;
		std::uint32_t materialSetCount0;
		char __pad8[0x4];
		PlayerOutfitMaterialSet* materialSets0;
		std::uint32_t materialSetCount1;
		char __pad9[0x4];
		PlayerOutfitMaterialSet* materialSets1;
		std::uint32_t indexSetCount;
		char __pad10[0x4];
		PlayerOutfitIndexSet* indexSets;
		std::uint64_t imageSetCount;
		PlayerOutfitImageSet* imageSets;
	};

	assert_sizeof(PlayerOutfit, 0xF0);

	struct CharacterBodyTypeIndexSet
	{
		std::uint32_t* values;
		std::uint32_t valueCount;
		char __pad0[0x4];
	};

	assert_sizeof(CharacterBodyTypeIndexSet, 0x10);

	struct CharacterBodyType
	{
		XHash name;
		char __pad0[0x20];
		ScriptBundle* scriptBundle;
		char* string;
		GfxImage* image;
		std::uint32_t outfitCount;
		char __pad1[0x4];
		PlayerOutfit** outfits;
		char __pad2[0x10];
		ScriptBundleObject bundle;
		PlayerSoundsTable* soundsTable;
		PlayerFxTable* fxTable;
		TagFx* tagFx;
		FootstepTable* footstepTables[5];
		std::uint32_t* values;
		std::uint16_t* indices;
		std::uint16_t valueCount;
		std::uint16_t indexCount;
		char __pad3[0x4];
		CharacterBodyTypeIndexSet* indexSets;
	};

	assert_sizeof(CharacterBodyType, 0xE0);

	struct PlayerMovementValue
	{
		ValueArray values;
		char __pad0[0x8];
	};

	assert_sizeof(PlayerMovementValue, 0x18);

	struct PlayerMovementTunables
	{
		XHash name;
		char __pad0[0x78];
		CinematicMotion* cinematicMotion0;
		char __pad1[0x50];
		PlayerMovementValue values0[7];
		char __pad2[0x8];
		PlayerMovementValue values1[2];
		char __pad3[0x60];
		CinematicMotion* cinematicMotion1;
		char __pad4[0x50];
		PlayerMovementValue values2[7];
		char __pad5[0x8];
		PlayerMovementValue values3[2];
		char __pad6[0x68];
		ValueArray values4[2];
		char __pad7[0x8];
		ValueArray values5[2];
		char __pad8[0x8];
		ValueArray values6[5];
		char __pad9[0x28];
		RumbleInfo* rumbles[4];
	};

	assert_sizeof(PlayerMovementTunables, 0x4A0);

	struct Talent
	{
		XHash name;
		char __pad0[0x120];
		ScriptBundleObject bundle;
	};

	assert_sizeof(Talent, 0x148);

	struct PlayerTalentTemplate
	{
		XHash name;
		std::uint32_t talentCount0;
		char __pad0[0x4];
		Talent** talents0;
		std::uint32_t talentCount1;
		char __pad1[0x4];
		Talent** talents1;
	};

	assert_sizeof(PlayerTalentTemplate, 0x28);

	struct PlayerRoleTemplate
	{
		XHash name;
		char __pad0[0x10];
		CharacterBodyType* bodyType;
		PlayerRoleCategory* category;
		PlayerMovementTunables* movementTunables;
		PlayerTalentTemplate* talentTemplate;
		char __pad1[0x18];
		ScriptBundleObject bundle;
		char __pad2[0xD8];
		ScriptBundle** scriptBundles;
	};

	assert_sizeof(PlayerRoleTemplate, 0x150);

	struct CustomizationTableEntry
	{
		char __pad0[0x8];
		PlayerRoleTemplate* roleTemplate;
	};

	assert_sizeof(CustomizationTableEntry, 0x10);

	struct CustomizationTable
	{
		XHash name;
		std::uint32_t entryCount;
		char __pad0[0x4];
		CustomizationTableEntry** entries;
	};

	assert_sizeof(CustomizationTable, 0x18);

	struct CharacterBodyTypeFrontend
	{
		XHash name;
		char __pad0[0x8];
		ScriptBundleObject bundle;
	};

	struct PlayerRoleTemplateFrontend
	{
		XHash name;
		CharacterBodyTypeFrontend* bodyType;
		ScriptBundleObject bundle;
	};

	struct CustomizationTableFrontendEntry
	{
		char __pad0[0x8];
		PlayerRoleTemplateFrontend* roleTemplate;
	};

	struct CustomizationTableFrontend
	{
		XHash name;
		std::uint32_t entryCount;
		char __pad0[0x4];
		CustomizationTableFrontendEntry** entries;
	};

	struct CharMixer
	{
		XHash name;
		XModel* model;
	};

	assert_sizeof(CharacterBodyTypeFrontend, 0x30);
	assert_sizeof(PlayerRoleTemplateFrontend, 0x30);
	assert_sizeof(CustomizationTableFrontend, 0x18);
	assert_sizeof(CharMixer, 0x10);

	struct Execution
	{
		XHash name;
		char __pad0[0x8];
		scr_string_t tag;
		char __pad1[0xC];
		XCam* xcam0;
		char __pad2[0x8];
		XCam* xcam1;
		char __pad3[0x8];
		XCam* xcam2;
		XAnim* anims[12];
		char __pad4[0x30];
		ScriptBundleObject bundle;
	};

	assert_sizeof(Execution, 0xF8);

	struct PlayerAnimationKey
	{
		std::uint32_t valueCount;
		char __pad0[0x4];
		std::uint64_t* values;
		std::uint32_t* weights0;
		std::uint32_t* weights1;
		std::uint16_t weightCount;
		char __pad1[0x6];
	};

	assert_sizeof(PlayerAnimationKey, 0x28);

	struct PlayerAnimationSet
	{
		char* name;
		std::uint32_t keyCount;
		char __pad0[0x4];
		PlayerAnimationKey* keys;
	};

	assert_sizeof(PlayerAnimationSet, 0x18);

	struct PlayerAnimation
	{
		XHash name;
		std::uint32_t entryCount;
		char __pad0[0x4];
		std::uint32_t* values0;
		std::uint64_t* values1;
		std::uint32_t setCount0;
		char __pad1[0x4];
		PlayerAnimationSet* sets0;
		std::uint32_t setCount1;
		char __pad2[0x4];
		PlayerAnimationSet* sets1;
		char __pad3[0x18];
	};

	assert_sizeof(PlayerAnimation, 0x58);

	struct UIModelDataStruct;

	struct UIModelDataField
	{
		char __pad0[0x18];
		UIModelDataStruct* dataStruct;
	};

	assert_sizeof(UIModelDataField, 0x20);

	struct UIModelDataStruct
	{
		XHash name;
		char __pad0[0x8];
		UIModelDataStruct* parent0;
		char __pad1[0x8];
		UIModelDataStruct* parent1;
		char __pad2[0x18];
		std::uint32_t fieldCount;
		char __pad3[0x4];
		UIModelDataField* fields;
	};

	assert_sizeof(UIModelDataStruct, 0x50);

	enum SprayOrGestureType : std::uint64_t
	{
		SPRAY_OR_GESTURE_TYPE_GESTURE = 0x43391A0572202ED4,
		SPRAY_OR_GESTURE_TYPE_MATERIAL = 0x56D7AB194448A4F3,
		SPRAY_OR_GESTURE_TYPE_GESTURE_TABLE = 0x2339D24B2F9E718B,
	};

	struct SprayOrGestureEntry
	{
		Gesture* gesture0;
		Gesture* gesture1;
		std::uint32_t valueCount;
		std::uint64_t* values;
	};

	struct SprayOrGestureGestures
	{
		Gesture* gesture0;
		Gesture* gesture1;
		std::uint32_t entryCount;
		SprayOrGestureEntry* entries;
	};

	struct SprayOrGestureItem
	{
		XHash name;
		XHash type;
		union
		{
			SprayOrGestureGestures gestures;
			Material* material;
			GestureTable* gestureTable;
		};
		ScriptBundleObject bundle;
	};

	struct SprayOrGestureList
	{
		XHash name;
		std::uint32_t itemCount;
		SprayOrGestureItem** items;
	};

	assert_sizeof(SprayOrGestureEntry, 0x20);
	assert_sizeof(SprayOrGestureGestures, 0x20);
	assert_sizeof(SprayOrGestureItem, 0x50);
	assert_sizeof(SprayOrGestureList, 0x18);
}
