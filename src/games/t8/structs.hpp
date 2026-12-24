#pragma once

namespace zonetool::t8
{
	enum XFileBlock : std::uint8_t
	{
		XFILE_BLOCK_TEMP = 0,
		XFILE_BLOCK_TEMP_PRELOAD = 1,
		XFILE_BLOCK_RUNTIME_VIRTUAL = 2,
		XFILE_BLOCK_RUNTIME_PHYSICAL = 3,
		XFILE_BLOCK_VIRTUAL = 4,
		XFILE_BLOCK_PHYSICAL = 5,
		XFILE_BLOCK_STREAMER = 6,
		XFILE_BLOCK_STREAMER_CPU = 7,
		XFILE_BLOCK_MEMMAPPED = 8,
		MAX_XFILE_COUNT = 9,
	};

	enum XAssetType : std::uint8_t
	{
		ASSET_TYPE_PHYSPRESET = 0,
		ASSET_TYPE_PHYSCONSTRAINTS = 1,
		ASSET_TYPE_DESTRUCTIBLEDEF = 2,
		ASSET_TYPE_XANIM = 3,
		ASSET_TYPE_XMODEL = 4,
		ASSET_TYPE_XMODELMESH = 5,
		ASSET_TYPE_MATERIAL = 6,
		ASSET_TYPE_COMPUTESHADERSET = 7,
		ASSET_TYPE_TECHSET = 8,
		ASSET_TYPE_IMAGE = 9,
		ASSET_TYPE_SOUND = 10,
		ASSET_TYPE_COL_MAP = 11,
		ASSET_TYPE_COM_MAP = 12,
		ASSET_TYPE_GAME_MAP = 13,
		ASSET_TYPE_GFX_MAP = 14,
		ASSET_TYPE_FONTICON = 15,
		ASSET_TYPE_LOCALIZEENTRY = 16,
		ASSET_TYPE_LOCALIZELIST = 17,
		ASSET_TYPE_GESTURE = 18,
		ASSET_TYPE_GESTURETABLE = 19,
		ASSET_TYPE_WEAPON = 20,
		ASSET_TYPE_WEAPONFULL = 21,
		ASSET_TYPE_WEAPONTUNABLES = 22,
		ASSET_TYPE_CGMEDIATABLE = 23,
		ASSET_TYPE_PLAYERSOUNDSTABLE = 24,
		ASSET_TYPE_PLAYERFXTABLE = 25,
		ASSET_TYPE_SHAREDWEAPONSOUNDS = 26,
		ASSET_TYPE_ATTACHMENT = 27,
		ASSET_TYPE_ATTACHMENTUNIQUE = 28,
		ASSET_TYPE_WEAPONCAMO = 29,
		ASSET_TYPE_CUSTOMIZATIONTABLE = 30,
		ASSET_TYPE_CUSTOMIZATIONTABLE_FEIMAGES = 31,
		ASSET_TYPE_SNDDRIVERGLOBALS = 32,
		ASSET_TYPE_FX = 33,
		ASSET_TYPE_TAGFX = 34,
		ASSET_TYPE_KLF = 35,
		ASSET_TYPE_IMPACTSFXTABLE = 36,
		ASSET_TYPE_IMPACTSOUNDSTABLE = 37,
		ASSET_TYPE_AITYPE = 38,
		ASSET_TYPE_CHARACTER = 39,
		ASSET_TYPE_XMODELALIAS = 40,
		ASSET_TYPE_RAWFILE = 41,
		ASSET_TYPE_ANIMTREE = 42,
		ASSET_TYPE_STRINGTABLE = 43,
		ASSET_TYPE_STRUCTUREDTABLE = 44,
		ASSET_TYPE_LEADERBOARDDEF = 45,
		ASSET_TYPE_DDL = 46,
		ASSET_TYPE_GLASSES = 47,
		ASSET_TYPE_SCRIPTPARSETREE = 48,
		ASSET_TYPE_SCRIPTPARSETREEDBG = 49,
		ASSET_TYPE_SCRIPTPARSETREEFORCED = 50,
		ASSET_TYPE_KEYVALUEPAIRS = 51,
		ASSET_TYPE_VEHICLE = 52,
		ASSET_TYPE_TRACER = 53,
		ASSET_TYPE_SURFACEFXTABLE = 54,
		ASSET_TYPE_SURFACESOUNDDEF = 55,
		ASSET_TYPE_FOOTSTEPTABLE = 56,
		ASSET_TYPE_ENTITYFXIMPACTS = 57,
		ASSET_TYPE_ENTITYSOUNDIMPACTS = 58,
		ASSET_TYPE_ZBARRIER = 59,
		ASSET_TYPE_VEHICLEFXDEF = 60,
		ASSET_TYPE_VEHICLESOUNDDEF = 61,
		ASSET_TYPE_TYPEINFO = 62,
		ASSET_TYPE_SCRIPTBUNDLE = 63,
		ASSET_TYPE_SCRIPTBUNDLELIST = 64,
		ASSET_TYPE_RUMBLE = 65,
		ASSET_TYPE_BULLETPENETRATION = 66,
		ASSET_TYPE_LOCDMGTABLE = 67,
		ASSET_TYPE_AIMTABLE = 68,
		ASSET_TYPE_SHOOTTABLE = 69,
		ASSET_TYPE_PLAYERGLOBALTUNABLES = 70,
		ASSET_TYPE_ANIMSELECTORTABLE = 71,
		ASSET_TYPE_ANIMMAPPINGTABLE = 72,
		ASSET_TYPE_ANIMSTATEMACHINE = 73,
		ASSET_TYPE_BEHAVIORTREE = 74,
		ASSET_TYPE_BEHAVIORSTATEMACHINE = 75,
		ASSET_TYPE_TTF = 76,
		ASSET_TYPE_SANIM = 77,
		ASSET_TYPE_LIGHTDESCRIPTION = 78,
		ASSET_TYPE_SHELLSHOCK = 79,
		ASSET_TYPE_STATUSEFFECT = 80,
		ASSET_TYPE_CINEMATIC_CAMERA = 81,
		ASSET_TYPE_CINEMATIC_SEQUENCE = 82,
		ASSET_TYPE_SPECTATE_CAMERA = 83,
		ASSET_TYPE_XCAM = 84,
		ASSET_TYPE_BGCACHE = 85,
		ASSET_TYPE_TEXTURECOMBO = 86,
		ASSET_TYPE_FLAMETABLE = 87,
		ASSET_TYPE_BITFIELD = 88,
		ASSET_TYPE_MAPTABLE = 89,
		ASSET_TYPE_MAPTABLELIST = 90,
		ASSET_TYPE_MAPTABLELOADINGIMAGES = 91,
		ASSET_TYPE_MAPTABLEPREVIEWIMAGES = 92,
		ASSET_TYPE_MAPTABLEENTRYLEVELASSETS = 93,
		ASSET_TYPE_OBJECTIVE = 94,
		ASSET_TYPE_OBJECTIVELIST = 95,
		ASSET_TYPE_NAVMESH = 96,
		ASSET_TYPE_NAVVOLUME = 97,
		ASSET_TYPE_LASER = 98,
		ASSET_TYPE_BEAM = 99,
		ASSET_TYPE_STREAMERHINT = 100,
		ASSET_TYPE_FLOWGRAPH = 101,
		ASSET_TYPE_POSTFXBUNDLE = 102,
		ASSET_TYPE_LUAFILE = 103,
		ASSET_TYPE_LUAFILEDEBUG = 104,
		ASSET_TYPE_RENDEROVERRIDEBUNDLE = 105,
		ASSET_TYPE_STATICLEVELFXLIST = 106,
		ASSET_TYPE_TRIGGERLIST = 107,
		ASSET_TYPE_PLAYERROLETEMPLATE = 108,
		ASSET_TYPE_PLAYERROLECATEGORYTABLE = 109,
		ASSET_TYPE_PLAYERROLECATEGORY = 110,
		ASSET_TYPE_CHARACTERBODYTYPE = 111,
		ASSET_TYPE_PLAYEROUTFIT = 112,
		ASSET_TYPE_GAMETYPETABLE = 113,
		ASSET_TYPE_FEATURE = 114,
		ASSET_TYPE_FEATURETABLE = 115,
		ASSET_TYPE_UNLOCKABLEITEM = 116,
		ASSET_TYPE_UNLOCKABLEITEMTABLE = 117,
		ASSET_TYPE_ENTITYLIST = 118,
		ASSET_TYPE_PLAYLISTS = 119,
		ASSET_TYPE_PLAYLISTGLOBALSETTINGS = 120,
		ASSET_TYPE_PLAYLISTSCHEDULE = 121,
		ASSET_TYPE_MOTIONMATCHINGINPUT = 122,
		ASSET_TYPE_BLACKBOARD = 123,
		ASSET_TYPE_TACTICALQUERY = 124,
		ASSET_TYPE_PLAYERMOVEMENTTUNABLES = 125,
		ASSET_TYPE_HIERARCHICALTASKNETWORK = 126,
		ASSET_TYPE_RAGDOLL = 127,
		ASSET_TYPE_STORAGEFILE = 128,
		ASSET_TYPE_STORAGEFILELIST = 129,
		ASSET_TYPE_CHARMIXER = 130,
		ASSET_TYPE_STOREPRODUCT = 131,
		ASSET_TYPE_STORECATEGORY = 132,
		ASSET_TYPE_STORECATEGORYLIST = 133,
		ASSET_TYPE_RANK = 134,
		ASSET_TYPE_RANKTABLE = 135,
		ASSET_TYPE_PRESTIGE = 136,
		ASSET_TYPE_PRESTIGETABLE = 137,
		ASSET_TYPE_FIRSTPARTYENTITLEMENT = 138,
		ASSET_TYPE_FIRSTPARTYENTITLEMENTLIST = 139,
		ASSET_TYPE_ENTITLEMENT = 140,
		ASSET_TYPE_ENTITLEMENTLIST = 141,
		ASSET_TYPE_SKU = 142,
		ASSET_TYPE_LABELSTORE = 143,
		ASSET_TYPE_LABELSTORELIST = 144,
		ASSET_TYPE_CPU_OCCLUSION_DATA = 145,
		ASSET_TYPE_LIGHTING = 146,
		ASSET_TYPE_STREAMERWORLD = 147,
		ASSET_TYPE_TALENT = 148,
		ASSET_TYPE_PLAYERTALENTTEMPLATE = 149,
		ASSET_TYPE_PLAYERANIMATION = 150,
		ASSET_TYPE_UNUSED = 151,
		ASSET_TYPE_TERRAINGFX = 152,
		ASSET_TYPE_HIGHLIGHTREELINFODEFINES = 153,
		ASSET_TYPE_HIGHLIGHTREELPROFILEWEIGHTING = 154,
		ASSET_TYPE_HIGHLIGHTREELSTARLEVELS = 155,
		ASSET_TYPE_DLOGEVENT = 156,
		ASSET_TYPE_RAWSTRING = 157,
		ASSET_TYPE_BALLISTICDESC = 158,
		ASSET_TYPE_STREAMKEY = 159,
		ASSET_TYPE_RENDERTARGETS = 160,
		ASSET_TYPE_DRAWNODES = 161,
		ASSET_TYPE_GROUPLODMODEL = 162,
		ASSET_TYPE_FXLIBRARYVOLUME = 163,
		ASSET_TYPE_ARENASEASONS = 164,
		ASSET_TYPE_SPRAYORGESTUREITEM = 165,
		ASSET_TYPE_SPRAYORGESTURELIST = 166,
		ASSET_TYPE_HWPLATFORM = 167,
		ASSET_TYPE_COUNT = 168,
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
		std::int32_t assetCount;
		XAsset* assets;
	};

