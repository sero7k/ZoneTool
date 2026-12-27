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

	struct AimTable;
	struct AnimMappingTable;
	struct AnimSelectorTable;
	struct AnimStateMachine;
	struct Attachment;
	struct AttachmentUnique;
	struct BallisticDesc;
	struct Beam;
	struct BehaviorStateMachine;
	struct BehaviorTree;
	struct CharMixer;
	struct Character;
	struct CharacterBodyType;
	struct CinematicCamera;
	struct CinematicSequence;
	struct DDLFile;
	struct DestructibleDef;
	struct Entitlement;
	struct EntitySoundImpacts;
	struct FirstPartyEntitlement;
	struct FlameTable;
	struct FootstepTable;
	struct FxEffectDef;
	struct Gesture;
	struct GestureTable;
	struct GfxImage;
	struct GroupLodModel;
	struct Sku;
	struct Talent;
	struct GfxBuffer;
	struct Klf;
	struct LabelStore;
	struct Laser;
	struct Objective;
	struct ObjectiveList;
	struct PhysPreset;
	struct PlayerFxTable;
	struct PlayerMovementTunables;
	struct PlayerOutfit;
	struct PlayerRoleCategory;
	struct PlayerRoleTemplate;
	struct PlayerSoundsTable;
	struct PlayerTalentTemplate;
	struct PostFxBundle;
	struct Prestige;
	struct Rank;
	struct RawFile;
	struct RumbleInfo;
	struct ScriptBundle;
	struct ScriptBundleList;
	struct SharedWeaponSounds;
	struct ShellShock;
	struct ShootTable;
	struct SndDuck;
	struct SprayOrGestureItem;
	struct StatusEffect;
	struct StorageFile;
	struct StoreCategory;
	struct StoreProduct;
	struct SurfaceSoundDef;
	struct TagFx;
	struct Tracer;
	struct UnlockableItem;
	struct VehicleFxDef;
	struct VehicleSoundDef;
	struct Weapon;
	struct WeaponCamo;
	struct WeaponTunables;
	struct XAnim;
	struct XCam;
	struct XModelAlias;
	struct DestructiblePiece;
	struct LightDescription;
	struct XModelCollision;
	struct ClipMaterial;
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

	struct StringTableString
	{
		const char* value;
		const char* unknown8;
	};

	struct StringTable
	{
		XHash name;
		std::int32_t columnCount;
		std::int32_t rowCount;
		std::int32_t stringCount;
		std::int32_t hashCount;
		StringTableString* strings;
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
		XHash key;
		XHash hashValue;
		char unknown20[0x4];
		scr_string_t stringValue;
		char unknown28[0x8];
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

	struct XAnimBlendTarget
	{
		scr_string_t name;
		std::uint32_t unknown4;
	};

	struct XAnimBlendFrames
	{
		std::uint16_t count;
		std::uint16_t* frames;
		float (*values)[3];
	};

	struct XAnimMotionTrack
	{
		std::uint8_t (*samples)[0x16];
		std::uint32_t sampleCount;
		char unknownC[0x5C];
	};

	assert_sizeof(XAnimBlendFrames, 0x18);
	assert_sizeof(XAnimMotionTrack, 0x68);

	struct XAnim
	{
		XAnimBlendTarget* blendTargets;
		scr_string_t* boneNames;
		XAnimBlendFrames* blendFrames;
		XAnimDeltaPart* deltaPart;
		XAnimRecord32* records1;
		std::uint64_t* values2;
		XAnimRecord24* records3;
		XAnimNotify* notifies;
		XAnimNotify* records5;
		XAnimNotify* records6;
		XAnimMotionTrack* motionTrack;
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
		StreamKey* streamKey;
		std::uint64_t unknownB8;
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
		std::uint16_t blendTargetCount;
		char unknown118[0xC];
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

	struct XSurfaceVertex
	{
		std::uint32_t color;
		std::uint16_t texCoord[2];
		std::uint32_t normal;
		std::uint32_t tangent;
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
		char unknown8[0x50];
		std::uint32_t dataSize;
		char unknown5C[0xC];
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
		std::uint32_t unknown58;
		std::uint32_t partCount;
		std::uint32_t frameCount;
		float rate;
		scr_string_t unknown68;
		std::uint16_t flags;
		std::uint16_t shotCount;
		char __pad2[0x4];
		std::uint16_t eventCount;
		char __pad3[0x2];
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

	struct XPakSection
	{
		std::uint64_t count;
		std::uint64_t offset;
		std::uint64_t size;
	};

	struct XPakHeader
	{
		std::uint32_t magic;
		std::uint16_t unknown4;
		std::uint16_t version;
		std::uint64_t revision;
		std::uint64_t size;
		XPakSection data;
		XPakSection index;
		XPakSection references;
		XPakSection meta;
		char comment[0x188];
	};

	struct XPakIndexEntry
	{
		std::uint64_t key;
		std::uint64_t offset;
		std::uint64_t size;
	};

	enum XPakBlockType : std::uint32_t
	{
		XPAK_BLOCK_RAW = 0x0,
		XPAK_BLOCK_LZ4 = 0x3,
		XPAK_BLOCK_OODLE = 0x8,
		XPAK_BLOCK_SKIP = 0xCF,
	};

	struct XPakBlock
	{
		std::uint32_t size : 24;
		XPakBlockType type : 8;
	};

	struct XPakBlockHeader
	{
		std::uint32_t count;
		std::uint32_t outputOffset;
		XPakBlock blocks[30];
	};

	assert_sizeof(XPakHeader, 0x200);
	assert_sizeof(XPakBlockHeader, 0x80);

	struct XPakEntryInfo
	{
		std::uint64_t key;
		char unknown8[0x18];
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
		std::uint64_t unknown20Count;
		std::uint8_t (*unknown28)[0x28];
		std::uint64_t unknown30Count;
		std::uint8_t (*unknown38)[0x28];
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

	struct MaterialDebugData
	{
		char unknown0[0x10];
		std::uint8_t (*data)[0x2000];
	};

	struct MaterialDrawMethod
	{
		std::uint8_t unknown0;
		std::uint8_t argCounts[2];
		std::uint8_t unknown3;
		std::uint32_t methodType;
		std::uint32_t primitiveType;
		std::uint32_t indexCount;
		std::uint16_t unknown10;
		std::uint8_t valueCount;
		char unknown13[0x5];
		MaterialShaderArgument* args;
		std::uint64_t* values;
		MaterialShaderSet* shaderSet;
		MaterialDebugData* debugData;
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
		std::uint32_t flags; // the T9 MaterialTechniqueSetFlags
		std::uint32_t unknown24;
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

	struct MaterialImageSetEntry
	{
		GfxImage* image;
		std::uint64_t unknown8;
	};

	struct MaterialImageSet
	{
		std::uint32_t* indices;
		MaterialImageSetEntry* images;
		std::uint32_t indexCount;
		std::uint32_t imageCount;
	};

	struct Material
	{
		XHash name;
		char unknown10[0x20];
		MaterialTechniqueSet* techniqueSet;
		MaterialTextureDef* textureTable;
		std::uint64_t* samplerTable;
		std::uint64_t unknown48;
		MaterialImageSet* imageSets[4][2];
		MaterialPhysicalData physicalData;
		std::uint8_t textureCount;
		std::uint8_t samplerCount;
		char unknown132;
		std::uint8_t drawList; // the T9 MaterialDrawList
		char unknown134[0x4];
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
		float normal[3];
		float dist;
		std::uint32_t material;
	};

	struct XModelCollisionGeometry
	{
		XModelCollisionPlane* planes;
		float (*vertices)[3];
		float mins[3];
		std::uint32_t contents;
		float maxs[3];
		std::uint16_t axialMaterials[2][3];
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
		std::uint32_t materialCount;
		char unknown14[0x4];
		ClipMaterial* materials;
	};

	assert_sizeof(XModelCollision, 0x20);

	struct XModelCollisionSurface
	{
		std::uint8_t (*triangles)[0x30];
		HavokBlobPointer* blob;
		std::uint32_t triangleCount;
		float mins[3];
		float maxs[3];
		std::int32_t boneIndex;
		std::uint32_t contents;
		std::uint32_t surfaceFlags;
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
		float averageTriArea[8];
		char unknownEC[0x20];
		float mins[3];
		float maxs[3];
		float radius;
		char unknown128[0x18];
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
		char unknownC4[0x8];
		float radius;
		float fade;
		float apexOffset;
		float emitterSize[2];
		float boxMax[3];
		float boxMin[3];
		float boxMaxRamp[3];
		float boxMinRamp[3];
		char unknown110[0x4];
		bool isUnboxed;
		char unknown115;
		bool castsShadow;
		char unknown117[0x11];
		float cookieTransform[2][4];
		char unknown148[0x6C];
		std::uint32_t lightStateMask;
		char unknown1B8[0x18];
		float boundsMin[3];
		float boundsMax[3];
		char unknown1E8[0x70];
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
		std::uint32_t brushModel;
		std::uint32_t unknown10;
		float origin[3];
		float angles[3];
		float mins[3];
		float maxs[3];
		float radius;
		bool isPlanar;
		std::uint8_t outlineCount;
		float (*outline)[2];
		char unknown58[0x38];
	};

	struct Glasses
	{
		XHash name;
		std::uint32_t entryCount;
		GlassEntry* entries;
		std::uint32_t unknown20Count;
		std::uint8_t (*unknown28)[0x1C];
		std::uint32_t limits[9];
		char __pad0[0x4];
	};

	struct StaticLevelFxTarget
	{
		const char* name;
		char unknown8[0x10];
		XHash unknown18;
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

	template <typename T>
	struct GfxList
	{
		std::uint64_t count;
		T* values;
	};

	template <typename T>
	struct GfxArray
	{
		std::uint32_t count;
		T* values;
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
		std::uint32_t decalSort;
		std::uint32_t targetName;
		std::uint64_t unknownD0;
	};

	struct GfxWorldVertex
	{
		std::uint32_t color;
		float texCoord[2];
		std::uint32_t normal;
		std::uint32_t tangent;
	};

	struct GfxWorldDraw
	{
		std::uint32_t bulbIesProfileCount;
		GfxImage* bulbIesProfileImage;
		std::int32_t cookieCount;
		GfxImage* cookieArray;
		std::uint32_t vertexCount;
		float (*positions)[3];
		char positionBuffer[0x20];
		GfxWorldVertex* vertices;
		char vertexBuffer[0x20];
		std::uint32_t indexCount;
		std::uint16_t* indices;
		char indexBuffer[0x20];
	};

	struct GfxBrushModel // index is TriggerGroup.clipModel, entry 0 is the map
	{
		char unknown0[0x30];
		float mins[3];
		float maxs[3];
		std::uint32_t surfaceCount;
		std::uint32_t startSurfIndex;
	};

	struct GfxWorldValueTable
	{
		char unknown0[0x8];
		GfxList<std::uint32_t> values;
	};

	struct GfxWorldDataTable
	{
		GfxList<std::uint8_t> data;
		GfxList<std::uint32_t> values1;
		GfxList<std::uint32_t> values2;
	};

	struct GfxSurface
	{
		float mins[3];
		std::uint32_t baseVertex;
		float maxs[3];
		std::uint32_t unknown1C;
		float himipRadiusInvSq;
		std::uint16_t unknown24;
		std::uint16_t triCount;
		std::uint32_t baseIndex;
		std::uint32_t unknown2C;
		char unknown30[0x18];
		Material* material;
		char unknown50[0x10];
	};

	struct ClipMapModelBoneTable
	{
		std::uint8_t entries[32][0x1C];
		char unknown380[0x10];
	};

	struct ClipMapModelStateTable
	{
		std::uint64_t unknown0;
		std::uint8_t entries[75][0xE8];
		char unknown4400[0x38];
	};

	assert_sizeof(ClipMapModelBoneTable, 0x390);
	assert_sizeof(ClipMapModelStateTable, 0x4438);

	struct ClipMapModelData
	{
		std::uint8_t (*values1)[0x20];
		std::uint8_t (*values2)[0x40];
		std::uint8_t (*values3)[0x20];
		char unknown18[0xF8];
	};

	struct ClipMapModel
	{
		char unknown0[0x18];
		ClipMapModelBoneTable* bones;
		ClipMapModelStateTable* states;
		char unknown28[0x8];
		XModel** models;
		std::uint16_t* modelValues;
		std::uint8_t (*values)[0x20];
		char unknown48[0x8];
		ClipMapModelData data;
		char unknown160[0x68];
		std::uint16_t (*indices)[2];
		std::uint32_t indexCount;
		char unknown1D4[0x18];
		std::uint16_t dataCount2;
		char unknown1EE[0x6];
		std::uint16_t dataCount1;
		std::uint8_t modelCount;
		std::uint8_t dataCount3;
		char unknown1F8;
		std::uint8_t valueCount;
		char unknown1FA[0x6];
	};

	struct GfxStaticModelDrawInst
	{
		XModel* model;
		char unknown8[0x8];
		ClipMapModel* clipModel;
		char unknown18[0xC];
		scr_string_t name;
		char unknown28[0x8];
		std::uint32_t mapIndex; // order of GfxWorldAnimation.modelIndex
		char unknown34[0x4];
	};

	assert_sizeof(GfxStaticModelDrawInst, 0x38);

	struct GfxStaticModelInst
	{
		float quat[4];
		float origin[3];
		float scale;
		float mins[3];
		float maxs[3];
		std::uint32_t index;
		float radius;
	};

	assert_sizeof(GfxStaticModelInst, 0x40);

	struct GfxWorldMaterialLists
	{
		GfxList<Material*> materials1;
		GfxList<Material*> materials2;
		char unknown20[0x8];
	};

	struct GfxWorldClutterRange
	{
		std::uint32_t firstInstance;
		std::uint32_t unknown4;
		std::uint32_t unknown8;
		std::uint32_t instanceCount;
		char unknown10[0x24];
	};

	struct GfxWorldClutterModel
	{
		char unknown0[0x20];
		XModel* model;
		char unknown28[0x8];
		GfxList<GfxWorldMaterialLists> materialLists;
		GfxList<GfxWorldClutterRange> ranges;
		GfxList<std::uint8_t> runtimeData1;
		GfxList<std::uint8_t> runtimeData2;
		char unknown70[0x10];
	};

	struct GfxWorldClutterImage
	{
		GfxImage* images[2];
		char unknown10[0x88];
	};

	struct GfxWorldClutterEffect
	{
		char unknown0[0x8];
		GfxList<std::uint8_t[0x18]> values1;
		FxEffectDef* effect;
		char unknown20[0x8];
		GfxList<std::uint8_t[0xC]> values2;
		char unknown38[0x68];
	};

	struct GfxWorldClutter
	{
		char unknown0[0x20];
		GfxList<GfxWorldClutterModel> models;
		GfxList<GfxWorldClutterImage> images;
		GfxList<GfxWorldClutterEffect> effects;
		GfxBuffer* buffers[6];
		GfxList<std::uint16_t> indices;
	};

	struct GfxWorldLodGroup
	{
		GroupLodModel* model;
		char unknown8[0x30];
		GfxList<std::uint8_t> data;
		char unknown48[0x8];
	};

	struct GfxWorldDpvsStatic
	{
		std::uint32_t smodelUpdateFrame;
		std::uint32_t smodelCount;
		char unknown8[0x4];
		std::uint32_t cellCount;
		char unknown10[0x30];
		GfxArray<std::uint8_t> visData[4][4];
		GfxWorldValueTable valueTables[3];
		GfxWorldDataTable dataTables[3];
		std::uint16_t* cellValues;
		std::uint32_t values1Count;
		std::uint32_t values2Count;
		std::uint32_t* values1;
		std::uint32_t* values2;
		std::uint32_t values3Count;
		GfxSurface* surfaces;
		GfxStaticModelDrawInst* smodelDrawInsts;
		GfxStaticModelInst* smodelInsts;
		std::uint64_t* smodelKeys;
		std::uint8_t (*values3)[0x18];
		std::uint32_t physicalDataCount;
		std::uint32_t* values4;
		MaterialPhysicalData* physicalData;
		std::uint64_t* runtimeCells;
		GfxArray<std::uint8_t> data1;
		GfxArray<std::uint8_t> data2;
		GfxBuffer* buffers[2];
		GfxWorldClutter* clutter;
		GfxList<GfxWorldLodGroup> lodGroups;
		GfxList<GroupLodModel*> lodModels;
	};

	struct GfxWorldRuntimeBuffers
	{
		std::uint32_t count;
		GfxArray<std::uint8_t> buffers[10];
	};

	struct GfxWorldAnimation
	{
		SAnim* anim;
		std::uint32_t modelIndex;
		std::int32_t unknownC;
		scr_string_t name;
		char unknown14[0x4];
	};

	struct GfxWorldProbeList
	{
		std::uint64_t* values;
		std::uint32_t count;
		char unknownC[0x14];
	};

	struct GfxWorldProbeIndexList
	{
		char unknown0[0x8];
		std::uint64_t* values;
		std::uint32_t count;
		char unknown14[0x14];
	};

	struct GfxWorldVolume
	{
		char unknown0[0x1C];
		std::uint32_t values1Count;
		std::uint8_t (*values1)[0x28];
		std::uint32_t probeListCount;
		GfxWorldProbeList* probeLists;
		std::uint32_t probeIndexListCount;
		GfxWorldProbeIndexList* probeIndexLists;
		Material* material;
		XHash name;
		char unknown60[0x48];
	};

	struct GfxWorldVolumeValue
	{
		char unknown0[0x40];
		XHash name;
	};

	struct GfxWorldVolumeEntry
	{
		GfxWorldVolume volume;
		std::uint32_t valueCount;
		GfxWorldVolumeValue* values;
		char unknownB8[0x28];
	};

	struct GfxWorldVolumeList
	{
		std::uint32_t unknown0;
		std::uint32_t entryCount;
		GfxWorldVolumeEntry* entries;
		GfxArray<std::uint8_t> runtimeData;
	};

	struct GfxWorldStreamMaterial
	{
		Material* material;
		std::uint64_t unknown8;
	};

	struct GfxWorldStreamImage
	{
		GfxImage* image;
		std::uint64_t unknown8;
	};

	struct GfxWorldStreamSet
	{
		StreamKey* streamKey;
		GfxList<GfxWorldStreamMaterial> materials;
		GfxList<GfxWorldStreamImage> images;
	};

	struct GfxWorldStreamEntry
	{
		char unknown0[0x8];
		GfxWorldStreamSet set;
		char unknown30[0x20];
	};

	struct GfxWorldStreamList
	{
		GfxList<GfxWorldStreamEntry> entries;
		GfxWorldStreamSet set;
		char unknown38[0x30];
	};

	struct GfxWorldEffectTints
	{
		float colors[32][4];
	};

	struct GfxWorld
	{
		XHash name;
		const char* baseName;
		std::uint32_t surfaceCount;
		char unknown1C[0x9C];
		GfxList<std::uint8_t[0xC]> values1;
		GfxList<std::uint8_t[0x10]> values2;
		GfxWorldDraw draw;
		GfxArray<GfxBrushModel> brushModels;
		float mins[3];
		float maxs[3];
		std::uint32_t checksum;
		std::int32_t materialMemoryCount;
		std::uint64_t* runtimeValues;
		GfxWorldDpvsStatic dpvs;
		GfxWorldRuntimeBuffers runtimeBuffers;
		Material* lutMaterial;
		Material* lutMaterialAlt;
		GfxImage* images1[4];
		GfxList<GfxWorldAnimation> animations;
		GfxArray<std::uint8_t[0x54]> values3;
		GfxArray<GfxVolumeDecal> volumeDecals;
		std::uint64_t* runtimeVolumeDecals;
		GfxImage* volumeDecalRevealTexture;
		char unknown5B0[0x18];
		GfxWorldVolumeList volumes;
		GfxArray<std::uint8_t[0xC0]> unknown5E8[2];
		char unknown608[0x1010];
		GfxArray<std::uint8_t[0x40]> unknown1618;
		GfxArray<std::uint8_t[0xB0]> unknown1628[2];
		char unknown1648[0x10];
		GfxArray<std::uint8_t[0x40]> unknown1658;
		GfxArray<std::uint8_t[0xB0]> unknown1668[2];
		GfxArray<std::uint8_t[0xC4]> unknown1688[2];
		GfxArray<std::uint8_t[0xB4]> unknown16A8[2];
		std::uint32_t defaultEffectTints[4]; // one for each light state
		char unknown16D8[0x80];
		GfxArray<GfxWorldEffectTints> effectTints;
		GfxArray<std::uint8_t[0xB4]> unknown1768[2];
		GfxArray<std::uint8_t[0x54]> unknown1788;
		GfxArray<std::uint8_t[0xB4]> unknown1798[4];
		GfxArray<std::uint8_t[0x90]> unknown17D8;
		GfxArray<std::uint8_t[0xE0]> unknown17E8;
		GfxWorldLighting* lighting;
		StreamerWorld* streamerWorld;
		GfxWorldStreamSet streamSet;
		GfxWorldStreamList streamList;
		char unknown1898[0x90];
		GfxArray<std::uint8_t[0x48]> unknown1928;
		GfxArray<std::uint8_t[0xB8]> unknown1938[2];
		GfxArray<std::uint8_t[0xFD0]> unknown1958;
		char unknown1968[0x90];
		GfxArray<std::uint8_t[0x48]> unknown19F8;
		GfxArray<std::uint8_t[0xB8]> unknown1A08[2];
		GfxArray<std::uint8_t[0x2B0]> unknown1A28;
		std::uint8_t (*blocks[5])[0x40];
		GfxImage* images2[10];
	};

	assert_sizeof(GfxWorldClutterModel, 0x80);
	assert_sizeof(GfxWorldClutterImage, 0x98);
	assert_sizeof(GfxWorldClutterEffect, 0xA0);
	assert_sizeof(GfxWorldClutter, 0x90);
	assert_sizeof(ClipMapModel, 0x200);
	assert_sizeof(GfxSurface, 0x60);
	assert_sizeof(GfxWorldVolumeEntry, 0xE0);
	assert_sizeof(GfxWorldStreamList, 0x68);
	assert_sizeof(GfxWorldRuntimeBuffers, 0xA8);
	assert_sizeof(GfxWorld, 0x1AB0);
	static_assert(offsetof(GfxWorld, volumes) == 0x5C8);
	static_assert(offsetof(GfxWorld, lighting) == 0x17F8);

	struct SndIndexEntry
	{
		std::uint16_t value;
		std::uint16_t next;
	};

	enum SndAliasFlags : std::uint32_t // the bits of BO3
	{
		SND_ALIAS_LOOPING = 0x1,
		SND_ALIAS_IN_WORLD = 0x2,
		SND_ALIAS_DISTANCE_LOW_PASS = 0x10,
		SND_ALIAS_DOPPLER = 0x20,
		SND_ALIAS_PAUSEABLE = 0x40,
		SND_ALIAS_TIMESCALE = 0x200,
		SND_ALIAS_LIMIT_TYPE_SHIFT = 18,
		SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT = 20,
		SND_ALIAS_RANDOMIZE_SHIFT = 22,
	};

	struct SndAlias
	{
		XHash name;
		XHash unknown10;
		XHash secondary;
		XHash unknown30;
		char unknown40[0x8];
		std::uint64_t assetId;
		char unknown50[0x58];
		std::uint32_t flags;
		std::uint32_t curveFlags;
		char unknownB0[0xC8];
		float reverbSend;
		float centerSend;
		float volumeMin;
		float volumeMax;
		float envelopeShare;
		std::uint16_t fluxTime;
		std::uint16_t startDelay;
		std::uint16_t unknown190[2];
		std::uint16_t pitchMin;
		std::uint16_t pitchMax;
		std::uint16_t distMin;
		std::uint16_t distMax;
		std::uint16_t distReverbMax;
		std::uint16_t unknown19E;
		std::uint16_t envelopeMin;
		std::uint16_t envelopeMax;
		std::uint16_t lowPassMin;
		std::uint16_t lowPassMax;
		char unknown1A8[0x18];
	};

	static_assert(offsetof(SndAlias, flags) == 0xA8 && offsetof(SndAlias, volumeMin) == 0x180 && offsetof(SndAlias, distMin) == 0x198);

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

	struct SndAssetBankHeader
	{
		std::uint32_t magic;
		std::uint32_t version;
		std::uint32_t entrySize;
		std::uint32_t checksumSize;
		std::uint32_t dependencySize;
		std::uint32_t entryCount;
		std::uint32_t unknown18[2];
		std::uint64_t fileSize;
		std::uint64_t entryOffset;
		std::uint64_t checksumOffset;
	};

	assert_sizeof(SndAssetBankHeader, 0x38);

	struct SndAssetBankEntry
	{
		std::uint64_t id;
		std::uint64_t unknown8;
		std::uint64_t offset;
		std::uint32_t size;
		std::uint32_t frameCount;
		std::uint32_t unknown20;
		std::uint8_t unknown24[2];
		std::uint8_t frameRateIndex;
		std::uint8_t channelCount;
		std::uint8_t looping;
		std::uint8_t format;
		std::uint8_t unknown2A[6];
	};

	assert_sizeof(SndAssetBankEntry, 0x30);

	struct SndBankStreamKeys
	{
		StreamKey* streamKey;
		std::uint8_t* data;
		std::uint32_t dataSize;
		StreamKey* fileKey;
		std::uint8_t* fileData;
		std::uint32_t fileDataSize;
	};

	struct SndBankBlob
	{
		XHash name;
		std::uint32_t size;
		std::uint8_t* data;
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
		std::uint32_t unknown88Count;
		XHash (*unknown90)[3];
		std::uint32_t unknown98Count;
		std::uint8_t (*unknownA0)[0x28];
		std::uint32_t musicSetCount;
		SndMusicSet* musicSets;
		std::uint32_t unknownB8Count;
		SndBankBlob* unknownC0;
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
		std::uint32_t material;
	};

	struct cLeafBrushNode_s
	{
		std::uint8_t axis;
		std::int32_t leafBrushCount;
		std::uint32_t contents;
		union
		{
			std::uint32_t* brushes;
			struct
			{
				float dist;
				float range;
				std::uint32_t childOffset[2];
			} children;
		} data;
	};

	struct cbrush_t
	{
		cplane_s* planes; // without the axial ones
		float (*verts)[3];
		float mins[3];
		std::uint32_t contents;
		float maxs[3];
		std::uint16_t axialMaterials[2][3];
		std::uint16_t vertCount;
		std::uint16_t planeCount;
		char unknown3C[0x4];
	};

	struct ClipMaterial
	{
		std::uint32_t surfaceFlags;
		std::uint32_t contents;
	};

	struct ClipInfo
	{
		std::uint32_t planeCount;
		cplane_s* planes;
		std::uint32_t leafbrushNodesCount;
		cLeafBrushNode_s* leafbrushNodes;
		std::uint32_t numLeafBrushes;
		std::uint32_t* leafbrushes;
		std::uint32_t numBrushVerts;
		float (*brushVerts)[3];
		std::uint32_t nuinds;
		std::uint32_t* uinds;
		std::uint32_t numBrushes;
		cbrush_t* brushes;
		std::uint32_t materialCount;
		ClipMaterial* materials;
	};

	struct CollisionAabbTree
	{
		float mins[3];
		float maxs[3];
		std::uint32_t firstTriangle;
		std::uint32_t firstVertex;
		std::uint8_t triangleCount;
		std::uint8_t vertexCount;
		std::uint16_t material;
	};

	assert_sizeof(CollisionAabbTree, 0x24);

	struct cLeaf_s
	{
		std::int32_t firstCollAabbIndex;
		std::uint32_t brushContents;
		std::uint32_t terrainContents;
		float mins[3];
		float maxs[3];
		char unknown24[0x4];
		std::uint32_t leafBrushNode;
		char unknown2C[0xC];
	};

	assert_sizeof(cLeaf_s, 0x38);

	struct cmodel_t
	{
		float mins[3];
		float maxs[3];
		float radius;
		char unknown1C[0x4];
		cLeaf_s leaf;
	};

	assert_sizeof(cmodel_t, 0x58);

	struct cStaticModel_s
	{
		XModel* xmodel;
		std::uint32_t contents;
		float origin[3];
		float invScaledAxis[3][3];
		float absmin[3];
		float absmax[3];
		scr_string_t targetname;
		char unknown58[0x8];
	};

	struct ClipMapDataBlock
	{
		std::uint8_t* data;
		std::uint32_t size;
	};

	struct GfxPlacement
	{
		float quat[4];
		float origin[3];
	};

	struct DynEntityDefEffect
	{
		FxEffectDef* effect;
		XHash sound;
		std::uint64_t unknown18;
	};

	struct DynEntityDef
	{
		GfxPlacement pose;
		XModel* xModel;
		XModel* destroyedxModel;
		std::uint16_t brushModel;
		std::uint16_t physicsBrushModel;
		FxEffectDef* destroyFx;
		FxEffectDef* rattleFx;
		XHash rattleSound;
		DynEntityDefEffect effects[5];
		char unknownF8[0x8];
		FxEffectDef* splashUpFx[3];
		FxEffectDef* unknown118;
		char unknown120[0x10];
		PhysPreset* physPreset;
		std::int16_t physConstraints[4];
		std::int32_t health;
		std::int32_t flags; // the bits of BO3
		std::uint32_t contents;
		float scale;
		XHash unknown150;
		scr_string_t targetname;
		ScriptBundleObject bundle;
	};

	struct ClipMapTerrainPart
	{
		float mins[3];
		float maxs[3];
		char unknown18[0x8];
		std::uint16_t bitCount;
		std::uint16_t width;
		std::uint16_t height;
		std::uint16_t* values;
		std::uint8_t* bits;
		std::uint8_t* data;
		std::uint32_t unknown40;
		std::uint16_t paletteCount;
		std::uint16_t bitsPerSample;
		std::uint32_t dataSize;
	};

	struct ClipMapTerrainMaterial
	{
		XHash name;
		char unknown10[0x10];
	};

	struct ClipMapTerrain
	{
		std::uint32_t partCount;
		std::uint32_t partCountX;
		std::uint32_t partCountY;
		char unknownC[0xC];
		ClipMapTerrainPart* parts;
		char unknown20[0x78];
		ClipMapTerrainMaterial** materials;
		std::uint32_t materialCount;
	};

	struct ClipMap
	{
		XHash name;
		std::int32_t isInUse;
		ClipMapDataBlock* collisionData;
		std::uint32_t numStaticModels;
		cStaticModel_s* staticModelList;
		std::uint32_t models1Count;
		ClipMapModel** models1;
		std::uint32_t models2Count;
		ClipMapModel** models2;
		std::uint32_t numNodes;
		std::uint8_t (*nodes)[0x18];
		std::uint32_t numLeafs;
		cLeaf_s* leafs;
		std::uint32_t vertCount;
		float (*verts)[3];
		std::uint32_t triCount;
		std::uint32_t (*triIndices)[3];
		std::uint32_t aabbTreeCount;
		CollisionAabbTree* aabbTrees;
		std::uint32_t dataBlockCount;
		ClipMapDataBlock* dataBlocks;
		std::uint32_t numSubModels;
		cmodel_t* cmodels;
		char unknownC0[0x8];
		cbrush_t* box_brush;
		char box_model[0x58];
		std::uint32_t unknown128;
		std::uint32_t unknown12CCount;
		std::uint32_t* unknown130;
		std::uint32_t unknown138Count;
		std::uint16_t* unknown140;
		std::uint16_t dynEntCount[4];
		DynEntityDef* dynEntDefList[2];
		std::uint8_t (*dynEntPoseList[2])[0xB0];
		std::uint8_t (*dynEntClientList[2])[0x120];
		std::uint8_t (*dynEntServerList[2])[0x170];
		std::uint8_t (*dynEntCollList[4])[0x20];
		std::uint32_t num_constraints;
		PhysConstraintDef* constraints;
		std::uint32_t max_ropes;
		std::uint8_t (*ropes)[0x11A0];
		std::uint32_t terrainCount;
		ClipMapTerrain* terrains;
		scr_string_t miscModelTargetnameGroups[32];
		ClipInfo info;
		std::uint32_t checksum;
	};

	assert_sizeof(cLeafBrushNode_s, 0x20);
	assert_sizeof(cbrush_t, 0x40);
	assert_sizeof(ClipInfo, 0x70);
	assert_sizeof(cStaticModel_s, 0x60);
	assert_sizeof(DynEntityDefEffect, 0x20);
	assert_sizeof(DynEntityDef, 0x188);
	assert_sizeof(ClipMapTerrainPart, 0x50);
	assert_sizeof(ClipMapTerrain, 0xA8);
	assert_sizeof(ClipMap, 0x2D8);
	static_assert(offsetof(ClipMap, info) == 0x260);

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
		TTFDef* fallback;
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
		std::uint16_t unknown40;
		std::uint8_t textureCount;
		std::uint8_t samplerCount;
		MaterialTextureDef* textureTable;
		std::uint64_t* samplerTable;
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

	struct TextureComboMaterial
	{
		Material* material;
		std::uint64_t index;
	};

	struct TextureComboRecord
	{
		std::uint64_t unknown0;
		TextureComboMaterial* materials;
		std::uint32_t materialCount;
		GfxImage* image;
		char unknown20[0x10];
	};

	struct TextureComboImage
	{
		GfxImage* image;
		char unknown8[0x10];
	};

	struct TextureCombo
	{
		XHash name;
		TextureComboRecord* records;
		std::uint32_t recordCount;
		char unknown20[0x8];
		TextureComboImage images[5];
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

	struct GameMapHashTable
	{
		std::uint64_t unknown0;
		XHash hashes[2][0x8000];
		char unknown100008[0xE0000];
	};

	assert_sizeof(GameMapHashTable, 0x1E0008);

	struct GameMap
	{
		XHash name;
		GameMapData data;
		TacticalGrid* grid;
		GameMapHashTable* tables[2];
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

	struct KlfRecord // from the tilt on the T9 record
	{
		std::uint32_t flags;
		float scale;
		float pictureShare;
		float tilt;
		char unknown10[0x17C];
	};

	assert_sizeof(KlfRecord, 0x18C);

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
		std::uint64_t effectName; // FX_ELEM_TYPE_RUNNER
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
		std::uint8_t* unknown;
	};

	struct FxElemVelSample
	{
		char unknown0[0x60];
	};

	struct FxElemVisSample
	{
		char unknown0[0x30];
	};

	struct FxElemVisualState
	{
		std::uint32_t color;
		float rotationDelta;
		float rotationTotal;
		float size[2];
		float scale[3];
		float emissive;
		float unknown24;
		float lightRadius;
		float lightAngle;
		float unknown30;
	};

	struct FxElemRecord
	{
		FxElemVisualState base;
		FxElemVisualState amplitude;
	};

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
		std::uint64_t spawnSound;
		std::uint64_t followSound;
		std::uint64_t unknownC0;
		std::uint64_t effectOnImpact;
		std::uint64_t unknownD0;
		std::uint64_t effectOnDeath;
		char unknownE0[0x28];
		std::int32_t intervalMsec;
		std::int32_t spawnCount;
		FxIntRange spawnCountOneShot;
		std::int32_t flags;
		std::int32_t extraFlags;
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
		float unknown1B8[4];
		FxFloatRange emitDensity;
		FxFloatRange attachedDensity;
		float collMins[3];
		float collMaxs[3];
		float unknown1F0[6];
		float specularColor[3];
		float billboardPivot[2];
		float alphaDissolve;
		float zFeather;
		std::uint32_t unknown224;
		std::uint32_t falloffBeginAngle;
		std::uint32_t falloffEndAngle;
		std::uint32_t tintIndex;
		float spawnFrustumCullRadius;
		float unknown238[2];
		float windInfluence;
		float hdrScale;
		float levelsInputMin;
		float levelsInputMax;
		float levelsOutputMin;
		float levelsOutputMax;
		float desaturationAmount;
		std::uint32_t unknown25C;
		std::uint16_t spawnIntervalAtMaxWind;
		std::uint16_t lifespanAtMaxWind;
		FxElemType elemType;
		FxElemAtlas atlas;
		std::uint8_t unknown26D;
		std::uint8_t visualCount;
		std::uint8_t velSampleCount;
		std::uint8_t sample2Count;
		std::uint8_t sample3Count;
		std::uint8_t visSampleCount;
		std::uint8_t recordCount;
		std::uint8_t displacement;
		std::uint8_t lightingFrac;
		std::uint8_t depthMultiplier;
		std::uint8_t unknown277;
		std::uint8_t useOldHDRScale;
		char unknown279[0x7];
	};

	static_assert(offsetof(FxElemDef, spawnDelayMsec) == 0x120);
	static_assert(offsetof(FxElemDef, spawnOrigin) == 0x148);
	static_assert(offsetof(FxElemDef, collMins) == 0x1D8);
	static_assert(offsetof(FxElemDef, billboardPivot) == 0x214);
	static_assert(offsetof(FxElemDef, hdrScale) == 0x244);
	static_assert(offsetof(FxElemDef, useOldHDRScale) == 0x278);

	struct FxEffectDef
	{
		XHash name;
		std::uint32_t unknown10;
		std::uint32_t unknown14;
		std::uint32_t unknown18;
		std::int32_t msecLife;
		std::int32_t unknown20;
		std::uint16_t elemDefCounts[3];
		std::uint16_t unknown2A;
		std::uint32_t unknown2C;
		FxElemDef* elemDefs;
		char unknown38[0x68];
	};

	assert_sizeof(GfxBuffer, 0x40);
	assert_sizeof(KlfEntry, 0x2D8);
	assert_sizeof(FxElemDef, 0x280);

	struct AimTable
	{
		XHash name;
		char unknown10[0x320];
	};

	assert_sizeof(AimTable, 0x330);

	struct AIType
	{
		XHash name;
		const char* unknown10;
		XHash unknown18;
		char unknown28[0x10];
		Weapon* unknown38[4];
		char unknown58[0x760];
		Weapon* unknown7B8;
		Weapon* unknown7C0;
		Weapon* unknown7C8;
		Weapon* unknown7D0;
		char unknown7D8[0x8];
		Weapon* unknown7E0;
		char unknown7E8[0x18];
		XHash unknown800;
		XHash unknown810;
		XHash unknown820;
		scr_string_t unknown830;
		char unknown834[0x5C];
		FootstepTable* unknown890;
		char unknown898[0x8];
		SurfaceFxTable* unknown8A0;
		SurfaceFxTable* unknown8A8;
		char unknown8B0[0x48];
		XHash unknown8F8;
		char unknown908[0x18];
		ScriptBundle* unknown920;
		char unknown928[0xE0];
		Character* unknownA08[8];
		char unknownA48[0x8];
		BehaviorTree* unknownA50;
		AnimStateMachine* unknownA58;
		AnimSelectorTable* unknownA60;
		char unknownA68[0x8];
		AnimMappingTable* unknownA70[3];
		AimTable* unknownA88;
		ShootTable* unknownA90;
		ScriptBundle* unknownA98;
		ScriptBundle* unknownAA0[5];
		ScriptBundle* unknownAC8;
		ScriptBundle* unknownAD0;
		XHash unknownAD8;
		scr_string_t unknownAE8;
		char unknownAEC[0x4];
		ScriptBundle* unknownAF0;
		char unknownAF8[0x288];
		scr_string_t unknownD80;
		char unknownD84[0x24];
		XHash unknownDA8;
		char unknownDB8[0x8];
		XHash unknownDC0;
		XHash unknownDD0;
		ScriptBundle* unknownDE0;
		char unknownDE8[0x108];
		XHash unknownEF0;
	};

	assert_sizeof(AIType, 0xF00);

	struct AnimMappingTableUnknown10
	{
		XHash name;
		std::uint8_t (*unknown10)[0x10];
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(AnimMappingTableUnknown10, 0x20);

	struct AnimMappingTable
	{
		XHash name;
		AnimMappingTableUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(AnimMappingTable, 0x20);

	struct AnimSelectorTableUnknown10Unknown20
	{
		std::uint8_t (*unknown0)[0x18];
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(AnimSelectorTableUnknown10Unknown20, 0x10);

	struct AnimSelectorTableUnknown10
	{
		XHash name;
		std::uint8_t (*unknown10)[0x28];
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		AnimSelectorTableUnknown10Unknown20* unknown20;
		std::uint32_t unknown20Count;
		char unknown2C[0x34];
	};

	assert_sizeof(AnimSelectorTableUnknown10, 0x60);

	struct AnimSelectorTable
	{
		XHash name;
		AnimSelectorTableUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(AnimSelectorTable, 0x20);

	struct AnimStateMachineUnknown10
	{
		XHash name;
		char unknown10[0x8];
		std::uint32_t* unknown18;
		std::uint32_t unknown18Count;
		char unknown24[0x4];
	};

	assert_sizeof(AnimStateMachineUnknown10, 0x28);

	struct AnimStateMachineUnknown20
	{
		XHash name;
		XHash unknown10;
		char unknown20[0x10];
		XHash unknown30;
		XHash unknown40;
		XHash unknown50;
		XHash unknown60;
		XHash unknown70;
		XHash unknown80;
		XHash unknown90;
		XHash unknownA0;
		XHash unknownB0;
		std::uint32_t* unknownC0;
		std::uint32_t unknownC0Count;
		char unknownCC[0x4];
	};

	assert_sizeof(AnimStateMachineUnknown20, 0xD0);

	struct AnimStateMachine
	{
		XHash name;
		AnimStateMachineUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		AnimStateMachineUnknown20* unknown20;
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
		std::uint8_t (*unknown30)[0xB0];
		std::uint32_t unknown30Count;
		char unknown3C[0x4];
	};

	assert_sizeof(AnimStateMachine, 0x40);

	struct BehaviorStateMachineUnknown10Unknown0
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		XHash unknown30;
		XHash unknown40;
		XHash unknown50;
		scr_string_t unknown60;
		char unknown64[0x4];
		std::uint8_t (*unknown68)[0x28];
		std::uint32_t unknown68Count;
		char unknown74[0x4];
	};

	assert_sizeof(BehaviorStateMachineUnknown10Unknown0, 0x78);

	struct BehaviorStateMachine
	{
		XHash name;
		BehaviorStateMachineUnknown10Unknown0* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(BehaviorStateMachine, 0x20);

	struct BehaviorTreeUnknown10
	{
		XHash name;
		char unknown10[0x10];
		std::uint32_t* unknown20;
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
		BehaviorStateMachine* unknown30;
		XHash unknown38;
		XHash unknown48;
		scr_string_t unknown58;
		char unknown5C[0x4];
		XHash unknown60;
		XHash unknown70;
		XHash unknown80;
		XHash unknown90;
		char unknownA0[0x10];
	};

	assert_sizeof(BehaviorTreeUnknown10, 0xB0);

	struct BehaviorTree
	{
		XHash name;
		BehaviorTreeUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		std::uint32_t* unknown20;
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
	};

	assert_sizeof(BehaviorTree, 0x30);

	struct Character
	{
		XHash name;
		char unknown10[0x8];
		ScriptBundle* unknown18;
		ScriptBundle* unknown20;
		ScriptBundle* unknown28;
		ScriptBundle* unknown30;
		ScriptBundle* unknown38;
		ScriptBundle* unknown40;
		ScriptBundle* unknown48;
		ScriptBundle* unknown50;
		ScriptBundle* unknown58;
		ScriptBundle* unknown60;
		XModel* unknown68;
		XModelAlias* unknown70;
		XModel* unknown78;
		XModelAlias* unknown80;
		XModelAlias* unknown88;
		XModel* unknown90;
		XModelAlias* unknown98;
		XModel* unknownA0;
		XModelAlias* unknownA8;
		XModel* unknownB0;
		XModel* unknownB8;
		XModel* unknownC0;
		XModelAlias* unknownC8;
		XModel* unknownD0;
		XModelAlias* unknownD8;
		XModel* unknownE0;
		XModelAlias* unknownE8;
		XModel* unknownF0;
		XModelAlias* unknownF8;
		XModel* unknown100;
		XModelAlias* unknown108;
		XModel* unknown110;
		XModelAlias* unknown118;
		XModel* unknown120;
		XModelAlias* unknown128;
		XModel* unknown130;
		XModelAlias* unknown138;
		XModel* unknown140;
		XModelAlias* unknown148;
		XModel* unknown150;
		char unknown158[0x8];
		XModel* unknown160;
		char unknown168[0x8];
		XModel* unknown170;
		char unknown178[0x8];
		XModel* unknown180;
		char unknown188[0x8];
		XModel* unknown190;
		char unknown198[0x8];
		XModel* unknown1A0;
		char unknown1A8[0x8];
		XModel* unknown1B0;
		char unknown1B8[0x8];
		XModel* unknown1C0;
		char unknown1C8[0x8];
		XModel* unknown1D0;
		char unknown1D8[0x8];
		XModel* unknown1E0;
		char unknown1E8[0x8];
		XModel* unknown1F0;
		char unknown1F8[0x8];
		XModel* unknown200;
		char unknown208[0x8];
		XModel* unknown210;
		char unknown218[0x8];
		XModel* unknown220;
		char unknown228[0x8];
		XModel* unknown230;
		char unknown238[0x8];
		XModel* unknown240;
		char unknown248[0x8];
		XModel* unknown250;
		char unknown258[0x8];
		Ragdoll* unknown260;
		const char* unknown268;
		const char* unknown270;
		char unknown278[0x8];
	};

	assert_sizeof(Character, 0x280);

	struct ShootTable
	{
		XHash name;
		char unknown10[0x3E8];
	};

	assert_sizeof(ShootTable, 0x3F8);

	struct TacticalQuery
	{
		XHash name;
		char unknown10[0x10];
		const char* unknown20[9];
		char unknown68[0x548];
	};

	assert_sizeof(TacticalQuery, 0x5B0);

	struct XModelAlias
	{
		XHash name;
		XModel* unknown10[50];
	};

	assert_sizeof(XModelAlias, 0x1A0);

	struct BlackboardUnknown10
	{
		XHash name;
		std::uint32_t type;
		char unknown14[0x4];
		std::uint8_t* value;
		char unknown20[0x10];
		std::uint8_t (*unknown30)[0x10];
		std::uint32_t unknown30Count;
		char unknown3C[0xC];
	};

	assert_sizeof(BlackboardUnknown10, 0x48);

	struct Blackboard
	{
		XHash name;
		BlackboardUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(Blackboard, 0x20);

	struct CinematicCamera
	{
		XHash name;
		char unknown10[0x68];
	};

	assert_sizeof(CinematicCamera, 0x78);

	struct CinematicSequenceUnknown10
	{
		CinematicCamera* unknown0;
		char unknown8[0x8];
		XHash unknown10;
		XHash unknown20;
		char unknown30[0x10];
	};

	assert_sizeof(CinematicSequenceUnknown10, 0x40);

	struct CinematicSequence
	{
		XHash name;
		CinematicSequenceUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(CinematicSequence, 0x20);

	struct HighlightReelInfoDefinesUnknown18Unknown90
	{
		CinematicSequence* unknown0;
		char unknown8[0x8];
	};

	assert_sizeof(HighlightReelInfoDefinesUnknown18Unknown90, 0x10);

	struct HighlightReelInfoDefinesUnknown18
	{
		char unknown0[0x8];
		XHash unknown8;
		XHash unknown18;
		XHash unknown28;
		XHash unknown38;
		char unknown48[0x8];
		XHash unknown50;
		char unknown60[0x28];
		std::uint32_t unknown90Count;
		char unknown8C[0x4];
		HighlightReelInfoDefinesUnknown18Unknown90* unknown90;
		std::uint32_t unknownA0Count;
		char unknown9C[0x4];
		std::uint8_t (*unknownA0)[0x28];
	};

	assert_sizeof(HighlightReelInfoDefinesUnknown18, 0xA8);

	struct HighlightReelInfoDefinesUnknown20Unknown0Unknown90
	{
		CinematicSequence* unknown0;
		char unknown8[0x8];
	};

	assert_sizeof(HighlightReelInfoDefinesUnknown20Unknown0Unknown90, 0x10);

	struct HighlightReelInfoDefinesUnknown20Unknown0
	{
		char unknown0[0x8];
		XHash unknown8;
		XHash unknown18;
		XHash unknown28;
		XHash unknown38;
		char unknown48[0x8];
		XHash unknown50;
		char unknown60[0x28];
		std::uint32_t unknown90Count;
		char unknown8C[0x4];
		HighlightReelInfoDefinesUnknown20Unknown0Unknown90* unknown90;
		std::uint32_t unknownA0Count;
		char unknown9C[0x4];
		std::uint8_t (*unknownA0)[0x28];
	};

	assert_sizeof(HighlightReelInfoDefinesUnknown20Unknown0, 0xA8);

	struct HighlightReelInfoDefinesUnknown20
	{
		HighlightReelInfoDefinesUnknown20Unknown0* unknown0;
	};

	assert_sizeof(HighlightReelInfoDefinesUnknown20, 0x8);

	struct HighlightReelInfoDefines
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		HighlightReelInfoDefinesUnknown18* unknown18;
		HighlightReelInfoDefinesUnknown20* unknown20;
	};

	assert_sizeof(HighlightReelInfoDefines, 0x28);

	struct HighlightReelValueTable
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint64_t* unknown18;
	};

	assert_sizeof(HighlightReelValueTable, 0x20);

	struct SpectateCameraUnknown18Unknown40
	{
		CinematicCamera* unknown0;
		char unknown8[0x8];
	};

	assert_sizeof(SpectateCameraUnknown18Unknown40, 0x10);

	struct SpectateCameraUnknown18
	{
		XHash name;
		XHash unknown10;
		char unknown20[0x10];
		std::uint32_t unknown40Count;
		std::uint32_t unknown48Count;
		char unknown38[0x8];
		SpectateCameraUnknown18Unknown40* unknown40;
		std::uint8_t (*unknown48)[0xC];
	};

	assert_sizeof(SpectateCameraUnknown18, 0x50);

	struct SpectateCamera
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		SpectateCameraUnknown18* unknown18;
	};

	assert_sizeof(SpectateCamera, 0x20);

	struct DDLFileUnknown10Unknown20
	{
		XHash name;
		char unknown10[0x4];
		std::uint32_t unknown18Count;
		std::uint8_t (*unknown18)[0x28];
		std::uint8_t (*unknown20)[0x10];
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
		std::uint8_t (*unknown30)[0x10];
		std::uint32_t unknown30Count;
		char unknown3C[0x4];
	};

	assert_sizeof(DDLFileUnknown10Unknown20, 0x40);

	struct DDLFileUnknown10Unknown28
	{
		XHash name;
		std::uint8_t (*unknown10)[0x10];
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		std::uint8_t (*unknown20)[0x10];
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
	};

	assert_sizeof(DDLFileUnknown10Unknown28, 0x30);

	struct DDLFileUnknown10
	{
		XHash name;
		char unknown10[0x10];
		DDLFileUnknown10Unknown20* unknown20;
		DDLFileUnknown10Unknown28* unknown28;
		DDLFileUnknown10* unknown30;
		char unknown38[0x8];
		std::uint32_t unknown20Count;
		std::uint32_t unknown28Count;
		char unknown48[0x10];
	};

	assert_sizeof(DDLFileUnknown10, 0x58);

	struct DDLFile
	{
		XHash name;
		DDLFileUnknown10* unknown10;
	};

	assert_sizeof(DDLFile, 0x18);

	struct ZBarrierUnknownC0
	{
		XModel* unknown0;
		XModel* unknown8;
		XModel* unknown10;
		XHash unknown18;
		XHash unknown28;
		XHash unknown38;
		XHash unknown48;
		FxEffectDef* unknown58;
		FxEffectDef* unknown60;
		char unknown68[0x18];
		XHash unknown80;
		XHash unknown90;
		XHash unknownA0;
		char unknownB0[0x10];
	};

	assert_sizeof(ZBarrierUnknownC0, 0xC0);

	struct ZBarrier
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		XHash unknown30;
		XHash unknown40;
		XHash unknown50;
		char unknown60[0x30];
		XHash unknown90;
		XHash unknownA0;
		char unknownB0[0x8];
		XModel* unknownB8;
		ZBarrierUnknownC0 unknownC0[6];
	};

	assert_sizeof(ZBarrier, 0x540);

	struct BallisticDesc
	{
		XHash name;
		char unknown10[0x18];
	};

	assert_sizeof(BallisticDesc, 0x28);

	struct Beam
	{
		XHash name;
		Material* unknown10;
		Material* unknown18;
		char unknown20[0x48];
		std::uint64_t* unknown68;
		std::uint32_t unknown68Count;
		char unknown74[0xC];
		std::uint64_t* unknown80;
		std::uint32_t unknown80Count;
		char unknown8C[0x34];
		std::uint64_t* unknownC0;
		std::uint32_t unknownC0Count;
		char unknownCC[0xC];
		std::uint64_t* unknownD8;
		std::uint32_t unknownD8Count;
		char unknownE4[0x3C];
		std::uint64_t* unknown120;
		std::uint32_t unknown120Count;
		char unknown12C[0xC];
		std::uint64_t* unknown138;
		std::uint32_t unknown138Count;
		char unknown144[0x24];
		std::uint64_t* unknown168;
		std::uint32_t unknown168Count;
		char unknown174[0xC];
		std::uint64_t* unknown180;
		std::uint32_t unknown180Count;
		char unknown18C[0xC];
		std::uint64_t* unknown198;
		std::uint32_t unknown198Count;
		char unknown1A4[0xC];
		std::uint64_t* unknown1B0;
		std::uint32_t unknown1B0Count;
		char unknown1BC[0x44];
		std::uint64_t* unknown200;
		std::uint32_t unknown200Count;
		char unknown20C[0x4];
		std::uint64_t* unknown210;
		std::uint32_t unknown210Count;
		char unknown21C[0x1DC];
		FxEffectDef* unknown3F8;
		FxEffectDef* unknown400;
		FxEffectDef* unknown408;
		FxEffectDef* unknown410;
		FxEffectDef* unknown418;
		FxEffectDef* unknown420;
		char unknown428[0x10];
		XHash unknown438;
		XHash unknown448;
		char unknown458[0x18];
		std::uint64_t* unknown470;
		std::uint32_t unknown470Count;
		char unknown47C[0xC];
		std::uint64_t* unknown488;
		std::uint32_t unknown488Count;
		char unknown494[0xC];
		std::uint64_t* unknown4A0;
		std::uint32_t unknown4A0Count;
		char unknown4AC[0xC];
		std::uint64_t* unknown4B8;
		std::uint32_t unknown4B8Count;
		char unknown4C4[0x14];
	};

	assert_sizeof(Beam, 0x4D8);

	struct FlameTable
	{
		char unknown0[0x1B0];
		XHash unknown1B0;
		Material* unknown1C0;
		Material* unknown1C8;
		Material* unknown1D0;
		Material* unknown1D8;
		Material* unknown1E0;
		Material* unknown1E8;
		Material* unknown1F0;
		Material* unknown1F8;
		XHash unknown200;
		XHash unknown210;
		XHash unknown220;
		XHash unknown230;
	};

	assert_sizeof(FlameTable, 0x240);

	struct Laser
	{
		XHash name;
		Material* unknown10;
		char unknown18[0x28];
		FxEffectDef* unknown40;
		char unknown48[0x30];
	};

	assert_sizeof(Laser, 0x78);

	struct ShellShock
	{
		XHash name;
		scr_string_t unknown10;
		char unknown14[0x2C];
		XHash unknown40;
		XHash unknown50;
		XHash unknown60;
		const char* unknown70;
		char unknown78[0x28];
		const char* unknownA0;
		char unknownA8[0x18];
	};

	assert_sizeof(ShellShock, 0xC0);

	struct StatusEffectUnknown30
	{
		char unknown0[0x10];
		XHash unknown10;
		XHash unknown20;
		XHash unknown30;
		PostFxBundle* unknown40;
		PostFxBundle* unknown48;
		TagFx* unknown50;
		TagFx* unknown58;
		TagFx* unknown60;
		char unknown68[0x8];
		ScriptBundle* unknown70;
		char unknown78[0x20];
		RumbleInfo* unknown98;
		char unknownA0[0x30];
		Gesture* unknownD0;
		GestureTable* unknownD8;
	};

	assert_sizeof(StatusEffectUnknown30, 0xE0);

	struct StatusEffectUnknown1E8
	{
		FxEffectDef* unknown0;
		FxEffectDef* unknown8;
		char unknown10[0x10];
	};

	assert_sizeof(StatusEffectUnknown1E8, 0x20);

	struct StatusEffect
	{
		XHash name;
		StatusEffect* unknown10;
		char unknown18[0x8];
		const char* unknown20;
		ShellShock* unknown28;
		StatusEffectUnknown30 unknown30;
		char unknown110[0x8];
		XHash unknown118;
		XHash unknown128;
		XHash unknown138;
		char unknown148[0x58];
		XHash unknown1A0;
		GfxImage* unknown1B0;
		char unknown1B8[0x30];
		StatusEffectUnknown1E8 unknown1E8;
		std::uint64_t* unknown208;
		std::uint32_t unknown208Count;
		char unknown214[0x3C];
	};

	assert_sizeof(StatusEffect, 0x250);

	struct TagFxUnknown18
	{
		FxEffectDef* unknown0;
		FxEffectDef* unknown8[12];
		char unknown68[0x10];
	};

	assert_sizeof(TagFxUnknown18, 0x78);

	struct TagFx
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		TagFxUnknown18* unknown18;
	};

	assert_sizeof(TagFx, 0x20);

	struct Tracer
	{
		XHash name;
		char unknown10[0x8];
		Material* unknown18;
		char unknown20[0x90];
		Beam* unknownB0;
		char unknownB8[0x10];
		std::uint64_t* unknownC8;
		std::uint32_t unknownC8Count;
		char unknownD4[0x4];
	};

	assert_sizeof(Tracer, 0xD8);

	struct VehicleFxDef
	{
		XHash name;
		char unknown10[0x10];
		FxEffectDef* unknown20[40];
		FxEffectDef* unknown160[40];
		FxEffectDef* unknown2A0[40];
	};

	assert_sizeof(VehicleFxDef, 0x3E0);

	struct FxLibraryVolume
	{
		XHash name;
		std::uint64_t unknown18Count;
		std::uint8_t (*unknown18)[0x10];
		std::uint64_t unknown28Count;
		std::uint8_t (*unknown28)[0x10];
		std::uint64_t unknown38Count;
		std::uint8_t (*unknown38)[0x10];
		std::uint64_t unknown48Count;
		std::uint8_t (*unknown48)[0x30];
		std::uint64_t unknown58Count;
		std::uint32_t* unknown58;
		std::uint64_t unknown68Count;
		std::uint64_t* unknown68;
		std::uint64_t unknown78Count;
		std::uint32_t* unknown78;
		std::uint64_t unknown88Count;
		std::uint32_t* unknown88;
		std::uint64_t unknown98Count;
		Material** unknown98;
		std::uint64_t unknownA8Count;
		GfxImage** unknownA8;
		std::uint64_t unknownB8Count;
		std::uint8_t (*unknownB8)[0x10];
		std::uint64_t unknownC8Count;
		std::uint64_t* unknownC8;
		char unknownD0[0x160];
		std::uint32_t unknown240Count;
		std::uint32_t unknown248Count;
		std::uint32_t unknown250Count;
		std::uint32_t unknown258Count;
		std::uint8_t* unknown240;
		std::uint8_t* unknown248;
		std::uint8_t* unknown250;
		std::uint8_t* unknown258;
		char unknown260[0xC00];
	};

	assert_sizeof(FxLibraryVolume, 0xE60);

	struct LightingUnknown18UnknownEA0Unknown70Unknown58
	{
		char unknown0[0x10];
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint16_t* unknown18;
		GfxImage* unknown20;
		char unknown28[0x8];
	};

	assert_sizeof(LightingUnknown18UnknownEA0Unknown70Unknown58, 0x30);

	struct LightingUnknown18UnknownEA0Unknown70
	{
		StreamKey* unknown0;
		std::uint32_t* unknown8;
		std::uint32_t* unknown10;
		char unknown18[0x4];
		std::uint32_t unknown8Count;
		char unknown20[0x38];
		LightingUnknown18UnknownEA0Unknown70Unknown58* unknown58;
		GfxBuffer* unknown60;
		LightingUnknown18UnknownEA0Unknown70Unknown58* unknown68;
	};

	assert_sizeof(LightingUnknown18UnknownEA0Unknown70, 0x70);

	struct LightingUnknown18UnknownEA0
	{
		char unknown0[0x70];
		LightingUnknown18UnknownEA0Unknown70* unknown70;
		char unknown78[0x8];
	};

	assert_sizeof(LightingUnknown18UnknownEA0, 0x80);

	struct LightingUnknown18Unknown10E0Unknown20
	{
		std::uint64_t unknown8Count;
		std::uint8_t* unknown8;
		std::uint64_t unknown18Count;
		std::uint32_t* unknown18;
		std::uint64_t unknown28Count;
		std::uint32_t* unknown28;
	};

	assert_sizeof(LightingUnknown18Unknown10E0Unknown20, 0x30);

	struct LightingPixelData
	{
		XHash name;
		std::uint64_t unknown10;
		std::uint64_t streamKey;
		char unknown20[0x19];
		bool streaming;
		char unknown3A[0x2];
		std::uint32_t size;
		std::uint8_t* data;
	};

	assert_sizeof(LightingPixelData, 0x48);

	struct LightingUnknown18Unknown13A8Unknown8Unknown40
	{
		char unknown0[0x3C];
		std::uint32_t unknown40Count;
		std::uint8_t (*unknown40)[0x10];
		char unknown48[0x8];
	};

	assert_sizeof(LightingUnknown18Unknown13A8Unknown8Unknown40, 0x50);

	struct LightingUnknown18Unknown13A8Unknown8
	{
		char unknown0[0x2C];
		std::uint16_t unknown2C;
		std::uint16_t unknown2E;
		std::uint16_t unknown38Count;
		std::uint16_t unknown40Count;
		char unknown34[0x4];
		std::uint8_t (*unknown38)[0xC];
		LightingUnknown18Unknown13A8Unknown8Unknown40* unknown40;
		char unknown48[0x8];
	};

	assert_sizeof(LightingUnknown18Unknown13A8Unknown8, 0x50);

	struct LightingUnknown18Unknown13A8
	{
		std::uint32_t unknown8Count;
		char unknown4[0x4];
		LightingUnknown18Unknown13A8Unknown8* unknown8;
		char unknown10[0x18];
		std::uint32_t unknown30Count;
		std::uint32_t unknown38Count;
		std::uint64_t* unknown30;
		std::uint32_t* unknown38;
	};

	assert_sizeof(LightingUnknown18Unknown13A8, 0x40);

	struct LightingAtmosphere
	{
		float unitsToMeters;
		float groundRadius;
		float topRadius;
		float altitudeOffset;
		char unknown10[0x10];
		float rayleighHeight;
		float mieHeight;
		char unknown28[0xA4];
		float rayleighExtinction[9];
		float mieExtinction;
		char unknownF4[0x28];
		float wavelengthToXyz[9][3];
		float xyzToRgb[3][3];
	};

	assert_sizeof(LightingAtmosphere, 0x1AC);

	struct LightingState // the BO3 GfxGlobalLightSettings with the air of T9
	{
		float sunPitch;
		float sunYaw;
		float sunColor[3];
		float sunIntensity;
		float sunSpecularScale;
		float sunPenumbra;
		char skyboxModel[64];
		bool sunShadow;
		char unknown61[0x7];
		float exposureBias;
		float exposureEvMin;
		float exposureEvMax;
		char unknown74[0x88];
		LightingAtmosphere air;
		float medium[17]; // height, fall-off, distance, samples, scattering, g, absorption, sun factor, ambient, ambient cut
		char unknown2EC[0x50];
		float groundFog[10]; // start, height, distance, fall-off, unknown, sky fall-off, sky floor, colour
		char unknown364[0x30];
	};

	assert_sizeof(LightingState, 0x394);

	struct LightingReflectionProbe
	{
		float exposure;
		float avgCubeColor[3];
		float volumeCoordMul[3];
		float volumeCoordAdd[3];
		std::uint16_t firstBlend;
		std::uint16_t numBlends;
		std::uint8_t config[0x108];
		float exploderFade[2];
		bool exploderDisabled[2];
		std::int32_t umbraId;
	};

	assert_sizeof(LightingReflectionProbe, 0x144);

	struct LightingProbeGroup
	{
		std::uint64_t imageCount;
		GfxImage** images;
		LightingReflectionProbe* probes;
		std::uint8_t (*blends)[0x25C];
		LightingUnknown18Unknown10E0Unknown20 occlusion;
		std::uint32_t localProbeCount;
		std::uint32_t blendCount;
	};

	assert_sizeof(LightingProbeGroup, 0x58);

	struct LightingSky
	{
		XModel* model;
		char unknown8[0x10];
		GfxImage* image;
		Klf* flare;
	};

	assert_sizeof(LightingSky, 0x28);

	struct LightingProbeVolume
	{
		GfxImage* images[3];
		LightingPixelData* pixelData;
		std::uint64_t unknown28Count;
		std::uint32_t* unknown28;
	};

	assert_sizeof(LightingProbeVolume, 0x30);

	struct LightingVolume
	{
		char unknown0[0x10];
		float sunShadowDistance;
		char unknown14[0x3C];
		LightingState states[4];
		LightingUnknown18UnknownEA0 unknownEA0[4];
		std::uint32_t unknown10A8Count;
		char unknown10A4[0x4];
		std::uint16_t* unknown10A8;
		LightingUnknown18Unknown10E0Unknown20 unknown10B0;
		LightingProbeGroup groups[4];
		LightingProbeVolume probeVolumes[4];
		char unknown1300[0x8];
		LightingSky skies[4];
		LightingUnknown18Unknown13A8 unknown13A8[4];
		char unknown14A8[0x18];
	};

	assert_sizeof(LightingVolume, 0x14C0);

	struct LightingUnknown30
	{
		GfxImage* unknown0;
		GfxImage* unknown8;
		GfxImage* unknown10;
	};

	assert_sizeof(LightingUnknown30, 0x18);

	struct LightingUnknown98Unknown10
	{
		char unknown0[0x60];
		LightingUnknown18UnknownEA0Unknown70* unknown60;
		char unknown68[0x8];
	};

	assert_sizeof(LightingUnknown98Unknown10, 0x70);

	struct LightingUnknown98
	{
		char unknown0[0x10];
		LightingUnknown98Unknown10 unknown10[4];
	};

	assert_sizeof(LightingUnknown98, 0x1D0);

	struct LightingUnknownF8
	{
		char unknown0[0x50];
		GfxImage* unknown50;
		GfxImage* unknown58;
		GfxImage* unknown60;
		GfxImage* unknown68;
		GfxImage* unknown70;
		GfxImage* unknown78;
	};

	assert_sizeof(LightingUnknownF8, 0x80);

	struct LightingUnknown118
	{
		char unknown0[0x28];
		std::uint64_t unknown30Count;
		std::uint32_t* unknown30;
	};

	assert_sizeof(LightingUnknown118, 0x38);

	struct LightingUnknown178
	{
		GfxImage* unknown0;
		GfxImage* unknown8;
		GfxImage* unknown10;
		GfxImage* unknown18;
		char unknown20[0x60];
	};

	assert_sizeof(LightingUnknown178, 0x80);

	struct Lighting
	{
		XHash name;
		std::uint32_t volumeCount;
		char unknown14[0x4];
		LightingVolume* volumes;
		std::uint32_t unknown28Count;
		char unknown24[0x4];
		std::uint8_t (*unknown28)[0x10];
		LightingUnknown30 unknown30[4];
		std::uint32_t unknown98Count;
		char unknown94[0x4];
		LightingUnknown98* unknown98;
		std::uint32_t unknownA8Count;
		char unknownA4[0x4];
		std::uint8_t (*unknownA8)[0x10];
		std::uint32_t unknownB8Count;
		char unknownB4[0x4];
		std::uint8_t (*unknownB8)[0x6C];
		std::uint32_t unknownC8Count;
		char unknownC4[0x4];
		std::uint8_t (*unknownC8)[0x10];
		std::uint32_t unknownD8Count;
		char unknownD4[0x4];
		std::uint8_t (*unknownD8)[0x270];
		std::uint32_t unknownE8Count;
		char unknownE4[0x4];
		std::uint8_t (*unknownE8)[0x10];
		std::uint32_t unknownF8Count;
		char unknownF4[0x4];
		LightingUnknownF8* unknownF8;
		std::uint32_t unknown108Count;
		char unknown104[0x4];
		std::uint8_t (*unknown108)[0x10];
		std::uint64_t unknown118Count;
		LightingUnknown118* unknown118;
		std::uint64_t unknown128Count;
		std::uint8_t (*unknown128)[0x10];
		std::uint32_t unknown138Count;
		char unknown134[0x4];
		std::uint8_t (*unknown138)[0x90];
		char unknown140[0x18];
		std::uint32_t unknown160Count;
		char unknown15C[0x4];
		std::uint8_t (*unknown160)[0x168];
		std::uint32_t unknown170Count;
		char unknown16C[0x4];
		std::uint8_t (*unknown170)[0x10];
		LightingUnknown178 unknown178;
	};

	assert_sizeof(Lighting, 0x1F8);

	struct CustomizationtableFeimages
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint8_t* unknown18;
	};

	assert_sizeof(CustomizationtableFeimages, 0x20);

	struct DrawnodesUnknown18
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		char unknown30[0x8];
		XHash unknown38;
		char unknown48[0x8];
		XHash unknown50;
		std::uint64_t unknown68Count;
		std::uint8_t (*unknown68)[0x10];
		std::uint64_t unknown78Count;
		std::uint8_t (*unknown78)[0x10];
		char unknown80[0x8];
	};

	assert_sizeof(DrawnodesUnknown18, 0x88);

	struct Drawnodes
	{
		XHash name;
		std::uint64_t unknown18Count;
		DrawnodesUnknown18* unknown18;
	};

	assert_sizeof(Drawnodes, 0x20);

	struct Feature
	{
		XHash name;
		XHash unknown10;
	};

	assert_sizeof(Feature, 0x20);

	struct FlowgraphUnknown10Unknown28Unknown28
	{
		const char* unknown0;
		const char* unknown8;
	};

	assert_sizeof(FlowgraphUnknown10Unknown28Unknown28, 0x10);

	struct FlowgraphUnknown10Unknown28
	{
		XHash name;
		XHash unknown10;
		std::uint32_t type;
		char unknown24[0x4];
		FlowgraphUnknown10Unknown28Unknown28 value;
	};

	assert_sizeof(FlowgraphUnknown10Unknown28, 0x38);

	struct FlowgraphUnknown10
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		FlowgraphUnknown10Unknown28* unknown28;
		std::uint32_t unknown28Count;
		char unknown34[0x4];
		std::uint8_t (*unknown38)[0x20];
		std::uint32_t unknown38Count;
		char unknown44[0x4];
	};

	assert_sizeof(FlowgraphUnknown10, 0x48);

	struct Flowgraph
	{
		XHash name;
		FlowgraphUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		std::uint8_t (*unknown20)[0x10];
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
	};

	assert_sizeof(Flowgraph, 0x30);

	struct HierarchicaltasknetworkUnknown10
	{
		XHash name;
		char unknown10[0x8];
		std::uint32_t* unknown18;
		std::uint32_t unknown18Count;
		char unknown24[0x4];
		std::uint8_t (*unknown28)[0x28];
		std::uint32_t unknown28Count;
		char unknown34[0x4];
	};

	assert_sizeof(HierarchicaltasknetworkUnknown10, 0x38);

	struct Hierarchicaltasknetwork
	{
		XHash name;
		HierarchicaltasknetworkUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(Hierarchicaltasknetwork, 0x20);

	struct Highlightreelstarlevels
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint64_t* unknown18;
	};

	assert_sizeof(Highlightreelstarlevels, 0x20);

	struct Luafiledebug
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint8_t* unknown18;
	};

	assert_sizeof(Luafiledebug, 0x20);

	struct Maptableentrylevelassets
	{
		XHash name;
		char unknown10[0x4];
		std::uint32_t unknown18Count;
		std::uint32_t* unknown18;
		GfxImage* unknown20;
		GfxImage* unknown28;
		GfxImage* unknown30;
		std::uint32_t unknown40Count;
		char unknown3C[0x4];
		GfxImage** unknown40;
		ScriptBundleObject unknown48;
	};

	assert_sizeof(Maptableentrylevelassets, 0x68);

	struct Maptableloadingimages
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		GfxImage** unknown18;
		char unknown20[0x8];
	};

	assert_sizeof(Maptableloadingimages, 0x28);

	struct Maptablepreviewimages
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		GfxImage** unknown18;
		char unknown20[0x8];
	};

	assert_sizeof(Maptablepreviewimages, 0x28);

	struct PlaylistglobalsettingsUnknown18Unknown30
	{
		XHash name;
		const char* unknown10;
	};

	assert_sizeof(PlaylistglobalsettingsUnknown18Unknown30, 0x18);

	struct PlaylistglobalsettingsUnknown18
	{
		char unknown0[0x8];
		XHash unknown8;
		const char* unknown18;
		char unknown20[0x8];
		std::uint32_t unknown30Count;
		char unknown2C[0x4];
		PlaylistglobalsettingsUnknown18Unknown30* unknown30;
		std::uint32_t unknown40Count;
		char unknown3C[0x4];
		std::uint8_t (*unknown40)[0x18];
		char unknown48[0x8];
	};

	assert_sizeof(PlaylistglobalsettingsUnknown18, 0x50);

	struct Playlistglobalsettings
	{
		char unknown0[0x8];
		XHash unknown8;
		PlaylistglobalsettingsUnknown18* unknown18;
		std::uint32_t unknown18Count;
		char unknown24[0x4];
	};

	assert_sizeof(Playlistglobalsettings, 0x28);

	struct Scriptparsetreedbg
	{
		XHash name;
		std::uint32_t unknown18Count;
		std::uint32_t unknown20Count;
		std::uint8_t* unknown18;
		std::uint8_t* unknown20;
	};

	assert_sizeof(Scriptparsetreedbg, 0x28);

	struct NavMesh
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint8_t* unknown18;
		std::uint32_t unknown28Count;
		char unknown24[0x4];
		std::uint8_t* unknown28;
		std::uint32_t unknown38Count;
		char unknown34[0x4];
		std::uint8_t* unknown38;
		std::uint32_t unknown48Count;
		char unknown44[0x4];
		std::uint8_t* unknown48;
		std::uint32_t unknown58Count;
		char unknown54[0x4];
		std::uint8_t* unknown58;
		std::uint32_t unknown68Count;
		char unknown64[0x4];
		std::uint8_t (*unknown68)[0xC];
		char unknown70[0x8];
	};

	assert_sizeof(NavMesh, 0x78);

	struct CharacterBodyTypeUnknown138
	{
		std::uint32_t* unknown0;
		std::uint16_t* unknown8;
		std::uint16_t unknown0Count;
		std::uint16_t unknown8Count;
		char unknown14[0x4];
	};

	assert_sizeof(CharacterBodyTypeUnknown138, 0x18);

	struct CharacterBodyTypeUnknown150
	{
		std::uint32_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(CharacterBodyTypeUnknown150, 0x10);

	struct CharacterBodyType
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		XHash unknown30;
		ScriptBundle* unknown40;
		const char* unknown48;
		GfxImage* unknown50;
		GfxImage* unknown58;
		GfxImage* unknown60;
		GfxImage* unknown68;
		GfxImage* unknown70;
		GfxImage* unknown78;
		GfxImage* unknown80;
		GfxImage* unknown88;
		GfxImage* unknown90;
		GfxImage* unknown98;
		GfxImage* unknownA0;
		std::uint32_t unknownB0Count;
		char unknownAC[0x4];
		PlayerOutfit** unknownB0;
		char unknownB8[0x10];
		ScriptBundleObject unknownC8;
		PlayerSoundsTable* unknownE8;
		PlayerFxTable* unknownF0;
		TagFx* unknownF8;
		FootstepTable* unknown100;
		FootstepTable* unknown108;
		FootstepTable* unknown110;
		FootstepTable* unknown118;
		FootstepTable* unknown120;
		XModel* unknown128;
		XModel* unknown130;
		CharacterBodyTypeUnknown138 unknown138;
		CharacterBodyTypeUnknown150* unknown150;
	};

	assert_sizeof(CharacterBodyType, 0x158);

	struct CharMixer
	{
		XHash name;
		XModel* unknown10;
	};

	assert_sizeof(CharMixer, 0x18);

	struct CustomizationTableUnknown18Unknown0
	{
		char unknown0[0x8];
		PlayerRoleTemplate* unknown8;
	};

	assert_sizeof(CustomizationTableUnknown18Unknown0, 0x10);

	struct CustomizationTableUnknown18
	{
		CustomizationTableUnknown18Unknown0* unknown0;
	};

	assert_sizeof(CustomizationTableUnknown18, 0x8);

	struct CustomizationTableUnknown28
	{
		XHash name;
		XHash unknown10;
		GfxImage* unknown20;
		XModel* unknown28;
		char unknown30[0x8];
		CharMixer* unknown38;
		ScriptBundleObject unknown40;
	};

	assert_sizeof(CustomizationTableUnknown28, 0x60);

	struct CustomizationTable
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		CustomizationTableUnknown18* unknown18;
		std::uint32_t unknown28Count;
		char unknown24[0x4];
		CustomizationTableUnknown28* unknown28;
	};

	assert_sizeof(CustomizationTable, 0x30);

	struct MotionMatchingInput
	{
		XHash name;
		char unknown10[0x198];
	};

	assert_sizeof(MotionMatchingInput, 0x1A8);

	struct PlayerAnimationUnknown30Unknown10
	{
		std::uint32_t unknown8Count;
		char unknown4[0x4];
		std::uint64_t* unknown8;
		std::uint32_t* unknown10;
		std::uint32_t* unknown18;
		std::uint16_t unknown10Count;
		char unknown22[0x6];
	};

	assert_sizeof(PlayerAnimationUnknown30Unknown10, 0x28);

	struct PlayerAnimationUnknown30
	{
		const char* unknown0;
		std::uint32_t unknown10Count;
		char unknownC[0x4];
		PlayerAnimationUnknown30Unknown10* unknown10;
	};

	assert_sizeof(PlayerAnimationUnknown30, 0x18);

	struct PlayerAnimation
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint32_t* unknown18;
		std::uint8_t (*unknown20)[0x10];
		std::uint32_t unknown30Count;
		char unknown2C[0x4];
		PlayerAnimationUnknown30* unknown30;
		std::uint32_t unknown40Count;
		char unknown3C[0x4];
		PlayerAnimationUnknown30* unknown40;
		char unknown48[0x18];
	};

	assert_sizeof(PlayerAnimation, 0x60);

	struct PlayerFxTable
	{
		XHash name;
		SurfaceFxTable* unknown10;
		SurfaceFxTable* unknown18;
		SurfaceFxTable* unknown20;
		SurfaceFxTable* unknown28;
		SurfaceFxTable* unknown30;
		SurfaceFxTable* unknown38;
		SurfaceFxTable* unknown40;
		FxEffectDef* unknown48;
		FxEffectDef* unknown50;
		FxEffectDef* unknown58;
		SurfaceFxTable* unknown60;
		SurfaceFxTable* unknown68;
		SurfaceFxTable* unknown70;
		FxEffectDef* unknown78;
		FxEffectDef* unknown80;
		FxEffectDef* unknown88;
		FxEffectDef* unknown90;
		FxEffectDef* unknown98;
		FxEffectDef* unknownA0;
	};

	assert_sizeof(PlayerFxTable, 0xA8);

	struct PlayerMovementTunables
	{
		XHash name;
		char unknown10[0x50];
	};

	assert_sizeof(PlayerMovementTunables, 0x60);

	struct PlayerOutfitUnknown68
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		GfxImage* unknown28;
		ScriptBundle* unknown30;
		XModel* unknown38;
		std::uint32_t unknown48Count;
		char unknown44[0x4];
		Material** unknown48;
		char unknown50[0x8];
	};

	assert_sizeof(PlayerOutfitUnknown68, 0x58);

	struct PlayerOutfitUnknown78
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		GfxImage* unknown28;
		XModel* unknown30;
		std::uint32_t unknown40Count;
		char unknown3C[0x4];
		Material** unknown40;
		char unknown48[0x4];
		std::uint32_t unknown50Count;
		Material** unknown50;
		char unknown58[0x8];
	};

	assert_sizeof(PlayerOutfitUnknown78, 0x60);

	struct PlayerOutfitUnknown88
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		GfxImage* unknown28;
		ScriptBundle* unknown30;
		XModel* unknown38[7];
		char unknown70[0x8];
	};

	assert_sizeof(PlayerOutfitUnknown88, 0x78);

	struct PlayerOutfitUnknown98
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		GfxImage* unknown28;
		XModel* unknown30[14];
		char unknownA0[0x8];
	};

	assert_sizeof(PlayerOutfitUnknown98, 0xA8);

	struct PlayerOutfitUnknownA8
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		GfxImage* unknown28;
		ScriptBundle* unknown30;
		XModel* unknown38[7];
		char unknown70[0x8];
	};

	assert_sizeof(PlayerOutfitUnknownA8, 0x78);

	struct PlayerOutfitUnknownB8Unknown58
	{
		Material* unknown0;
		Material* unknown8;
		GfxImage* unknown10;
	};

	assert_sizeof(PlayerOutfitUnknownB8Unknown58, 0x18);

	struct PlayerOutfitUnknownB8Unknown68Unknown0
	{
		Material* unknown0;
		char unknown8[0x20];
		GfxImage* unknown28;
		char unknown30[0x10];
	};

	assert_sizeof(PlayerOutfitUnknownB8Unknown68Unknown0, 0x40);

	struct PlayerOutfitUnknownB8Unknown68
	{
		PlayerOutfitUnknownB8Unknown68Unknown0* unknown0;
		std::uint64_t* unknown8;
		std::uint8_t unknown8Count;
		char unknown11[0x7];
	};

	assert_sizeof(PlayerOutfitUnknownB8Unknown68, 0x18);

	struct PlayerOutfitUnknownB8
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		XHash unknown28;
		GfxImage* unknown38;
		char unknown40[0x18];
		PlayerOutfitUnknownB8Unknown58* unknown58;
		std::uint16_t* unknown60;
		PlayerOutfitUnknownB8Unknown68* unknown68;
		std::uint16_t unknown68Count;
		std::uint16_t unknown58Count;
		char unknown74[0x4];
	};

	assert_sizeof(PlayerOutfitUnknownB8, 0x78);

	struct PlayerOutfitUnknownC8
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		XHash unknown28;
		GfxImage* unknown38;
		std::uint32_t unknown48Count;
		char unknown44[0x4];
		std::uint16_t* unknown48;
		std::uint32_t unknown58Count;
		char unknown54[0x4];
		PlayerOutfitUnknownB8* unknown58;
		char unknown60[0x8];
	};

	assert_sizeof(PlayerOutfitUnknownC8, 0x68);

	struct PlayerOutfitUnknownE8
	{
		std::uint32_t* unknown0;
		std::uint16_t* unknown8;
		std::uint16_t unknown0Count;
		std::uint16_t unknown8Count;
		char unknown14[0x4];
	};

	assert_sizeof(PlayerOutfitUnknownE8, 0x18);

	struct PlayerOutfitUnknownF8
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		XHash unknown28;
		XHash unknown38;
		GfxImage* unknown48;
		GfxImage* unknown50;
		char unknown58[0x18];
	};

	assert_sizeof(PlayerOutfitUnknownF8, 0x70);

	struct PlayerOutfit
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		GfxImage* unknown28;
		char unknown30[0x8];
		PlayerFxTable* unknown38;
		TagFx* unknown40;
		Ragdoll* unknown48;
		FxEffectDef* unknown50;
		char unknown58[0x8];
		std::uint32_t unknown68Count;
		char unknown64[0x4];
		PlayerOutfitUnknown68* unknown68;
		std::uint32_t unknown78Count;
		char unknown74[0x4];
		PlayerOutfitUnknown78* unknown78;
		std::uint32_t unknown88Count;
		char unknown84[0x4];
		PlayerOutfitUnknown88* unknown88;
		std::uint32_t unknown98Count;
		char unknown94[0x4];
		PlayerOutfitUnknown98* unknown98;
		std::uint32_t unknownA8Count;
		char unknownA4[0x4];
		PlayerOutfitUnknownA8* unknownA8;
		std::uint32_t unknownB8Count;
		char unknownB4[0x4];
		PlayerOutfitUnknownB8* unknownB8;
		std::uint32_t unknownC8Count;
		char unknownC4[0x4];
		PlayerOutfitUnknownC8* unknownC8;
		std::uint32_t unknownD8Count;
		char unknownD4[0x4];
		PlayerOutfitUnknownC8* unknownD8;
		std::uint32_t unknownE8Count;
		char unknownE4[0x4];
		PlayerOutfitUnknownE8* unknownE8;
		std::uint64_t unknownF8Count;
		PlayerOutfitUnknownF8* unknownF8;
	};

	assert_sizeof(PlayerOutfit, 0x100);

	struct PlayerRoleCategory
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		GfxImage* unknown30;
		char unknown38[0x8];
		ScriptBundleObject unknown40;
	};

	assert_sizeof(PlayerRoleCategory, 0x60);

	struct PlayerRoleCategoryTable
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		PlayerRoleCategory** unknown18;
	};

	assert_sizeof(PlayerRoleCategoryTable, 0x20);

	struct PlayerRoleTemplate
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		CharacterBodyType* unknown30;
		PlayerRoleCategory* unknown38;
		PlayerMovementTunables* unknown40;
		PlayerTalentTemplate* unknown48;
		char unknown50[0x30];
		ScriptBundleObject unknown80;
		char unknownA0[0x110];
		ScriptBundle** unknown1B0;
	};

	assert_sizeof(PlayerRoleTemplate, 0x1B8);

	struct PlayerSoundsTable
	{
		XHash name;
		SurfaceSoundDef* unknown10[3];
		char unknown28[0x590];
		SurfaceSoundDef* unknown5B8[8];
		SurfaceSoundDef* unknown5F8[3];
		XHash unknown610;
		char unknown620[0x560];
		SurfaceSoundDef* unknownB80[8];
	};

	assert_sizeof(PlayerSoundsTable, 0xBC0);

	struct PlayerTalentTemplate
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		Talent** unknown18;
		std::uint32_t unknown28Count;
		char unknown24[0x4];
		Talent** unknown28;
	};

	assert_sizeof(PlayerTalentTemplate, 0x30);

	struct SprayOrGestureItemUnknown20Unknown18
	{
		Gesture* unknown0;
		Gesture* unknown8;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint8_t (*unknown18)[0x10];
	};

	assert_sizeof(SprayOrGestureItemUnknown20Unknown18, 0x20);

	struct SprayOrGestureItemUnknown20
	{
		Gesture* unknown0;
		Gesture* unknown8;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		SprayOrGestureItemUnknown20Unknown18* unknown18;
	};

	assert_sizeof(SprayOrGestureItemUnknown20, 0x20);

	enum SprayOrGestureType : std::uint64_t
	{
		SPRAY_OR_GESTURE_TYPE_GESTURE = 0x43391A0572202ED4,
		SPRAY_OR_GESTURE_TYPE_SPRAY = 0x56D7AB194448A4F3,
	};

	struct SprayOrGestureItem
	{
		XHash name;
		XHash type;
		union
		{
			SprayOrGestureItemUnknown20 gesture;
			Material* material;
		};
		ScriptBundleObject unknown40;
	};

	assert_sizeof(SprayOrGestureItem, 0x60);

	struct SprayOrGestureList
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		SprayOrGestureItem** unknown18;
	};

	assert_sizeof(SprayOrGestureList, 0x20);

	struct Talent
	{
		XHash name;
		XHash unknown10;
		char unknown20[0xF8];
		ScriptBundleObject unknown118;
	};

	assert_sizeof(Talent, 0x138);

	struct PostFxBundleUnknown10Unknown10
	{
		char unknown0[0x8];
		Material* unknown8[3];
		char unknown20[0x5];
		std::uint8_t unknown28Count;
		char unknown26[0x2];
		std::uint8_t (*unknown28)[0x20];
	};

	assert_sizeof(PostFxBundleUnknown10Unknown10, 0x30);

	struct PostFxBundleUnknown10Unknown18
	{
		char unknown0[0x1];
		std::uint8_t unknown8Count;
		char unknown2[0x6];
		std::uint8_t (*unknown8)[0x18];
	};

	assert_sizeof(PostFxBundleUnknown10Unknown18, 0x10);

	struct PostFxBundleUnknown10
	{
		char unknown0[0xE];
		std::uint8_t unknown10Count;
		std::uint8_t unknown18Count;
		PostFxBundleUnknown10Unknown10* unknown10;
		PostFxBundleUnknown10Unknown18* unknown18;
		GfxImage* unknown20;
	};

	assert_sizeof(PostFxBundleUnknown10, 0x28);

	struct PostFxBundle
	{
		XHash name;
		PostFxBundleUnknown10 unknown10;
	};

	assert_sizeof(PostFxBundle, 0x38);

	struct RenderOverrideBundleUnknown20Unknown10
	{
		char unknown0[0x8];
		Material* unknown8[3];
		char unknown20[0x5];
		std::uint8_t unknown28Count;
		char unknown26[0x2];
		std::uint8_t (*unknown28)[0x20];
	};

	assert_sizeof(RenderOverrideBundleUnknown20Unknown10, 0x30);

	struct RenderOverrideBundleUnknown20Unknown18
	{
		char unknown0[0x1];
		std::uint8_t unknown8Count;
		char unknown2[0x6];
		std::uint8_t (*unknown8)[0x18];
	};

	assert_sizeof(RenderOverrideBundleUnknown20Unknown18, 0x10);

	struct RenderOverrideBundleUnknown20
	{
		char unknown0[0xE];
		std::uint8_t unknown10Count;
		std::uint8_t unknown18Count;
		RenderOverrideBundleUnknown20Unknown10* unknown10;
		RenderOverrideBundleUnknown20Unknown18* unknown18;
		GfxImage* unknown20;
	};

	assert_sizeof(RenderOverrideBundleUnknown20, 0x28);

	struct RenderOverrideBundle
	{
		XHash name;
		XHash unknown10;
		RenderOverrideBundleUnknown20 unknown20[3];
	};

	assert_sizeof(RenderOverrideBundle, 0x98);

	struct RumbleInfoUnknown18
	{
		XHash name;
		char unknown10[0x88];
	};

	assert_sizeof(RumbleInfoUnknown18, 0x98);

	struct RumbleInfoUnknown20
	{
		XHash name;
		char unknown10[0x88];
	};

	assert_sizeof(RumbleInfoUnknown20, 0x98);

	struct RumbleInfo
	{
		XHash name;
		char unknown10[0x8];
		RumbleInfoUnknown18* unknown18;
		RumbleInfoUnknown20* unknown20;
		char unknown28[0x20];
	};

	assert_sizeof(RumbleInfo, 0x48);

	struct HwPlatformUnknown10
	{
		std::uint64_t unknown8Count;
		std::uint8_t (*unknown8)[0x18];
	};

	assert_sizeof(HwPlatformUnknown10, 0x10);

	struct HwPlatform
	{
		XHash name;
		HwPlatformUnknown10 unknown10[5];
		char unknown60[0x10];
	};

	assert_sizeof(HwPlatform, 0x70);

	struct RenderTargetsUnknown18Unknown18Unknown28Unknown10
	{
		XHash name;
	};

	assert_sizeof(RenderTargetsUnknown18Unknown18Unknown28Unknown10, 0x10);

	struct RenderTargetsUnknown18Unknown18Unknown28
	{
		XHash name;
		RenderTargetsUnknown18Unknown18Unknown28Unknown10* unknown10;
		char unknown18[0x10];
	};

	assert_sizeof(RenderTargetsUnknown18Unknown18Unknown28, 0x28);

	struct RenderTargetsUnknown18Unknown18
	{
		XHash name;
		char unknown10[0x10];
		RenderTargetsUnknown18Unknown18* unknown20;
		RenderTargetsUnknown18Unknown18Unknown28* unknown28;
	};

	assert_sizeof(RenderTargetsUnknown18Unknown18, 0x30);

	struct RenderTargetsUnknown18Unknown28
	{
		RenderTargetsUnknown18Unknown18* unknown0;
	};

	assert_sizeof(RenderTargetsUnknown18Unknown28, 0x8);

	struct RenderTargetsUnknown18
	{
		XHash name;
		char unknown10[0x8];
		RenderTargetsUnknown18Unknown18* unknown18;
		std::uint64_t unknown28Count;
		RenderTargetsUnknown18Unknown28* unknown28;
	};

	assert_sizeof(RenderTargetsUnknown18, 0x30);

	struct RenderTargets
	{
		XHash name;
		std::uint64_t unknown18Count;
		RenderTargetsUnknown18* unknown18;
	};

	assert_sizeof(RenderTargets, 0x20);

	struct SndDriverGlobals
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		std::uint8_t (*unknown18)[0xB0];
		std::uint32_t unknown28Count;
		char unknown24[0x4];
		std::uint8_t (*unknown28)[0x90];
		std::uint32_t unknown38Count;
		char unknown34[0x4];
		std::uint8_t (*unknown38)[0x70];
		std::uint32_t unknown48Count;
		char unknown44[0x4];
		std::uint8_t (*unknown48)[0x50];
		std::uint32_t unknown58Count;
		char unknown54[0x4];
		std::uint8_t (*unknown58)[0x560];
		std::uint32_t unknown68Count;
		char unknown64[0x4];
		std::uint8_t (*unknown68)[0x158];
		std::uint32_t unknown78Count;
		char unknown74[0x4];
		std::uint8_t (*unknown78)[0xB8];
	};

	assert_sizeof(SndDriverGlobals, 0x80);

	struct Entitlement
	{
		XHash name;
		char unknown10[0x8];
		FirstPartyEntitlement* unknown18;
		char unknown20[0x8];
		XHash unknown28;
		XHash unknown38;
		const char* unknown48;
		std::uint64_t unknown58Count;
		std::uint32_t* unknown58;
	};

	assert_sizeof(Entitlement, 0x60);

	struct EntitlementList
	{
		XHash name;
		std::uint64_t unknown18Count;
		Entitlement** unknown18;
	};

	assert_sizeof(EntitlementList, 0x20);

	struct FirstPartyEntitlement
	{
		XHash name;
		const char* unknown10;
		std::uint64_t unknown20Count;
		const char** unknown20;
	};

	assert_sizeof(FirstPartyEntitlement, 0x28);

	struct FirstPartyEntitlementList
	{
		XHash name;
		std::uint64_t unknown18Count;
		FirstPartyEntitlement** unknown18;
	};

	assert_sizeof(FirstPartyEntitlementList, 0x20);

	struct GameTypeTableUnknown18UnknownB8
	{
		const char* unknown0;
		const char* unknown8;
	};

	assert_sizeof(GameTypeTableUnknown18UnknownB8, 0x10);

	struct GameTypeTableUnknown18
	{
		const char* unknown0;
		const char* unknown8;
		const char* unknown10;
		XHash unknown18;
		XHash unknown28;
		XHash unknown38;
		XHash unknown48;
		XHash unknown58;
		char unknown68[0x8];
		XHash unknown70;
		char unknown80[0x8];
		const char* unknown88;
		GfxImage* unknown90;
		XHash unknown98;
		char unknownA8[0x8];
		const char* unknownB0;
		GameTypeTableUnknown18UnknownB8* unknownB8;
		std::uint32_t unknownB8Count;
		char unknownC4[0x4];
		ScriptBundleObject unknownC8;
		std::uint32_t unknownF0Count;
		char unknownEC[0x4];
		std::uint8_t* unknownF0;
		char unknownF8[0x8];
		XHash unknown100;
	};

	assert_sizeof(GameTypeTableUnknown18, 0x110);

	struct GameTypeTable
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		GameTypeTableUnknown18* unknown18;
		char unknown20[0x8];
	};

	assert_sizeof(GameTypeTable, 0x28);

	struct LabelStore
	{
		XHash name;
		std::uint64_t unknown18Count;
		Sku** unknown18;
	};

	assert_sizeof(LabelStore, 0x20);

	struct LabelStoreList
	{
		XHash name;
		std::uint64_t unknown18Count;
		LabelStore** unknown18;
	};

	assert_sizeof(LabelStoreList, 0x20);

	struct Prestige
	{
		XHash name;
		XHash unknown10;
		char unknown20[0x10];
		GfxImage* unknown30;
		GfxImage* unknown38;
	};

	assert_sizeof(Prestige, 0x40);

	struct PrestigeTable
	{
		XHash name;
		std::uint64_t unknown18Count;
		Prestige** unknown18;
	};

	assert_sizeof(PrestigeTable, 0x20);

	struct Rank
	{
		XHash name;
		char unknown10[0x10];
		XHash unknown20;
		XHash unknown30;
		XHash unknown40;
		GfxImage* unknown50;
		GfxImage* unknown58;
		std::uint64_t unknown68Count;
		std::uint8_t (*unknown68)[0x20];
	};

	assert_sizeof(Rank, 0x70);

	struct RankTable
	{
		XHash name;
		std::uint64_t unknown18Count;
		Rank** unknown18;
	};

	assert_sizeof(RankTable, 0x20);

	struct Sku
	{
		XHash name;
		char unknown10[0x8];
	};

	assert_sizeof(Sku, 0x18);

	struct StorageFile
	{
		const char* unknown0;
		XHash unknown8;
		XHash unknown18;
		const char** unknown28;
		RawFile** unknown30;
		char unknown38[0x4];
		std::uint32_t unknown28Count;
		char unknown40[0x20];
	};

	assert_sizeof(StorageFile, 0x60);

	struct StorageFileList
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		StorageFile** unknown18;
	};

	assert_sizeof(StorageFileList, 0x20);

	struct StoreCategory
	{
		const char* unknown0;
		XHash unknown8;
		GfxImage* unknown18;
		XHash unknown20;
		std::uint64_t unknown38Count;
		StoreProduct** unknown38;
		char unknown40[0x8];
	};

	assert_sizeof(StoreCategory, 0x48);

	struct StoreCategoryList
	{
		XHash name;
		std::uint64_t unknown18Count;
		StoreCategory** unknown18;
	};

	assert_sizeof(StoreCategoryList, 0x20);

	struct StoreProduct
	{
		XHash name;
		GfxImage* unknown10;
		GfxImage* unknown18;
		GfxImage* unknown20;
		const char* unknown28;
		const char* unknown30;
		const char* unknown38;
		XHash unknown40;
		XHash unknown50;
		XHash unknown60;
		const char* unknown70;
		const char* unknown78;
		XHash unknown80;
		XHash unknown90;
		char unknownA0[0x8];
		const char* unknownA8;
		const char* unknownB0;
		const char* unknownB8;
		const char* unknownC0;
	};

	assert_sizeof(StoreProduct, 0xC8);

	struct UnlockableItem
	{
		const char* unknown0;
		XHash unknown8;
		XHash unknown18;
		XHash unknown28;
		XHash unknown38;
		XHash unknown48;
		XHash unknown58;
		GfxImage* unknown68;
		GfxImage* unknown70;
		GfxImage* unknown78;
		GfxImage* unknown80;
		GfxImage* unknown88;
		GfxImage* unknown90;
		char unknown98[0x58];
		std::uint32_t unknownF8Count;
		char unknownF4[0x4];
		std::uint32_t* unknownF8;
		std::uint32_t unknown108Count;
		char unknown104[0x4];
		std::uint32_t* unknown108;
		std::uint32_t unknown118Count;
		char unknown114[0x4];
		std::uint32_t* unknown118;
		ScriptBundleObject unknown120;
	};

	assert_sizeof(UnlockableItem, 0x140);

	struct UnlockableItemTable
	{
		XHash name;
		char unknown10[0x4];
		std::uint32_t unknown18Count;
		UnlockableItem** unknown18;
		char unknown20[0x20];
		std::uint32_t unknown48Count;
		char unknown44[0x4];
		UnlockableItem** unknown48;
	};

	assert_sizeof(UnlockableItemTable, 0x50);

	struct ArenaSeasonsUnknown20Unknown8Unknown18Unknown0
	{
		XHash name;
		char unknown10[0x4];
		std::uint32_t unknown18Count;
		std::uint8_t (*unknown18)[0x48];
	};

	assert_sizeof(ArenaSeasonsUnknown20Unknown8Unknown18Unknown0, 0x20);

	struct ArenaSeasonsUnknown20Unknown8Unknown18
	{
		ArenaSeasonsUnknown20Unknown8Unknown18Unknown0* unknown0;
	};

	assert_sizeof(ArenaSeasonsUnknown20Unknown8Unknown18, 0x8);

	struct ArenaSeasonsUnknown20Unknown8
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		ArenaSeasonsUnknown20Unknown8Unknown18* unknown18;
	};

	assert_sizeof(ArenaSeasonsUnknown20Unknown8, 0x20);

	struct ArenaSeasonsUnknown20
	{
		char unknown0[0x8];
		ArenaSeasonsUnknown20Unknown8* unknown8;
	};

	assert_sizeof(ArenaSeasonsUnknown20, 0x10);

	struct ArenaSeasonsUnknown28
	{
		XHash name;
		std::uint64_t* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(ArenaSeasonsUnknown28, 0x20);

	struct ArenaSeasons
	{
		char unknown0[0x8];
		XHash unknown8;
		char unknown18[0x4];
		std::uint32_t unknown20Count;
		ArenaSeasonsUnknown20* unknown20;
		ArenaSeasonsUnknown28* unknown28;
		std::uint32_t unknown28Count;
		char unknown34[0x4];
	};

	assert_sizeof(ArenaSeasons, 0x38);

	struct BitField
	{
		XHash name;
		char unknown10[0x4];
		std::uint32_t unknown20Count;
		std::uint32_t unknown18;
		char unknown1C[0x4];
		std::uint64_t* unknown20;
	};

	assert_sizeof(BitField, 0x28);

	struct BulletPenetration
	{
		XHash name;
		char unknown10[0x1E0];
	};

	assert_sizeof(BulletPenetration, 0x1F0);

	struct CgMediaTable
	{
		XHash name;
		FootstepTable* unknown10[4];
		FootstepTable* unknown30[4];
		FootstepTable* unknown50[4];
		FootstepTable* unknown70[4];
		FootstepTable* unknown90[4];
		FootstepTable* unknownB0[4];
		FootstepTable* unknownD0[4];
		FootstepTable* unknownF0[4];
		FootstepTable* unknown110[4];
		FootstepTable* unknown130[4];
		SurfaceSoundDef* unknown150;
		SurfaceSoundDef* unknown158;
		Material* unknown160;
		Material* unknown168;
		Material* unknown170;
		Material* unknown178;
		Material* unknown180;
		Material* unknown188;
		Material* unknown190;
		Material* unknown198;
		Material* unknown1A0;
		Material* unknown1A8;
		Material* unknown1B0;
		Material* unknown1B8;
		Material* unknown1C0;
		Material* unknown1C8;
		Material* unknown1D0;
		Material* unknown1D8;
		Material* unknown1E0;
		Material* unknown1E8;
		Material* unknown1F0;
		Material* unknown1F8;
		Material* unknown200;
		Material* unknown208;
		Material* unknown210;
		Material* unknown218;
		Material* unknown220;
		Material* unknown228;
		Material* unknown230;
		Material* unknown238;
		Material* unknown240;
		Material* unknown248;
		Material* unknown250;
		Material* unknown258;
		Material* unknown260;
		Material* unknown268;
		Material* unknown270;
		Material* unknown278;
		Material* unknown280;
		Material* unknown288;
		Material* unknown290;
		Material* unknown298;
		Material* unknown2A0;
		Material* unknown2A8;
		Material* unknown2B0;
		Material* unknown2B8;
		Material* unknown2C0;
		GfxImage* unknown2C8;
		GfxImage* unknown2D0;
		Material* unknown2D8;
		Material* unknown2E0;
		Material* unknown2E8;
		Material* unknown2F0;
		Material* unknown2F8;
		Material* unknown300;
		Material* unknown308;
		Material* unknown310;
		Material* unknown318;
		Material* unknown320;
		Material* unknown328;
		Material* unknown330;
		GfxImage* unknown338;
		GfxImage* unknown340;
		GfxImage* unknown348;
		Material* unknown350;
		Material* unknown358;
		GfxImage* unknown360;
		GfxImage* unknown368;
		Material* unknown370;
		Material* unknown378;
		Material* unknown380;
		Material* unknown388;
		GfxImage* unknown390;
		Material* unknown398;
		Material* unknown3A0;
		Material* unknown3A8;
		Material* unknown3B0;
		Material* unknown3B8;
		Material* unknown3C0;
		Material* unknown3C8;
		Material* unknown3D0;
		Material* unknown3D8;
		Material* unknown3E0;
		Material* unknown3E8;
		Material* unknown3F0;
		Material* unknown3F8;
		GfxImage* unknown400;
		Material* unknown408;
		Material* unknown410;
		Material* unknown418;
		Material* unknown420;
		Material* unknown428;
		Material* unknown430;
		Material* unknown438;
		GfxImage* unknown440;
		GfxImage* unknown448;
		GfxImage* unknown450;
		GfxImage* unknown458;
		GfxImage* unknown460;
		GfxImage* unknown468;
		GfxImage* unknown470;
		SurfaceFxTable* unknown478;
		FxEffectDef* unknown480;
		FxEffectDef* unknown488;
		FxEffectDef* unknown490;
		FxEffectDef* unknown498;
		FxEffectDef* unknown4A0;
		FxEffectDef* unknown4A8;
		FxEffectDef* unknown4B0;
		FxEffectDef* unknown4B8;
		FxEffectDef* unknown4C0;
		FxEffectDef* unknown4C8;
		FxEffectDef* unknown4D0;
		FxEffectDef* unknown4D8;
		FxEffectDef* unknown4E0;
		FxEffectDef* unknown4E8;
		FxEffectDef* unknown4F0;
		FxEffectDef* unknown4F8;
		FxEffectDef* unknown500;
		FxEffectDef* unknown508;
		FxEffectDef* unknown510;
		FxEffectDef* unknown518;
		FxEffectDef* unknown520;
		XHash unknown528;
		XHash unknown538;
		XHash unknown548;
		XHash unknown558;
		XHash unknown568;
		XHash unknown578;
		XHash unknown588;
		XHash unknown598;
		XHash unknown5A8;
		XHash unknown5B8;
		XHash unknown5C8;
		XHash unknown5D8;
		XHash unknown5E8;
		XHash unknown5F8;
		XHash unknown608;
		XHash unknown618;
		XHash unknown628;
		XHash unknown638;
		XHash unknown648;
		XHash unknown658;
		XHash unknown668;
		XHash unknown678;
	};

	assert_sizeof(CgMediaTable, 0x688);

	struct DLogEventUnknown40Unknown10
	{
		XHash name;
		const char* unknown10;
		std::uint8_t (*unknown18)[0x28];
		std::uint32_t unknown18Count;
		char unknown24[0x4];
	};

	assert_sizeof(DLogEventUnknown40Unknown10, 0x28);

	struct DLogEventUnknown40
	{
		XHash name;
		DLogEventUnknown40Unknown10* unknown10;
		char unknown18[0x8];
	};

	assert_sizeof(DLogEventUnknown40, 0x20);

	struct DLogEventUnknown60Unknown8
	{
		XHash name;
		char unknown10[0x18];
		std::uint32_t* unknown28;
		std::uint32_t unknown28Count;
		char unknown34[0x4];
	};

	assert_sizeof(DLogEventUnknown60Unknown8, 0x38);

	struct DLogEventUnknown60
	{
		char unknown0[0x8];
		DLogEventUnknown60Unknown8* unknown8;
		char unknown10[0x18];
	};

	assert_sizeof(DLogEventUnknown60, 0x28);

	struct DLogEvent
	{
		const char* unknown0;
		XHash unknown8;
		char unknown18[0x10];
		XHash unknown28;
		DDLFile* unknown38;
		DLogEventUnknown40* unknown40;
		std::uint32_t unknown40Count;
		char unknown4C[0x4];
		std::uint8_t (*unknown50)[0x28];
		std::uint32_t unknown50Count;
		char unknown5C[0x4];
		DLogEventUnknown60* unknown60;
		std::uint32_t unknown60Count;
		char unknown6C[0x4];
	};

	assert_sizeof(DLogEvent, 0x70);

	struct FeatureTable
	{
		XHash name;
		char unknown10[0x8];
	};

	assert_sizeof(FeatureTable, 0x18);

	struct FootstepTable
	{
		XHash name;
		SurfaceSoundDef* unknown10[8];
	};

	assert_sizeof(FootstepTable, 0x50);

	struct LeaderboardDefUnknown28
	{
		const char* unknown0;
		char unknown8[0x10];
		XHash unknown18;
		char unknown28[0x10];
		XHash unknown38;
		char unknown48[0x8];
	};

	assert_sizeof(LeaderboardDefUnknown28, 0x50);

	struct LeaderboardDef
	{
		XHash name;
		char unknown10[0x4];
		std::uint32_t unknown28Count;
		char unknown18[0x10];
		LeaderboardDefUnknown28* unknown28;
		char unknown30[0x8];
	};

	assert_sizeof(LeaderboardDef, 0x38);

	struct LocDmgTable
	{
		XHash name;
		char unknown10[0x58];
	};

	assert_sizeof(LocDmgTable, 0x68);

	struct MapTableUnknown18Unknown0
	{
		const char* unknown0;
		XHash unknown8;
		char unknown18[0x8];
		XHash unknown20;
		XHash unknown30;
		const char* unknown40;
		XHash unknown48;
		XHash unknown58;
		const char* unknown68;
		XHash unknown70;
		XHash unknown80;
		XHash unknown90;
		XHash unknownA0;
		XHash unknownB0;
		XHash unknownC0;
		XHash unknownD0;
		GfxImage* unknownE0;
		GfxImage* unknownE8;
		const char* unknownF0;
		const char* unknownF8;
		ObjectiveList* unknown100;
		const char* unknown108;
		ScriptBundleList* unknown110;
		XHash unknown118;
		char unknown128[0x10];
		const char* unknown138;
		GfxImage* unknown140;
		std::uint32_t unknown150Count;
		char unknown14C[0x4];
		PlayerRoleTemplate** unknown150;
		char unknown158[0x10];
		XHash unknown168;
		ScriptBundleObject unknown178;
		char unknown198[0x8];
	};

	assert_sizeof(MapTableUnknown18Unknown0, 0x1A0);

	struct MapTable
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		MapTableUnknown18Unknown0* unknown18;
		char unknown20[0x10];
	};

	assert_sizeof(MapTable, 0x30);

	struct MapTableList
	{
		XHash name;
		std::uint64_t unknown18Count;
		std::uint8_t (*unknown18)[0x10];
		std::uint64_t unknown28Count;
		std::uint8_t (*unknown28)[0x10];
		std::uint64_t unknown38Count;
		std::uint8_t (*unknown38)[0x10];
		std::uint64_t unknown48Count;
		std::uint8_t (*unknown48)[0x10];
		std::uint64_t unknown58Count;
		std::uint8_t (*unknown58)[0x10];
		std::uint64_t unknown68Count;
		std::uint8_t (*unknown68)[0x10];
		std::uint64_t unknown78Count;
		std::uint8_t (*unknown78)[0x10];
		std::uint64_t unknown88Count;
		std::uint8_t (*unknown88)[0x10];
	};

	assert_sizeof(MapTableList, 0x90);

	struct PlaylistsUnknown20Unknown0
	{
		XHash name;
		XHash unknown10;
		char unknown20[0x8];
	};

	assert_sizeof(PlaylistsUnknown20Unknown0, 0x28);

	struct PlaylistsUnknown20
	{
		PlaylistsUnknown20Unknown0* unknown0;
	};

	assert_sizeof(PlaylistsUnknown20, 0x8);

	struct PlaylistsUnknown30Unknown0
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		PlaylistglobalsettingsUnknown18* unknown30;
		std::uint32_t unknown30Count;
		char unknown3C[0x4];
	};

	assert_sizeof(PlaylistsUnknown30Unknown0, 0x40);

	struct PlaylistsUnknown30
	{
		PlaylistsUnknown30Unknown0* unknown0;
	};

	assert_sizeof(PlaylistsUnknown30, 0x8);

	struct PlaylistsUnknown40Unknown40Unknown0UnknownE0
	{
		char unknown0[0x10];
		const char* unknown10;
	};

	assert_sizeof(PlaylistsUnknown40Unknown40Unknown0UnknownE0, 0x18);

	struct PlaylistsUnknown40Unknown40Unknown0Unknown100Unknown0
	{
		XHash name;
		XHash unknown10;
		char unknown20[0x8];
	};

	assert_sizeof(PlaylistsUnknown40Unknown40Unknown0Unknown100Unknown0, 0x28);

	struct PlaylistsUnknown40Unknown40Unknown0Unknown100Unknown8
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		PlaylistglobalsettingsUnknown18* unknown30;
		std::uint32_t unknown30Count;
		char unknown3C[0x4];
	};

	assert_sizeof(PlaylistsUnknown40Unknown40Unknown0Unknown100Unknown8, 0x40);

	struct PlaylistsUnknown40Unknown40Unknown0Unknown100
	{
		PlaylistsUnknown40Unknown40Unknown0Unknown100Unknown0* unknown0;
		PlaylistsUnknown40Unknown40Unknown0Unknown100Unknown8* unknown8;
		char unknown10[0x8];
	};

	assert_sizeof(PlaylistsUnknown40Unknown40Unknown0Unknown100, 0x18);

	struct PlaylistsUnknown40Unknown40Unknown0
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		XHash unknown28;
		GfxImage* unknown38;
		GfxImage* unknown40;
		GfxImage* unknown48;
		GfxImage* unknown50;
		GfxImage* unknown58;
		GfxImage* unknown60;
		char unknown68[0x40];
		const char* unknownA8;
		char unknownB0[0x10];
		XHash unknownC0;
		XHash unknownD0;
		PlaylistsUnknown40Unknown40Unknown0UnknownE0* unknownE0;
		std::uint32_t unknownE0Count;
		char unknownEC[0x4];
		PlaylistglobalsettingsUnknown18* unknownF0;
		std::uint32_t unknownF0Count;
		char unknownFC[0x4];
		PlaylistsUnknown40Unknown40Unknown0Unknown100* unknown100;
		std::uint32_t unknown100Count;
		char unknown10C[0xC];
		ScriptBundleObject unknown118;
	};

	assert_sizeof(PlaylistsUnknown40Unknown40Unknown0, 0x138);

	struct PlaylistsUnknown40
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		XHash unknown28;
		char unknown38[0x8];
		PlaylistsUnknown40Unknown40Unknown0* unknown40;
		std::uint32_t unknown40Count;
		char unknown4C[0x4];
	};

	assert_sizeof(PlaylistsUnknown40, 0x50);

	struct Playlists
	{
		char unknown0[0x10];
		XHash unknown10;
		PlaylistsUnknown20* unknown20;
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
		PlaylistsUnknown30* unknown30;
		std::uint32_t unknown30Count;
		char unknown3C[0x4];
		PlaylistsUnknown40* unknown40;
		std::uint32_t unknown40Count;
		char unknown4C[0x4];
	};

	assert_sizeof(Playlists, 0x50);

	struct PlaylistScheduleUnknown30
	{
		XHash name;
		char unknown10[0xC];
		std::uint32_t unknown20Count;
		std::uint64_t* unknown20;
	};

	assert_sizeof(PlaylistScheduleUnknown30, 0x28);

	struct PlaylistSchedule
	{
		char unknown0[0x8];
		XHash unknown8;
		char unknown18[0x10];
		std::uint32_t unknown30Count;
		char unknown2C[0x4];
		PlaylistScheduleUnknown30* unknown30;
	};

	assert_sizeof(PlaylistSchedule, 0x38);

	struct ScriptBundleList
	{
		XHash name;
		scr_string_t unknown10;
		std::uint32_t unknown18Count;
		ScriptBundle** unknown18;
	};

	assert_sizeof(ScriptBundleList, 0x20);

	struct TerrainGfxUnknown18Unknown8Unknown0
	{
		std::uint8_t* unknown0;
		char unknown8[0x20];
		std::uint8_t* unknown28;
		char unknown30[0x24];
		std::uint32_t unknown0Count;
		std::uint32_t unknown28Count;
		std::uint32_t unknown60Count;
		std::uint16_t* unknown60;
		char unknown68[0x20];
		StreamKey* unknown88;
		char unknown90[0x8];
	};

	assert_sizeof(TerrainGfxUnknown18Unknown8Unknown0, 0x98);

	struct TerrainGfxUnknown18Unknown10
	{
		char unknown0[0x48];
		Material* unknown48;
		char unknown50[0x10];
	};

	assert_sizeof(TerrainGfxUnknown18Unknown10, 0x60);

	struct TerrainGfxUnknown18Unknown48Unknown8Unknown8Unknown0
	{
		char unknown0[0x48];
		Material* unknown48;
		char unknown50[0x40];
	};

	assert_sizeof(TerrainGfxUnknown18Unknown48Unknown8Unknown8Unknown0, 0x90);

	struct TerrainGfxUnknown18Unknown48Unknown8Unknown8
	{
		TerrainGfxUnknown18Unknown48Unknown8Unknown8Unknown0* unknown0;
		TerrainGfxUnknown18Unknown8Unknown0 unknown8;
		char unknownA0[0x68];
	};

	assert_sizeof(TerrainGfxUnknown18Unknown48Unknown8Unknown8, 0x108);

	struct TerrainGfxUnknown18Unknown48Unknown8
	{
		std::uint32_t unknown0;
		std::uint32_t unknown8Count;
		TerrainGfxUnknown18Unknown48Unknown8Unknown8* unknown8;
	};

	assert_sizeof(TerrainGfxUnknown18Unknown48Unknown8, 0x10);

	struct TerrainGfxUnknown18Unknown48
	{
		std::uint32_t unknown8Count;
		char unknown4[0x4];
		TerrainGfxUnknown18Unknown48Unknown8* unknown8;
	};

	assert_sizeof(TerrainGfxUnknown18Unknown48, 0x10);

	struct TerrainGfxUnknown18Unknown118
	{
		Material* unknown0;
		std::uint8_t (*unknown8)[0x10];
		char unknown10[0xF8];
	};

	assert_sizeof(TerrainGfxUnknown18Unknown118, 0x108);

	struct TerrainGfxUnknown18
	{
		std::uint32_t unknown8Count;
		char unknown4[0x4];
		TerrainGfxUnknown18Unknown8Unknown0* unknown8;
		TerrainGfxUnknown18Unknown10* unknown10;
		std::uint32_t unknown20Count;
		char unknown1C[0x4];
		std::uint16_t* unknown20;
		char unknown28[0x20];
		TerrainGfxUnknown18Unknown48 unknown48;
		char unknown58[0x78];
		std::uint32_t unknownD8Count;
		char unknownD4[0x4];
		std::uint32_t* unknownD8;
		char unknownE0[0x30];
		std::uint64_t unknown118Count;
		TerrainGfxUnknown18Unknown118* unknown118;
		char unknown120[0x8];
		std::uint64_t unknown130Count;
		std::uint64_t* unknown130;
		std::uint64_t unknown140Count;
		std::uint16_t* unknown140;
	};

	assert_sizeof(TerrainGfxUnknown18, 0x148);

	struct TerrainGfxUnknown28
	{
		GfxImage* unknown0;
		GfxImage* unknown8;
		GfxImage* unknown10;
		char unknown18[0x8];
	};

	assert_sizeof(TerrainGfxUnknown28, 0x20);

	struct TerrainGfxUnknown38
	{
		GfxImage* unknown0;
		char unknown8[0x8];
	};

	assert_sizeof(TerrainGfxUnknown38, 0x10);

	struct TerrainGfxUnknown90
	{
		GfxImage* unknown0;
		char unknown8[0x18];
		GfxImage* unknown20;
		char unknown28[0x8];
	};

	assert_sizeof(TerrainGfxUnknown90, 0x30);

	struct TerrainGfx
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		TerrainGfxUnknown18* unknown18;
		std::uint64_t unknown28Count;
		TerrainGfxUnknown28* unknown28;
		GfxImage* unknown30;
		TerrainGfxUnknown38 unknown38[5];
		std::uint32_t unknown90Count;
		char unknown8C[0x4];
		TerrainGfxUnknown90* unknown90;
		std::uint64_t unknownA0Count;
		GfxImage** unknownA0;
		std::uint64_t unknownB0Count;
		std::uint32_t* unknownB0;
	};

	assert_sizeof(TerrainGfx, 0xB8);

	struct AnimTree
	{
		XHash name;
		XHash unknown10;
		std::uint32_t unknown28Count;
		char unknown24[0x4];
		std::uint8_t* unknown28;
	};

	assert_sizeof(AnimTree, 0x30);

	struct FontIconUnknown18
	{
		char unknown0[0x8];
		GfxImage* unknown8;
		char unknown10[0x10];
	};

	assert_sizeof(FontIconUnknown18, 0x20);

	struct FontIcon
	{
		XHash name;
		std::uint32_t unknown18Count;
		std::uint32_t unknown20Count;
		FontIconUnknown18* unknown18;
		std::uint8_t (*unknown20)[0xC];
	};

	assert_sizeof(FontIcon, 0x28);

	struct Objective
	{
		XHash name;
		char unknown10[0x58];
		GfxImage* unknown68;
		XHash unknown70;
		GfxImage* unknown80;
		XHash unknown88;
		XHash unknown98;
		XHash unknownA8;
		XHash unknownB8;
		GfxImage* unknownC8;
		XHash unknownD0;
		char unknownE0[0x10];
		ScriptBundleObject unknownF0;
	};

	assert_sizeof(Objective, 0x110);

	struct ObjectiveList
	{
		XHash name;
		std::uint32_t unknown18Count;
		char unknown14[0x4];
		Objective** unknown18;
	};

	assert_sizeof(ObjectiveList, 0x20);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown0
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown0, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown20
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown20, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown40
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown40, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown60
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown60, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown80
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown80, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown20
	{
		PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown0 unknown0[2];
		PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown20 unknown20[2];
		PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown40 unknown40[2];
		PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown60 unknown60[2];
		PlayerGlobalTunablesUnknown10Unknown0Unknown20Unknown80 unknown80[2];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown20, 0xA0);

	struct PlayerGlobalTunablesUnknown10Unknown0UnknownC0
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0UnknownC0, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0UnknownE0
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0UnknownE0, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown100
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown100, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown0Unknown120
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
		std::uint64_t* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		std::uint64_t* unknown20;
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
		std::uint64_t* unknown30;
		std::uint32_t unknown30Count;
		char unknown3C[0x4];
		std::uint64_t* unknown40;
		std::uint32_t unknown40Count;
		char unknown4C[0x4];
		std::uint64_t* unknown50;
		std::uint32_t unknown50Count;
		char unknown5C[0x4];
		std::uint64_t* unknown60;
		std::uint32_t unknown60Count;
		char unknown6C[0x4];
		std::uint64_t* unknown70;
		std::uint32_t unknown70Count;
		char unknown7C[0x4];
		std::uint64_t* unknown80;
		std::uint32_t unknown80Count;
		char unknown8C[0x4];
		std::uint64_t* unknown90;
		std::uint32_t unknown90Count;
		char unknown9C[0x4];
		std::uint64_t* unknownA0;
		std::uint32_t unknownA0Count;
		char unknownAC[0x4];
		std::uint64_t* unknownB0;
		std::uint32_t unknownB0Count;
		char unknownBC[0x4];
		std::uint64_t* unknownC0;
		std::uint32_t unknownC0Count;
		char unknownCC[0x4];
		std::uint64_t* unknownD0;
		std::uint32_t unknownD0Count;
		char unknownDC[0x4];
		std::uint64_t* unknownE0;
		std::uint32_t unknownE0Count;
		char unknownEC[0x4];
		std::uint64_t* unknownF0;
		std::uint32_t unknownF0Count;
		char unknownFC[0x4];
		std::uint64_t* unknown100;
		std::uint32_t unknown100Count;
		char unknown10C[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0Unknown120, 0x110);

	struct PlayerGlobalTunablesUnknown10Unknown0
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
		std::uint64_t* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		PlayerGlobalTunablesUnknown10Unknown0Unknown20 unknown20;
		PlayerGlobalTunablesUnknown10Unknown0UnknownC0 unknownC0[2];
		PlayerGlobalTunablesUnknown10Unknown0UnknownE0 unknownE0[2];
		PlayerGlobalTunablesUnknown10Unknown0Unknown100 unknown100[2];
		PlayerGlobalTunablesUnknown10Unknown0Unknown120 unknown120;
		char unknown230[0x8];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown0, 0x238);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown10
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown10, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown30
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown30, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown50
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown50, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown0
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
		PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown10 unknown10[2];
		PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown30 unknown30[2];
		PlayerGlobalTunablesUnknown10Unknown238Unknown0Unknown50 unknown50[2];
		char unknown70[0x10];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown0, 0x80);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown200
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown200, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown30
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown30, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown60
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown60, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown80
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown80, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown220
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
		std::uint64_t* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
		std::uint64_t* unknown20;
		std::uint32_t unknown20Count;
		char unknown2C[0x4];
		PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown30 unknown30[2];
		std::uint64_t* unknown50;
		std::uint32_t unknown50Count;
		char unknown5C[0x4];
		PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown60 unknown60[2];
		PlayerGlobalTunablesUnknown10Unknown238Unknown220Unknown80 unknown80[2];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown220, 0xA0);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown2C0
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown2C0, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238Unknown2F0
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238Unknown2F0, 0x10);

	struct PlayerGlobalTunablesUnknown10Unknown238
	{
		PlayerGlobalTunablesUnknown10Unknown238Unknown0 unknown0;
		PlayerGlobalTunablesUnknown10Unknown238Unknown0 unknown80;
		std::uint64_t* unknown100;
		std::uint32_t unknown100Count;
		char unknown10C[0x4];
		std::uint64_t* unknown110;
		std::uint32_t unknown110Count;
		char unknown11C[0x4];
		std::uint64_t* unknown120;
		std::uint32_t unknown120Count;
		char unknown12C[0x4];
		std::uint64_t* unknown130;
		std::uint32_t unknown130Count;
		char unknown13C[0x4];
		std::uint64_t* unknown140;
		std::uint32_t unknown140Count;
		char unknown14C[0x4];
		std::uint64_t* unknown150;
		std::uint32_t unknown150Count;
		char unknown15C[0x4];
		std::uint64_t* unknown160;
		std::uint32_t unknown160Count;
		char unknown16C[0x4];
		std::uint64_t* unknown170;
		std::uint32_t unknown170Count;
		char unknown17C[0x4];
		std::uint64_t* unknown180;
		std::uint32_t unknown180Count;
		char unknown18C[0x4];
		std::uint64_t* unknown190;
		std::uint32_t unknown190Count;
		char unknown19C[0x4];
		std::uint64_t* unknown1A0;
		std::uint32_t unknown1A0Count;
		char unknown1AC[0x4];
		std::uint64_t* unknown1B0;
		std::uint32_t unknown1B0Count;
		char unknown1BC[0x4];
		std::uint64_t* unknown1C0;
		std::uint32_t unknown1C0Count;
		char unknown1CC[0x4];
		std::uint64_t* unknown1D0;
		std::uint32_t unknown1D0Count;
		char unknown1DC[0x4];
		std::uint64_t* unknown1E0;
		std::uint32_t unknown1E0Count;
		char unknown1EC[0x4];
		std::uint64_t* unknown1F0;
		std::uint32_t unknown1F0Count;
		char unknown1FC[0x4];
		PlayerGlobalTunablesUnknown10Unknown238Unknown200 unknown200[2];
		PlayerGlobalTunablesUnknown10Unknown238Unknown220 unknown220;
		PlayerGlobalTunablesUnknown10Unknown238Unknown2C0 unknown2C0[2];
		std::uint64_t* unknown2E0;
		std::uint32_t unknown2E0Count;
		char unknown2EC[0x4];
		PlayerGlobalTunablesUnknown10Unknown238Unknown2F0 unknown2F0[2];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10Unknown238, 0x310);

	struct PlayerGlobalTunablesUnknown10
	{
		PlayerGlobalTunablesUnknown10Unknown0 unknown0;
		PlayerGlobalTunablesUnknown10Unknown238 unknown238;
	};

	assert_sizeof(PlayerGlobalTunablesUnknown10, 0x548);

	struct PlayerGlobalTunablesUnknown1008
	{
		std::uint64_t* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(PlayerGlobalTunablesUnknown1008, 0x10);

	struct PlayerGlobalTunables
	{
		XHash name;
		PlayerGlobalTunablesUnknown10 unknown10[3];
		std::uint64_t* unknownFE8;
		std::uint32_t unknownFE8Count;
		char unknownFF4[0x4];
		std::uint64_t* unknownFF8;
		std::uint32_t unknownFF8Count;
		char unknown1004[0x4];
		PlayerGlobalTunablesUnknown1008 unknown1008[2];
	};

	assert_sizeof(PlayerGlobalTunables, 0x1028);

	struct VehicleUnknown398
	{
		XHash name;
		char unknown10[0x8];
		XHash unknown18;
		char unknown28[0x18];
	};

	assert_sizeof(VehicleUnknown398, 0x40);

	struct VehicleUnknown7A0
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		char unknown30[0x38];
	};

	assert_sizeof(VehicleUnknown7A0, 0x68);

	struct VehicleUnknownF38
	{
		ScriptBundle* unknown0;
		char unknown8[0x40];
	};

	assert_sizeof(VehicleUnknownF38, 0x48);

	struct Vehicle
	{
		XHash name;
		char unknown10[0x4];
		scr_string_t unknown14;
		XHash unknown18;
		scr_string_t unknown28;
		scr_string_t unknown2C;
		scr_string_t unknown30;
		char unknown34[0x4];
		XHash unknown38;
		XHash unknown48;
		char unknown58[0xE8];
		std::uint64_t* unknown140;
		std::uint32_t unknown140Count;
		char unknown14C[0x24C];
		VehicleUnknown398 unknown398[16];
		char unknown798[0x8];
		VehicleUnknown7A0 unknown7A0[16];
		char unknownE20[0x118];
		VehicleUnknownF38 unknownF38[5];
		char unknown10A0[0xD0];
		XHash unknown1170;
		char unknown1180[0x8];
		VehicleSoundDef* unknown1188;
		VehicleSoundDef* unknown1190;
		char unknown1198[0x8];
		XHash unknown11A0;
		XHash unknown11B0;
		XHash unknown11C0;
		char unknown11D0[0x8];
		const char* unknown11D8;
		char unknown11E0[0x90];
		XModel* unknown1270[4];
		char unknown1290[0x10];
		XModel* unknown12A0[4];
		char unknown12C0[0x48];
		XModel* unknown1308;
		XModel* unknown1310;
		XModel* unknown1318;
		XModel* unknown1320;
		char unknown1328[0x8];
		FxEffectDef* unknown1330;
		char unknown1338[0x8];
		FxEffectDef* unknown1340;
		char unknown1348[0x8];
		FxEffectDef* unknown1350;
		char unknown1358[0x8];
		VehicleFxDef* unknown1360;
		VehicleFxDef* unknown1368[6];
		char unknown1398[0x8];
		FxEffectDef* unknown13A0;
		char unknown13A8[0x8];
		XHash unknown13B0;
		FxEffectDef* unknown13C0;
		char unknown13C8[0x8];
		XHash unknown13D0;
		char unknown13E0[0x8];
		FxEffectDef* unknown13E8;
		char unknown13F0[0x8];
		XHash unknown13F8;
		FxEffectDef* unknown1408[4];
		char unknown1428[0x10];
		FxEffectDef* unknown1438[4];
		char unknown1458[0x10];
		FxEffectDef* unknown1468[4];
		char unknown1488[0x10];
		FxEffectDef* unknown1498[4];
		char unknown14B8[0x20];
		const char* unknown14D8;
		char unknown14E0[0x10];
		RumbleInfo* unknown14F0;
		const char* unknown14F8;
		char unknown1500[0x40];
		Material* unknown1540;
		char unknown1548[0x10];
		const char* unknown1558;
		char unknown1560[0x8];
		const char* unknown1568;
		char unknown1570[0x8];
		const char* unknown1578;
		char unknown1580[0x8];
		const char* unknown1588;
		char unknown1590[0x8];
		const char* unknown1598;
		char unknown15A0[0x8];
		const char* unknown15A8;
		char unknown15B0[0x8];
		const char* unknown15B8;
		char unknown15C0[0x8];
		const char* unknown15C8;
		char unknown15D0[0x8];
		const char* unknown15D8;
		char unknown15E0[0x8];
		const char* unknown15E8;
		char unknown15F0[0x8];
		const char* unknown15F8;
		char unknown1600[0x8];
		const char* unknown1608;
		char unknown1610[0x8];
		const char* unknown1618;
		char unknown1620[0x8];
		const char* unknown1628;
		char unknown1630[0x8];
		const char* unknown1638;
		char unknown1640[0x8];
		const char* unknown1648;
		char unknown1650[0x8];
		const char* unknown1658;
		char unknown1660[0x8];
		const char* unknown1668;
		char unknown1670[0x8];
		std::uint64_t* unknown1678;
		std::uint32_t unknown1678Count;
		char unknown1684[0x2C];
		RumbleInfo* unknown16B0;
		char unknown16B8[0x8];
		RumbleInfo* unknown16C0;
		RumbleInfo* unknown16C8;
		char unknown16D0[0x2B0];
		ScriptBundle* unknown1980;
		ScriptBundle* unknown1988;
		ScriptBundle* unknown1990;
		ScriptBundle* unknown1998;
		ScriptBundle* unknown19A0;
		ScriptBundle* unknown19A8;
		ScriptBundle* unknown19B0;
		AnimStateMachine* unknown19B8;
		AnimSelectorTable* unknown19C0;
		AnimMappingTable* unknown19C8;
		char unknown19D0[0x8];
		SurfaceSoundDef* unknown19D8;
		SurfaceFxTable* unknown19E0;
		DestructibleDef* unknown19E8;
		GfxImage* unknown19F0;
		char unknown19F8[0x18];
		ScriptBundleObject unknown1A10;
	};

	assert_sizeof(Vehicle, 0x1A30);

	struct VehicleSoundDefUnknownA88
	{
		const char* unknown0;
		char unknown8[0x20];
	};

	assert_sizeof(VehicleSoundDefUnknownA88, 0x28);

	struct VehicleSoundDefUnknown760
	{
		const char* unknown0;
		char unknown8[0x20];
	};

	struct VehicleSoundDefUnknownA80
	{
		const char* unknown0;
		VehicleSoundDefUnknownA88* unknown8;
		XHash unknown10;
		scr_string_t unknown20;
		scr_string_t unknown24;
	};

	struct VehicleSoundDef
	{
		XHash name;
		char unknown10[0x320];
		XHash unknown330;
		char unknown340[0x10];
		XHash unknown350;
		char unknown360[0x10];
		XHash unknown370;
		char unknown380[0x8];
		const char* unknown388;
		char unknown390[0x3D0];
		VehicleSoundDefUnknown760 unknown760[20];
		VehicleSoundDefUnknownA80 unknownA80[20];
		XHash unknownDA0[40];
	};

	assert_sizeof(VehicleSoundDef, 0x1020);

	struct Attachment
	{
		XHash name;
		Attachment* unknown10;
		XHash unknown18;
		XHash unknown28;
		char unknown38[0x3B0];
		const char* unknown3E8;
		XHash unknown3F0;
		XHash unknown400;
		char unknown410[0x18];
		RumbleInfo* unknown428;
		StatusEffect* unknown430[4];
	};

	assert_sizeof(Attachment, 0x450);

	struct AttachmentUniqueUnknownC0Unknown8
	{
		XModel** unknown0;
		XModel** unknown8;
		std::uint32_t* unknown10;
		std::uint8_t (*unknown18)[0xC];
		std::uint8_t (*unknown20)[0xC];
	};

	assert_sizeof(AttachmentUniqueUnknownC0Unknown8, 0x28);

	struct AttachmentUniqueUnknownC0
	{
		char unknown0[0x8];
		AttachmentUniqueUnknownC0Unknown8 unknown8[2];
		AttachmentUniqueUnknownC0Unknown8 unknown58[2];
		XHash unknownA8;
		XHash unknownB8;
		XHash unknownC8;
		GfxImage* unknownD8;
		char unknownE0[0x18];
	};

	assert_sizeof(AttachmentUniqueUnknownC0, 0xF8);

	struct AttachmentUniqueUnknown2B0
	{
		XModel** unknown0;
		std::uint32_t* unknown8;
		std::uint8_t (*unknown10)[0xC];
		std::uint8_t (*unknown18)[0xC];
	};

	assert_sizeof(AttachmentUniqueUnknown2B0, 0x20);

	struct AttachmentUniqueUnknown410Unknown0Unknown0Unknown0
	{
		Material** unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(AttachmentUniqueUnknown410Unknown0Unknown0Unknown0, 0x10);

	struct AttachmentUniqueUnknown410Unknown0Unknown0
	{
		AttachmentUniqueUnknown410Unknown0Unknown0Unknown0* unknown0[2];
		char unknown10[0x8];
	};

	assert_sizeof(AttachmentUniqueUnknown410Unknown0Unknown0, 0x18);

	struct AttachmentUniqueUnknown410Unknown0
	{
		AttachmentUniqueUnknown410Unknown0Unknown0* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(AttachmentUniqueUnknown410Unknown0, 0x10);

	struct AttachmentUniqueUnknown410
	{
		AttachmentUniqueUnknown410Unknown0* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(AttachmentUniqueUnknown410, 0x10);

	struct AttachmentUnique
	{
		XHash name;
		AttachmentUnique* unknown10;
		XHash unknown18;
		XHash unknown28;
		XHash unknown38;
		GfxImage* unknown48;
		GfxImage* unknown50;
		GfxImage* unknown58;
		char unknown60[0x18];
		XHash unknown78;
		char unknown88[0x8];
		XHash unknown90;
		char unknownA0[0x8];
		std::uint8_t (*unknownA8)[0x100];
		std::uint64_t* unknownB0;
		char unknownB8[0x4];
		std::uint32_t unknownBC;
		AttachmentUniqueUnknownC0 unknownC0[2];
		AttachmentUniqueUnknown2B0 unknown2B0[5];
		AttachmentUniqueUnknown2B0 unknown350[5];
		XModel* unknown3F0;
		XModel* unknown3F8;
		FxEffectDef* unknown400;
		WeaponCamo* unknown408;
		AttachmentUniqueUnknown410 unknown410;
		char unknown420[0x20];
		GfxImage* unknown440;
		GfxImage* unknown448;
		char unknown450[0x40];
		XAnim** unknown490;
		XAnim** unknown498;
		char unknown4A0[0x28];
		Gesture** unknown4C8;
		char unknown4D0[0x30];
		std::uint8_t (*unknown500)[0x54];
		char unknown508[0x38];
		SharedWeaponSounds* unknown540;
		SharedWeaponSounds* unknown548;
		XHash unknown550;
		XHash unknown560;
		XHash unknown570;
		XHash unknown580;
		XHash unknown590;
		XHash unknown5A0;
		XHash unknown5B0;
		XHash unknown5C0;
		XHash unknown5D0;
		XHash unknown5E0;
		XHash unknown5F0;
		XHash unknown600;
		XHash unknown610;
		XHash unknown620;
		XHash unknown630;
		XHash unknown640;
		XHash unknown650;
		XHash unknown660;
		XHash unknown670;
		XHash unknown680;
		XHash unknown690;
		XHash unknown6A0;
		XHash unknown6B0;
		XHash unknown6C0;
		XHash unknown6D0;
		XHash unknown6E0;
		XHash unknown6F0;
		XHash unknown700;
		XHash unknown710;
		XHash unknown720;
		XHash unknown730;
		XHash unknown740;
		XHash unknown750;
		XHash unknown760;
		char unknown770[0x8];
		FxEffectDef* unknown778;
		FxEffectDef* unknown780;
		FxEffectDef* unknown788;
		FxEffectDef* unknown790;
		char unknown798[0x28];
		FxImpactTable* unknown7C0;
		FxImpactTable* unknown7C8;
		FxImpactTable* unknown7D0;
		FxImpactTable* unknown7D8;
		FxEffectDef* unknown7E0;
		FxEffectDef* unknown7E8;
		FxEffectDef* unknown7F0;
		FxEffectDef* unknown7F8;
		char unknown800[0x38];
		Tracer** unknown838;
		Laser* unknown840;
		Laser* unknown848;
		Laser* unknown850;
		char unknown858[0x108];
	};

	assert_sizeof(AttachmentUnique, 0x960);

	struct Gesture
	{
		XHash name;
		char unknown10[0x10];
		XAnim* unknown20[20];
		XAnim* unknownC0[9];
		XAnim* unknown108[9];
		char unknown150[0xB8];
	};

	assert_sizeof(Gesture, 0x208);

	struct GestureTable
	{
		XHash name;
		Gesture* unknown10[10];
		char unknown60[0x8];
	};

	assert_sizeof(GestureTable, 0x68);

	struct SharedWeaponSounds
	{
		XHash name;
		SurfaceSoundDef* unknown10;
		SurfaceSoundDef* unknown18;
		EntitySoundImpacts* unknown20[9];
		char unknown68[0x1C0];
	};

	assert_sizeof(SharedWeaponSounds, 0x228);

	struct WeaponUnknownA88
	{
		XModel** unknown0;
		std::uint32_t* unknown8;
		std::uint8_t (*unknown10)[0xC];
		std::uint8_t (*unknown18)[0xC];
	};

	assert_sizeof(WeaponUnknownA88, 0x20);

	struct WeaponUnknown1420
	{
		char unknown0[0x8];
		XModel* unknown8;
		XModel* unknown10;
		FxEffectDef* unknown18;
		char unknown20[0x8];
		XHash unknown28;
		XHash unknown38;
	};

	assert_sizeof(WeaponUnknown1420, 0x48);

	struct WeaponUnknown978
	{
		GestureTable* unknown0[8];
	};

	assert_sizeof(WeaponUnknown978, 0x40);

	struct WeaponUnknown980
	{
		StatusEffect* unknown0;
		char unknown8[0x18];
	};

	assert_sizeof(WeaponUnknown980, 0x20);

	struct WeaponUnknownA40
	{
		Attachment* unknown0[64];
	};

	assert_sizeof(WeaponUnknownA40, 0x200);

	struct WeaponUnknownA48
	{
		AttachmentUnique* unknown0[128];
	};

	assert_sizeof(WeaponUnknownA48, 0x400);

	struct Weapon
	{
		XHash name;
		XHash unknown10;
		XHash unknown20;
		XHash unknown30;
		XHash unknown40;
		XHash unknown50;
		XHash unknown60;
		XHash unknown70;
		XHash unknown80;
		XHash unknown90;
		XHash unknownA0;
		XHash unknownB0;
		XHash unknownC0;
		XHash unknownD0;
		XHash unknownE0;
		XHash unknownF0;
		XHash unknown100;
		XHash unknown110;
		XHash unknown120;
		XHash unknown130;
		XHash unknown140;
		XHash unknown150;
		XHash unknown160;
		XHash unknown170;
		XHash unknown180;
		XHash unknown190;
		XHash unknown1A0;
		XHash unknown1B0;
		XHash unknown1C0;
		XHash unknown1D0;
		XHash unknown1E0;
		XHash unknown1F0;
		XHash unknown200;
		XHash unknown210;
		XHash unknown220;
		XHash unknown230;
		XHash unknown240;
		XHash unknown250;
		XHash unknown260;
		XHash unknown270;
		XHash unknown280;
		XHash unknown290;
		XHash unknown2A0;
		XHash unknown2B0;
		XHash unknown2C0;
		XHash unknown2D0;
		XHash unknown2E0;
		XHash unknown2F0;
		XHash unknown300;
		XHash unknown310;
		XHash unknown320;
		XHash unknown330;
		XHash unknown340;
		XHash unknown350;
		XHash unknown360;
		XHash unknown370;
		XHash unknown380;
		XHash unknown390;
		XHash unknown3A0;
		XHash unknown3B0;
		XHash unknown3C0;
		XHash unknown3D0;
		XHash unknown3E0;
		XHash unknown3F0;
		XHash unknown400;
		XHash unknown410;
		XHash unknown420;
		XHash unknown430;
		XHash unknown440;
		XHash unknown450;
		XHash unknown460;
		XHash unknown470;
		XHash unknown480;
		XHash unknown490;
		XHash unknown4A0;
		XHash unknown4B0;
		XHash unknown4C0;
		XHash unknown4D0;
		XHash unknown4E0;
		XHash unknown4F0;
		XHash unknown500;
		XHash unknown510;
		XHash unknown520;
		XHash unknown530;
		XHash unknown540;
		XHash unknown550;
		XHash unknown560;
		XHash unknown570;
		XHash unknown580;
		XHash unknown590;
		XHash unknown5A0;
		XHash unknown5B0;
		XHash unknown5C0;
		XHash unknown5D0;
		XHash unknown5E0;
		XHash unknown5F0;
		XHash unknown600;
		XHash unknown610;
		XHash unknown620;
		XHash unknown630;
		XHash unknown640;
		XHash unknown650;
		XHash unknown660;
		XHash unknown670;
		XHash unknown680;
		XHash unknown690;
		XHash unknown6A0;
		XHash unknown6B0;
		XHash unknown6C0;
		XHash unknown6D0;
		XHash unknown6E0;
		XHash unknown6F0;
		XHash unknown700;
		XHash unknown710;
		XHash unknown720;
		XHash unknown730;
		XHash unknown740;
		XHash unknown750;
		XHash unknown760;
		XHash unknown770;
		XHash unknown780;
		XHash unknown790;
		XHash unknown7A0;
		XHash unknown7B0;
		XHash unknown7C0;
		XHash unknown7D0;
		XHash unknown7E0;
		XHash unknown7F0;
		XHash unknown800;
		XHash unknown810;
		XHash unknown820;
		XHash unknown830;
		XHash unknown840;
		XHash unknown850;
		XHash unknown860;
		XHash unknown870;
		XHash unknown880;
		XHash unknown890;
		char unknown8A0[0x10];
		const char* unknown8B0;
		XAnim** unknown8B8;
		XAnim** unknown8C0;
		std::uint8_t (*unknown8C8)[0x100];
		std::uint8_t (*unknown8D0)[0x100];
		std::uint64_t* unknown8D8;
		char unknown8E0[0x8];
		XCam* unknown8E8;
		XCam* unknown8F0;
		XCam* unknown8F8;
		char unknown900[0x30];
		TagFx* unknown930;
		std::uint64_t* unknown938;
		std::uint64_t* unknown940;
		std::uint64_t* unknown948;
		std::uint64_t* unknown950;
		std::uint64_t* unknown958;
		std::uint64_t* unknown960;
		Gesture** unknown968;
		char unknown970[0x8];
		WeaponUnknown978* unknown978;
		WeaponUnknown980 unknown980[5];
		Tracer** unknownA20;
		WeaponCamo* unknownA28;
		AttachmentUniqueUnknown410 unknownA30;
		WeaponUnknownA40* unknownA40;
		WeaponUnknownA48* unknownA48;
		std::uint8_t (*unknownA50)[0x5DC];
		WeaponTunables* unknownA58;
		WeaponTunables* unknownA60;
		XAnim* unknownA68;
		XModel** unknownA70;
		XModel** unknownA78;
		XModel* unknownA80;
		WeaponUnknownA88 unknownA88[5];
		WeaponUnknownA88 unknownB28[5];
		FxEffectDef* unknownBC8;
		FxEffectDef* unknownBD0;
		FxEffectDef* unknownBD8;
		FxEffectDef* unknownBE0;
		FxEffectDef* unknownBE8;
		TagFx* unknownBF0;
		TagFx* unknownBF8;
		TagFx* unknownC00;
		FxEffectDef* unknownC08;
		SharedWeaponSounds* unknownC10;
		SharedWeaponSounds* unknownC18;
		TagFx* unknownC20[4];
		TagFx* unknownC40[4];
		GfxImage* unknownC60;
		GfxImage* unknownC68;
		GfxImage* unknownC70;
		GfxImage* unknownC78;
		FxEffectDef* unknownC80;
		FxEffectDef* unknownC88;
		FxEffectDef* unknownC90;
		FxEffectDef* unknownC98;
		FxEffectDef* unknownCA0;
		FxEffectDef* unknownCA8;
		GfxImage* unknownCB0;
		GfxImage* unknownCB8;
		std::uint32_t* unknownCC0;
		XModel** unknownCC8;
		XModel** unknownCD0;
		XModel** unknownCD8;
		XModel** unknownCE0;
		std::uint8_t (*unknownCE8)[0x10];
		std::uint8_t (*unknownCF0)[0x10];
		GfxImage** unknownCF8;
		GfxImage** unknownD00;
		GfxImage** unknownD08;
		std::uint8_t (*unknownD10)[0x10];
		std::uint8_t* unknownD18;
		std::uint8_t* unknownD20;
		XModel* unknownD28;
		XModel* unknownD30;
		GfxImage* unknownD38;
		GfxImage* unknownD40;
		GfxImage* unknownD48;
		GfxImage* unknownD50;
		GfxImage* unknownD58;
		Material* unknownD60;
		Material* unknownD68;
		Material* unknownD70;
		Material* unknownD78;
		Material* unknownD80;
		GfxImage* unknownD88;
		GfxImage* unknownD90;
		GfxImage* unknownD98;
		GfxImage* unknownDA0;
		GfxImage* unknownDA8;
		GfxImage* unknownDB0;
		GfxImage* unknownDB8;
		RumbleInfo* unknownDC0;
		RumbleInfo* unknownDC8;
		RumbleInfo* unknownDD0;
		RumbleInfo* unknownDD8;
		RumbleInfo* unknownDE0;
		RumbleInfo* unknownDE8;
		RumbleInfo* unknownDF0;
		RumbleInfo* unknownDF8;
		RumbleInfo* unknownE00;
		RumbleInfo* unknownE08;
		RumbleInfo* unknownE10;
		RumbleInfo* unknownE18;
		RumbleInfo* unknownE20;
		RumbleInfo* unknownE28;
		Laser* unknownE30;
		Laser* unknownE38;
		Laser* unknownE40;
		FlameTable* unknownE48;
		FlameTable* unknownE50;
		Beam* unknownE58;
		Beam* unknownE60;
		Beam* unknownE68;
		Beam* unknownE70;
		Beam* unknownE78;
		Beam* unknownE80;
		Beam* unknownE88;
		GfxImage* unknownE90;
		GfxImage* unknownE98;
		GfxImage* unknownEA0;
		BallisticDesc* unknownEA8;
		GfxImage* unknownEB0;
		Objective* unknownEB8;
		Objective* unknownEC0;
		XModel* unknownEC8;
		XModel* unknownED0;
		FxEffectDef* unknownED8;
		FxEffectDef* unknownEE0;
		FxEffectDef* unknownEE8;
		FxEffectDef* unknownEF0;
		XModel* unknownEF8;
		FxEffectDef* unknownF00;
		FxEffectDef* unknownF08;
		FxEffectDef* unknownF10;
		FxEffectDef* unknownF18;
		FxEffectDef* unknownF20[3];
		FxEffectDef* unknownF38;
		FxEffectDef* unknownF40;
		FxEffectDef* unknownF48;
		FxEffectDef* unknownF50;
		FxEffectDef* unknownF58;
		FxEffectDef* unknownF60;
		FxEffectDef* unknownF68;
		FxEffectDef* unknownF70;
		TagFx* unknownF78;
		TagFx* unknownF80;
		FxEffectDef* unknownF88;
		FxEffectDef* unknownF90;
		FxEffectDef* unknownF98;
		FxEffectDef* unknownFA0;
		char unknownFA8[0x10];
		FxImpactTable* unknownFB8;
		FxImpactTable* unknownFC0;
		FxImpactTable* unknownFC8;
		FxImpactTable* unknownFD0;
		FxImpactTable* unknownFD8;
		ImpactSoundsTable* unknownFE0;
		ImpactSoundsTable* unknownFE8;
		ImpactSoundsTable* unknownFF0;
		ImpactSoundsTable* unknownFF8;
		ImpactSoundsTable* unknown1000;
		ScriptBundle* unknown1008;
		ScriptBundle* unknown1010;
		ScriptBundle* unknown1018;
		ScriptBundle* unknown1020;
		ScriptBundle* unknown1028;
		ScriptBundle* unknown1030;
		GfxImage* unknown1038;
		GfxImage* unknown1040;
		GfxImage* unknown1048;
		ScriptBundle* unknown1050;
		char unknown1058[0x2F8];
		std::uint32_t unknownA70Count;
		char unknown1354[0x30];
		std::uint32_t unknown938Count;
		std::uint32_t unknown940Count;
		std::uint32_t unknown948Count;
		char unknown1390[0x90];
		WeaponUnknown1420 unknown1420[4];
		char unknown1540[0x10];
	};

	assert_sizeof(Weapon, 0x1550);

	struct WeaponCamoUnknown10Unknown0
	{
		Material** unknown0;
		GfxImage** unknown8;
		PlayerOutfitUnknownB8Unknown68Unknown0* unknown10;
		std::uint16_t unknown0Count;
		char unknown1A[0x6];
	};

	assert_sizeof(WeaponCamoUnknown10Unknown0, 0x20);

	struct WeaponCamoUnknown10
	{
		WeaponCamoUnknown10Unknown0* unknown0;
		std::uint32_t unknown0Count;
		char unknownC[0x4];
	};

	assert_sizeof(WeaponCamoUnknown10, 0x10);

	struct WeaponCamo
	{
		XHash name;
		WeaponCamoUnknown10* unknown10;
		std::uint32_t unknown10Count;
		char unknown1C[0x4];
	};

	assert_sizeof(WeaponCamo, 0x20);

	struct WeaponTunables
	{
		std::uint8_t (*unknown0)[0x54];
		std::uint8_t (*unknown8)[0xA0];
		std::uint8_t (*unknown10)[0xA0];
		const char* unknown18;
		const char* unknown20;
		const char* unknown28;
		XHash unknown30;
		XHash unknown40;
		XHash unknown50;
		XHash unknown60;
		XHash unknown70;
		char unknown80[0x440];
		std::uint64_t unknown4C8Count;
		std::uint8_t (*unknown4C8)[0x10];
		char unknown4D0[0xD48];
	};

	assert_sizeof(WeaponTunables, 0x1218);

	struct XCamUnknown58
	{
		scr_string_t unknown0;
		std::uint32_t unknown8Count;
		std::uint8_t (*unknown8)[0x1C];
	};

	assert_sizeof(XCamUnknown58, 0x10);

	struct XCamUnknown60
	{
		scr_string_t unknown0;
		char unknown4[0x4];
		std::uint32_t unknown10Count;
		char unknownC[0x4];
		std::uint8_t (*unknown10)[0x30];
		char unknown18[0x8];
	};

	assert_sizeof(XCamUnknown60, 0x20);

	struct XCam
	{
		XHash name;
		XHash unknown10;
		char unknown20[0x8];
		std::uint32_t unknown60Count;
		std::uint32_t unknown68Count;
		char unknown30[0x4];
		std::uint32_t unknown70Count;
		char unknown38[0x20];
		XCamUnknown58* unknown58;
		XCamUnknown60* unknown60;
		std::uint8_t (*unknown68)[0x10];
		std::uint64_t* unknown70;
		std::uint8_t (*unknown78)[0x28];
		std::uint8_t unknown78Count;
		char unknown81[0x7];
		std::uint8_t (*unknown88)[0x28];
		std::uint8_t unknown88Count;
		char unknown91[0x7];
		std::uint8_t (*unknown98)[0x28];
		std::uint8_t unknown98Count;
		char unknownA1[0x1F];
	};

	assert_sizeof(XCam, 0xC0);
}
