#pragma once

namespace zonetool::sat
{
	typedef float vec_t;
	typedef vec_t vec2_t[2];
	typedef vec_t vec3_t[3];
	typedef vec_t vec4_t[4];

	typedef std::int32_t scr_string_t;

	struct LensFlare;

	struct XBoneSet;

	struct LightState;

	struct PbgEffects;

	struct StreamTreeAsset;

	struct ComLightMovieCurves;

	struct Movie;

	struct BloodTrailDecalDescription;

	struct FootstepDecalDescription;

	struct FxGlassPieceDef;

	struct IndoorExclusionTile;

	struct ImpactFxTable;
	struct VehicleTrick;
	struct PBGPostFxBundleNvt;
	struct ImpulseMotion;

	struct BulletPenetrationSet;

	struct MaterialFloatTable;

	struct SightConfigEntry;

	struct AIObstacle;

	struct FoliageImpactFxTable;

	struct WeatherPrecipitationSfxPackage;

	struct TurretShootStyle;

	struct VehLeanOutAnimCurveSet;

	struct VehicleBlueprint;

	struct XModelAlias;

	struct DismembermentType;

	struct WeatherLayerMask;

	struct Operator;

	struct ObjectStoreDDLConfig;

	struct MapTable;

	struct GameTypeTable;

	struct CodcasterTeamCustomization;

	struct PlayerSpawnSettings;

	struct FastFileModule;

	struct WeaponWearable;

	struct WeatherLayer;

	struct WeatherSettings;

	struct WeaponSndReflectionZone;

	struct BulletCrackSfx;

	struct WhizbySfx;

	struct XHash
	{
		std::uint64_t value;
	};

	enum zone_section_tag : std::uint32_t
	{
		ZONE_SECTION_BUILD = 0xFD3D473D,
		ZONE_SECTION_KEY_CAPACITY = 0x671833C0,
		ZONE_SECTION_SCRIPT_STRING_CAPACITY = 0x6A1A96E4,
		ZONE_SECTION_ASSET_TABLE = 0x7337DACF,
	};

	enum asset_table_field
	{
		ASSET_TABLE_ASSETS = 0,

		ASSET_TABLE_NAME_HASH = 0,
		ASSET_TABLE_TYPE_HASH = 1,
		ASSET_TABLE_STREAM_SIZE = 2,
		ASSET_TABLE_HAS_HEAP = 3,
		ASSET_TABLE_HEAP = 5,

		ASSET_TABLE_HEAP_SIZE = 0,
		ASSET_TABLE_HEAP_ALIGNMENT = 5,
	};

	struct asset_table_entry
	{
		std::uint64_t name_hash;
		std::uint32_t type_hash;
		std::uint32_t stream_size;
		bool has_heap;
		std::uint32_t heap_size;
		std::uint32_t heap_alignment;
	};

	struct shared_heap_totals
	{
		std::uint32_t count;
		std::uint32_t size;
	};

	enum keyed_pointer_bits : std::uint64_t
	{
		KEYED_POINTER_KEY = 0x0FFFFFFFFFFFFFFF,
		KEYED_POINTER_INLINE = 1ull << 60,
		KEYED_POINTER_NO_KEY = 1ull << 61,
		KEYED_POINTER_NOT_TRACKED = 1ull << 62,
		KEYED_POINTER_SHARED = 1ull << 63,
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
		ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET = 0,
		ASSET_TYPE_PHYSICS_VFX_EVENT_ASSET = 1,
		ASSET_TYPE_PHYSICSASSET = 2,
		ASSET_TYPE_PHYSICS_FX_PIPELINE = 3,
		ASSET_TYPE_PHYSICS_FX_SHAPE = 4,
		ASSET_TYPE_PHYSICS_DEBUG_DATA = 5,
		ASSET_TYPE_XANIMPARTS = 6,
		ASSET_TYPE_XMODEL_SURFS = 7,
		ASSET_TYPE_XMODEL = 8,
		ASSET_TYPE_MAYHEM = 9,
		ASSET_TYPE_MATERIAL = 10,
		ASSET_TYPE_COMPUTESHADER = 11,
		ASSET_TYPE_LIBSHADER = 12,
		ASSET_TYPE_TECHNIQUE_SET = 13,
		ASSET_TYPE_IMAGE = 14,
		ASSET_TYPE_SOUNDGLOBALVOLMOD = 15,
		ASSET_TYPE_SOUNDGLOBALENTCHANNEL = 16,
		ASSET_TYPE_SOUNDGLOBALCONTEXT = 17,
		ASSET_TYPE_SOUNDGLOBALWHIZBY = 18,
		ASSET_TYPE_SOUNDGLOBALBULLETCRACK = 19,
		ASSET_TYPE_SOUNDGLOBALOCCLUSION = 20,
		ASSET_TYPE_SOUNDGLOBALSURFACEINFO = 21,
		ASSET_TYPE_SOUNDGLOBALCURVE = 22,
		ASSET_TYPE_SOUNDGLOBALDOPPLER = 23,
		ASSET_TYPE_SOUNDGLOBALNAMETABLE = 24,
		ASSET_TYPE_SOUNDGLOBALWEAPONREFLECT = 25,
		ASSET_TYPE_SOUND_BANK = 26,
		ASSET_TYPE_SOUND_BANK_TRANSIENT = 27,
		ASSET_TYPE_CLIPMAP = 28,
		ASSET_TYPE_COMWORLD = 29,
		ASSET_TYPE_WORLD_EVENT_DATA = 30,
		ASSET_TYPE_GLASSWORLD = 31,
		ASSET_TYPE_PATHDATA = 32,
		ASSET_TYPE_NAVMESH = 33,
		ASSET_TYPE_TACGRAPH = 34,
		ASSET_TYPE_MAP_GAME_OBJECTS = 35,
		ASSET_TYPE_MAP_FX_OBJECTS = 36,
		ASSET_TYPE_MAP_ENTS = 37,
		ASSET_TYPE_MAP_ENTS_TRZONE = 38,
		ASSET_TYPE_FXWORLD = 39,
		ASSET_TYPE_GFXWORLD = 40,
		ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE = 41,
		ASSET_TYPE_IESPROFILE = 42,
		ASSET_TYPE_LIGHT_DEF = 43,
		ASSET_TYPE_GRADING_CLUT = 44,
		ASSET_TYPE_FOG_SPLINE = 45,
		ASSET_TYPE_PBGBLOOM = 46,
		ASSET_TYPE_PBGCURVE = 47,
		ASSET_TYPE_PBGCOLOR = 48,
		ASSET_TYPE_PBGEFFECTS = 49,
		ASSET_TYPE_ATMOSPHERICFOG = 50,
		ASSET_TYPE_VOLUMETRICFOG = 51,
		ASSET_TYPE_PBGPOSTFXBUNDLE = 52,
		ASSET_TYPE_PBGPOSTFXBUNDLENVT = 53,
		ASSET_TYPE_GESTURE = 54,
		ASSET_TYPE_LOCALIZE_ENTRY = 55,
		ASSET_TYPE_ATTACHMENT = 56,
		ASSET_TYPE_WEAPON = 57,
		ASSET_TYPE_VFX = 58,
		ASSET_TYPE_SURFACE_FX = 59,
		ASSET_TYPE_AITYPE = 60,
		ASSET_TYPE_CHARACTER = 61,
		ASSET_TYPE_XMODELALIAS = 62,
		ASSET_TYPE_RAWFILE = 63,
		ASSET_TYPE_GSCOBJ = 64,
		ASSET_TYPE_GSCGDB = 65,
		ASSET_TYPE_STRINGTABLE = 66,
		ASSET_TYPE_DDL = 67,
		ASSET_TYPE_TRACER = 68,
		ASSET_TYPE_VEHICLE = 69,
		ASSET_TYPE_NET_CONST_STRINGS = 70,
		ASSET_TYPE_LUA_FILE = 71,
		ASSET_TYPE_LUADEBUGFILE = 72,
		ASSET_TYPE_SCRIPTABLE = 73,
		ASSET_TYPE_VECTORFIELD = 74,
		ASSET_TYPE_PARTICLE_SIM_ANIMATION = 75,
		ASSET_TYPE_STREAMING_INFO = 76,
		ASSET_TYPE_LASER = 77,
		ASSET_TYPE_GAMEPROPS = 78,
		ASSET_TYPE_MATERIALSTANDARD = 79,
		ASSET_TYPE_TTF = 80,
		ASSET_TYPE_SUIT = 81,
		ASSET_TYPE_SUITANIMPACKAGE = 82,
		ASSET_TYPE_CAMERA = 83,
		ASSET_TYPE_HUDOUTLINE = 84,
		ASSET_TYPE_RUMBLE = 85,
		ASSET_TYPE_RUMBLE_GRAPH = 86,
		ASSET_TYPE_ANIM_PACKAGE = 87,
		ASSET_TYPE_SFX_PACKAGE = 88,
		ASSET_TYPE_VFX_PACKAGE = 89,
		ASSET_TYPE_FOOTSTEP_VFX = 90,
		ASSET_TYPE_BEHAVIOR_TREE = 91,
		ASSET_TYPE_BEHAVIORSEQUENCER = 92,
		ASSET_TYPE_SIGHTCONFIG = 93,
		ASSET_TYPE_SIGHTCONFIGTEMPLATE = 94,
		ASSET_TYPE_AI_ASM = 95,
		ASSET_TYPE_XANIM_PROCEDURALBONES = 96,
		ASSET_TYPE_XANIM_DYNAMICBONES = 97,
		ASSET_TYPE_RETICLE = 98,
		ASSET_TYPE_XANIMCURVE = 99,
		ASSET_TYPE_COVER_SELECTOR = 100,
		ASSET_TYPE_BATTLECHATTERTREE = 101,
		ASSET_TYPE_BATTLECHATTEREVENT = 102,
		ASSET_TYPE_ENEMY_SELECTOR = 103,
		ASSET_TYPE_CLIENT_CHARACTER = 104,
		ASSET_TYPE_CLOTH_ASSET = 105,
		ASSET_TYPE_CINEMATIC_MOTION = 106,
		ASSET_TYPE_ACCESSORY = 107,
		ASSET_TYPE_LOC_DMG_TABLE = 108,
		ASSET_TYPE_BULLET_PENETRATION = 109,
		ASSET_TYPE_SCRIPT_BUNDLE = 110,
		ASSET_TYPE_BLEND_SPACE_2D = 111,
		ASSET_TYPE_XCAM = 112,
		ASSET_TYPE_CAMO = 113,
		ASSET_TYPE_XCOMPOSITEMODEL = 114,
		ASSET_TYPE_XMODEL_DETAIL_COLLISION = 115,
		ASSET_TYPE_KEY_VALUE_PAIRS = 116,
		ASSET_TYPE_ST_TERRAIN = 117,
		ASSET_TYPE_VHMDATA = 118,
		ASSET_TYPE_VTMDATA = 119,
		ASSET_TYPE_COLLISION_TILE = 120,
		ASSET_TYPE_EXECUTION = 121,
		ASSET_TYPE_CARRY_OBJECT = 122,
		ASSET_TYPE_SOUND_BANK_LIST = 123,
		ASSET_TYPE_WEAPONACCURACY = 124,
		ASSET_TYPE_DECAL_VOLUME_MATERIAL = 125,
		ASSET_TYPE_DECAL_VOLUME_MASK = 126,
		ASSET_TYPE_DYN_ENTITY_LIST = 127,
		ASSET_TYPE_FXWORLD_TRANSIENT_ZONE = 128,
		ASSET_TYPE_VOLUMETRICHEIGHTMAP = 129,
		ASSET_TYPE_DLOG_SCHEMA = 130,
		ASSET_TYPE_EDGE_LIST = 131,
		ASSET_TYPE_STANDALONEUMBRATOME = 132,
		ASSET_TYPE_XBONESET = 133,
		ASSET_TYPE_RAGDOLLASSET = 134,
		ASSET_TYPE_PHYSICSBONEGRAPH = 135,
		ASSET_TYPE_CURVE = 136,
		ASSET_TYPE_SKELETONCONSTRAINTS = 137,
		ASSET_TYPE_TRIGGEREFFECT = 138,
		ASSET_TYPE_WEAPONTRIGGER = 139,
		ASSET_TYPE_VOLUMETRICCLOUD = 140,
		ASSET_TYPE_CODCASTERDATA = 141,
		ASSET_TYPE_WATERSYSTEM = 142,
		ASSET_TYPE_WATERBUOYANCY = 143,
		ASSET_TYPE_KEYBINDS = 144,
		ASSET_TYPE_CALLOUTMARKERPING = 145,
		ASSET_TYPE_LIGHTSTATE = 146,
		ASSET_TYPE_RADIANTTELEMETRY = 147,
		ASSET_TYPE_AIMARKUP = 148,
		ASSET_TYPE_AIMARKUP_GENERATED = 149,
		ASSET_TYPE_SCENARIO = 150,
		ASSET_TYPE_AI_INTERACTION = 151,
		ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT = 152,
		ASSET_TYPE_WATERVIS = 153,
		ASSET_TYPE_GAMETYPE = 154,
		ASSET_TYPE_GAMETYPETABLE = 155,
		ASSET_TYPE_SNDMODIFIER = 156,
		ASSET_TYPE_WEAPONBLUEPRINT = 157,
		ASSET_TYPE_ATTACHMENTBLUEPRINT = 158,
		ASSET_TYPE_MOVINGPLATFORM = 159,
		ASSET_TYPE_HWCONFIG = 160,
		ASSET_TYPE_TIMELAPSESKY = 161,
		ASSET_TYPE_HWCONFIGURATORINFO = 162,
		ASSET_TYPE_OBJECTIVEDATA = 163,
		ASSET_TYPE_FONT = 164,
		ASSET_TYPE_MOTIONMATCHINGFEATURES = 165,
		ASSET_TYPE_MOTIONMATCHINGSET = 166,
		ASSET_TYPE_GAMETYPESTATDATA = 167,
		ASSET_TYPE_FONTICON = 168,
		ASSET_TYPE_CALLOUTMARKERPINGWHEEL = 169,
		ASSET_TYPE_ZIVART = 170,
		ASSET_TYPE_MOVIE = 171,
		ASSET_TYPE_MAPINFO = 172,
		ASSET_TYPE_MAPTABLE = 173,
		ASSET_TYPE_ACHIEVEMENT = 174,
		ASSET_TYPE_ACHIEVEMENTLIST = 175,
		ASSET_TYPE_MATERIALDEBUGDATA = 176,
		ASSET_TYPE_SCRIPTABLEVARIANT = 177,
		ASSET_TYPE_LEAGUEPLAYSEASONS = 178,
		ASSET_TYPE_SETTINGCONTEXT = 179,
		ASSET_TYPE_AI_EVENTLIST = 180,
		ASSET_TYPE_SOUNDEVENT = 181,
		ASSET_TYPE_CALLOUTMARKERPINGMETADATA = 182,
		ASSET_TYPE_PROJECT = 183,
		ASSET_TYPE_PROJECTTABLE = 184,
		ASSET_TYPE_GAMEMODE = 185,
		ASSET_TYPE_SNDASSET = 186,
		ASSET_TYPE_GFXUMBRATOME = 187,
		ASSET_TYPE_AUDIOVISUALIZER = 188,
		ASSET_TYPE_MATERIALANIMATIONPARAMS = 189,
		ASSET_TYPE_NAMEPLATESETTINGS = 190,
		ASSET_TYPE_REACTIVEAUDIOPARAMS = 191,
		ASSET_TYPE_REACTIVEVFXPACKAGE = 192,
		ASSET_TYPE_MATERIALSFXTABLE = 193,
		ASSET_TYPE_FOOTSTEPSFXTABLE = 194,
		ASSET_TYPE_REACTIVESTAGESET = 195,
		ASSET_TYPE_IMPACTSFXTABLE = 196,
		ASSET_TYPE_AIIMPACTVFXTABLE = 197,
		ASSET_TYPE_TYPEINFO = 198,
		ASSET_TYPE_HANDPLANTSFXTABLE = 199,
		ASSET_TYPE_SNDTABLE = 200,
		ASSET_TYPE_EQUIPMENTSFX = 201,
		ASSET_TYPE_SOUNDSUBMIX = 202,
		ASSET_TYPE_STORAGEFILE = 203,
		ASSET_TYPE_ECSASSET = 204,
		ASSET_TYPE_TRACKERFOOTSTEPFX = 205,
		ASSET_TYPE_PLAYERSPAWNINFLUENCER = 206,
		ASSET_TYPE_SOUNDSPEAKERMAP = 207,
		ASSET_TYPE_REVERBPRESET = 208,
		ASSET_TYPE_AISHOOTSTYLESLIST = 209,
		ASSET_TYPE_OPERATORLIST = 210,
		ASSET_TYPE_OPERATOR = 211,
		ASSET_TYPE_OPERATORSKIN = 212,
		ASSET_TYPE_DISMEMBERMENT = 213,
		ASSET_TYPE_CONVERSATION = 214,
		ASSET_TYPE_XANIMNODE = 215,
		ASSET_TYPE_SNDCURVE = 216,
		ASSET_TYPE_TTLOS = 217,
		ASSET_TYPE_MATERIALTINTANIMATIONPARAMS = 218,
		ASSET_TYPE_MATERIALUVANIMATIONPARAMS = 219,
		ASSET_TYPE_MATERIALCAMOANIMATIONPARAMS = 220,
		ASSET_TYPE_MATERIALANIMATION = 221,
		ASSET_TYPE_IMPACTFXTABLE = 222,
		ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE = 223,
		ASSET_TYPE_REACTIVEOPERATOR = 224,
		ASSET_TYPE_VEHICLETRICK = 225,
		ASSET_TYPE_REACTIVEAUDIOPACKAGE = 226,
		ASSET_TYPE_AMBIENTSFXPACKAGE = 227,
		ASSET_TYPE_OBJECTSTOREPROJECT = 228,
		ASSET_TYPE_OBJECTSTOREGAMEMODE = 229,
		ASSET_TYPE_PROCEDURALBONELODSETTINGS = 230,
		ASSET_TYPE_GENERICBLUEPRINT = 231,
		ASSET_TYPE_HWCONFIGTIEREDGROUP = 232,
		ASSET_TYPE_SOUNDCONE = 233,
		ASSET_TYPE_SNDMASTERPRESET = 234,
		ASSET_TYPE_SNDFILTER = 235,
		ASSET_TYPE_SNDFUTZ = 236,
		ASSET_TYPE_XANIMTREE = 237,
		ASSET_TYPE_SOCIALPLAYERPROFILE = 238,
		ASSET_TYPE_LOCALIZEASSETENTRYDEV = 239,
		ASSET_TYPE_MLDEFORMER = 240,
		ASSET_TYPE_MLDEFORMERBINDING = 241,
		ASSET_TYPE_XANIMPARAMMODIFIER = 242,
		ASSET_TYPE_AISPLINE = 243,
		ASSET_TYPE_EMOTE = 244,
		ASSET_TYPE_EMOTETRANSIENT = 245,
		ASSET_TYPE_WORLDMODELATTACHMENT = 246,
		ASSET_TYPE_MATERIALFLIPBOOKPARAMS = 247,
		ASSET_TYPE_MATERIALUVDISTORTIONPARAMS = 248,
		ASSET_TYPE_CHROMA = 249,
		ASSET_TYPE_VEHICLETUNABLES = 250,
		ASSET_TYPE_SNDWEAPONREFLECTIONDELTATWEAKS = 251,
		ASSET_TYPE_SNDADSR = 252,
		ASSET_TYPE_SNDBREATHSTATE = 253,
		ASSET_TYPE_VEHICLEBLUEPRINT = 254,
		ASSET_TYPE_CHARCOLLBOUNDS = 255,
		ASSET_TYPE_WEATHER = 256,
		ASSET_TYPE_WEATHERSTATE = 257,
		ASSET_TYPE_WEATHERMAP = 258,
		ASSET_TYPE_WEATHERTILE = 259,
		ASSET_TYPE_SNDTIMESCALE = 260,
		ASSET_TYPE_SNDREVERB = 261,
		ASSET_TYPE_AIOBSTACLE = 262,
		ASSET_TYPE_SPRAY = 263,
		ASSET_TYPE_SNDOCCLUSION = 264,
		ASSET_TYPE_SNDADSRZONE = 265,
		ASSET_TYPE_XANIMSET = 266,
		ASSET_TYPE_XANIMSETSTATE = 267,
		ASSET_TYPE_XANIMSETALIAS = 268,
		ASSET_TYPE_XANIMSETPARAMETERS = 269,
		ASSET_TYPE_GROUNDDEFORMATIONVIS = 270,
		ASSET_TYPE_AIBCSOUNDALIASTABLE = 271,
		ASSET_TYPE_AIROUTINE = 272,
		ASSET_TYPE_AIACTIONSETTINGS = 273,
		ASSET_TYPE_SNDACOUSTICS = 274,
		ASSET_TYPE_SCRIPTBRUSHMODEL = 275,
		ASSET_TYPE_WEATHERSURFACETYPEMAPPING = 276,
		ASSET_TYPE_COMPASSDATA = 277,
		ASSET_TYPE_SHOCKWAVE = 278,
		ASSET_TYPE_BONETOGGLEPARAMS = 279,
		ASSET_TYPE_PLAYERLOOKATPROFILE = 280,
		ASSET_TYPE_WEATHERENVIRONMENTSFXPACKAGE = 281,
		ASSET_TYPE_AI_TOKEN_COLLECTIONS = 282,
		ASSET_TYPE_AI_TOKEN_DEFINITIONS = 283,
		ASSET_TYPE_AI_TOKEN_STEALING_DEFINITIONS = 284,
		ASSET_TYPE_AI_TOKEN_TYPES = 285,
		ASSET_TYPE_POSEMATCHINGTRANSITIONSET = 286,
		ASSET_TYPE_POSEMATCHINGASMCONFIG = 287,
		ASSET_TYPE_DEPLOYABLEWEAPONCONFIG = 288,
		ASSET_TYPE_AIANIMSETTINGS = 289,
		ASSET_TYPE_PARACHUTEDATA = 290,
		ASSET_TYPE_DOWNLOADGROUPSET = 291,
		ASSET_TYPE_SNDAMBIENT = 292,
		ASSET_TYPE_SNDAMBIENTELEMENT = 293,
		ASSET_TYPE_SNDFULLOCCLUSION = 294,
		ASSET_TYPE_WEATHERIMPACTSFXTABLE = 295,
		ASSET_TYPE_INDEXEDLISTTYPE = 296,
		ASSET_TYPE_FOOTSTEPSFXOVERRIDE = 297,
		ASSET_TYPE_VOLUMETRICSMOKESETTINGS = 298,
		ASSET_TYPE_TIMELINE = 299,
		ASSET_TYPE_RADAR = 300,
		ASSET_TYPE_IKPARAMETERS = 301,
		ASSET_TYPE_INDOOREXCLUSIONTILE = 302,
		ASSET_TYPE_CONTRAILDATA = 303,
		ASSET_TYPE_VEHLEANOUTANIMCURVESET = 304,
		ASSET_TYPE_VISIONSET = 305,
		ASSET_TYPE_OBJECTSTORETITLEIDGROUP = 306,
		ASSET_TYPE_SNDZONEWEATHER = 307,
		ASSET_TYPE_WEATHERPRECIPITATIONSFXPACKAGE = 308,
		ASSET_TYPE_GOBO = 309,
		ASSET_TYPE_FOOTSTEPSURFACETABLE = 310,
		ASSET_TYPE_WEATHERDISTANTSFXPACKAGE = 311,
		ASSET_TYPE_HYPERPOSE = 312,
		ASSET_TYPE_IKTARGET = 313,
		ASSET_TYPE_SNDMUSICSET = 314,
		ASSET_TYPE_PHYSICSMATERIALLIBRARY = 315,
		ASSET_TYPE_PHYSICSBODYQUALITYLIBRARY = 316,
		ASSET_TYPE_PHYSICSMOTIONPROPERTIESLIBRARY = 317,
		ASSET_TYPE_IMPULSEMOTION = 318,
		ASSET_TYPE_WEATHERWIND = 319,
		ASSET_TYPE_BESTPLAYCAM = 320,
		ASSET_TYPE_AIDEBUGDATA = 321,
		ASSET_TYPE_BONEFOLLOWERMAPPINGGRAPH = 322,
		ASSET_TYPE_SOUNDBANKPACKAGE = 323,
		ASSET_TYPE_PERLINNOISE = 324,
		ASSET_TYPE_BOTBTCONSTANTS = 325,
		ASSET_TYPE_DISMEMBERMENTTYPE = 326,
		ASSET_TYPE_DEATHEFFECT = 327,
		ASSET_TYPE_WEATHERSOUNDTHRESHOLDS = 328,
		ASSET_TYPE_SNDOCCLUSIONSETTING = 329,
		ASSET_TYPE_WEAPONSNDREFLECTIONZONE = 330,
		ASSET_TYPE_WEAPONSNDREFLECTIONS = 331,
		ASSET_TYPE_OBJECTSTOREDDLCONFIG = 332,
		ASSET_TYPE_OBJECTSTOREDDLCONFIGGROUP = 333,
		ASSET_TYPE_GRAPPLEWEAPONTUNABLES = 334,
		ASSET_TYPE_UNLOCKFEEDCONFIG = 335,
		ASSET_TYPE_CINEMATICSCENE = 336,
		ASSET_TYPE_CUSTOMDAMAGEPATTERN = 337,
		ASSET_TYPE_OBJECTIVE = 338,
		ASSET_TYPE_CODCASTERTEAMCUSTOMIZATION = 339,
		ASSET_TYPE_HYPERPOSEASMASSET = 340,
		ASSET_TYPE_WEAPONTUNABLES = 341,
		ASSET_TYPE_BULLETPENETRATIONSET = 342,
		ASSET_TYPE_LENSFLARE = 343,
		ASSET_TYPE_MLMODEL = 344,
		ASSET_TYPE_ASSETSTREAMCOLLECTION = 345,
		ASSET_TYPE_SNDVOLMOD = 346,
		ASSET_TYPE_IMPORTSETTINGCONFIG = 347,
		ASSET_TYPE_OMNVAR = 348,
		ASSET_TYPE_WHIZBYSFX = 349,
		ASSET_TYPE_SNDCONTEXT = 350,
		ASSET_TYPE_BULLETCRACKSFX = 351,
		ASSET_TYPE_HEATMAPRADAR = 352,
		ASSET_TYPE_UNLOCKFEEDITEM = 353,
		ASSET_TYPE_CODCASTERGAMEPLAYSTAT = 354,
		ASSET_TYPE_SNDCHANNELS = 355,
		ASSET_TYPE_OMNVARLIST = 356,
		ASSET_TYPE_MATERIALFLOATTABLE = 357,
		ASSET_TYPE_HYPERPOSEGAMEFEATURES = 358,
		ASSET_TYPE_XANIMPAYLOAD = 359,
		ASSET_TYPE_GRENADEUTILITYSPEC = 360,
		ASSET_TYPE_SPATIALCINEMATICS = 361,
		ASSET_TYPE_FOOTSTEPDECALDESCRIPTION = 362,
		ASSET_TYPE_VEHICLEREVSFX = 363,
		ASSET_TYPE_FOLIAGESFXTABLE = 364,
		ASSET_TYPE_FOLIAGEVFXTABLE = 365,
		ASSET_TYPE_TURRETSHOOTSTYLE = 366,
		ASSET_TYPE_FOLIAGEIMPACTFXTABLE = 367,
		ASSET_TYPE_BUILDDIGEST = 368,
		ASSET_TYPE_STREAMTREEASSET = 369,
		ASSET_TYPE_PERK = 370,
		ASSET_TYPE_GUNNYARCHETYPE = 371,
		ASSET_TYPE_WEATHERLAYER = 372,
		ASSET_TYPE_BLOODTRAILDECALDESCRIPTION = 373,
		ASSET_TYPE_PATHDATATOOLS = 374,
		ASSET_TYPE_WEATHERLAYERMASK = 375,
		ASSET_TYPE_GAMEMODEINIT = 376,
		ASSET_TYPE_PROJECTINIT = 377,
		ASSET_TYPE_FASTFILEMODULE = 378,
		ASSET_TYPE_HWCONFIGGROUP = 379,
		ASSET_TYPE_GLASSMATERIALSETTINGS = 380,
		ASSET_TYPE_SOCULLINGOCCLUSION = 381,
		ASSET_TYPE_GPUDATABUFFER = 382,
		ASSET_TYPE_VISUALSCRIPT = 383,
		ASSET_TYPE_GAMEMODEFEATUREFLAGS = 384,
		ASSET_TYPE_GAMEMODESCENARIO = 385,
		ASSET_TYPE_WEAPONARCHETYPE = 386,
		ASSET_TYPE_NOTIFGROUP = 387,
		ASSET_TYPE_OPERATORVOICEPACKAGE = 388,
		ASSET_TYPE_RGBLOGITECHPROFILE = 389,
		ASSET_TYPE_VIRTUALCUTOUTMAP = 390,
		ASSET_TYPE_INDEXEDLISTTYPEDEV = 391,
		ASSET_TYPE_WEATHERSETTINGS = 392,
		ASSET_TYPE_SNDBREATHSETTINGS = 393,
		ASSET_TYPE_SERVERCULLING = 394,
		ASSET_TYPE_HWCONFIGREGISTRY = 395,
		ASSET_TYPE_XLENS = 396,
		ASSET_TYPE_SNDHDRSETTINGS = 397,
		ASSET_TYPE_SNDHDRLOUDNESS = 398,
		ASSET_TYPE_WEAPONWEARABLE = 399,
		ASSET_TYPE_OPERATORBONESYNC = 400,
		ASSET_TYPE_METABONELIST = 401,
		ASSET_TYPE_SNDTAGMANAGER = 402,
		ASSET_TYPE_PLAYERSPAWNSETTINGS = 403,
		ASSET_TYPE_SHOCK = 404,
		ASSET_TYPE_SPIKEPROFILERCONFIG = 405,
		ASSET_TYPE_SPIKEPROFILERSETTINGS = 406,
		ASSET_TYPE_COUNT = 407,
	};

	enum ScriptBundleValueType : std::uint8_t
	{
		SCRIPT_BUNDLE_VALUE_STRING = 5,
		SCRIPT_BUNDLE_VALUE_OBJECT = 6,
		SCRIPT_BUNDLE_VALUE_ARRAY = 7,
		SCRIPT_BUNDLE_VALUE_UNKNOWN8 = 8,
		SCRIPT_BUNDLE_VALUE_UNKNOWN9 = 9,
		SCRIPT_BUNDLE_VALUE_UNKNOWN10 = 10,
		SCRIPT_BUNDLE_VALUE_UNKNOWN18 = 18,
	};

	struct ScriptBundleString
	{
		const char* value;
		char unknown8[8];
	}; assert_sizeof(ScriptBundleString, 0x10);

	struct ScriptBundleData;
	struct ScriptBundleUnknown8;

	struct ScriptBundleUnknown9
	{
		ScriptBundleString* string;
		char unknown8[0x10];
	}; assert_sizeof(ScriptBundleUnknown9, 0x18);

	struct ScriptBundleUnknown10
	{
		ScriptBundleString* string;
		char unknown8[8];
	}; assert_sizeof(ScriptBundleUnknown10, 0x10);

	union ScriptBundleValueData
	{
		ScriptBundleString* string;
		ScriptBundleData* object;
		ScriptBundleUnknown8* unknown8;
		ScriptBundleUnknown9* unknown9;
		ScriptBundleUnknown10* unknown10;
		char raw[8];
	};

	struct ScriptBundleValue
	{
		ScriptBundleValueType type;
		char unknown1[7];
		ScriptBundleValueData data;
	}; assert_sizeof(ScriptBundleValue, 0x10);

	struct ScriptBundleUnknown8Entry
	{
		unsigned int* unknown0;
		ScriptBundleValue* values;
		std::uint64_t* keys;
		unsigned int unknown0Count;
		unsigned int valueCount;
		unsigned int keyCount;
		unsigned int unknown24;
		ScriptBundleValue value;
	}; assert_sizeof(ScriptBundleUnknown8Entry, 0x38);

	struct ScriptBundleUnknown8Group
	{
		char unknown0[8];
		ScriptBundleUnknown8Entry* entries;
		unsigned int entryCount;
		unsigned int unknown14;
	}; assert_sizeof(ScriptBundleUnknown8Group, 0x18);

	struct ScriptBundleUnknown8
	{
		ScriptBundleValueType type;
		ScriptBundleValueData* values;
		ScriptBundleUnknown8Group* groups;
		unsigned int valueCount;
		unsigned int groupCount;
	}; assert_sizeof(ScriptBundleUnknown8, 0x20);

	struct ScriptBundleData
	{
		std::uint64_t* keys;
		std::uint64_t* unknown8;
		ScriptBundleValue* values;
		unsigned int count;
		unsigned int unknown1C;
	}; assert_sizeof(ScriptBundleData, 0x20);

	struct ScriptBundle
	{
		XHash name;
		char unknown8[8];
		ScriptBundleData data;
	}; assert_sizeof(ScriptBundle, 0x30);

	struct Character;

	struct Character;
	struct ParticleSystemDef;
	struct GfxImage;

	struct AITypeCharacterList
	{
		Character** characters;
		unsigned int* unknown8;
		char unknown10[4];
		int count;
		char unknown18[8];
	}; assert_sizeof(AITypeCharacterList, 0x20);

	struct AITypeScriptStringList
	{
		char unknown0[0x8];
		scr_string_t* strings;
		scr_string_t name;
		int count;
		char unknown18[0x8];
	}; assert_sizeof(AITypeScriptStringList, 0x20);

	struct AIType
	{
		XHash name;
		char unknown8[0x38];
		void* footstepSfxTable;
		void* foliageImpactFxTable;
		void* handplantSfxTable;
		void* impactVfxTable;
		ParticleSystemDef* unknown60;
		ParticleSystemDef* unknown68;
		void* dismemberment;
		const char* unknown78;
		void* weaponAccuracy;
		AITypeCharacterList* characterLists;
		std::uint64_t* unknown90;
		AITypeScriptStringList* scriptStringLists;
		void* scriptBundle;
		void* calloutMarkerPing;
		ScriptBundleData bundleData;
		AITypeCharacterList characterList;
		char unknownF0[0x10];
		scr_string_t unknown100;
		char unknown104[0x3C];
		int characterListCount;
		int unknown90Count;
		int scriptStringListCount;
		char unknown14C[0x1C];
		GfxImage* unknown168;
		GfxImage* unknown170;
	}; assert_sizeof(AIType, 0x178); assert_offsetof(AIType, bundleData, 0xB0); assert_offsetof(AIType, characterListCount, 0x140);

	struct RawFile
	{
		XHash name;
		unsigned int extensionHash;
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
		NETCONSTSTRINGTYPE_NMS = 0x11,
		NETCONSTSTRINGTYPE_LUI = 0x12,
		NETCONSTSTRINGTYPE_SUIT = 0x13,
		NETCONSTSTRINGTYPE_CAMERA = 0x14,
		NETCONSTSTRINGTYPE_HUDOUTLINE = 0x15,
		NETCONSTSTRINGTYPE_GESTURE = 0x16,
		NETCONSTSTRINGTYPE_PFB = 0x17,
		NETCONSTSTRINGTYPE_PNV = 0x18,
		NETCONSTSTRINGTYPE_VISIONSET = 0x19,
		NETCONSTSTRINGTYPE_VSF = 0x1A,
		NETCONSTSTRINGTYPE_ATR = 0x1B,
		NETCONSTSTRINGTYPE_CLIENTCHARACTER = 0x1C,
		NETCONSTSTRINGTYPE_XANIMCURVE = 0x1D,
		NETCONSTSTRINGTYPE_CINEMATICMOTION = 0x1E,
		NETCONSTSTRINGTYPE_BLENDSPACE2D = 0x1F,
		NETCONSTSTRINGTYPE_CAMO = 0x20,
		NETCONSTSTRINGTYPE_PLAYERANIMSET = 0x21,
		NETCONSTSTRINGTYPE_AITYPE = 0x22,
		NETCONSTSTRINGTYPE_SCRIPTABLEDEF = 0x23,
		NETCONSTSTRINGTYPE_XCOMPOSITEMODEL = 0x24,
		NETCONSTSTRINGTYPE_EXECUTION = 0x25,
		NETCONSTSTRINGTYPE_EMO = 0x26,
		NETCONSTSTRINGTYPE_CARRYOBJECT = 0x27,
		NETCONSTSTRINGTYPE_STICKER = 0x28,
		NETCONSTSTRINGTYPE_VEHICLE_CAMO = 0x29,
		NETCONSTSTRINGTYPE_QED = 0x2A,
		NETCONSTSTRINGTYPE_XCA = 0x2B,
		NETCONSTSTRINGTYPE_TRE = 0x2C,
		NETCONSTSTRINGTYPE_MOV = 0x2D,
		NETCONSTSTRINGTYPE_SEV = 0x2E,
		NETCONSTSTRINGTYPE_ROP = 0x2F,
		NETCONSTSTRINGTYPE_ECA = 0x30,
		NETCONSTSTRINGTYPE_CNV = 0x31,
		NETCONSTSTRINGTYPE_CHA = 0x32,
		NETCONSTSTRINGTYPE_WMA = 0x33,
		NETCONSTSTRINGTYPE_GBP = 0x34,
		NETCONSTSTRINGTYPE_SPR = 0x35,
		NETCONSTSTRINGTYPE_SKW = 0x36,
		NETCONSTSTRINGTYPE_PLA = 0x37,
		NETCONSTSTRINGTYPE_PAR = 0x38,
		NETCONSTSTRINGTYPE_VSS = 0x39,
		NETCONSTSTRINGTYPE_GWT = 0x3A,
		NETCONSTSTRINGTYPE_CSC = 0x3B,
		NETCONSTSTRINGTYPE_ASC = 0x3C,
		NETCONSTSTRINGTYPE_UNKNOWN61 = 0x3D,
		NETCONSTSTRINGTYPE_UNKNOWN62 = 0x3E,
		NETCONSTSTRINGTYPE_GPR = 0x3F,
		NETCONSTSTRINGTYPE_CMP = 0x40,
		NETCONSTSTRINGTYPE_AID = 0x41,
		NETCONSTSTRINGTYPE_MFX = 0x42,
		NETCONSTSTRINGTYPE_UNKNOWN67 = 0x43,
		NETCONSTSTRINGTYPE_LUE = 0x44,
		NETCONSTSTRINGTYPE_CON = 0x45,
		NETCONSTSTRINGTYPE_ISK = 0x46,
		NETCONSTSTRINGTYPE_UNKNOWN71 = 0x47,
		NETCONSTSTRINGTYPE_UNKNOWN72 = 0x48,
		NETCONSTSTRINGTYPE_SBE = 0x49,
		NETCONSTSTRINGTYPE_SBS = 0x4A,
		NETCONSTSTRINGTYPE_SBK = 0x4B,
		NETCONSTSTRINGTYPE_SBH = 0x4C,
		NETCONSTSTRINGTYPE_SBWC = 0x4D,
		NETCONSTSTRINGTYPE_UNKNOWN78 = 0x4E,
		NETCONSTSTRINGTYPE_HBS = 0x4F,
		NETCONSTSTRINGTYPE_HWC = 0x50,
		NETCONSTSTRINGTYPE_UNKNOWN81 = 0x51,
		NETCONSTSTRINGTYPE_UNKNOWN82 = 0x52,
		NETCONSTSTRINGTYPE_UNKNOWN83 = 0x53,
		NETCONSTSTRINGTYPE_UNKNOWN84 = 0x54,
		NETCONSTSTRINGTYPE_UNKNOWN85 = 0x55,
		NETCONSTSTRINGTYPE_UNKNOWN86 = 0x56,
		NETCONSTSTRINGTYPE_UNKNOWN87 = 0x57,
		NETCONSTSTRINGTYPE_UNKNOWN88 = 0x58,
		NETCONSTSTRINGTYPE_UNKNOWN89 = 0x59,
		NETCONSTSTRINGTYPE_UNKNOWN90 = 0x5A,
		NETCONSTSTRINGTYPE_UNKNOWN91 = 0x5B,
		NETCONSTSTRINGTYPE_UNKNOWN92 = 0x5C,
		NETCONSTSTRINGTYPE_UNKNOWN93 = 0x5D,
		NETCONSTSTRINGTYPE_COUNT = 0x5E,
	};

	enum NetConstStringSource : std::uint8_t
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
		unsigned char listType;
		unsigned short unknownE;
		unsigned int flags;
		unsigned int entryCount;
		std::uint64_t unknown18;
		union
		{
			const char** stringList;
			std::uint64_t* hashList;
		};
	}; assert_sizeof(NetConstStrings, 0x28);
	assert_offsetof(NetConstStrings, listType, 0xD);

	enum KeyValuePairKey : unsigned int
	{
		KVP_XPAK_READ = 0xADDD53F,
		KVP_XPAK_SHARED_READ = 0xEFE024B9,
	};

	struct KeyValuePair
	{
		const char* value;
		std::uint64_t keyHash;
	}; assert_sizeof(KeyValuePair, 0x10);

	struct KeyValuePairs
	{
		XHash name;
		KeyValuePair* keyValuePairs;
		int numVariables;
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

	struct MaterialSfxTableUnknown210
	{
		XHash unknown0[27];
	}; assert_sizeof(MaterialSfxTableUnknown210, 0xD8);

	struct MaterialSfxTable
	{
		XHash name;
		XHash unknown8[65];
		MaterialSfxTableUnknown210* unknown210;
	}; assert_sizeof(MaterialSfxTable, 0x218);

	struct PhysicsSFXEventEntry48
	{
		MaterialSfxTable* materialSfxTable;
		char unknown8[0x40];
	}; assert_sizeof(PhysicsSFXEventEntry48, 0x48);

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

	struct ParticleSystemDef;

	struct FxCombinedDef
	{
		const ParticleSystemDef* particleSystemDef;
	};

	struct PhysicsVFXEventEntry20
	{
		FxCombinedDef effect;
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

	struct PhysicsAssetEffect
	{
		int effectCount;
		FxCombinedDef* effects;
		FxCombinedDef effect10;
		FxCombinedDef effect18;
	}; assert_sizeof(PhysicsAssetEffect, 0x20);

	struct PhysicsAssetShapeData
	{
		unsigned int unknown10Count;
		unsigned int unknown20Count;
		unsigned int unknown28Count;
		char unknownC[4];
		char* unknown10;
		vec3_t* unknown18;
		unsigned int* unknown20;
		vec3_t* unknown28;
	}; assert_sizeof(PhysicsAssetShapeData, 0x30);

	struct XModelAlias
	{
		XHash name;
		std::uint64_t modelCount;
		XHash* models;
	}; assert_sizeof(XModelAlias, 0x18);

	struct IKParameters
	{
		XHash name;
		float unknown8[9];
		char unknown2C[4];
	}; assert_sizeof(IKParameters, 0x30);

	struct PhysicsAsset
	{
		XHash name;
		char* havokData;
		std::uint64_t* unknown10;
		unsigned char* simulationCategories;
		unsigned int* bodyContents;
		PhysicsAssetShapeData* shapeData;
		unsigned int havokDataSize;
		unsigned int numRigidBodies;
		unsigned int unknown10Count;
		char unknown3C[4];
		PhysicsSFXEventAsset** sfxEventAssets;
		PhysicsVFXEventAsset** vfxEventAssets;
		PhysicsSFXEventAsset** sfxEventAssets2;
		PhysicsVFXEventAsset** vfxEventAssets2;
		PhysicsAssetEffect* effects;
		unsigned char numSFXEventAssets;
		unsigned char numVFXEventAssets;
		unsigned char numSFXEventAssets2;
		unsigned char numVFXEventAssets2;
		unsigned int effectCount;
		unsigned int unknown70;
		unsigned char useCategory;
		unsigned char unknown75;
		char unknown76[2];
	}; assert_sizeof(PhysicsAsset, 0x78);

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

	struct ScriptBrushModelDef
	{
		XHash name;
		PhysicsAsset* physicsAsset;
		MapEntsEntityTable entityTable;
		vec3_t midPoint;
		vec3_t halfSize;
		MapEntsGuid guid;
		unsigned int navObstacleIdx;
		unsigned int unknown7C;
	}; assert_sizeof(ScriptBrushModelDef, 0x80);

	struct RagdollAsset
	{
		XHash name;
		float unknown8[0x14];
		unsigned int unknown60Count;
		char unknown5C[4];
		unsigned int (*unknown60)[2];
		unsigned int unknown70Count;
		char unknown6C[4];
		unsigned int (*unknown70)[2];
		PhysicsAsset* unknown78;
		PhysicsAsset* unknown80;
		unsigned char unknown90Count;
		char unknown89[7];
		std::uint64_t* unknown90;
		float unknown98[4];
	}; assert_sizeof(RagdollAsset, 0xA8);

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
		char* havokData;
		char unknown10[0x10];
		MaterialSfxTable* materialSfxTable;
		char unknown28[0x18];
		unsigned int havokDataSize;
		float unknown44[4];
		char unknown54[0x4];
	}; assert_sizeof(PhysicsFXShape, 0x58);
	assert_offsetof(PhysicsFXShape, havokDataSize, 0x40);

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
		scr_string_t value;
		int unknown4;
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

	struct XAnimStream
	{
		char* data;
		unsigned int size;
		unsigned int flags;
		char unknown10[0x8];
	}; assert_sizeof(XAnimStream, 0x18);

	struct XAnimNotify
	{
		scr_string_t name;
		unsigned int paramCount;
		XAnimNotifyParam* params;
	}; assert_sizeof(XAnimNotify, 0x10);

	struct XAnimTypedNotifyParam
	{
		int type;
		char unknown4[0x4];
		scr_string_t value;
		char unknownC[0x4];
	}; assert_sizeof(XAnimTypedNotifyParam, 0x10);

	struct XAnimTypedNotify
	{
		scr_string_t name;
		char unknown4[0xB];
		unsigned char paramCount;
		XAnimTypedNotifyParam* params;
	}; assert_sizeof(XAnimTypedNotify, 0x18);

	struct XAnimUnknown78
	{
		char unknown0[8];
		unsigned int unknown8Count;
		char unknownC[4];
		unsigned int* unknown10;
		std::uint64_t* unknown18;
		vec3_t* unknown20;
		vec3_t* unknown28;
		char unknown30[0x18];
	}; assert_sizeof(XAnimUnknown78, 0x48);

	struct XAnimPayload
	{
		XHash name;
		unsigned int dataCount;
		char unknownC[4];
		unsigned char (*data)[3];
	}; assert_sizeof(XAnimPayload, 0x18);

	struct XAnimStreamHeader
	{
		int offsets[40];
	}; assert_sizeof(XAnimStreamHeader, 0xA0);

	struct XAnimParts
	{
		XHash name;
		char unknown8[0x24];
		unsigned short boneCounts[10];
		unsigned char unknown40;
		unsigned char unknown41[2];
		char unknown43[5];
		scr_string_t* names;
		unsigned short nameCount;
		unsigned char streamCount;
		char unknown53[0x9];
		unsigned char notifyCount;
		char unknown5D[0x3];
		XAnimNotify* notify;
		XAnimStream* streams;
		XAnimPayload* payload;
		XAnimUnknown78* unknown78;
	}; assert_sizeof(XAnimParts, 0x80);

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
		XSURFACE_SHARED_DATA_RESIDENT = 0x80000000,
	};

	union XSurfaceSharedData
	{
		streamer_handle_t streamedDataHandle;
		char* residentData;
	};

	struct XSurfaceSharedResidentInfo
	{
		unsigned int size;
		XSurfaceSharedFlags flags;
	}; assert_sizeof(XSurfaceSharedResidentInfo, 0x8);

	struct XSurfaceShared
	{
		XSurfaceSharedData data;
		union
		{
			std::uint64_t streamKey;
			XSurfaceSharedResidentInfo resident;
		};
		unsigned int dataSize;
		char unknown14[0x4];
	}; assert_sizeof(XSurfaceShared, 0x18);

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
		SURF_FLAG_UNKNOWN400 = 0x400,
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

	struct XSurfaceBlendVert
	{
		unsigned short bone;
		unsigned short weight;
	}; assert_sizeof(XSurfaceBlendVert, 0x4);

	struct XSurfaceTriCluster
	{
		unsigned __int64 mins;
		unsigned __int64 maxs;
		unsigned int triOffset : 24;
		unsigned int lastTri : 8;
		unsigned int vertListOffset : 24;
		unsigned int lastVert : 8;
		unsigned int packedIndexOffset;
		unsigned int indexDeltaBits;
	}; assert_sizeof(XSurfaceTriCluster, 0x20);

	struct XSurfaceSubdivLevelData
	{
		char unknown0[0x20];
		unsigned int facePointBufferSize;
		unsigned int edgePointCount;
		char unknown28[0x10];
		unsigned int vertexPointBufferSize;
		unsigned int unknown3C;
		unsigned int normalBufferSize;
		unsigned int unknown44;
		unsigned int* facePoints;
		unsigned int* edgePoints;
		unsigned int* vertexPoints;
		unsigned int* normals;
		char unknown68[0x10];
	}; assert_sizeof(XSurfaceSubdivLevelData, 0x78);
	assert_offsetof(XSurfaceSubdivLevelData, facePoints, 0x48);

	struct XSurfaceRigidVertList
	{
		unsigned short boneIndexOffset;
		unsigned short unknown2;
		unsigned short vertOffset;
		unsigned short vertCount;
		unsigned short triOffset;
		unsigned short triCount;
		unsigned short triClusterOffset;
		unsigned short triClusterCount;
	}; assert_sizeof(XSurfaceRigidVertList, 0x10);

	struct XSurfaceChildBounds
	{
		unsigned short midPoint[3];
		unsigned short halfSize[3];
	}; assert_sizeof(XSurfaceChildBounds, 0xC);

	struct XSurface
	{
		unsigned short flags;
		unsigned short vertCount;
		unsigned short triCount;
		unsigned short triClusterCount;
		unsigned int packedIndexDataSize;
		unsigned char rigidVertListCount;
		unsigned char subdivLevelCount;
		unsigned short unknownE;
		unsigned int unknown10;
		unsigned int unknownVertCount;
		unsigned int unknownTriCount;
		unsigned int unknownTriClusterCount;
		unsigned int hash;
		unsigned short blendVertCounts[8];
		unsigned int blendVertSize;
		unsigned int unknown38;
		float xyzScale;
		unsigned int sharedXyzDataOffset;
		unsigned int sharedTexCoordDataOffset;
		unsigned int sharedTangentFrameDataOffset;
		unsigned int sharedVertListDataOffset;
		unsigned int sharedTriClusterDataOffset;
		unsigned int sharedPackedIndexDataOffset;
		unsigned int unknown58;
		unsigned int sharedColorDataOffset;
		unsigned int sharedSelfVisibilityDataOffset;
		unsigned int unknown64;
		unsigned int unknown68;
		unsigned int unknown6C;
		unsigned int unknown70;
		unsigned int sharedLmapCoordsDataOffset;
		unsigned int sharedBlendVertsDataOffset;
		unsigned int unknown7C;
		XSurfaceShared* shared;
		XSurfaceShared* sharedLmap;
		XSurfaceRigidVertList* rigidVertLists;
		XSurfaceSubdivLevelData* subdivLevels;
		DObjPartBits partBits;
		Bounds surfBounds;
		XSurfaceChildBounds* childBounds;
		unsigned int unknownE0;
		char unknownE4[0xC];
	}; assert_sizeof(XSurface, 0xF0);

	struct XModelSurfs
	{
		XHash name;
		XSurface* surfs;
		XSurfaceShared* shared;
		XSurfaceShared* sharedLmap;
		unsigned short numsurfs;
		char unknown22[2];
		DObjPartBits partBits;
		char unknown44[4];
	}; assert_sizeof(XModelSurfs, 0x48);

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
		GFX_PF_B8G8R8A8 = 0x8,
		GFX_PF_UNKNOWN9 = 0x9,
		GFX_PF_R8_SNORM = 0xA,
		GFX_PF_R8G8_SNORM = 0xB,
		GFX_PF_R16 = 0xC,
		GFX_PF_R16G16 = 0xD,
		GFX_PF_R16G16B16A16 = 0xE,
		GFX_PF_R16_SNORM = 0xF,
		GFX_PF_R16G16_SNORM = 0x10,
		GFX_PF_R16G16B16A16_SNORM = 0x11,
		GFX_PF_R16F = 0x12,
		GFX_PF_R16G16F = 0x13,
		GFX_PF_R16G16B16A16F = 0x14,
		GFX_PF_R32F = 0x15,
		GFX_PF_R32G32F = 0x16,
		GFX_PF_R32G32B32A32F = 0x17,
		GFX_PF_D16 = 0x18,
		GFX_PF_D32F = 0x19,
		GFX_PF_D32F_S8 = 0x1A,
		GFX_PF_R8_UINT = 0x1B,
		GFX_PF_R16_UINT = 0x1C,
		GFX_PF_R32_UINT = 0x1D,
		GFX_PF_R32G32_UINT = 0x1E,
		GFX_PF_UNKNOWN1F = 0x1F,
		GFX_PF_UNKNOWN20 = 0x20,
		GFX_PF_R32G32B32A32_UINT = 0x21,
		GFX_PF_R10G10B10A2_UINT = 0x22,
		GFX_PF_R5G6B5 = 0x23,
		GFX_PF_R4G4B4A4 = 0x24,
		GFX_PF_R10G10B10A2 = 0x25,
		GFX_PF_UNKNOWN26 = 0x26,
		GFX_PF_R9G9B9E5_SHAREDEXP = 0x27,
		GFX_PF_R11G11B10F = 0x28,
		GFX_PF_BC1 = 0x29,
		GFX_PF_BC1_SRGB = 0x2A,
		GFX_PF_BC2 = 0x2B,
		GFX_PF_BC2_SRGB = 0x2C,
		GFX_PF_BC3 = 0x2D,
		GFX_PF_BC3_SRGB = 0x2E,
		GFX_PF_BC4 = 0x2F,
		GFX_PF_BC5 = 0x30,
		GFX_PF_BC5S = 0x31,
		GFX_PF_BC6H = 0x32,
		GFX_PF_BC6HS = 0x33,
		GFX_PF_BC7 = 0x34,
		GFX_PF_BC7_SRGB = 0x35,
		GFX_PF_R8G8B8A8_SNORM = 0x36,
		GFX_PF_R1 = 0x37,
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
		std::uint64_t unknown30 : 2;
		std::uint64_t pixelSizeDiv16 : 24;
		std::uint64_t unknown56 : 1;
		std::uint64_t levelCount : 4;
		std::uint64_t qualityTiers : 3;
	}; assert_sizeof(GfxImageStreamData, 0x18);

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
		GfxImagePixels pixels;
	}; assert_sizeof(GfxImage, 0x40);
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
		unsigned short alwaysListLength;
		unsigned short unknown16;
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
		char unknown8[4];
	}; assert_sizeof(pathlink_s, 0xC);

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
		scr_string_t interactable;
		int unknown1C;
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
		char dynamic[0x50];
	}; assert_sizeof(pathnode_t, 0xB0);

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
		unsigned short parentIndex;
		pathnode_tree_t* nodeTree;
	}; assert_sizeof(PathDynamicNodeGroup, 0x10);

	struct PathScriptStringPair
	{
		scr_string_t unknown0;
		scr_string_t unknown4;
	}; assert_sizeof(PathScriptStringPair, 0x8);

	struct PathNodeRange
	{
		unsigned int first;
		unsigned int count;
	};

	struct PathNodeList
	{
		unsigned int* nodes;
		unsigned int nodeCount;
		unsigned int unknownC;
	}; assert_sizeof(PathNodeList, 0x10);

	struct PathNodeIndexList
	{
		std::uint64_t unknown0;
		unsigned int* nodes;
		int nodeCount;
		unsigned int unknown14;
	}; assert_sizeof(PathNodeIndexList, 0x18);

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
		PathNodeRange zoneNodes;
		PathScriptStringPair* unknown40;
		unsigned int unknown40Count;
		unsigned int unknown4C;
		PathNodeList* unknown50;
		unsigned int unknown50Count;
		bool unknown5C;
		bool parentIndexResolved;
		unsigned short version;
		pathnode_tree_t* nodeTree;
		pathnode_tree_t* unknown68;
		int dynamicNodeGroupCount;
		unsigned int unknown74;
		PathDynamicNodeGroup* dynamicNodeGroups;
		unsigned int fixedNodeCount;
		unsigned int maxDynamicSpawnedNodeCount;
		unsigned int unknown88;
		unsigned int unknown8C;
		unsigned int* unknown90;
		int unknown90Count;
		unsigned int unknown9C;
		PathNodeIndexList* unknownA0;
		int unknownA0Count;
		unsigned int unknownAC;
	}; assert_sizeof(PathData, 0xB0);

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
		int graphSize;
		nav_space_s* pSpace;
		nav_resource_s* pNext;
		nav_resource_s* pPrev;
		vec3_t localOffsetPos;
		vec4_t localOffsetRot;
		int offsetLayer;
		int buildError;
		unsigned int layerFlags;
		int gridIndex;
		bool bDockable;
		bool bIsVolume;
		char* pGraphBuffer;
		char* pWorkingGraph;
	}; assert_sizeof(nav_resource_s, 0x68);
	assert_offsetof(nav_resource_s, bDockable, 0x54);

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
		unsigned int m_LayerFlags;
		float m_PenaltyMult;
		bool m_bBidirectional;
	}; assert_sizeof(nav_link_creation_data_s, 0x4C);

	struct nav_autogen_link_s
	{
		int m_Layer;
		unsigned int m_UsageFlags;
		nav_link_point_s m_Start;
		nav_link_point_s m_End;
	}; assert_sizeof(nav_autogen_link_s, 0x38);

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

	struct NavMeshDebugTriangle
	{
		unsigned short indices[3];
	}; assert_sizeof(NavMeshDebugTriangle, 0x6);

	struct NavMeshDebugMesh
	{
		NavMeshDebugTriangle* triangles;
		vec3_t* vertices;
		int triangleCount;
		int vertexCount;
		char unknown18[0x18];
	}; assert_sizeof(NavMeshDebugMesh, 0x30);

	struct NavMeshDebugBox
	{
		char unknown0[0x28];
	}; assert_sizeof(NavMeshDebugBox, 0x28);

	struct NavMeshDebugData
	{
		int unknown0Count;
		unsigned int unknown4;
		NavMeshDebugBox* unknown8;
		int meshCount;
		unsigned int unknown14;
		NavMeshDebugMesh* meshes;
		int unknown20Count;
		unsigned int unknown24;
		NavMeshDebugBox* unknown28;
	}; assert_sizeof(NavMeshDebugData, 0x30);

	struct NavMeshData
	{
		XHash name;
		int version;
		int numNavResources;
		nav_resource_s* navResources;
		int numObstacleBounds;
		nav_obstacle_bounds_s* obstacleBounds;
		vec4_t* unknown28;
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
		int numAutogenLinks;
		nav_autogen_link_s* autogenLinks;
		NavMeshDebugData* debugData;
	}; assert_sizeof(NavMeshData, 0xC0);
	assert_offsetof(NavMeshData, miscData, 0x90);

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
		char unknown0[0x2C];
	}; assert_sizeof(tacpoint_t, 0x2C);

	struct TacVisGraphRowChunk
	{
		unsigned int m_Start;
		unsigned int m_End;
		char* m_Vis;
	}; assert_sizeof(TacVisGraphRowChunk, 0x10);

	struct TacVisGraphRow
	{
		TacVisGraphRowChunk* chunks;
		int chunkCount;
		unsigned int unknownC;
	}; assert_sizeof(TacVisGraphRow, 0x10);

	struct TacVisGraphSet
	{
		unsigned int rowCount;
		unsigned int unknown4;
		TacVisGraphRow* rows;
	}; assert_sizeof(TacVisGraphSet, 0x10);

	struct TacVisGraph
	{
		unsigned int rowCount;
		unsigned int unknown4;
		TacVisGraphRow* rows;
		unsigned int setCount;
		unsigned int unknown14;
		TacVisGraphSet* sets;
	}; assert_sizeof(TacVisGraph, 0x20);

	struct TacVisGraphCompressed
	{
		unsigned int rowCount;
		unsigned int unknown4;
		unsigned int* unknown8;
		unsigned int unknown18Size;
		unsigned int unknown14;
		char* unknown18;
		char* unknown20;
		unsigned int* unknown28;
		unsigned int unknown38Count;
		unsigned int unknown34;
		std::uint64_t* unknown38;
		unsigned int* unknown40;
	}; assert_sizeof(TacVisGraphCompressed, 0x48);

	struct tacpoint_search_node_t
	{
		char unknown0[0x20];
	}; assert_sizeof(tacpoint_search_node_t, 0x20);

	struct TacExposure
	{
		char unknown0[0x18];
	}; assert_sizeof(TacExposure, 0x18);

	struct TacExposureChunk
	{
		unsigned int start;
		unsigned int end;
		TacExposure* data;
	}; assert_sizeof(TacExposureChunk, 0x10);

	struct TacExposureChunkList
	{
		unsigned int chunkCount;
		unsigned int unknown4;
		TacExposureChunk* chunks;
	}; assert_sizeof(TacExposureChunkList, 0x10);

	struct TacticalGraph
	{
		tacpoint_t* m_Points;
		unsigned int m_NumPoints;
		unsigned int unknownC;
		TacVisGraph* m_VisGraph;
		TacVisGraphCompressed* m_VisGraphCompressed;
		tacpoint_search_node_t* m_SearchNodes;
		unsigned int m_NumSearchNodes;
		scr_string_t name;
		char unknown30[0xA];
		unsigned char unknown3A;
		unsigned int unknown40Size;
		char* unknown40;
		unsigned int m_NumExposureLists;
		unsigned int unknown4C;
		TacExposureChunkList* m_ExposureLists;
		char unknown58[8];
		int unknown68Count;
		unsigned int unknown64;
		unsigned int* unknown68;
		unsigned short* unknown70;
		unsigned short* unknown78;
		unsigned short* unknown80;
	}; assert_sizeof(TacticalGraph, 0x88);

	struct TacticalGraphData
	{
		XHash name;
		TacticalGraph* m_TacGraphs;
		int m_NumTacGraphs;
		unsigned int unknown14;
	}; assert_sizeof(TacticalGraphData, 0x18);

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
		unsigned int unknownC;
		GfxLightmapType lightmapType;
		char unknown14[4];
		GfxLightmapRaw lightmaps[32];
	}; assert_sizeof(GfxLightmapAtlasDataTemp, 0xF18);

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
		char unknown18[8];
		unsigned int blockInfo;
		char unknown24[4];
	}; assert_sizeof(CompressedBuffer, 0x28);

	struct GfxUmbraTome;
	struct WaterSystem;

	enum DataBlobFlags : std::uint32_t
	{
		DATA_BLOB_RESIDENT = 0x80000000,
	};

	enum DataBlobLayout : std::uint32_t
	{
		DATA_BLOB_LAYOUT_UNKNOWN1 = 0x1,
		DATA_BLOB_LAYOUT_NO_PAGES = 0x40,
	};

	struct DataBlobPage
	{
		unsigned int size;
		char unknown4[7];
		unsigned char format;
		unsigned int offset;
	}; assert_sizeof(DataBlobPage, 0x10);

	struct DataBlob
	{
		unsigned int size;
		DataBlobFlags flags;
		DataBlobPage* pages;
		unsigned char* data;
		char unknown18[8];
		DataBlobLayout layout;
		char unknown24[4];
	}; assert_sizeof(DataBlob, 0x28);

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

	struct GfxTransientDrawVerts
	{
		unsigned int posDataSize;
		unsigned int indexCount;
		unsigned int unknown28Count;
		unsigned int unknownC;
		unsigned int unknown30Size;
		unsigned int unknown14;
		char* posData;
		unsigned short* indices;
		char* unknown28;
		char* unknown30;
	}; assert_sizeof(GfxTransientDrawVerts, 0x38);

	struct SOcullingOcclusionMesh
	{
		char* unknown0;
		unsigned short* unknown8;
		unsigned short* unknown10;
		char unknown18[0x18];
		unsigned short unknown0Count;
		unsigned short unknown10Count;
		unsigned short unknown8Count;
		char unknown36[2];
	}; assert_sizeof(SOcullingOcclusionMesh, 0x38);

	struct SOcullingOcclusion
	{
		XHash name;
		char unknown8[0x18];
		std::uint64_t unknown28Count;
		SOcullingOcclusionMesh* unknown28;
		SpatialPartition_Tree tree;
		std::uint64_t unknown50Count;
		SOcullingOcclusionMesh* unknown50;
		std::uint64_t unknown60Count;
		unsigned int* unknown60;
	}; assert_sizeof(SOcullingOcclusion, 0x68);

	struct GfxTransientCollections
	{
		unsigned int collectionCount;
		unsigned int* collections;
	}; assert_sizeof(GfxTransientCollections, 0x10);

	struct GfxTransientBlobList
	{
		DataBlob blob;
		unsigned int* unknown28;
		char unknown30[0x10];
		unsigned int unknown28Count;
		char unknown44[4];
	}; assert_sizeof(GfxTransientBlobList, 0x48);

	struct GfxTransientBlobPair
	{
		DataBlob blobs[2];
		char unknown50[0x18];
	}; assert_sizeof(GfxTransientBlobPair, 0x68);

	struct GfxTransientBlobLists
	{
		GfxTransientBlobList* lists[2];
	}; assert_sizeof(GfxTransientBlobLists, 0x10);

	struct GfxLightGridProbeTile
	{
		char unknown0[4];
		unsigned int unknown8Count;
		char* unknown8;
		unsigned int unknown18Count;
		char unknown14[4];
		unsigned short* unknown18;
		DataBlob blob;
	}; assert_sizeof(GfxLightGridProbeTile, 0x48);

	struct GfxLightGridProbeTileSet
	{
		char unknown0[4];
		unsigned int tileCount;
		GfxLightGridProbeTile* tiles;
		GfxLightGridProbeTile tile;
	}; assert_sizeof(GfxLightGridProbeTileSet, 0x58);

	struct GfxLightGridProbeTileSetList
	{
		char unknown0[4];
		unsigned int setCount;
		GfxLightGridProbeTileSet* sets;
	}; assert_sizeof(GfxLightGridProbeTileSetList, 0x10);

	struct GfxLightGridProbeLayer
	{
		char unknown0[4];
		unsigned int unknown8Count;
		char* unknown8;
		unsigned int unknown18Count;
		char unknown14[4];
		unsigned short* unknown18;
		char unknown20[0x10];
		DataBlob blob;
	}; assert_sizeof(GfxLightGridProbeLayer, 0x58);

	struct GfxLightGridProbeLayerSet
	{
		unsigned int layerCount;
		char unknown4[4];
		GfxLightGridProbeLayer* layers;
		GfxLightGridProbeLayer layer;
	}; assert_sizeof(GfxLightGridProbeLayerSet, 0x68);

	enum GfxLightGridVolumeFlags : std::uint32_t
	{
		GFX_LIGHT_GRID_VOLUME_FLAG_LIGHTMAP = 0x1,
		GFX_LIGHT_GRID_VOLUME_FLAG_ATLAS = 0x2,
		GFX_LIGHT_GRID_VOLUME_FLAG_LIGHTING = 0x4,
	};

	struct GfxLightGridVolume
	{
		unsigned int flags;
		Bounds bounds;
		Bounds lightmapBounds;
		Bounds atlasBounds;
		unsigned int unknown4C;
		GfxLightGridProbeTileSetList* tileSets;
		GfxLightGridProbeLayerSet* layerSets;
		char unknown60[8];
	}; assert_sizeof(GfxLightGridVolume, 0x68);


	struct GfxLightGridZoneBounds
	{
		vec3_t min;
		vec3_t max;
		unsigned int dim[3];
		float cellSize;
	}; assert_sizeof(GfxLightGridZoneBounds, 0x28);

	struct GfxLightGridAtlasTransform
	{
		vec3_t translation;
		unsigned short rotation[9];
		unsigned short flags;
	}; assert_sizeof(GfxLightGridAtlasTransform, 0x20);

	struct GfxDataBlobPage
	{
		unsigned int type;
		unsigned int offset;
		unsigned int stride;
		unsigned int count;
	}; assert_sizeof(GfxDataBlobPage, 0x10);

	struct GfxLightGridChunk
	{
		DataBlob blob;
		DataBlob* blobs;
		unsigned int* unknown30;
		unsigned int blobCount;
		vec3_t min;
		vec3_t max;
		unsigned int dim[3];
		float cellSize;
		unsigned int topCount;
		unsigned int internalCount;
		unsigned int leafCount;
		unsigned int probeCount;
		unsigned int brickCount;
		char unknown78[0x8];
		GfxLightGridProbeLayerSet* layers;
	}; assert_sizeof(GfxLightGridChunk, 0x88);

	struct GfxLightGridChunkList
	{
		char unknown0[0x80];
		unsigned int chunkCount;
		char unknown84[4];
		GfxLightGridChunk** chunks;
	}; assert_sizeof(GfxLightGridChunkList, 0x90);

	struct GfxLightGridAtlas
	{
		unsigned int widthAndHeight;
		unsigned int depth;
		unsigned int entryCount;
		unsigned short worldTransient;
		unsigned short unknownE;
		char unknown10[8];
		GfxImageRaw images[2];
		std::uint64_t* unknown68;
		char* unknown70;
		char unknown78[8];
	}; assert_sizeof(GfxLightGridAtlas, 0x80);

	struct GfxTransientLightGrid
	{
		GfxLightGridChunkList* chunks;
		unsigned int unknown10Count;
		char unknownC[4];
		char* unknown10;
		GfxLightGridAtlas* atlas;
	}; assert_sizeof(GfxTransientLightGrid, 0x20);

	struct GfxReflectionProbeBucket
	{
		unsigned char* pixels;
		unsigned int size;
		unsigned int flags;
		unsigned int unknown10;
		unsigned int unknown14;
		unsigned int format;
		unsigned int unknown1C;
	}; assert_sizeof(GfxReflectionProbeBucket, 0x20);

	struct GfxTransientReflectionProbe
	{
		char unknown0[0x34];
		vec3_t origin;
		float rotation[3][3];
		vec3_t halfSize;
		char unknown70[0x80];
		vec3_t unknownF0;
		unsigned int unknownFC;
		unsigned int unknown100;
		float unknown104;
		float unknown108;
		char unknown10C[0x500];
	}; assert_sizeof(GfxTransientReflectionProbe, 0x60C);

	struct GfxTransientReflectionProbes
	{
		unsigned short probeCount;
		unsigned short unknown2;
		unsigned int unknown4;
		unsigned int bucketCount;
		char unknownC[4];
		unsigned short* instances;
		GfxTransientReflectionProbe* probes;
		GfxReflectionProbeBucket* buckets;
	}; assert_sizeof(GfxTransientReflectionProbes, 0x28);

	struct GfxDecalVolumeParams
	{
		unsigned int materialIndex : 14;
		unsigned int maskIndex : 12;
		unsigned int unknown0_26 : 1;
		unsigned int unknown0_27 : 1;
		unsigned int unknown0_28 : 4;
		unsigned int unknown4_0 : 16;
		unsigned int unknown4_16 : 8;
		unsigned int unknown4_24 : 8;
		unsigned int unknown8_0 : 16;
		unsigned int order : 5;
		unsigned int unknown8_21 : 4;
		unsigned int unknown8_25 : 7;
	}; assert_sizeof(GfxDecalVolumeParams, 0xC);

	struct GfxDecalVolume
	{
		vec3_t origin;
		unsigned int packedRotation; // 10, 10, 10 bits
		unsigned int packedHalfSize;
		unsigned int unknown14;
		unsigned short unknown18[6];
		unsigned short uvTransform[6];
		GfxDecalVolumeParams params;
		char unknown3C[0x4];
	}; assert_sizeof(GfxDecalVolume, 0x40);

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

	struct GfxTransientUnknownC8
	{
		unsigned int count;
		char* entries;
	}; assert_sizeof(GfxTransientUnknownC8, 0x10);

	struct GfxTransientUnknownD0Entry
	{
		char unknown0[0x4];
		unsigned int unknown20Size[3];
		unsigned int unknown28Size[3];
		char unknown1C[0x4];
		unsigned int* unknown20;
		unsigned int* unknown28;
		GfxImage* image;
		char unknown38[0x10];
	}; assert_sizeof(GfxTransientUnknownD0Entry, 0x48);

	struct GfxTransientUnknownD0
	{
		unsigned int unknown0;
		unsigned int entryCount;
		GfxTransientUnknownD0Entry* entries;
	}; assert_sizeof(GfxTransientUnknownD0, 0x10);

	struct GfxTransientUnknown100
	{
		char unknown0[0x18];
		char* unknown18;
		std::uint64_t* unknown20;
		char* unknown28;
		unsigned int unknown18Count;
		unsigned int unknown20Count;
		unsigned int unknown28Count[2];
		char unknown40[0x10];
	}; assert_sizeof(GfxTransientUnknown100, 0x50);

	struct GfxTransientModelRange
	{
		unsigned int collectionCount;
		unsigned int key;
	}; assert_sizeof(GfxTransientModelRange, 0x8);

	struct GfxTransientCollectionRange
	{
		unsigned int key;
		unsigned int instanceCount;
	}; assert_sizeof(GfxTransientCollectionRange, 0x8);

	struct GfxTransientUnknown150
	{
		std::uint64_t* unknown0;
		std::uint64_t* unknown8;
		char* unknown10;
		char* unknown18;
		unsigned int unknown0Count;
		unsigned int unknown8Count;
		unsigned int unknown10Count;
		char unknown2C[0x4];
	}; assert_sizeof(GfxTransientUnknown150, 0x30);

	struct GfxTransientUnknown188Entry
	{
		unsigned char* data;
		unsigned int size;
		char unknownC[4];
	}; assert_sizeof(GfxTransientUnknown188Entry, 0x10);

	struct GfxTransientUnknown188
	{
		char* unknown0;
		GfxTransientUnknown188Entry* entries;
		unsigned int entryCount;
		char unknown14[4];
	}; assert_sizeof(GfxTransientUnknown188, 0x18);

	struct GfxWorldTransientZone
	{
		XHash name;
		char* unknown8;
		unsigned int worldKey;
		unsigned int zoneOffset;
		GfxTransientDrawVerts drawVerts;
		GfxTransientCollections* collections;
		GfxLightmapAtlasDataTemp* tempLightmapData;
		GfxTransientBlobLists* blobLists;
		unsigned int blobListCount;
		char unknown6C[4];
		GfxTransientBlobPair* blobPairs;
		unsigned int blobPairCount;
		char unknown7C[4];
		GfxLightGridVolume* lightGridVolume;
		GfxTransientLightGrid lightGrid;
		GfxTransientReflectionProbes* reflectionProbes;
		GfxTransientDecalVolumes* decalVolumes;
		GfxTransientUnknownC8* unknownB8;
		GfxTransientUnknownD0* unknownC0;
		unsigned int umbraTomeCount;
		char unknownCC[0x24];
		GfxUmbraTome** umbraTomes;
		GfxImage* image;
		GfxTransientUnknown100 unknown100;
		GfxTransientUnknown150 unknown150;
		SOcullingOcclusion* cullingOcclusion;
		GfxTransientUnknown188* unknown188;
	}; assert_sizeof(GfxWorldTransientZone, 0x190);

	struct PbgCurve
	{
		XHash name;
		GfxImage* image;
	}; assert_sizeof(PbgCurve, 0x10);

	struct PbgPostFxBundle
	{
		XHash name;
		unsigned int unknown8[2];
		float unknown10;
		unsigned int unknown14[0x7CC];
		float unknown1F44[6];
		unsigned int unknown1F5C[0x10];
		char unknown1F9C[4];
		GfxImage* unknown1FA0[2];
		char unknown1FB0[0x158DC];
		unsigned int unknown1788C[0xD];
		PbgEffects* effects;
		char unknown178C8[0xE8];
		GfxImage* unknown179B0[4];
		char unknown179D0[0x8];
	}; assert_sizeof(PbgPostFxBundle, 0x179D8);

	struct GfxLightIesProfile
	{
		XHash name;
		char unknown8[0xC];
		unsigned int dataSize;
		char* data;
		char unknown20[0x8];
	}; assert_sizeof(GfxLightIesProfile, 0x28);

	struct GfxLightDef
	{
		XHash name;
		GfxLightIesProfile* iesProfile;
	}; assert_sizeof(GfxLightDef, 0x10);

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
		char unknown8[0x70];
	}; assert_sizeof(KeybindEntry, 0x78);

	struct KeybindCommand
	{
		const char* name;
		char unknown8[0x10];
		const char* unknown18;
		char unknown20[0x98];
	}; assert_sizeof(KeybindCommand, 0xB8);

	struct Keybinds
	{
		XHash name;
		std::uint64_t entryCount;
		KeybindEntry* entries;
		std::uint64_t commandCount;
		KeybindCommand* commands;
		std::uint64_t unknown28Count;
		std::uint16_t* unknown30;
		std::uint64_t unknown38;
		const char* unknown40[8];
		char unknown80[0x62E0];
	}; assert_sizeof(Keybinds, 0x6360);

	struct HwConfigValue
	{
		std::uint64_t unknown0;
		const char* unknown8;
		const char* unknown10;
		const char* unknown18;
		std::uint64_t unknown20;
	}; assert_sizeof(HwConfigValue, 0x28);

	struct HwConfigValueName
	{
		std::uint64_t unknown0[3];
	}; assert_sizeof(HwConfigValueName, 0x18);

	struct HwConfigVarData
	{
		HwConfigValue* values;
		HwConfigValueName* valueNames;
		unsigned int valueCount;
		unsigned int valueNameCount;
	}; assert_sizeof(HwConfigVarData, 0x18);

	struct HwConfigNodeEntry
	{
		std::uint64_t unknown0[2];
	}; assert_sizeof(HwConfigNodeEntry, 0x10);

	struct HwConfigNodeString
	{
		std::uint64_t unknown0;
		const char* unknown8;
	}; assert_sizeof(HwConfigNodeString, 0x10);

	struct HwConfigNode
	{
		HwConfigVarData* data;
		HwConfigNodeEntry* entries;
		HwConfigNodeString* strings;
		HwConfigNode* children;
		unsigned int unknown20;
		unsigned int dataCount;
		unsigned int entryCount;
		unsigned int stringCount;
		unsigned int childCount;
		unsigned int unknown34;
	}; assert_sizeof(HwConfigNode, 0x38);

	struct HwConfig
	{
		XHash name;
		std::uint64_t* groups;
		HwConfigNode* nodes;
		std::uint64_t unknown18;
		unsigned int groupCount;
		unsigned int nodeCount;
	}; assert_sizeof(HwConfig, 0x28);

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

	struct HwConfigTierNode
	{
		std::uint64_t unknown0[3];
		const char* unknown18;
		HwConfigValue* values;
		HwConfigTierNode* children;
		std::uint64_t unknown30;
		unsigned int valueCount;
		unsigned int childCount;
		std::uint64_t unknown40;
	}; assert_sizeof(HwConfigTierNode, 0x48);

	struct HwConfigTierGroup
	{
		unsigned int unknown0;
		unsigned int nodeCount;
		HwConfigTierNode* nodes;
	}; assert_sizeof(HwConfigTierGroup, 0x10);

	struct HwConfigTier
	{
		std::uint64_t unknown0[2];
		unsigned int unknown10;
		unsigned int groupCount;
		HwConfigTierGroup* groups;
	}; assert_sizeof(HwConfigTier, 0x20);

	struct HwConfigTieredGroup
	{
		XHash name;
		std::uint64_t unknown8;
		unsigned int unknown10;
		unsigned int tierCount;
		HwConfigTier* tiers;
	}; assert_sizeof(HwConfigTieredGroup, 0x20);

	struct HwConfigGroupString
	{
		std::uint64_t unknown0;
		const char* unknown8;
	}; assert_sizeof(HwConfigGroupString, 0x10);

	struct HwConfigGroupEntry
	{
		HwConfigGroupString strings[6];
		std::uint64_t unknown60;
	}; assert_sizeof(HwConfigGroupEntry, 0x68);

	struct HwConfigGroup
	{
		XHash name;
		unsigned int unknown8;
		unsigned int entryCount;
		HwConfigGroupEntry* entries;
	}; assert_sizeof(HwConfigGroup, 0x18);

	struct HwConfigRegistryEntry
	{
		std::uint64_t unknown0;
		const char* unknown8;
	}; assert_sizeof(HwConfigRegistryEntry, 0x10);

	struct HwConfigRegistry
	{
		XHash name;
		unsigned int unknown8;
		unsigned int entryCount;
		HwConfigRegistryEntry* entries;
	}; assert_sizeof(HwConfigRegistry, 0x18);

	struct ImportSettingConfigEntry
	{
		std::uint64_t unknown0[3];
	}; assert_sizeof(ImportSettingConfigEntry, 0x18);

	struct ImportSettingConfig
	{
		XHash name;
		std::uint64_t entryCount;
		ImportSettingConfigEntry* entries;
		std::uint64_t unknown18;
	}; assert_sizeof(ImportSettingConfig, 0x20);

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

	struct SndAssetStreamedData
	{
		std::uint64_t key;
		std::uint8_t* data;
		unsigned int size;
		char unknown14[4];
	}; assert_sizeof(SndAssetStreamedData, 0x18);

	struct SndAsset
	{
		XHash name;
		union
		{
			SndAssetData data;
			SndAssetStreamedData streamed;
		};
		char unknown20[0x10];
		unsigned char flags;
		char unknown31[0xF];
	}; assert_sizeof(SndAsset, 0x40);
	assert_offsetof(SndAsset, flags, 0x30);

	struct SettingContext
	{
		XHash name;
		const char* unknown8;
		std::uint64_t unknown10;
	}; assert_sizeof(SettingContext, 0x18);

	struct GscObj
	{
		XHash name;
		unsigned int len;
		unsigned int unknownC;
		unsigned char* buffer;
	}; assert_sizeof(GscObj, 0x18);

	struct TTLOS
	{
		XHash name;
		unsigned int dataSize;
		unsigned char* data;
	}; assert_sizeof(TTLOS, 0x18);

	struct Dismemberment;
	struct AIAnimSettings;

	struct CharacterDismembermentType
	{
		DismembermentType* unknown0;
		DismembermentType* unknown8;
	}; assert_sizeof(CharacterDismembermentType, 0x10);

	struct CharacterUnknownC8Entry
	{
		char unknown0[0x8];
		scr_string_t name;
		char unknownC[0x14];
	}; assert_sizeof(CharacterUnknownC8Entry, 0x20);

	struct CharacterUnknownC8
	{
		char unknown0[0xC];
		unsigned int entryCount;
		CharacterUnknownC8Entry* entries;
	}; assert_sizeof(CharacterUnknownC8, 0x18);

	struct Character
	{
		XHash name;
		char unknown8[0x30];
		Dismemberment* dismemberment;
		unsigned int numDismembermentTypes;
		char unknown44[0x4];
		CharacterDismembermentType* dismembermentTypes;
		unsigned int numAnimSettings;
		char unknown54[0x4];
		AIAnimSettings** animSettings;
		WeatherLayerMask* weatherLayerMask;
		scr_string_t unknown68[8];
		scr_string_t unknown88;
		unsigned int unknown90Count;
		const char** unknown90;
		char unknown98[0x24];
		scr_string_t unknownBC;
		unsigned int unknownC8Count;
		char unknownC4[0x4];
		CharacterUnknownC8* unknownC8;
		XModelAlias* modelAliases[3];
	}; assert_sizeof(Character, 0xE8);

	struct GamePropsDef
	{
		char unknown0[0x8];
		ParticleSystemDef* unknown8;
		char unknown10[0x8];
		ParticleSystemDef* unknown18;
		char unknown20[0x30];
		const char* unknown50;
		char unknown58[0x1F0];
		ParticleSystemDef* unknown248[2];
		char unknown258[0x10];
	}; assert_sizeof(GamePropsDef, 0x268);

	struct GameProps
	{
		XHash name;
		GamePropsDef def;
	}; assert_sizeof(GameProps, 0x270);

	struct SightConfigPoint
	{
		unsigned int unknown0[7];
	}; assert_sizeof(SightConfigPoint, 0x1C);

	struct SightConfigShapeList
	{
		SightConfigEntry* unknown0;
		unsigned int count;
		char unknownC[0x4];
		SightConfigPoint* unknown10;
		char unknown18[0x50];
	}; assert_sizeof(SightConfigShapeList, 0x68);

	union SightConfigEntryData
	{
		SightConfigEntry* unknown0;
		SightConfigShapeList shapeList;
	}; assert_sizeof(SightConfigEntryData, 0x68);

	struct SightConfigEntry
	{
		char unknown0[0x30];
		unsigned char type;
		char unknown31[0x7];
		SightConfigEntryData data;
	}; assert_sizeof(SightConfigEntry, 0xA0);

	struct SightConfig
	{
		XHash name;
		char unknown8[0x20];
		SightConfigEntry* entries;
		unsigned int entryCount;
		char unknown34[0x4];
	}; assert_sizeof(SightConfig, 0x38);

	struct SightConfigTemplate
	{
		XHash name;
		SightConfig* configs[4][18];
	}; assert_sizeof(SightConfigTemplate, 0x248);

	struct CalloutMarkerPing
	{
		GfxImage* image;
		GfxImage* unknown8;
		char unknown10[0x8];
		XHash name;
		char unknown20[0x18];
		const char* unknown38;
		const char* unknown40;
		const char* unknown48;
		char unknown50[0x48];
	}; assert_sizeof(CalloutMarkerPing, 0x98); assert_offsetof(CalloutMarkerPing, name, 0x18);

	struct VolumetricHeightmap
	{
		XHash name;
		GfxImage* images[3];
		char unknown20[0xA0];
	}; assert_sizeof(VolumetricHeightmap, 0xC0);

	struct AIMarkupGeneratedPoint
	{
		char unknown0[0x18];
	}; assert_sizeof(AIMarkupGeneratedPoint, 0x18);

	struct AIMarkupGeneratedGroup
	{
		char unknown0[0x60];
		AIMarkupGeneratedPoint* points;
		int pointCount;
		unsigned int unknown6C;
	}; assert_sizeof(AIMarkupGeneratedGroup, 0x70);

	struct AIMarkupGeneratedEntry
	{
		char unknown0[0x88];
	}; assert_sizeof(AIMarkupGeneratedEntry, 0x88);

	struct AIMarkupGeneratedBox
	{
		char unknown0[0x24];
	}; assert_sizeof(AIMarkupGeneratedBox, 0x24);

	struct AIMarkupGeneratedIndices
	{
		unsigned int unknown0;
		unsigned int unknown8Count;
		unsigned short* unknown8;
		unsigned int unknown18Count;
		unsigned int unknown14;
		unsigned char* unknown18;
	}; assert_sizeof(AIMarkupGeneratedIndices, 0x20);

	struct AIMarkupGeneratedLookup
	{
		unsigned int unknown8Count;
		unsigned int unknown4;
		unsigned char* unknown8;
		unsigned int unknown18Count;
		unsigned int unknown14;
		unsigned int* unknown18;
		unsigned int unknown28Count;
		unsigned int unknown24;
		unsigned short* unknown28;
	}; assert_sizeof(AIMarkupGeneratedLookup, 0x30);

	struct AIMarkupGeneratedRegion
	{
		char unknown0[0x50];
	}; assert_sizeof(AIMarkupGeneratedRegion, 0x50);

	struct AIMarkupGeneratedData
	{
		scr_string_t* names;
		int nameCount;
		unsigned int unknownC;
		unsigned int count;
		unsigned int unknown14;
		unsigned int* unknown18;
		unsigned int* unknown20;
		unsigned int unknown30Count;
		unsigned int unknown2C;
		unsigned int* unknown30;
		unsigned int boxCount;
		unsigned int unknown3C;
		AIMarkupGeneratedBox* boxes;
		AIMarkupGeneratedIndices indices;
		AIMarkupGeneratedLookup lookup;
		unsigned int regionCount;
		unsigned int unknown9C;
		AIMarkupGeneratedRegion* regions;
		std::uint64_t unknownA8;
	}; assert_sizeof(AIMarkupGeneratedData, 0xB0);

	struct AIMarkupGenerated
	{
		XHash name;
		unsigned int groupCount;
		unsigned int unknownC;
		AIMarkupGeneratedGroup* groups;
		unsigned int entryCount;
		unsigned int unknown1C;
		AIMarkupGeneratedEntry* entries;
		AIMarkupGeneratedData data;
	}; assert_sizeof(AIMarkupGenerated, 0xD8);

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

	struct KeyedCurveKey
	{
		std::uint64_t* unknown0;
		unsigned char unknown0Count;
		char unknown9[3];
		unsigned int unknown10Size;
		char* unknown10;
	}; assert_sizeof(KeyedCurveKey, 0x18);

	struct KeyedCurve
	{
		KeyedCurveKey* keys;
		unsigned char keyCount;
		char unknown9[7];
	}; assert_sizeof(KeyedCurve, 0x10);

	struct CameraDef
	{
		XHash name;
		KeyedCurve unknown8;
		char unknown18[0x28];
		KeyedCurve unknown40;
		char unknown50[8];
		KeyedCurve unknown58;
		char unknown68[0x1F8];
		KeyedCurve unknown260;
		char unknown270[0xA0];
		KeyedCurve unknown310;
		char unknown320[0x68];
	}; assert_sizeof(CameraDef, 0x388);

	struct HudOutlineDef
	{
		XHash name;
		ParticleSystemDef* particleSystem;
		char unknown10[0xD0];
	}; assert_sizeof(HudOutlineDef, 0xE0);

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

	struct BoneFollowerMappingGraph
	{
		XHash name;
		KeyedCurve curve;
	}; assert_sizeof(BoneFollowerMappingGraph, 0x18);

	struct BoneToggleParams
	{
		XHash name;
		char unknown8[0x28];
	}; assert_sizeof(BoneToggleParams, 0x30);

	struct XAnimConstraintFollowerCurve
	{
		std::uint64_t valueCount;
		std::uint64_t* values;
		BoneFollowerMappingGraph* graph;
		char unknown18[0x18];
	}; assert_sizeof(XAnimConstraintFollowerCurve, 0x30);

	struct XAnimConstraintFollowerData
	{
		char unknown0[8];
		BoneFollowerMappingGraph* graph;
		char unknown10[0x18];
		XAnimConstraintFollowerCurve curves[6];
	}; assert_sizeof(XAnimConstraintFollowerData, 0x148);

	struct XAnimConstraintUnknownAEntry
	{
		char unknown0[0x64];
	}; assert_sizeof(XAnimConstraintUnknownAEntry, 0x64);

	struct XAnimConstraintUnknownA
	{
		int entryCount;
		XAnimConstraintUnknownAEntry* entries;
	}; assert_sizeof(XAnimConstraintUnknownA, 0x10);

	struct XAnimConstraint
	{
		unsigned char type;
		char unknown1[0x37];
		union
		{
			XAnimConstraintFollowerData followerData;
			XAnimConstraintUnknownA unknownA;
		};
		char unknown180[0x18];
		BoneToggleParams* boneToggleParams;
		char unknown1A0[8];
	}; assert_sizeof(XAnimConstraint, 0x1A8);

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
		char unknown1A[8];
		unsigned short numTargetBones;
		unsigned char unknown10Count;
		std::uint64_t* targetBoneNames;
		std::uint64_t* unknown30;
		unsigned char unknown30Count;
	}; assert_sizeof(XAnimProceduralBones, 0x40);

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

	union BlendSpace2DAnimEntryUnion
	{
		XAnimParts* anim;
		BlendSpace2DDef* blendSpace;
	};

	struct BlendSpace2DAnimEntry
	{
		BlendSpace2DAnimEntryUnion u;
		vec2_t animCoords;
		char unknown10[8];
	}; assert_sizeof(BlendSpace2DAnimEntry, 0x18);

	enum BlendSpace2DFlags : std::uint8_t
	{
		BLEND_SPACE_2D_FLAG_NESTED = 0x2,
	};

	struct BlendSpace2DDef
	{
		XHash name;
		BlendSpace2DAnimEntry* animEntries;
		unsigned int* triangleCoords;
		scr_string_t unknown18;
		scr_string_t unknown1C;
		char unknown20[0x10];
		unsigned int numAnimEntries;
		unsigned int numTriangleCoords;
		scr_string_t unknown38;
		char unknown3C[0xC];
		unsigned char flags;
		char unknown49[0x7];
		scr_string_t unknown50;
		char unknown54[0x4];
	}; assert_sizeof(BlendSpace2DDef, 0x58);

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

	struct AnimTime
	{
		float time;
		int unknown4;
	}; assert_sizeof(AnimTime, 0x8);

	struct AnimTimeList
	{
		AnimTime* times;
		char unknown8[0x4];
		unsigned short numTimes;
		char unknownE[0x2];
	}; assert_sizeof(AnimTimeList, 0x10);

	struct AnimTimePair
	{
		AnimTime* times1;
		AnimTime* times2;
		char unknown10[0x4];
		unsigned short numTimes1;
		unsigned short numTimes2;
	}; assert_sizeof(AnimTimePair, 0x18);

	struct AnimTimeCounted
	{
		AnimTime* times;
		int numTimes;
		char unknownC[0x4];
	}; assert_sizeof(AnimTimeCounted, 0x10);

	struct WeaponAnimPackageTimeSets
	{
		AnimTimeCounted* sets;
		char unknown8[0x38];
	}; assert_sizeof(WeaponAnimPackageTimeSets, 0x40);

	struct WeaponAnimPackageAnims
	{
		char unknown0[0x250];
		std::uint64_t unknown258Count;
		std::uint16_t* unknown258;
		std::uint64_t animCount;
		XAnimParts** anims;
	}; assert_sizeof(WeaponAnimPackageAnims, 0x270);

	struct Gesture;
	struct ExecutionDef;
	struct XAnimNode;

	struct WeaponAnimPackage
	{
		XHash name;
		char unknown8[0x8];
		WeaponAnimPackageAnims* anims;
		unsigned char* timers;
		Gesture* gestures[5];
		char unknown48[0x38];
		ExecutionDef* executions[4];
		XAnimNode** nodes;
		AnimTimePair* unknownA8;
		AnimTimeList* unknownB0;
		AnimTimeList* unknownB8;
		AnimTimePair* unknownC0;
		WeaponAnimPackageTimeSets timeSets[24];
		char unknown6C8[0x8];
	}; assert_sizeof(WeaponAnimPackage, 0x6D0);

	struct XModelDetailCollision
	{
		XHash name;
		unsigned int physicsLODDataSize;
		unsigned int physicsLODDataNameCount;
		char* physicsLODData;
		std::uint64_t* physicsLODDataNames;
	}; assert_sizeof(XModelDetailCollision, 0x20);

	struct VtmDataBlobPair
	{
		DataBlob* unknown0;
		DataBlob* unknown8;
	}; assert_sizeof(VtmDataBlobPair, 0x10);

	struct VtmDataTile
	{
		char unknown0[0x10];
		unsigned int pairCount;
		char unknown14[4];
		VtmDataBlobPair* pairs;
	}; assert_sizeof(VtmDataTile, 0x20);

	struct VtmData
	{
		XHash name;
		char unknown8[0x30];
		unsigned int unknown38;
		unsigned int tileCount;
		VtmDataTile* tiles;
	}; assert_sizeof(VtmData, 0x48);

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

	struct SndCurveAsset
	{
		XHash name;
		char unknown8[0x8];
		SndCurve curve;
	}; assert_sizeof(SndCurveAsset, 0x20);

	struct SndModifierSet
	{
		XHash name;
		char unknown8[0x8];
	}; assert_sizeof(SndModifierSet, 0x10);

	struct SoundGlobalEntChannelInfo
	{
		char unknown[0x10];
	}; assert_sizeof(SoundGlobalEntChannelInfo, 0x10);

	struct SoundGlobalEntChannel
	{
		unsigned int numChannels;
		char unknown4[0x4];
		SoundGlobalEntChannelInfo* channels;
	}; assert_sizeof(SoundGlobalEntChannel, 0x10);

	struct SoundGlobalVolModEntry
	{
		char unknown[0x10];
	}; assert_sizeof(SoundGlobalVolModEntry, 0x10);

	struct SoundGlobalVolMod
	{
		char unknown0[0x8];
		unsigned int numEntries;
		char unknownC[0x4];
		SoundGlobalVolModEntry* entries;
	}; assert_sizeof(SoundGlobalVolMod, 0x18);

	struct SoundGlobalWhizbyEntry
	{
		char unknown[0x48];
	}; assert_sizeof(SoundGlobalWhizbyEntry, 0x48);

	struct SoundGlobalWhizby
	{
		SoundGlobalWhizbyEntry* entries;
		unsigned int numEntries;
		char unknownC[0x4];
	}; assert_sizeof(SoundGlobalWhizby, 0x10);

	struct SoundGlobalBulletCrackEntry
	{
		char unknown[0x20];
	}; assert_sizeof(SoundGlobalBulletCrackEntry, 0x20);

	struct SoundGlobalBulletCrack
	{
		SoundGlobalBulletCrackEntry* entries;
		unsigned int numEntries;
		char unknownC[0x4];
	}; assert_sizeof(SoundGlobalBulletCrack, 0x10);

	struct SoundGlobalPerkEntry
	{
		char unknown[0x10];
	}; assert_sizeof(SoundGlobalPerkEntry, 0x10);

	struct SoundGlobalSurfaceInfo
	{
		char unknown[0x600];
	}; assert_sizeof(SoundGlobalSurfaceInfo, 0x600);

	struct SoundGlobalFutzEntry
	{
		char unknown[0x58];
	}; assert_sizeof(SoundGlobalFutzEntry, 0x58);

	struct SoundGlobalFutz
	{
		unsigned int numEntries;
		char unknown4[0x4];
		SoundGlobalFutzEntry* entries;
	}; assert_sizeof(SoundGlobalFutz, 0x10);

	struct SndBankTransient;

	struct SoundGlobalSendEffectEntry
	{
		char unknown0[0x10];
		SndBankTransient* bank;
		char unknown18[0xA0];
	}; assert_sizeof(SoundGlobalSendEffectEntry, 0xB8);

	struct SoundGlobalSendEffect
	{
		SoundGlobalSendEffectEntry* entries;
		unsigned int numEntries;
		char unknownC[0x4];
	}; assert_sizeof(SoundGlobalSendEffect, 0x10);

	struct SoundGlobalTableGroup
	{
		const char* name;
		unsigned int numNames;
		char unknownC[0x4];
		const char** names;
		std::uint64_t* nameHashes;
	}; assert_sizeof(SoundGlobalTableGroup, 0x20);

	struct SoundGlobalTableEntry
	{
		char unknown0[0x8];
		const char* unknown8;
		const char* unknown10;
		const char* unknown18;
		unsigned int numGroups;
		char unknown24[0x4];
		SoundGlobalTableGroup* groups;
		std::uint64_t* unknown30;
		unsigned int* unknown38;
	}; assert_sizeof(SoundGlobalTableEntry, 0x40);

	struct SoundGlobalNameTable
	{
		unsigned int numEntries;
		char unknown4[0x4];
		SoundGlobalTableEntry* entries;
		std::uint64_t* entryHashes;
	}; assert_sizeof(SoundGlobalNameTable, 0x18);

	struct SoundGlobalFactionTable
	{
		unsigned int numEntries;
		char unknown4[0x4];
		SoundGlobalTableEntry* entries;
		std::uint64_t* entryHashes;
	}; assert_sizeof(SoundGlobalFactionTable, 0x18);

	struct SoundGlobalContextEntry
	{
		char unknown[0x10];
	}; assert_sizeof(SoundGlobalContextEntry, 0x10);

	struct SoundGlobalContext
	{
		SoundGlobalContextEntry* unknown0;
		SoundGlobalContextEntry* unknown8;
		unsigned int numUnknown0;
		unsigned int numUnknown8;
	}; assert_sizeof(SoundGlobalContext, 0x18);

	struct SoundGlobalOcclusion
	{
		char unknown[0x8];
	}; assert_sizeof(SoundGlobalOcclusion, 0x8);

	struct SoundGlobalCurve
	{
		SndCurveAsset** curves;
		SndCurveAsset** unknown8;
		SndCurveAsset** unknown10;
		SndCurveAsset** unknown18;
		SndCurveAsset** unknown20;
		unsigned int numCurves;
		unsigned int numUnknown8;
		unsigned int numUnknown10;
		unsigned int numUnknown18;
		unsigned int numUnknown20;
		unsigned int unknown3C;
	}; assert_sizeof(SoundGlobalCurve, 0x40);

	struct SoundGlobalDopplerEntry
	{
		char unknown[0x18];
	}; assert_sizeof(SoundGlobalDopplerEntry, 0x18);

	struct SoundGlobalDoppler
	{
		SoundGlobalDopplerEntry* entries;
		unsigned int numEntries;
		char unknownC[0x4];
	}; assert_sizeof(SoundGlobalDoppler, 0x10);

	struct SoundGlobalShapeConeEntry
	{
		char unknown[0x40];
	}; assert_sizeof(SoundGlobalShapeConeEntry, 0x40);

	struct SoundGlobalShapeCone
	{
		SoundGlobalShapeConeEntry* entries;
		unsigned int numEntries;
		char unknownC[0x4];
	}; assert_sizeof(SoundGlobalShapeCone, 0x10);

	struct SndModifier;

	struct SndModifierValues
	{
		unsigned int* values;
		unsigned int valueCount;
		unsigned int unknownC;
	}; assert_sizeof(SndModifierValues, 0x10);

	struct SndModifierLinks
	{
		SndModifier** modifiers;
		unsigned int modifierCount;
		unsigned int unknownC;
		SndModifierValues values[12];
	}; assert_sizeof(SndModifierLinks, 0xD0);

	struct SndModifierEntry
	{
		char unknown0[0x28];
	}; assert_sizeof(SndModifierEntry, 0x28);

	struct SndModifierUnknownC0
	{
		char unknown0[0xC];
		unsigned char entryCount;
		char unknownD[3];
		char (*entries)[0x18];
	}; assert_sizeof(SndModifierUnknownC0, 0x18);

	struct SndModifier
	{
		XHash name;
		char unknown8[0x18];
		KeyedCurve curves[6];
		int entryCount;
		char unknown84[4];
		SndModifierEntry* entries;
		char unknown90[0x28];
		SndModifierLinks* links;
		SndModifierUnknownC0* unknownC0;
	}; assert_sizeof(SndModifier, 0xC8); assert_offsetof(SndModifier, entries, 0x88); assert_offsetof(SndModifier, links, 0xB8);

	struct SndReverbPreset
	{
		XHash name;
		char unknown8[8];
		SndAsset* impulse;
		char unknown18[0xA0];
	}; assert_sizeof(SndReverbPreset, 0xB8);

	struct SoundEvent
	{
		XHash name;
		SoundEvent* unknown8;
		char unknown10[0x18];
	}; assert_sizeof(SoundEvent, 0x28);

	struct SoundCone;
	struct SndFutz;

	struct SoundSubmix
	{
		XHash name;
		std::uint64_t* unknown8;
		char unknown10[8];
		SoundCone** cones;
		SndFutz* futz;
		SndModifier* modifier;
		float* unknown30[7];
		char* unknown68;
		char* unknown70;
		char unknown78[0x54];
		unsigned char unknown8Count;
		char unknownCD[0xB];
	}; assert_sizeof(SoundSubmix, 0xD8); assert_offsetof(SoundSubmix, unknown8Count, 0xCC);

	struct SndIndexEntry
	{
		unsigned short value;
		unsigned short next;
	}; assert_sizeof(SndIndexEntry, 0x4);

	struct SndAliasModifiers
	{
		char unknown0[0x8];
		SndReverbPreset* reverbPreset;
		char unknown10[0x8];
		SndModifier* modifier;
		unsigned char flagsBytes[8];
		float distMin;
		float distMax;
		float volMin;
		float volMax;
		float pitchMin;
		float pitchMax;
		float donutFadeEnd;
		float unknown44;
		float unknown48[2];
		char unknown50[0x14];
		float unknown64[2];
		char unknown6C[0x8];
		float unknown74[3];
		char unknown80[0x18];
		float unknown98;
		char unknown9C[0xC];
		float unknownA8;
		float unknownAC;
		unsigned int unknownB0;
		unsigned int unknownB4;
		unsigned int unknownB8;
		float unknownBC;
		float unknownC0;
		float unknownC4;
		float unknownC8;
		unsigned short fadeMsec;
		unsigned short loopFadeMsec;
		unsigned short maxDurationDsec;
		unsigned char tailBytes[0x1E];
	}; assert_sizeof(SndAliasModifiers, 0xF0);
	assert_offsetof(SndAliasModifiers, flagsBytes, 0x20);
	assert_offsetof(SndAliasModifiers, distMin, 0x28);
	assert_offsetof(SndAliasModifiers, unknownBC, 0xBC);
	assert_offsetof(SndAliasModifiers, loopFadeMsec, 0xCE);
	assert_offsetof(SndAliasModifiers, maxDurationDsec, 0xD0);
	assert_offsetof(SndAliasModifiers, tailBytes, 0xD2);

	struct SoundSpeakerMap;
	struct SndOcclusionSetting;

	struct SndFutz
	{
		XHash name;
		char unknown8[0x18];
		SoundSpeakerMap* speakerMap;
		char unknown28[0xC0];
	}; assert_sizeof(SndFutz, 0xE8);

	struct SoundCone
	{
		XHash name;
		char unknown8[0x48];
	}; assert_sizeof(SoundCone, 0x50);

	struct SndAliasModifierList
	{
		SndModifier** modifiers;
		unsigned char modifierCount;
		char unknown9[7];
	}; assert_sizeof(SndAliasModifierList, 0x10);

	struct SndAliasData
	{
		SoundSubmix* submix;
		SoundSpeakerMap* speakerMap;
		SndFutz* futz;
		SoundCone* cone;
		SndOcclusionSetting* occlusionSetting;
		char unknown28[8];
		SndAliasModifierList* modifiers;
		char unknown38[8];
		char unknown40[0xC6];
		unsigned short volModIndex : 7;
		unsigned short unknown106 : 9;
		unsigned char unknown108;
		unsigned char unknown109[2];
		unsigned char unknown10B;
		unsigned char entChannel;
		unsigned char unknown10D[6];
		unsigned char unknown113;
		unsigned char unknown114[2];
		unsigned char unknown116;
		unsigned char unknown117[9];
	}; assert_sizeof(SndAliasData, 0x120);

	struct SndAlias
	{
		std::uint64_t unknown0;
		SndAliasData* data;
		char (*unknown10)[0x20];
		char unknown18[8];
		SndAsset* asset;
		std::uint64_t unknown28;
	}; assert_sizeof(SndAlias, 0x30);

	struct SndAliasList
	{
		char unknown0[0x10];
		SndAlias* head;
		std::uint64_t aliasHash;
		char (*unknown20)[0xC];
		char unknown28[0xC];
		unsigned short count;
		char unknown36[0xB];
		unsigned char unknown20Count;
		char unknown42[6];
	}; assert_sizeof(SndAliasList, 0x48); assert_offsetof(SndAliasList, count, 0x34); assert_offsetof(SndAliasList, unknown20Count, 0x41);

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

	struct SndBankEntryE8
	{
		char unknown0[0xE8];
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
		SndBankEntryE8* unknownB8;
		unsigned int unknownB8Count;
		unsigned int unknownC4;
		SndBankEntry18* unknownC8;
		unsigned int unknownC8Count;
		unsigned int unknownD4;
		SndBankEntry20* unknownD8;
		unsigned int unknownD8Count;
		unsigned int unknownE4;
	}; assert_sizeof(SndBankTables, 0xE8);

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
		char unknown0[0x10];
		unsigned int blobCount;
		char unknown14[4];
		DataBlob** blobs;
		DataBlob* unknown20;
		unsigned short* unknown28;
		unsigned short* unknown30;
	}; assert_sizeof(VHMTile, 0x38);

	struct VHMData
	{
		XHash name;
		char unknown8[0x2C];
		unsigned int tileCount;
		VHMTile* tiles;
	}; assert_sizeof(VHMData, 0x40);

	struct Gobo
	{
		XHash name;
		GfxImage* image;
	}; assert_sizeof(Gobo, 0x10);

	struct PrimaryLightSet
	{
		std::uint64_t unknown0;
		std::uint64_t lightCount;
		std::uint64_t lights;
	}; assert_sizeof(PrimaryLightSet, 0x18);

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
		Bounds* frustumBounds; // light tree cull
		unsigned int* volumeIndexOffsets;
		unsigned int* volumeVertexOffsets;
		unsigned short* volumeIndexCounts;
		unsigned short* volumeVertexCounts;
		Bounds* volumeBounds;
		unsigned short* indices;
		ComLightMeshVertex* vertices;
	}; assert_sizeof(ComLightMeshes, 0x70);

	struct StreamedPrimaryLightSet
	{
		std::uint64_t unknown0;
		std::uint64_t primaryLights;
		std::uint64_t primaryLightIndices;
		std::uint64_t lightViewFrustums;
		unsigned int lightCount;
		unsigned int unknown24;
		ComLightMeshes lightMeshes;
		Bounds bounds;
		unsigned short minLightIndex;
		unsigned short maxLightIndex;
		unsigned int unknownB4;
	}; assert_sizeof(StreamedPrimaryLightSet, 0xB8);

	struct ComWorld;

	struct ComWorldUnknown18
	{
		unsigned int count;
		unsigned int unknown4;
		ComEntry10* unknown8;
		unsigned short* unknown10;
	}; assert_sizeof(ComWorldUnknown18, 0x18);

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
		char unknown8[0x18];
		SndAliasList* alias;
		unsigned int* aliasIndex;
		unsigned int loadedAssetSize;
		unsigned int aliasCount;
		char unknown38[8];
	}; assert_sizeof(SndBank, 0x40); assert_offsetof(SndBank, aliasCount, 0x34);

	struct SndBankTransient : SndBank
	{
	}; assert_sizeof(SndBankTransient, 0x40);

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


	struct ImpactSfxTable;
	struct ReactiveAudioParams;
	struct ReactiveAudioPackage;

	struct SndWeaponReflectionDeltaTweaks;
	struct SoundBankPackage;

	struct WeaponSFXPackageSoundsNotify
	{
		char unknown0[0x18];
		scr_string_t unknown18;
		char unknown1C[4];
	}; assert_sizeof(WeaponSFXPackageSoundsNotify, 0x20);

	struct WeaponSFXPackageSoundsNotifies
	{
		WeaponSFXPackageSoundsNotify* notifies;
		unsigned int notifyCount;
		char unknownC[4];
	}; assert_sizeof(WeaponSFXPackageSoundsNotifies, 0x10);

	struct WeaponSFXPackageModifierPair
	{
		SndModifier* unknown0;
		SndModifier* unknown8;
	}; assert_sizeof(WeaponSFXPackageModifierPair, 0x10);

	struct WeaponSFXPackageModifiers
	{
		WeaponSFXPackageModifierPair* modifiers;
		std::uint64_t* unknown8;
		unsigned int modifierCount;
		unsigned int unknown14;
	}; assert_sizeof(WeaponSFXPackageModifiers, 0x18);

	struct WeaponSFXPackageSounds
	{
		const char* name;
		char unknown8[0x5C0];
		ImpactSfxTable* impactSfxTable;
		MaterialSfxTable* materialSfxTables[16];
		char unknown650[0x1F0];
		WeaponSFXPackageSoundsNotifies* notifies;
		WeaponSFXPackageModifiers* modifiers;
	}; assert_sizeof(WeaponSFXPackageSounds, 0x850); assert_offsetof(WeaponSFXPackageSounds, impactSfxTable, 0x5C8); assert_offsetof(WeaponSFXPackageSounds, notifies, 0x840);

	struct WeaponSFXPackageReactiveAudio
	{
		ReactiveAudioPackage* packages[17];
		ReactiveAudioPackage* unknown88[17];
	}; assert_sizeof(WeaponSFXPackageReactiveAudio, 0x110);

	struct WeaponSFXPackage
	{
		XHash name;
		char unknown8[0x18];
		WhizbySfx* whizbySfx;
		char unknown28[0x10];
		BulletCrackSfx* bulletCrackSfx;
		char unknown40[0x10];
		const char* unknown50;
		const char* unknown58;
		const char* unknown60;
		SndWeaponReflectionDeltaTweaks* reflectionDeltaTweaks;
		WeaponSFXPackageSounds* sounds;
		WeaponSFXPackage* transientFallbackPackage;
		WeaponSFXPackage* unknown80;
		WeaponSFXPackageReactiveAudio* reactiveAudio;
		const char* unknown90;
		const char* unknown98;
		const char* unknownA0;
		const char* unknownA8;
		SndBankTransient* detailSoundBankNPC;
		SndBankTransient* detailSoundBankPlayer;
		SndBankTransient* unknownC0;
		SoundBankPackage* soundBankPackage;
		ReactiveAudioParams* reactiveAudioParams[2];
		char unknownE0[0x128];
	}; assert_sizeof(WeaponSFXPackage, 0x208); assert_offsetof(WeaponSFXPackage, sounds, 0x70); assert_offsetof(WeaponSFXPackage, reactiveAudioParams, 0xD0);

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
		unsigned int flags;
		unsigned int packedColorTint;
		unsigned int unknown58;
		float unknown5C;
		float alphaDissolveParms;
		unsigned short emissiveScale;
		unsigned short unknown66;
		unsigned int packedTemperatureBaseAndScale;
		unsigned short unknown6C[6];
		unsigned char textureAtlasRowCount;
		unsigned char textureAtlasColumnCount;
		unsigned char unknown7A;
		unsigned char unknown7B;
		char unknown7C[4];
	}; assert_sizeof(GfxDecalVolumeMaterial, 0x80);

	struct GfxDecalVolumeMask
	{
		XHash name;
		GfxImage* blendMap;
		unsigned int unknown10;
		unsigned int unknown14;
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

	enum GfxShaderLoadDefFlags : std::uint32_t
	{
		SHADER_LOAD_DEF_RESIDENT = 0x80000000,
	};

	struct GfxShaderLoadDef
	{
		char* program;
		unsigned int programSize;
		GfxShaderLoadDefFlags flags;
	}; assert_sizeof(GfxShaderLoadDef, 0x10);

	struct MaterialShaderProgram
	{
		void* shader;
		char unknown8[0x10];
		GfxShaderLoadDef loadDef;
		char unknown28[0x20];
	}; assert_sizeof(MaterialShaderProgram, 0x48);

	struct LibShaderFunction
	{
		std::uint64_t unknown0;
		std::uint64_t unknown8;
		std::uint8_t* program;
		unsigned int programSize;
		char unknown1C[0x3C];
	}; assert_sizeof(LibShaderFunction, 0x58);

	struct MaterialLibShader
	{
		XHash name;
		std::uint64_t unknown8;
		std::uint8_t* program;
		unsigned int programSize;
		char unknown1C[0x34];
		LibShaderFunction** functions;
		unsigned int functionCount;
		unsigned int unknown5C;
	}; assert_sizeof(MaterialLibShader, 0x60);

	struct ComputeShaderProgram
	{
		std::uint64_t unknown0[3];
		std::uint8_t* program;
		unsigned int programSize;
		char unknown24[0x44];
	}; assert_sizeof(ComputeShaderProgram, 0x68);

	struct ComputeShaderPrograms
	{
		ComputeShaderProgram* programs[3];
	}; assert_sizeof(ComputeShaderPrograms, 0x18);

	struct ComputeShader
	{
		XHash name;
		unsigned int unknown8;
		unsigned int unknown20Count;
		ComputeShaderPrograms* unknown10;
		ComputeShaderPrograms* unknown18;
		ComputeShaderPrograms** unknown20;
	}; assert_sizeof(ComputeShader, 0x28);

	struct MaterialVertexShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialVertexShader, 0x58);

	struct MaterialHullShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialHullShader, 0x58);

	struct MaterialDomainShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialDomainShader, 0x58);

	struct MaterialPixelShader
	{
		XHash name;
		const char* debugName;
		MaterialShaderProgram prog;
	}; assert_sizeof(MaterialPixelShader, 0x58);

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
		unsigned char unknown0[8];
	}; assert_sizeof(MaterialRenderTargetFormat, 0x8);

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

	struct MaterialShader
	{
		XHash name;
		std::uint64_t unknown8;
		void* shader;
		GfxShaderLoadDef loadDef;
		char unknown28[0x48];
	}; assert_sizeof(MaterialShader, 0x70);

	struct MaterialTechnique
	{
		XHash name;
		Packed128* pipelineStates;
		char unknown10[0x28];
		MaterialShader* shaders[5];
		MaterialRenderTargetFormat* renderTargetFormats;
		char unknown68[0x18];
		MaterialShaderArgument* args;
		char unknown88[0x36];
		unsigned char argCount;
		char unknownBF;
		unsigned char renderTargetFormatCount;
		char unknownC1[7];
	}; assert_sizeof(MaterialTechnique, 0xC8);

	struct TechniqueMask
	{
		unsigned __int64 mask[5];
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
		std::uint64_t unknown48;
	}; assert_sizeof(MaterialTechniqueSet, 0x50);

	struct MaterialTextureDef
	{
		unsigned char index;
		GfxImage* image;
	}; assert_sizeof(MaterialTextureDef, 0x10);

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

	enum MaterialUnknown18 : std::uint64_t
	{
		MATERIAL_UNKNOWN18_DECAL_VOLUME = 0x1000000,
	};

	struct MaterialBufferLayout
	{
		unsigned int unknown0[8];
	}; assert_sizeof(MaterialBufferLayout, 0x20);

	struct Material
	{
		XHash name;
		XHash unknown8;
		unsigned int unknown10;
		unsigned int unknown14;
		MaterialUnknown18 unknown18;
		union
		{
			MaterialTechniqueSet* techniqueSet;
			GfxDecalVolumeMaterial* decalVolumeMaterial;
		};
		unsigned short* textureSlots;
		GfxImage** textureTable;
		unsigned short* constantSlots;
		vec4_t* constantTable;
		MaterialBufferLayout* bufferLayout;
		Movie* movie;
		unsigned int unknown58;
		unsigned int layerCount;
		unsigned int bufferSize;
		unsigned char unknown64[4];
		unsigned char textureSlotCount;
		unsigned char constantSlotCount;
		unsigned char layerTextureCount;
		unsigned char layerConstantCount;
		unsigned char unknown6C;
		unsigned char textureCount;
		unsigned char constantCount;
		char unknown6F[9];
	}; assert_sizeof(Material, 0x78);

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

	struct StClutterSamplePoints
	{
		unsigned int sampleCount;
		vec2_t* samplePoints;
		GfxWrappedBuffer samplePointBuffer;
	}; assert_sizeof(StClutterSamplePoints, 0x50);

	enum StTerrainLayerFlags : std::uint32_t
	{
		ST_TERRAIN_LAYER_UNKNOWN200 = 0x200,
	};

	struct StTerrainLayerMaterial
	{
		Material* material;
		unsigned short* unknown8;
		char unknown10[0x28];
		unsigned char unknown38[3];
		char unknown3B;
		float texelScale;
		char unknown40[0x24];
		StTerrainLayerFlags flags;
		vec2_t uvScale;
		char unknown70[0x1C];
		float unknown8C[3];
		char unknown98[8];
		float unknownA0;
		char unknownA4[0x28];
		vec3_t tint;
		char unknownD8[0x24];
		float unknownFC[4];
		char unknown10C[0x120];
		unsigned short unknown22C;
		unsigned short unknown22E;
		unsigned int unknown230;
		unsigned int unknown234;
	}; assert_sizeof(StTerrainLayerMaterial, 0x238);
	assert_offsetof(StTerrainLayerMaterial, texelScale, 0x3C);
	assert_offsetof(StTerrainLayerMaterial, flags, 0x64);
	assert_offsetof(StTerrainLayerMaterial, tint, 0xCC);
	assert_offsetof(StTerrainLayerMaterial, unknownFC, 0xFC);
	assert_offsetof(StTerrainLayerMaterial, unknown22C, 0x22C);

	struct StTerrainClutterMaterial
	{
		Material* material;
		char unknown8[0x40];
	}; assert_sizeof(StTerrainClutterMaterial, 0x48);

	struct StTerrainClutterLayer9
	{
		char unknown0[0x74];
	}; assert_sizeof(StTerrainClutterLayer9, 0x74);

	struct StTerrainSurfaceClutterLayer
	{
		char unknown0[0x1C];
		unsigned int entryCount;
		StTerrainClutterLayer9* entries;
		char unknown28[8];
		DataBlob blob;
		unsigned int unknown58;
		unsigned int unknown60Count;
		unsigned short* unknown60;
		char unknown68[8];
	}; assert_sizeof(StTerrainSurfaceClutterLayer, 0x70);

	struct StTerrainSurfaceUnknown18
	{
		char unknown0[0x20];
	}; assert_sizeof(StTerrainSurfaceUnknown18, 0x20);

	struct StTerrainSurfaceUnknown180Entry
	{
		unsigned short* data;
		unsigned int count;
		char unknownC[4];
	}; assert_sizeof(StTerrainSurfaceUnknown180Entry, 0x10);

	struct StTerrainSurfaceUnknown180
	{
		StTerrainSurfaceUnknown180Entry* entries;
		unsigned int entryCount;
		char unknownC[4];
	}; assert_sizeof(StTerrainSurfaceUnknown180, 0x10);

	struct StTerrainSurfaceUnknown190
	{
		char unknown0[0x40];
	}; assert_sizeof(StTerrainSurfaceUnknown190, 0x40);

	struct StTerrainSurface
	{
		DataBlob* blobs0;
		DataBlob* blobs1;
		unsigned int blob0Count;
		unsigned int blob1Count;
		StTerrainSurfaceUnknown18* unknown18;
		std::uint64_t* unknown20;
		unsigned int unknown18Count;
		unsigned int unknown20Count;
		unsigned int* unknown30;
		unsigned int* unknown38;
		unsigned int unknown30Count;
		unsigned int unknown38Count;
		char unknown48[0xC];
		unsigned int highLODIndexCount;
		char unknown58[0x8];
		unsigned short* highLODIndices;
		char unknown68[0x74];
		unsigned int layerMaterialCount;
		unsigned int clutterMaterialCount;
		char unknownE4[0x4];
		StTerrainLayerMaterial* layerMaterials;
		StTerrainClutterMaterial* clutterMaterials;
		char unknownF8[0x4C];
		unsigned int unknown148Count;
		unsigned short* unknown148;
		char unknown150[0x4];
		unsigned int unknown158Count;
		unsigned short* unknown158;
		unsigned short* unknown160;
		char unknown168[0x4];
		unsigned int unknown170BitCount;
		unsigned int* unknown170;
		StTerrainSurfaceUnknown180 unknown178;
		StTerrainSurfaceUnknown190* unknown188;
		unsigned int unknown188Count;
		unsigned int clutterLayerCount;
		StTerrainSurfaceClutterLayer* clutterLayers;
	}; assert_sizeof(StTerrainSurface, 0x1A0);

	struct StTerrainMaterialEntry
	{
		GfxShaderLoadDef loadDef;
		char unknown10[0x20];
	}; assert_sizeof(StTerrainMaterialEntry, 0x30);

	struct StTerrainMaterialEntry20
	{
		unsigned short unknown0[4];
		unsigned short unknown8;
		unsigned short unknownA;
		unsigned char unknownC;
		unsigned char unknownD;
		unsigned char unknownE;
		unsigned char unknownF;
		unsigned char unknown10;
		unsigned char unknown11;
		unsigned short unknown12;
		unsigned short unknown14;
		unsigned short unknown16;
		unsigned short unknown18;
		unsigned short imageIndices[8];
	}; assert_sizeof(StTerrainMaterialEntry20, 0x2A);

	struct StTerrainMaterials
	{
		StTerrainMaterialEntry* entries;
		Material** materials;
		StTerrainMaterialEntry20* unknown10;
		unsigned int materialCount;
		unsigned short entryCount;
		unsigned short unknown1E;
	}; assert_sizeof(StTerrainMaterials, 0x20);

	struct StTerrainBlobSet
	{
		DataBlob* blobs[3];
	}; assert_sizeof(StTerrainBlobSet, 0x18);

	struct StTerrainImageGroup
	{
		StTerrainBlobSet* sets;
		GfxImage* images[3];
		GfxImage* image;
		unsigned int setCount;
		unsigned int unknown2C;
	}; assert_sizeof(StTerrainImageGroup, 0x30);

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

	struct StTerrainUnknown1C
	{
		char unknown0[0x1C];
	}; assert_sizeof(StTerrainUnknown1C, 0x1C);

	struct StTerrainMaterialEntryList
	{
		StTerrainMaterialEntry* entries;
		unsigned short count;
		char unknownA[0x6];
	}; assert_sizeof(StTerrainMaterialEntryList, 0x10);

	struct StTerrainUnknown228
	{
		char unknown0[0x50];
	}; assert_sizeof(StTerrainUnknown228, 0x50);

	struct StTerrainUnknown2C8
	{
		char unknown0[0x18];
		std::uint64_t unknown20Count;
		vec3_t* unknown20;
	}; assert_sizeof(StTerrainUnknown2C8, 0x28);

	struct StTerrain
	{
		XHash name;
		bool unknown8;
		unsigned char unknown9;
		bool unknownA;
		char unknownB;
		bool unknownC;
		bool unknownD;
		bool unknownE;
		bool unknownF;
		bool unknown10;
		char unknown11;
		bool unknown12;
		char unknown13[5];
		StTerrainSurface surface;
		StTerrainMaterials materials;
		char unknown1D8[0x4];
		unsigned int imageGroupCount;
		StTerrainImageGroup* imageGroups;
		unsigned short* unknown1E8;
		unsigned int unknown1E8Count;
		unsigned int unknown1F8Count;
		StTerrainUnknownB0* unknown1F8;
		float unknown200;
		char unknown204[0x4];
		StTerrainMaterialEntryList unknown208;
		unsigned int decalMaterialCount;
		char unknown21C[0x4];
		Material** decalMaterials;
		StTerrainUnknown228* unknown228;
		unsigned int* unknown230;
		unsigned int decalMaskCount;
		char unknown23C[0x4];
		GfxDecalVolumeMask** decalMasks;
		std::uint64_t* unknown248;
		unsigned int* unknown250;
		char unknown258[0x10];
		Bounds unknown268[2];
		unsigned int flattenedImagesCount;
		char unknown29C[0x4];
		GfxImage** flattenedImages;
		StTerrainSamplePoints clutterSamplePoints;
		std::uint64_t unknown2C8Count;
		StTerrainUnknown2C8* unknown2C8;
		unsigned int unknown2D8Count;
		char unknown2D4[0x4];
		StTerrainUnknownB0* unknown2D8;
		char unknown2E0[0x5C];
		char unknown33C[0x4];
		float minHeight;
		float maxHeight;
		unsigned int unknown350Count;
		char unknown34C[0x4];
		StTerrainUnknown1C* unknown350;
		GfxImage* unknown358;
		float unknown360[3];
		char unknown36C[0xC];
		GfxImage* unknown378;
	}; assert_sizeof(StTerrain, 0x380);
	assert_offsetof(StTerrain, surface, 0x18);
	assert_offsetof(StTerrain, unknown268, 0x268);
	assert_offsetof(StTerrain, minHeight, 0x340);
	assert_offsetof(StTerrain, unknown360, 0x360);

	struct LoadDefSet
	{
		GfxShaderLoadDef* loadDefs;
		char* unknown8;
		unsigned int loadDefCount;
		unsigned int unknown18Count;
		std::uint64_t* unknown18;
		char unknown20[8];
	}; assert_sizeof(LoadDefSet, 0x28);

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
		unsigned long long* unknown0;
		unsigned char unknown0Count;
		char unknown9[3];
		unsigned int unknown10Size;
		char* unknown10;
		CurveKeyData* keyData;
	}; assert_sizeof(CurveChannel, 0x20);

	struct Curve
	{
		char unknown0[8];
		CurveChannel* channels;
		unsigned char channelCount;
		char unknown11[7];
		XHash name;
	}; assert_sizeof(Curve, 0x20); assert_offsetof(Curve, name, 0x18);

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

	struct BoneToggleParams;

	struct XAnimDynamicBoneProperties
	{
		std::uint64_t boneName;
		int parentDynamicBoneIndex;
		int dynamicBoneChainRootIndex;
		float chainLength;
		float invMass;
		vec3_t centerOfMass;
		float invInertiaTensor;
		vec3_t twistAxis;
		float minTwistAngle;
		float maxTwistAngle;
		char unknown3C[0x34];
		vec4_t localBasePoseQuat;
		vec3_t localBasePoseTrans;
		char unknown8C[0x24];
		char unknownB0[0x10];
		unsigned char unknownC0[2];
		unsigned char unknownC2;
		unsigned char unknownC3[0x9];
		char unknownCC[0x20];
		char unknownEC[0xC];
		char unknownF8[0x18];
		XAnimDynamicBoneNoise noise;
		char unknown1B8[0x10];
		BoneToggleParams* boneToggleParams;
		char unknown1D0[8];
	}; assert_sizeof(XAnimDynamicBoneProperties, 0x1D8);

	struct XAnimCollidableBone
	{
		std::uint64_t boneName;
		unsigned int firstCollisionShapeIndex;
		unsigned int numCollisionShapes;
	}; assert_sizeof(XAnimCollidableBone, 0x10);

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
		char unknown8[8];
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
		std::uint64_t* pinConstraintBoneNames;
	}; assert_sizeof(XAnimDynamicBones, 0x60);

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
		ReactiveMotionModelPartTweaks* modelPartTweaks;
		std::uint64_t* unknown8;
		unsigned char* unknown10;
		char unknown18[0x18];
		unsigned char numParts;
		unsigned char unknown31;
		char unknown32[6];
	}; assert_sizeof(ReactiveMotionModelInfo, 0x38);
	assert_offsetof(ReactiveMotionModelInfo, numParts, 0x30);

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

	struct ExtentBounds
	{
		vec3_t mins;
		vec3_t maxs;
	};

	struct MdaoVolume
	{
		char unknown0[0x20];
		DataBlob data;
	}; assert_sizeof(MdaoVolume, 0x48);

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
		XMODEL_FLAG_STREAMED_IMAGES = 0x2000000,
	};

	struct RagdollAsset;
	struct PhysicsBoneGraphUnknown8
	{
		char unknown0[0x18];
	}; assert_sizeof(PhysicsBoneGraphUnknown8, 0x18);

	struct PhysicsBoneGraphUnknown18
	{
		std::uint64_t* unknown0;
		char unknown8[8];
		unsigned short unknown0Count;
		char unknown12[6];
	}; assert_sizeof(PhysicsBoneGraphUnknown18, 0x18);

	struct PhysicsBoneGraph
	{
		XHash name;
		PhysicsBoneGraphUnknown8* unknown8;
		unsigned short* unknown10;
		PhysicsBoneGraphUnknown18* unknown18;
		unsigned short unknown8Count;
		unsigned short unknown10Count;
		char unknown24[2];
		unsigned short unknown18Count;
	}; assert_sizeof(PhysicsBoneGraph, 0x28);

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

	struct XModelDeformerWeights
	{
		unsigned short unknown0;
		unsigned short count;
		char unknown4[4];
		unsigned short* unknown8;
		unsigned int* unknown10;
		float* unknown18;
		float* unknown20;
		unsigned char* unknown28;
		float* unknown30;
	}; assert_sizeof(XModelDeformerWeights, 0x38);

	struct XModelDeformerMatrix
	{
		unsigned short unknown0;
		unsigned short count;
		char unknown4[4];
		unsigned short* unknown8;
		float* unknown10;
	}; assert_sizeof(XModelDeformerMatrix, 0x18);

	struct XModelDeformerIndices
	{
		unsigned short count;
		unsigned short unknown2;
		char unknown4[4];
		unsigned int* unknown8;
		unsigned char* unknown10;
		unsigned short* unknown18;
	}; assert_sizeof(XModelDeformerIndices, 0x20);

	struct XModelDeformerLayer
	{
		XModelDeformerWeights* weights;
		XModelDeformerMatrix* matrix;
		XModelDeformerIndices* indices;
	}; assert_sizeof(XModelDeformerLayer, 0x18);

	struct XModelDeformerGroup
	{
		unsigned short unknown0;
		unsigned short layerCount;
		char unknown4[4];
		XModelDeformerLayer* layers;
	}; assert_sizeof(XModelDeformerGroup, 0x10);

	struct XModelDeformer
	{
		unsigned short groupCount;
		unsigned short unknown10Count;
		char unknown4[4];
		XModelDeformerGroup* groups;
		unsigned int* unknown10;
		unsigned int* unknown18;
		unsigned short* unknown20;
		unsigned short unknown20Count;
		char unknown2A[6];
	}; assert_sizeof(XModelDeformer, 0x30);

	struct XModelSkeleton
	{
		unsigned char numBones;
		unsigned char numRootBones;
		unsigned char numAimAssistBones;
		unsigned char numUnknown48;
		unsigned short numUnknown10;
		unsigned short numClientBones;
		char unknown8[8];
		unsigned short* unknown10;
		vec3_t* unknown18;
		char (*unknown20)[16];
		std::uint64_t* unknown28;
		XAnimProceduralBones* proceduralBones;
		XAnimDynamicBones* dynamicBones;
		std::uint64_t* aimAssistBones;
		std::uint64_t* unknown48;
		unsigned short* parentList;
		short* quats;
		float* trans;
		unsigned char* partClassification;
		DObjAnimMat* baseMat;
		std::uint64_t* boneNames;
		XBoneInfo* boneInfo;
		XModelDeformer* deformer;
		XAnimUnknown78* unknown90;
	}; assert_sizeof(XModelSkeleton, 0x98);

	struct XModelPhysics
	{
		unsigned char numClothAssets;
		unsigned char physicsUseCategory;
		char unknown2[6];
		union
		{
			PhysicsAsset* physicsAsset;
			RagdollAsset* ragdollAsset;
		};
		PhysicsFXShape* physicsFXShape;
		XModelDetailCollision* detailCollision;
		PhysicsBoneGraph* physicsBoneGraph;
		ClothAsset** clothAssets;
		char* unknown30;
	}; assert_sizeof(XModelPhysics, 0x38);

	struct CharCollBounds;
	struct MLDeformerBinding;

	struct XModelMLDeformers
	{
		MLDeformerBinding** bindings;
		char unknown8[4];
		unsigned char bindingCount;
		char unknownD[3];
	}; assert_sizeof(XModelMLDeformers, 0x10);

	struct XModel
	{
		XHash hash;
		const char* name;
		unsigned short numsurfs;
		unsigned char numLods;
		unsigned char unknown13;
		unsigned short unknown14;
		unsigned short mdaoVolumeCount;
		unsigned char unknown18;
		unsigned char physicsUseCategory;
		unsigned char unknown1A;
		unsigned char unknown1B;
		unsigned int flags;
		int contents;
		float scale;
		float radius;
		float unknown2C;
		Bounds bounds;
		unsigned int unknown48;
		unsigned int lgvData;
		float unknown50;
		char unknown54[4];
		unsigned char* noScalePartBits;
		XModelSkeleton* skeleton;
		XModelPhysics* physics;
		ScriptableDef* scriptableMoverDef;
		CharCollBounds* charCollBounds;
		ReactiveMotionModelInfo* reactiveMotionInfo;
		Material** materialHandles;
		XModelLodInfo* lodInfo;
		float* himipRadiusInvSq;
		char unknownA0[8];
		MdaoVolume* mdaoVolumes;
		XModelDecalVolumesInfo* decalVolumesInfo;
		MaterialAnimation* materialAnimation;
		char* unknownC0;
		XModelBlendMapInfo* blendMapInfo;
		XModelMLDeformers* mlDeformers;
	}; assert_sizeof(XModel, 0xD8);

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
		ParticleEmitterDef* emitterDefs;
		int version;
		int numEmitters;
		char unknown18[0x26];
		unsigned short numScriptStrings;
		scr_string_t* scriptStrings;
		char unknown48[8];
		ParticleSystemGraph graph;
	}; assert_sizeof(ParticleSystemDef, 0x80);
	assert_offsetof(ParticleSystemDef, numEmitters, 0x14);
	assert_offsetof(ParticleSystemDef, numScriptStrings, 0x3E);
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
		USE_SPAWN_POS = 0x20,
		USE_SPAWN_QUAT = 0x40,
		USE_SIZE = 0x80,
		USE_EMISSIVE = 0x100,
		USE_PARENT_VELOCITY = 0x200,
		USE_CHILD_SYSTEM = 0x400,
		USE_SPAWN_TIME = 0x800,
		USE_LIFE = 0x1000,
		USE_STATE = 0x2000,
		USE_RANDOM_SEED = 0x4000,
		USE_FLAGS = 0x8000,
		USE_MODULE_TESTS = 0x10000,
		USE_HANDLE = 0x20000,
		USE_INTENSITY = 0x40000,
		USE_TEMPERATURE = 0x80000,
		USE_CAMERA_DISTANCE = 0x100000,
		USE_INHERIT_PERCENTAGE = 0x200000,
		USE_RAY_CAST_HANDLE = 0x400000,
		USE_ATLAS_INDEX = 0x800000,
		USE_VECTOR_FIELD_SCALE = 0x1000000,
		USE_LIGHTING_FRAC = 0x2000000,
		USE_PREV_PLACEMENT = 0x4000000,
		USE_SHADER_PARAMS = 0x8000000,
		CHECK_FIELD_COUNT = 0x8000001,
		USE_ALL = 0xFFFFFFF,
		USE_BASE = 0x192F8FF,
		USE_EMISSIVE_CURVES = 0x2040100,
	};

	struct ParticleEmitterProperties
	{
		char unknown0[0x20];
		ParticleCurveDef fadeCurveDef;
		char unknown30[0x20];
		std::uint64_t flags;
		float unknown58;
		unsigned int unknown5C;
		unsigned int unknown60;
		float unknown64;
		unsigned int unknown68;
		unsigned int unknown6C;
	}; assert_sizeof(ParticleEmitterProperties, 0x70);

	struct ParticleEmitterDef
	{
		ParticleEmitterProperties* properties;
		ParticleStateDef* stateDefs;
		char unknown10[8];
		int numStates;
		char unknown1C[4];
		float particleLife[2];
		char unknown28[0x27];
		unsigned char numUnknown50;
		unsigned short (*unknown50)[5];
		unsigned int* unknown58;
		int numUnknown58;
		char unknown64[0xC];
	}; assert_sizeof(ParticleEmitterDef, 0x70);

	enum ParticleElementType : std::uint32_t
	{
		PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE = 0,
		PARTICLE_ELEMENT_TYPE_BEAM = 1,
		PARTICLE_ELEMENT_TYPE_DECAL = 2,
		PARTICLE_ELEMENT_TYPE_FLARE = 4,
		PARTICLE_ELEMENT_TYPE_GEO_TRAIL = 5,
		PARTICLE_ELEMENT_TYPE_LIGHT_OMNI = 7,
		PARTICLE_ELEMENT_TYPE_LIGHT_SPOT = 8,
		PARTICLE_ELEMENT_TYPE_MAYHEM = 9,
		PARTICLE_ELEMENT_TYPE_MODEL = 10,
		PARTICLE_ELEMENT_TYPE_ORIENTED_SPRITE = 11,
		PARTICLE_ELEMENT_TYPE_RUNNER = 12,
		PARTICLE_ELEMENT_TYPE_TAIL = 13,
		PARTICLE_ELEMENT_TYPE_VECTOR_FIELD = 14,
		PARTICLE_ELEMENT_TYPE_VOLUMETRIC = 15,
	};

	enum ParticleStateDefFlags : std::uint64_t
	{
		PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE = 0x4,
		PARTICLE_STATE_DEF_FLAG_HAS_EMISSIVE = 0x400000,
		PARTICLE_STATE_DEF_FLAG_HAS_INTENSITY = 0x800000,
		PARTICLE_STATE_DEF_FLAG_PLAY_SOUNDS = 0x8000000,
		PARTICLE_STATE_DEF_FLAG_HAS_LIGHTING_FRACTION = 0x40000000000,
		PARTICLE_STATE_DEF_FLAG_HAS_SIZE_CURVE = 0x8000000000,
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

	enum ParticleModuleFlags : std::uint32_t
	{
		PARTICLE_MODULE_FLAG_DISABLED = 0x1,
		PARTICLE_MODULE_FLAG_RANDOM_CURVES = 0x10,
		PARTICLE_MODULE_FLAG_AXIS_CURVES = 0x20,
		PARTICLE_MODULE_FLAG_UNKNOWN_80 = 0x80,
	};

	enum ParticleModuleType : std::uint16_t
	{
		PARTICLE_MODULE_INIT_ATLAS = 0x0,
		PARTICLE_MODULE_INIT_ATTRIBUTES = 0x1,
		PARTICLE_MODULE_INIT_DECAL = 0x4,
		PARTICLE_MODULE_INIT_DISMEMBER = 0x5,
		PARTICLE_MODULE_INIT_FLARE = 0x6,
		PARTICLE_MODULE_COMPUTE = 0x7,
		PARTICLE_MODULE_INIT_LIGHT = 0x10,
		PARTICLE_MODULE_INIT_MATERIAL = 0x11,
		PARTICLE_MODULE_INIT_MAYHEM = 0x12,
		PARTICLE_MODULE_INIT_MODEL = 0x14,
		PARTICLE_MODULE_INIT_PARTICLE_SIM = 0x17,
		PARTICLE_MODULE_INIT_RUNNER = 0x1D,
		PARTICLE_MODULE_INIT_SPAWN_SHAPE_MESH = 0x24,
		PARTICLE_MODULE_INIT_VECTOR_FIELD = 0x2A,
		PARTICLE_MODULE_COLOR_GRAPH = 0x30,
		PARTICLE_MODULE_EMISSIVE_GRAPH = 0x33,
		PARTICLE_MODULE_PHYSICS_FX = 0x3A,
		PARTICLE_MODULE_SIZE_GRAPH = 0x41,
	};

	struct ParticleModule
	{
		unsigned int flags;
	}; assert_sizeof(ParticleModule, 0x4);

	struct ParticleLinkedAssetListDef
	{
		ParticleLinkedAssetDef* assetList;
		int numAssets;
	}; assert_sizeof(ParticleLinkedAssetListDef, 0x10);

	struct ParticleModuleAngleGraph
	{
		unsigned int flags;
		unsigned int unknown4;
		ParticleCurveDef* curves;
		float scales[6];
		char unknown28[8];
	}; assert_sizeof(ParticleModuleAngleGraph, 0x30);

	struct ParticleModuleInitDecal
	{
		unsigned int flags;
		char unknown4[8];
		unsigned int decalFlags;
		ParticleLinkedAssetListDef linkedAssets;
		char unknown20[0x10];
	}; assert_sizeof(ParticleModuleInitDecal, 0x30);

	struct ParticleModuleVectors
	{
		float (*vectors)[4][4];
		unsigned int count;
		char unknownC[4];
	}; assert_sizeof(ParticleModuleVectors, 0x10);

	struct ParticleModuleLight
	{
		Gobo* gobo;
		char* goboData;
		Movie* movie;
		GfxLightDef* lightDef;
	}; assert_sizeof(ParticleModuleLight, 0x20);

	struct ParticleModuleInitLight
	{
		unsigned int flags;
		unsigned int unknown4;
		char unknown8[8];
		ParticleModuleLight light;
		float unknown30[4];
		float radius;
		float bulbRadius;
		float unknown48[2];
		float cosHalfFovOuter;
		float cosHalfFovInner;
		float unknown58;
		unsigned int lightFlags;
		float unknown60;
		float unknown64;
		float unknown68[3];
		int unknown74;
		float intensity;
		float unknown7C;
		float unknown80[2];
		char unknown88[0xC];
		float unknown94[2];
		char unknown9C[8];
		char unknownA4;
		std::uint8_t lightType;
		bool unknownA6;
		bool unknownA7;
		bool unknownA8;
		char unknownA9[3];
		char unknownAC;
		bool unknownAD;
		char unknownAE[2];
	}; assert_sizeof(ParticleModuleInitLight, 0xB0);

	struct ParticleModuleInitMaterial
	{
		char unknown0[0x10];
		ParticleLinkedAssetListDef linkedAssets;
		char unknown20[0x5C];
		float unknown7C;
		char unknown80[0x5C];
		unsigned int unknownDC;
		char unknownE0[0x10];
		float unknownF0;
		float unknownF4;
		float unknownF8;
		unsigned short textureWidth;
		unsigned short textureHeight;
		char unknown100[0x20];
	}; assert_sizeof(ParticleModuleInitMaterial, 0x120);

	struct ParticleSimulationDef
	{
		unsigned int flags;
		unsigned int curveMask;
		unsigned int unknown8;
		unsigned short unknownC;
		unsigned short unknownE;
		unsigned int unknown10;
		unsigned int unknown14;
		float unknown18[3];
		float unknown24[3];
		float unknown30[3];
		float unknown3C[3];
		float unknown48[2];
		unsigned int unknown50;
		unsigned short unknown54;
		unsigned short unknown56;
		unsigned short unknown58[2];
		unsigned short unknown5C[2];
		unsigned short unknown60[2];
		unsigned short unknown64[3];
		unsigned short unknown6A;
		unsigned int unknown6C;
		float unknown70;
		unsigned short unknown74[2];
		char unknown78[0x60];
		unsigned short unknownD8;
		unsigned short lastFrame;
		char unknownDC[0x60];
		unsigned short unknown13C[2];
		unsigned short color[4];
		unsigned short colorDelta[4];
		char unknown150[0xC];
	}; assert_sizeof(ParticleSimulationDef, 0x15C);

	struct ParticleSimulationCurve
	{
		unsigned short flags;
		unsigned short scaleOffset;
		unsigned short sampleOffset;
		unsigned short numSamples;
	}; assert_sizeof(ParticleSimulationCurve, 0x8);

	struct ParticleSimulationLimits
	{
		vec3_t velocityMin;
		vec3_t velocityMax;
		vec3_t sizeMin;
		vec3_t sizeMax;
	}; assert_sizeof(ParticleSimulationLimits, 0x30);

	struct ParticleModuleCompute
	{
		unsigned int flags;
		unsigned int mode;
		unsigned int unknown8;
		unsigned int unknownC;
		unsigned int unknown10;
		char unknown14[0x1C];
		std::uint8_t* simulationData;
		std::uint8_t* simulationScales;
		std::uint8_t* unknown40;
		unsigned int simulationDataSize;
		unsigned int simulationScalesSize;
		unsigned int unknown40Size;
		char unknown54[8];
		float unknown5C;
	}; assert_sizeof(ParticleModuleCompute, 0x60);

	struct ParticleModuleUnknown8
	{
		unsigned int flags;
		float unknown4[3];
		float unknown10[6];
		unsigned short unknown28;
		unsigned short options;
		char unknown2C;
		bool unknown2D;
		char unknown2E[2];
	}; assert_sizeof(ParticleModuleUnknown8, 0x30);

	struct ParticleModuleUnknown1A
	{
		unsigned int flags;
		std::uint8_t unknown4;
		bool options[3];
		unsigned int unknown8;
		float unknownC;
		char unknown10[0x10];
	}; assert_sizeof(ParticleModuleUnknown1A, 0x20);

	struct ParticleModuleUnknown45
	{
		char unknown0[0x10];
		bool unknown10;
		bool unknown11;
		char unknown12[6];
		ParticleCurveDef* curves;
		float unknown20[8];
	}; assert_sizeof(ParticleModuleUnknown45, 0x40);

	struct ParticleModuleDef
	{
		union
		{
			std::uint8_t* moduleData;
			ParticleModule* module;
			ParticleModuleInitDecal* decal;
			ParticleModuleCompute* compute;
			ParticleModuleUnknown8* module8;
			ParticleModuleInitLight* light;
			ParticleModuleInitMaterial* material;
			ParticleModuleUnknown1A* module1A;
			ParticleModuleUnknown45* module45;
			ParticleModuleAngleGraph* angleGraph;
		};
		unsigned short (*unknown8)[5];
		unsigned char numUnknown8;
		char unknown11;
		std::uint16_t moduleType;
		char unknown14[0xC];
	}; assert_sizeof(ParticleModuleDef, 0x20);

	struct ParticlePhysicsFXData
	{
		PhysicsFXPipeline* physicsFXPipeline;
		PhysicsFXShape* physicsFXShape;
	}; assert_sizeof(ParticlePhysicsFXData, 0x10);

	union ParticleLinkedAssetDef
	{
		Material* material;
		XModel* model;
		ParticleSystemDef* particleSystem;
		MayhemData* mayhem;
		ParticlePhysicsFXData physicsFXData;
		FxParticleSimAnimation* particleSim;
		VectorField* vectorField;
		LensFlare* lensFlare;
	}; assert_sizeof(ParticleLinkedAssetDef, 0x10);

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
		unsigned int quatStride;
		unsigned int posStride;
		unsigned int totalCompressedQuatFrames;
		unsigned int totalCompressedPosFrames;
		char* diskQuat;
		char* diskPos;
		unsigned short* diskQuatFrames;
		unsigned short* diskPosFrames;
		unsigned short* numDiskQuatFrames;
		unsigned short* numDiskPosFrames;
		MayhemTransBounds* transBounds;
	}; assert_sizeof(MayhemAnimFramesSplineCompressed, 0x48);

	struct MayhemAnimFramesUncompressed
	{
		unsigned int quatStride;
		unsigned int posStride;
		char* diskQuat;
		char* diskPos;
		MayhemTransBounds* transBounds;
	}; assert_sizeof(MayhemAnimFramesUncompressed, 0x20);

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
		char unknown10[0x8];
	}; assert_sizeof(MayhemDataKeysUncompressed, 0x18);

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
		XAnimTypedNotify* notify;
		MayhemDataChannelsUnion dataChannels;
	}; assert_sizeof(MayhemAnim, 0x38);

	struct MayhemObject
	{
		unsigned int modelIndex;
		unsigned int animIndex;
	}; assert_sizeof(MayhemObject, 0x8);

	struct MayhemData
	{
		XHash name;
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
		char unknown10[8];
		unsigned int soundBankCount;
		unsigned int unknown1C;
	}; assert_sizeof(SoundBankListDef, 0x20);

	struct FootstepVFX;
	struct XCompositeModelDef;
	struct ScriptableEventDef;
	struct ScriptablePartDef;

	struct XCompositeSubmodel
	{
		char unknown0[0x38];
		XModel* model;
	}; assert_sizeof(XCompositeSubmodel, 0x40);

	struct XCompositeModelPart
	{
		XModel* model;
		char unknown8[0x30];
	}; assert_sizeof(XCompositeModelPart, 0x38);

	struct XCompositeSubCompositeModel
	{
		char unknown0[0x38];
		XCompositeModelDef* compositeModel;
	}; assert_sizeof(XCompositeSubCompositeModel, 0x40);

	struct XCompositeModelDataBlob
	{
		char unknown0[0x20];
		DataBlob blob;
	}; assert_sizeof(XCompositeModelDataBlob, 0x48);

	struct XCompositeModelDef
	{
		XHash name;
		const char* unknown8;
		XCompositeSubmodel* submodels;
		XCompositeModelPart* parts;
		XCompositeSubCompositeModel* subCompositeModels;
		XCompositeModelDataBlob* dataBlobs;
		unsigned short numDataBlobs;
		unsigned short numParts;
		unsigned short numSubmodels;
		char unknown36[2];
	}; assert_sizeof(XCompositeModelDef, 0x38);

	enum weapClass_t : std::int32_t
	{
		WEAPCLASS_RIFLE = 0x0,
		WEAPCLASS_SNIPER = 0x1,
		WEAPCLASS_MG = 0x2,
		WEAPCLASS_SMG = 0x3,
		WEAPCLASS_SPREAD = 0x4,
		WEAPCLASS_PISTOL = 0x5,
		WEAPCLASS_GRENADE = 0x6,
		WEAPCLASS_ROCKETLAUNCHER = 0x7,
		WEAPCLASS_TURRET = 0x8,
		WEAPCLASS_THROWINGKNIFE = 0x9,
		WEAPCLASS_NON_PLAYER = 0xA,
		WEAPCLASS_ITEM = 0xB,
		WEAPCLASS_BEAM = 0xC,
		WEAPCLASS_BALL = 0xD,
		WEAPCLASS_NONE = 0xE,
		WEAPCLASS_NUM = 0xF,
	};

	struct ScriptableEventDef;
	struct CalloutMarkerPing;
	struct XAnim_s;

	enum ScriptableStateType : std::uint32_t
	{
		SCRIPTABLE_STATE_SIMPLE = 0x0,
		SCRIPTABLE_STATE_HEALTH = 0x1,
		SCRIPTABLE_STATE_SCRIPTED = 0x2,
		SCRIPTABLE_STATE_USABLE = 0x3,
		SCRIPTABLE_STATE_UNKNOWN_4 = 0x4,
	};

	enum ScriptableEventType : std::uint16_t
	{
		SCRIPTABLE_EVENT_CONDITION = 0x4,
		SCRIPTABLE_EVENT_RANDOM = 0x5,
		SCRIPTABLE_EVENT_COLLISION = 0x8,
		SCRIPTABLE_EVENT_UNKNOWN_9 = 0x9,
		SCRIPTABLE_EVENT_SPAWN_MODEL = 0xA,
		SCRIPTABLE_EVENT_ANIMATION = 0xB,
		SCRIPTABLE_EVENT_UNKNOWN_E = 0xE,
		SCRIPTABLE_EVENT_NOTETRACK = 0xF,
		SCRIPTABLE_EVENT_PFX = 0x11,
		SCRIPTABLE_EVENT_SOUND = 0x12,
		SCRIPTABLE_EVENT_EXPLOSION = 0x13,
		SCRIPTABLE_EVENT_CLIENT_VIEW_SELECTOR = 0x1E,
		SCRIPTABLE_EVENT_APPLY_FORCE = 0x23,
		SCRIPTABLE_EVENT_APPLY_ANGULAR_FORCE = 0x24,
		SCRIPTABLE_EVENT_UNKNOWN_28 = 0x28,
	};

	enum ScriptableEventParamType : std::uint32_t
	{
		SCRIPTABLE_EVENT_PARAM_LIST = 0x2,
		SCRIPTABLE_EVENT_PARAM_STRING = 0x3,
	};

	enum ScriptableModelDataType : std::uint8_t
	{
		SCRIPTABLE_MODEL_DATA_MODEL = 0x1,
		SCRIPTABLE_MODEL_DATA_COMPOSITE_MODEL = 0x2,
	};

	struct ScriptableEventParam;
	struct ScriptableEventNoteTrack;
	struct ImpactFxTable;

	struct ScriptableEventParamList
	{
		unsigned int unknown0;
		unsigned int numParams;
		ScriptableEventParam* params;
	}; assert_sizeof(ScriptableEventParamList, 0x10);

	struct ScriptableEventParam
	{
		ScriptableEventParamType type;
		char unknown4[4];
		union
		{
			ScriptableEventParamList list;
			const char* string;
		};
		char unknown18[0x10];
	}; assert_sizeof(ScriptableEventParam, 0x28);

	struct ScriptableEventConditionDef
	{
		unsigned int unknown0;
		unsigned int numParams;
		ScriptableEventParam* params;
		unsigned int eventACount;
		ScriptableEventDef* eventsA;
		unsigned int eventBCount;
		ScriptableEventDef* eventsB;
		char unknown30[8];
	}; assert_sizeof(ScriptableEventConditionDef, 0x38);

	struct ScriptableEventRandomDef
	{
		float threshold;
		unsigned int eventACount;
		ScriptableEventDef* eventsA;
		unsigned int eventBCount;
		ScriptableEventDef* eventsB;
		unsigned short eventStreamBufferOffsetServer;
		unsigned short eventStreamBufferOffsetClient;
	}; assert_sizeof(ScriptableEventRandomDef, 0x28);

	struct ScriptableEventAnimationDef
	{
		XAnimParts* animation;
		scr_string_t unknown8;
		char unknownC[0x1C];
		unsigned int eventAtEndCount;
		ScriptableEventDef* eventsAtEnd;
		char unknown38[0x10];
	}; assert_sizeof(ScriptableEventAnimationDef, 0x48);

	struct ScriptableEventNoteTrackDef
	{
		unsigned int noteTrackCount;
		ScriptableEventNoteTrack* noteTracks;
	}; assert_sizeof(ScriptableEventNoteTrackDef, 0x10);

	struct ScriptableEventClientViewSelectorDef
	{
		unsigned int event1pCount;
		ScriptableEventDef* events1p;
		unsigned int event3pCount;
		ScriptableEventDef* events3p;
		char unknown20[8];
	}; assert_sizeof(ScriptableEventClientViewSelectorDef, 0x28);

	struct ScriptableEventCollisionDef
	{
		bool unknown0[4];
		bool unknown4;
		bool unknown5[4];
		char unknown9[7];
		PhysicsAsset* physicsAsset;
		AIObstacle* aiObstacle;
		ScriptableModelDataType dataType;
		XModel* model;
	}; assert_sizeof(ScriptableEventCollisionDef, 0x30);

	struct ScriptableEventUnknown9Def
	{
		bool unknown0[4];
		bool unknown4;
		bool unknown5[4];
		char unknown9[7];
		PhysicsAsset* physicsAsset;
		AIObstacle* aiObstacle;
	}; assert_sizeof(ScriptableEventUnknown9Def, 0x20);

	struct ScriptableEventSpawnModelDef
	{
		bool unknown0[4];
		bool unknown4;
		bool unknown5[4];
		ScriptableModelDataType dataType;
		XModel* model;
	}; assert_sizeof(ScriptableEventSpawnModelDef, 0x18);

	struct ScriptableEventUnknownEDef
	{
		int unknown0;
		const char* unknown8;
		char unknown10[0x10];
	}; assert_sizeof(ScriptableEventUnknownEDef, 0x20);

	struct ScriptableEventPFXDef
	{
		char unknown0[4];
		unsigned char numUnknown28;
		unsigned char numUnknown18;
		char unknown6[0x12];
		std::uint64_t* unknown18;
		char unknown20[8];
		std::uint64_t* unknown28;
		char unknown30[8];
		const char* unknown38;
		char unknown40[0x28];
		const char* unknown68;
		ParticleSystemDef* effect;
		char unknown78[0x18];
		WeaponCompleteDef* weapon;
		char unknown98[8];
		ImpactFxTable* impactFxTable;
		char unknownA8[0xC];
		char unknownB4[4];
		char unknownB8[0x1C];
		char unknownD4[0x14];
	}; assert_sizeof(ScriptableEventPFXDef, 0xE8);

	struct ScriptableEventSoundDef
	{
		char unknown0[2];
		bool unknown2;
		char unknown3[2];
		bool unknown5;
		bool unknown6;
		bool unknown7;
		char unknown8[4];
		float unknownC;
		char unknown10[8];
		float unknown18;
		float unknown1C;
		float unknown20;
		char unknown24[0x1C];
		std::uint64_t soundAlias;
		char unknown48[0x18];
		MaterialSfxTable* materialSfxTable;
		std::uint64_t unknown68;
		char unknown70[8];
		WeaponCompleteDef* weapon;
		char unknown80[4];
		float unknown84;
		char unknown88[0xC];
		float unknown94;
		char unknown98[8];
		float unknownA0;
		unsigned int unknownA4;
		char unknownA8[8];
	}; assert_sizeof(ScriptableEventSoundDef, 0xB0);

	struct ScriptableEventExplosionDef
	{
		const char* tagName;
		std::uint64_t unknown8;
		unsigned int unknown10;
		char unknown14[0xC];
		WeaponCompleteDef* weapon;
		float unknown28[13];
		float unknown5C;
		float unknown60[5];
		bool unknown74[4];
		float unknown78;
		char unknown7C[8];
		float unknown84[3];
		char unknown90[0xC];
		bool unknown9C;
		bool unknown9D[2];
		char unknown9F[9];
	}; assert_sizeof(ScriptableEventExplosionDef, 0xA8);

	struct ScriptableEventApplyForceDef
	{
		unsigned int unknown0;
		bool unknown4;
		bool worldSpace;
		bool randomRange;
		vec3_t forcePos;
		vec3_t forceVector;
		vec3_t forcePos2;
		vec3_t forceVector2;
	}; assert_sizeof(ScriptableEventApplyForceDef, 0x38);

	struct ScriptableEventApplyAngularForceDef
	{
		unsigned int unknown0;
		bool unknown4;
		bool worldSpace;
		bool randomRange;
		vec3_t forceVector;
		vec3_t forceVector2;
	}; assert_sizeof(ScriptableEventApplyAngularForceDef, 0x20);

	struct ScriptableEventUnknown28Def
	{
		int unknown0;
		int unknown4;
		int unknown8;
		char unknownC[2];
		unsigned short eventStreamBufferOffset;
		char unknown10[4];
	}; assert_sizeof(ScriptableEventUnknown28Def, 0x14);
	assert_offsetof(ScriptableEventSoundDef, soundAlias, 0x40);
	assert_offsetof(ScriptableEventSoundDef, unknown98, 0x98);

	struct ScriptableEventDef
	{
		std::uint64_t unknown0;
		unsigned int unknown8;
		unsigned short type;
		char unknownE[2];
		std::uint8_t* data;
	}; assert_sizeof(ScriptableEventDef, 0x18);

	struct ScriptableMaterialPair
	{
		Material* from;
		Material* to;
	}; assert_sizeof(ScriptableMaterialPair, 0x10);

	struct ScriptableEventNoteTrack
	{
		scr_string_t notetrack;
		unsigned int numEvents;
		ScriptableEventDef* events;
	}; assert_sizeof(ScriptableEventNoteTrack, 0x10);

	struct ScriptableStateHealthDef
	{
		char unknown0[8];
		scr_string_t unknown8;
		char unknownC[0x24];
		float unknown30;
		char unknown34[0x18];
		float unknown4C;
		unsigned int unknown50;
		char unknown54[4];
		unsigned int unknown60Size;
		char unknown5C[4];
		unsigned char* unknown60;
		unsigned int numWeapons;
		char unknown6C[4];
		WeaponCompleteDef** weapons;
		unsigned int numUnknown80;
		char unknown7C[4];
		char (*unknown80)[16];
		char unknown88[0x18];
		char unknownA0[0xC];
		float unknownAC;
		char unknownB0[8];
	}; assert_sizeof(ScriptableStateHealthDef, 0xB8); assert_offsetof(ScriptableStateHealthDef, unknown60Size, 0x58);

	struct ScriptableStateScriptedDef
	{
		char unknown0[8];
		scr_string_t unknown8;
		char unknownC[4];
	}; assert_sizeof(ScriptableStateScriptedDef, 0x10);

	struct ScriptableStateUsableDef
	{
		char unknown0[8];
		scr_string_t unknown8;
		char unknownC[0x5C];
		const char* unknown68;
		const char* unknown70;
		const char* unknown78;
		GfxImage* image;
		char unknown88[0x30];
		scr_string_t unknownB8;
		char unknownBC[4];
	}; assert_sizeof(ScriptableStateUsableDef, 0xC0);

	struct ScriptableStateDef
	{
		std::uint64_t unknown0;
		unsigned int unknown8;
		unsigned int unknownC;
		unsigned int numEvents;
		char unknown14[4];
		ScriptableEventDef* events;
		ScriptableStateType type;
		char unknown24[4];
		union
		{
			ScriptableStateHealthDef* health;
			ScriptableStateScriptedDef* scripted;
			ScriptableStateUsableDef* usable;
			std::uint64_t* unknown4;
		};
	}; assert_sizeof(ScriptableStateDef, 0x30);

	struct ScriptableDamageTagOverride
	{
		const char* tag;
		char unknown8[8];
	}; assert_sizeof(ScriptableDamageTagOverride, 0x10);

	struct ScriptablePartDef
	{
		char unknown0[8];
		scr_string_t scrName;
		char unknownC[0x14];
		const char* tagName;
		char unknown28[8];
		unsigned int numStates;
		char unknown34[4];
		ScriptableStateDef* states;
		char unknown40[8];
		unsigned int numChildParts;
		char unknown4C[4];
		unsigned char* childParts;
		unsigned int numDamageTagOverrides;
		char unknown5C[4];
		ScriptableDamageTagOverride* damageTagOverrides;
		char unknown68[8];
	}; assert_sizeof(ScriptablePartDef, 0x70);

	struct ScriptableByteList
	{
		unsigned char* data;
		unsigned char count;
		char unknown9[7];
	}; assert_sizeof(ScriptableByteList, 0x10);

	struct ScriptableEventTableIds
	{
		std::uint64_t* values;
		unsigned char count;
		char unknown9[7];
	}; assert_sizeof(ScriptableEventTableIds, 0x10);

	struct ScriptableEventTableEntry
	{
		char unknown0[8];
		ScriptableEventTableIds* ids;
		unsigned short type;
		char unknown12[6];
	}; assert_sizeof(ScriptableEventTableEntry, 0x18);

	struct ScriptableEventTable
	{
		char unknown0[0xC];
		unsigned int numEntries;
		ScriptableEventTableEntry* entries;
		unsigned int numEvents;
		char unknown1C[4];
		ScriptableEventDef** events;
	}; assert_sizeof(ScriptableEventTable, 0x28);

	struct ScriptableDef
	{
		XHash name;
		scr_string_t unknown8;
		unsigned int unknown10Size;
		unsigned char* unknown10;
		char unknown18[2];
		unsigned char unknown1A;
		unsigned char unknown1B[4];
		char unknown1F;
		ScriptableDef* nextScriptableDef;
		unsigned int flags;
		char unknown2C[4];
		ScriptablePartDef* parts;
		ScriptableEventTable* eventTable;
		ScriptableByteList unknown40;
		ScriptableByteList unknown50;
		char unknown60[4];
		unsigned char numParts;
		unsigned char unknown65;
		unsigned char numServerParts;
		char unknown67;
		unsigned char* serverParts;
		unsigned int maxNumDynEntPartsBase;
		unsigned int unknown74;
		unsigned short eventStreamSizeRequiredServer;
		unsigned short eventStreamSizeRequiredClient;
		unsigned char usablePartCount;
		unsigned char unknown7D;
		char unknown7E[2];
		unsigned int ffMemCost;
		unsigned int numUnknown88;
		std::uint64_t* unknown88;
		scr_string_t animationTreeName;
		char unknown94[0x20];
		unsigned int numXModels;
		XModel** models;
		SndBankTransient* soundBankTransient;
		char unknownC8[0x10];
	}; assert_sizeof(ScriptableDef, 0xD8); assert_offsetof(ScriptableDef, numParts, 0x64); assert_offsetof(ScriptableDef, numUnknown88, 0x84); assert_offsetof(ScriptableDef, models, 0xB8);

	struct WeaponAttachment;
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
		XHash name;
		XModel* carryViewModel;
		XModel* carryWorldModel;
		Gesture* gesture;
		char unknown20[0x10];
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

	struct WeaponScriptStringMap
	{
		unsigned int numEntries;
		scr_string_t unknown4;
		scr_string_t* keys;
		scr_string_t* values;
	}; assert_sizeof(WeaponScriptStringMap, 0x18);

	struct GfxImageList
	{
		unsigned int numImages;
		char unknown4[0x4];
		GfxImage** images;
	}; assert_sizeof(GfxImageList, 0x10);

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

	struct ReactiveVfxPackage;

	struct WeaponVFXPackageReactive
	{
		ReactiveVfxPackage* packages[17];
		ReactiveVfxPackage* unknown88[17];
	}; assert_sizeof(WeaponVFXPackageReactive, 0x110);

	struct DeathEffect;

	struct WeaponVFXPackageEffect
	{
		FxCombinedDef effect;
		char unknown8[0x8];
	}; assert_sizeof(WeaponVFXPackageEffect, 0x10);

	struct WeaponVFXPackageDefs
	{
		FxCombinedDef effects[36];
		WeaponVFXPackageReactive* reactive;
		FxCombinedDef unknown128[23];
		char unknown1E0[0x8];
		WeaponVFXPackage* unknown1E8;
		WeaponVFXPackageEffect unknown1F0[4];
		struct ImpactFxTable* impactFxTable;
		DeathEffect* deathEffect;
	}; assert_sizeof(WeaponVFXPackageDefs, 0x240);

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
	}; assert_sizeof(VectorSubField, 0x40);
	assert_offsetof(VectorSubField, numEntries, 0x30);

	struct VectorFieldImage
	{
		GfxImage* image;
		unsigned int* data;
		char unknown10[0x10];
	}; assert_sizeof(VectorFieldImage, 0x20);

	struct VectorField
	{
		XHash name;
		unsigned char type;
		char unknown9[0x27];
		VectorSubField* subFields;
		unsigned int numSubFields;
		char unknown3C[0x4C];
		VectorFieldImage* image;
	}; assert_sizeof(VectorField, 0x90);
	assert_offsetof(VectorField, image, 0x88);

	struct RumbleGraph
	{
		XHash name;
		vec2_t knots[16];
		unsigned short knotCount;
	}; assert_sizeof(RumbleGraph, 0x90);

	struct RumbleInfo
	{
		XHash name;
		char unknown8[0x8];
		RumbleGraph* highRumbleGraph;
		RumbleGraph* lowRumbleGraph;
		RumbleGraph* leftTriggerRumbleGraph;
		RumbleGraph* rightTriggerRumbleGraph;
		RumbleGraph* unknown30;
		char unknown38[0x10];
	}; assert_sizeof(RumbleInfo, 0x48);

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
		AlwaysloadedTypedAssets* typedAssets;
		unsigned int imageCount;
		unsigned int typedAssetCount;
		unsigned int unknown20;
		unsigned int unknown24;
	}; assert_sizeof(AlwaysloadedFlagSet, 0x28);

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
		StreamingContentSet streamContents[3];
		StreamingItemCost* streamingCosts;
		unsigned short* residentPageSizes;
		unsigned short* tempPageSizes;
		unsigned int streamingItemCount;
		unsigned int transientCostCount;
	}; assert_sizeof(TransientCosts, 0x50);

	struct TransientAssetReference
	{
		union
		{
			const char* name; // xmodel, attachment, weapon, compositemodel
			XHash nameHash;
		};
		XAssetType type;
		unsigned int unknownC;
	}; assert_sizeof(TransientAssetReference, 0x10);

	struct TransientFileReference
	{
		const char* name;
		std::uint64_t unknown8;
		std::uint64_t unknown10;
		std::uint64_t nameHash;
		std::uint64_t unknown20;
	}; assert_sizeof(TransientFileReference, 0x28);

	struct TransientUnknown90
	{
		char unknown0[0x10];
		const char* name;
		char unknown18[0x8];
	}; assert_sizeof(TransientUnknown90, 0x20);

	struct TransientWorldGridTileMapEntry
	{
		unsigned int unknown0;
		unsigned int unknown4;
	}; assert_sizeof(TransientWorldGridTileMapEntry, 0x8);

	struct TransientWorldGridTileMap
	{
		TransientWorldGridTileMapEntry* entries;
		std::uint64_t nameHash;
		Bounds bounds;
		ExtentBounds extent;
		unsigned short parentRegion;
		unsigned short files[3];
		unsigned int unknown48;
		unsigned char lodCount;
		unsigned char entryCount;
		char unknown4E[0x2];
	}; assert_sizeof(TransientWorldGridTileMap, 0x50);

	struct bitarray_dynamic
	{
		unsigned int* array;
		unsigned int wordCount;
		unsigned int bitCount;
	}; assert_sizeof(bitarray_dynamic, 0x10);

	enum TransientInfoFlags : std::uint32_t
	{
		TRANSIENT_INFO_DEV_ERROR_12904 = 0x40,
	};

	struct TransientInfo
	{
		TransientSets transientSets;
		TransientCosts transientCosts;
		char unknown68[0x18];
		TransientAssetReference* forcedStubAssets;
		TransientFileReference* transientFiles;
		TransientUnknown90* unknown90;
		TransientAssetReference* transientAssets;
		TransientWorldGridTileMap* transientWorldGridTileMaps;
		TransientWorldGridTileMap* unknownA8;
		SpatialPartition_Tree* transientWorldGridSpatial;
		unsigned int unknownB8;
		unsigned int forcedStubAssetCount;
		unsigned int transientFileCount;
		unsigned int transientAssetCount;
		unsigned int transientWorldGridTileMapCount;
		unsigned int unknownCC;
		unsigned int unknownD0;
		unsigned int unknown90Count;
		unsigned int unknownA8Count;
		unsigned int unknownDC;
	}; assert_sizeof(TransientInfo, 0xE0);
	assert_offsetof(TransientInfo, forcedStubAssetCount, 0xBC);
	assert_offsetof(TransientInfo, unknownA8Count, 0xD8);

	struct StreamingInfoUnknown88Entry
	{
		char unknown0[0x8];
		const char* name;
	}; assert_sizeof(StreamingInfoUnknown88Entry, 0x10);

	struct StreamingInfoUnknown88
	{
		unsigned int unknown0;
		unsigned int count;
		StreamingInfoUnknown88Entry* entries;
	}; assert_sizeof(StreamingInfoUnknown88, 0x10);

	struct StreamingInfo
	{
		XHash name;
		AlwaysloadedFlagSet alwaysloadedFlagSets[3];
		TransientInfo* transientInfo;
		StreamingInfoUnknown88* unknown88;
	}; assert_sizeof(StreamingInfo, 0x90);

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

	struct VehicleCurveEntry
	{
		Curve* curve;
		char unknown8[0x8];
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

	struct VehicleHandlingDef
	{
		char unknown0[0x150];
		KeyedCurve curve150;
		char unknown160[0x10];
		KeyedCurve curve170;
		char unknown180[0x110];
		KeyedCurve curve290;
		char unknown2A0[0x38];
		struct VehicleTrick* tricks[14];
		char unknown348[0x88];
		KeyedCurve curve3D0;
		char unknown3E0[0x48];
		KeyedCurve curves428[5];
		char unknown478[0x3B0];
		KeyedCurve curves828[2];
		char unknown848[0x1A0];
		KeyedCurve curves9E8[6];
		char unknownA48[0x350];
	}; assert_sizeof(VehicleHandlingDef, 0xD98);

	struct VehicleSeat
	{
		char unknown0[0x8];
		const char* unknown8;
		WeaponCompleteDef* weapon;
		CameraDef* camera;
		char unknown20[0xB0];
		TurretShootStyle* shootStyle;
	}; assert_sizeof(VehicleSeat, 0xD8);

	struct VehicleSeats
	{
		VehicleSeat seats[4];
		char unknown360[0x18];
	}; assert_sizeof(VehicleSeats, 0x378);

	struct VehicleEffects
	{
		ParticleSystemDef* fx0;
		ParticleSystemDef* fx8;
		const char* unknown10;
		const char* unknown18;
		VehicleFxSlot slots[10];
		VehicleFootstepSlot footsteps[16];
		char unknown240[0x8];
		VehicleFxSet fxSets248[8];
		VehicleFxSet fxSets348[2];
		VehicleFxSet fxSets388[2];
		ParticleSystemDef* fx3C8;
		ParticleSystemDef* fx3D0;
		char unknown3D8[0xC0];
		VectorField* vectorField;
		KeyedCurve curve;
		char unknown4B0[0x10];
	}; assert_sizeof(VehicleEffects, 0x4C0);

	struct VehicleSoundBankEntry
	{
		SndBankTransient* soundBank;
		char unknown8[0x8];
	}; assert_sizeof(VehicleSoundBankEntry, 0x10);

	struct VehicleSoundBankList
	{
		VehicleSoundBankEntry* entries;
		unsigned int count;
		char unknownC[0x4];
	}; assert_sizeof(VehicleSoundBankList, 0x10);

	struct VehicleSounds
	{
		char unknown0[0x100];
		VehicleUnknownC* unknown100;
		char unknown108[0xC];
		unsigned int unknown100Count;
		char unknown118[0x7D0];
		const char* unknown8E8;
		const char* unknown8F0;
		MaterialSfxTable* materialSfxTable;
		SndBankTransient* soundBank900;
		SndBankTransient* soundBank908;
		VehicleSoundBankList* soundBanks;
		SoundBankPackage* soundBankPackage;
		char unknown920[0x68];
		FoliageImpactFxTable* foliageImpactFxTable;
		WeatherPrecipitationSfxPackage* precipitationSfx990;
		WeatherPrecipitationSfxPackage* precipitationSfx998;
		char unknown9A0[0x180];
	}; assert_sizeof(VehicleSounds, 0xB20);

	struct VehicleIcons
	{
		GfxImage* images[6];
		char unknown30[0x8];
		const char* unknown38;
		char unknown40[0x8];
		const char* unknown48;
		char unknown50[0x10];
	}; assert_sizeof(VehicleIcons, 0x60);

	struct VehicleAnims
	{
		WeaponCompleteDef* weapon;
		char unknown8[0x10];
		XAnimParts* anims[9];
	}; assert_sizeof(VehicleAnims, 0x60);

	struct VehicleTunables
	{
		XHash name;
		VehicleTunables* unknown8;
		VehicleTunables* unknown10;
		CameraDef* camera;
		char unknown20[0x38];
		KeyedCurve curve58;
		char unknown68[0x8];
		KeyedCurve curve70;
		char unknown80[0x8];
		KeyedCurve curve88;
		char unknown98[0x30];
		KeyedCurve curveC8;
		char unknownD8[0x1B8];
		KeyedCurve curve290;
	}; assert_sizeof(VehicleTunables, 0x2A0);

	struct VehicleTrick
	{
		XHash name;
		char unknown8[0x8];
		Curve* curve10;
		char unknown18[0x8];
		Curve* curve20;
		char unknown28[0x8];
		ParticleSystemDef* fx;
		VehicleTrickCurves curves;
		scr_string_t unknownD0;
		char unknownD4[0x24];
	}; assert_sizeof(VehicleTrick, 0xF8);

	struct VehicleCurveGroup
	{
		VehicleCurveEntry curves[3];
		Curve* curve30;
		VehLeanOutAnimCurveSet* leanOutCurves;
		char unknown40[0x20];
	}; assert_sizeof(VehicleCurveGroup, 0x60);

	struct TriggerEffect
	{
		XHash name;
		char unknown8[0x10];
	}; assert_sizeof(TriggerEffect, 0x18);

	struct FoliageSfxTable
	{
		XHash name;
		XHash unknown8[27];
	}; assert_sizeof(FoliageSfxTable, 0xE0);

	struct FootstepSfxTableSet
	{
		MaterialSfxTable* tables[20];
	}; assert_sizeof(FootstepSfxTableSet, 0xA0);

	struct FootstepSfxTableEntry
	{
		FootstepSfxTableSet* sets[3];
	}; assert_sizeof(FootstepSfxTableEntry, 0x18);

	struct FootstepSfxTable
	{
		XHash name;
		FootstepSfxTableEntry* entries[4];
	}; assert_sizeof(FootstepSfxTable, 0x28);

	struct HandPlantSfxTable
	{
		XHash name;
		MaterialSfxTable* tables[6];
	}; assert_sizeof(HandPlantSfxTable, 0x38);

	struct AIImpactVfxTableEntry
	{
		ParticleSystemDef* effects[6];
		char unknown30[0x8];
	}; assert_sizeof(AIImpactVfxTableEntry, 0x38);

	struct AIImpactVfxTable
	{
		XHash name;
		ParticleSystemDef* effects[6];
		AIImpactVfxTableEntry* entries;
		unsigned int numEntries;
	}; assert_sizeof(AIImpactVfxTable, 0x48);

	struct XAnimNode
	{
		XHash name;
		unsigned int type;
		char unknownC[0xC];
		XBoneSet* boneSet;
		char unknown20[8];
		std::uint8_t data[0x180];
	}; assert_sizeof(XAnimNode, 0x1A8);

	struct VehicleCurves
	{
		char unknown0[0x120];
		VehicleCurveGroup groups[13];
		char unknown600[0x180];
		CinematicMotionDef* cinematicMotion;
		CinematicMotionDef* cinematicMotions[13];
		char unknown7F0[0x10];
	}; assert_sizeof(VehicleCurves, 0x800);

	struct VehiclePart
	{
		scr_string_t name;
		char unknown4[0x4];
		XCompositeModelDef* compositeModel;
		XModel* model;
		ScriptableVariant* scriptableVariant;
		VehicleBlueprint* blueprint;
	}; assert_sizeof(VehiclePart, 0x28);

	struct VehicleParts
	{
		VehiclePart* entries;
		unsigned int* unknown8;
		ScriptableVariant* scriptableVariant;
		unsigned int count;
		char unknown1C[0x4];
	}; assert_sizeof(VehicleParts, 0x20);

	struct VehiclePhysicsDef
	{
		char unknown0[0x8];
		const char* unknown8;
		Curve* curves[9];
		char unknown58[0x8];
		Curve* curve60;
		char unknown68[0x10];
		Curve* curve78;
		char unknown80[0x4C0];
	}; assert_sizeof(VehiclePhysicsDef, 0x540);

	struct VehicleDef
	{
		XHash name;
		const char* unknown8;
		const char* unknown10;
		char unknown18[0x20];
		scr_string_t unknown38;
		char unknown3C[0xC];
		SndFutz* sndFutz;
		char unknown50[0x30];
		const char* unknown80;
		TriggerEffect* triggerEffect;
		char unknown90[0xF8];
		SkeletonConstraints* skeletonConstraints[14];
		char unknown1F8[0x50];
		VehicleCurves curves;
		VehicleModelSlot model;
		VehicleTunables* tunables;
		PhysicsAsset* physicsAsset;
		MovingPlatform* movingPlatform;
		VehicleParts parts;
		VehiclePhysicsDef physics;
		char unknownFD0[0x28];
		VehicleHandlingDef handling;
		KeyedCurve curve1D90;
		CameraDef* cameras[3];
		char unknown1DB8[0xE0];
		VehicleSeats seats;
		VehicleEffects effects;
		VehicleSounds sounds;
		char unknown31F0[0x38];
		ParticleSystemDef* fx3228;
		ParticleSystemDef* fx3230;
		VehicleIcons icons;
		AIObstacle* aiObstacle;
		char unknown32A0[0x10];
		unsigned char* unknown32B0;
		unsigned int unknown32B0Count;
		char unknown32BC[0xC];
		VehicleDef* vehicle32C8;
		VehicleDef* vehicle32D0;
		char unknown32D8[0xC8];
		ScriptBundleData bundleData;
		char unknown33C0[0x68];
		VehicleAnims anims;
	}; assert_sizeof(VehicleDef, 0x3488);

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
		ImpactFxTableEntry* unknown810;
		ImpactFxTableEntry unknown818[26][2];
	}; assert_sizeof(ImpactFxTable, 0xE98);

	struct ImpactTypeToImpactFxTable
	{
		XHash name;
		const char** impactTypeNames;
		unsigned int* impactTypes;
		ImpactFxTable** tables;
		unsigned char* unknown20;
		unsigned int unknown20Size;
		unsigned int count;
		char unknown30[0x88];
	}; assert_sizeof(ImpactTypeToImpactFxTable, 0xB8);

	struct SurfaceFxEntry
	{
		FxCombinedDef baseEffect;
		FxCombinedDef surfaceEffect[64];
	}; assert_sizeof(SurfaceFxEntry, 0x208);

	struct SurfaceFxTable
	{
		XHash name;
		SurfaceFxEntry* table;
		char* mapPoolBuffer;
		int numTableEntry;
		int mapPoolBufferSize;
	}; assert_sizeof(SurfaceFxTable, 0x20);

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
		unsigned int surfaceCount;
		unsigned int extraSurfaceCount;
		unsigned int extraSurfaceStart;
		int childrenOffset;
		unsigned int childCount;
		unsigned int startSmodelIndex;
		unsigned int endSmodelIndex;
		unsigned int smodelCount;
	}; assert_sizeof(GfxWorldAabbNode, 0x40);

	struct GfxWorldDpvsPlaneList
	{
		unsigned int count;
		char unknown4[0x4];
		unsigned short* data;
	}; assert_sizeof(GfxWorldDpvsPlaneList, 0x10);

	struct GfxWorldDpvsPlanes
	{
		unsigned int unknown0;
		unsigned int nodeCount;
		unsigned int surfaceIndexCount;
		unsigned int smodelIndexCount;
		unsigned char* nodes;
		unsigned int* surfaceIndices;
		unsigned int* smodelIndices;
		unsigned char* unknown28;
		GfxWorldDpvsPlaneList lists[4];
	}; assert_sizeof(GfxWorldDpvsPlanes, 0x70);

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
		unsigned int smodelCollectionIndex;
		unsigned short transientZone;
		unsigned short zoneClutterIndex;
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

	struct SpatialCinematicsUnknown8
	{
		unsigned char* unknown0;
		unsigned int* unknown8;
		unsigned int unknown0Size;
		unsigned short unknown8Count;
		char unknown16[0x2];
	}; assert_sizeof(SpatialCinematicsUnknown8, 0x18);

	struct SpatialCinematicsEntry
	{
		char unknown0[0x18];
		Movie* movie;
		char unknown20[0x8];
	}; assert_sizeof(SpatialCinematicsEntry, 0x28);

	struct SpatialCinematics
	{
		XHash name;
		SpatialCinematicsUnknown8* unknown8;
		SpatialCinematicsEntry* entries;
		unsigned int entryCount;
		char unknown1C[0x4];
	}; assert_sizeof(SpatialCinematics, 0x20);

	struct VirtualCutoutMap
	{
		XHash name;
		char unknown8[0x10];
		unsigned int unknown20Count;
		char unknown1C[0x4];
		unsigned short* unknown20;
		char unknown28[0x4];
		unsigned int unknown30Count;
		unsigned int* unknown30;
		char unknown38[0x8];
	}; assert_sizeof(VirtualCutoutMap, 0x40);

	struct StreamTreeNode
	{
		GfxShaderLoadDef volumes;
		StreamMtlImgInfo* infos;
		unsigned short childNodes[2];
		unsigned short mtlInfoCount;
		unsigned short imgInfoCount;
		unsigned short transientZone;
		unsigned short unused;
		ExtentBounds aabb;
		float minLomipInvSqRadiiOfChildren;
	}; assert_sizeof(StreamTreeNode, 0x40);

	struct StreamMtlGroup
	{
		GfxShaderLoadDef volumes;
		StreamMtlImgInfo* infos;
		unsigned short mtlInfoCount;
		unsigned short imgInfoCount;
		unsigned short transientZone;
		unsigned short unused;
	}; assert_sizeof(StreamMtlGroup, 0x20);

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
	}; assert_sizeof(StreamTree, 0x68);

	struct StreamTreeGridEntry
	{
		unsigned int index;
		unsigned int count;
	}; assert_sizeof(StreamTreeGridEntry, 0x8);

	struct StreamTreeGrid
	{
		GfxShaderLoadDef* cells;
		Material** materials;
		GfxImage** images;
		XModel** xmodels;
		unsigned int* smodelCollectionIndices;
		ExtentBounds bounds;
		unsigned int version;
		unsigned int cellCount;
		unsigned short rowCount;
		unsigned short columnCount;
		unsigned int materialCount;
		unsigned int imageCount;
		unsigned int xmodelCount;
		unsigned int smodelCollectionIndexCount;
	}; assert_sizeof(StreamTreeGrid, 0x60);

	struct GfxUmbraTome;
	struct WaterSystem;
	struct WeatherDef;
	struct WeatherStateDef;
	struct WeatherMapDef;
	struct VolumetricCloud;
	struct GroundDeformationVis;

	struct GfxWorldSurfaceGroup
	{
		char unknown0[0x18];
		Bounds bounds;
		unsigned int startSurfIndex;
		unsigned int endSurfIndex;
		unsigned int unknown38;
	}; assert_sizeof(GfxWorldSurfaceGroup, 0x3C);

	enum GfxWorldSurfaceMaterialFlags : std::uint16_t
	{
		SURFACE_MATERIAL_FLAG_UNKNOWN_100 = 0x100,
		SURFACE_MATERIAL_FLAG_OPAQUE = 0x200,
	};

	struct GfxWorldSurface
	{
		unsigned int xyzOffset;
		unsigned int vertListOffset;
		unsigned int firstCluster;
		unsigned int ugbIndex;
		unsigned int materialIndex;
		unsigned short triCount;
		unsigned short clusterCount;
		unsigned short vertexCount;
		unsigned short transientZone;
		unsigned short unknown1C;
		unsigned short flags;
		unsigned short unknown20;
		unsigned short unknown22;
		unsigned int packedIndexOffset;
	}; assert_sizeof(GfxWorldSurface, 0x28);

	struct GfxWorldUgbSurfData
	{
		vec3_t xyzOrigin;
		float xyzScale;
		unsigned int transientZone;
		unsigned short unknown14;
		unsigned int unknown18;
		unsigned int layerCount;
		unsigned int vertexCount;
		unsigned int packedIndexSize;
		unsigned int xyzOffset;
		unsigned int tangentFrameOffset;
		unsigned int lmapCoordOffset;
		unsigned int colorOffset;
		unsigned int texCoordOffset;
		unsigned int unknownOffset;
		unsigned int packedIndexOffset;
		unsigned int normalTransformOffset[3];
		unsigned int unknownOffsets[4];
		char unknown60[0x20];
	}; assert_sizeof(GfxWorldUgbSurfData, 0x80);

	struct GfxWorldLightmapCoord
	{
		unsigned short u;
		unsigned short v;
	}; assert_sizeof(GfxWorldLightmapCoord, 0x4);

	struct GfxWorldSurfaceBuffers
	{
		char unknown0[0x8];
		unsigned int unknown8Count;
		unsigned int unknownCCount;
		char unknown10[0x10];
		unsigned int* unknown20;
		unsigned int* unknown28;
	}; assert_sizeof(GfxWorldSurfaceBuffers, 0x30);

	struct GfxWorldSurfaceLoadDef
	{
		GfxShaderLoadDef loadDef;
		char unknown10[0x18];
	}; assert_sizeof(GfxWorldSurfaceLoadDef, 0x28);

	struct GfxWorldSurfaces
	{
		unsigned int count;
		char unknown4[0x4];
		unsigned int ugbSurfDataCount;
		unsigned int materialCount;
		unsigned int unknownB0Size;
		unsigned int surfaceGroupCount;
		char unknown18[0x40];
		unsigned char* surfaceGroups;
		char unknown60[0x8];
		unsigned int* surfaceIndices;
		char unknown70[0x8];
		unsigned char* surfaces;
		char unknown80[0x8];
		unsigned char* surfaceBounds;
		char unknown90[0x8];
		unsigned short* surfaceTransientZones;
		Material** materials;
		char unknownA8[0x8];
		unsigned char* unknownB0;
		char unknownB8[0x8];
		unsigned char* ugbSurfData;
		unsigned char* vertexQuantization;
		char unknownD0[0x20];
		GfxWorldSurfaceBuffers unknownF0;
		unsigned int loadDefCount;
		unsigned int unknown124Count;
		unsigned char* unknown128;
		GfxWorldSurfaceLoadDef* loadDefs;
		unsigned int unknown138Count;
		char unknown13C[0x4];
		unsigned char* unknown140;
		char unknown148[0x4];
		unsigned int unknown14CCount;
		unsigned char* unknown150;
		unsigned int* unknown158;
		char unknown160[0x4];
		unsigned int unknown164Count;
		unsigned int* materialFlags;
		unsigned char* unknown170;
		char unknown178[0x8];
	}; assert_sizeof(GfxWorldSurfaces, 0x180);

	struct GfxWorldStaticModel
	{
		XModel* model;
		unsigned char flags;
		char unknown9[0x7];
	}; assert_sizeof(GfxWorldStaticModel, 0x10);

	enum StaticModelKind : std::uint16_t
	{
		STATIC_MODEL_KIND_NORMAL = 0,
		STATIC_MODEL_KIND_SPLINED = 1,
		STATIC_MODEL_KIND_MOVING = 2,
		STATIC_MODEL_KIND_CLUTTER = 3,
		STATIC_MODEL_KIND_COUNT = 4,
	};

	struct GfxWorldStaticModelCollection
	{
		unsigned int firstInstance;
		unsigned short instanceCount;
		StaticModelKind kind;
		unsigned short smodelIndex;
		unsigned short transientGfxWorldPlaced;
		unsigned int clutterIndex;
		unsigned char flags;
		char pad;
		unsigned short unknown12;
		unsigned int unknown14;
	}; assert_sizeof(GfxWorldStaticModelCollection, 0x18);

	struct GfxWorldStaticModelLod
	{
		unsigned short surfOffset;
		unsigned short surfCount;
	}; assert_sizeof(GfxWorldStaticModelLod, 0x4);

	struct GfxWorldStaticModelExpansion
	{
		unsigned short firstStaticModelSurfaceIndex;
		unsigned char numLods;
		unsigned char unknown3;
		unsigned int numSurfs;
		Bounds modelBounds;
		GfxWorldStaticModelLod lodInfo[7];
		float lodDist[3][7];
		unsigned int unknown90;
	}; assert_sizeof(GfxWorldStaticModelExpansion, 0x94);

	struct GfxWorldStaticModelSurfMaterial
	{
		unsigned short smodelMaterialIndex;
		unsigned char cullType;
		unsigned char unknown3;
		unsigned int emitType;
	}; assert_sizeof(GfxWorldStaticModelSurfMaterial, 0x8);

	struct GfxWorldStaticModelBlob
	{
		char unknown0[0x20];
		DataBlob blob;
	}; assert_sizeof(GfxWorldStaticModelBlob, 0x48);

	struct GfxWorldStaticModelBlobList
	{
		char unknown0[0x18];
		unsigned short blobCount;
		char unknown1A[0x6];
		GfxWorldStaticModelBlob* blobs;
	}; assert_sizeof(GfxWorldStaticModelBlobList, 0x28);

	enum StaticModelLightingInstance : std::uint32_t
	{
		STATIC_MODEL_LIGHTING_INSTANCE_NONE = 0x1FFFFF,
	};

	struct GfxWorldStaticModelIndirection
	{
		unsigned int lightingInstance : 21;
		unsigned int transientZone : 11;
	}; assert_sizeof(GfxWorldStaticModelIndirection, 0x4);

	enum StaticModelInstanceFlags : std::uint16_t
	{
		STATIC_MODEL_INSTANCE_FLAG_NO_LIGHTING = 0x8,
		STATIC_MODEL_INSTANCE_FLAG_UNKNOWN_80 = 0x80,
	};

	struct GfxWorldStaticModelInstance
	{
		char unknown0[0x16];
		unsigned short flags;
	}; assert_sizeof(GfxWorldStaticModelInstance, 0x18);

	struct GfxWorldStaticModelLodInstance
	{
		unsigned int instanceIndex;
		unsigned int unknown4;
		unsigned int unknown8;
	}; assert_sizeof(GfxWorldStaticModelLodInstance, 0xC);

	struct GfxWorldStaticModelWind
	{
		float unknown0[24];
	}; assert_sizeof(GfxWorldStaticModelWind, 0x60);

	struct GfxSplinePaletteRange
	{
		float minimum;
		float scale;
	}; assert_sizeof(GfxSplinePaletteRange, 0x8);

	struct GfxSplinePalettes
	{
		float scales[0x800];
		float offsets[0x800];
		float unknown4000[0x380];
		float unknown4E00[0x100];
		float lodDistances[0x80];
		GfxSplinePaletteRange twistRanges[2];
		float ranges[62];
		float unknown5508[6];
	}; assert_sizeof(GfxSplinePalettes, 0x5520);

	struct GfxSplineInlinePalettes
	{
		char unknown0[0x4];
		GfxSplinePalettes palettes;
		char unknown5524[0x4];
	}; assert_sizeof(GfxSplineInlinePalettes, 0x5528);

	struct GfxSplineSurface
	{
		unsigned int offsetIndex : 11;
		unsigned int surfaceIndex : 20;
		unsigned int unknown0_31 : 1;
		unsigned int windIndex : 6;
		unsigned int unknown4 : 7;
		unsigned int unknown4_13 : 9;
		unsigned int unknown4_22 : 3;
		unsigned int lodDistance : 7;
		unsigned int scaleIndex : 11;
		unsigned int unknown8_11 : 9;
		unsigned int unknown8_20 : 12;
		unsigned int indexOffset : 24;
		unsigned int unknownC_24 : 1;
		unsigned int unknownC_25 : 7;
		unsigned int transformIndex : 18;
		unsigned int unknown10_18 : 14;
	}; assert_sizeof(GfxSplineSurface, 0x14);

	struct GfxSplineCluster
	{
		unsigned int offsetIndex : 11;
		unsigned int surfaceIndex : 21;
		unsigned int unknown4_0 : 6;
		unsigned int unknown4 : 7;
		unsigned int segmentCount : 9;
		unsigned int unknown4_22 : 3;
		unsigned int lodDistance : 7;
		unsigned int scaleIndex : 11;
		unsigned int unknown8_11 : 9;
		unsigned int unknown8_20 : 12;
		unsigned int indexOffset : 24;
		unsigned int unknownC_24 : 8;
		unsigned int transformIndex : 18;
		unsigned int unknown10_18 : 14;
		unsigned int positiveTwist : 10;
		unsigned int negativeTwist : 10;
		unsigned int unknown14_20 : 12;
	}; assert_sizeof(GfxSplineCluster, 0x18);

	struct GfxSplineTransform
	{
		unsigned int unknown0;
		unsigned int unknown4_0 : 20;
		unsigned int unknown20_16 : 11;
		unsigned int unknown4_31 : 1;
		unsigned int unknown8_0 : 19;
		unsigned int unknown20_27 : 5;
		unsigned int unknown8_24 : 8;
		unsigned int unknownC;
		unsigned int unknown10;
		unsigned int unknown14;
		unsigned int unknown18;
		unsigned int unknown1C_0 : 17;
		unsigned int tangentY : 9;
		unsigned int unknown1C_26 : 6;
		unsigned int unknown20_0 : 16;
		unsigned int unknown1C_16 : 16;
		unsigned int unknown24;
		unsigned int unknown28_0 : 20;
		unsigned int tangentX : 11;
		unsigned int unknown28_31 : 1;
		unsigned int unknown2C_0 : 24;
		unsigned int unknown2C_24 : 8;
		unsigned int unknown30[3];
		unsigned int unknown3C_0 : 20;
		unsigned int tangentZ : 10;
		unsigned int unknown3C_30 : 2;
		unsigned int unknown40[6];
	}; assert_sizeof(GfxSplineTransform, 0x58);

	struct GfxWorldStaticModels
	{
		unsigned int surfaceCount;
		unsigned int modelCount;
		unsigned int collectionCount;
		unsigned int instanceCount;
		unsigned int clutterCollectionCount;
		char unknown14[0x4];
		unsigned int unknown18Count;
		unsigned int unknown1CCount;
		char unknown20[0x4];
		unsigned int unknown24Count;
		unsigned int materialCount;
		unsigned int unknown2CSize;
		unsigned int unknown30Count;
		unsigned int unknown34Count;
		unsigned int runtimeQueue0Count;
		unsigned int runtimeQueue1Count;
		unsigned int runtimeQueue2Count;
		unsigned int unknown44;
		unsigned int unknown48Count;
		unsigned int unknown4CCount;
		unsigned int unknown50Count;
		unsigned int unknown54;
		unsigned int unknown58Count;
		unsigned int unknown5C[2];
		unsigned int unknown64[9];
		unsigned int* surfaces;
		GfxWorldStaticModel* models;
		unsigned char* clutterCollections;
		unsigned char* collections;
		unsigned int* unknownA8;
		char unknownB0[0x10];
		unsigned char* instanceFlags;
		unsigned char* collectionBounds;
		Material** materials;
		char unknownD8[0x10];
		unsigned int* unknownE8;
		char unknownF0[0x8];
		unsigned int* unknownF8;
		char unknown100[0x8];
		unsigned short* unknown108;
		char unknown110[0x18];
		unsigned char* smodelInstanceData;
		char unknown130[0x8];
		unsigned char* unknown138;
		char unknown140[0x8];
		unsigned char* smodelSurfData;
		char unknown150[0x8];
		unsigned char* unknown158;
		char unknown160[0x8];
		unsigned char* unknown168;
		char unknown170[0x8];
		unsigned char* unknown178;
		char unknown180[0x8];
		unsigned char* unknown188;
		char unknown190[0x18];
		GfxWorldStaticModelExpansion* smodelExpansionData;
		char unknown1B0[0x8];
		GfxWorldStaticModelSurfMaterial* smodelSurfMatIndirection;
		char unknown1C0[0x8];
		unsigned char* unknown1C8;
		char unknown1D0[0x10];
		unsigned int* smodelSurfUGBIndirection;
		char unknown1E8[0x8];
		unsigned char* palettes;
		GfxSplineInlinePalettes unknown1F8;
		unsigned char* unknown5720;
		char unknown5728[0x8];
		unsigned char* unknown5730;
		char unknown5738[0x8];
		unsigned char* unknown5740;
		char unknown5748[0x8];
		unsigned char* unknown5750;
		char unknown5758[0x8];
		unsigned char* unknown5760;
		unsigned char* unknown5768;
		unsigned int unknown5770Count;
		char unknown5774[0x4];
		unsigned char* unknown5778;
		char unknown5780[0x8];
		unsigned char* unknown5788;
		char unknown5790[0x8];
		unsigned int* unknown5798;
		char unknown57A0[0x4];
		unsigned int blobListCount;
		GfxWorldStaticModelBlobList* blobLists;
	}; assert_sizeof(GfxWorldStaticModels, 0x57B0);

	struct GfxWorldLight
	{
		unsigned char* unknown0;
		GfxLightDef* lightDef;
		Gobo* gobo;
		unsigned char* unknown18;
		Movie* movie;
		char unknown28[0xE0];
		ComLightMovieCurves* movieCurves;
		char unknown110[0x8];
	}; assert_sizeof(GfxWorldLight, 0x118);

	struct GfxWorldCellData
	{
		unsigned int count;
		unsigned int unknown4Count;
		unsigned int unknown8Count;
		char unknownC[0x4];
		unsigned int* unknown10;
		unsigned int* unknown18;
		unsigned short* unknown20;
		unsigned short* unknown28;
		unsigned short* unknown30;
		unsigned char* unknown38;
		char unknown40[0x8];
		unsigned char* unknown48;
	}; assert_sizeof(GfxWorldCellData, 0x50);

	struct GfxWorldImageBlob
	{
		vec4_t skyScale;
		vec4_t skyBias;
		float skySH[8];
		float skySH2[8];
		DataBlob blob;
		char unknown88[0x8];
	}; assert_sizeof(GfxWorldImageBlob, 0x90);

	struct GfxWorldImages
	{
		GfxImage* unknown0[6];
		vec4_t boundsMin;
		vec4_t boundsMax;
		vec4_t gridBounds;
		vec4_t uvScaleBias[3];
		vec4_t skyBasis[3];
		vec4_t skyInvBasis[3];
		float gridDims[4];
		char unknown100[0x60];
		char unknown160[0x18];
		GfxImage* unknown178[3];
		unsigned int unknown190Count;
		char unknown194[0x4];
		unsigned char* unknown198;
		char unknown1A0[0x4];
		unsigned int unknown1A4Count;
		unsigned char* unknown1A8;
		char unknown1B0[0x8];
		unsigned int blobCount;
		char unknown1BC[0x4];
		GfxWorldImageBlob* blobs;
	}; assert_sizeof(GfxWorldImages, 0x1C8);

	struct GfxWorldLightsetBlob
	{
		float lookupMatrix[4][4];
		int lightmapEvBias;
		unsigned int unknown44;
		DataBlob blob;
		char unknown70[0x8];
	}; assert_sizeof(GfxWorldLightsetBlob, 0x78);

	struct GfxWorldLightset
	{
		unsigned char* unknown0;
		unsigned char* unknown8;
		unsigned int* unknown10;
		unsigned char* unknown18;
		unsigned char* unknown20;
		unsigned int unknown0Count;
		unsigned int unknown8Count;
		unsigned int unknown10Count;
		unsigned int unknown18Count;
		unsigned int unknown20Count;
		char unknown3C[0x4];
		GfxWorldImages images;
		int outdoorLookupMatrixCount;
		char unknown20C[0x4];
		unsigned char* outdoorLookupMatrices;
		char unknown218[0x8];
		int blobCount;
		char unknown224[0x4];
		GfxWorldLightsetBlob* blobs;
	}; assert_sizeof(GfxWorldLightset, 0x230);

	struct GfxWorldProbeVolumeProbe
	{
		unsigned short transientZoneOffset;
		unsigned short probeIndex;
	}; assert_sizeof(GfxWorldProbeVolumeProbe, 0x4);

	struct GfxWorldProbeVolume
	{
		unsigned short count;
		char unknown2[0x6];
		GfxWorldProbeVolumeProbe* probes;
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

	struct GfxWorldReflectionProbes
	{
		GfxImage** images;
		unsigned char* probes;
		unsigned char* unknown10;
		unsigned char* unknown18;
		GfxImage** unknown20;
		unsigned short* unknown28;
		GfxWorldProbeVolume* volumes;
		unsigned char* unknown38;
		unsigned int probeCount;
		unsigned int unknown44;
		unsigned int worldImageCount;
		unsigned int unknown4CCount;
		unsigned int unknown50Count;
		unsigned int imageCount;
		unsigned int unknown58Count;
		unsigned int volumeCount;
		unsigned int worldProbeCount;
		unsigned int unknown64[3];
		unsigned int unknown70;
		float unknown74;
		float unknown78;
		float unknown7C;
		unsigned char unknown80;
		unsigned char unknown81;
		unsigned char unknown82;
		unsigned char unknown83;
		float unknown84[3];
	}; assert_sizeof(GfxWorldReflectionProbes, 0x90);

	struct GfxWorldHeightfield
	{
		char unknown0[0x58];
		GfxImage* image;
	}; assert_sizeof(GfxWorldHeightfield, 0x60);

	struct GfxWorldUnknown6440
	{
		unsigned int* unknown0;
		unsigned char* unknown8;
		unsigned int* unknown10;
		unsigned char* unknown18;
		unsigned int unknown20Count;
		unsigned int unknown24Count;
		unsigned int unknown28Count;
		unsigned int unknown2CCount;
		unsigned int* unknown30;
	}; assert_sizeof(GfxWorldUnknown6440, 0x38);

	struct GfxWorldUmbraList
	{
		unsigned short count;
		char unknown2[0x6];
		unsigned short* data;
	}; assert_sizeof(GfxWorldUmbraList, 0x10);

	struct GfxWorldUmbraData
	{
		unsigned int* unknown0;
		unsigned short* unknown8;
		unsigned char* unknown10;
		unsigned int* unknown18;
		unsigned int unknown20Count;
		char unknown24[0x4];
		std::uint64_t unknown28Count;
		unsigned char* unknown30;
		GfxWorldUmbraList lists[264];
		char unknown10B8[0x18];
		unsigned short unknown10D0Count;
		unsigned short unknown10D2Count;
		char unknown10D4[0x4];
	}; assert_sizeof(GfxWorldUmbraData, 0x10D8);

	struct GfxWorldUmbra
	{
		unsigned char* unknown0;
		GfxUmbraTome** tomes;
		GfxWorldUmbraData* data;
		unsigned int tomeCount;
		unsigned int unknown1CCount;
	}; assert_sizeof(GfxWorldUmbra, 0x20);

	struct GfxWorldUnknown6640
	{
		unsigned int unknown0Count;
		unsigned short unknown4Count;
		char unknown6[0x2];
		unsigned int* unknown8;
		unsigned int unknown10Count;
		char unknown14[0x4];
		unsigned int* unknown18;
		unsigned int unknown20Count;
		char unknown24[0x4];
		unsigned char* unknown28;
		unsigned char* unknown30;
		unsigned char* unknown38;
		char unknown40[0x8];
	}; assert_sizeof(GfxWorldUnknown6640, 0x48);

	struct GfxWorldUnknown6688Entry
	{
		char unknown0[0x28];
		GfxImage* images[4];
	}; assert_sizeof(GfxWorldUnknown6688Entry, 0x48);

	struct GfxWorldUnknown6688
	{
		unsigned int count;
		char unknown4[0x4];
		GfxWorldUnknown6688Entry* entries;
	}; assert_sizeof(GfxWorldUnknown6688, 0x10);

	struct GfxWorldUnknown66B8
	{
		unsigned int unknown0Count;
		unsigned int unknown4Count;
		unsigned int unknown8Count;
		char unknownC[0x4];
		unsigned char* unknown10;
		unsigned char* unknown18;
		unsigned char* unknown20;
	}; assert_sizeof(GfxWorldUnknown66B8, 0x28);

	struct GfxWorldDecalVolumes
	{
		unsigned int materialCount;
		unsigned int maskCount;
		unsigned int unknown8Count;
		char unknownC[0x4];
		Material** materials;
		GfxDecalVolumeMask** masks;
		std::uint64_t* unknown20;
		unsigned int* unknown28;
		unsigned int* unknown30;
		char unknown38[0x8];
	}; assert_sizeof(GfxWorldDecalVolumes, 0x40);

	struct GfxWorldWeatherImageSet
	{
		unsigned int unknown0;
		float unknown4[4];
		unsigned int unknown14[3];
		GfxImage* images[4];
	}; assert_sizeof(GfxWorldWeatherImageSet, 0x40);

	enum SceneTreeItemType : std::uint32_t
	{
		SCENE_TREE_ITEM_STATIC_MODEL_COLLECTION = 0,
		SCENE_TREE_ITEM_SURFACE = 1,
		SCENE_TREE_ITEM_VOLUMETRIC = 2,
		SCENE_TREE_ITEM_DECAL_COLLECTION = 3,
		SCENE_TREE_ITEM_PRIMARY_LIGHT = 4,
		SCENE_TREE_ITEM_REFLECTION_PROBE = 5,
	};

	struct SceneTreeNodeHeader
	{
		unsigned int lastSlot : 4;
		unsigned int itemCount : 27;
		unsigned int leaf : 1;
	}; assert_sizeof(SceneTreeNodeHeader, 0x4);

	struct SceneTreeNode
	{
		SceneTreeNodeHeader header;
		unsigned int links[15]; // child offsets, or first item
		float bounds[6][16]; // min and max per axis
	}; assert_sizeof(SceneTreeNode, 0x1C0);

	struct GfxWorldUnknown6498Buffer
	{
		unsigned char* data;
		unsigned int size;
		char unknownC[0x4];
	}; assert_sizeof(GfxWorldUnknown6498Buffer, 0x10);

	struct GfxWorldUnknown6498
	{
		GfxWorldUnknown6498Buffer* unknown0;
		unsigned int* unknown8;
		unsigned int* unknown10;
		unsigned int unknown8Count;
		unsigned int unknown10Count;
	}; assert_sizeof(GfxWorldUnknown6498, 0x20);

	struct GfxWorldUnknownA9D0
	{
		unsigned short count;
		char unknown2[0x6];
		unsigned int* data;
	}; assert_sizeof(GfxWorldUnknownA9D0, 0x10);

	struct GfxWorldWeatherLayer
	{
		WeatherDef* weather;
		char unknown8[0x10];
		GfxImage* image;
		char unknown20[0x8];
	}; assert_sizeof(GfxWorldWeatherLayer, 0x28);

	struct GfxWorldWeatherImage
	{
		GfxImage* image;
		char unknown8[0x8];
	}; assert_sizeof(GfxWorldWeatherImage, 0x10);

	struct GfxWorldWeatherVolumeUnknown90
	{
		WeatherDef* weather;
		char unknown8[0x40];
	}; assert_sizeof(GfxWorldWeatherVolumeUnknown90, 0x48);

	struct GfxWorldWeatherVolumeUnknownA0
	{
		WeatherSettings* settings;
		char unknown8[0x30];
	}; assert_sizeof(GfxWorldWeatherVolumeUnknownA0, 0x38);

	struct GfxWorldWeatherVolume
	{
		char unknown0[0x8];
		WeatherStateDef* state;
		WeatherDef* weather;
		GfxWorldWeatherLayer* unknown18;
		unsigned short count;
		unsigned short unknown90Count;
		char unknown24[0x4];
		unsigned char* unknown28;
		unsigned char* unknown30;
		unsigned char* unknown38;
		unsigned char* unknown40;
		WeatherDef** weathers;
		unsigned short* unknown50;
		unsigned int unknown60Count;
		char unknown5C[0x4];
		GfxWorldWeatherImage* unknown60;
		unsigned int unknown70Count;
		char unknown6C[0x4];
		GfxWorldWeatherImage* unknown70;
		unsigned short unknown88Count;
		char unknown7A[0x6];
		unsigned short* unknown80;
		GfxWorldWeatherLayer* unknown88;
		GfxWorldWeatherVolumeUnknown90* unknown90;
		char unknown98[0x4];
		unsigned short unknownA0Count;
		char unknown9E[0x2];
		GfxWorldWeatherVolumeUnknownA0* unknownA0;
		SpatialPartition_Tree* tree;
		char unknownB0[0x2];
		unsigned short unknownB8Count;
		char unknownB4[0x4];
		unsigned char* unknownB8;
		VolumetricHeightmap* volumetricHeightmap;
		VolumetricCloud* volumetricClouds[2];
	}; assert_sizeof(GfxWorldWeatherVolume, 0xD8);

	struct GfxWorldWeatherUnknown6A8Entry
	{
		char unknown0[0x18];
		GfxImage* images[2];
	}; assert_sizeof(GfxWorldWeatherUnknown6A8Entry, 0x28);

	struct GfxWorldWeatherUnknown6A8List
	{
		char unknown0[0x2];
		unsigned short count;
		char unknown4[0x4];
		GfxWorldWeatherUnknown6A8Entry* entries;
	}; assert_sizeof(GfxWorldWeatherUnknown6A8List, 0x10);

	struct GfxWorldWeatherUnknown6A8
	{
		char unknown0[0x4];
		unsigned short count;
		char unknown6[0x2];
		GfxWorldWeatherUnknown6A8List* lists;
	}; assert_sizeof(GfxWorldWeatherUnknown6A8, 0x10);

	struct GfxWorldWeather
	{
		GfxWorldWeatherImageSet imageSets[26];
		WeatherMapDef* weatherMap;
		unsigned int volumeCount;
		char unknown68C[0x4];
		GfxWorldWeatherVolume* volumes;
		unsigned char lightStateCount;
		char unknown699[0x7];
		struct LightState** lightStates;
		GfxWorldWeatherUnknown6A8 unknown6A8;
		char unknown6B8[0x8];
	}; assert_sizeof(GfxWorldWeather, 0x6C0);

	struct GfxWorldUnknownAD90
	{
		unsigned int unknown10Size;
		unsigned int unknown4Count;
		unsigned int unknown8Count;
		unsigned int unknownCCount;
		unsigned char* unknown10;
		char unknown18[0x50];
		unsigned int* unknown68;
		unsigned int* unknown70;
		unsigned char* unknown78;
	}; assert_sizeof(GfxWorldUnknownAD90, 0x80);

	struct GfxPbgExposure
	{
		unsigned short minEv;
		unsigned short maxEv;
		char unknown4[0x8];
		unsigned short minAdjustedEv;
		unsigned short maxAdjustedEv;
		char unknown10[0x10];
		unsigned short evBias[289]; // EV -18 to 18, step 0.125
		unsigned short adjustedEvBias[289];
		unsigned short unknown4A4[289];
		unsigned short unknown6E6[289];
	}; assert_sizeof(GfxPbgExposure, 0x928);

	struct GfxPbgBloomCpuParams
	{
		float curveAmounts[2];
		float mipWeights[2][6];
		char unknown38[0xA4];
	}; assert_sizeof(GfxPbgBloomCpuParams, 0xDC);

	struct GfxPbgBloomCurve
	{
		vec3_t offset;
		vec3_t gain;
		vec3_t gamma;
		vec3_t imageWeights;
		float colorMatrix[3][3];
		vec3_t scale;
	}; assert_sizeof(GfxPbgBloomCurve, 0x60);

	struct GfxPbgBloomGpuParams
	{
		GfxPbgBloomCurve curves[2];
		float exponents[2];
		float imageRow;
		float imageRowStep;
	}; assert_sizeof(GfxPbgBloomGpuParams, 0xD0);

	struct GfxPbgAtmosphericFog
	{
		unsigned int enabled;
		float ev;
		float startDistance;
		float halfDistance;
		float maxDistance;
		float skyDistance;
		float absorption;
		float baseHeight;
		float halfHeight;
		float depthBelowBase;
		float constantDensity;
		vec3_t color;
		vec3_t sunColor;
		float sunAnisotropy;
		float sunBlend;
		float sunPitch;
		float sunYaw;
		float sunStartAngle;
		float sunEndAngle;
		float unknown5C;
		char unknown60[0x98];
		unsigned int unknownF8;
	}; assert_sizeof(GfxPbgAtmosphericFog, 0xFC);
	assert_offsetof(GfxPbgAtmosphericFog, sunEndAngle, 0x58);

	struct GfxPbgVolumetricFog
	{
		float density;
		float baseHeight;
		float halfHeight;
		vec3_t color;
		float scale;
		float anisotropy;
		float sunScale;
		float lightScale;
		float ambientScale;
		char unknown2C[0x4];
		float unknown30[6];
		float unknown48;
		char unknown4C[0x40];
	}; assert_sizeof(GfxPbgVolumetricFog, 0x8C);

	enum GfxPbgFlags : unsigned short
	{
		PBG_FLAG_EXPOSURE = 0x1,
		PBG_FLAG_GRADING = 0x2,
		PBG_FLAG_EFFECTS = 0x4,
		PBG_FLAG_ATMOSPHERIC_FOG = 0x8,
		PBG_FLAG_VOLUMETRIC_FOG = 0x10,
		PBG_FLAG_VISIBILITY = 0x20,
		PBG_FLAG_NO_HEIGHTMAP = 0x8000,
	};

	struct GfxWorldUnknownB0D8Entry
	{
		unsigned int unknown8Count;
		unsigned int blobCount;
		std::uint64_t* unknown8;
		DataBlob* blobs;
		char unknown18[0x8];
	}; assert_sizeof(GfxWorldUnknownB0D8Entry, 0x20);

	struct GfxWorldUnknownB0D8
	{
		unsigned int unknown10Size;
		unsigned int unknown68Count;
		unsigned int unknown70Count;
		unsigned int unknown78Count;
		unsigned char* unknown10;
		char unknown18[0x50];
		unsigned int* unknown68;
		unsigned int* unknown70;
		unsigned char* unknown78;
		GfxWorldUnknownB0D8Entry* entries;
		unsigned int entryCount;
		char unknown8C[0x4];
		std::uint64_t* unknown90;
		unsigned int unknown90Count;
		char unknown9C[0x4];
	}; assert_sizeof(GfxWorldUnknownB0D8, 0xA0);

	struct GfxWorldVolumeUnknown1F9F8
	{
		unsigned int count;
		char unknown4[0x4];
		unsigned char* unknown8;
		unsigned int* unknown10;
	}; assert_sizeof(GfxWorldVolumeUnknown1F9F8, 0x18);

	struct GfxVolumeLightingRow
	{
		unsigned short defaultProfiles[8];
		unsigned short slotProfiles[32];
		std::uint64_t typeMask;
		unsigned int volumeCount;
		unsigned int volumeOffset;
		unsigned int profileCount;
		unsigned int unknown64;
	}; assert_sizeof(GfxVolumeLightingRow, 0x68);

	struct GfxVolumeLightingTable
	{
		GfxVolumeLightingRow rows[10];
		float evRanges[8][2];
	}; assert_sizeof(GfxVolumeLightingTable, 0x450);

	enum VolumeLightingGeometryFlags : std::uint32_t
	{
		VOLUME_LIGHTING_GEOMETRY_FLAG_GLOBAL = 0x10000000,
	};

	struct GfxVolumeLightingGeometry
	{
		char unknown0[0xD8];
		VolumeLightingGeometryFlags flags;
	}; assert_sizeof(GfxVolumeLightingGeometry, 0xDC);

	struct GfxPbgVisibilityProfile
	{
		float unknown0[8];
		float unknown20;
		float unknown24;
		float unknown28[3];
		float unknown34;
		float unknown38[2];
		float unknown40[17];
	}; assert_sizeof(GfxPbgVisibilityProfile, 0x84);

	struct GfxWorldWeatherVolumeLighting
	{
		GfxVolumeLightingTable unknown0;
		unsigned int unknown450Count;
		char unknown454[0x4];
		unsigned char* unknown458;
		unsigned int exposureCount;
		char unknown464[0x4];
		GfxPbgExposure* exposures;
		unsigned int unknown470Count;
		char unknown474[0x4];
		unsigned char* unknown478;
		unsigned int unknown480Count;
		char unknown484[0x4];
		unsigned char* unknown488;
		unsigned int bloomCount;
		char unknown494[0x4];
		GfxPbgBloomCpuParams* bloomCpuParams;
		GfxPbgBloomGpuParams* bloomGpuParams;
		char unknown4A8[0x8];
		GfxImage* bloomCurveImage;
		unsigned int unknown4B8Count;
		char unknown4BC[0x4];
		unsigned char* unknown4C0;
		char unknown4C8[0x8];
		unsigned char* unknown4D0;
		GfxImage* gradingLut;
		GfxImage* displayLut;
		unsigned int atmosphericFogCount;
		char unknown4EC[0x4];
		unsigned char* atmosphericFogs;
		unsigned int volumetricFogCount;
		char unknown4FC[0x4];
		unsigned char* volumetricFogs;
		unsigned int unknown508Count;
		char unknown50C[0x4];
		unsigned char* unknown510;
		unsigned short pbgFlags;
		unsigned char unknown51A;
		unsigned char unknown51B;
		unsigned int unknown51C;
		unsigned char unknown520;
		unsigned char unknown521Count;
		char unknown522[0x6];
		std::uint64_t* unknown528;
		unsigned char* unknown530;
		unsigned short unknown1F9B0Counts[4];
		unsigned int unknown540Count;
		unsigned int unknown544Count;
		unsigned int unknown548Count;
		unsigned int unknown54CCount;
		vec3_t gridMins;
		vec3_t gridMaxs;
		char unknown568[0x1F41A];
		unsigned short unknown1F982Count;
		unsigned int unknown1F984Count;
		unsigned char* unknown1F988;
		unsigned short* unknown1F990;
		unsigned short* unknown1F998;
		unsigned char* unknown1F9A0;
		unsigned char* unknown1F9A8;
		unsigned char* unknown1F9B0[4];
		unsigned int* unknown1F9D0;
		unsigned int* unknown1F9D8;
		unsigned int* unknown1F9E0;
		const char* unknown1F9E8;
		const char* unknown1F9F0;
		GfxWorldVolumeUnknown1F9F8 unknown1F9F8[14];
		unsigned char* unknown1FB48;
		char unknown1FB50[0x8];
	}; assert_sizeof(GfxWorldWeatherVolumeLighting, 0x1FB58);

	struct GfxWorldPrimaryLightCounts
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
	}; assert_sizeof(GfxWorldPrimaryLightCounts, 0x38);

	struct GfxWorldData
	{
		XHash name;
		const char* baseName;
		char unknown10[0x8];
		unsigned int unknown18;
		unsigned int unknown1C;
		unsigned int lastSunPrimaryLightIndex;
		unsigned int unknown24[5];
		Bounds bounds;
		Bounds unknown50;
		GfxWorldDpvsPlanes dpvsPlanes;
		GfxWorldSurfaces surfaces;
		GfxWorldStaticModels smodels;
		unsigned int lightCount;
		char unknown5A0C[0x4];
		GfxWorldLight* lights;
		GfxWorldPrimaryLightCounts primaryLightCounts;
		GfxWorldCellData cells;
		GfxLightmapType lightmapType;
		int lightmapCount;
		int lightmapEvBias;
		unsigned int unknown5AAC;
		GfxWorldLightset* lightset;
		GfxWorldReflectionProbes reflectionProbes;
		int lightingZoneCount;
		char unknown5B4C[0x4];
		Bounds* lightingZoneBounds;
		char unknown5B58[0x4];
		int heightfieldCount;
		char unknown5B60[0x8];
		GfxWorldHeightfield* heightfields;
		char unknown5B70[0x690];
		unsigned int smodelCollectionWordCount;
		unsigned int surfaceWordCount;
		unsigned int unknown6208WordCount;
		unsigned int unknown620CWordCount;
		unsigned int unknown6210;
		unsigned int unknown6214;
		unsigned int unknown6218;
		unsigned int primaryLightWordCount;
		unsigned int probeInstanceWordCount;
		unsigned int spotOmniLightBitCount;
		unsigned int clientWordCount;
		unsigned int lightClientWordCount;
		unsigned int umbraType3WordCount;
		unsigned int decalVolumeWordCount;
		char unknown6238[0x150];
		unsigned int dynEntWordCount;
		unsigned int dynEntCount;
		unsigned int dynEntBitCount;
		unsigned int dynEntLightBitCount;
		char unknown6398[0x98];
		std::uint64_t unknown6430Count;
		unsigned char* unknown6438;
		GfxWorldUnknown6440 unknown6440;
		GfxWorldUmbra umbra;
		GfxWorldUnknown6498 unknown6498;
		StreamTreeAsset* streamTree;
		char unknown64C0[0x8];
		Material* unknown64C8;
		GfxImage* unknown64D0;
		WaterSystem* waterSystem;
		GfxWorldUnknown6640 unknown64E0;
		GfxWorldUnknown6688 unknown6528;
		GfxImage* unknown6538;
		char unknown6540[0x18];
		GfxWorldUnknown66B8 unknown6558;
		GfxWorldDecalVolumes decalVolumes;
		GfxLightGridType lightGridType;
		unsigned char neuralLightGridAvailable;
		char unknown65C2[0x2];
		GfxLightGridZoneBounds lightGridZones[32];
		unsigned int transientZoneCount;
		GfxWorldTransientZone* transientZones[0x7E0];
		char unknownA9C8[0x4];
		unsigned int unknownA9D0Count;
		GfxWorldUnknownA9D0* unknownA9D0;
		char unknownA9D8[0x30];
		unsigned char unknownAA08;
		unsigned char unknownAA09;
		char unknownAA0A[0x6];
		GfxWorldWeather weather;
		GroundDeformationVis* groundDeformationVis;
		GfxWorldUnknownB0D8 unknownB0D8[4];
		GfxWorldWeatherVolumeLighting* volumeLighting;
		std::uint64_t unknownB360;
		unsigned char unknownB368[8];
	}; assert_sizeof(GfxWorldData, 0xB370);

	struct GfxWorld
	{
		XHash name;
		GfxWorldData* data;
	}; assert_sizeof(GfxWorld, 0x10);

	struct StreamTreeAsset
	{
		XHash name;
		StreamTree tree;
		StreamTreeGrid grids[2];
		char unknown130[0x8];
	}; assert_sizeof(StreamTreeAsset, 0x138);

	struct VolumetricCloud
	{
		XHash name;
		GfxImage* images[4];
		char unknown28[0x90];
	}; assert_sizeof(VolumetricCloud, 0xB8);

	struct GroundDeformationVis
	{
		XHash name;
		ParticleSystemDef* vfx[9];
	}; assert_sizeof(GroundDeformationVis, 0x50);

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
		unsigned int spatialPartitionIndex;
		unsigned short clientId[2];
		unsigned int scriptableMapIndex;
		unsigned char dynEntityListId[2];
		unsigned short scriptableSubIndex;
		unsigned short transientIndexStored;
		unsigned char scriptableMaxPartCount;
		bool spawnActive;
		char unknown44[0x3];
		char collisionFlags;
		bool isTransient;
		bool transientZoneLoaded;
		char unknown4A;
		unsigned char unknown4B;
		char clientActiveMask;
		unsigned char unknown4D;
		DynEntityType type;
		unsigned char priority;
	}; assert_sizeof(DynEntityDef, 0x50);
	assert_offsetof(DynEntityDef, scriptableMapIndex, 0x38);
	assert_offsetof(DynEntityDef, type, 0x4E);

	struct DynEntityList
	{
		XHash name;
		char unknown8[0x4];
		unsigned int dynEntCount;
		DynEntityDef* dynEntDefList;
		SpatialPartition_TransientPopulation* dynEntSpatialPopulation[2];
		SpatialPartition_Population_Node dynEntNoSpatialList;
		SpatialPartition_Population_Node dynEntNoSpatialListTail;
	}; assert_sizeof(DynEntityList, 0x30);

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
		Material* unknown30;
		Material* unknown38;
		FxCombinedDef pieceBreakEffect;
		FxCombinedDef shatterEffect;
		FxCombinedDef shatterSmallEffect;
		FxCombinedDef crackDecalEffect;
		char unknown60[0x40];
	}; assert_sizeof(FxGlassDef, 0xA0);

	struct FxGlassTransientLookup
	{
		unsigned short globalPieceStartIndex;
		unsigned short transientIndex;
	}; assert_sizeof(FxGlassTransientLookup, 0x4);

	struct FxGlassGlobals
	{
		FxGlassDef* defs;
		FxGlassTransientLookup* glassTransientLookup;
		unsigned short* unknown10;
		unsigned short unknown10Count;
		char unknown1A[0x2];
		unsigned int defCount;
		unsigned int glassTransientLookupCount;
		char unknown24[0x10];
		unsigned int pieceCount;
		float pieceArea;
		char unknown3C[4];
	}; assert_sizeof(FxGlassGlobals, 0x40);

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
		float unknown1C;
		float radius;
		vec2_t texCoordOrigin;
		unsigned int supportMask;
		float areaX2;
		unsigned short unknown34;
		unsigned char defIndex;
		unsigned char vertCount;
		unsigned char fanDataCount;
		char unknown39[3];
	}; assert_sizeof(FxGlassInitPieceState, 0x3C);

	struct FxGlassPieceSubEntry
	{
		char* unknown0;
		unsigned short* unknown8;
		char* unknown10;
		unsigned int unknown0Count;
		unsigned int unknown8Count;
		unsigned int unknown10Count;
		char unknown24[4];
	}; assert_sizeof(FxGlassPieceSubEntry, 0x28);

	struct FxGlassPieceDef
	{
		FxGlassPieceSubEntry* entries;
		unsigned int entryCount;
		char unknownC[0x4];
		Material* material;
		char unknown18[0xA8];
	}; assert_sizeof(FxGlassPieceDef, 0xC0);

	struct FxGlassSystem
	{
		FxGlassInitPieceState* initPieceStates;
		std::uint64_t* unknown8;
		char* unknown10;
		char* unknown18;
		char* unknown20;
		unsigned int* unknown28;
		FxGlassPieceDef* pieceDefs;
		unsigned short* unknown38;
		unsigned int* unknown40;
		char* unknown48;
		char* unknown50;
		float* unknown58;
		unsigned int* unknown60;
		unsigned int pieceLimit;
		unsigned int pieceWordCount;
		unsigned int activePieceCount;
		unsigned int firstFreePiece;
		unsigned int geoDataLimit;
		unsigned int geoDataCount;
		unsigned int initGeoDataCount;
		unsigned int pieceDefCount;
		unsigned int initPieceCount;
		char unknown8C[0xC];
	}; assert_sizeof(FxGlassSystem, 0x98);
	assert_offsetof(FxGlassSystem, pieceLimit, 0x68);
	assert_offsetof(FxGlassSystem, initPieceCount, 0x88);

	struct FxWorldTransientZone
	{
		XHash name;
		std::uint64_t* unknown8;
		char unknown10[8];
		FxGlassSystem glassSys;
	}; assert_sizeof(FxWorldTransientZone, 0xB0);

	struct FxWorld
	{
		XHash name;
		FxWorldTransientZone* transientZones[2016];
		FxGlassGlobals glassGlob;
		FxGlassSystem glassSys;
		char unknown3FE0[0x118];
	}; assert_sizeof(FxWorld, 0x40F8);

	enum EdgeQueryType : std::uint8_t
	{
		EDGE_QUERY_LADDER = 2,
	};

	struct FlaggedEdgeMetadata
	{
		float packedAdjacentNormal;
		unsigned short packedOpenAngle;
		unsigned char unknown6;
		unsigned int flags;
	}; assert_sizeof(FlaggedEdgeMetadata, 0xC);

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
		float4 (*edges)[2];
		FlaggedEdgeMetadata* edgeMetadata;
		PMROctreeMetadata* edgeOctrees;
		PMROctreeNodeSet* edgeOctreeNodeSets;
		unsigned int* edgeIndices;
		EdgeAdjacencyMetadata* edgeAdjacencyMetadata;
		EdgeAdjacency* edgeAdjacency;
		vec3_t mins;
		vec3_t maxs;
		unsigned int transientIndex;
		unsigned int dynamicQueryTypes;
		unsigned int staticQueryTypes;
		unsigned int numDynamicEdges;
		unsigned int numStaticEdges;
		unsigned int numEdges;
		unsigned int numEdgeOctrees;
		unsigned int numEdgeOctreeNodeSet;
		unsigned int numEdgeIndices;
		unsigned int numEdgeAdjacencyMetadata;
		unsigned int numEdgeAdjacency;
		char unknown84[4];
	}; assert_sizeof(MapEdgeList, 0x88);
	assert_offsetof(MapEdgeList, numEdges, 0x6C);
	assert_offsetof(MapEdgeList, numEdgeAdjacency, 0x80);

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
		ClientTriggerModel* models;
		ClientTriggerHull* hulls;
		TriggerSlab* slabs;
		unsigned int count;
		unsigned int hullCount;
		unsigned int slabCount;
		char unknown24[4];
	}; assert_sizeof(ClientMapTriggers, 0x28);

	struct CTAudRvbPanInfo
	{
		bool hasCustomPosition;
		vec3_t position;
		float maxWallDistance;
		float minReverbVolume;
	}; assert_sizeof(CTAudRvbPanInfo, 0x18);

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
		const XModel* model;
		XAnimParts* animation;
		char unknown10[0x18];
		scr_string_t animationTreeName;
		scr_string_t name;
		char unknown30[0x8];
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

	struct MapEntsByteList
	{
		unsigned int unknown0;
		unsigned int unknown4;
		char* unknown8;
	}; assert_sizeof(MapEntsByteList, 0x10);

	struct MapEntsSpawnRecordEntry
	{
		std::uint64_t key;
		scr_string_t unknown8;
		char unknownC[0x4];
	}; assert_sizeof(MapEntsSpawnRecordEntry, 0x10);

	struct MapEntsSpawnRecord
	{
		char unknown0[0x4];
		scr_string_t unknown4;
		scr_string_t unknown8;
		scr_string_t unknownC;
		char unknown10[0x24];
		unsigned int entryCount;
		char unknown38[0x8];
		MapEntsSpawnRecordEntry* entries;
	}; assert_sizeof(MapEntsSpawnRecord, 0x48);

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

	struct MapEntsKeyedRecordList
	{
		unsigned int count;
		char* records;
	}; assert_sizeof(MapEntsKeyedRecordList, 0x10);

	struct MapEntsScriptableInstance
	{
		ScriptableDef* def;
		char unknown8[0x28];
		scr_string_t classname;
		scr_string_t target;
		scr_string_t targetname;
		scr_string_t script_linkname;
		scr_string_t script_linkto;
		scr_string_t script_noteworthy;
		scr_string_t unknown48;
		char unknown4C[0x8];
		unsigned int unknown54;
		MapEntsKeyedRecordList* unknown58;
	}; assert_sizeof(MapEntsScriptableInstance, 0x60);

	struct MapEntsUnknown3C0Record28
	{
		char unknown0[0x10];
		char* unknown10;
		unsigned short* unknown18;
		unsigned int unknown20;
	}; assert_sizeof(MapEntsUnknown3C0Record28, 0x28);

	struct MapEntsScriptStringRecord0C
	{
		scr_string_t name;
		char unknown4[0x8];
	}; assert_sizeof(MapEntsScriptStringRecord0C, 0xC);

	struct MapEntsScriptStringRecord14
	{
		scr_string_t name;
		char unknown4[0x10];
	}; assert_sizeof(MapEntsScriptStringRecord14, 0x14);

	struct MapEntsScriptableNames
	{
		unsigned int unknown0;
		char* unknown8;
		unsigned int unknown10;
		char* unknown18;
		unsigned int unknown20;
		MapEntsScriptStringRecord0C* unknown28;
		short unknown30;
		MapEntsScriptStringRecord14* unknown38;
		unsigned int unknown40;
		MapEntsScriptStringRecord* unknown48;
		unsigned int unknown50;
		MapEntsScriptStringRecord* unknown58;
		char unknown60[0x8];
	}; assert_sizeof(MapEntsScriptableNames, 0x68);

	struct MapEntsScriptablePartition
	{
		MapEntsUnknown3C0Record28* records;
		SpatialPartition_Tree* tree;
		unsigned int count;
	}; assert_sizeof(MapEntsScriptablePartition, 0x18);

	struct MapEntsScriptableLimits
	{
		unsigned int unknown0[9];
		unsigned int unknown24;
		unsigned int unknown28;
	}; assert_sizeof(MapEntsScriptableLimits, 0x2C);

	struct MapEntsScriptables
	{
		unsigned int instanceCount;
		unsigned int unknown4;
		unsigned int unknown8;
		unsigned int partCount;
		unsigned int unknown10;
		unsigned int serverInstanceCount;
		unsigned int serverFixedPartCount;
		unsigned int unknown1C;
		unsigned int unknown20[12];
		unsigned int physicsLimits[6];
		char unknown68[0x8];
		MapEntsScriptableInstance* instances;
		unsigned int unknown78;
		char* unknown80;
		unsigned int unknown88;
		char* unknown90;
		MapEntsWordListForest unknown98;
		char unknownA8[0x8];
		MapEntsScriptableNames names;
		MapEntsScriptablePartition partition;
		MapEntsScriptableLimits* unknown130;
		unsigned char unknown138;
		char unknown139[7];
		MapEntsWordList* unknown140;
		char unknown148[0x8];
	}; assert_sizeof(MapEntsScriptables, 0x150);

	struct MapEntsScriptableRecord18
	{
		char unknown0[0x8];
		ScriptableDef* def;
		char unknown10[0x8];
	}; assert_sizeof(MapEntsScriptableRecord18, 0x18);

	struct MapEntsUnknown438
	{
		unsigned char unknown0;
		char* unknown8;
		unsigned short unknown10;
		MapEntsScriptableRecord18* unknown18;
		unsigned short unknown20;
		char* unknown28;
		unsigned short unknown30;
		char* unknown38;
		unsigned short unknown40;
		char* unknown48;
	}; assert_sizeof(MapEntsUnknown438, 0x50);

	struct MapEntsUnknown488Record
	{
		char unknown0[0x8];
		scr_string_t name;
		char unknownC[0x14];
	}; assert_sizeof(MapEntsUnknown488Record, 0x20);

	struct MapEntsUnknown488
	{
		char* unknown0;
		MapEntsUnknown488Record* records;
		unsigned short recordCount;
		unsigned short unknown12;
	}; assert_sizeof(MapEntsUnknown488, 0x18);

	struct MapEntsWordPair
	{
		unsigned char unknown0;
		unsigned int* unknown8;
	}; assert_sizeof(MapEntsWordPair, 0x10);

	struct MapEntsUnknown5B0Record20
	{
		char unknown0[0x4];
		unsigned int unknown4;
		unsigned int* unknown8;
		unsigned short unknown10;
		unsigned short* unknown18;
	}; assert_sizeof(MapEntsUnknown5B0Record20, 0x20);

	struct MapEntsUnknown4A0Record38
	{
		std::uint64_t nameHash;
		char unknown8[0x3];
		unsigned char unknownB;
		char* unknown10;
		unsigned char unknown18;
		MapEntsUnknown5B0Record20* unknown20;
		unsigned short unknown28;
		unsigned short* unknown30;
	}; assert_sizeof(MapEntsUnknown4A0Record38, 0x38);

	struct MapEntsUnknown5B0Record48Entry
	{
		const char* name;
		char unknown8[0x8];
		unsigned char* unknown10;
		char unknown18[0x8];
	}; assert_sizeof(MapEntsUnknown5B0Record48Entry, 0x20);

	struct MapEntsUnknown5B0Record48
	{
		char unknown0[0x8];
		unsigned short unknown8;
		MapEntsUnknown4A0Record38* unknown10;
		unsigned short unknown18;
		unsigned short* unknown20;
		unsigned short unknown28;
		MapEntsUnknown5B0Record48Entry* unknown30;
		MapEntsWordListForest unknown38;
	}; assert_sizeof(MapEntsUnknown5B0Record48, 0x48);

	struct MapEntsShortList
	{
		unsigned short count;
		unsigned int* unknown8;
	}; assert_sizeof(MapEntsShortList, 0x10);

	struct MapEntsUnknown4A0Record40
	{
		std::uint64_t nameHash;
		unsigned int unknown8;
		unsigned int unknownC;
		unsigned int unknown10;
		unsigned int unknown14;
		float unknown18[8];
		unsigned int unknown38;
		unsigned int unknown3C;
	}; assert_sizeof(MapEntsUnknown4A0Record40, 0x40);

	struct MapEntsUnknown4A0
	{
		unsigned char unknown0;
		MapEntsUnknown4A0Record40* unknown8;
		unsigned int unknown10;
		char* unknown18;
		unsigned short unknown20;
		MapEntsWordPair* unknown28;
		unsigned short unknown30;
		MapEntsUnknown5B0Record48* unknown38;
		MapEntsShortList unknown40;
		char unknown50[0x50];
		MapEntsWordListForest* unknownA0;
	}; assert_sizeof(MapEntsUnknown4A0, 0xA8);

	struct MapEntsAssetLists
	{
		ScriptableDef** scriptables;
		unsigned int scriptableCount;
		XAnimDynamicBones** dynamicBones;
		unsigned int dynamicBonesCount;
		XAnimProceduralBones** proceduralBones;
		unsigned int proceduralBonesCount;
	}; assert_sizeof(MapEntsAssetLists, 0x30);

	struct SoundSubmix;
	struct SoundSpeakerMap;
	struct SndFutz;
	struct SoundCone;
	struct SndOcclusionSetting;

	struct MapEntsSoundModifiers
	{
		SndModifier** modifiers;
		unsigned char count;
	}; assert_sizeof(MapEntsSoundModifiers, 0x10);

	struct MapEntsSoundData
	{
		SoundSubmix* submix;
		SoundSpeakerMap* speakerMap;
		SndFutz* futz;
		SoundCone* cone;
		SndOcclusionSetting* occlusion;
		char unknown28[0x8];
		MapEntsSoundModifiers* modifiers;
		char unknown38[0xE8];
	}; assert_sizeof(MapEntsSoundData, 0x120);

	struct MapEntsSoundRecord
	{
		char unknown0[0x8];
		MapEntsSoundData* data;
		char* unknown10;
		char unknown18[0x8];
		SndAsset* asset;
		char unknown28[0x8];
	}; assert_sizeof(MapEntsSoundRecord, 0x30);

	struct MapEntsSoundList
	{
		char unknown0[0x10];
		MapEntsSoundRecord* records;
		char unknown18[0x8];
		char* unknown20;
		char unknown28[0xC];
		unsigned short count;
		char unknown36[0xB];
		unsigned char unknown41;
		char unknown42[0x6];
	}; assert_sizeof(MapEntsSoundList, 0x48);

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

	struct MapEntsOneshotEffect
	{
		vec3_t origin;
		vec3_t angles;
		char unknown18[0x8];
		MapEntsSoundList* sounds;
		float radius;
		int delayMsec;
		ParticleSystemDef* vfx;
		unsigned int unknown38;
		char priority;
		char unknown3D;
		unsigned char areaSwap[2];
		char unknown40[0x8];
	}; assert_sizeof(MapEntsOneshotEffect, 0x48);

	struct MapEntsVfxSoundRecord
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		ParticleSystemDef* vfx;
		float radius;
		char unknown34[0x6];
		unsigned char areaSwap[2];
		char unknown3C[0x4];
	}; assert_sizeof(MapEntsVfxSoundRecord, 0x40);

	struct MapEntsSoundUser30
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x6];
		unsigned char areaSwap[2];
	}; assert_sizeof(MapEntsSoundUser30, 0x30);

	struct MapEntsSoundUser38
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x6];
		unsigned char areaSwap[2];
		char unknown30[0x8];
	}; assert_sizeof(MapEntsSoundUser38, 0x38);

	struct MapEntsSoundUser40
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x6];
		unsigned char areaSwap[2];
		char unknown30[0x10];
	}; assert_sizeof(MapEntsSoundUser40, 0x40);

	struct MapEntsSoundUser1D0
	{
		char unknown0[0x20];
		MapEntsSoundList* sounds;
		char unknown28[0x6];
		unsigned char areaSwap[2];
		char unknown30[0x18C];
		float unknown1BC;
		char unknown1C0[0xC];
		unsigned int unknown1CC;
	}; assert_sizeof(MapEntsSoundUser1D0, 0x1D0);

	struct MapEntsScriptStringPair
	{
		scr_string_t unknown0;
		scr_string_t unknown4;
		char unknown8[0x1C];
	}; assert_sizeof(MapEntsScriptStringPair, 0x24);

	struct MapFxSoundReflectionZone
	{
		char unknown0[0x8];
		WeaponSndReflectionZone* zone;
		char unknown10[0x1A0];
	}; assert_sizeof(MapFxSoundReflectionZone, 0x1B0);

	struct MapFxObjectsData
	{
		unsigned int oneshotEffectCount;
		MapEntsOneshotEffect* oneshotEffects;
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
		MapEntsSoundUser1D0* unknown70;
		SpatialPartition_Tree* unknown78;
		unsigned int unknown80;
		MapEntsVfxSoundRecord* unknown88;
		SpatialPartition_Tree* unknown90;
		unsigned int unknown98;
		MapEntsScriptStringPair* unknownA0;
		unsigned int unknownA8;
		char* unknownB0;
		SpatialPartition_Tree* unknownB8;
		unsigned int unknownC0;
		MapFxSoundReflectionZone* unknownC8;
		SpatialPartition_Tree* unknownD0;
		unsigned int unknownD8;
		unsigned short* unknownE0;
		char unknownE8[0x8];
		unsigned int unknownF0;
		char* unknownF8;
		FxGlassPieceDef* unknown100;
		unsigned int unknown108;
		char unknown10C[4];
	}; assert_sizeof(MapFxObjectsData, 0x110);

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

	struct MapFxObjects
	{
		XHash name;
		char unknown8[0x8];
		MapFxObjectsData effects;
		MapEntsScriptStringPairList unknown120;
		unsigned int unknown130;
		scr_string_t* unknown138;
		MapEntsUnknown778 unknown140;
		unsigned int effectCount;
		char unknown154[0x4];
	}; assert_sizeof(MapFxObjects, 0x158);

	struct MapEntsMayhemRecord
	{
		MayhemData* mayhem;
		char* unknown8;
		char unknown10[0x50];
	}; assert_sizeof(MapEntsMayhemRecord, 0x60);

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

	struct MapEntsUnknown220Data
	{
		char unknown0[0x58];
		unsigned int unknown58;
		char* unknown60;
	}; assert_sizeof(MapEntsUnknown220Data, 0x68);

	struct MapEntsUnknown220Record40
	{
		char* unknown0;
		char* unknown8;
		unsigned int* unknown10;
		char* unknown18;
		char unknown20[0xC];
		unsigned int unknown2C;
		unsigned int unknown30;
		unsigned int unknown34;
		unsigned int unknown38;
		char unknown3C[0x4];
	}; assert_sizeof(MapEntsUnknown220Record40, 0x40);

	struct MapEntsUnknown220Record18
	{
		char unknown0[0x8];
		unsigned int unknown8;
		unsigned short* unknown10;
	}; assert_sizeof(MapEntsUnknown220Record18, 0x18);

	struct MapEntsUnknown220Record60
	{
		char* unknown0;
		char* unknown8;
		char* unknown10;
		char unknown18[0x30];
		unsigned int unknown48;
		unsigned int unknown4C;
		unsigned int unknown50;
		char unknown54[0xC];
	}; assert_sizeof(MapEntsUnknown220Record60, 0x60);

	enum WaterBodyType : unsigned int
	{
		WATER_BODY_TILES = 0,
		WATER_BODY_MESH = 1,
	};

	struct MapEntsUnknown220
	{
		const char* unknown0;
		char unknown8[0x10];
		const char* unknown18;
		const char* unknown20;
		unsigned int unknown28;
		unsigned int unknown2C;
		WaterBodyType waterBodyType;
		unsigned int unknown34;
		unsigned int* unknown38;
		unsigned int unknown40;
		unsigned int* unknown48;
		unsigned int unknown50;
		unsigned int* unknown58;
		char unknown60[0x8];
		MapEntsUnknown220Data* unknown68;
		unsigned int unknown70;
		unsigned int unknown74;
		char* unknown78;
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
		MapEntsUnknown220Record40* unknown110;
		char unknown118[0x5C];
		unsigned int unknown174;
		unsigned int unknown178;
		unsigned int* unknown180;
		unsigned int unknown188;
		char* unknown190;
		MapEntsUnknown220Record18* unknown198;
		char unknown1A0[0x44];
		unsigned int unknown1E4;
		unsigned int unknown1E8;
		unsigned int* unknown1F0;
		unsigned int unknown1F8;
		char* unknown200;
		MapEntsUnknown220Record60* unknown208;
		char unknown210[0x10];
	}; assert_sizeof(MapEntsUnknown220, 0x220);

	struct MapEntsUnknown830Record
	{
		char unknown0[0x14];
		unsigned int unknown14;
		char* unknown18;
	}; assert_sizeof(MapEntsUnknown830Record, 0x20);

	struct MapEntsUnknown840Record
	{
		char* unknown0;
		char* unknown8;
		char unknown10[0x28];
		unsigned int unknown38;
		unsigned int unknown3C;
	}; assert_sizeof(MapEntsUnknown840Record, 0x40);

	struct MapEntsUnknown860Record
	{
		const char* name;
		char unknown8[0x18];
		unsigned int unknown20;
		char* unknown28;
	}; assert_sizeof(MapEntsUnknown860Record, 0x30);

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

	struct MapEntsDynEnts
	{
		unsigned int dynEntCount;
		unsigned short dynEntityListsCount;
		DynEntityListId* dynEntListIds;
		unsigned short unknown10[4];
		unsigned short dynEntNoSpatialCount;
		unsigned short dynEntMaxClientHistoryCount;
		unsigned short unknown1C;
		unsigned short dynEntPosePartCounts[256];
		char unknown21E[0x2];
		MapEntsUnknown38* unknown220[2];
		MapEntsWordLists* unknown230[2];
		char unknown240[0x8];
		MapEntsWordListForest unknown248;
	}; assert_sizeof(MapEntsDynEnts, 0x258);

	struct AIType;
	struct ScriptBrushModelDef;

	struct MapGameSpawner
	{
		char unknown0[0x18];
		MapEntsSpawnRecordEntry* entries;
		char unknown20[0x8];
		unsigned int entryCount;
		scr_string_t unknown2C;
		scr_string_t unknown30;
		char unknown34[0x4];
		AIType* aiType;
	}; assert_sizeof(MapGameSpawner, 0x40);

	struct MapGameEntities
	{
		MapEntsEntityTable entityTable;
		unsigned int spawnerCount;
		MapGameSpawner* spawners;
		unsigned int scriptBrushModelCount;
		ScriptBrushModelDef** scriptBrushModels;
	}; assert_sizeof(MapGameEntities, 0x60);

	struct MapGamePhysicsRecord
	{
		char unknown0[0x10];
		PhysicsAsset* physicsAsset;
	}; assert_sizeof(MapGamePhysicsRecord, 0x18);

	struct MapGamePhysics
	{
		MapGamePhysicsRecord* records;
		char* unknown8;
		char* unknown10;
		char* unknown18;
		char* unknown20;
		char* unknown28;
		unsigned int recordCount;
		unsigned int unknown34;
		unsigned int unknown38;
		unsigned int unknown3C;
		unsigned int unknown40;
	}; assert_sizeof(MapGamePhysics, 0x48);

	struct MapGameObjects
	{
		XHash name;
		char unknown8[0x8];
		MapGameEntities* entities;
		MapEntsScriptables* scriptables;
		MapEntsUnknown4A0* unknown20;
		MapEntsUnknown438* unknown28;
		MapEntsUnknown488* unknown30;
		MapEntsDynEnts* dynEnts;
		MapGamePhysics physics;
		char unknown88[0x8];
	}; assert_sizeof(MapGameObjects, 0x90);

	struct MapEntsUnknown30Record
	{
		char unknown0[0x28];
		char* unknown28;
		char unknown30[0x8];
	}; assert_sizeof(MapEntsUnknown30Record, 0x38);

	struct GfxWaterParticleLayer
	{
		char unknown0[0x10];
		char unknown10[0x8];
		char unknown18[0x20];
	}; assert_sizeof(GfxWaterParticleLayer, 0x38);

	enum GfxWaterDynamicsFlags : unsigned int
	{
		WATER_DYNAMICS_FLAG_UNKNOWN_10 = 0x10,
		WATER_DYNAMICS_FLAG_BODY_MASK_WEIGHT = 0x100,
		WATER_DYNAMICS_FLAG_UNKNOWN_800 = 0x800,
		WATER_DYNAMICS_FLAG_UNKNOWN_1000 = 0x1000,
	};

	struct GfxWaterDynamics
	{
		unsigned int flags;
		unsigned int waveCount;
		char unknown8[0xC];
		unsigned int unknown14;
		float unknown18[3];
		vec3_t baseColor;
		char unknown30[0xC0];
		GfxWaterParticleLayer particleLayers[4];
		float maxDisplacement[2];
		char unknown1D8[0x8];
		char unknown1E0[0x44];
		char unknown224[0x14];
		float unknown238;
		char unknown23C[0x4];
		float unknown240[3];
		char unknown24C[0x5C];
		char unknown2A8[0x4C];
		char unknown2F4[0x20];
		char unknown314[0xC];
		char unknown320[0x20];
		char unknown340[0x50];
		char unknown390[0x8];
	}; assert_sizeof(GfxWaterDynamics, 0x398);
	assert_offsetof(GfxWaterDynamics, maxDisplacement, 0x1D0);
	assert_offsetof(GfxWaterDynamics, unknown340, 0x340);

	struct GfxWaterRawMesh
	{
		unsigned int firstIndex;
		unsigned int indexCount;
		unsigned short tileIndex;
		unsigned short bodyIndex;
		Bounds bounds;
	}; assert_sizeof(GfxWaterRawMesh, 0x24);

	struct MapEnts
	{
		XHash name;
		unsigned int unknown8;
		char unknownC[0x4];
		unsigned int unknown10;
		char* unknown18;
		char unknown20[0x8];
		unsigned int unknown28;
		MapEntsUnknown30Record* unknown30;
		MapEntsSpawnList spawnList;
		MapEntsSplineList splineList;
		unsigned int havokEntsShapeDataSize;
		char* havokEntsShapeData;
		unsigned int transientZoneCount;
		MapEntsTrZone** transientZones;
		char* unknown78;
		char unknown80[0x4];
		unsigned int numEdgeLists;
		MapEdgeList** edgeLists;
		SpatialPartition_Tree* edgeListSpatialTree;
		MapEntsUnknown18* unknown98;
		unsigned int numClientModels;
		CM_ClientModel* clientModels;
		MapEntsDynEnts dynEnts;
		unsigned int unknown308;
		MapEntsScriptStringRecord* unknown310;
		MapEntsScriptables scriptables;
		MapEntsUnknown438 unknown468;
		MapEntsUnknown488 unknown4B8;
		MapEntsUnknown4A0 unknown4D0;
		unsigned int mayhemCount;
		MapEntsMayhemRecord* mayhems;
		unsigned int decalListCount;
		MapEntsDecalList* decalLists;
		unsigned int unknown598;
		char* unknown5A0;
		unsigned int unknown5A8;
		char* unknown5B0;
		unsigned int unknown5B8;
		char* unknown5C0;
		unsigned int unknown5C8;
		char* unknown5D0;
		unsigned int unknown5D8;
		MapEntsUnknown220* unknown5E0;
		unsigned int unknown5E8;
		unsigned int* unknown5F0;
		unsigned int unknown5F8;
		MapEntsUnknown830Record* unknown600;
		unsigned int unknown608;
		MapEntsUnknown840Record* unknown610;
		unsigned int unknown618;
		char* unknown620;
		unsigned int unknown628;
		MapEntsUnknown860Record* unknown630;
		char unknown638[0x18];
		SpatialPartition_Tree* unknown650;
		char unknown658[0x4];
		unsigned int vectorFieldCount;
		VectorField** vectorFields;
		unsigned int unknown668;
		unsigned int waterVisCount;
		WaterVis** waterVis;
		unsigned int* unknown678;
		unsigned int unknown680;
		char unknown684[0xC];
		unsigned int unknown690;
		unsigned int unknown694;
		unsigned int unknown698;
		unsigned int unknown69C;
		char unknown6A0[0x4];
		unsigned int waterRawMeshCount;
		unsigned int unknown6A8;
		unsigned int unknown6AC;
		GfxWaterDynamics* waterDynamics;
		char* unknown6B8;
		char* unknown6C0;
		unsigned short* unknown6C8;
		unsigned short* unknown6D0;
		char* unknown6D8;
		char* unknown6E0;
		MapEntsUnknown220 unknown6E8;
		GfxWaterRawMesh* waterRawMeshes;
		char* unknown910;
		char* unknown918;
		unsigned short* unknown920;
		char unknown928[0x18];
		MapEntsUnknownB70* unknown940;
	}; assert_sizeof(MapEnts, 0x948);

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

	struct LightState;
	struct SndAcoustics;

	struct ClipMapUnknown18
	{
		ExtentBounds bounds;
		vec3_t sunDirection;
		float unknown24;
		vec3_t sunColor;
		float unknown34;
		float unknown38;
		char unknown3C[2];
		unsigned short entryCount;
		unsigned char sunPrimaryLightIndex;
		char unknown41[3];
		vec3_t skyRotationAngles;
		Material* material;
		Material* unknown58;
		ClipMapUnknown18Entry* entries;
		char unknown68[0x8];
		void* timeLapseSky;
		LightState* lightState;
	}; assert_sizeof(ClipMapUnknown18, 0x80);

	struct ClipMapUnknown40
	{
		char unknown0[0x8];
		unsigned int count;
		char* unknown10;
		unsigned int* unknown18;
	}; assert_sizeof(ClipMapUnknown40, 0x20);

	struct ClipMapIndoorExclusionTile
	{
		IndoorExclusionTile* tile;
		char* unknown8;
	}; assert_sizeof(ClipMapIndoorExclusionTile, 0x10);

	struct ClipMapIndoorExclusionCell
	{
		unsigned int tileCount;
		char unknown4[4];
		ClipMapIndoorExclusionTile* tiles;
	}; assert_sizeof(ClipMapIndoorExclusionCell, 0x10);

	struct clipMap_t
	{
		XHash name;
		MapEnts* mapEnts;
		ClipMapUnknown18* unknown10;
		char* havokWorldShapeData;
		char* unknown20;
		char* unknown28;
		const char* unknown30;
		const char* mapName;
		WeatherMapDef* weatherMap;
		struct LightState** lightStates;
		ClipMapIndoorExclusionCell* indoorExclusionCells;
		SndAcoustics* acoustics;
		ClipMapUnknown40* unknown60;
		unsigned int unknown68;
		float gravity;
		float northYaw;
		unsigned int unknown74;
		vec3_t broadphaseMin;
		vec3_t broadphaseMax;
		vec2_t unknown90;
		vec2_t unknown98;
		ExtentBounds playableBounds;
		char unknownB8[0x20];
		unsigned int havokWorldShapeDataSize;
		char unknownDC[0x2100];
		unsigned int unknown21DC;
		unsigned int unknown21E0;
		float unknown21E4[6];
		unsigned char unknown21FC;
		unsigned char unknown21FD;
		unsigned char unknown21FE;
		unsigned char lightStateCount;
		char unknown2200[3];
		unsigned char unknown2203;
		unsigned char unknown2204;
		char unknown2205[3];
	}; assert_sizeof(clipMap_t, 0x2208);
	assert_offsetof(clipMap_t, gravity, 0x6C);
	assert_offsetof(clipMap_t, playableBounds, 0xA0);
	assert_offsetof(clipMap_t, havokWorldShapeDataSize, 0xD8);
	assert_offsetof(clipMap_t, unknown21DC, 0x21DC);
	assert_offsetof(clipMap_t, unknown2203, 0x2203);

	struct LocalizeEntry
	{
		XHash name;
		const char* value;
	}; assert_sizeof(LocalizeEntry, 0x10);

	struct HyperPoseAsmAsset;

	struct XAnimSetParametersEntry
	{
		scr_string_t name;
		char unknown4[0x14];
		HyperPoseAsmAsset* hyperPose;
		char unknown20[0x10];
	}; assert_sizeof(XAnimSetParametersEntry, 0x30);

	struct XAnimSetParameters
	{
		XHash name;
		char unknown8[0x10];
		HyperPoseAsmAsset* hyperPose;
		char unknown20[0x10];
		unsigned int entryCount;
		char unknown34[4];
		XAnimSetParametersEntry* entries;
	}; assert_sizeof(XAnimSetParameters, 0x40);

	struct LocalizeAssetEntryDev
	{
		XHash name;
		const char* value;
	}; assert_sizeof(LocalizeAssetEntryDev, 0x10);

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
		char unknown10[0x8];
	}; assert_sizeof(ClientCharacter, 0x18);

	struct MovieUnknown10Entry
	{
		std::uint64_t* values;
		unsigned int valueCount;
		unsigned int chunkSize;
		std::uint64_t size;
	}; assert_sizeof(MovieUnknown10Entry, 0x18);

	struct MovieUnknown10
	{
		bool unknown0;
		bool unknown1;
		MovieUnknown10Entry* unknown8;
		const char* unknown10;
	}; assert_sizeof(MovieUnknown10, 0x18);

	struct MovieUnknown90
	{
		char unknown0[8];
		Movie* movie;
	}; assert_sizeof(MovieUnknown90, 0x10);

	struct MovieUnknownA0
	{
		char unknown0[0xC];
		unsigned char type;
		char unknownD[3];
		const char* string;
	}; assert_sizeof(MovieUnknownA0, 0x18);

	struct Movie
	{
		XHash name;
		const char* unknown8;
		MovieUnknown10 unknown10[2];
		std::uint64_t unknown40;
		char unknown48[0x10];
		GfxImage* image;
		float unknown60;
		char unknown64[8];
		unsigned int unknown6C;
		char unknown70[0x20];
		MovieUnknown90* unknown90;
		unsigned int unknown90Count;
		MovieUnknownA0* unknownA0;
		unsigned int unknownA0Count;
	}; assert_sizeof(Movie, 0xB0);

	struct ScenarioUnknown18
	{
		XHash name;
		const char* unknown8;
		char unknown10[0x10];
		const char* unknown20;
		const char* unknown28;
		char unknown30[0xE0];
	}; assert_sizeof(ScenarioUnknown18, 0x110);

	struct ScenarioUnknown20
	{
		XHash name;
		const char* unknown8;
		const char* unknown10;
		unsigned int unknown20Count;
		char unknown1C[4];
		std::uint64_t* unknown20;
		const char* unknown28;
		std::uint64_t unknown38Count;
		std::uint64_t* unknown38;
		std::uint64_t unknown48Count;
		unsigned int* unknown48;
		char unknown50[8];
	}; assert_sizeof(ScenarioUnknown20, 0x58); assert_offsetof(ScenarioUnknown20, unknown48, 0x48);

	struct ScenarioUnknown28
	{
		char unknown[0x10];
	};

	struct ScenarioUnknown30
	{
		XHash name;
		const char* unknown8;
		char unknown10[8];
		const char* unknown18;
		char unknown20[0x18];
	}; assert_sizeof(ScenarioUnknown30, 0x38);

	struct ScenarioStringPair
	{
		const char* unknown0;
		const char* unknown8;
	}; assert_sizeof(ScenarioStringPair, 0x10);

	struct ScenarioUnknown40
	{
		XHash name;
		unsigned int pairCount;
		char unknownC[4];
		ScenarioStringPair* pairs;
	}; assert_sizeof(ScenarioUnknown40, 0x18);

	struct Scenario
	{
		XHash name;
		unsigned int unknown18Count;
		unsigned int unknown20Count;
		unsigned int unknown28Count;
		unsigned int unknown30Count;
		unsigned int unknown40Count;
		char unknown1C[4];
		ScenarioUnknown18* unknown18;
		ScenarioUnknown20* unknown20;
		ScenarioUnknown28* unknown28;
		ScenarioUnknown30* unknown30;
		ScenarioUnknown40* unknown40;
	}; assert_sizeof(Scenario, 0x48);

	struct CoverSelector
	{
		XHash name;
		char unknown8[0xF0];
	}; assert_sizeof(CoverSelector, 0xF8);

	struct ReticleDef
	{
		XHash name;
		ScriptBundle* bundle;
		const char* widgetName;
		const char* secondaryWidgetName;
		const char* unknown20;
		GfxImageList* images;
		char unknown30[0x20];
		GfxImage* unknown50[2];
		char unknown60[0x8];
		struct PBGPostFxBundleNvt* unknown68[2];
		char unknown78[0x8];
		const char* unknown80;
		char unknown88[0x10];
	}; assert_sizeof(ReticleDef, 0x98);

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

	struct Camo
	{
		XHash name;
		GfxImage* unknown8[5][7];
		GfxImage* unknown120;
		MaterialAnimation* unknown128;
		ParticleSystemDef* unknown130[2];
		scr_string_t internalName;
		char unknown144[0x3B4];
	}; assert_sizeof(Camo, 0x4F8); assert_offsetof(Camo, unknown120, 0x120); assert_offsetof(Camo, internalName, 0x140);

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
		unsigned int numInstances;
		char unknown14[0x4];
	}; assert_sizeof(StaticModelCollisionCompressedModelList, 0x18);

	struct CollisionTileModels
	{
		unsigned int listCount;
		StaticModelCollisionCompressedModelList* lists;
		unsigned int numModels;
		unsigned int numInstances;
		unsigned int structureMemoryCost;
		unsigned int assetCost;
		char unknown20[0x8];
	}; assert_sizeof(CollisionTileModels, 0x28);

	struct CollisionTileUnknown60
	{
		char unknown0[0x18];
	}; assert_sizeof(CollisionTileUnknown60, 0x18);

	struct CollisionTile
	{
		XHash name;
		CollisionTileModels* models;
		char unknown10[0x10];
		const char* unknown20;
		char* unknown28;
		char* unknown30;
		unsigned int index;
		unsigned int unknown3C;
		vec3_t origin;
		unsigned int unknown28Size;
		unsigned int unknown30Size;
		unsigned int worldCollisionShapeIdx;
		unsigned int unknown60Count;
		unsigned int unknown5C;
		CollisionTileUnknown60* unknown60;
		unsigned int unknown70Count;
		unsigned int unknown6C;
		unsigned int* unknown70;
		char gridId[2];
		char unknown7A[0x6];
	}; assert_sizeof(CollisionTile, 0x80);


	struct BehaviorTreeParam
	{
		scr_string_t value;
		unsigned char type;
		char unknown5[0x3];
	}; assert_sizeof(BehaviorTreeParam, 0x8);

	struct BehaviorTreeNodeParams
	{
		BehaviorTreeParam* params;
		char unknown8[0xC];
		unsigned int paramCount;
		char unknown18[0x8];
	}; assert_sizeof(BehaviorTreeNodeParams, 0x20);

	struct BehaviorTreeNode
	{
		const char* name;
		unsigned char type;
		char unknown9[0x7];
		BehaviorTreeNodeParams params;
		char unknown30[0x8];
	}; assert_sizeof(BehaviorTreeNode, 0x38);

	struct BehaviorTreeDecoratorParams
	{
		BehaviorTreeParam* params;
		char unknown8[0x4];
		unsigned int paramCount;
		char unknown10[0x8];
	}; assert_sizeof(BehaviorTreeDecoratorParams, 0x18);

	struct BehaviorTreeDecoratorCompareParams
	{
		BehaviorTreeParam* params;
		char unknown8[0x8];
		unsigned int paramCount;
		char unknown14[0x4];
	}; assert_sizeof(BehaviorTreeDecoratorCompareParams, 0x18);

	union BehaviorTreeDecoratorUnion
	{
		BehaviorTreeDecoratorParams params;
		BehaviorTreeDecoratorCompareParams compare;
	}; assert_sizeof(BehaviorTreeDecoratorUnion, 0x18);

	struct BehaviorTreeDecorator
	{
		unsigned char type;
		char unknown1[0x7];
		BehaviorTreeDecoratorUnion u;
	}; assert_sizeof(BehaviorTreeDecorator, 0x20);

	struct BehaviorTree
	{
		XHash name;
		BehaviorTreeNode* nodes;
		unsigned int* funcIDs;
		char* unknown18;
		BehaviorTreeDecorator* decorators;
		unsigned short nodeCount;
		unsigned short funcCount;
		unsigned short decoratorCount;
		char unknown2E[0x2];
	}; assert_sizeof(BehaviorTree, 0x30);

	struct BehaviorSequencerValue
	{
		unsigned char type;
		char unknown1[0x7];
		scr_string_t value;
		char unknownC[0xC];
	}; assert_sizeof(BehaviorSequencerValue, 0x18);

	struct BehaviorSequencerValueList
	{
		scr_string_t name;
		unsigned int valueCount;
		BehaviorSequencerValue* values;
	}; assert_sizeof(BehaviorSequencerValueList, 0x10);

	struct BehaviorSequencerParam
	{
		char unknown0[0x4];
		unsigned int valueCount;
		scr_string_t name;
		char unknownC[0x4];
		BehaviorSequencerValue* values;
	}; assert_sizeof(BehaviorSequencerParam, 0x18);

	struct BehaviorSequencerParamSet
	{
		BehaviorSequencerValueList lists[8];
		char unknown80[0x8];
	}; assert_sizeof(BehaviorSequencerParamSet, 0x88);

	struct BehaviorSequencerParamList
	{
		BehaviorSequencerParam params[16];
		char unknown180[0x8];
	}; assert_sizeof(BehaviorSequencerParamList, 0x188);

	struct BehaviorSequencerBranch
	{
		BehaviorSequencerValue* values;
		char unknown8[0x4];
		unsigned int valueCount;
		char unknown10[0x10];
	}; assert_sizeof(BehaviorSequencerBranch, 0x20);

	union BehaviorSequencerStepData
	{
		BehaviorSequencerParamSet params;
		BehaviorSequencerBranch branches[2];
		BehaviorSequencerParamList paramList;
	}; assert_sizeof(BehaviorSequencerStepData, 0x188);

	struct BehaviorSequencerStep
	{
		unsigned int* unknown0;
		unsigned int* unknown8;
		BehaviorSequencerStepData data;
		unsigned char dataType;
		char unknown199[0x7];
		BehaviorSequencerParamList unknown1A0[2];
		unsigned int numUnknown0;
		unsigned int numUnknown8;
		char unknown4B8[0x8];
		scr_string_t unknown4C0;
		scr_string_t unknown4C4;
		char unknown4C8[0x60];
		scr_string_t unknown528;
		scr_string_t unknown52C;
		char unknown530[0x8];
	}; assert_sizeof(BehaviorSequencerStep, 0x538);

	struct BehaviorSequencerUnknown10
	{
		char unknown0[0x8];
		unsigned char type;
		char unknown9[0x7];
		scr_string_t unknown10;
		char unknown14[0x14];
	}; assert_sizeof(BehaviorSequencerUnknown10, 0x28);

	struct BehaviorSequencerUnknown18
	{
		std::uint64_t unknown0[2];
	}; assert_sizeof(BehaviorSequencerUnknown18, 0x10);

	struct BehaviorSequencerUnknown28
	{
		unsigned int unknown0[24];
	}; assert_sizeof(BehaviorSequencerUnknown28, 0x60);

	struct BehaviorSequencerUnknown30
	{
		char unknown0[0x8];
		unsigned char valueType;
		char unknown9[0x7];
		scr_string_t value;
		char unknown14[0xC];
		unsigned char type;
		char unknown21[0x7];
	}; assert_sizeof(BehaviorSequencerUnknown30, 0x28);

	union BehaviorSequencerUnknown38Data
	{
		scr_string_t string;
		BehaviorSequencerValueList list;
		BehaviorSequencerParam param;
	}; assert_sizeof(BehaviorSequencerUnknown38Data, 0x18);

	struct BehaviorSequencerUnknown38
	{
		BehaviorSequencerUnknown38Data data;
		unsigned char type;
		char unknown19[0x7];
	}; assert_sizeof(BehaviorSequencerUnknown38, 0x20);

	struct BehaviorSequencerUnknown40
	{
		scr_string_t unknown0;
		char unknown4[0x4];
	}; assert_sizeof(BehaviorSequencerUnknown40, 0x8);

	struct BehaviorSequencer
	{
		XHash name;
		scr_string_t unknown8;
		char unknownC[0x4];
		BehaviorSequencerUnknown10* unknown10;
		BehaviorSequencerUnknown18* unknown18;
		BehaviorSequencerStep* steps;
		BehaviorSequencerUnknown28* unknown28;
		BehaviorSequencerUnknown30* unknown30;
		BehaviorSequencerUnknown38* unknown38;
		BehaviorSequencerUnknown40* unknown40;
		unsigned int numUnknown10;
		unsigned int numUnknown18;
		unsigned int stepCount;
		unsigned int numUnknown28;
		unsigned int numUnknown30;
		unsigned int numUnknown38;
		unsigned int numUnknown40;
		char unknown64[0x4];
		scr_string_t unknown68;
		scr_string_t unknown6C;
		scr_string_t unknown70;
		char unknown74[0xC];
	}; assert_sizeof(BehaviorSequencer, 0x80);

	struct AIEvent
	{
		char unknown[0x48];
	}; assert_sizeof(AIEvent, 0x48);

	struct AIEventList
	{
		XHash name;
		AIEvent* events;
		int eventCount;
		char unknown14[0x4];
	}; assert_sizeof(AIEventList, 0x18);

	struct XStreamName
	{
		const char* name;
		std::uint64_t hash;
	}; assert_sizeof(XStreamName, 0x10);


	struct EquipmentClothData
	{
		char* foleyName;
		char* footstepName;
	};

	struct EquipmentWeaponRattleData
	{
		char* szName;
		float priority;
	};

	struct EquipmentSndChance
	{
		float rattleChance;
		float accentChance;
		float silentChance;
	}; assert_sizeof(EquipmentSndChance, 0xC);

	struct EquipmentChanceMoveTypes
	{
		EquipmentSndChance* chances;
	};

	struct EquipmentChanceRattleTypes
	{
		EquipmentChanceMoveTypes* chances;
	};

	struct EquipmentSoundSet
	{
		SndAliasList* soundPLR;
		SndAliasList* soundNPC;
	}; assert_sizeof(EquipmentSoundSet, 0x10);

	struct EquipSoundSetFootstepActionType
	{
		EquipmentSoundSet left[11];
		EquipmentSoundSet right[11];
	};

	struct EquipSoundSetFootsteps
	{
		EquipSoundSetFootstepActionType actionType[4];
	}; assert_sizeof(EquipSoundSetFootsteps, 0x580);

	struct EquipSoundSetMoveLeadTypes
	{
		EquipmentSoundSet* soundSetsPre;
		EquipmentSoundSet* soundSetsPost;
	};

	struct EquipSoundSetMoveTypes
	{
		EquipmentSoundSet* soundSets;
	};

	struct EquipSoundSetMantleTypes
	{
		EquipmentSoundSet soundSets[35];
	}; assert_sizeof(EquipSoundSetMantleTypes, 0x230);

	struct EquipSoundSetStanceTypes
	{
		EquipmentSoundSet soundSets[4];
	}; assert_sizeof(EquipSoundSetStanceTypes, 0x40);

	struct EquipSoundSetMeleeVM
	{
		EquipmentSoundSet soundSets[14][3][2][4][3];
	}; assert_sizeof(EquipSoundSetMeleeVM, 0x3F00);

	struct EquipSoundSetMeleeWM
	{
		EquipmentSoundSet soundSets[8][3][2][4][3];
	}; assert_sizeof(EquipSoundSetMeleeWM, 0x2400);

	struct EquipSoundSetMeleeWorld
	{
		EquipmentSoundSet soundSets[8][3][2][4];
	};

	struct EquipmentSoundTable
	{
		const char* szName;
		unsigned int numClothTypes;
		unsigned int numWeaponRattleTypes;
		unsigned int numMoveTypes;
		unsigned int numStanceTypes;
		EquipmentClothData* clothTypes;
		EquipmentWeaponRattleData* weaponRattleTypes;
		EquipmentChanceRattleTypes* chancesPLR;
		EquipmentChanceRattleTypes* chancesNPC;
		EquipSoundSetFootsteps* mvmtClothFootstepSoundSets;
		EquipSoundSetFootsteps* mvmtClothFootstepCeilingSoundSets;
		EquipSoundSetMoveLeadTypes* mvmtClothFoleySoundSets;
		EquipSoundSetMoveTypes* mvmtRattleSoundSets;
		EquipSoundSetMoveTypes mvmtAccentSoundSets;
		EquipSoundSetMantleTypes* mvmtMantleSoundSets;
		EquipSoundSetStanceTypes* mvmtStanceSoundSets;
		EquipSoundSetMeleeVM* meleeAttackVMSoundSets;
		EquipSoundSetMeleeWM* meleeAttackWMSoundSets;
		EquipSoundSetMeleeWM* meleeCharacterSoundSets;
		EquipSoundSetMeleeWorld meleeWorldSoundSets;
	}; assert_sizeof(EquipmentSoundTable, 0xC88);

	struct GestureStrings
	{
		const char* unknown0[4];
	}; assert_sizeof(GestureStrings, 0x20);

	struct Gesture
	{
		XHash name;
		XAnimParts** anims;
		XAnimParts** unknown10;
		char unknown18[0xB8];
		AnimTimePair unknownD0;
		char unknownE8[0x68];
		XAnimParts* unknown150[3];
		char unknown168[0x10];
		GestureStrings unknown178[4];
		XAnimNode** unknown1F8;
	}; assert_sizeof(Gesture, 0x200);

	struct ClothAssetBoneMapping
	{
		std::uint64_t* tagNames;
		unsigned int tagCount;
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
		char unknown0[0x20];
	}; assert_sizeof(ClothAssetSound, 0x20);

	struct ClothAsset
	{
		XHash name;
		char* havokData;
		ClothAssetBoneMappingSet* boneMappingSets;
		ClothAssetSimulationLOD* simulationLods;
		ClothAssetSound* sounds;
		const char* animationStateName;
		char unknown30[0x2C];
		unsigned int boneMappingSetCount;
		unsigned int havokDataSize;
		unsigned int simulationLodCount;
		unsigned int soundCount;
		char unknown6C[0x4];
	}; assert_sizeof(ClothAsset, 0x70);
	assert_offsetof(ClothAsset, boneMappingSetCount, 0x5C);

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
		ASM_Function_Param* m_Params;
		int m_FuncID;
		int m_NumParams;
		char unknown10[8];
	}; assert_sizeof(ASM_Function, 0x18);

	enum AnimsetFunctionParamType : std::uint8_t
	{
		ANIMSET_FUNCTION_PARAM_STRING = 0x2,
	};

	struct AnimsetFunctionParam
	{
		scr_string_t string;
		unsigned int unknown4;
		AnimsetFunctionParamType type;
		char unknown9[7];
	}; assert_sizeof(AnimsetFunctionParam, 0x10);

	struct AnimsetFunction
	{
		AnimsetFunctionParam* params;
		char unknown8[6];
		unsigned char numParams;
		char unknownF;
	}; assert_sizeof(AnimsetFunction, 0x10);

	struct AnimsetFunctionList
	{
		AnimsetFunction* funcs;
		unsigned int numFuncs;
		unsigned int unknownC;
	}; assert_sizeof(AnimsetFunctionList, 0x10);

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

	struct AnimsetStateStrings
	{
		unsigned short* unknown0;
		scr_string_t* strings;
		unsigned int count;
		unsigned int unknown14;
	}; assert_sizeof(AnimsetStateStrings, 0x18);

	enum AnimsetValueType : std::uint32_t
	{
		ANIMSET_VALUE_TYPE_0 = 0x0,
		ANIMSET_VALUE_TYPE_1 = 0x1,
		ANIMSET_VALUE_TYPE_2 = 0x2,
		ANIMSET_VALUE_TYPE_3 = 0x3,
		ANIMSET_VALUE_STRING = 0x4,
		ANIMSET_VALUE_TYPE_5 = 0x5,
		ANIMSET_VALUE_TYPE_6 = 0x6,
		ANIMSET_VALUE_TYPE_7 = 0x7,
		ANIMSET_VALUE_TYPE_8 = 0x8,
		ANIMSET_VALUE_TYPE_9 = 0x9,
		ANIMSET_VALUE_TYPE_10 = 0xA,
		ANIMSET_VALUE_TYPE_11 = 0xB,
		ANIMSET_VALUE_TYPE_12 = 0xC,
		ANIMSET_VALUE_TYPE_13 = 0xD,
		ANIMSET_VALUE_TYPE_14 = 0xE,
		ANIMSET_VALUE_TYPE_15 = 0xF,
		ANIMSET_VALUE_TYPE_16 = 0x10,
		ANIMSET_VALUE_TYPE_17 = 0x11,
		ANIMSET_VALUE_TYPE_18 = 0x12,
		ANIMSET_VALUE_TYPE_19 = 0x13,
	};

	struct AnimsetValueString
	{
		scr_string_t name;
		char unknown4[8];
	}; assert_sizeof(AnimsetValueString, 0xC);

	struct AnimsetValueEntry
	{
		char unknown0[0x18];
	}; assert_sizeof(AnimsetValueEntry, 0x18);

	struct AnimsetValueList
	{
		char unknown0[8];
		std::uint64_t* unknown8;
		AnimsetValueEntry* unknown10;
		unsigned int count;
		unsigned int unknown1C;
	}; assert_sizeof(AnimsetValueList, 0x20);

	struct AnimsetValueStringList
	{
		char unknown0[8];
		std::uint64_t* unknown8;
		AnimsetValueEntry* unknown10;
		unsigned int count;
		unsigned int unknown1C;
		scr_string_t* strings;
		AnimsetStateStrings* unknown28;
	}; assert_sizeof(AnimsetValueStringList, 0x30);

	struct AnimsetValueGroupEntry
	{
		char unknown0[0x10];
		AnimsetFunctionList functions;
		AnimsetValueEntry* unknown20;
		char unknown28[4];
		unsigned short unknown20Count;
		char unknown2E[2];
	}; assert_sizeof(AnimsetValueGroupEntry, 0x30);

	struct AnimsetValueGroups
	{
		AnimsetValueGroupEntry* entries;
		AnimsetStateGroup* groups;
		unsigned int entryCount;
		unsigned char groupCount;
		char unknown15[3];
	}; assert_sizeof(AnimsetValueGroups, 0x18);

	union AnimsetValueData
	{
		char* raw;
		AnimsetValueString* string;
		AnimsetValueList* list;
		AnimsetValueStringList* stringList;
		AnimsetValueGroups* groups;
	};

	struct AnimsetValue
	{
		AnimsetValueType type;
		unsigned int unknown4;
		AnimsetValueData data;
	}; assert_sizeof(AnimsetValue, 0x10);

	struct XAnimSetAliasAnim
	{
		char unknown0[0x18];
	}; assert_sizeof(XAnimSetAliasAnim, 0x18);

	struct XAnimSetAlias
	{
		XHash name;
		char unknown8[8];
		XAnimSetAliasAnim* anims;
		AnimsetValue* values;
		char unknown20[0xC];
		unsigned short numAnims;
		unsigned char valueCount;
		char unknown2F;
	}; assert_sizeof(XAnimSetAlias, 0x30);

	struct AnimsetAliasEntry
	{
		AnimsetFunctionList functions;
		XAnimSetParameters* parameters;
		XAnimSetAlias* alias;
		AnimsetValue* values;
		char unknown28;
		unsigned char valueCount;
		char unknown2A[6];
	}; assert_sizeof(AnimsetAliasEntry, 0x30);

	struct AnimsetAlias
	{
		AnimsetFunctionList functions;
		AnimsetAliasEntry* entries;
		AnimsetValue* values;
		unsigned short numEntries;
		unsigned short valueCount;
		scr_string_t name;
	}; assert_sizeof(AnimsetAlias, 0x28);

	struct scr_animtree_t
	{
		XAnim_s* anims;
	};

	struct PlayerAnimsetState
	{
		AnimsetStateGroup* groups;
		unsigned short groupCount;
		char unknownA[0x36];
	}; assert_sizeof(PlayerAnimsetState, 0x40);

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

	struct AnimsetStateRefs
	{
		AnimsetStateUnknown0* unknown0;
		AnimsetStateRefList* refLists;
		unsigned short unknown0Count;
		unsigned short refListCount;
		char unknown14[4];
	}; assert_sizeof(AnimsetStateRefs, 0x18);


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
		XHash className;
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

	struct AnimsetStateMap
	{
		unsigned int count;
		unsigned int unknown4;
		unsigned short* entries;
	}; assert_sizeof(AnimsetStateMap, 0x10);

	struct XAnimSetState
	{
		XHash name;
		scr_string_t unknown8;
		scr_string_t unknownC;
		AnimsetAlias* aliases;
		AnimsetAliasEntry* entries;
		AnimsetValue* values;
		AnimsetStateRefs* refs;
		AnimsetStateStrings* unknown30;
		AnimsetStateMap* unknown38;
		PlayerAnimsetState playerState;
		unsigned short numAliases;
		unsigned short numEntries;
		unsigned int valueCount;
		char unknown88[8];
	}; assert_sizeof(XAnimSetState, 0x90);

	enum ASM_Mode : std::int32_t
	{
		ASM_MODE_AI = 0x0,
		ASM_MODE_PLAYER = 0x1,
		ASM_MODE_UNKNOWN_2 = 0x2,
	};

	struct AIAnimset
	{
		unsigned int count;
		unsigned int unknown4;
		std::uint64_t* unknown8;
	}; assert_sizeof(AIAnimset, 0x10);

	struct PlayerAnimsetAnimGroup
	{
		unsigned int unknown0;
		int count;
		std::uint64_t* unknown8;
	}; assert_sizeof(PlayerAnimsetAnimGroup, 0x10);

	struct PlayerAnimsetAnimTable
	{
		int groupCount;
		unsigned int unknown4;
		PlayerAnimsetAnimGroup* groups;
	}; assert_sizeof(PlayerAnimsetAnimTable, 0x10);

	struct PoseMatchingAsmConfig;

	struct PlayerAnimset
	{
		PlayerAnimsetAnimTable animTables[3];
		unsigned int* packMap;
		unsigned int* unpackMap;
		unsigned int* unknown40;
		unsigned int* unknown48;
		unsigned int* unknown50;
		PoseMatchingAsmConfig* poseMatchingConfig;
		unsigned int numPackMapEntries;
		unsigned int numUnpackMapEntries;
		unsigned int unknown40Count;
		unsigned int unknown48Count;
		char unknown70[0x10];
		scr_string_t patchName;
		unsigned short unknown50Count;
		char unknown86[2];
	}; assert_sizeof(PlayerAnimset, 0x88);

	struct AnimsetStateName
	{
		scr_string_t name;
		unsigned int unknown4;
	}; assert_sizeof(AnimsetStateName, 0x8);

	struct Animset
	{
		XHash name;
		XAnimSetState** states;
		AnimsetAliasEntry* aliases;
		AnimsetValue* values;
		AnimsetStateName* stateNames;
		unsigned short numStates;
		unsigned short numAliases;
		unsigned short valueCount;
		char unknown2E[0x1A];
		AIAnimset* aiAnimset;
		PlayerAnimset* playerAnimset;
		XAnimSetState* unknown58;
		AnimsetAlias* unknown60;
		XAnimSetState* unknown68;
		AnimsetAlias* unknown70;
		scr_string_t unknown78;
		unsigned int unknown7C;
	}; assert_sizeof(Animset, 0x80);

	struct AIAnimSettingsEntry
	{
		scr_string_t name;
		char unknown4[0xC];
	}; assert_sizeof(AIAnimSettingsEntry, 0x10);

	struct AIAnimSettingsAlias
	{
		scr_string_t name;
		char unknown4[0x4];
	}; assert_sizeof(AIAnimSettingsAlias, 0x8);

	struct AIAnimSettingsPair
	{
		scr_string_t first;
		scr_string_t second;
	}; assert_sizeof(AIAnimSettingsPair, 0x8);

	struct AIAnimSettingsUnknownF0
	{
		scr_string_t name;
		char unknown4[0xC];
	}; assert_sizeof(AIAnimSettingsUnknownF0, 0x10);

	struct AIAnimSettings
	{
		XHash name;
		Animset* animset;
		char unknown10[0x2C];
		AIAnimSettingsEntry entries[10];
		char unknownDC[0x4];
		AIAnimSettingsAlias* aliases;
		int aliasCount;
		char unknownEC[0x4];
		AIAnimSettingsUnknownF0* unknownF0;
		int unknownF0Count;
		char unknownFC[0x98];
		scr_string_t unknown194;
		char unknown198[0x8];
		AIAnimSettingsPair pairs[11];
	}; assert_sizeof(AIAnimSettings, 0x1F8);

	struct EnemySelector
	{
		XHash name;
		char unknown8[0xA0];
	}; assert_sizeof(EnemySelector, 0xA8);

	struct TTFDef
	{
		XHash name;
		int fileLen;
		const char* file;
		void* ftFace;
	}; assert_sizeof(TTFDef, 0x20);

	struct DLogSerializer
	{
		const char* name;
		void* serialize;
	}; assert_sizeof(DLogSerializer, 0x10);

	struct DLogEndpointParam
	{
		std::uint64_t unknown0;
		const char* name;
	}; assert_sizeof(DLogEndpointParam, 0x10);

	struct DLogEndpoint
	{
		const char* name;
		DLogEndpointParam* params;
		std::uint64_t unknown10;
		int paramCount;
		int unknown1C;
	}; assert_sizeof(DLogEndpoint, 0x20);

	struct DLogChannel
	{
		const char* name;
		DLogSerializer** serializers;
		int serializerCount;
		DLogEndpoint* endpoint;
		int bufferSize;
		int bufferTimeMilliseconds;
		int bufferFlushSize;
		unsigned int envs;
		unsigned int platforms;
		bool requireSchema;
	}; assert_sizeof(DLogChannel, 0x38);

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

	struct DLogEventString
	{
		const char* unknown0;
		const char* unknown8;
	}; assert_sizeof(DLogEventString, 0x10);

	struct DLogEvent
	{
		const char* name;
		const char* unknown8;
		DLogEventString* strings;
		int stringCount;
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
		std::uint64_t unknown88;
	}; assert_sizeof(DLogEvent, 0x90);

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
		DLogHashTable unknown68;
		std::uint64_t unknown78[4];
	}; assert_sizeof(DLogSchema, 0x98);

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
		float scopeEyeRelief_focusDistance;
		float scopeEyeRelief_focuseUVScale;
		float scopeEyeRelief_outOfFocusDistance;
		float scopeEyeRelief_outOfFocuseUVScale;
		float scopeEyeRelief_idleMovementScale;
		float scopeEyeRelief_fullSpeedMovementScale;
		float scopeEyeRelief_maxMovement;
		float scopeEyeRelief_hipMovementScale;
		float scopeEyeRelief_hipMaxMovement;
		float scopeEyeRelief_idleSway_freq;
		float scopeEyeRelief_idleSway_movement;
		float scopeEyeRelief_fullSpeedSway_freq;
		float scopeEyeRelief_fullSpeedSway_movement;
	}; assert_sizeof(AttSight, 0x88);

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
	}; assert_sizeof(AttGeneral, 0x38);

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
		vec3_t adsAlignOffset;
		AdsOffsetInterpolationType adsAlignOffsetLerpType;
		AdsOffsetInterpolationType adsAlignLerpType;
	}; assert_sizeof(AttADSSettings, 0xD8);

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
	}; assert_sizeof(AttRumbles, 0x10);

	struct AttProjectile
	{
		char __pad0[0x28];
		XModel* projectileModel;
		weapProjExposion_t projExplosionType;
		FxCombinedDef projExplosionEffect;
		bool projExplosionEffectForceNormalUp;
		SndAliasLookup projExplosionSound;
		unsigned int projExplosionReflClass;
		FxCombinedDef projDudEffect;
		FxCombinedDef projTimeoutEffect;
		SndAliasLookup projDudSound;
		SndAliasLookup projTimeoutSound;
		bool disableFxOnTimeout;
		bool projImpactExplode;
		bool disableProjectileCrumpleCheck;
		float destabilizationRateTime;
		float destabilizationCurvatureMax;
		int destabilizeDistance;
		FxCombinedDef vmProjBodyEffect;
		FxCombinedDef projBodyEffect;
		FxCombinedDef projTrailEffect;
		FxCombinedDef projBeaconEffect;
		int projIgnitionDelay;
		FxCombinedDef projIgnitionEffect;
		SndAliasLookup projIgnitionSound;
		WeapStickinessType stickiness;
		int fuseTime;
		int aiFuseTime;
		bool stickToPlayers;
		bool stickToVehicles;
		bool stickToTurrets;
		bool stickToNonStick;
		bool timedDetonation;
		bool isPredictedProjectile;
		bool useSteppedExplosionDamage;
		int clientTrajectoryBlendOutTime;
		int serverTrajectoryBlendInTime;
		float reactiveMotionRadiusScale;
		float reactiveMotionFrequencyScale;
		float reactiveMotionAmplitudeScale;
		float reactiveMotionFalloff;
		float reactiveMotionLifetime;
	}; assert_sizeof(AttProjectile, 0xF0);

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

	struct ImpactFxTable;
	struct TriggerEffect;
	struct AttachmentBlueprint;
	struct ScriptBundle;
	struct WeaponAttachment;

	struct WeaponTunablesTable;
	struct WeaponAccuracy;
	struct PBGPostFxBundleNvt;
	struct WorldModelAttachment;
	struct SoundBankPackage;
	struct SndBankTransient;
	struct MaterialSfxTable;
	struct RumbleGraph;
	struct ReticleDef;

	struct WeaponAttachmentCurves
	{
		Curve* curves[7];
		char unknown38[0x78];
	}; assert_sizeof(WeaponAttachmentCurves, 0xB0);

	struct WeaponAttachmentModifiers
	{
		char* unknown0;
		char* unknown8;
		char* unknown10;
		char* unknown18;
		char* unknown20;
		char* unknown28;
		char* unknown30;
		char* unknown38;
		char* unknown40;
		char* unknown48;
		char* unknown50;
		char* unknown58;
		char* unknown60;
		char* unknown68;
		char* unknown70;
		char* unknown78;
		char* unknown80;
		char* unknown88;
		char* unknown90;
		char* unknown98;
		char* unknownA0;
		char* unknownA8;
		char* unknownB0;
		char* unknownB8;
		char* unknownC0;
		char* unknownC8;
		char* unknownD0;
		char* unknownD8;
		char* unknownE0;
		char* unknownE8;
		char* unknownF0;
		char* unknownF8;
		char* unknown100;
		char* unknown108;
		char* unknown110;
		char* unknown118;
		char* unknown120;
		char* unknown128;
		char* unknown130;
		char* unknown138;
		char* unknown140;
		char* unknown148;
	}; assert_sizeof(WeaponAttachmentModifiers, 0x150);

	struct WeaponAttachmentBlueprints
	{
		AttachmentBlueprint** blueprints;
		unsigned int numBlueprints;
		char unknownC[0x4];
	}; assert_sizeof(WeaponAttachmentBlueprints, 0x10);

	struct WeaponAttachmentStringPair
	{
		const char* unknown0[2];
	}; assert_sizeof(WeaponAttachmentStringPair, 0x10);

	struct WeaponAttachmentPair
	{
		char unknown0[0x8];
		WeaponAttachment* unknown8[2];
	}; assert_sizeof(WeaponAttachmentPair, 0x18);

	struct WeaponAttachmentImpact
	{
		ImpactFxTable* impactFxTable;
		char unknown8[0x10];
	}; assert_sizeof(WeaponAttachmentImpact, 0x18);

	struct WeaponAttachmentListEntry
	{
		unsigned int count;
		unsigned int unknown4;
		std::uint64_t* values;
	}; assert_sizeof(WeaponAttachmentListEntry, 0x10);

	struct WeaponAttachmentAttachmentLists
	{
		WeaponAttachment** attachments;
		unsigned int count;
		unsigned int unknownC;
		WeaponAttachmentListEntry* entries;
	}; assert_sizeof(WeaponAttachmentAttachmentLists, 0x18);

	struct WeaponAttachmentTracer
	{
		TracerDef* tracer;
		char unknown8[0x8];
	}; assert_sizeof(WeaponAttachmentTracer, 0x10);

	struct WeaponAttachmentGeneral
	{
		char unknown0[0x18];
		Material* materials[3];
		const char* szLUICrosshairWidget;
		GfxImageList* images;
		char unknown40[0x8];
	}; assert_sizeof(WeaponAttachmentGeneral, 0x48);

	struct WeaponAttachmentReticle
	{
		Material* materials[3];
		const char* unknown18;
		GfxImageList* images;
		char unknown28[0x18];
		Curve* curves[4];
		char unknown60[0x10];
	}; assert_sizeof(WeaponAttachmentReticle, 0x70);

	struct WeaponAttachmentLasers
	{
		LaserDef* lasers[4];
		char unknown20[0x18];
	}; assert_sizeof(WeaponAttachmentLasers, 0x38);

	struct WeaponAttachmentMaterial
	{
		Material* material;
		char unknown8[0xC8];
	}; assert_sizeof(WeaponAttachmentMaterial, 0xD0);

	struct WeaponAttachmentWeapon
	{
		WeaponCompleteDef* weapon;
		char unknown8[0x8];
	}; assert_sizeof(WeaponAttachmentWeapon, 0x10);

	struct WeaponAttachmentCurveBlock
	{
		char unknown0[0x70];
		Curve* curves[4];
	}; assert_sizeof(WeaponAttachmentCurveBlock, 0x90);

	struct WeaponAttachmentNotify
	{
		scr_string_t name;
		char unknown4[0x1C];
	}; assert_sizeof(WeaponAttachmentNotify, 0x20);

	struct WeaponAttachmentNames
	{
		WeaponAttachmentNotify unknown0[38];
		WeaponAttachmentNotify unknown4C0[38];
		WeaponAttachmentNotify unknown980[38];
		char unknownE40[0x14];
	}; assert_sizeof(WeaponAttachmentNames, 0xE54);

	struct WeaponAttachmentOverlayVisual
	{
		Material* materials[4];
		GfxImage* images[4];
		PBGPostFxBundleNvt* postFx[2];
		char unknown50[0x18];
		const char* unknown68;
		char unknown70[0x10];
	}; assert_sizeof(WeaponAttachmentOverlayVisual, 0x80);

	struct WeaponAttachmentOverlay
	{
		WeaponAttachmentOverlayVisual visual;
		WeaponAttachment* attachment;
		Curve* curves[4];
		char unknownA8[0x28];
	}; assert_sizeof(WeaponAttachmentOverlay, 0xD0);

	struct WeaponAttachmentRef
	{
		WeaponAttachment* attachment;
		char unknown8[0x8];
	}; assert_sizeof(WeaponAttachmentRef, 0x10);

	struct WeaponAttachmentVisuals
	{
		GfxImage* unknown0[4];
		Material* unknown20[2];
		char unknown30[0x8];
		GfxImage* unknown38[2];
		Material* unknown48[2];
		char unknown58[0x8];
	}; assert_sizeof(WeaponAttachmentVisuals, 0x60);

	struct WeaponAttachmentFeedback
	{
		RumbleInfo* unknown0[2];
		TriggerEffect* unknown10[2];
	}; assert_sizeof(WeaponAttachmentFeedback, 0x20);

	struct WeaponAttachmentEffects
	{
		char unknown0[0x30];
		MaterialSfxTable* unknown30;
		XModel* unknown38;
		WeaponAttachment* unknown40;
		FxCombinedDef unknown48;
		MaterialSfxTable* unknown50;
		FxCombinedDef unknown58[4];
		FxCombinedDef unknown78;
		FxCombinedDef unknown80[4];
		char unknownA0[0xE8];
	}; assert_sizeof(WeaponAttachmentEffects, 0x188);

	struct WeaponAttachmentFireFeedback
	{
		char unknown0[0x70];
		FxCombinedDef unknown70;
		RumbleInfo* unknown78;
		Curve* unknown80[2];
		char unknown90[0x58];
		FxCombinedDef unknownE8[2];
		char unknownF8[0x8];
	}; assert_sizeof(WeaponAttachmentFireFeedback, 0x100);

	struct WeaponAttachmentTunablesTable
	{
		unsigned int* unknown0;
		unsigned int numUnknown0;
		char unknownC[0xC];
	}; assert_sizeof(WeaponAttachmentTunablesTable, 0x18);

	struct WeaponAttachmentTunables
	{
		WeaponAttachmentTunablesTable* table;
		char unknown8[0x48];
	}; assert_sizeof(WeaponAttachmentTunables, 0x50);

	struct WeaponAttachmentRumbleGraphs
	{
		RumbleGraph* unknown0[2];
		char unknown10[0xE8];
	}; assert_sizeof(WeaponAttachmentRumbleGraphs, 0xF8);

	struct WeaponAttachmentRumbleGraphs2
	{
		RumbleGraph* unknown0[2];
		char unknown10[0x88];
		RumbleGraph* unknown98[2];
		char unknownA8[0x130];
	}; assert_sizeof(WeaponAttachmentRumbleGraphs2, 0x1D8);

	struct WeaponAttachmentTimeLists
	{
		unsigned int* unknown0;
		unsigned int* unknown8;
		unsigned int* unknown10;
		char unknown18[0x1C];
		unsigned int unknown0Count;
		unsigned int unknown8Count;
		unsigned int unknown3C;
	}; assert_sizeof(WeaponAttachmentTimeLists, 0x40);

	struct WeaponAttachmentRumbleEntry
	{
		RumbleGraph* graph;
		Curve* curve;
		scr_string_t unknown10[2];
		char unknown18[0x118];
	}; assert_sizeof(WeaponAttachmentRumbleEntry, 0x130);

	struct WeaponAttachmentList17
	{
		WeaponAttachment* attachments[17];
	}; assert_sizeof(WeaponAttachmentList17, 0x88);

	struct WeaponAttachment
	{
		XHash name;
		char unknown8[0x28];
		WeaponAttachmentBlueprints blueprints;
		char unknown40[0xC0];
		SoundBankPackage* soundBankPackage;
		SndBankTransient* soundBankTransients[2];
		char unknown118[0x120];
		WeaponAttachmentCurves* curves;
		GfxImage* image;
		const char* szDisplayName;
		WeaponAttachmentModifiers* modifiers;
		XModel* models[2];
		char unknown268[0x18];
		scr_string_t* hideTags;
		scr_string_t* hideTagsNonViewModel;
		scr_string_t* showTags;
		scr_string_t unknown298[20];
		WeaponAttachmentStringPair* stringPairs;
		std::uint64_t* unknown2F0;
		std::uint64_t* unknown2F8;
		std::uint64_t* unknown300;
		ReticleDef** reticles;
		ReticleDef** altReticles;
		char* unknown318;
		char* unknown320;
		char* unknown328;
		char* unknown330;
		WeaponAttachmentImpact* impact;
		char* unknown340;
		char* unknown348;
		char* unknown350;
		char* unknown358;
		WeaponAttachmentTracer* tracer;
		char* unknown368;
		char* unknown370;
		char* unknown378;
		char* unknown380;
		char* unknown388;
		char* unknown390;
		char* unknown398;
		char* unknown3A0;
		WeaponAttachmentGeneral* general;
		char* unknown3B0;
		char* unknown3B8;
		WeaponAttachmentLasers* lasers;
		char* unknown3C8;
		char* unknown3D0;
		WeaponAttachmentReticle* reticle;
		char* unknown3E0;
		char* unknown3E8;
		WeaponAttachmentMaterial* material;
		WeaponAttachmentWeapon* weapon;
		char* unknown400;
		char* unknown408;
		char* unknown410;
		char* unknown418;
		WeaponAccuracy* accuracies[2];
		char* unknown430;
		char* unknown438;
		char* unknown440;
		char* unknown448;
		char* unknown450;
		char* unknown458;
		char* unknown460;
		char* unknown468;
		char* unknown470;
		char* unknown478;
		char* unknown480;
		char* unknown488;
		char* unknown490;
		char* unknown498;
		char* unknown4A0;
		char* unknown4A8;
		char* unknown4B0;
		char* unknown4B8;
		char* unknown4C0;
		WeaponAttachmentCurveBlock* curves4C8;
		WeaponAttachmentCurveBlock* curves4D0;
		char unknown4D8[0x8];
		char* unknown4E0;
		char* unknown4E8;
		char* unknown4F0;
		WeaponAttachmentNames* names;
		char* unknown500;
		char* unknown508;
		char* unknown510;
		char* unknown518;
		char* unknown520;
		char* unknown528;
		char* unknown530;
		char* unknown538;
		char* unknown540;
		char* unknown548;
		WeaponAttachmentOverlay* overlay;
		WeaponAttachmentRef* attachmentRef;
		char* unknown560;
		WeaponAttachmentVisuals* visuals;
		WeaponAttachmentFeedback* feedback;
		char* unknown578;
		WeaponAttachmentEffects* effects;
		WeaponAttachmentFireFeedback* fireFeedback;
		char* unknown590;
		char* unknown598;
		char* unknown5A0;
		char* unknown5A8;
		char* unknown5B0;
		char* unknown5B8;
		char* unknown5C0;
		char* unknown5C8;
		char* unknown5D0;
		char* unknown5D8;
		char* unknown5E0;
		char* unknown5E8;
		char* unknown5F0;
		char* unknown5F8;
		char* unknown600;
		char* unknown608;
		char* unknown610;
		char* unknown618;
		WeaponAttachmentTunables* tunables;
		char* unknown628;
		char* unknown630;
		char* unknown638;
		char* unknown640;
		char* unknown648;
		WeaponAttachmentRumbleGraphs* rumbleGraphs;
		WeaponAttachmentRumbleGraphs2* rumbleGraphs2;
		char* unknown660;
		char* unknown668;
		char* unknown670;
		char* unknown678;
		char* unknown680;
		char* unknown688;
		char* unknown690;
		char* unknown698;
		char* unknown6A0;
		char* unknown6A8;
		char* unknown6B0;
		char* unknown6B8;
		char* unknown6C0;
		char* unknown6C8;
		char* unknown6D0;
		char* unknown6D8;
		char* unknown6E0;
		char* unknown6E8;
		WeaponAttachmentNotify* notifies;
		WeaponAttachmentCurves* unknown6F8;
		WeaponAttachmentCurves* unknown700;
		WeaponAttachmentCurves* unknown708;
		WeaponAttachmentCurves* unknown710;
		WeaponAttachmentCurves* unknown718;
		WeaponAttachmentCurves* unknown720;
		WeaponAttachmentCurves* unknown728;
		WeaponAttachmentCurves* unknown730;
		WeaponAttachmentCurves* unknown738;
		WeaponAttachmentCurves* unknown740;
		WeaponAttachmentCurves* unknown748;
		WeaponAttachmentCurves* unknown750;
		WeaponAttachmentCurves* unknown758;
		WeaponAttachmentCurves* unknown760;
		WeaponAttachmentCurves* unknown768;
		WeaponAttachmentCurves* unknown770;
		WeaponAttachmentCurves* unknown778;
		char unknown780[0x8];
		WeaponAttachmentTimeLists unknown788[2];
		char unknown808[0x8];
		WeaponAttachmentTimeLists unknown810[2];
		char unknown890[0x8];
		WeaponAttachmentTimeLists unknown898[2];
		char unknown918[0x8];
		WeaponAttachmentTimeLists unknown920[2];
		WeaponAttachmentRumbleEntry* rumbleEntries;
		WeaponAttachmentList17* attachmentList;
		char* unknown9B0;
		char* unknown9B8;
		char* unknown9C0;
		char* unknown9C8;
		char* unknown9D0;
		char* unknown9D8;
		char* unknown9E0;
		char* unknown9E8;
		char* unknown9F0;
		char* unknown9F8;
		char* unknownA00;
		char* unknownA08;
		WeaponWearable* wearable;
		const char* unknownA18[4];
		GfxImage* unknownA38[2];
		char* unknownA48;
		char* unknownA50;
		unsigned int* unknownA58;
		char unknownA60[0x80];
		ScriptBundle* scriptBundle;
		WeaponAttachmentAttachmentLists* attachmentLists;
		WeaponAttachment* attachments[6];
		WorldModelAttachment* worldModelAttachment;
		char unknownB28[0x8];
		scr_string_t internalName;
		scr_string_t overrideCategoryName;
		char unknownB38[0x10];
		scr_string_t attachPoint;
		scr_string_t unknownB4C[2];
		char unknownB54[0x4];
		WeaponAttachmentPair* attachmentPairs;
		unsigned char numAttachmentPairs;
		char unknownB61[0x1FF];
		char* unknownD60;
		char* unknownD68;
		unsigned short numReticles;
		unsigned short numAltReticles;
		char unknownD74[0x3];
		unsigned char numHideTags;
		unsigned char numHideTagsNonViewModel;
		unsigned char numShowTags;
		char unknownD7A[0x2];
		unsigned char numUnknown2F0;
		unsigned char numUnknown2F8;
		unsigned char numUnknown300;
		char unknownD7F[0x32];
		unsigned char numUnknownA58;
		char unknownDB2[0x16];
		char* unknownDC8;
		char unknownDD0[0x7];
		unsigned char numUnknownDD8;
		std::uint64_t* unknownDD8;
		char unknownDE0[0x10];
		char* unknownDF0;
		char* unknownDF8;
		char* unknownE00;
		char unknownE08[0x8];
	}; assert_sizeof(WeaponAttachment, 0xE10);

	struct DeployableWeaponConfig;
	struct GrappleWeaponTunables;
	struct ReactiveStageSet;
	struct Shockwave;
	struct VolumetricSmokeSettings;
	struct WeaponTunables;
	struct WeaponBlueprint;

	struct WeaponNotifyList
	{
		RumbleInfo* rumble;
		char unknown8[0xC];
		WeaponAttachmentNotify notifies[38];
		char unknown4D4[0x4];
	}; assert_sizeof(WeaponNotifyList, 0x4D8);

	struct WeaponDefDataList
	{
		unsigned int count;
		char unknown4[0x4];
		unsigned int* data;
		char unknown10[0x8];
	}; assert_sizeof(WeaponDefDataList, 0x18);

	struct WeaponDefAnimPackageSet
	{
		unsigned int numLists;
		char unknown4[0x4];
		WeaponDefDataList* lists;
		WeaponAnimPackage* packages[4];
	}; assert_sizeof(WeaponDefAnimPackageSet, 0x30);

	struct WeaponDefSFXPackageSet
	{
		unsigned int numLists;
		char unknown4[0x4];
		WeaponDefDataList* lists;
		WeaponSFXPackage* packages[2];
	}; assert_sizeof(WeaponDefSFXPackageSet, 0x20);

	struct WeaponDefVFXPackageSet
	{
		unsigned int numLists;
		char unknown4[0x4];
		WeaponDefDataList* lists;
		WeaponVFXPackage* packages[2];
	}; assert_sizeof(WeaponDefVFXPackageSet, 0x20);

	struct WeaponDefTunablesEntry
	{
		unsigned int count;
		char unknown4[0x4];
		std::uint64_t* data;
	}; assert_sizeof(WeaponDefTunablesEntry, 0x10);

	struct WeaponDefTunablesList
	{
		WeaponTunables** tunables;
		unsigned int count;
		char unknownC[0x4];
		WeaponDefTunablesEntry* entries;
	}; assert_sizeof(WeaponDefTunablesList, 0x18);

	struct WeaponDef
	{
		char unknown0[0x60];
		WeaponDefAnimPackageSet* unknown60;
		const char* unknown68;
		const char* unknown70;
		const char* unknown78;
		const char* unknown80;
		DeployableWeaponConfig* unknown88;
		char* unknown90;
		char* unknown98;
		scr_string_t* unknownA0;
		scr_string_t* unknownA8;
		WeaponDefSFXPackageSet* unknownB0;
		std::uint64_t* unknownB8;
		GfxImage* unknownC0;
		Material* unknownC8[3];
		GfxImage* unknownE0[4];
		Material* unknown100[2];
		Material* unknown110;
		WeaponDefVFXPackageSet* unknown118;
		WeaponVFXPackage* unknown120;
		char* unknown128;
		FxCombinedDef* unknown130;
		char* unknown138;
		FxCombinedDef unknown140[5];
		FxCombinedDef unknown168[7];
		FxCombinedDef unknown1A0;
		FxCombinedDef unknown1A8;
		FxCombinedDef unknown1B0[2];
		Gesture* unknown1C0[2];
		Gesture* unknown1D0[2];
		Gesture* unknown1E0[7];
		Gesture* unknown218;
		Gesture* unknown220;
		Gesture* unknown228;
		Gesture* unknown230;
		Gesture* unknown238;
		LaserDef* unknown240;
		LaserDef* unknown248;
		LaserDef* unknown250;
		LaserDef* unknown258;
		LaserDef* unknown260[2];
		GrappleWeaponTunables* unknown270;
		FxCombinedDef unknown278[2];
		Gesture* unknown288[3];
		RumbleInfo* unknown2A0[4];
		ReactiveStageSet* unknown2C0;
		RumbleInfo* unknown2C8;
		RumbleInfo* unknown2D0[3];
		RumbleInfo* unknown2E8[2];
		RumbleInfo* unknown2F8;
		ScriptableVariant* unknown300;
		ScriptBundle* unknown308;
		Shockwave* unknown310;
		TriggerEffect* unknown318;
		TriggerEffect* unknown320;
		WeaponAccuracy* unknown328[2];
		WeaponAnimPackage* unknown338;
		WeaponAnimPackage* unknown340;
		WeaponAnimPackage* unknown348;
		WeaponAnimPackage* unknown350;
		WeaponAnimPackage* unknown358;
		WeaponAnimPackage* unknown360;
		char* unknown368;
		char* unknown370;
		WeaponSFXPackage* unknown378;
		WorldModelAttachment* unknown380[2];
		VolumetricSmokeSettings* unknown390;
		XAnimParts* unknown398;
		XAnimParts* unknown3A0;
		XAnimParts* unknown3A8;
		XAnimParts* unknown3B0;
		XModel* unknown3B8;
		XModel* unknown3C0;
		XModel* unknown3C8[3];
		XModel* unknown3E0;
		XModel* unknown3E8;
		char unknown3F0[0x28];
		XModel* unknown418[3];
		char unknown430[0x18];
		XModel* unknown448;
		char unknown450[0x10];
		WeaponAttachment* unknown460;
		TracerDef* unknown468[2];
		WeaponCompleteDef* unknown478;
		char unknown480[0x8];
		WeaponAnimPackage* unknown488[2];
		char unknown498[0x8];
		WeaponAnimPackage* unknown4A0[2];
		char unknown4B0[0x8];
		WeaponAnimPackage* unknown4B8[2];
		char unknown4C8[0x8];
		WeaponAnimPackage* unknown4D0[2];
		char unknown4E0[0x8];
		WeaponAnimPackage* unknown4E8[2];
		RumbleGraph* unknown4F8[2];
		char unknown508[0x108];
		WeaponAttachmentOverlayVisual unknown610;
		WeaponNotifyList unknown690;
		char unknownB68[0x88];
		XAnimParts* unknownBF0;
		char unknownBF8[0x38];
		ScriptBundle* unknownC30;
		KeyedCurve unknownC38;
		char unknownC48[0x4BC];
		unsigned int numUnknown118;
		char unknown1108[0xE8];
		WeaponNotifyList unknown11F0;
		char unknown16C8[0x38];
		Gesture* unknown1700;
		char unknown1708[0x130];
		unsigned int numUnknown60;
		unsigned int numUnknownB0;
		unsigned int numUnknownB8;
		char unknown1844[0xCC];
		CalloutMarkerPing* unknown1910;
		char unknown1918[0x200];
		WeaponDefTunablesList unknown1B18;
		WeaponTunables* unknown1B30;
	}; assert_sizeof(WeaponDef, 0x1B38);

	struct WeaponCurveSet
	{
		Curve* curves[4];
	}; assert_sizeof(WeaponCurveSet, 0x20);

	struct WeaponCurveSetList
	{
		WeaponCurveSet* sets;
		unsigned int numSets;
		char unknownC[0x4];
	}; assert_sizeof(WeaponCurveSetList, 0x10);

	struct WeaponGestureList
	{
		Gesture** gestures;
		unsigned int numGestures;
		char unknownC[0x4];
	}; assert_sizeof(WeaponGestureList, 0x10);

	struct WeaponAttachmentSlot
	{
		WeaponAttachment** attachments;
		unsigned int numAttachments;
		char unknownC[0x4];
	}; assert_sizeof(WeaponAttachmentSlot, 0x10);

	struct WeaponCountedData
	{
		std::uint64_t* data;
		unsigned int count;
		char unknownC[0x4];
	}; assert_sizeof(WeaponCountedData, 0x10);

	struct WeaponBlueprintList
	{
		WeaponBlueprint** blueprints;
		unsigned int numBlueprints;
		char unknownC[0x4];
	}; assert_sizeof(WeaponBlueprintList, 0x10);

	struct WeaponCompleteDef
	{
		XHash name;
		const char* szInternalName;
		char unknown10[0x10];
		WeaponDef* weapDef;
		WeaponCompleteDef* unknown28;
		char unknown30[0x18];
		const char* szDisplayName;
		char* unknown50;
		char* unknown58;
		char unknown60[0x8];
		WeaponGestureList gestures;
		char unknown78[0x8];
		WeaponAttachmentSlot attachmentSlots[17];
		WeaponCurveSetList curveSets[17];
		char unknown2A0[0x8];
		WeaponCountedData unknown2A8[15];
		char unknown398[0x8];
		WeaponAttachment* unknown3A0[17];
		WeaponBlueprintList blueprints;
		char unknown438[0x4];
		unsigned int numNotetrackSoundMappings;
		scr_string_t* notetrackSoundMapKeys;
		scr_string_t* notetrackSoundMapValues;
		unsigned int numNotetrackOverrides;
		char unknown454[0x4];
		WeaponScriptStringMap* notetrackOverrides;
		unsigned int numUnknown468;
		char unknown464[0x4];
		WeaponScriptStringMap* unknown468;
		unsigned char numUnknown478;
		char unknown471[0x7];
		std::uint64_t* unknown478;
		char unknown480[0x10];
		Material* killIconMat;
		Material* dpadIconMat;
		Material* dpadIconInactiveMat;
		GfxImage* unknown4A8[5];
		char unknown4D0[0x20];
		const char* unknown4F0;
		char unknown4F8[0x8];
		const char* unknown500[3];
		GfxImageList* images;
		char unknown520[0x48];
	}; assert_sizeof(WeaponCompleteDef, 0x568);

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
		RumbleGraph* nonLinearMap;
		char unknown8[0x38];
	}; assert_sizeof(CinematicShakeModifierDef, 0x40);

	struct CinematicShakeDef
	{
		CinematicShakeModifierDef moveSpeedModifiers;
		CinematicShakeModifierDef viewSpeedModifiers;
		char unknown80[0x30];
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
		CinematicShakeDef shakes[3];
		char unknown218[0x290];
		KeyedCurve curve;
		char unknown4B8[0x10];
		struct ImpulseMotion* impulseMotion;
		char unknown4D0[0x18];
	}; assert_sizeof(CinematicMotionDef, 0x4E8);

	struct AccessoryDef
	{
		XHash name;
		unsigned int unknown8;
		bool VMAttachRightHand;
		Gesture* interactGesture;
		const char* widgetVM;
		int widgetVMRTTWidth;
		int widgetVMRTTHeight;
		int widgetVMRTTMipCount;
	}; assert_sizeof(AccessoryDef, 0x30);

	struct ASM_Transition
	{
		ASM_Function m_FuncName;
		int unknown18;
		int unknown1C;
	}; assert_sizeof(ASM_Transition, 0x20);

	struct AI_ASM_StateUnknown8
	{
		char unknown0[0x10];
	}; assert_sizeof(AI_ASM_StateUnknown8, 0x10);

	struct AI_ASM_State
	{
		int unknown8Count;
		AI_ASM_StateUnknown8* unknown8;
		scr_string_t m_AnimMode;
		scr_string_t m_OrientMode;
		scr_string_t m_OrientModeMP;
		char unknown1C[4];
	}; assert_sizeof(AI_ASM_State, 0x20);

	struct Player_ASM_State
	{
		int m_ScriptedAnimState;
		int m_ScriptedAnimNumParams;
		ASM_Function_Param* m_ScriptedAnimParams;
	}; assert_sizeof(Player_ASM_State, 0x10);

	union ASM_State_Union
	{
		AI_ASM_State* m_AIState;
		Player_ASM_State* m_PlayerState;
	};

	struct ASM_State_ParamCount
	{
		int m_NumParams;
		int unknown4;
	}; assert_sizeof(ASM_State_ParamCount, 0x8);

	struct ASM_State
	{
		ASM_Transition* m_Transitions;
		scr_string_t* m_Subtrees;
		ASM_Function_Param* m_StateParams[7];
		ASM_State_Union u;
		scr_string_t m_Name;
		scr_string_t unknown54;
		int m_NumTransitions;
		char unknown5C[0x14];
		int m_NumSubtrees;
		char unknown74[4];
		ASM_Function m_PlayAnim;
		ASM_Function m_PlayAnimNoteHandler;
		ASM_Function m_ChooseAnimFunc;
		ASM_Function m_TerminateFunc;
		ASM_Function unknownD8;
		scr_string_t unknownF0;
		char unknownF4[4];
		ASM_State_ParamCount m_StateParamCounts[7];
	}; assert_sizeof(ASM_State, 0x130);

	struct ASM_LogicGroup
	{
		int m_ID;
		int m_ParentID;
		ASM_Function m_InitFunc;
		ASM_Function m_TerminateFunc;
	}; assert_sizeof(ASM_LogicGroup, 0x38);

	struct AI_ASM
	{
		int* m_Services;
		int m_NumServices;
		int m_ScriptHandler;
	}; assert_sizeof(AI_ASM, 0x10);

	struct Player_ASM
	{
		char unused;
	};

	union ASM_Union
	{
		AI_ASM* m_AIASM;
		Player_ASM* m_PlayerASM;
	};

	struct ASM_Unknown18
	{
		char unknown0[0x10];
	}; assert_sizeof(ASM_Unknown18, 0x10);

	struct ASM
	{
		XHash name;
		ASM_State* m_States;
		ASM_LogicGroup* m_LogicGroups;
		ASM_Unknown18* unknown18;
		int* m_FuncIDs;
		ASM_Union u;
		scr_string_t m_Name;
		int m_NumStates;
		int m_NumLogicGroups;
		int m_NumFuncIDs;
		int m_StartState;
		ASM_Mode m_Mode;
		char unknown48[8];
	}; assert_sizeof(ASM, 0x50);
	assert_offsetof(ASM, m_Mode, 0x44);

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
		Gesture** gestures;
		unsigned char* gestureAnimTypes;
		CinematicMotionDef* cinematicMotion;
		ExecutionDef* execution;
		AnimTimePair unknown28[18];
		AnimTimeList unknown1D8[11];
		AnimTimeList unknown288[11];
		AnimTimePair unknown338[11];
		unsigned int numAnims;
		char unknown444[0x4];
		unsigned int numGestures;
		char unknown44C[0x4C];
		Curve* unknown498[3];
	}; assert_sizeof(SuitAnimPerWeapClass, 0x4B0);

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
		char unknown8[0xC00];
		BulletPenetrationSet* sets[64];
	}; assert_sizeof(BulletPenetration, 0xE08);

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
		XHash name;
		const char* parent_scene;
		char unknown10[0xC];
		int cameraCount;
		int frames;
		int frameRate;
		int frameNameCount;
		char unknown2C[0x1C];
		XCamTargetModel* targetModelBoneRoots;
		XCamCamera* cameras;
		XCamCameraSwitchParams* cameraSwitchParams;
		XCamFrameName* frameNames;
		CinematicMotionDef* cinematicMotion;
		XAnimTypedNotify* notify;
		unsigned char notifyCount;
		char unknown79[0x1F];
	}; assert_sizeof(XCam, 0x98);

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

	struct ExecutionDefVictim
	{
		XCam* xcam;
		XAnimParts* unknown8;
		XAnimParts* unknown10[3];
		Gesture* unknown28;
		XAnimParts* unknown30;
		Gesture* unknown38;
		char unknown40[0x20];
	}; assert_sizeof(ExecutionDefVictim, 0x60);

	struct ExecutionDef
	{
		XHash name;
		char unknown8[0x10];
		ExecutionDef* unknown18[7];
		ExecutionDefVictim victims[3];
		char unknown170[0x40];
	}; assert_sizeof(ExecutionDef, 0x1B0);

	struct DDLMember
	{
		const char* name;
		char unknown8[0x20];
	}; assert_sizeof(DDLMember, 0x28);

	struct DDLHash
	{
		char unknown[0x10];
	}; assert_sizeof(DDLHash, 0x10);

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
		DDLHashTable hashTable;
		const char** members;
		short memberCount;
		char unknown22[0x6];
	}; assert_sizeof(DDLEnum, 0x28);

	struct DDLDef
	{
		char unknown0[0x8];
		const char* name;
		char unknown10[0x10];
		DDLStruct* structList;
		DDLEnum* enumList;
		DDLDef* next;
		char unknown38[0x8];
		int structCount;
		short enumCount;
		char unknown46[0x12];
	}; assert_sizeof(DDLDef, 0x58);

	struct DDLFile
	{
		XHash name;
		DDLDef* ddlDef;
	}; assert_sizeof(DDLFile, 0x10);

	enum SuitBodyAnimType : std::int32_t
	{
		SUITBODYANIMTYPE_HUMAN = 0x0,
		SUITBODYANIMTYPE_JUGGERNAUT = 0x1,
		SUITBODYANIMTYPE_COUNT = 0x2,
	};

	struct ASM;
	struct Animset;
	struct CameraDef;
	struct CinematicMotionDef;
	struct Curve;
	struct FoliageSfxTable;
	struct FootstepSfxTable;
	struct FootstepVFX;
	struct HandPlantSfxTable;
	struct MaterialSfxTable;
	struct ParticleSystemDef;
	struct RumbleGraph;
	struct RumbleInfo;
	struct ScriptableDef;
	struct SuitAnimPackage;
	struct XModel;

	struct SuitDefEffect
	{
		char unknown0[0x8];
		ParticleSystemDef* effect;
	}; assert_sizeof(SuitDefEffect, 0x10);

	struct ImpulseMotion;

	struct SuitDefSurfaceTables
	{
		Curve* curves[5];
		MaterialSfxTable* tables[4];
		char unknown48[0x60];
	}; assert_sizeof(SuitDefSurfaceTables, 0xA8);

	struct SuitDef
	{
		ScriptBundleData data;
		XHash name;
		char unknown28[0x98];
		Animset* unknownC0;
		ASM* unknownC8;
		MaterialSfxTable* unknownD0;
		MaterialSfxTable* unknownD8;
		MaterialSfxTable* unknownE0;
		MaterialSfxTable* unknownE8;
		MaterialSfxTable* unknownF0;
		MaterialSfxTable* unknownF8;
		MaterialSfxTable* unknown100;
		MaterialSfxTable* unknown108;
		MaterialSfxTable* unknown110;
		MaterialSfxTable* unknown118;
		MaterialSfxTable* unknown120;
		MaterialSfxTable* unknown128[2];
		MaterialSfxTable* unknown138;
		MaterialSfxTable* unknown140[2];
		MaterialSfxTable* unknown150;
		MaterialSfxTable* unknown158[2];
		MaterialSfxTable* unknown168;
		MaterialSfxTable* unknown170[2];
		MaterialSfxTable* unknown180;
		MaterialSfxTable* unknown188[2];
		MaterialSfxTable* unknown198;
		MaterialSfxTable* unknown1A0[2];
		MaterialSfxTable* unknown1B0;
		MaterialSfxTable* unknown1B8;
		MaterialSfxTable* unknown1C0;
		MaterialSfxTable* unknown1C8;
		MaterialSfxTable* unknown1D0;
		MaterialSfxTable* unknown1D8;
		MaterialSfxTable* unknown1E0;
		MaterialSfxTable* unknown1E8;
		MaterialSfxTable* unknown1F0;
		MaterialSfxTable* unknown1F8;
		MaterialSfxTable* unknown200;
		MaterialSfxTable* unknown208;
		MaterialSfxTable* unknown210[3];
		RumbleGraph* unknown228[7];
		RumbleGraph* unknown260[5];
		KeyedCurve unknown288[2];
		SuitDefEffect unknown2A8[4];
		RumbleInfo* unknown2E8[3];
		RumbleGraph* unknown300;
		RumbleGraph* unknown308;
		RumbleGraph* unknown310;
		RumbleGraph* unknown318;
		RumbleGraph* unknown320;
		RumbleGraph* unknown328;
		RumbleGraph* unknown330;
		RumbleGraph* unknown338;
		RumbleGraph* unknown340[2];
		RumbleGraph* unknown350[2];
		RumbleGraph* unknown360;
		RumbleGraph* unknown368;
		RumbleGraph* unknown370;
		RumbleGraph* unknown378;
		RumbleGraph* unknown380;
		RumbleGraph* unknown388[4];
		KeyedCurve unknown3A8;
		RumbleGraph* unknown3B8;
		RumbleGraph* unknown3C0;
		KeyedCurve unknown3C8;
		KeyedCurve unknown3D8;
		KeyedCurve unknown3E8;
		KeyedCurve unknown3F8;
		KeyedCurve unknown408;
		KeyedCurve unknown418[2];
		KeyedCurve unknown438;
		KeyedCurve unknown448;
		KeyedCurve unknown458[2];
		RumbleGraph* unknown478[2];
		RumbleGraph* unknown488[2];
		RumbleGraph* unknown498[2];
		RumbleInfo* unknown4A8;
		RumbleInfo* unknown4B0[2];
		RumbleInfo* unknown4C0;
		RumbleInfo* unknown4C8;
		RumbleInfo* unknown4D0[2];
		ScriptableDef* unknown4E0;
		SuitAnimPackage* unknown4E8;
		SuitAnimPackage* unknown4F0[3];
		SuitAnimPackage* unknown508[4];
		XModel* unknown528[4];
		XModel* unknown548[4];
		CameraDef* unknown568;
		CameraDef* unknown570[3];
		CinematicMotionDef* unknown588;
		CinematicMotionDef* unknown590;
		CinematicMotionDef* unknown598;
		CinematicMotionDef* unknown5A0[2];
		CinematicMotionDef* unknown5B0;
		Curve* unknown5B8;
		Curve* unknown5C0;
		Curve* unknown5C8;
		Curve* unknown5D0;
		Curve* unknown5D8;
		Curve* unknown5E0;
		Curve* unknown5E8;
		Curve* unknown5F0[7];
		FoliageImpactFxTable* unknown628;
		FoliageImpactFxTable* unknown630;
		FootstepSfxTable* unknown638;
		FootstepSfxTable* unknown640;
		FootstepSfxTable* unknown648;
		FootstepSfxTable* unknown650;
		HandPlantSfxTable* unknown658;
		HandPlantSfxTable* unknown660;
		MaterialSfxTable* unknown668[2];
		MaterialSfxTable* unknown678[4];
		FootstepVFX* unknown698[11];
		FootstepVFX* unknown6F0;
		FootstepVFX* unknown6F8;
		FootstepVFX* unknown700[5];
		ParticleSystemDef* unknown728[21];
		SuitDefEffect unknown7D0[8];
		SuitDefSurfaceTables unknown850;
		XModel* unknown8F8;
		ScriptableDef* unknown900;
		char unknown908[0x8];
		ScriptableDef* unknown910;
		char unknown918[0x8];
		ScriptableDef* unknown920;
		char unknown928[0x8];
		ScriptableDef* unknown930;
		char unknown938[0x8];
		Curve* unknown940;
		char unknown948[0x2A0];
		Curve* unknownBE8[4];
		char unknownC08[0x5E0];
		KeyedCurve unknown11E8;
		char unknown11F8[0x158];
		ImpulseMotion* unknown1350[2];
		char unknown1360[0x8];
		Curve* unknown1368[6];
		char unknown1398[0x198];
		ImpactSfxTable* unknown1530;
		ImpulseMotion* unknown1538;
		char unknown1540[0x68];
		ImpulseMotion* unknown15A8;
		char unknown15B0[0x60];
		MaterialSfxTable* unknown1610;
		FootstepVFX* unknown1618;
		char unknown1620[0x98];
		MaterialSfxTable* unknown16B8[3];
		char unknown16D0[0x70];
		ImpulseMotion* unknown1740;
		char unknown1748[0x68];
		ImpulseMotion* unknown17B0;
		char unknown17B8[0x68];
		ImpulseMotion* unknown1820;
		char unknown1828[0x40];
		ImpulseMotion* unknown1868;
		char unknown1870[0x78];
		ImpulseMotion* unknown18E8;
		char unknown18F0[0x518];
		ImpulseMotion* unknown1E08[5];
		char unknown1E30[0xF8];
		Curve* unknown1F28;
		char unknown1F30[0x60];
		Curve* unknown1F90;
		char unknown1F98[0x8];
		Curve* unknown1FA0;
		char unknown1FA8[0x8];
		Curve* unknown1FB0;
		char unknown1FB8[0x8];
		Curve* unknown1FC0;
		char unknown1FC8[0x20];
		FootstepVFX* unknown1FE8[12];
		char unknown2048[0x8];
		ParticleSystemDef* unknown2050;
		char unknown2058[0x10];
		MaterialFloatTable* unknown2068;
		char unknown2070[0x48];
		MaterialFloatTable* unknown20B8;
		char unknown20C0[0x18];
		MaterialFloatTable* unknown20D8;
		char unknown20E0[0x8];
		MaterialFloatTable* unknown20E8;
		char unknown20F0[0x8];
		MaterialFloatTable* unknown20F8;
		char unknown2100[0x8];
		MaterialFloatTable* unknown2108;
		char unknown2110[0x8];
		MaterialFloatTable* unknown2118;
		char unknown2120[0x8];
		MaterialFloatTable* unknown2128;
		char unknown2130[0x8];
		MaterialFloatTable* unknown2138;
		char unknown2140[0x8];
		MaterialFloatTable* unknown2148;
		char unknown2150[0x8];
		Curve* unknown2158[22];
		char unknown2208[0x50];
		XModel* unknown2258[2];
		char unknown2268[0x20];
		MaterialSfxTable* unknown2288[13];
		char unknown22F0[0xC8];
		MaterialFloatTable* unknown23B8[4];
		char unknown23D8[0x8];
		MaterialFloatTable* unknown23E0;
		char unknown23E8[0x10];
		MaterialFloatTable* unknown23F8;
		MaterialSfxTable* unknown2400[2];
		char unknown2410[0x28];
	}; assert_sizeof(SuitDef, 0x2438);

	struct LuaFileImages
	{
		unsigned int count;
		unsigned int unknown4;
		GfxImage** images;
	}; assert_sizeof(LuaFileImages, 0x10);

	enum LuaFileConstantType : std::uint8_t
	{
		LUA_FILE_CONSTANT_VALUE = 1,
		LUA_FILE_CONSTANT_HASHES = 2,
		LUA_FILE_CONSTANT_STRING = 3,
		LUA_FILE_CONSTANT_INTS = 4,
		LUA_FILE_CONSTANT_IMAGE = 5,
		LUA_FILE_CONSTANT_LOCALIZE = 6,
	};

	struct LuaFileConstant
	{
		union
		{
			std::uint64_t value;
			std::uint64_t* hashes;
			const char* string;
			int* ints;
			GfxImage* image;
			LocalizeEntry* localize;
		} data;
		int count;
		char unknownC[5];
		LuaFileConstantType type;
		char unknown12[0xE];
	}; assert_sizeof(LuaFileConstant, 0x20); assert_offsetof(LuaFileConstant, type, 0x11);

	struct LuaFile
	{
		XHash name;
		std::uint64_t unknown10Count;
		std::uint64_t* unknown10;
		char unknown18[8];
		LuaFileImages images;
		LuaFile** luaFiles;
		unsigned short luaFileCount;
		char unknown3A[2];
		int len;
		const char* buffer;
		unsigned int constantCount;
		unsigned int unknown58Count;
		LuaFileConstant* constants;
		LuaFileConstant* unknown58;
	}; assert_sizeof(LuaFile, 0x60); assert_offsetof(LuaFile, buffer, 0x40);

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
		XHash name;
		FxParticleSimAnimationParticleData* particleData;
		FxParticleSimAnimationParticleDataOrientation3D* particleDataOrientation3D;
		FxParticleSimAnimationParticleDataIndex* particleDataIndex;
		FxParticleSimAnimationFrame* frames;
		vec4_t* colorTable;
		Material* material;
		FxParticleSimAnimationHeader header;
	}; assert_sizeof(FxParticleSimAnimation, 0x78);

	struct XAssetEntry;

	union XAssetHeader
	{
		void* data;
		RawFile* rawfile;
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

	struct AIInteraction;

	struct AIMarkupEntry
	{
		scr_string_t* unknown0;
		scr_string_t* unknown8;
		scr_string_t* unknown10;
		scr_string_t* unknown18;
		scr_string_t* unknown20;
		AIInteraction* interaction;
		char unknown30[0x18];
		scr_string_t name;
		scr_string_t unknown4C;
		int unknown0Count;
		int unknown8Count;
		int unknown10Count;
		int unknown18Count;
		int unknown20Count;
		char unknown64[4];
	}; assert_sizeof(AIMarkupEntry, 0x68);
	assert_offsetof(AIMarkupEntry, name, 0x48);

	struct AIMarkupVolumeShape
	{
		char* points;
		int pointCount;
		char unknownC[0xC];
	}; assert_sizeof(AIMarkupVolumeShape, 0x18);

	struct AIMarkupVolume
	{
		AIMarkupVolumeShape* shapes;
		scr_string_t* strings;
		int shapeCount;
		int stringCount;
		char unknown18[0x10];
	}; assert_sizeof(AIMarkupVolume, 0x28);

	struct AIMarkupPoint
	{
		char unknown0[0x50];
		scr_string_t name;
		scr_string_t unknown54;
		char unknown58[8];
	}; assert_sizeof(AIMarkupPoint, 0x60);

	struct AIMarkupGroup
	{
		char unknown0[8];
		std::uint64_t* values;
		int valueCount;
		char unknown14[0xC];
	}; assert_sizeof(AIMarkupGroup, 0x20);

	struct AIMarkupNode
	{
		std::uint64_t* unknown0;
		unsigned int* unknown8;
		char unknown10[0x1C];
		int unknown0Count;
		int unknown8Count;
		scr_string_t unknown34;
		scr_string_t unknown38;
		char unknown3C[0x14];
		scr_string_t unknown50;
		scr_string_t unknown54;
		scr_string_t unknown58;
		char unknown5C[0x30];
		scr_string_t unknown8C;
		scr_string_t unknown90;
		scr_string_t unknown94;
		scr_string_t unknown98;
		scr_string_t unknown9C;
		scr_string_t unknownA0;
		scr_string_t unknownA4;
		scr_string_t unknownA8;
		char unknownAC[4];
		scr_string_t unknownB0;
		char unknownB4[0x14];
	}; assert_sizeof(AIMarkupNode, 0xC8);
	assert_offsetof(AIMarkupNode, unknown0Count, 0x2C);
	assert_offsetof(AIMarkupNode, unknownB0, 0xB0);

	struct AIMarkupPath
	{
		char unknown0[8];
		AIMarkupVolumeShape* shapes;
		unsigned int* unknown10;
		unsigned int* unknown18;
		unsigned int* unknown20;
		int shapeCount;
		char unknown2C[0x14];
		unsigned int unknown10Count;
		int unknown68Count;
		scr_string_t unknown48;
		scr_string_t unknown4C;
		scr_string_t unknown50;
		unsigned int unknown18Count;
		int unknown20Count;
		char unknown5C[0xC];
		std::uint64_t* unknown68;
	}; assert_sizeof(AIMarkupPath, 0x70);
	assert_offsetof(AIMarkupPath, unknown10Count, 0x40);
	assert_offsetof(AIMarkupPath, unknown18Count, 0x54);

	struct AIMarkup
	{
		XHash name;
		AIMarkupEntry* entries;
		SpatialPartition_Tree* tree;
		AIMarkupVolume* volumes;
		unsigned int* unknown20;
		unsigned int* unknown28;
		unsigned int* unknown30;
		AIMarkupPoint* points;
		AIMarkupGroup* groups;
		AIMarkupNode* nodes;
		AIMarkupNode* unknown50;
		AIMarkupPath* paths;
		vec3_t* unknown60;
		vec4_t* unknown68;
		unsigned int entryCount;
		unsigned int volumeCount;
		unsigned int unknown20Count;
		unsigned int unknown28Count;
		unsigned int unknown30Count;
		unsigned int pointCount;
		unsigned int groupCount;
		unsigned int nodeCount;
		unsigned int unknown50Count;
		unsigned int pathCount;
		unsigned int unknown60Count;
		unsigned int unknown68Count;
	}; assert_sizeof(AIMarkup, 0xA0);

	struct WaterWorldTile
	{
		char unknown0[0x1C];
		unsigned int unknown28Count;
		unsigned int imageCount;
		char unknown24[4];
		unsigned short* unknown28;
		unsigned long long* unknown30;
		GfxImage** images;
	}; assert_sizeof(WaterWorldTile, 0x40);

	struct GfxWaterTile
	{
		unsigned int bodyMaskSlices[8];
		unsigned int bodyIndices[8];
		char unknown40[0x20];
		char unknown60[0x20];
		vec4_t unknown80;
		int unknown90[7];
		unsigned int bodyCount;
		unsigned int firstBorderLine;
		unsigned int borderLineCount;
		char unknownB8[0x18];
	}; assert_sizeof(GfxWaterTile, 0xD0);
	assert_offsetof(GfxWaterTile, bodyCount, 0xAC);

	struct WaterWorld
	{
		char unknown0[0x2C];
		unsigned int tileCount;
		unsigned int cellCount;
		unsigned int unknown58Count;
		unsigned int unknown60Count;
		unsigned int unknown78Width;
		unsigned int unknown78Height;
		unsigned int unknown88Count;
		WaterWorldTile* tiles;
		char* unknown50;
		GfxImage** unknown58;
		GfxImage** unknown60;
		GfxWaterTile* waterTiles;
		char unknown70[8];
		unsigned int* unknown78;
		char unknown80[8];
		char* unknown88;
		char unknown90[8];
	}; assert_sizeof(WaterWorld, 0x98);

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
		char unknownB8[0x30];
	}; assert_sizeof(WaterSystem, 0xE8);

	struct FootstepSurfaceTable;

	struct MapVoxelizedFootstepTables
	{
		FootstepSurfaceTable* unknown0;
		FootstepSurfaceTable* unknown8;
		char unknown10[0x8];
		FootstepDecalDescription* decals[4];
		BloodTrailDecalDescription* bloodTrailDecal;
		char unknown40[0x28];
	}; assert_sizeof(MapVoxelizedFootstepTables, 0x68);

	struct MapVoxelizedStateFormat
	{
		XHash name;
		unsigned char unknown8[2];
		unsigned char unknown10Type;
		char unknownB[5];
		char* unknown10;
		unsigned char unknown20Type;
		char unknown19[7];
		union
		{
			char* unknown20;
			MapVoxelizedFootstepTables* footstepTables;
		};
		union
		{
			char* unknown28;
			ExtentBounds* playableBounds;
		};
	}; assert_sizeof(MapVoxelizedStateFormat, 0x30);

	struct WaterVis
	{
		XHash name;
		char unknown8[0x48];
		float unknown50[3];
		char unknown5C[0xC];
		float unknown68;
		float unknown6C;
		float unknown70;
		float unknown74;
		char unknown78[0x64];
		unsigned int unknownDC;
		unsigned char unknownE0;
		unsigned char unknownE1;
		unsigned char unknownE2[6];
		char unknownE8[0xB8];
		GfxImage* images[8];
		FxCombinedDef effects[3];
		char unknown1F8[0x10];
	}; assert_sizeof(WaterVis, 0x208);
	assert_offsetof(WaterVis, effects, 0x1E0);

	struct MovingPlatform
	{
		XHash name;
		char unknown8[0x18];
		CinematicMotionDef* motion;
		char unknown28[0xB8];
	}; assert_sizeof(MovingPlatform, 0xE0);

	struct MaterialAnimationParamsEntry
	{
		char unknown0[0x80];
		Curve* curve;
	}; assert_sizeof(MaterialAnimationParamsEntry, 0x88);

	struct MaterialAnimationParams
	{
		XHash name;
		MaterialAnimationParamsEntry* entries;
		unsigned int entryCount;
		char unknown14[4];
	}; assert_sizeof(MaterialAnimationParams, 0x18);

	struct MaterialAnimationKeyList
	{
		char unknown0[4];
		int numKeys;
		char (*keys)[20];
	}; assert_sizeof(MaterialAnimationKeyList, 0x10);

	struct MaterialTintAnimationParams
	{
		XHash name;
		MaterialAnimationKeyList* keyLists;
		unsigned int keyListCount;
		char unknown14[4];
	}; assert_sizeof(MaterialTintAnimationParams, 0x18);

	struct MaterialUVAnimationKeyList
	{
		char (*keys)[12];
		int numKeys;
		char unknownC[4];
	}; assert_sizeof(MaterialUVAnimationKeyList, 0x10);

	struct MaterialUVAnimationParams
	{
		XHash name;
		MaterialUVAnimationKeyList* keyLists;
		unsigned int keyListCount;
		char unknown14[4];
	}; assert_sizeof(MaterialUVAnimationParams, 0x18);

	struct MaterialCamoAnimationEntry
	{
		char unknown0[8];
		Camo* camo;
	}; assert_sizeof(MaterialCamoAnimationEntry, 0x10);

	struct MaterialCamoAnimationParams
	{
		XHash name;
		std::uint64_t numEntries;
		MaterialCamoAnimationEntry* entries;
	}; assert_sizeof(MaterialCamoAnimationParams, 0x18);

	struct MLDeformerUnknown10
	{
		char unknown0[0x18];
	}; assert_sizeof(MLDeformerUnknown10, 0x18);

	struct MLDeformerUnknown8
	{
		XHash name;
		unsigned int unknown10Count;
		char unknownC[4];
		MLDeformerUnknown10* unknown10;
		char unknown18[0x30];
		DataBlob blob;
	}; assert_sizeof(MLDeformerUnknown8, 0x70);

	struct MLDeformer
	{
		XHash name;
		MLDeformerUnknown8** unknown8;
		float unknown10;
		unsigned short unknown8Count;
		char unknown16[2];
	}; assert_sizeof(MLDeformer, 0x18);

	struct MLDeformerBindingUnknown18
	{
		char unknown0[0x48];
	}; assert_sizeof(MLDeformerBindingUnknown18, 0x48);

	struct MLDeformerBinding
	{
		XHash name;
		MLDeformer* deformer;
		unsigned int unknown18Count;
		char unknown14[4];
		MLDeformerBindingUnknown18* unknown18;
		unsigned int (**unknown20)[3];
		DataBlob blob;
		unsigned short* unknown50;
		std::uint64_t* unknown58;
		std::uint64_t* unknown60;
		unsigned short unknown20Count;
		unsigned short unknown50Count;
		unsigned short unknown58Count;
		unsigned short unknown60Count;
	}; assert_sizeof(MLDeformerBinding, 0x70);

	struct MaterialFlipbookParams;
	struct MaterialUVDistortionParams;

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
		MaterialUVDistortionParams* unknown50;
		MaterialAnimationParams* unknown58;
		MaterialFlipbookParams* unknown60;
		MaterialAnimationParams* unknown68;
		MaterialCamoAnimationParams* unknown70;
		std::uint8_t unknown80Count;
		char unknown79[7];
		std::uint16_t* unknown80;
	}; assert_sizeof(MaterialAnimation, 0x88);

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
		ScriptableVariant* parent;
		std::uint64_t* effectHashes;
		ScriptableVariantEffect* effects;
		std::uint64_t* unknown20;
		std::uint64_t* unknown28;
		std::uint64_t* modelHashes;
		XModel** models;
		char unknown40[0x4];
		unsigned int effectCount;
		unsigned int unknown20Count;
		unsigned int modelCount;
		char unknown50[0x8];
	}; assert_sizeof(ScriptableVariant, 0x58);

	struct FootstepSfxOverride;

	struct WeatherSoundThresholds
	{
		XHash name;
		char unknown8[0x28];
	}; assert_sizeof(WeatherSoundThresholds, 0x30);

	struct WeatherEnvironmentSfxPackage
	{
		XHash name;
		WeatherSoundThresholds* thresholds;
		char unknown10[0x58];
	}; assert_sizeof(WeatherEnvironmentSfxPackage, 0x68);

	struct TrZoneClientTriggersUnknownD8
	{
		char unknown0[0x10];
	}; assert_sizeof(TrZoneClientTriggersUnknownD8, 0x10);

	struct TrZoneClientTriggers
	{
		ClientMapTriggers trigger;
		unsigned int triggerStringLength;
		char unknown2C[4];
		char* triggerString;
		short* visionSetTriggers;
		unsigned int* triggerType;
		vec3_t* origins;
		float* scriptDelay;
		float* priority;
		unsigned char* unknown60;
		short* audioTriggers;
		unsigned int* unknown70;
		short* blendLookup;
		short* npcTriggers;
		SndBankTransient** detailSoundBank;
		CTAudRvbPanInfo* audioRvbPanInfo;
		unsigned int unknownA0Count;
		char unknown9C[4];
		std::uint64_t* unknownA0;
		FootstepSfxOverride** footstepSfxOverrides;
		unsigned char* unknownB0;
		unsigned int weatherSfxPackageCount;
		char unknownBC[4];
		WeatherEnvironmentSfxPackage** weatherSfxPackages;
		short* unknownC8;
		unsigned int unknownD8Count;
		char unknownD4[4];
		TrZoneClientTriggersUnknownD8* unknownD8;
		short* parent;
		ClientEntityLinkToDef** linkTo;
		SpatialPartition_Tree* spatialTree;
		unsigned short* unknownF8;
		unsigned int* unknown100;
	}; assert_sizeof(TrZoneClientTriggers, 0x108);
	assert_offsetof(TrZoneClientTriggers, unknownA0Count, 0x98);
	assert_offsetof(TrZoneClientTriggers, linkTo, 0xE8);

	struct MapEntsTrZone
	{
		XHash name;
		TrZoneClientTriggers clientTrigger;
		char unknown110[8];
	}; assert_sizeof(MapEntsTrZone, 0x118);

	struct BehaviorSequencer;

	struct WeaponAccuracyEntry
	{
		char unknown0[8];
	};

	struct WeaponAccuracy
	{
		XHash name;
		unsigned short numEntries;
		char unknownA[6];
		WeaponAccuracyEntry* entries;
	}; assert_sizeof(WeaponAccuracy, 0x18);

	struct WeaponTrigger
	{
		XHash name;
		RumbleInfo* unknown8;
		RumbleInfo* unknown10;
		char unknown18[0x18];
	}; assert_sizeof(WeaponTrigger, 0x30);

	struct CodcasterDataEntry
	{
		const char* unknown0;
		const char* unknown8;
	}; assert_sizeof(CodcasterDataEntry, 0x10);

	struct CodcasterData
	{
		XHash name;
		unsigned int numEntries;
		char unknownC[4];
		CodcasterDataEntry* entries;
		char unknown18[0x20];
		ScriptBundle* unknown38;
		char unknown40[8];
	}; assert_sizeof(CodcasterData, 0x48);

	struct LightState
	{
		XHash name;
		char unknown8[0x10];
		vec3_t sunColor;
		float sunIntensity;
		float unknown28;
		vec3_t sunAngles;
		char unknown38[0x14];
		float unknown4C;
		char unknown50[0x10];
		unsigned char unknown60;
		unsigned char unknownD0Count;
		unsigned char unknownD8Count;
		unsigned char unknown63;
		float unknown64;
		char unknown68[0x10];
		float unknown78[2];
		float unknown80;
		float unknown84;
		float unknown88;
		float unknown8C;
		GfxImage* image;
		ParticleSystemDef* vfx;
		char unknownA0[0x10];
		Material* material0;
		Material* material1;
		GfxImage* image0;
		GfxImage* image1;
		std::uint64_t* unknownD0;
		std::uint64_t* unknownD8;
		const char* unknownE0;
	}; assert_sizeof(LightState, 0xE8); assert_offsetof(LightState, unknownD0Count, 0x61); assert_offsetof(LightState, image, 0x90);

	struct AIInteractionAnims
	{
		ASM* unknown0;
		Animset** animsets;
		int numAnimsets;
		scr_string_t unknown14[9];
	}; assert_sizeof(AIInteractionAnims, 0x38);

	struct AIInteractionEntry
	{
		scr_string_t unknown0;
		scr_string_t unknown4;
		scr_string_t unknown8;
		char unknownC[4];
		AIInteractionAnims anims;
	}; assert_sizeof(AIInteractionEntry, 0x48);

	struct AIInteractionStringPair
	{
		scr_string_t unknown0;
		scr_string_t unknown4;
	}; assert_sizeof(AIInteractionStringPair, 0x8);

	struct AIInteractionUnknown80
	{
		scr_string_t unknown0[4];
		int numPairs;
		char unknown14[4];
		AIInteractionStringPair* pairs;
	}; assert_sizeof(AIInteractionUnknown80, 0x20);

	struct AIInteractionStrings
	{
		int count;
		char unknown4[4];
		scr_string_t* strings;
	}; assert_sizeof(AIInteractionStrings, 0x10);

	struct AIInteraction
	{
		XHash name;
		char unknown8[8];
		scr_string_t unknown10;
		char unknown14[4];
		AIInteractionEntry* entries;
		BehaviorSequencer* behaviorSequencer;
		AIInteractionStrings unknown28[5];
		int numUnknown80;
		char unknown7C[4];
		AIInteractionUnknown80* unknown80;
		int numEntries;
		char unknown8C[0xC];
		ScriptBundleData bundleData;
	}; assert_sizeof(AIInteraction, 0xB8); assert_offsetof(AIInteraction, unknown80, 0x80); assert_offsetof(AIInteraction, bundleData, 0x98);

	struct ObjectiveDataIcon
	{
		const char* unknown0;
		GfxImage* image;
		char unknown10[0x38];
	}; assert_sizeof(ObjectiveDataIcon, 0x48);

	struct ObjectiveDataGroupUnknown18
	{
		char unknown0[0x20];
	};

	struct ObjectiveDataGroup
	{
		ObjectiveDataIcon* icons;
		ObjectiveDataGroupUnknown18* unknown8;
		unsigned int numIcons;
		unsigned int numUnknown8;
		char unknown18[8];
	}; assert_sizeof(ObjectiveDataGroup, 0x20);

	struct ObjectiveData
	{
		XHash name;
		ScriptBundleData data;
		const char* unknown28;
		unsigned int numGroups;
		char unknown34[4];
		ObjectiveDataGroup* groups;
		ObjectiveDataGroup group;
	}; assert_sizeof(ObjectiveData, 0x60); assert_offsetof(ObjectiveData, groups, 0x38);

	struct Font
	{
		XHash name;
		char unknown8[0x20];
		unsigned short* unknown28;
		int numUnknown28;
		char unknown34[0xC];
		char* unknown40;
		char* unknown48;
		char unknown50[8];
		int numUnknown48;
		char unknown5C[0x14];
		int numUnknown40;
		char unknown74[4];
	}; assert_sizeof(Font, 0x78); assert_offsetof(Font, unknown40, 0x40); assert_offsetof(Font, numUnknown40, 0x70);

	struct MotionMatchingFeature
	{
		char unknown0[0x18];
	};

	struct MotionMatchingFeatures
	{
		XHash name;
		char unknown8[4];
		unsigned int numFeatures;
		MotionMatchingFeature* features;
	}; assert_sizeof(MotionMatchingFeatures, 0x18);

	struct MotionMatchingSet
	{
		XHash name;
		char unknown8[4];
		unsigned int unknown20Size;
		unsigned short numAnims;
		char unknown12[6];
		MotionMatchingFeatures* features;
		unsigned char* unknown20;
		XAnimParts** anims;
	}; assert_sizeof(MotionMatchingSet, 0x30);

	struct GameTypeStatDataEntry
	{
		char unknown0[0x10];
		const char* unknown10;
		const char* unknown18;
		char unknown20[8];
	}; assert_sizeof(GameTypeStatDataEntry, 0x28);

	struct GameTypeStatData
	{
		XHash name;
		char unknown8[8];
		GameTypeStatDataEntry* entries;
		unsigned int numEntries;
		char unknown1C[4];
	}; assert_sizeof(GameTypeStatData, 0x20);

	struct FontIcon
	{
		XHash name;
		char unknown8[0x10];
		GfxImage* unknown18;
		char unknown20[8];
		GfxImage* unknown28;
		GfxImage* unknown30;
		char unknown38[8];
		GfxImage* unknown40;
		GfxImage* unknown48;
	}; assert_sizeof(FontIcon, 0x50);

	struct CalloutMarkerPingWheel
	{
		XHash name;
		CalloutMarkerPing* pings[8];
	}; assert_sizeof(CalloutMarkerPingWheel, 0x48);

	struct ZivArt
	{
		XHash name;
		unsigned char* unknown8;
		std::uint64_t* unknown10;
		unsigned int* unknown18;
		XModel* model;
		char unknown28[8];
		unsigned int unknown8Size;
		unsigned int numUnknown10;
		unsigned int numUnknown18;
		char unknown3C[4];
	}; assert_sizeof(ZivArt, 0x40); assert_offsetof(ZivArt, unknown8Size, 0x30);

	struct Achievement
	{
		XHash name;
		char unknown8[0x10];
		const char* unknown18;
		GfxImage* image;
		const char* unknown28;
		char unknown30[0x28];
	}; assert_sizeof(Achievement, 0x58);

	struct AchievementList
	{
		XHash name;
		const char* unknown8;
		const char* unknown10;
		Achievement** achievements;
		unsigned int numAchievements;
		char unknown24[4];
	}; assert_sizeof(AchievementList, 0x28);

	struct LeaguePlaySeasonUnknown20
	{
		char unknown0[0x40];
	};

	struct LeaguePlaySeasonUnknown30
	{
		char unknown0[0x40];
	}; assert_sizeof(LeaguePlaySeasonUnknown30, 0x40);

	struct LeaguePlaySeason
	{
		char unknown0[8];
		LeaguePlaySeasonUnknown20* unknown8;
		LeaguePlaySeasonUnknown30* unknown10;
		char unknown18[0x14];
		int numUnknown8;
		int numUnknown10;
		char unknown34[4];
	}; assert_sizeof(LeaguePlaySeason, 0x38);

	struct LeaguePlaySeasonsUnknown20
	{
		char unknown0[0xC];
	};

	struct LeaguePlaySeasonsUnknown30
	{
		char unknown0[0x10];
	};

	struct LeaguePlaySeasons
	{
		XHash name;
		LeaguePlaySeason* seasons;
		LeaguePlaySeasonsUnknown20* unknown10;
		int numSeasons;
		int numUnknown10;
		int numUnknown28;
		char unknown24[4];
		LeaguePlaySeasonsUnknown30* unknown28;
	}; assert_sizeof(LeaguePlaySeasons, 0x30);

	struct CalloutMarkerPingMetadata
	{
		XHash name;
		unsigned int numPings;
		char unknownC[4];
		CalloutMarkerPing** pings;
	}; assert_sizeof(CalloutMarkerPingMetadata, 0x18);

	struct SndBreathStateEntry
	{
		char unknown0[0x60];
	}; assert_sizeof(SndBreathStateEntry, 0x60);

	struct SndBreathState
	{
		XHash name;
		SndBreathStateEntry* entries;
		unsigned int entryCount;
		char unknown14[4];
	}; assert_sizeof(SndBreathState, 0x18);

	struct GameMode
	{
		XHash name;
		char unknown8[0x18];
		BulletPenetration* bulletPenetration;
		SndBreathState* breathState;
		CodcasterTeamCustomization* codcasterTeamCustomization;
		GameTypeTable* gameTypeTable;
		MapTable* mapTable;
		const char* unknown48[5];
		char unknown70[0x20];
		Curve* unknown90;
		Curve* unknown98;
		char unknownA0[8];
		Curve* unknownA8;
		char unknownB0[8];
		Curve* unknownB8;
		char unknownC0[0x58];
		const char* unknown118;
		char unknown120[0x40];
		ParticleSystemDef* unknown160;
		char unknown168[8];
	}; assert_sizeof(GameMode, 0x170); assert_offsetof(GameMode, unknown90, 0x90); assert_offsetof(GameMode, unknown118, 0x118); assert_offsetof(GameMode, unknown160, 0x160);

	struct Project
	{
		XHash name;
		char unknown8[8];
	}; assert_sizeof(Project, 0x10);

	struct ProjectTable
	{
		XHash name;
		unsigned int numProjects;
		char unknownC[4];
		Project** projects;
	}; assert_sizeof(ProjectTable, 0x18);

	struct AudioVisualizerEntry
	{
		char unknown0[0x18];
		GfxImage* image;
	}; assert_sizeof(AudioVisualizerEntry, 0x20);

	struct AudioVisualizer
	{
		XHash name;
		char unknown8[0x1C];
		int numEntries;
		AudioVisualizerEntry* entries;
		ScriptBundleData data;
	}; assert_sizeof(AudioVisualizer, 0x50);

	struct NamePlateSettings
	{
		XHash name;
		char unknown8[0x220];
		const char* unknown228;
		char unknown230[0x28];
		GfxImage* images[4];
		ScriptBundleData data;
	}; assert_sizeof(NamePlateSettings, 0x298); assert_offsetof(NamePlateSettings, images, 0x258);

	struct ReactiveAudioParamsEntry
	{
		char unknown0[0x10];
	};

	struct ReactiveAudioParams
	{
		XHash name;
		char unknown8[8];
		ReactiveAudioParamsEntry* entries;
		int numEntries;
		char unknown1C[4];
	}; assert_sizeof(ReactiveAudioParams, 0x20);

	struct ImpactSfxTable
	{
		XHash name;
		MaterialSfxTable* tables[6][4];
	}; assert_sizeof(ImpactSfxTable, 0xC8);

	struct SndAmbient;
	struct SndReverb;
	struct SndOcclusion;
	struct SndFilter;
	struct SndBreathState;
	struct SndFullOcclusion;
	struct SndZoneWeather;

	struct SndTableEntry
	{
		XHash zone;
		char unknown8[0x20];
		std::uint64_t unknown28;
		char unknown30[0x60];
		SndAmbient* ambients[8];
		SndReverb* reverb;
		SndOcclusion* occlusion;
		SndFilter* filter;
		SndBreathState* breathState;
		SndFullOcclusion* fullOcclusion;
		SndZoneWeather* zoneWeather;
		WeaponSndReflectionZone* weaponReflectionZone;
		char unknown108[0x20];
	}; assert_sizeof(SndTableEntry, 0x128); assert_offsetof(SndTableEntry, reverb, 0xD0);

	struct SndTable
	{
		XHash name;
		SndTableEntry* entries;
		unsigned int entryCount;
		char unknown14[4];
	}; assert_sizeof(SndTable, 0x18);

	struct EquipmentSfxSound
	{
		const char* name;
		SndBankTransient* unknown8;
		SndBankTransient* unknown10;
	}; assert_sizeof(EquipmentSfxSound, 0x18);

	struct EquipmentSfxRecord18
	{
		char unknown0[0x18];
	};

	struct EquipmentSfxPair
	{
		EquipmentSfxRecord18* unknown0;
		EquipmentSfxRecord18* unknown8;
	}; assert_sizeof(EquipmentSfxPair, 0x10);

	struct EquipmentSfxRecord30
	{
		char unknown0[0x30];
	};

	struct EquipmentSfxRecord930
	{
		char unknown0[0x930];
	}; assert_sizeof(EquipmentSfxRecord930, 0x930);

	struct EquipmentSfxRecord2D0
	{
		char unknown0[0x2D0];
	}; assert_sizeof(EquipmentSfxRecord2D0, 0x2D0);

	struct EquipmentSfxRecordEC40
	{
		char unknown0[0xEC40];
	}; assert_sizeof(EquipmentSfxRecordEC40, 0xEC40);

	struct EquipmentSfxRecord21C0
	{
		char unknown0[0x21C0];
	}; assert_sizeof(EquipmentSfxRecord21C0, 0x21C0);

	struct EquipmentSfxRecordList
	{
		EquipmentSfxRecord18* records;
		unsigned int count;
		char unknownC[4];
	}; assert_sizeof(EquipmentSfxRecordList, 0x10);

	struct EquipmentSfxGroup
	{
		EquipmentSfxPair* pairs;
		EquipmentSfxRecord930* unknown8;
		EquipmentSfxRecord2D0* unknown10;
		EquipmentSfxRecordEC40* unknown18;
		EquipmentSfxRecord21C0* unknown20;
		EquipmentSfxRecordEC40* unknown28;
		EquipmentSfxRecord21C0* unknown30;
		EquipmentSfxRecordEC40* unknown38;
		EquipmentSfxRecord21C0* unknown40;
		EquipmentSfxRecord30* unknown48;
		EquipmentSfxSound* sounds;
		EquipmentSfxRecordList* unknown58;
		unsigned int numSounds;
		unsigned int numUnknown58;
	}; assert_sizeof(EquipmentSfxGroup, 0x68);

	struct EquipmentSfxName
	{
		const char* name;
		char unknown8[8];
	}; assert_sizeof(EquipmentSfxName, 0x10);

	struct EquipmentSfxRecord70
	{
		char unknown0[0x70];
	};

	struct EquipmentSfxIndexed
	{
		EquipmentSfxRecord70* unknown0;
		char unknown8[8];
	}; assert_sizeof(EquipmentSfxIndexed, 0x10);

	struct EquipmentSfx
	{
		XHash name;
		char unknown8[0x1B0];
		EquipmentSfxGroup* groups;
		EquipmentSfxName* names;
		EquipmentSfxRecord18** unknown1C8;
		EquipmentSfxIndexed* unknown1D0[3];
		EquipmentSfxRecord18* unknown1E8;
		EquipmentSfxRecordList unknown1F0[7];
		unsigned int numNames;
		unsigned int numRecords18;
		char unknown268[8];
	}; assert_sizeof(EquipmentSfx, 0x270); assert_offsetof(EquipmentSfx, unknown1F0, 0x1F0); assert_offsetof(EquipmentSfx, numNames, 0x260);

	struct Shock
	{
		XHash name;
		char unknown8[0xB8];
	}; assert_sizeof(Shock, 0xC0);

	struct StorageFileEntry
	{
		char unknown0[8];
		const char* unknown8;
		const char* unknown10;
	}; assert_sizeof(StorageFileEntry, 0x18);

	struct StorageFile
	{
		XHash name;
		const char* unknown8[5];
		char unknown30[4];
		int numDdlConfigs;
		ObjectStoreDDLConfig** ddlConfigs;
		int numUnknown48;
		char unknown44[4];
		StorageFileEntry** unknown48;
		int numUnknown58;
		char unknown54[4];
		StorageFileEntry** unknown58;
		int numUnknown68;
		char unknown64[4];
		std::uint64_t* unknown68;
		char unknown70[0x20];
		const char* unknown90;
		char unknown98[8];
	}; assert_sizeof(StorageFile, 0xA0); assert_offsetof(StorageFile, ddlConfigs, 0x38); assert_offsetof(StorageFile, unknown90, 0x90);

	struct TrackerFootstepFx
	{
		XHash name;
		ParticleSystemDef* unknown8[16];
	}; assert_sizeof(TrackerFootstepFx, 0x88);

	struct PlayerSpawnInfluencer
	{
		XHash name;
		char unknown8[8];
		KeyedCurve curve;
		char unknown20[0x50];
	}; assert_sizeof(PlayerSpawnInfluencer, 0x70);

	struct MapInfoSpawnSettings
	{
		char unknown0[8];
		PlayerSpawnSettings* settings;
	}; assert_sizeof(MapInfoSpawnSettings, 0x10);

	struct MapInfoSpawnSettingsList
	{
		char unknown0[8];
		std::uint64_t count;
		MapInfoSpawnSettings* settings;
	}; assert_sizeof(MapInfoSpawnSettingsList, 0x18);

	struct MapInfo
	{
		XHash name;
		const char* unknown8[6];
		GfxImage* image;
		const char* unknown40;
		const char* unknown48;
		char unknown50[0x50];
		MapInfoSpawnSettingsList spawnSettings;
		std::uint64_t numUnknownC0;
		MapInfoSpawnSettingsList* unknownC0;
		ScriptBundleData data;
	}; assert_sizeof(MapInfo, 0xE8); assert_offsetof(MapInfo, spawnSettings, 0xA0); assert_offsetof(MapInfo, data, 0xC8);

	struct MapTable
	{
		XHash name;
		unsigned int numMaps;
		char unknownC[4];
		MapInfo** maps;
	}; assert_sizeof(MapTable, 0x18);

	struct GameTypeSpawnSettings
	{
		char unknown0[0x10];
		PlayerSpawnSettings* settings;
	}; assert_sizeof(GameTypeSpawnSettings, 0x18);

	struct GameType
	{
		XHash name;
		const char* unknown8;
		const char* unknown10;
		const char* unknown18;
		const char* unknown20;
		FastFileModule* fastFileModule;
		ScriptBundle* scriptBundle;
		const char* unknown38;
		const char* unknown40;
		const char* unknown48;
		const char* unknown50;
		char unknown58[0x10];
		PlayerSpawnSettings* spawnSettings;
		std::uint64_t numUnknown78;
		GameTypeSpawnSettings* unknown78;
		char unknown80[8];
		unsigned char* unknown88;
		int unknown88Size;
		char unknown94[0x34C];
		ScriptBundleData data;
		char unknown400[0x18];
	}; assert_sizeof(GameType, 0x418); assert_offsetof(GameType, spawnSettings, 0x68); assert_offsetof(GameType, unknown88, 0x88); assert_offsetof(GameType, data, 0x3E0);

	struct GameTypeTable
	{
		XHash name;
		unsigned int numGameTypes;
		char unknownC[4];
		GameType** gameTypes;
		unsigned int* unknown18;
	}; assert_sizeof(GameTypeTable, 0x20);

	struct SndMusicSetEntry
	{
		std::uint64_t unknown0;
		char (*unknown8)[0x78];
		char (*unknown10)[0x78];
		char (*unknown18)[0x78];
		std::uint8_t* unknown20;
		char unknown28[0x14];
		unsigned char unknown8Count;
		unsigned char unknown10Count;
		unsigned char unknown18Count;
		char unknown3F[0x21];
	}; assert_sizeof(SndMusicSetEntry, 0x60);

	struct SndMusicSet
	{
		XHash name;
		SndMusicSetEntry* entries;
		unsigned int entryCount;
		unsigned int unknown14;
	}; assert_sizeof(SndMusicSet, 0x18);

	struct SoundSpeakerMap
	{
		XHash name;
		char unknown8[0x788];
	}; assert_sizeof(SoundSpeakerMap, 0x790);

	struct AIShootStylesList
	{
		XHash name;
		ScriptBundle** styles;
		int numStyles;
		char unknown14[4];
	}; assert_sizeof(AIShootStylesList, 0x18);

	struct OperatorList
	{
		XHash name;
		char unknown8[0x10];
		std::uint64_t numOperators;
		Operator** operators;
		ScriptBundleData data;
	}; assert_sizeof(OperatorList, 0x48);

	enum ConversationEntryType : std::uint8_t
	{
		CONVERSATION_ENTRY_SOUND_EVENT = 1,
	};

	struct ConversationEntry
	{
		SoundEvent* soundEvent;
		unsigned int* unknown8;
		char unknown10[0xD];
		ConversationEntryType type;
		unsigned char numUnknown8;
		char unknown1F;
	}; assert_sizeof(ConversationEntry, 0x20); assert_offsetof(ConversationEntry, type, 0x1D);

	struct Conversation
	{
		XHash name;
		unsigned int* unknown8;
		char unknown10[0x10];
		unsigned char numEntries;
		char unknown21;
		unsigned char numUnknown8;
		char unknown23[5];
		ConversationEntry* entries;
		char unknown30[8];
	}; assert_sizeof(Conversation, 0x38); assert_offsetof(Conversation, entries, 0x28);

	struct DismembermentEntry
	{
		char unknown0[0x28];
		ParticleSystemDef* unknown28;
		ParticleSystemDef* unknown30;
	}; assert_sizeof(DismembermentEntry, 0x38);

	struct DismembermentGroup
	{
		DismembermentEntry* entries;
		unsigned int entryCount;
		unsigned int unknownC;
	}; assert_sizeof(DismembermentGroup, 0x10);

	struct Dismemberment
	{
		XHash name;
		DismembermentGroup* groups;
		char (*unknown10)[0x20];
		unsigned int groupCount;
		unsigned int unknown10Count;
		char unknown20[8];
	}; assert_sizeof(Dismemberment, 0x28);

	struct OperatorSkinDismemberment
	{
		DismembermentType* unknown0;
		DismembermentType* unknown8;
	}; assert_sizeof(OperatorSkinDismemberment, 0x10);

	struct OperatorSkin
	{
		ScriptBundleData bundleData;
		XHash name;
		char unknown28[0x50];
		GfxImage* unknown78;
		const char* unknown80;
		XModel* unknown88;
		XModel* unknown90;
		WeatherLayerMask* weatherLayerMask;
		ParticleSystemDef* unknownA0;
		unsigned int numDismemberments;
		char unknownAC[4];
		OperatorSkinDismemberment* dismemberments;
		char unknownB8[0x10];
	}; assert_sizeof(OperatorSkin, 0xC8); assert_offsetof(OperatorSkin, name, 0x20); assert_offsetof(OperatorSkin, dismemberments, 0xB0);

	struct Unknown224EntryRecord
	{
		char unknown0[0x10];
	};

	struct Unknown224Entry
	{
		char unknown0[0x18];
		unsigned char numRecords;
		char unknown19[7];
		Unknown224EntryRecord* records;
	}; assert_sizeof(Unknown224Entry, 0x28);

	struct AIObstacleShape
	{
		vec4_t* points;
		unsigned int pointCount;
		char unknownC[0x1C];
	}; assert_sizeof(AIObstacleShape, 0x28);

	struct AIObstacleData
	{
		AIObstacleShape* shapes;
		unsigned int shapeCount;
		char unknownC[0x4];
	}; assert_sizeof(AIObstacleData, 0x10);

	struct AIObstacle
	{
		XHash name;
		AIObstacleData* data;
	}; assert_sizeof(AIObstacle, 0x10);

	struct CustomDamagePatternEntry
	{
		char unknown0[0x14];
	}; assert_sizeof(CustomDamagePatternEntry, 0x14);

	struct CustomDamagePattern
	{
		XHash name;
		unsigned int entryCount;
		unsigned int unknownC;
		CustomDamagePatternEntry* entries;
	}; assert_sizeof(CustomDamagePattern, 0x18);

	struct WeaponTunablesTable
	{
		unsigned int* values;
		int count;
		char unknownC[0xC];
	}; assert_sizeof(WeaponTunablesTable, 0x18);

	struct WeaponTunablesCurveSet
	{
		Curve* curves[7];
		char unknown38[0x78];
	}; assert_sizeof(WeaponTunablesCurveSet, 0xB0);

	struct WeaponTunablesValueSet
	{
		unsigned int* unknown0;
		unsigned int* unknown8;
		unsigned int* unknown10;
		char unknown18[0x1C];
		unsigned int unknown0Count;
		unsigned int unknown8Count;
		char unknown3C[4];
	}; assert_sizeof(WeaponTunablesValueSet, 0x40); assert_offsetof(WeaponTunablesValueSet, unknown0Count, 0x34);

	struct WeaponTunablesValueSetPair
	{
		std::uint64_t unknown0;
		WeaponTunablesValueSet sets[2];
	}; assert_sizeof(WeaponTunablesValueSetPair, 0x88);

	struct WeaponTunablesRumble
	{
		RumbleGraph* graph;
		Curve* curve;
		scr_string_t unknown10;
		scr_string_t unknown14;
		char unknown18[0x118];
	}; assert_sizeof(WeaponTunablesRumble, 0x130);

	struct WeaponTunablesNamedEntry
	{
		scr_string_t unknown0;
		char unknown4[0x1C];
	}; assert_sizeof(WeaponTunablesNamedEntry, 0x20);

	struct WeaponTunablesCurves90
	{
		char unknown0[0x70];
		Curve* curves[4];
	}; assert_sizeof(WeaponTunablesCurves90, 0x90);

	struct WeaponTunablesRumbleGraphs
	{
		RumbleGraph* unknown0;
		RumbleGraph* unknown8;
		char unknown10[0x88];
		RumbleGraph* unknown98;
		RumbleGraph* unknownA0;
		char unknownA8[0x130];
	}; assert_sizeof(WeaponTunablesRumbleGraphs, 0x1D8);

	struct WeaponTunablesCurves28
	{
		char unknown0[0x10];
		Curve* curves[3];
	}; assert_sizeof(WeaponTunablesCurves28, 0x28);

	struct WeaponTunablesCurves168
	{
		char unknown0[0xA0];
		WeaponTunablesCurves28 sets[5];
	}; assert_sizeof(WeaponTunablesCurves168, 0x168);

	struct WeaponTunables
	{
		XHash name;
		char unknown8[0x18];
		WeaponTunablesTable* table;
		char unknown28[0xC30];
		WeaponTunablesCurveSet curveSets[19];
		WeaponTunablesValueSetPair valueSets[4];
		WeaponTunablesRumble* classRumbles;
		WeaponTunablesRumble** rumbles;
		WeaponTunablesNamedEntry unknown1B98[4][38];
		char unknown2E98[0xC0];
		Curve* unknown2F58;
		Curve* unknown2F60;
		unsigned short* unknown2F68;
		char unknown2F70[0x178];
		WeaponTunablesCurves90 unknown30E8;
		char unknown3178[0x50];
		WeaponTunablesRumbleGraphs unknown31C8;
		char unknown33A0[0x2028];
		WeaponTunablesCurves168 unknown53C8;
		WeaponTunablesCurves90 unknown5530;
		char unknown55C0[0x76C];
		unsigned int unknown2F68Count;
		char unknown5D30[0xA4];
		int rumbleCount;
		char unknown5DD8[0x90];
	}; assert_sizeof(WeaponTunables, 0x5E68); assert_offsetof(WeaponTunables, curveSets, 0xC58); assert_offsetof(WeaponTunables, valueSets, 0x1968); assert_offsetof(WeaponTunables, classRumbles, 0x1B88); assert_offsetof(WeaponTunables, unknown2F58, 0x2F58); assert_offsetof(WeaponTunables, unknown30E8, 0x30E8); assert_offsetof(WeaponTunables, unknown53C8, 0x53C8); assert_offsetof(WeaponTunables, unknown2F68Count, 0x5D2C); assert_offsetof(WeaponTunables, rumbleCount, 0x5DD4);

	struct WeatherTileImages
	{
		char unknown0[0x18];
		GfxImage* unknown18;
		GfxImage* unknown20;
	}; assert_sizeof(WeatherTileImages, 0x28);

	struct WeatherTileData
	{
		char unknown0[2];
		unsigned short imageCount;
		char unknown4[4];
		WeatherTileImages* images;
	}; assert_sizeof(WeatherTileData, 0x10);

	struct WeatherTile
	{
		XHash name;
		char unknown8[8];
		GfxShaderLoadDef loadDef;
		WeatherTileData data;
	}; assert_sizeof(WeatherTile, 0x30);

	struct IndoorExclusionTile
	{
		XHash name;
		char unknown8[0x50];
		unsigned short unknown98Count;
		char unknown5A[0x6];
		DataBlob blob;
		GfxShaderLoadDef loadDef;
		unsigned short* unknown98;
	}; assert_sizeof(IndoorExclusionTile, 0xA0);
	assert_offsetof(IndoorExclusionTile, loadDef, 0x88);

	struct XAnimTree;

	struct XAnimTreeEntry
	{
		char unknown0[0x8];
		XAnimTree* tree;
		char unknown10[0x8];
		XAnimParts* anim;
		char unknown20[0x8];
		XAnimNode* node;
		char unknown30[0x8];
	}; assert_sizeof(XAnimTreeEntry, 0x38);

	struct XAnimTree
	{
		XHash name;
		char unknown8[0x4];
		unsigned int unknown10Count;
		std::uint64_t* unknown10;
		unsigned int entryCount;
		char unknown1C[0x4];
		XAnimTreeEntry* entries;
	}; assert_sizeof(XAnimTree, 0x28);

	struct PBGPostFxBundleNvt
	{
		XHash name;
		char unknown8[0x158];
	}; assert_sizeof(PBGPostFxBundleNvt, 0x160);

	struct CharCollBounds
	{
		XHash name;
		char unknown8[0x78];
	}; assert_sizeof(CharCollBounds, 0x80);

	struct ReactiveAudioPackage
	{
		XHash name;
		ReactiveAudioParams* unknown8[35];
		ReactiveAudioParams* unknown120[35];
	}; assert_sizeof(ReactiveAudioPackage, 0x238);

	struct AmbientSfxPackage
	{
		XHash name;
		char unknown8[8];
	}; assert_sizeof(AmbientSfxPackage, 0x10);

	struct ObjectStoreProject
	{
		XHash name;
		unsigned int numStorageFiles;
		char unknownC[4];
		StorageFile** storageFiles;
	}; assert_sizeof(ObjectStoreProject, 0x18);

	struct ObjectStoreGameModeFile
	{
		StorageFile* storageFile;
		char unknown8[0x10];
	}; assert_sizeof(ObjectStoreGameModeFile, 0x18);

	struct ObjectStoreGameModeEntry
	{
		char unknown0[0x10];
		StorageFile* storageFile;
	}; assert_sizeof(ObjectStoreGameModeEntry, 0x18);

	struct ObjectStoreGameMode
	{
		XHash name;
		ObjectStoreGameModeFile** files;
		unsigned int numEntries;
		char unknown14[4];
		ObjectStoreGameModeEntry** entries;
	}; assert_sizeof(ObjectStoreGameMode, 0x20);

	struct ProceduralBoneLodSettings
	{
		XHash name;
		char unknown8[8];
	}; assert_sizeof(ProceduralBoneLodSettings, 0x10);

	struct SndMasterPreset
	{
		XHash name;
		char unknown8[0x1AA8];
	}; assert_sizeof(SndMasterPreset, 0x1AB0);

	struct MaterialParamsKey
	{
		char unknown0[8];
	};

	struct MaterialParamsCurve
	{
		MaterialParamsKey* keys;
		int numKeys;
		char unknownC[4];
	}; assert_sizeof(MaterialParamsCurve, 0x10);

	struct MaterialFlipbookParams
	{
		XHash name;
		char unknown8[8];
		MaterialParamsCurve* curves;
		unsigned int curveCount;
		char unknown1C[4];
	}; assert_sizeof(MaterialFlipbookParams, 0x20);

	struct MaterialUVDistortionParams
	{
		XHash name;
		MaterialParamsCurve* curves;
		unsigned int curveCount;
		char unknown14[4];
	}; assert_sizeof(MaterialUVDistortionParams, 0x18);

	struct SoundBankPackage;
	struct WorldModelAttachment;

	struct AttachmentBlueprintBoneToggle
	{
		char unknown0[0x8];
		BoneToggleParams* params;
	}; assert_sizeof(AttachmentBlueprintBoneToggle, 0x10);

	struct AttachmentBlueprint
	{
		SoundBankPackage* soundBankPackage;
		SndBankTransient* soundBankTransients[2];
		char unknown18[8];
		ScriptBundleData data;
		XHash name;
		char unknown48[0x20];
		WeaponWearable* wearable;
		char unknown70[0x10];
		XModel* models[3];
		XModel* unknown98[2];
		AttachmentBlueprintBoneToggle* boneToggles;
		ImpactFxTable* impactFxTable;
		WeaponSFXPackage* sfxPackage;
		ScriptBundle* scriptBundle;
		WorldModelAttachment* worldModelAttachment;
		ReticleDef* reticles[2];
		LaserDef* lasers[4];
		PBGPostFxBundleNvt* postFxBundles[2];
		const char* unknown110[4];
		GfxImage* images[6];
		TracerDef* tracer;
		scr_string_t unknown168;
		char unknown16C[0x1D];
		unsigned char boneToggleCount;
		char unknown18A[0x16];
	}; assert_sizeof(AttachmentBlueprint, 0x1A0); assert_offsetof(AttachmentBlueprint, name, 0x40); assert_offsetof(AttachmentBlueprint, reticles, 0xD0); assert_offsetof(AttachmentBlueprint, boneToggleCount, 0x189);

	struct WeaponBlueprint
	{
		XHash name;
		char unknown8[0x30];
		XModel* model;
		WeaponAttachment* attachments[17];
		AttachmentBlueprint* attachmentBlueprints[17];
		GfxImage* images[8];
		const char* unknown190;
		const char* unknown198;
		Camo* camo;
		WeaponAttachment** extraAttachments;
		ScriptBundleData data;
		char unknown1D0[8];
		unsigned int extraAttachmentCount;
		char unknown1DC[0x24];
	}; assert_sizeof(WeaponBlueprint, 0x200); assert_offsetof(WeaponBlueprint, images, 0x150); assert_offsetof(WeaponBlueprint, data, 0x1B0);

	struct ReactiveVfxPackage
	{
		XHash name;
		ReactiveVfxPackage* next;
		ParticleSystemDef* unknown10[36];
		ParticleSystemDef* unknown130[36];
		char unknown250[0x10];
	}; assert_sizeof(ReactiveVfxPackage, 0x260); assert_offsetof(ReactiveVfxPackage, unknown130, 0x130);

	struct ReactiveOperator
	{
		XHash name;
		ReactiveVfxPackage** unknown8;
		ReactiveVfxPackage** unknown10;
		ReactiveAudioPackage** unknown18;
		ReactiveAudioPackage** unknown20;
		FootstepVFX* footstepVfx;
		int numUnknown8;
		int numUnknown10;
		int numUnknown18;
		int numUnknown20;
	}; assert_sizeof(ReactiveOperator, 0x40);

	struct PlayerSpawnSettings
	{
		XHash name;
		char unknown8[0xA0];
	}; assert_sizeof(PlayerSpawnSettings, 0xA8);

	struct WaterBuoyancyEntry
	{
		char unknown0[8];
		const char* unknown8;
		ParticleSystemDef* vfx;
		char unknown18[8];
	}; assert_sizeof(WaterBuoyancyEntry, 0x20);

	struct WaterBuoyancyGroup
	{
		char unknown0[4];
		unsigned int numEntries;
		WaterBuoyancyEntry* entries;
	}; assert_sizeof(WaterBuoyancyGroup, 0x10);

	struct WaterBuoyancy
	{
		XHash name;
		WaterBuoyancyGroup* groups;
		WaterBuoyancyEntry* unknown10;
		WaterBuoyancyEntry* unknown18;
		char unknown20[0x500];
		unsigned int numGroups;
		unsigned int numUnknown10;
		unsigned int numUnknown18;
		char unknown52C[4];
	}; assert_sizeof(WaterBuoyancy, 0x530); assert_offsetof(WaterBuoyancy, numGroups, 0x520);

	struct GenericBlueprintModel
	{
		char unknown0[8];
		XModel* model;
	}; assert_sizeof(GenericBlueprintModel, 0x10);

	struct GenericBlueprintCompositeModel
	{
		char unknown0[8];
		XCompositeModelDef* model;
	}; assert_sizeof(GenericBlueprintCompositeModel, 0x10);

	struct GenericBlueprintVfx
	{
		char unknown0[8];
		ParticleSystemDef* vfx;
	}; assert_sizeof(GenericBlueprintVfx, 0x10);

	struct GenericBlueprint
	{
		XHash name;
		char unknown8[8];
		const char* unknown10;
		GenericBlueprint* parent;
		char unknown20[4];
		unsigned int numModels;
		GenericBlueprintModel* models;
		unsigned int numCompositeModels;
		char unknown34[4];
		GenericBlueprintCompositeModel* compositeModels;
		unsigned int numVfx;
		char unknown44[4];
		GenericBlueprintVfx* vfx;
		char unknown50[8];
		ScriptBundleData data;
	}; assert_sizeof(GenericBlueprint, 0x78);

	struct WorldEventTrigger
	{
		char unknown0[0xC];
	}; assert_sizeof(WorldEventTrigger, 0xC);

	struct WorldEventEvent
	{
		scr_string_t name;
		unsigned short triggerCount;
		char unknown6[2];
		WorldEventTrigger* triggers;
	}; assert_sizeof(WorldEventEvent, 0x10);

	struct WorldEventData
	{
		XHash name;
		std::uint64_t unknown8;
		std::uint64_t* entities;
		WorldEventEvent* events;
		unsigned int eventCount;
		short entityCount;
		char unknown26[2];
	}; assert_sizeof(WorldEventData, 0x28);

	struct SndFilterEntry
	{
		char unknown0[0x20];
	}; assert_sizeof(SndFilterEntry, 0x20);

	struct SndFilter
	{
		XHash name;
		SndFilterEntry* entries;
		unsigned int entryCount;
		char unknown14[4];
	}; assert_sizeof(SndFilter, 0x18);

	struct SndAdsr
	{
		XHash name;
		char unknown8[0x18];
	}; assert_sizeof(SndAdsr, 0x20);

	struct SndReverb
	{
		XHash name;
		XHash preset;
		float unknown10[3];
		bool unknown1C;
		int unknown20[4];
		float unknown30[11];
		bool unknown5C;
	}; assert_sizeof(SndReverb, 0x60);

	struct SndOcclusionEntry
	{
		char unknown0[0x38];
	}; assert_sizeof(SndOcclusionEntry, 0x38);

	struct SndOcclusion
	{
		XHash name;
		SndOcclusionEntry* entries;
		unsigned int entryCount;
		char unknown14[4];
	}; assert_sizeof(SndOcclusion, 0x18);

	struct SndAdsrZoneEntry
	{
		SndAdsr* adsr[6];
		const char* unknown30;
		char unknown38[0x18];
	}; assert_sizeof(SndAdsrZoneEntry, 0x50);

	struct SndAdsrZone
	{
		XHash name;
		SndAdsrZoneEntry* entries;
		unsigned int entryCount;
		char unknown14[4];
	}; assert_sizeof(SndAdsrZone, 0x18);

	struct SndAmbientElement
	{
		XHash name;
		char unknown8[0x20];
	}; assert_sizeof(SndAmbientElement, 0x28);

	struct SndAmbientEntry
	{
		SndAmbientElement* element;
		char unknown8[8];
	}; assert_sizeof(SndAmbientEntry, 0x10);

	struct SndAmbient
	{
		XHash name;
		SndAmbientEntry* entries;
		unsigned int entryCount;
		char unknown14[0x14];
	}; assert_sizeof(SndAmbient, 0x28);

	struct SndOcclusionSetting
	{
		XHash name;
		char unknown8[0x70];
	}; assert_sizeof(SndOcclusionSetting, 0x78);

	struct FootstepSfxEntry
	{
		char unknown0[0x10];
	}; assert_sizeof(FootstepSfxEntry, 0x10);

	struct FootstepSfxSet
	{
		char unknown0[8];
		FootstepSfxEntry* entries[20];
	}; assert_sizeof(FootstepSfxSet, 0xA8);

	struct FootstepSfxOverride
	{
		XHash name;
		FootstepSfxSet* sets[3];
	}; assert_sizeof(FootstepSfxOverride, 0x20);

	struct VisionSet
	{
		XHash name;
		unsigned int dataSize;
		char unknownC[4];
		char* data;
	}; assert_sizeof(VisionSet, 0x18);

	struct SndAcousticsProbe
	{
		float origin[3];
		unsigned int unknownC;
	}; assert_sizeof(SndAcousticsProbe, 0x10);

	struct SndAcousticsEntry
	{
		XHash zone;
		LoadDefSet loadDefs;
		GfxShaderLoadDef loadDef;
		char* data;
		unsigned int dataSize;
		int probeCount;
		SndAcousticsProbe* probes;
		char (*unknown58)[0x10];
		unsigned int unknown58Count;
		char unknown64[0x1C];
		std::uint64_t dataHash;
		unsigned int dataMagic;
		unsigned int unknown8C;
	}; assert_sizeof(SndAcousticsEntry, 0x90); assert_offsetof(SndAcousticsEntry, data, 0x40);

	struct SndAcoustics
	{
		XHash name;
		SndAcousticsEntry* entries;
		SndAcoustics* parent;
		char unknown18[8];
		KeyedCurve curves[4];
		KeyedCurve unknown60[2];
		unsigned int entryCount;
		float unknown84[7];
		unsigned int unknownA0[3];
		float unknownAC[14];
		unsigned char unknownE4[28];
	}; assert_sizeof(SndAcoustics, 0x100); assert_offsetof(SndAcoustics, unknown60, 0x60);

	struct ComWorldUnknown138
	{
		std::uint64_t unknown8Count;
		char* unknown8;
		std::uint64_t unknown18Count;
		unsigned short* unknown18;
	}; assert_sizeof(ComWorldUnknown138, 0x20);

	struct ComLightMovieCurves
	{
		Curve* unknown0;
		char unknown8[8];
		Curve* unknown10;
		char unknown18[8];
		Curve* unknown20;
		char unknown28[0x20];
	}; assert_sizeof(ComLightMovieCurves, 0x48);

	struct ComPrimaryLight
	{
		char* unknown0;
		GfxLightDef* def;
		Gobo* gobo;
		char* unknown18;
		Movie* movie;
		char unknown28[0x10];
		float intensity;
		float unknown3C;
		vec3_t colorLinearSrgb;
		vec3_t dir;
		vec3_t up;
		vec3_t origin;
		float radius;
		float bulbRadius;
		vec3_t bulbLength;
		float unknown84[2];
		float cosHalfFovOuter;
		float cosHalfFovInner;
		float unknown94;
		char guid[0x10];
		unsigned char unknownA8;
		unsigned char unknownA9;
		char unknownAA[0x6];
		float shadowNearPlaneBias;
		float unknownB4[3];
		unsigned int unknownC0;
		float distanceFalloff;
		float cosHalfFovCollimation;
		float fadeStartDistance;
		float fadeLength;
		float unknownD4;
		float unknownD8;
		float unknownDC;
		float unknownE0;
		float unknownE4;
		float unknownE8;
		float unknownEC;
		unsigned int unknownF0;
		unsigned short lightStateIndex;
		unsigned char unknownF6;
		unsigned char type;
		unsigned char canUseShadowMap;
		unsigned char needsDynamicShadows;
		unsigned char shadowPriority;
		unsigned char isVolumetric;
		unsigned char unknownFC[2];
		unsigned char unknownFE;
		unsigned char unknownFF;
		unsigned short unknown100;
		unsigned char unknown102;
		char unknown103[2];
		unsigned char unknown105;
		char unknown106[2];
		ComLightMovieCurves* unknown108;
		std::uint64_t unknown110;
	}; assert_sizeof(ComPrimaryLight, 0x118);

	struct ComWorldData
	{
		char unknown0[0x20];
		GfxShaderLoadDef unknown20;
		LoadDefSet unknown30;
		unsigned int totalPrimaryLightCount;
		unsigned int primaryLightCount;
		ComPrimaryLight* primaryLights;
		ComLightViewFrustum* lightViewFrustums;
		ComLightMeshes lightMeshes;
		ComPrimaryLight* unknownE0;
		unsigned short* primaryLightIndices;
		unsigned int scriptablePrimaryLightCount;
		unsigned int firstScriptablePrimaryLight;
		unsigned int firstScriptableResidentLight;
		unsigned int unknownFC;
		unsigned int* lightTreeBits;
		char unknown108[0x10];
		unsigned int transientTableSize;
		unsigned int unknown11C;
		unsigned short* transientTable;
		char unknown128[8];
		const char* unknown130;
		ComWorldUnknown138 unknown138;
		ComWorldUnknown18 unknown158;
		ComWorldUnknown18 unknown170;
		unsigned int unknown190Count;
		unsigned int unknown18C;
		unsigned short* unknown190;
		unsigned int unknown198;
		unsigned int numUmbraGates;
		const char** umbraGateNames;
		unsigned int umbraGateInitialStates[12];
		unsigned int glassPieceWordCount;
		char unknown1DC[4];
		unsigned int* glassPieceBits;
		unsigned int unknown1E8;
		float unknown1EC;
	}; assert_sizeof(ComWorldData, 0x1F0);

	struct ComWorld
	{
		XHash name;
		ComWorldData* data;
	}; assert_sizeof(ComWorld, 0x10);

	struct WeatherSurfaceTypeMapping
	{
		XHash name;
		char unknown8[0x800];
	}; assert_sizeof(WeatherSurfaceTypeMapping, 0x808);

	struct WeatherWind
	{
		XHash name;
		char unknown8[0x58];
	}; assert_sizeof(WeatherWind, 0x60);

	struct WeatherSettings
	{
		XHash name;
		char unknown8[0x90];
	}; assert_sizeof(WeatherSettings, 0x98);

	struct WeatherDef
	{
		XHash name;
		char unknown8[0x50];
		KeyedCurve curve;
		WeatherWind* wind;
		char unknown70[8];
		ParticleSystemDef* vfx0;
		ParticleSystemDef* vfx1;
		VolumetricHeightmap* heightmap;
		char unknown90[8];
		WeatherSoundThresholds* soundThresholds;
		char unknownA0[8];
		WeatherSettings* settings;
	}; assert_sizeof(WeatherDef, 0xB0); assert_offsetof(WeatherDef, curve, 0x58);

	struct WeatherStateEntry
	{
		scr_string_t name;
		char unknown4[8];
	}; assert_sizeof(WeatherStateEntry, 0xC);

	struct WeatherStateGridBlob
	{
		unsigned char* data;
		unsigned int* unknown8;
		unsigned int dataSize;
		unsigned short numUnknown8;
		char unknown16[2];
	}; assert_sizeof(WeatherStateGridBlob, 0x18);

	struct WeatherStateGrid
	{
		char unknown0[2];
		unsigned short numCells;
		unsigned int numUnknown60;
		unsigned int numUnknown40;
		unsigned int numUnknown48;
		unsigned int unknown78Size;
		char unknown14[4];
		char (*unknown18)[0x10];
		char (*unknown20)[0x28];
		unsigned char* unknown28;
		unsigned int* unknown30;
		char (*unknown38)[0x18];
		char (*unknown40)[0x18];
		std::uint64_t* unknown48;
		unsigned char* unknown50;
		char unknown58[8];
		unsigned int* unknown60;
		unsigned int* unknown68;
		unsigned int* unknown70;
		unsigned char* unknown78;
		char unknown80[8];
		WeatherDef** weathers;
		WeatherStateGridBlob* blob;
		std::uint64_t* unknown98;
		VectorField** vectorFields;
		char (*unknownA8)[0xC];
		char (*unknownB0)[6];
	}; assert_sizeof(WeatherStateGrid, 0xB8);

	struct WeatherStateLayer
	{
		char unknown0[8];
		unsigned char numUnknown10;
		char unknown9[7];
		char (*unknown10)[0x10];
	}; assert_sizeof(WeatherStateLayer, 0x18);

	struct WeatherStateDef
	{
		XHash name;
		unsigned int numUnknown10;
		char unknownC[4];
		std::uint64_t* unknown10;
		unsigned int numEntries;
		char unknown1C[4];
		WeatherStateEntry* entries;
		char unknown28[5];
		unsigned char numUnknown158;
		char unknown2E[0xA];
		float cycleDuration;
		float unknown3C;
		float unknown40;
		char unknown44[4];
		KeyedCurve curve;
		char unknown58[8];
		WeatherStateGrid grid;
		unsigned int numLayers;
		char unknown11C[4];
		WeatherStateLayer* layers;
		WeatherLayer* weatherLayers[6];
		std::uint64_t* unknown158;
		unsigned char* unknown160;
		char unknown168[0xC];
		float unknown174[3];
	}; assert_sizeof(WeatherStateDef, 0x180); assert_offsetof(WeatherStateDef, numUnknown158, 0x2D); assert_offsetof(WeatherStateDef, cycleDuration, 0x38); assert_offsetof(WeatherStateDef, curve, 0x48); assert_offsetof(WeatherStateDef, grid, 0x60); assert_offsetof(WeatherStateDef, unknown158, 0x158);

	struct WeatherDistantSfxPackage;
	struct WeatherImpactSfxTable;

	struct WeatherMapDef
	{
		XHash name;
		unsigned int unknown8;
		unsigned int numStates;
		unsigned int unknown10;
		float unknown14;
		WeatherSurfaceTypeMapping* surfaceTypeMapping;
		WeatherStateDef** states;
		float* unknown28;
		WeatherEnvironmentSfxPackage* environmentSfxPackage;
		WeatherDistantSfxPackage* distantSfxPackage;
		WeatherImpactSfxTable* impactSfxTables[4];
		WeatherSettings* settings;
		float unknown68[6];
		char unknown80[0x18];
		float unknown98[9];
		unsigned char unknownC0Size;
		char unknownBD[3];
		unsigned char* unknownC0;
		unsigned char numLoadDefs;
		char unknownC9[7];
		GfxShaderLoadDef* loadDefs;
	}; assert_sizeof(WeatherMapDef, 0xD8); assert_offsetof(WeatherMapDef, unknownC0Size, 0xBC); assert_offsetof(WeatherMapDef, loadDefs, 0xD0);

	struct XAssetList
	{
		ScriptStringList stringList;
		unsigned int assetCount;
		unsigned int assetReadPos;
		unsigned int* assetBits;
		unsigned int assetBitWordCount;
		unsigned int assetBitCount;
		XAsset* assets;
	}; assert_sizeof(XAssetList, 0x30);
}