	assert_sizeof(XAsset, 0x10);
	assert_sizeof(XAssetList, 0x20);

	struct XHash
	{
		std::uint64_t value;
		std::uint64_t string;
	};

	assert_sizeof(XHash, 0x10);

	using scr_string_t = std::uint32_t;

	struct FxEffectDef;
	struct DestructiblePiece;
	struct LightDescription;
	struct XModelCollision;
	struct Ragdoll;
	struct Material;
	struct FxImpactTable;
	struct GfxWorldLighting;
	struct ImpactSoundsTable;
	struct MaterialTechniqueSet;
	struct PhysConstraints;
	struct StreamerWorld;
	struct SurfaceFxTable;
	struct EntityFxImpacts;
	struct XModel;
	struct XModelMesh;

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

	struct LocalizeEntry
	{
		const char* value;
		XHash name;
	};

	struct RawString
	{
		XHash name;
		const char* string;
	};

	struct StringTableCell
	{
		char* string;
		std::uint64_t hashString;
		char __pad0[0x4];
		std::uint8_t type;
		char __pad1[0x3];
	};

	struct StringTable
	{
		XHash name;
		std::int32_t columnCount;
		std::int32_t rowCount;
		char __pad0[0x4];
		std::int32_t hashCount;
		std::uint64_t unknown20;
		StringTableCell* values;
		std::int16_t* cellOrder;
		XHash* hashes;
	};

	struct StructuredTableCell
	{
		char* string;
		std::int32_t type;
		char __pad0[0x4];
	};

	struct StructuredTableProperty
	{
		char* name;
		char __pad0[0x8];
	};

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

	struct KeyValuePair
	{
		std::uint64_t key;
		const char* value;
	};

	struct KeyValuePairs
	{
		XHash name;
		std::int32_t numVariables;
		char __pad0[0x4];
		KeyValuePair* keyValuePairs;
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

	struct ScriptBundleKeyValue
	{
		char unknown0[0x30];
	};

	struct ScriptBundleObject;

	struct ScriptBundleObjectList
	{
		scr_string_t name;
		char __pad0[0x4];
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
		XHash type;
		ScriptBundleObject object;
	};

