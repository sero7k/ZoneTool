struct _GUID
{
unsigned int Data1;
unsigned __int16 Data2;
unsigned __int16 Data3;
unsigned __int8 Data4[8];
}
;

typedef struct _GUID GUID
;

struct RUNTIME_FUNCTION
{
void *__ptr32 FunctionStart __offset(OFF64|RVAOFF);
void *__ptr32 FunctionEnd __offset(OFF64|RVAOFF|PASTEND);
void *__ptr32 UnwindInfo __offset(OFF64|RVAOFF);
}
;

struct UNWIND_INFO_HDR
{
unsigned __int8 Version : 3 __hex;
unsigned __int8 Flags : 5 __hex;
unsigned __int8 PrologSize __hex;
unsigned __int8 CntUnwindCodes __hex;
unsigned __int8 FrameRegister : 4 __hex;
unsigned __int8 FrameOffset : 4 __hex;
}
;

struct UNWIND_CODE
{
char PrologOff;
unsigned __int8 UnwindOp : 4 __udec;
unsigned __int8 OpInfo : 4 __udec;
}
;

enum __bitmask __TI_flags
{
TI_IsConst = 0x1,
TI_IsVolatile = 0x2,
TI_IsUnaligned = 0x4,
TI_IsPure = 0x8,
TI_IsWinRT = 0x10,
}
;

enum __bitmask __CT_flags
{
CT_IsSimpleType = 0x1,
CT_ByReferenceOnly = 0x2,
CT_HasVirtualBase = 0x4,
CT_IsWinRTHandle = 0x8,
CT_IsStdBadAlloc = 0x10,
}
;

typedef unsigned int DWORD
;

typedef ACCESS_MASK REGSAM
;

typedef DWORD ACCESS_MASK
;

typedef struct _SECURITY_ATTRIBUTES *LPSECURITY_ATTRIBUTES
;

struct _SECURITY_ATTRIBUTES
{
DWORD nLength;
LPVOID lpSecurityDescriptor;
BOOL bInheritHandle;
}
;

typedef void *LPVOID
;

typedef int BOOL
;

typedef DWORD *LPDWORD
;

typedef HKEY *PHKEY
;

typedef struct HKEY__ *HKEY
;

struct HKEY__
{
int unused;
}
;

union __declspec(align(32)) __m256
{
float m256_f32[8];
}
;

typedef char CHAR
;

typedef struct _RTL_SRWLOCK RTL_SRWLOCK
;

struct _RTL_SRWLOCK
{
PVOID Ptr;
}
;

typedef void *PVOID
;

typedef void *HANDLE
;

typedef unsigned __int64 size_t
;

struct __cppobj GscObj23
{
uint8_t magic[8];
uint64_t name;
uint16_t unk10;
uint16_t animtree_use_count;
uint16_t animtree_count;
uint16_t unk16;
uint16_t export_count;
uint16_t fixup_count;
uint16_t unk1C;
uint16_t imports_count;
uint16_t includes_count;
uint16_t unk22;
uint16_t string_count;
uint16_t unk26;
uint16_t unk28;
uint16_t unk2A;
uint32_t animtree_use_offset;
uint32_t animtree_offset;
uint32_t cseg_offset;
uint32_t cseg_size;
uint32_t unk3C;
uint32_t export_offset;
uint32_t fixup_offset;
uint32_t size1;
uint32_t import_table;
uint32_t include_table;
uint32_t size2;
uint32_t string_table;
uint32_t unk5C;
}
;

typedef unsigned __int8 uint8_t
;

typedef unsigned __int64 uint64_t
;

typedef unsigned __int16 uint16_t
;

typedef unsigned int uint32_t
;

