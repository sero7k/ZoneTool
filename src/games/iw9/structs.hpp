#pragma once

namespace zonetool::iw9
{
	typedef float vec_t;
	typedef vec_t vec2_t[2];
	typedef vec_t vec3_t[3];
	typedef vec_t vec4_t[4];

	typedef std::int32_t scr_string_t;

	struct XHash
	{
		std::uint64_t value;
	};

	enum XFileBlock : std::uint8_t
	{
		XFILE_BLOCK_UNKNOWN_0 = 0,
		XFILE_BLOCK_TEMP = 1,
		XFILE_BLOCK_TEMP_PRELOAD = 2,
		XFILE_BLOCK_UNKNOWN_3 = 3,
		XFILE_BLOCK_UNKNOWN_4 = 4,
		XFILE_BLOCK_UNKNOWN_5 = 5,
		XFILE_BLOCK_PHYSICAL = 6, // TODO: not proven
		XFILE_BLOCK_UNKNOWN_7 = 7,
		XFILE_BLOCK_UNKNOWN_8 = 8,
		XFILE_BLOCK_UNKNOWN_9 = 9,
		XFILE_BLOCK_SCRIPT = 10,
		XFILE_BLOCK_RUNTIME = 11,
		XFILE_BLOCK_UNKNOWN_12 = 12,
		XFILE_BLOCK_UNKNOWN_13 = 13,
		XFILE_BLOCK_UNKNOWN_14 = 14,
		XFILE_BLOCK_VIRTUAL = 15,
		MAX_XFILE_COUNT = 16,
	};

	enum XAssetType : std::int32_t
	{
		ASSET_TYPE_PHYSICSLIBRARY = 0,
		ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET = 1,
		ASSET_TYPE_PHYSICS_VFX_EVENT_ASSET = 2,
		ASSET_TYPE_PHYSICSASSET = 3,
		ASSET_TYPE_PHYSICS_FX_PIPELINE = 4,
		ASSET_TYPE_PHYSICS_FX_SHAPE = 5,
		ASSET_TYPE_PHYSICS_DEBUG_DATA = 6,
		ASSET_TYPE_XANIMPARTS = 7,
		ASSET_TYPE_XMODEL_SURFS = 8,
		ASSET_TYPE_XMODEL = 9,
		ASSET_TYPE_MAYHEM = 10,
		ASSET_TYPE_MATERIAL = 11,
		ASSET_TYPE_COMPUTESHADER = 12,
		ASSET_TYPE_LIBSHADER = 13,
		ASSET_TYPE_VERTEXSHADER = 14,
		ASSET_TYPE_HULLSHADER = 15,
		ASSET_TYPE_DOMAINSHADER = 16,
		ASSET_TYPE_PIXELSHADER = 17,
		ASSET_TYPE_TECHNIQUE_SET = 18,
		ASSET_TYPE_IMAGE = 19,
		ASSET_TYPE_SOUNDGLOBALVOLMOD = 20,
		ASSET_TYPE_SOUNDGLOBALENTCHANNEL = 21,
		ASSET_TYPE_SOUNDGLOBALCONTEXT = 22,
		ASSET_TYPE_SOUNDGLOBALMASTER = 23,
		ASSET_TYPE_SOUNDGLOBALWHIZBY = 24,
		ASSET_TYPE_SOUNDGLOBALBULLETCRACK = 25,
		ASSET_TYPE_SOUNDGLOBALPERK = 26,
		ASSET_TYPE_SOUNDGLOBALOCCLUSION = 27,
		ASSET_TYPE_SOUNDGLOBALSURFACEINFO = 28,
		ASSET_TYPE_SOUNDGLOBALCURVE = 29,
		ASSET_TYPE_SOUNDGLOBALDOPPLER = 30,
		ASSET_TYPE_SOUNDGLOBALSHAPECONE = 31,
		ASSET_TYPE_SOUNDGLOBALFUTZ = 32,
		ASSET_TYPE_SOUNDGLOBALSENDEFFECT = 33,
		ASSET_TYPE_SOUNDGLOBALNAMETABLE = 34,
		ASSET_TYPE_SOUNDGLOBALFACTIONTABLE = 35,
		ASSET_TYPE_SOUNDGLOBALSPEAKERMAP = 36,
		ASSET_TYPE_SOUND_BANK = 37,
		ASSET_TYPE_SOUNDBANK_MERGE = 38,
		ASSET_TYPE_SOUND_BANK_TRANSIENT = 39,
		ASSET_TYPE_CLIPMAP = 40,
		ASSET_TYPE_COMWORLD = 41,
		ASSET_TYPE_GLASSWORLD = 42,
		ASSET_TYPE_PATHDATA = 43,
		ASSET_TYPE_NAVMESH = 44,
		ASSET_TYPE_TACGRAPH = 45,
		ASSET_TYPE_AIREGIONGRAPHS = 46,
		ASSET_TYPE_MAP_ENTS = 47,
		ASSET_TYPE_MAP_ENTS_TRZONE = 48,
		ASSET_TYPE_FXWORLD = 49,
		ASSET_TYPE_GFXWORLD = 50,
		ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE = 51,
		ASSET_TYPE_IESPROFILE = 52,
		ASSET_TYPE_LIGHT_DEF = 53,
		ASSET_TYPE_GRADING_CLUT = 54,
		ASSET_TYPE_UI_MAP = 55,
		ASSET_TYPE_FOG_SPLINE = 56,
		ASSET_TYPE_ANIMCLASS = 57,
		ASSET_TYPE_PLAYERANIM = 58,
		ASSET_TYPE_GESTURE = 59,
		ASSET_TYPE_LOCALIZE_ENTRY = 60,
		ASSET_TYPE_ATTACHMENT = 61,
		ASSET_TYPE_WEAPON = 62,
		ASSET_TYPE_VFX = 63,
		ASSET_TYPE_IMPACT_FX = 64,
		ASSET_TYPE_SURFACE_FX = 65,
		ASSET_TYPE_AITYPE = 66,
		ASSET_TYPE_MPTYPE = 67,
		ASSET_TYPE_CHARACTER = 68,
		ASSET_TYPE_XMODELALIAS = 69,
		ASSET_TYPE_RAWFILE = 70,
		ASSET_TYPE_SCRIPTFILE = 71,
		ASSET_TYPE_SCRIPT_DEBUG_DATA = 72,
		ASSET_TYPE_GSCOBJ = 73,
		ASSET_TYPE_GSCGDB = 74,
		ASSET_TYPE_STRINGTABLE = 75,
		ASSET_TYPE_LEADERBOARD = 76,
		ASSET_TYPE_VIRTUAL_LEADERBOARD = 77,
		ASSET_TYPE_DDL = 78,
		ASSET_TYPE_TRACER = 79,
		ASSET_TYPE_VEHICLE = 80,
		ASSET_TYPE_NET_CONST_STRINGS = 81,
		ASSET_TYPE_LUA_FILE = 82,
		ASSET_TYPE_SCRIPTABLE = 83,
		ASSET_TYPE_EQUIPMENT_SND_TABLE = 84,
		ASSET_TYPE_VECTORFIELD = 85,
		ASSET_TYPE_PARTICLE_SIM_ANIMATION = 86,
		ASSET_TYPE_STREAMING_INFO = 87,
		ASSET_TYPE_LASER = 88,
		ASSET_TYPE_GAMEPROPS = 89,
		ASSET_TYPE_MATERIALSTANDARD = 90,
		ASSET_TYPE_BEAM = 91,
		ASSET_TYPE_TTF = 92,
		ASSET_TYPE_SUIT = 93,
		ASSET_TYPE_SUITANIMPACKAGE = 94,
		ASSET_TYPE_CAMERA = 95,
		ASSET_TYPE_HUDOUTLINE = 96,
		ASSET_TYPE_RUMBLE = 97,
		ASSET_TYPE_RUMBLE_GRAPH = 98,
		ASSET_TYPE_ANIM_PACKAGE = 99,
		ASSET_TYPE_SFX_PACKAGE = 100,
		ASSET_TYPE_VFX_PACKAGE = 101,
		ASSET_TYPE_FOOTSTEP_VFX = 102,
		ASSET_TYPE_BEHAVIOR_TREE = 103,
		ASSET_TYPE_BEHAVIORSEQUENCER = 104,
		ASSET_TYPE_SIGHTCONFIG = 105,
		ASSET_TYPE_SIGHTCONFIGTEMPLATE = 106,
		ASSET_TYPE_AI_ANIM_SET = 107,
		ASSET_TYPE_AI_ASM = 108,
		ASSET_TYPE_XANIM_PROCEDURALBONES = 109,
		ASSET_TYPE_XANIM_DYNAMICBONES = 110,
		ASSET_TYPE_RETICLE = 111,
		ASSET_TYPE_XANIMCURVE = 112,
		ASSET_TYPE_COVER_SELECTOR = 113,
		ASSET_TYPE_ENEMY_SELECTOR = 114,
		ASSET_TYPE_CLIENT_CHARACTER = 115,
		ASSET_TYPE_CLOTH_ASSET = 116,
		ASSET_TYPE_CINEMATIC_MOTION = 117,
		ASSET_TYPE_ACCESSORY = 118,
		ASSET_TYPE_LOC_DMG_TABLE = 119,
		ASSET_TYPE_BULLET_PENETRATION = 120,
		ASSET_TYPE_SCRIPT_BUNDLE = 121,
		ASSET_TYPE_BLEND_SPACE_2D = 122,
		ASSET_TYPE_XCAM = 123,
		ASSET_TYPE_CAMO = 124,
		ASSET_TYPE_XCOMPOSITEMODEL = 125,
		ASSET_TYPE_XMODEL_DETAIL_COLLISION = 126,
		ASSET_TYPE_STREAM_TREE_OVERRIDE = 127,
		ASSET_TYPE_KEY_VALUE_PAIRS = 128,
		ASSET_TYPE_ST_TERRAIN = 129,
		ASSET_TYPE_VHMDATA = 130,
		ASSET_TYPE_NATIVE_SCRIPT_PATCH = 131,
		ASSET_TYPE_COLLISION_TILE = 132,
		ASSET_TYPE_EXECUTION = 133,
		ASSET_TYPE_CARRY_OBJECT = 134,
		ASSET_TYPE_SOUND_BANK_LIST = 135,
		ASSET_TYPE_WEAPONACCURACY = 136,
		ASSET_TYPE_DECAL_VOLUME_MATERIAL = 137,
		ASSET_TYPE_DECAL_VOLUME_MASK = 138,
		ASSET_TYPE_DYN_ENTITY_LIST = 139,
		ASSET_TYPE_FXWORLD_TRANSIENT_ZONE = 140,
		ASSET_TYPE_VOLUMETRICHEIGHTMAP = 141,
		ASSET_TYPE_DLOG_SCHEMA = 142,
		ASSET_TYPE_EDGE_LIST = 143,
		ASSET_TYPE_XBONESET = 144,
		ASSET_TYPE_RAGDOLLASSET = 145,
		ASSET_TYPE_PHYSICSBONEGRAPH = 146,
		ASSET_TYPE_CURVE = 147,
		ASSET_TYPE_SKELETONCONSTRAINTS = 148,
		ASSET_TYPE_TRIGGEREFFECT = 149,
		ASSET_TYPE_WEAPONTRIGGER = 150,
		ASSET_TYPE_VOLUMETRICCLOUD = 151,
		ASSET_TYPE_CODCASTERDATA = 152,
		ASSET_TYPE_WATERSYSTEM = 153,
		ASSET_TYPE_WATERBUOYANCY = 154,
		ASSET_TYPE_KEYBINDS = 155,
		ASSET_TYPE_CALLOUTMARKERPING = 156,
		ASSET_TYPE_LIGHTSTATE = 157,
		ASSET_TYPE_RADIANTTELEMETRY = 158,
		ASSET_TYPE_AIMARKUP = 159,
		ASSET_TYPE_SCENARIO = 160,
		ASSET_TYPE_AI_INTERACTION = 161,
		ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT = 162,
		ASSET_TYPE_WATERVIS = 163,
		ASSET_TYPE_GAMETYPE = 164,
		ASSET_TYPE_GAMETYPETABLE = 165,
		ASSET_TYPE_SNDMODIFIER = 166,
		ASSET_TYPE_WEAPONBLUEPRINT = 167,
		ASSET_TYPE_ATTACHMENTBLUEPRINT = 168,
		ASSET_TYPE_MOVINGPLATFORM = 169,
		ASSET_TYPE_HWCONFIG = 170,
		ASSET_TYPE_TIMELAPSESKY = 171,
		ASSET_TYPE_HWCONFIGURATORINFO = 172,
		ASSET_TYPE_OBJECTIVEDATA = 173,
		ASSET_TYPE_FONT = 174,
		ASSET_TYPE_MOTIONMATCHINGFEATURES = 175,
		ASSET_TYPE_MOTIONMATCHINGSET = 176,
		ASSET_TYPE_GAMETYPESTATDATA = 177,
		ASSET_TYPE_FONTICON = 178,
		ASSET_TYPE_CALLOUTMARKERPINGWHEEL = 179,
		ASSET_TYPE_HWCONFIGVAR = 180,
		ASSET_TYPE_ZIVART = 181,
		ASSET_TYPE_MOVIE = 182,
		ASSET_TYPE_MAPINFO = 183,
		ASSET_TYPE_MAPTABLE = 184,
		ASSET_TYPE_ACHIEVEMENT = 185,
		ASSET_TYPE_ACHIEVEMENTLIST = 186,
		ASSET_TYPE_MATERIALDEBUGDATA = 187,
		ASSET_TYPE_SCRIPTABLEVARIANT = 188,
		ASSET_TYPE_LEAGUEPLAYSEASONS = 189,
		ASSET_TYPE_SETTINGCONTEXT = 190,
		ASSET_TYPE_AI_EVENTLIST = 191,
		ASSET_TYPE_SOUNDEVENT = 192,
		ASSET_TYPE_CALLOUTMARKERPINGMETADATA = 193,
		ASSET_TYPE_PROJECT = 194,
		ASSET_TYPE_PROJECTTABLE = 195,
		ASSET_TYPE_GAMEMODE = 196,
		ASSET_TYPE_SNDASSET = 197,
		ASSET_TYPE_GFXUMBRATOME = 198,
		ASSET_TYPE_AUDIOVISUALIZER = 199,
		ASSET_TYPE_MATERIALANIMATIONPARAMS = 200,
		ASSET_TYPE_NAMEPLATESETTINGS = 201,
		ASSET_TYPE_REACTIVEAUDIOPARAMS = 202,
		ASSET_TYPE_REACTIVEVFXPACKAGE = 203,
		ASSET_TYPE_MATERIALTINTANIMATIONPARAMS = 204,
		ASSET_TYPE_MATERIALUVANIMATIONPARAMS = 205,
		ASSET_TYPE_MATERIALCAMOANIMATIONPARAMS = 206,
		ASSET_TYPE_MATERIALANIMATION = 207,
		ASSET_TYPE_IMPACTFXTABLE = 208,
		ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE = 209,
		ASSET_TYPE_REACTIVEOPERATOR = 210,
		ASSET_TYPE_WEATHERVOLUME = 211,
		ASSET_TYPE_VEHICLETRICK = 212,
		ASSET_TYPE_REACTIVEAUDIOPACKAGE = 213,
		ASSET_TYPE_COUNT = 214,
	};

	enum ScriptBundleValueType : std::uint8_t
	{
		SCRIPT_BUNDLE_VALUE_OBJECT = 6,
		SCRIPT_BUNDLE_VALUE_ARRAY = 7,
	};

	struct ScriptBundleObjectEntry;
	struct ScriptBundleValue;

	struct ScriptBundleObject
	{
		unsigned int entryCount;
		unsigned int unknown4;
		ScriptBundleObjectEntry* entries;
	}; assert_sizeof(ScriptBundleObject, 0x10);

	struct ScriptBundleArray
	{
		unsigned int valueCount;
		unsigned int unknown4;
		ScriptBundleValue* values;
	}; assert_sizeof(ScriptBundleArray, 0x10);

	union ScriptBundleValueUnion
	{
		ScriptBundleObject object;
		ScriptBundleArray array;
		char raw[0x18];
	};

	struct ScriptBundleValue
	{
		ScriptBundleValueType type;
		char unknown1[7];
		ScriptBundleValueUnion u;
	}; assert_sizeof(ScriptBundleValue, 0x20);

	struct ScriptBundleObjectEntry
	{
		char key[0x10];
		ScriptBundleValue value;
	}; assert_sizeof(ScriptBundleObjectEntry, 0x30);

	struct ScriptBundleData
	{
		int bufferSize;
		unsigned int unknown4;
		char* buffer;
		ScriptBundleObject root;
	}; assert_sizeof(ScriptBundleData, 0x20);

	struct ScriptBundle
	{
		XHash name;
		char unknown8[8];
		ScriptBundleData data;
	}; assert_sizeof(ScriptBundle, 0x30);

	struct RawFile
	{
		XHash name;
		unsigned int unknown8;
		int compressedLen;
		int len;
		const char* buffer;
	}; assert_sizeof(RawFile, 0x20);

	struct ScriptFile
	{
		XHash name;
		int compressedLen;
		int len;
		int bytecodeLen;
		const char* buffer;
		char* bytecode;
	}; assert_sizeof(ScriptFile, 0x28);

	enum NetConstStringType : std::int32_t
	{
		NETCONSTSTRINGTYPE_XMODEL = 0x0,
		NETCONSTSTRINGTYPE_MATERIAL = 0x1,
		NETCONSTSTRINGTYPE_IMAGE = 0x2,
		NETCONSTSTRINGTYPE_RUMBLE = 0x3,
		NETCONSTSTRINGTYPE_RUMBLEGRAPH = 0x4,
		NETCONSTSTRINGTYPE_VEHICLES = 0x5,
		NETCONSTSTRINGTYPE_VFX = 0x6,
		NETCONSTSTRINGTYPE_LOCSTRING = 0x7,
		NETCONSTSTRINGTYPE_SHOCK = 0x8,
		NETCONSTSTRINGTYPE_CLIENT_TAGS = 0x9,
		NETCONSTSTRINGTYPE_STATUSICON = 0xA,
		NETCONSTSTRINGTYPE_HEADICON = 0xB,
		NETCONSTSTRINGTYPE_OBJECTIVEICON = 0xC,
		NETCONSTSTRINGTYPE_MINIMAPICON = 0xD,
		NETCONSTSTRINGTYPE_WEAPON = 0xE,
		NETCONSTSTRINGTYPE_HINTSTRING = 0xF,
		NETCONSTSTRINGTYPE_ANIM = 0x10,
		NETCONSTSTRINGTYPE_ANIMCLASS = 0x11,
		NETCONSTSTRINGTYPE_NMS = 0x12,
		NETCONSTSTRINGTYPE_LUI = 0x13,
		NETCONSTSTRINGTYPE_SUIT = 0x14,
		NETCONSTSTRINGTYPE_CAMERA = 0x15,
		NETCONSTSTRINGTYPE_HUDOUTLINE = 0x16,
		NETCONSTSTRINGTYPE_GESTURE = 0x17,
		NETCONSTSTRINGTYPE_VISIONSET = 0x18,
		NETCONSTSTRINGTYPE_VSF = 0x19,
		NETCONSTSTRINGTYPE_ATR = 0x1A,
		NETCONSTSTRINGTYPE_CLIENTCHARACTER = 0x1B,
		NETCONSTSTRINGTYPE_XANIMCURVE = 0x1C,
		NETCONSTSTRINGTYPE_CINEMATICMOTION = 0x1D,
		NETCONSTSTRINGTYPE_ACCESSORY = 0x1E,
		NETCONSTSTRINGTYPE_BLENDSPACE2D = 0x1F,
		NETCONSTSTRINGTYPE_CAMO = 0x20,
		NETCONSTSTRINGTYPE_PLAYERANIMSET = 0x21,
		NETCONSTSTRINGTYPE_AITYPE = 0x22,
		NETCONSTSTRINGTYPE_SCRIPTABLEDEF = 0x23,
		NETCONSTSTRINGTYPE_XCOMPOSITEMODEL = 0x24,
		NETCONSTSTRINGTYPE_EXECUTION = 0x25,
		NETCONSTSTRINGTYPE_CARRYOBJECT = 0x26,
		NETCONSTSTRINGTYPE_STICKER = 0x27,
		NETCONSTSTRINGTYPE_VEHICLE_CAMO = 0x28,
		NETCONSTSTRINGTYPE_QED = 0x29,
		NETCONSTSTRINGTYPE_BEM = 0x2A,
		NETCONSTSTRINGTYPE_CUR = 0x2B,
		NETCONSTSTRINGTYPE_XCA = 0x2C,
		NETCONSTSTRINGTYPE_TRE = 0x2D,
		NETCONSTSTRINGTYPE_MOV = 0x2E,
		NETCONSTSTRINGTYPE_SEV = 0x2F,
		NETCONSTSTRINGTYPE_ROP = 0x30,
		NETCONSTSTRINGTYPE_GPR = 0x31,
		NETCONSTSTRINGTYPE_CMP = 0x32,
		NETCONSTSTRINGTYPE_AID = 0x33,
		NETCONSTSTRINGTYPE_SBE = 0x34,
		NETCONSTSTRINGTYPE_SBS = 0x35,
		NETCONSTSTRINGTYPE_SBK = 0x36,
		NETCONSTSTRINGTYPE_SBH = 0x37,
		NETCONSTSTRINGTYPE_HWC = 0x38,
		NETCONSTSTRINGTYPE_COUNT = 0x39,
	};

	enum NetConstStringSource : std::int32_t
	{
		NETCONSTSTRINGSOURCE_GLOBAL = 0x0,
		NETCONSTSTRINGSOURCE_COMMON = 0x1,
		NETCONSTSTRINGSOURCE_PRE_MAP = 0x2,
		NETCONSTSTRINGSOURCE_MAP = 0x3,
		NETCONSTSTRINGSOURCE_MYCHANGES = 0x4,
		NETCONSTSTRINGSOURCE_NONE = 0x5,
	};

	struct NetConstStrings
	{
		XHash name;
		NetConstStringType stringType;
		NetConstStringSource sourceType;
		unsigned int flags;
		unsigned int entryCount;
		std::uint64_t unknown18;
		const char** stringList;
	}; assert_sizeof(NetConstStrings, 0x28);

	struct KeyValuePair
	{
		unsigned int keyHash;
		const char* value;
	}; assert_sizeof(KeyValuePair, 0x10);

	struct KeyValuePairs
	{
		XHash name;
		int numVariables;
		KeyValuePair* keyValuePairs;
	}; assert_sizeof(KeyValuePairs, 0x18);

	struct PhysicsSFXEventAssetRule;
	struct PhysicsSFXEventAssetRules
	{
		int numrules;
		PhysicsSFXEventAssetRule* rules;
	};

	enum PhysicsSFXEventAssetRuleType
	{
		Types_PhysicsSFXEventRule = 0x0,
		Types_PhysicsSFXEventSoundRule = 0x1,
		Types_PhysicsSFXEventMaterialRule = 0x2,
		Types_PhysicsSFXEventAngleRule = 0x3,
		Types_PhysicsSFXEventSpeedRule = 0x4,
		Types_PhysicsSFXEventMassRule = 0x5,
		Types_PhysicsSFXEventGravityRule = 0x6,
		Types_PhysicsSFXEventAtmosphereRule = 0x7,
		Types_PhysicsSFXEventCameraDistanceRule = 0x8,
		Types_PhysicsSFXEventFrequencyRule = 0x9,
		Types_PhysicsSFXEventRuleCount = 0xA,
	};

	struct PhysicsSFXEventAssetSoundRule
	{
		char* hitSoundAlias;
		char* scrapeSoundAlias;
		float scrapeSoundVolumeSpeedThresholdMin;
		float scrapeSoundVolumeSpeedThresholdMax;
		float scrapeSoundVolumeBlendSpeed;
	};

	struct PhysicsSFXEventAssetMaterialEntry
	{
		int surfaceType;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetMaterialRule
	{
		int numentries;
		PhysicsSFXEventAssetMaterialEntry* entries;
	};

	struct PhysicsSFXEventAssetAngleEntry
	{
		float angle;
		float hitSoundVolumeModifierMin;
		float hitSoundVolumeModifierMax;
		float hitSoundPitchModifierMin;
		float hitSoundPitchModifierMax;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetAngleRule
	{
		int numentries;
		PhysicsSFXEventAssetAngleEntry* entries;
	};

	struct PhysicsSFXEventAssetSpeedEntry
	{
		float speedThreshold;
		float hitSoundVolumeModifierMin;
		float hitSoundVolumeModifierMax;
		float hitSoundPitchModifierMin;
		float hitSoundPitchModifierMax;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetSpeedRule
	{
		int numentries;
		PhysicsSFXEventAssetSpeedEntry* entries;
	};

	struct PhysicsSFXEventAssetMassEntry
	{
		float massThreshold;
		float hitSoundVolumeModifierMin;
		float hitSoundVolumeModifierMax;
		float hitSoundPitchModifierMin;
		float hitSoundPitchModifierMax;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetMassRule
	{
		int numentries;
		PhysicsSFXEventAssetMassEntry* entries;
	};

	struct PhysicsSFXEventAssetGravityEntry
	{
		bool gravity;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetGravityRule
	{
		int numentries;
		PhysicsSFXEventAssetGravityEntry* entries;
	};

	struct PhysicsSFXEventAssetAtmosphereEntry
	{
		bool atmosphere;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetAtmosphereRule
	{
		int numentries;
		PhysicsSFXEventAssetAtmosphereEntry* entries;
	};

	struct PhysicsSFXEventAssetCameraDistanceEntry
	{
		float distance;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetCameraDistanceRule
	{
		int numentries;
		PhysicsSFXEventAssetCameraDistanceEntry* entries;
	};

	struct PhysicsSFXEventAssetFrequencyEntry
	{
		int maxEvents;
		PhysicsSFXEventAssetRules rules;
	};

	struct PhysicsSFXEventAssetFrequencyRule
	{
		int numentries;
		PhysicsSFXEventAssetFrequencyEntry* entries;
	};

	union PhysicsSFXEventAssetRuleUnion
	{
		PhysicsSFXEventAssetSoundRule soundRule;
		PhysicsSFXEventAssetMaterialRule materialRule;
		PhysicsSFXEventAssetAngleRule angleRule;
		PhysicsSFXEventAssetSpeedRule speedRule;
		PhysicsSFXEventAssetMassRule massRule;
		PhysicsSFXEventAssetGravityRule gravityRule;
		PhysicsSFXEventAssetAtmosphereRule atmosphereRule;
		PhysicsSFXEventAssetCameraDistanceRule cameraDistanceRule;
		PhysicsSFXEventAssetFrequencyRule frequencyRule;
	};

	struct PhysicsSFXEventAssetRule
	{
		PhysicsSFXEventAssetRuleType type;
		PhysicsSFXEventAssetRuleUnion u;
	};

	struct PhysicsSFXEventEntry48
	{
		char unknown0[0x48];
	};

	struct PhysicsSFXEventUnknown18
	{
		std::uint64_t unknown0;
		int entryCount;
		unsigned int unknownC;
		PhysicsSFXEventEntry48* entries;
	}; assert_sizeof(PhysicsSFXEventUnknown18, 0x18);

	struct PhysicsSFXEventEntry28
	{
		char unknown0[0x28];
	};

	struct PhysicsSFXEventUnknown10
	{
		int entryCount;
		unsigned int unknown4;
		PhysicsSFXEventEntry28* entries;
	}; assert_sizeof(PhysicsSFXEventUnknown10, 0x10);

	struct PhysicsSFXEventData
	{
		PhysicsSFXEventUnknown18* unknown0;
		PhysicsSFXEventUnknown10* unknown8;
	}; assert_sizeof(PhysicsSFXEventData, 0x10);

	struct PhysicsSFXEventAsset
	{
		XHash name;
		PhysicsSFXEventData* data;
	}; assert_sizeof(PhysicsSFXEventAsset, 0x10);

	struct PhysicsVFXEventAssetRule;
	struct PhysicsVFXEventAssetRules
	{
		int numrules;
		PhysicsVFXEventAssetRule* rules;
	};

	enum PhysicsVFXEventAssetRuleType
	{
		Types_PhysicsVFXEventRule = 0x0,
		Types_PhysicsVFXEventParticleEffectRule = 0x1,
		Types_PhysicsVFXEventMaterialRule = 0x2,
		Types_PhysicsVFXEventAngleRule = 0x3,
		Types_PhysicsVFXEventSpeedRule = 0x4,
		Types_PhysicsVFXEventMassRule = 0x5,
		Types_PhysicsVFXEventGravityRule = 0x6,
		Types_PhysicsVFXEventAtmosphereRule = 0x7,
		Types_PhysicsVFXEventCameraDistanceRule = 0x8,
		Types_PhysicsVFXEventFrequencyRule = 0x9,
		Types_PhysicsVFXEventRuleCount = 0xA,
	};

	struct PhysicsVFXEventAssetParticleEffectRule
	{
		char* hitParticleEffectAlias;
		char* scrapeParticleEffectAlias;
	};

	struct PhysicsVFXEventAssetMaterialEntry
	{
		int surfaceType;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetMaterialRule
	{
		int numentries;
		PhysicsVFXEventAssetMaterialEntry* entries;
	};

	struct PhysicsVFXEventAssetAngleEntry
	{
		float angle;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetAngleRule
	{
		int numentries;
		PhysicsVFXEventAssetAngleEntry* entries;
	};

	struct PhysicsVFXEventAssetSpeedEntry
	{
		float speedThreshold;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetSpeedRule
	{
		int numentries;
		PhysicsVFXEventAssetSpeedEntry* entries;
	};

	struct PhysicsVFXEventAssetMassEntry
	{
		float massThreshold;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetMassRule
	{
		int numentries;
		PhysicsVFXEventAssetMassEntry* entries;
	};

	struct PhysicsVFXEventAssetGravityEntry
	{
		bool gravity;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetGravityRule
	{
		int numentries;
		PhysicsVFXEventAssetGravityEntry* entries;
	};

	struct PhysicsVFXEventAssetAtmosphereEntry
	{
		bool atmosphere;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetAtmosphereRule
	{
		int numentries;
		PhysicsVFXEventAssetAtmosphereEntry* entries;
	};

	struct PhysicsVFXEventAssetCameraDistanceEntry
	{
		float distance;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetCameraDistanceRule
	{
		int numentries;
		PhysicsVFXEventAssetCameraDistanceEntry* entries;
	};

	struct PhysicsVFXEventAssetFrequencyEntry
	{
		int maxEvents;
		PhysicsVFXEventAssetRules rules;
	};

	struct PhysicsVFXEventAssetFrequencyRule
	{
		int numentries;
		PhysicsVFXEventAssetFrequencyEntry* entries;
	};

	union PhysicsVFXEventAssetRuleUnion
	{
		PhysicsVFXEventAssetParticleEffectRule particleEffectRule;
		PhysicsVFXEventAssetMaterialRule materialRule;
		PhysicsVFXEventAssetAngleRule angleRule;
		PhysicsVFXEventAssetSpeedRule speedRule;
		PhysicsVFXEventAssetMassRule massRule;
		PhysicsVFXEventAssetGravityRule gravityRule;
		PhysicsVFXEventAssetAtmosphereRule atmosphereRule;
		PhysicsVFXEventAssetCameraDistanceRule cameraDistanceRule;
		PhysicsVFXEventAssetFrequencyRule frequencyRule;
	};

	struct PhysicsVFXEventAssetRule
	{
		PhysicsVFXEventAssetRuleType type;
		PhysicsVFXEventAssetRuleUnion u;
	};

	struct PhysicsVFXEventEntry20
	{
		const char* name;
		char unknown8[0x18];
	}; assert_sizeof(PhysicsVFXEventEntry20, 0x20);

	struct PhysicsVFXEventUnknown18
	{
		std::uint64_t unknown0;
		int entryCount;
		unsigned int unknownC;
		PhysicsVFXEventEntry20* entries;
	}; assert_sizeof(PhysicsVFXEventUnknown18, 0x18);

	struct PhysicsVFXEventEntry10
	{
		const char* name;
		char unknown8[0x8];
	}; assert_sizeof(PhysicsVFXEventEntry10, 0x10);

	struct PhysicsVFXEventUnknown10
	{
		int entryCount;
		unsigned int unknown4;
		PhysicsVFXEventEntry10* entries;
	}; assert_sizeof(PhysicsVFXEventUnknown10, 0x10);

	struct PhysicsVFXEventData
	{
		PhysicsVFXEventUnknown18* unknown0;
		PhysicsVFXEventUnknown10* unknown8;
	}; assert_sizeof(PhysicsVFXEventData, 0x10);

	struct PhysicsVFXEventAsset
	{
		XHash name;
		PhysicsVFXEventData* data;
	}; assert_sizeof(PhysicsVFXEventAsset, 0x10);

	enum PhysicsAssetUseCategory : std::int32_t
	{
		PhysicsAssetUseCategory_StaticModel = 0x0,
		PhysicsAssetUseCategory_CommonEntity = 0x1,
		PhysicsAssetUseCategory_Vehicle = 0x2,
		PhysicsAssetUseCategory_Dynent = 0x3,
		PhysicsAssetUseCategory_EntityOrDynent = 0x4,
		PhysicsAssetUseCategory_Ragdoll = 0x5,
		PhysicsAssetUseCategory_Particle = 0x6,
		PhysicsAssetUseCategory_Custom = 0x7,
	};

	enum PhysicsAssetSimulationCategory : std::int32_t
	{
		PhysicsAssetSimulationCategory_Static = 0x0,
		PhysicsAssetSimulationCategory_KeyframedEntity = 0x1,
		PhysicsAssetSimulationCategory_KeyframedAnimated = 0x2,
		PhysicsAssetSimulationCategory_KeyframedBoneOffset = 0x3,
		PhysicsAssetSimulationCategory_DynamicEntity = 0x4,
		PhysicsAssetSimulationCategory_DynamicDebris = 0x5,
		PhysicsAssetSimulationCategory_Ragdoll = 0x6,
		PhysicsAssetSimulationCategory_VehicleChassis = 0x7,
		PhysicsAssetSimulationCategory_VehicleChassisNoForce = 0x8,
		PhysicsAssetSimulationCategory_Custom = 0x9,
	};

	struct PhysicsAssetUsageCounter
	{
		int serverEnt;
		int clientEnt;
		int dynEnt;
	};

	struct ParticleSystemDef;

	struct FxCombinedDef
	{
		const ParticleSystemDef* particleSystemDef;
	};

	struct PhysicsAssetEffect
	{
		int effectCount;
		FxCombinedDef* effects;
		FxCombinedDef effect10;
		FxCombinedDef effect18;
	}; assert_sizeof(PhysicsAssetEffect, 0x20);

	struct PhysicsAsset
	{
		XHash name;
		char* havokData;
		unsigned int havokDataSize;
		PhysicsAssetUseCategory useCategory;
		int numRigidBodies;
		int numConstraints;
		PhysicsAssetSimulationCategory* simulationCategories;
		unsigned int* bodyContents;
		char numSFXEventAssets;
		char numVFXEventAssets;
		char numSFXEventAssets2;
		char numVFXEventAssets2;
		PhysicsSFXEventAsset** sfxEventAssets;
		PhysicsVFXEventAsset** vfxEventAssets;
		PhysicsSFXEventAsset** sfxEventAssets2;
		PhysicsVFXEventAsset** vfxEventAssets2;
		int effectCount;
		PhysicsAssetEffect* effects;
		char unknown68[0xC];
		unsigned char unknown74;
		char unknown75[0xB];
	}; assert_sizeof(PhysicsAsset, 0x80);

	struct RagdollAsset
	{
		XHash name;
		PhysicsAsset* unknown8;
		char unknown10[0x1C8];
		PhysicsAsset* unknown1D8;
		unsigned char numUnknown1E8;
		char unknown1E1[7];
		unsigned char* unknown1E8;
		PhysicsAsset* unknown1F0;
	}; assert_sizeof(RagdollAsset, 0x1F8);
	assert_offsetof(PhysicsAsset, numSFXEventAssets, 0x30);
	assert_offsetof(PhysicsAsset, effects, 0x60);

	enum PhysicsFXPipelineIntegratorType : std::int32_t
	{
		Types_PhysicsFXPipelineIntegrator_Basic = 0x0,
		Types_PhysicsFXPipelineIntegrator_LinAngDamping = 0x1,
		Types_PhysicsFXPipelineIntegratorCount = 0x2,
	};

	struct PhysicsFXPipelineIntegrator_Basic
	{
	};

	struct PhysicsFXPipelineIntegrator_LinVelDamping
	{
		PhysicsFXPipelineIntegrator_Basic basic;
		float linearDamping;
		float angularDamping;
	}; assert_sizeof(PhysicsFXPipelineIntegrator_LinVelDamping, 0xC);

	union PhysicsFXPipelineIntegratorUnion
	{
		PhysicsFXPipelineIntegrator_Basic basicIntegrator;
		PhysicsFXPipelineIntegrator_LinVelDamping linVelDampingIntegrator;
	};

	struct PhysicsFXPipelineIntegrator
	{
		PhysicsFXPipelineIntegratorType type;
		PhysicsFXPipelineIntegratorUnion u;
	}; assert_sizeof(PhysicsFXPipelineIntegrator, 0x10);

	struct PhysicsFXPipeline
	{
		XHash name;
		char unknown8[0x30];
	}; assert_sizeof(PhysicsFXPipeline, 0x38);

	struct PhysicsFXShape
	{
		XHash name;
		unsigned int havokDataSize;
		unsigned int unknownC;
		char* havokData;
		char unknown18[0x28];
		float unknown40[4];
	}; assert_sizeof(PhysicsFXShape, 0x50);

	union XAnimIndices
	{
		unsigned char* _1;
		unsigned short* _2;
		void* data;
	};

	struct XAnimNotifyInfo
	{
		scr_string_t name;
		float time;
	};

	union XAnimDynamicFrames
	{
		unsigned char(*_1)[3];
		unsigned short(*_2)[3];
	};

	union XAnimDynamicIndices
	{
		unsigned char _1[1];
		unsigned short _2[1];
	};

	struct XAnimPartTransFrames
	{
		vec3_t mins;
		vec3_t size;
		XAnimDynamicFrames frames;
		XAnimDynamicIndices indices;
	};

	union XAnimPartTransData
	{
		XAnimPartTransFrames frames;
		vec3_t frame0;
	};

	struct XAnimPartTrans
	{
		unsigned short size;
		unsigned char smallTrans;
		XAnimPartTransData u;
	};

	struct XAnimDeltaPartQuatDataFrames2
	{
		short(*frames)[2];
		XAnimDynamicIndices indices;
	};

	union XAnimDeltaPartQuatData2
	{
		XAnimDeltaPartQuatDataFrames2 frames;
		short frame0[2];
	};

	struct XAnimDeltaPartQuat2
	{
		unsigned short size;
		XAnimDeltaPartQuatData2 u;
	};

	struct XAnimDeltaPartQuatDataFrames
	{
		short(*frames)[4];
		XAnimDynamicIndices indices;
	};

	union XAnimDeltaPartQuatData
	{
		XAnimDeltaPartQuatDataFrames frames;
		short frame0[4];
	};

	struct XAnimDeltaPartQuat
	{
		unsigned short size;
		XAnimDeltaPartQuatData u;
	};

	struct XAnimDeltaPart
	{
		XAnimPartTrans* trans;
		XAnimDeltaPartQuat2* quat2;
		XAnimDeltaPartQuat* quat;
	};

	enum XAnimPartType
	{
		PART_TYPE_NO_QUAT = 0,
		PART_TYPE_HALF_QUAT = 1,
		PART_TYPE_FULL_QUAT = 2,
		PART_TYPE_HALF_QUAT_NO_SIZE = 3,
		PART_TYPE_FULL_QUAT_NO_SIZE = 4,
		PART_TYPE_SMALL_TRANS = 5,
		PART_TYPE_TRANS = 6,
		PART_TYPE_TRANS_NO_SIZE = 7,
		PART_TYPE_NO_TRANS = 8,
		PART_TYPE_ALL = 9,
	};

	enum XAnimAssetType : std::uint8_t
	{
		XANIM_ASSET_TYPE_ABSOLUTE = 1,
		XANIM_ASSET_TYPE_ADDITIVE = 6,
	};

	enum XAnimPartsFlags : std::uint8_t
	{
		ANIM_LOOP = 0x1,
		ANIM_DELTA = 0x2,
		ANIM_DELTA_3D = 0x4,
		ANIM_DEFAULT = 0x8,
		ANIM_SHMEM = 0x10,
	};

	struct XAnimNotifyParam
	{
		int type;
		scr_string_t value;
	}; assert_sizeof(XAnimNotifyParam, 0x8);

	struct XAnimPartsNotify
	{
		scr_string_t name;
		float time;
		char unknown8[0x8];
		unsigned int paramCount;
		unsigned int unknown14;
		XAnimNotifyParam* params;
	}; assert_sizeof(XAnimPartsNotify, 0x20);

	struct XAnimUnknown30
	{
		unsigned int* unknown0;
		unsigned int* unknown8;
		std::uint8_t* unknown10;
		char unknown18[0x12];
		unsigned short unknown0Count;
		unsigned short unknown8Count;
		unsigned short unknown10Count;
	}; assert_sizeof(XAnimUnknown30, 0x30);

	struct XAnimDataStream
	{
		std::uint8_t* data;
		unsigned int size;
		unsigned int unknownC;
	}; assert_sizeof(XAnimDataStream, 0x10);

	struct XAnimData
	{
		unsigned int dataByteOffset;
		unsigned int dataShortOffset;
		unsigned int dataIntOffset;
		unsigned int unknownC;
		unsigned int* randomDataShortOffsets;
		unsigned int* randomDataByteOffsets;
		unsigned int unknown20;
		unsigned char streamCount;
		char unknown25[3];
		unsigned int* unknown28;
		unsigned int unknown28Count;
		unsigned int unknown34;
		unsigned char flags;
		char unknown39[3];
		unsigned int streamSize;
		XAnimDataStream* streams;
	}; assert_sizeof(XAnimData, 0x48);

	struct XAnimParts
	{
		XHash name;
		const char* debugName;
		unsigned int* names;
		XAnimIndices indices;
		XAnimPartsNotify* notify;
		XAnimDeltaPart* deltaPart;
		XAnimUnknown30* unknown30;
		unsigned short* unknown38;
		unsigned int randomDataShortCount;
		unsigned int randomDataByteCount;
		unsigned int indexCount;
		float framerate;
		float frequency;
		unsigned int dataByteCount;
		unsigned short dataShortCount;
		unsigned short dataIntCount;
		unsigned short randomDataIntCount;
		unsigned short numframes;
		unsigned short unknown60;
		unsigned short unknown62;
		unsigned char flags;
		unsigned short boneCount[10];
		unsigned char notifyCount;
		unsigned char assetType;
		unsigned char ikType;
		unsigned char fingerPoseType;
		unsigned short blendShapeWeightCount;
		unsigned int* blendShapeWeightNames;
		unsigned short* blendShapeWeights;
		XAnimData data;
	}; assert_sizeof(XAnimParts, 0xD8);
	assert_offsetof(XAnimParts, numframes, 0x5E);
	assert_offsetof(XAnimParts, boneCount, 0x66);
	assert_offsetof(XAnimParts, blendShapeWeightCount, 0x7E);
	assert_offsetof(XAnimParts, data, 0x90);

	struct ID3D12Resource;

	struct Bounds
	{
		vec3_t midPoint;
		vec3_t halfSize;
	}; assert_sizeof(Bounds, 0x18);

	struct DObjPartBits
	{
		unsigned int array[8];
	}; assert_sizeof(DObjPartBits, 0x20);

	struct streamer_handle_t
	{
		unsigned __int64 data;
	};

	struct XPakEntryInfo
	{
		unsigned __int64 key;
		__int64 offset;
		unsigned __int64 size;
		unsigned __int64 xpakIndex : 8;
		unsigned __int64 compressed : 1;
		unsigned __int64 valid : 1;
		unsigned __int64 adjacentLeftType : 3;
		unsigned __int64 adjacentRightType : 3;
		unsigned __int64 adjacentLeft : 19;
		unsigned __int64 adjacentRight : 19;
		unsigned __int64 padding : 10;
	}; assert_sizeof(XPakEntryInfo, 0x20);

	enum XPakFileType : unsigned int
	{
		XPAK_FILE_LOCAL = 0x2,
		XPAK_FILE_CDN = 0x4,
	};

	struct XPakFileSection
	{
		unsigned __int64 count;
		unsigned __int64 offset;
		unsigned __int64 size;
	}; assert_sizeof(XPakFileSection, 0x18);

	struct XPakFileHeader
	{
		unsigned int magic;
		unsigned short version;
		unsigned short unknown6;
		unsigned int unknown8;
		unsigned int unknownC;
		XPakFileType type;
		unsigned int xsubIndexBits;
		char unknown18[0x10];
		unsigned int xsubCount;
		char unknown2C[0x774];
		XPakFileSection index;
		char unknown7B8[0x48];
	}; assert_sizeof(XPakFileHeader, 0x800);
	assert_offsetof(XPakFileHeader, xsubCount, 0x28);
	assert_offsetof(XPakFileHeader, index, 0x7A0);

#pragma pack(push, 4)
	struct XPakIndexEntry
	{
		unsigned __int64 key;
		unsigned int compressed : 1;
		unsigned int storedSize : 31;
		unsigned int location;
		unsigned int size;
	}; assert_sizeof(XPakIndexEntry, 0x14);
#pragma pack(pop)

	enum XSubBlockType : unsigned char
	{
		XSUB_BLOCK_OODLE = 0x6,
	};

#pragma pack(push, 1)
	struct XSubBlock
	{
		XSubBlockType type;
		unsigned int compressedSize;
		unsigned int size;
		unsigned int dataOffset;
		unsigned int outputOffset;
		unsigned int crc;
	}; assert_sizeof(XSubBlock, 0x15);

	struct XSubRecordHeader
	{
		unsigned short magic;
		unsigned __int64 key;
		char unknownA[0xC];
		unsigned char blockCount;
	}; assert_sizeof(XSubRecordHeader, 0x17);
#pragma pack(pop)

	enum XSurfaceSharedFlags : std::uint32_t
	{
		XSURFACE_SHARED_STREAMED = 0x1,
		XSURFACE_SHARED_RESIDENT = 0x2,
	};

	union XSurfaceSharedData
	{
		streamer_handle_t streamedDataHandle;
		char* residentData;
	};

	struct XSurfaceShared
	{
		XSurfaceSharedData data;
		unsigned int dataSize;
		XSurfaceSharedFlags flags;
	}; assert_sizeof(XSurfaceShared, 0x10);

	struct PackedLmapCoords
	{
		unsigned int packed;
	};

	struct XRigidVertList
	{
		unsigned short boneIndexOffset;
		unsigned short vertCount;
		unsigned short triOffset;
		unsigned short triCount;
	}; assert_sizeof(XRigidVertList, 0x8);

	struct XSubdivRigidVertList
	{
		unsigned int firstFace;
		unsigned int faceCount;
		unsigned int firstRegularPatch;
		unsigned int regularPatchCount;
	}; assert_sizeof(XSubdivRigidVertList, 0x10);

	struct XSurfaceSubdivLevel
	{
		XSubdivRigidVertList* rigidVertLists;
		unsigned int faceCount;
		unsigned int regularPatchCount;
		unsigned int regularPatchOffset;
		unsigned int facePointCount;
		unsigned int facePointValence4Count;
		unsigned int facePointBufferSize;
		unsigned int edgePointCount;
		unsigned int edgePointSmoothEnd;
		unsigned int edgePointUVBorderEnd;
		unsigned int vertexPointCount;
		unsigned int vertexPointValence4Count;
		unsigned int vertexPointBufferSize;
		unsigned int normalCount;
		unsigned int normalBufferSize;
		unsigned int transitionPointCount;
		unsigned int vertCount;
		unsigned int vertOffset;
		unsigned short* faceIndices;
		unsigned short* regularPatchIndices;
		unsigned int* regularPatchFlags;
		unsigned int* facePoints;
		unsigned int* edgePoints;
		unsigned int* vertexPoints;
		unsigned int* normals;
		unsigned int* transitionPoints;
		float* regularPatchCones;
		ID3D12Resource* regularPatchIndexBuffer;
		ID3D12Resource* faceIndexBuffer;
		char __pad0[0x190];
	}; assert_sizeof(XSurfaceSubdivLevel, 0x238);
	assert_offsetof(XSurfaceSubdivLevel, faceIndices, 0x50);
	assert_offsetof(XSurfaceSubdivLevel, regularPatchCones, 0x90);

	struct GfxSubdivCache
	{
		unsigned int size;
		char* vertexData;
		char __pad0[0x58];
	}; assert_sizeof(GfxSubdivCache, 0x68);

	struct XSurfaceSubdivInfo
	{
		XSurfaceSubdivLevel* levels;
		unsigned int flags;
		unsigned int totalVertCount;
		unsigned int totalRegularPatchCount;
		GfxSubdivCache cache;
	}; assert_sizeof(XSurfaceSubdivInfo, 0x80);

	struct BlendShapesPerVert
	{
		unsigned __int64* perVertBlendShapeData;
		unsigned short* surfBlendShapesData;
		unsigned int perVertBlendShapeDataSize;
		unsigned short surfBlendShapeCount;
		unsigned short modelWeightsCount;
		unsigned short tangentVertCount;
		unsigned short noTangentVertCount;
		unsigned short blendMapVertCount;
		unsigned short surfFirstBlendMapShapeIndex;
	}; assert_sizeof(BlendShapesPerVert, 0x20);

	struct BlendShapesRecalcTangentFrameData
	{
		unsigned int bufferSize;
		unsigned short* topologicalData;
	}; assert_sizeof(BlendShapesRecalcTangentFrameData, 0x10);

	enum XSurfaceFlags : std::uint16_t
	{
		SURF_FLAG_VERTCOL = 0x1,
		SURF_FLAG_SKINNED = 0x2,
		SURF_FLAG_REACTIVE_MOTION = 0x4,
		SURF_FLAG_LIGHTMAP_COORDS = 0x8,
		SURF_FLAG_SUBDIV = 0x10,
		SURF_FLAG_TENSION = 0x20,
		SURF_FLAG_SELF_VISIBILITY = 0x40,
		SURF_FLAG_SECONDUV = 0x80,
		SURF_FLAG_MAYHEM_CUSTOM_CHANNELS = 0x100,
		SURF_FLAG_MAYHEM_SELFVIS = 0x200,
	};

#pragma pack(push, 4)
	struct GfxPackedVertex
	{
		unsigned __int64 xyz;
		unsigned int selfVisibility;
		unsigned int texCoord;
		unsigned int tangentFrame;
	}; assert_sizeof(GfxPackedVertex, 0x14);
#pragma pack(pop)

	struct Face
	{
		unsigned short v1;
		unsigned short v2;
		unsigned short v3;
	}; assert_sizeof(Face, 0x6);

	struct XSurfaceTriCluster
	{
		unsigned __int64 mins;
		unsigned __int64 maxs;
		unsigned char cone[12];
		unsigned short triOffset;
		unsigned short triCount;
	}; assert_sizeof(XSurfaceTriCluster, 0x20);

	struct XSurfaceSubdivLevelData
	{
		char unknown0[0x1C];
		unsigned int facePointBufferSize;
		unsigned int edgePointCount;
		char unknown24[0x10];
		unsigned int vertexPointBufferSize;
		unsigned int unknown38;
		unsigned int normalBufferSize;
		unsigned int* facePoints;
		unsigned int* edgePoints;
		unsigned int* vertexPoints;
		unsigned int* normals;
		char unknown60[0x10];
	}; assert_sizeof(XSurfaceSubdivLevelData, 0x70);
	assert_offsetof(XSurfaceSubdivLevelData, facePoints, 0x40);

	struct XSurfaceRigidVertList
	{
		unsigned short boneIndexOffset;
		unsigned short vertCount;
		unsigned short triOffset;
		unsigned short triCount;
		unsigned short triClusterOffset;
		unsigned short triClusterCount;
	}; assert_sizeof(XSurfaceRigidVertList, 0xC);

	struct XSurfaceChildBounds
	{
		unsigned short midPoint[3];
		unsigned short halfSize[3];
	}; assert_sizeof(XSurfaceChildBounds, 0xC);

	struct XSurfaceUnknownC8
	{
		unsigned short* unknown0;
		std::uint64_t unknown8;
		unsigned short unknown0Count;
		char unknown12[0xE];
	}; assert_sizeof(XSurfaceUnknownC8, 0x20);

	struct XSurface
	{
		unsigned short flags;
		unsigned short vertCount;
		unsigned short triCount;
		unsigned short triClusterCount;
		unsigned short unknown8;
		unsigned short unknownA;
		unsigned char rigidVertListCount;
		unsigned char subdivLevelCount;
		unsigned short unknownE;
		unsigned int unknown10;
		unsigned int unknownVertCount;
		unsigned int unknownTriCount;
		unsigned int hash;
		unsigned short blendVertCounts[8];
		unsigned int blendVertSize;
		unsigned int unknown34;
		float xyzScale;
		unsigned int sharedXyzDataOffset;
		unsigned int sharedTexCoordDataOffset;
		unsigned int sharedTangentFrameDataOffset;
		unsigned int sharedIndexDataOffset;
		unsigned int sharedTriClusterDataOffset;
		unsigned int unknown50;
		unsigned int sharedColorDataOffset;
		unsigned int sharedSelfVisibilityDataOffset;
		unsigned int unknown5C;
		unsigned int sharedLmapCoordsDataOffset;
		unsigned int unknown64;
		unsigned int unknown68;
		unsigned int unknown6C;
		XSurfaceShared* shared;
		XSurfaceRigidVertList* rigidVertLists;
		XSurfaceSubdivLevelData* subdivLevels;
		DObjPartBits partBits;
		Bounds surfBounds;
		XSurfaceChildBounds* childBounds;
		XSurfaceUnknownC8* unknownC8;
	}; assert_sizeof(XSurface, 0xD0);
	assert_offsetof(XSurface, xyzScale, 0x38);
	assert_offsetof(XSurface, sharedLmapCoordsDataOffset, 0x60);
	assert_offsetof(XSurface, shared, 0x70);
	assert_offsetof(XSurface, surfBounds, 0xA8);

	struct XModelSurfs
	{
		XHash name;
		XSurface* surfs;
		char unknown10[0x10];
		XSurfaceShared* shared;
		unsigned short numsurfs;
		char unknown2A[2];
		DObjPartBits partBits;
		char unknown4C[4];
	}; assert_sizeof(XModelSurfs, 0x50);
	assert_offsetof(XModelSurfs, partBits, 0x2C);

	enum GfxTextureId : std::uint32_t
	{
		NULLID = 0x0,
	};

	enum GfxPixelFormat : std::uint32_t
	{
		GFX_PF_INVALID = 0x0,
		GFX_PF_R8 = 0x1,
		GFX_PF_A8 = 0x2,
		GFX_PF_L8 = 0x3,
		GFX_PF_R8G8 = 0x4,
		GFX_PF_L8A8 = 0x5,
		GFX_PF_R8G8B8A8 = 0x6,
		GFX_PF_R8G8B8A8_SRGB = 0x7,
		GFX_PF_R8_SNORM = 0x8,
		GFX_PF_R8G8_SNORM = 0x9,
		GFX_PF_R16 = 0xA,
		GFX_PF_R16G16 = 0xB,
		GFX_PF_R16G16B16A16 = 0xC,
		GFX_PF_R16_SNORM = 0xD,
		GFX_PF_R16G16_SNORM = 0xE,
		GFX_PF_R16G16B16A16_SNORM = 0xF,
		GFX_PF_R16F = 0x10,
		GFX_PF_R16G16F = 0x11,
		GFX_PF_R16G16B16A16F = 0x12,
		GFX_PF_R32F = 0x13,
		GFX_PF_R32G32F = 0x14,
		GFX_PF_R32G32B32A32F = 0x15,
		GFX_PF_D16 = 0x16,
		GFX_PF_D32F = 0x17,
		GFX_PF_D32F_S8 = 0x18,
		GFX_PF_R8_UINT = 0x19,
		GFX_PF_R16_UINT = 0x1A,
		GFX_PF_R32_UINT = 0x1B,
		GFX_PF_R32G32_UINT = 0x1C,
		GFX_PF_R32G32B32A32_UINT = 0x1D,
		GFX_PF_R10G10B10A2_UINT = 0x1E,
		GFX_PF_R5G6B5 = 0x1F,
		GFX_PF_R4G4B4A4 = 0x20,
		GFX_PF_R10G10B10A2 = 0x21,
		GFX_PF_R9G9B9E5_SHAREDEXP = 0x22,
		GFX_PF_R11G11B10F = 0x23,
		GFX_PF_BC1 = 0x24,
		GFX_PF_BC1_SRGB = 0x25,
		GFX_PF_BC2 = 0x26,
		GFX_PF_BC2_SRGB = 0x27,
		GFX_PF_BC3 = 0x28,
		GFX_PF_BC3_SRGB = 0x29,
		GFX_PF_BC4 = 0x2A,
		GFX_PF_BC5 = 0x2B,
		GFX_PF_BC5S = 0x2C,
		GFX_PF_BC6H = 0x2D,
		GFX_PF_BC6HS = 0x2E,
		GFX_PF_BC7 = 0x2F,
		GFX_PF_BC7_SRGB = 0x30,
		GFX_PF_R8G8B8A8_SNORM = 0x31,
		GFX_PF_COUNT = 0x35,
	};

	enum GfxImageFlags : std::uint32_t
	{
		IMG_FLAG_NONE = 0x0,
		IMG_FLAG_MAPTYPE_1D = 0x0,
		IMG_FLAG_NOPICMIP = 0x1,
		IMG_FLAG_NOMIPMAPS = 0x2,
		IMG_FLAG_STREAMED = 0x4,
		IMG_FLAG_GAMMA_SRGB = 0x10,
		IMG_FLAG_PACKED_ATLAS = 0x40,
		IMG_FLAG_MAPTYPE_2D = 0x800,
		IMG_FLAG_MAPTYPE_3D = 0x1000,
		IMG_FLAG_MAPTYPE_CUBE = 0x1800,
		IMG_FLAG_MAPTYPE_ARRAY = 0x2000,
		IMG_FLAG_MAPTYPE_CUBE_ARRAY = 0x2800,
		IMG_FLAG_MAPTYPE_MASK = 0x3800,
	};

	enum TextureSemantic : std::uint8_t
	{
		TS_2D = 0x0,
		TS_FUNCTION = 0x1,
		TS_COLOR_MAP = 0x2,
		TS_GRAY_MAP = 0x3,
		TS_SIGNED_VELOCITY_MAP = 0x4,
		TS_NORMAL_MAP = 0x5,
		TS_METALNESS_MAP = 0x6,
		TS_NORMAL_OCCLUSION_GLOSS_MAP = 0x7,
		TS_SIGNED_DISTANCE_FIELD = 0x8,
		TS_CARD_IMPOSTER_NORMAL = 0x9,
		TS_COUNT = 0xA,
	};

	enum GfxImageCategory : std::uint8_t
	{
		IMG_CATEGORY_UNKNOWN = 0x0,
		IMG_CATEGORY_AUTO_GENERATED = 0x1,
		IMG_CATEGORY_LIGHTMAP = 0x2,
		IMG_CATEGORY_LOAD_FROM_FILE = 0x3,
		IMG_CATEGORY_RAW = 0x4,
		IMG_CATEGORY_FIRST_UNMANAGED = 0x5,
		IMG_CATEGORY_RENDERTARGET = 0x5,
		IMG_CATEGORY_TEMP = 0x6,
	};

	union GfxImageSemanticSpecific
	{
		float atlasFps;
		unsigned int albedoMapScaleBias;
		unsigned int normalMapScaleBias;
		unsigned int maxMipMap;
	};

	struct GfxImageAtlasSize
	{
		unsigned char rowCount;
		unsigned char colCount;
	};

	union GfxImageAtlasInfo
	{
		GfxImageAtlasSize atlasSize;
		unsigned short packedAtlasDataSize;
	};

	struct GfxImageStreamData
	{
		std::uint64_t key;
		std::uint64_t unknown8;
		std::uint64_t width : 15;
		std::uint64_t height : 15;
		std::uint64_t pixelSize : 29;
		std::uint64_t levelCount : 5;
	}; assert_sizeof(GfxImageStreamData, 0x18);

	struct GfxImageFallbackData
	{
		unsigned short width;
		unsigned short height;
		unsigned short sliceCount;
		unsigned short levelCount;
		unsigned char format;
		char unknown9[7];
		char* pixels;
		unsigned int size;
		char unknown1C[0xC];
	}; assert_sizeof(GfxImageFallbackData, 0x28);

	struct GfxImageFallback
	{
		GfxImageFallbackData* data;
		std::uint64_t sliceIndex;
	}; assert_sizeof(GfxImageFallback, 0x10);

	union GfxImagePixels
	{
		streamer_handle_t streamedDataHandle;
		char* residentData;
	};

	struct GfxImage
	{
		XHash name;
		char* packedAtlasData;
		unsigned int unknown10;
		GfxImageFlags flags;
		unsigned int totalSize;
		unsigned int unknown1C;
		unsigned short width;
		unsigned short height;
		unsigned short depth;
		unsigned short numElements;
		unsigned short packedAtlasDataSize;
		unsigned char format;
		char unknown2B;
		unsigned char levelCount;
		char unknown2D;
		unsigned char streamedPartCount;
		char unknown2F;
		GfxImageStreamData* streams;
		GfxImageFallback* fallback;
		GfxImagePixels pixels;
	}; assert_sizeof(GfxImage, 0x48);
	assert_offsetof(GfxImage, width, 0x20);
	assert_offsetof(GfxImage, packedAtlasDataSize, 0x28);
	assert_offsetof(GfxImage, format, 0x2A);
	assert_offsetof(GfxImage, levelCount, 0x2C);
	assert_offsetof(GfxImage, streamedPartCount, 0x2E);

	enum ComPrimaryLightSpawnFlags : unsigned char
	{
		PRIMARY_LIGHT_SPAWN_NO_SHADOW = 0x8,
		PRIMARY_LIGHT_SPAWN_STATIC_SHADOW = 0x20,
	};

	enum GfxLightType : unsigned char
	{
		GFX_LIGHT_TYPE_NONE = 0x0,
		GFX_LIGHT_TYPE_DIR = 0x1,
		GFX_LIGHT_TYPE_SPOT = 0x2,
		GFX_LIGHT_TYPE_OMNI = 0x3,
	};

	struct ComChangeListInfo
	{
		unsigned int changeListNumber;
		int time;
		const char* userName;
	}; assert_sizeof(ComChangeListInfo, 0x10);

	struct SpatialPartition_Tree
	{
		char* tree;
		unsigned int* alwaysList;
		unsigned int treeSize;
		unsigned int alwaysListLength;
	}; assert_sizeof(SpatialPartition_Tree, 0x18);

	struct SpatialPartition_TreeNodeHeader
	{
		unsigned int isLeaf : 1;
		unsigned int count : 7;
		unsigned int unused : 24;
	}; assert_sizeof(SpatialPartition_TreeNodeHeader, 0x4);

	struct G_GlassPiece
	{
		unsigned short damageTaken;
		unsigned short collapseTime;
		int lastStateChangeTime;
		char impactDir;
		char impactPos[2];
	}; assert_sizeof(G_GlassPiece, 0xC);

	struct G_GlassName
	{
		char* nameStr;
		scr_string_t name;
		unsigned short pieceCount;
		unsigned short* pieceIndices;
	}; assert_sizeof(G_GlassName, 0x18);

	struct G_GlassData
	{
		G_GlassPiece* glassPieces;
		unsigned int pieceCount;
		unsigned short damageToWeaken;
		unsigned short damageToDestroy;
		unsigned int glassNameCount;
		G_GlassName* glassNames;
		SpatialPartition_Tree* spatialTree;
	}; assert_sizeof(G_GlassData, 0x28);

	struct GlassWorld
	{
		XHash name;
		G_GlassData* g_glassData;
	}; assert_sizeof(GlassWorld, 0x10);

	struct pathlink_s
	{
		float fDist;
		unsigned int nodeNum;
		char unknown8[8];
	}; assert_sizeof(pathlink_s, 0x10);

	union PathNodeParentUnion
	{
		scr_string_t name;
		unsigned short index;
	};

	struct tacpoint_ref_t
	{
		unsigned int m_PointID;
		char m_GraphIDPlusOne;
	}; assert_sizeof(tacpoint_ref_t, 0x8);

	struct pathnode_constant_t
	{
		unsigned int spawnflags;
		scr_string_t targetname;
		scr_string_t script_linkName;
		scr_string_t script_noteworthy;
		scr_string_t target;
		scr_string_t animscript;
		int animscriptfunc;
		scr_string_t interactable;
		vec3_t vLocalOrigin;
		vec3_t angles;
		PathNodeParentUnion parent;
		float minUseDistSq;
		unsigned int overlapNode[2];
		tacpoint_ref_t tacpointRef;
		pathlink_s* Links;
		unsigned short totalLinkCount;
		unsigned short type;
		char unknown5C[4];
	}; assert_sizeof(pathnode_constant_t, 0x60);
	assert_offsetof(pathnode_constant_t, parent, 0x38);
	assert_offsetof(pathnode_constant_t, Links, 0x50);

	struct pathnode_t
	{
		pathnode_constant_t constant;
		char __pad0[0x68];
	}; assert_sizeof(pathnode_t, 0xC8);

	struct pathnode_tree_t;

	struct pathnode_tree_nodes_t
	{
		int nodeCount;
		unsigned int* nodes;
	};

	union pathnode_tree_info_t
	{
		pathnode_tree_t* child[2];
		pathnode_tree_nodes_t s;
	};

	struct pathnode_tree_t
	{
		int axis;
		float dist;
		pathnode_tree_info_t u;
	}; assert_sizeof(pathnode_tree_t, 0x18);

	struct PathDynamicNodeGroup
	{
		std::uint64_t unknown0;
		int nodeTreeCount;
		unsigned int unknownC;
		pathnode_tree_t* nodeTree;
	}; assert_sizeof(PathDynamicNodeGroup, 0x18);

	struct PathNodeRange
	{
		unsigned int first;
		unsigned int count;
	};

	struct PathData
	{
		XHash name;
		unsigned int nodeCount;
		unsigned int unknownC;
		pathnode_t* nodes;
		unsigned int unknown18Count;
		unsigned int unknown1C;
		pathnode_t* unknown20;
		PathNodeRange unknown28;
		PathNodeRange unknown30;
		bool unknown38;
		bool parentIndexResolved;
		unsigned short version;
		int visBytes;
		char* pathVis;
		int nodeTreeCount;
		unsigned int unknown4C;
		pathnode_tree_t* nodeTree;
		int unknown58Count;
		unsigned int unknown5C;
		pathnode_tree_t* unknown60;
		int dynamicNodeGroupCount;
		unsigned int unknown6C;
		PathDynamicNodeGroup* dynamicNodeGroups;
		unsigned int unknown78;
		int unknown7CSize;
		char* unknown80;
		int unknown88Size;
		unsigned int unknown8C;
		char* unknown90;
		unsigned int unknown98;
		int unknown9CCount;
		unsigned short* unknownA0;
		unsigned int fixedNodeCount;
		unsigned int maxDynamicSpawnedNodeCount;
		int unknownB0Size;
		unsigned int unknownB4;
		char* unknownB8;
		unsigned int ttlosSize;
		unsigned int unknownC4;
		unsigned int* unknownC8;
		int unknownD0Count;
		unsigned int unknownD4;
	}; assert_sizeof(PathData, 0xD8);
	assert_offsetof(PathData, visBytes, 0x3C);
	assert_offsetof(PathData, unknown9CCount, 0x9C);

	struct nav_space_s;

	struct nav_boundary_plane_s
	{
		vec3_t m_Normal;
		float m_DistFromCenter;
	}; assert_sizeof(nav_boundary_plane_s, 0x10);

	struct nav_resource_s
	{
		scr_string_t targetName;
		int modelIdx;
		int targetEntNum;
		nav_space_s* pSpace;
		int graphSize;
		vec3_t localOffsetPos;
		vec4_t localOffsetRot;
		int offsetLayer;
		nav_resource_s* pPrev;
		nav_resource_s* pNext;
		int buildError;
		unsigned int layerFlags;
		bool bDockable;
		bool bIsVolume;
		char* pGraphBuffer;
		char* pWorkingGraph;
	}; assert_sizeof(nav_resource_s, 0x70);
	assert_offsetof(nav_resource_s, bDockable, 0x58);

	struct nav_obstacle_hull_s
	{
		nav_boundary_plane_s* m_Boundaries;
		int m_NumBoundaries;
		float m_BoundsX;
		float m_BoundsY;
		float m_BoundsZ;
		vec3_t m_Offset;
		bool m_bUseBounds;
	}; assert_sizeof(nav_obstacle_hull_s, 0x28);

	struct nav_obstacle_bounds_s
	{
		nav_obstacle_hull_s* m_Hulls;
		int m_NumHulls;
	}; assert_sizeof(nav_obstacle_bounds_s, 0x10);

	struct nav_glass_bounds_s
	{
		nav_boundary_plane_s* m_Boundaries;
		int m_NumBoundaries;
		vec3_t m_Pos;
		unsigned int m_GlassPieceIndex;
	}; assert_sizeof(nav_glass_bounds_s, 0x20);

	struct nav_modifier_s
	{
		nav_boundary_plane_s* m_Boundaries;
		int m_NumBoundaries;
		vec3_t m_Pos;
		scr_string_t m_TargetName;
		scr_string_t m_Target;
		scr_string_t m_ScriptNoteworthy;
		scr_string_t m_ScriptLinkName;
		unsigned int m_UserFlags;
		unsigned int m_LayerFlags;
		float m_Weight;
		bool m_bActiveOnLoad;
	}; assert_sizeof(nav_modifier_s, 0x38);

	struct nav_link_point_s
	{
		vec3_t m_Pt1;
		vec3_t m_Pt2;
	};

	struct nav_link_creation_data_s
	{
		nav_link_point_s m_Start;
		nav_link_point_s m_End;
		scr_string_t m_Animscript;
		scr_string_t m_Target;
		scr_string_t m_Parent;
		unsigned int m_UsageFlags;
		float m_PenaltyMult;
		bool m_bBidirectional;
	}; assert_sizeof(nav_link_creation_data_s, 0x48);

	struct nav_raw_volume_s
	{
		vec3_t m_MidPoint;
		vec3_t m_HalfSize;
		float m_MinVoxelSize;
		float m_ClearanceXY;
		float m_ClearanceZ;
	}; assert_sizeof(nav_raw_volume_s, 0x24);

	struct nav_raw_custom_volume_tri_s
	{
		vec3_t m_Verts[3];
	}; assert_sizeof(nav_raw_custom_volume_tri_s, 0x24);

	struct nav_raw_custom_volume_s
	{
		nav_raw_custom_volume_tri_s* m_Tris;
		int m_NumTris;
	}; assert_sizeof(nav_raw_custom_volume_s, 0x10);

	struct nav_misc_s
	{
		vec3_t m_StaticBoundsHalfSize;
		vec3_t m_StaticBoundsMidPoint;
	};

	struct NavMeshData
	{
		XHash name;
		int version;
		int hasExposureData;
		int numNavResources;
		nav_resource_s* navResources;
		int numObstacleBounds;
		nav_obstacle_bounds_s* obstacleBounds;
		int numGlassBounds;
		nav_glass_bounds_s* glassBounds;
		int numModifiers;
		nav_modifier_s* modifiers;
		int numLinkCreationData;
		nav_link_creation_data_s* linkCreationData;
		int numVolumeSeeds;
		vec3_t* volumeSeeds;
		int numRawVolumes;
		nav_raw_volume_s* rawVolumes;
		int numRawCustomVolumes;
		nav_raw_custom_volume_s* rawCustomVolumes;
		nav_misc_s miscData;
		char unknownA8[8];
	}; assert_sizeof(NavMeshData, 0xB0);

	enum bfx_resource_section_type : std::uint32_t
	{
		BFX_SECTION_GRAPH_2D = 0x10000,
		BFX_SECTION_GRAPH_VOLUME = 0x20000,
	};

	enum bfx_kd_tree_node_flag : std::uint32_t
	{
		BFX_KD_TREE_LEAF = 0x80000000,
	};

	struct bfx_resource_header
	{
		std::uint32_t endian;
		std::uint32_t version;
		std::uint32_t body_size;
		std::uint32_t checksum;
		std::uint32_t used;
		std::uint32_t flags;
	}; assert_sizeof(bfx_resource_header, 0x18);

	struct bfx_section_header
	{
		std::uint32_t type;
		std::uint32_t size;
		std::uint32_t count;
	}; assert_sizeof(bfx_section_header, 0xC);

	struct bfx_graph_header
	{
		std::uint32_t endian;
		std::uint32_t version;
		std::uint32_t layer_count;
	}; assert_sizeof(bfx_graph_header, 0xC);

	struct bfx_box
	{
		float mins[3];
		float maxs[3];
	}; assert_sizeof(bfx_box, 0x18);

	struct bfx_layer_header
	{
		std::uint32_t version;
		std::uint32_t index;
		std::uint32_t area_bytes;
		std::uint32_t kd_tree_bytes;
		std::uint32_t record_bytes;
		std::uint32_t unknown_14;
		std::uint32_t link_stride;
		std::uint32_t link_count;
		std::uint32_t layer_bytes;
		std::uint32_t unknown_24;
		float agent_params[5];
		bfx_box bounds;
		std::uint32_t unknown_54;
		char unknown_58[0xFC];
	}; assert_sizeof(bfx_layer_header, 0x154);

	struct bfx_area
	{
		char runtime[0x20];
		float center[3];
		float radius;
		std::uint32_t unknown_30;
		std::uint32_t unknown_34;
		std::uint32_t edge_info; // bits 0-6 edge count
		std::uint32_t unknown_3c;
		std::uint32_t unknown_40;
		std::uint32_t unknown_44;
	}; assert_sizeof(bfx_area, 0x48);

	struct bfx_area_edge
	{
		std::uint64_t neighbor; // area offset (0 = none)
		float vertex[3];
		std::uint32_t flags; // bits 18-31 index (0x3FFF = none)
		std::uint32_t portal;
		std::uint32_t unknown_1c;
	}; assert_sizeof(bfx_area_edge, 0x20);

	struct bfx_kd_tree_header
	{
		bfx_box bounds;
		std::uint32_t node_bytes;
	}; assert_sizeof(bfx_kd_tree_header, 0x1C);

	struct bfx_kd_tree_split
	{
		std::uint32_t info; // bits 28-29 axis, bits 0-27 right child offset
		float left_max;
		float right_min;
	}; assert_sizeof(bfx_kd_tree_split, 0xC);

	namespace bfx
	{
		struct AreaHandle
		{
			void* m_handleImpl;
			void* m_pSpace;
		};
	}

	struct tacpoint_t
	{
		vec3_t m_Pos;
		char unknownC[0x20];
		int m_NextPoint;
	}; assert_sizeof(tacpoint_t, 0x30);

	struct TacVisGraphEntry
	{
		unsigned int m_Start;
		unsigned int m_End;
		char* m_Vis;
	}; assert_sizeof(TacVisGraphEntry, 0x10);

	struct TacVisGraphRow
	{
		TacVisGraphEntry* entries;
		int entryCount;
		unsigned int unknownC;
	}; assert_sizeof(TacVisGraphRow, 0x10);

	struct TacVisGraphSet
	{
		unsigned int rowCount;
		unsigned int unknown4;
		TacVisGraphRow* rows;
	}; assert_sizeof(TacVisGraphSet, 0x10);

	struct tacpoint_search_node_t
	{
		vec2_t m_MidPoint;
		vec2_t m_HalfSize;
		int m_PointListRoot;
		unsigned int unknown14;
		tacpoint_search_node_t** m_ChildNodes;
	}; assert_sizeof(tacpoint_search_node_t, 0x20);

	struct TacticalGraphUnknown90
	{
		unsigned int* values;
		unsigned int valueCount;
		unsigned int unknownC;
	}; assert_sizeof(TacticalGraphUnknown90, 0x10);

	struct TacticalGraph
	{
		tacpoint_t* m_Points;
		unsigned int m_NumPoints;
		unsigned int unknownCount;
		char unknown10[8];
		TacVisGraphRow* m_VisGraph;
		unsigned int visGraphSetCount;
		unsigned int unknown24;
		TacVisGraphSet* visGraphSets;
		unsigned int* unknown30;
		unsigned int unknown40Size;
		unsigned int unknown3C;
		char* unknown40;
		char* unknown48;
		unsigned int* unknown50;
		unsigned int unknown60Count;
		unsigned int unknown5C;
		std::uint64_t* unknown60;
		unsigned int* unknown68;
		tacpoint_search_node_t m_SearchRoot;
		TacticalGraphUnknown90* unknown90;
		scr_string_t unknown98;
		char unknown9C[0xC];
	}; assert_sizeof(TacticalGraph, 0xA8);
	assert_offsetof(TacticalGraph, unknown60, 0x60);
	assert_offsetof(TacticalGraph, m_SearchRoot, 0x70);

	struct TacticalGraphData
	{
		XHash name;
		TacticalGraph* m_TacGraphs;
		int m_NumTacGraphs;
		unsigned int unknown14;
		unsigned short* unknown18;
		int unknown18Count;
		unsigned int unknown24;
		scr_string_t* unknown28;
		int unknown28Count;
		unsigned int unknown34;
	}; assert_sizeof(TacticalGraphData, 0x38);

	struct AIRegionLinkEntry
	{
		char unknown0[0x10];
	}; assert_sizeof(AIRegionLinkEntry, 0x10);

	struct AIRegionLink
	{
		char unknown0[0xC];
		int entryCount;
		AIRegionLinkEntry* entries;
		char unknown18[0x18];
	}; assert_sizeof(AIRegionLink, 0x30);

	struct AIRegion
	{
		char unknown0[0xC];
		scr_string_t name;
		char unknown10[0x18];
		int linkCount;
		unsigned int unknown2C;
		AIRegionLink* links;
	}; assert_sizeof(AIRegion, 0x38);

	struct AIRegionGraphNode
	{
		AIRegion* region;
		AIRegionLinkEntry* entries;
		int entryCount;
		char unknown14[0x214];
	}; assert_sizeof(AIRegionGraphNode, 0x228);

	struct AIRegionGraph
	{
		scr_string_t name;
		char unknown4[0x1C];
		AIRegionGraphNode* nodes;
		int nodeCount;
		unsigned int unknown2C;
	}; assert_sizeof(AIRegionGraph, 0x30);

	struct AIRegionGraphs
	{
		XHash name;
		AIRegion** regions;
		int regionCount;
		unsigned int unknown14;
		AIRegionGraph* graphs;
		int graphCount;
		unsigned int unknown24;
	}; assert_sizeof(AIRegionGraphs, 0x28);

	struct GfxWrappedBaseBuffer
	{
		char __pad0[0x30];
	}; assert_sizeof(GfxWrappedBaseBuffer, 0x30);

	struct GfxWrappedBuffer
	{
		char __pad0[0x40];
	};

	struct GfxImageDesc
	{
		GfxPixelFormat format;
		GfxImageFlags flags;
		unsigned int totalSize;
		unsigned short width;
		unsigned short height;
		unsigned short depth;
		unsigned short numElements;
		unsigned char levelCount;
	}; assert_sizeof(GfxImageDesc, 0x18);

	struct GfxImageRaw
	{
		GfxImageDesc desc;
		GfxTextureId textureId;
		char* pixels;
	}; assert_sizeof(GfxImageRaw, 0x28);

	struct GfxWorldDrawVerts
	{
		unsigned int posDataSize;
		unsigned int auxDataSize;
		char* posData;
		char* auxData;
		GfxWrappedBuffer posBuffer;
		GfxWrappedBuffer auxBuffer;
		unsigned int indexCount;
		unsigned short* indices;
		char __pad0[0x20];
	}; assert_sizeof(GfxWorldDrawVerts, 0xC8);
	assert_offsetof(GfxWorldDrawVerts, indexCount, 0x98);

	struct GfxAabbTree
	{
		Bounds bounds;
		unsigned int surfaceCount;
		unsigned int startSurfIndex;
		int childrenOffset;
		unsigned short childCount;
		unsigned short smodelIndexCount;
		unsigned short* smodelIndexes;
	}; assert_sizeof(GfxAabbTree, 0x30);

	struct GfxCellTreeCount
	{
		int aabbTreeCount;
	};

	struct GfxCellTree
	{
		GfxAabbTree* aabbTree;
	};

	struct GfxWorldDrawCells
	{
		unsigned int cellCount;
		GfxCellTreeCount* aabbTreeCounts;
		GfxCellTree* aabbTrees;
	}; assert_sizeof(GfxWorldDrawCells, 0x18);

	enum GfxLightGridType : std::uint8_t
	{
		GFX_LIGHT_GRID_TYPE_NONE = 0x0,
		GFX_LIGHT_GRID_TYPE_GPU = 0x1,
	};

	enum GfxLightmapType : std::uint32_t
	{
		GFX_LIGHTMAP_TYPE_REGULAR = 0x0,
		GFX_LIGHTMAP_TYPE_REGULAR_UNCOMPRESSED = 0x1,
		GFX_LIGHTMAP_TYPE_AB_LIGHTING = 0x2,
		GFX_LIGHTMAP_TYPE_COUNT = 0x3,
	};

	struct GfxLightmapRaw
	{
		GfxImageRaw textures[3];
	};

	struct GfxLightmapAtlasDataTemp
	{
		unsigned int transientZone;
		unsigned int numLightmaps;
		unsigned int firstLightmapIndex;
		GfxLightmapType lightmapType;
		GfxLightmapRaw lightmaps[32];
	}; assert_sizeof(GfxLightmapAtlasDataTemp, 0xF10);

	struct GfxSHCompressedProbeData
	{
		unsigned int l0; // R11G11B10F
		unsigned char shRatios[3][8];
		unsigned char skyVisibility;
		unsigned char gpuVisibility;
		unsigned char pad[2];
	}; assert_sizeof(GfxSHCompressedProbeData, 0x20);

	struct GfxSHProbeData
	{
		unsigned short coeffs[29];
		unsigned short pad[3];
	};

	struct GfxGpuLightGridZone
	{
		unsigned int numProbes;
		unsigned int firstProbe;
		unsigned int numTetrahedrons;
		unsigned int firstTetrahedron;
		unsigned int firstVoxelTetrahedronIndex;
		unsigned int voxelTetrahedronInternalNodeShift;
		unsigned int numVoxelTetrahedronIndices;
		GfxSHProbeData fallbackProbeData;
	}; assert_sizeof(GfxGpuLightGridZone, 0x5C);

	struct GfxVoxelTreeHeader
	{
		int rootNodeDimension[4];
		int nodeCoordBitShift[4];
		vec4_t boundMin;
		vec4_t boundMax;
	}; assert_sizeof(GfxVoxelTreeHeader, 0x40);

	struct GfxVoxelTopDownViewNode
	{
		int firstNodeIndex;
		int zMin;
		int zMax;
	};

	struct GfxVoxelInternalNode
	{
		int firstNodeIndex[2];
		int childNodeMask[2];
	};

	struct GfxGpuLightGridVoxelTree
	{
		int topDownViewNodeCount;
		int internalNodeCount;
		GfxVoxelTreeHeader* treeHeader;
		GfxVoxelTopDownViewNode* topDownViewNodes;
		GfxVoxelInternalNode* internalNodes;
		GfxWrappedBuffer treeHeaderBuffer;
		GfxWrappedBuffer topDownViewNodeBuffer;
		GfxWrappedBuffer internalNodeBuffer;
	}; assert_sizeof(GfxGpuLightGridVoxelTree, 0xE0);

	struct GfxGpuLightGridTetrahedron
	{
		unsigned int indexFlags[4];
	};

	struct GfxGpuLightGridTetrahedronNeighbors
	{
		unsigned int neighbors[4];
	};

	struct GfxGpuLightGridTetrahedronVisibility
	{
		unsigned int visibility[16];
	};

	struct GfxGpuLightGridVoxelStartTetrahedron
	{
		unsigned int index;
	};

	struct GfxGpuLightGrid
	{
		unsigned int probeCount;
		GfxSHCompressedProbeData* probes;
		char __pad0[0x60];
		vec3_t* probePositions;
		GfxWrappedBuffer probePositionsBuffer;
		bool fallbackProbeUseCustomSample;
		vec3_t fallbackProbeCustomSamplePos;
		unsigned int zoneCount;
		GfxGpuLightGridZone* zones;
		GfxGpuLightGridVoxelTree* zoneVoxelTrees;
		unsigned int tetrahedronCount;
		unsigned int tetrahedronCountVisible;
		GfxGpuLightGridTetrahedron* tetrahedrons;
		GfxWrappedBuffer tetrahedronBuffer;
		GfxGpuLightGridTetrahedronNeighbors* tetrahedronNeighbors;
		GfxWrappedBuffer tetrahedronNeighborsBuffer;
		GfxGpuLightGridTetrahedronVisibility* tetrahedronVisibility;
		GfxWrappedBuffer tetrahedronVisibilityBuffer;
		unsigned int voxelStartTetrahedronCount;
		GfxGpuLightGridVoxelStartTetrahedron* voxelStartTetrahedron;
		GfxWrappedBuffer voxelStartTetrahedronBuffer;
		vec4_t boundingVolume[7];
	}; assert_sizeof(GfxGpuLightGrid, 0x280);
	assert_offsetof(GfxGpuLightGrid, zoneCount, 0xC8);
	assert_offsetof(GfxGpuLightGrid, voxelStartTetrahedronCount, 0x1C0);

	struct GfxStaticModelLightGridVolume
	{
		unsigned int firstProbe;
		unsigned short m_volumeSize[3];
		unsigned char flags[2];
		unsigned int singleProbe;
		vec4_t volumeTransform[3];
	}; assert_sizeof(GfxStaticModelLightGridVolume, 0x40);

	struct GfxGpuDynLightsetsLGVReference
	{
		unsigned int volumeIndex;
		unsigned int volumeProbeIndex;
	};

	struct GfxDynamicLightsetGChunkInfo
	{
		unsigned int numRecords;
		unsigned int bfStart;
		unsigned int orgStart;
		unsigned int tmpStart;
	};

	struct GfxDynamicLightsetGChunk
	{
		GfxDynamicLightsetGChunkInfo chunkInfo;
		unsigned char flags[2];
		unsigned short whichLM;
		unsigned int bfChunkStart;
	}; assert_sizeof(GfxDynamicLightsetGChunk, 0x18);

	struct GfxDynamicLightsetProbeData
	{
		unsigned int numGChunk;
		GfxDynamicLightsetGChunk* chunkG;
		unsigned int numGChunkBF;
		unsigned short* chunkGBF;
		unsigned int origStart;
		unsigned int numOrigProbes;
		GfxSHCompressedProbeData* origProbes;
		GfxWrappedBuffer origProbesBuffer;
		unsigned int numBFProbes;
		GfxSHCompressedProbeData* bfProbes;
		GfxWrappedBuffer bfProbesBuffer;
		unsigned int numSkipRecords;
		unsigned short* skipRecords;
		GfxWrappedBuffer skipRecordsBuffer;
		unsigned int* palletteRecords;
		GfxWrappedBuffer palletteRecordsBuffer;
		unsigned int* tempRemap;
		GfxWrappedBuffer tempRemapBuffer;
	}; assert_sizeof(GfxDynamicLightsetProbeData, 0x1A0);
	assert_offsetof(GfxDynamicLightsetProbeData, numSkipRecords, 0xC0);

	struct GfxDynamicLightsetLGppZoneInfo
	{
		unsigned int numOrigSMLGppProbes;
		GfxGpuDynLightsetsLGVReference* lgvReferences;
		GfxWrappedBuffer lgvReferencesBuffer;
		GfxDynamicLightsetProbeData lgvProbeData;
	}; assert_sizeof(GfxDynamicLightsetLGppZoneInfo, 0x1F0);

	struct LightGridVolumePackingParams
	{
		vec3_t m_uvScale;
		unsigned char m_volumeSize[3];
		unsigned char m_basisType;
		vec3_t m_uvBias;
		unsigned int m_firstStaticProbeIndex;
	}; assert_sizeof(LightGridVolumePackingParams, 0x20);

	struct LightGridVolumeTransformParams
	{
		vec4_t m_volumeTransform[3];
		unsigned int m_historyEntryOrStaticFlags;
		unsigned int m_lastFrameHistoryEntryAndSetup;
		unsigned int m_lodAndSamplingOffsetZ;
		unsigned int m_samplingOffsetXY;
	}; assert_sizeof(LightGridVolumeTransformParams, 0x40);

	struct GfxLightGridVolumeAtlasDataTemp
	{
		unsigned int m_widthAndHeight;
		unsigned int m_depth;
		unsigned int m_numVolumes;
		unsigned short m_worldTransient;
		GfxImageRaw m_textures[2];
		LightGridVolumePackingParams* m_packingParams;
		GfxWrappedBuffer m_packingParamsBuffer;
		LightGridVolumeTransformParams* m_transformParams;
		GfxWrappedBuffer m_transformParamsBuffer;
	}; assert_sizeof(GfxLightGridVolumeAtlasDataTemp, 0xF0);

	struct GfxGpuLightGridTransientData
	{
		GfxGpuLightGrid* gpuLightGrid;
		unsigned int staticModelVolumeCount;
		GfxStaticModelLightGridVolume* staticModelVolumes;
		GfxDynamicLightsetLGppZoneInfo* SMLGppZone;
		GfxLightGridVolumeAtlasDataTemp* tempLightGridVolumeData;
	}; assert_sizeof(GfxGpuLightGridTransientData, 0x28);

	struct GfxImageReflectionProbe
	{
		unsigned int totalSize;
		unsigned int elementCount;
		GfxTextureId textureId;
		char* pixels;
	}; assert_sizeof(GfxImageReflectionProbe, 0x18);

	struct GfxReflectionProbeTransientData
	{
		unsigned short reflectionProbeInstanceCount;
		unsigned short exclusiveProbeBucketCount;
		unsigned int exclusiveProbeCount;
		unsigned short* reflectionProbeInstances;
		GfxImageReflectionProbe* exclusiveProbeBuckets;
	}; assert_sizeof(GfxReflectionProbeTransientData, 0x18);

	struct GfxStaticDecalVolumePacked
	{
		vec3_t obbCenter;
		unsigned int obbQuat;
		unsigned int obbHalfSize;
		unsigned int opacityParams;
		unsigned int uvMatrixAndOffset[3];
		unsigned int packedMaterialInfo;
		unsigned int reserved;
	}; assert_sizeof(GfxStaticDecalVolumePacked, 0x2C);

	struct GfxStaticDecalVolumeUid
	{
		unsigned int uid;
	};

	struct GfxDecalVolumeTransientData
	{
		unsigned int decalVolumeCount;
		unsigned short firstCollection;
		unsigned short collectionCount;
		GfxStaticDecalVolumePacked* decalVolumes;
		GfxWrappedBuffer decalVolumesBuffer;
		Bounds* collectionBounds;
		GfxStaticDecalVolumeUid* decalVolumeUids;
	}; assert_sizeof(GfxDecalVolumeTransientData, 0x60);

	struct GfxCompressedSunShadowDataTemp
	{
		unsigned short zoneIndex;
		unsigned short tilesCount;
		unsigned int* tilesIndices;
		unsigned int* tilesOffsets;
		unsigned int tilesDataSize;
		char* tilesData;
		GfxWrappedBuffer tilesDataBuffer;
	}; assert_sizeof(GfxCompressedSunShadowDataTemp, 0x68);

	struct CompressedBuffer
	{
		unsigned int size;
		unsigned int flags;
		char* blocks;
		char* data;
		char unknown18[4];
		unsigned int blockInfo;
		char unknown20[0x18];
	}; assert_sizeof(CompressedBuffer, 0x38);

	struct GfxUmbraTome;
	struct WaterSystem;

	struct GfxTransientDrawVerts
	{
		unsigned int posDataSize;
		unsigned int indexCount;
		unsigned int unknown20Count;
		char* posData;
		unsigned short* indices;
		char* unknown20;
	}; assert_sizeof(GfxTransientDrawVerts, 0x28);

	struct GfxTransientCollections
	{
		unsigned int collectionCount;
		unsigned short* collections;
	}; assert_sizeof(GfxTransientCollections, 0x10);

	struct GfxLightGridVoxelTree
	{
		int unknown28Count;
		int unknown30Count;
		char unknown8[0x18];
		char* unknown20;
		char* unknown28;
		char* unknown30;
		char unknown38[0x10];
	}; assert_sizeof(GfxLightGridVoxelTree, 0x48);

	struct GfxLightGridVolumeUnknown80
	{
		unsigned int unknown10Count;
		unsigned int unknown18Count;
		unsigned int unknown28Count;
		unsigned int unknown30Count;
		char* unknown10;
		char* unknown18;
		char* unknown20;
		char* unknown28;
		char* unknown30;
		char unknown38[0x18];
	}; assert_sizeof(GfxLightGridVolumeUnknown80, 0x50);

	struct GfxLightGridVolume
	{
		unsigned int unknown70Count;
		unsigned char fallbackProbeUseCustomSample;
		char unknown5[0x3];
		vec3_t fallbackProbeCustomSamplePos;
		unsigned int volumeCount;
		char* unknown18;
		GfxLightGridVoxelTree* voxelTrees;
		unsigned int tetrahedronCount;
		unsigned int tetrahedronCountVisible;
		unsigned int voxelStartTetrahedronCount;
		unsigned int unknown34;
		CompressedBuffer buffer;
		char* unknown70;
		char unknown78[0x8];
		GfxLightGridVolumeUnknown80* unknown80;
		vec4_t boundingVolume[7];
	}; assert_sizeof(GfxLightGridVolume, 0xF8);
	assert_offsetof(GfxLightGridVolume, buffer, 0x38);
	assert_offsetof(GfxLightGridVolume, unknown80, 0x80);

	struct GfxLightGridChunk
	{
		char unknown0[0x44];
		int unknown88Count;
		char unknown48[0x8];
		CompressedBuffer buffer;
		char* unknown88;
		char unknown90[0x8];
	}; assert_sizeof(GfxLightGridChunk, 0x98);
	assert_offsetof(GfxLightGridChunk, buffer, 0x50);

	struct GfxLightGridChunkList
	{
		char unknown0[0x80];
		unsigned int chunkCount;
		GfxLightGridChunk** chunks;
	}; assert_sizeof(GfxLightGridChunkList, 0x90);

	struct GfxLightGridProbeData
	{
		unsigned int unknown8Count;
		char* unknown8;
		unsigned int unknown18Count;
		unsigned short* unknown18;
		char unknown20[0x4];
		unsigned int unknown28Count;
		char* unknown28;
		char unknown30[0x4];
		unsigned int unknown38Count;
		char* unknown38;
		char unknown40[0x4];
		unsigned int unknown48Count;
		unsigned short* unknown48;
		char unknown50[0x8];
		unsigned int* unknown58;
		char unknown60[0x8];
		unsigned int* unknown68;
		char unknown70[0x8];
	}; assert_sizeof(GfxLightGridProbeData, 0x78);
	assert_offsetof(GfxLightGridProbeData, unknown28Count, 0x24);
	assert_offsetof(GfxLightGridProbeData, unknown48Count, 0x44);

	struct GfxLightGridProbeSet
	{
		unsigned int unknown8Count;
		char* unknown8;
		char unknown10[0x8];
		GfxLightGridProbeData data;
	}; assert_sizeof(GfxLightGridProbeSet, 0x90);

	struct GfxLightGridAtlas
	{
		unsigned int widthAndHeight;
		unsigned int depth;
		unsigned int entryCount;
		unsigned short worldTransient;
		unsigned short unknownE;
		GfxImageRaw images[2];
		char* unknown60;
		char unknown68[0x8];
		char* unknown70;
		char unknown78[0x8];
	}; assert_sizeof(GfxLightGridAtlas, 0x80);

	struct GfxTransientLightGrid
	{
		GfxLightGridVolume* volume;
		GfxLightGridChunkList* chunks;
		unsigned int unknown18Count;
		char* unknown18;
		GfxLightGridProbeSet* probes;
		GfxLightGridAtlas* atlas;
	}; assert_sizeof(GfxTransientLightGrid, 0x30);

	struct GfxTransientReflectionProbes
	{
		unsigned short probeCount;
		unsigned short bucketCount;
		unsigned short* instances;
		char* probes;
		GfxImageReflectionProbe* buckets;
	}; assert_sizeof(GfxTransientReflectionProbes, 0x20);

	struct GfxTransientDecalVolumes
	{
		unsigned int decalVolumeCount;
		unsigned short firstCollection;
		unsigned short collectionCount;
		char unknown8[0x1C];
		unsigned short unknown28Count;
		unsigned short unknown30Count;
		unsigned int* unknown28;
		unsigned int* unknown30;
		char* decalVolumes;
		unsigned int* unknown40;
		char unknown48[0x8];
		Bounds* collectionBounds;
		char* unknown58;
	}; assert_sizeof(GfxTransientDecalVolumes, 0x60);
	assert_offsetof(GfxTransientDecalVolumes, unknown28Count, 0x24);

	struct GfxTransientSunShadow
	{
		char unknown0[0x6];
		unsigned short tileCount;
		unsigned int* tileIndices;
		unsigned int* tileOffsets;
		unsigned int tileDataSize;
		char* tileData;
		char unknown28[0x8];
	}; assert_sizeof(GfxTransientSunShadow, 0x30);

	struct GfxTransientUnknown98
	{
		unsigned int count;
		char* entries;
	}; assert_sizeof(GfxTransientUnknown98, 0x10);

	struct GfxTransientUnknownA0
	{
		char unknown0[0x4];
		unsigned int unknown20Size[3];
		unsigned int unknown28Size[3];
		char unknown1C[0x4];
		unsigned int* unknown20;
		unsigned int* unknown28;
		GfxImage* image;
		char unknown38[0x10];
	}; assert_sizeof(GfxTransientUnknownA0, 0x48);

	struct GfxTransientUnknownE8
	{
		char unknown0[0x18];
		char* unknown18;
		char* unknown20;
		char* unknown28;
		unsigned int unknown18Count;
		unsigned int unknown20Count;
		unsigned int unknown28Count[2];
		char unknown40[0x10];
	}; assert_sizeof(GfxTransientUnknownE8, 0x50);

	struct GfxTransientUnknown138
	{
		unsigned int* unknown0;
		unsigned int* unknown8;
		char* unknown10;
		char* unknown18;
		unsigned int unknown0Count;
		unsigned int unknown8Count;
		unsigned int unknown10Count;
		char unknown2C[0x4];
	}; assert_sizeof(GfxTransientUnknown138, 0x30);

	struct GfxWorldTransientZone
	{
		XHash name;
		char* unknown8;
		unsigned int unknown10;
		unsigned int transientZoneIndex;
		GfxTransientDrawVerts drawVerts;
		GfxTransientCollections* collections;
		GfxLightmapAtlasDataTemp* tempLightmapData;
		GfxTransientLightGrid lightGrid;
		GfxTransientReflectionProbes* reflectionProbes;
		GfxTransientDecalVolumes* decalVolumes;
		GfxTransientSunShadow* sunShadow;
		GfxTransientUnknown98* unknown98;
		GfxTransientUnknownA0* unknownA0;
		unsigned int umbraTomeCount;
		GfxUmbraTome** umbraTomes;
		char unknownB8[0x28];
		GfxImage* image;
		GfxTransientUnknownE8 unknownE8;
		GfxTransientUnknown138 unknown138;
	}; assert_sizeof(GfxWorldTransientZone, 0x168);
	assert_offsetof(GfxWorldTransientZone, reflectionProbes, 0x80);
	assert_offsetof(GfxWorldTransientZone, umbraTomes, 0xB0);
	assert_offsetof(GfxWorldTransientZone, unknown138, 0x138);

	struct GfxLightDef
	{
		XHash name;
		const char* iesProfile;
		int iesIndex; // GfxWorld::iesProfiles (0x4F06195)
		char unknown14[4];
	}; assert_sizeof(GfxLightDef, 0x18);

	enum GfxHdrGradingClutInputColorimetry : std::uint8_t
	{
		HDR_GRADING_CLUT_INPUT_COLORIMETRY_BT2020_LOG2 = 0x0,
		HDR_GRADING_CLUT_INPUT_COLORIMETRY_BT2020_PQ = 0x1,
		HDR_GRADING_CLUT_INPUT_COLORIMETRY_BT709_PQ = 0x2,
		HDR_GRADING_CLUT_INPUT_COLORIMETRY_UNKNOWN = 0xFF,
	};

	enum GfxHdrGradingClutOutputColorimetry : std::uint8_t
	{
		HDR_GRADING_CLUT_OUTPUT_COLORIMETRY_BT2020_LINEAR = 0x0,
		HDR_GRADING_CLUT_OUTPUT_COLORIMETRY_BT2020_PQ = 0x1,
		HDR_GRADING_CLUT_OUTPUT_COLORIMETRY_UNKNOWN = 0xFF,
	};

	struct GfxGradingClut
	{
		XHash name;
		GfxHdrGradingClutInputColorimetry inputColorimetry;
		GfxHdrGradingClutOutputColorimetry outputColorimetry;
		unsigned int clutSize;
		GfxImage* hdrClutImage;
	}; assert_sizeof(GfxGradingClut, 0x18);

	struct GfxFogSplineData
	{
		float fogStartDist;
		float fogHalfPlaneDistance;
		float fogMaxDistance;
	};

	struct GfxFogSpline
	{
		XHash name;
		GfxImage* image;
		GfxFogSplineData data;
	}; assert_sizeof(GfxFogSpline, 0x20);

	union StringTableColumnData
	{
		const char** strings;
		std::uint8_t* bytes;
		std::uint32_t* dwords;
		std::uint64_t* qwords;
	};

	struct StringTableColumn
	{
		std::uint8_t type;
		std::uint16_t uniqueCellCount;
		std::uint16_t rowCount;
		std::uint16_t* unknown8;
		std::uint16_t* unknown10;
		std::uint16_t* unknown18;
		StringTableColumnData data;
	}; assert_sizeof(StringTableColumn, 0x28);

	struct StringTable
	{
		XHash name;
		int columnCount;
		int unknownC;
		int unknown10Count;
		int unknown14;
		StringTableColumn* columns;
		std::uint64_t* unknown10;
	}; assert_sizeof(StringTable, 0x28);

	struct KeybindEntry
	{
		const char* name;
		char unknown8[0x10];
	}; assert_sizeof(KeybindEntry, 0x18);

	struct KeybindCommand
	{
		const char* name;
		const char* unknown8;
		const char* unknown10;
		char unknown18[0x38];
	}; assert_sizeof(KeybindCommand, 0x50);

	struct Keybinds
	{
		XHash name;
		unsigned int unknown8;
		unsigned int entryCount;
		KeybindEntry* entries;
		unsigned int commandCount;
		KeybindCommand* commands;
		std::uint64_t unknown28;
		const char* unknown30[8];
		char unknown70[0x1088];
	}; assert_sizeof(Keybinds, 0x10F8);

	struct HwConfigValueString
	{
		char unknown0[0x10];
		const char* unknown10;
		const char* unknown18;
		const char* unknown20;
		char unknown28[0x8];
	}; assert_sizeof(HwConfigValueString, 0x30);

	struct HwConfigValueName
	{
		const char* name;
		char unknown8[0x10];
	}; assert_sizeof(HwConfigValueName, 0x18);

	struct HwConfigVarData
	{
		unsigned int valueStringCount;
		HwConfigValueString* valueStrings;
		unsigned int valueNameCount;
		HwConfigValueName* valueNames;
	}; assert_sizeof(HwConfigVarData, 0x20);

	struct HwConfigVar
	{
		unsigned int unknown0;
		unsigned int dataCount;
		HwConfigVarData* data;
	}; assert_sizeof(HwConfigVar, 0x10);

	struct HwConfigGroup
	{
		const char* name;
		unsigned int varCount;
		HwConfigVar* vars;
	}; assert_sizeof(HwConfigGroup, 0x18);

	struct HwConfigNodeString
	{
		char unknown0[0x8];
		const char* unknown8;
		char unknown10[0x8];
		const char* unknown18;
		char unknown20[0x8];
	}; assert_sizeof(HwConfigNodeString, 0x28);

	struct HwConfigNode
	{
		char unknown0[0x8];
		unsigned int dataCount;
		HwConfigVarData* data;
		unsigned int stringCount;
		HwConfigNodeString* strings;
		unsigned int childCount;
		HwConfigNode* children;
	}; assert_sizeof(HwConfigNode, 0x38);

	struct HwConfig
	{
		XHash name;
		std::uint64_t unknown8;
		unsigned int groupCount;
		HwConfigGroup* groups;
		unsigned int nodeCount;
		HwConfigNode* nodes;
	}; assert_sizeof(HwConfig, 0x30);

	struct HwConfiguratorInfoEntry
	{
		unsigned int unknown0;
		unsigned int stringCount;
		const char** strings;
	}; assert_sizeof(HwConfiguratorInfoEntry, 0x10);

	struct HwConfiguratorInfo
	{
		XHash name;
		unsigned int unknown8;
		unsigned int entryCount;
		HwConfiguratorInfoEntry* entries;
	}; assert_sizeof(HwConfiguratorInfo, 0x18);

	struct SndAssetResidentHeader
	{
		std::uint64_t lock;
		std::uint64_t dataPtr;
		unsigned int dataSize;
		unsigned int unknown14;
		std::uint64_t unknown18;
	}; assert_sizeof(SndAssetResidentHeader, 0x20);

	struct SndAssetData
	{
		std::uint8_t* data;
		unsigned int size;
		unsigned int flags;
	}; assert_sizeof(SndAssetData, 0x10);

	enum SndLoadType : unsigned char
	{
		SND_LOAD_TYPE_LOADED = 1,
		SND_LOAD_TYPE_STREAMED = 4,
	};

	struct SndAsset
	{
		XHash name;
		SndAssetData data;
		std::uint64_t streamKey;
		char unknown20[0x8];
		std::uint8_t* unknown28;
		unsigned int unknown28Size;
		unsigned int hybridPcmSize;
		unsigned int seekTableSize;
		unsigned int opusDataSize;
		unsigned int frameCount;
		unsigned int frameRate;
		unsigned short preSkip;
		unsigned short endPad;
		unsigned char loadType;
		unsigned char format;
		unsigned char looping;
		unsigned char channelCount;
		unsigned char envelopeLoudness[4];
		unsigned int unknown54;
	}; assert_sizeof(SndAsset, 0x58);
	assert_offsetof(SndAsset, hybridPcmSize, 0x34);
	assert_offsetof(SndAsset, seekTableSize, 0x38);
	assert_offsetof(SndAsset, frameRate, 0x44);
	assert_offsetof(SndAsset, loadType, 0x4C);
	assert_offsetof(SndAsset, channelCount, 0x4F);

	struct SettingContext
	{
		XHash name;
		const char* unknown8;
		std::uint64_t unknown10;
	}; assert_sizeof(SettingContext, 0x18);

	enum CameraProfile : std::int32_t
	{
		CAMERAPROFILE_FIRST_PERSON_VIEW = 0x0,
		CAMERAPROFILE_ORBIT = 0x1,
		CAMERAPROFILE_SENTRY_DRONE = 0x2,
		CAMERAPROFILE_KILLCAM_VEHICLE = 0x3,
		CAMERAPROFILE_FIRST_PERSON_VEHICLE = 0x4,
		CAMERAPROFILE_MAX = 0x5,
	};

	enum LensProfileMode : std::int32_t
	{
		LENS_PROFILE_NONE = 0x0,
		LENS_PROFILE_COMPACT_PORTABLE = 0x1,
		LENS_PROFILE_SMARTPHONE = 0x2,
		LENS_PROFILE_CINEMATIC_PRIME = 0x3,
		LENS_PROFILE_ACTIONCAM_1 = 0x4,
		LENS_PROFILE_ACTIONCAM_2 = 0x5,
		LENS_PROFILE_DRONECAM = 0x6,
		LENS_PROFILE_TELESCOPIC = 0x7,
		LENS_PROFILE_COUNT = 0x8,
	};

	enum CameraTransitionCurve : std::int32_t
	{
		CAMTCURVE_NONE = 0x0,
		CAMTCURVE_LINEAR = 0x1,
		CAMTCURVE_SMOOTHSTEP = 0x2,
		CAMTCURVE_SMOOTHERSTEP = 0x3,
	};

	struct CameraFirstPersonProfileDef
	{
		bool applyOffset;
		vec3_t offsetTranslation;
		bool disableFOVWeaponOffset;
		float cameraAnimationTransScale;
		float cameraAnimationRotScale;
		float handheldCameraTransScale;
		float handheldCameraRotScale;
		float handheldCameraImpulseTransScale;
		float handheldCameraImpulseRotScale;
	}; assert_sizeof(CameraFirstPersonProfileDef, 0x2C);

	struct CameraOrbitProfileDef
	{
		float lerpSpeed;
		vec3_t pivotOffset;
		float initialAzimuth;
		float initialPolar;
		float polarMin;
		float polarMax;
		float range;
		float returnAzimuthSpeed;
		float returnPolarSpeed;
		float easeInFactor;
		float returnTimeTo;
		float turningSpeedPolar;
		float turningSpeedAzimuth;
		float traceCollRadius;
		float mouseInputMultiplier;
		float rollContrib;
		float pitchContrib;
		int buttonToggleReturn;
		int buttonCyclePerspective;
		int buttonRecenter;
		bool initialReturn;
		bool returnAzimuth;
		bool returnPolar;
		float alignToMovement;
		bool interpolateFocus;
		bool cameraReturnOnGas;
		float cameraReturnOnSpeed;
		float yawTurnAdjust;
	}; assert_sizeof(CameraOrbitProfileDef, 0x6C);

	struct CameraSentryDroneDef
	{
		float range;
		float thresHitToSpeedUp;
		float speedUpFactor;
		float lerpSpeedEye;
		float lerpSpeedFocus;
		float lerpSpeedUp;
		float focusTraceLen;
		float eyeHeight;
		float horizontalOffset;
		float upOffsetFactorIncl;
	};

	struct CameraKillCamVehicleDef
	{
		float lookAtRadius;
		float fov;
		float distBack;
		float distUp;
		float distBackRadiusMod;
		float distUpRadiusMod;
		float fovRadiusMod;
		float sideMag;
		float traceCollRad;
	};

	struct CameraTransitionDef
	{
		bool active;
		float time;
		float timewaitEyepos;
		float timewaitAxis;
		CameraTransitionCurve curveEyepos;
		CameraTransitionCurve curveAxis;
	}; assert_sizeof(CameraTransitionDef, 0x18);

	struct CameraDef
	{
		XHash name;
		char unknown8[0x250];
	}; assert_sizeof(CameraDef, 0x258);

	struct HudOutlineDef
	{
		XHash name;
		char unknown8[0x88];
	}; assert_sizeof(HudOutlineDef, 0x90);

	enum XAnimUpVectorType : std::int32_t
	{
		XANIM_UP_VECTOR_TYPE_WORLD_SPACE = 0x0,
		XANIM_UP_VECTOR_TYPE_BONE_RELATIVE = 0x1,
		XANIM_UP_VECTOR_TYPE_AIM_AT_BONE = 0x2,
	};

	struct XAnimAimConstraint
	{
		vec3_t aimTargetLocalOffset;
		vec3_t localAimVector;
		vec3_t localUpVector;
		vec3_t axisMask;
		vec3_t upVector;
		XAnimUpVectorType upVectorType;
	};

	struct XAnimRotationConstraint
	{
		vec4_t rotationOffsetQuat;
		vec3_t axisMask;
		float blendFraction;
	};

	struct XAnimPositionConstraint
	{
		float blendFraction;
		vec3_t minLocalTranslationLimit;
		vec3_t maxLocalTranslationLimit;
		vec3_t offset;
		vec3_t sourceBoneOffsets[2];
		vec3_t axisMask;
	};

	struct XAnimDistanceDrivenOffsetConstraint
	{
		vec4_t minLocalOffset;
		vec4_t maxLocalOffset;
		vec3_t sourceBoneOffsets[2];
		float distanceScale;
		float distanceBias;
		unsigned char curveType;
	};

	union XAnimConstraintUnion
	{
		XAnimPositionConstraint positionConstraint;
		XAnimRotationConstraint rotationConstraint;
		XAnimAimConstraint aimConstraint;
		XAnimDistanceDrivenOffsetConstraint distanceDrivenOffsetConstraint;
	};

	struct XAnimConstraint
	{
		unsigned char type;
		char localTargetBoneIndex;
		scr_string_t sourceBoneNames[2];
		XAnimConstraintUnion u;
	}; assert_sizeof(XAnimConstraint, 0x58);

	struct XAnimProceduralBonesUnknown10
	{
		char unknown0[0x6C];
	}; assert_sizeof(XAnimProceduralBonesUnknown10, 0x6C);

	struct XAnimProceduralBones
	{
		XHash name;
		XAnimConstraint* constraints;
		XAnimProceduralBonesUnknown10* unknown10;
		unsigned short numConstraints;
		unsigned short numTargetBones;
		unsigned char unknown10Count;
		char unknown1D[3];
		unsigned int* targetBoneNames;
	}; assert_sizeof(XAnimProceduralBones, 0x28);

	struct WeaponAnimPackageStateTimers
	{
		unsigned short iDetonateDelay;
		unsigned short iFirstRaiseTime;
		unsigned short iAltRaiseTime;
		unsigned short iAltRaiseADSTime;
		unsigned short iAltRaiseAkimboTime;
		unsigned short iRechamberTime;
		unsigned short rechamberTimeOneHanded;
		unsigned short iRechamberBoltTime;
		unsigned short iHoldFireTime;
		unsigned short iHoldPrimeTime;
		unsigned short iDetonateTime;
		unsigned short iMeleeTime;
		unsigned short meleeChargeTime;
		unsigned short meleeChargeViewAndMovementLockTime;
		unsigned short meleeSliceDamageTime;
		unsigned short meleeSliceInterruptTime;
		unsigned short meleeSliceViewAndMovementLockTime;
		unsigned short meleeReSliceInterruptTime;
		unsigned short meleeSliceStandardInterruptTime;
		unsigned short meleeChargeDamageTime;
		unsigned short meleeChargeInterruptTime;
		unsigned short meleeReChargeInterruptTime;
		unsigned short meleeChargeStandardInterruptTime;
		unsigned short altMeleeTime;
		unsigned short altMeleeChargeTime;
		unsigned short altMeleeChargeViewAndMovementLockTime;
		unsigned short altMeleeSliceDamageTime;
		unsigned short altMeleeSliceInterruptTime;
		unsigned short altMeleeSliceViewAndMovementLockTime;
		unsigned short altMeleeReSliceInterruptTime;
		unsigned short altMeleeSliceStandardInterruptTime;
		unsigned short altMeleeChargeDamageTime;
		unsigned short altMeleeChargeInterruptTime;
		unsigned short altMeleeReChargeInterruptTime;
		unsigned short altMeleeChargeStandardInterruptTime;
		unsigned short iReloadTime;
		unsigned short iFastReloadTime;
		unsigned short reloadShowRocketTime;
		unsigned short iReloadEmptyTime;
		unsigned short iFastReloadEmptyTime;
		unsigned short iReloadAddTime;
		unsigned short iFastReloadAddTime;
		unsigned short iReloadAddSecondTime;
		unsigned short iFastReloadAddSecondTime;
		unsigned short iReloadEmptyAddTime;
		unsigned short iFastReloadEmptyAddTime;
		unsigned short iAltOverride3PInTime;
		unsigned short iAltOverride3POutTime;
		unsigned short iReloadStartTime;
		unsigned short iFastReloadStartTime;
		unsigned short iReloadStartAddTime;
		unsigned short iFastReloadStartAddTime;
		unsigned short iReloadStartAddSecondTime;
		unsigned short iFastReloadStartAddSecondTime;
		unsigned short iReloadEndTime;
		unsigned short iReloadEndInterruptedTime;
		unsigned short iReloadEndRechamberTime;
		unsigned short iReloadEndRechamberShellEjectTime;
		unsigned short iReloadEndRechamberInterruptedTime;
		unsigned short iReloadEndRechamberInterruptedShellEjectTime;
		unsigned short iFastReloadEndTime;
		unsigned short iFastReloadEndInterruptedTime;
		unsigned short iFastReloadEndRechamberTime;
		unsigned short iFastReloadEndRechamberShellEjectTime;
		unsigned short iFastReloadEndRechamberInterruptedTime;
		unsigned short iFastReloadEndRechamberInterruptedShellEjectTime;
		unsigned short iDropTime;
		unsigned short iRaiseTime;
		unsigned short iAltDropTime;
		unsigned short iAltDropADSTime;
		unsigned short iAltDropAkimboTime;
		unsigned short quickDropTime;
		unsigned short quickRaiseTime;
		unsigned short iBreachRaiseTime;
		unsigned short iEmptyRaiseTime;
		unsigned short iEmptyDropTime;
		unsigned short iLadderVaultTime;
		unsigned short iLadderClimbRaiseTime;
		unsigned short iLadderClimbDropTime;
		unsigned short iLadderAimRaiseTime;
		unsigned short iLadderAimRaiseInterruptTime;
		unsigned short iLadderAimAdsRaiseTime;
		unsigned short iLadderAimAdsRaiseInterruptTime;
		unsigned short iLadderAimDropTime;
		unsigned short iLadderAimDropInterruptTime;
		unsigned short sprintInTime;
		unsigned short sprintLoopTime;
		unsigned short sprintOutTime;
		unsigned short walkTime;
		unsigned short gungHoTime;
		unsigned short crawlTime;
		unsigned short stunnedTimeBegin;
		unsigned short stunnedTimeLoop;
		unsigned short stunnedTimeEnd;
		unsigned short primeTime;
		bool bHoldFullPrime;
		bool bAltOverride3PADSOnly;
		unsigned short blastFrontTime;
		unsigned short blastRightTime;
		unsigned short blastBackTime;
		unsigned short blastLeftTime;
		unsigned short slideInTime;
		unsigned short slideLoopTime;
		unsigned short slideOutTime;
		unsigned short dodgeTime;
		unsigned short wallRunInTime;
		unsigned short wallRunOutTime;
		unsigned short leapInTime;
		unsigned short leapLoopTime;
		unsigned short leapOutTime;
		unsigned short leapCancelTime;
		unsigned short chargeInTime;
		unsigned short chargeLoopTime;
		unsigned short chargeOutTime;
		unsigned short iRegenerationTime;
		unsigned short iRegenerationAddTime;
		unsigned short preFireTime;
		unsigned short iCycleWalk;
		unsigned short iCycleJog;
		unsigned short iCycleSprint;
		unsigned short iCycleSuperSprint;
		unsigned short iTransitionToWalk;
		unsigned short iTransitionToJog;
		unsigned short iTransitionToSprint;
		unsigned short iTransitionToSuperSprint;
		unsigned short iTransitionDownFromSprint;
		unsigned short iTransitionDownFromSuperSprint;
		unsigned short skydiveFreefallRaiseTime;
		unsigned short scopeToggleOnTime;
		unsigned short scopeToggleOffTime;
		unsigned short iReloadInterruptTime;
		unsigned short iReloadEmptyInterruptTime;
		unsigned short iReloadStartInterruptTime;
		unsigned short iReloadEndInterruptTime;
		unsigned short iReloadEndInterruptedInterruptTime;
		unsigned short iReloadEndRechamberInterruptTime;
		unsigned short iReloadEndRechamberInterruptedInterruptTime;
		unsigned short iReloadMultiple1InterruptTime;
		unsigned short iReloadMultiple2InterruptTime;
		unsigned short iReloadMultiple3InterruptTime;
		unsigned short iReloadMultiple4InterruptTime;
		unsigned short iReloadMultiple5InterruptTime;
		unsigned short iReloadMultiple6InterruptTime;
		unsigned short iReloadMultiple7InterruptTime;
		unsigned short iReloadMultiple8InterruptTime;
		unsigned short iFastReloadInterruptTime;
		unsigned short iFastReloadEmptyInterruptTime;
		unsigned short iFastReloadStartInterruptTime;
		unsigned short iFastReloadEndInterruptTime;
		unsigned short iFastReloadEndInterruptedInterruptTime;
		unsigned short iFastReloadEndRechamberInterruptTime;
		unsigned short iFastReloadEndRechamberInterruptedInterruptTime;
		unsigned short iFastReloadMultiple1InterruptTime;
		unsigned short iFastReloadMultiple2InterruptTime;
		unsigned short iFastReloadMultiple3InterruptTime;
		unsigned short iFastReloadMultiple4InterruptTime;
		unsigned short iFastReloadMultiple5InterruptTime;
		unsigned short iFastReloadMultiple6InterruptTime;
		unsigned short iFastReloadMultiple7InterruptTime;
		unsigned short iFastReloadMultiple8InterruptTime;
		unsigned short iRaiseStartDisableInterruptTime;
		unsigned short iRaiseInterruptTime;
		unsigned short iFirstRaiseStartDisableInterruptTime;
		unsigned short iFirstRaiseInterruptTime;
		unsigned short iQuickRaiseStartDisableInterruptTime;
		unsigned short iQuickRaiseInterruptTime;
		unsigned short iEmptyRaiseStartDisableInterruptTime;
		unsigned short iEmptyRaiseInterruptTime;
		unsigned short iAltRaiseInterruptTime;
		unsigned short iAltRaiseADSInterruptTime;
		unsigned short iAltRaiseAkimboInterruptTime;
		unsigned short iSprintOutInterruptTime;
		unsigned short holdFireInterruptTime;
		unsigned short maxBlendToFire;
		unsigned short minBlendToFire;
		unsigned short maxBlendAltRaiseToFire;
		unsigned short minBlendAltRaiseToFire;
		unsigned short iTransitionDownFromSprintInterrupt;
		unsigned short iTransitionDownFromSuperSprintInterrupt;
		unsigned short scopeToggleOnInterruptTime;
		unsigned short scopeToggleOffInterruptTime;
		unsigned short inspectTime;
		unsigned short iDlcAnim0Time;
		unsigned short iDlcAnim1Time;
		unsigned short iDlcAnim2Time;
		unsigned short iDlcAnim3Time;
	}; assert_sizeof(WeaponAnimPackageStateTimers, 0x172);

	struct FootstepTime
	{
		float time;
		bool isLeft;
	};

	struct MovementTime
	{
		float time;
		bool isLeadIn;
	};

	struct FootstepAnim
	{
		int leftCount;
		FootstepTime step[32];
		MovementTime movement[32];
	}; assert_sizeof(FootstepAnim, 0x204);

	struct BlendSpace2DDef;

	struct BlendSpace2DAnimEntry
	{
		union
		{
			XAnimParts* anim;
			BlendSpace2DDef* blendSpace;
		};
		char unknown8[0x10];
	}; assert_sizeof(BlendSpace2DAnimEntry, 0x18);

	enum BlendSpace2DFlags : std::uint8_t
	{
		BLEND_SPACE_2D_FLAG_NESTED = 0x2,
	};

	struct BlendSpace2DDef
	{
		XHash name;
		scr_string_t unknown8;
		scr_string_t unknownC;
		char unknown10[0x10];
		BlendSpace2DAnimEntry* animEntries;
		unsigned int numAnimEntries;
		char unknown2C[0x4];
		unsigned int* unknown30;
		unsigned int numUnknown30;
		scr_string_t unknown3C;
		char unknown40[0xC];
		std::uint8_t flags;
		char unknown4D[0x3];
		scr_string_t unknown50;
		char unknown54[0xC];
	}; assert_sizeof(BlendSpace2DDef, 0x60);

	enum weapAnimFiles_t
	{
		WEAP_ANIM_ADDITIVE_ADS_UP = 31,
		WEAP_ANIM_SPRINT_LOOP = 65,
		WEAP_ANIM_ADDITIVE_JUMP = 68,
		WEAP_ANIM_ADDITIVE_JUMP_LAND = 71,
		WEAP_ANIM_ADDITIVE_CRAWL_IN = 108,
		WEAP_ANIM_ADDITIVE_CRAWL_LOOP = 110,
		WEAP_ANIM_ADDITIVE_PRONE_DROP = 116,
		WEAP_ANIM_ADDITIVE_FINGER_POSE_LEFT = 118,
		WEAP_ANIM_ADDITIVE_FINGER_POSE_RIGHT = 120,
		WEAP_ANIM_ADDITIVE_DEMEANOR_OFFSET_SAFE = 122,
		WEAP_ANIM_ADDITIVE_SETTLE_ADS = 164,
		WEAP_ANIM_ADDITIVE_RECOIL = 176,
		WEAP_ANIM_IDLE = 236,
		WEAP_ANIM_EMPTY_IDLE = 237,
		WEAP_ANIM_FIRE = 239,
		WEAP_ANIM_LASTSHOT = 241,
		WEAP_ANIM_MELEE_MISS = 262,
		WEAP_ANIM_MELEE_HIT = 263,
		WEAP_ANIM_MELEE_FATAL = 264,
		WEAP_ANIM_RELOAD = 286,
		WEAP_ANIM_RELOAD_ADS = 287,
		WEAP_ANIM_RELOAD_EMPTY = 289,
		WEAP_ANIM_RELOAD_EMPTY_ADS = 290,
		WEAP_ANIM_FAST_RELOAD = 304,
		WEAP_ANIM_FAST_RELOAD_ADS = 305,
		WEAP_ANIM_FAST_RELOAD_EMPTY = 307,
		WEAP_ANIM_FAST_RELOAD_EMPTY_ADS = 308,
		WEAP_ANIM_RAISE = 322,
		WEAP_ANIM_FIRST_RAISE = 323,
		WEAP_ANIM_DROP = 325,
		WEAP_ANIM_QUICK_RAISE = 333,
		WEAP_ANIM_QUICK_DROP = 334,
		WEAP_ANIM_EMPTY_RAISE = 335,
		WEAP_ANIM_EMPTY_DROP = 336,
		WEAP_ANIM_ADS_FIRE = 346,
		WEAP_ANIM_ADS_LASTSHOT = 348,
		WEAP_ANIM_RECOIL_SETTLE = 373,
		WEAP_ANIM_ADS_UP = 405,
		WEAP_ANIM_ADS_DOWN = 407,
		WEAP_ANIM_3P_FINGER_POSE_LEFT = 609,
		WEAP_ANIM_3P_FINGER_POSE_RIGHT = 611,
		NUM_WEAP_ANIMS = 614,
	};

	struct Gesture;

	struct WeaponAnimPackageTimers
	{
		unsigned short values[315];
	}; assert_sizeof(WeaponAnimPackageTimers, 0x276);

	struct AnimTime
	{
		float time;
		int unknown4;
	}; assert_sizeof(AnimTime, 0x8);

	struct AnimTimeList
	{
		char unknown0[0x4];
		unsigned short numTimes;
		char unknown6[0x2];
		AnimTime* times;
	}; assert_sizeof(AnimTimeList, 0x10);

	struct AnimTimePair
	{
		int leftCount;
		unsigned short numTimes1;
		unsigned short numTimes2;
		AnimTime* times1;
		AnimTime* times2;
	}; assert_sizeof(AnimTimePair, 0x18);

	struct AnimTimeCounted
	{
		int numTimes;
		char unknown4[0x4];
		AnimTime* times;
	}; assert_sizeof(AnimTimeCounted, 0x10);

	struct WeaponAnimPackageTimeSets
	{
		unsigned short unknown0[7][4];
		AnimTimeCounted* sets;
	}; assert_sizeof(WeaponAnimPackageTimeSets, 0x40);

	struct WeaponAnimPackage
	{
		XHash name;
		XAnimParts** anims;
		WeaponAnimPackageTimers* timers;
		Gesture* gestures[5];
		int meleeAnimPrimaryType;
		int meleeAnimPrimaryCount;
		unsigned char meleeAnimPrimarySet;
		bool meleeRandomizeAnims;
		int meleeAnimAltType;
		int meleeAnimAltCount;
		unsigned char meleeAnimAltSet;
		bool altMeleeRandomizeAnims;
		char unknown58[0x8];
		BlendSpace2DDef** blendSpaces;
		AnimTimePair* footsteps;
		AnimTimeList* unknown70;
		AnimTimeList* unknown78;
		AnimTimePair* unknown80;
		WeaponAnimPackageTimeSets timeSets[24];
	}; assert_sizeof(WeaponAnimPackage, 0x688);
	assert_offsetof(WeaponAnimPackage, meleeAnimPrimaryType, 0x40);
	assert_offsetof(WeaponAnimPackage, blendSpaces, 0x60);

	struct XModelDetailCollision
	{
		XHash name;
		unsigned int physicsLODDataSize;
		char* physicsLODData;
		unsigned int physicsLODDataNameCount;
		unsigned int* physicsLODDataNames;
	}; assert_sizeof(XModelDetailCollision, 0x28);

	enum StreamKeyFlags : std::uint8_t
	{
		STREAM_KEY_RESIDENT = 0x2,
	};

	union StreamKeyData
	{
		streamer_handle_t dataHandle;
		char* residentData;
		char* residentDataGPU;
	};

	union StreamKeyBehavior
	{
		void* behaviorUserPtr;
		unsigned __int64 assetHash;
	};

	struct StreamKey
	{
		const char* name;
		XPakEntryInfo xpakInfo;
		StreamKeyData data;
		StreamKeyBehavior behavior;
		unsigned int dataSize;
		unsigned char behaviorIndex;
		unsigned char flags;
	}; assert_sizeof(StreamKey, 0x40);

	enum ADSRCurve : std::int32_t
	{
		ADSR_CURVE_LINEAR = 0x0,
		ADSR_CURVE_LOG_FAST = 0x1,
		ADSR_CURVE_LOG_SLOW = 0x2,
		ADSR_CURVE_FLAT_ENDED = 0x3,
		ADSR_CURVE_FLAT_MIDDLE = 0x4,
	};

	struct ADSRSetting
	{
		const char* name;
		unsigned int id;
		float attackLength;
		ADSRCurve attackCurve;
		float decayLength;
		ADSRCurve decayCurve;
		float releaseLength;
		ADSRCurve releaseCurve;
		float sustainLevel;
		float sustainLength;
	}; assert_sizeof(ADSRSetting, 0x30);

	struct AmbientDef
	{
		const char* name;
		unsigned int id;
		unsigned short ambientEventIndex;
		unsigned short numEvents;
		float timeMin;
		float timeMax;
	}; assert_sizeof(AmbientDef, 0x18);

	struct AmbientEvent
	{
		unsigned int id;
		unsigned short ambientElementIndex;
		float weight;
	}; assert_sizeof(AmbientEvent, 0xC);

	struct AmbientElement
	{
		unsigned int id;
		const char* unusedNameField;
		const char* aliasName;
		float rangeMin;
		float rangeMax;
		float coneMin;
		float coneMax;
	}; assert_sizeof(AmbientElement, 0x28);

	enum SND_EQTYPE : std::int32_t
	{
		SND_EQTYPE_FIRST = 0x0,
		SND_EQTYPE_LOWPASS = 0x0,
		SND_EQTYPE_HIGHPASS = 0x1,
		SND_EQTYPE_LOWSHELF = 0x2,
		SND_EQTYPE_HIGHSHELF = 0x3,
		SND_EQTYPE_BELL = 0x4,
		SND_EQTYPE_LAST = 0x4,
		SND_EQTYPE_COUNT = 0x5,
		SND_EQTYPE_INVALID = 0x5,
	};

	struct FilterDef
	{
		unsigned int id;
		char entChannelIdx;
		char band;
		SND_EQTYPE type;
		float freq;
		float gain;
		float q;
	}; assert_sizeof(FilterDef, 0x18);

	struct MixDef
	{
		unsigned int id;
		unsigned short volModIndex;
		float volume;
		float fade;
	}; assert_sizeof(MixDef, 0x10);

	struct AdsrZoneEntry
	{
		const char* name;
		unsigned int id;
		const char* weaponName;
		int adsrIdx;
		unsigned int weaponIdx;
	}; assert_sizeof(AdsrZoneEntry, 0x20);

	struct OccludeDef
	{
		unsigned int id;
		unsigned short entChannelIdx;
		float cutoffLevel1;
		float cutoffLevel2;
		float cutoffLevel3;
		float cutoffLevel4;
		float attnLevel1;
		float attnLevel2;
		float attnLevel3;
		float attnLevel4;
	}; assert_sizeof(OccludeDef, 0x28);

	struct ReverbDef
	{
		unsigned int id;
		unsigned int roomTypeId;
		char roomType[64];
		float dryLevel;
		float wetLevel;
		float fadeTime;
	}; assert_sizeof(ReverbDef, 0x54);

	struct TimescaleEntry
	{
		unsigned int id;
		unsigned int presetName;
		int entChannelIdx;
		float scale;
	}; assert_sizeof(TimescaleEntry, 0x10);

	struct ZoneDef
	{
		unsigned int id;
		unsigned int stateId;
		short reverbIndex;
		short startOcclusionIndex;
		short numOcclusion;
		short startFilterIndex;
		short numFilter;
		short startMixIndex;
		short numMix;
		const char* ambientStream;
		short startAdsrZoneIndex;
		short numAdsrZone;
		short startNPCAdsrZoneIndex;
		short numNPCAdsrZone;
		short ambientDefIndex;
		short startFullOccIndex;
		short numDisableFullOcc;
		short startPlayerBreathStateIndex;
		short numPlayerBreathStates;
		unsigned int weapReflId;
		bool exterior;
		const char* zoneName;
		const char* stateName;
		const char* ambientName;
		const char* mixName;
		const char* reverbName;
		const char* filterName;
		const char* occlusionName;
		const char* plrAdsrName;
		const char* npcAdsrName;
		const char* weapReflName;
		const char* fullOccName;
		const char* playerBreathStateName;
		unsigned int contextType1;
		unsigned int contextValue1;
		unsigned int contextType2;
		unsigned int contextValue2;
		unsigned int contextType3;
		unsigned int contextValue3;
		unsigned int contextType4;
		unsigned int contextValue4;
		unsigned int duck;
	}; assert_sizeof(ZoneDef, 0xC8);

	struct FullOcclusionDef
	{
		unsigned int id;
		unsigned int presetName;
		int entChannelIdx;
	}; assert_sizeof(FullOcclusionDef, 0xC);

	struct PlayerBreathStateDef
	{
		unsigned int stateType;
		const char* inhaleAlias;
		const char* exhaleAlias;
		int minBreaths;
	}; assert_sizeof(PlayerBreathStateDef, 0x20);

	struct SoundTable
	{
		unsigned int id;
		ADSRSetting* adsrSettings;
		unsigned int adsrCount;
		AmbientDef* ambientDefs;
		unsigned int ambientDefCount;
		AmbientEvent* ambientEvents;
		unsigned int ambientEventCount;
		AmbientElement* ambientElements;
		unsigned int ambientElementsCount;
		FilterDef* filters;
		unsigned int filterCount;
		MixDef* mixes;
		unsigned int mixCount;
		AdsrZoneEntry* npcADSRZones;
		unsigned int npcADSRZoneCount;
		OccludeDef* occlusionFilters;
		unsigned int occlusionFilterCount;
		AdsrZoneEntry* playerADSRZones;
		unsigned int playerADSRZoneCount;
		ReverbDef* reverbs;
		unsigned int reverbCount;
		TimescaleEntry* timeScaleSettings;
		unsigned int timeScaleSettingCount;
		ZoneDef* zones;
		unsigned int zoneCount;
		FullOcclusionDef* fullOcclusionDefs;
		unsigned int fullOcclusionDefCount;
		PlayerBreathStateDef* plrBreathStateDefs;
		unsigned int plrBreathStateDefCount;
	}; assert_sizeof(SoundTable, 0xE8);

	struct SndAliasLookup
	{
		const char* name;
	};

	struct SndCurveKey
	{
		unsigned char valueCount;
		char unknown1[7];
		std::uint64_t* values;
		unsigned int dataSize;
		unsigned int unknown14;
		std::uint8_t* data;
	}; assert_sizeof(SndCurveKey, 0x20);

	struct SndCurve
	{
		SndCurveKey* keys;
		unsigned char keyCount;
		char unknown9[7];
	}; assert_sizeof(SndCurve, 0x10);

	struct SndModifier
	{
		XHash name;
		char unknown8[0x20];
		SndCurve curve;
		std::uint64_t unknown38;
	}; assert_sizeof(SndModifier, 0x40);

	struct SndIndexEntry
	{
		unsigned short value;
		unsigned short next;
	}; assert_sizeof(SndIndexEntry, 0x4);

	struct SndAliasModifiers
	{
		char unknown0[0x10];
		SndModifier* modifier;
		unsigned char flagsBytes[8];
		float distMin;
		float distMax;
		float volMin;
		float volMax;
		float pitchMin;
		float pitchMax;
		float donutFadeEnd;
		float unknown3C;
		float unknown40[2];
		char unknown48[0x14];
		float unknown5C[2];
		char unknown64[0x8];
		float unknown6C[3];
		char unknown78[0x18];
		float unknown90;
		char unknown94[0xC];
		float unknownA0;
		float unknownA4;
		unsigned int unknownA8;
		unsigned int unknownAC;
		unsigned int unknownB0;
		unsigned short loopFadeMsec;
		unsigned short maxDurationDsec;
		unsigned char tailBytes[0x20];
	}; assert_sizeof(SndAliasModifiers, 0xD8);
	assert_offsetof(SndAliasModifiers, distMin, 0x20);
	assert_offsetof(SndAliasModifiers, loopFadeMsec, 0xB4);
	assert_offsetof(SndAliasModifiers, maxDurationDsec, 0xB6);
	assert_offsetof(SndAliasModifiers, tailBytes, 0xB8);

	struct SndAlias
	{
		std::uint64_t unknown0;
		SndAliasModifiers* modifiers;
		char unknown10[0x10];
		std::uint64_t aliasHash;
		std::uint64_t secondaryAliasHash;
		SndAsset* asset;
		std::uint64_t unknown38;
	}; assert_sizeof(SndAlias, 0x40);
	assert_offsetof(SndAlias, aliasHash, 0x20);
	assert_offsetof(SndAlias, secondaryAliasHash, 0x28);

	struct SndAliasList
	{
		SndAlias* head;
		std::uint64_t aliasHash;
		float distMin;
		float distMax;
		unsigned short count;
		unsigned short sequence;
		char unknown1C[3];
		unsigned char looping;
		char unknown20[0x10];
	}; assert_sizeof(SndAliasList, 0x30);
	assert_offsetof(SndAliasList, aliasHash, 0x08);
	assert_offsetof(SndAliasList, distMin, 0x10);
	assert_offsetof(SndAliasList, count, 0x18);
	assert_offsetof(SndAliasList, looping, 0x1F);

	struct SndBankEntry10
	{
		char unknown0[0x10];
	};

	struct SndBankEntry18
	{
		char unknown0[0x18];
	};

	struct SndBankEntry20
	{
		char unknown0[0x20];
	};

	struct SndBankEntry40
	{
		char unknown0[0x40];
	};

	struct SndBankEntryF0
	{
		char unknown0[0xF0];
	};

	struct SndBankNamedEntry
	{
		char unknown0[0x20];
		const char* name;
		char unknown28[0x28];
	}; assert_sizeof(SndBankNamedEntry, 0x50);

	struct SndBankTables
	{
		std::uint64_t unknown0;
		SndBankEntry20* unknown8;
		unsigned int unknown8Count;
		unsigned int unknown14;
		SndBankEntry20* unknown18;
		unsigned int unknown18Count;
		unsigned int unknown24;
		SndBankEntry10* unknown28;
		unsigned int unknown28Count;
		unsigned int unknown34;
		SndBankEntry18* unknown38;
		unsigned int unknown38Count;
		unsigned int unknown44;
		SndBankEntry20* unknown48;
		unsigned int unknown48Count;
		unsigned int unknown54;
		SndBankEntry18* unknown58;
		unsigned int unknown58Count;
		unsigned int unknown64;
		SndBankNamedEntry* unknown68;
		unsigned int unknown68Count;
		unsigned int unknown74;
		SndBankEntry40* unknown78;
		unsigned int unknown78Count;
		unsigned int unknown84;
		SndBankNamedEntry* unknown88;
		unsigned int unknown88Count;
		unsigned int unknown94;
		SndBankEntry20* unknown98;
		unsigned int unknown98Count;
		unsigned int unknownA4;
		SndBankEntry18* unknownA8;
		unsigned int unknownA8Count;
		unsigned int unknownB4;
		SndBankEntryF0* unknownB8;
		unsigned int unknownB8Count;
		unsigned int unknownC4;
		SndBankEntry18* unknownC8;
		unsigned int unknownC8Count;
		unsigned int unknownD4;
		SndBankEntry20* unknownD8;
		unsigned int unknownD8Count;
		unsigned int unknownE4;
	}; assert_sizeof(SndBankTables, 0xE8);

	struct SndDuck
	{
		char unknown0[0x30];
		float* unknown30;
		float* unknown38;
		float* unknown40;
		float* unknown48;
		float* unknown50;
		float* unknown58;
		std::uint8_t* unknown60;
		char unknown68[0x20];
	}; assert_sizeof(SndDuck, 0x88);

	struct SndBankEntry78
	{
		char unknown0[0x78];
	};

	struct SndBankEntry60
	{
		std::uint64_t unknown0;
		SndBankEntry78* unknown8;
		SndBankEntry78* unknown10;
		SndBankEntry78* unknown18;
		std::uint8_t* unknown20;
		char unknown28[0x14];
		unsigned char unknown8Count;
		unsigned char unknown10Count;
		unsigned char unknown18Count;
		char unknown3F[0x21];
	}; assert_sizeof(SndBankEntry60, 0x60);

	struct SndBankUnknown138
	{
		std::uint64_t unknown0;
		SndBankEntry60* entries;
		unsigned int entryCount;
		unsigned int unknown14;
	}; assert_sizeof(SndBankUnknown138, 0x18);

	struct SndBankUnknown148
	{
		std::uint64_t unknown0;
		const char* unknown8;
		std::uint64_t unknown10;
		const char* unknown18;
		char unknown20[0x70];
	}; assert_sizeof(SndBankUnknown148, 0x90);

	struct SndStreamEntryData
	{
		char unknown0[0x20];
		int dataSize;
		unsigned int unknown24;
		std::uint64_t unknown28;
		std::uint8_t* data;
		std::uint64_t unknown38;
	}; assert_sizeof(SndStreamEntryData, 0x40);

	struct SndStreamEntry
	{
		int unknown8Size;
		unsigned int unknown4;
		std::uint8_t* unknown8;
		int dataCount;
		unsigned int unknown14;
		std::uint64_t unknown18;
		SndStreamEntryData* data;
		std::uint8_t* unknown28;
		int unknown28Size;
		char unknown34[0x1C];
	}; assert_sizeof(SndStreamEntry, 0x50);

	struct SndBankEntry1C
	{
		char unknown0[0x1C];
	};

	struct SndStreamAssets
	{
		SndAssetData* assets;
		SndBankEntry1C* unknown8;
		unsigned int assetCount;
		unsigned int unknown18Count;
		unsigned int* unknown18;
		std::uint64_t unknown20;
	}; assert_sizeof(SndStreamAssets, 0x28);

	struct VHMTile
	{
		unsigned int unknown0;
		unsigned int size;
		char unknown8[8];
		SndAssetData* data;
	}; assert_sizeof(VHMTile, 0x18);

	struct VHMLayer
	{
		char unknown0[0x14];
		unsigned int unknown28Count;
		char unknown18[4];
		unsigned int tileCount;
		VHMTile* tiles;
		unsigned short* unknown28;
		unsigned short* unknown30;
	}; assert_sizeof(VHMLayer, 0x38);

	struct VHMData
	{
		XHash name;
		char unknown8[0x2C];
		unsigned int layerCount;
		VHMLayer* layers;
	}; assert_sizeof(VHMData, 0x40);

	struct ComPrimaryLight
	{
		unsigned char type;
		unsigned char canUseShadowMap;
		unsigned char needsDynamicShadows;
		unsigned char shadowPriority; // 0=normal, 1=skip (0x4DC52B6), 2=high (0x4DC534B)
		unsigned char isVolumetric; // 0x4F060F6, TODO: re-verify
		unsigned char unknown5[2];
		unsigned char unknown7;
		char unknown8[0xC];
		float intensity;
		vec3_t colorLinearSrgb;
		vec3_t dir;
		vec3_t up;
		vec3_t origin;
		float radius;
		vec2_t unknown4C;
		float bulbRadius;
		vec3_t bulbLength;
		float cosHalfFovOuter;
		float cosHalfFovInner;
		char unknown6C[0x18];
		float shadowNearPlaneBias;
		float unknown88;
		float unknown8C;
		float unknown90;
		float distanceFalloff;
		float cosHalfFovCollimation;
		float fadeStartDistance;
		float fadeLength;
		float unknownA4;
		float rotationLimit;
		float translationLimit;
		GfxLightDef* def;
		unsigned char filterStateIndex;
		unsigned char filterStateValue;
		char unknownBA[6];
	}; assert_sizeof(ComPrimaryLight, 0xC0);
	assert_offsetof(ComPrimaryLight, intensity, 0x14);
	assert_offsetof(ComPrimaryLight, cosHalfFovInner, 0x68);
	assert_offsetof(ComPrimaryLight, shadowNearPlaneBias, 0x84);
	assert_offsetof(ComPrimaryLight, distanceFalloff, 0x94);
	assert_offsetof(ComPrimaryLight, fadeStartDistance, 0x9C);
	assert_offsetof(ComPrimaryLight, rotationLimit, 0xA8);

	struct ComEntry10
	{
		char unknown0[0x10];
	};

	struct ComLightViewFrustum
	{
		unsigned char planeCount;
		unsigned char indexCount;
		unsigned char vertexCount;
		char unknown3[5];
		vec4_t* planes;
		unsigned char* indices;
		vec3_t* vertices;
	}; assert_sizeof(ComLightViewFrustum, 0x20);

	struct ComLightMeshVertex
	{
		unsigned short xyz[3]; // unorm16 in the mesh bounds
		unsigned short unknown6;
	}; assert_sizeof(ComLightMeshVertex, 0x8);

	struct ComLightMeshes
	{
		unsigned int lightCount;
		unsigned int indexCount;
		unsigned int vertexCount;
		unsigned int unknownC;
		unsigned int* frustumIndexOffsets;
		unsigned int* frustumVertexOffsets;
		unsigned short* frustumIndexCounts;
		unsigned short* frustumVertexCounts;
		Bounds* frustumBounds; // light tree cull (0x4DC70D9)
		unsigned int* volumeIndexOffsets;
		unsigned int* volumeVertexOffsets;
		unsigned short* volumeIndexCounts;
		unsigned short* volumeVertexCounts;
		Bounds* volumeBounds;
		unsigned short* indices;
		ComLightMeshVertex* vertices;
	}; assert_sizeof(ComLightMeshes, 0x70);

	struct ComWorldUnknown18
	{
		unsigned int count;
		unsigned int unknown4;
		ComEntry10* unknown8;
		unsigned short* unknown10;
	}; assert_sizeof(ComWorldUnknown18, 0x18);

	struct ComWorld
	{
		XHash name;
		char unknown8[0x28];
		SndAssetData unknown30;
		SndStreamAssets unknown40;
		unsigned int totalPrimaryLightCount;
		unsigned int primaryLightCount;
		ComPrimaryLight* primaryLights;
		ComLightViewFrustum* lightViewFrustums;
		ComLightMeshes lightMeshes;
		ComPrimaryLight* unknownF0;
		unsigned short* primaryLightIndices;
		unsigned int scriptablePrimaryLightCount;
		unsigned int firstScriptablePrimaryLight;
		unsigned int firstScriptableResidentLight;
		unsigned int unknown10C;
		unsigned int* lightTreeBits;
		char unknown118[0x10];
		unsigned int transientTableSize;
		unsigned int unknown12C;
		unsigned short* transientTable;
		ComChangeListInfo changeListInfo;
		const char* unknown148;
		ComWorldUnknown18 unknown150;
		unsigned int numUmbraGates;
		unsigned int unknown16C;
		const char** umbraGateNames;
		unsigned int umbraGateInitialStates[12];
	}; assert_sizeof(ComWorld, 0x1A8);
	assert_offsetof(ComWorld, lightMeshes, 0x80);
	assert_offsetof(ComWorld, transientTableSize, 0x128);
	assert_offsetof(ComWorld, numUmbraGates, 0x168);

	struct SndBankStreamInfo
	{
		std::uint64_t unknown0;
		const char* unknown8;
		std::uint64_t unknown10;
		unsigned int entryCount;
		unsigned int unknown1C;
		SndStreamEntry* entries;
		SndStreamAssets assets;
		std::uint64_t unknown50;
		SndCurve unknown58;
		char unknown68[0x18];
		SndCurve unknown80;
		char unknown90[0x10];
		SndCurve unknownA0;
		char unknownB0[0x18];
		SndCurve unknownC8;
		SndCurve unknownD8;
		char unknownE8[0x30];
	}; assert_sizeof(SndBankStreamInfo, 0x118);
	assert_offsetof(SndBankStreamInfo, unknownC8, 0xC8);

	struct SndBank
	{
		XHash name;
		const char* unknown8;
		const char* unknown10;
		const char* unknown18;
		unsigned int aliasCount;
		unsigned int unknown24;
		SndAliasList* alias;
		unsigned int* aliasIndex;
		SndBankTables tables;
		unsigned int duckCount;
		unsigned int unknown124;
		SndDuck* ducks;
		unsigned int unknown138Count;
		unsigned int unknown134;
		SndBankUnknown138* unknown138;
		unsigned int unknown148Count;
		unsigned int unknown144;
		SndBankUnknown148* unknown148;
		unsigned int assetCount;
		unsigned int unknown154;
		SndAsset** assets;
		std::uint64_t unknown160;
		SndBankStreamInfo* streamInfo;
		char unknown170[0x10];
	}; assert_sizeof(SndBank, 0x180);
	assert_offsetof(SndBank, duckCount, 0x120);
	assert_offsetof(SndBank, streamInfo, 0x168);

	struct SndBankTransient : SndBank
	{
	}; assert_sizeof(SndBankTransient, 0x180);

	struct TriggerDisconnectSoundData
	{
		float analogTriggerValue;
		bool enabledForFireType[6];
	};

	enum ImpactType : std::int32_t
	{
		IMPACT_TYPE_NONE = 0,
		IMPACT_TYPE_BULLET_SMALL = 1,
		IMPACT_TYPE_BULLET_MEDIUM = 2,
		IMPACT_TYPE_BULLET_LARGE = 3,
		IMPACT_TYPE_BULLET_AP = 4,
		IMPACT_TYPE_BULLET_EXPLODE = 5,
		IMPACT_TYPE_SHOTGUN = 6,
		IMPACT_TYPE_SHOTGUN_EXPLODE = 7,
		IMPACT_TYPE_KNIFE_STICK = 8,
		IMPACT_TYPE_GRENADE_BOUNCE = 9,
		IMPACT_TYPE_GRENADE_EXPLODE = 10,
		IMPACT_TYPE_GRENADE_EXPLODE_SMALL = 11,
		IMPACT_TYPE_ROCKET_EXPLODE = 12,
		IMPACT_TYPE_ROCKET_EXPLODE_SMALL = 13,
		IMPACT_TYPE_PROJECTILE_DUD = 14,
		IMPACT_TYPE_VEH_BULLET_MEDIUM = 15,
		IMPACT_TYPE_VEH_BULLET_EXPLODE = 16,
		IMPACT_TYPE_VEH_MISSILE_EXPLODE = 17,
		IMPACT_TYPE_BULLET_RICOCHET_SMALL = 18,
		IMPACT_TYPE_REGISTERED_COUNT = 33,
		IMPACT_TYPE_COUNT = 42,
	};

	enum MeleeImpactType : std::int32_t
	{
		MELEE_IMPACT_TYPE_NONE = 0x0,
		MELEE_IMPACT_TYPE_GUN_SMALL = 0x1,
		MELEE_IMPACT_TYPE_GUN_MEDIUM = 0x2,
		MELEE_IMPACT_TYPE_GUN_LARGE = 0x3,
		MELEE_IMPACT_TYPE_KNIFE = 0x4,
		MELEE_IMPACT_TYPE_SHIELD = 0x5,
		MELEE_IMPACT_TYPE_USER1 = 0x6,
		MELEE_IMPACT_TYPE_USER2 = 0x7,
		MELEE_IMPACT_TYPE_USER3 = 0x8,
		MELEE_IMPACT_TYPE_USER4 = 0x9,
		MELEE_IMPACT_TYPE_USER5 = 0xA,
		MELEE_IMPACT_TYPE_USER6 = 0xB,
		MELEE_IMPACT_TYPE_USER7 = 0xC,
		MELEE_IMPACT_TYPE_USER8 = 0xD,
		MELEE_IMPACT_TYPE_COUNT = 0xE,
	};


	struct WeaponSFXPackageSounds
	{
		const char* name;
		std::uint64_t sounds[119];
	}; assert_sizeof(WeaponSFXPackageSounds, 0x3C0);

	struct ReactiveAudioPackage;
	struct ReactiveAudioParams;

	struct WeaponSFXReactiveAudio
	{
		ReactiveAudioPackage* unknown0[14];
		ReactiveAudioPackage* unknown70[14];
	}; assert_sizeof(WeaponSFXReactiveAudio, 0xE0);

	struct WeaponSFXPackage
	{
		XHash name;
		WeaponSFXPackageSounds* sounds;
		WeaponSFXPackage* unknown10;
		WeaponSFXPackage* unknown18;
		WeaponSFXReactiveAudio* reactiveAudio;
		SndBankTransient* unknown28;
		SndBankTransient* unknown30;
		char unknown38[0x18];
		const char* unknown50;
		const char* unknown58;
		const char* unknown60;
		char unknown68[0x40];
		const char* unknownA8;
		const char* unknownB0;
		char unknownB8[0x50];
		ReactiveAudioParams* unknown108;
		ReactiveAudioParams* unknown110;
		char unknown118[0x8];
	}; assert_sizeof(WeaponSFXPackage, 0x120);

	enum GfxDecalVolumeMaterialFlags : std::uint32_t
	{
		DECAL_VOLUME_MATERIAL_FLAG_COLOR = 0x4,
		DECAL_VOLUME_MATERIAL_FLAG_NORMAL = 0x8,
		DECAL_VOLUME_MATERIAL_FLAG_EMISSIVE = 0x10,
		DECAL_VOLUME_MATERIAL_FLAG_UNK_40 = 0x40, // TODO: stock data only
		DECAL_VOLUME_MATERIAL_FLAG_UNK_400 = 0x400, // TODO: stock data only
	};

	enum GfxDecalVolumeChannel
	{
		DECAL_VOLUME_CHANNEL_COLOR_SPECULAR = 0x0,
		DECAL_VOLUME_CHANNEL_NORMAL_GLOSS = 0x1,
		DECAL_VOLUME_CHANNEL_OPACITY = 0x2,
		DECAL_VOLUME_CHANNEL_EMISSIVE = 0x3,
	};

	struct GfxDecalVolumeMaterial
	{
		XHash name;
		GfxImage* channels[6];
		char unknown38[0x18];
		unsigned short unknown50[6];
		unsigned int flags;
		vec3_t colorTint;
		float alphaDissolveParms;
		unsigned short emissiveScale;
		unsigned short unknown72;
		unsigned int packedDisplacementScaleAndBias;
		float displacementCutoffDistance;
		float displacementCutoffFalloff;
		unsigned int packedTemperatureBaseAndScale;
		unsigned char textureAtlasRowCount;
		unsigned char textureAtlasColumnCount;
		unsigned char unknown86;
		unsigned char unknown87;
	}; assert_sizeof(GfxDecalVolumeMaterial, 0x88);
	assert_offsetof(GfxDecalVolumeMaterial, flags, 0x5C);
	assert_offsetof(GfxDecalVolumeMaterial, packedDisplacementScaleAndBias, 0x74);

	struct GfxDecalVolumeMask
	{
		XHash name;
		GfxImage* blendMap;
		char unknown10[8];
	}; assert_sizeof(GfxDecalVolumeMask, 0x18);

	enum MaterialGeometryType : std::uint32_t
	{
		MTL_TYPE_DEFAULT = 0x0,
		MTL_TYPE_MODEL = 0x80000,
		MTL_TYPE_MODEL_TENSION = 0x80001,
		MTL_TYPE_MODEL_MAYHEM = 0x80002,
		MTL_TYPE_MODEL_VERTCOL = 0x80004,
		MTL_TYPE_MODEL_VERTCOL_TENSION = 0x80005,
		MTL_TYPE_MODEL_LMAP = 0x80008,
		MTL_TYPE_MODEL_LMAP_VERTCOL = 0x8000C,
		MTL_TYPE_MODEL_SELFVIS = 0x80010,
		MTL_TYPE_MODEL_VERTCOL_SELFVIS = 0x80014,
		MTL_TYPE_MODEL_LMAP_SELFVIS = 0x80018,
		MTL_TYPE_MODEL_TENSION_SELFVIS = 0x80011,
		MTL_TYPE_MODEL_SECONDUV_SELFVIS = 0x80030,
		MTL_TYPE_MODEL_SECONDUV_VERTCOL_SELFVIS = 0x80034,
		MTL_TYPE_MODEL_SUBDIV = 0x88000,
		MTL_TYPE_MODEL_SUBDIV_VERTCOL = 0x88004,
		MTL_TYPE_MODEL_SUBDIV_TENSION = 0x88001,
		MTL_TYPE_MODEL_SUBDIV_MAYHEM = 0x88002,
		MTL_TYPE_MODEL_SUBDIV_LMAP = 0x88008,
		MTL_TYPE_MODEL_SUBDIV_LMAP_VERTCOL = 0x8800C,
		MTL_TYPE_MODEL_SUBDIV_SELFVIS = 0x88010,
		MTL_TYPE_MODEL_SUBDIV_VERTCOL_SELFVIS = 0x88014,
		MTL_TYPE_MODEL_SUBDIV_TENSION_SELFVIS = 0x88011,
		MTL_TYPE_MODEL_SUBDIV_LMAP_SELFVIS = 0x88018,
		MTL_TYPE_STATIC_MODEL = 0x90000,
		MTL_TYPE_STATIC_MODEL_TENSION = 0x90001,
		MTL_TYPE_STATIC_MODEL_MAYHEM = 0x90002,
		MTL_TYPE_STATIC_MODEL_VERTCOL = 0x90004,
		MTL_TYPE_STATIC_MODEL_VERTCOL_TENSION = 0x90005,
		MTL_TYPE_STATIC_MODEL_LMAP = 0x90008,
		MTL_TYPE_STATIC_MODEL_LMAP_VERTCOL = 0x9000C,
		MTL_TYPE_STATIC_MODEL_SELFVIS = 0x90010,
		MTL_TYPE_STATIC_MODEL_VERTCOL_SELFVIS = 0x90014,
		MTL_TYPE_STATIC_MODEL_LMAP_SELFVIS = 0x90018,
		MTL_TYPE_STATIC_MODEL_TENSION_SELFVIS = 0x90011,
		MTL_TYPE_STATIC_MODEL_SECONDUV_SELFVIS = 0x90030,
		MTL_TYPE_STATIC_MODEL_SECONDUV_VERTCOL_SELFVIS = 0x90034,
		MTL_TYPE_STATIC_MODEL_SUBDIV = 0x98000,
		MTL_TYPE_STATIC_MODEL_SUBDIV_VERTCOL = 0x98004,
		MTL_TYPE_STATIC_MODEL_SUBDIV_TENSION = 0x98001,
		MTL_TYPE_STATIC_MODEL_SUBDIV_MAYHEM = 0x98002,
		MTL_TYPE_STATIC_MODEL_SUBDIV_LMAP = 0x98008,
		MTL_TYPE_STATIC_MODEL_SUBDIV_LMAP_VERTCOL = 0x9800C,
		MTL_TYPE_STATIC_MODEL_SUBDIV_SELFVIS = 0x98010,
		MTL_TYPE_STATIC_MODEL_SUBDIV_VERTCOL_SELFVIS = 0x98014,
		MTL_TYPE_STATIC_MODEL_SUBDIV_TENSION_SELFVIS = 0x98011,
		MTL_TYPE_STATIC_MODEL_SUBDIV_LMAP_SELFVIS = 0x98018,
		MTL_TYPE_SPLINED_MODEL = 0xA0000,
		MTL_TYPE_SPLINED_MODEL_TENSION = 0xA0001,
		MTL_TYPE_SPLINED_MODEL_MAYHEM = 0xA0002,
		MTL_TYPE_SPLINED_MODEL_VERTCOL = 0xA0004,
		MTL_TYPE_SPLINED_MODEL_VERTCOL_TENSION = 0xA0005,
		MTL_TYPE_SPLINED_MODEL_LMAP = 0xA0008,
		MTL_TYPE_SPLINED_MODEL_LMAP_VERTCOL = 0xA000C,
		MTL_TYPE_SPLINED_MODEL_SELFVIS = 0xA0010,
		MTL_TYPE_SPLINED_MODEL_VERTCOL_SELFVIS = 0xA0014,
		MTL_TYPE_SPLINED_MODEL_LMAP_SELFVIS = 0xA0018,
		MTL_TYPE_SPLINED_MODEL_TENSION_SELFVIS = 0xA0011,
		MTL_TYPE_SPLINED_MODEL_SECONDUV_SELFVIS = 0xA0030,
		MTL_TYPE_SPLINED_MODEL_SECONDUV_VERTCOL_SELFVIS = 0xA0034,
		MTL_TYPE_SPLINED_MODEL_SUBDIV = 0xA8000,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_VERTCOL = 0xA8004,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_TENSION = 0xA8001,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_MAYHEM = 0xA8002,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_LMAP = 0xA8008,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_LMAP_VERTCOL = 0xA800C,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_SELFVIS = 0xA8010,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_VERTCOL_SELFVIS = 0xA8014,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_TENSION_SELFVIS = 0xA8011,
		MTL_TYPE_SPLINED_MODEL_SUBDIV_LMAP_SELFVIS = 0xA8018,
		MTL_TYPE_SPLINED_STATIC_MODEL = 0xB0000,
		MTL_TYPE_SPLINED_STATIC_MODEL_TENSION = 0xB0001,
		MTL_TYPE_SPLINED_STATIC_MODEL_MAYHEM = 0xB0002,
		MTL_TYPE_SPLINED_STATIC_MODEL_VERTCOL = 0xB0004,
		MTL_TYPE_SPLINED_STATIC_MODEL_VERTCOL_TENSION = 0xB0005,
		MTL_TYPE_SPLINED_STATIC_MODEL_LMAP = 0xB0008,
		MTL_TYPE_SPLINED_STATIC_MODEL_LMAP_VERTCOL = 0xB000C,
		MTL_TYPE_SPLINED_STATIC_MODEL_SELFVIS = 0xB0010,
		MTL_TYPE_SPLINED_STATIC_MODEL_VERTCOL_SELFVIS = 0xB0014,
		MTL_TYPE_SPLINED_STATIC_MODEL_LMAP_SELFVIS = 0xB0018,
		MTL_TYPE_SPLINED_STATIC_MODEL_TENSION_SELFVIS = 0xB0011,
		MTL_TYPE_SPLINED_STATIC_MODEL_SECONDUV_SELFVIS = 0xB0030,
		MTL_TYPE_SPLINED_STATIC_MODEL_SECONDUV_VERTCOL_SELFVIS = 0xB0034,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV = 0xB8000,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_VERTCOL = 0xB8004,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_TENSION = 0xB8001,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_MAYHEM = 0xB8002,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_LMAP = 0xB8008,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_LMAP_VERTCOL = 0xB800C,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_SELFVIS = 0xB8010,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_VERTCOL_SELFVIS = 0xB8014,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_TENSION_SELFVIS = 0xB8011,
		MTL_TYPE_SPLINED_STATIC_MODEL_SUBDIV_LMAP_SELFVIS = 0xB8018,
		MTL_TYPE_GLASS = 0x100000,
		MTL_TYPE_GLASS_VERTCOL = 0x100004,
		MTL_TYPE_WORLD = 0x210000,
		MTL_TYPE_WORLD_VERTCOL = 0x210004,
		MTL_TYPE_WORLD_LAYERED = 0x210040,
		MTL_TYPE_WORLD_LAYERED_VERTCOL = 0x210044,
		MTL_TYPE_BMODEL = 0x200000,
		MTL_TYPE_BMODEL_VERTCOL = 0x200004,
		MTL_TYPE_BMODEL_LAYERED = 0x200040,
		MTL_TYPE_SUPERTERRAIN = 0x210080,
		MTL_TYPE_SUPERTERRAIN_GPUGEN = 0x210180,
		MTL_TYPE_SUPERTERRAIN_VERTEX_LAYER_MASK = 0x210880,
		MTL_TYPE_SUPERTERRAIN_GPUGEN_VERTEX_LAYER_MASK = 0x210980,
		MTL_TYPE_AVTTERRAIN = 0x210200,
		MTL_TYPE_SUPERTERRAIN_3D_VERT_POS = 0x210480,
		MTL_TYPE_EFFECT_LMAP = 0x40000C,
		MTL_TYPE_EFFECT_VERTLIT = 0x401004,
		MTL_TYPE_EFFECT_QUAD = 0x40200C,
		MTL_TYPE_EFFECT_FLARE = 0x404004,
		MTL_TYPE_INFO_CARRIER = 0x800000,
	};

	enum MaterialTechniqueType : std::uint32_t
	{
		TECHNIQUE_FIRST = 0x0,
		TECHNIQUE_DEPTH_PREPASS = 0x0,
		TECHNIQUE_DEPTH_PREPASS_VRS_1X1 = 0x1,
		TECHNIQUE_DEPTH_PREPASS_VRS_2X2 = 0x2,
		TECHNIQUE_DEPTH_PREPASS_VELRGD = 0x3,
		TECHNIQUE_DEPTH_PREPASS_VELRGD_VRS_1X1 = 0x4,
		TECHNIQUE_DEPTH_PREPASS_VELRGD_VRS_2X2 = 0x5,
		TECHNIQUE_DEPTH_PREPASS_VELSKN = 0x6,
		TECHNIQUE_DEPTH_PREPASS_VELSKN_VRS_1X1 = 0x7,
		TECHNIQUE_DEPTH_PREPASS_VELSKN_VRS_2X2 = 0x8,
		TECHNIQUE_DEPTH_PREPASS_STENCIL = 0x9,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VRS_1X1 = 0xA,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VRS_2X2 = 0xB,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VELRGD = 0xC,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VELRGD_VRS_1X1 = 0xD,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VELRGD_VRS_2X2 = 0xE,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VELSKN = 0xF,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VELSKN_VRS_1X1 = 0x10,
		TECHNIQUE_DEPTH_PREPASS_STENCIL_VELSKN_VRS_2X2 = 0x11,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID = 0x12,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VRS_1X1 = 0x13,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VRS_2X2 = 0x14,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELRGD = 0x15,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_1X1 = 0x16,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_2X2 = 0x17,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELSKN = 0x18,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_1X1 = 0x19,
		TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_2X2 = 0x1A,
		TECHNIQUE_BUILD_SHADOWMAP_DEPTH = 0x1B,
		TECHNIQUE_BUILD_SHADOWMAP_DEPTH_BACK_FACE = 0x1C,
		TECHNIQUE_BUILD_TRANS_SHADOWMAP = 0x1D,
		TECHNIQUE_EMISSIVE = 0x1E,
		TECHNIQUE_EMISSIVE_VRS_1X1 = 0x1F,
		TECHNIQUE_EMISSIVE_VRS_2X2 = 0x20,
		TECHNIQUE_EMISSIVE_DEBUG = 0x21,
		TECHNIQUE_LIT_FORWARDPLUS_BITMASK = 0x22,
		TECHNIQUE_LIT_FORWARDPLUS_BITMASK_VRS_1X1 = 0x23,
		TECHNIQUE_LIT_FORWARDPLUS_BITMASK_VRS_2X2 = 0x24,
		TECHNIQUE_LIT_FORWARDPLUS_BITMASK_DEBUG = 0x25,
		TECHNIQUE_WIREFRAME_SOLID = 0x26,
		TECHNIQUE_LAST = 0x26,
		TECHNIQUE_SUBDIV_FIRST = 0x27,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS = 0x27,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VRS_1X1 = 0x28,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VRS_2X2 = 0x29,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VELRGD = 0x2A,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VELRGD_VRS_1X1 = 0x2B,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VELRGD_VRS_2X2 = 0x2C,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VELSKN = 0x2D,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VELSKN_VRS_1X1 = 0x2E,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_VELSKN_VRS_2X2 = 0x2F,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL = 0x30,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VRS_1X1 = 0x31,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VRS_2X2 = 0x32,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VELRGD = 0x33,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VELRGD_VRS_1X1 = 0x34,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VELRGD_VRS_2X2 = 0x35,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VELSKN = 0x36,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VELSKN_VRS_1X1 = 0x37,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_STENCIL_VELSKN_VRS_2X2 = 0x38,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID = 0x39,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VRS_1X1 = 0x3A,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VRS_2X2 = 0x3B,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VELRGD = 0x3C,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_1X1 = 0x3D,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_2X2 = 0x3E,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VELSKN = 0x3F,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_1X1 = 0x40,
		TECHNIQUE_SUBDIV_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_2X2 = 0x41,
		TECHNIQUE_SUBDIV_BUILD_SHADOWMAP_DEPTH = 0x42,
		TECHNIQUE_SUBDIV_BUILD_SHADOWMAP_DEPTH_BACK_FACE = 0x43,
		TECHNIQUE_SUBDIV_BUILD_TRANS_SHADOWMAP = 0x44,
		TECHNIQUE_SUBDIV_EMISSIVE = 0x45,
		TECHNIQUE_SUBDIV_EMISSIVE_VRS_1X1 = 0x46,
		TECHNIQUE_SUBDIV_EMISSIVE_VRS_2X2 = 0x47,
		TECHNIQUE_SUBDIV_EMISSIVE_DEBUG = 0x48,
		TECHNIQUE_SUBDIV_LIT_FORWARDPLUS_BITMASK = 0x49,
		TECHNIQUE_SUBDIV_LIT_FORWARDPLUS_BITMASK_VRS_1X1 = 0x4A,
		TECHNIQUE_SUBDIV_LIT_FORWARDPLUS_BITMASK_VRS_2X2 = 0x4B,
		TECHNIQUE_SUBDIV_LIT_FORWARDPLUS_BITMASK_DEBUG = 0x4C,
		TECHNIQUE_SUBDIV_WIREFRAME_SOLID = 0x4D,
		TECHNIQUE_SUBDIV_LAST = 0x4D,
		TECHNIQUE_SUBDIV_PATCH_FIRST = 0x4E,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS = 0x4E,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VRS_1X1 = 0x4F,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VRS_2X2 = 0x50,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VELRGD = 0x51,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VELRGD_VRS_1X1 = 0x52,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VELRGD_VRS_2X2 = 0x53,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VELSKN = 0x54,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VELSKN_VRS_1X1 = 0x55,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_VELSKN_VRS_2X2 = 0x56,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL = 0x57,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VRS_1X1 = 0x58,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VRS_2X2 = 0x59,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VELRGD = 0x5A,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VELRGD_VRS_1X1 = 0x5B,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VELRGD_VRS_2X2 = 0x5C,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VELSKN = 0x5D,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VELSKN_VRS_1X1 = 0x5E,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_STENCIL_VELSKN_VRS_2X2 = 0x5F,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID = 0x60,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VRS_1X1 = 0x61,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VRS_2X2 = 0x62,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VELRGD = 0x63,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_1X1 = 0x64,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_2X2 = 0x65,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VELSKN = 0x66,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_1X1 = 0x67,
		TECHNIQUE_SUBDIV_PATCH_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_2X2 = 0x68,
		TECHNIQUE_SUBDIV_PATCH_BUILD_SHADOWMAP_DEPTH = 0x69,
		TECHNIQUE_SUBDIV_PATCH_BUILD_SHADOWMAP_DEPTH_BACK_FACE = 0x6A,
		TECHNIQUE_SUBDIV_PATCH_BUILD_TRANS_SHADOWMAP = 0x6B,
		TECHNIQUE_SUBDIV_PATCH_EMISSIVE = 0x6C,
		TECHNIQUE_SUBDIV_PATCH_EMISSIVE_VRS_1X1 = 0x6D,
		TECHNIQUE_SUBDIV_PATCH_EMISSIVE_VRS_2X2 = 0x6E,
		TECHNIQUE_SUBDIV_PATCH_EMISSIVE_DEBUG = 0x6F,
		TECHNIQUE_SUBDIV_PATCH_LIT_FORWARDPLUS_BITMASK = 0x70,
		TECHNIQUE_SUBDIV_PATCH_LIT_FORWARDPLUS_BITMASK_VRS_1X1 = 0x71,
		TECHNIQUE_SUBDIV_PATCH_LIT_FORWARDPLUS_BITMASK_VRS_2X2 = 0x72,
		TECHNIQUE_SUBDIV_PATCH_LIT_FORWARDPLUS_BITMASK_DEBUG = 0x73,
		TECHNIQUE_SUBDIV_PATCH_WIREFRAME_SOLID = 0x74,
		TECHNIQUE_SUBDIV_PATCH_LAST = 0x74,
		TECHNIQUE_WORLDTESS_FIRST = 0x75,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS = 0x75,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VRS_1X1 = 0x76,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VRS_2X2 = 0x77,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VELRGD = 0x78,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VELRGD_VRS_1X1 = 0x79,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VELRGD_VRS_2X2 = 0x7A,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VELSKN = 0x7B,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VELSKN_VRS_1X1 = 0x7C,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_VELSKN_VRS_2X2 = 0x7D,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL = 0x7E,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VRS_1X1 = 0x7F,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VRS_2X2 = 0x80,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VELRGD = 0x81,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VELRGD_VRS_1X1 = 0x82,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VELRGD_VRS_2X2 = 0x83,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VELSKN = 0x84,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VELSKN_VRS_1X1 = 0x85,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_STENCIL_VELSKN_VRS_2X2 = 0x86,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID = 0x87,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VRS_1X1 = 0x88,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VRS_2X2 = 0x89,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VELRGD = 0x8A,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_1X1 = 0x8B,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_2X2 = 0x8C,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VELSKN = 0x8D,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_1X1 = 0x8E,
		TECHNIQUE_WORLDTESS_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_2X2 = 0x8F,
		TECHNIQUE_WORLDTESS_BUILD_SHADOWMAP_DEPTH = 0x90,
		TECHNIQUE_WORLDTESS_BUILD_SHADOWMAP_DEPTH_BACK_FACE = 0x91,
		TECHNIQUE_WORLDTESS_BUILD_TRANS_SHADOWMAP = 0x92,
		TECHNIQUE_WORLDTESS_EMISSIVE = 0x93,
		TECHNIQUE_WORLDTESS_EMISSIVE_VRS_1X1 = 0x94,
		TECHNIQUE_WORLDTESS_EMISSIVE_VRS_2X2 = 0x95,
		TECHNIQUE_WORLDTESS_EMISSIVE_DEBUG = 0x96,
		TECHNIQUE_WORLDTESS_LIT_FORWARDPLUS_BITMASK = 0x97,
		TECHNIQUE_WORLDTESS_LIT_FORWARDPLUS_BITMASK_VRS_1X1 = 0x98,
		TECHNIQUE_WORLDTESS_LIT_FORWARDPLUS_BITMASK_VRS_2X2 = 0x99,
		TECHNIQUE_WORLDTESS_LIT_FORWARDPLUS_BITMASK_DEBUG = 0x9A,
		TECHNIQUE_WORLDTESS_WIREFRAME_SOLID = 0x9B,
		TECHNIQUE_WORLDTESS_LAST = 0x9B,
		TECHNIQUE_TERRAIN_TESS_FIRST = 0x9C,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS = 0x9C,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VRS_1X1 = 0x9D,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VRS_2X2 = 0x9E,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VELRGD = 0x9F,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VELRGD_VRS_1X1 = 0xA0,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VELRGD_VRS_2X2 = 0xA1,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VELSKN = 0xA2,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VELSKN_VRS_1X1 = 0xA3,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_VELSKN_VRS_2X2 = 0xA4,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL = 0xA5,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VRS_1X1 = 0xA6,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VRS_2X2 = 0xA7,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VELRGD = 0xA8,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VELRGD_VRS_1X1 = 0xA9,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VELRGD_VRS_2X2 = 0xAA,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VELSKN = 0xAB,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VELSKN_VRS_1X1 = 0xAC,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_STENCIL_VELSKN_VRS_2X2 = 0xAD,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID = 0xAE,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VRS_1X1 = 0xAF,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VRS_2X2 = 0xB0,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VELRGD = 0xB1,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_1X1 = 0xB2,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VELRGD_VRS_2X2 = 0xB3,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VELSKN = 0xB4,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VELSKN_VRS_1X1 = 0xB5,
		TECHNIQUE_TERRAIN_TESS_DEPTH_PREPASS_OBJECTID_VELSKN_BITMASK_VRS_2X2 = 0xB6,
		TECHNIQUE_TERRAIN_TESS_BUILD_SHADOWMAP_DEPTH = 0xB7,
		TECHNIQUE_TERRAIN_TESS_BUILD_SHADOWMAP_DEPTH_BACK_FACE = 0xB8,
		TECHNIQUE_TERRAIN_TESS_BUILD_TRANS_SHADOWMAP = 0xB9,
		TECHNIQUE_TERRAIN_TESS_EMISSIVE = 0xBA,
		TECHNIQUE_TERRAIN_TESS_EMISSIVE_VRS_1X1 = 0xBB,
		TECHNIQUE_TERRAIN_TESS_EMISSIVE_VRS_2X2 = 0xBC,
		TECHNIQUE_TERRAIN_TESS_EMISSIVE_DEBUG = 0xBD,
		TECHNIQUE_TERRAIN_TESS_LIT_FORWARDPLUS_BITMASK = 0xBE,
		TECHNIQUE_TERRAIN_TESS_LIT_FORWARDPLUS_BITMASK_VRS_1X1 = 0xBF,
		TECHNIQUE_TERRAIN_TESS_LIT_FORWARDPLUS_BITMASK_VRS_2X2 = 0xC0,
		TECHNIQUE_TERRAIN_TESS_LIT_FORWARDPLUS_BITMASK_DEBUG = 0xC1,
		TECHNIQUE_TERRAIN_TESS_WIREFRAME_SOLID = 0xC2,
		TECHNIQUE_TERRAIN_TESS_LAST = 0xC2,
		TECHNIQUE_COUNT = 0xC3,
		TECHNIQUE_NONE = 0xC4,
		TECHNIQUE_PREPASS_BEGIN = 0x0,
		TECHNIQUE_PREPASS_END = 0x1A,
		TECHNIQUE_EMISSIVE_BEGIN = 0x1E,
		TECHNIQUE_EMISSIVE_END = 0x21,
		TECHNIQUE_LIT_BEGIN = 0x22,
		TECHNIQUE_LIT_END = 0x26,
		TECHNIQUE_LIT = 0x22,
		TECHNIQUE_DEFAULT = 0x1E,
	};

	struct Packed128
	{
		unsigned __int64 p0;
		unsigned __int64 p1;
	};

	struct GfxShaderLoadDef
	{
		char* program;
		unsigned int programSize;
	}; assert_sizeof(GfxShaderLoadDef, 0x10);

	struct MaterialShaderProgram
	{
		void* shader;
		GfxShaderLoadDef loadDef;
		char unknown18[0x18];
	}; assert_sizeof(MaterialShaderProgram, 0x30);

	struct MaterialLibShader
	{
		XHash name;
		char unknown8[0x48];
	}; assert_sizeof(MaterialLibShader, 0x50);

	struct ComputeShader
	{
		XHash name;
		char unknown8[0x28];
	}; assert_sizeof(ComputeShader, 0x30);

	struct MaterialVertexShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialVertexShader, 0x40);

	struct MaterialHullShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialHullShader, 0x40);

	struct MaterialDomainShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialDomainShader, 0x40);

	struct MaterialPixelShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialPixelShader, 0x40);

	enum MaterialArgumentType : std::uint8_t
	{
		MTL_ARG_CODE_CONST = 0x0,
		MTL_ARG_CODE_TEXTURE = 0x1,
		MTL_ARG_CODE_PERSISTENT_TEXTURE = 0x2,
		MTL_ARG_CODE_BUFFER = 0x3,
		MTL_ARG_CODE_PERSISTENT_BUFFER = 0x4,
		MTL_ARG_MATERIAL_TEXTURE = 0x5,
		MTL_ARG_CODE_RWTEXTURE = 0x6,
		MTL_ARG_CODE_RWBUFFER = 0x7,
		MTL_ARG_CODE_CBUFFER = 0x8,
		MTL_ARG_MATERIAL_CONST = 0x9,
		MTL_ARG_COUNT = 0xA,
	};

	enum MaterialShaderStageFlags : std::uint8_t
	{
		MTL_SHADER_STAGE_VS = 0x2,
		MTL_SHADER_STAGE_PS = 0x10,
	};

	enum ShaderCodeConstants : std::uint16_t
	{
		CONST_SRC_CODE_CAMERA_POSITION = 0x0,
		CONST_SRC_CODE_CAMERA_OFFSET = 0x1,
		CONST_SRC_CODE_GAME_TIME = 0x2,
		CONST_SRC_CODE_RENDER_TARGET_SIZE = 0x4,
		CONST_SRC_CODE_RESOLUTION_SCALE = 0x67,
		CONST_SRC_CODE_VIEW_PROJECTION_MATRIX = 0xA4,
	};

	enum ShaderCodeBuffers : std::uint16_t
	{
		BUFFER_SRC_CODE_LIGHTMAP_PACKING = 0x28,
		BUFFER_SRC_CODE_SCREEN_TILES = 0x2C,
		BUFFER_SRC_CODE_WORLD_SURFACE_DATA = 0x2D,
	};

	struct MaterialShaderArgument
	{
		MaterialArgumentType type;
		unsigned char shader;
		unsigned short dest;
		unsigned short index;
		unsigned short unknown6;
	}; assert_sizeof(MaterialShaderArgument, 0x8);

	struct MaterialRenderTargetFormat
	{
		unsigned char dsFormat;
		unsigned char colorRtFormats[4];
	}; assert_sizeof(MaterialRenderTargetFormat, 0x5);

	enum GfxRasterizerBits : std::uint8_t
	{
		GFX_RASTERIZER_CULL_NONE = 0x0,
		GFX_RASTERIZER_CULL_BACK = 0x1,
		GFX_RASTERIZER_CULL_FRONT = 0x2,
		GFX_RASTERIZER_CULL_MASK = 0x3,
	};

	struct GfxStateBits
	{
		unsigned __int64 depthStencilRasterizerBits;
		unsigned __int64 blendBits;
	}; assert_sizeof(GfxStateBits, 0x10);

	struct MaterialInputLayout
	{
		unsigned char elementCount;
		unsigned char elements[9];
	}; assert_sizeof(MaterialInputLayout, 0xA);

	enum MaterialConstantLayout : std::uint8_t
	{
		MTL_CONSTANT_LAYOUT_NONE = 0x0,
		MTL_CONSTANT_LAYOUT_SMODEL = 0x1,
		MTL_CONSTANT_LAYOUT_SMODEL_LIT_PROBE = 0x2,
		MTL_CONSTANT_LAYOUT_SMODEL_LIT_LMAP = 0x3,
		MTL_CONSTANT_LAYOUT_SMODEL_SUBDIV = 0x4,
		MTL_CONSTANT_LAYOUT_SMODEL_SUBDIV_LIT_PROBE = 0x5,
		MTL_CONSTANT_LAYOUT_SMODEL_SUBDIV_LIT_LMAP = 0x6,
		MTL_CONSTANT_LAYOUT_SMODEL_SUBDIV_PATCH = 0x7,
		MTL_CONSTANT_LAYOUT_SMODEL_SUBDIV_PATCH_LIT_PROBE = 0x8,
		MTL_CONSTANT_LAYOUT_SMODEL_SUBDIV_PATCH_LIT_LMAP = 0x9,
		MTL_CONSTANT_LAYOUT_XMODEL = 0xA,
		MTL_CONSTANT_LAYOUT_XMODEL_VEL = 0xB,
		MTL_CONSTANT_LAYOUT_XMODEL_VEL_SKIN = 0xC,
		MTL_CONSTANT_LAYOUT_XMODEL_LIT_PROBE = 0xD,
		MTL_CONSTANT_LAYOUT_XMODEL_LIT_LMAP = 0xE,
		MTL_CONSTANT_LAYOUT_XMODEL_LIT_PROBE_OBJ = 0xF,
		MTL_CONSTANT_LAYOUT_XMODEL_LIT_LMAP_OBJ = 0x10,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV = 0x11,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_VEL = 0x12,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_VEL_SKIN = 0x13,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_LIT_PROBE = 0x14,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_LIT_LMAP = 0x15,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_LIT_PROBE_OBJ = 0x16,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_LIT_LMAP_OBJ = 0x17,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_PATCH = 0x18,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_PATCH_VEL = 0x19,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_PATCH_VEL_SKIN = 0x1A,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_PATCH_LIT_PROBE = 0x1B,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_PATCH_LIT_LMAP = 0x1C,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_PATCH_LIT_PROBE_OBJ = 0x1D,
		MTL_CONSTANT_LAYOUT_XMODEL_SUBDIV_PATCH_LIT_LMAP_OBJ = 0x1E,
		MTL_CONSTANT_LAYOUT_GLASS = 0x1F,
		MTL_CONSTANT_LAYOUT_WORLD = 0x20,
		MTL_CONSTANT_LAYOUT_WORLD_AUX = 0x21,
		MTL_CONSTANT_LAYOUT_WORLD_AUX_QUERY = 0x22,
		MTL_CONSTANT_LAYOUT_WORLD_LIT_LMAP = 0x23,
		MTL_CONSTANT_LAYOUT_WORLD_TESS = 0x24,
		MTL_CONSTANT_LAYOUT_WORLD_TESS_QUERY = 0x25,
		MTL_CONSTANT_LAYOUT_WORLD_TESS_LIT_LMAP = 0x26,
		MTL_CONSTANT_LAYOUT_BMODEL = 0x27,
		MTL_CONSTANT_LAYOUT_BMODEL_AUX = 0x28,
		MTL_CONSTANT_LAYOUT_BMODEL_AUX_QUERY = 0x29,
		MTL_CONSTANT_LAYOUT_BMODEL_VEL = 0x2A,
		MTL_CONSTANT_LAYOUT_BMODEL_LIT_LMAP = 0x2B,
		MTL_CONSTANT_LAYOUT_BMODEL_TESS = 0x2C,
		MTL_CONSTANT_LAYOUT_BMODEL_TESS_QUERY = 0x2D,
		MTL_CONSTANT_LAYOUT_BMODEL_TESS_VEL = 0x2E,
		MTL_CONSTANT_LAYOUT_BMODEL_TESS_LIT_LMAP = 0x2F,
	};

	struct MaterialTechnique
	{
		XHash name;
		char unknown8[7];
		unsigned char pipelineStateInputLayoutCount;
		std::uint64_t unknown10;
		Packed128* pipelineStates;
		char unknown20[0x20];
		MaterialInputLayout* inputLayout;
		MaterialVertexShader* vertexShader;
		MaterialHullShader* hullShader;
		MaterialDomainShader* domainShader;
		MaterialPixelShader* pixelShader;
		char unknown68[5];
		unsigned char argCount;
		char unknown6E[7];
		unsigned char renderTargetFormatCount;
		char unknown76[2];
		MaterialRenderTargetFormat* renderTargetFormats;
		char unknown80[8];
		unsigned int unknown88; // bit 0: backface cull (0=two-sided)
		char unknown8C[0xC];
		MaterialShaderArgument* args;
	}; assert_sizeof(MaterialTechnique, 0xA0);
	assert_offsetof(MaterialTechnique, argCount, 0x6D);
	assert_offsetof(MaterialTechnique, renderTargetFormatCount, 0x75);

	struct TechniqueMask
	{
		unsigned __int64 mask[2];
	};

	enum MaterialTechniqueSetFlags : std::uint64_t
	{
		TECHSET_FLAG_WIND = 0x2,
		TECHSET_FLAG_ALPHA_TEST = 0x20,
	};

	struct MaterialTechniqueSet
	{
		XHash name;
		std::uint64_t unknown8;
		std::uint64_t unknown10;
		TechniqueMask techniqueMask;
		MaterialTechnique** maskedTechniques;
	}; assert_sizeof(MaterialTechniqueSet, 0x30);

	struct MaterialTextureDef
	{
		unsigned char index;
		GfxImage* image;
	}; assert_sizeof(MaterialTextureDef, 0x10);

	struct MaterialConstantDef
	{
		unsigned char index;
		vec4_t literal;
	}; assert_sizeof(MaterialConstantDef, 0x14);

	struct GfxConstantBuffer
	{
		char __pad0[0x38];
	};

	struct MaterialConstantBufferDef
	{
		unsigned int vsDataSize;
		unsigned int hsDataSize;
		unsigned int dsDataSize;
		unsigned int psDataSize;
		char* vsData;
		char* hsData;
		char* dsData;
		char* psData;
		GfxConstantBuffer vsConstantBuffer;
		GfxConstantBuffer hsConstantBuffer;
		GfxConstantBuffer dsConstantBuffer;
		GfxConstantBuffer psConstantBuffer;
	}; assert_sizeof(MaterialConstantBufferDef, 0x110);

	enum MaterialConstantIndex : std::uint8_t
	{
		MATERIAL_CONSTANT_LAYER_FLAGS = 0x0,
		MATERIAL_CONSTANT_LAYER_RANGES = 4,
		MATERIAL_CONSTANT_LAYER_EMISSIVE = 8,
		MATERIAL_CONSTANT_SPRITE_BLEND_PARMS = 0x9,
		MATERIAL_CONSTANT_LAYER_COLOR = 12,
		MATERIAL_CONSTANT_LAYER_GLOSS = 16,
		MATERIAL_CONSTANT_TRANSMISSION_TINT = 18,
		MATERIAL_CONSTANT_SPRITE_BLEND_TINT = 0x12,
		MATERIAL_CONSTANT_FROST = 27,
		MATERIAL_CONSTANT_LAYER_COUNT = 28,
		MATERIAL_CONSTANT_FLAG_PARMS = 31,
		MATERIAL_CONSTANT_FLAG_WAVE_0 = 32,
		MATERIAL_CONSTANT_FLAG_WAVE_1 = 33,
		MATERIAL_CONSTANT_FLAG_WAVE_2 = 34,
		MATERIAL_CONSTANT_FLAG_UNKNOWN35 = 35,
		MATERIAL_CONSTANT_EFFECT_COLOR_TINT = 36,
		MATERIAL_CONSTANT_UV_ANIM = 0x3F,
		MATERIAL_CONSTANT_SKY = 0x4F,
		MATERIAL_CONSTANT_ATLAS_SIZE = 0x5E,
		MATERIAL_CONSTANT_ATLAS_INDEXING = 0x5F,
		MATERIAL_CONSTANT_MODEL_EFFECT_PARMS = 0x72,
		MATERIAL_CONSTANT_DISTORTION_SCALE = 0x7F,
		MATERIAL_CONSTANT_2D_COLOR_TINT = 126,
		MATERIAL_CONSTANT_OCEAN_SCROLL_NORMAL_0 = 0xE0, // TODO: id not proven
		MATERIAL_CONSTANT_OCEAN_SCROLL_NORMAL_1 = 0xE1, // TODO: id not proven
		MATERIAL_CONSTANT_FALLOFF_PARMS = 0xE2, // TODO: id not proven
		MATERIAL_CONSTANT_FALLOFF_BEGIN_COLOR = 0xE3, // TODO: id not proven
		MATERIAL_CONSTANT_FALLOFF_END_COLOR = 0xE4, // TODO: id not proven
		MATERIAL_CONSTANT_FEATHER_PARMS = 0xE5, // TODO: id not proven
		MATERIAL_CONSTANT_EYE_OFFSET_PARMS = 0xE6, // TODO: id not proven
	};

	enum MaterialTechniqueSetFeature : std::uint64_t // first hex token after the alpha token of the name
	{
		TECHSET_FEATURE_WIND = 0x10,
	};

	enum CameraRegion : std::uint8_t
	{
		CAMERA_REGION_LIT_OPAQUE = 0,
		CAMERA_REGION_LIT_OPAQUE_SSS = 1, // TODO: name not proven
		CAMERA_REGION_LIT_DECAL = 2,
		CAMERA_REGION_LIT_TRANS = 3,
		CAMERA_REGION_EMISSIVE = 4,
	};

	enum SurfaceFlags : std::uint32_t
	{
		SURFACE_FLAG_SKY = 0x4,
		SURFACE_FLAG_LADDER = 0x8,
		SURFACE_FLAG_NOIMPACT = 0x10,
		SURFACE_FLAG_NODRAW = 0x80,
		SURFACE_FLAG_NOPENETRATE = 0x100,
		SURFACE_FLAG_STAIRS = 0x200,
	};

	enum MaterialTextureIndex : std::uint8_t
	{
		MATERIAL_TEXTURE_LAYER_COLOR = 0,
		MATERIAL_TEXTURE_LAYER_NORMAL = 4,
		MATERIAL_TEXTURE_LAYER_EMISSIVE = 8,
		MATERIAL_TEXTURE_LAYER_MASK = 12,
		MATERIAL_TEXTURE_LAYER_HEIGHT = 16,
		MATERIAL_TEXTURE_LAYER_TINT_MASK = 30,
		MATERIAL_TEXTURE_LAYER_ALPHA = 34,
		MATERIAL_TEXTURE_LAYER_UNKNOWN38 = 38,
		MATERIAL_TEXTURE_UNKNOWN50 = 50,
		MATERIAL_TEXTURE_SKY = 70,
		MATERIAL_TEXTURE_SKY_THERMAL = 71,
		MATERIAL_TEXTURE_PROXY_UNKNOWN79 = 79,
		MATERIAL_TEXTURE_PROXY_UNKNOWN80 = 80,
		MATERIAL_TEXTURE_PROXY_UNKNOWN81 = 81,
		MATERIAL_TEXTURE_PROXY_SPECULAR = 82,
		MATERIAL_TEXTURE_PROXY_UNKNOWN83 = 83,
		MATERIAL_TEXTURE_PROXY_UNKNOWN84 = 84,
	};

	enum MaterialLayerFlags : std::uint32_t
	{
		MATERIAL_LAYER_COLOR_BLEND_MULTIPLY = 0x1,
		MATERIAL_LAYER_COLOR_BLEND_OVERLAY = 0x2,
		MATERIAL_LAYER_COLOR_BLEND_NONE = 0x3,
		MATERIAL_LAYER_NORMAL_BLEND_ADD_COMBINE_GLOSS = 0x4,
		MATERIAL_LAYER_NORMAL_BLEND_ADD = 0x8,
		MATERIAL_LAYER_NORMAL_BLEND_NONE = 0xC,
		MATERIAL_LAYER_BLEND_MODES = 0xF,
		MATERIAL_LAYER_HAS_COLOR = 0x10,
		MATERIAL_LAYER_HAS_NORMAL = 0x20,
		MATERIAL_LAYER_HAS_EMISSIVE = 0x40,
		MATERIAL_LAYER_HAS_MASK = 0x80,
		MATERIAL_LAYER_HAS_HEIGHT = 0x100,
		MATERIAL_LAYER_HAS_TINT_MASK = 0x200,
		MATERIAL_LAYER_HAS_ALPHA = 0x400,
		MATERIAL_LAYER_ACTIVE = 0x00100800,
		MATERIAL_LAYER_BLEND_NORMAL = 0x200000,
		MATERIAL_LAYER_BLEND_OCCLUSION = 0x400000,
		MATERIAL_LAYER_BLEND_GLOSS = 0x800000,
		MATERIAL_LAYER_HAS_UNKNOWN38 = 0x2000,
		MATERIAL_LAYER_USE_SECONDARY_UV = 0x40000,
		MATERIAL_LAYER_ALPHA_TEST = 0x80000,
	};

	struct MaterialLayerFlagsConstant
	{
		unsigned int flags;
		unsigned int unknown4;
		unsigned int uvScale; // R11G11B10F
		unsigned int unknownC;
	}; assert_sizeof(MaterialLayerFlagsConstant, 0x10);

	struct MaterialLayerRangesConstant
	{
		unsigned short unknown0;
		unsigned short unknown2;
		unsigned char glossScale;
		unsigned char glossOffset;
		unsigned char normalScale;
		unsigned char unknown7;
		unsigned short unknown8;
		unsigned short unknownA;
		unsigned int revealSharpness; // R11G11B10F
	}; assert_sizeof(MaterialLayerRangesConstant, 0x10);

	struct MaterialLayerEmissiveConstant
	{
		unsigned char tint[3];
		unsigned char unknown3;
		unsigned int color; // R11G11B10F
		unsigned int unknown8;
		unsigned int unknownC;
	}; assert_sizeof(MaterialLayerEmissiveConstant, 0x10);

	struct MaterialLayerColorConstant
	{
		unsigned char tint[3];
		unsigned char unknown3;
		unsigned char averageColor[3];
		unsigned char unknown7;
		unsigned short unknown8[4];
	}; assert_sizeof(MaterialLayerColorConstant, 0x10);

	struct MaterialLayerGlossConstant
	{
		unsigned short unknown0;
		unsigned short averageGloss;
		unsigned int unknown4[2];
		unsigned short unknownC[2];
	}; assert_sizeof(MaterialLayerGlossConstant, 0x10);

	enum MaterialLayerCountFlags : unsigned int
	{
		MATERIAL_LAYER_COUNT_USE_BLEND_MAP = 0x2,
	};

	struct MaterialLayerCountConstant
	{
		unsigned int layerCount;
		unsigned int flags;
		unsigned int unknown8[2];
	}; assert_sizeof(MaterialLayerCountConstant, 0x10);

	enum MaterialUnknown10 : std::uint32_t
	{
		MATERIAL_UNKNOWN10_DECAL_VOLUME = 0x800000,
	};

	struct Material
	{
		XHash name;
		unsigned int contents;
		unsigned int surfaceFlags;
		MaterialUnknown10 unknown10;
		unsigned char cameraRegion;
		unsigned char sortKey;
		unsigned char unknown16;
		unsigned char unknown17;
		unsigned char textureCount;
		unsigned char constantCount;
		unsigned char unknown1A;
		unsigned char textureAtlasRowCount;
		unsigned char textureAtlasColumnCount;
		char unknown1D[0xB];
		union
		{
			MaterialTechniqueSet* techniqueSet;
			GfxDecalVolumeMaterial* decalVolumeMaterial;
		};
		MaterialTextureDef* textureTable;
		MaterialConstantDef* constantTable;
		char unknown40[0x18];
		unsigned int unknown58;
		unsigned int unknown5C;
	}; assert_sizeof(Material, 0x60);
	assert_offsetof(Material, sortKey, 0x15);
	assert_offsetof(Material, textureAtlasColumnCount, 0x1C);
	assert_offsetof(Material, textureTable, 0x30);
	assert_offsetof(Material, unknown58, 0x58);

	struct GfxPlacement
	{
		vec4_t quat;
		vec3_t origin;
	}; assert_sizeof(GfxPlacement, 0x1C);

	struct StVertexData0
	{
		char* data;
		char __pad0[0x20];
	}; assert_sizeof(StVertexData0, 0x28);

	struct StMeshLayerMaskData
	{
		char* data;
		GfxWrappedBuffer buffer;
	}; assert_sizeof(StMeshLayerMaskData, 0x48);

	enum StMeshFlags : std::uint8_t
	{
		ST_MESH_CLIPPED_OUT = 0x1,
		ST_MESH_RENDERABLE = 0x2,
		ST_MESH_GPU_GENERATE = 0x4,
		ST_MESH_VERT_POS_3D = 0x8,
		ST_MESH_LAYER_MASK = 0x10,
	};

	struct StMesh
	{
		StVertexData0 vd0;
		StMeshLayerMaskData layerMask;
		char __pad0[0x20];
		unsigned short* indices;
		StreamKey* streamKey;
		char __pad1[0x80];
		unsigned short vertexCount;
		unsigned short triCount;
		unsigned short cutoutTriCount;
		unsigned char flags;
	}; assert_sizeof(StMesh, 0x128);
	assert_offsetof(StMesh, indices, 0x90);
	assert_offsetof(StMesh, vertexCount, 0x120);

	struct StTerrainNode
	{
		StMesh mesh;
		Bounds wldBounds;
		vec2_t compressBase;
		vec2_t compressScale;
		unsigned int layerMask;
		unsigned short xIndex;
		unsigned short yIndex;
	}; assert_sizeof(StTerrainNode, 0x158);

	struct StTerrainGridLevel
	{
		unsigned int width;
		unsigned int height;
		StTerrainNode* nodes;
	}; assert_sizeof(StTerrainGridLevel, 0x10);

	struct StTerrainGrid
	{
		unsigned int numLevels;
		StTerrainGridLevel* levels;
	}; assert_sizeof(StTerrainGrid, 0x10);

	struct TerrainLayerDataCode
	{
		vec4_t textureTransform[2];
		unsigned int flags;
		unsigned int alphaLayer;
		vec2_t textureScale;
		vec2_t detailScale;
		vec3_t colorTint;
		float alphaRevealSoftEdge;
		float detailScaleHeight;
		unsigned int normalMapPackedScaleBias;
		unsigned int albedoMapPackedScaleBias;
		unsigned int colorSampler;
		unsigned int colorMap;
		unsigned int tintMask;
		unsigned int normalSampler;
		unsigned int normalMap;
		unsigned int revealSampler;
		unsigned int revealMap;
		unsigned int emissiveMap;
		unsigned int transmittanceMap;
		unsigned int thicknessMap;
		unsigned int displacementMap;
		float displacementScale;
		float grassHeight;
		float grassHeightVariance;
		float grassWidth;
		float grassWidthVariance;
		float grassTilt;
		float grassTiltVariance;
		float grassBend;
	}; assert_sizeof(TerrainLayerDataCode, 0xA0);

	struct StTerrainMaterialLayer
	{
		Material* material;
		unsigned short* materialTextureIdxs;
		vec4_t stFromXYZ[2];
		float himipRadiusInvSq;
		int layer;
		int decalSort;
		bool dynamicUvs;
		TerrainLayerDataCode layerData;
	}; assert_sizeof(StTerrainMaterialLayer, 0xE0);

	struct StTerrainDisplacementScale
	{
		unsigned int mask;
		float scale;
	};

	struct StTerrainClutterLayer
	{
		unsigned int sampleOffset;
		unsigned int bitmaskOffset;
		unsigned int tileCount[2];
		vec2_t tileSizeUV;
		vec2_t layerSize;
		vec3_t angleMin;
		vec3_t angleMax;
		vec2_t zOffsetMinMax;
		vec2_t scaleMinMax;
		unsigned int maxInstanceCount;
		unsigned int tileInstanceCountOffset;
		unsigned int useSurfaceNormal;
	}; assert_sizeof(StTerrainClutterLayer, 0x54);

	struct StClutterSampleBitmask
	{
		StreamKey* streamKey;
		unsigned int wordCount;
		unsigned int* bitmask;
		GfxWrappedBuffer bitmaskBuffer;
		GfxWrappedBuffer relocatedBitmaskBuffer;
	}; assert_sizeof(StClutterSampleBitmask, 0x98);

	struct StDiskTerrainSurface
	{
		unsigned int highLODIndexCount;
		unsigned short* highLODIndices;
		char __pad0[0x20];
		StTerrainGrid grid;
		GfxPlacement objToWld;
		Bounds wldBounds;
		unsigned int layerCount;
		unsigned int surfaceMapSetIndex;
		unsigned int surfaceMapXCount;
		unsigned int surfaceMapYCount;
		unsigned int tileVertXCount;
		vec2_t surfaceMapOrigin;
		float surfaceMapWorldSize;
		float heightOffset;
		float heightScale;
		float halfWldSize;
		unsigned int layerMaterialsCount;
		StTerrainMaterialLayer* layerMaterials;
		unsigned int layerDisplacementMask;
		unsigned int displacementScalesCount;
		StTerrainDisplacementScale* displacementScales;
		unsigned int clutterLayerCount;
		StTerrainClutterLayer* clutterLayers;
		GfxWrappedBuffer clutterLayersBuffer;
		StClutterSampleBitmask clutterSampleBitmask;
		unsigned int clutterTileCount;
		unsigned int* clutterTileInstanceCounts;
		unsigned int layerMaskMapIdxsCount;
		unsigned short* layerMaskMapIdxs;
		GfxImage* heightMap;
		GfxImage* cutoutMap;
		GfxImage* combinedAlbedoMap;
		GfxImage* combinedNogMap;
		float combinedMapStreamRadiusInvSq;
		unsigned int lightmapIndex;
	}; assert_sizeof(StDiskTerrainSurface, 0x1F0);
	assert_offsetof(StDiskTerrainSurface, layerMaterialsCount, 0xA0);
	assert_offsetof(StDiskTerrainSurface, clutterTileCount, 0x1A8);

	struct StTerrainMaps
	{
		int mapResolution;
		int paddedResolution;
	};

	struct StClutterSamplePoints
	{
		unsigned int sampleCount;
		vec2_t* samplePoints;
		GfxWrappedBuffer samplePointBuffer;
	}; assert_sizeof(StClutterSamplePoints, 0x50);

	struct StLightmap
	{
		GfxImage* images[3];
	};

	struct StTerrainCellMesh
	{
		char* vertexData;
		char unknown8[0x8];
		char* layerMaskData;
		char unknown18[0x10];
		unsigned short* indices;
		XHash streamKey;
		unsigned short vertexCount;
		unsigned short triCount;
		unsigned short cutoutTriCount;
		unsigned char flags;
		unsigned char unknown3F;
	}; assert_sizeof(StTerrainCellMesh, 0x40);

	struct StTerrainCellEntry
	{
		StTerrainCellMesh mesh;
		Bounds wldBounds;
		vec2_t compressBase;
		vec2_t compressScale;
		unsigned int layerMask;
		char unknown6C[0x1C];
		unsigned short xIndex;
		unsigned short yIndex;
		char unknown8C[4];
	}; assert_sizeof(StTerrainCellEntry, 0x90);

	struct StTerrainCell
	{
		unsigned int xCount;
		unsigned int yCount;
		StTerrainCellEntry* entries;
	}; assert_sizeof(StTerrainCell, 0x10);

	struct StTerrainCellGrid
	{
		unsigned int cellCount;
		unsigned int unknown4;
		StTerrainCell* cells;
	}; assert_sizeof(StTerrainCellGrid, 0x10);

	struct StTerrainLayerMaterial
	{
		Material* material;
		Material* unknown8;
		unsigned short* unknown10;
		unsigned short* unknown18;
		char unknown20[0x130];
	}; assert_sizeof(StTerrainLayerMaterial, 0x150);

	struct StTerrainClutterLayer9
	{
		char unknown0[0x78];
	}; assert_sizeof(StTerrainClutterLayer9, 0x78);

	struct StTerrainSurfaceUnknownD0
	{
		CompressedBuffer buffer;
		unsigned int unknown38;
		unsigned int unknown40Count;
		unsigned short* unknown40;
	}; assert_sizeof(StTerrainSurfaceUnknownD0, 0x48);

	struct StTerrainSurface
	{
		unsigned int highLODIndexCount;
		unsigned int unknown4;
		unsigned short* highLODIndices;
		char unknown10[8];
		StTerrainCellGrid cellGrid;
		char unknown28[0x64];
		unsigned int layerMaterialsCount;
		StTerrainLayerMaterial* layerMaterials;
		char unknown98[0x24];
		unsigned int clutterLayerCount;
		StTerrainClutterLayer9* clutterLayers;
		char unknownC8[8];
		StTerrainSurfaceUnknownD0 unknownD0;
		unsigned int layerMaskMapIdxsCount;
		unsigned int unknown11C;
		unsigned short* layerMaskMapIdxs;
		GfxImage* heightMap;
		GfxImage* cutoutMap;
		char unknown138[0x58];
	}; assert_sizeof(StTerrainSurface, 0x190);
	assert_offsetof(StTerrainSurface, layerMaterials, 0x90);
	assert_offsetof(StTerrainSurface, clutterLayers, 0xC0);
	assert_offsetof(StTerrainSurface, layerMaskMapIdxs, 0x120);

	struct StTerrainMaterialEntry
	{
		SndAssetData data;
		char unknown10[0x20];
	}; assert_sizeof(StTerrainMaterialEntry, 0x30);

	struct StTerrainMaterialEntry12
	{
		char unknown0[0x12];
	}; assert_sizeof(StTerrainMaterialEntry12, 0x12);

	struct StTerrainMaterials
	{
		StTerrainMaterialEntry* entries;
		Material** materials;
		StTerrainMaterialEntry12* unknown10;
		unsigned int materialCount;
		unsigned short entryCount;
		unsigned short unknown1E;
	}; assert_sizeof(StTerrainMaterials, 0x20);

	struct StTerrainImageSet
	{
		GfxImage* images[5];
	}; assert_sizeof(StTerrainImageSet, 0x28);

	struct StTerrainImageGroup
	{
		StTerrainImageSet* sets;
		GfxImage* image;
		unsigned int setCount;
		unsigned int unknown14;
	}; assert_sizeof(StTerrainImageGroup, 0x18);

	struct StTerrainSamplePoints
	{
		unsigned int sampleCount;
		unsigned int unknown4;
		vec2_t* samplePoints;
		char unknown10[8];
	}; assert_sizeof(StTerrainSamplePoints, 0x18);

	struct StTerrainUnknownB0
	{
		char unknown0[0x20];
	}; assert_sizeof(StTerrainUnknownB0, 0x20);

	struct StTerrain
	{
		XHash name;
		unsigned int surfaceCount;
		unsigned int unknownC;
		StTerrainSurface* surfaces;
		unsigned int mapsCount;
		unsigned int unknown1C;
		StTerrainMaps* maps;
		StTerrainMaterials materials;
		unsigned int imageGroupCount;
		unsigned int unknown4C;
		StTerrainImageGroup* imageGroups;
		char unknown58[0x1C];
		unsigned int flattenedImagesCount;
		GfxImage** flattenedImages;
		StTerrainSamplePoints clutterSamplePoints;
		unsigned int unknown98;
		unsigned int lightmapCount;
		StLightmap* lightmaps;
		unsigned int unknownB0Count;
		unsigned int unknownAC;
		StTerrainUnknownB0* unknownB0;
		char unknownB8[0x4C];
		unsigned int unknown108Count;
		unsigned int* unknown108;
		char unknown110[8];
	}; assert_sizeof(StTerrain, 0x118);
	assert_offsetof(StTerrain, flattenedImages, 0x78);
	assert_offsetof(StTerrain, lightmaps, 0xA0);
	assert_offsetof(StTerrain, unknown108, 0x108);

	struct XAnimCurveControlPoint
	{
		float time;
		float value;
		float invTimeDelta;
	}; assert_sizeof(XAnimCurveControlPoint, 0xC);

	struct XAnimCurve
	{
		XHash name;
		XAnimCurveControlPoint* controlPoints;
		int numControlPoints;
		unsigned char curveType;
		float duration;
	}; assert_sizeof(XAnimCurve, 0x20);

	struct CurveKeyData
	{
		char unknown0[8];
		unsigned int count;
		unsigned int unknownC;
		unsigned int* values;
	}; assert_sizeof(CurveKeyData, 0x18);

	struct CurveChannel
	{
		unsigned char unknown0Count;
		char unknown1[7];
		unsigned long long* unknown8;
		unsigned int unknown18Size;
		unsigned int unknown14;
		char* unknown18;
		CurveKeyData* keyData;
	}; assert_sizeof(CurveChannel, 0x28);

	struct Curve
	{
		XHash name;
		char unknown8[8];
		CurveChannel* channels;
		unsigned char channelCount;
		char unknown19[7];
	}; assert_sizeof(Curve, 0x20);

	struct XAnimDynamicBoneNoiseAxis
	{
		XAnimCurve* curve;
		float strength;
		float rate;
		float start;
	}; assert_sizeof(XAnimDynamicBoneNoiseAxis, 0x18);

	struct XAnimDynamicBoneNoiseProperties
	{
		unsigned char relative;
		XAnimDynamicBoneNoiseAxis axis[3];
	}; assert_sizeof(XAnimDynamicBoneNoiseProperties, 0x50);

	struct XAnimDynamicBoneNoise
	{
		bool enable;
		XAnimDynamicBoneNoiseProperties translation;
		XAnimDynamicBoneNoiseProperties rotation;
	}; assert_sizeof(XAnimDynamicBoneNoise, 0xA8);

	struct XAnimRotationalSpringProperties
	{
		float swingStrength;
		float twistStrength;
	};

	struct XAnimTranslationalSpringProperties
	{
		vec3_t strength;
		vec3_t damping;
		vec3_t minLimit;
		vec3_t maxLimit;
	};

	struct XAnimDynamicBoneProperties
	{
		unsigned int boneName;
		int parentDynamicBoneIndex;
		int dynamicBoneChainRootIndex;
		float chainLength;
		float invMass;
		vec3_t centerOfMass;
		float invInertiaTensor;
		vec3_t twistAxis;
		float minTwistAngle;
		float maxTwistAngle;
		float unknown38;
		float unknown3C;
		float unknown40;
		vec4_t localBasePoseQuat;
		vec3_t localBasePoseTrans;
		unsigned int unknown60;
		float unknown64;
		char unknown68[0x20];
		float unknown88;
		unsigned char unknown8C;
		unsigned char unknown8D;
		unsigned char unknown8E;
		unsigned char unknown8F;
		unsigned char unknown90;
		unsigned char unknown91;
		unsigned char unknown92[2];
		char unknown94[0x3C];
		XAnimDynamicBoneNoise noise;
	}; assert_sizeof(XAnimDynamicBoneProperties, 0x178);

	struct XAnimCollidableBone
	{
		unsigned int boneName;
		unsigned int firstCollisionShapeIndex;
		unsigned int numCollisionShapes;
	}; assert_sizeof(XAnimCollidableBone, 0xC);

	struct XAnimSphereCollisionShape
	{
		vec3_t center;
		float radius;
	};

	struct XAnimCapsuleCollisionShape
	{
		vec3_t start;
		vec3_t end;
		float radius;
	};

	struct XAnimBoxCollisionShape
	{
		vec3_t center;
		vec3_t extents;
	};

	union XAnimCollisionShapeUnion
	{
		XAnimSphereCollisionShape sphere;
		XAnimCapsuleCollisionShape capsule;
		XAnimBoxCollisionShape box;
	};

	struct XAnimCollisionShape
	{
		unsigned char type;
		XAnimCollisionShapeUnion u;
		char unknown20[4];
	}; assert_sizeof(XAnimCollisionShape, 0x24);

	struct XAnimCustomPinConstraint
	{
		int dynamicBoneIndexA;
		int dynamicBoneIndexB;
		int boneNameIndexA;
		vec3_t localTranslationA;
		vec3_t localTranslationB;
		float distance;
		float stiffness;
	}; assert_sizeof(XAnimCustomPinConstraint, 0x2C);

	struct XAnimDynamicBones
	{
		XHash name;
		unsigned int numDynamicBones;
		XAnimDynamicBoneProperties* dynamicBoneProperties;
		unsigned int numCollidableBones;
		XAnimCollidableBone* collidableBones;
		unsigned int numCollidableBoneCollisionShapes;
		unsigned int numCollisionShapes;
		XAnimCollisionShape* collisionShapes;
		unsigned int numCustomPinConstraints;
		XAnimCustomPinConstraint* customPinConstraints;
		unsigned int numPinConstraintBoneNames;
		unsigned int* pinConstraintBoneNames;
	}; assert_sizeof(XAnimDynamicBones, 0x58);
	assert_offsetof(XAnimDynamicBones, customPinConstraints, 0x40);

	struct ScriptableDef;
	struct ClothAsset;

	struct XModelPhysicsUsageCounter
	{
		int serverEnt;
		int clientEnt;
		int dynEnt;
	};

	struct DObjAnimMat
	{
		vec4_t quat;
		vec3_t trans;
		float transWeight;
	}; assert_sizeof(DObjAnimMat, 0x20);

	union XBoneInfoRadius
	{
		float radiusSquared;
		unsigned int radiusSquaredAsInt;
	};

	struct XBoneInfo
	{
		Bounds bounds;
		XBoneInfoRadius radius;
	}; assert_sizeof(XBoneInfo, 0x1C);

	struct ReactiveMotionWindParams
	{
		float windAreaScale;
		float windAmplitudeScale;
		float windFrequencyScale;
		float unused0;
	};

	struct ReactiveMotionModelPartTweaks
	{
		vec4_t ampScale;
		vec4_t freqScale;
	}; assert_sizeof(ReactiveMotionModelPartTweaks, 0x20);

	struct ReactiveMotionModelPart
	{
		vec3_t centerMS;
		unsigned short stiffness;
		unsigned short parentIdx;
		vec3_t pivotPosMS;
		unsigned int pivotQuatMS;
	}; assert_sizeof(ReactiveMotionModelPart, 0x20);

	struct ReactiveMotionModelInfo
	{
		char unknown0[0x10];
		ReactiveMotionModelPartTweaks* modelPartTweaks;
		ReactiveMotionModelPart* modelParts;
		char unknown20[4];
		unsigned char numParts;
		char unknown25[0xB];
	}; assert_sizeof(ReactiveMotionModelInfo, 0x30);
	assert_offsetof(ReactiveMotionModelInfo, numParts, 0x24);

	struct XModelLodInfo
	{
		XModelSurfs* modelSurfs;
		std::uint64_t unknown8;
		float dist;
		float unknown14;
		float unknown18;
		unsigned short numsurfs;
		unsigned short surfIndex;
		DObjPartBits partBits;
		int unknown40;
		char unknown44[4];
	}; assert_sizeof(XModelLodInfo, 0x48);
	assert_offsetof(XModelLodInfo, partBits, 0x20);

	struct BlendShapeWeightMap
	{
		unsigned short weightIndex;
		unsigned short targetIndex;
		float fullWeight;
	};

	struct XModelBlendShapeInfo
	{
		unsigned short targetCount;
		unsigned short numberOfWeights;
		unsigned short numberOfWeightMaps;
		unsigned int* weightNames;
		BlendShapeWeightMap* weightMaps;
	}; assert_sizeof(XModelBlendShapeInfo, 0x18);

	struct ExtentBounds
	{
		vec3_t mins;
		vec3_t maxs;
	};

	struct MdaoVolume
	{
		ExtentBounds bounds;
		unsigned short cellCount[3];
		unsigned short parentBoneIndex;
		GfxImage* volumeData;
	}; assert_sizeof(MdaoVolume, 0x28);

	struct GfxDecalVolumeObb
	{
		vec3_t center;
		vec3_t axes[3];
		vec3_t halfSize;
	}; assert_sizeof(GfxDecalVolumeObb, 0x3C);

	struct XModelDecalVolume
	{
		GfxDecalVolumeObb obb;
		Material* material;
		GfxDecalVolumeMask* blendMapOverride;
		char unknown50[0x18];
	}; assert_sizeof(XModelDecalVolume, 0x68);
	assert_offsetof(XModelDecalVolume, material, 0x40);

	struct XModelDecalVolumesInfo
	{
		XModelDecalVolume* decalVolumes;
		unsigned int numDecalVolumes;
	}; assert_sizeof(XModelDecalVolumesInfo, 0x10);

	enum XModelFlags : std::uint32_t
	{
		XMODEL_FLAG_SKINNED = 0x40000,
		XMODEL_FLAG_RIGID_VERT_LIST_CHILDREN = 0x80000,
		XMODEL_FLAG_LGV_NO_HISTORY = 0x400000,
		XMODEL_FLAG_LGV_SINGLE_PROBE = 0x800000,
		XMODEL_FLAG_LGV_THIN_OBJECT = 0x1000000,
		XMODEL_FLAG_STREAMED_IMAGES = 0x2000000,
	};

	struct RagdollAsset;
	struct PhysicsBoneGraph
	{
		XHash name;
		char unknown8[0x28];
	}; assert_sizeof(PhysicsBoneGraph, 0x30);

	struct MaterialAnimation;

	struct XModelBlendMapInfo
	{
		unsigned char numVerts;
		char pad1;
		unsigned short numTris;
		char pad4[4];
		unsigned int* unknown8;
		unsigned int* blendMapData;
		unsigned int* blendMapTriData;
		char unknown20[8];
	}; assert_sizeof(XModelBlendMapInfo, 0x28);

	struct XModel
	{
		XHash hash;
		const char* name;
		unsigned short numsurfs;
		unsigned char numLods;
		unsigned char unknown13;
		unsigned char unknown14;
		unsigned char unknown15;
		unsigned short mdaoVolumeCount;
		unsigned char numUnknown108;
		unsigned char unknown19;
		unsigned char physicsUseCategory;
		unsigned char unknown1B;
		unsigned char numAimAssistBones;
		char unknown1D[2];
		unsigned char numClothAssets;
		unsigned char numBones;
		unsigned char numRootBones;
		unsigned short numClientBones;
		unsigned int flags;
		int contents;
		unsigned short numUnknown30;
		char unknown2E[2];
		unsigned short* unknown30;
		char (*unknown38)[12];
		char (*unknown40)[16];
		unsigned int* unknown48;
		float scale;
		float radius;
		float unknown58;
		Bounds bounds;
		unsigned int unknown74;
		unsigned int lgvData;
		float unknown7C;
		char unknown80[0x10];
		unsigned int* noScalePartBits;
		ScriptableDef* scriptableMoverDef;
		XAnimProceduralBones* proceduralBones;
		XAnimDynamicBones* dynamicBones;
		unsigned int* aimAssistBones;
		unsigned int* boneNames;
		unsigned short* parentList;
		short* quats;
		float* trans;
		unsigned char* partClassification;
		DObjAnimMat* baseMat;
		vec3_t* ikHingeAxis;
		ReactiveMotionModelInfo* reactiveMotionInfo;
		Material** materialHandles;
		XModelLodInfo* lodInfo;
		std::uint64_t* unknown108;
		XBoneInfo* boneInfo;
		float* himipRadiusInvSq;
		union
		{
			PhysicsAsset* physicsAsset;
			RagdollAsset* ragdollAsset;
		};
		PhysicsFXShape* physicsFXShape;
		XModelDetailCollision* detailCollision;
		PhysicsBoneGraph* physicsBoneGraph;
		ClothAsset** clothAssets;
		XModelBlendShapeInfo* blendShapeInfo;
		char unknown150[8];
		MdaoVolume* mdaoVolumes;
		XModelDecalVolumesInfo* decalVolumesInfo;
		MaterialAnimation* materialAnimation;
		char* unknown170;
		XModelBlendMapInfo* blendMapInfo;
	}; assert_sizeof(XModel, 0x180);
	assert_offsetof(XModel, numBones, 0x20);
	assert_offsetof(XModel, lgvData, 0x78);
	assert_offsetof(XModel, noScalePartBits, 0x90);
	assert_offsetof(XModel, physicsAsset, 0x120);
	assert_offsetof(XModel, blendMapInfo, 0x178);

	struct FxParticleSimAnimation;
	struct VectorField;
	struct ParticleEmitterDef;
	union ParticleScriptedInputNodeDef;
	struct ParticleCurveControlPointDef;
	struct ParticleStateDef;
	struct ParticleModuleGroupDef;
	struct ParticleModuleDef;
	union ParticleLinkedAssetDef;
	struct ParticleSpawnMeshAssetDef;
	struct MayhemData;

	enum ParticlePhaseOptions : std::int32_t
	{
		PARTICLE_PHASE_OPTION_PHASE_NEVER = 0x0,
		PARTICLE_PHASE_OPTION_PHASE_ONLY = 0x1,
		PARTICLE_PHASE_OPTION_ALWAYS = 0x2,
		PARTICLE_PHASE_OPTION_COUNT = 0x3,
	};

	struct alignas(16) float4
	{
		float v[4];
	}; assert_sizeof(float4, 0x10);

	struct ParticleGraphExpressionNode
	{
		void* data;
		std::uint64_t count;
		unsigned char type;
		char pad11[7];
	}; assert_sizeof(ParticleGraphExpressionNode, 0x18);

	struct ParticleGraphExpression
	{
		unsigned int* unknown0;
		const char** strings;
		ParticleGraphExpressionNode** nodes;
		unsigned short numUnknown0;
		unsigned short numStrings;
		unsigned short numNodes;
		char pad1E[2];
	}; assert_sizeof(ParticleGraphExpression, 0x20);

	struct ParticleGraphNodeData
	{
		ParticleGraphExpression expression;
		unsigned int* unknown20;
		unsigned short* unknown28;
		unsigned short numUnknown20;
		unsigned short numUnknown28;
		char pad34[0xC];
	}; assert_sizeof(ParticleGraphNodeData, 0x40);

	struct ParticleGraphNodeOutputs
	{
		unsigned int* unknown0;
		unsigned int* unknown8;
		unsigned char numUnknown0;
		unsigned char numUnknown8;
		char pad12[6];
	}; assert_sizeof(ParticleGraphNodeOutputs, 0x18);

	struct ParticleGraphNode
	{
		ParticleGraphNodeData data;
		ParticleGraphNodeOutputs outputs;
		char pad58[8];
	}; assert_sizeof(ParticleGraphNode, 0x60);

	struct ParticleSystemGraph
	{
		unsigned short* unknown0;
		unsigned short* unknown8;
		unsigned short* unknown10;
		unsigned short* unknown18;
		unsigned char numUnknown0;
		unsigned char numUnknown8;
		char pad22[2];
		unsigned char numNodes;
		char pad25[3];
		ParticleGraphNode* nodes;
	}; assert_sizeof(ParticleSystemGraph, 0x30);

	struct ParticleSystemDef
	{
		XHash name;
		const char* debugName;
		ParticleEmitterDef* emitterDefs;
		int version;
		int numEmitters;
		unsigned int flags;
		int occlusionOverrideEmitterIndex;
		ParticlePhaseOptions phaseOptions;
		float drawFrustumCullRadius;
		float updateFrustumCullRadius;
		float sunDistance;
		int preRollMSec;
		unsigned short unknown3C;
		unsigned short numScriptStrings;
		scr_string_t* scriptStrings;
		char unknown48[8];
		ParticleSystemGraph graph;
	}; assert_sizeof(ParticleSystemDef, 0x80);
	assert_offsetof(ParticleSystemDef, numEmitters, 0x1C);
	assert_offsetof(ParticleSystemDef, graph, 0x50);

	struct ParticleFloatRange
	{
		float min;
		float max;
	}; assert_sizeof(ParticleFloatRange, 0x8);

	struct ParticleIntRange
	{
		int min;
		int max;
	}; assert_sizeof(ParticleIntRange, 0x8);

	struct ParticleCurveDef
	{
		ParticleCurveControlPointDef* controlPoints;
		int numControlPoints;
		float scale;
	}; assert_sizeof(ParticleCurveDef, 0x10);

	enum ParticleGravityOptions : std::int32_t
	{
		PARTICLE_GRAVITY_OPTION_NONE = 0x0,
		PARTICLE_GRAVITY_OPTION_GRAVITY_ONLY = 0x1,
		PARTICLE_GRAVITY_OPTION_GRAVITY_NEVER = 0x2,
		PARTICLE_GRAVITY_OPTION_COUNT = 0x3,
	};

	enum ParticleInstancePoolAction : std::int32_t
	{
		PARTICLE_INSTANCE_POOL_ACTION_NO_SPAWN = 0x0,
		PARTICLE_INSTANCE_POOL_ACTION_KILL_OLDEST_AND_SPAWN = 0x1,
		PARTICLE_INSTANCE_POOL_ACTION_COUNT = 0x2,
	};

	enum ParticleDataFlags : std::int32_t
	{
		USE_NONE = 0x0,
		USE_POSITION = 0x1,
		USE_VELOCITY = 0x2,
		USE_COLOR = 0x4,
		USE_ROTATION_ANGLE = 0x8,
		USE_ROTATION_RATE = 0x10,
		USE_UNKNOWN_20 = 0x20,
		USE_SPAWN_POS = 0x40,
		USE_SPAWN_QUAT = 0x80,
		USE_SIZE = 0x100,
		USE_EMISSIVE = 0x200,
		USE_PARENT_VELOCITY = 0x400,
		USE_CHILD_SYSTEM = 0x800,
		USE_SPAWN_TIME = 0x1000,
		USE_LIFE = 0x2000,
		USE_STATE = 0x4000,
		USE_RANDOM_SEED = 0x8000,
		USE_FLAGS = 0x10000,
		USE_MODULE_TESTS = 0x20000,
		USE_HANDLE = 0x40000,
		USE_INTENSITY = 0x80000,
		USE_TEMPERATURE = 0x100000,
		USE_CAMERA_DISTANCE = 0x200000,
		USE_INHERIT_PERCENTAGE = 0x400000,
		USE_RAY_CAST_HANDLE = 0x800000,
		USE_ATLAS_INDEX = 0x1000000,
		USE_VECTOR_FIELD_SCALE = 0x2000000,
		USE_UNKNOWN_4000000 = 0x4000000,
		USE_LIGHTING_FRAC = 0x8000000,
		USE_PREV_PLACEMENT = 0x10000000,
		USE_SHADER_PARAMS = 0x20000000,
		USE_UNKNOWN_40000000 = 0x40000000,
	};

	struct ParticleEmitterDef
	{
		ParticleStateDef* stateDefs;
		int numStates;
		ParticleFloatRange particleSpawnRate;
		ParticleFloatRange particleLife;
		ParticleFloatRange particleDelay;
		unsigned int particleCountMax;
		ParticleIntRange particleBurstCount;
		ParticleFloatRange emitterLife;
		ParticleFloatRange emitterDelay;
		int randomSeed;
		ParticleFloatRange spawnRangeSq;
		float fadeOutMaxDistance;
		ParticleCurveDef fadeCurveDef;
		float spawnFrustumCullRadius;
		unsigned int unknown64;
		unsigned int flags;
		unsigned char unknown6C;
		unsigned char gravityOptions;
		unsigned char instanceAction;
		unsigned char instancePool;
		unsigned int groupIDs[4];
		ParticleFloatRange emitByDistanceDensity;
		unsigned int m_dataFlags;
		char unknown8C[0x8];
		unsigned char drawClass;
		char unknown95[0x2];
		unsigned char numUnknown98;
		unsigned int* unknown98;
		char unknownA0[0x10];
	}; assert_sizeof(ParticleEmitterDef, 0xB0);
	assert_offsetof(ParticleEmitterDef, fadeCurveDef, 0x50);

	enum ParticleElementType : std::uint32_t
	{
		PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE = 0x0,
		PARTICLE_ELEMENT_TYPE_BEAM = 0x1,
		PARTICLE_ELEMENT_TYPE_DECAL = 0x2,
		PARTICLE_ELEMENT_TYPE_FLARE = 0x3,
		PARTICLE_ELEMENT_TYPE_GEO_TRAIL = 0x4,
		PARTICLE_ELEMENT_TYPE_LIGHT_OMNI = 0x5,
		PARTICLE_ELEMENT_TYPE_LIGHT_SPOT = 0x6,
		PARTICLE_ELEMENT_TYPE_MODEL = 0x7,
		PARTICLE_ELEMENT_TYPE_ORIENTED_SPRITE = 0x8,
		PARTICLE_ELEMENT_TYPE_RUNNER = 0x9,
		PARTICLE_ELEMENT_TYPE_TAIL = 0xA,
		PARTICLE_ELEMENT_TYPE_VECTOR_FIELD = 0xB,
		PARTICLE_ELEMENT_TYPE_VOLUMETRIC = 0xC,
	};

	enum ParticleStateDefFlags : std::uint64_t
	{
		PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE = 0x4,
		PARTICLE_STATE_DEF_FLAG_HAS_EMISSIVE = 0x400000,
		PARTICLE_STATE_DEF_FLAG_HAS_INTENSITY = 0x800000,
		PARTICLE_STATE_DEF_FLAG_PLAY_SOUNDS = 0x8000000,
		PARTICLE_STATE_DEF_FLAG_HAS_LIGHTING_FRACTION = 0x40000000000,
		PARTICLE_STATE_DEF_FLAG_HAS_SIZE_CURVE = 0x8000000000,
		PARTICLE_STATE_DEF_FLAG_UNKNOWN_80000000000 = 0x80000000000,
	};

	struct ParticleStateDef
	{
		ParticleModuleGroupDef* moduleGroupDefs;
		unsigned int elementType;
		unsigned long long flags;
		unsigned int pad[2];
	}; assert_sizeof(ParticleStateDef, 0x20);

	struct ParticleModuleGroupDef
	{
		ParticleModuleDef* moduleDefs;
		int numModules;
		bool disabled;
	}; assert_sizeof(ParticleModuleGroupDef, 0x10);

	enum PARTICLE_MODULE_FLAG : std::uint32_t
	{
		PARTICLE_MODULE_FLAG_UNKNOWN_200 = 0x200,
		PARTICLE_MODULE_FLAG_USE_OCCLUSION_QUERY_WORLD_SIZE = 0x4000,
	};

	struct ParticleModule
	{
		unsigned int m_flags;
	}; assert_sizeof(ParticleModule, 0x4);

	struct ParticleModuleInitAtlas : ParticleModule
	{
		int m_startFrame;
		int m_loopCount;
		bool m_randomIndex;
		bool m_playOverLife;
		unsigned char unknown[2];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleInitAtlas, 0x30);

	struct ParticleModuleInitAttributes : ParticleModule
	{
		bool m_useNonUniformInterpolationForColor;
		bool m_useNonUniformInterpolationForSize;
		unsigned char unknown[10];
		float4 m_sizeMin;
		float4 m_sizeMax;
		float4 m_colorMin;
		float4 m_colorMax;
		float4 m_velocityMin;
		float4 m_velocityMax;
	}; assert_sizeof(ParticleModuleInitAttributes, 0x70);

	enum ParticleModuleInitBeamFlags : std::int32_t
	{
		PARTICLE_MODULE_INIT_BEAM_FLAG_TILE = 0x1,
		PARTICLE_MODULE_INIT_BEAM_FLAG_USE_CURVE_POINTS = 0x2,
		PARTICLE_MODULE_INIT_BEAM_FLAG_CAMERA_FACING = 0x4,
	};

	struct ParticleLinkedAssetListDef
	{
		ParticleLinkedAssetDef* assetList;
		int numAssets;
	}; assert_sizeof(ParticleLinkedAssetListDef, 0x10);

	struct ParticleModuleInitBeam : ParticleModule
	{
		ParticleModuleInitBeamFlags m_beamFlags;
		ParticleLinkedAssetListDef m_linkedAssetList;
		float m_splitDistance;
		float m_scrollRateUV;
		unsigned int unknown[8];
		float4 m_endPos;
		unsigned int unknown1[4];
		float4 m_curvePoint1;
		unsigned int unknown2[4];
	}; assert_sizeof(ParticleModuleInitBeam, 0x80);

	struct ParticleModuleInitCameraOffset : ParticleModule
	{
		unsigned int unknown[3];
	}; assert_sizeof(ParticleModuleInitCameraOffset, 0x10);

	struct ParticleModuleInitCloud : ParticleModule
	{
		unsigned int unknown[3];
	}; assert_sizeof(ParticleModuleInitCloud, 0x10);

	struct ParticleModuleInitDecal : ParticleModule
	{
		unsigned short m_fadeInTime;
		unsigned short m_fadeOutTime;
		unsigned short m_lerpWaitTime;
		unsigned short m_lerpTime;
		unsigned char unknownC;
		unsigned char m_projectionAxis;
		ParticleLinkedAssetListDef m_linkedAssetList;
		float4 m_lerpColor;
	}; assert_sizeof(ParticleModuleInitDecal, 0x30);

	struct ParticleModuleInitFlare : ParticleModule
	{
		float m_position;
		unsigned int unknown;
		unsigned int m_flareFlags;
		float4 m_direction;
		ParticleFloatRange m_depthScaleRange;
		ParticleFloatRange m_depthScaleValue;
		ParticleFloatRange m_radialRot;
		ParticleFloatRange m_radialScaleX;
		ParticleFloatRange m_radialScaleY;
		unsigned int unknown1[2];
		ParticleCurveDef m_curves[4];
	}; assert_sizeof(ParticleModuleInitFlare, 0x90);

	struct ParticleModuleInitGeoTrail : ParticleModule
	{
		unsigned int m_numPointsMax;
		float m_splitDistance;
		float m_splitAngle;
		float m_centerOffset;
		unsigned int m_numSheets;
		float m_fadeInDistance;
		float m_fadeOutDistance;
		float m_tileDistance;
		ParticleFloatRange m_tileOffset;
		float m_scrollTime;
		bool m_useLocalVelocity;
		bool m_useVerticalTexture;
		bool m_cameraFacing;
		bool m_fixLeadingEdge;
		bool m_clampUVs;
		unsigned char unknown[11];
	}; assert_sizeof(ParticleModuleInitGeoTrail, 0x40);

	struct ParticleModuleInitKillWrapBox : ParticleModule
	{
		unsigned int unknown[3];
		float4 m_bounds;
		float4 m_offset;
	}; assert_sizeof(ParticleModuleInitKillWrapBox, 0x30);

	struct ParticleModuleInitLightOmni : ParticleModule
	{
		bool m_disableVolumetric;
		bool m_disableShadowMap;
		bool m_disableDynamicShadows;
		bool m_scriptScale;
		ParticleLinkedAssetListDef m_linkedAssetList;
		unsigned int unknown18;
		float m_fovOuter;
		float m_fovInner;
		float m_bulbRadius;
		float m_bulbLength;
		float m_distanceFalloff;
		float m_brightness;
		float m_intensityUV;
		float m_intensityIR;
		float m_intensityHeat;
		float unknown40[2];
		float m_shadowBias;
		float m_toneMappingScaleFactor;
		float unknown50[2];
	}; assert_sizeof(ParticleModuleInitLightOmni, 0x58);

	struct ParticleModuleInitLightSpot : ParticleModule
	{
		bool m_disableVolumetric;
		bool m_disableShadowMap;
		bool m_disableDynamicShadows;
		bool m_scriptScale;
		ParticleLinkedAssetListDef m_linkedAssetList;
		float m_fovOuter;
		float m_fovInner;
		float m_bulbRadius;
		float m_bulbLength;
		float m_distanceFalloff;
		float m_fovCollimation;
		float m_brightness;
		float m_intensityUV;
		float m_intensityIR;
		float m_intensityHeat;
		float unknown40[2];
		float m_shadowBias;
		float m_shadowNearPlane;
		float m_toneMappingScaleFactor;
		unsigned int unknown54;
		float unknown58[2];
	}; assert_sizeof(ParticleModuleInitLightSpot, 0x60);

	enum ParticleRenderOptions : std::int32_t
	{
		PARTICLE_RENDER_OPTION_NONE = 0x0,
		PARTICLE_RENDER_OPTION_THERMAL_VIEW_ONLY = 0x1,
		PARTICLE_RENDER_OPTION_THERMAL_VIEW_NEVER = 0x2,
		PARTICLE_RENDER_OPTION_COUNT = 0x3,
	};

	enum ParticleShaderGraphOptions : std::int32_t
	{
		PARTICLE_SHADER_GRAPH_NONE = 0x0,
		PARTICLE_SHADER_GRAPH_DEPTHSCAN = 0x1,
		PARTICLE_SHADER_GRAPH_SPHERICALZ = 0x2,
		PARTICLE_SHADER_GRAPH_OPTION_COUNT = 0x3,
	};

	struct Particle_MaterialData
	{
		vec4_t falloffParms;
		vec4_t opaqueColor;
		vec4_t transparentColor;
		vec2_t beamParms;
		vec2_t unknown38;
		vec4_t alphaDissolveParms;
		vec4_t featherParms0;
		vec4_t regionHighlightParms;
		vec4_t depthScanColor;
		vec4_t depthScanOutlineColor;
		vec4_t unknown90;
		vec4_t unknownA0;
		vec2_t thermalParams;
		float anisotropy;
		unsigned int featureEnabledFlags;
	}; assert_sizeof(Particle_MaterialData, 0xC0);

	struct ParticleModuleInitMaterial : ParticleModule
	{
		ParticleRenderOptions m_renderOptions;
		ParticleShaderGraphOptions m_shaderGraphOptions;
		unsigned int unknown;
		ParticleLinkedAssetListDef m_linkedAssetList;
		Particle_MaterialData m_materialData;
	}; assert_sizeof(ParticleModuleInitMaterial, 0xE0);

	enum ParticleMirrorTextureType : std::int32_t
	{
		PARTICLE_MIRROR_TEXTURE_TYPE_NONE = 0x0,
		PARTICLE_MIRROR_TEXTURE_TYPE_STANDARD = 0x1,
		PARTICLE_MIRROR_TEXTURE_TYPE_RANDOM = 0x2,
		PARTICLE_MIRROR_TEXTURE_TYPE_COUNT = 0x3,
	};

	struct ParticleModuleInitMirrorTexture : ParticleModule
	{
		ParticleMirrorTextureType m_mirrorHorizontal;
		ParticleMirrorTextureType m_mirrorVertical;
		unsigned int unknown;
	}; assert_sizeof(ParticleModuleInitMirrorTexture, 0x10);

	struct ParticleModuleInitModel : ParticleModule
	{
		unsigned int unknown[3];
		ParticleLinkedAssetListDef m_linkedAssetList;
	}; assert_sizeof(ParticleModuleInitModel, 0x20);

	struct ParticleModuleInitOcclusionQuery : ParticleModule
	{
		float m_depthBias;
		float m_fadeInTime;
		float m_fadeOutTime;
		ParticleFloatRange m_scale;
		vec2_t m_worldSize;
		unsigned int unknown[4];
	}; assert_sizeof(ParticleModuleInitOcclusionQuery, 0x30);

	struct ParticleModuleInitOrientedSprite : ParticleModule
	{
		unsigned int unknown[3];
		float4 m_orientationQuat;
	}; assert_sizeof(ParticleModuleInitOrientedSprite, 0x20);

	struct ParticleModuleInitParticleSim : ParticleModule
	{
		unsigned int unknown[3];
		ParticleLinkedAssetListDef m_linkedAssetList;
	}; assert_sizeof(ParticleModuleInitParticleSim, 0x20);

	struct ParticleModuleUnknown11 : ParticleModule
	{
		unsigned char unknown[0x2C];
	}; assert_sizeof(ParticleModuleUnknown11, 0x30);

	struct ParticleModuleInitPlayerFacing : ParticleModule
	{
		unsigned int unknown[3];
	}; assert_sizeof(ParticleModuleInitPlayerFacing, 0x10);

	enum ParticleRelativeVelocityType : std::int32_t
	{
		PARTICLE_RELATIVE_VELOCITY_TYPE_LOCAL = 0x0,
		PARTICLE_RELATIVE_VELOCITY_TYPE_WORLD = 0x1,
		PARTICLE_RELATIVE_VELOCITY_TYPE_RELATIVE_TO_EFFECT_ORIGIN = 0x2,
		PARTICLE_RELATIVE_VELOCITY_TYPE_COUNT = 0x3,
		PARTICLE_RELATIVE_VELOCITY_TYPE_LOCAL_WITH_BOLT_INFO = 0x3,
		PARTICLE_RELATIVE_VELOCITY_TYPE_WORLD_WITH_BOLT_INFO = 0x4,
		PARTICLE_RELATIVE_VELOCITY_TYPE_RELATIVE_TO_EFFECT_ORIGIN_WITH_BOLT_INFO = 0x5,
	};

	struct ParticleModuleInitRelativeVelocity : ParticleModule
	{
		ParticleRelativeVelocityType m_velocityType;
		bool m_useBoltInfo;
		unsigned char unknown[7];
	}; assert_sizeof(ParticleModuleInitRelativeVelocity, 0x10);

	struct ParticleModuleInitRotation : ParticleModule
	{
		ParticleFloatRange m_rotationAngle;
		ParticleFloatRange m_rotationRate;
		unsigned int unknown[3];
	}; assert_sizeof(ParticleModuleInitRotation, 0x20);

	struct ParticleModuleInitRotation3D : ParticleModule
	{
		unsigned int unknown[3];
		float4 m_rotationAngleMin;
		float4 m_rotationAngleMax;
		float4 m_rotationRateMin;
		float4 m_rotationRateMax;
	}; assert_sizeof(ParticleModuleInitRotation3D, 0x50);

	struct ParticleModifier
	{
		float4 min;
		float4 max;
	}; assert_sizeof(ParticleModifier, 0x20);

	struct ParticleModuleInitRunner : ParticleModule
	{
		bool m_attachToParent;
		bool m_stopChildOnDeath;
		bool m_killChildOnDeath;
		bool m_legacyOrientationVelocity;
		bool m_legacyOrientationRotation;
		unsigned char unknown;
		unsigned char m_useOrientationOptions;
		unsigned char m_useScaleOptions;
		unsigned char m_useVelocityOptions;
		unsigned char unknown1[3];
		ParticleModifier m_scaleModifier;
		ParticleModifier m_velocityModifier;
		ParticleLinkedAssetListDef m_linkedAssetList;
	}; assert_sizeof(ParticleModuleInitRunner, 0x60);

	struct ParticleModuleInitSound : ParticleModule
	{
		unsigned int unknown[3];
		ParticleLinkedAssetListDef m_linkedAssetList;
	}; assert_sizeof(ParticleModuleInitSound, 0x20);

	struct ParticleModuleInitSpawn : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[1];
	}; assert_sizeof(ParticleModuleInitSpawn, 0x20);

	struct ParticleModuleInitSpawnShape : ParticleModule
	{
		unsigned char m_axisFlags;
		unsigned char m_spawnFlags;
		unsigned char m_normalAxis;
		unsigned char m_spawnType;
		float m_volumeCubeRoot;
		unsigned int unknown;
		float4 m_calculationOffset;
		float4 m_offset;
	}; assert_sizeof(ParticleModuleInitSpawnShape, 0x30);

	struct ParticleModuleInitSpawnShapeBox : ParticleModuleInitSpawnShape
	{
		float4 m_dimensionsMin;
		float4 m_dimensionsMax;
		ParticleCurveDef m_curves[6];
		unsigned int unknown[4];
	}; assert_sizeof(ParticleModuleInitSpawnShapeBox, 0xC0);
	assert_offsetof(ParticleModuleInitSpawnShapeBox, m_curves, 0x50);

	struct ParticleModuleInitSpawnShapeCylinder : ParticleModuleInitSpawnShape
	{
		bool m_hasRotation;
		bool m_rotateCalculatedOffset;
		unsigned char unknown[2];
		float m_halfHeight;
		ParticleFloatRange m_radius;
		float4 m_directionQuat;
		ParticleCurveDef m_curves[5];
	}; assert_sizeof(ParticleModuleInitSpawnShapeCylinder, 0xA0);

	struct ParticleModuleInitSpawnShapeEllipsoid : ParticleModuleInitSpawnShape
	{
		float4 m_radiusMin;
		float4 m_radiusMax;
		ParticleCurveDef m_curves[6];
	}; assert_sizeof(ParticleModuleInitSpawnShapeEllipsoid, 0xB0);

	struct ParticleModuleInitSpawnShapeMesh : ParticleModuleInitSpawnShape
	{
		ParticleLinkedAssetListDef m_linkedAssetList;
		ParticleSpawnMeshAssetDef* m_meshAssetData;
		unsigned int m_numMeshAssets;
		unsigned int unknown;
		ParticleCurveDef m_curves[3];
	}; assert_sizeof(ParticleModuleInitSpawnShapeMesh, 0x80);
	assert_offsetof(ParticleModuleInitSpawnShapeMesh, m_linkedAssetList, 0x30);

	struct ParticleModuleInitSpawnShapeSphere : ParticleModuleInitSpawnShape
	{
		ParticleFloatRange m_radius;
		unsigned int unknown[2];
		ParticleCurveDef m_curves[4];
	}; assert_sizeof(ParticleModuleInitSpawnShapeSphere, 0x80);

	struct ParticleModuleInitTail : ParticleModule
	{
		unsigned short m_averagePastVelocities;
		unsigned short m_maxParentSpeed;
		bool m_tailLeading;
		bool m_scaleWithVelocity;
		unsigned char unknown[22];
	}; assert_sizeof(ParticleModuleInitTail, 0x20);

	struct ParticleModuleInitVectorField : ParticleModule
	{
		unsigned int unknown[7];
		ParticleLinkedAssetListDef m_linkedAssetList;
	}; assert_sizeof(ParticleModuleInitVectorField, 0x30);

	struct ParticleModuleInitVolumetric : ParticleModule
	{
		unsigned int unknown[7];
	}; assert_sizeof(ParticleModuleInitVolumetric, 0x20);

	struct ParticleModuleInitDismember : ParticleModule
	{
		unsigned int m_chance;
		unsigned int unknown[2];
	}; assert_sizeof(ParticleModuleInitDismember, 0x10);

	struct ParticleModuleUnknown22 : ParticleModule
	{
		unsigned char unknown[0x1C];
	}; assert_sizeof(ParticleModuleUnknown22, 0x20);

	struct ParticleModuleUnknown23 : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[2];
		ParticleLinkedAssetListDef m_linkedAssetList;
	}; assert_sizeof(ParticleModuleUnknown23, 0x40);

	struct ParticleModuleUnknown24 : ParticleModule
	{
		unsigned char unknown[0x1C];
	}; assert_sizeof(ParticleModuleUnknown24, 0x20);

	struct ParticleModuleUnknown25 : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[8];
		unsigned char unknown2[0x20];
	}; assert_sizeof(ParticleModuleUnknown25, 0xB0);

	struct ParticleModuleColorGraph : ParticleModule
	{
		bool firstCurve;
		bool m_modulateColorByAlpha;
		unsigned char unknown[10];
		ParticleCurveDef m_curves[8];
	}; assert_sizeof(ParticleModuleColorGraph, 0x90);

	struct ParticleModuleColorLerp : ParticleModule
	{
		unsigned int unknown[3];
		float4 m_colorBegin;
		float4 m_colorEnd;
	}; assert_sizeof(ParticleModuleColorLerp, 0x30);

	struct ParticleModuleEmissionGraph : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleEmissionGraph, 0x30);

	struct ParticleModuleEmissiveGraph : ParticleModule
	{
		bool firstCurve;
		unsigned char unknown[11];
		ParticleCurveDef m_curves[10];
	}; assert_sizeof(ParticleModuleEmissiveGraph, 0xB0);

	struct ParticleModuleShaderGraph : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[12];
	}; assert_sizeof(ParticleModuleShaderGraph, 0xD0);

	struct ParticleModuleForce : ParticleModule
	{
		unsigned int unknown[3];
		float4 m_forceMin;
		float4 m_forceMax;
	}; assert_sizeof(ParticleModuleForce, 0x30);

	struct ParticleModuleForceDragGraph : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleForceDragGraph, 0x30);

	struct ParticleModuleGravity : ParticleModule
	{
		ParticleFloatRange m_gravityPercentage;
		unsigned int unknown;
	}; assert_sizeof(ParticleModuleGravity, 0x10);

	struct ParticleModuleIntensityGraph : ParticleModule
	{
		bool firstCurve;
		unsigned char unknown[11];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleIntensityGraph, 0x30);

	struct ParticleModuleTemperatureGraph : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleTemperatureGraph, 0x30);

	struct ParticleModuleParentVelocityGraph : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleParentVelocityGraph, 0x30);

	struct ParticleModuleUnknown2C : ParticleModule
	{
		unsigned char unknown[0x2C];
		ParticleCurveDef m_curves[6];
	}; assert_sizeof(ParticleModuleUnknown2C, 0x90);

	struct ParticleModulePhysicsLight : ParticleModule
	{
		bool m_ignoreEmitterOrientation;
		bool m_useSurfaceType;
		unsigned char unknown[10];
		ParticleLinkedAssetListDef m_linkedAssetList;
	}; assert_sizeof(ParticleModulePhysicsLight, 0x20);

	struct ParticleModulePhysicsRayCast : ParticleModule
	{
		ParticleFloatRange m_bounce;
		Bounds m_bounds;
		bool m_useItemClip;
		bool m_useSurfaceType;
		bool m_collideWithWater;
		bool m_ignoreContentItem;
		unsigned int unknown[2];
	}; assert_sizeof(ParticleModulePhysicsRayCast, 0x30);

	struct ParticleModulePositionGraph : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[6];
	}; assert_sizeof(ParticleModulePositionGraph, 0x70);

	struct ParticleModuleRotationGraph : ParticleModule
	{
		bool m_useRotationRate;
		unsigned char unknown[11];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleRotationGraph, 0x30);

	struct ParticleModuleRotationGraph3D : ParticleModule
	{
		bool m_useRotationRate;
		unsigned char unknown[11];
		ParticleCurveDef m_curves[6];
	}; assert_sizeof(ParticleModuleRotationGraph3D, 0x70);

	struct ParticleModuleScaleByDistance : ParticleModule
	{
		float m_maxDistance;
		unsigned int unknown[2];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleScaleByDistance, 0x30);

	struct ParticleModuleSizeGraph : ParticleModule
	{
		bool firstCurve;
		unsigned char unknown[11];
		ParticleCurveDef m_curves[6];
		float4 m_sizeBegin;
		float4 m_sizeEnd;
	}; assert_sizeof(ParticleModuleSizeGraph, 0x90);

	struct ParticleModuleSizeLerp : ParticleModule
	{
		unsigned int unknown[3];
		float4 m_sizeBegin;
		float4 m_sizeEnd;
	}; assert_sizeof(ParticleModuleSizeLerp, 0x30);

	struct ParticleModuleVelocityGraph : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[6];
		float4 m_velocityBegin;
		float4 m_velocityEnd;
	}; assert_sizeof(ParticleModuleVelocityGraph, 0x90);

	struct ParticleModuleVectorFieldGraph : ParticleModule
	{
		bool firstCurve;
		unsigned char unknown[11];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleVectorFieldGraph, 0x30);

	struct ParticleModuleUnknown3C : ParticleModule
	{
		unsigned int unknown[3];
		ParticleCurveDef m_curves[2];
	}; assert_sizeof(ParticleModuleUnknown3C, 0x30);

	struct ParticleModuleTestEventHandlerData
	{
		ParticleLinkedAssetListDef m_linkedAssetList;
		unsigned int m_nextState;
		bool m_kill;
		unsigned int unknown[2];
	}; assert_sizeof(ParticleModuleTestEventHandlerData, 0x20);

	struct ParticleModuleTest : ParticleModule
	{
		unsigned short m_moduleIndex;
		unsigned char m_useOrientationOptions;
		unsigned char m_useScaleOptions;
		unsigned char m_useVelocityOptions;
		unsigned char unknown[7];
		ParticleModifier m_scaleModifier;
		ParticleModifier m_velocityModifier;
		ParticleModuleTestEventHandlerData m_eventHandlerData;
	}; assert_sizeof(ParticleModuleTest, 0x70);
	assert_offsetof(ParticleModuleTest, m_eventHandlerData, 0x50);

	struct ParticleModuleTestAge : ParticleModuleTest
	{
		float m_age;
		unsigned int unknown[3];
	}; assert_sizeof(ParticleModuleTestAge, 0x80);

	struct ParticleModuleTestBirth : ParticleModuleTest
	{
	}; assert_sizeof(ParticleModuleTestBirth, 0x70);

	struct ParticleModuleTestDeath : ParticleModuleTest
	{
	}; assert_sizeof(ParticleModuleTestDeath, 0x70);

	struct ParticleModuleTestGravity : ParticleModuleTest
	{
		unsigned int unknown[4];
	}; assert_sizeof(ParticleModuleTestGravity, 0x80);

	struct ParticleModuleTestImpact : ParticleModuleTest
	{
		unsigned int m_impactDirection;
		unsigned int unknown[3];
	}; assert_sizeof(ParticleModuleTestImpact, 0x80);

	struct ParticleModuleTestPos : ParticleModuleTest
	{
		unsigned int unknown[4];
	}; assert_sizeof(ParticleModuleTestPos, 0x80);

	struct ParticleModuleTestTimeInState : ParticleModuleTest
	{
		ParticleFloatRange m_timeInState;
		unsigned int unknown[2];
	}; assert_sizeof(ParticleModuleTestTimeInState, 0x80);

	union ParticleModuleTypeDef
	{
		ParticleModule moduleBase;
		ParticleModuleInitAtlas initAtlas;
		ParticleModuleInitAttributes initAttributes;
		ParticleModuleInitBeam initBeam;
		ParticleModuleInitCameraOffset initCameraOffset;
		ParticleModuleInitCloud initCloud;
		ParticleModuleInitDecal initDecal;
		ParticleModuleInitFlare initFlare;
		ParticleModuleInitGeoTrail initGeoTrail;
		ParticleModuleInitKillWrapBox initKillWrapBox;
		ParticleModuleInitLightOmni initLightOmni;
		ParticleModuleInitLightSpot initLightSpot;
		ParticleModuleInitMaterial initMaterial;
		ParticleModuleInitMirrorTexture initMirrorTexture;
		ParticleModuleInitModel initModel;
		ParticleModuleInitOcclusionQuery initOcclusionQuery;
		ParticleModuleInitOrientedSprite initOrientedSprite;
		ParticleModuleInitParticleSim initParticleSim;
		ParticleModuleUnknown11 unknown11;
		ParticleModuleInitPlayerFacing initPlayerFacing;
		ParticleModuleInitRelativeVelocity initRelativeVelocity;
		ParticleModuleInitRotation initRotation;
		ParticleModuleInitRotation3D initRotation3D;
		ParticleModuleInitRunner initRunner;
		ParticleModuleInitSound initSound;
		ParticleModuleInitSpawn initSpawn;
		ParticleModuleInitSpawnShapeBox initSpawnShapeBox;
		ParticleModuleInitSpawnShapeCylinder initSpawnShapeCylinder;
		ParticleModuleInitSpawnShapeEllipsoid initSpawnShapeEllipsoid;
		ParticleModuleInitSpawnShapeMesh initSpawnShapeMesh;
		ParticleModuleInitSpawnShapeSphere initSpawnShapeSphere;
		ParticleModuleInitTail initTail;
		ParticleModuleInitVectorField initVectorField;
		ParticleModuleInitVolumetric initVolumetric;
		ParticleModuleInitDismember initDismember;
		ParticleModuleUnknown22 unknown22;
		ParticleModuleUnknown23 unknown23;
		ParticleModuleUnknown24 unknown24;
		ParticleModuleUnknown25 unknown25;
		ParticleModuleColorGraph colorGraph;
		ParticleModuleColorLerp colorLerp;
		ParticleModuleEmissionGraph emissionGraph;
		ParticleModuleEmissiveGraph emissiveGraph;
		ParticleModuleShaderGraph shaderGraph;
		ParticleModuleForce force;
		ParticleModuleForceDragGraph forceDragGraph;
		ParticleModuleGravity gravity;
		ParticleModuleIntensityGraph intensityGraph;
		ParticleModuleTemperatureGraph temperatureGraph;
		ParticleModuleParentVelocityGraph parentVelocityGraph;
		ParticleModuleUnknown2C unknown2C;
		ParticleModulePhysicsLight physicsLight;
		ParticleModulePhysicsRayCast physicsRayCast;
		ParticleModulePositionGraph positionGraph;
		ParticleModuleRotationGraph rotationGraph;
		ParticleModuleRotationGraph3D rotationGraph3D;
		ParticleModuleScaleByDistance scaleByDistance;
		ParticleModuleSizeGraph sizeGraph;
		ParticleModuleSizeLerp sizeLerp;
		ParticleModuleVelocityGraph velocityGraph;
		ParticleModuleVectorFieldGraph vectorFieldGraph;
		ParticleModuleUnknown3C unknown3C;
		ParticleModuleTestAge testAge;
		ParticleModuleTestBirth testBirth;
		ParticleModuleTestDeath testDeath;
		ParticleModuleTestGravity testGravity;
		ParticleModuleTestImpact testImpact;
		ParticleModuleTestPos testPos;
		ParticleModuleTestTimeInState testTimeInState;
	}; assert_sizeof(ParticleModuleTypeDef, 0xE0);

	enum ParticleModuleType : std::uint16_t
	{
		PARTICLE_MODULE_INIT_ATLAS = 0x0,
		PARTICLE_MODULE_INIT_ATTRIBUTES = 0x1,
		PARTICLE_MODULE_INIT_BEAM = 0x2,
		PARTICLE_MODULE_INIT_CAMERA_OFFSET = 0x3,
		PARTICLE_MODULE_INIT_CLOUD = 0x4,
		PARTICLE_MODULE_INIT_DECAL = 0x5,
		PARTICLE_MODULE_INIT_FLARE = 0x6,
		PARTICLE_MODULE_INIT_GEO_TRAIL = 0x7,
		PARTICLE_MODULE_INIT_KILL_WRAP_BOX = 0x8,
		PARTICLE_MODULE_INIT_LIGHT_OMNI = 0x9,
		PARTICLE_MODULE_INIT_LIGHT_SPOT = 0xA,
		PARTICLE_MODULE_INIT_MATERIAL = 0xB,
		PARTICLE_MODULE_INIT_MIRROR_TEXTURE = 0xC,
		PARTICLE_MODULE_INIT_MODEL = 0xD,
		PARTICLE_MODULE_INIT_OCCLUSION_QUERY = 0xE,
		PARTICLE_MODULE_INIT_ORIENTED_SPRITE = 0xF,
		PARTICLE_MODULE_INIT_PARTICLE_SIM = 0x10,
		PARTICLE_MODULE_UNKNOWN_11 = 0x11,
		PARTICLE_MODULE_INIT_PLAYER_FACING = 0x12,
		PARTICLE_MODULE_INIT_RELATIVE_VELOCITY = 0x13,
		PARTICLE_MODULE_INIT_ROTATION = 0x14,
		PARTICLE_MODULE_INIT_ROTATION_3D = 0x15,
		PARTICLE_MODULE_INIT_RUNNER = 0x16,
		PARTICLE_MODULE_INIT_SOUND = 0x17,
		PARTICLE_MODULE_INIT_SPAWN = 0x18,
		PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX = 0x19,
		PARTICLE_MODULE_INIT_SPAWN_SHAPE_CYLINDER = 0x1A,
		PARTICLE_MODULE_INIT_SPAWN_SHAPE_ELLIPSOID = 0x1B,
		PARTICLE_MODULE_INIT_SPAWN_SHAPE_MESH = 0x1C,
		PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE = 0x1D,
		PARTICLE_MODULE_INIT_TAIL = 0x1E,
		PARTICLE_MODULE_INIT_VECTOR_FIELD = 0x1F,
		PARTICLE_MODULE_INIT_VOLUMETRIC = 0x20,
		PARTICLE_MODULE_INIT_DISMEMBER = 0x21,
		PARTICLE_MODULE_UNKNOWN_22 = 0x22,
		PARTICLE_MODULE_UNKNOWN_23 = 0x23,
		PARTICLE_MODULE_UNKNOWN_24 = 0x24,
		PARTICLE_MODULE_UNKNOWN_25 = 0x25,
		PARTICLE_MODULE_UNKNOWN_26 = 0x26,
		PARTICLE_MODULE_UNKNOWN_27 = 0x27,
		PARTICLE_MODULE_COLOR_GRAPH = 0x28,
		PARTICLE_MODULE_COLOR_LERP = 0x29,
		PARTICLE_MODULE_EMISSION_GRAPH = 0x2A,
		PARTICLE_MODULE_EMISSIVE_GRAPH = 0x2B,
		PARTICLE_MODULE_SHADER_GRAPH = 0x2C,
		PARTICLE_MODULE_FORCE = 0x2D,
		PARTICLE_MODULE_UNKNOWN_2E = 0x2E,
		PARTICLE_MODULE_FORCE_DRAG_GRAPH = 0x2F,
		PARTICLE_MODULE_GRAVITY = 0x30,
		PARTICLE_MODULE_INTENSITY_GRAPH = 0x31,
		PARTICLE_MODULE_TEMPERATURE_GRAPH = 0x32,
		PARTICLE_MODULE_PARENT_VELOCITY_GRAPH = 0x33,
		PARTICLE_MODULE_PHYSICS_LIGHT = 0x34,
		PARTICLE_MODULE_PHYSICS_RAY_CAST = 0x35,
		PARTICLE_MODULE_POSITION_GRAPH = 0x36,
		PARTICLE_MODULE_ROTATION_GRAPH = 0x37,
		PARTICLE_MODULE_ROTATION_GRAPH_3D = 0x38,
		PARTICLE_MODULE_SCALE_BY_DISTANCE = 0x39,
		PARTICLE_MODULE_SIZE_GRAPH = 0x3A,
		PARTICLE_MODULE_SIZE_LERP = 0x3B,
		PARTICLE_MODULE_VELOCITY_GRAPH = 0x3C,
		PARTICLE_MODULE_VECTOR_FIELD_GRAPH = 0x3D,
		PARTICLE_MODULE_UNKNOWN_3E = 0x3E,
		PARTICLE_MODULE_UNKNOWN_3F = 0x3F,
		PARTICLE_MODULE_TEST_AGE = 0x40,
		PARTICLE_MODULE_TEST_BIRTH = 0x41,
		PARTICLE_MODULE_TEST_DEATH = 0x42,
		PARTICLE_MODULE_TEST_GRAVITY = 0x43,
		PARTICLE_MODULE_TEST_IMPACT = 0x44,
		PARTICLE_MODULE_TEST_POS = 0x45,
		PARTICLE_MODULE_TEST_TIME_IN_STATE = 0x46,
		PARTICLE_MODULE_UNKNOWN_47 = 0x47,
		PARTICLE_MODULE_TEST_BEGIN = 0x40,
		PARTICLE_MODULE_TEST_END = 0x47,
		PARTICLE_MODULE_COUNT = 0x48,
	};

	template <std::size_t offset>
	struct ParticleModuleLinkedAssetsAt
	{
		char unknown[offset];
		ParticleLinkedAssetListDef linkedAssets;
	};

	template <std::size_t offset, std::size_t count>
	struct ParticleModuleCurvesAt
	{
		char unknown[offset];
		ParticleCurveDef curves[count];
	};

	struct ParticleModuleSpawnMeshData
	{
		char unknown0[0x40];
		ParticleSpawnMeshAssetDef* meshAssetData;
		unsigned int numMeshAssets;
	};

	struct ParticleModuleComputeData
	{
		char unknown0[0x30];
		unsigned char* data;
		unsigned int dataSize;
	};

	union ParticleModuleData
	{
		char bytes[0x110];
		ParticleModuleLinkedAssetsAt<0x8> linkedAssetsAt8;
		ParticleModuleLinkedAssetsAt<0x10> linkedAssetsAt10;
		ParticleModuleLinkedAssetsAt<0x20> linkedAssetsAt20;
		ParticleModuleLinkedAssetsAt<0x30> linkedAssetsAt30;
		ParticleModuleLinkedAssetsAt<0x50> linkedAssetsAt50;
		ParticleModuleCurvesAt<0x10, 12> curvesAt10;
		ParticleModuleCurvesAt<0x30, 6> curvesAt30;
		ParticleModuleCurvesAt<0x40, 4> curvesAt40;
		ParticleModuleCurvesAt<0x50, 6> curvesAt50;
		ParticleModuleSpawnMeshData spawnMesh;
		ParticleModuleComputeData compute;
		ParticleModuleTypeDef typed;
	}; assert_sizeof(ParticleModuleData, 0x110);

	struct ParticleModuleDef
	{
		std::uint16_t moduleType;
		unsigned char numUnknown8;
		char pad3[5];
		unsigned int* unknown8;
		ParticleModuleData moduleData;
	}; assert_sizeof(ParticleModuleDef, 0x120);
	assert_offsetof(ParticleModuleDef, moduleData, 0x10);

	struct ParticlePhysicsFXData
	{
		PhysicsFXPipeline* physicsFXPipeline;
		PhysicsFXShape* physicsFXShape;
	}; assert_sizeof(ParticlePhysicsFXData, 0x10);

	struct ParticleMarkVisuals
	{
		Material* materials[3];
	}; assert_sizeof(ParticleMarkVisuals, 0x18);

	union ParticleLinkedAssetDef
	{
		Material* material;
		XModel* model;
		ParticleSystemDef* particleSystem;
		MayhemData* mayhem;
		ParticlePhysicsFXData physicsFXData;
		FxParticleSimAnimation* particleSim;
		ParticleMarkVisuals decal;
		const char* sound;
		VectorField* vectorField;
		GfxLightDef* lightDef;
		char pad[32];
	}; assert_sizeof(ParticleLinkedAssetDef, 0x20);

	struct ParticleCurveControlPointDef
	{
		float time;
		float value;
		float invTimeDelta;
		unsigned int pad[1];
	}; assert_sizeof(ParticleCurveControlPointDef, 0x10);

	struct ParticleSpawnMeshAssetDef
	{
		unsigned int m_numVertsTotal;
		unsigned int m_numTrisTotal;
		unsigned int m_pad[2];
	}; assert_sizeof(ParticleSpawnMeshAssetDef, 0x10);

	enum ParticleScriptedInputNodeType : std::int32_t
	{
		PARTICLE_SCRIPTED_INPUT_NODE_INVALID = -1,
		PARTICLE_SCRIPTED_INPUT_NODE_KVP = 0x0,
		PARTICLE_SCRIPTED_INPUT_NODE_EMITTER_DISABLE = 0x1,
		PARTICLE_SCRIPTED_INPUT_NODE_COUNT = 0x2,
	};

	struct ParticleScriptedInputNode
	{
		ParticleScriptedInputNodeType m_type;
		unsigned int m_flags;
		unsigned int m_emitterIndex;
		unsigned int m_pad[1];
	}; assert_sizeof(ParticleScriptedInputNode, 0x10);

	enum ParticleScriptedInputKey : std::int32_t
	{
	};

	struct ParticleScriptedInputRecord
	{
		ParticleScriptedInputKey key;
		bool dirty;
		bool value;
		unsigned int pad[2];
	}; assert_sizeof(ParticleScriptedInputRecord, 0x10);

	struct ParticleScriptedInputNodeKVP : ParticleScriptedInputNode
	{
		ParticleScriptedInputRecord m_inputRecord;
	}; assert_sizeof(ParticleScriptedInputNodeKVP, 0x20);

	struct ParticleScriptedInputNodeEmitterDisable : ParticleScriptedInputNode
	{
	}; assert_sizeof(ParticleScriptedInputNodeEmitterDisable, 0x10);

	union ParticleScriptedInputNodeDef
	{
		ParticleScriptedInputNode nodeBase;
		ParticleScriptedInputNodeKVP KVP;
		ParticleScriptedInputNodeEmitterDisable emitterDisable;
	}; assert_sizeof(ParticleScriptedInputNodeDef, 0x20);

	struct WeaponCompleteDef;
	struct RumbleInfo;

	struct MayhemModel
	{
		XModel* model;
	}; assert_sizeof(MayhemModel, 0x8);

	struct MayhemTransBounds
	{
		float mins[3];
		float size[3];
	}; assert_sizeof(MayhemTransBounds, 0x18);

	struct MayhemAnimFramesSplineCompressed
	{
		char* diskQuat;
		char* diskPos;
		unsigned short* diskQuatFrames;
		unsigned short* diskPosFrames;
		unsigned short* numDiskQuatFrames;
		unsigned short* numDiskPosFrames;
		MayhemTransBounds* transBounds;
		GfxWrappedBaseBuffer quat;
		GfxWrappedBaseBuffer pos;
		unsigned int quatStride;
		unsigned int posStride;
		unsigned int totalCompressedQuatFrames;
		unsigned int totalCompressedPosFrames;
	}; assert_sizeof(MayhemAnimFramesSplineCompressed, 0xA8);

	struct MayhemAnimFramesUncompressed
	{
		char* diskQuat;
		char* diskPos;
		MayhemTransBounds* transBounds;
		GfxWrappedBaseBuffer quat;
		GfxWrappedBaseBuffer pos;
		unsigned int quatStride;
		unsigned int posStride;
	}; assert_sizeof(MayhemAnimFramesUncompressed, 0x80);

	struct MayhemDataKeysSplineCompressed
	{
		char* keys;
		unsigned short* numKeys;
		unsigned short* keyFrames;
		unsigned int totalCompressedKeyFrames;
		unsigned int numStreams;
		unsigned int keyStride;
	}; assert_sizeof(MayhemDataKeysSplineCompressed, 0x28);

	struct MayhemDataKeysUncompressed
	{
		char* keys;
		unsigned int numStreams;
		unsigned int keyStride;
	}; assert_sizeof(MayhemDataKeysUncompressed, 0x10);

	union MayhemFramesUnion
	{
		MayhemAnimFramesSplineCompressed* splineCompressedFrames;
		MayhemAnimFramesUncompressed* uncompressedFrames;
	};

	union MayhemDataChannelsUnion
	{
		MayhemDataKeysSplineCompressed* splineCompressedKeys;
		MayhemDataKeysUncompressed* uncompressedKeys;
	};

	struct MayhemAnim
	{
		MayhemFramesUnion frames;
		unsigned int numBones;
		unsigned int numFrames;
		float framerate;
		float frequency;
		unsigned int notifyCount;
		unsigned int dataChannelCount;
		bool isLooping;
		bool isSplineCompressed;
		bool quantizeQuats;
		bool quantizeTrans;
		bool quantizeChannels;
		XAnimNotifyInfo* notify;
		MayhemDataChannelsUnion dataChannels;
		char __pad0[0x10];
	}; assert_sizeof(MayhemAnim, 0x48);

	struct MayhemObject
	{
		unsigned int modelIndex;
		unsigned int animIndex;
	}; assert_sizeof(MayhemObject, 0x8);

	struct MayhemData
	{
		const char* name;
		XModel* preModel;
		XModel* postModel;
		unsigned int numModels;
		MayhemModel* models;
		unsigned int numAnims;
		MayhemAnim* anims;
		unsigned int numObjects;
		MayhemObject* objects;
		float length;
	}; assert_sizeof(MayhemData, 0x50);

	struct SoundBankListDef
	{
		XHash name;
		std::uint64_t* soundBankNames;
		unsigned short soundBankCount;
		char unknown12[0xE];
	}; assert_sizeof(SoundBankListDef, 0x20);

	struct FootstepVFX;
	struct XCompositeModelDef;
	struct ScriptableEventDef;
	struct ScriptablePartDef;

	struct XCompositeSubmodel
	{
		char unknown0[0x30];
		XModel* model;
	}; assert_sizeof(XCompositeSubmodel, 0x38);

	struct XCompositeModelPart
	{
		XModel* model;
		char unknown8[0x28];
	}; assert_sizeof(XCompositeModelPart, 0x30);

	struct XCompositeSubCompositeModel
	{
		char unknown0[0x30];
		XCompositeModelDef* compositeModel;
	}; assert_sizeof(XCompositeSubCompositeModel, 0x38);

	struct XCompositeModelDef
	{
		XHash name;
		const char* unknown8;
		XCompositeSubmodel* submodels;
		XCompositeModelPart* parts;
		XCompositeSubCompositeModel* subCompositeModels;
		int numParts;
		char unknown2C[0x4];
	}; assert_sizeof(XCompositeModelDef, 0x30);

	enum weapClass_t : std::int32_t
	{
		WEAPCLASS_UNKNOWN0 = 0x0,
		WEAPCLASS_RIFLE = 0x1,
		WEAPCLASS_SNIPER = 0x2,
		WEAPCLASS_MG = 0x3,
		WEAPCLASS_SMG = 0x4,
		WEAPCLASS_SPREAD = 0x5,
		WEAPCLASS_PISTOL = 0x6,
		WEAPCLASS_GRENADE = 0x7,
		WEAPCLASS_ROCKETLAUNCHER = 0x8,
		WEAPCLASS_TURRET = 0x9,
		WEAPCLASS_THROWINGKNIFE = 0xA,
		WEAPCLASS_NON_PLAYER = 0xB,
		WEAPCLASS_ITEM = 0xC,
		WEAPCLASS_BEAM = 0xD,
		WEAPCLASS_BALL = 0xE,
		WEAPCLASS_NONE = 0xF,
		WEAPCLASS_NUM = 0x10,
	};

	struct ScriptableEventDef;
	struct CalloutMarkerPing;
	struct XAnim_s;

	struct ScriptableEventBaseDef
	{
		XHash name;
		int flags;
		char unknownC[4];
	}; assert_sizeof(ScriptableEventBaseDef, 0x10);

	enum ScriptableEventType : std::uint32_t
	{
		SCRIPTABLE_EVENT_STATE_CHANGE = 0x0,
		SCRIPTABLE_EVENT_WAIT = 0x1,
		SCRIPTABLE_EVENT_RANDOM = 0x4,
		SCRIPTABLE_EVENT_SCRIPT = 0x5,
		SCRIPTABLE_EVENT_MODEL = 0x6,
		SCRIPTABLE_EVENT_COLLISION = 0x7,
		SCRIPTABLE_EVENT_ANIMATION = 0xA,
		SCRIPTABLE_EVENT_HIDE_SHOW_BONE = 0xB,
		SCRIPTABLE_EVENT_SPAWN_DYNENT = 0xE,
		SCRIPTABLE_EVENT_PFX = 0xF,
		SCRIPTABLE_EVENT_SOUND = 0x10,
		SCRIPTABLE_EVENT_EXPLOSION = 0x11,
		SCRIPTABLE_EVENT_LIGHT = 0x12,
		SCRIPTABLE_EVENT_SCREENSHAKE = 0x15,
		SCRIPTABLE_EVENT_PART_DAMAGE = 0x16,
		SCRIPTABLE_EVENT_APPLY_FORCE = 0x1E,
		SCRIPTABLE_EVENT_APPLY_ANGULAR_FORCE = 0x1F,
		SCRIPTABLE_EVENT_MOVE = 0x25,
	};

	enum ScriptableStateType : std::uint32_t
	{
		SCRIPTABLE_STATE_SIMPLE = 0x0,
		SCRIPTABLE_STATE_HEALTH = 0x1,
		SCRIPTABLE_STATE_SCRIPTED = 0x2,
		SCRIPTABLE_STATE_USABLE = 0x3,
	};

	enum ScriptableFlags : std::int32_t
	{
		SCRIPTABLE_FLAG_UNKNOWN_40 = 0x40,
	};

	enum ScriptablePartFlags : std::int32_t
	{
		SCRIPTABLE_PART_FLAG_SERVER_INSTANCED = 0x2,
		SCRIPTABLE_PART_FLAG_SERVER_CONTROLLED = 0x4,
	};

	struct ScriptableEventStateChangeDef
	{
		ScriptableEventBaseDef* base;
		std::uint64_t partReference;
		unsigned int stateIdx;
		char unknown14[4];
	}; assert_sizeof(ScriptableEventStateChangeDef, 0x18);

	struct ScriptableEventWaitDef
	{
		ScriptableEventBaseDef* base;
		float delayMin;
		float delayMax;
		unsigned short eventStreamBufferOffsetServer;
		unsigned short eventStreamBufferOffsetClient;
	}; assert_sizeof(ScriptableEventWaitDef, 0x18);

	struct ScriptableEventApplyForceDef
	{
		ScriptableEventBaseDef* base;
		bool worldSpace;
		bool randomRange;
		vec3_t forcePos;
		vec3_t forceVector;
		vec3_t forcePos2;
		vec3_t forceVector2;
	}; assert_sizeof(ScriptableEventApplyForceDef, 0x40);

	struct ScriptableEventApplyAngularForceDef
	{
		ScriptableEventBaseDef* base;
		bool worldSpace;
		bool randomRange;
		vec3_t forceVector;
		vec3_t forceVector2;
	}; assert_sizeof(ScriptableEventApplyAngularForceDef, 0x28);

	struct ScriptableEventMoveDef
	{
		ScriptableEventBaseDef* base;
		vec3_t originOffset;
		vec3_t angleOffset;
		float seconds;
		float secondsAccel;
		float secondsDecel;
		unsigned short eventStreamBufferOffsetServer;
		unsigned short eventStreamBufferOffsetClient;
	}; assert_sizeof(ScriptableEventMoveDef, 0x30);

	struct ScriptableEventParam;

	struct ScriptableEventParamList
	{
		unsigned int unknown0;
		unsigned int numParams;
		ScriptableEventParam* params;
	}; assert_sizeof(ScriptableEventParamList, 0x10);

	struct ScriptableEventParam
	{
		unsigned int type;
		char unknown4[4];
		union
		{
			ScriptableEventParamList list;
			const char* string;
		};
		char unknown18[0x10];
	}; assert_sizeof(ScriptableEventParam, 0x28);

	struct ScriptableEventEntry0D
	{
		char unknown0[8];
		const char* unknown8;
		scr_string_t unknown10;
		unsigned int numUnknown18;
		ScriptableEventDef* unknown18;
	}; assert_sizeof(ScriptableEventEntry0D, 0x20);

	struct ScriptableEventEntry34
	{
		Material* unknown0;
		Material* unknown8;
	}; assert_sizeof(ScriptableEventEntry34, 0x10);

	struct ScriptableEventData02
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x4];
		unsigned int numUnknown10;
		ScriptableEventParam* unknown10;
		char unknown18[0x8];
	}; assert_sizeof(ScriptableEventData02, 0x20);

	struct ScriptableEventData03
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x4];
		unsigned int numUnknown10;
		ScriptableEventParam* unknown10;
		unsigned int numUnknown20;
		char unknown1C[0x4];
		ScriptableEventDef* unknown20;
		unsigned int numUnknown30;
		char unknown2C[0x4];
		ScriptableEventDef* unknown30;
		char unknown38[0x8];
	}; assert_sizeof(ScriptableEventData03, 0x40);

	struct ScriptableEventRandomDef
	{
		ScriptableEventBaseDef* base;
		float threshold;
		unsigned int eventACount;
		ScriptableEventDef* eventsA;
		unsigned int eventBCount;
		char unknown1C[0x4];
		ScriptableEventDef* eventsB;
		unsigned short eventStreamBufferOffsetServer;
		unsigned short eventStreamBufferOffsetClient;
		char unknown2C[0x4];
	}; assert_sizeof(ScriptableEventRandomDef, 0x30);

	struct ScriptableEventScriptDef
	{
		ScriptableEventBaseDef* base;
		const char* notification;
		scr_string_t scrNotification;
		int param;
		bool doNotifyCallback;
		char unknown19[0x7];
	}; assert_sizeof(ScriptableEventScriptDef, 0x20);

	enum ScriptableModelDataType : std::uint8_t
	{
		SCRIPTABLE_MODEL_DATA_MODEL = 0x1,
		SCRIPTABLE_MODEL_DATA_COMPOSITE_MODEL = 0x2,
	};

	struct ScriptableEventModelDef
	{
		ScriptableEventBaseDef* base;
		ScriptableModelDataType dataType;
		char unknown9[0x7];
		union
		{
			XModel* model;
			XCompositeModelDef* compositeModel;
		};
		HudOutlineDef* hudOutline;
		bool neverMoves;
		bool dynamicSimulation;
		bool activatePhysics;
		char unknown23[0x5];
	}; assert_sizeof(ScriptableEventModelDef, 0x28);

	struct ScriptableEventCollisionDef
	{
		ScriptableEventBaseDef* base;
		bool aiObstacle;
		bool unknown9;
		bool neverMoves;
		bool canPush;
		bool canTouch;
		bool destroyOnExit;
		char unknownE[0x2];
		const char* collmapName;
		int clipmapCModelIndex;
		char unknown1C[0x4];
		XModel* model;
	}; assert_sizeof(ScriptableEventCollisionDef, 0x28);

	struct ScriptableEventData08
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x8];
		const char* unknown10;
		char unknown18[0x8];
	}; assert_sizeof(ScriptableEventData08, 0x20);

	struct ScriptableEventData09
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x8];
		XModel* unknown10;
	}; assert_sizeof(ScriptableEventData09, 0x18);

	struct ScriptableEventAnimationDef
	{
		ScriptableEventBaseDef* base;
		XAnimParts* animation;
		bool stateful;
		bool overrideAnimation;
		bool pauseOnExit;
		bool clientOnlyInMP;
		float startTimeMin;
		float startTimeMax;
		bool startTimeNormalized;
		float playbackRateMin;
		float playbackRateMax;
		float blendTime;
		unsigned int eventAtEndCount;
		ScriptableEventDef* eventsAtEnd;
		unsigned short eventStreamBufferOffsetClient;
		unsigned short eventStreamBufferOffsetServer;
		char unknown3C[0x14];
	}; assert_sizeof(ScriptableEventAnimationDef, 0x50);
	assert_offsetof(ScriptableEventAnimationDef, eventAtEndCount, 0x2C);

	struct ScriptableEventHideShowBoneDef
	{
		ScriptableEventBaseDef* base;
		const char* tagName;
		scr_string_t scrTagName;
		char unknown14[0x4];
		const char* unknown18;
		scr_string_t unknown20;
		bool hide;
		bool allowMissingTag;
		bool hideShowChildren;
		char unknown27;
		float unknown28;
		char unknown2C[0x4];
	}; assert_sizeof(ScriptableEventHideShowBoneDef, 0x30);

	struct ScriptableEventData0C
	{
		ScriptableEventBaseDef* base;
		const char* unknown8;
		char unknown10[0x10];
	}; assert_sizeof(ScriptableEventData0C, 0x20);

	struct ScriptableEventData0D
	{
		ScriptableEventBaseDef* base;
		unsigned int numUnknown10;
		char unknownC[0x4];
		ScriptableEventEntry0D* unknown10;
	}; assert_sizeof(ScriptableEventData0D, 0x18);

	struct ScriptableEventSpawnDynentDef
	{
		ScriptableEventBaseDef* base;
		bool stateful;
		bool unknown9;
		char unknownA[0x6];
		XModel* model;
		std::uint64_t unknown18;
		const char* tagName;
		scr_string_t scrTagName;
		char unknown2C[0x4];
		const char* unknown30;
		scr_string_t unknown38;
		bool allowCauseVelocity;
		bool allowNearestVehicleVelocity;
		bool worldSpaceLinVel;
		bool worldSpaceAngVel;
		bool randomRangeLinVel;
		bool randomRangeAngVel;
		char unknown42[0x2];
		vec3_t launchLinVel;
		vec3_t launchAngVel;
		vec3_t launchLinVel2;
		vec3_t launchAngVel2;
		unsigned short eventStreamBufferOffsetClient;
		bool allowMissingTag;
		bool useRootOnMissingTag;
		const char* effectAlias;
		FxCombinedDef effectDef;
	}; assert_sizeof(ScriptableEventSpawnDynentDef, 0x88);
	assert_offsetof(ScriptableEventSpawnDynentDef, eventStreamBufferOffsetClient, 0x74);

	struct ScriptableEventPFXDef
	{
		ScriptableEventBaseDef* base;
		bool stateful;
		char unknown9[0x7];
		scr_string_t* scrTagNames;
		char unknown18[0x8];
		unsigned int scrTagCount;
		char unknown24[0x4];
		scr_string_t* scrEndTagNames;
		char unknown30[0x8];
		unsigned int scrEndTagCount;
		char unknown3C[0x4];
		const char* unknown40;
		scr_string_t unknown48;
		bool useTagAngles;
		char unknown4D[0x3];
		const char* effectAlias;
		FxCombinedDef effectDef;
		char unknown60[0x8];
		float loopRate;
		bool oneshotLooping;
		unsigned short eventStreamBufferOffsetClient;
		bool allowMissingTag;
		bool useRootOnMissingTag;
		bool allowNearestVehicleVelocity;
		bool isViewmodel;
		bool killOnExit;
		bool useDynamicScriptedBeamLength;
		int beamBoneAxis;
		float beamLength;
		char unknown80[0x8];
	}; assert_offsetof(ScriptableEventPFXDef, effectDef, 0x58);
	assert_offsetof(ScriptableEventPFXDef, beamLength, 0x7C);
	assert_sizeof(ScriptableEventPFXDef, 0x88);

	struct ScriptableEventSoundDef
	{
		ScriptableEventBaseDef* base;
		bool stateful;
		char unknown9;
		bool looping;
		bool externalPlay;
		bool allowMissingTag;
		bool useRootOnMissingTag;
		char unknownE[0x2];
		float groundTraceLength;
		char unknown14[0xC];
		scr_string_t scrTagName;
		scr_string_t unknown24;
		std::uint64_t soundAliasHash;
		char unknown30[0x18];
	}; assert_sizeof(ScriptableEventSoundDef, 0x48);

	struct ScriptableEventExplosionDef
	{
		ScriptableEventBaseDef* base;
		const char* tagName;
		scr_string_t scrTagName;
		WeaponCompleteDef* weapon;
		float radius;
		float unknown24;
		float dmgOuter;
		float unknown2C;
		float dmgInner;
		float unknown34;
		bool unknown38;
		bool unknown39;
		bool unknown3A;
		bool unknown3B;
		bool allowMissingTag;
		bool useRootOnMissingTag;
	}; assert_sizeof(ScriptableEventExplosionDef, 0x40);
	assert_offsetof(ScriptableEventExplosionDef, allowMissingTag, 0x3C);

	struct ScriptableEventLightDef
	{
		ScriptableEventBaseDef* base;
		float intensityScaleMin;
		float intensityScaleMax;
		Curve* intensityCurve;
		unsigned short intensityCurveStreamOffset;
		float radiusMin;
		float radiusMax;
		Curve* radiusCurve;
		unsigned short radiusCurveStreamOffset;
		bool useColor;
		vec4_t colorLinearSrgb;
		Curve* colorCurve;
		unsigned short colorCurveStreamOffset;
		bool useStateTransitionTime;
		float transitionMin;
		float transitionMax;
		Curve* transitionCurve;
		unsigned short transitionCurveStreamOffset;
		unsigned short eventStreamBufferOffsetClient;
	}; assert_sizeof(ScriptableEventLightDef, 0x70);
	assert_offsetof(ScriptableEventLightDef, colorLinearSrgb, 0x34);
	assert_offsetof(ScriptableEventLightDef, eventStreamBufferOffsetClient, 0x6A);

	struct ScriptableEventData13
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x10];
		Curve* unknown18;
		char unknown20[0x18];
		Curve* unknown38;
		char unknown40[0x10];
		Curve* unknown50;
		char unknown58[0x18];
	}; assert_sizeof(ScriptableEventData13, 0x70);

	struct ScriptableEventData14
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x8];
		const char* unknown10;
		scr_string_t unknown18;
		char unknown1C[0x4];
		const char* unknown20;
		RumbleInfo* unknown28;
		char unknown30[0x8];
	}; assert_sizeof(ScriptableEventData14, 0x38);

	struct ScriptableEventScreenshakeDef
	{
		ScriptableEventBaseDef* base;
		bool stateful;
		bool isEarthquake;
		bool isScreenShake;
		const char* tagName;
		scr_string_t scrTagName;
		float duration;
		float durationFadeUp;
		float durationFadeDown;
		int radius;
		float scaleEarthquake;
		int scalePitch;
		int scaleYaw;
		int scaleRoll;
		int frequencyPitch;
		int frequencyYaw;
		int frequencyRoll;
		bool allowMissingTag;
		bool useRootOnMissingTag;
	}; assert_sizeof(ScriptableEventScreenshakeDef, 0x50);
	assert_offsetof(ScriptableEventScreenshakeDef, allowMissingTag, 0x48);

	struct ScriptableEventPartDamageDef
	{
		ScriptableEventBaseDef* base;
		std::uint64_t partReference;
		float amount;
		bool destroy;
		float amountDoT;
		float intervalDoT;
		unsigned short eventStreamBufferOffsetServer;
		unsigned short eventStreamBufferOffsetClient;
		ScriptablePartDef* part;
	}; assert_sizeof(ScriptableEventPartDamageDef, 0x30);
	assert_offsetof(ScriptableEventPartDamageDef, eventStreamBufferOffsetServer, 0x20);

	struct ScriptableEventData17
	{
		ScriptableEventBaseDef* base;
		MayhemData* unknown8;
		char unknown10[0x8];
	}; assert_sizeof(ScriptableEventData17, 0x18);

	struct ScriptableEventData1B
	{
		ScriptableEventBaseDef* base;
		unsigned int numUnknown10;
		char unknownC[0x4];
		ScriptableEventDef* unknown10;
		unsigned int numUnknown20;
		char unknown1C[0x4];
		ScriptableEventDef* unknown20;
		char unknown28[0x8];
	}; assert_sizeof(ScriptableEventData1B, 0x30);

	struct ScriptableEventData1C
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x8];
		unsigned int numUnknown18;
		char unknown14[0x4];
		ScriptableEventDef* unknown18;
		unsigned int numUnknown28;
		char unknown24[0x4];
		ScriptableEventDef* unknown28;
		char unknown30[0x8];
	}; assert_sizeof(ScriptableEventData1C, 0x38);

	struct ScriptableEventData1D
	{
		ScriptableEventBaseDef* base;
		const char* unknown8;
		scr_string_t unknown10;
		char unknown14[0x4];
		XModel* unknown18;
	}; assert_sizeof(ScriptableEventData1D, 0x20);

	struct ScriptableEventData22
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x8];
		Material* unknown10[10];
		Material* unknown60[3];
		Material* unknown78[3];
		Material* unknown90;
	}; assert_sizeof(ScriptableEventData22, 0x98);

	struct ScriptableEventData24
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x8];
		XAnimCurve* unknown10;
		char unknown18[0x10];
	}; assert_sizeof(ScriptableEventData24, 0x28);

	struct ScriptableEventData26
	{
		ScriptableEventBaseDef* base;
		const char* unknown8;
		scr_string_t unknown10;
		char unknown14[0x4];
		const char* unknown18;
		char unknown20[0x8];
		FootstepVFX* unknown28;
		FootstepVFX* unknown30;
	}; assert_sizeof(ScriptableEventData26, 0x38);

	struct ScriptableEventData28
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x1C];
		unsigned int numUnknown28;
		ScriptableEventDef* unknown28;
		char unknown30[0x8];
	}; assert_sizeof(ScriptableEventData28, 0x38);

	struct ScriptableEventData2A
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x48];
		GfxImage* unknown50;
		char unknown58[0x8];
		const char* unknown60;
		const char* unknown68;
		const char* unknown70;
		const char* unknown78;
		char unknown80[0x8];
	}; assert_sizeof(ScriptableEventData2A, 0x88);

	struct ScriptableEventData2E
	{
		ScriptableEventBaseDef* base;
		const char* unknown8;
		scr_string_t unknown10;
		char unknown14[0x4];
	}; assert_sizeof(ScriptableEventData2E, 0x18);

	struct ScriptableEventData32
	{
		ScriptableEventBaseDef* base;
		char unknown8[0x8];
		CalloutMarkerPing* unknown10;
	}; assert_sizeof(ScriptableEventData32, 0x18);

	struct ScriptableEventData34
	{
		ScriptableEventBaseDef* base;
		ScriptableEventEntry34* unknown8;
		unsigned int numUnknown8;
		scr_string_t unknown14;
	}; assert_sizeof(ScriptableEventData34, 0x18);

	struct ScriptableEventData37
	{
		ScriptableEventBaseDef* base;
		scr_string_t unknown8;
		char unknownC[0x4];
	}; assert_sizeof(ScriptableEventData37, 0x10);

	struct ScriptableEventData38
	{
		ScriptableEventBaseDef* base;
		WeaponCompleteDef* unknown8;
		char unknown10[0x8];
		Material* unknown18;
		char unknown20[0x28];
	}; assert_sizeof(ScriptableEventData38, 0x48);

	union ScriptableEventDefUnion
	{
		ScriptableEventBaseDef* base;
		ScriptableEventStateChangeDef stateChange;
		ScriptableEventWaitDef wait;
		ScriptableEventData02 type02;
		ScriptableEventData03 type03;
		ScriptableEventRandomDef random;
		ScriptableEventScriptDef script;
		ScriptableEventModelDef model;
		ScriptableEventCollisionDef collision;
		ScriptableEventData08 type08;
		ScriptableEventData09 type09;
		ScriptableEventAnimationDef animation;
		ScriptableEventHideShowBoneDef hideShowBone;
		ScriptableEventData0C type0C;
		ScriptableEventData0D type0D;
		ScriptableEventSpawnDynentDef spawnDynent;
		ScriptableEventPFXDef particleFX;
		ScriptableEventSoundDef sound;
		ScriptableEventExplosionDef explosion;
		ScriptableEventLightDef light;
		ScriptableEventData13 type13;
		ScriptableEventData14 type14;
		ScriptableEventScreenshakeDef screenshake;
		ScriptableEventPartDamageDef partDamage;
		ScriptableEventData17 type17;
		ScriptableEventData1B type1B;
		ScriptableEventData1C type1C;
		ScriptableEventApplyForceDef applyForce;
		ScriptableEventApplyAngularForceDef applyAngularForce;
		ScriptableEventMoveDef move;
		ScriptableEventData1D type1D;
		ScriptableEventData22 type22;
		ScriptableEventData24 type24;
		ScriptableEventData26 type26;
		ScriptableEventData28 type28;
		ScriptableEventData2A type2A;
		ScriptableEventData2E type2E;
		ScriptableEventData32 type32;
		ScriptableEventData34 type34;
		ScriptableEventData37 type37;
		ScriptableEventData38 type38;
		char data[0x98];
	};

	struct ScriptableEventDef
	{
		ScriptableEventBaseDef base;
		unsigned int type;
		char unknown14[4];
		ScriptableEventDefUnion data;
	}; assert_sizeof(ScriptableEventDef, 0xB0);

	struct ScriptableStateBaseDef
	{
		XHash name;
		int flags;
		char unknownC[0x4];
		unsigned int unknown10;
		unsigned int numEvents;
		ScriptableEventDef* events;
	}; assert_sizeof(ScriptableStateBaseDef, 0x20);

	struct ScriptableStateHealthDef
	{
		ScriptableStateBaseDef* base;
		XHash scriptId;
		scr_string_t scrScriptId;
		char unknown14[0x4];
		int health;
		char unknown1C[0x34];
		unsigned int numWeaponClasses;
		char unknown54[0x4];
		unsigned int* weaponClasses;
		unsigned int numWeapons;
		char unknown64[0x4];
		WeaponCompleteDef** weapons;
		int minimumDamage;
		float damagePropagationToParent;
		float damagePropagationToChild;
		float damagePropagationFromParent;
		float damagePropagationFromChild;
		char unknown84[0x4];
	}; assert_sizeof(ScriptableStateHealthDef, 0x88);

	struct ScriptableStateScriptedDef
	{
		ScriptableStateBaseDef* base;
		XHash scriptId;
		scr_string_t scrScriptId;
		char unknown14[0x4];
	}; assert_sizeof(ScriptableStateScriptedDef, 0x18);

	struct ScriptableStateUsableDef
	{
		ScriptableStateBaseDef* base;
		XHash scriptId;
		scr_string_t scrScriptId;
		char unknown14[0x4];
		float faceFOV;
		float useFOV;
		float useRadius;
		float useRadiusAuto;
		float unknown28;
		float unknown2C;
		unsigned int unknown30;
		float useRadiusDisplay;
		float unknown38;
		bool useRadiusMinimized;
		bool gotoNextStateOnUse;
		bool allowMissingTag;
		bool usableWhenObstructed;
		vec3_t useOffset;
		vec3_t angleOffset;
		unsigned int hintHoldMs;
		char unknown5C[0x4];
		scr_string_t hintTag;
		char unknown64[0x4];
		const char* hintString;
		const char* hintStringDisabled;
		const char* hintIcon;
		GfxImage* hintIconImage;
		char unknown88[0x18];
		scr_string_t unknownA0;
		unsigned int unknownA4;
	}; assert_offsetof(ScriptableStateUsableDef, hintTag, 0x60);
	assert_offsetof(ScriptableStateUsableDef, unknownA0, 0xA0);
	assert_sizeof(ScriptableStateUsableDef, 0xA8);

	union ScriptableStateDefUnion
	{
		ScriptableStateBaseDef* base;
		ScriptableStateHealthDef health;
		ScriptableStateScriptedDef scripted;
		ScriptableStateUsableDef usable;
		char data[0xA8];
	};

	struct ScriptableStateDef
	{
		ScriptableStateBaseDef base;
		unsigned int type;
		char unknown24[4];
		ScriptableStateDefUnion data;
	}; assert_sizeof(ScriptableStateDef, 0xD0);

	struct ScriptableDamageTagOverride
	{
		const char* tag;
		scr_string_t scrTag;
		char unknownC[4];
	}; assert_sizeof(ScriptableDamageTagOverride, 0x10);

	struct ScriptablePartDef
	{
		XHash name;
		scr_string_t scrName;
		char unknownC[0x4];
		int flags;
		unsigned char flatId;
		unsigned char unknown15;
		unsigned short serverInstanceFlatId;
		unsigned short serverControlledFlatId;
		unsigned char unknown1A;
		unsigned char unknown1B;
		char unknown1C[0x4];
		const char* tagName;
		scr_string_t scrTagName;
		unsigned int numStates;
		ScriptableStateDef* states;
		char unknown38[8];
		unsigned int numChildParts;
		char unknown44[4];
		unsigned char* childParts;
		unsigned int numDamageTagOverrides;
		char unknown54[4];
		ScriptableDamageTagOverride* damageTagOverrides;
		unsigned short eventStreamBufferOffsetServer;
		unsigned short eventStreamBufferOffsetClient;
		char unknown64[4];
	}; assert_offsetof(ScriptablePartDef, states, 0x30);
	assert_sizeof(ScriptablePartDef, 0x68);

	struct ScriptableDef
	{
		XHash name;
		scr_string_t unknown8;
		char unknownC[4];
		ScriptableDef* nextScriptableDef;
		int flags;
		unsigned int numRootParts;
		unsigned char* rootParts;
		ScriptablePartDef* parts;
		unsigned char* unknown30;
		char unknown38[4];
		unsigned char numParts;
		unsigned char partCount;
		unsigned char serverInstancedPartCount;
		unsigned char serverControlledPartCount;
		unsigned char* serverParts;
		unsigned char unknown48;
		unsigned char unknown49;
		char unknown4A[2];
		unsigned int maxNumDynEntPartsBase;
		char unknown50[4];
		unsigned short eventStreamSizeRequiredServer;
		unsigned short eventStreamSizeRequiredClient;
		unsigned char usablePartCount;
		unsigned char numUnknown30;
		char unknown5A[2];
		unsigned int ffMemCost;
		scr_string_t animationTreeName;
		char unknown64[0x1C];
		float networkLODRangeOverrideDistance;
		unsigned int numXModels;
		XModel** models;
		char unknown90[8];
		SndBankTransient* soundBankTransient;
		char unknownA0[8];
	}; assert_sizeof(ScriptableDef, 0xA8);
	assert_offsetof(ScriptableDef, numUnknown30, 0x59);
	assert_offsetof(ScriptableDef, networkLODRangeOverrideDistance, 0x80);
	assert_offsetof(ScriptableDef, models, 0x88);

	struct WeaponAttachment;
	struct AttachmentBlueprint;
	struct Camo;
	struct WeaponDef;
	struct NoteTrackToSoundEntry;
	struct NoteTrackToSuitSoundEntry;
	struct RumbleGraph;
	struct WeaponOffsetPatternScale;
	struct BallisticInfoCalculated;
	struct WeaponVFXPackage;
	struct ScriptableVariant;
	struct WeaponOffsetPatternDescription;
	struct TracerDef;
	struct LaserDef;
	struct Gesture;
	struct AnimOverride;
	struct SFXOverride;
	struct VFXOverride;
	struct WeaponEntityNotify;
	struct OverrideBinding;
	struct OverrideBindingList;

	enum EnergyType : std::int32_t
	{
		ENERGY_TYPE_MOVEMENT = 0x0,
		ENERGY_TYPE_DODGE = 0x1,
		ENERGY_TYPE_COUNT = 0x2,
	};

	struct AttachmentList
	{
		unsigned int attachmentCount;
		WeaponAttachment** attachments;
	}; assert_sizeof(AttachmentList, 0x10);

	enum AdsOffsetInterpolationType : std::int32_t
	{
		ADS_OFFSET_INTERP_TYPE_LINEAR = 0x0,
		ADS_OFFSET_INTERP_TYPE_EASEINOUTSINE = 0x1,
		ADS_OFFSET_INTERP_TYPE_EASEINOUTSMOOTHERSTEP = 0x2,
		ADS_OFFSET_INTERP_TYPE_EASEINCUBIC = 0x3,
		ADS_OFFSET_INTERP_TYPE_EASEOUTCUBIC = 0x4,
		ADS_OFFSET_INTERP_TYPE_EASEINQUARTIC = 0x5,
		ADS_OFFSET_INTERP_TYPE_EASEOUTQUARTIC = 0x6,
		ADS_OFFSET_INTERP_TYPE_EASEINEXPO = 0x7,
		ADS_OFFSET_INTERP_TYPE_EASEOUTEXPO = 0x8,
		ADS_OFFSET_INTERP_TYPE_COUNT = 0x9,
	};

	struct SceneZoomSettings
	{
		int adsZoomCount;
		float adsZoomFov[3];
		float adsReloadFov[3];
		int adsZoomFovTransitionTime[3];
		AdsOffsetInterpolationType adsZoomFovLerpType;
		float adsZoomInFrac;
		float adsZoomOutFrac;
		float adsFOVNVG;
		float adsReloadFovNVG;
		bool adsZoomLevelIndexResetOnToggle;
	}; assert_sizeof(SceneZoomSettings, 0x40);

	struct WeaponZoomSettings
	{
		float adsZoomFov;
		AdsOffsetInterpolationType adsZoomFovLerpType;
		float adsZoomFovXOffset;
		float adsReloadZoomFov;
		float adsReloadZoomFovXOffset;
		float adsNVGZoomFov;
		float adsNVGZoomFovXOffset;
		float adsNVGReloadZoomFov;
		float adsNVGReloadZoomFovXOffset;
		float adsZoomInFrac;
		float adsZoomOutFrac;
		bool adsZoomFovXOffsetOverride;
		bool adsReloadFovXOffsetOverride;
	}; assert_sizeof(WeaponZoomSettings, 0x30);

	struct ZoomSettings
	{
		SceneZoomSettings scene;
		WeaponZoomSettings weapon;
	}; assert_sizeof(ZoomSettings, 0x70);

	struct WeaponDamageCommon
	{
		int minDamage;
		int mid1Damage;
		int mid2Damage;
		int mid3Damage;
		int damage;
		float maxDamageRange;
		float mid1DamageRange;
		float mid2DamageRange;
		float mid3DamageRange;
		float minDamageRange;
	}; assert_sizeof(WeaponDamageCommon, 0x28);

	enum AnimDamageType : std::int32_t
	{
		ANIM_DAMAGETYPE_NONE = 0x0,
		ANIM_DAMAGETYPE_EXPLOSION_LIGHT = 0x1,
		ANIM_DAMAGETYPE_EXPLOSION = 0x2,
		ANIM_DAMAGETYPE_MELEE = 0x3,
		ANIM_DAMAGETYPE_MELEE_DOG = 0x4,
		ANIM_DAMAGETYPE_MELEE_ALIEN = 0x5,
		ANIM_DAMAGETYPE_ENERGY_BULLET = 0x6,
		ANIM_DAMAGETYPE_FIRE_EXPLOSION = 0x7,
		ANIM_DAMAGETYPE_BULLET_SM = 0x8,
		ANIM_DAMAGETYPE_BULLET_MD = 0x9,
		ANIM_DAMAGETYPE_BULLET_LG = 0xA,
		ANIM_DAMAGETYPE_FALL = 0xB,
		ANIM_DAMAGETYPE_COUNT = 0xC,
	};

	struct WeaponDamageInfo
	{
		WeaponDamageCommon damageData[3];
		AnimDamageType deathAnimDamageType;
		float terminateAtRange;
	}; assert_sizeof(WeaponDamageInfo, 0x80);

	enum scriptedAnimEvent_t : std::int32_t
	{
		SCRIPTEDANIMEVENT_POWER_ACTIVE = 0x0,
		SCRIPTEDANIMEVENT_POWER_ACTIVE_CP = 0x1,
		SCRIPTEDANIMEVENT_COUNT = 0x2,
	};

	enum weapType_t : std::int32_t
	{
		WEAPTYPE_NONE = 0x0,
		WEAPTYPE_MODEL_ONLY = 0x1,
		WEAPTYPE_BULLET = 0x2,
		WEAPTYPE_GRENADE = 0x3,
		WEAPTYPE_PROJECTILE = 0x4,
		WEAPTYPE_RIOTSHIELD = 0x5,
		WEAPTYPE_SCRIPT = 0x6,
		WEAPTYPE_SHIELD = 0x7,
		WEAPTYPE_CHARGE_SHIELD = 0x8,
		WEAPTYPE_LOCATION_SELECT = 0x9,
		WEAPTYPE_EQUIP_DEPLOY = 0xA,
		WEAPTYPE_NUM = 0xB,
	};

	enum PenetrateType : std::int32_t
	{
		PENETRATE_TYPE_NONE = 0x0,
		PENETRATE_TYPE_SMALL = 0x1,
		PENETRATE_TYPE_MEDIUM = 0x2,
		PENETRATE_TYPE_LARGE = 0x3,
		PENETRATE_TYPE_MAXIMUM = 0x4,
		PENETRATE_TYPE_TABLE_ENTRY_COUNT = 0x4,
		PENETRATE_TYPE_RICOCHET = 0x5,
		PENETRATE_TYPE_COUNT = 0x6,
	};

	enum weapInventoryType_t : std::int32_t
	{
		WEAPINVENTORY_PRIMARY = 0x0,
		WEAPINVENTORY_OFFHAND = 0x1,
		WEAPINVENTORY_ITEM = 0x2,
		WEAPINVENTORY_ALTMODE = 0x3,
		WEAPINVENTORY_EXCLUSIVE = 0x4,
		WEAPINVENTORY_SCAVENGER = 0x5,
		WEAPINVENTORY_MODEL_ONLY = 0x6,
		WEAPINVENTORYCOUNT = 0x7,
	};

	enum weapFireType_t : std::int32_t
	{
		WEAPON_FIRETYPE_FULLAUTO = 0x0,
		WEAPON_FIRETYPE_SINGLESHOT = 0x1,
		WEAPON_FIRETYPE_BURST = 0x2,
		WEAPON_FIRETYPE_DOUBLEBARREL = 0x3,
		WEAPON_FIRETYPE_DOUBLEBARREL_DUALTRIGGER = 0x4,
		WEAPON_FIRETYPE_BEAM = 0x5,
		WEAPON_FIRETYPECOUNT = 0x6,
	};

	enum turretFireType_t : std::int32_t
	{
		TURRET_SINGLE_FIRE = 0x0,
		TURRET_ALTERNATE_FIRE = 0x1,
		TURRET_FIRE_TYPE_COUNT = 0x2,
	};

	enum targetAssistType_t : std::int32_t
	{
		TARGET_ASSISTTYPPE_DEFAULT = 0x0,
		TARGET_ASSISTTYPPE_CONE = 0x1,
		TARGET_ASSISTTYPPE_COUNT = 0x2,
	};

	enum targetAssistBehavior_t : std::int32_t
	{
		TARGET_ASSISTBEHAVE_DEFAULT = 0x0,
		TARGET_ASSISTBEHAVE_DIRECT_DAMAGE = 0x1,
		TARGET_ASSISTBEHAVE_TARGET_ONLY = 0x2,
		TARGET_ASSISTBEHAVE_BEAM = 0x3,
		TARGET_ASSISTBEHAVE_SMART_PELLET = 0x4,
		TARGET_ASSISTBEHAVE_COUNT = 0x5,
	};

	enum ReloadType : std::int32_t
	{
		RELOAD_TYPE_NORMAL = 0x0,
		RELOAD_TYPE_SEGMENTED = 0x1,
		RELOAD_TYPE_MULTIPLE_BULLET = 0x2,
		RELOAD_TYPE_MULTIPLE_PERCENTAGE = 0x3,
		RELOAD_TYPE_COUNT = 0x4,
	};

	enum OffhandClass : std::int32_t
	{
		OFFHAND_CLASS_NONE = 0x0,
		OFFHAND_CLASS_FRAG_GRENADE = 0x1,
		OFFHAND_CLASS_SMOKE_GRENADE = 0x2,
		OFFHAND_CLASS_FLASH_GRENADE = 0x3,
		OFFHAND_CLASS_MOLOTOV = 0x4,
		OFFHAND_CLASS_THROWINGKNIFE = 0x5,
		OFFHAND_CLASS_SHIELD = 0x6,
		OFFHAND_CLASS_OTHER = 0x7,
		OFFHAND_CLASS_COUNT = 0x8,
	};

	enum weapStance_t : std::int32_t
	{
		WEAPSTANCE_STAND = 0x0,
		WEAPSTANCE_DUCK = 0x1,
		WEAPSTANCE_PRONE = 0x2,
		WEAPSTANCE_NUM = 0x3,
	};

	enum ReticleType : std::int32_t
	{
		RETICLE_TYPE_FOUR_SIDED = 0x0,
		RETICLE_TYPE_ONE_PIECE = 0x1,
		RETICLE_TYPE_COUNT = 0x2,
	};

	enum HitmarkerType : std::int32_t
	{
		HITMARKER_TYPE_SMALL = 0x0,
		HITMARKER_TYPE_MEDIUM = 0x1,
		HITMARKER_TYPE_LARGE = 0x2,
		HITMARKER_TYPE_COUNT = 0x3,
	};

	enum activeReticleType_t : std::int32_t
	{
		VEH_ACTIVE_RETICLE_NONE = 0x0,
		VEH_ACTIVE_RETICLE_PIP_ON_A_STICK = 0x1,
		VEH_ACTIVE_RETICLE_BOUNCING_DIAMOND = 0x2,
		VEH_ACTIVE_RETICLE_COUNT = 0x3,
	};

	enum turret3pAnimType_t : std::int32_t
	{
		TURRET_3PANIM_MOUNTED = 0x0,
		TURRET_3PANIM_MOUNTED_INPLACE = 0x1,
		TURRET_3PANIM_MOUNTED_INPLACE_LEAN = 0x2,
		TURRET_3PANIM_COUNT = 0x3,
	};

	enum ammoCounterClipType_t : std::int32_t
	{
		AMMO_COUNTER_CLIP_NONE = 0x0,
		AMMO_COUNTER_CLIP_MAGAZINE = 0x1,
		AMMO_COUNTER_CLIP_SHORTMAGAZINE = 0x2,
		AMMO_COUNTER_CLIP_SHOTGUN = 0x3,
		AMMO_COUNTER_CLIP_ROCKET = 0x4,
		AMMO_COUNTER_CLIP_BELTFED = 0x5,
		AMMO_COUNTER_CLIP_ALTWEAPON = 0x6,
		AMMO_COUNTER_CLIP_COUNT = 0x7,
	};

	enum weapOverlayReticle_t : std::int32_t
	{
		WEAPOVERLAYRETICLE_NONE = 0x0,
		WEAPOVERLAYRETICLE_CROSSHAIR = 0x1,
		WEAPOVERLAYRETICLE_NUM = 0x2,
	};

	struct ADSOverlay
	{
		Material* shaderMat;
		Material* shaderLowResMat;
		Material* shaderEMPMat;
		Material* shaderEMPLowResMat;
		GfxImage* shaderImg;
		GfxImage* shaderLowResImg;
		GfxImage* shaderEMPImg;
		GfxImage* shaderEMPLowResImg;
		bool applyVisionSet;
		weapOverlayReticle_t reticle;
		float width;
		float height;
		float widthSplitscreen;
		float heightSplitscreen;
		const char* visionSetName;
		float visionSetADSFraction;
		int visionSetBlendInTimeMs;
		int visionSetBlendOutTimeMs;
	}; assert_sizeof(ADSOverlay, 0x70);

	enum WeapOverlayInteface_t : std::int32_t
	{
		WEAPOVERLAYINTERFACE_NONE = 0x0,
		WEAPOVERLAYINTERFACE_JAVELIN = 0x1,
		WEAPOVERLAYINTERFACE_TURRETSCOPE = 0x2,
		WEAPOVERLAYINTERFACE_BINOCULARS = 0x3,
		WEAPOVERLAYINTERFACECOUNT = 0x4,
	};

	struct CommonSwaySettings
	{
		float maxAngle;
		float lerpSpeed;
		float pitchScale;
		float yawScale;
		float horizScale;
		float vertScale;
		float gunAngleScale;
	}; assert_sizeof(CommonSwaySettings, 0x1C);

	struct HipSwaySettings
	{
		CommonSwaySettings common;
		float maxAngleSteadyAim;
	}; assert_sizeof(HipSwaySettings, 0x20);

	struct AdsSwaySettings
	{
		CommonSwaySettings common;
		float swayTransitionLerpSpeed;
		float adsSwayScale[3];
	}; assert_sizeof(AdsSwaySettings, 0x2C);

	struct AdvancedHipSwaySettings
	{
		bool enabled;
		float torsoGoalSmoothSpeed;
		int torsoGoalViewSmoothDurationMs;
		vec2_t torsoGoalDeadzoneAdjustSpeed;
		RumbleGraph* torsoGoalViewSpeedToMaxDeadzone_graph;
		vec2_t torsoGoalViewSpeedToMaxDeadzone_viewspeed;
		vec2_t torsoGoalViewSpeedToMaxDeadzone_maxDeadzone;
		vec2_t torsoMass;
		vec2_t torsoSpring;
		vec2_t torsoDamper;
		int gunGoalViewSmoothDurationMs;
		RumbleGraph* gunGoalViewSpeedToOffset_graph;
		vec2_t gunGoalViewSpeedToOffset_viewspeed;
		vec2_t gunGoalViewSpeedToOffset_offset;
		vec2_t gunMass;
		vec2_t gunSpring;
		vec2_t gunDamper;
		vec3_t gunPivotPoint;
		float gunYawToRollScale;
		int fireDurationMs;
		int fireStartBlendDurationMs;
		int fireFinishBlendDurationMs;
		float fireTorsoGoalSmoothSpeed;
		float fireTorsoDeadzoneScale;
		float fireTorsoToGunDirScale;
	}; assert_sizeof(AdvancedHipSwaySettings, 0xA8);

	struct SwaySettings
	{
		HipSwaySettings hip;
		AdsSwaySettings ads;
		AdvancedHipSwaySettings adv;
		float shellShockScale;
		bool overrideHip;
		bool overrideAds;
	}; assert_sizeof(SwaySettings, 0x100);

	enum weaponIconRatioType_t : std::int32_t
	{
		WEAPON_ICON_RATIO_1TO1 = 0x0,
		WEAPON_ICON_RATIO_2TO1 = 0x1,
		WEAPON_ICON_RATIO_4TO1 = 0x2,
		WEAPON_ICON_RATIO_COUNT = 0x3,
	};

	enum weapProjExposion_t : std::int32_t
	{
		WEAPPROJEXP_GRENADE = 0x0,
		WEAPPROJEXP_ROCKET = 0x1,
		WEAPPROJEXP_FLASHBANG = 0x2,
		WEAPPROJEXP_MOLOTOV = 0x3,
		WEAPPROJEXP_NONE = 0x4,
		WEAPPROJEXP_DUD = 0x5,
		WEAPPROJEXP_SMOKE = 0x6,
		WEAPPROJEXP_HEAVY = 0x7,
		WEAPPROJEXP_NUM = 0x8,
	};

	enum WeapStickinessType : std::int32_t
	{
		WEAPSTICKINESS_NONE = 0x0,
		WEAPSTICKINESS_ALL = 0x1,
		WEAPSTICKINESS_ALL_ORIENT = 0x2,
		WEAPSTICKINESS_GROUND = 0x3,
		WEAPSTICKINESS_GROUND_WITH_YAW = 0x4,
		WEAPSTICKINESS_GROUND_ORIENT = 0x5,
		WEAPSTICKINESS_KNIFE = 0x6,
		WEAPSTICKINESS_COUNT = 0x7,
	};

	enum guidedMissileType_t : std::int32_t
	{
		MISSILE_GUIDANCE_NONE = 0x0,
		MISSILE_GUIDANCE_SIDEWINDER = 0x1,
		MISSILE_GUIDANCE_HELLFIRE = 0x2,
		MISSILE_GUIDANCE_JAVELIN = 0x3,
		MISSILE_GUIDANCE_ROBOTECH = 0x4,
		MISSILE_GUIDANCE_SOFTLOCKON = 0x5,
		MISSILE_GUIDANCE_COUNT = 0x6,
	};

	enum WeaponOffsetBlendInterpolationType : std::int32_t
	{
		WOBIT_LINEAR = 0x0,
		WOBIT_CUBIC_EASE_IN = 0x1,
		WOBIT_CUBIC_EASE_OUT = 0x2,
		WOBIT_QUARTIC_EASE_IN = 0x3,
		WOBIT_QUARTIC_EASE_OUT = 0x4,
		WOBIT_EXPONENTIAL_EASE_IN = 0x5,
		WOBIT_EXPONENTIAL_EASE_OUT = 0x6,
		NUM_WEAPON_OFFSET_BLEND_INTERPOLATION_TYPES = 0x7,
	};

	struct WeaponOffsetCurveDescription
	{
		float blendTime;
		float decayTime;
		float shotDecayFireTimeFrac;
		float holdTime;
		float adsFractionBegin;
		float adsFractionEnd;
		WeaponOffsetBlendInterpolationType interpType;
		WeaponOffsetBlendInterpolationType interpTypeOut;
	}; assert_sizeof(WeaponOffsetCurveDescription, 0x20);

	enum tracerStyle_t : std::int32_t
	{
		TRACERSTYLE_TRACER = 0x0,
		TRACERSTYLE_BEAM = 0x1,
		TRACERSTYLE_NUM = 0x2,
	};

	enum offhandShieldMaxSpeed_t : std::int32_t
	{
		WEAP_OFFHAND_SHIELD_SPEED_WALK = 0x0,
		WEAP_OFFHAND_SHIELD_SPEED_RUN = 0x1,
		WEAP_OFFHAND_SHIELD_SPEED_SPRINT = 0x2,
		WEAP_OFFHAND_SHIELD_SPEED_COUNT = 0x3,
	};

	enum offhandShieldButton_t : std::int32_t
	{
		WEAP_OFFHAND_SHIELD_BUTTON_DEFAULT = 0x0,
		WEAP_OFFHAND_SHIELD_BUTTON_ADS = 0x1,
		WEAP_OFFHAND_SHIELD_BUTTON_COUNT = 0x2,
	};

	struct LaserSettings
	{
		bool forceLaserOn;
		bool localPlayerADSLaserEnabled;
		bool localPlayerHipLaserEnabled;
		bool localPlayerNVGADSLaserEnabled;
		bool localPlayerNVGHipLaserEnabled;
		bool remotePlayerADSLaserEnabled;
		bool remotePlayerHipLaserEnabled;
		bool remotePlayerNVGADSLaserEnabled;
		bool remotePlayerNVGHipLaserEnabled;
		bool laserViewCenterInAds;
	}; assert_sizeof(LaserSettings, 0xA);

	enum DualWieldType : std::int32_t
	{
		DUAL_WIELD_TYPE_DEFAULT = 0x0,
		DUAL_WIELD_TYPE_ALT_MODE = 0x1,
		DUAL_WIELD_TYPE_COUNT = 0x2,
	};

	enum WeapDetonateType : std::int32_t
	{
		DETONATE_TYPE_NONE = 0x0,
		DETONATE_TYPE_GESTURE = 0x1,
		DETONATE_TYPE_VIEWMODEL = 0x2,
		DETONATE_TYPE_COUNT = 0x3,
	};

	enum GrenadeRotationDirection : std::int32_t
	{
		GRD_RANDOM = 0x0,
		GRD_CLOCKWISE = 0x1,
		GRD_COUNTERCLOCKWISE = 0x2,
		GRD_COUNT = 0x3,
	};

	struct GrenadeRotationParams
	{
		float initialPitch;
		float initialYaw;
		float initialRoll;
		GrenadeRotationDirection rotationPitchDir;
		int rotationPitchMin;
		int rotationPitchMax;
		GrenadeRotationDirection rotationYawDir;
		int rotationYawMin;
		int rotationYawMax;
		GrenadeRotationDirection rotationRollDir;
		int rotationRollMin;
		int rotationRollMax;
		bool rotate;
	}; assert_sizeof(GrenadeRotationParams, 0x34);

	enum WeaponSlot : std::int32_t
	{
		WEAPON_SLOT_NONE = 0x0,
		WEAPON_SLOT_PRIMARY = 0x1,
		WEAPON_SLOT_HEAVY = 0x2,
		WEAPON_SLOT_MELEE = 0x3,
		WEAPON_SLOT_EXECUTION = 0x4,
		WEAPON_SLOT_ACCESSORY = 0x5,
		WEAPON_SLOT_NUM = 0x6,
	};

	enum CarryObjectType : std::int32_t
	{
		CARRYOBJECTTYPE_GENERIC = 0x0,
		CARRYOBJECTTYPE_HUMAN = 0x1,
		CARRYOBJECTTYPE_COUNT = 0x2,
	};

	struct CarryObjectDef
	{
		const char* name;
		CarryObjectType type;
		XModel* carryViewModel;
		XModel* carryWorldModel;
		Gesture* gesture;
		scr_string_t attachTag;
		bool allowADS;
	}; assert_sizeof(CarryObjectDef, 0x30);

	struct CarryAnimOverride
	{
		CarryObjectType carryObjectType;
		WeaponAnimPackage* animPackage;
		WeaponAnimPackage* animPackageAlt;
	}; assert_sizeof(CarryAnimOverride, 0x18);

	struct WeaponOffsetPatternScaleInfo
	{
		int numPatternScales;
		WeaponOffsetPatternScale* patternScales;
	}; assert_sizeof(WeaponOffsetPatternScaleInfo, 0x10);

	struct AdvancedIdleSettings
	{
		bool useAdvancedIdleSettings;
		bool useRandomPointsAlgorithm;
		float breathGaspScaleOverride;
		float idleSwaySetting1_HipBulletDirScale;
		float idleSwaySetting1_HipIdleSpeed;
		float idleSwaySetting1_HipWeaponMagnitudeX;
		float idleSwaySetting1_HipWeaponMagnitudeY;
		float idleSwaySetting1_HipWeaponMagnitudeZ;
		float idleSwaySetting1_HipWeaponMagnitudeF;
		float idleSwaySetting1_HipWeaponRotationOffset;
		float idleSwaySetting1_HipViewMagnitudeX;
		float idleSwaySetting1_HipViewMagnitudeY;
		float idleSwaySetting1_AdsBulletDirScale;
		float idleSwaySetting1_AdsIdleSpeed;
		float idleSwaySetting1_AdsWeaponMagnitudeX;
		float idleSwaySetting1_AdsWeaponMagnitudeY;
		float idleSwaySetting1_AdsWeaponMagnitudeZ;
		float idleSwaySetting1_AdsWeaponMagnitudeF;
		float idleSwaySetting1_AdsWeaponRotationOffset;
		float idleSwaySetting1_AdsViewMagnitudeX;
		float idleSwaySetting1_AdsViewMagnitudeY;
		float idleSwaySetting2_HipBulletDirScale;
		float idleSwaySetting2_HipIdleSpeed;
		float idleSwaySetting2_HipWeaponMagnitudeX;
		float idleSwaySetting2_HipWeaponMagnitudeY;
		float idleSwaySetting2_HipWeaponMagnitudeZ;
		float idleSwaySetting2_HipWeaponMagnitudeF;
		float idleSwaySetting2_HipWeaponRotationOffset;
		float idleSwaySetting2_HipViewMagnitudeX;
		float idleSwaySetting2_HipViewMagnitudeY;
		float idleSwaySetting2_AdsBulletDirScale;
		float idleSwaySetting2_AdsIdleSpeed;
		float idleSwaySetting2_AdsWeaponMagnitudeX;
		float idleSwaySetting2_AdsWeaponMagnitudeY;
		float idleSwaySetting2_AdsWeaponMagnitudeZ;
		float idleSwaySetting2_AdsWeaponMagnitudeF;
		float idleSwaySetting2_AdsWeaponRotationOffset;
		float idleSwaySetting2_AdsViewMagnitudeX;
		float idleSwaySetting2_AdsViewMagnitudeY;
	}; assert_sizeof(AdvancedIdleSettings, 0x98);

	struct BallisticInfo
	{
		float muzzleVelocity;
		float ballisticCoefficient;
		float diameter;
		float mass;
		float gravityFactor;
		float zeroingDistance;
		BallisticInfoCalculated* calculated;
		bool enableBallisticTrajectory;
		int lifeTimeMs;
	}; assert_sizeof(BallisticInfo, 0x28);

	struct HyperBurstInfo
	{
		float fireTimeFraction;
		int coolDownMs;
		bool enabled;
	}; assert_sizeof(HyperBurstInfo, 0xC);

	struct WeaponAdvHipSwaySettings
	{
		bool enabled;
		char unknown1[0x17];
		RumbleGraph* torsoGoalViewSpeedToMaxDeadzone_graph;
		char unknown20[0x30];
		RumbleGraph* gunGoalViewSpeedToOffset_graph;
		char unknown58[0x50];
	}; assert_sizeof(WeaponAdvHipSwaySettings, 0xA8);
	assert_offsetof(WeaponAdvHipSwaySettings, torsoGoalViewSpeedToMaxDeadzone_graph, 0x18);
	assert_offsetof(WeaponAdvHipSwaySettings, gunGoalViewSpeedToOffset_graph, 0x50);

	struct WeaponSwaySettings
	{
		char hipAndAds[0x50];
		WeaponAdvHipSwaySettings adv;
		char unknownF8[0x8];
	}; assert_sizeof(WeaponSwaySettings, 0x100);

	struct WeaponDefAnimBlock
	{
		char unknown0[0x18];
		XAnimParts* anim;
		char unknown20[0x8];
	}; assert_sizeof(WeaponDefAnimBlock, 0x28);

	struct WeaponDefRumblePair
	{
		char unknown0[0x70];
		RumbleGraph* unknown70;
		RumbleGraph* unknown78;
		char unknown80[0x18];
	}; assert_sizeof(WeaponDefRumblePair, 0x98);

	struct WeaponDefCurvePair
	{
		Curve* unknown0;
		Curve* unknown8;
		char unknown10[0x30];
	}; assert_sizeof(WeaponDefCurvePair, 0x40);

	struct WeaponDefCountedArrays
	{
		char unknown0[0x14];
		unsigned int numUnknown18;
		unsigned int* unknown18;
		unsigned int numUnknown28;
		char unknown24[0x4];
		unsigned int* unknown28;
	}; assert_sizeof(WeaponDefCountedArrays, 0x30);

	struct WeaponDefCountedBlock
	{
		char unknown0[0x8];
		WeaponDefCountedArrays unknown8;
		WeaponDefCountedArrays unknown38;
	}; assert_sizeof(WeaponDefCountedBlock, 0x68);

	struct WeaponDefRumbleEntry
	{
		scr_string_t unknown0;
		char unknown4[0x84];
		RumbleGraph* unknown88;
		Curve* unknown90;
		char unknown98[0x28];
	}; assert_sizeof(WeaponDefRumbleEntry, 0xC0);

	struct WeaponDefAnimData
	{
		char unknown0[0x84];
	}; assert_sizeof(WeaponDefAnimData, 0x84);

	struct WeaponDefAnimDataList
	{
		unsigned int numData;
		char unknown4[0x4];
		WeaponDefAnimData* data;
		char unknown10[0x8];
	}; assert_sizeof(WeaponDefAnimDataList, 0x18);

	struct WeaponDefAnimOverride
	{
		unsigned int numLists;
		char unknown4[0x4];
		WeaponDefAnimDataList* lists;
		WeaponAnimPackage* packages[4];
	}; assert_sizeof(WeaponDefAnimOverride, 0x30);

	struct WeaponDefAnimPackagePair
	{
		char unknown0[0x8];
		WeaponAnimPackage* unknown8;
		WeaponAnimPackage* unknown10;
	}; assert_sizeof(WeaponDefAnimPackagePair, 0x18);

	struct WeaponDefSFXOverride
	{
		unsigned int numLists;
		char unknown4[0x4];
		WeaponDefAnimDataList* lists;
		WeaponSFXPackage* unknown10;
		WeaponSFXPackage* unknown18;
	}; assert_sizeof(WeaponDefSFXOverride, 0x20);

	struct WeaponDefVFXOverride
	{
		unsigned int numLists;
		char unknown4[0x4];
		WeaponDefAnimDataList* lists;
		WeaponVFXPackage* unknown10;
		WeaponVFXPackage* unknown18;
	}; assert_sizeof(WeaponDefVFXOverride, 0x20);

	struct WeaponDefScriptStringEntry
	{
		scr_string_t name;
		char unknown4[0x18];
	}; assert_sizeof(WeaponDefScriptStringEntry, 0x1C);

	struct WeaponDefRumbleScriptBlock
	{
		char unknown0[0x10];
		RumbleInfo* rumble;
		WeaponDefScriptStringEntry entries[19];
		char unknown22C[0x4];
	}; assert_sizeof(WeaponDefRumbleScriptBlock, 0x230);

	struct WeaponDefIntArrays
	{
		int numUnknown8;
		char unknown4[0x4];
		unsigned int* unknown8;
		unsigned int* unknown10;
		char unknown18[0x10];
	}; assert_sizeof(WeaponDefIntArrays, 0x28);

	struct WeaponDefIntArrayBlock
	{
		char unknown0[0x20];
		WeaponDefIntArrays* unknown20;
		char unknown28[0x8];
	}; assert_sizeof(WeaponDefIntArrayBlock, 0x30);

	struct WeaponDefSmallData
	{
		char unknown0[0x10];
	}; assert_sizeof(WeaponDefSmallData, 0x10);

	struct TriggerEffect
	{
		XHash name;
		char unknown8[0x10];
	}; assert_sizeof(TriggerEffect, 0x18);

	struct WeaponAccuracyDef
	{
		XHash name;
		unsigned short knotCount;
		vec2_t* knots;
	}; assert_sizeof(WeaponAccuracyDef, 0x18);

	struct WeaponViewKickBlock
	{
		bool useNewViewKick;
		bool useAngularViewKick;
		char unknown2[0x2];
		float unknown4;
		float unknown8;
		float hipAngularViewKickDir[6];
		float hipAngularViewKickDev[6];
		float hipAngularViewKickStrengthMin[6];
		float hipAngularViewKickStrengthMax[6];
		float hipAngularViewKickPitchScale[6];
		float adsAngularViewKickDir[6];
		float adsAngularViewKickDev[6];
		float adsAngularViewKickStrengthMin[6];
		float adsAngularViewKickStrengthMax[6];
		float adsAngularViewKickPitchScale[6];
		int adsAngularViewKickBullet[6];
		bool adsAngularViewKickUseSet[6];
		char unknown11A[0x2];
		float hipViewKickReturnAccelScale;
		float adsViewKickReturnAccelScale;
		float hipViewKickReturnSpeedCurveScale;
		float adsViewKickReturnSpeedCurveScale;
		float unknown12C;
		float unknown130;
		float kickAlignedInputScalar;
		float kickOpposedInputScalar;
		float viewKickMaintainFraction;
	}; assert_sizeof(WeaponViewKickBlock, 0x140);
	assert_offsetof(WeaponViewKickBlock, hipAngularViewKickDir, 0x0C);
	assert_offsetof(WeaponViewKickBlock, adsAngularViewKickDir, 0x84);
	assert_offsetof(WeaponViewKickBlock, adsAngularViewKickUseSet, 0x114);
	assert_offsetof(WeaponViewKickBlock, hipViewKickReturnAccelScale, 0x11C);
	assert_offsetof(WeaponViewKickBlock, kickAlignedInputScalar, 0x134);

	struct WeaponGunKickBlock
	{
		bool useNewGunKick;
		bool useAngularGunKick;
		char unknown2[0x2];
		float unknown4;
		float unknown8;
		float hipAngularGunKickDir[6];
		float hipAngularGunKickDev[6];
		float hipAngularGunKickStrengthMin[6];
		float hipAngularGunKickStrengthMax[6];
		float hipAngularGunKickPitchScale[6];
		float adsAngularGunKickDir[6];
		float adsAngularGunKickDev[6];
		float adsAngularGunKickStrengthMin[6];
		float adsAngularGunKickStrengthMax[6];
		float adsAngularGunKickPitchScale[6];
		int adsAngularGunKickBullet[6];
		bool adsAngularGunKickUseSet[6];
		char unknown11A[0x2];
		float hipGunKickReturnAccelScale;
		float adsGunKickReturnAccelScale;
		float hipGunKickReturnSpeedCurveScale;
		float adsGunKickReturnSpeedCurveScale;
		float fAdsGunKickAccel;
		float fAdsGunKickSpeedMax;
		float fAdsGunKickSpeedDecay;
		float fAdsGunKickStaticDecay;
		float fHipGunKickAccel;
		float fHipGunKickSpeedMax;
		float fHipGunKickSpeedDecay;
		float fHipGunKickStaticDecay;
	}; assert_sizeof(WeaponGunKickBlock, 0x14C);
	assert_offsetof(WeaponGunKickBlock, hipAngularGunKickDir, 0x0C);
	assert_offsetof(WeaponGunKickBlock, adsAngularGunKickDir, 0x84);
	assert_offsetof(WeaponGunKickBlock, adsAngularGunKickUseSet, 0x114);
	assert_offsetof(WeaponGunKickBlock, hipGunKickReturnAccelScale, 0x11C);
	assert_offsetof(WeaponGunKickBlock, fAdsGunKickAccel, 0x12C);
	assert_offsetof(WeaponGunKickBlock, fHipGunKickAccel, 0x13C);

	struct WeaponDef
	{
		const char* szInternalName;
		XModel* models[17];
		char unknown90[0x8];
		XModel* unknown98;
		XModel* unknownA0;
		char unknownA8[0x8];
		WeaponAnimPackage* szXAnims;
		WeaponAnimPackage* unknownB8;
		WeaponAnimPackage* unknownC0;
		WeaponAnimPackage* unknownC8;
		WeaponAnimPackage* unknownD0;
		WeaponAnimPackage* unknownD8;
		XAnimParts* unknownE0;
		XAnimParts* unknownE8;
		XAnimParts* unknownF0;
		XAnimParts* unknownF8;
		WeaponDamageCommon damageData[6];
		AnimDamageType deathAnimDamageType;
		float terminateAtRange;
		char unknown1F8[0x78];
		int iFireTime;
		int iFireDelay;
		char unknown278[0x4];
		int iFireTimeAkimbo;
		char unknown280[0x20];
		const char* szModeName;
		const char* unknown2A8;
		scr_string_t* notetrackRumbleMapKeys;
		scr_string_t* notetrackRumbleMapValues;
		unsigned int* notetrackFXMapKeys;
		ParticleSystemDef** notetrackFXMapValues;
		unsigned int* notetrackFXMapTagValues;
		int playerAnimType;
		char unknown2DC[0xC];
		weapType_t weapType;
		weapClass_t weapClass;
		char unknown2F0[0x18];
		GfxImage* unknown308;
		char unknown310[0x8];
		weapFireType_t fireType;
		turretFireType_t turretFireType;
		int burstCount;
		targetAssistType_t targetAssistType;
		targetAssistBehavior_t targetAssistBehavior;
		float targetAssistRange;
		float targetAssistAngle;
		float targetAssistLosOffsetForward;
		float targetAssistLosOffsetRight;
		float targetAssistLosOffsetUp;
		bool targetAssistOnlyAvailableInAds;
		char unknown341[0x3];
		ReloadType reloadType;
		float burstFireCooldown;
		char unknown34C[0x2C];
		WeaponVFXPackage* vfxPackage;
		char unknown380[0x8];
		WeaponSFXPackage* sfxPackage;
		char unknown390[0x8];
		ScriptableVariant* unknown398;
		char unknown3A0[0x8];
		Material* unknown3A8;
		Material* unknown3B0;
		Material* unknown3B8;
		int iReticleCenterSize;
		int iReticleSideSize;
		int iReticleMinOfs;
		bool reticleCenterPulse;
		char unknown3CD[0x3];
		int iReticleShakeDuration;
		int iReticleSettleDuration;
		int iReticleNumBulletsToRapidFire;
		activeReticleType_t activeReticleType;
		bool useTurretViewmodelAnims;
		bool useTurret3pIK;
		char unknown3E2[0x2];
		turret3pAnimType_t turret3pAnimType;
		float turretFireAnimMinTime;
		vec3_t vStandOfs;
		vec3_t vStandOfsRot;
		vec3_t vStandOfsRotPivot;
		vec3_t vStandMove;
		vec3_t vStandRot;
		vec3_t strafeMove;
		vec3_t strafeRot;
		AdsOffsetInterpolationType hipOffsetLerpType;
		vec3_t vDuckedOfs;
		vec3_t vDuckedOfsRot;
		vec3_t vDuckedOfsRotPivot;
		vec3_t vDuckedMove;
		vec3_t vDuckedRot;
		vec3_t vProneOfs;
		vec3_t vProneMove;
		vec3_t vProneRot;
		float adsForwardOffset;
		float adsRoll;
		float fPosMoveRate;
		float fPosProneMoveRate;
		float fStandMoveMinSpeed;
		float fDuckedMoveMinSpeed;
		float fProneMoveMinSpeed;
		float fPosRotRate;
		float fPosProneRotRate;
		float fDuckedOfsRotRate;
		float fStandRotMinSpeed;
		float fDuckedRotMinSpeed;
		float fProneRotMinSpeed;
		float fReticleShakeMagnitude;
		float fReticleRapidFireMultiplier;
		XModel* unknown4E0;
		XModel* unknown4E8;
		GfxImage* unknown4F0;
		GfxImage* unknown4F8;
		GfxImage* unknown500;
		GfxImage* unknown508;
		Material* unknown510;
		Material* unknown518;
		bool hideWarningIcons;
		char unknown521[0x3];
		float warningIconsDelay;
		ammoCounterClipType_t ammoCounterClip;
		int iStartAmmo;
		char unknown530[0x1C];
		int iMaxAmmo;
		int shotCount;
		char unknown554[0x4];
		const char* szSharedAmmoCapName;
		int iSharedAmmoCapIndex;
		int iSharedAmmoCap;
		int iAmmoUsedPerShot;
		char unknown56C[0x14];
		int iMeleeDamage;
		int iMeleeCountToFinisher;
		bool hasMeleeFinisher;
		char unknown589[0x3];
		float autoAimRange;
		float aimAssistRange;
		float aimAssistRangeAds;
		float aimAssistPitchSlowdown;
		float aimAssistPitchSlowdownAds;
		float aimAssistYawSlowdown;
		float aimAssistYawSlowdownAds;
		float aimAssistLockonStrength;
		char unknown5AC[0x8];
		float enemyCrosshairRange;
		float unknown5B8;
		float unknown5BC;
		float unknown5C0;
		float unknown5C4;
		float unknown5C8;
		float unknown5CC;
		float unknown5D0;
		float unknown5D4;
		float unknown5D8;
		float unknown5DC;
		float unknown5E0;
		float unknown5E4;
		float unknown5E8;
		float unknown5EC;
		float sprintDurationScale;
		float sprintRestoreDelay;
		ADSOverlay overlay;
		WeapOverlayInteface_t overlayInterface;
		float fAdsBobFactor;
		float fAdsViewBobMult;
		char unknown674[0x8];
		float fAdsGunBobPitchScale;
		char unknown680[0x4];
		float fAdsGunBobTiltPitchScale;
		float fAdsGunBobTiltYawScale;
		float fAdsGunBobTiltRollScale;
		float fAdsGunBobTiltBulletDirScale;
		float fAdsGunBobTiltOffset;
		float fAdsGunBobCrouchFactor;
		char unknown69C[0x1C8];
		float fHipSpreadStandMin;
		float fHipSpreadDuckedMin;
		float fHipSpreadProneMin;
		float hipSpreadSprintMin;
		float hipSpreadInAirMin;
		float hipSpreadStandMax;
		float hipSpreadDuckedMax;
		float hipSpreadProneMax;
		float hipSpreadSprintMax;
		char unknown888[0x4];
		float fHipSpreadDecayRate;
		float fHipSpreadFireAdd;
		float fHipSpreadTurnAdd;
		float fHipSpreadMoveAdd;
		float fHipSpreadDuckedDecay;
		float fHipSpreadProneDecay;
		float hipSpreadSprintDecay;
		float hipSpreadInAirDecay;
		float fHipReticleSidePos;
		float fAdsIdleAmount;
		float fHipIdleAmount;
		float adsIdleSpeed;
		float hipIdleSpeed;
		float fIdleCrouchFactor;
		float fIdleProneFactor;
		char unknown8C8[0x8];
		float fViewMaxPitch;
		float fViewMaxYaw;
		float adsIdleLerpStartTime;
		float adsIdleLerpTime;
		bool useUninterruptedAdsIdleMotion;
		bool disableInputDrivenViewReturnDampening;
		char unknown8E2[0x2];
		float slideSpreadMin;
		float slideSpreadMax;
		float slideSpreadDecayRate;
		float slideSpreadFireAdd;
		float slideSpreadTurnAdd;
		WeaponSwaySettings swaySettings;
		char unknown9F8[0xA8];
		WeaponDefAnimBlock unknownAA0;
		WeaponDefRumblePair unknownAC8[2];
		char unknownBF8[0xB70];
		float adsFireAnimFrac;
		float fireTimerLerpToAdsScale;
		bool alwaysFireAtMaxRangeInAds;
		bool adsAlignEnabled;
		bool disableTagAlignX;
		char unknown1773[0x1];
		vec3_t adsAlignOffset;
		AdsOffsetInterpolationType adsAlignOffsetLerpType;
		AdsOffsetInterpolationType adsAlignLerpType;
		float adsMovementAnimLerpStart;
		float adsMovementAnimLerpEnd;
		float dualWieldViewModelOffset;
		float fScopeDriftDelay;
		float fScopeDriftLerpInTime;
		float fScopeDriftSteadyTime;
		float fScopeDriftLerpOutTime;
		float fScopeDriftSteadyFactor;
		float fScopeDriftUnsteadyFactor;
		weaponIconRatioType_t killIconRatio;
		int iReloadAmmoAdd;
		int iReloadStartAdd;
		bool reloadTwoRound;
		char unknown17B9[0x3];
		int ammoDropStockMin;
		int ammoDropClipPercentMin;
		int ammoDropClipPercentMax;
		float cameraShakeScale;
		int cameraShakeDuration;
		float cameraShakeRadius;
		int iExplosionRadius;
		int iExplosionRadiusMin;
		int iExplosionForceRadius;
		int iExplosionInnerDamage;
		int iExplosionOuterDamage;
		char unknown17E8[0x8];
		float bulletExplDmgMultMin;
		float bulletExplDmgMult;
		char unknown17F8[0x4];
		int iProjectileSpeed;
		int iProjectileSpeedUp;
		int iProjectileSpeedForward;
		int iProjectileActivateDist;
		int iProjectileDetonationRadius;
		float projLifetime;
		char unknown1814[0x14];
		XModel* unknown1828;
		char unknown1830[0x8];
		ParticleSystemDef* unknown1838;
		ParticleSystemDef* unknown1840;
		ParticleSystemDef* unknown1848;
		ParticleSystemDef* unknown1850;
		ParticleSystemDef* unknown1858;
		char unknown1860[0x48];
		float* parallelBounce;
		float* perpendicularBounce;
		ParticleSystemDef* unknown18B8;
		ParticleSystemDef* unknown18C0;
		ParticleSystemDef* unknown18C8;
		ParticleSystemDef* unknown18D0;
		ParticleSystemDef* unknown18D8;
		vec3_t vProjectileColor;
		guidedMissileType_t guidedMissileType;
		float maxSteeringAccel;
		int projIgnitionDelay;
		ParticleSystemDef* unknown18F8;
		float fAdsAimPitch;
		float adsInCrosshairAlphaStart;
		float adsInCrosshairAlphaEnd;
		float adsOutCrosshairAlphaStart;
		float adsOutCrosshairAlphaEnd;
		char unknown1914[0xC];
		float fAdsSpread;
		float fAdsSpreadNVG;
		float adsSpreadStartFrac;
		float adsSpreadEndFrac;
		char unknown1930[0x28];
		float hipStartingGunKickPercent;
		float hipStartingViewKickPercent;
		int adsStartingKickBullets;
		float adsStartingGunKickPercent;
		float adsStartingViewKickPercent;
		float hipEndingGunKickPercent;
		float hipEndingViewKickPercent;
		int adsEndingKickBullets;
		float adsEndingGunKickPercent;
		float adsEndingViewKickPercent;
		char unknown1980[0xC];
		float adsGunTiltOffset;
		char unknown1990[0x4];
		float hipGunTiltYawFactor;
		float hipGunTiltRollFactor;
		float hipGunTiltOffset;
		char unknown19A0[0xF0];
		WeaponViewKickBlock viewKick[2];
		WeaponGunKickBlock gunKick;
		char unknown1E5C[0x8];
		float hipSpreadStandMoveMax;
		float hipSpreadDuckedMoveMax;
		float hipSpreadProneMoveMax;
		float hipSpreadSprintMoveMax;
		float hipSpreadInAirMoveMax;
		float slideSpreadMoveMax;
		char unknown1E7C[0x4];
		WeaponDefCurvePair unknown1E80[10];
		WeaponDefCountedBlock unknown2100[4];
		WeaponDefRumbleEntry* unknown22A0;
		int numUnknown22B0;
		char unknown22AC[0x4];
		WeaponDefRumbleEntry** unknown22B0;
		char unknown22B8[0x10];
		WeaponAccuracyDef* accuracyGraphs[2];
		char unknown22D8[0x60];
		const char* szUseHintString;
		const char* dropHintString;
		char unknown2348[0x30];
		const char* szScript;
		char unknown2380[0x120];
		RumbleInfo* unknown24A0;
		RumbleInfo* unknown24A8;
		TriggerEffect* unknown24B0;
		TriggerEffect* unknown24B8;
		float heatAccumulationPerShot;
		float heatDissipationPerSecond;
		float heatSmokeStartThreshold;
		float heatSmokeStopThreshold;
		bool heatIsOpenBolt;
		char unknown24D1[0x3];
		tracerStyle_t tracerStyle;
		TracerDef* unknown24D8;
		TracerDef* unknown24E0;
		LaserDef* unknown24E8;
		LaserDef* unknown24F0;
		LaserDef* unknown24F8;
		LaserDef* unknown2500;
		bool turretADSEnabled;
		char unknown2509[0x3];
		float turretADSTime;
		float turretFov;
		float turretFovADS;
		float turretScopeZoomRate;
		float turretScopeZoomMin;
		float turretScopeZoomMax;
		float turretOverheatPenalty;
		char unknown2528[0x8];
		ParticleSystemDef* unknown2530;
		RumbleInfo* unknown2538;
		float turretBarrelSpinSpeed;
		float turretBarrelSpinUpTime;
		float turretBarrelSpinDownTime;
		char unknown254C[0x5C];
		float missileConeSoundRadiusAtTop;
		float missileConeSoundRadiusAtBase;
		float missileConeSoundHeight;
		float missileConeSoundOriginOffset;
		float missileConeSoundVolumescaleAtCore;
		float missileConeSoundVolumescaleAtEdge;
		float missileConeSoundVolumescaleCoreSize;
		float missileConeSoundPitchAtTop;
		float missileConeSoundPitchAtBottom;
		float missileConeSoundPitchTopSize;
		float missileConeSoundPitchBottomSize;
		float missileConeSoundCrossfadeTopSize;
		float missileConeSoundCrossfadeBottomSize;
		bool meleeOverrideValues;
		char unknown25DD[0x3];
		float aim_automelee_lerp;
		char unknown25E4[0x8];
		float aim_automelee_maxPitchMovement;
		float aim_automelee_maxYawMovement;
		float player_meleeHeight;
		float player_meleeWidth;
		char unknown25FC[0x24];
		Gesture* unknown2620;
		Gesture* unknown2628;
		Gesture* unknown2630;
		Gesture* unknown2638;
		Gesture* unknown2640;
		ParticleSystemDef* unknown2648;
		char unknown2650[0x10];
		RumbleInfo* unknown2660;
		char unknown2668[0x10];
		RumbleInfo* unknown2678;
		char unknown2680[0x34];
		char transientBaseViewFlags;
		char transientBaseWorldFlags;
		bool hasAnyTransientModels;
		bool blendFireAnimations;
		bool sharedAmmo;
		char unknown26B9[0x8];
		bool inheritsPerks;
		char unknown26C2[0x2];
		bool unknown26C4;
		bool unknown26C5;
		bool unknown26C6;
		char unknown26C7[0x7];
		bool unknown26CE;
		bool unknown26CF;
		char unknown26D0;
		bool crosshairColorChange;
		bool bRifleBullet;
		char unknown26D3[0x2];
		bool armorPiercing;
		char unknown26D6;
		bool bBoltAction;
		bool aimDownSight;
		bool canHoldBreath;
		bool meleeOnly;
		char unknown26DB[0x3];
		bool bRechamberWhileAds;
		bool reloadWhileAds;
		char unknown26E0[0x7];
		bool noAmmoPickup;
		char unknown26E8;
		bool cancelAutoHolsterWhenEmpty;
		char unknown26EA[0x22];
		bool flipKillIcon;
		bool bNoPartialReload;
		char unknown270E[0x32];
		XModel* unknown2740;
		char unknown2748[0xBC];
		float blurSceneAdsInFraction;
		float blurSceneAdsOutFraction;
		bool altModeSameWeapon;
		bool playAltGesturesForOffhandWeapons;
		bool turretBarrelSpinEnabled;
		bool missileConeSoundEnabled;
		bool missileConeSoundPitchshiftEnabled;
		bool missileConeSoundCrossfadeEnabled;
		bool offhandHoldIsCancelable;
		bool doNotAllowAttachmentsToOverrideSpread;
		bool useScopeDrift;
		char unknown2815;
		bool jumpSpread;
		char unknown2817[0x5];
		bool useDualFOV;
		bool showViewModelInDualFOV;
		bool syncedFOVInDualFOV;
		char unknown281F[0x9];
		Gesture* unknown2828;
		Gesture* unknown2830;
		char unknown2838[0x8];
		Gesture* unknown2840;
		Gesture* unknown2848;
		char unknown2850[0x10];
		Gesture* unknown2860;
		Gesture* unknown2868;
		char unknown2870[0x8];
		Gesture* unknown2878;
		Gesture* unknown2880;
		char unknown2888[0x5];
		bool hasAnimPackageTable;
		char unknown288E[0x2];
		ParticleSystemDef* unknown2890;
		char unknown2898[0x24];
		float chargeFireAtMaxDamageMultiplier;
		int chargeMeterEffectBoneCount;
		char unknown28C4[0x4];
		ParticleSystemDef* unknown28C8;
		char unknown28D0[0x50];
		bool chargeHudReveal;
		char unknown2921[0x7];
		RumbleInfo* unknown2928;
		char unknown2930[0x8];
		XModel* unknown2938;
		char unknown2940[0x4];
		WeaponSlot slot;
		float maxTargetAngle;
		bool spaceshipSecondaryWeapon;
		char unknown294D[0x3];
		float impulseFieldRadius;
		float impulseFieldInitialSpeed;
		float impulseFieldMaxSpeed;
		float impulseFieldAcceleration;
		float impulseFieldInAirImpulseMultiplier;
		float impulseFieldInAirImpulseMultiplierInterpTime;
		float impulseFieldSlideMultiplier;
		float impulseFieldSlideMultiplierInterpTime;
		bool impulseFieldIsPush;
		bool impulseFieldAffectsFriendlies;
		bool impulseFieldAffectsSelf;
		bool impulseFieldAffectsProne;
		bool regenerationEnabled;
		char unknown2975[0x3];
		int regenerationTimeMs;
		int regenerationAddTimeMs;
		int regenerationAmount;
		char unknown2984[0x3C];
		ParticleSystemDef* unknown29C0;
		char unknown29C8[0x10];
		unsigned int numAnimOverrides;
		char unknown29DC[0x4];
		WeaponDefAnimOverride* animOverrides;
		WeaponDefAnimPackagePair unknown29E8[5];
		unsigned int numSfxOverrides;
		char unknown2A64[0x4];
		WeaponDefSFXOverride* sfxOverrides;
		unsigned int numVfxOverrides;
		char unknown2A74[0x4];
		WeaponDefVFXOverride* vfxOverrides;
		float reactiveEmitterDelay;
		float grenadeDangerIconDistance;
		float bulletDirGunAngleModifierIdleHip;
		float bulletDirGunAngleModifierIdleAds;
		float bulletDirGunAngleModifierGunKickHip;
		float bulletDirGunAngleModifierGunKickAds;
		float bulletDirGunAngleModifierGunTiltHip;
		float bulletDirGunAngleModifierGunTiltAds;
		float viewClampPitchCatchUpTimeSec;
		float viewClampYawCatchUpTimeSec;
		bool mountTopEnable;
		bool mountTopYawClamp;
		char unknown2AAA[0x2];
		float mountTopYawMax;
		char unknown2AB0[0x10];
		float mountTopGunKickScale;
		char unknown2AC4[0x4];
		float mountTopViewKickScale;
		char unknown2ACC[0x4];
		int mountTopEnterDurationMs;
		int mountTopExitDurationMs;
		float mountTopEdgeToEyeDistanceForward;
		float mountTopEdgeToEyeDistanceAbove;
		char unknown2AE0[0x20];
		float mountSideRoll;
		float mountSideRollStartFrac;
		float mountSideRollEndFrac;
		float mountSideGunKickScale;
		char unknown2B10[0x4];
		float mountSideViewKickScale;
		char unknown2B18[0x4];
		int mountSideEnterDurationMs;
		int mountSideExitDurationMs;
		float mountSideEdgeToEyeDistanceForward;
		float mountSideEdgeToEyeDistanceAbove;
		char unknown2B2C[0x14];
		WeaponDefRumbleScriptBlock unknown2B40;
		char unknown2D70[0x50];
		WeaponDefRumbleScriptBlock unknown2DC0;
		char unknown2FF0[0xC];
		float adsFireMotionBlur;
		int adsFireMotionBlurDurationMs;
		float adsFireMotionBlurDecayExponent;
		float hipFireMotionBlur;
		int hipFireMotionBlurDurationMs;
		float hipFireMotionBlurDecayExponent;
		char unknown3014[0x14];
		float adsCameraShakeRotationScale;
		float adsCameraShakeTranslationScale;
		char unknown3030[0x94];
		WeaponDefScriptStringEntry unknown30C4[19];
		WeaponDefScriptStringEntry unknown32D8[19];
		char unknown34EC[0x4];
		WeaponDefIntArrayBlock unknown34F0;
		WeaponDefIntArrayBlock unknown3520;
		char unknown3550[0x10];
		WeaponDefSmallData* unknown3560[2];
		char unknown3570[0x1A];
		bool enableWeaponInspectEmpty;
		bool enableWeaponInspect;
		char unknown358C[0xFC];
	}; assert_sizeof(WeaponDef, 0x3688);
	assert_offsetof(WeaponDef, enableWeaponInspectEmpty, 0x358A);
	assert_offsetof(WeaponDef, enableWeaponInspect, 0x358B);
	assert_offsetof(WeaponDef, vStandOfs, 0x3EC);
	assert_offsetof(WeaponDef, vStandMove, 0x410);
	assert_offsetof(WeaponDef, vDuckedOfs, 0x444);
	assert_offsetof(WeaponDef, vProneOfs, 0x480);
	assert_offsetof(WeaponDef, fDuckedOfsRotRate, 0x4C8);
	assert_offsetof(WeaponDef, inheritsPerks, 0x26C1);
	assert_offsetof(WeaponDef, bBoltAction, 0x26D7);
	assert_offsetof(WeaponDef, aimDownSight, 0x26D8);
	assert_offsetof(WeaponDef, bRechamberWhileAds, 0x26DE);
	assert_offsetof(WeaponDef, reloadWhileAds, 0x26DF);
	assert_offsetof(WeaponDef, flipKillIcon, 0x270C);
	assert_offsetof(WeaponDef, jumpSpread, 0x2816);
	assert_offsetof(WeaponDef, useDualFOV, 0x281C);
	assert_offsetof(WeaponDef, hasAnimPackageTable, 0x288D);
	assert_offsetof(WeaponDef, swaySettings, 0x8F8);
	assert_offsetof(WeaponDef, viewKick, 0x1A90);
	assert_offsetof(WeaponDef, gunKick, 0x1D10);
	assert_offsetof(WeaponDef, hipSpreadStandMoveMax, 0x1E64);

	struct WeaponAttachmentSlot
	{
		unsigned int numAttachments;
		char unknown4[0x4];
		WeaponAttachment** attachments;
	}; assert_sizeof(WeaponAttachmentSlot, 0x10);

	struct WeaponCurveSet
	{
		Curve* curves[4];
	}; assert_sizeof(WeaponCurveSet, 0x20);

	struct WeaponCurveSetList
	{
		unsigned int numSets;
		char unknown4[0x4];
		WeaponCurveSet* sets;
	}; assert_sizeof(WeaponCurveSetList, 0x10);

	struct WeaponBlueprint
	{
		XHash name;
		char unknown8[0x8];
		const char* unknown10;
		WeaponAttachment* attachments[15];
		AttachmentBlueprint* attachmentBlueprints[15];
		GfxImage* unknown108[6];
		char unknown138[0x28];
		const char* unknown160;
		char unknown168[0x8];
		const char* unknown170;
		char unknown178[0x8];
		Camo* camo;
		ScriptBundleData bundle;
		char unknown1A8[0x20];
	}; assert_sizeof(WeaponBlueprint, 0x1C8);
	assert_offsetof(WeaponBlueprint, attachmentBlueprints, 0x90);
	assert_offsetof(WeaponBlueprint, camo, 0x180);
	assert_offsetof(WeaponBlueprint, bundle, 0x188);

	struct WeaponBlueprintData
	{
		char unknown0[0x12C];
	}; assert_sizeof(WeaponBlueprintData, 0x12C);

	struct WeaponBlueprintList
	{
		unsigned int numBlueprints;
		char unknown4[0x4];
		WeaponBlueprint** blueprints;
		WeaponBlueprintData** data;
	}; assert_sizeof(WeaponBlueprintList, 0x18);

	struct WeaponScriptStringMap
	{
		unsigned int numEntries;
		scr_string_t unknown4;
		scr_string_t* keys;
		scr_string_t* values;
	}; assert_sizeof(WeaponScriptStringMap, 0x18);

	struct WeaponImageList
	{
		unsigned int numImages;
		char unknown4[0x4];
		GfxImage** images;
	}; assert_sizeof(WeaponImageList, 0x10);

	struct WeaponCompleteDef
	{
		XHash name;
		const char* szInternalName;
		char unknown10[0x10];
		WeaponDef* weapDef;
		WeaponCompleteDef* unknown28;
		char unknown30[0x10];
		const char* szDisplayName;
		const char* unknown48;
		unsigned int* hideTags;
		WeaponAttachmentSlot attachments[15];
		WeaponCurveSetList curveSets[15];
		char unknown238[0x8];
		WeaponAttachmentSlot unknown240[15];
		WeaponBlueprintList blueprints;
		char unknown348[0x4];
		unsigned int numNotetrackSoundMappings;
		scr_string_t* notetrackSoundMapKeys;
		scr_string_t* notetrackSoundMapValues;
		unsigned int numNotetrackOverrides;
		char unknown364[0x4];
		WeaponScriptStringMap* notetrackOverrides;
		unsigned int numUnknown378;
		char unknown374[0x4];
		WeaponScriptStringMap* unknown378;
		unsigned char numUnknown388;
		char unknown381[0x7];
		unsigned long long* unknown388;
		ZoomSettings zoomSettings;
		int iAdsTransInTime;
		int iAdsTransOutTime;
		int iAdsTransInToOutTime;
		int iAdsTransOutToInTime;
		int iAdsTransInTimeAlt;
		int iAdsTransOutTimeAlt;
		int iAdsTransInToOutTimeAlt;
		int iAdsTransOutToInTimeAlt;
		int iClipSize;
		ImpactType vfxImpactType;
		char unknown428[0x4];
		int impactType;
		float penetrateMultiplier;
		char unknown434[0x4];
		Material* killIconMat;
		Material* dpadIconMat;
		Material* dpadIconInactiveMat;
		GfxImage* killIconImg;
		GfxImage* dpadIconImg;
		GfxImage* dpadIconInactiveImg;
		int ammoDropStockMax;
		bool useSceneDof;
		char unknown46D[0x3];
		float adsDofPhysicalFstop;
		float adsDofPhysicalFocusDistance;
		bool adsDofPhysicalFocalTag;
		char unknown479[0x3];
		float adsDofPhysicalReloadFstop;
		float adsDofPhysicalReloadFocusDistance;
		char unknown484[0x4];
		const char* szAltModeInactiveName;
		const char* dynamicIconAnimationName;
		char unknown498[0x8];
		const char* szLUIWeaponInfoWidgetName;
		const char* szLUIWeaponInfoWidgetTag;
		const char* szLUICrosshairWidget;
		WeaponImageList* unknown4B8;
	}; assert_sizeof(WeaponCompleteDef, 0x4C0);
	assert_offsetof(WeaponCompleteDef, iAdsTransInTimeAlt, 0x410);
	assert_offsetof(WeaponCompleteDef, impactType, 0x42C);

	struct NoteTrackToSoundEntry
	{
		unsigned int numSoundMappings;
		scr_string_t attachment;
		scr_string_t* notetrackSoundMapKeys;
		scr_string_t* notetrackSoundMapValues;
	}; assert_sizeof(NoteTrackToSoundEntry, 0x18);

	enum SuitAnimType : std::int32_t
	{
		ANIM_SUIT_HUMAN = 0x0,
		ANIM_SUIT_ROBOTIC = 0x1,
		ANIM_SUIT_C8 = 0x2,
		ANIM_SUIT_REAPER = 0x3,
		NUM_ANIM_SUIT_STATE = 0x4,
		ANIM_SUIT_INVALID = 0x4,
	};

	struct NoteTrackToSuitSoundEntry
	{
		unsigned int numSoundMappings;
		SuitAnimType suitAnimState;
		scr_string_t* notetrackSoundMapKeys;
		scr_string_t* notetrackSoundMapValues;
	}; assert_sizeof(NoteTrackToSuitSoundEntry, 0x18);

	enum WeaponOffsetBlendCurveId : std::int32_t
	{
		WOBC_HOLD_FIRE_BLEND_SLOW = 0x0,
		WOBC_HOLD_FIRE_BLEND_FAST = 0x1,
		WOBC_KICK_BLEND = 0x2,
		WOBC_SNAP_DECAY_BLEND = 0x3,
		WOBC_ADS_BLEND = 0x4,
		WOBC_ALWAYS_ON = 0x5,
		NUM_WEAPON_OFFSET_BLEND_CURVES = 0x6,
	};

	enum WeaponOffsetPatternId : std::int32_t
	{
		WOP_KEYFRAME = 0x0,
		WOP_NOISY_SINE = 0x1,
		WOP_RANDOM_SQUARE = 0x2,
		WOP_SINE = 0x3,
		NUM_WEAPON_OFFSET_PATTERNS = 0x4,
	};

	enum WeaponOffsetTransformType : std::int32_t
	{
		WOTT_VIEW_ORIGIN = 0x0,
		WOTT_VIEW_ANGLES = 0x1,
		WOTT_WEAPON_ORIGIN = 0x2,
		WOTT_WEAPON_ANGLES = 0x3,
		NUM_WEAPON_OFFSET_TRANSFORM_TYPES = 0x4,
	};

	struct WeaponOffsetPatternDescription
	{
		bool active;
		scr_string_t patternKey;
		WeaponOffsetBlendCurveId curveType;
		WeaponOffsetPatternId patternType;
		WeaponOffsetTransformType transformType;
		float frequency;
		float blendTime;
		vec3_t magnitude;
		float hipScale;
		float rotationOffset;
		float bulletDirScale;
		float fullAutoScale;
		int fullAutoBullets;
		float fullAutoDecay;
		int referenceIndex;
		int kickOrSnapDecayIndex;
	}; assert_sizeof(WeaponOffsetPatternDescription, 0x48);

	struct AnimOverride
	{
		unsigned int numBindings;
		OverrideBinding* bindings;
		WeaponAnimPackage* overrides;
		WeaponAnimPackage* overridesAlt;
	}; assert_sizeof(AnimOverride, 0x20);

	struct SFXOverride
	{
		unsigned int numBindings;
		OverrideBinding* bindings;
		WeaponSFXPackage* overrides;
		WeaponSFXPackage* overridesAlt;
	}; assert_sizeof(SFXOverride, 0x20);

	struct VFXOverride
	{
		unsigned int numBindings;
		OverrideBinding* bindings;
		WeaponVFXPackage* overrides;
		WeaponVFXPackage* overridesAlt;
	}; assert_sizeof(VFXOverride, 0x20);

	enum WeaponEntityNotifyFlags : std::int32_t
	{
		WEAP_NOTIFY_FLAG_NONE = 0x0,
		WEAP_NOFITY_FLAG_CHECK_TEAM = 0x1,
		WEAP_NOFITY_FLAG_CHECK_VISIBLE = 0x2,
	};

	struct WeaponEntityNotify
	{
		WeaponEntityNotifyFlags flags;
		float radius;
		float height;
		float minSpeed;
	}; assert_sizeof(WeaponEntityNotify, 0x10);

	struct WeaponOffsetPatternScale
	{
		scr_string_t patternKey;
		vec3_t scale;
	}; assert_sizeof(WeaponOffsetPatternScale, 0x10);

	struct BallisticInfoCalculated
	{
		float* distances;
		float zeroingAngle;
		int numDistanceEntries;
	}; assert_sizeof(BallisticInfoCalculated, 0x10);

	struct OverrideBinding
	{
		unsigned int numBindingLists;
		OverrideBindingList* bindingLists;
		int attachmentVarIndex;
	}; assert_sizeof(OverrideBinding, 0x18);

	enum AttachmentSlot : std::int32_t
	{
		ATT_SLOT_RECEIVER = 0x0,
		ATT_SLOT_FRONT_PIECE = 0x1,
		ATT_SLOT_BACK_PIECE = 0x2,
		ATT_SLOT_MAGAZINE = 0x3,
		ATT_SLOT_OVERRIDE = 0x4,
		ATT_SLOT_MUZZLE = 0x5,
		ATT_SLOT_REAR_GRIP = 0x6,
		ATT_SLOT_TRIGGER = 0x7,
		ATT_SLOT_EXTRA = 0x8,
		ATT_SLOT_SCOPE = 0x9,
		ATT_SLOT_UNDERBARREL = 0xA,
		ATT_SLOT_MODIFIER = 0xB,
		ATT_SLOT_VISUAL = 0xC,
		ATT_SLOT_OTHER = 0xD,
		ATT_SLOT_COUNT = 0xE,
		ATT_SLOT_PRIMARY_COUNT = 0xD,
		ATT_SLOT_OTHER_COUNT = 0x10,
	};

	struct OverrideBindingList
	{
		AttachmentSlot slot;
		unsigned int attachments[16];
	}; assert_sizeof(OverrideBindingList, 0x44);

	struct ReactiveVFXPackage;

	struct WeaponVFXReactivePackages
	{
		ReactiveVFXPackage* unknown0[14];
		ReactiveVFXPackage* unknown70[14];
	}; assert_sizeof(WeaponVFXReactivePackages, 0xE0);

	struct WeaponVFXPackage;

	struct WeaponVFXPackageDefs
	{
		FxCombinedDef unknown0[20];
		WeaponVFXReactivePackages* reactivePackages;
		FxCombinedDef unknownA8[23];
		char unknown160[0x8];
		WeaponVFXPackage* unknown168;
	}; assert_sizeof(WeaponVFXPackageDefs, 0x170);

	struct WeaponVFXPackage
	{
		XHash name;
		WeaponVFXPackageDefs* vfx;
	}; assert_sizeof(WeaponVFXPackage, 0x10);

	enum VectorFieldType : std::int32_t
	{
		VECTOR_FIELD_TYPE_NONE = 0x0,
		VECTOR_FIELD_TYPE_FORCE = 0x1,
		VECTOR_FIELD_TYPE_VELOCITY = 0x2,
		VECTOR_FIELD_NUM_TYPES = 0x3,
	};

	struct VectorSubField
	{
		vec4_t* linearData;
		ExtentBounds worldBounds;
		vec3_t ds;
		unsigned int unknown2C;
		unsigned int numEntries[3];
		unsigned int flags;
		VectorFieldType type;
		unsigned int pad[3];
	}; assert_sizeof(VectorSubField, 0x50);
	assert_offsetof(VectorSubField, numEntries, 0x30);

	struct VectorField
	{
		XHash name;
		VectorSubField* subFields;
		ExtentBounds worldBounds;
		vec3_t localOrigin;
		unsigned int numSubFields;
		unsigned int pad[2];
	}; assert_sizeof(VectorField, 0x40);
	assert_offsetof(VectorField, numSubFields, 0x34);

	struct RumbleGraph
	{
		XHash name;
		vec2_t knots[16];
		unsigned short knotCount;
	}; assert_sizeof(RumbleGraph, 0x90);

	struct RumbleInfo
	{
		XHash name;
		int duration;
		float range;
		RumbleGraph* highRumbleGraph;
		RumbleGraph* lowRumbleGraph;
		RumbleGraph* leftTriggerRumbleGraph;
		RumbleGraph* rightTriggerRumbleGraph;
		bool swapTriggerRumblesOnLefty;
		bool panTriggerRumbles;
		bool fadeWithDistance;
		bool broadcast;
	}; assert_sizeof(RumbleInfo, 0x38);

	struct FootstepVFX
	{
		XHash name;
		FxCombinedDef footstepVFX[64];
		FxCombinedDef smallFootstepVFX[64];
	}; assert_sizeof(FootstepVFX, 0x408);

	struct AlwaysloadedTypedAssets
	{
		void** assets;
		unsigned int count;
		XAssetType type;
	}; assert_sizeof(AlwaysloadedTypedAssets, 0x10);

	struct AlwaysloadedFlagSet
	{
		GfxImage** images;
		unsigned int* imageFlags;
		XModelSurfs** modelSurfs;
		AlwaysloadedTypedAssets* typedAssets;
		unsigned int imageCount;
		unsigned int modelSurfCount;
		unsigned int typedAssetCount;
		unsigned int unknown2C;
	}; assert_sizeof(AlwaysloadedFlagSet, 0x30);

	struct TransientSets
	{
		unsigned int count;
		const char** names;
		unsigned int* masks;
	}; assert_sizeof(TransientSets, 0x18);

	struct StreamingItemContents
	{
		unsigned short* contents;
	};

	struct StreamingContentSet
	{
		unsigned short* contentCounts;
		StreamingItemContents* contents;
	}; assert_sizeof(StreamingContentSet, 0x10);

	struct StreamingItemCost
	{
		unsigned int costInBytes;
	};

	struct TransientCosts
	{
		StreamingContentSet streamContents;
		StreamingItemCost* streamingCosts;
		unsigned short* residentPageSizes;
		unsigned short* tempPageSizes;
		unsigned int streamingItemCount;
		unsigned int transientCostCount;
	}; assert_sizeof(TransientCosts, 0x30);

	struct ForcedStubAssetReference
	{
		const char* name;
		char type;
	}; assert_sizeof(ForcedStubAssetReference, 0x10);

	struct TransientFileReference
	{
		const char* name;
		XHash nameHash;
		char unknown10[0x8];
	}; assert_sizeof(TransientFileReference, 0x18);

	struct TransientAssetReference
	{
		const char* name;
		char type;
		unsigned int mpParentIndex;
	}; assert_sizeof(TransientAssetReference, 0x10);

	struct TransientWorldGridTileMapEntry
	{
		unsigned int unknown0;
		unsigned int unknown4;
	}; assert_sizeof(TransientWorldGridTileMapEntry, 0x8);

	struct TransientWorldGridTileMap
	{
		char unknown0[0x18];
		TransientWorldGridTileMapEntry* entries;
		char unknown20[0x19];
		unsigned char entryCount;
		char unknown3A[0x6];
	}; assert_sizeof(TransientWorldGridTileMap, 0x40);
	assert_offsetof(TransientWorldGridTileMap, entryCount, 0x39);

	struct bitarray_dynamic
	{
		unsigned int* array;
		unsigned int wordCount;
		unsigned int bitCount;
	}; assert_sizeof(bitarray_dynamic, 0x10);

	struct TransientInfo
	{
		TransientSets transientSets;
		TransientCosts transientCosts;
		ForcedStubAssetReference* forcedStubAssets;
		TransientFileReference* transientFiles;
		TransientAssetReference* transientAssets;
		TransientWorldGridTileMap* transientWorldGridTileMaps;
		SpatialPartition_Tree* transientWorldGridSpatial;
		bitarray_dynamic transientSkipLoading;
		unsigned int unknown80;
		unsigned int forcedStubAssetCount;
		unsigned int transientFileCount;
		unsigned int transientAssetCount;
		unsigned int transientWorldGridTileMapCount;
		char unknown94[0xC];
	}; assert_sizeof(TransientInfo, 0xA0);
	assert_offsetof(TransientInfo, transientSkipLoading, 0x70);
	assert_offsetof(TransientInfo, forcedStubAssetCount, 0x84);

	struct StreamingInfo
	{
		XHash name;
		AlwaysloadedFlagSet alwaysloadedFlagSet;
		TransientInfo* transientInfo;
		char unknown40[0x8];
	}; assert_sizeof(StreamingInfo, 0x48);

	enum VehiclePhysicsNetcodeType : std::int32_t
	{
		VEH_NETCODE_CLIENT_PRED = 0x0,
		VEH_NETCODE_CLIENT_AUTH = 0x1,
		VEH_NETCODE_SERVER_AUTH = 0x2,
		VEH_NETCODE_CLIENT_PRED_SB = 0x3,
	};

	enum VehiclePhysicsAnimProfile : std::int32_t
	{
		VEH_ANIMPROFILE_ATANGO = 0x0,
		VEH_ANIMPROFILE_TROMEO = 0x1,
		VEH_ANIMPROFILE_COSCAR = 0x2,
		VEH_ANIMPROFILE_STANGO = 0x3,
		VEH_ANIMPROFILE_VINDIA = 0x4,
		VEH_ANIMPROFILE_BROMEO = 0x5,
		VEH_ANIMPROFILE_BUNIFORM = 0x6,
		VEH_ANIMPROFILE_SKILO = 0x7,
		VEH_ANIMPROFILE_FOSCAR = 0x8,
		VEH_ANIMPROFILE_LBRAVO = 0x9,
		VEH_ANIMPROFILE_BLIMA = 0xA,
		VEH_ANIMPROFILE_DECHO = 0xB,
		VEH_ANIMPROFILE_TECHO = 0xC,
		VEH_ANIMPROFILE_PINDIA = 0xD,
		VEH_ANIMPROFILE_HINDIA = 0xE,
		VEH_ANIMPROFILE_ASIERRA = 0xF,
		VEH_ANIMPROFILE_TROMEOTRAC = 0x10,
		VEH_ANIMPROFILE_UMIKE = 0x11,
		VEH_ANIMPROFILE_ZUNIFORM = 0x12,
		VEH_ANIMPROFILE_MKILO = 0x13,
		VEH_ANIMPROFILE_PALFA = 0x14,
		VEH_ANIMPROFILE_WHOTEL = 0x15,
		VEH_ANIMPROFILE_FOXTROT = 0x16,
		VEH_ANIMPROFILE_ZOSCAR = 0x17,
		VEH_ANIMPROFILE_SCOOTER = 0x18,
		VEH_ANIMPROFILE_EXPANSION3 = 0x19,
		VEH_ANIMPROFILE_EXPANSION4 = 0x1A,
		VEH_ANIMPROFILE_COUNT = 0x1B,
	};

	enum VehicleWheelSpinBoneType : std::int32_t
	{
		VEH_WHEELSPIN_NONE = 0x0,
		VEH_WHEELSPIN_CHILDBONE = 0x1,
		VEH_WHEELSPIN_BONE = 0x2,
		VEH_WHEELSPIN_COUNT = 0x3,
	};

	struct VehiclePhysicsSoundGroup
	{
		SndAliasLookup alias;
		float threshold;
		float vmin;
		float vmax;
		float pmin;
		float pmax;
	}; assert_sizeof(VehiclePhysicsSoundGroup, 0x20);

	struct VehiclePhysicsVfxGroup
	{
		FootstepVFX* surfaceEffects;
		float threshold;
		float range0;
		float range1;
	}; assert_sizeof(VehiclePhysicsVfxGroup, 0x18);

	struct SpaceshipAnimParts
	{
		XAnimParts* anim[2];
	}; assert_sizeof(SpaceshipAnimParts, 0x10);

	enum VehCamZOffsetMode : std::int32_t
	{
		VEHCAM_ZMODE_WORLD = 0x0,
		VEHCAM_ZMODE_VEHICLE = 0x1,
		VEHCAM_ZMODE_VIEW = 0x2,
		VEHCAM_ZMODE_COUNT = 0x3,
	};

	enum VehicleTurretFireType : std::int32_t
	{
		VEH_TURRET_SINGLE_FIRE = 0x0,
		VEH_TURRET_DUAL_FIRE = 0x1,
		VEH_TURRET_ALT_FIRE = 0x2,
		VEH_TURRET_FIRE_TYPE_COUNT = 0x3,
	};

	struct VehiclePhysicsRevModifier
	{
		float skidSndContrib;
		float noiseAmpl;
		float sinewaveFreq;
		float sinewaveAmpl;
		float rpmMax;
		float rpmScale;
		float rpmSpeedEmaSamples;
		float inclinedThreshold;
		int gearCount;
		float inclContrib;
		float maxSpinSpeedRPMFw;
		float maxSpinSpeedRPMBw;
	}; assert_sizeof(VehiclePhysicsRevModifier, 0x30);

	struct CinematicMotionDef;
	struct MovingPlatform;

	struct VehicleModelSlot
	{
		unsigned char type;
		char unknown1[0x7];
		union { XModel* model; XCompositeModelDef* compositeModel; };
	}; assert_sizeof(VehicleModelSlot, 0x10);

	struct VehicleScriptablePart
	{
		scr_string_t unknown0;
		char unknown4[0x4];
		XCompositeModelDef* compositeModel;
		ScriptableVariant* scriptableVariant;
	}; assert_sizeof(VehicleScriptablePart, 0x18);

	struct VehicleCurveSlot
	{
		char unknown0[0x8];
		Curve* curve;
		char unknown10[0x8];
	}; assert_sizeof(VehicleCurveSlot, 0x18);

	struct VehicleCurveEntry
	{
		char unknown0[0x8];
		Curve* curve;
	}; assert_sizeof(VehicleCurveEntry, 0x10);

	struct SkeletonConstraint
	{
		char unknown0[0x6C];
	}; assert_sizeof(SkeletonConstraint, 0x6C);

	struct SkeletonConstraints
	{
		XHash name;
		SkeletonConstraint* constraints;
		unsigned int constraintCount;
		char unknown14[0x4];
	}; assert_sizeof(SkeletonConstraints, 0x18);

	struct VehicleTrickCurveSet
	{
		XAnimCurve* curves[3];
		char unknown18[0x18];
	}; assert_sizeof(VehicleTrickCurveSet, 0x30);

	struct VehicleTrickCurves
	{
		unsigned char type;
		char unknown1[0x7];
		VehicleTrickCurveSet sets[3];
	}; assert_sizeof(VehicleTrickCurves, 0x98);

	struct VehicleTrick
	{
		XHash name;
		scr_string_t unknown8;
		char unknownC[0x4];
		VehicleTrickCurves curves;
		char unknownA8[0x20];
		VehicleCurveEntry unknownC8[2];
		char unknownE8[0x10];
		ParticleSystemDef* fx;
		char unknown100[0x8];
	}; assert_sizeof(VehicleTrick, 0x108);

	struct VehicleUnknownC
	{
		char unknown0[0xC];
	}; assert_sizeof(VehicleUnknownC, 0xC);

	struct VehicleFxSet
	{
		ParticleSystemDef* fx[3];
		char unknown18[0x8];
	}; assert_sizeof(VehicleFxSet, 0x20);

	struct VehicleFxSlot
	{
		char unknown0[0x8];
		ParticleSystemDef* fx;
	}; assert_sizeof(VehicleFxSlot, 0x10);

	struct VehicleFootstepSlot
	{
		FootstepVFX* footstep;
		char unknown8[0x10];
	}; assert_sizeof(VehicleFootstepSlot, 0x18);

	struct VehicleUnknown828
	{
		char unknown0[0x50];
		ParticleSystemDef* fx;
		char unknown58[0x8];
	}; assert_sizeof(VehicleUnknown828, 0x60);

	struct VehicleSeat
	{
		const char* unknown0;
		WeaponCompleteDef* weapon;
		CameraDef* camera;
		char unknown18[0x20];
	}; assert_sizeof(VehicleSeat, 0x38);

	struct VehicleCurveGroup
	{
		char unknown0[0x18];
		VehicleCurveEntry curves[4];
	}; assert_sizeof(VehicleCurveGroup, 0x58);

	struct VehicleUnknown22F8
	{
		char unknown0[0x40];
		VehicleUnknownC* unknown40;
		char unknown48[0xC];
		unsigned int unknown40Count;
		char unknown58[0x50];
	}; assert_sizeof(VehicleUnknown22F8, 0xA8);

	struct VehiclePhysicsDef
	{
		char unknown0[0x358];
		Curve* curve358;
		Curve* curve360;
		char unknown368[0x30];
		Curve* curve398;
		Curve* curve3A0;
		Curve* curve3A8;
		char unknown3B0[0xA0];
		Curve* curve450;
		Curve* curve458;
		Curve* curve460;
		Curve* curve468;
		VehicleCurveSlot curveSlot470;
		VehicleCurveSlot curveSlot488;
		char unknown4A0[0xA8];
		VehicleTrick* tricks[14];
		char unknown5B8[0x1D8];
		VehicleUnknownC* unknown790;
		unsigned int unknown790Count;
		char unknown79C[0x8C];
		VehicleUnknown828 unknown828;
		char unknown888[0x250];
		SkeletonConstraints* skeletonConstraints;
		SkeletonConstraints* skeletonConstraintsList[14];
		char unknownB50[0x690];
		const char* unknown11E0;
		const char* unknown11E8;
		char unknown11F0[0x170];
		VehicleFootstepSlot footsteps[12];
		VehicleFxSet fxSet1480;
		VehicleFxSet fxSet14A0;
		char unknown14C0[0x8];
		VehicleFxSet fxSet14C8;
		VehicleFxSet fxSet14E8;
		VehicleFxSet fxSet1508;
		VehicleFxSet fxSet1528;
		VehicleFxSet fxSet1548;
		VehicleFxSet fxSet1568;
		char unknown1588[0x18];
		VehicleFxSet fxSet15A0;
		VehicleFxSet fxSet15C0;
		char unknown15E0[0x8];
		VehicleFxSet fxSet15E8;
		VehicleFxSet fxSet1608;
		char unknown1628[0x10];
		ParticleSystemDef* fx1638;
		char unknown1640[0x8];
	}; assert_sizeof(VehiclePhysicsDef, 0x1648);

	struct VehicleDef
	{
		XHash name;
		char unknown8[0x8];
		const char* unknown10;
		char unknown18[0xC];
		scr_string_t unknown24;
		char unknown28[0x48];
		const char* unknown70;
		char unknown78[0x10];
		VehicleModelSlot model;
		VehicleScriptablePart* scriptableParts;
		unsigned int* unknownA0;
		unsigned int scriptablePartCount;
		char unknownAC[0x4];
		ScriptableVariant* scriptableVariant;
		CameraDef* cameraB8;
		CameraDef* cameraC0;
		ScriptBundle* scriptBundle;
		char unknownD0[0x10];
		Curve* curveE0;
		char unknownE8[0x88];
		const char* unknown170;
		VehiclePhysicsDef physics;
		char unknown17C0[0xB8];
		ParticleSystemDef* fx1878;
		ParticleSystemDef* fx1880;
		char unknown1888[0x1C0];
		const char* unknown1A48;
		const char* unknown1A50;
		const char* unknown1A58;
		const char* unknown1A60;
		char unknown1A68[0x20];
		VehicleSeat seats[5];
		char unknown1BA0[0x28];
		ParticleSystemDef* fx1BC8;
		ParticleSystemDef* fx1BD0;
		char unknown1BD8[0x98];
		VehicleCurveGroup curveGroups[14];
		CinematicMotionDef* cinematicMotion;
		CinematicMotionDef* cinematicMotions[14];
		Material* material21B8;
		Material* material21C0;
		Material* material21C8;
		Material* material21D0;
		Material* material21D8;
		Material* material21E0;
		char unknown21E8[0x10];
		SndBankTransient* soundBank21F8;
		SndBankTransient* soundBank2200;
		SndBankTransient* soundBank2208;
		char unknown2210[0xE8];
		VehicleUnknown22F8 unknown22F8;
		char unknown23A0[0xD0];
		const char* unknown2470;
		const char* unknown2478;
		const char* unknown2480;
		char unknown2488[0x20];
		MovingPlatform* movingPlatform;
		VehicleFxSlot fxSlots[10];
		char unknown2550[0x8];
	}; assert_sizeof(VehicleDef, 0x2558);

	struct FxImpactTable
	{
		XHash name;
	}; assert_sizeof(FxImpactTable, 0x8);

	struct ImpactFxTableEntry
	{
		ParticleSystemDef* unknown0[2];
		ParticleSystemDef* unknown10[2];
	}; assert_sizeof(ImpactFxTableEntry, 0x20);

	struct ImpactFxTable
	{
		XHash name;
		char unknown8[8];
		ImpactFxTableEntry unknown10[64];
		ImpactFxTableEntry unknown810[23];
	}; assert_sizeof(ImpactFxTable, 0xAF0);

	struct ImpactTypeToImpactFxTable
	{
		XHash name;
		int count;
		char unknownC[4];
		const char** names;
		unsigned int* genericToRegistered;
		int registeredToGeneric[34];
		ImpactFxTable** tables;
		unsigned char* runtimeCache;
		int runtimeCacheSize;
		char unknownBC[4];
	}; assert_sizeof(ImpactTypeToImpactFxTable, 0xC0);

	struct SurfaceFxEntry
	{
		FxCombinedDef baseEffect;
		FxCombinedDef surfaceEffect[64];
	}; assert_sizeof(SurfaceFxEntry, 0x208);

	struct SurfaceFxTable
	{
		XHash name;
		SurfaceFxEntry* table;
		int numTableEntry;
		char* mapPoolBuffer;
		int mapPoolBufferSize;
	}; assert_sizeof(SurfaceFxTable, 0x28);

	struct GfxWrappedRWBuffer
	{
		char __pad0[0x60];
	};

	enum BspVersion : std::int32_t
	{
		BSP_VERSION_NAVPOWER_5_4_0 = 0xA4,
		BSP_VERSION_HAVOK_2016_2_0 = 0xA5,
		BSP_VERSION_HAVOK_VERTEX_ERROR_THRESHOLD = 0xA6,
		BSP_VERSION_EDGE_DATA = 0xA7,
		BSP_VERSION_IR_LIGHT = 0xA8,
		BSP_VERSION_CONTENTS_TO_TOOLS = 0xA9,
		BSP_VERSION_AUDIO_PROPAGATION = 0xAA,
		BSP_VERSION_EDGE_OCTREE = 0xAB,
		BSP_VERSION_HAVOK_2017_1_0 = 0xAC,
		BSP_VERSION_CHANGE_STAIRS_OVERRIDE = 0xAD,
		BSP_VERSION_SUPPORT_ALIGNED_LUMP = 0xAE,
		BSP_VERSION_EDGE_ADJACENCY = 0xAF,
		BSP_VERSION_EDGE_MANTLE_ON_OVER_FLAGS = 0xB0,
		BSP_VERSION_EDGE_QUERY_BUCKETS = 0xB1,
		BSP_VERSION_PHYSICS_DECAL = 0xB2,
		BSP_VERSION_DYNAMIC_EDGES = 0xB3,
		BSP_VERSION_DISK_AUDIO_PA_SPEAKERS = 0xB4,
		BSP_VERSION_DYNAMICLIGHTSETS = 0xB5,
		BSP_VERSION_SKYDOME_KVP_REMOVED = 0xB6,
		BSP_VERSION_DECAL_VOLUME_BLEND_MAP = 0xB7,
		BSP_VERSION_DECAL_VOLUME_NORMAL_BLEND_MODE = 0xB8,
		BSP_VERSION_HAVOK_2018_1_0 = 0xB9,
		BSP_VERSION_UMBRA_OCCLUDER_METADATA = 0xBA,
		BSP_VERSION_DECAL_VOLUME_UV_TRANFORM = 0xBB,
		BSP_VERSION_MDAO_VOLUMES = 0xBC,
		BSP_VERSION_LIGHT_COLOR_INTENSITY = 0xBD,
		BSP_VERSION_DISK_TRIANGULE_SOUP = 0xBE,
		BSP_VERSION_COLLISON_PARTITION_FIX = 0xBF,
		BSP_VERSION_RADIOMETRIC_SCALED_REMOVED = 0xC0,
		BSP_VERSION_TRANSIENT_ASSETS_REMOVED = 0xC1,
		BSP_VERSION_LGV = 0xC2,
		BSP_VERSION_TRANSIENT_GRID = 0xC3,
		BSP_VERSION_INCREASE_MAX_EDGE_OCTREE_NODE = 0xC4,
		BSP_VERSION_TRANSIENT_GLASSDEF = 0xC5,
		BSP_VERSION_LGV_ONLY = 0xC6,
		BSP_VERSION_STATIC_MODEL_COLLECTIONS = 0xC7,
		BSP_VERSION_32BIT_STATIC_MODEL_ID = 0xC8,
		BSP_VERSION_SKIPPED = 0xC9,
		BSP_VERSION_SUPER_TERRAIN = 0xCA,
		BSP_VERSION_EDGE_INDEX_INCREASE = 0xCB,
		BSP_VERSION_MORE_CLIENT_TRIGGERS = 0xCC,
		BSP_VERSION_USHORT_LIGHTMAPINDEX = 0xCD,
		BSP_VERSION_EDGE_ADJACENCY_CORRUPTION_FIX = 0xCE,
		BSP_VERSION_NORMALIZED_REFLECTION_PROBE = 0xCF,
		BSP_VERSION_CLIENT_SCRIPT_TRIGGERS = 0xD0,
		BSP_VERSION_CLIENT_TRIGGER_PRIORITY = 0xD1,
		BSP_VERSION_SURFACE_INCREASE = 0xD2,
		BSP_VERSION_HAVOK_2018_2_0 = 0xD3,
		BSP_VERSION_LIGHT_NEAR_PLANE_BIAS = 0xD4,
		BSP_VERSION_CLIENT_TRIGGER_LOCALIZATION = 0xD5,
		BSP_VERSION_SOUNDCLIP_WEAPON_ITEM_CLIP = 0xD6,
		BSP_VERSION_BSP_CURVATURE = 0xD7,
		BSP_VERSION_COLLISIONTILES = 0xD8,
		BSP_VERSION_TRISOUP_TREE = 0xD9,
		BSP_VERSION_VOLUMETRIC_FOG_HEIGHTFADE = 0xDA,
		BSP_VERSION_RUNTIME_CLUTTER = 0xDB,
		BSP_VERSION_SMODEL_COLLECTIONS_ADAPTIVE = 0xDC,
		BSP_VERSION_COMPRESSED_SUN_SHADOW = 0xDD,
		BSP_VERSION_REFLECTION_PROBE_OCTAHEDRON = 0xDE,
		BSP_VERSION_LIGHT_COLLIMATION_FACTOR = 0xDF,
		BSP_VERSION_SUPER_TERRAIN_LIGHTMAPS = 0xE0,
		BSP_VERSION_TRISOUP_TREE_ARRAYS = 0xE1,
		BSP_VERSION_SMODEL_COLLECTIONS_MODEL_VALID = 0xE2,
		BSP_VERSION_EDGE_ADJACENCY_LAYOUT = 0xE3,
		BSP_VERSION_MAP_ASSETS_TRI_CHART_INFO = 0xE4,
		BSP_VERSION_REFLECTION_PROBE_TRANSIENTS = 0xE5,
		BSP_VERSION_RPROBE_DLS_FLAG = 0xE6,
		BSP_VERSION_SKYLIGHT = 0xE7,
		BSP_VERSION_BSPINFO_EXPANDED = 0xE8,
		BSP_VERSION_SMALLER_COLLISION_TILES = 0xE9,
		BSP_VERSION_RUNTIME_CLUTTER_BOUNDS = 0xEA,
		BSP_VERSION_TRANSIENT_GLASSPIECE = 0xEB,
		BSP_VERSION_EDGE_TRANSIENTS = 0xEC,
		BSP_VERSION_PHYSICS_TRIANGLEOBJ = 0xED,
		BSP_VERSION_DECAL_VOLUME_TRANSIENTS = 0xEE,
		BSP_VERSION_CLIENT_TRIGGER_SOUNDBANK = 0xEF,
		BSP_VERSION_SMODEL_COLLECTIONS_MODEL_VALID2 = 0xF0,
		BSP_VERSION_SIMPLE_LAYERING = 0xF1,
		BSP_VERSION_CRC_FLUSH = 0xF2,
		BSP_VERSION_VOLUMETRIC_ANISO_COLOR = 0xF3,
		BSP_VERSION_WORLD_TRANSIENT_METADATA = 0xF4,
		BSP_VERSION_SUN_VOLUME = 0xF5,
		BSP_VERSION_INVALID = -1,
		OLDEST_BSP_VERSION = 0xCF,
		BSP_VERSION = 0xF3,
	};

	struct GfxWorldDpvsPlane
	{
		vec3_t normal;
		float dist;
		char type;
		char pad[3];
	}; assert_sizeof(GfxWorldDpvsPlane, 0x14);

	struct GfxWorldAabbNode
	{
		Bounds bounds;
		unsigned int startSurfIndex;
		unsigned int endSurfIndex;
		unsigned int unknown20;
		unsigned int unknown24;
		int childrenOffset;
		unsigned short childCount;
		unsigned short startSmodelIndex;
		unsigned short endSmodelIndex;
		unsigned short pad;
	}; assert_sizeof(GfxWorldAabbNode, 0x34);

	struct GfxWorldDpvsPlanes
	{
		unsigned int unknown10Count;
		unsigned int unknown18Count;
		unsigned int unknown20Count;
		char unknownC[0x4];
		GfxWorldAabbNode* unknown10;
		unsigned int* unknown18;
		unsigned short* unknown20;
	}; assert_sizeof(GfxWorldDpvsPlanes, 0x28);

	struct GfxPortal;

	struct GfxPortalWritable
	{
		bool isQueued;
		bool isAncestor;
		char recursionDepth;
		char hullPointCount;
		vec2_t* hullPoints;
		GfxPortal* queuedParent;
	}; assert_sizeof(GfxPortalWritable, 0x18);

	struct DpvsPlane
	{
		vec4_t coeffs;
	}; assert_sizeof(DpvsPlane, 0x10);

	struct GfxPortal
	{
		GfxPortalWritable writable;
		DpvsPlane plane;
		vec3_t* vertices;
		unsigned short cellIndex;
		unsigned short closeDistance;
		unsigned char vertexCount;
		vec3_t hullAxis[2];
	}; assert_sizeof(GfxPortal, 0x50);

	struct GfxCell
	{
		Bounds bounds;
		unsigned short portalCount;
		GfxPortal* portals;
	}; assert_sizeof(GfxCell, 0x28);

	struct GfxCellTransientInfo
	{
		unsigned short aabbTreeIndex;
		unsigned short transientZone;
	}; assert_sizeof(GfxCellTransientInfo, 0x4);

	struct srfTriangles_t
	{
		unsigned int posOffset;
		int displacementParmsOffset;
		unsigned short vertexCount;
		unsigned short triCount;
		unsigned int baseIndex;
	}; assert_sizeof(srfTriangles_t, 0x10);

	enum GfxSurfaceFlags : std::uint8_t
	{
		GFX_SURFACE_CASTS_SUN_SHADOW = 0x1,
		GFX_SURFACE_SUN_SHADOW_OPT_MASK = 0x3E,
	};

	struct GfxSurface
	{
		srfTriangles_t tris;
		Material* material;
		unsigned int surfDataIndex;
		unsigned short transientZone;
		unsigned short lightmapIndex;
		unsigned char flags;
	}; assert_sizeof(GfxSurface, 0x28);

	struct GfxSurfaceBounds
	{
		Bounds bounds;
		char __pad0[0x20];
	}; assert_sizeof(GfxSurfaceBounds, 0x38);

	struct GfxDrawSurfFields
	{
		unsigned __int64 indirectArgsOffset : 10;
		unsigned __int64 gpBatchIndex : 16;
		unsigned __int64 objectId : 24;
		unsigned __int64 hasGfxEntIndex : 1;
		unsigned __int64 lightmapIndex : 9;
		unsigned __int64 shadowcaster : 1;
		unsigned __int64 materialSortedIndex : 16;
		unsigned __int64 tessellation : 3;
		unsigned __int64 prepass : 2;
		unsigned __int64 viewModelRender : 1;
		unsigned __int64 lowResShading : 1;
		unsigned __int64 surfType : 4;
		unsigned __int64 primarySortKey : 6;
	};

	union GfxDrawSurf
	{
		GfxDrawSurfFields fields;
		Packed128 packed;
	}; assert_sizeof(GfxDrawSurf, 0x10);

	struct GfxWorldSurfData
	{
		unsigned int transientZone;
		unsigned int layerCount;
		unsigned int xyzOffset;
		unsigned int tangentFrameOffset;
		unsigned int lmapCoordOffset;
		unsigned int colorOffset;
		unsigned int texCoordOffset;
		unsigned int normalTransformOffset[7];
		unsigned int displacementOffset[8];
	}; assert_sizeof(GfxWorldSurfData, 0x58);


	struct GfxClutterInstancePool
	{
		unsigned int start;
		unsigned int size;
	}; assert_sizeof(GfxClutterInstancePool, 0x8);

	struct GfxStaticModelSurface
	{
		unsigned short smodelIndex;
		unsigned char lodIndex;
		unsigned char surfIndex;
	}; assert_sizeof(GfxStaticModelSurface, 0x4);

	struct GfxStaticModel
	{
		XModel* model;
		unsigned char flags;
		unsigned char firstMtlSkinIndex;
		unsigned short firstStaticModelSurfaceIndex;
	}; assert_sizeof(GfxStaticModel, 0x10);

	struct GfxClutterCollection
	{
		unsigned int maxInstanceCount;
		unsigned short smodelCollectionIndex;
		unsigned short terrainSurfaceIndex;
		unsigned short clutterLayerIndex;
		unsigned short pad;
	}; assert_sizeof(GfxClutterCollection, 0xC);

	struct GfxStaticModelCollection
	{
		unsigned int firstInstance;
		unsigned int instanceCount;
		unsigned short smodelIndex;
		unsigned short transientGfxWorldPlaced;
		unsigned short clutterIndex;
		unsigned char flags;
		char pad;
	}; assert_sizeof(GfxStaticModelCollection, 0x10);

	struct GfxStaticModelInstance
	{
		unsigned int lgvIndex_transientIndex;
	}; assert_sizeof(GfxStaticModelInstance, 0x4);

	struct GfxModelStaticIndirection
	{
		unsigned int lightingInstanceIndirection;
		unsigned short splinedModelInstanceIndex;
		unsigned short worldTransient;
	}; assert_sizeof(GfxModelStaticIndirection, 0x8);

	struct GfxLightmapTransformPacked
	{
		unsigned int topLeft_indexLow_packed;
		unsigned int bottomRight_indexHigh_packed;
	}; assert_sizeof(GfxLightmapTransformPacked, 0x8);

	struct GfxBaseSModelSurfData
	{
		vec4_t boundingBoxData;
		vec3_t boundingBoxHalfSize;
		float drawDistance;
	}; assert_sizeof(GfxBaseSModelSurfData, 0x20);

	struct GfxSModelInstanceData
	{
		int translation[3];
		unsigned short orientation[4];
		float scale;
	}; assert_sizeof(GfxSModelInstanceData, 0x18);

	struct GfxClutterCollectionGPUData
	{
		unsigned int firstInstance;
		unsigned int instanceCount;
	}; assert_sizeof(GfxClutterCollectionGPUData, 0x8);

	struct GfxStaticModelLOD
	{
		unsigned char surfOffset;
		unsigned char surfCount;
	};

	struct GfxStaticModelExpansion
	{
		unsigned short firstStaticModelSurfaceIndex;
		unsigned char numSurfs;
		unsigned char numLods;
		Bounds modelBounds;
		GfxStaticModelLOD lodInfo[6];
		float lodDist[6];
	}; assert_sizeof(GfxStaticModelExpansion, 0x40);

	enum GfxSModelSurfCullType : std::uint8_t
	{
		SMODEL_SURF_CULL_BACK_FACE = 0x1,
		SMODEL_SURF_CULL_OCCLUSION = 0x2,
		SMODEL_SURF_CULL_FRUSTUM = 0x4,
		SMODEL_SURF_CULL_SMALL_TRIANGLE = 0x8,
		SMODEL_SURF_CULL_DECAL_DEPTH_BIAS = 0x10,
		SMODEL_SURF_CULL_ENABLED = 0x20,
		SMODEL_SURF_CULL_CLUSTER = 0x40,
		SMODEL_SURF_CULL_DOUBLE_SIDED = 0x6E,
		SMODEL_SURF_CULL_DECAL_DOUBLE_SIDED = 0x7E,
		SMODEL_SURF_CULL_OPAQUE = 0xEF,
		SMODEL_SURF_CULL_DECAL = 0xFF,
	};

	enum GfxSModelSurfEmitType : std::uint8_t
	{
		SMODEL_SURF_EMIT_MAIN_VIEW = 0x1,
		SMODEL_SURF_EMIT_SHADOW = 0x2,
		SMODEL_SURF_EMIT_NONE = 0xC,
	};

	struct GfxSModelSurfMatIndirection
	{
		unsigned short smodelMaterialIndex;
		unsigned char cullType;
		unsigned char emitType;
	}; assert_sizeof(GfxSModelSurfMatIndirection, 0x4);

	struct GpuSplinedModelInstance
	{
		float modelXExtent;
		float instanceLength;
		vec3_t modelSplineOrigin;
		float distFromStartNode;
		float modelScale;
		float upDownOffset;
		float leftRightOffset;
		unsigned int segmentBegin;
		unsigned int segmentEnd;
		unsigned int spliningAxisType;
	}; assert_sizeof(GpuSplinedModelInstance, 0x30);

	struct GpuSplineSegment
	{
		float distFromStartNode;
		float length;
		vec3_t bezierEval[4];
		vec3_t entBezierDerEval[3];
		vec3_t entToAligned[3];
		vec3_t modelToWld[3];
		vec3_t modelToWld_origin;
		vec4_t bankAngleBezierEval;
	}; assert_sizeof(GpuSplineSegment, 0xC0);


	struct GfxReflectionProbe
	{
		char* livePath;
		vec3_t origin;
		vec3_t angles;
		unsigned short* probeInstances;
		unsigned short probeInstanceCount;
		unsigned short probeRelightingIndex;
		unsigned int probeImageIndirection;
	}; assert_sizeof(GfxReflectionProbe, 0x30);

	struct GfxReflectionProbeRelightingData
	{
		unsigned int reflectionProbeIndex;
		unsigned short relightingFlags;
		unsigned short zoneCount;
		unsigned int gBufferAlbedoImageIndex;
		unsigned int gBufferNormalImageIndex;
		unsigned int gBufferSecondaryDiffuseImageIndex;
		float relightingScale;
		unsigned short* zones;
	}; assert_sizeof(GfxReflectionProbeRelightingData, 0x20);

	struct GfxReflectionProbeObb
	{
		vec3_t center;
		vec3_t xAxis;
		vec3_t yAxis;
		vec3_t zAxis;
		vec3_t halfSize;
	}; assert_sizeof(GfxReflectionProbeObb, 0x3C);

	enum GfxReflectionProbeInstanceFlags : std::uint8_t
	{
		REFLECTION_PROBE_INSTANCE_NO_PARALLAX = 0x1,
	};

	struct GfxReflectionProbeInstance
	{
		char* livePath;
		vec3_t probePosition;
		unsigned short probeImageIndex;
		unsigned char lodLevel;
		unsigned char flags;
		vec4_t probeRotation;
		GfxReflectionProbeObb volumeObb;
		float priority;
		vec3_t feather;
		vec3_t expandProjectionNeg;
		vec3_t expandProjectionPos;
	}; assert_sizeof(GfxReflectionProbeInstance, 0x90);

	struct GfxSH3Vec
	{
		float coeffs[9];
	}; assert_sizeof(GfxSH3Vec, 0x24);

	struct GfxWorldReflectionProbeData
	{
		unsigned int reflectionProbeCount;
		unsigned int sharedReflectionProbeCount;
		GfxImage** reflectionProbeImages;
		GfxImage** reflectionProbeImages_octahedron;
		GfxReflectionProbe* reflectionProbes;
		GfxImage* reflectionProbeArrayImage;
		GfxImage* reflectionProbeArrayImage_octahedron;
		unsigned int probeRelightingCount;
		GfxReflectionProbeRelightingData* probeRelightingData;
		unsigned int reflectionProbeGBufferImageCount;
		GfxImage** reflectionProbeGBufferImages;
		GfxImage** reflectionProbeGBufferImages_octahedron;
		unsigned int reflectionProbeInstanceCount;
		GfxReflectionProbeInstance* reflectionProbeInstances;
		GfxSH3Vec* reflectionProbeSH;
		GfxWrappedRWBuffer reflectionProbeSHBuffer;
	}; assert_sizeof(GfxWorldReflectionProbeData, 0xD0);

	struct GfxWorldLightmapReindexDataElement
	{
		unsigned int index;
		unsigned int posX;
		unsigned int posY;
		unsigned int width;
		unsigned int height;
	}; assert_sizeof(GfxWorldLightmapReindexDataElement, 0x14);

	struct GfxWorldPackedLightmap
	{
		unsigned int imageWidth;
		unsigned int imageHeight;
	}; assert_sizeof(GfxWorldPackedLightmap, 0x8);

	struct GfxWorldLightmapReindexData
	{
		unsigned int imagePixelSize;
		unsigned int reindexCount;
		GfxWorldLightmapReindexDataElement* reindexElement;
		unsigned int packedLightmapCount;
		GfxWorldPackedLightmap* packedLightmap;
	}; assert_sizeof(GfxWorldLightmapReindexData, 0x20);

	struct GfxStaticDecalVolumeMaterial
	{
		Material* material;
	}; assert_sizeof(GfxStaticDecalVolumeMaterial, 0x8);

	struct GfxStaticDecalVolumeMask
	{
		GfxDecalVolumeMask* blendMapOverride;
	}; assert_sizeof(GfxStaticDecalVolumeMask, 0x8);

	struct GfxDecalVolumeCollection
	{
		unsigned short transientZoneIndex;
		unsigned short decalCount;
		unsigned int firstZoneDecal;
	}; assert_sizeof(GfxDecalVolumeCollection, 0x8);

	enum VolumetricMaskType : std::int32_t
	{
		VOLUMETRIC_MASK_UNUSED = 0x0,
		VOLUMETRIC_MASK_HEIGHTMAP = 0x1,
		VOLUMETRIC_MASK_OPACITYMAP = 0x2,
		VOLUMETRIC_MASK_TYPE_COUNT = 0x3,
	};

	enum VolumetricAxis : std::int32_t
	{
		VOLUMETRIC_X_AXIS = 0x0,
		VOLUMETRIC_Y_AXIS = 0x1,
		VOLUMETRIC_Z_AXIS = 0x2,
		VOLUMETRIC_AXIS_COUNT = 0x3,
		VOLUMETRIC_NEGATVE_AXIS_FLAG = 0x4,
	};

	struct GfxVolumetricMask
	{
		VolumetricMaskType type;
		VolumetricAxis axis;
		GfxImage* image;
		vec2_t scale;
		vec2_t offset;
		vec2_t scroll;
	}; assert_sizeof(GfxVolumetricMask, 0x28);

	struct GfxOrientedBoundingBox
	{
		vec3_t center;
		vec3_t xAxis;
		vec3_t yAxis;
		vec3_t zAxis;
		vec3_t halfSize;
	}; assert_sizeof(GfxOrientedBoundingBox, 0x3C);

	struct GfxVolumetric
	{
		char* livePath;
		unsigned int flags;
		GfxOrientedBoundingBox obb;
		vec3_t color;
		float density;
		float falloff;
		float heightFade;
		float anisotropy;
		GfxVolumetricMask masks[4];
	}; assert_sizeof(GfxVolumetric, 0x108);
	assert_offsetof(GfxVolumetric, masks, 0x68);

	struct GfxWorldVolumetrics
	{
		unsigned int volumetricCount;
		GfxVolumetric* volumetrics;
		GfxImage* volumetricMaskAtlasImage;
	}; assert_sizeof(GfxWorldVolumetrics, 0x18);

	struct GfxCompressedSunShadowParams
	{
		vec3_t sunDirection;
		unsigned int resolution;
		float centerX;
		float centerY;
		float sampleSize;
		float nearPlane;
		float farPlane;
		unsigned int forestSize;
		unsigned int flags;
		unsigned int reserved;
	}; assert_sizeof(GfxCompressedSunShadowParams, 0x30);


	struct GfxDynamicLightsetBFData
	{
		float curValue[3];
		float lastValue[3];
		unsigned char bfType[2];
		unsigned short numRec;
		unsigned int startRec;
	}; assert_sizeof(GfxDynamicLightsetBFData, 0x20);

	struct GfxDynamicLightsetLightInfo
	{
		float baseIntensity[3];
		float lastIntensity[3];
		unsigned int whichPrimary;
	}; assert_sizeof(GfxDynamicLightsetLightInfo, 0x1C);

	struct GfxDynamicLightsetPortalGIData
	{
		unsigned int whichEntity;
		vec4_t baseQuat;
		vec4_t extraInfo;
	}; assert_sizeof(GfxDynamicLightsetPortalGIData, 0x24);

	struct GfxDynamicLightsetProductGIData
	{
		unsigned short whichDLS;
		unsigned short whichPortal;
	}; assert_sizeof(GfxDynamicLightsetProductGIData, 0x4);

	struct GfxDynamicLightsetLMData
	{
		unsigned int numGChunkLM;
		GfxDynamicLightsetGChunk* chunkGLM;
		unsigned int numGChunkLMBF;
		unsigned short* chunkGLMBF;
		unsigned int numLMHave;
		unsigned short* chunkWhichLM;
		unsigned int* chunkLMStart;
		unsigned int numOrigTexels;
		unsigned int* origTexels;
		GfxWrappedBuffer origTexelsBuffer;
		unsigned int* origRecords;
		GfxWrappedBuffer origRecordsBuffer;
		unsigned int numBFLMTexels;
		unsigned int* bfTexels;
		GfxWrappedBuffer bfTexelsBuffer;
		unsigned int numSkipRecords;
		unsigned short* skipRecords;
		GfxWrappedBuffer skipRecordsBuffer;
		unsigned int* palletteRecords;
		GfxWrappedBuffer palletteRecordsBuffer;
	}; assert_sizeof(GfxDynamicLightsetLMData, 0x1B8);
	assert_offsetof(GfxDynamicLightsetLMData, numSkipRecords, 0x120);


	struct GfxVoxelLeafNode
	{
		unsigned short lightListAddress;
	}; assert_sizeof(GfxVoxelLeafNode, 0x2);

	struct GfxVoxelTree
	{
		Bounds zoneBound;
		int voxelTopDownViewNodeCount;
		int voxelInternalNodeCount;
		int voxelLeafNodeCount;
		int lightListArraySize;
		GfxVoxelTreeHeader* voxelTreeHeader;
		GfxVoxelTopDownViewNode* voxelTopDownViewNodeArray;
		GfxVoxelInternalNode* voxelInternalNodeArray;
		GfxVoxelLeafNode* voxelLeafNodeArray;
		unsigned short* lightListArray;
		unsigned int* voxelInternalNodeDynamicLightListCPU;
		char __pad0[0x18];
	}; assert_sizeof(GfxVoxelTree, 0x70);

	struct GfxMayhemSelfVis
	{
		unsigned int selfVisBufferSize;
		unsigned char* selfVis;
		GfxWrappedRWBuffer selfVisBuffer;
	}; assert_sizeof(GfxMayhemSelfVis, 0x70);

	struct GfxFrustumLights
	{
		unsigned int lightCount;
		unsigned int totalIndicesCount;
		unsigned int totalVerticesCount;
		unsigned int* indicesOffsets;
		unsigned int* verticesOffsets;
		unsigned short* indicesCounts;
		unsigned short* verticesCounts;
		unsigned short* indices;
		unsigned char* vertices;
		GfxWrappedBuffer indexBuffer;
		GfxWrappedBuffer vertexBuffer;
	}; assert_sizeof(GfxFrustumLights, 0xC0);

	struct GfxLightViewFrustum
	{
		unsigned char planeCount;
		unsigned char indexCount;
		unsigned char vertexCount;
		vec4_t* planes;
		unsigned char* indices;
		vec3_t* vertices;
	}; assert_sizeof(GfxLightViewFrustum, 0x20);

	struct GfxLight
	{
		unsigned char type;
		unsigned char canUseShadowMap;
		unsigned char needsDynamicShadows;
		unsigned char isVolumetric;
		float uvIntensity;
		float irIntensity;
		float heatIntensity;
		float intensity;
		vec3_t colorLinearSrgb;
		vec3_t dir;
		vec3_t up;
		vec3_t origin;
		float radius;
		vec2_t fadeOffsetRt;
		float bulbRadius;
		vec3_t bulbLength;
		float cosHalfFovOuter;
		float cosHalfFovInner;
		unsigned int entityId;
		unsigned int flags;
		float tonemappingScaleFactor;
		float shadowNearPlaneBias;
		float shadowSoftness;
		float shadowBias;
		float shadowArea;
		float distanceFalloff;
		float cosHalfFovCollimation;
		GfxLightDef* def;
	}; assert_sizeof(GfxLight, 0x98);

	struct GfxHeightfield
	{
		Bounds bounds;
		vec4_t lookupMatrix[4];
		GfxImage* image;
	}; assert_sizeof(GfxHeightfield, 0x60);

	struct GfxBrushModelWritable
	{
		Bounds bounds;
		vec3_t origin;
		vec4_t quat;
		int mdaoVolumeProcessed;
	}; assert_sizeof(GfxBrushModelWritable, 0x38);

	struct GfxBrushModel
	{
		GfxBrushModelWritable writable;
		Bounds bounds;
		float radius;
		unsigned int startSurfIndex;
		unsigned int surfaceCount;
		int mdaoVolumeIndex;
	}; assert_sizeof(GfxBrushModel, 0x60);

	struct GfxPrecomputedSkyIllumination
	{
		GfxImage* detailMask;
		GfxImage* heightMap;
		GfxImage* SVDCoefficient;
		GfxImage* SVDBasis;
		vec4_t boxMin;
		vec4_t boxMax;
		vec4_t SVDCoefficientMinMax;
		vec4_t heightConsts;
	}; assert_sizeof(GfxPrecomputedSkyIllumination, 0x60);

	struct GfxModelLightmapInst
	{
		unsigned short lmapIndex;
		vec2_t offset;
		float scaleWidth;
		float scaleHeight;
	}; assert_sizeof(GfxModelLightmapInst, 0x14);

	struct GfxMapEntLookup
	{
		unsigned int lmapLookup;
		vec3_t probesOffset;
		unsigned int flags;
		unsigned int lgvData;
		int portalGISlot;
	}; assert_sizeof(GfxMapEntLookup, 0x1C);

	struct sunflare_t
	{
		bool hasValidData;
		Material* spriteMaterial;
		Material* flareMaterial;
		float spriteSize;
		float flareMinSize;
		float flareMinDot;
		float flareMaxSize;
		float flareMaxDot;
		float flareMaxAlpha;
		int flareFadeInTime;
		int flareFadeOutTime;
		float blindMinDot;
		float blindMaxDot;
		float blindMaxDarken;
		int blindFadeInTime;
		int blindFadeOutTime;
		float glareMinDot;
		float glareMaxDot;
		float glareMaxLighten;
		int glareFadeInTime;
		int glareFadeOutTime;
		vec3_t sunFxPosition;
	}; assert_sizeof(sunflare_t, 0x70);

	struct XModelDrawInfo
	{
		unsigned int hasGfxEntIndex : 1;
		unsigned int lod : 4;
		unsigned int materialLod : 1;
		unsigned int surfBufSize : 24;
		unsigned int surfId : 24;
	};

	struct GfxSceneDynModel
	{
		XModelDrawInfo info;
		unsigned short dynEntClientId;
	}; assert_sizeof(GfxSceneDynModel, 0xC);

	struct BModelDrawInfo
	{
		unsigned int surfId;
		unsigned int surfBufSize;
	};

	struct GfxSceneDynBrush
	{
		BModelDrawInfo info;
		unsigned short dynEntClientId;
	}; assert_sizeof(GfxSceneDynBrush, 0xC);

	struct GfxShadowGeometry
	{
		unsigned short surfaceCount;
		unsigned short smodelCount;
		unsigned int* sortedSurfIndex;
		unsigned short* smodelIndex;
	}; assert_sizeof(GfxShadowGeometry, 0x18);

	struct GfxLightAABBNode
	{
		Bounds bound;
		unsigned short firstChild;
		unsigned short childCount;
	}; assert_sizeof(GfxLightAABBNode, 0x1C);

	struct GfxLightAABB
	{
		unsigned short nodeCount;
		unsigned short lightCount;
		GfxLightAABBNode* nodeArray;
		unsigned short* lightArray;
	}; assert_sizeof(GfxLightAABB, 0x18);



	struct UmbraGate
	{
		unsigned int objID;
		Bounds bounds;
		float closeDistance;
	}; assert_sizeof(UmbraGate, 0x20);

	enum UmbraUserIdType : unsigned int
	{
		UMBRA_USER_ID_SURFACE = 0x0,
		UMBRA_USER_ID_SMODEL_COLLECTION = 0x10000000,
		UMBRA_USER_ID_UNUSED = 0x20000000,
		UMBRA_USER_ID_VOLUMETRIC = 0x30000000,
		UMBRA_USER_ID_PRIMARY_LIGHT = 0x40000000,
		UMBRA_USER_ID_REFLECTION_PROBE = 0x50000000,
		UMBRA_USER_ID_DECAL_VOLUME = 0x60000000,
		UMBRA_USER_ID_TYPE_MASK = 0x70000000,
		UMBRA_USER_ID_INDEX_MASK = 0xFFFFFF,
	};

	enum StaticModelFlags : std::uint8_t
	{
		STATIC_MODEL_FLAG_LIGHTPROBE_LIGHTING = 0x1,
		STATIC_MODEL_FLAG_REACTIVEMOTION = 0x8,
		STATIC_MODEL_FLAG_UNKNOWN_10 = 0x10,
	};

	enum StaticModelCollectionFlags : std::uint8_t
	{
		STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_40 = 0x40,
		STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_80 = 0x80,
	};

	struct StreamMtlImgInfo
	{
		float minHimipInvSqRadii;
		unsigned short assetIndex;
		unsigned short volumeCount;
	}; assert_sizeof(StreamMtlImgInfo, 0x8);

	struct StreamTreeNode
	{
		StreamKey* volumesKey;
		StreamMtlImgInfo* infos;
		unsigned short childNodes[2];
		unsigned short mtlInfoCount;
		unsigned short imgInfoCount;
		unsigned short transientZone;
		unsigned short unused;
		ExtentBounds aabb;
		float minLomipInvSqRadiiOfChildren;
	}; assert_sizeof(StreamTreeNode, 0x38);

	struct StreamMtlGroup
	{
		StreamKey* volumesKey;
		StreamMtlImgInfo* infos;
		unsigned short mtlInfoCount;
		unsigned short imgInfoCount;
		unsigned short transientZone;
		unsigned short unused;
	}; assert_sizeof(StreamMtlGroup, 0x18);

	struct StreamTree
	{
		StreamTreeNode* nodes;
		Material** materials;
		GfxImage** images;
		unsigned int nodeCount;
		unsigned int materialCount;
		unsigned int imageCount;
		StreamMtlGroup largeMtlGroup;
		unsigned int memorySize;
		vec3_t mins;
		vec3_t maxs;
	}; assert_sizeof(StreamTree, 0x60);

	struct StreamTreeGrid
	{
		StreamKey** cellKeys;
		Material** materials;
		GfxImage** images;
		XModel** xmodels;
		unsigned short* smodelCollectionIndices;
		ExtentBounds bounds;
		unsigned int version;
		unsigned short rowCount;
		unsigned short columnCount;
		unsigned int materialCount;
		unsigned int imageCount;
		unsigned int xmodelCount;
		unsigned int smodelCollectionIndexCount;
	}; assert_sizeof(StreamTreeGrid, 0x58);

	struct GfxWorldGpuBuffer
	{
		unsigned char* data;
		unsigned int size;
		unsigned int flags;
	}; assert_sizeof(GfxWorldGpuBuffer, 0x10);

	struct GfxWorldSurfaceBuffers
	{
		char unknown0[0x8];
		unsigned int unknown8;
		unsigned int unknownC;
		char unknown10[0x10];
		unsigned char* unknown20;
		unsigned char* unknown28;
	}; assert_sizeof(GfxWorldSurfaceBuffers, 0x30);

	struct GfxWorldUgbSurfData
	{
		vec3_t xyzOrigin;
		float xyzScale;
		unsigned int transientZone;
		unsigned short unknown14;
		unsigned int unknown18;
		unsigned int layerCount;
		unsigned int vertexCount;
		unsigned int xyzOffset;
		unsigned int tangentFrameOffset;
		unsigned int lmapCoordOffset;
		unsigned int colorOffset;
		unsigned int texCoordOffset;
		unsigned int unknownOffset;
		unsigned int normalTransformOffset[3];
		unsigned int unknownOffsets[4];
		char unknown58[0x28];
	}; assert_sizeof(GfxWorldUgbSurfData, 0x80);

	struct GfxWorldTriCluster
	{
		std::uint64_t mins;
		std::uint64_t maxs;
		unsigned int cone;
		float unknown14;
		float unknown18;
		unsigned short triOffset;
		unsigned short triCount;
	}; assert_sizeof(GfxWorldTriCluster, 0x20);

	struct GfxWorldSurface
	{
		unsigned int xyzOffset;
		unsigned int baseIndex;
		unsigned int firstCluster;
		unsigned int ugbIndex;
		unsigned int materialIndex;
		unsigned short triCount;
		unsigned short clusterCount;
		unsigned short vertexCount;
		unsigned short transientZone;
		unsigned char unknown1C;
		unsigned char flags;
		unsigned short unknown1E;
	}; assert_sizeof(GfxWorldSurface, 0x20);

	struct GfxWorldStaticModelExpansion
	{
		unsigned short firstStaticModelSurfaceIndex;
		unsigned char numLods;
		unsigned char numSurfs;
		Bounds modelBounds;
		GfxStaticModelLOD lodInfo[6];
		float lodDist[8];
	}; assert_sizeof(GfxWorldStaticModelExpansion, 0x48);

	struct GfxWorldSModelInstanceData
	{
		int translation[3];
		unsigned short orientation[4];
		unsigned short scale;
		unsigned short pad;
	}; assert_sizeof(GfxWorldSModelInstanceData, 0x18);

	struct GfxWorldSurfaceGroup
	{
		char unknown0[0x18];
		Bounds bounds;
		unsigned int startSurfIndex;
		unsigned int endSurfIndex;
	}; assert_sizeof(GfxWorldSurfaceGroup, 0x38);

	struct GfxWorldSurfaces
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		unsigned int unknownC;
		unsigned int unknown10;
		unsigned int unknown14;
		unsigned int unknown18;
		unsigned int unknown1C;
		unsigned int unknown20;
		unsigned int litOpaqueSurfsBegin;
		unsigned int litOpaqueSurfsEnd;
		unsigned int unknown2C;
		unsigned int unknown30[8];
		unsigned int unknown50;
		unsigned int unknown54;
		GfxWorldSurfaceGroup* unknown58;
		unsigned char* unknown60;
		unsigned char* unknown68;
		char unknown70[0x8];
		unsigned char* unknown78;
		char unknown80[0x8];
		unsigned char* unknown88;
		Material** unknown90;
		unsigned char* unknown98;
		unsigned char* unknownA0;
		unsigned char* unknownA8;
		char unknownB0[0x8];
		unsigned char* unknownB8;
		unsigned char* unknownC0;
		char unknownC8[0x8];
		GfxWorldSurfaceBuffers unknownD0;
		unsigned int unknown100;
		unsigned int unknown104;
		unsigned char* unknown108;
		unsigned char* unknown110;
		unsigned char* unknown118;
		unsigned int unknown120;
		char unknown124[0x4];
		unsigned char* unknown128;
		unsigned int unknown130;
		char unknown134[0x4];
		unsigned char* unknown138;
		unsigned char* unknown140;
		char unknown148[0x8];
	}; assert_sizeof(GfxWorldSurfaces, 0x150);
	assert_offsetof(GfxWorldSurfaces, unknown128, 0x128);
	assert_offsetof(GfxWorldSurfaces, unknown130, 0x130);
	assert_offsetof(GfxWorldSurfaces, unknown138, 0x138);
	assert_offsetof(GfxWorldSurfaces, unknown140, 0x140);

	struct GfxWorldStaticModelInst
	{
		XModel* unknown0;
		char unknown8[0x8];
	}; assert_sizeof(GfxWorldStaticModelInst, 0x10);

	struct GfxWorldStaticModels
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		unsigned int unknownC;
		unsigned int unknown10;
		unsigned int unknown14;
		unsigned int unknown18;
		unsigned int unknown1C;
		unsigned int unknown20;
		unsigned int unknown24;
		unsigned int unknown28;
		char unknown2C[0x24];
		unsigned char* unknown50;
		GfxWorldStaticModelInst* unknown58;
		unsigned char* unknown60;
		unsigned char* unknown68;
		char unknown70[0x10];
		unsigned char* unknown80;
		unsigned char* unknown88;
		Material** unknown90;
		unsigned char* unknown98;
		char unknownA0[0x8];
		unsigned char* unknownA8;
		char unknownB0[0x8];
		unsigned char* unknownB8;
		char unknownC0[0x8];
		unsigned char* unknownC8;
		char unknownD0[0x8];
		unsigned char* unknownD8;
		char unknownE0[0x8];
		unsigned char* unknownE8;
		char unknownF0[0x8];
		unsigned char* unknownF8;
		char unknown100[0x8];
		unsigned char* unknown108;
		char unknown110[0x10];
		unsigned char* unknown120;
		char unknown128[0x1208];
		unsigned char* unknown1330;
		char unknown1338[0x8];
		unsigned char* unknown1340;
		char unknown1348[0x8];
		unsigned char* unknown1350;
		char unknown1358[0x8];
		unsigned char* unknown1360;
		char unknown1368[0x8];
	}; assert_sizeof(GfxWorldStaticModels, 0x1370);
	assert_offsetof(GfxWorldStaticModels, unknown1330, 0x1330);
	assert_offsetof(GfxWorldStaticModels, unknown1340, 0x1340);
	assert_offsetof(GfxWorldStaticModels, unknown1350, 0x1350);
	assert_offsetof(GfxWorldStaticModels, unknown1360, 0x1360);

	struct GfxWorldCellData
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		char unknownC[0x4];
		unsigned char* unknown10;
		unsigned char* unknown18;
		unsigned char* unknown20;
		unsigned char* unknown28;
		unsigned char* unknown30;
		unsigned char* unknown38;
		char unknown40[0x8];
		unsigned char* unknown48;
	}; assert_sizeof(GfxWorldCellData, 0x50);

	struct GfxWorldCells
	{
		unsigned int lastSunPrimaryLightIndex;
		unsigned int primaryLightCount;
		unsigned int firstMutablePrimaryLight;
		unsigned int mutablePrimaryLightCount;
		unsigned int firstStaticScriptablesPrimaryLight;
		unsigned int staticScriptablesPrimaryLightCount;
		unsigned int firstStaticScriptablePrimaryLight;
		unsigned int staticScriptablePrimaryLightCount;
		unsigned int firstMovingScriptablePrimaryLight;
		unsigned int movingScriptablePrimaryLightCount;
		unsigned int staticSpotOmniPrimaryLightCountAligned;
		unsigned int shadowBitsArrayPitch;
		char unknown30[0x8];
		GfxWorldCellData unknown38;
	}; assert_sizeof(GfxWorldCells, 0x88);

	struct GfxWorldUnknown15C8
	{
		GfxLightmapType lightmapType;
		unsigned int lightmapCount;
		float unknown8;
		char unknownC[0x4];
		unsigned int* lightmapTransientIndex;
	}; assert_sizeof(GfxWorldUnknown15C8, 0x18);

	struct GfxWorldLightmapData
	{
		unsigned int unknown0;
		char unknown4[0x4];
		unsigned char* unknown8;
		unsigned int unknown10;
		char unknown14[0x4];
		unsigned char* unknown18;
		unsigned int unknown20;
		char unknown24[0x4];
		unsigned char* unknown28;
		unsigned char* unknown30;
		unsigned int unknown38;
		char unknown3C[0x4];
		unsigned char* unknown40;
		char unknown48[0x8];
		unsigned char* unknown50;
		char unknown58[0x4];
		unsigned int unknown5C;
		unsigned char* unknown60;
		char unknown68[0x4];
		unsigned int unknown6C;
		unsigned char* unknown70;
		char unknown78[0x8];
		unsigned char* unknown80;
		char unknown88[0x8];
		unsigned char* unknown90;
		char unknown98[0x10];
	}; assert_sizeof(GfxWorldLightmapData, 0xA8);

	struct GfxWorldLightset
	{
		unsigned int unknown0;
		char unknown4[0x4];
		unsigned char* unknown8;
		unsigned int unknown10;
		char unknown14[0x4];
		unsigned char* unknown18;
		unsigned int unknown20;
		char unknown24[0x4];
		unsigned char* unknown28;
		unsigned int unknown30;
		char unknown34[0x4];
		unsigned char* unknown38;
		unsigned int unknown40;
		char unknown44[0x4];
		unsigned char* unknown48;
		GfxWorldLightmapData unknown50;
		GfxLightGridProbeData unknownF8;
		GfxLightGridProbeData unknown170;
		char unknown1E8[0x8];
	}; assert_sizeof(GfxWorldLightset, 0x1F0);
	assert_offsetof(GfxWorldLightset, unknown48, 0x48);
	assert_offsetof(GfxWorldLightset, unknown50, 0x50);
	assert_offsetof(GfxWorldLightset, unknownF8, 0xF8);
	assert_offsetof(GfxWorldLightset, unknown170, 0x170);

	struct GfxWorldImages17D0
	{
		GfxImage* unknown0;
		GfxImage* unknown8;
		GfxImage* unknown10;
		GfxImage* unknown18;
		char unknown20[0x160];
		GfxImage* unknown180;
		GfxImage* unknown188;
		GfxImage* unknown190;
		unsigned int unknown198;
		char unknown19C[0x4];
		unsigned char* unknown1A0;
		char unknown1A8[0x4];
		unsigned int unknown1AC;
		unsigned char* unknown1B0;
		char unknown1B8[0x8];
	}; assert_sizeof(GfxWorldImages17D0, 0x1C0);
	assert_offsetof(GfxWorldImages17D0, unknown198, 0x198);
	assert_offsetof(GfxWorldImages17D0, unknown1A0, 0x1A0);
	assert_offsetof(GfxWorldImages17D0, unknown1AC, 0x1AC);
	assert_offsetof(GfxWorldImages17D0, unknown1B0, 0x1B0);

	struct GfxWorldProbeVolume
	{
		unsigned short unknown0;
		char unknown2[0x6];
		unsigned char* unknown8;
	}; assert_sizeof(GfxWorldProbeVolume, 0x10);

	struct GfxWorldReflectionProbe
	{
		char unknown0[0x10];
		vec3_t origin;
		vec3_t angles;
		unsigned short startInstance;
		unsigned short endInstance;
		unsigned short probeRelightingIndex;
		unsigned short unknown2E;
		unsigned int probeImageIndirection;
	}; assert_sizeof(GfxWorldReflectionProbe, 0x34);

	struct GfxWorldReflectionProbeInstance
	{
		char unknown0[0x10];
		unsigned int unknown10;
		vec3_t probePosition;
		unsigned short probeImageIndex;
		unsigned char lodLevel;
		unsigned char flags;
		vec4_t probeRotation;
		GfxReflectionProbeObb volumeObb;
		float priority;
		vec3_t feather;
		vec3_t expandProjectionNeg;
		vec3_t expandProjectionPos;
		float radianceScale;
	}; assert_sizeof(GfxWorldReflectionProbeInstance, 0x9C);

	struct GfxWorldReflectionProbes
	{
		char unknown0[0x4];
		unsigned int unknown4;
		unsigned int unknown8;
		char unknownC[0x4];
		GfxImage** unknown10;
		GfxWorldReflectionProbe* unknown18;
		unsigned int unknown20;
		char unknown24[0x4];
		GfxImage** unknown28;
		unsigned int unknown30;
		char unknown34[0x4];
		unsigned char* unknown38;
		unsigned char* unknown40;
		unsigned int unknown48;
		char unknown4C[0x4];
		unsigned char* unknown50;
		unsigned int unknown58;
		char unknown5C[0x4];
		GfxImage** unknown60;
		unsigned int unknown68;
		char unknown6C[0x4];
		GfxWorldReflectionProbeInstance* unknown70;
		unsigned int unknown78;
		char unknown7C[0x4];
		GfxWorldProbeVolume* unknown80;
		unsigned char* unknown88;
		char unknown90[0x8];
	}; assert_sizeof(GfxWorldReflectionProbes, 0x98);

	struct GfxIesProfile
	{
		unsigned int firstPixel;
		unsigned int unknown4;
		float coordOffset;
		float coordScale;
	}; assert_sizeof(GfxIesProfile, 0x10);

	struct GfxWorldIesProfiles
	{
		GfxImage* lookupImage;
		char unknown8[0x8];
		unsigned int profileCount;
		char unknown14[0x4];
		GfxIesProfile* profiles;
	}; assert_sizeof(GfxWorldIesProfiles, 0x20);

	struct GfxWorldUnknown1A60
	{
		char unknown0[0x18];
		unsigned int topDownViewNodeCount;
		unsigned int internalNodeCount;
		GfxVoxelTreeHeader* treeHeader;
		GfxVoxelTopDownViewNode* topDownViewNodes;
		GfxVoxelInternalNode* internalNodes;
		char unknown38[0x10];
	}; assert_sizeof(GfxWorldUnknown1A60, 0x48);

	struct GfxWorldUnknown1A70
	{
		Bounds bounds;
		vec4_t lookupMatrix[4];
		GfxImage* unknown58;
	}; assert_sizeof(GfxWorldUnknown1A70, 0x60);

	struct GfxWorldDpvsStatic
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		unsigned int unknownC;
		unsigned int unknown10;
		unsigned int unknown14;
		unsigned int unknown18;
		unsigned int unknown1C;
		unsigned int unknown20;
		unsigned int unknown24;
		unsigned int unknown28;
		unsigned int unknown2C;
		unsigned int unknown30;
		unsigned int unknown34;
		unsigned char* unknown38;
		unsigned char* unknown40;
		unsigned char* unknown48[57];
		char unknown210[0x38];
		unsigned char* unknown248[57];
		char unknown410[0x38];
		unsigned char* unknown448;
		unsigned char* unknown450;
		unsigned char* unknown458;
		unsigned char* unknown460;
		unsigned char* unknown468;
		unsigned char* unknown470;
		unsigned char* unknown478;
		unsigned char* unknown480;
		unsigned char* unknown488;
		unsigned char* unknown490;
		unsigned char* unknown498;
		unsigned int unknown4A0;
		unsigned int unknown4A4;
		unsigned int unknown4A8;
		unsigned int unknown4AC;
		unsigned int unknown4B0;
		unsigned int unknown4B4;
		unsigned int unknown4B8;
		unsigned int unknown4BC;
		unsigned char* unknown4C0;
		unsigned char* unknown4C8;
		unsigned char* unknown4D0;
		unsigned char* unknown4D8;
		unsigned char* unknown4E0;
		unsigned char* unknown4E8;
		char unknown4F0[0x128];
		unsigned char* unknown618[37];
		unsigned char* unknown740[37];
		char unknown868[0x8];
		unsigned char* unknown870;
		unsigned char* unknown878;
		unsigned char* unknown880;
	}; assert_sizeof(GfxWorldDpvsStatic, 0x888);
	assert_offsetof(GfxWorldDpvsStatic, unknown4E8, 0x4E8);
	assert_offsetof(GfxWorldDpvsStatic, unknown870, 0x870);
	assert_offsetof(GfxWorldDpvsStatic, unknown878, 0x878);
	assert_offsetof(GfxWorldDpvsStatic, unknown880, 0x880);

	struct GfxWorldUnknown2328
	{
		unsigned short unknown0;
		unsigned short unknown2;
		char unknown4[0x4];
		unsigned char* unknown8;
		unsigned char* unknown10;
	}; assert_sizeof(GfxWorldUnknown2328, 0x18);

	struct GfxWorldLightTreeNode
	{
		unsigned int split : 20; // biased by 0x80000 (0x4DC71A9)
		unsigned int unknown : 10;
		unsigned int axis : 2;
		unsigned short children[2];
	}; assert_sizeof(GfxWorldLightTreeNode, 0x8);

	struct GfxWorldLightTreeLeaf
	{
		unsigned int firstLight : 22;
		unsigned int lightCount : 10;
	}; assert_sizeof(GfxWorldLightTreeLeaf, 0x4);

	struct GfxWorldLightTree
	{
		unsigned short nodeCount;
		unsigned short leafCount;
		unsigned int lightIndexCount;
		Bounds bounds;
		GfxWorldLightTreeNode* nodes;
		GfxWorldLightTreeLeaf* leaves;
		unsigned short* lightIndices;
		char unknown38[0x10];
	}; assert_sizeof(GfxWorldLightTree, 0x48);

	struct GfxWorldUnknown2398Sub
	{
		unsigned short unknown0;
		char unknown2[0x6];
		unsigned char* unknown8;
	}; assert_sizeof(GfxWorldUnknown2398Sub, 0x10);

	struct GfxWorldUnknown2398Runtime
	{
		unsigned short unknown0;
		char unknown2[0x6];
		unsigned char* unknown8;
		unsigned short unknown10;
		char unknown12[0x6];
		unsigned char* unknown18;
		unsigned short unknown20;
		char unknown22[0x6];
		unsigned char* unknown28;
		unsigned short unknown30;
		char unknown32[0x6];
		unsigned char* unknown38;
		unsigned short unknown40;
		char unknown42[0x6];
		unsigned char* unknown48;
		unsigned short unknown50;
		char unknown52[0x6];
		unsigned char* unknown58;
	}; assert_sizeof(GfxWorldUnknown2398Runtime, 0x60);

	struct GfxWorldUnknown2398
	{
		unsigned short unknown0;
		char unknown2[0x6];
		unsigned char* unknown8;
		unsigned char* unknown10;
		unsigned short unknown18;
		char unknown1A[0x6];
		unsigned char* unknown20;
		GfxWorldUnknown2398Sub unknown28[264];
		char unknown10A8[0x8];
		GfxWorldUnknown2398Runtime* unknown10B0;
	}; assert_sizeof(GfxWorldUnknown2398, 0x10B8);
	assert_offsetof(GfxWorldUnknown2398, unknown10, 0x10);
	assert_offsetof(GfxWorldUnknown2398, unknown18, 0x18);
	assert_offsetof(GfxWorldUnknown2398, unknown20, 0x20);
	assert_offsetof(GfxWorldUnknown2398, unknown10B0, 0x10B0);

	struct GfxWorldUmbra
	{
		unsigned int gateCount;
		char unknown4[0x4];
		unsigned char* gates;
		unsigned int tomeCount;
		char unknown14[0x4];
		GfxUmbraTome** tomes;
		GfxWorldUnknown2398* unknown20;
	}; assert_sizeof(GfxWorldUmbra, 0x28);

	struct GfxWorldUnknown23A0Entry
	{
		GfxWorldGpuBuffer unknown0;
		unsigned char* unknown10;
		char unknown18[0x4];
		unsigned short unknown1C;
		unsigned short unknown1E;
		char unknown20[0x20];
	}; assert_sizeof(GfxWorldUnknown23A0Entry, 0x40);

	struct GfxWorldUnknown23C8
	{
		GfxWorldGpuBuffer unknown0;
		unsigned char* unknown10;
		unsigned short unknown18;
		unsigned short unknown1A;
		char unknown1C[0x4];
	}; assert_sizeof(GfxWorldUnknown23C8, 0x20);

	struct GfxWorldUnknown23A0
	{
		GfxWorldUnknown23A0Entry* unknown0;
		Material** unknown8;
		GfxImage** unknown10;
		unsigned int unknown18;
		unsigned int unknown1C;
		unsigned int unknown20;
		char unknown24[0x4];
		GfxWorldUnknown23C8 unknown28;
		char unknown48[0x20];
	}; assert_sizeof(GfxWorldUnknown23A0, 0x68);

	struct GfxWorldUnknown2408
	{
		GfxWorldGpuBuffer* unknown0;
		Material** unknown8;
		GfxImage** unknown10;
		XModel** unknown18;
		unsigned char* unknown20;
		char unknown28[0x1C];
		unsigned int unknown44;
		char unknown48[0x4];
		unsigned int unknown4C;
		unsigned int unknown50;
		unsigned int unknown54;
		unsigned int unknown58;
		char unknown5C[0x4];
	}; assert_sizeof(GfxWorldUnknown2408, 0x60);

	struct GfxWorldUnknown24C8
	{
		unsigned int unknown0;
		char unknown4[0x4];
		Material* unknown8;
		GfxImage* unknown10;
		WaterSystem* unknown18;
	}; assert_sizeof(GfxWorldUnknown24C8, 0x20);

	struct GfxWorldUnknown24E8Sub
	{
		unsigned char* unknown0;
		unsigned int unknown8;
		char unknownC[0x4];
	}; assert_sizeof(GfxWorldUnknown24E8Sub, 0x10);

	struct GfxWorldUnknown24E8
	{
		unsigned int unknown0;
		char unknown4[0x4];
		GfxWorldUnknown24E8Sub unknown8;
		GfxWorldUnknown24E8Sub unknown18;
		unsigned char* unknown28;
		unsigned char* unknown30;
		char unknown38[0x8];
		unsigned char* unknown40;
		char unknown48[0x8];
	}; assert_sizeof(GfxWorldUnknown24E8, 0x50);

	struct GfxWorldUnknown2558
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		char unknownC[0x4];
		unsigned char* unknown10;
		unsigned char* unknown18;
		unsigned char* unknown20;
	}; assert_sizeof(GfxWorldUnknown2558, 0x28);

	struct GfxWorldUnknown2580
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		char unknownC[0x4];
		Material** unknown10;
		GfxDecalVolumeMask** unknown18;
		unsigned char* unknown20;
		unsigned char* unknown28;
		char unknown30[0x8];
	}; assert_sizeof(GfxWorldUnknown2580, 0x38);

	struct GfxWorldUnknown55C0
	{
		char unknown0[0x4];
		unsigned int unknown4;
		GfxWorldProbeVolume* unknown8;
	}; assert_sizeof(GfxWorldUnknown55C0, 0x10);

	struct GfxWorldUnknown55D8
	{
		char unknown0[0x8];
		GfxImage* unknown8;
		GfxImage* unknown10;
		GfxImage* unknown18;
	}; assert_sizeof(GfxWorldUnknown55D8, 0x20);

	struct GfxWorldUnknown5600
	{
		char unknown0[0x8];
		GfxImage* unknown8;
		GfxImage* unknown10;
		GfxImage* unknown18;
		GfxImage* unknown20;
	}; assert_sizeof(GfxWorldUnknown5600, 0x28);

	struct GfxWorldUnknown55D0
	{
		char unknown0[0x8];
		GfxWorldUnknown55D8 unknown8;
		char unknown28[0x8];
		GfxWorldUnknown5600 unknown30;
		unsigned int unknown58;
		char unknown5C[0x4];
		unsigned char* unknown60;
		unsigned char* unknown68;
		char unknown70[0x8];
		GfxWorldLightTree unknown78;
	}; assert_sizeof(GfxWorldUnknown55D0, 0xC0);

	struct GfxWorldUnknown5690
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		unsigned int unknownC;
		unsigned char* unknown10;
		char unknown18[0x48];
		unsigned char* unknown60;
		unsigned char* unknown68;
		unsigned char* unknown70;
	}; assert_sizeof(GfxWorldUnknown5690, 0x78);

	struct GfxWorldUnknown5CE0
	{
		unsigned int unknown0;
		char unknown4[0x4];
		unsigned char* unknown8;
		unsigned char* unknown10;
	}; assert_sizeof(GfxWorldUnknown5CE0, 0x18);

	struct GfxWorldUnknown5708
	{
		char unknown0[0x548];
		unsigned int unknown548;
		char unknown54C[0x4];
		unsigned char* unknown550;
		unsigned int unknown558;
		char unknown55C[0x4];
		unsigned char* unknown560;
		unsigned int unknown568;
		char unknown56C[0x4];
		unsigned char* unknown570;
		unsigned int unknown578;
		char unknown57C[0x4];
		unsigned char* unknown580;
		unsigned int unknown588;
		char unknown58C[0x4];
		unsigned char* unknown590;
		char unknown598[0x8];
		unsigned char* unknown5A0;
		GfxImage* unknown5A8;
		GfxImage* unknown5B0;
		unsigned int unknown5B8;
		char unknown5BC[0x4];
		unsigned char* unknown5C0;
		unsigned int unknown5C8;
		char unknown5CC[0x4];
		unsigned char* unknown5D0;
		GfxWorldUnknown5CE0 unknown5D8;
		GfxWorldUnknown5CE0 unknown5F0[13];
		char unknown728[0x20];
	}; assert_sizeof(GfxWorldUnknown5708, 0x748);
	assert_offsetof(GfxWorldUnknown5708, unknown5C0, 0x5C0);
	assert_offsetof(GfxWorldUnknown5708, unknown5C8, 0x5C8);
	assert_offsetof(GfxWorldUnknown5708, unknown5D0, 0x5D0);
	assert_offsetof(GfxWorldUnknown5708, unknown5D8, 0x5D8);

	struct GfxWorldUnknown5E50Entry
	{
		unsigned char* unknown0;
		unsigned char* unknown8;
		unsigned char* unknown10;
		char unknown18[0x18];
		unsigned short unknown30;
		unsigned short unknown32;
		unsigned short unknown34;
		char unknown36[0x2];
	}; assert_sizeof(GfxWorldUnknown5E50Entry, 0x38);

	struct GfxWorldUnknown5E60
	{
		unsigned char* unknown0;
		unsigned char* unknown8;
		unsigned char* unknown10;
		unsigned int unknown18;
		unsigned int unknown1C;
		unsigned int unknown20;
		char unknown24[0x4];
	}; assert_sizeof(GfxWorldUnknown5E60, 0x28);

	struct GfxWorldUnknown5E50
	{
		GfxWorldUnknown5E50Entry* unknown0;
		unsigned int unknown8;
		char unknownC[0x4];
		GfxWorldUnknown5E60 unknown10[6];
	}; assert_sizeof(GfxWorldUnknown5E50, 0x100);
	assert_offsetof(GfxWorldUnknown5E50, unknown8, 0x8);

	struct GfxWorld
	{
		XHash name;
		const char* baseName;
		char unknown10[0x10];
		unsigned int unknown20;
		Bounds bounds;
		Bounds unknown3C;
		char unknown54[0x4];
		GfxWorldDpvsPlanes dpvsPlanes;
		GfxWorldSurfaces surfaces;
		GfxWorldStaticModels smodels;
		GfxWorldCells unknown1540;
		GfxWorldUnknown15C8 unknown15C8;
		GfxWorldLightset lightset;
		GfxWorldImages17D0 unknown17D0;
		unsigned int unknown1990;
		char unknown1994[0x4];
		unsigned char* unknown1998;
		GfxWorldReflectionProbes reflectionProbes;
		GfxWorldIesProfiles iesProfiles;
		unsigned int unknown1A58;
		char unknown1A5C[0x4];
		GfxWorldUnknown1A60* unknown1A60;
		unsigned int unknown1A68;
		char unknown1A6C[0x4];
		GfxWorldUnknown1A70* unknown1A70;
		GfxWorldDpvsStatic dpvs;
		unsigned int unknown2300;
		char unknown2304[0x4];
		unsigned char* unknown2308;
		unsigned int unknown2310;
		char unknown2314[0x4];
		unsigned char* unknown2318;
		char unknown2320[0x8];
		GfxWorldUnknown2328* unknown2328;
		GfxWorldLightTree lightTree;
		GfxWorldUmbra umbra;
		GfxWorldUnknown23A0 unknown23A0;
		GfxWorldUnknown2408 unknown2408;
		GfxWorldUnknown2408 unknown2468;
		GfxWorldUnknown24C8 unknown24C8;
		GfxWorldUnknown24E8 unknown24E8;
		GfxImage* unknown2538;
		char unknown2540[0x18];
		GfxWorldUnknown2558 unknown2558;
		GfxWorldUnknown2580 unknown2580;
		char unknown25B8[0x4];
		unsigned int transientZoneCount;
		GfxWorldTransientZone* transientZones[0x600];
		GfxWorldUnknown55C0 unknown55C0;
		GfxWorldUnknown55D0 unknown55D0;
		GfxWorldUnknown5690 unknown5690;
		GfxWorldUnknown5708 unknown5708;
		GfxWorldUnknown5E50 unknown5E50;
		char unknown5F50[0x8];
	}; assert_sizeof(GfxWorld, 0x5F58);
	assert_offsetof(GfxWorld, unknown55D0, 0x55D0);
	assert_offsetof(GfxWorld, unknown5690, 0x5690);
	assert_offsetof(GfxWorld, unknown5708, 0x5708);
	assert_offsetof(GfxWorld, unknown5E50, 0x5E50);

	struct ClientEntityLinkToDef
	{
		int anchorIndex;
		vec3_t originOffset;
		vec3_t angleOffset;
	}; assert_sizeof(ClientEntityLinkToDef, 0x1C);

	struct SpatialPartition_Population_Node
	{
		unsigned int spatialNodeNext;
	}; assert_sizeof(SpatialPartition_Population_Node, 0x4);

	struct SpatialPartition_TransientPopulation
	{
		SpatialPartition_Population_Node* buckets;
		SpatialPartition_Population_Node* bucketTails;
		unsigned int* partitionIds;
		SpatialPartition_Population_Node* (*getNodeFromIndex)(const SpatialPartition_TransientPopulation*, unsigned int);
		unsigned int (*getIndexFromNode)(const SpatialPartition_TransientPopulation*, const SpatialPartition_Population_Node*);
		void* userData;
		unsigned int partitionCount;
		unsigned int currentPopulation;
	}; assert_sizeof(SpatialPartition_TransientPopulation, 0x38);

	enum DynEntityType : std::uint8_t
	{
		DYNENT_TYPE_INVALID = 0x0,
		DYNENT_TYPE_CLUTTER = 0x1,
		DYNENT_TYPE_CLUTTER_NOSHADOW = 0x2,
		DYNENT_TYPE_SCRIPTABLEINST = 0x3,
		DYNENT_TYPE_SCRIPTABLEPHYSICS = 0x5,
	};

	struct DynEntityDef
	{
		XModel* baseModel;
		ClientEntityLinkToDef* linkTo;
		GfxPlacement initialPose;
		SpatialPartition_Population_Node spatialNode;
		char clientActiveMask;
		unsigned char basis;
		DynEntityType type;
		unsigned char priority;
		unsigned int spatialPartitionIndex;
		unsigned short clientId[2];
		unsigned int scriptableMapIndex;
		unsigned char dynEntityListId[2];
		unsigned short brushModel;
		unsigned short scriptableSubIndex;
		unsigned short transientIndexStored;
		union
		{
			char scriptableMaxPartCount;
			char physicsAssetRigidBodiesCount;
		};
		bool spawnActive;
		bool noPhysics;
		bool distantShadows;
		bool noSpotShadows;
		char collisionFlags;
		bool isTransient;
		bool transientZoneLoaded;
		char unknown50; // detail gate (0x4A3758E)
		unsigned char unknown51;
		char unknown52[0x6];
	}; assert_sizeof(DynEntityDef, 0x58);
	assert_offsetof(DynEntityDef, scriptableMapIndex, 0x3C);

	struct DynEntityList
	{
		XHash name;
		unsigned char index[2];
		unsigned int dynEntCount[2];
		unsigned int dynEntCountTotal;
		DynEntityDef* dynEntDefList[2];
		SpatialPartition_TransientPopulation* dynEntSpatialPopulation[2];
		SpatialPartition_Population_Node dynEntNoSpatialList;
		SpatialPartition_Population_Node dynEntNoSpatialListTail;
	}; assert_sizeof(DynEntityList, 0x40);

	union GfxColor
	{
		unsigned char array[4];
		unsigned int packed;
	};

	struct FxGlassDef
	{
		char unknown0[0x18];
		Material* material;
		Material* materialShattered;
		PhysicsAsset* physicsAsset;
		FxCombinedDef pieceBreakEffect;
		FxCombinedDef shatterEffect;
		FxCombinedDef shatterSmallEffect;
		FxCombinedDef crackDecalEffect;
		char unknown50[0x28];
	}; assert_sizeof(FxGlassDef, 0x78);

	struct FxGlassTransientLookup
	{
		unsigned short globalPieceStartIndex;
		unsigned short transientIndex;
	}; assert_sizeof(FxGlassTransientLookup, 0x4);

	struct FxGlassGlobals
	{
		unsigned int defCount;
		FxGlassDef* defs;
		unsigned int glassTransientLookupCount;
		FxGlassTransientLookup* glassTransientLookup;
		float* distances;
	}; assert_sizeof(FxGlassGlobals, 0x28);

	struct FxSpatialFrame
	{
		vec4_t quat;
		vec3_t origin;
	}; assert_sizeof(FxSpatialFrame, 0x1C);

	struct FxGlassPiecePlacement
	{
		FxSpatialFrame frame;
		float radius;
	};

	union FxGlassPiecePlace
	{
		FxGlassPiecePlacement placement;
		unsigned int nextFree;
	}; assert_sizeof(FxGlassPiecePlace, 0x20);

	struct FxGlassPieceState
	{
		vec2_t texCoordOrigin;
		unsigned int supportMask;
		unsigned int geoDataStart;
		unsigned short initIndex;
		unsigned char defIndex;
		char pad[1];
		unsigned char vertCount;
		unsigned char holeDataCount;
		unsigned char crackDataCount;
		unsigned char fanDataCount;
		unsigned short flags;
		float areaX2;
	}; assert_sizeof(FxGlassPieceState, 0x20);

	struct FxGlassPieceDynamics
	{
		int fallTime;
		unsigned int physicsInstance;
		unsigned int physicsDetailInstance;
		vec3_t vel;
		vec3_t avel;
		bool pendingCreation;
	}; assert_sizeof(FxGlassPieceDynamics, 0x28);

	struct FxGlassVertex
	{
		short x;
		short y;
	};

	struct FxGlassHoleHeader
	{
		unsigned short uniqueVertCount;
		unsigned char touchVert;
		char pad[1];
	};

	struct FxGlassCrackHeader
	{
		unsigned short uniqueVertCount;
		unsigned char beginVertIndex;
		unsigned char endVertIndex;
	};

	union FxGlassGeometryData
	{
		FxGlassVertex vert;
		FxGlassHoleHeader hole;
		FxGlassCrackHeader crack;
		unsigned char asBytes[4];
		short anonymous[2];
	}; assert_sizeof(FxGlassGeometryData, 0x4);

	struct FxGlassInitPieceState
	{
		FxSpatialFrame frame;
		float radius;
		vec2_t texCoordOrigin;
		unsigned int supportMask;
		float areaX2;
		unsigned char defIndex;
		unsigned char vertCount;
		unsigned char fanDataCount;
		char pad[1];
	}; assert_sizeof(FxGlassInitPieceState, 0x34);

	struct FxGlassSystem
	{
		int time;
		int prevTime;
		unsigned int pieceLimit;
		unsigned int pieceWordCount;
		unsigned int activePieceCount;
		unsigned int firstFreePiece;
		unsigned int geoDataLimit;
		unsigned int geoDataCount;
		unsigned int initGeoDataCount;
		unsigned int unknown24;
		char* unknown28;
		char* unknown30;
		char* unknown38;
		unsigned int* unknown40;
		unsigned short* unknown48;
		unsigned int* unknown50;
		char* unknown58;
		float* unknown60;
		unsigned int* unknown68;
		bool needToCompactData;
		unsigned char initCount;
		float effectChanceAccum;
		int lastPieceDeletionTime;
		unsigned int initPieceCount;
		char* unknown80;
		unsigned short* unknown88;
	}; assert_sizeof(FxGlassSystem, 0x90);
	assert_offsetof(FxGlassSystem, initPieceCount, 0x7C);

	struct FxWorldTransientZone
	{
		XHash name;
		unsigned int unknown8;
		unsigned int transientZoneIndex;
		FxGlassSystem glassSys;
	}; assert_sizeof(FxWorldTransientZone, 0xA0);

	struct FxWorld
	{
		XHash name;
		unsigned int unknown8;
		unsigned int unknownC;
		FxGlassGlobals glassGlob;
		FxGlassSystem glassSys;
		unsigned int transientZoneCount;
		FxWorldTransientZone* transientZones[1536];
		char unknown30D0[0xC0];
	}; assert_sizeof(FxWorld, 0x3190);
	assert_offsetof(FxWorld, transientZones, 0xD0);

	enum EdgeQueryType : std::uint8_t
	{
		EDGE_QUERY_LADDER = 2,
	};

	struct FlaggedEdgeMetadata
	{
		float packedAdjacentNormal;
		unsigned short packedOpenAngle;
		unsigned char flags;
	}; assert_sizeof(FlaggedEdgeMetadata, 0x8);

	struct PMROctreeNode
	{
		unsigned short uniformGridIndex[3];
		char depth;
		unsigned char flags;
		union
		{
			unsigned int parentNodeIndex;
			unsigned int qEdgeTableIndex;
		};
		union
		{
			unsigned int childNodeSetIndex;
			unsigned int qEdgeTableCount;
		};
	}; assert_sizeof(PMROctreeNode, 0x10);

	struct PMROctreeMetadata
	{
		float4 nodeHalfWidth[16];
		float4 minExtent;
		PMROctreeNode rootNode;
		unsigned int nodeSetCount;
		float nodeBoundingRadiusSq[16];
		unsigned char edgeBucket;
		unsigned char flags;
		char pad[10];
	}; assert_sizeof(PMROctreeMetadata, 0x170);

	struct PMROctreeNodeSet
	{
		PMROctreeNode node[8];
	}; assert_sizeof(PMROctreeNodeSet, 0x80);

	struct EdgeAdjacencyMetadata
	{
		unsigned int startIndex : 23;
		unsigned int mountCount : 2;
		unsigned int interactionCount : 2;
	}; assert_sizeof(EdgeAdjacencyMetadata, 0x4);

	struct EdgeAdjacency
	{
		unsigned short start;
		unsigned short end;
		unsigned int adjEdge;
		unsigned short adjStart;
		unsigned short adjEnd;
	}; assert_sizeof(EdgeAdjacency, 0xC);

	struct MapEdgeList
	{
		XHash name;
		vec3_t mins;
		vec3_t maxs;
		unsigned int transientIndex;
		unsigned int dynamicQueryTypes;
		unsigned int staticQueryTypes;
		unsigned int numDynamicEdges;
		unsigned int numStaticEdges;
		bool valid;
		unsigned int numEdges;
		float4 (*edges)[2];
		FlaggedEdgeMetadata* edgeMetadata;
		unsigned int numEdgeOctrees;
		PMROctreeMetadata* edgeOctrees;
		unsigned int numEdgeOctreeNodeSet;
		PMROctreeNodeSet* edgeOctreeNodeSets;
		unsigned int numEdgeIndices;
		unsigned int* edgeIndices;
		unsigned int numEdgeAdjacencyMetadata;
		EdgeAdjacencyMetadata* edgeAdjacencyMetadata;
		unsigned int numEdgeAdjacency;
		EdgeAdjacency* edgeAdjacency;
	}; assert_sizeof(MapEdgeList, 0xA0);
	assert_offsetof(MapEdgeList, edges, 0x40);
	assert_offsetof(MapEdgeList, edgeAdjacency, 0x98);

	struct TriggerModel
	{
		int contents;
		unsigned short hullCount;
		unsigned short firstHull;
		unsigned short windingCount;
		unsigned short firstWinding;
		unsigned int flags;
		PhysicsAsset* physicsAsset;
		unsigned short physicsShapeOverrideIdx;
	}; assert_sizeof(TriggerModel, 0x20);

	struct TriggerHull
	{
		Bounds bounds;
		int contents;
		unsigned short slabCount;
		unsigned short firstSlab;
	}; assert_sizeof(TriggerHull, 0x20);

	struct TriggerSlab
	{
		vec3_t dir;
		float midPoint;
		float halfSize;
	}; assert_sizeof(TriggerSlab, 0x14);

	struct TriggerWinding
	{
		vec3_t dir;
		unsigned short pointCount;
		unsigned short firstPoint;
		unsigned int flags;
	}; assert_sizeof(TriggerWinding, 0x14);

	struct TriggerWindingPoint
	{
		vec3_t loc;
	}; assert_sizeof(TriggerWindingPoint, 0xC);

	struct MapTriggers
	{
		unsigned int count;
		TriggerModel* models;
		unsigned int hullCount;
		TriggerHull* hulls;
		unsigned int slabCount;
		TriggerSlab* slabs;
		unsigned int windingCount;
		TriggerWinding* windings;
		unsigned int windingPointCount;
		TriggerWindingPoint* windingPoints;
	}; assert_sizeof(MapTriggers, 0x50);

	struct ClientTriggerModel
	{
		unsigned short hullCount;
		unsigned int firstHull;
		unsigned int flags;
	}; assert_sizeof(ClientTriggerModel, 0xC);

	struct ClientTriggerHull
	{
		Bounds triggerSpaceBounds;
		unsigned short slabCount;
		unsigned int firstSlab;
	}; assert_sizeof(ClientTriggerHull, 0x20);

	struct ClientMapTriggers
	{
		unsigned int count;
		ClientTriggerModel* models;
		unsigned int hullCount;
		ClientTriggerHull* hulls;
		unsigned int slabCount;
		TriggerSlab* slabs;
	}; assert_sizeof(ClientMapTriggers, 0x30);

	struct CTAudRvbPanInfo
	{
		bool hasCustomPosition;
		vec3_t position;
		float maxWallDistance;
		float minReverbVolume;
	}; assert_sizeof(CTAudRvbPanInfo, 0x18);

	struct ClientTriggers
	{
		ClientMapTriggers trigger;
		unsigned int triggerStringLength;
		char* triggerString;
		short* visionSetTriggers;
		unsigned short* triggerType;
		vec3_t* origins;
		float* scriptDelay;
		float* priority;
		short* audioTriggers;
		short* blendLookup;
		short* npcTriggers;
		short* audioStateIds;
		SndBankTransient** detailSoundBank;
		CTAudRvbPanInfo* audioRvbPanInfo;
		short* parent;
		ClientEntityLinkToDef** linkTo;
		SpatialPartition_Tree* spatialTree;
	}; assert_sizeof(ClientTriggers, 0xB0);

	struct ClientTriggerBlendNode
	{
		vec3_t pointA;
		vec3_t pointB;
		unsigned short triggerA;
		unsigned short triggerB;
	}; assert_sizeof(ClientTriggerBlendNode, 0x1C);

	struct ClientTriggerBlend
	{
		unsigned short numClientTriggerBlendNodes;
		ClientTriggerBlendNode* blendNodes;
	}; assert_sizeof(ClientTriggerBlend, 0x10);

	struct SpawnPointEntityRecord
	{
		unsigned short index;
		scr_string_t name;
		scr_string_t target;
		scr_string_t script_noteworthy;
		vec3_t origin;
		vec3_t angles;
	}; assert_sizeof(SpawnPointEntityRecord, 0x28);

	struct SpawnPointRecordList
	{
		unsigned short spawnsCount;
		SpawnPointEntityRecord* spawns;
	}; assert_sizeof(SpawnPointRecordList, 0x10);

	struct SplinePointEntityRecord
	{
		int splineId;
		int splineNodeId;
		scr_string_t splineNodeLabel;
		scr_string_t targetname;
		scr_string_t target;
		scr_string_t string;
		float speed;
		float splineNodeTension;
		vec3_t origin;
		vec3_t angles;
		float throttle;
		vec2_t corridorDims;
		vec3_t tangent;
		float distToNextNode;
		vec3_t positionCubic[4];
		vec3_t tangentQuadratic[3];
	}; assert_sizeof(SplinePointEntityRecord, 0xA8);

	struct SplinePointRecordList
	{
		unsigned short splinePointCount;
		float splineLength;
		SplinePointEntityRecord* splinePoints;
	}; assert_sizeof(SplinePointRecordList, 0x10);

	struct SplineRecordList
	{
		unsigned short splineCount;
		SplinePointRecordList* splines;
	}; assert_sizeof(SplineRecordList, 0x10);

	struct cmodel_t
	{
		Bounds bounds;
		float radius;
		PhysicsAsset* physicsAsset;
		unsigned short physicsShapeOverrideIdx;
		unsigned short navObstacleIdx;
		unsigned int edgeFirstIndex;
		unsigned int edgeTotalCount;
	}; assert_sizeof(cmodel_t, 0x38);

	struct CM_ClientModel
	{
		vec3_t spawnOrigin;
		vec3_t spawnAngles;
		const XModel* model;
		scr_string_t animationTreeName;
		XAnimParts* animation;
		scr_string_t name;
		bool noPhysics;
		bool noCloth;
	}; assert_sizeof(CM_ClientModel, 0x38);

	enum DynEntityListId : std::uint16_t
	{
		DEFAULT_DYNENTITY_LIST_ID = 0x600,
		DYNENTITY_LIST_ID_INVALID = 0x600,
		DYNENTITY_LIST_ID_UNLOADING = 0x601,
	};

	struct SpatialPartition_Population_Partition
	{
		float dist;
		unsigned int axis : 2;
		unsigned int rightChild : 29;
	}; assert_sizeof(SpatialPartition_Population_Partition, 0x8);

	struct SpatialPartition_Population_Tree
	{
		SpatialPartition_Population_Partition* partitions;
		ExtentBounds* extents;
		unsigned int partitionCount;
	}; assert_sizeof(SpatialPartition_Population_Tree, 0x18);

	struct SpatialPartition_Population
	{
		SpatialPartition_Population_Tree* tree;
		SpatialPartition_Population_Node* buckets;
		SpatialPartition_Population_Node* (*getNodeFromIndex)(const SpatialPartition_Population*, unsigned int);
		unsigned int (*getIndexFromNode)(const SpatialPartition_Population*, const SpatialPartition_Population_Node*);
		void* userData;
		unsigned int partitionCount;
		unsigned int currentPopulation;
		bool bucketsAreChanging;
	}; assert_sizeof(SpatialPartition_Population, 0x38);

	struct SpatialPartition_Population_TransientMap
	{
		unsigned int transientCount;
		bitarray_dynamic* partitionsForTransient;
	}; assert_sizeof(SpatialPartition_Population_TransientMap, 0x10);

	struct ClientEntAnchor
	{
		scr_string_t name;
		int entNum;
	}; assert_sizeof(ClientEntAnchor, 0x8);

	struct ScriptablePhysicsLimits
	{
		unsigned int clientStandaloneMainRigidBodyCount;
		unsigned int clientStandaloneDetailedRigidBodyCount;
		unsigned int clientStandaloneMotionCount;
		unsigned int serverStandaloneMainRigidBodyCount;
		unsigned int serverStandaloneDetailedRigidBodyCount;
		unsigned int serverStandaloneMotionCount;
	}; assert_sizeof(ScriptablePhysicsLimits, 0x18);

	struct ScriptableInstance
	{
		const ScriptableDef* initialDef;
		vec3_t initialOrigin;
		vec3_t initialAngles;
		scr_string_t classname;
		scr_string_t target;
		scr_string_t targetname;
		scr_string_t script_linkname;
		scr_string_t script_linkto;
		scr_string_t script_noteworthy;
		unsigned short lightIndices[5];
		unsigned short ffMemCost;
		unsigned short mapEntLookup;
		char flags;
		char padding[1];
	}; assert_sizeof(ScriptableInstance, 0x48);

	struct Scriptable_EventSun_Data
	{
		int startTime;
		int transTime;
		vec3_t startColorLinearSrgb;
		float startIntensity;
		float targetIntensity;
		vec3_t startAngles;
		vec3_t targetAngles;
	}; assert_sizeof(Scriptable_EventSun_Data, 0x34);

	struct ScriptableReservedDynent
	{
		unsigned int dynentId;
		short next;
	}; assert_sizeof(ScriptableReservedDynent, 0x8);

	struct ScriptableReservedDynents
	{
		short freeHead;
		unsigned int numReservedDynents;
		ScriptableReservedDynent* reservedDynents;
	}; assert_sizeof(ScriptableReservedDynents, 0x10);

	struct ScriptableMapEnts
	{
		unsigned int totalInstanceCount;
		unsigned int mapInstanceCount;
		unsigned int reservedInstanceCount;
		unsigned int lootInstanceCount;
		unsigned int serverInstanceCount;
		unsigned int serverFixedPartCount;
		unsigned int serverUsablePartCount;
		ScriptablePhysicsLimits physicsLimits;
		ScriptableInstance* mapInstances;
		Scriptable_EventSun_Data sunClientDatas[2];
		ScriptableReservedDynents reservedDynents[2];
		SpatialPartition_Population_Tree* spatialPopulationTree;
		unsigned int ffMemCost;
	}; assert_sizeof(ScriptableMapEnts, 0xD8);
	assert_offsetof(ScriptableMapEnts, reservedDynents, 0xA8);

	struct SpawnGroupPoint
	{
		vec3_t origin;
		vec3_t angles;
		unsigned short cluster;
		unsigned short zone;
	}; assert_sizeof(SpawnGroupPoint, 0x1C);

	struct SpawnGroupCluster
	{
		unsigned short zone;
		unsigned short pointCount;
		unsigned short* points;
		Bounds bounds;
	}; assert_sizeof(SpawnGroupCluster, 0x28);

	struct SpawnGroupZone
	{
		scr_string_t name;
		unsigned short pointCount;
		unsigned short* points;
		unsigned short clusterCount;
		unsigned short* clusters;
		Bounds bounds;
	}; assert_sizeof(SpawnGroupZone, 0x38);

	struct SpawnGroup
	{
		unsigned short pointCount;
		SpawnGroupPoint* points;
		unsigned short clusterCount;
		SpawnGroupCluster* clusters;
		unsigned short zoneCount;
		SpawnGroupZone* zones;
	}; assert_sizeof(SpawnGroup, 0x30);

	struct CreateFxPaletteDef
	{
		scr_string_t aliasName;
		scr_string_t effectPath;
		unsigned short refCount;
	}; assert_sizeof(CreateFxPaletteDef, 0xC);

	struct CreateFxAssetData
	{
		unsigned short fxPaletteCount;
		CreateFxPaletteDef* fxPalette;
	}; assert_sizeof(CreateFxAssetData, 0x10);

	struct ServerExploderDef
	{
		vec3_t origin;
		int delayMsec;
		float damageAmount;
		float damageRadius;
		scr_string_t name;
		scr_string_t earthquakeName;
		scr_string_t rumbleName;
		bool damageEnvironmentOnly;
		bool damageDoOcclusionTraces;
	}; assert_sizeof(ServerExploderDef, 0x28);

	struct ServerSideEffects
	{
		unsigned short exploderCount;
		ServerExploderDef* exploders;
	}; assert_sizeof(ServerSideEffects, 0x10);

	struct MayhemInstance
	{
		GfxPlacement initialPose;
		MayhemData* mayhem;
		ClientEntityLinkToDef* linkTo;
		scr_string_t scriptName;
		float curTime;
		float oldTime;
		unsigned int initialFlags;
		unsigned int flags;
		unsigned int mapEntLookup;
		unsigned short transientIndexStored;
	}; assert_sizeof(MayhemInstance, 0x50);

	struct SpawnerField
	{
		scr_string_t key;
		unsigned int keyCanonical;
		scr_string_t value;
		unsigned char type;
	}; assert_sizeof(SpawnerField, 0x10);

	struct Spawner
	{
		vec3_t origin;
		vec3_t angles;
		SpawnerField* fields;
		int flags;
		int count;
		unsigned int numFields;
		scr_string_t targetname;
		scr_string_t classname;
	}; assert_sizeof(Spawner, 0x38);

	struct SpawnerList
	{
		unsigned int spawnerCount;
		Spawner* spawnerList;
	}; assert_sizeof(SpawnerList, 0x10);

	struct AudioPASpeaker
	{
		vec3_t origin;
		unsigned int nameHash;
		unsigned int entChannelHash;
	}; assert_sizeof(AudioPASpeaker, 0x14);

	struct AudioPropagationNode
	{
		vec3_t position;
		unsigned short numEdges;
		unsigned int edgeStartIndex;
	}; assert_sizeof(AudioPropagationNode, 0x14);

	struct AudioPropagationEdge
	{
		short neighbor;
		short portalIndex;
	}; assert_sizeof(AudioPropagationEdge, 0x4);

	struct CollMapLookupEntry
	{
		const char* targetName;
		int brushIndex;
	}; assert_sizeof(CollMapLookupEntry, 0x10);

	struct MapEntsTrZone;
	struct WaterVis;

	struct MapEntsGuid
	{
		unsigned char bytes[16];
	}; assert_sizeof(MapEntsGuid, 0x10);

	struct MapEntsEntityTable
	{
		unsigned int itemCount;
		unsigned int keyCount;
		unsigned int guidCount;
		unsigned int vectorCount;
		unsigned int stringPoolSize;
		unsigned int* items;
		std::uint64_t* keys;
		MapEntsGuid* guids;
		vec3_t* vectors;
		char* stringPool;
	}; assert_sizeof(MapEntsEntityTable, 0x40);

	struct MapEntsPhysicsRecord
	{
		char unknown0[0x10];
		PhysicsAsset* physicsAsset;
		char unknown18[0x8];
	}; assert_sizeof(MapEntsPhysicsRecord, 0x20);

	struct MapEntsUnknown48
	{
		unsigned int unknown0;
		MapEntsPhysicsRecord* unknown8;
		unsigned int unknown10;
		char* unknown18;
		unsigned int unknown20;
		char* unknown28;
		unsigned int unknown30;
		char* unknown38;
		unsigned int unknown40;
		char* unknown48;
		char* unknown50;
	}; assert_sizeof(MapEntsUnknown48, 0x58);

	struct MapEntsByteList
	{
		unsigned int unknown0;
		unsigned int unknown4;
		char* unknown8;
	}; assert_sizeof(MapEntsByteList, 0x10);

	struct MapEntsSpawnRecord
	{
		char unknown0[0x4];
		scr_string_t unknown4;
		scr_string_t unknown8;
		scr_string_t unknownC;
		char unknown10[0x18];
	}; assert_sizeof(MapEntsSpawnRecord, 0x28);

	struct MapEntsSpawnList
	{
		unsigned short count;
		MapEntsSpawnRecord* records;
	}; assert_sizeof(MapEntsSpawnList, 0x10);

	struct MapEntsSplinePoint
	{
		char unknown0[0x8];
		scr_string_t unknown8;
		scr_string_t unknownC;
		scr_string_t unknown10;
		scr_string_t unknown14;
		char unknown18[0x90];
	}; assert_sizeof(MapEntsSplinePoint, 0xA8);

	struct MapEntsSpline
	{
		unsigned short pointCount;
		MapEntsSplinePoint* points;
	}; assert_sizeof(MapEntsSpline, 0x10);

	struct MapEntsSplineList
	{
		unsigned short count;
		MapEntsSpline* splines;
	}; assert_sizeof(MapEntsSplineList, 0x10);

	struct MapEntsUnknown18
	{
		char* unknown0;
		char* unknown8;
		unsigned int unknown10;
	}; assert_sizeof(MapEntsUnknown18, 0x18);

	struct MapEntsUnknown38
	{
		MapEntsUnknown18* unknown0;
		unsigned int* unknown8;
		char unknown10[0x18];
		unsigned int unknown28;
		char unknown2C[0xC];
	}; assert_sizeof(MapEntsUnknown38, 0x38);

	struct MapEntsWordList
	{
		unsigned int* words;
		unsigned int unknown8;
	}; assert_sizeof(MapEntsWordList, 0x10);

	struct MapEntsWordLists
	{
		unsigned int count;
		MapEntsWordList* lists;
	}; assert_sizeof(MapEntsWordLists, 0x10);

	struct MapEntsWordListTree
	{
		MapEntsWordList* lists;
		unsigned int count;
	}; assert_sizeof(MapEntsWordListTree, 0x10);

	struct MapEntsWordListForest
	{
		MapEntsWordListTree* trees;
		unsigned int count;
	}; assert_sizeof(MapEntsWordListForest, 0x10);

	struct MapEntsScriptStringRecord
	{
		scr_string_t name;
		unsigned int unknown4;
	}; assert_sizeof(MapEntsScriptStringRecord, 0x8);

	struct MapEntsScriptableInstance
	{
		ScriptableDef* def;
		vec3_t initialOrigin;
		vec3_t initialAngles;
		scr_string_t classname;
		scr_string_t target;
		scr_string_t targetname;
		scr_string_t script_linkname;
		scr_string_t script_linkto;
		scr_string_t script_noteworthy;
		scr_string_t unknown38;
		unsigned int unknown3C;
		unsigned int unknown40;
		unsigned int unknown44;
	}; assert_sizeof(MapEntsScriptableInstance, 0x48);

	struct MapEntsUnknown3C0Record28
	{
		char unknown0[0x10];
		char* unknown10;
		unsigned short* unknown18;
		unsigned int unknown20;
	}; assert_sizeof(MapEntsUnknown3C0Record28, 0x28);

	struct MapEntsUnknown3C0
	{
		unsigned int unknown0;
		unsigned int instanceCount;
		char unknown8[0x10];
		unsigned int serverInstanceCount;
		unsigned int serverFixedPartCount;
		unsigned int unknown20;
		unsigned int serverUsablePartCount;
		unsigned int physicsLimits[6];
		char unknown40[0x8];
		MapEntsScriptableInstance* instances;
		MapEntsWordListForest unknown50;
		char unknown60[0x80];
		MapEntsByteList unknownE0;
		MapEntsByteList unknownF0;
		MapEntsUnknown18* unknown100;
		unsigned int unknown108;
		char* unknown110;
		unsigned int unknown118;
		char* unknown120;
		unsigned int unknown128;
		char* unknown130;
		unsigned int unknown138;
		char* unknown140;
		char unknown148[0x8];
		MapEntsUnknown3C0Record28* unknown150;
		SpatialPartition_Tree* unknown158;
		unsigned int unknown160;
		char* unknown168;
		unsigned char unknown170;
		char unknown171[0x17];
	}; assert_sizeof(MapEntsUnknown3C0, 0x188);

	struct MapEntsScriptableRecord18
	{
		char unknown0[0x8];
		ScriptableDef* def;
		char unknown10[0x8];
	}; assert_sizeof(MapEntsScriptableRecord18, 0x18);

	struct MapEntsUnknown548
	{
		unsigned char unknown0;
		char* unknown8;
		unsigned char unknown10;
		MapEntsScriptableRecord18* unknown18;
		unsigned short unknown20;
		char* unknown28;
		unsigned short unknown30;
		char* unknown38;
		char unknown40[0x8];
	}; assert_sizeof(MapEntsUnknown548, 0x48);

	struct MapEntsUnknown590Record
	{
		scr_string_t name;
		char unknown4[0x1C];
	}; assert_sizeof(MapEntsUnknown590Record, 0x20);

	struct MapEntsUnknown590
	{
		unsigned short unknown0;
		MapEntsUnknown590Record* unknown8;
		unsigned short unknown10;
		char* unknown18;
	}; assert_sizeof(MapEntsUnknown590, 0x20);

	struct MapEntsNamedRecord38
	{
		const char* name;
		char unknown8[0x30];
	}; assert_sizeof(MapEntsNamedRecord38, 0x38);

	struct MapEntsWordPair
	{
		unsigned char unknown0;
		unsigned short* unknown8;
	}; assert_sizeof(MapEntsWordPair, 0x10);

	struct MapEntsUnknown5B0Record20
	{
		char unknown0[0x2];
		unsigned short unknown2;
		unsigned short* unknown8;
		unsigned short unknown10;
		unsigned short* unknown18;
	}; assert_sizeof(MapEntsUnknown5B0Record20, 0x20);

	struct MapEntsUnknown5B0Record28
	{
		const char* name;
		char unknown8[0x2];
		unsigned char unknownA;
		char* unknown10;
		unsigned char unknown18;
		MapEntsUnknown5B0Record20* unknown20;
	}; assert_sizeof(MapEntsUnknown5B0Record28, 0x28);

	struct MapEntsUnknown5B0Record20b
	{
		const char* name;
		char unknown8[0x8];
		char* unknown10;
		char unknown18[0x8];
	}; assert_sizeof(MapEntsUnknown5B0Record20b, 0x20);

	struct MapEntsShortList
	{
		unsigned short count;
		unsigned int* unknown8;
	}; assert_sizeof(MapEntsShortList, 0x10);

	struct MapEntsShortWordList
	{
		unsigned short count;
		unsigned short* unknown8;
	}; assert_sizeof(MapEntsShortWordList, 0x10);

	struct MapEntsUnknown5B0
	{
		unsigned char unknown0;
		MapEntsNamedRecord38* unknown8;
		unsigned short unknown10;
		char* unknown18;
		unsigned short unknown20;
		MapEntsWordPair* unknown28;
		unsigned short unknown30;
		MapEntsUnknown5B0Record28* unknown38;
		MapEntsShortList unknown40;
		unsigned short unknown50;
		MapEntsUnknown5B0Record20b* unknown58;
		MapEntsShortWordList unknown60;
		char unknown70[0x8];
		MapEntsWordListForest unknown78;
	}; assert_sizeof(MapEntsUnknown5B0, 0x88);

	struct MapEntsAssetLists
	{
		ScriptableDef** scriptables;
		unsigned int scriptableCount;
		XAnimDynamicBones** dynamicBones;
		unsigned int dynamicBonesCount;
		XAnimProceduralBones** proceduralBones;
		unsigned int proceduralBonesCount;
	}; assert_sizeof(MapEntsAssetLists, 0x30);

	struct MapEntsSoundData
	{
		char unknown0[0x10];
		SndModifier* modifier;
		char unknown18[0xC0];
	}; assert_sizeof(MapEntsSoundData, 0xD8);

	struct MapEntsSoundRecord
	{
		char unknown0[0x8];
		MapEntsSoundData* data;
		char unknown10[0x20];
		SndAsset* asset;
		char unknown38[0x8];
	}; assert_sizeof(MapEntsSoundRecord, 0x40);

	struct MapEntsSoundList
	{
		MapEntsSoundRecord* records;
		char unknown8[0x10];
		unsigned short count;
		char unknown1A[0x16];
	}; assert_sizeof(MapEntsSoundList, 0x30);

	struct MapEntsEffectRecord40
	{
		vec3_t origin;
		vec3_t angles;
		char unknown18[0x8];
		MapEntsSoundList* sounds;
		float radius;
		int delayMsec;
		ParticleSystemDef* vfx;
		scr_string_t unknown38;
		char unknown3C[0x4];
	}; assert_sizeof(MapEntsEffectRecord40, 0x40);

	struct MapEntsEffectRecord38
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		ParticleSystemDef* vfx;
		char unknown30[0x8];
	}; assert_sizeof(MapEntsEffectRecord38, 0x38);

	struct MapEntsSoundUser30
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x8];
	}; assert_sizeof(MapEntsSoundUser30, 0x30);

	struct MapEntsSoundUser38
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x10];
	}; assert_sizeof(MapEntsSoundUser38, 0x38);

	struct MapEntsSoundUser40
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x18];
	}; assert_sizeof(MapEntsSoundUser40, 0x40);

	struct MapEntsSoundUser1C8
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x1A0];
	}; assert_sizeof(MapEntsSoundUser1C8, 0x1C8);

	struct MapEntsScriptStringPair
	{
		scr_string_t unknown0;
		scr_string_t unknown4;
		char unknown8[0x1C];
	}; assert_sizeof(MapEntsScriptStringPair, 0x24);

	struct MapEntsEffects
	{
		unsigned int oneshotEffectCount;
		MapEntsEffectRecord40* oneshotEffects;
		SpatialPartition_Tree* oneshotEffectsTree;
		unsigned int unknown18;
		unsigned int* unknown20;
		unsigned int unknown28;
		MapEntsEffectRecord40* unknown30;
		unsigned int unknown38;
		MapEntsSoundUser38* unknown40;
		unsigned int unknown48;
		MapEntsSoundUser30* unknown50;
		unsigned int unknown58;
		MapEntsSoundUser40* unknown60;
		unsigned int unknown68;
		MapEntsSoundUser1C8* unknown70;
		SpatialPartition_Tree* unknown78;
		unsigned int unknown80;
		MapEntsEffectRecord38* unknown88;
		SpatialPartition_Tree* unknown90;
		unsigned int unknown98;
		MapEntsScriptStringPair* unknownA0;
		unsigned int unknownA8;
		unsigned short* unknownB0;
		char unknownB8[0x8];
	}; assert_sizeof(MapEntsEffects, 0xC0);

	struct MapEntsScriptStringPair0C
	{
		scr_string_t unknown0;
		scr_string_t unknown4;
		char unknown8[0x4];
	}; assert_sizeof(MapEntsScriptStringPair0C, 0xC);

	struct MapEntsScriptStringPairList
	{
		unsigned short count;
		MapEntsScriptStringPair0C* records;
	}; assert_sizeof(MapEntsScriptStringPairList, 0x10);

	struct MapEntsUnknown778Record
	{
		char unknown0[0x18];
		scr_string_t unknown18;
		scr_string_t unknown1C;
		scr_string_t unknown20;
		char unknown24[0x4];
	}; assert_sizeof(MapEntsUnknown778Record, 0x28);

	struct MapEntsUnknown778
	{
		unsigned short count;
		MapEntsUnknown778Record* records;
	}; assert_sizeof(MapEntsUnknown778, 0x10);

	struct MapEntsMayhemRecord
	{
		char unknown0[0x20];
		MayhemData* mayhem;
		char* unknown28;
		scr_string_t unknown30;
		char unknown34[0x1C];
	}; assert_sizeof(MapEntsMayhemRecord, 0x50);

	struct MapEntsDecalRecord
	{
		char unknown0[0x40];
		Material* material;
		GfxDecalVolumeMask* mask;
		char unknown50[0x18];
	}; assert_sizeof(MapEntsDecalRecord, 0x68);

	struct MapEntsDecalList
	{
		MapEntsDecalRecord* records;
		unsigned int count;
	}; assert_sizeof(MapEntsDecalList, 0x10);

	struct MapEntsUnknown7A8Point
	{
		char unknown0[0x8];
		scr_string_t unknown8;
		char unknownC[0x4];
	}; assert_sizeof(MapEntsUnknown7A8Point, 0x10);

	struct MapEntsUnknown7A8Record
	{
		char unknown0[0x18];
		MapEntsUnknown7A8Point* points;
		char unknown20[0x8];
		unsigned int pointCount;
		scr_string_t unknown2C;
		scr_string_t unknown30;
		char unknown34[0x4];
	}; assert_sizeof(MapEntsUnknown7A8Record, 0x38);

	struct MapEntsUnknown7A8
	{
		unsigned int count;
		MapEntsUnknown7A8Record* records;
	}; assert_sizeof(MapEntsUnknown7A8, 0x10);

	struct MapEntsNamedRecord10
	{
		const char* name;
		char unknown8[0x8];
	}; assert_sizeof(MapEntsNamedRecord10, 0x10);

	struct MapEntsUnknown218Data
	{
		char unknown0[0x58];
		unsigned int unknown58;
		char* unknown60;
	}; assert_sizeof(MapEntsUnknown218Data, 0x68);

	struct MapEntsUnknown218Record48
	{
		char unknown0[0xC];
		unsigned int unknownC;
		char* unknown10;
		unsigned int unknown18;
		char* unknown20;
		unsigned int unknown28;
		unsigned int* unknown30;
		unsigned int unknown38;
		char* unknown40;
	}; assert_sizeof(MapEntsUnknown218Record48, 0x48);

	struct MapEntsUnknown218Record18
	{
		char unknown0[0x8];
		unsigned int unknown8;
		unsigned short* unknown10;
	}; assert_sizeof(MapEntsUnknown218Record18, 0x18);

	struct MapEntsUnknown218Record60
	{
		char unknown0[0x30];
		unsigned int unknown30;
		unsigned int unknown34;
		char* unknown38;
		unsigned int unknown40;
		char* unknown48;
		char unknown50[0x8];
		char* unknown58;
	}; assert_sizeof(MapEntsUnknown218Record60, 0x60);

	struct WaterWaveLayer
	{
		float unknown0[2];
		float unknown8[2];
		float angle;
		float unknown14;
		float unknown18[4];
		float remapScale;
		float remapBias;
		float unknown30[2];
		float angleDegrees;
	}; assert_sizeof(WaterWaveLayer, 0x3C);

	struct MapEntsUnknown218
	{
		const char* unknown0;
		char unknown8[0x10];
		const char* unknown18;
		const char* unknown20;
		char unknown28[0xC];
		unsigned int unknown34;
		unsigned int* unknown38;
		unsigned int unknown40;
		unsigned int* unknown48;
		unsigned int unknown50;
		unsigned int* unknown58;
		char unknown60[0x8];
		MapEntsUnknown218Data* unknown68;
		int unknown70;
		unsigned int waveLayerCount;
		WaterWaveLayer* waveLayers;
		unsigned int unknown80;
		unsigned int unknown84;
		char* unknown88;
		unsigned short* unknown90;
		char unknown98[0x54];
		unsigned int unknownEC;
		unsigned int unknownF0;
		unsigned int* unknownF8;
		unsigned int unknown100;
		char* unknown108;
		MapEntsUnknown218Record48* unknown110;
		char unknown118[0x5C];
		unsigned int unknown174;
		unsigned int unknown178;
		unsigned int* unknown180;
		unsigned int unknown188;
		char* unknown190;
		MapEntsUnknown218Record18* unknown198;
		char unknown1A0[0x44];
		unsigned int unknown1E4;
		unsigned int unknown1E8;
		unsigned int* unknown1F0;
		unsigned int unknown1F8;
		char* unknown200;
		MapEntsUnknown218Record60* unknown208;
		char unknown210[0x8];
	}; assert_sizeof(MapEntsUnknown218, 0x218);

	struct MapEntsUnknown830Record
	{
		char unknown0[0x14];
		unsigned int unknown14;
		char* unknown18;
	}; assert_sizeof(MapEntsUnknown830Record, 0x20);

	struct MapEntsUnknown840Record
	{
		char unknown0[0x28];
		unsigned int unknown28;
		char* unknown30;
		unsigned int unknown38;
		char* unknown40;
	}; assert_sizeof(MapEntsUnknown840Record, 0x48);

	struct MapEntsUnknown860Record
	{
		char unknown0[0x18];
		unsigned int unknown18;
		char* unknown20;
	}; assert_sizeof(MapEntsUnknown860Record, 0x28);

	struct MapEntsWaterRegion
	{
		char unknown0[0x14];
		float height;
		char unknown18[0xC];
	}; assert_sizeof(MapEntsWaterRegion, 0x24);

	struct MapEntsWaterBody
	{
		char unknown0[0xC];
		float height;
		char unknown10[0xC];
	}; assert_sizeof(MapEntsWaterBody, 0x1C);

	struct MapEntsWaterPoint
	{
		char unknown0[0x8];
		float height;
		char unknownC[0x4];
	}; assert_sizeof(MapEntsWaterPoint, 0x10);

	struct MapEntsUnknownB70
	{
		unsigned int unknown0;
		unsigned int unknown4;
		unsigned int unknown8;
		unsigned int unknownC;
		char* unknown10;
		char* unknown18;
		char* unknown20;
		unsigned int* unknown28;
		unsigned int* unknown30;
	}; assert_sizeof(MapEntsUnknownB70, 0x38);

	struct GfxWaterWaveLayer
	{
		float scale[2];
		float unknown8[2];
		float rotation[4];
		float amplitude;
		float unknown24[3];
		float unknown30[2];
		float unknown38[4];
	}; assert_sizeof(GfxWaterWaveLayer, 0x48);

	struct GfxWaterDynamics
	{
		unsigned int flags;
		unsigned int waveCount;
		char unknown8[0xC];
		unsigned int unknown14;
		vec3_t baseColor;
		char unknown24[0xC0];
		GfxWaterWaveLayer waveLayers[4];
		char unknown204[0xEC];
		float unknown2F0[3];
		float unknown2FC[2];
		char unknown304[0x9C];
	}; assert_sizeof(GfxWaterDynamics, 0x3A0);

	struct MapEnts
	{
		XHash name;
		MapEntsEntityTable entityTable;
		MapEntsUnknown48 unknown48;
		unsigned int unknownA0;
		MapEntsByteList unknownA8;
		MapEntsSpawnList spawnList;
		MapEntsSplineList splineList;
		unsigned int havokEntsShapeDataSize;
		char* havokEntsShapeData;
		unsigned int numSubModels;
		cmodel_t* cmodels;
		unsigned int transientZoneCount;
		MapEntsTrZone** transientZones;
		char* unknown108;
		char unknown110[0x4];
		unsigned int numEdgeLists;
		MapEdgeList** edgeLists;
		SpatialPartition_Tree* edgeListSpatialTree;
		unsigned int numClientModels;
		CM_ClientModel* clientModels;
		unsigned int dynEntCount[2];
		unsigned int dynEntCountTotal;
		unsigned short dynEntityListsCount;
		DynEntityListId* dynEntListIds;
		unsigned short dynEntPhysicsSetupHead[2][2];
		unsigned short dynEntPhysicsSetupTail[2][2];
		unsigned short dynEntNoSpatialCount[2];
		unsigned short dynEntMaxClientHistoryCount;
		unsigned short unknown166;
		unsigned short dynEntPosePartCounts[256]; // 0x4A38000
		MapEntsUnknown38* unknown368[2];
		MapEntsWordLists* unknown378[2];
		char unknown388[0x8];
		MapEntsWordListForest unknown390;
		MapEntsWordListForest unknown3A0;
		unsigned int unknown3B0;
		MapEntsScriptStringRecord* unknown3B8;
		MapEntsUnknown3C0 unknown3C0;
		MapEntsUnknown548 unknown548;
		MapEntsUnknown590 unknown590;
		MapEntsUnknown5B0 unknown5B0;
		MapEntsAssetLists unknown638;
		MapEntsAssetLists unknown668;
		MapEntsEffects effects;
		MapEntsScriptStringPairList unknown758;
		unsigned int unknown768;
		scr_string_t* unknown770;
		MapEntsUnknown778 unknown778;
		unsigned int effectCount;
		unsigned int mayhemCount;
		MapEntsMayhemRecord* mayhems;
		unsigned int decalListCount;
		MapEntsDecalList* decalLists;
		MapEntsUnknown7A8 unknown7A8;
		unsigned int unknown7B8;
		char* unknown7C0;
		unsigned int unknown7C8;
		char* unknown7D0;
		unsigned int unknown7D8;
		char* unknown7E0;
		unsigned int unknown7E8;
		char* unknown7F0;
		unsigned int unknown7F8;
		MapEntsNamedRecord10* unknown800;
		unsigned int unknown808;
		MapEntsUnknown218* unknown810;
		unsigned int unknown818;
		unsigned int* unknown820;
		unsigned int unknown828;
		MapEntsUnknown830Record* unknown830;
		unsigned int unknown838;
		MapEntsUnknown840Record* unknown840;
		unsigned int unknown848;
		char* unknown850;
		unsigned int unknown858;
		MapEntsUnknown860Record* unknown860;
		char unknown868[0x18];
		SpatialPartition_Tree* unknown880;
		char unknown888[0x4];
		unsigned int vectorFieldCount;
		VectorField** vectorFields;
		unsigned int unknown898;
		unsigned int waterVisCount;
		WaterVis** waterVis;
		unsigned int* unknown8A8;
		unsigned int unknown8B0;
		char unknown8B4[0x8];
		unsigned int unknown8BC;
		unsigned int unknown8C0;
		unsigned int unknown8C4;
		unsigned int unknown8C8;
		char unknown8CC[0x4];
		unsigned int unknown8D0;
		unsigned int unknown8D4;
		unsigned int unknown8D8;
		char unknown8DC[0x4];
		GfxWaterDynamics* waterDynamics;
		char* unknown8E8;
		char* unknown8F0;
		char* unknown8F8;
		unsigned short* unknown900;
		unsigned short* unknown908;
		char* unknown910;
		char* unknown918;
		MapEntsUnknown218 unknown920;
		char* unknownB38;
		char* unknownB40;
		char* unknownB48;
		unsigned short* unknownB50;
		char unknownB58[0x18];
		MapEntsUnknownB70* unknownB70;
	}; assert_sizeof(MapEnts, 0xB78);
	assert_offsetof(MapEnts, havokEntsShapeData, 0xE0);
	assert_offsetof(MapEnts, clientModels, 0x130);
	assert_offsetof(MapEnts, unknown368, 0x368);
	assert_offsetof(MapEnts, unknown3C0, 0x3C0);
	assert_offsetof(MapEnts, effects, 0x698);
	assert_offsetof(MapEnts, mayhems, 0x790);
	assert_offsetof(MapEnts, unknown860, 0x860);
	assert_offsetof(MapEnts, waterDynamics, 0x8E0);
	assert_offsetof(MapEnts, unknown920, 0x920);

	struct StaticModelCollisionInstance
	{
		vec3_t origin;
		vec3_t angles;
		float scale;
	}; assert_sizeof(StaticModelCollisionInstance, 0x1C);

	struct StaticModelCollisionModel
	{
		scr_string_t name;
		PhysicsAsset* physicsAsset;
		XModelDetailCollision* detailCollision;
		unsigned int numInstances;
		StaticModelCollisionInstance* instances;
	}; assert_sizeof(StaticModelCollisionModel, 0x28);

	struct StaticModelCollisionModelList
	{
		unsigned int numModels;
		StaticModelCollisionModel* models;
		unsigned int structureMemoryCost;
	}; assert_sizeof(StaticModelCollisionModelList, 0x18);

	struct Stage
	{
		const char* name;
		vec3_t origin;
		unsigned short triggerIndex;
		unsigned char sunPrimaryLightIndex;
		unsigned int entityUID;
		vec3_t skyRotationAngles;
	}; assert_sizeof(Stage, 0x28);

	struct PhysicsCapacities
	{
		int maxNumRigidBodiesServer;
		int maxNumDetailRigidBodiesServer;
		int maxNumConstraintsServer;
		int maxNumMotionsServer;
		int maxNumRigidBodiesClient;
		int maxNumDetailRigidBodiesClient;
		int maxNumConstraintsClient;
		int maxNumMotionsClient;
	}; assert_sizeof(PhysicsCapacities, 0x20);

	struct CollisionHeatmapEntry
	{
		int vertexCount;
		float vertexDensity;
		vec3_t minExtent;
		vec3_t maxExtent;
	}; assert_sizeof(CollisionHeatmapEntry, 0x20);

	struct TopDownMapDataHeader
	{
		int version;
		int samplesPerAxis;
		vec2_t bottomLeft;
		vec2_t topRight;
	}; assert_sizeof(TopDownMapDataHeader, 0x18);

	struct TopDownMapDataContent
	{
		unsigned char navMeshVisible[8193];
	};

	struct TopDownMapData
	{
		TopDownMapDataHeader header;
		TopDownMapDataContent content;
	}; assert_sizeof(TopDownMapData, 0x201C);

	enum PhysicsContents : std::uint32_t
	{
		PHYSICS_CONTENTS_SOLID = 0x1,
		PHYSICS_CONTENTS_FOLIAGE = 0x2,
		PHYSICS_CONTENTS_VEHICLETRIGGER = 0x8,
		PHYSICS_CONTENTS_GLASS = 0x10,
		PHYSICS_CONTENTS_WATER = 0x20,
		PHYSICS_CONTENTS_AINOSHOOT = 0x40,
		PHYSICS_CONTENTS_MISSILECLIP = 0x80,
		PHYSICS_CONTENTS_ITEM = 0x100,
		PHYSICS_CONTENTS_VEHICLECLIP = 0x200,
		PHYSICS_CONTENTS_ITEMCLIP = 0x400,
		PHYSICS_CONTENTS_SKY = 0x800,
		PHYSICS_CONTENTS_AINOSIGHT = 0x1000,
		PHYSICS_CONTENTS_CLIPSHOT = 0x2000,
		PHYSICS_CONTENTS_ACTOR = 0x4000,
		PHYSICS_CONTENTS_PLAYERNOSIGHT = 0x8000,
		PHYSICS_CONTENTS_PLAYERCLIP = 0x10000,
		PHYSICS_CONTENTS_AICLIP = 0x20000,
		PHYSICS_CONTENTS_SENTIENTTRIGGER = 0x40000,
		PHYSICS_CONTENTS_EXPLOSIONCLIP = 0x100000,
		PHYSICS_CONTENTS_SOUNDCLIP = 0x200000,
		PHYSICS_CONTENTS_NONSENTIENTTRIGGER = 0x400000,
		PHYSICS_CONTENTS_VEHICLE = 0x800000,
		PHYSICS_CONTENTS_MANTLE = 0x1000000,
		PHYSICS_CONTENTS_PLAYER = 0x2000000,
		PHYSICS_CONTENTS_SOUNDREFLECT = 0x4000000,
		PHYSICS_CONTENTS_USECLIP = 0x20000000,
		PHYSICS_CONTENTS_PLAYERTRIGGER = 0x40000000,
	};

	enum SurfaceType
	{
		SURFACE_TYPE_NONE = 0,
		SURFACE_TYPE_BARK = 1,
		SURFACE_TYPE_BRICK = 2,
		SURFACE_TYPE_CARPET_SOLID = 3,
		SURFACE_TYPE_CLOTH = 4,
		SURFACE_TYPE_CONCRETE_DRY = 5,
		SURFACE_TYPE_DIRT = 6,
		SURFACE_TYPE_FLESH = 7,
		SURFACE_TYPE_FOLIAGE_DRY = 8,
		SURFACE_TYPE_GLASS_PANE = 9,
		SURFACE_TYPE_GRASS_SHORT = 10,
		SURFACE_TYPE_GRAVEL = 11,
		SURFACE_TYPE_ICE_SOLID = 12,
		SURFACE_TYPE_METAL_THICK = 13,
		SURFACE_TYPE_METAL_GRATE = 14,
		SURFACE_TYPE_MUD = 15,
		SURFACE_TYPE_PAPER = 16,
		SURFACE_TYPE_PLASTER = 17,
		SURFACE_TYPE_ROCK = 18,
		SURFACE_TYPE_SAND = 19,
		SURFACE_TYPE_SNOW = 20,
		SURFACE_TYPE_WATER = 21,
		SURFACE_TYPE_WOOD_SOLID = 22,
		SURFACE_TYPE_ASPHALT_DRY = 23,
		SURFACE_TYPE_CERAMIC = 24,
		SURFACE_TYPE_PLASTIC = 25,
		SURFACE_TYPE_RUBBER = 26,
		SURFACE_TYPE_FRUIT = 27,
		SURFACE_TYPE_METAL_CAR = 28,
		SURFACE_TYPE_RIOTSHIELD = 29,
		SURFACE_TYPE_SLUSH = 30,
		SURFACE_TYPE_ASPHALT_WET = 31,
		SURFACE_TYPE_CARPET_WOOD = 32,
		SURFACE_TYPE_CARPET_METAL = 33,
		SURFACE_TYPE_CONCRETE_WET = 34,
		SURFACE_TYPE_CUSHION = 35,
		SURFACE_TYPE_DEFAULT = 36,
		SURFACE_TYPE_FOLIAGE_WET = 37,
		SURFACE_TYPE_GLASS_BROKEN = 38,
		SURFACE_TYPE_GLASS_SOLID = 39,
		SURFACE_TYPE_GLASS_VEHICLE = 40,
		SURFACE_TYPE_GRASS_TALL = 41,
		SURFACE_TYPE_ICE_THIN = 42,
		SURFACE_TYPE_METAL_THIN = 43,
		SURFACE_TYPE_METAL_HELICOPTER = 44,
		SURFACE_TYPE_TILE = 45,
		SURFACE_TYPE_METAL_TANK = 46,
		SURFACE_TYPE_BODY_ARMOR = 47,
		SURFACE_TYPE_DRYWALL = 48,
		SURFACE_TYPE_MUD_RIVERBED = 49,
		SURFACE_TYPE_WATER_KNEE = 50,
		SURFACE_TYPE_WATER_WAIST = 51,
		SURFACE_TYPE_WOOD_FLOOR = 52,
		SURFACE_TYPE_USER_TERRAIN_1 = 53,
		SURFACE_TYPE_USER_TERRAIN_2 = 54,
		SURFACE_TYPE_USER_TERRAIN_3 = 55,
		SURFACE_TYPE_USER_TERRAIN_4 = 56,
		SURFACE_TYPE_USER_TERRAIN_5 = 57,
		SURFACE_TYPE_USER_TERRAIN_6 = 58,
		SURFACE_TYPE_USER_TERRAIN_7 = 59,
		SURFACE_TYPE_USER_TERRAIN_8 = 60,
		SURFACE_TYPE_USER_TERRAIN_9 = 61,
		SURFACE_TYPE_CINDERBLOCK = 62,
		SURFACE_TYPE_CODE_RESERVED = 63,

		SURFACE_TYPE_COUNT = 64
	};

	struct HavokPhysicsShapeTagData
	{
		unsigned int collisionFilterInfo;
		int materialCRC;
		unsigned short materialId;
		unsigned long long userData;
	}; assert_sizeof(HavokPhysicsShapeTagData, 24);

	struct hkcdPrimitiveDataRun
	{
		unsigned short value;
		unsigned char index;
		unsigned char count;
	}; assert_sizeof(hkcdPrimitiveDataRun, 4);

	struct ClipMapUnknown18Entry
	{
		unsigned int count;
		char* data;
	}; assert_sizeof(ClipMapUnknown18Entry, 0x10);

	struct ClipMapUnknown18
	{
		ExtentBounds bounds;
		unsigned short entryCount;
		unsigned char sunPrimaryLightIndex;
		char unknown1B;
		vec3_t skyRotationAngles;
		Material* material;
		ClipMapUnknown18Entry* entries;
		char unknown38[0x8];
		void* unknown40;
	}; assert_sizeof(ClipMapUnknown18, 0x48);

	struct ClipMapUnknown21F8
	{
		char unknown0[0x8];
		unsigned int count;
		char* unknown10;
		unsigned int* unknown18;
	}; assert_sizeof(ClipMapUnknown21F8, 0x20);

	struct clipMap_t
	{
		XHash name;
		char unknown8[0x8];
		MapEnts* mapEnts;
		ClipMapUnknown18* unknown18;
		unsigned char unknown20;
		MapEntsUnknown48 unknown28;
		vec3_t broadphaseMin;
		vec3_t broadphaseMax;
		char unknown98[0x20];
		unsigned int havokWorldShapeDataSize;
		char* havokWorldShapeData;
		char unknownC8[0x2100];
		unsigned int unknown21C8;
		char* unknown21D0;
		char unknown21D8[0x10];
		char* unknown21E8;
		unsigned int unknown21F0;
		ClipMapUnknown21F8* unknown21F8;
		const char* visionSetName;
		unsigned int unknown2208;
	}; assert_sizeof(clipMap_t, 0x2210);
	assert_offsetof(clipMap_t, havokWorldShapeData, 0xC0);
	assert_offsetof(clipMap_t, unknown21D0, 0x21D0);
	assert_offsetof(clipMap_t, unknown21E8, 0x21E8);
	assert_offsetof(clipMap_t, visionSetName, 0x2200);

	struct LocalizeEntry
	{
		XHash name;
		const char* value;
	}; assert_sizeof(LocalizeEntry, 0x10);

	struct TracerDef
	{
		XHash name;
		char unknown8[0x8];
		FxCombinedDef effects[10];
		char unknown60[0x68];
		TracerDef* unknownC8;
		char unknownD0[0x8];
		Material* material;
		char unknownE0[0x60];
	}; assert_sizeof(TracerDef, 0x140);

	struct ClientCharacter
	{
		XHash name;
		ScriptableDef* scriptableDef;
		const char* animFileName;
		const char* animTreeName;
	}; assert_sizeof(ClientCharacter, 0x20);

	struct Movie
	{
		XHash name;
		char unknown8[0x10];
		std::uint64_t* unknown18;
		unsigned int unknown18Count;
		char unknown24[0xC];
		GfxImage* image;
	}; assert_sizeof(Movie, 0x38);
	assert_offsetof(Movie, image, 0x30);

	struct ScenarioUnknown18
	{
		XHash name;
		const char* unknown8;
		char unknown10[0x28];
	}; assert_sizeof(ScenarioUnknown18, 0x38);

	struct ScenarioUnknown20
	{
		XHash name;
		const char* unknown8;
		const char* unknown10;
		unsigned int unknown20Count;
		std::uint64_t* unknown20;
		unsigned int unknown30Count;
		std::uint64_t* unknown30;
		char unknown38[0x8];
	}; assert_sizeof(ScenarioUnknown20, 0x40);
	assert_offsetof(ScenarioUnknown20, unknown30, 0x30);

	struct ScenarioUnknown28
	{
		char unknown[0x10];
	};

	struct ScenarioUnknown30
	{
		XHash name;
		const char* unknown8;
		char unknown10[0x10];
	}; assert_sizeof(ScenarioUnknown30, 0x20);

	struct Scenario
	{
		XHash name;
		unsigned int unknown18Count;
		unsigned int unknown20Count;
		unsigned int unknown28Count;
		unsigned int unknown30Count;
		ScenarioUnknown18* unknown18;
		ScenarioUnknown20* unknown20;
		ScenarioUnknown28* unknown28;
		ScenarioUnknown30* unknown30;
	}; assert_sizeof(Scenario, 0x38);

	struct CoverSelector
	{
		XHash name;
		scr_string_t scrName;
		float distanceWeight;
		bool useDistanceSquared;
		float distanceMin;
		float distanceOptimal;
		float distanceMax;
		float engagementWeight;
		float dangerousWeight;
		float targetDirWeight;
		float moveTowardsTargetWeight;
		float visibleWeight;
		float notVisibleWeight;
		bool considerCoverNodes;
		bool considerTacPoints;
		float strictCoverNodeWeight;
		float concealNodeWeight;
		float exposedNodeWeight;
		float ambushNodeWeight;
		float nodeAngleWeight;
		float secondaryTargetWeight;
		float playerSightWeight;
		float priorityWeight;
		float lmgMountableWeight;
		float indoorWeight;
		float outdoorWeight;
		float heightWeight;
		float targetHeightWeight;
		float stickinessWeight;
		char unknown78[0x10];
	}; assert_sizeof(CoverSelector, 0x88);

	struct ReticleImageList
	{
		unsigned int numImages;
		char unknown4[0x4];
		GfxImage** images;
	}; assert_sizeof(ReticleImageList, 0x10);

	struct ReticleDef
	{
		XHash name;
		const char* widgetName;
		const char* secondaryWidgetName;
		float offsetFromTag;
		float secondaryOffsetFromTag;
		float primaryDefaultScale;
		float secondaryDefaultScale;
		float naturalDistance;
		float minReticleScale;
		float maxReticleScale;
		int naturalFOV;
		ReticleImageList* images;
		bool lockReticleToTag;
		bool secondaryLockReticleToTag;
		bool scaleWithFOV;
		bool primaryAffectedByEMP;
		bool secondaryAffectedByEMP;
		char unknown45[0x3];
		const char* previewImage;
	}; assert_sizeof(ReticleDef, 0x50);
	assert_offsetof(ReticleDef, offsetFromTag, 0x18);
	assert_offsetof(ReticleDef, images, 0x38);
	assert_offsetof(ReticleDef, lockReticleToTag, 0x40);
	assert_offsetof(ReticleDef, previewImage, 0x48);

	struct hkcdSimdTreeNode
	{
		vec4_t lx;
		vec4_t hx;
		vec4_t ly;
		vec4_t hy;
		vec4_t lz;
		vec4_t hz;
		unsigned int data[4];
		bool isLeaf;
		bool isActive;
		char pad[14];
	}; assert_sizeof(hkcdSimdTreeNode, 0x80);

	struct hkRelArrayView
	{
		int offset;
		int size;
	}; assert_sizeof(hkRelArrayView, 0x8);

	struct hkRelArray
	{
		long long offset;
		int size;
		int capacityAndFlags;
	}; assert_sizeof(hkRelArray, 0x10);

	struct hkcdSimdTree
	{
		hkRelArray nodes;
		bool isCompact;
		char pad[7];
	}; assert_sizeof(hkcdSimdTree, 0x18);

	struct hknpShape
	{
		std::uint64_t vtable;
		std::uint64_t sizeAndFlags;
		std::uint64_t refCount;
		unsigned char type;
		unsigned char dispatchType;
		unsigned short flags;
		unsigned char numShapeKeyBits;
		char pad[3];
		float convexRadius;
		char pad2[4];
		std::uint64_t userData;
		char properties[0x10];
	}; assert_sizeof(hknpShape, 0x40);

	struct hknpMeshShapeShapeTagTableEntry
	{
		unsigned int meshPrimitiveKey;
		unsigned short shapeTag;
		char pad[2];
	}; assert_sizeof(hknpMeshShapeShapeTagTableEntry, 0x8);

	struct hknpMeshShapePrimitive
	{
		unsigned char aId;
		unsigned char bId;
		unsigned char cId;
		unsigned char dId;
	}; assert_sizeof(hknpMeshShapePrimitive, 0x4);

	struct hknpMeshShapeVertex16_3
	{
		unsigned short x;
		unsigned short y;
		unsigned short z;
	}; assert_sizeof(hknpMeshShapeVertex16_3, 0x6);

	struct hknpAabb8TreeNode
	{
		unsigned char lx[4];
		unsigned char hx[4];
		unsigned char ly[4];
		unsigned char hy[4];
		unsigned char lz[4];
		unsigned char hz[4];
		unsigned char data[4];
	}; assert_sizeof(hknpAabb8TreeNode, 0x1C);

	struct hknpMeshShapeGeometrySection
	{
		hkRelArrayView sectionBvh;
		hkRelArrayView primitives;
		hkRelArrayView vertexBuffer;
		hkRelArrayView interiorPrimitiveBitField;
		int sectionOffset[3];
		float bitScale8Inv[3];
		short bitOffset[3];
		char pad[2];
	}; assert_sizeof(hknpMeshShapeGeometrySection, 0x40);

	struct hknpMeshShape
	{
		hknpShape base;
		unsigned int shapeTagCodecInfo;
		char pad[0xC];
		vec4_t bitScale16;
		vec4_t bitScale16Inv;
		hkRelArrayView shapeTagTable;
		hkcdSimdTree topLevelTree;
		hkRelArrayView geometrySections;
		char pad2[8];
	}; assert_sizeof(hknpMeshShape, 0xA0);
	assert_offsetof(hknpMeshShape, shapeTagTable, 0x70);
	assert_offsetof(hknpMeshShape, geometrySections, 0x90);

	struct HavokPhysicsXModelCollisionTagData
	{
		unsigned int surfaceFlags;
		unsigned int collisionFilterInfo;
	}; assert_sizeof(HavokPhysicsXModelCollisionTagData, 0x8);

	struct hkArray
	{
		std::uint64_t data;
		int size;
		int capacityAndFlags;
	}; assert_sizeof(hkArray, 0x10);

	struct HavokPhysicsXModelLOD
	{
		hkArray shapes;
		hkArray bodyNames;
		hkArray bodyBindPoses;
		hkArray shapeTagData;
	}; assert_sizeof(HavokPhysicsXModelLOD, 0x40);

	struct HavokPhysicsShapeList
	{
		hkArray shapes;
		hkArray shapeIndices;
		hkArray shapeNames;
		hkArray vertCounts;
		hkArray triCounts;
		hkArray minMaxes;
		int reserved;
		hkArray shapeTagData;
		hkArray shapeContents;
		hkArray convexCounts;
	}; assert_sizeof(HavokPhysicsShapeList, 0x98);
	assert_offsetof(HavokPhysicsShapeList, shapeTagData, 0x68);

	struct hknpShapeInstance
	{
		vec4_t transform[4];
		vec4_t scale;
		std::uint64_t shape;
		unsigned short shapeTag;
		unsigned short destructionTag;
		unsigned char isEmpty;
		unsigned int nextEmptyElement;
		unsigned int instanceId;
		std::uint64_t parentShape;
	}; assert_sizeof(hknpShapeInstance, 0x70);
	assert_offsetof(hknpShapeInstance, shape, 0x50);
	assert_offsetof(hknpShapeInstance, nextEmptyElement, 0x60);

	struct PhysicsLibrary
	{
		XHash name;
		bool isMaterialList;
		bool isBodyQualityList;
		bool isMotionPropertiesList;
		bool isGlobalTypeCompendium;
		unsigned int havokDataSize;
		char* havokData;
	}; assert_sizeof(PhysicsLibrary, 0x18);

	struct Camo
	{
		XHash name;
		scr_string_t internalName;
		char unknownC[0x4];
		GfxImage* unknown10[3];
		GfxImage* unknown28[3];
		GfxImage* unknown40[3];
		GfxImage* unknown58[3];
		GfxImage* unknown70;
		char unknown78[0x128];
		FxCombinedDef unknown1A0;
		char unknown1A8[0x18];
		FxCombinedDef unknown1C0;
		MaterialAnimation* unknown1C8;
	}; assert_sizeof(Camo, 0x1D0);

	struct StaticModelCollisionCompressedInstance
	{
		char unknown0[0x10];
	}; assert_sizeof(StaticModelCollisionCompressedInstance, 0x10);

	struct StaticModelCollisionCompressedModel
	{
		unsigned int name;
		PhysicsAsset* physicsAsset;
		XModelDetailCollision* detailCollision;
		void* shapes[2];
		unsigned short shapeTags[2];
		unsigned int numInstances;
		StaticModelCollisionCompressedInstance* instances;
	}; assert_sizeof(StaticModelCollisionCompressedModel, 0x38);
	assert_offsetof(StaticModelCollisionCompressedModel, numInstances, 0x2C);

	struct StaticModelCollisionCompressedModelList
	{
		unsigned int numModels;
		StaticModelCollisionCompressedModel* models;
		unsigned int structureMemoryCost;
		unsigned int numInstances;
		unsigned int assetCost;
	}; assert_sizeof(StaticModelCollisionCompressedModelList, 0x20);

	struct CollisionTile
	{
		XHash name;
		char unknown8[0x20];
		const char* unknown28;
		StaticModelCollisionCompressedModelList* staticModelCollision;
		char unknown38[0x10];
		unsigned int havokTileShapeDataSize;
		unsigned int unknown4C;
		char* havokTileShapeData;
		char* havokTileShapePointer;
		unsigned int unknown68Size;
		unsigned int unknown64;
		char* unknown68;
		char* unknown70;
		char unknown78[8];
	}; assert_sizeof(CollisionTile, 0x80);


	struct BehaviorTreeActionData
	{
		unsigned short initFn;
		unsigned short processFn;
		unsigned short terminateFn;
		unsigned short processArgsFn;
		bool bProcessBuiltin;
		bool bInitBuiltin;
		bool bTerminateBuiltin;
	};

	struct BehaviorTreeNodeChildren
	{
		unsigned short firstChildOffset;
		unsigned short childCount;
	};

	union BehaviorTreeNodeDataUnion
	{
		BehaviorTreeActionData actionData;
		BehaviorTreeNodeChildren children;
	};

	struct BehaviorTreeDecoratorChildren
	{
		unsigned short firstDecorator;
		unsigned short decoratorCount;
	};

	struct BehaviorTreeNode
	{
		const char* name;
		unsigned char type;
		unsigned char resultOverride;
		int schedule;
		BehaviorTreeNodeDataUnion data;
		BehaviorTreeDecoratorChildren decorators;
	}; assert_sizeof(BehaviorTreeNode, 0x20);

	struct BehaviorTreeDecoratorRootInit
	{
		unsigned short initFn;
		bool bInitBuiltin;
	};

	struct BehaviorTreeDecoratorTerminate
	{
		unsigned short terminateFn;
		bool bTerminateBuiltin;
	};

	struct BehaviorTreeDecoratorInit
	{
		unsigned short initFn;
		bool bInitBuiltin;
	};

	union BehaviorTreeDecoratorUnion
	{
		BehaviorTreeDecoratorRootInit rootInit;
		BehaviorTreeDecoratorTerminate terminate;
		BehaviorTreeDecoratorInit init;
	};

	struct BehaviorTreeDecorator
	{
		unsigned char type;
		BehaviorTreeDecoratorUnion data;
	}; assert_sizeof(BehaviorTreeDecorator, 0x6);

	struct BehaviorTree
	{
		const char* name;
		unsigned short nodeCount;
		BehaviorTreeNode* nodes;
		unsigned short numFuncIDs;
		int* funcIDs;
		unsigned short decoratorCount;
		BehaviorTreeDecorator* decorators;
	}; assert_sizeof(BehaviorTree, 0x38);

	struct BehaviorSequencerValue
	{
		unsigned char type;
		char unknown1[0x3];
		scr_string_t value;
		char unknown8[0x8];
	}; assert_sizeof(BehaviorSequencerValue, 0x10);

	struct BehaviorSequencerValueList
	{
		scr_string_t name;
		int valueCount;
		BehaviorSequencerValue* values;
	}; assert_sizeof(BehaviorSequencerValueList, 0x10);

	struct BehaviorSequencerParamSet
	{
		char unknown0[0x8];
		BehaviorSequencerValueList lists[8];
	}; assert_sizeof(BehaviorSequencerParamSet, 0x88);

	struct BehaviorSequencerBranch
	{
		char unknown0[0x8];
		BehaviorSequencerValue* unknown8;
		int numUnknown8;
		char unknown14[0x4];
		scr_string_t unknown18;
		char unknown1C[0xC];
		BehaviorSequencerValue* unknown28;
		int numUnknown28;
		char unknown34[0x4];
		scr_string_t unknown38;
		char unknown3C[0x4];
	}; assert_sizeof(BehaviorSequencerBranch, 0x40);

	union BehaviorSequencerStepData
	{
		BehaviorSequencerParamSet params;
		BehaviorSequencerBranch branch;
	}; assert_sizeof(BehaviorSequencerStepData, 0x88);

	struct BehaviorSequencerStep
	{
		char unknown0[0x4];
		int numUnknown8;
		unsigned int* unknown8;
		int numUnknown18;
		char unknown14[0x4];
		unsigned int* unknown18;
		BehaviorSequencerStepData data;
		unsigned char dataType;
		char unknownA9[0xF];
		scr_string_t unknownB8;
		scr_string_t unknownBC;
		scr_string_t unknownC0;
		scr_string_t unknownC4;
	}; assert_sizeof(BehaviorSequencerStep, 0xC8);

	struct BehaviorSequencerUnknown10
	{
		scr_string_t unknown0;
		unsigned char hasUnknown8;
		char unknown5[0x3];
		scr_string_t unknown8;
		char unknownC[0xC];
	}; assert_sizeof(BehaviorSequencerUnknown10, 0x18);

	struct BehaviorSequencerUnknown40
	{
		char unknown[0x58];
	}; assert_sizeof(BehaviorSequencerUnknown40, 0x58);

	struct BehaviorSequencerUnknown50
	{
		scr_string_t unknown0;
		unsigned char hasUnknown8;
		char unknown5[0x3];
		scr_string_t unknown8;
		char unknownC[0x8];
		unsigned char type;
		char unknown15[0x3];
	}; assert_sizeof(BehaviorSequencerUnknown50, 0x18);

	struct BehaviorSequencerUnknown60
	{
		BehaviorSequencerValueList list;
		unsigned char type;
		char unknown11[0x7];
	}; assert_sizeof(BehaviorSequencerUnknown60, 0x18);

	struct BehaviorSequencer
	{
		XHash name;
		scr_string_t unknown8;
		char unknownC[0x4];
		BehaviorSequencerUnknown10* unknown10;
		int numUnknown10;
		int numUnknown20;
		scr_string_t* unknown20;
		int stepCount;
		char unknown2C[0x4];
		BehaviorSequencerStep* steps;
		int numUnknown40;
		char unknown3C[0x4];
		BehaviorSequencerUnknown40* unknown40;
		int numUnknown50;
		char unknown4C[0x4];
		BehaviorSequencerUnknown50* unknown50;
		int numUnknown60;
		char unknown5C[0x4];
		BehaviorSequencerUnknown60* unknown60;
		scr_string_t unknown68;
		scr_string_t unknown6C;
		scr_string_t unknown70;
		char unknown74[0x14];
	}; assert_sizeof(BehaviorSequencer, 0x88);

	struct XStreamName
	{
		const char* name;
		std::uint64_t hash;
	}; assert_sizeof(XStreamName, 0x10);

	struct StreamTreeOverrideImageNode
	{
		XStreamName srcName;
		const GfxImage* desImage;
	}; assert_sizeof(StreamTreeOverrideImageNode, 0x18);

	struct StreamTreeOverride
	{
		const char* name;
		StreamTreeOverrideImageNode* imageNodes;
		unsigned int imageNodeCount;
	}; assert_sizeof(StreamTreeOverride, 0x18);


	struct EquipmentClothData
	{
		const char* foleyName;
		const char* footstepName;
		SndBankTransient* unknown10;
		SndBankTransient* unknown18;
	}; assert_sizeof(EquipmentClothData, 0x20);

	struct EquipmentWeaponRattleData
	{
		const char* szName;
		float priority;
		char unknownC[0x4];
	}; assert_sizeof(EquipmentWeaponRattleData, 0x10);

	struct EquipmentSndChance
	{
		float rattleChance;
		float accentChance;
		float silentChance;
	}; assert_sizeof(EquipmentSndChance, 0xC);

	struct EquipmentChanceMoveTypes
	{
		EquipmentSndChance* chances;
	}; assert_sizeof(EquipmentChanceMoveTypes, 0x8);

	struct EquipmentChanceRattleTypes
	{
		EquipmentChanceMoveTypes* chances;
	}; assert_sizeof(EquipmentChanceRattleTypes, 0x8);

	struct EquipmentSoundSet
	{
		char unknown0[0x18];
	}; assert_sizeof(EquipmentSoundSet, 0x18);

	struct EquipSoundSetFootstepActionType
	{
		EquipmentSoundSet left[15];
		EquipmentSoundSet right[15];
	}; assert_sizeof(EquipSoundSetFootstepActionType, 0x2D0);

	struct EquipSoundSetFootsteps
	{
		EquipSoundSetFootstepActionType actionType[4];
	}; assert_sizeof(EquipSoundSetFootsteps, 0xB40);

	struct EquipSoundSetUnknown90
	{
		EquipmentSoundSet soundSets[6];
	}; assert_sizeof(EquipSoundSetUnknown90, 0x90);

	struct EquipSoundSetMoveLeadTypes
	{
		EquipmentSoundSet* soundSetsPre;
		EquipmentSoundSet* soundSetsPost;
	}; assert_sizeof(EquipSoundSetMoveLeadTypes, 0x10);

	struct EquipSoundSetMoveTypes
	{
		EquipmentSoundSet* soundSets;
	}; assert_sizeof(EquipSoundSetMoveTypes, 0x8);

	struct EquipSoundSetMantleTypes
	{
		EquipmentSoundSet soundSets[87];
	}; assert_sizeof(EquipSoundSetMantleTypes, 0x828);

	struct EquipSoundSetStanceTypes
	{
		EquipmentSoundSet soundSets[20];
	}; assert_sizeof(EquipSoundSetStanceTypes, 0x1E0);

	struct EquipSoundSetMeleeVM
	{
		EquipmentSoundSet soundSets[14][3][2][4][3];
	}; assert_sizeof(EquipSoundSetMeleeVM, 0x5E80);

	struct EquipSoundSetMeleeWM
	{
		EquipmentSoundSet soundSets[8][3][2][4][3];
	}; assert_sizeof(EquipSoundSetMeleeWM, 0x3600);

	struct EquipSoundSetMeleeWorld
	{
		EquipmentSoundSet soundSets[8][3][2][4];
	}; assert_sizeof(EquipSoundSetMeleeWorld, 0x1200);

	struct EquipmentClothSoundSets
	{
		unsigned int numClothTypes;
		char unknown4[0x4];
		EquipmentClothData* clothTypes;
		EquipSoundSetFootsteps* mvmtClothFootstepSoundSets;
		EquipSoundSetFootsteps* mvmtClothFootstepCeilingSoundSets;
		EquipSoundSetFootsteps* unknown20;
		EquipSoundSetUnknown90* unknown28;
		EquipSoundSetMoveLeadTypes* mvmtClothFoleySoundSets;
		EquipSoundSetMantleTypes* mvmtMantleSoundSets;
		EquipSoundSetStanceTypes* mvmtStanceSoundSets;
		EquipSoundSetMeleeVM* meleeAttackVMSoundSets;
		EquipSoundSetMeleeWM* meleeAttackWMSoundSets;
		EquipSoundSetMeleeWM* meleeCharacterSoundSets;
	}; assert_sizeof(EquipmentClothSoundSets, 0x60);

	struct EquipmentSoundTable
	{
		XHash name;
		unsigned int numWeaponRattleTypes;
		unsigned int numMoveTypes;
		char unknown10[0x8];
		EquipmentClothSoundSets* clothSoundSets;
		EquipmentWeaponRattleData* weaponRattleTypes;
		EquipmentChanceRattleTypes* chancesPLR;
		EquipmentChanceRattleTypes* chancesNPC;
		EquipmentChanceRattleTypes* unknown38;
		EquipSoundSetMoveTypes* mvmtRattleSoundSets;
		EquipSoundSetMoveTypes mvmtAccentSoundSets;
		EquipSoundSetMeleeWorld meleeWorldSoundSets;
	}; assert_sizeof(EquipmentSoundTable, 0x1250);

	enum GestureType : std::int32_t
	{
	};

	enum GesturePriority : std::int32_t
	{
	};

	struct GestureUnknown88Entry
	{
		char unknown0[0x8];
	}; assert_sizeof(GestureUnknown88Entry, 0x8);

	struct GestureUnknown88
	{
		char unknown0[0x4];
		unsigned short numUnknown8;
		unsigned short numUnknown10;
		GestureUnknown88Entry* unknown8;
		GestureUnknown88Entry* unknown10;
	}; assert_sizeof(GestureUnknown88, 0x18);

	struct Gesture
	{
		XHash name;
		char unknown8[0x10];
		XAnimParts** anims;
		char unknown20[0x68];
		GestureUnknown88 unknown88;
		char unknownA0[0x38];
	}; assert_sizeof(Gesture, 0xD8);

	struct ClothAssetBoneMapping
	{
		scr_string_t* scrTagNames;
		unsigned int scrTagCount;
	}; assert_sizeof(ClothAssetBoneMapping, 0x10);

	struct ClothAssetBoneMappingSet
	{
		ClothAssetBoneMapping* boneMappings;
		unsigned int boneMappingCount;
	}; assert_sizeof(ClothAssetBoneMappingSet, 0x10);

	struct ClothAssetSimulationLOD
	{
		float maxDistanceSq;
		float hkMaxDistanceSq;
		const char* stateName;
		unsigned int stateIdx;
	}; assert_sizeof(ClothAssetSimulationLOD, 0x18);

	struct ClothAssetSound
	{
		float minSpeed;
		float maxSpeed;
		float pitchMinSpeed;
		float pitchMaxSpeed;
		float volumeMinSpeed;
		float volumeMaxSpeed;
		const char* soundAlias;
	}; assert_sizeof(ClothAssetSound, 0x20);

	struct ClothAsset
	{
		const char* name;
		bool standAlone;
		unsigned int havokDataSize;
		char* havokData;
		ClothAssetBoneMappingSet* boneMappingSets;
		unsigned int boneMappingSetCount;
		const char* animationStateName;
		unsigned int animationStateIdx;
		ClothAssetSimulationLOD* simulationLods;
		unsigned int simulationLodCount;
		int surfaceTypeIndex;
		bool vectorFieldSupport;
		float vectorFieldDrag;
		bool bulletSupport;
		int bulletProxyUpdateRate;
		float bulletForce;
		float defaultSpeed;
		float speedBlendSpeed;
		float soundIWMaxDistanceSq;
		float soundHKMaxDistanceSq;
		ClothAssetSound* sounds;
		unsigned int soundCount;
	}; assert_sizeof(ClothAsset, 0x80);

	struct AnimsetAnim
	{
		scr_string_t name;
		char unknown4[0x1C];
	}; assert_sizeof(AnimsetAnim, 0x20);

	union ASM_Function_Param_Value
	{
		bool m_Bool;
		int m_Int;
		float m_Float;
		scr_string_t m_String;
	};

	enum ASM_Function_Param_Type : std::int32_t
	{
		ParamType_Undefined = 0x0,
		ParamType_Bool = 0x1,
		ParamType_String = 0x2,
		ParamType_Int = 0x3,
		ParamType_Float = 0x4,
	};

	struct ASM_Function_Param
	{
		ASM_Function_Param_Value u;
		unsigned int unknown4;
		ASM_Function_Param_Type m_Type;
	}; assert_sizeof(ASM_Function_Param, 0xC);

	struct ASM_Function
	{
		int m_FuncID;
		int m_NumParams;
		ASM_Function_Param* m_Params;
		bool m_bBuiltin;
		bool m_bNegate;
		char m_Flags;
		unsigned short m_Hash;
		char padding[8];
	}; assert_sizeof(ASM_Function, 0x20);

	struct AIAnimsetAnim
	{
		char unknown0[0xC];
	}; assert_sizeof(AIAnimsetAnim, 0xC);

	struct AIAnimsetAlias
	{
		char unknown0[0x20];
		AIAnimsetAnim* redAnims;
		unsigned int numRedAnims;
		unsigned int unknown2C;
	}; assert_sizeof(AIAnimsetAlias, 0x30);

	struct PlayerAnimsetAddonEntry
	{
		scr_string_t stateName;
		scr_string_t aliasName;
		scr_string_t addonType;
		char unknownC[0x14];
	}; assert_sizeof(PlayerAnimsetAddonEntry, 0x20);

	struct PlayerAnimsetAliasPatch
	{
		unsigned int unknown0;
		scr_string_t name;
		scr_string_t* strings;
		unsigned int numStrings;
		char unknown14[0xC];
	}; assert_sizeof(PlayerAnimsetAliasPatch, 0x20);

	struct PlayerAnimsetAlias
	{
		char unknown0[0x20];
		scr_string_t aimState;
		scr_string_t aimAlias;
		scr_string_t moveTurnState;
		scr_string_t moveTurnAlias;
		char unknown30[0x18];
		PlayerAnimsetAddonEntry* aliasAddons;
		unsigned int numAliasAddons;
		unsigned int unknown54;
		PlayerAnimsetAliasPatch patchInfo;
		char unknown78[0x18];
	}; assert_sizeof(PlayerAnimsetAlias, 0x90);
	assert_offsetof(PlayerAnimsetAlias, patchInfo, 0x58);

	union AnimsetAlias_Union
	{
		AIAnimsetAlias* m_AIAnimsetAlias;
		PlayerAnimsetAlias* m_PlayerAnimsetAlias;
	};

	struct AnimsetAliasUnknown48
	{
		scr_string_t unknown0;
		char unknown4[8];
		scr_string_t unknownC;
	}; assert_sizeof(AnimsetAliasUnknown48, 0x10);

	struct AnimsetAlias
	{
		scr_string_t name;
		unsigned int unknown4;
		AnimsetAnim* anims;
		unsigned int numAnims;
		unsigned int unknown14;
		ASM_Function* funcs;
		unsigned int numFuncs;
		unsigned int unknown24;
		scr_string_t* addons;
		unsigned int numAddons;
		scr_string_t animAlias;
		char unknown38[8];
		scr_string_t curveName;
		unsigned int unknown44;
		AnimsetAliasUnknown48* unknown48;
		unsigned int unknown48Count;
		char unknown54[0xC];
		AnimsetAlias_Union u;
	}; assert_sizeof(AnimsetAlias, 0x68);
	assert_offsetof(AnimsetAlias, curveName, 0x40);

	struct scr_animtree_t
	{
		XAnim_s* anims;
	};

	struct AnimsetBlendtreeAlias
	{
		scr_string_t name;
		scr_string_t graftNode;
		scr_string_t blendtreeName;
		unsigned int unknownC;
		ASM_Function* funcs;
		unsigned int numFuncs;
		char unknown1C[0x1C];
	}; assert_sizeof(AnimsetBlendtreeAlias, 0x38);

	struct AnimsetStateValues
	{
		unsigned int* values;
		unsigned int valueCount;
		unsigned int unknownC;
	}; assert_sizeof(AnimsetStateValues, 0x10);

	struct AnimsetStateGroup
	{
		AnimsetStateValues* entries;
		unsigned short entryCount;
		char unknownA[6];
	}; assert_sizeof(AnimsetStateGroup, 0x10);

	struct AIAnimsetState
	{
		AnimsetStateGroup* groups;
		unsigned char groupCount;
		char unknown9[7];
	}; assert_sizeof(AIAnimsetState, 0x10);

	struct PlayerAnimsetState
	{
		char unknown0[0x25];
		unsigned char groupCount;
		char unknown26[2];
		AnimsetStateGroup* groups;
	}; assert_sizeof(PlayerAnimsetState, 0x30);

	union AnimsetState_Union
	{
		AIAnimsetState* m_AIAnimsetState;
		PlayerAnimsetState* m_PlayerAnimsetState;
	};

	struct AnimsetStateRef
	{
		scr_string_t name;
		char unknown4[8];
	}; assert_sizeof(AnimsetStateRef, 0xC);

	struct AnimsetStateRefList
	{
		AnimsetStateRef* refs;
		int refCount;
		unsigned int unknownC;
	}; assert_sizeof(AnimsetStateRefList, 0x10);

	struct AnimsetStateUnknown0
	{
		char unknown0[0x20];
	}; assert_sizeof(AnimsetStateUnknown0, 0x20);

	struct AnimsetStateUnknown38
	{
		AnimsetStateUnknown0* unknown0;
		unsigned short unknown0Count;
		char unknownA[6];
		AnimsetStateRefList* refLists;
		unsigned short refListCount;
		char unknown1A[6];
	}; assert_sizeof(AnimsetStateUnknown38, 0x20);

	struct AnimsetState
	{
		scr_string_t name;
		unsigned int unknown4;
		AnimsetAlias* animAliases;
		unsigned int numAnimAliases;
		unsigned int unknown14;
		AnimsetBlendtreeAlias* blendtreeAliases;
		unsigned int numBlendtreeAliases;
		scr_string_t notify;
		char unknown28[4];
		unsigned int numAnims;
		unsigned int* animEntryMap;
		AnimsetStateUnknown38* unknown38;
		char unknown40[0x20];
		scr_string_t aimsetTarget;
		scr_string_t aimsetRoot;
		char unknown68[8];
		AnimsetState_Union u;
	}; assert_sizeof(AnimsetState, 0x78);
	assert_offsetof(AnimsetState, aimsetTarget, 0x60);

	enum AnimationController : std::int32_t
	{
		ANIMCTRL_NONE = 0x0,
		ANIMCTRL_PLAYER = 0x1,
		ANIMCTRL_DOG = 0x2,
		ANIMCTRL_NUM = 0x3,
	};

	struct AnimationEntry
	{
		scr_string_t animName;
		int aimSetIndex;
	}; assert_sizeof(AnimationEntry, 0x8);

	struct AnimAliasInfo
	{
		char animIndex;
		float animWeight;
	}; assert_sizeof(AnimAliasInfo, 0x8);

	struct AnimAlias
	{
		scr_string_t aliasName;
		char animCount;
		AnimAliasInfo* aliasInfo;
	}; assert_sizeof(AnimAlias, 0x10);

	struct AnimationState
	{
		scr_string_t name;
		scr_string_t notify;
		float blendTime;
		float blendOutTime;
		char flags;
		unsigned char entryCount;
		unsigned char aliasCount;
		int aimSetIndex;
		AnimationEntry* animEntries;
		unsigned __int64* animIndices;
		AnimAlias* aliasList;
	}; assert_sizeof(AnimationState, 0x30);

	struct AnimationAimSet
	{
		scr_string_t name;
		scr_string_t rootName;
		int animCount;
		scr_string_t* animName;
		unsigned __int64 rootIndex;
		unsigned __int64* animIndices;
		unsigned __int64* aimNodeIndices;
	}; assert_sizeof(AnimationAimSet, 0x30);

	struct AnimationStateMachine
	{
		scr_string_t name;
		unsigned short stateCount;
		unsigned short aimSetCount;
		AnimationState* states;
		AnimationAimSet* aimSets;
	}; assert_sizeof(AnimationStateMachine, 0x18);

	struct AnimationClass
	{
		const char* className;
		AnimationStateMachine* stateMachine;
		AnimationController animCtrl;
		scr_string_t animTree;
		unsigned short soundCount;
		unsigned short effectCount;
		scr_string_t* soundNotes;
		scr_string_t* soundNames;
		scr_string_t* soundOptions;
		scr_string_t* effectNotes;
		FxCombinedDef* effectDefs;
		scr_string_t* effectTags;
	}; assert_sizeof(AnimationClass, 0x50);

	enum ASM_Mode : std::int32_t
	{
		ASM_MODE_AI = 0x0,
		ASM_MODE_PLAYER = 0x1,
	};

	struct AIAnimset
	{
		char unknown0[0x98];
		unsigned int animCount;
		unsigned int unknown9C;
		XAnimParts** anims;
	}; assert_sizeof(AIAnimset, 0xA8);

	struct PlayerAnimsetAnimGroup
	{
		unsigned int unknown0;
		int animCount;
		XAnimParts** anims;
	}; assert_sizeof(PlayerAnimsetAnimGroup, 0x10);

	struct PlayerAnimsetAnimTable
	{
		int groupCount;
		unsigned int unknown4;
		PlayerAnimsetAnimGroup* groups;
	}; assert_sizeof(PlayerAnimsetAnimTable, 0x10);

	struct PlayerAnimset
	{
		PlayerAnimsetAnimTable animTables[2];
		unsigned short* packMap;
		unsigned short numPackMapEntries;
		char unknown2A[6];
		unsigned short* unpackMap;
		unsigned short numUnpackMapEntries;
		char unknown3A[6];
		unsigned short* unknown40;
		unsigned short unknown40Count;
		char unknown4A[2];
		scr_string_t patchName;
		char unknown50[0x20];
	}; assert_sizeof(PlayerAnimset, 0x70);

	union Animset_Union
	{
		AIAnimset* m_AIAnimset;
		PlayerAnimset* m_PlayerAnimset;
	};

	struct Animset
	{
		XHash name;
		scr_string_t constName;
		unsigned int unknownC;
		scr_string_t animTree;
		unsigned int unknown14;
		AnimsetState* states;
		unsigned int numStates;
		unsigned int unknown24;
		ASM_Mode mode;
		scr_string_t startStateName;
		scr_string_t startAliasName;
		scr_string_t clearStateName;
		scr_string_t clearAliasName;
		scr_string_t alwaysOnStateName;
		scr_string_t unknown40;
		scr_string_t unknown44[3];
		Animset_Union u;
	}; assert_sizeof(Animset, 0x58);

	struct EnemySelector
	{
		XHash name;
		scr_string_t scrName;
		int threatVisible;
		int threatFullyAware;
		int threatFriendlyTimingOutOnEnemy;
		int threatScarinessScale;
		int threatScarinessMin;
		int threatScarinessMax;
		int threatSharedEnemy;
		int threatSharedEnemyCap;
		int threatSharedMeleeEnemy;
		int threatFriendliesCurrentEnemy;
		int threatFriendliesTimeoutEnemy;
		int threatCurrentEnemy;
		int threatCurrentEnemyPlayerDamaged;
		int threatFlashedEnemy;
		int threatNoCover;
		int threatPlayerAttackedMeRecently;
		int threatKilledTeammateRecently;
		int threatBehindEnemyLinesMax;
		int threatBehindEnemyLinesDist;
		int threatCoveringFire;
		int threatCoverFireCurTarget;
		float threatDistanceMaxRange;
		float threatDistanceMaxThreat;
		float threatMinDistToIgnore;
		float threatMinSuppression;
		char unknown70[0x10];
	}; assert_sizeof(EnemySelector, 0x80);

	struct TTFDef
	{
		XHash name;
		int fileLen;
		const char* file;
		void* ftFace;
	}; assert_sizeof(TTFDef, 0x20);

	struct DLogSerializer
	{
		bool requireSchema;
		const char* name;
		void* serialize;
	}; assert_sizeof(DLogSerializer, 0x18);

	struct DLogEndpointParam
	{
		std::uint64_t unknown0;
		const char* name;
	}; assert_sizeof(DLogEndpointParam, 0x10);

	struct DLogEndpoint
	{
		std::uint64_t unknown0;
		const char* name;
		DLogEndpointParam* params;
		int paramCount;
		int unknown1C;
		std::uint64_t unknown20;
	}; assert_sizeof(DLogEndpoint, 0x28);

	struct DLogChannel
	{
		const char* name;
		DLogSerializer** serializers;
		int serializerCount;
		DLogSerializer** postSerializers;
		int postSerializerCount;
		DLogEndpoint* endpoint;
		int bufferSize;
		int bufferTimeMilliseconds;
		int bufferFlushSize;
		unsigned int envs;
		unsigned int platforms;
		bool requireSchema;
	}; assert_sizeof(DLogChannel, 0x48);

	struct DLogHash
	{
		unsigned int hash;
		int index;
	};

	struct DLogHashTable
	{
		DLogHash* list;
		int count;
		int max;
	}; assert_sizeof(DLogHashTable, 0x10);

	struct DLogEnum
	{
		const char* name;
		DLogHashTable values;
	}; assert_sizeof(DLogEnum, 0x18);

	struct DLogColumn
	{
		const char* name;
		int type;
		int stringSize;
		int arrayCount;
		DLogEnum* enumRef;
	}; assert_sizeof(DLogColumn, 0x20);

	struct DLogRow
	{
		const char* name;
		const char* type;
		DLogColumn* columns;
		int columnCount;
		int arrayCount;
		DLogHashTable columnHashTable;
		void* autoFill;
	}; assert_sizeof(DLogRow, 0x38);

	struct DLogSampleGroup
	{
		unsigned char type;
		float rate;
		const char* name;
	}; assert_sizeof(DLogSampleGroup, 0x10);

	struct DLogChannelRef
	{
		DLogChannel* channel;
		const char* categoryName;
		DLogSampleGroup samples[3];
	}; assert_sizeof(DLogChannelRef, 0x40);

	struct DLogEvent
	{
		const char* name;
		const char* unknown8;
		DLogRow* rows;
		int rowCount;
		DLogHashTable rowHashTable;
		DLogColumn* columns;
		int columnCount;
		DLogHashTable columnHashTable;
		DLogChannelRef* channelRefs;
		int channelRefCount;
		bool requireSchema;
		DLogSampleGroup sampleGroup;
		std::uint64_t protoGuid;
	}; assert_sizeof(DLogEvent, 0x78);

	struct DLogSchema
	{
		XHash name;
		const char* project;
		DLogEndpoint* endpoints;
		int endpointCount;
		DLogChannel* channels;
		int channelCount;
		std::uint64_t unknown30[3];
		DLogEvent* events;
		int eventCount;
		DLogHashTable eventHashTable;
	}; assert_sizeof(DLogSchema, 0x68);

	struct AttAmmoGeneral
	{
		weapFireType_t fireType;
		int burstCount;
	}; assert_sizeof(AttAmmoGeneral, 0x8);

	struct AttAmmoType
	{
		const char* szAmmoName;
	}; assert_sizeof(AttAmmoType, 0x8);

	struct AttImpact
	{
		ImpactType vfxImpactType;
	}; assert_sizeof(AttImpact, 0x4);

	struct AttAmmoTracer
	{
		TracerDef* tracerType;
		tracerStyle_t tracerStyle;
	}; assert_sizeof(AttAmmoTracer, 0x10);

	struct AttPenetration
	{
		PenetrateType penetrateType;
		float penetrateMultiplier;
		bool rifleBullet;
		bool armorPiercing;
		bool impaling;
	}; assert_sizeof(AttPenetration, 0xC);

	struct AttSight
	{
		float blurSceneAdsInFraction;
		float blurSceneAdsOutFraction;
		bool adsSmoothFade;
		float adsSmoothFadeInBegin;
		float adsSmoothFadeInEnd;
		float adsSmoothFadeOutBegin;
		float adsSmoothFadeOutEnd;
		bool aimDownSight;
		bool adsFire;
		bool rechamberWhileAds;
		bool noAdsWhenMagEmpty;
		bool hideRailWithThisScope;
		bool forceIronSightDown;
		bool useScopeDrift;
		bool useDualFOV;
		bool showViewModelInDualFOV;
		bool syncedFOVInDualFOV;
		bool blockNVGADS;
		int unknown28;
		float scopeLensInnerDisk;
		float scopeLensInnerDiskMag;
		float scopeLensOuterRing;
		float scopeLensOuterRingMag;
		float scopeLensRadius;
		float scopeLensColorRed;
		float scopeLensColorGreen;
		float scopeLensColorBlue;
		float scopeLensBrightness;
		float scopeLensFadeStart;
		float scopeLensFadeEnd;
		float unknown58[8];
		float scopeEyeRelief_focusDistance;
		float scopeEyeRelief_focuseUVScale;
		float scopeEyeRelief_outOfFocusDistance;
		float scopeEyeRelief_outOfFocuseUVScale;
		float scopeEyeRelief_idleMovementScale;
		float scopeEyeRelief_fullSpeedMovementScale;
		float scopeEyeRelief_maxMovement;
		float scopeEyeRelief_hipMovementScale;
		float scopeEyeRelief_hipMaxMovement;
		float unknown9C[2];
		float scopeEyeRelief_idleSway_freq;
		float scopeEyeRelief_idleSway_movement;
		float scopeEyeRelief_fullSpeedSway_freq;
		float scopeEyeRelief_fullSpeedSway_movement;
		float unknownB4[2];
	}; assert_sizeof(AttSight, 0xBC);
	assert_offsetof(AttSight, aimDownSight, 0x1C);
	assert_offsetof(AttSight, rechamberWhileAds, 0x1E);
	assert_offsetof(AttSight, useDualFOV, 0x23);
	assert_offsetof(AttSight, scopeLensInnerDisk, 0x2C);
	assert_offsetof(AttSight, scopeLensFadeEnd, 0x54);
	assert_offsetof(AttSight, scopeEyeRelief_focusDistance, 0x78);
	assert_offsetof(AttSight, scopeEyeRelief_idleSway_freq, 0xA4);
	assert_offsetof(AttSight, unknownB4, 0xB4);

	struct AttHoldBreath
	{
		bool canHoldBreath;
	}; assert_sizeof(AttHoldBreath, 0x1);

	struct AttReload
	{
		bool noPartialReload;
		bool segmentedReload;
		bool reloadDisabled;
	}; assert_sizeof(AttReload, 0x3);

	struct AttAddOns
	{
		bool silenced;
		bool riotShield;
	}; assert_sizeof(AttAddOns, 0x2);

	struct AttLaser
	{
		LaserDef* laserTypeViewModel;
		LaserDef* laserTypeViewModelAlt;
		LaserDef* laserTypeFriendly;
		LaserDef* laserTypeEnemy;
		LaserSettings laserSettings;
	}; assert_sizeof(AttLaser, 0x30);

	struct AttPost
	{
		float adsFireMotionBlur;
		int adsFireMotionBlurDurationMs;
		float adsFireMotionBlurDecayExponent;
		float hipFireMotionBlur;
		int hipFireMotionBlurDurationMs;
		float hipFireMotionBlurDecayExponent;
		float dofViewModelPhysicalFstop;
		float dofViewModelPhysicalFocusDistance;
		float dofPhysicalFstop;
		float dofPhysicalFocusDistance;
		float adsCameraShakeRotationScale;
		float adsCameraShakeTranslationScale;
		bool dofViewModelPhysicalFocalTag;
		bool dofSceneIsOverridden;
	}; assert_sizeof(AttPost, 0x34);

	struct AttGeneral
	{
		bool boltAction;
		bool inheritsPerks;
		bool reticleSpin45;
		bool adsShouldShowCrosshair;
		float enemyCrosshairRange;
		ReticleType reticleType;
		Material* reticleCenter;
		Material* reticleSide;
		Material* reticleOnePiece;
		int reticleCenterSize;
		int reticleSideSize;
		const char* szLUICrosshairWidget;
		ReticleImageList* unknown38;
	}; assert_sizeof(AttGeneral, 0x40);

	struct AttAimAssist
	{
		float autoAimRange;
		float aimAssistRange;
		float aimAssistRangeAds;
		float aimAssistPitchSlowdown;
		float aimAssistPitchSlowdownAds;
		float aimAssistYawSlowdown;
		float aimAssistYawSlowdownAds;
		float aimAssistLockonStrength;
	}; assert_sizeof(AttAimAssist, 0x20);

	struct AttTargetAssist
	{
		targetAssistType_t targetAssistType;
		targetAssistBehavior_t targetAssistBehavior;
		float targetAssistRange;
		float targetAssistAngle;
		float targetAssistLosOffsetForward;
		float targetAssistLosOffsetRight;
		float targetAssistLosOffsetUp;
		bool targetAssistOnlyAvailableInAds;
	}; assert_sizeof(AttTargetAssist, 0x20);

	struct AttAmmunition
	{
		char __pad0[0x1C];
	}; assert_sizeof(AttAmmunition, 0x1C);

	struct AttDamage
	{
		WeaponDamageInfo damageInfo;
		AnimDamageType deathAnimDamageType;
		float terminateAtRange;
	}; assert_sizeof(AttDamage, 0x88);

	struct AttMelee
	{
		int meleeDamage;
		bool hasMeleeFinisher;
		int meleeCountToFinisher;
	}; assert_sizeof(AttMelee, 0xC);

	struct AttIdleSettings
	{
		float hipIdleAmount;
		float hipIdleSpeed;
		float idleCrouchFactor;
		float idleProneFactor;
		float adsIdleLerpStartTime;
		float adsIdleLerpTime;
		bool useUninterruptedAdsIdleMotion;
		AdvancedIdleSettings advancedIdleSettings;
	}; assert_sizeof(AttIdleSettings, 0xB4);

	struct AttADSSettings
	{
		float adsSpread;
		float adsSpreadStartFrac;
		float adsSpreadEndFrac;
		float adsAimPitch;
		float adsTransInTime;
		float adsTransOutTime;
		float adsTransInToOutTime;
		float adsTransOutToInTime;
		int adsReloadTransTime;
		float adsInCrosshairAlphaStart;
		float adsInCrosshairAlphaEnd;
		float adsOutCrosshairAlphaStart;
		float adsOutCrosshairAlphaEnd;
		ZoomSettings zoomSettings;
		float adsFovLerpTime;
		float adsBobFactor;
		float adsViewBobMult;
		float adsFireRateScale;
		float adsDamageRangeScale;
		float adsFireAnimFrac;
		float fireTimerLerpToAdsScale;
		bool alwaysFireAtMaxRangeInAds;
		bool adsAlignEnabled;
		bool disableTagAlignX;
		AdsOffsetInterpolationType adsAlignOffsetLerpType;
		AdsOffsetInterpolationType adsAlignLerpType;
	}; assert_sizeof(AttADSSettings, 0xCC);
	assert_offsetof(AttADSSettings, zoomSettings, 0x34);
	assert_offsetof(AttADSSettings, adsAlignEnabled, 0xC1);
	assert_offsetof(AttADSSettings, disableTagAlignX, 0xC2);
	assert_offsetof(AttADSSettings, adsAlignOffsetLerpType, 0xC4);

	struct AttADSGunBobSettings
	{
		float fAdsGunBobPitchScale;
		float fAdsGunBobYawScale;
		float fAdsGunBobTiltPitchScale;
		float fAdsGunBobTiltYawScale;
		float fAdsGunBobTiltRollScale;
		float fAdsGunBobTiltBulletDirScale;
		float fAdsGunBobTiltOffset;
	}; assert_sizeof(AttADSGunBobSettings, 0x1C);

	struct AttADSReloadSettings
	{
		bool reloadWhileADS;
	}; assert_sizeof(AttADSReloadSettings, 0x1);

	struct AttScopeDriftSettings
	{
		float fScopeDriftDelay;
		float fScopeDriftLerpInTime;
		float fScopeDriftSteadyTime;
		float fScopeDriftLerpOutTime;
		float fScopeDriftSteadyFactor;
		float fScopeDriftUnsteadyFactor;
	}; assert_sizeof(AttScopeDriftSettings, 0x18);

	struct AttADSStanceScales
	{
		float adsCrouchViewKickFactorScale;
		float adsCrouchGunKickFactorScale;
		float adsProneViewKickFactorScale;
		float adsProneGunKickFactorScale;
		float adsCrouchGunBobFactorScale;
		WeaponOffsetPatternScaleInfo crouchedWeaponOffsetPatternScales;
		WeaponOffsetPatternScaleInfo proneWeaponOffsetPatternScales;
	}; assert_sizeof(AttADSStanceScales, 0x38);

	struct AttHipSpread
	{
		float hipSpreadStandMin;
		float hipSpreadDuckedMin;
		float hipSpreadProneMin;
		float hipSpreadSprintMin;
		float hipSpreadInAirMin;
		float hipSpreadMax;
		float hipSpreadDuckedMax;
		float hipSpreadProneMax;
		float hipSpreadSprintMax;
		float hipSpreadInAirMax;
		float hipSpreadFireAdd;
		float hipSpreadTurnAdd;
		float hipSpreadMoveAdd;
		float hipSpreadDecayRate;
		float hipSpreadDuckedDecay;
		float hipSpreadProneDecay;
		float hipSpreadSprintDecay;
		float hipSpreadInAirDecay;
		float hipSpreadStandMoveMax;
		float hipSpreadDuckedMoveMax;
		float hipSpreadProneMoveMax;
		float hipSpreadSprintMoveMax;
		float hipSpreadInAirMoveMax;
	}; assert_sizeof(AttHipSpread, 0x5C);

	struct AttSlideSpread
	{
		float slideSpreadMin;
		float slideSpreadMax;
		float slideSpreadDecayRate;
		float slideSpreadFireAdd;
		float slideSpreadTurnAdd;
		float slideSpreadMoveMax;
	}; assert_sizeof(AttSlideSpread, 0x18);

	struct AttGunKick
	{
		float hipGunKickPitchMin;
		float hipGunKickPitchMax;
		float hipGunKickYawMin;
		float hipGunKickYawMax;
		float hipGunKickMagMin;
		float adsGunKickPitchMin;
		float adsGunKickPitchMax;
		float adsGunKickYawMin;
		float adsGunKickYawMax;
		float adsGunKickMagMin;
		bool useAngularGunKick;
		float hipAngularGunKickDir[6];
		float hipAngularGunKickDev[6];
		float hipAngularGunKickStrengthMin[6];
		float hipAngularGunKickStrengthMax[6];
		float hipAngularGunKickPitchScale[6];
		float adsAngularGunKickDir[6];
		float adsAngularGunKickDev[6];
		float adsAngularGunKickStrengthMin[6];
		float adsAngularGunKickStrengthMax[6];
		float adsAngularGunKickPitchScale[6];
		int adsAngularGunKickBullet[6];
		bool adsAngularGunKickUseSet[6];
		bool useNewGunKick;
		float hipGunKickAccel;
		float adsGunKickAccel;
		float hipGunKickSpeedMax;
		float adsGunKickSpeedMax;
		float hipGunKickSpeedDecay;
		float adsGunKickSpeedDecay;
		float hipGunKickStaticDecay;
		float adsGunKickStaticDecay;
		float hipGunKickReturnAccelScale;
		float adsGunKickReturnAccelScale;
		float hipGunKickReturnSpeedCurveScale;
		float adsGunKickReturnSpeedCurveScale;
		float gunMaxPitch;
		float gunMaxYaw;
		float bulletDirGunAngleModifierGunKickHip;
		float bulletDirGunAngleModifierGunKickAds;
	}; assert_sizeof(AttGunKick, 0x17C);

	struct AttGunTilt
	{
		float adsGunTiltPitchFactor;
		float adsGunTiltYawFactor;
		float adsGunTiltRollFactor;
		float adsGunTiltOffset;
		float hipGunTiltPitchFactor;
		float hipGunTiltYawFactor;
		float hipGunTiltRollFactor;
		float hipGunTiltOffset;
	}; assert_sizeof(AttGunTilt, 0x20);

	struct AttKickScaling
	{
		float hipStartingGunKickPercent;
		float hipStartingViewKickPercent;
		int adsStartingKickBullets;
		float adsStartingGunKickPercent;
		float adsStartingViewKickPercent;
		float hipEndingGunKickPercent;
		float hipEndingViewKickPercent;
		int adsEndingKickBullets;
		float adsEndingGunKickPercent;
		float adsEndingViewKickPercent;
	}; assert_sizeof(AttKickScaling, 0x28);

	struct AttViewKick
	{
		float hipViewKickPitchMin;
		float hipViewKickPitchMax;
		float hipViewKickYawMin;
		float hipViewKickYawMax;
		float hipViewKickMagMin;
		float adsViewKickPitchMin;
		float adsViewKickPitchMax;
		float adsViewKickYawMin;
		float adsViewKickYawMax;
		float adsViewKickMagMin;
		bool useAngularViewKick;
		float hipAngularViewKickDir[6];
		float hipAngularViewKickDev[6];
		float hipAngularViewKickStrengthMin[6];
		float hipAngularViewKickStrengthMax[6];
		float hipAngularViewKickPitchScale[6];
		float adsAngularViewKickDir[6];
		float adsAngularViewKickDev[6];
		float adsAngularViewKickStrengthMin[6];
		float adsAngularViewKickStrengthMax[6];
		float adsAngularViewKickPitchScale[6];
		int adsAngularViewKickBullet[6];
		bool adsAngularViewKickUseSet[6];
		bool useNewViewKick;
		float hipViewKickCenterSpeed;
		float adsViewKickCenterSpeed;
		float hipViewKickReturnAccelScale;
		float adsViewKickReturnAccelScale;
		float hipViewKickReturnSpeedCurveScale;
		float adsViewKickReturnSpeedCurveScale;
		float kickAlignedInputScalar;
		float kickOpposedInputScalar;
		float viewKickMaintainFraction;
		float viewMaxPitch;
		float viewMaxYaw;
	}; assert_sizeof(AttViewKick, 0x168);

	struct AttADSOverlay
	{
		ADSOverlay overlay;
		WeaponAttachment* hybridScopeAttachment;
		float hybridScope1To2FovTransBegin;
		float hybridScope1To2FovTransEnd;
		float hybridScope2To1FovTransBegin;
		float hybridScope2To1FovTransEnd;
		float hybridScope1To2ScopeFadeTransBegin;
		float hybridScope1To2ScopeFadeTransEnd;
		float hybridScope2To1ScopeFadeTransBegin;
		float hybridScope2To1ScopeFadeTransEnd;
		bool hybridScope1ShowHipGlassWhenInactive;
		bool hybridScope2ShowHipGlassWhenInactive;
		bool hybridToggle;
		bool thermalScope;
		bool thermalToggle;
	}; assert_sizeof(AttADSOverlay, 0xA0);

	struct AttOutline
	{
		vec4_t outlineColor;
		vec4_t outlineAltColor;
		vec4_t outlineFillColor0;
		vec4_t outlineFillColor1;
		vec4_t outlineOccludedOutlineColor;
		vec4_t outlineOccludedInlineColor;
		vec4_t outlineOccludedInteriorColor;
		float outlineWidth;
		bool outlineEnemies;
		bool outlineDepthTest;
		bool outlineFill;
		bool outlineScriptControlled;
		bool outlineVehicles;
		bool outlineTurrets;
		bool outlineCharacters;
		bool outlineAgents;
		bool outlineScriptMovers;
		bool outlineLockOn;
	}; assert_sizeof(AttOutline, 0x80);

	struct AttUI
	{
		GfxImage* hudIcon;
		GfxImage* pickupIcon;
		GfxImage* dangerIconImg;
		GfxImage* throwBackIconImg;
		Material* dangerIconMat;
		Material* throwBackIconMat;
		bool hideWarningIcons;
		float warningIconsDelay;
		GfxImage* dpadIconImg;
		GfxImage* dpadIconInactiveImg;
		Material* dpadIconMat;
		Material* dpadIconInactiveMat;
		ammoCounterClipType_t ammoCounterClip;
		float grenadeDangerIconDistance;
	}; assert_sizeof(AttUI, 0x60);

	struct AttRumbles
	{
		RumbleInfo* fireRumble;
		RumbleInfo* meleeImpactRumble;
		TriggerEffect* unknown10;
		TriggerEffect* unknown18;
	}; assert_sizeof(AttRumbles, 0x20);

	struct AttProjectile
	{
		char unknown0[0x10];
		XModel* unknown10;
		char unknown18[0x8];
		WeaponAttachment* unknown20;
		char unknown28[0x8];
		FxCombinedDef unknown30;
		char unknown38[0x18];
		FxCombinedDef unknown50;
		FxCombinedDef unknown58;
		FxCombinedDef unknown60;
		FxCombinedDef unknown68;
		char unknown70[0x20];
		FxCombinedDef unknown90;
		FxCombinedDef unknown98;
		FxCombinedDef unknownA0;
		FxCombinedDef unknownA8;
		char unknownB0[0x8];
		FxCombinedDef unknownB8;
		char unknownC0[0x48];
	}; assert_sizeof(AttProjectile, 0x108);

	struct AttCharged
	{
		unsigned int chargeType;
		float chargeGain;
		float chargeCostPerShot;
		float chargeLossWhenIdle;
		float chargeEmptyCooldown;
		float chargeFireAtMaxDamageMultiplier;
		int chargeMeterEffectBoneCount;
		FxCombinedDef chargeMeterEffect;
		SndAliasLookup chargeUpSound;
		SndAliasLookup chargeDownSound;
		SndAliasLookup chargeDownToUpSound;
		SndAliasLookup chargeUpToDownSound;
		SndAliasLookup chargeMaxSound;
		SndAliasLookup chargeUpSoundPlayer;
		SndAliasLookup chargeDownSoundPlayer;
		SndAliasLookup chargeDownToUpSoundPlayer;
		SndAliasLookup chargeUpToDownSoundPlayer;
		SndAliasLookup chargeMaxSoundPlayer;
		bool chargeHudReveal;
		RumbleInfo* chargeRumble;
	}; assert_sizeof(AttCharged, 0x88);

	enum AdsAltSwitchInterpType : std::int32_t
	{
		ADS_ALT_SWITCH_INTERP_TYPE_LINEAR = 0x0,
		ADS_ALT_SWITCH_INTERP_TYPE_COSINE = 0x1,
		ADS_ALT_SWITCH_INTERP_TYPE_SINE = 0x2,
		ADS_ALT_SWITCH_INTERP_TYPE_COUNT = 0x3,
	};

	struct AdsAltSwitch
	{
		float fovInterpTimeSecMainToAlt;
		float fovInterpDelaySecMainToAlt;
		float dualFovSwitchRateMainToAlt;
		AdsAltSwitchInterpType fovInterpTypeMainToAlt;
		float fovInterpTimeSecAltToMain;
		float fovInterpDelaySecAltToMain;
		float dualFovSwitchRateAltToMain;
		AdsAltSwitchInterpType fovInterpTypeAltToMain;
	}; assert_sizeof(AdsAltSwitch, 0x20);

	struct AttRegeneration
	{
		bool regenerationEnabled;
		int regenerationTimeMs;
		int regenerationAddTimeMs;
		int regenerationAmount;
		bool regenerationConsumeStock;
		bool regenerationDisableWhileFiring;
	}; assert_sizeof(AttRegeneration, 0x14);

	struct AttHeat
	{
		float heatAccumulationPerShot;
		float heatDissipationPerSecond;
		float heatSmokeStartThreshold;
		float heatSmokeStopThreshold;
	}; assert_sizeof(AttHeat, 0x10);

	struct AttMovement
	{
		float moveSpeedScale;
		float adsMoveSpeedScale;
		bool fastADS3PAnims;
	}; assert_sizeof(AttMovement, 0xC);

	struct AttBurst
	{
		int burstFireCooldown;
		bool burstFireAuto;
	}; assert_sizeof(AttBurst, 0x8);

	struct AttHitmarker
	{
		HitmarkerType hitmarkerType;
	}; assert_sizeof(AttHitmarker, 0x4);

	struct AttAdsMovement
	{
		float forwardOffset;
		float roll;
		bool isOverride;
	}; assert_sizeof(AttAdsMovement, 0xC);

	struct AttDlcOverrides
	{
		bool useFloatOverride[8];
		float floatOverride[8];
	}; assert_sizeof(AttDlcOverrides, 0x28);

	struct AttDlcScalars
	{
		float floatScalar[8];
	}; assert_sizeof(AttDlcScalars, 0x20);

	enum AttachmentType : std::int32_t
	{
		ATTACHMENT_SCOPE = 0x0,
		ATTACHMENT_UNDERBARREL = 0x1,
		ATTACHMENT_OTHER = 0x2,
		ATTACHMENT_COUNT = 0x3,
	};

	enum altModePlayerAnimType_t : std::int32_t
	{
		ALTMODEPLAYERANIMTYPE_NONE = 0x0,
		ALTMODEPLAYERANIMTYPE_LAUNCHER = 0x1,
		ALTMODEPLAYERANIMTYPE_SHOTGUN = 0x2,
		ALTMODEPLAYERANIMTYPE_FIRESELECTOR = 0x3,
		NUM_ALTMODEPLAYERANIMTYPES = 0x4,
	};

	enum DynamicAttachmentType : std::int32_t
	{
		DYNAMIC_ATTACHMENT_TYPE_MUZZLE = 0x0,
		DYNAMIC_ATTACHMENT_TYPE_UNDERBARREL = 0x1,
		DYNAMIC_ATTACHMENT_TYPE_LASER = 0x2,
		DYNAMIC_ATTACHMENT_TYPE_GUARD = 0x3,
		DYNAMIC_ATTACHMENT_TYPE_MAGAZINE = 0x4,
		DYNAMIC_ATTACHMENT_TYPE_RECEIVER = 0x5,
		DYNAMIC_ATTACHMENT_TYPE_SCOPE = 0x6,
		DYNAMIC_ATTACHMENT_TYPE_STOCK = 0x7,
		DYNAMIC_ATTACHMENT_TYPE_FIRETYPE = 0x8,
		DYNAMIC_ATTACHMENT_TYPE_BARREL = 0x9,
		DYNAMIC_ATTACHMENT_TYPE_OTHER = 0xA,
		DYNAMIC_ATTACHMENT_TYPE_COUNT = 0xB,
	};

	enum WeaponFlagOverride : std::int32_t
	{
		WEAPON_FLAG_OVERRIDE_NO_OVERRIDE = 0x0,
		WEAPON_FLAG_OVERRIDE_FALSE = 0x1,
		WEAPON_FLAG_OVERRIDE_TRUE = 0x2,
		WEAPON_FLAG_OVERRIDE_NUM = 0x3,
	};

	template <std::size_t Size>
	struct AttBlob
	{
		char data[Size];
	};

	struct AttScaleTunable
	{
		unsigned int unknown0;
		float scales[8];
	}; assert_sizeof(AttScaleTunable, 0x24);

	struct WeaponAttachmentTunables
	{
		AttBlob<0x20>* unknown0;
		AttScaleTunable* unknown8;
		AttBlob<0x10>* unknown10;
		AttBlob<0xC>* unknown18;
		AttBlob<0x10>* unknown20;
		AttBlob<0xC>* unknown28;
		AttBlob<0x10>* unknown30;
		AttBlob<0x10>* unknown38;
		AttBlob<0x20>* unknown40;
		AttBlob<0x20>* unknown48;
		AttBlob<0x20>* unknown50;
		AttBlob<0x20>* unknown58;
		AttBlob<0x18>* unknown60;
		AttBlob<0x8>* unknown68;
		AttBlob<0xC>* unknown70;
		AttBlob<0xC>* unknown78;
		AttBlob<0x10>* unknown80;
		AttBlob<0xC>* unknown88;
		AttBlob<0x14>* unknown90;
		AttBlob<0x14>* unknown98;
		AttBlob<0x20>* unknownA0;
		AttBlob<0x40>* unknownA8;
		AttBlob<0x40>* unknownB0;
		AttBlob<0x7C>* unknownB8;
		AttBlob<0x50>* unknownC0;
		AttBlob<0x18>* unknownC8;
		AttBlob<0x8>* unknownD0[8];
	}; assert_sizeof(WeaponAttachmentTunables, 0x110);

	struct AttachmentBlueprint
	{
		XHash name;
		const char* unknown8;
		XModel* unknown10[4];
		GfxImage* unknown30;
		GfxImage* unknown38;
		GfxImage* tracerIcon;
		GfxImage* tracerAnimation;
		GfxImage* dismembermentIcon;
		GfxImage* deathFXImage;
		const char* unknown60;
		GfxImage* unknown68;
		bool hasDismemberment;
		char unknown71[0x7];
		TracerDef* tracer;
		char unknown80;
		bool hasImpactFxTable;
		char unknown82[0x6];
		ImpactFxTable* impactFxTable;
		char unknown90[0x8];
		XModel* unknown98;
		char unknownA0[0x8];
		ReticleDef* unknownA8;
		ReticleDef* unknownB0;
		char unknownB8[0x8];
		LaserDef* unknownC0[4];
		char unknownE0[0x8];
		const char* unknownE8;
		char unknownF0[0x10];
		const char* unknown100;
		char unknown108[0x8];
		const char* unknown110;
		const char* unknown118;
		char unknown120[0x8];
		ScriptBundleData bundle;
	}; assert_sizeof(AttachmentBlueprint, 0x148);
	assert_offsetof(AttachmentBlueprint, tracer, 0x78);
	assert_offsetof(AttachmentBlueprint, impactFxTable, 0x88);
	assert_offsetof(AttachmentBlueprint, unknownC0, 0xC0);
	assert_offsetof(AttachmentBlueprint, bundle, 0x128);

	struct AttachmentBlueprintList
	{
		unsigned int numBlueprints;
		char unknown4[0x4];
		AttachmentBlueprint** blueprints;
	}; assert_sizeof(AttachmentBlueprintList, 0x10);

	struct AttImpactFx
	{
		char unknown0[0x8];
		ImpactFxTable* impactFxTable;
		char unknown10[0x8];
	}; assert_sizeof(AttImpactFx, 0x18);

	struct AttScriptStringEntry
	{
		scr_string_t key;
		char unknown4[0x18];
	}; assert_sizeof(AttScriptStringEntry, 0x1C);

	struct AttScriptStringTable
	{
		AttScriptStringEntry entries[2][19];
	}; assert_sizeof(AttScriptStringTable, 0x428);

	struct AttCalculatedCurve
	{
		int numEntries;
		char unknown4[0x4];
		float* unknown8;
		float* unknown10;
		char unknown18[0x10];
	}; assert_sizeof(AttCalculatedCurve, 0x28);

	struct AttCalculatedCurveInfo
	{
		char unknown0[0x20];
		AttCalculatedCurve* calculated;
		char unknown28[0x8];
	}; assert_sizeof(AttCalculatedCurveInfo, 0x30);

	struct AttRumbleGraphs
	{
		char unknown0[0x68];
		RumbleGraph* unknown68;
		char unknown70[0x30];
		RumbleGraph* unknownA0;
		char unknownA8[0x58];
	}; assert_sizeof(AttRumbleGraphs, 0x100);

	struct AttRumbleGraphPair
	{
		char unknown0[0x70];
		RumbleGraph* unknown70;
		RumbleGraph* unknown78;
		char unknown80[0x18];
	}; assert_sizeof(AttRumbleGraphPair, 0x98);

	struct AttRumbleGraphPairs
	{
		AttRumbleGraphPair pairs[2];
		char unknown130[0xA8];
	}; assert_sizeof(AttRumbleGraphPairs, 0x1D8);

	struct WeaponAttachment
	{
		XHash name;
		const char* szInternalName;
		const char* szDisplayName;
		scr_string_t internalName;
		scr_string_t overrideCategoryName;
		char unknown20[0x8];
		WeaponAttachmentTunables* tunables;
		AttachmentBlueprintList blueprints;
		char unknown40[0x98];
		GfxImage* unknownD8;
		AttachmentType type;
		char unknownE4[0x10];
		unsigned int numReticles;
		unsigned int numAltReticles;
		int unknownFC;
		XModel* fallbackWorldModel;
		XModel* fallbackViewModel;
		XModel* unknown110;
		unsigned int numModelVariations;
		char unknown11C[0x4];
		XModel** worldModelVariations;
		XModel** viewModelVariations;
		scr_string_t attachPoint;
		scr_string_t unknown134;
		unsigned int numHideTags;
		char unknown13C[0x4];
		scr_string_t* hideTags;
		unsigned int numHideTagsNonViewModel;
		char unknown14C[0x4];
		scr_string_t* hideTagsNonViewModel;
		char unknown158[0x4];
		unsigned int numShowTags;
		scr_string_t* showTags;
		char unknown168[0x8];
		WeaponAttachment* unknown170[20];
		char unknown210[0x8];
		unsigned int numUnknown220;
		char unknown21C[0x4];
		unsigned int* unknown220;
		unsigned int numUnknown230;
		char unknown22C[0x4];
		unsigned int* unknown230;
		unsigned int numUnknown240;
		char unknown23C[0x4];
		unsigned int* unknown240;
		ReticleDef** reticles;
		ReticleDef** altReticles;
		AttAmmoGeneral* ammogeneral;
		AttBlob<0x10>* unknown260;
		AttImpactFx* unknown268;
		AttImpact* impact;
		AttBlob<0x2>* unknown278;
		AttBlob<0x10>* unknown280;
		DynamicAttachmentType dynamicAttachmentType;
		char unknown28C[0x4];
		const char* dynamicAttachmentAnimateSeq;
		GfxImage* dynamicAttachmentIcon;
		char unknown2A0[0x8];
		WeaponAttachment* unknown2A8;
		WeaponAttachment* unknown2B0;
		AttAmmoTracer* tracer;
		AttPenetration* penetration;
		AttSight* sight;
		AttHoldBreath* holdBreath;
		AttBlob<0x4>* unknown2D8;
		AttBlob<0x8>* unknown2E0;
		AttBlob<0x4>* unknown2E8;
		AttLaser* laser;
		AttPost* post;
		AttBlob<0x2>* unknown300;
		AttGeneral* general;
		AttAimAssist* aimAssist;
		AttTargetAssist* targetAssist;
		AttBlob<0x20>* unknown320;
		AttBlob<0x108>* unknown328;
		AttBlob<0x28>* unknown330;
		AttMelee* melee;
		AttBlob<0xA8>* unknown340;
		AttADSSettings* adsSettings;
		AttADSSettings* adsSettingsMain;
		AttBlob<0x40>* unknown358;
		AttBlob<0x40>* unknown360;
		AttBlob<0xD0>* unknown368;
		AttBlob<0x1C>* unknown370;
		AttADSReloadSettings* adsReloadSettings;
		AttScopeDriftSettings* scopeDriftSettings;
		AttScopeDriftSettings* scopeDriftSettingsMain;
		AttScriptStringTable* unknown390;
		AttHipSpread* hipSpread;
		AttBlob<0x20>* unknown3A0;
		AttBlob<0x20>* unknown3A8;
		AttSlideSpread* slideSpread;
		AttBlob<0x1F0>* unknown3B8;
		AttGunTilt* gunTilt;
		AttKickScaling* kickScaling;
		AttBlob<0x1AC>* unknown3D0;
		AttADSOverlay* adsOverlay;
		AttOutline* outline;
		AttUI* ui;
		AttRumbles* rumbles;
		AttBlob<0x58>* unknown3F8;
		AttProjectile* projectile;
		AttCharged* charged;
		AdsAltSwitch* adsAltSwitch;
		AttRegeneration* regeneration;
		AttHeat* heat;
		AttBlob<0x20>* unknown428;
		AttBlob<0x20>* unknown430;
		AttBlob<0x20>* unknown438;
		AttBlob<0x20>* unknown440;
		AttBurst* burst;
		AttHitmarker* hitmarker;
		AttAdsMovement* adsMovement;
		AttCalculatedCurveInfo* unknown460;
		AttBlob<0x1C>* unknown468;
		AttBlob<0x8>* unknown470;
		AttBlob<0xA0>* unknown478;
		AttBlob<0x10>* unknown480;
		AttBlob<0xC>* unknown488;
		AttRumbleGraphs* unknown490;
		AttRumbleGraphPairs* unknown498;
		AttBlob<0x370>* unknown4A0;
		AttBlob<0x70>* unknown4A8;
		AttBlob<0x14C>* unknown4B0;
		AttBlob<0x20>* unknown4B8;
		AttBlob<0x18>* unknown4C0;
		AttScriptStringEntry* unknown4C8;
		AttBlob<0x14>* unknown4D0;
		float unknown4D8;
		char unknown4DC[0x4];
		AttBlob<0x58>* unknown4E0;
		AttBlob<0x1>* unknown4E8;
		char unknown4F0[0x20];
		float unknown510;
		float unknown514;
		float unknown518;
		char unknown51C[0x1C];
		int unknown538;
		float unknown53C;
		char unknown540[0xC];
		float unknown54C;
		char unknown550[0x2C];
		float unknown57C[6];
		char unknown594[0x34];
		float unknown5C8;
		char unknown5CC[0x14];
		unsigned int unknown5E0;
		char unknown5E4[0x2F];
		bool disableWeaponInspect;
		bool disableWeaponInspectEmpty;
		char unknown615[0xB];
		const char* szAltModeName;
		const char* szAltModeInactiveName;
		const char* szLUIWeaponInfoWidgetName;
		const char* szLUIWeaponInfoWidgetTag;
		GfxImage* altModeIcon;
		AttBlob<0x28>* unknown648;
		AttBlob<0x20>* unknown650;
		char unknown658;
		unsigned char numUnknown660;
		char unknown65A[0x6];
		AttBlob<0x10>* unknown660;
		char unknown668[0x80];
	}; assert_sizeof(WeaponAttachment, 0x6E8);
	assert_offsetof(WeaponAttachment, type, 0xE0);
	assert_offsetof(WeaponAttachment, reticles, 0x248);
	assert_offsetof(WeaponAttachment, dynamicAttachmentType, 0x288);
	assert_offsetof(WeaponAttachment, tracer, 0x2B8);
	assert_offsetof(WeaponAttachment, sight, 0x2C8);
	assert_offsetof(WeaponAttachment, general, 0x308);
	assert_offsetof(WeaponAttachment, adsSettings, 0x348);
	assert_offsetof(WeaponAttachment, adsSettingsMain, 0x350);
	assert_offsetof(WeaponAttachment, adsOverlay, 0x3D8);
	assert_offsetof(WeaponAttachment, unknown4C8, 0x4C8);
	assert_offsetof(WeaponAttachment, unknown5E0, 0x5E0);
	assert_offsetof(WeaponAttachment, disableWeaponInspect, 0x613);
	assert_offsetof(WeaponAttachment, disableWeaponInspectEmpty, 0x614);
	assert_offsetof(WeaponAttachment, szAltModeName, 0x620);
	assert_offsetof(WeaponAttachment, unknown660, 0x660);

	struct LaserDef
	{
		XHash name;
		Material* laserMaterial;
		Material* laserLightMaterial;
		bool ownerOnly;
		bool nightvisionOnly;
		float range;
		float radius;
		float endOffsetViewmodel;
		float endOffsetOther;
		float flarePct;
		FxCombinedDef beamEffect;
		FxCombinedDef laserEndEffect;
		bool clientCollision;
		vec4_t color;
		vec4_t hdrColorScale;
		bool laserLight;
		bool laserLightNvgOnly;
		float laserLightRadius;
		float laserLightBeginOffset;
		float laserLightEndOffset;
		float laserLightBodyTweak;
		vec4_t laserLightColor;
		vec4_t laserLightHdrColorScale;
		float range_alt;
		float radius_alt;
		float laserLightRadius_alt;
		float flarePct_alt;
	}; assert_sizeof(LaserDef, 0xA8);

	enum CinematicShakeModifierType : std::int32_t
	{
	};

	enum CinematicShakeModifierCombineType : std::int32_t
	{
	};

	struct CinematicShakeModifierDef
	{
		CinematicShakeModifierType type;
		int inBlendInTimeMs;
		int inBlendOutTimeMs;
		vec2_t inSpeedRange;
		vec2_t outAmplitudeScale;
		vec2_t outPersistenceScale;
		vec2_t outSpeedScale;
		int outBlendInTimeMs;
		int outBlendOutTimeMs;
		RumbleGraph* nonLinearMap;
	}; assert_sizeof(CinematicShakeModifierDef, 0x40);

	struct CinematicShakeDef
	{
		bool enabled;
		vec3_t frequency;
		vec3_t amplitude;
		vec3_t persistence;
		CinematicShakeModifierDef moveSpeedModifiers;
		CinematicShakeModifierDef viewSpeedModifiers;
		CinematicShakeModifierCombineType modifierCombineType;
	}; assert_sizeof(CinematicShakeDef, 0xB0);

	struct CinematicImpactShakeDef
	{
		vec3_t frequency;
		vec3_t amplitude;
		vec3_t persistence;
	};

	struct CinematicMotionDef
	{
		XHash name;
		vec3_t camera_spring_velocitySmoothingSec;
		vec3_t camera_spring_velocityScale;
		vec3_t camera_spring_springConstant;
		vec3_t camera_spring_damperConstant;
		vec3_t camera_spring_maxOffset;
		vec3_t viewmodel_spring_velocitySmoothingSec;
		vec3_t viewmodel_spring_velocityScale;
		vec3_t viewmodel_spring_springConstant;
		vec3_t viewmodel_spring_damperConstant;
		vec3_t viewmodel_spring_maxOffset;
		vec3_t viewmodel_spring_offsetToAnglesX;
		vec3_t viewmodel_spring_offsetToAnglesY;
		vec3_t viewmodel_spring_offsetToAnglesZ;
		CinematicShakeDef camera_shake_rotation;
		CinematicShakeDef camera_shake_translation;
		CinematicImpactShakeDef camera_shake_impact_rotation;
		CinematicImpactShakeDef camera_shake_impact_translation;
		char unknown250[0x138];
	}; assert_sizeof(CinematicMotionDef, 0x388);
	assert_offsetof(CinematicMotionDef, camera_shake_translation, 0x158);

	struct AccessoryDef
	{
		const char* name;
		scr_string_t VMAttachBone;
		bool VMAttachRightHand;
		Gesture* interactGesture;
		const char* widgetVM;
		int widgetVMRTTWidth;
		int widgetVMRTTHeight;
		int widgetVMRTTMipCount;
	}; assert_sizeof(AccessoryDef, 0x30);

	struct ASM_Transition
	{
		int m_ToStateID;
		ASM_Function m_FuncName;
		int m_Priority;
	}; assert_sizeof(ASM_Transition, 0x30);

	struct AI_ASM_State
	{
		scr_string_t m_AnimMode;
		scr_string_t m_OrientMode;
		char unknown8[4];
		scr_string_t m_OrientModeMP;
	}; assert_sizeof(AI_ASM_State, 0x10);

	struct Player_ASM_State
	{
		int m_ScriptedAnimState;
		int m_ScriptedAnimNumParams;
		ASM_Function_Param* m_ScriptedAnimParams;
		char unknown10[0x10];
	}; assert_sizeof(Player_ASM_State, 0x20);

	union ASM_State_Union
	{
		AI_ASM_State* m_AIState;
		Player_ASM_State* m_PlayerState;
	};

	struct ASM_State_Params
	{
		int m_State;
		int m_NumParams;
		ASM_Function_Param* m_Params;
	}; assert_sizeof(ASM_State_Params, 0x10);

	struct ASM_State
	{
		ASM_Transition* m_Transitions;
		int m_NumTransitions;
		scr_string_t m_Name;
		int m_ID;
		int m_Type;
		int m_Stance;
		int m_Flags;
		int m_LogicGroupID;
		scr_string_t* m_Subtrees;
		int m_NumSubtrees;
		ASM_Function m_PlayAnim;
		ASM_Function m_PlayAnimNoteHandler;
		ASM_Function m_ChooseAnimFunc;
		ASM_Function m_TerminateFunc;
		ASM_Function unknownB8;
		scr_string_t m_ExitNotify;
		scr_string_t m_FacialState;
		ASM_State_Params m_StateParams[4];
		ASM_State_Union u;
	}; assert_sizeof(ASM_State, 0x128);
	assert_offsetof(ASM_State, m_StateParams, 0xE0);

	struct ASM_LogicGroup
	{
		int m_ID;
		int m_ParentID;
		ASM_Function m_InitFunc;
		ASM_Function m_TerminateFunc;
	}; assert_sizeof(ASM_LogicGroup, 0x48);

	struct AI_ASM
	{
		int* m_Services;
		int m_NumServices;
		int m_ScriptHandler;
		char unknown10[8];
	}; assert_sizeof(AI_ASM, 0x18);

	struct Player_ASM
	{
		char unused;
	};

	union ASM_Union
	{
		AI_ASM* m_AIASM;
		Player_ASM* m_PlayerASM;
	};

	struct ASM
	{
		XHash name;
		scr_string_t m_Name;
		ASM_State* m_States;
		int m_NumStates;
		ASM_LogicGroup* m_LogicGroups;
		int m_NumLogicGroups;
		int* m_FuncIDs;
		int m_NumFuncIDs;
		int m_StartState;
		ASM_Mode m_Mode;
		ASM_Union u;
	}; assert_sizeof(ASM, 0x50);
	assert_offsetof(ASM, m_Mode, 0x40);

	struct AIEvent
	{
		char unknown[0x40];
	}; assert_sizeof(AIEvent, 0x40);

	struct AIEventList
	{
		XHash name;
		AIEvent* events;
		int eventCount;
		char unknown14[0x4];
	}; assert_sizeof(AIEventList, 0x18);

	struct AIInteractionAnims
	{
		ASM* aiAsm;
		int numAnimsets;
		char unknownC[4];
		Animset** animsets;
		scr_string_t unknown18;
		scr_string_t unknown1C;
		scr_string_t unknown20;
		char unknown24[4];
	}; assert_sizeof(AIInteractionAnims, 0x28);

	struct AIInteractionEntry
	{
		scr_string_t unknown0;
		char unknown4[4];
		AIInteractionAnims anims;
	}; assert_sizeof(AIInteractionEntry, 0x30);

	struct AIInteraction
	{
		XHash name;
		scr_string_t unknown8;
		int numUnknown10;
		scr_string_t* unknown10;
		int numUnknown20;
		char unknown1C[4];
		scr_string_t* unknown20;
		int numUnknown30;
		char unknown2C[4];
		scr_string_t* unknown30;
		int numEntries;
		char unknown3C[4];
		AIInteractionEntry* entries;
		BehaviorSequencer* behaviorSequencer;
		char unknown50[8];
	}; assert_sizeof(AIInteraction, 0x58);

	struct SightConfigShape
	{
		char* unknown0;
		char unknown8[0x48];
	}; assert_sizeof(SightConfigShape, 0x50);

	struct SightConfigShapeList
	{
		char* unknown0;
		int count;
		char unknownC[0x4];
		char* unknown10;
		char unknown18[0x50];
	}; assert_sizeof(SightConfigShapeList, 0x68);

	union SightConfigEntryData
	{
		SightConfigShape shape;
		SightConfigShapeList shapeList;
	};

	struct SightConfigEntry
	{
		char unknown0[0x28];
		unsigned char type;
		char unknown29[0x7];
		SightConfigEntryData data;
	}; assert_sizeof(SightConfigEntry, 0x98);

	struct SightConfig
	{
		XHash name;
		char unknown8[0x18];
		SightConfigEntry* entries;
		int entryCount;
		char unknown2C[0x4];
	}; assert_sizeof(SightConfig, 0x30);

	struct SightConfigTemplate
	{
		XHash name;
		SightConfig* configs[4][4];
	}; assert_sizeof(SightConfigTemplate, 0x88);

	struct SoundEvent
	{
		XHash name;
		char unknown8[0x20];
	}; assert_sizeof(SoundEvent, 0x28);

	struct ReactiveVfxSetDef
	{
		ParticleSystemDef* vfx[13];
	}; assert_sizeof(ReactiveVfxSetDef, 0x68);

	struct ReactiveVfxPackage
	{
		XHash name;
		ReactiveVfxSetDef sets[2];
		char unknownD8[8];
	}; assert_sizeof(ReactiveVfxPackage, 0xE0);

	struct ReactiveOperator
	{
		XHash name;
		int numUnknown10;
		char unknownC[4];
		ReactiveVfxPackage** unknown10;
		int numUnknown20;
		char unknown1C[4];
		ReactiveVfxPackage** unknown20;
		int numUnknown30;
		char unknown2C[4];
		ReactiveAudioPackage** unknown30;
		int numUnknown40;
		char unknown3C[4];
		ReactiveAudioPackage** unknown40;
	}; assert_sizeof(ReactiveOperator, 0x48);

	struct CalloutMarkerPing
	{
		XHash name;
		const char* unknown8;
		char unknown10[0x18];
		GfxImage* unknown28;
		GfxImage* unknown30;
		char unknown38[0x18];
		const char* unknown50;
		unsigned int numUnknown60;
		char unknown5C[0x4];
		std::uint64_t* unknown60;
	}; assert_sizeof(CalloutMarkerPing, 0x68);

	struct CalloutMarkerPingWheel
	{
		XHash name;
		CalloutMarkerPing* pings[8];
	}; assert_sizeof(CalloutMarkerPingWheel, 0x48);

	struct snd_volmod_info_t
	{
		char name[64];
		unsigned int id;
		float value;
	}; assert_sizeof(snd_volmod_info_t, 0x48);

	enum SndEntchannelSpaitalType : std::int32_t
	{
		SND_ENTCHAN_TYPE_2D = 0x0,
		SND_ENTCHAN_TYPE_3D = 0x1,
		SND_ENTCHAN_TYPE_PA_SPEAKER = 0x2,
	};

	enum SndLimitBehavior : std::int32_t
	{
		LIMIT_BEHAVIOR_NO_NEW = 0x0,
		LIMIT_BEHAVIOR_REPLACE_QUIETER = 0x1,
		LIMIT_BEHAVIOR_REPLACE_OLDEST = 0x2,
		LIMIT_BEHAVIOR_REPLACE_FARTHEST = 0x3,
		LIMIT_BEHAVIOR_COUNT = 0x4,
	};

	enum SndFarReverbBehavior : std::int32_t
	{
		SND_FAR_REVERB_NONE = 0x0,
		SND_FAR_REVERB_FULL = 0x1,
		SND_FAR_REVERB_WET_ONLY = 0x2,
	};

	enum SndSendType : std::int32_t
	{
		SENDTYPE_REVERB = 0x0,
		SENDTYPE_DELAY = 0x1,
		SENDTYPE_NONE = 0x2,
	};

	struct snd_entchannel_info_t
	{
		char name[64];
		unsigned int id;
		int priority;
		SndEntchannelSpaitalType spatialType;
		bool isRestricted;
		bool isPausable;
		int maxVoices;
		SndLimitBehavior limitBehavior;
		bool centerSpeakerPan;
		SndFarReverbBehavior mpFarReverbBehavior;
		SndFarReverbBehavior spFarReverbBehavior;
		SndFarReverbBehavior cpFarReverbBehavior;
		bool has71Pan;
		int busId;
		bool isPlayerDialogue;
		SndSendType sendType;
		float speedOfSoundMult;
	}; assert_sizeof(snd_entchannel_info_t, 0x7C);

	struct SndContext
	{
		char* type;
		unsigned int typeId;
		int numValues;
		int startIndex;
		bool allowDefaults;
		bool includeDefaultsInRandom;
		bool canBlend;
	}; assert_sizeof(SndContext, 0x18);

	struct SndContextValue
	{
		char* value;
		unsigned int valueId;
	}; assert_sizeof(SndContextValue, 0x10);

	struct SndMasterEqParam
	{
		int enabled;
		float gain;
		float frequency;
		float q;
	};

	struct SndMasterEqParamBank
	{
		SndMasterEqParam low;
		SndMasterEqParam peak1;
		SndMasterEqParam peak2;
		SndMasterEqParam high;
	};

	struct SndDynamicsParams
	{
		int enable;
		float preGain;
		float postGain;
		float threshold;
		float ratio;
		float timeAttack;
		float timeRelease;
		float spread;
		int linear;
		int ITU1770;
	};

	struct SndPeakLimiterParams
	{
		int enable;
		float inputGain;
		float outputGain;
		float threshold;
		float releaseMin;
		float releaseMax;
	};

	struct SndMaster
	{
		char name[64];
		unsigned int id;
		SndMasterEqParamBank dialogEq;
		SndMasterEqParamBank weapExpScenesEq;
		SndMasterEqParamBank sfxEq;
		SndMasterEqParamBank mainEq;
		SndDynamicsParams dialogDyn;
		SndDynamicsParams sfxDyn;
		SndDynamicsParams mainDyn;
		SndPeakLimiterParams dialogPeakLimit;
		SndPeakLimiterParams sfxPeakLimit;
		SndPeakLimiterParams mainPeakLimit;
		float busDialogGain;
		float busWeapExpSceneGain;
		float busSfxGain;
		float busReverbGain;
		float busMusicGain;
		float busMovieGain;
		float busReferenceGain;
		int busDialogEnable;
		int busWeapExpSceneEnable;
		int busSfxEnable;
		int busReverbEnable;
		int busMusicEnable;
		int busMovieEnable;
		int busReferenceEnable;
	}; assert_sizeof(SndMaster, 0x23C);

	struct SndWhizby
	{
		char name[64];
		unsigned int id;
		float radiusNear;
		float radiusMedium;
		float radiusFar;
		float spreadNear;
		float spreadMedium;
		float spreadFar;
		float whizbyInTimeNear;
		float whizbyInTimeMedium;
		float whizbyInTimeFar;
		float shooterDistNear;
		float shooterDistMedium;
		float shooterDistFar;
		bool isSuperSonic;
		float crackMaxAngle;
		float bulletSpeed;
		float speedOfSound;
	}; assert_sizeof(SndWhizby, 0x84);

	struct snd_perk_info_t
	{
		char name[64];
		unsigned int id;
		float volume;
	}; assert_sizeof(snd_perk_info_t, 0x48);

	struct SndGlobals
	{
		const char* name;
		float globalVolumeModifier;
		float binkVolumeModifier;
		unsigned int volmodinfoCount;
		snd_volmod_info_t* volmodinfo;
		unsigned int entchannelCount;
		snd_entchannel_info_t* entchannelInfo;
		unsigned int contextCount;
		SndContext* contexts;
		unsigned int contextValueCount;
		SndContextValue* contextValues;
		unsigned int masterCount;
		SndMaster* masters;
		unsigned int whizbyCount;
		SndWhizby* whizbys;
		unsigned int perkinfoCount;
		snd_perk_info_t* perkinfo;
	}; assert_sizeof(SndGlobals, 0x80);

	struct SuitAnimEntry
	{
		XAnimParts* anim;
		int time;
		int interruptTime;
		unsigned int animType;
	}; assert_sizeof(SuitAnimEntry, 0x18);

	struct SuitAnimPerWeapClass
	{
		SuitAnimEntry* anims;
		unsigned int numAnims;
		int weapClasses;
		Gesture** gestures;
		unsigned char* gestureAnimTypes;
		unsigned int numGestures;
		char unknown24[0x4];
		CinematicMotionDef* cinematicMotion;
		AnimTimePair unknown30[13];
		AnimTimeList unknown168[11];
		AnimTimeList unknown218[11];
		AnimTimePair unknown2C8[11];
		char unknown3D0[0x10];
	}; assert_sizeof(SuitAnimPerWeapClass, 0x3E0);

	struct SuitAnimPackage
	{
		XHash name;
		SuitAnimPerWeapClass* animOverrides;
		Gesture* gestures[5];
	}; assert_sizeof(SuitAnimPackage, 0x38);

	struct LocDmgTable
	{
		XHash name;
		float mults[22];
	}; assert_sizeof(LocDmgTable, 0x60);

	struct XCamTargetModelFrame
	{
		vec3_t offset;
		vec4_t axisQuat;
	}; assert_sizeof(XCamTargetModelFrame, 0x1C);

	struct XCamFrame
	{
		int frameNum;
		vec3_t origin;
		vec4_t angleQuat;
		float fov;
		float focalLength;
		float focalDistance;
		float fStop;
	}; assert_sizeof(XCamFrame, 0x30);

	enum LbColType : std::int32_t
	{
		LBCOL_TYPE_NUMBER = 0x0,
		LBCOL_TYPE_TIME = 0x1,
		LBCOL_TYPE_LEVELXP = 0x2,
		LBCOL_TYPE_PRESTIGE = 0x3,
		LBCOL_TYPE_BIGNUMBER = 0x4,
		LBCOL_TYPE_PERCENT = 0x5,
		LBCOL_TYPE_TIME_FULL = 0x6,
		LBCOL_TYPE_COUNT = 0x7,
	};

	enum LbAggType : std::int32_t
	{
		LBAGG_TYPE_MIN = 0x0,
		LBAGG_TYPE_MAX = 0x1,
		LBAGG_TYPE_SUM = 0x2,
		LBAGG_TYPE_LAST = 0x3,
		LBAGG_TYPE_COUNT = 0x4,
	};

	enum XCamApertureType : std::int32_t
	{
		XCAM_FOV_APERTURE = 0x0,
		XCAM_FOCAL_LENGTH_APERTURE = 0x1,
		COUNT_XCAM_APERTURE = 0x2,
	};

	struct BulletPenetration
	{
		XHash name;
		float depthTable[6][64];
	}; assert_sizeof(BulletPenetration, 0x608);

	struct XCamTargetModel
	{
		const char* name;
		int frames;
		XCamTargetModelFrame* animationFrames;
	}; assert_sizeof(XCamTargetModel, 0x18);

	struct XCamCamera
	{
		const char* name;
		int index;
		int frames;
		XCamApertureType apertureType;
		XCamFrame* animationFrames;
		float farZ;
		float focusShiftMultiplier;
	}; assert_sizeof(XCamCamera, 0x28);

	struct XCamCameraSwitchParams
	{
		int frameNum;
		int camera1Index;
		int camera2Index;
		float dissolve;
	}; assert_sizeof(XCamCameraSwitchParams, 0x10);

	struct XCamFrameName
	{
		const char* frameName;
		int frameNum;
	}; assert_sizeof(XCamFrameName, 0x10);

	enum LbUpdateType : std::int32_t
	{
		LBUPDATE_TYPE_NORMAL = 0x0,
		LBUPDATE_TYPE_RANK = 0x1,
		LBUPDATE_TYPE_COMBINE = 0x2,
		LBUPDATE_TYPE_VIRTUAL = 0x3,
		LBUPDATE_TYPE_COUNT = 0x4,
	};

	struct LbColumnDef
	{
		const char* name;
		int id;
		int propertyId;
		bool hidden;
		int statsGroup;
		const char* statName;
		LbColType type;
		int precision;
		LbAggType agg;
		int uiCalColX;
		int uiCalColY;
	}; assert_sizeof(LbColumnDef, 0x38);

	struct XCam
	{
		const char* name;
		const char* parent_scene;
		bool hideHud;
		bool looping;
		bool hideLocalPlayerModel;
		bool useFirstPersonPlayerModel;
		bool disableNearDof;
		bool autoMotionBlur;
		bool easeAnimationsOut;
		bool showNonAnimatedPlayers;
		int cameraCount;
		int frames;
		int frameRate;
		int frameNameCount;
		vec4_t rotationOffsetInv;
		vec3_t offset;
		XCamTargetModel* targetModelBoneRoots;
		XCamCamera* cameras;
		XCamCameraSwitchParams* cameraSwitchParams;
		XCamFrameName* frameNames;
		XAnimNotifyInfo* notify;
		char notifyCount;
		XAnimNotifyInfo* startupNotify;
		char startupNotifyCount;
		XAnimNotifyInfo* shutdownNotify;
		char shutdownNotifyCount;
		vec3_t rightStickRotateOffset;
		vec2_t rightStickRotateMaxDegrees;
		float freeCursorParallax;
	}; assert_sizeof(XCam, 0xB0);

	struct LeaderboardDef
	{
		const char* name;
		int id;
		int sourceLbId;
		int sourceLbWidth;
		int columnCount;
		int xpColId;
		int prestigeColId;
		LbColumnDef* columns;
		LbUpdateType updateType;
		int trackTypes;
		int rankColIdX;
		int rankColIdY;
	}; assert_sizeof(LeaderboardDef, 0x38);

	struct LbVrColumnDef
	{
		const char* name;
		int id;
		int uiCalColX;
		int uiCalColY;
	}; assert_sizeof(LbVrColumnDef, 0x18);

	struct VirtualLeaderboardDef
	{
		const char* name;
		const char* sourceName;
		int id;
		int sourceId;
		LbVrColumnDef* columns;
		int columnCount;
		int rankColIdX;
		int rankColIdY;
	}; assert_sizeof(VirtualLeaderboardDef, 0x30);

	struct ExecutionDef
	{
		const char* name;
		unsigned int animType;
		bool usePropWeapon;
		scr_string_t propWeaponAttachTag;
		bool propWeaponInventoryOverrideEnabled;
		bool propWeaponEnableIK;
		weapClass_t propWeaponInventoryOverrideClass;
		int durationVictimStandMs;
		XCam* xcamVictimStand;
		int durationVictimProneMs;
		XCam* xcamVictimProne;
		int durationVictimLastStandMs;
		XCam* xcamVictimLastStand;
		float dlcFloat[8];
	}; assert_sizeof(ExecutionDef, 0x68);

	struct DDLMember
	{
		const char* name;
		int index;
		unsigned char* parent;
		int bitSize;
		int limitSize;
		int offset;
		int type;
		int externalIndex;
		unsigned int rangeLimit;
		unsigned int serverDelta;
		unsigned int clientDelta;
		int arraySize;
		int enumIndex;
	}; assert_sizeof(DDLMember, 0x40);

	struct DDLHash
	{
		unsigned int hash;
		int index;
	};

	struct DDLHashTable
	{
		DDLHash* list;
		int count;
		int max;
	}; assert_sizeof(DDLHashTable, 0x10);

	struct DDLStruct
	{
		const char* name;
		int bitSize;
		int memberCount;
		DDLMember* members;
		DDLHashTable hashTableUpper;
		DDLHashTable hashTableLower;
	}; assert_sizeof(DDLStruct, 0x38);

	struct DDLEnum
	{
		const char* name;
		int memberCount;
		const char** members;
		DDLHashTable hashTable;
	}; assert_sizeof(DDLEnum, 0x28);

	struct DDLDef
	{
		char* name;
		unsigned short version;
		std::uint64_t guidSeed;
		std::uint64_t guid;
		int bitSize;
		int byteSize;
		DDLStruct* structList;
		int structCount;
		DDLEnum* enumList;
		int enumCount;
		DDLDef* next;
		int headerBitSize;
		int headerByteSize;
		bool paddingUsed;
		bool minimalHeader;
	}; assert_sizeof(DDLDef, 0x60);

	struct DDLFile
	{
		char* name;
		DDLDef* ddlDef;
	}; assert_sizeof(DDLFile, 0x10);

	enum SuitBodyAnimType : std::int32_t
	{
		SUITBODYANIMTYPE_HUMAN = 0x0,
		SUITBODYANIMTYPE_JUGGERNAUT = 0x1,
		SUITBODYANIMTYPE_COUNT = 0x2,
	};

	struct SuitDefEffect
	{
		char unknown0[0x8];
		ParticleSystemDef* effect;
	}; assert_sizeof(SuitDefEffect, 0x10);

	struct SuitDef
	{
		XHash name;
		char unknown8[0x18];
		CameraDef* cam_helmetCam;
		char unknown28[0x1F0];
		SuitAnimPackage* animPackages[8];
		ASM* asmAsset;
		Animset* animsetAsset;
		char unknown268[0x18];
		ScriptableDef* scriptableDef;
		char unknown288[0x128];
		RumbleInfo* unknownRumble3B0;
		char unknown3B8[0x10];
		RumbleInfo* unknownRumble3C8;
		char unknown3D0[0x10];
		RumbleInfo* landing_rumbleLowHeight;
		RumbleInfo* landing_rumbleMediumHeight;
		RumbleInfo* landing_rumbleHighHeight;
		RumbleInfo* landing_rumbleExtremeHeight;
		char unknown400[0x10];
		RumbleInfo* footstep_rumble;
		FootstepVFX* footstepvfx_slide;
		FootstepVFX* footstepvfx_creep_left;
		FootstepVFX* footstepvfx_creep_right;
		FootstepVFX* footstepvfx_walk_left;
		FootstepVFX* footstepvfx_walk_right;
		FootstepVFX* footstepvfx_run_left;
		FootstepVFX* footstepvfx_run_right;
		FootstepVFX* footstepvfx_sprint_left;
		FootstepVFX* footstepvfx_sprint_right;
		ParticleSystemDef* effects[7];
		SuitDefEffect effectList[8];
		CinematicMotionDef* unknownCinematicMotion518;
		char unknown520[0x50];
		XModel* models[4];
		char unknown590[0x30];
		CinematicMotionDef* skydive_freefallCinematicMotion;
		char unknown5C8[0x50];
		RumbleGraph* skydive_freefallLookHorizForceGraph;
		char unknown620[0x8];
		RumbleGraph* skydive_freefallStickHorizForceGraph;
		char unknown630[0x8];
		RumbleGraph* skydive_freefallLookHorizDragGraph;
		char unknown640[0x8];
		RumbleGraph* skydive_freefallStickHorizDragGraph;
		char unknown650[0x8];
		RumbleGraph* skydive_freefallLookVertDragGraph;
		char unknown660[0x8];
		RumbleGraph* skydive_freefallStickVertDragIncreaseGraph;
		char unknown670[0x8];
		RumbleGraph* skydive_freefallStickVertDragReductionGraph;
		char unknown680[0x10];
		RumbleGraph* skydive_freefallTurnMultiplierGraph;
		char unknown698[0x8];
		RumbleGraph* skydive_freefallTurnMultiplierPitchGraph;
		char unknown6A8[0x68];
		CinematicMotionDef* skydive_canopyCinematicMotion;
		char unknown718[0x50];
		RumbleGraph* skydive_canopyLookHorizForceGraph;
		char unknown770[0x8];
		RumbleGraph* skydive_canopyStickHorizForceGraph;
		char unknown780[0x8];
		RumbleGraph* skydive_canopyLookHorizDragGraph;
		char unknown790[0x8];
		RumbleGraph* skydive_canopyStickHorizDragGraph;
		char unknown7A0[0x8];
		RumbleGraph* skydive_canopyLookVertDragGraph;
		char unknown7B0[0x8];
		RumbleGraph* skydive_canopyStickVertDragIncreaseGraph;
		char unknown7C0[0x8];
		RumbleGraph* skydive_canopyStickVertDragReductionGraph;
		char unknown7D0[0x10];
		RumbleGraph* skydive_canopyTurnMultiplierGraph;
		char unknown7E8[0x8];
		RumbleGraph* skydive_canopyTurnMultiplierPitchGraph;
		char unknown7F8[0x70];
		RumbleGraph* skydive_wmAnimFreefallLeftStickXToRollGraph;
		RumbleGraph* skydive_wmAnimFreefallRightStickXToRollGraph;
		char unknown878[0x8];
		RumbleGraph* skydive_camFreefallPitchToDistanceGraph;
		RumbleGraph* skydive_camFreefallPitchToForwardOffsetGraph;
		char unknown890[0x8];
		RumbleGraph* skydive_camParachutePitchToDistanceGraph;
		RumbleGraph* skydive_camParachutePitchToForwardOffsetGraph;
		RumbleGraph* skydive_camParachutePitchToModelPitchForwardOffsetGraph;
		RumbleGraph* skydive_camParachutePitchToModelRollSideOffsetGraph;
		RumbleGraph* skydive_camParachutePitchToModelRollUpOffsetGraph;
		char unknown8C0[0x8];
		CinematicMotionDef* unknownCinematicMotion8C8;
		XModel* skydive_parachuteViewModel;
		XModel* skydive_parachuteWorldModel;
		char unknown8E0[0x8];
		Curve* curves[7];
		char unknown920[0x28];
	}; assert_sizeof(SuitDef, 0x948);

	struct LuaFile
	{
		XHash name;
		int len;
		char strippingType;
		const char* buffer;
	}; assert_sizeof(LuaFile, 0x18);

	struct FxParticleSimAnimationHeader
	{
		float playbackRate;
		float duration;
		unsigned int frameCount;
		float minX;
		float minY;
		float minZ;
		float boundsXDelta;
		float boundsYDelta;
		float boundsZDelta;
		float maxWidth;
		float maxHeight;
		unsigned int colorTableSize;
		unsigned int particleDataCount;
		unsigned int maxActiveParticles;
		bool evalVisStatePerParticle;
		bool sortParticlesAtRuntime;
		bool hasOrientation3D;
		bool hasIndex;
	}; assert_sizeof(FxParticleSimAnimationHeader, 0x3C);

	struct FxParticleSimAnimationParticleData
	{
		unsigned short xNormalizedPos;
		unsigned short yNormalizedPos;
		unsigned short zNormalizedPos;
		unsigned short xNormalizedWidth;
		unsigned short yNormalizedHeight;
		unsigned short orientation;
		unsigned short lifetime;
		unsigned short particleID;
		unsigned short xNormalizedPosNextFrame;
		unsigned short yNormalizedPosNextFrame;
		unsigned short zNormalizedPosNextFrame;
		unsigned short xNormalizedWidthNextFrame;
		unsigned short yNormalizedHeightNextFrame;
		short orientationDelta;
		unsigned short colorTableIndex;
		unsigned short nextColorTableIndex;
	}; assert_sizeof(FxParticleSimAnimationParticleData, 0x20);

	struct FxParticleSimAnimationParticleDataOrientation3D
	{
		unsigned short yOrientation;
		unsigned short zOrientation;
		short yOrientationDelta;
		short zOrientationDelta;
	}; assert_sizeof(FxParticleSimAnimationParticleDataOrientation3D, 0x8);

	struct FxParticleSimAnimationParticleDataIndex
	{
		char index;
		char nextIndex;
	}; assert_sizeof(FxParticleSimAnimationParticleDataIndex, 0x2);

	struct FxParticleSimAnimationFrame
	{
		unsigned int particleDataOffset;
		unsigned int numActiveParticles;
	}; assert_sizeof(FxParticleSimAnimationFrame, 0x8);

	struct FxParticleSimAnimation
	{
		const char* name;
		Material* material;
		FxParticleSimAnimationHeader header;
		FxParticleSimAnimationParticleData* particleData;
		FxParticleSimAnimationParticleDataOrientation3D* particleDataOrientation3D;
		FxParticleSimAnimationParticleDataIndex* particleDataIndex;
		FxParticleSimAnimationFrame* frames;
		vec4_t* colorTable;
	}; assert_sizeof(FxParticleSimAnimation, 0x78);

	struct XAssetEntry;

	union XAssetHeader
	{
		void* data;
		RawFile* rawfile;
		PhysicsLibrary* physicsLibrary;
		ComputeShader* computeShader;
		FxParticleSimAnimation* particleSimAnimation;
		LuaFile* luaFile;
		SuitDef* suit;
		DDLFile* ddlFile;
		VirtualLeaderboardDef* virtualLeaderboardDef;
		ExecutionDef* execution;
		XCam* xcam;
		BulletPenetration* bulletPenetration;
		LeaderboardDef* leaderboardDef;
		SndGlobals* soundGlobals;
		SuitAnimPackage* suitAnimPackage;
		LocDmgTable* locDmgTable;
		MaterialLibShader* libShader;
		LaserDef* laserDef;
		CinematicMotionDef* cinematicMotion;
		AccessoryDef* accessory;
		ASM* asmAsset;
		Gesture* gesture;
		LocalizeEntry* localize;
		WeaponAttachment* attachment;
		TracerDef* tracerDef;
		EquipmentSoundTable* equipSndTable;
		TTFDef* ttfDef;
		BehaviorTree* behaviorTree;
		Animset* animset;
		ReticleDef* reticleDef;
		CoverSelector* coverSelector;
		EnemySelector* enemySelector;
		ClientCharacter* clientCharacter;
		ClothAsset* clothAsset;
		Camo* camo;
		StreamTreeOverride* streamTreeOverride;
		CollisionTile* collisionTile;
		DLogSchema* dlogSchema;
		ScriptFile* scriptfile;
		PhysicsSFXEventAsset* physicsSFXEventAsset;
		PhysicsVFXEventAsset* physicsVFXEventAsset;
		PhysicsAsset* physicsAsset;
		PhysicsFXShape* physicsFXShape;
		PhysicsFXPipeline* physicsFXPipeline;
		XAnimParts* parts;
		XModelSurfs* modelSurfs;
		GfxImage* image;
		ComWorld* comWorld;
		GlassWorld* glassWorld;
		PathData* pathData;
		NavMeshData* navMesh;
		TacticalGraphData* tacGraph;
		clipMap_t* clipMap;
		MapEnts* mapEnts;
		FxWorld* fxWorld;
		GfxWorld* gfxWorld;
		GfxWorldTransientZone* gfxWorldTransientZone;
		DynEntityList* dynEntityList;
		FxWorldTransientZone* fxWorldTransientZone;
		MapEdgeList* mapEdgeList;
		GfxLightDef* lightDef;
		GfxGradingClut* gradingClut;
		GfxFogSpline* fogSpline;
		StringTable* stringTable;
		CameraDef* cameraDef;
		HudOutlineDef* hudOutlineDef;
		XAnimProceduralBones* proceduralBones;
		XAnimDynamicBones* dynamicBones;
		XAnimCurve* animCurve;
		WeaponAnimPackage* weaponAnimPackage;
		BlendSpace2DDef* blendSpace2D;
		XModelDetailCollision* detailCollision;
		StreamKey* streamKey;
		SndBank* soundBank;
		SndBankTransient* soundBankTransient;
		WeaponSFXPackage* sfxPackage;
		GfxDecalVolumeMaterial* decalVolumeMaterial;
		GfxDecalVolumeMask* decalVolumeMask;
		Material* material;
		MaterialTechniqueSet* techniqueSet;
		MaterialVertexShader* vertexShader;
		MaterialHullShader* hullShader;
		MaterialDomainShader* domainShader;
		MaterialPixelShader* pixelShader;
		StTerrain* stTerrain;
		XModel* model;
		ScriptableDef* scriptable;
		ParticleSystemDef* vfx;
		WeaponCompleteDef* weapon;
		WeaponVFXPackage* vfxPackage;
		VectorField* vectorField;
		RumbleInfo* rumble;
		RumbleGraph* rumbleGraph;
		FootstepVFX* footstepVfx;
		StreamingInfo* streamingInfo;
		VehicleDef* vehicle;
		FxImpactTable* impactFx;
		SurfaceFxTable* surfaceFx;
		XCompositeModelDef* compositeModel;
	};

	struct XAsset
	{
		XAssetType type;
		XAssetHeader header;
	};

	struct ScriptStringList
	{
		int count;
		bool loaded;
		const char** strings;
	}; assert_sizeof(ScriptStringList, 0x10);

	enum script_string_cipher_type : std::uint8_t
	{
		SCRIPT_STRING_CIPHER_ADD,
		SCRIPT_STRING_CIPHER_SUB,
		SCRIPT_STRING_CIPHER_MUL,
		SCRIPT_STRING_CIPHER_ROTATE,
	};

	struct script_string_cipher
	{
		script_string_cipher_type type;
		std::uint16_t start;
		std::uint32_t key;
		const char* rotations;
	};

	struct script_string_cipher_set
	{
		std::uint8_t id;
		script_string_cipher ciphers[64];
	};

	struct script_string_splitmix_cipher
	{
		std::uint8_t id;
		std::uint64_t seed;
	};

	struct AIInteraction;

	struct AIMarkupEntry
	{
		char unknown0[0x18];
		scr_string_t name;
		int unknown20Count;
		scr_string_t* unknown20;
		int unknown30Count;
		char unknown2C[4];
		scr_string_t* unknown30;
		int unknown40Count;
		char unknown3C[4];
		scr_string_t* unknown40;
		AIInteraction* interaction;
		char unknown50[8];
	}; assert_sizeof(AIMarkupEntry, 0x58);

	struct AIMarkupTreeNode
	{
		char unknown0[0x18];
		AIMarkupTreeNode** children;
	}; assert_sizeof(AIMarkupTreeNode, 0x20);

	struct AIMarkupTree
	{
		char* items;
		unsigned short itemCount;
		char unknownA[6];
		AIMarkupTreeNode root;
		char unknown30[8];
	}; assert_sizeof(AIMarkupTree, 0x38);

	struct AIMarkupVolumeShape
	{
		char* points;
		int pointCount;
		char unknownC[0xC];
	}; assert_sizeof(AIMarkupVolumeShape, 0x18);

	struct AIMarkupVolume
	{
		AIMarkupVolumeShape* shapes;
		int shapeCount;
		char unknownC[4];
		scr_string_t* strings;
		int stringCount;
		char unknown1C[0x14];
	}; assert_sizeof(AIMarkupVolume, 0x30);

	struct AIMarkupNode
	{
		char unknown0[0x1C];
		scr_string_t name;
		char unknown20[8];
		unsigned int* unknown28;
		int unknown28Count;
		scr_string_t unknown34;
		scr_string_t unknown38;
		char unknown3C[8];
		scr_string_t unknown44;
		scr_string_t unknown48;
		char unknown4C[0x24];
	}; assert_sizeof(AIMarkupNode, 0x70);

	struct AIMarkupPathPoint
	{
		unsigned int* values;
		int valueCount;
		char unknownC[4];
		scr_string_t name;
		char unknown14[0xC];
	}; assert_sizeof(AIMarkupPathPoint, 0x20);

	struct AIMarkupPath
	{
		AIMarkupVolumeShape* shapes;
		int shapeCount;
		char unknownC[0x24];
		AIMarkupNode* nodes;
		int nodeCount;
		char unknown3C[4];
		scr_string_t unknown40;
		scr_string_t unknown44;
		AIMarkupPathPoint* points;
		int pointCount;
		char unknown54[4];
		unsigned int* unknown58;
		int unknown58Count;
		char unknown64[4];
	}; assert_sizeof(AIMarkupPath, 0x68);

	struct AIMarkupPoint
	{
		char unknown0[0x40];
		scr_string_t name;
	}; assert_sizeof(AIMarkupPoint, 0x44);

	struct AIMarkup
	{
		XHash name;
		int entryCount;
		char unknownC[4];
		AIMarkupEntry* entries;
		AIMarkupTree tree;
		int volumeCount;
		char unknown54[4];
		AIMarkupVolume* volumes;
		int unknown68Count;
		char unknown64[4];
		unsigned int* unknown68;
		int unknown78Count;
		char unknown74[4];
		unsigned int* unknown78;
		int unknown88Count;
		char unknown84[4];
		unsigned int* unknown88;
		int pointCount;
		char unknown94[4];
		AIMarkupPoint* points;
		int pathCount;
		char unknownA4[4];
		AIMarkupPath* paths;
		int nodeCount;
		char unknownB4[4];
		AIMarkupNode* nodes;
		char unknownC0[8];
	}; assert_sizeof(AIMarkup, 0xC8);

	struct WaterWorldTile
	{
		short x;
		short y;
		vec3_t center;
		vec3_t halfSize;
		unsigned int unknown28Count;
		unsigned int imageCount;
		char unknown24[4];
		unsigned short* unknown28;
		unsigned long long* unknown30;
		GfxImage** images;
	}; assert_sizeof(WaterWorldTile, 0x40);

	struct WaterWorldCell
	{
		char unknown0[0x4];
		float height;
		char unknown8[0x28];
	}; assert_sizeof(WaterWorldCell, 0x30);

	struct WaterWorldCellInfo
	{
		char unknown0[0xC];
		float height;
		float unknown10;
		char unknown14[0x4];
		float unknown18;
		float halfSize;
		char unknown20[0x74];
	}; assert_sizeof(WaterWorldCellInfo, 0x94);

	struct WaterWorld
	{
		vec3_t mins;
		vec3_t maxs;
		float tileSize;
		float cellSize;
		char unknown20[0xC];
		unsigned int tileCount;
		unsigned int cellCount;
		unsigned int unknown58Count;
		unsigned int unknown60Count;
		unsigned int unknown78Width;
		unsigned int unknown78Height;
		char unknown44[4];
		WaterWorldTile* tiles;
		char* unknown50;
		GfxImage** unknown58;
		GfxImage** unknown60;
		char* unknown68;
		char unknown70[8];
		unsigned int* unknown78;
		char unknown80[8];
	}; assert_sizeof(WaterWorld, 0x88);

	struct WaterPeriph
	{
		char unknown0[0x18];
		unsigned int unknown28Count;
		unsigned int unknown30Count;
		XModel* model;
		char* unknown28;
		unsigned short* unknown30;
		char unknown38[8];
	}; assert_sizeof(WaterPeriph, 0x40);

	struct WaterSystem
	{
		XHash name;
		Material* material;
		GfxImage* image;
		WaterWorld world;
		WaterPeriph* periph;
		char unknownA8[0x30];
	}; assert_sizeof(WaterSystem, 0xD8);

	struct MapVoxelizedStateFormat
	{
		XHash name;
		char unknown8[0x68];
		char* unknown70;
	}; assert_sizeof(MapVoxelizedStateFormat, 0x78);

	struct WaterVis
	{
		XHash name;
		char unknown8[0x168];
		GfxImage* images[7];
		FxCombinedDef effects[3];
		char unknown1C0[0x10];
	}; assert_sizeof(WaterVis, 0x1D0);

	struct MovingPlatform
	{
		XHash name;
		char unknown8[0x10];
		CinematicMotionDef* motion;
		char unknown20[0x28];
	}; assert_sizeof(MovingPlatform, 0x48);

	struct MaterialAnimationParams
	{
		XHash name;
		char unknown8[0x88];
	}; assert_sizeof(MaterialAnimationParams, 0x90);

	struct MaterialAnimationKeyList
	{
		char unknown0[8];
		char (*keys)[20];
		int numKeys;
		char unknown14[4];
	}; assert_sizeof(MaterialAnimationKeyList, 0x18);

	struct MaterialTintAnimationParams
	{
		XHash name;
		MaterialAnimationKeyList keyLists[3];
	}; assert_sizeof(MaterialTintAnimationParams, 0x50);

	struct MaterialUVAnimationParams
	{
		XHash name;
		MaterialAnimationKeyList keyLists[3];
	}; assert_sizeof(MaterialUVAnimationParams, 0x50);

	struct MaterialCamoAnimationEntry
	{
		char unknown0[8];
		Camo* camo;
	}; assert_sizeof(MaterialCamoAnimationEntry, 0x10);

	struct MaterialCamoAnimationParams
	{
		XHash name;
		MaterialCamoAnimationEntry* entries;
		int numEntries;
		char unknown14[4];
	}; assert_sizeof(MaterialCamoAnimationParams, 0x18);

	struct MaterialAnimation
	{
		XHash name;
		MaterialAnimationParams* unknown8;
		MaterialAnimationParams* unknown10;
		MaterialAnimationParams* unknown18;
		MaterialTintAnimationParams* unknown20;
		MaterialAnimationParams* unknown28;
		MaterialTintAnimationParams* unknown30;
		MaterialAnimationParams* unknown38;
		MaterialUVAnimationParams* unknown40;
		MaterialAnimationParams* unknown48;
		MaterialCamoAnimationParams* unknown50;
	}; assert_sizeof(MaterialAnimation, 0x58);

	struct GfxUmbraTomeData
	{
		std::uint64_t unknown0;
		std::uint64_t tomeSize;
		std::int64_t tome; // -4 in the zone, runtime pointer
		std::uint64_t unknown18;
	}; assert_sizeof(GfxUmbraTomeData, 0x20);

	struct GfxUmbraTome
	{
		XHash name;
		SndAssetData data;
	}; assert_sizeof(GfxUmbraTome, 0x18);

	struct ScriptableVariantEffect
	{
		const char* name;
		FxCombinedDef effect;
	}; assert_sizeof(ScriptableVariantEffect, 0x10);

	struct ScriptableVariant
	{
		XHash name;
		char unknown8[8];
		ScriptableVariant* parent;
		char unknown18[4];
		unsigned int effectCount;
		unsigned long long* effectHashes;
		ScriptableVariantEffect* effects;
		unsigned int unknown38Count;
		char unknown34[4];
		unsigned long long* unknown38;
		unsigned long long* unknown40;
		unsigned int modelCount;
		char unknown4C[4];
		unsigned long long* modelHashes;
		XModel** models;
	}; assert_sizeof(ScriptableVariant, 0x60);

	struct TrZoneClientTriggers
	{
		ClientMapTriggers trigger;
		unsigned int triggerStringLength;
		char* triggerString;
		short* visionSetTriggers;
		unsigned short* triggerType;
		vec3_t* origins;
		float* scriptDelay;
		float* priority;
		unsigned char* unknown68;
		short* audioTriggers;
		unsigned int* unknown78;
		short* blendLookup;
		short* npcTriggers;
		SndBankTransient** detailSoundBank;
		CTAudRvbPanInfo* audioRvbPanInfo;
		unsigned int unknownA8Count;
		unsigned long long* unknownA8;
		short* unknownB0;
		unsigned int unknownC0Count;
		char* unknownC0;
		unsigned int unknownD0Count;
		vec3_t* unknownD0;
		short* parent;
		ClientEntityLinkToDef** linkTo;
		SpatialPartition_Tree* spatialTree;
		unsigned short* unknownF0;
	}; assert_sizeof(TrZoneClientTriggers, 0xF8);

	struct MapEntsTrZone
	{
		XHash name;
		char unknown8[8];
		TrZoneClientTriggers clientTrigger;
		char unknown108[8];
	}; assert_sizeof(MapEntsTrZone, 0x110);

	struct XAssetList
	{
		ScriptStringList stringList;
		unsigned int assetCount;
		unsigned int assetReadPos;
		XAsset* assets;
	}; assert_sizeof(XAssetList, 0x20);
}