	struct SurfaceSoundDef
	{
		XHash name;
		XHash sounds[40];
	};

	struct EntitySoundImpacts
	{
		XHash name;
		XHash sounds[72];
	};

	struct ImpactSoundsTable
	{
		XHash name;
		SurfaceSoundDef* surfaceSoundDef;
		EntitySoundImpacts* entitySoundImpacts[4];
	};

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

	struct PhysConstraintRecord
	{
		scr_string_t name;
		char __pad0[0x14];
		std::uint64_t valueCount;
		std::uint64_t* values;
	};

	struct Ragdoll
	{
		XHash name;
		char unknown10[0xB88];
		ImpactSoundsTable* impactSoundsTable;
		char unknownBA0[0x18];
	};

	assert_sizeof(Ragdoll, 0xBB8);

	struct PhysConstraintDef
	{
		char unknown0[0xA8];
		Material* material;
		char unknownB0[0x38];
		PhysConstraintRecord records[6];
	};

	assert_sizeof(PhysConstraintDef, 0x1D8);

	struct PhysConstraintBodyInfo
	{
		char unknown0[0x140];
	};

	struct PhysConstraints
	{
		XHash name;
		std::uint32_t constraintCount;
		char unknown14[0x4];
		Ragdoll* ragdoll;
		PhysConstraintBodyInfo* bodyInfo;
		PhysConstraintDef* constraints;
	};

	assert_sizeof(PhysConstraints, 0x30);

	struct StreamerIndexTable
	{
		XHash type;
		std::uint64_t indexCount;
		std::uint32_t* indices;
	};

	struct StreamerRecord
	{
		std::uint64_t name;
		char __pad0[0x2C];
		std::uint32_t unknown34;
	};

	struct StreamerGroupRecord
	{
		char unknown0[0x18];
		std::uint64_t valueCount;
		std::uint32_t* values;
	};

	assert_sizeof(StreamerGroupRecord, 0x28);

	struct StreamerGroup
	{
		char unknown0[0x10];
		std::uint64_t recordCount;
		StreamerGroupRecord* records;
	};

	assert_sizeof(StreamerGroup, 0x20);

	struct StreamerValueList
	{
		char unknown0[0x10];
		std::uint64_t valueCount;
		std::uint64_t* values;
	};

	assert_sizeof(StreamerValueList, 0x20);

	struct StreamerWorld
	{
		XHash name;
		char unknown10[0x8];
		StreamerIndexTable tables[4];
		std::uint64_t triplesCount;
		float (*triples)[3];
		std::uint64_t groupCount;
		StreamerGroup* groups;
		std::uint64_t valueListCount;
		StreamerValueList* valueLists;
		std::uint64_t recordCount;
		StreamerRecord* records;
		std::uint64_t values1Count;
		std::uint32_t* values1;
		std::uint64_t values2Count;
		std::uint32_t* values2;
		char unknownF8[0x8];
	};

	assert_sizeof(StreamerWorld, 0x100);

	static_assert(sizeof(PhysConstraintDef) == 0x1D8);
	static_assert(sizeof(StreamerRecord) == 0x38);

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
		char unknown230[0x30];
		PhysConstraints* physConstraints;
		char unknown268[0x8];
		XHash damageSound;
		FxEffectDef* burnEffect;
		XHash burnSound;
		char unknown298[0x38];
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
		XHash effect;
		char __pad0[0x4];
		std::uint32_t boneName;
		char __pad1[0x8];
		float time;
		char __pad2[0x4];
	};

	struct XAnimRecord24
	{
		char __pad0[0x18];
	};

	struct StreamKey;

	struct XAnim
	{
		void* unknown0;
		scr_string_t* boneNames;
		void* unknown10;
		XAnimDeltaPart* deltaPart;
		XAnimRecord32* records1;
		std::uint32_t* values2;
		XAnimRecord24* records3;
		XAnimNotify* notifies;
		XAnimNotify* records5;
		XAnimNotify* records6;
		void* unknown50;
		std::uint8_t* dataByte;
		std::uint8_t* dataByte2;
		std::uint8_t* dataByte3;
		XHash name;
		std::uint32_t* dataInt;
		std::uint32_t* dataInt2;
		std::uint16_t* dataShort;
		std::uint16_t* dataShort2;
		std::uint8_t* indices;
		char unknownA8[0x8];
		StreamKey* streamKeys[2];
		float framerate;
		float frequency;
		char unknownC8[0x8];
		std::uint32_t indexCount;
		std::uint32_t records1Count;
		std::uint32_t values2Count;
		std::uint32_t dataShort2Count;
		char unknownE0[0x4];
		std::uint32_t dataByteCount;
		std::uint32_t dataIntCount;
		std::uint32_t dataShortCount;
		std::uint32_t dataByte2Count;
		std::uint32_t dataByte3Count;
		std::uint32_t dataInt2Count;
		std::uint16_t boneCounts[9];
		std::uint16_t boneNameCount;
		std::uint16_t notifyCount;
		std::uint16_t unknown112;
		std::uint16_t numframes;
		char unknown116[0xE];
		std::uint8_t records3Count;
		std::uint8_t records5Count;
		std::uint8_t records6Count;
		char unknown127[0x9];
	};

	assert_sizeof(XAnim, 0x130);

	enum XSurfaceFlags : std::uint32_t
	{
		XSURFACE_FLAG_STREAMED = 0x1,
		XSURFACE_FLAG_RIGID = 0x8,
	};

	struct XSurfaceBoneRef
	{
		scr_string_t name;
		std::uint32_t value;
	};

	struct XSurface
	{
		std::uint32_t flags;
		std::uint32_t vertCount;
		std::uint32_t skinVertCount;
		std::uint32_t indexCount;
		char unknown10[0x10];
		std::uint8_t* meshData;
		std::uint32_t meshDataSize;
		std::uint32_t positionOffset;
		std::uint32_t vertexOffset;
		char unknown34[0x4];
		std::uint32_t weightsOffset;
		char unknown3C[0x1A4];
		std::uint32_t boneCount;
		char unknown1E4[0x4];
		scr_string_t* boneNames;
		XSurfaceBoneRef* boneRefs;
		std::uint64_t unknown1F8;
	};

	struct XModelExtents
	{
		char unknown0[0x30];
	};

	struct XRigidVertList
	{
		std::uint16_t boneOffset;
		std::uint16_t vertCount;
		std::uint16_t triOffset;
		std::uint16_t triCount;
	};

	struct XModelMeshEntry
	{
		std::uint16_t flags;
		std::uint8_t vertListCount;
		std::uint8_t unknown3;
		std::uint16_t vertCount;
		std::uint16_t triCount;
		std::uint32_t vertexStart;
		std::uint32_t indexStart;
		XSurface* surface;
		XRigidVertList* vertLists;
		void* unknown20;
		XModelExtents* extents;
	};

	struct XModelMesh
	{
		XHash name;
		XModelMeshEntry* entries;
		XSurface* surface;
		XModelExtents* extents;
		std::uint64_t streamKey;
		char unknown30[0x1C];
		std::uint16_t entryCount;
		char unknown4E[0xA];
	};

	static_assert(sizeof(XSurface) == 0x200);
	static_assert(sizeof(XModelMeshEntry) == 0x30);
	static_assert(sizeof(XModelMesh) == 0x58);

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
		XHash nameHash;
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
		float angles[3];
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

	struct EntityList
	{
		XHash name;
		std::uint64_t groupCount;
		TriggerGroup* groups;
	};

	enum StreamKeyLocation : std::uint8_t
	{
		STREAM_KEY_LOCATION_STREAMER = 0,
		STREAM_KEY_LOCATION_STREAMER_CPU = 1,
		STREAM_KEY_LOCATION_MASK = 3,
	};

	struct XPakEntryInfo
	{
		char unknown0[0x20];
	};

	struct StreamKey
	{
		XHash name;
		XPakEntryInfo pakEntry;
		std::uint8_t* data;
		std::uint64_t unknown38;
		std::uint32_t size;
		std::uint16_t unknown44;
		std::uint8_t unknown46;
		std::uint8_t flags;
	};

	struct CpuOcclusionEntry
	{
		float mins[3];
		bool unknownC;
		float maxs[3];
		scr_string_t name;
		std::uint64_t vertexCount;
		float (*vertices)[3];
		std::uint64_t indexCount;
		std::uint32_t* indices;
		std::uint64_t planeCount;
		float (*planes)[4];
	};

	struct CpuOcclusionData
	{
		XHash name;
		std::int32_t entryCount;
		char __pad0[0x4];
		CpuOcclusionEntry* entries;
		std::uint64_t unknown28Count;
		void* unknown28;
		std::uint64_t unknown38Count;
		void* unknown38;
		std::uint64_t nameCount;
		scr_string_t* names;
		float (*runtimeData1)[4];
		float* runtimeData2;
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

	struct GfxImageFallback
	{
		std::uint8_t* pixels;
		std::uint16_t pixelSize;
		std::uint16_t width;
		std::uint16_t height;
		std::uint16_t unknownE;
		std::uint32_t format;
		std::uint64_t unknown18;
	};

	struct GfxImageStreamPart
	{
		std::uint64_t key;
		char unknown8[0x18];
		std::uint32_t packedEnd;
		std::uint16_t width;
		std::uint16_t height;
	};

	struct GfxImage
	{
		GfxImageFallback* fallback;
		void* adapter;
		void* unknown10;
		std::uint8_t* pixels;
		XHash name;
		GfxImageStreamPart* streamParts;
		char unknown38[0x20];
		std::uint32_t flags;
		std::uint32_t unknown5C;
		std::uint32_t pixelSize;
		std::uint32_t format;
		std::uint16_t width;
		std::uint16_t height;
		std::uint16_t depth;
		char unknown6E[0x9];
		std::uint8_t alignment;
		std::uint8_t unknown78;
		GfxImageMapType mapType;
		std::uint8_t levelCount;
		std::uint8_t awaitStream;
		std::uint8_t streaming;
		std::uint8_t streamPartCount;
		char unknown7E[0xA];
	};

	struct MaterialShaderProgram
	{
		XHash name;
		std::uint64_t unknown10;
		std::uint8_t* bytecode;
		std::uint32_t bytecodeSize;
	};

	struct MaterialShaderSetLayout
	{
		char unknown0[0x78];
	};

	struct MaterialShaderSetInfo
	{
		char unknown0[0xB0];
	};

	struct MaterialShaderSet
	{
		MaterialShaderSetLayout* layout;
		MaterialShaderSetInfo* info;
		MaterialShaderProgram* programs[6];
	};

	struct MaterialShaderArgument
	{
		std::uint32_t type;
		std::uint32_t size;
		std::uint32_t value;
	};

	struct MaterialDrawMethod
	{
		std::uint8_t unknown0;
		std::uint8_t argCounts[2];
		std::uint8_t unknown3;
		std::uint32_t methodType;
		std::uint32_t primitiveType;
		std::uint32_t indexCount;
		std::uint64_t unknown10;
		MaterialShaderArgument* args;
		std::uint64_t* values;
		MaterialShaderSet* shaderSet;
		std::uint64_t unknown30;
	};

	struct MaterialTechnique
	{
		XHash name;
		MaterialDrawMethod drawMethods[4];
		std::uint32_t unknownF0;
		std::uint16_t unknownF4;
		std::uint8_t hashCount;
		std::uint64_t* hashes;
	};

	struct MaterialTechniqueSet
	{
		XHash name;
		XHash unknown10;
		std::uint64_t unknown20;
		MaterialTechnique* techniques[16];
	};

	struct MaterialTextureDef
	{
		GfxImage* image;
		std::uint32_t nameHash;
		float uvScale[2];
		std::uint8_t texSizeShift[2];
		std::uint16_t uvOffset[3];
		std::uint16_t usage;
		std::uint8_t isMatureContent;
	};

	struct MaterialDataEntry
	{
		std::uint32_t offset;
		std::uint32_t size;
		char unknown8[0x38];
	};

	struct MaterialDataEntries
	{
		MaterialDataEntry* entries[8];
	};

	struct MaterialPhysicalData
	{
		char unknown0[0x30];
		MaterialDataEntries* entrySets[12];
		std::uint64_t dataSize;
		std::uint8_t* data;
	};

	struct Material
	{
		XHash name;
		char unknown10[0x20];
		MaterialTechniqueSet* techniqueSet;
		MaterialTextureDef* textureTable;
		std::uint64_t* samplerTable;
		char unknown48[0x48];
		MaterialPhysicalData physicalData;
		std::uint8_t textureCount;
		std::uint8_t samplerCount;
		char unknown132[0x6];
	};

	struct XModelMeshMaterials
	{
		std::uint16_t materialCount;
		Material** materials;
		float* himipInvSqRadii;
	};

	struct XSubmodel
	{
		XModel* model;
		scr_string_t boneName;
		float trans[3];
		float rot[3];
	};

	struct XModelCollisionPlane
	{
		char unknown0[0x14];
	};

	struct XModelCollisionGeometry
	{
		XModelCollisionPlane* planes;
		float (*vertices)[3];
		char unknown10[0x28];
		std::uint16_t vertexCount;
		std::uint8_t planeCount;
		char unknown3B[0x5];
	};

	assert_sizeof(XModelCollisionGeometry, 0x40);

	struct XModelCollisionEntry
	{
		XModelCollisionGeometry* geometry;
		std::uint8_t (*transform)[0x40];
	};

	assert_sizeof(XModelCollisionEntry, 0x10);

	struct HavokBlobPointer
	{
		std::uint8_t* data;
		std::uint32_t size;
		char unknownC[0x4];
	};

	assert_sizeof(HavokBlobPointer, 0x10);

	struct XModelCollisionList
	{
		std::uint32_t entryCount;
		char unknown4[0x4];
		XModelCollisionEntry* entries;
		HavokBlobPointer* blob;
	};

	assert_sizeof(XModelCollisionList, 0x18);

	struct XModelCollision
	{
		XModelCollisionList* list;
		char unknown8[0x8];
		std::uint32_t boneCount;
		char unknown14[0x4];
		std::uint64_t* bones;
	};

	assert_sizeof(XModelCollision, 0x20);

	struct XModelCollisionSurface
	{
		std::uint8_t (*triangles)[0x30];
		HavokBlobPointer* blob;
		std::uint32_t triangleCount;
		char unknown14[0x24];
	};

	assert_sizeof(XModelCollisionSurface, 0x38);

	struct XModel
	{
		XHash name;
		scr_string_t* boneNames;
		std::uint64_t* extraBones;
		std::uint8_t* parentList;
		std::int16_t (*quats)[4];
		float (*trans)[4];
		std::uint8_t* partClassification;
		float (*baseMat)[8];
		std::uint8_t (*boneInfo)[0x2C];
		XModelCollisionSurface* collisionSurfaces;
		PhysPreset* physPreset;
		XModelCollision* collisions;
		PhysConstraints* physConstraints;
		XSubmodel* submodels;
		XModelMesh* meshes[8];
		XModelMeshMaterials* meshMaterials;
		std::uint8_t (*extents)[0x30];
		std::uint32_t lodCount;
		char unknownCC[0x74];
		std::uint32_t collisionSurfaceCount;
		std::uint16_t cosmeticBoneCount;
		char unknown146[0x4];
		std::uint8_t submodelCount;
		std::uint8_t boneCount;
		std::uint8_t rootBoneCount;
		std::uint8_t collisionCount;
		char unknown14E[0x2];
	};

	assert_sizeof(XModel, 0x150);

	struct GroupLodModel
	{
		XHash name;
		XModel* model;
		std::uint64_t meshCount;
		XModelMesh** meshes;
		char __pad0[0x8];
	};

	struct ComLightTriggerData
	{
		std::int32_t delayOn;
		std::int32_t delayOff;
		std::int32_t fadeIn;
		std::int32_t fadeOut;
		std::uint16_t primaryLightIndex;
		bool reversed;
	};

	struct ComLightExploder
	{
		XHash name;
		std::int32_t triggerCount;
		ComLightTriggerData* triggerData;
	};

	struct ComProbeTriggerData
	{
		std::int32_t probeId;
		std::int32_t volumeId;
		std::int32_t delayOn;
		std::int32_t delayOff;
		std::int32_t fadeIn;
		std::int32_t fadeOut;
		bool reversed;
	};

	struct ComProbeExploder
	{
		XHash name;
		std::int32_t triggerCount;
		ComProbeTriggerData* triggerData;
	};

	struct ComPrimaryLight
	{
		float projection[16];
		std::uint8_t type;
		char unknown41[0x7];
		float origin[3];
		float dir[3];
		float widthAxis[3];
		float heightAxis[3];
		float boxAxes[3][3];
		float boxCenter[3];
		float color[3];
		char unknownB4[0x8];
		float cosHalfFovOuter;
		float feather;
		float reflectorEfficiency;
		float radius;
		float fade;
		char unknownD0[0x188];
	};

	assert_sizeof(ComPrimaryLight, 0x258);

	struct ComWorld
	{
		XHash name;
		bool isInUse;
		std::uint32_t primaryLightCount;
		ComPrimaryLight* primaryLights;
		std::uint32_t lightExploderCount;
		ComLightExploder* lightExploders;
		std::uint32_t sunVolumeCount;
		std::uint32_t* sunVolumeProbeCounts;
		std::uint32_t probeCount;
		std::uint32_t* probeGuids;
		std::uint32_t probeExploderCount;
		ComProbeExploder* probeExploders;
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

	struct GfxVisArray
	{
		std::uint32_t visDataCount;
		std::uint8_t* visData;
	};

	struct GfxVolumeDecal
	{
		std::uint64_t id;
		bool hidden;
		float localToWorld[4][3];
		float worldToLocal[4][3];
		float halfExtents[3];
		float edgeFeather[3];
		float revealTextureUv[4];
		float uvBaseAndScale[4];
		float unknownA8[4];
		Material* material;
		Material* forwardMaterial;
		std::uint32_t unknownC8;
		std::uint32_t targetName;
		std::uint64_t unknownD0;
	};

	struct GfxStaticModelDrawInst
	{
		XModel* model;
		char unknown8[0x1C];
		scr_string_t name;
		char unknown28[0x10];
	};

	struct GfxWorldDpvsStatic
	{
		std::uint32_t smodelUpdateFrame;
		std::uint32_t smodelCount;
		char unknown8[0x38];
		GfxVisArray smodelVisData[4];
		GfxVisArray surfaceVisData[4];
		GfxVisArray volumeDecalVisData[4];
		char unknown100[0x148];
		GfxStaticModelDrawInst* smodelDrawInsts;
		char unknown250[0x80];
		std::uint64_t groupLodModelCount;
		GroupLodModel** groupLodModels;
	};

	struct GfxWorldDraw
	{
		std::uint32_t bulbIesProfileCount;
		GfxImage* bulbIesProfileImage;
		std::int32_t cookieCount;
		GfxImage* cookieArray;
		char unknown20[0x58];
		std::uint32_t indexCount;
		std::uint16_t* indices;
		char unknown88[0x20];
	};

	struct GfxWorld
	{
		XHash name;
		const char* baseName;
		std::int32_t surfaceCount;
		char unknown20[0xB8];
		GfxWorldDraw draw;
		std::int32_t modelCount;
		void* models;
		float mins[3];
		float maxs[3];
		std::uint32_t checksum;
		std::int32_t materialMemoryCount;
		std::uint64_t unknown1B0;
		GfxWorldDpvsStatic dpvs;
		char unknown498[0xA8];
		Material* lutMaterial;
		Material* lutMaterialAlt;
		GfxImage* unknown550[4];
		char unknown570[0x20];
		std::uint32_t volumeDecalCount;
		GfxVolumeDecal* volumeDecals;
		std::uint64_t* unknown5A0;
		GfxImage* volumeDecalRevealTexture;
		char unknown5B0[0x1248];
		GfxWorldLighting* lighting;
		StreamerWorld* streamerWorld;
		char unknown1808[0x258];
		GfxImage* unknown1A60[10];
	};

	struct SndIndexEntry
	{
		std::uint16_t value;
		std::uint16_t next;
	};

	struct SndAlias
	{
		char unknown0[0x1C0];
	};

	struct SndAliasList
	{
		XHash name;
		SndAlias* aliases;
		std::int32_t count;
		std::int32_t sequence;
		float cullDistance;
		bool spatial;
	};

	struct SndReverb
	{
		char name[0x40];
		XHash id;
		float values[28];
	};

	struct SndDuck
	{
		char name[0x40];
		XHash id;
		float fadeIn;
		float fadeOut;
		float startDelay;
		float distance;
		float length;
		XHash fadeInCurve;
		XHash fadeOutCurve;
		float* attenuation;
		float* filter;
		float* unknown98;
		bool updateWhilePaused;
		bool trackAmplitude;
		bool disableInSplitscreen;
		float aliasAttenuation;
		float aliasLpf;
		XHash duckAlias;
	};

	struct SndAmbient
	{
		char unknown0[0x238];
	};

	struct SndDialogScriptIdLookup
	{
		XHash scriptId;
		XHash aliasId;
	};

	struct SndMusicAsset
	{
		char name[0x40];
		XHash aliasId;
		bool looping;
		bool completeLoop;
		bool removeAfterPlay;
		bool playAsFirstRandom;
		bool startSync;
		bool stopSync;
		bool completeOnStop;
		std::uint32_t loopStartOffset;
		std::uint32_t bpm;
		char unknown60[0x28];
	};

	struct SndMusicState
	{
		char name[0x40];
		XHash id;
		SndMusicAsset intro;
		SndMusicAsset exit;
		std::uint32_t loopCount;
		SndMusicAsset* loops;
		std::int32_t order;
		char unknown174[0xC];
	};

	struct SndMusicSet
	{
		char name[0x40];
		XHash id;
		std::uint32_t stateCount;
		SndMusicState* states;
	};

	struct SndBankStreamKeys
	{
		StreamKey* streamKey;
		std::uint8_t* data;
		std::uint32_t dataSize;
		StreamKey* fileKey;
		std::uint8_t* fileData;
		std::uint32_t fileDataSize;
	};

	struct SndBank
	{
		const char* name;
		XHash nameHash;
		const char* zone;
		const char* gameLanguage;
		const char* soundLanguage;
		std::uint32_t aliasCount;
		SndAliasList* aliases;
		SndIndexEntry* aliasIndex;
		std::uint32_t reverbCount;
		SndReverb* reverbs;
		std::uint32_t duckCount;
		SndDuck* ducks;
		std::uint32_t ambientCount;
		SndAmbient* ambients;
		std::uint32_t scriptIdLookupCount;
		SndDialogScriptIdLookup* scriptIdLookups;
		std::uint32_t unknown90Count;
		void* unknown98;
		std::uint32_t unknownA0Count;
		void* unknownA8;
		std::uint32_t musicSetCount;
		SndMusicSet* musicSets;
		std::uint32_t unknownC0Count;
		void* unknownC8;
		SndBankStreamKeys streamKeys[2];
		bool patchZone;
	};

	assert_sizeof(SndReverb, 0xC0);
	assert_sizeof(SndMusicAsset, 0x88);
	assert_sizeof(SndMusicState, 0x180);
	assert_sizeof(SndMusicSet, 0x60);
	assert_sizeof(KeyValuePair, 0x10);
	assert_sizeof(StringTableCell, 0x18);
	assert_sizeof(ScriptBundleKeyValue, 0x30);
	assert_sizeof(ScriptBundleObjectList, 0x18);
	assert_sizeof(TriggerEntry, 0x20);
	assert_sizeof(TriggerGroup, 0x30);
	assert_sizeof(DestructibleStage, 0x50);
	assert_sizeof(DestructiblePiece, 0x2D0);
	assert_sizeof(CpuOcclusionEntry, 0x50);
	assert_sizeof(GfxImageFallback, 0x20);
	assert_sizeof(GfxImageStreamPart, 0x28);
	assert_sizeof(MaterialShaderProgram, 0x28);
	assert_sizeof(MaterialShaderSet, 0x40);
	assert_sizeof(MaterialShaderArgument, 0xC);
	assert_sizeof(MaterialDrawMethod, 0x38);
	assert_sizeof(MaterialTechnique, 0x100);
	assert_sizeof(MaterialTextureDef, 0x20);
	assert_sizeof(MaterialPhysicalData, 0xA0);
	assert_sizeof(XModelMeshMaterials, 0x18);
	assert_sizeof(XSubmodel, 0x28);
	assert_sizeof(ComLightTriggerData, 0x14);
	assert_sizeof(ComProbeTriggerData, 0x1C);
	assert_sizeof(GfxVolumeDecal, 0xD8);
	assert_sizeof(GfxStaticModelDrawInst, 0x38);
	assert_sizeof(GfxWorldDpvsStatic, 0x2E0);
	assert_sizeof(GfxWorldDraw, 0xA8);
	assert_sizeof(SndAliasList, 0x28);
	assert_sizeof(SndDuck, 0xC0);
	assert_sizeof(SndAmbient, 0x238);
	assert_sizeof(SndBankStreamKeys, 0x30);

	struct cplane_s
	{
		float normal[3];
		float dist;
		std::uint8_t type;
		std::uint8_t signbits;
		std::uint8_t pad[2];
	};

	struct cbrushside_t
	{
		cplane_s* plane;
		std::uint32_t cflags;
		std::int32_t sflags;
	};

	struct ClipMaterial
	{
		const char* name;
		std::int32_t surfaceFlags;
		std::uint32_t contentFlags;
	};

	struct cLeafBrushNodeChildren_t
	{
		float dist;
		float range;
		std::uint16_t childOffset[2];
	};

	struct cLeafBrushNodeLeaf_t
	{
		std::uint16_t* brushes;
	};

	union cLeafBrushNodeData_t
	{
		cLeafBrushNodeLeaf_t leaf;
		cLeafBrushNodeChildren_t children;
	};

	struct cLeafBrushNode_s
	{
		std::uint8_t axis;
		std::int16_t leafBrushCount;
		std::uint32_t contents;
		cLeafBrushNodeData_t data;
	};

	struct cbrush_t
	{
		float mins[3];
		std::uint32_t contents;
		float maxs[3];
		std::uint32_t numsides;
		cbrushside_t* sides;
		std::uint32_t axial_cflags[2][3];
		std::int32_t axial_sflags[2][3];
		std::uint32_t numverts;
		float (*verts)[3];
		char __pad0[0x8];
	};

	struct Bounds
	{
		float midPoint[3];
		float halfSize[3];
	};

	struct ClipInfo
	{
		std::int32_t planeCount;
		cplane_s* planes;
		std::uint32_t numMaterials;
		ClipMaterial* materials;
		std::uint32_t numBrushSides;
		cbrushside_t* brushsides;
		std::uint32_t leafbrushNodesCount;
		cLeafBrushNode_s* leafbrushNodes;
		std::uint32_t numLeafBrushes;
		std::uint16_t* leafbrushes;
		std::uint32_t numBrushVerts;
		float (*brushVerts)[3];
		std::uint32_t nuinds;
		std::uint32_t* uinds;
		std::uint16_t numBrushes;
		cbrush_t* brushes;
		Bounds* brushBounds;
		std::uint32_t* brushContents;
	};

	union CollisionAabbTreeIndex
	{
		std::int32_t firstChildIndex;
		std::int32_t partitionIndex;
	};

	struct CollisionAabbTree
	{
		float origin[3];
		std::uint16_t materialIndex;
		std::uint16_t childCount;
		float halfSize[3];
		CollisionAabbTreeIndex u;
	};

	struct CollisionPartition
	{
		std::uint8_t triCount;
		std::int32_t firstTri;
		std::int32_t nuinds;
		std::int32_t fuind;
	};

	struct DObjAnimMat
	{
		float quat[4];
		float trans[3];
		float transWeight;
	};

	struct cLeaf_s
	{
		std::uint32_t firstCollAabbIndex;
		std::uint32_t collAabbCount;
		std::uint32_t brushContents;
		std::uint32_t terrainContents;
		float mins[3];
		float maxs[3];
		std::int64_t leafBrushNode;
		std::int32_t cluster;
	};

	struct cNode_t
	{
		cplane_s* plane;
		std::int32_t children[2];
	};

	struct cStaticModel_s
	{
		std::uint16_t writable;
		XModel* xmodel;
		std::uint32_t contents;
		float origin[3];
		float invScaledAxis[3][3];
		float absmin[3];
		float absmax[3];
		DObjAnimMat* boneMtxs;
		std::int32_t numBoneMtxs;
		scr_string_t targetname;
	};

	struct cmodel_t
	{
		float mins[3];
		float maxs[3];
		float radius;
		ClipInfo* info;
		cLeaf_s leaf;
	};

	struct LocalClientFxUniqueHandle
	{
		std::int32_t localClient;
		std::int32_t fxHandle;
	};

	struct DynEntityClient
	{
		std::int64_t physObjId;
		std::uint16_t flags;
		std::int32_t health;
		std::uint16_t burnTime;
		std::uint16_t fadeTime;
		std::int32_t physicsStartTime;
		LocalClientFxUniqueHandle fxHandles[10];
		std::int32_t numFxHandles;
		char __pad0[0x18];
	};

	struct DynEntityColl
	{
		std::uint16_t sector;
		std::uint16_t nextEntInSector;
		float linkMins[3];
		float linkMaxs[3];
		std::uint32_t contents;
	};

	struct GfxPlacement
	{
		float quat[4];
		float origin[3];
	};

	struct GfxEntityPreFrame
	{
		std::uint32_t activePartBits[12];
		std::int32_t modelCount;
		std::int32_t numBones;
		std::int32_t numCosmeticBones;
		std::int32_t boneArrayOffset;
	};

	struct DynEntityPose
	{
		GfxPlacement pose;
		float radius;
		GfxEntityPreFrame prevFrame;
		char __pad0[0x8];
	};

	struct DynEntityDef
	{
		GfxPlacement pose;
		XModel* xModel;
		XModel* destroyedxModel;
		std::uint16_t brushModel;
		std::uint16_t physicsBrushModel;
		FxEffectDef* destroyFx;
		std::uint32_t destroySound;
		FxEffectDef* rattleFx;
		std::uint32_t rattleSound;
		FxEffectDef* splashUpFx[3];
		PhysPreset* physPreset;
		std::int16_t physConstraints[4];
		std::int32_t health;
		std::int32_t flags;
		std::uint32_t contents;
		scr_string_t targetname;
		scr_string_t target;
	};

	struct DynEntityServer
	{
		std::uint16_t flags;
		std::int32_t health;
	};

	struct PhysConstraint
	{
		scr_string_t targetname;
		std::int32_t type;
		std::int32_t attach_point_type1;
		std::int32_t target_index1;
		scr_string_t target_ent1;
		scr_string_t target_bone1;
		std::int32_t attach_point_type2;
		std::int32_t target_index2;
		scr_string_t target_ent2;
		scr_string_t target_bone2;
		float offset[3];
		float pos[3];
		float pos2[3];
		float dir[3];
		std::int32_t flags;
		std::int32_t timeout;
		std::int32_t min_health;
		std::int32_t max_health;
		float distance;
		float damp;
		float power;
		float force_scale[3];
		float misc_scale;
		float minAngle;
		float maxAngle;
		float minAngleYaw;
		float maxAngleYaw;
		Material* material;
		std::int32_t model;
		std::int32_t slice_count;
		float gravity;
		bool useAntennaXAxis;
		std::int64_t constraintHandle;
		std::int32_t rope_index;
		std::int32_t centity_num[5];
	};

	struct constraint_t
	{
		float p[3];
		std::int32_t type;
		std::int32_t entity_index;
		scr_string_t bone_name_hash;
		std::uint8_t pi1;
		std::uint8_t pi2;
	};

	struct par_t
	{
		float p[3];
		float p0[3];
		float p_prev[3];
		std::int32_t flags;
	};

	struct rope_frame_verts_t
	{
		std::int32_t num_verts;
		float v[60][3];
	};

	struct rope_client_verts_t
	{
		rope_frame_verts_t frame_verts[2];
		std::uint32_t frame_index;
	};

	struct rope_t
	{
		par_t m_particles[30];
		constraint_t m_constraints[35];
		std::int32_t m_entity_anchors[3];
		std::int32_t m_num_particles;
		std::int32_t m_num_constraints;
		std::int32_t m_num_entity_anchors;
		std::int32_t m_num_draw_verts;
		rope_client_verts_t m_client_verts;
		float m_min[3];
		float m_max[3];
		float m_start[3];
		float m_end[3];
		std::int32_t m_in_use;
		std::int32_t m_visible;
		std::int32_t m_dist_constraint;
		std::int32_t m_flags;
		Material* m_material;
		float m_seglen;
		float m_length;
		float m_width;
		float m_scale;
		float m_force_scale[3];
		std::int32_t m_health;
		std::int32_t m_frame;
		std::int32_t m_stable_count;
		std::int32_t m_static_rope;
		std::int32_t m_model;
		std::int32_t m_slice_count;
	};

	struct clipMap_t
	{
		XHash name;
		std::int32_t isInUse;
		ClipInfo info;
		ClipInfo* pInfo;
		std::uint32_t numStaticModels;
		cStaticModel_s* staticModelList;
		std::uint32_t numNodes;
		cNode_t* nodes;
		std::uint32_t numLeafs;
		cLeaf_s* leafs;
		std::uint32_t vertCount;
		float (*verts)[3];
		std::int32_t triCount;
		std::uint32_t* triIndices;
		std::uint8_t* triEdgeIsWalkable;
		std::int32_t partitionCount;
		CollisionPartition* partitions;
		std::int32_t aabbTreeCount;
		CollisionAabbTree* aabbTrees;
		std::uint32_t numSubModels;
		cmodel_t* cmodels;
		std::int32_t numClusters;
		std::int32_t clusterBytes;
		std::uint8_t* visibility;
		std::int32_t vised;
		void* mapEnts;
		cbrush_t* box_brush;
		cmodel_t box_model;
		std::uint16_t originalDynEntCount;
		std::uint16_t dynEntCount[4];
		DynEntityDef* dynEntDefList[2];
		DynEntityPose* dynEntPoseList[2];
		DynEntityClient* dynEntClientList[2];
		DynEntityServer* dynEntServerList[2];
		DynEntityColl* dynEntCollList[4];
		std::int32_t num_constraints;
		PhysConstraint* constraints;
		std::int32_t max_ropes;
		rope_t* ropes;
		scr_string_t miscModelTargetnameGroups[32];
		std::uint32_t checksum;
	};

	struct HavokBlob
	{
		std::uint32_t size;
		char __pad0[0x4];
		std::uint8_t* data;
	};

	struct NavVolume
	{
		XHash name;
		HavokBlob blobs[4];
	};

	struct TTFDef
	{
		XHash name;
		XHash unknown10;
		std::int32_t fileSize;
		std::uint8_t* file;
		std::uint64_t unknown30;
		std::uint64_t unknown38;
		std::uint8_t* runtimeData;
		std::uint32_t runtimeSize;
	};

	struct ScriptParseTreeForced
	{
		XHash name;
		std::uint32_t includeCount;
		std::uint32_t scriptCount;
		XHash* includes;
		XHash* scripts;
	};

	struct ShaderProgram
	{
		XHash name;
		std::uint64_t unknown10;
		std::uint8_t* bytecode;
		std::uint32_t bytecodeSize;
		std::uint32_t unknown24;
		std::uint32_t threadGroups[3];
		std::uint32_t argCount;
		MaterialShaderArgument* args;
		char unknown40[0x18];
	};

	struct ComputeShader
	{
		XHash name;
		ShaderProgram programs[4];
	};

	struct ComputeShaderSet
	{
		XHash name;
		std::uint32_t shaderCount;
		ComputeShader** shaders;
	};

	assert_sizeof(ShaderProgram, 0x58);
	assert_sizeof(ComputeShader, 0x170);

	struct TextureComboImage
	{
		GfxImage* image;
		std::uint64_t index;
	};

	struct TextureComboRecord
	{
		GfxImage* unknown0;
		TextureComboImage* images;
		std::uint32_t imageCount;
		GfxImage* image;
		char unknown20[0x10];
	};

	struct TextureCombo
	{
		XHash name;
		TextureComboRecord* records;
		std::uint32_t recordCount;
		char unknown20[0x80];
	};

	assert_sizeof(TextureComboRecord, 0x30);

	struct GameMapEntity
	{
		std::uint8_t (*values)[12];
		char unknown8[0x68];
		std::uint16_t valueCount;
		char unknown72[0x36];
	};

	struct GameMapLinkValues
	{
		std::int32_t count;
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
		GameMapLinkData data;
	};

	struct GameMapData
	{
		std::uint32_t unknown0;
		std::uint32_t entityCount;
		GameMapEntity* entities;
		std::uint8_t (*runtimeData)[16];
		std::uint32_t dataSize;
		std::uint8_t* data;
		std::int32_t linkCount;
		GameMapLink* links;
	};

	struct TacticalPoint
	{
		float origin[3];
		char unknownC[0x20];
	};

	struct TacticalRegion
	{
		float bounds[12];
		std::int32_t neighborCount;
		std::uint32_t pointCount;
		std::uint16_t neighbors[8];
		std::uint16_t* points;
	};

	struct TacticalGrid
	{
		std::uint32_t pointCount;
		TacticalPoint* points;
		std::uint16_t (*distances)[400];
		float directions[400][3];
		std::uint16_t directionTable[2592];
		std::uint32_t nodeCount;
		GameMapLink* nodes;
		std::uint32_t regionCount;
		TacticalRegion* regions;
	};

	struct GameMap
	{
		XHash name;
		GameMapData data;
		TacticalGrid* grid;
		std::uint64_t unknown50;
		std::uint64_t unknown58;
	};

	assert_sizeof(GameMapEntity, 0xA8);
	assert_sizeof(TacticalPoint, 0x2C);
	assert_sizeof(TacticalRegion, 0x50);
	assert_sizeof(TacticalGrid, 0x2738);

	struct GfxBuffer
	{
		std::uint8_t* data;
		std::uint32_t stride;
		std::uint32_t count;
		char unknown10[0x30];
	};

	struct KlfEntry
	{
		const char* name;
		std::uint32_t quadCount;
		char unknownC[0x27C];
		GfxBuffer buffer;
		GfxImage* image;
		std::uint64_t unknown2D0;
	};

	struct KlfRecord
	{
		char unknown0[0x18C];
	};

	struct Klf
	{
		const char* name;
		XHash nameHash;
		XHash unknown18;
		KlfEntry* entries;
		KlfRecord* records;
		std::uint64_t* values;
		GfxBuffer valueBuffer;
		GfxBuffer recordBuffer;
		std::uint16_t entryCount;
		std::uint16_t valueCount;
		GfxImage* image;
		std::uint64_t unknownD0;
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

	struct LightDescription
	{
		XHash name;
		ComPrimaryLight light;
	};

	union FxElemVisual
	{
		const void* anonymous;
		Material* material;
		XModel* model;
		FxEffectDef* effectDef;
		LightDescription* light;
	};

	struct FxElemVisualEntry
	{
		FxElemVisual visual;
		char unknown8[0x38];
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
		char data[0x40];
	};

	struct FxTrailVertex
	{
		char unknown0[0x14];
	};

	struct FxTrailDef
	{
		char unknown0[0x14];
		std::int32_t vertCount;
		FxTrailVertex* verts;
		std::int32_t indCount;
		std::uint16_t* inds;
	};

	union FxElemExtendedDef
	{
		FxTrailDef* trailDef;
		LightDescription* light;
		Klf* klf;
	};

	struct FxElemVelSample
	{
		char unknown0[0x60];
	};

	struct FxElemVisSample
	{
		char unknown0[0x30];
	};

	struct FxElemRecord
	{
		char unknown0[0x68];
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

	struct FxElemDef
	{
		FxElemVisuals visuals;
		FxElemVisuals secondaryVisuals;
		FxElemExtendedDef extended;
		FxElemVelSample* velSamples;
		std::uint64_t* samples2;
		FxElemRecord* records;
		std::uint64_t* samples3;
		FxElemVisSample* visSamples;
		char unknownB0[0x58];
		std::int32_t intervalMsec;
		std::int32_t spawnCount;
		char unknown110[0x154];
		FxElemType elemType;
		FxElemAtlas atlas;
		std::uint8_t unknown26D;
		std::uint8_t visualCount;
		std::uint8_t velSampleCount;
		std::uint8_t sample2Count;
		std::uint8_t sample3Count;
		std::uint8_t visSampleCount;
		std::uint8_t recordCount;
		char unknown274[0xC];
	};

	struct FxEffectDef
	{
		XHash name;
		std::uint32_t unknown10;
		std::uint32_t unknown14;
		std::uint32_t unknown18;
		std::int32_t msecLife;
		std::uint16_t unknown20;
		std::uint16_t elemDefCounts[3];
		std::uint64_t unknown28;
		FxElemDef* elemDefs;
		char unknown38[0x68];
	};

	assert_sizeof(GfxBuffer, 0x40);
	assert_sizeof(KlfEntry, 0x2D8);
	assert_sizeof(FxElemDef, 0x280);
}
