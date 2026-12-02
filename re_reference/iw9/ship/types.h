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

union __declspec(align(32)) __m256
{
float m256_f32[8];
}
;

typedef CHAR *LPSTR
;

typedef char CHAR
;

typedef wchar_t WCHAR
;

typedef unsigned __int16 wchar_t
;

typedef unsigned int DWORD
;

typedef void *HANDLE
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

typedef struct _RTL_CONDITION_VARIABLE RTL_CONDITION_VARIABLE
;

struct _RTL_CONDITION_VARIABLE
{
PVOID Ptr;
}
;

typedef ULONG_PTR SIZE_T
;

typedef unsigned __int64 ULONG_PTR
;

typedef char *va_list
;

typedef int BOOL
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

struct HINSTANCE__
{
int unused;
}
;

typedef WCHAR *LPWSTR
;

typedef HINSTANCE HMODULE
;

typedef struct HINSTANCE__ *HINSTANCE
;

typedef __crt_locale_pointers *_locale_t
;

struct __crt_locale_pointers
{
struct __crt_locale_data *locinfo;
struct __crt_multibyte_data *mbcinfo;
}
;

typedef const void *LPCVOID
;

typedef struct _OVERLAPPED *LPOVERLAPPED
;

struct _OVERLAPPED
{
ULONG_PTR Internal;
ULONG_PTR InternalHigh;
union
{
struct
{
DWORD Offset;
DWORD OffsetHigh;
};
PVOID Pointer;
};
HANDLE hEvent;
}
;

union _OVERLAPPED::$742A73540840F318F86F9CEE3D494648
{
struct
{
DWORD Offset;
DWORD OffsetHigh;
};
PVOID Pointer;
}
;

struct _OVERLAPPED::$742A73540840F318F86F9CEE3D494648::$9BFE693EDA487769FDABADE5E43394F7
{
DWORD Offset;
DWORD OffsetHigh;
}
;

enum _WER_SUBMIT_RESULT
{
WerReportQueued = 0x1,
WerReportUploaded = 0x2,
WerReportDebug = 0x3,
WerReportFailed = 0x4,
WerDisabled = 0x5,
WerReportCancelled = 0x6,
WerDisabledQueue = 0x7,
WerReportAsync = 0x8,
WerCustomAction = 0x9,
WerSubmitResultMax = 0xA,
}
;

typedef enum _WER_DUMP_TYPE WER_DUMP_TYPE
;

enum _WER_DUMP_TYPE
{
WerDumpTypeNone = 0x0,
WerDumpTypeMicroDump = 0x1,
WerDumpTypeMiniDump = 0x2,
WerDumpTypeHeapDump = 0x3,
WerDumpTypeTriageDump = 0x4,
WerDumpTypeMax = 0x5,
}
;

typedef struct tagTHREADENTRY32 THREADENTRY32
;

struct tagTHREADENTRY32
{
DWORD dwSize;
DWORD cntUsage;
DWORD th32ThreadID;
DWORD th32OwnerProcessID;
LONG tpBasePri;
LONG tpDeltaPri;
DWORD dwFlags;
}
;

typedef int LONG
;

typedef struct _STARTUPINFOA *LPSTARTUPINFOA
;

struct _STARTUPINFOA
{
DWORD cb;
LPSTR lpReserved;
LPSTR lpDesktop;
LPSTR lpTitle;
DWORD dwX;
DWORD dwY;
DWORD dwXSize;
DWORD dwYSize;
DWORD dwXCountChars;
DWORD dwYCountChars;
DWORD dwFillAttribute;
DWORD dwFlags;
WORD wShowWindow;
WORD cbReserved2;
LPBYTE lpReserved2;
HANDLE hStdInput;
HANDLE hStdOutput;
HANDLE hStdError;
}
;

typedef unsigned __int16 WORD
;

typedef BYTE *LPBYTE
;

typedef unsigned __int8 BYTE
;

typedef unsigned int UINT
;

typedef const WCHAR *LPCWSTR
;

typedef THREADENTRY32 *LPTHREADENTRY32
;

typedef ULONG_PTR DWORD_PTR
;

typedef ULONG_PTR *PSIZE_T
;

typedef DWORD64 (__stdcall *PGET_MODULE_BASE_ROUTINE64)(HANDLE hProcess, DWORD64 Address)
;

typedef unsigned __int64 DWORD64
;

typedef PVOID (__stdcall *PFUNCTION_TABLE_ACCESS_ROUTINE64)(HANDLE ahProcess, DWORD64 AddrBase)
;

struct _RTL_CRITICAL_SECTION
{
PRTL_CRITICAL_SECTION_DEBUG DebugInfo;
LONG LockCount;
LONG RecursionCount;
HANDLE OwningThread;
HANDLE LockSemaphore;
ULONG_PTR SpinCount;
}
;

typedef struct _RTL_CRITICAL_SECTION_DEBUG *PRTL_CRITICAL_SECTION_DEBUG
;

struct _RTL_CRITICAL_SECTION_DEBUG
{
WORD Type;
WORD CreatorBackTraceIndex;
struct _RTL_CRITICAL_SECTION *CriticalSection;
LIST_ENTRY ProcessLocksList;
DWORD EntryCount;
DWORD ContentionCount;
DWORD Flags;
WORD CreatorBackTraceIndexHigh;
WORD SpareWORD;
}
;

typedef struct _LIST_ENTRY LIST_ENTRY
;

struct _LIST_ENTRY
{
struct _LIST_ENTRY *Flink;
struct _LIST_ENTRY *Blink;
}
;

typedef DWORD *LPDWORD
;

struct sockaddr
{
ADDRESS_FAMILY sa_family;
CHAR sa_data[14];
}
;

typedef USHORT ADDRESS_FAMILY
;

typedef unsigned __int16 USHORT
;

struct D3D12_VERSIONED_ROOT_SIGNATURE_DESC
{
D3D_ROOT_SIGNATURE_VERSION Version;
union
{
D3D12_ROOT_SIGNATURE_DESC Desc_1_0;
D3D12_ROOT_SIGNATURE_DESC1 Desc_1_1;
};
}
;

enum D3D_ROOT_SIGNATURE_VERSION
{
D3D_ROOT_SIGNATURE_VERSION_1 = 0x1,
D3D_ROOT_SIGNATURE_VERSION_1_0 = 0x1,
D3D_ROOT_SIGNATURE_VERSION_1_1 = 0x2,
}
;

union D3D12_VERSIONED_ROOT_SIGNATURE_DESC::$7DF868A668695248CB0996B829D8D97E
{
D3D12_ROOT_SIGNATURE_DESC Desc_1_0;
D3D12_ROOT_SIGNATURE_DESC1 Desc_1_1;
}
;

struct D3D12_ROOT_SIGNATURE_DESC
{
UINT NumParameters;
const D3D12_ROOT_PARAMETER *pParameters;
UINT NumStaticSamplers;
const D3D12_STATIC_SAMPLER_DESC *pStaticSamplers;
D3D12_ROOT_SIGNATURE_FLAGS Flags;
}
;

struct D3D12_ROOT_PARAMETER
{
D3D12_ROOT_PARAMETER_TYPE ParameterType;
union
{
D3D12_ROOT_DESCRIPTOR_TABLE DescriptorTable;
D3D12_ROOT_CONSTANTS Constants;
D3D12_ROOT_DESCRIPTOR Descriptor;
};
D3D12_SHADER_VISIBILITY ShaderVisibility;
}
;

enum D3D12_ROOT_PARAMETER_TYPE
{
D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE = 0x0,
D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS = 0x1,
D3D12_ROOT_PARAMETER_TYPE_CBV = 0x2,
D3D12_ROOT_PARAMETER_TYPE_SRV = 0x3,
D3D12_ROOT_PARAMETER_TYPE_UAV = 0x4,
}
;

union D3D12_ROOT_PARAMETER::$B62A4B5287FBA555E6E12E3BC44405A7
{
D3D12_ROOT_DESCRIPTOR_TABLE DescriptorTable;
D3D12_ROOT_CONSTANTS Constants;
D3D12_ROOT_DESCRIPTOR Descriptor;
}
;

struct D3D12_ROOT_DESCRIPTOR_TABLE
{
UINT NumDescriptorRanges;
const D3D12_DESCRIPTOR_RANGE *pDescriptorRanges;
}
;

struct D3D12_DESCRIPTOR_RANGE
{
D3D12_DESCRIPTOR_RANGE_TYPE RangeType;
UINT NumDescriptors;
UINT BaseShaderRegister;
UINT RegisterSpace;
UINT OffsetInDescriptorsFromTableStart;
}
;

enum D3D12_DESCRIPTOR_RANGE_TYPE
{
D3D12_DESCRIPTOR_RANGE_TYPE_SRV = 0x0,
D3D12_DESCRIPTOR_RANGE_TYPE_UAV = 0x1,
D3D12_DESCRIPTOR_RANGE_TYPE_CBV = 0x2,
D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER = 0x3,
}
;

struct D3D12_ROOT_CONSTANTS
{
UINT ShaderRegister;
UINT RegisterSpace;
UINT Num32BitValues;
}
;

struct D3D12_ROOT_DESCRIPTOR
{
UINT ShaderRegister;
UINT RegisterSpace;
}
;

enum D3D12_SHADER_VISIBILITY
{
D3D12_SHADER_VISIBILITY_ALL = 0x0,
D3D12_SHADER_VISIBILITY_VERTEX = 0x1,
D3D12_SHADER_VISIBILITY_HULL = 0x2,
D3D12_SHADER_VISIBILITY_DOMAIN = 0x3,
D3D12_SHADER_VISIBILITY_GEOMETRY = 0x4,
D3D12_SHADER_VISIBILITY_PIXEL = 0x5,
}
;

struct D3D12_STATIC_SAMPLER_DESC
{
D3D12_FILTER Filter;
D3D12_TEXTURE_ADDRESS_MODE AddressU;
D3D12_TEXTURE_ADDRESS_MODE AddressV;
D3D12_TEXTURE_ADDRESS_MODE AddressW;
FLOAT MipLODBias;
UINT MaxAnisotropy;
D3D12_COMPARISON_FUNC ComparisonFunc;
D3D12_STATIC_BORDER_COLOR BorderColor;
FLOAT MinLOD;
FLOAT MaxLOD;
UINT ShaderRegister;
UINT RegisterSpace;
D3D12_SHADER_VISIBILITY ShaderVisibility;
}
;

enum D3D12_FILTER
{
D3D12_FILTER_MIN_MAG_MIP_POINT = 0x0,
D3D12_FILTER_MIN_MAG_POINT_MIP_LINEAR = 0x1,
D3D12_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT = 0x4,
D3D12_FILTER_MIN_POINT_MAG_MIP_LINEAR = 0x5,
D3D12_FILTER_MIN_LINEAR_MAG_MIP_POINT = 0x10,
D3D12_FILTER_MIN_LINEAR_MAG_POINT_MIP_LINEAR = 0x11,
D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT = 0x14,
D3D12_FILTER_MIN_MAG_MIP_LINEAR = 0x15,
D3D12_FILTER_ANISOTROPIC = 0x55,
D3D12_FILTER_COMPARISON_MIN_MAG_MIP_POINT = 0x80,
D3D12_FILTER_COMPARISON_MIN_MAG_POINT_MIP_LINEAR = 0x81,
D3D12_FILTER_COMPARISON_MIN_POINT_MAG_LINEAR_MIP_POINT = 0x84,
D3D12_FILTER_COMPARISON_MIN_POINT_MAG_MIP_LINEAR = 0x85,
D3D12_FILTER_COMPARISON_MIN_LINEAR_MAG_MIP_POINT = 0x90,
D3D12_FILTER_COMPARISON_MIN_LINEAR_MAG_POINT_MIP_LINEAR = 0x91,
D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT = 0x94,
D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR = 0x95,
D3D12_FILTER_COMPARISON_ANISOTROPIC = 0xD5,
D3D12_FILTER_MINIMUM_MIN_MAG_MIP_POINT = 0x100,
D3D12_FILTER_MINIMUM_MIN_MAG_POINT_MIP_LINEAR = 0x101,
D3D12_FILTER_MINIMUM_MIN_POINT_MAG_LINEAR_MIP_POINT = 0x104,
D3D12_FILTER_MINIMUM_MIN_POINT_MAG_MIP_LINEAR = 0x105,
D3D12_FILTER_MINIMUM_MIN_LINEAR_MAG_MIP_POINT = 0x110,
D3D12_FILTER_MINIMUM_MIN_LINEAR_MAG_POINT_MIP_LINEAR = 0x111,
D3D12_FILTER_MINIMUM_MIN_MAG_LINEAR_MIP_POINT = 0x114,
D3D12_FILTER_MINIMUM_MIN_MAG_MIP_LINEAR = 0x115,
D3D12_FILTER_MINIMUM_ANISOTROPIC = 0x155,
D3D12_FILTER_MAXIMUM_MIN_MAG_MIP_POINT = 0x180,
D3D12_FILTER_MAXIMUM_MIN_MAG_POINT_MIP_LINEAR = 0x181,
D3D12_FILTER_MAXIMUM_MIN_POINT_MAG_LINEAR_MIP_POINT = 0x184,
D3D12_FILTER_MAXIMUM_MIN_POINT_MAG_MIP_LINEAR = 0x185,
D3D12_FILTER_MAXIMUM_MIN_LINEAR_MAG_MIP_POINT = 0x190,
D3D12_FILTER_MAXIMUM_MIN_LINEAR_MAG_POINT_MIP_LINEAR = 0x191,
D3D12_FILTER_MAXIMUM_MIN_MAG_LINEAR_MIP_POINT = 0x194,
D3D12_FILTER_MAXIMUM_MIN_MAG_MIP_LINEAR = 0x195,
D3D12_FILTER_MAXIMUM_ANISOTROPIC = 0x1D5,
}
;

enum D3D12_TEXTURE_ADDRESS_MODE
{
D3D12_TEXTURE_ADDRESS_MODE_WRAP = 0x1,
D3D12_TEXTURE_ADDRESS_MODE_MIRROR = 0x2,
D3D12_TEXTURE_ADDRESS_MODE_CLAMP = 0x3,
D3D12_TEXTURE_ADDRESS_MODE_BORDER = 0x4,
D3D12_TEXTURE_ADDRESS_MODE_MIRROR_ONCE = 0x5,
}
;

typedef float FLOAT
;

enum D3D12_COMPARISON_FUNC
{
D3D12_COMPARISON_FUNC_NEVER = 0x1,
D3D12_COMPARISON_FUNC_LESS = 0x2,
D3D12_COMPARISON_FUNC_EQUAL = 0x3,
D3D12_COMPARISON_FUNC_LESS_EQUAL = 0x4,
D3D12_COMPARISON_FUNC_GREATER = 0x5,
D3D12_COMPARISON_FUNC_NOT_EQUAL = 0x6,
D3D12_COMPARISON_FUNC_GREATER_EQUAL = 0x7,
D3D12_COMPARISON_FUNC_ALWAYS = 0x8,
}
;

enum D3D12_STATIC_BORDER_COLOR
{
D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK = 0x0,
D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK = 0x1,
D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE = 0x2,
}
;

enum D3D12_ROOT_SIGNATURE_FLAGS
{
D3D12_ROOT_SIGNATURE_FLAG_NONE = 0x0,
D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT = 0x1,
D3D12_ROOT_SIGNATURE_FLAG_DENY_VERTEX_SHADER_ROOT_ACCESS = 0x2,
D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS = 0x4,
D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS = 0x8,
D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS = 0x10,
D3D12_ROOT_SIGNATURE_FLAG_DENY_PIXEL_SHADER_ROOT_ACCESS = 0x20,
D3D12_ROOT_SIGNATURE_FLAG_ALLOW_STREAM_OUTPUT = 0x40,
D3D12_ROOT_SIGNATURE_FLAG_LOCAL_ROOT_SIGNATURE = 0x80,
}
;

struct D3D12_ROOT_SIGNATURE_DESC1
{
UINT NumParameters;
const D3D12_ROOT_PARAMETER1 *pParameters;
UINT NumStaticSamplers;
const D3D12_STATIC_SAMPLER_DESC *pStaticSamplers;
D3D12_ROOT_SIGNATURE_FLAGS Flags;
}
;

struct D3D12_ROOT_PARAMETER1
{
D3D12_ROOT_PARAMETER_TYPE ParameterType;
union
{
D3D12_ROOT_DESCRIPTOR_TABLE1 DescriptorTable;
D3D12_ROOT_CONSTANTS Constants;
D3D12_ROOT_DESCRIPTOR1 Descriptor;
};
D3D12_SHADER_VISIBILITY ShaderVisibility;
}
;

union D3D12_ROOT_PARAMETER1::$C6C1F9D9C964CBCE57E46D245E99749F
{
D3D12_ROOT_DESCRIPTOR_TABLE1 DescriptorTable;
D3D12_ROOT_CONSTANTS Constants;
D3D12_ROOT_DESCRIPTOR1 Descriptor;
}
;

struct D3D12_ROOT_DESCRIPTOR_TABLE1
{
UINT NumDescriptorRanges;
const D3D12_DESCRIPTOR_RANGE1 *pDescriptorRanges;
}
;

struct D3D12_DESCRIPTOR_RANGE1
{
D3D12_DESCRIPTOR_RANGE_TYPE RangeType;
UINT NumDescriptors;
UINT BaseShaderRegister;
UINT RegisterSpace;
D3D12_DESCRIPTOR_RANGE_FLAGS Flags;
UINT OffsetInDescriptorsFromTableStart;
}
;

enum D3D12_DESCRIPTOR_RANGE_FLAGS
{
D3D12_DESCRIPTOR_RANGE_FLAG_NONE = 0x0,
D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE = 0x1,
D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE = 0x2,
D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE = 0x4,
D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC = 0x8,
D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_STATIC_KEEPING_BUFFER_BOUNDS_CHECKS = 0x10000,
}
;

struct D3D12_ROOT_DESCRIPTOR1
{
UINT ShaderRegister;
UINT RegisterSpace;
D3D12_ROOT_DESCRIPTOR_FLAGS Flags;
}
;

enum D3D12_ROOT_DESCRIPTOR_FLAGS
{
D3D12_ROOT_DESCRIPTOR_FLAG_NONE = 0x0,
D3D12_ROOT_DESCRIPTOR_FLAG_DATA_VOLATILE = 0x2,
D3D12_ROOT_DESCRIPTOR_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE = 0x4,
D3D12_ROOT_DESCRIPTOR_FLAG_DATA_STATIC = 0x8,
}
;

typedef GUID IID
;

struct HWND__
{
int unused;
}
;

typedef const CHAR *LPCSTR
;

typedef unsigned __int64 size_t
;

struct HMONITOR__
{
int unused;
}
;

struct HDC__
{
int unused;
}
;

typedef ULONG_PTR *PDWORD_PTR
;

typedef struct _PROC_THREAD_ATTRIBUTE_LIST *LPPROC_THREAD_ATTRIBUTE_LIST
;

struct _OSVERSIONINFOEXW
{
DWORD dwOSVersionInfoSize;
DWORD dwMajorVersion;
DWORD dwMinorVersion;
DWORD dwBuildNumber;
DWORD dwPlatformId;
WCHAR szCSDVersion[128];
WORD wServicePackMajor;
WORD wServicePackMinor;
WORD wSuiteMask;
BYTE wProductType;
BYTE wReserved;
}
;

typedef ULONGLONG DWORDLONG
;

typedef unsigned __int64 ULONGLONG
;

typedef unsigned __int16 u_short
;

typedef struct HKL__ *HKL
;

struct HKL__
{
int unused;
}
;

typedef ULONG_PTR HCRYPTPROV
;

typedef unsigned int ULONG
;

typedef enum _GET_FILEEX_INFO_LEVELS GET_FILEEX_INFO_LEVELS
;

enum _GET_FILEEX_INFO_LEVELS
{
GetFileExInfoStandard = 0x0,
GetFileExMaxInfoLevel = 0x1,
}
;

typedef void *RPC_AUTH_IDENTITY_HANDLE
;

typedef DWORD LCID
;

typedef DWORD LCTYPE
;

typedef union _ULARGE_INTEGER ULARGE_INTEGER
;

union _ULARGE_INTEGER
{
struct
{
DWORD LowPart;
DWORD HighPart;
};
struct _ULARGE_INTEGER::$0354AA9C204208F00D0965D07BBE7FAC u;
ULONGLONG QuadPart;
}
;

struct _ULARGE_INTEGER::$0354AA9C204208F00D0965D07BBE7FAC
{
DWORD LowPart;
DWORD HighPart;
}
;

struct HKEY__
{
int unused;
}
;

typedef UINT_PTR WPARAM
;

typedef unsigned __int64 UINT_PTR
;

struct _SYSTEMTIME
{
WORD wYear;
WORD wMonth;
WORD wDayOfWeek;
WORD wDay;
WORD wHour;
WORD wMinute;
WORD wSecond;
WORD wMilliseconds;
}
;

typedef struct tagRECT RECT
;

struct tagRECT
{
LONG left;
LONG top;
LONG right;
LONG bottom;
}
;

typedef struct tagPOINT POINT
;

struct tagPOINT
{
LONG x;
LONG y;
}
;

typedef struct _FILETIME *LPFILETIME
;

struct _FILETIME
{
DWORD dwLowDateTime;
DWORD dwHighDateTime;
}
;

struct _DISPLAY_DEVICEW
{
DWORD cb;
WCHAR DeviceName[32];
WCHAR DeviceString[128];
DWORD StateFlags;
WCHAR DeviceID[128];
WCHAR DeviceKey[128];
}
;

struct in_addr
{
union in_addr::$4F64C6817212FE4AF89030399F21EE2D S_un;
}
;

union in_addr::$4F64C6817212FE4AF89030399F21EE2D
{
struct in_addr::$4F64C6817212FE4AF89030399F21EE2D::$F085A1F6735C7CEA9C650424FAF692B1 S_un_b;
struct in_addr::$4F64C6817212FE4AF89030399F21EE2D::$B9D7529FFD1842B2B059BD2E926FB2C5 S_un_w;
ULONG S_addr;
}
;

struct in_addr::$4F64C6817212FE4AF89030399F21EE2D::$F085A1F6735C7CEA9C650424FAF692B1
{
UCHAR s_b1;
UCHAR s_b2;
UCHAR s_b3;
UCHAR s_b4;
}
;

typedef unsigned __int8 UCHAR
;

struct in_addr::$4F64C6817212FE4AF89030399F21EE2D::$B9D7529FFD1842B2B059BD2E926FB2C5
{
USHORT s_w1;
USHORT s_w2;
}
;

typedef HKEY *PHKEY
;

typedef struct HKEY__ *HKEY
;

typedef ACCESS_MASK REGSAM
;

typedef DWORD ACCESS_MASK
;

struct HSTRING_HEADER
{
union HSTRING_HEADER::$F359371FD90076C908911EE40321603B Reserved;
}
;

union HSTRING_HEADER::$F359371FD90076C908911EE40321603B
{
PVOID Reserved1;
char Reserved2[24];
}
;

typedef HSTRING__ *HSTRING
;

struct HSTRING__
{
int unused;
}
;

typedef struct _devicemodeA DEVMODEA
;

struct _devicemodeA
{
BYTE dmDeviceName[32];
WORD dmSpecVersion;
WORD dmDriverVersion;
WORD dmSize;
WORD dmDriverExtra;
DWORD dmFields;
union
{
struct
{
__int16 dmOrientation;
__int16 dmPaperSize;
__int16 dmPaperLength;
__int16 dmPaperWidth;
__int16 dmScale;
__int16 dmCopies;
__int16 dmDefaultSource;
__int16 dmPrintQuality;
};
struct
{
POINTL dmPosition;
DWORD dmDisplayOrientation;
DWORD dmDisplayFixedOutput;
};
};
__int16 dmColor;
__int16 dmDuplex;
__int16 dmYResolution;
__int16 dmTTOption;
__int16 dmCollate;
BYTE dmFormName[32];
WORD dmLogPixels;
DWORD dmBitsPerPel;
DWORD dmPelsWidth;
DWORD dmPelsHeight;
union
{
DWORD dmDisplayFlags;
DWORD dmNup;
};
DWORD dmDisplayFrequency;
DWORD dmICMMethod;
DWORD dmICMIntent;
DWORD dmMediaType;
DWORD dmDitherType;
DWORD dmReserved1;
DWORD dmReserved2;
DWORD dmPanningWidth;
DWORD dmPanningHeight;
}
;

union _devicemodeA::$CB1E1A2E30D5738ACA9AADF670A603C7
{
struct
{
__int16 dmOrientation;
__int16 dmPaperSize;
__int16 dmPaperLength;
__int16 dmPaperWidth;
__int16 dmScale;
__int16 dmCopies;
__int16 dmDefaultSource;
__int16 dmPrintQuality;
};
struct
{
POINTL dmPosition;
DWORD dmDisplayOrientation;
DWORD dmDisplayFixedOutput;
};
}
;

struct _devicemodeA::$CB1E1A2E30D5738ACA9AADF670A603C7::$A4EE175A7532F35C00DA5CAD042934DF
{
__int16 dmOrientation;
__int16 dmPaperSize;
__int16 dmPaperLength;
__int16 dmPaperWidth;
__int16 dmScale;
__int16 dmCopies;
__int16 dmDefaultSource;
__int16 dmPrintQuality;
}
;

struct _devicemodeA::$CB1E1A2E30D5738ACA9AADF670A603C7::$604F2BC6924E02F5722A52FC79BC44F9
{
POINTL dmPosition;
DWORD dmDisplayOrientation;
DWORD dmDisplayFixedOutput;
}
;

typedef struct _POINTL POINTL
;

struct _POINTL
{
LONG x;
LONG y;
}
;

union _devicemodeA::$4FBEBCCE69364E072421C9DF045BB77C
{
DWORD dmDisplayFlags;
DWORD dmNup;
}
;

typedef unsigned int UINT32
;

typedef struct _TOKEN_PRIVILEGES *PTOKEN_PRIVILEGES
;

struct _TOKEN_PRIVILEGES
{
DWORD PrivilegeCount;
LUID_AND_ATTRIBUTES Privileges[1];
}
;

typedef struct _LUID_AND_ATTRIBUTES LUID_AND_ATTRIBUTES
;

struct _LUID_AND_ATTRIBUTES
{
LUID Luid;
DWORD Attributes;
}
;

typedef struct _LUID LUID
;

struct _LUID
{
DWORD LowPart;
LONG HighPart;
}
;

typedef DWORD *PDWORD
;

typedef struct _XINPUT_CAPABILITIES XINPUT_CAPABILITIES
;

struct _XINPUT_CAPABILITIES
{
BYTE Type;
BYTE SubType;
WORD Flags;
XINPUT_GAMEPAD Gamepad;
XINPUT_VIBRATION Vibration;
}
;

typedef struct _XINPUT_GAMEPAD XINPUT_GAMEPAD
;

struct _XINPUT_GAMEPAD
{
WORD wButtons;
BYTE bLeftTrigger;
BYTE bRightTrigger;
SHORT sThumbLX;
SHORT sThumbLY;
SHORT sThumbRX;
SHORT sThumbRY;
}
;

typedef __int16 SHORT
;

typedef struct _XINPUT_VIBRATION XINPUT_VIBRATION
;

struct _XINPUT_VIBRATION
{
WORD wLeftMotorSpeed;
WORD wRightMotorSpeed;
}
;

typedef DWORD COLORREF
;

typedef struct HDC__ *HDC
;

typedef struct tagMSG MSG
;

struct tagMSG
{
HWND hwnd;
UINT message;
WPARAM wParam;
LPARAM lParam;
DWORD time;
POINT pt;
}
;

typedef struct HWND__ *HWND
;

typedef LONG_PTR LPARAM
;

typedef __int64 LONG_PTR
;

struct HMIXEROBJ__
{
int unused;
}
;

typedef struct _HIDP_PREPARSED_DATA *PHIDP_PREPARSED_DATA
;

struct _SP_DEVICE_INTERFACE_DATA
{
DWORD cbSize;
GUID InterfaceClassGuid;
DWORD Flags;
ULONG_PTR Reserved;
}
;

struct _HIDP_VALUE_CAPS
{
USAGE UsagePage;
UCHAR ReportID;
BOOLEAN IsAlias;
USHORT BitField;
USHORT LinkCollection;
USAGE LinkUsage;
USAGE LinkUsagePage;
BOOLEAN IsRange;
BOOLEAN IsStringRange;
BOOLEAN IsDesignatorRange;
BOOLEAN IsAbsolute;
BOOLEAN HasNull;
UCHAR Reserved;
USHORT BitSize;
USHORT ReportCount;
USHORT Reserved2[5];
ULONG UnitsExp;
ULONG Units;
LONG LogicalMin;
LONG LogicalMax;
LONG PhysicalMin;
LONG PhysicalMax;
union
{
struct _HIDP_VALUE_CAPS::$D10B5F657B465D66794202428CB38B41::$83D0A1D806B42BB3CFEB24AD25988CD4 Range;
struct _HIDP_VALUE_CAPS::$D10B5F657B465D66794202428CB38B41::$9A2DEDAE27CA526CD6B2E1277E119468 NotRange;
};
}
;

typedef USHORT USAGE
;

typedef BYTE BOOLEAN
;

union _HIDP_VALUE_CAPS::$D10B5F657B465D66794202428CB38B41
{
struct _HIDP_VALUE_CAPS::$D10B5F657B465D66794202428CB38B41::$83D0A1D806B42BB3CFEB24AD25988CD4 Range;
struct _HIDP_VALUE_CAPS::$D10B5F657B465D66794202428CB38B41::$9A2DEDAE27CA526CD6B2E1277E119468 NotRange;
}
;

struct _HIDP_VALUE_CAPS::$D10B5F657B465D66794202428CB38B41::$83D0A1D806B42BB3CFEB24AD25988CD4
{
USAGE UsageMin;
USAGE UsageMax;
USHORT StringMin;
USHORT StringMax;
USHORT DesignatorMin;
USHORT DesignatorMax;
USHORT DataIndexMin;
USHORT DataIndexMax;
}
;

struct _HIDP_VALUE_CAPS::$D10B5F657B465D66794202428CB38B41::$9A2DEDAE27CA526CD6B2E1277E119468
{
USAGE Usage;
USAGE Reserved1;
USHORT StringIndex;
USHORT Reserved2;
USHORT DesignatorIndex;
USHORT Reserved3;
USHORT DataIndex;
USHORT Reserved4;
}
;

struct _HIDP_CAPS
{
USAGE Usage;
USAGE UsagePage;
USHORT InputReportByteLength;
USHORT OutputReportByteLength;
USHORT FeatureReportByteLength;
USHORT Reserved[17];
USHORT NumberLinkCollectionNodes;
USHORT NumberInputButtonCaps;
USHORT NumberInputValueCaps;
USHORT NumberInputDataIndices;
USHORT NumberOutputButtonCaps;
USHORT NumberOutputValueCaps;
USHORT NumberOutputDataIndices;
USHORT NumberFeatureButtonCaps;
USHORT NumberFeatureValueCaps;
USHORT NumberFeatureDataIndices;
}
;

struct _HIDD_ATTRIBUTES
{
ULONG Size;
USHORT VendorID;
USHORT ProductID;
USHORT VersionNumber;
}
;

typedef DEVNODE *PDEVINST
;

typedef DWORD DEVNODE
;

typedef DWORD DEVINST
;

typedef PRTL_CRITICAL_SECTION LPCRITICAL_SECTION
;

typedef struct _RTL_CRITICAL_SECTION *PRTL_CRITICAL_SECTION
;

typedef BOOL *LPBOOL
;

typedef UINT_PTR SOCKET
;

struct $BC2FB811D417144E831EE3AEA4A279C8
{
DWORD dwStructSize;
LPSTR lpszScheme;
DWORD dwSchemeLength;
INTERNET_SCHEME nScheme;
LPSTR lpszHostName;
DWORD dwHostNameLength;
INTERNET_PORT nPort;
LPSTR lpszUserName;
DWORD dwUserNameLength;
LPSTR lpszPassword;
DWORD dwPasswordLength;
LPSTR lpszUrlPath;
DWORD dwUrlPathLength;
LPSTR lpszExtraInfo;
DWORD dwExtraInfoLength;
}
;

typedef enum $5BDA056A888DC5F03790D737B7575A6D INTERNET_SCHEME
;

enum $5BDA056A888DC5F03790D737B7575A6D
{
INTERNET_SCHEME_PARTIAL = 0xFFFFFFFE,
INTERNET_SCHEME_UNKNOWN = 0xFFFFFFFF,
INTERNET_SCHEME_DEFAULT = 0x0,
INTERNET_SCHEME_FTP = 0x1,
INTERNET_SCHEME_GOPHER = 0x2,
INTERNET_SCHEME_HTTP = 0x3,
INTERNET_SCHEME_HTTPS = 0x4,
INTERNET_SCHEME_FILE = 0x5,
INTERNET_SCHEME_NEWS = 0x6,
INTERNET_SCHEME_MAILTO = 0x7,
INTERNET_SCHEME_SOCKS = 0x8,
INTERNET_SCHEME_JAVASCRIPT = 0x9,
INTERNET_SCHEME_VBSCRIPT = 0xA,
INTERNET_SCHEME_RES = 0xB,
INTERNET_SCHEME_FIRST = 0x1,
INTERNET_SCHEME_LAST = 0xB,
}
;

typedef WORD INTERNET_PORT
;

typedef RTL_SRWLOCK *PSRWLOCK
;

typedef union _LARGE_INTEGER LARGE_INTEGER
;

union _LARGE_INTEGER
{
struct
{
DWORD LowPart;
LONG HighPart;
};
struct _LARGE_INTEGER::$837407842DC9087486FDFA5FEB63B74E u;
LONGLONG QuadPart;
}
;

struct _LARGE_INTEGER::$837407842DC9087486FDFA5FEB63B74E
{
DWORD LowPart;
LONG HighPart;
}
;

typedef __int64 LONGLONG
;

typedef UCHAR *PUCHAR
;

typedef struct _CRYPT_DECODE_PARA *PCRYPT_DECODE_PARA
;

struct _CRYPT_DECODE_PARA
{
DWORD cbSize;
PFN_CRYPT_ALLOC pfnAlloc;
PFN_CRYPT_FREE pfnFree;
}
;

typedef LPVOID (__stdcall *PFN_CRYPT_ALLOC)(size_t cbSize)
;

typedef void (__stdcall *PFN_CRYPT_FREE)(LPVOID pv)
;

typedef struct _CRYPTPROTECT_PROMPTSTRUCT CRYPTPROTECT_PROMPTSTRUCT
;

struct _CRYPTPROTECT_PROMPTSTRUCT
{
DWORD cbSize;
DWORD dwPromptFlags;
HWND hwndApp;
LPCWSTR szPrompt;
}
;

struct IMFMediaType
{
struct IMFMediaTypeVtbl *lpVtbl;
}
;

struct IMFMediaTypeVtbl
{
HRESULT (__stdcall *QueryInterface)(IMFMediaType *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IMFMediaType *This);
ULONG (__stdcall *Release)(IMFMediaType *This);
HRESULT (__stdcall *GetItem)(IMFMediaType *This, const GUID *const guidKey, PROPVARIANT *pValue);
HRESULT (__stdcall *GetItemType)(IMFMediaType *This, const GUID *const guidKey, MF_ATTRIBUTE_TYPE *pType);
HRESULT (__stdcall *CompareItem)(IMFMediaType *This, const GUID *const guidKey, const PROPVARIANT *const Value, BOOL *pbResult);
HRESULT (__stdcall *Compare)(IMFMediaType *This, IMFAttributes *pTheirs, MF_ATTRIBUTES_MATCH_TYPE MatchType, BOOL *pbResult);
HRESULT (__stdcall *GetUINT32)(IMFMediaType *This, const GUID *const guidKey, UINT32 *punValue);
HRESULT (__stdcall *GetUINT64)(IMFMediaType *This, const GUID *const guidKey, UINT64 *punValue);
HRESULT (__stdcall *GetDouble)(IMFMediaType *This, const GUID *const guidKey, double *pfValue);
HRESULT (__stdcall *GetGUID)(IMFMediaType *This, const GUID *const guidKey, GUID *pguidValue);
HRESULT (__stdcall *GetStringLength)(IMFMediaType *This, const GUID *const guidKey, UINT32 *pcchLength);
HRESULT (__stdcall *GetString)(IMFMediaType *This, const GUID *const guidKey, LPWSTR pwszValue, UINT32 cchBufSize, UINT32 *pcchLength);
HRESULT (__stdcall *GetAllocatedString)(IMFMediaType *This, const GUID *const guidKey, LPWSTR *ppwszValue, UINT32 *pcchLength);
HRESULT (__stdcall *GetBlobSize)(IMFMediaType *This, const GUID *const guidKey, UINT32 *pcbBlobSize);
HRESULT (__stdcall *GetBlob)(IMFMediaType *This, const GUID *const guidKey, UINT8 *pBuf, UINT32 cbBufSize, UINT32 *pcbBlobSize);
HRESULT (__stdcall *GetAllocatedBlob)(IMFMediaType *This, const GUID *const guidKey, UINT8 **ppBuf, UINT32 *pcbSize);
HRESULT (__stdcall *GetUnknown)(IMFMediaType *This, const GUID *const guidKey, const IID *const riid, LPVOID *ppv);
HRESULT (__stdcall *SetItem)(IMFMediaType *This, const GUID *const guidKey, const PROPVARIANT *const Value);
HRESULT (__stdcall *DeleteItem)(IMFMediaType *This, const GUID *const guidKey);
HRESULT (__stdcall *DeleteAllItems)(IMFMediaType *This);
HRESULT (__stdcall *SetUINT32)(IMFMediaType *This, const GUID *const guidKey, UINT32 unValue);
HRESULT (__stdcall *SetUINT64)(IMFMediaType *This, const GUID *const guidKey, UINT64 unValue);
HRESULT (__stdcall *SetDouble)(IMFMediaType *This, const GUID *const guidKey, double fValue);
HRESULT (__stdcall *SetGUID)(IMFMediaType *This, const GUID *const guidKey, const GUID *const guidValue);
HRESULT (__stdcall *SetString)(IMFMediaType *This, const GUID *const guidKey, LPCWSTR wszValue);
HRESULT (__stdcall *SetBlob)(IMFMediaType *This, const GUID *const guidKey, const UINT8 *pBuf, UINT32 cbBufSize);
HRESULT (__stdcall *SetUnknown)(IMFMediaType *This, const GUID *const guidKey, IUnknown *pUnknown);
HRESULT (__stdcall *LockStore)(IMFMediaType *This);
HRESULT (__stdcall *UnlockStore)(IMFMediaType *This);
HRESULT (__stdcall *GetCount)(IMFMediaType *This, UINT32 *pcItems);
HRESULT (__stdcall *GetItemByIndex)(IMFMediaType *This, UINT32 unIndex, GUID *pguidKey, PROPVARIANT *pValue);
HRESULT (__stdcall *CopyAllItems)(IMFMediaType *This, IMFAttributes *pDest);
HRESULT (__stdcall *GetMajorType)(IMFMediaType *This, GUID *pguidMajorType);
HRESULT (__stdcall *IsCompressedFormat)(IMFMediaType *This, BOOL *pfCompressed);
HRESULT (__stdcall *IsEqual)(IMFMediaType *This, IMFMediaType *pIMediaType, DWORD *pdwFlags);
HRESULT (__stdcall *GetRepresentation)(IMFMediaType *This, GUID guidRepresentation, LPVOID *ppvRepresentation);
HRESULT (__stdcall *FreeRepresentation)(IMFMediaType *This, GUID guidRepresentation, LPVOID pvRepresentation);
}
;

typedef int HRESULT
;

typedef struct tagPROPVARIANT PROPVARIANT
;

struct tagPROPVARIANT
{
union
{
struct
{
VARTYPE vt;
PROPVAR_PAD1 wReserved1;
PROPVAR_PAD2 wReserved2;
PROPVAR_PAD3 wReserved3;
union
{
CHAR cVal;
UCHAR bVal;
SHORT iVal;
USHORT uiVal;
LONG lVal;
ULONG ulVal;
INT intVal;
UINT uintVal;
LARGE_INTEGER hVal;
ULARGE_INTEGER uhVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
FILETIME filetime;
CLSID *puuid;
CLIPDATA *pclipdata;
BSTR bstrVal;
BSTRBLOB bstrblobVal;
BLOB blob;
LPSTR pszVal;
LPWSTR pwszVal;
IUnknown *punkVal;
IDispatch *pdispVal;
IStream *pStream;
IStorage *pStorage;
LPVERSIONEDSTREAM pVersionedStream;
LPSAFEARRAY parray;
CAC cac;
CAUB caub;
CAI cai;
CAUI caui;
CAL cal;
CAUL caul;
CAH cah;
CAUH cauh;
CAFLT caflt;
CADBL cadbl;
CABOOL cabool;
CASCODE cascode;
CACY cacy;
CADATE cadate;
CAFILETIME cafiletime;
CACLSID cauuid;
CACLIPDATA caclipdata;
CABSTR cabstr;
CABSTRBLOB cabstrblob;
CALPSTR calpstr;
CALPWSTR calpwstr;
CAPROPVARIANT capropvar;
CHAR *pcVal;
UCHAR *pbVal;
SHORT *piVal;
USHORT *puiVal;
LONG *plVal;
ULONG *pulVal;
INT *pintVal;
UINT *puintVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
DECIMAL *pdecVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
LPSAFEARRAY *pparray;
PROPVARIANT *pvarVal;
};
};
DECIMAL decVal;
};
}
;

union tagPROPVARIANT::$B01A803922ACEB71FC353E1ACAA1539E
{
struct
{
VARTYPE vt;
PROPVAR_PAD1 wReserved1;
PROPVAR_PAD2 wReserved2;
PROPVAR_PAD3 wReserved3;
union
{
CHAR cVal;
UCHAR bVal;
SHORT iVal;
USHORT uiVal;
LONG lVal;
ULONG ulVal;
INT intVal;
UINT uintVal;
LARGE_INTEGER hVal;
ULARGE_INTEGER uhVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
FILETIME filetime;
CLSID *puuid;
CLIPDATA *pclipdata;
BSTR bstrVal;
BSTRBLOB bstrblobVal;
BLOB blob;
LPSTR pszVal;
LPWSTR pwszVal;
IUnknown *punkVal;
IDispatch *pdispVal;
IStream *pStream;
IStorage *pStorage;
LPVERSIONEDSTREAM pVersionedStream;
LPSAFEARRAY parray;
CAC cac;
CAUB caub;
CAI cai;
CAUI caui;
CAL cal;
CAUL caul;
CAH cah;
CAUH cauh;
CAFLT caflt;
CADBL cadbl;
CABOOL cabool;
CASCODE cascode;
CACY cacy;
CADATE cadate;
CAFILETIME cafiletime;
CACLSID cauuid;
CACLIPDATA caclipdata;
CABSTR cabstr;
CABSTRBLOB cabstrblob;
CALPSTR calpstr;
CALPWSTR calpwstr;
CAPROPVARIANT capropvar;
CHAR *pcVal;
UCHAR *pbVal;
SHORT *piVal;
USHORT *puiVal;
LONG *plVal;
ULONG *pulVal;
INT *pintVal;
UINT *puintVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
DECIMAL *pdecVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
LPSAFEARRAY *pparray;
PROPVARIANT *pvarVal;
};
};
DECIMAL decVal;
}
;

struct tagPROPVARIANT::$B01A803922ACEB71FC353E1ACAA1539E::$1A0FF913CB6A2700FBDFFDCC16233417
{
VARTYPE vt;
PROPVAR_PAD1 wReserved1;
PROPVAR_PAD2 wReserved2;
PROPVAR_PAD3 wReserved3;
union
{
CHAR cVal;
UCHAR bVal;
SHORT iVal;
USHORT uiVal;
LONG lVal;
ULONG ulVal;
INT intVal;
UINT uintVal;
LARGE_INTEGER hVal;
ULARGE_INTEGER uhVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
FILETIME filetime;
CLSID *puuid;
CLIPDATA *pclipdata;
BSTR bstrVal;
BSTRBLOB bstrblobVal;
BLOB blob;
LPSTR pszVal;
LPWSTR pwszVal;
IUnknown *punkVal;
IDispatch *pdispVal;
IStream *pStream;
IStorage *pStorage;
LPVERSIONEDSTREAM pVersionedStream;
LPSAFEARRAY parray;
CAC cac;
CAUB caub;
CAI cai;
CAUI caui;
CAL cal;
CAUL caul;
CAH cah;
CAUH cauh;
CAFLT caflt;
CADBL cadbl;
CABOOL cabool;
CASCODE cascode;
CACY cacy;
CADATE cadate;
CAFILETIME cafiletime;
CACLSID cauuid;
CACLIPDATA caclipdata;
CABSTR cabstr;
CABSTRBLOB cabstrblob;
CALPSTR calpstr;
CALPWSTR calpwstr;
CAPROPVARIANT capropvar;
CHAR *pcVal;
UCHAR *pbVal;
SHORT *piVal;
USHORT *puiVal;
LONG *plVal;
ULONG *pulVal;
INT *pintVal;
UINT *puintVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
DECIMAL *pdecVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
LPSAFEARRAY *pparray;
PROPVARIANT *pvarVal;
};
}
;

typedef unsigned __int16 VARTYPE
;

typedef WORD PROPVAR_PAD1
;

typedef WORD PROPVAR_PAD2
;

typedef WORD PROPVAR_PAD3
;

union tagPROPVARIANT::$::$1A0FF913CB6A2700FBDFFDCC16233417::$C55E7FD68DDBD4820BEEA04B5D0E46A7
{
CHAR cVal;
UCHAR bVal;
SHORT iVal;
USHORT uiVal;
LONG lVal;
ULONG ulVal;
INT intVal;
UINT uintVal;
LARGE_INTEGER hVal;
ULARGE_INTEGER uhVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
FILETIME filetime;
CLSID *puuid;
CLIPDATA *pclipdata;
BSTR bstrVal;
BSTRBLOB bstrblobVal;
BLOB blob;
LPSTR pszVal;
LPWSTR pwszVal;
IUnknown *punkVal;
IDispatch *pdispVal;
IStream *pStream;
IStorage *pStorage;
LPVERSIONEDSTREAM pVersionedStream;
LPSAFEARRAY parray;
CAC cac;
CAUB caub;
CAI cai;
CAUI caui;
CAL cal;
CAUL caul;
CAH cah;
CAUH cauh;
CAFLT caflt;
CADBL cadbl;
CABOOL cabool;
CASCODE cascode;
CACY cacy;
CADATE cadate;
CAFILETIME cafiletime;
CACLSID cauuid;
CACLIPDATA caclipdata;
CABSTR cabstr;
CABSTRBLOB cabstrblob;
CALPSTR calpstr;
CALPWSTR calpwstr;
CAPROPVARIANT capropvar;
CHAR *pcVal;
UCHAR *pbVal;
SHORT *piVal;
USHORT *puiVal;
LONG *plVal;
ULONG *pulVal;
INT *pintVal;
UINT *puintVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
DECIMAL *pdecVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
LPSAFEARRAY *pparray;
PROPVARIANT *pvarVal;
}
;

typedef int INT
;

typedef double DOUBLE
;

typedef __int16 VARIANT_BOOL
;

typedef LONG SCODE
;

typedef union tagCY CY
;

union tagCY
{
struct
{
ULONG Lo;
LONG Hi;
};
LONGLONG int64;
}
;

struct tagCY::$3EA7BC8C29B528C7CA1203FC489E132F
{
ULONG Lo;
LONG Hi;
}
;

typedef double DATE
;

typedef struct _FILETIME FILETIME
;

typedef GUID CLSID
;

typedef struct tagCLIPDATA CLIPDATA
;

struct tagCLIPDATA
{
ULONG cbSize;
LONG ulClipFmt;
BYTE *pClipData;
}
;

typedef OLECHAR *BSTR
;

typedef WCHAR OLECHAR
;

typedef struct tagBSTRBLOB BSTRBLOB
;

struct tagBSTRBLOB
{
ULONG cbSize;
BYTE *pData;
}
;

typedef struct tagBLOB BLOB
;

struct tagBLOB
{
ULONG cbSize;
BYTE *pBlobData;
}
;

struct IUnknown
{
struct IUnknownVtbl *lpVtbl;
}
;

struct IUnknownVtbl
{
HRESULT (__stdcall *QueryInterface)(IUnknown *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IUnknown *This);
ULONG (__stdcall *Release)(IUnknown *This);
}
;

struct IDispatch
{
struct IDispatchVtbl *lpVtbl;
}
;

struct IDispatchVtbl
{
HRESULT (__stdcall *QueryInterface)(IDispatch *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IDispatch *This);
ULONG (__stdcall *Release)(IDispatch *This);
HRESULT (__stdcall *GetTypeInfoCount)(IDispatch *This, UINT *pctinfo);
HRESULT (__stdcall *GetTypeInfo)(IDispatch *This, UINT iTInfo, LCID lcid, ITypeInfo **ppTInfo);
HRESULT (__stdcall *GetIDsOfNames)(IDispatch *This, const IID *const riid, LPOLESTR *rgszNames, UINT cNames, LCID lcid, DISPID *rgDispId);
HRESULT (__stdcall *Invoke)(IDispatch *This, DISPID dispIdMember, const IID *const riid, LCID lcid, WORD wFlags, DISPPARAMS *pDispParams, VARIANT *pVarResult, EXCEPINFO *pExcepInfo, UINT *puArgErr);
}
;

struct ITypeInfo
{
struct ITypeInfoVtbl *lpVtbl;
}
;

struct ITypeInfoVtbl
{
HRESULT (__stdcall *QueryInterface)(ITypeInfo *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(ITypeInfo *This);
ULONG (__stdcall *Release)(ITypeInfo *This);
HRESULT (__stdcall *GetTypeAttr)(ITypeInfo *This, TYPEATTR **ppTypeAttr);
HRESULT (__stdcall *GetTypeComp)(ITypeInfo *This, ITypeComp **ppTComp);
HRESULT (__stdcall *GetFuncDesc)(ITypeInfo *This, UINT index, FUNCDESC **ppFuncDesc);
HRESULT (__stdcall *GetVarDesc)(ITypeInfo *This, UINT index, VARDESC **ppVarDesc);
HRESULT (__stdcall *GetNames)(ITypeInfo *This, MEMBERID memid, BSTR *rgBstrNames, UINT cMaxNames, UINT *pcNames);
HRESULT (__stdcall *GetRefTypeOfImplType)(ITypeInfo *This, UINT index, HREFTYPE *pRefType);
HRESULT (__stdcall *GetImplTypeFlags)(ITypeInfo *This, UINT index, INT *pImplTypeFlags);
HRESULT (__stdcall *GetIDsOfNames)(ITypeInfo *This, LPOLESTR *rgszNames, UINT cNames, MEMBERID *pMemId);
HRESULT (__stdcall *Invoke)(ITypeInfo *This, PVOID pvInstance, MEMBERID memid, WORD wFlags, DISPPARAMS *pDispParams, VARIANT *pVarResult, EXCEPINFO *pExcepInfo, UINT *puArgErr);
HRESULT (__stdcall *GetDocumentation)(ITypeInfo *This, MEMBERID memid, BSTR *pBstrName, BSTR *pBstrDocString, DWORD *pdwHelpContext, BSTR *pBstrHelpFile);
HRESULT (__stdcall *GetDllEntry)(ITypeInfo *This, MEMBERID memid, INVOKEKIND invKind, BSTR *pBstrDllName, BSTR *pBstrName, WORD *pwOrdinal);
HRESULT (__stdcall *GetRefTypeInfo)(ITypeInfo *This, HREFTYPE hRefType, ITypeInfo **ppTInfo);
HRESULT (__stdcall *AddressOfMember)(ITypeInfo *This, MEMBERID memid, INVOKEKIND invKind, PVOID *ppv);
HRESULT (__stdcall *CreateInstance)(ITypeInfo *This, IUnknown *pUnkOuter, const IID *const riid, PVOID *ppvObj);
HRESULT (__stdcall *GetMops)(ITypeInfo *This, MEMBERID memid, BSTR *pBstrMops);
HRESULT (__stdcall *GetContainingTypeLib)(ITypeInfo *This, ITypeLib **ppTLib, UINT *pIndex);
void (__stdcall *ReleaseTypeAttr)(ITypeInfo *This, TYPEATTR *pTypeAttr);
void (__stdcall *ReleaseFuncDesc)(ITypeInfo *This, FUNCDESC *pFuncDesc);
void (__stdcall *ReleaseVarDesc)(ITypeInfo *This, VARDESC *pVarDesc);
}
;

typedef struct tagTYPEATTR TYPEATTR
;

struct tagTYPEATTR
{
GUID guid;
LCID lcid;
DWORD dwReserved;
MEMBERID memidConstructor;
MEMBERID memidDestructor;
LPOLESTR lpstrSchema;
ULONG cbSizeInstance;
TYPEKIND typekind;
WORD cFuncs;
WORD cVars;
WORD cImplTypes;
WORD cbSizeVft;
WORD cbAlignment;
WORD wTypeFlags;
WORD wMajorVerNum;
WORD wMinorVerNum;
TYPEDESC tdescAlias;
IDLDESC idldescType;
}
;

typedef DISPID MEMBERID
;

typedef LONG DISPID
;

typedef OLECHAR *LPOLESTR
;

typedef enum tagTYPEKIND TYPEKIND
;

enum tagTYPEKIND
{
TKIND_ENUM = 0x0,
TKIND_RECORD = 0x1,
TKIND_MODULE = 0x2,
TKIND_INTERFACE = 0x3,
TKIND_DISPATCH = 0x4,
TKIND_COCLASS = 0x5,
TKIND_ALIAS = 0x6,
TKIND_UNION = 0x7,
TKIND_MAX = 0x8,
}
;

typedef struct tagTYPEDESC TYPEDESC
;

struct tagTYPEDESC
{
union
{
struct tagTYPEDESC *lptdesc;
struct tagARRAYDESC *lpadesc;
HREFTYPE hreftype;
};
VARTYPE vt;
}
;

union tagTYPEDESC::$AC700B6542D8071E244CADABF8A32897
{
struct tagTYPEDESC *lptdesc;
struct tagARRAYDESC *lpadesc;
HREFTYPE hreftype;
}
;

struct tagARRAYDESC
{
TYPEDESC tdescElem;
USHORT cDims;
SAFEARRAYBOUND rgbounds[1];
}
;

typedef struct tagSAFEARRAYBOUND SAFEARRAYBOUND
;

struct tagSAFEARRAYBOUND
{
ULONG cElements;
LONG lLbound;
}
;

typedef DWORD HREFTYPE
;

typedef struct tagIDLDESC IDLDESC
;

struct tagIDLDESC
{
ULONG_PTR dwReserved;
USHORT wIDLFlags;
}
;

struct ITypeComp
{
struct ITypeCompVtbl *lpVtbl;
}
;

struct ITypeCompVtbl
{
HRESULT (__stdcall *QueryInterface)(ITypeComp *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(ITypeComp *This);
ULONG (__stdcall *Release)(ITypeComp *This);
HRESULT (__stdcall *Bind)(ITypeComp *This, LPOLESTR szName, ULONG lHashVal, WORD wFlags, ITypeInfo **ppTInfo, DESCKIND *pDescKind, BINDPTR *pBindPtr);
HRESULT (__stdcall *BindType)(ITypeComp *This, LPOLESTR szName, ULONG lHashVal, ITypeInfo **ppTInfo, ITypeComp **ppTComp);
}
;

typedef enum tagDESCKIND DESCKIND
;

enum tagDESCKIND
{
DESCKIND_NONE = 0x0,
DESCKIND_FUNCDESC = 0x1,
DESCKIND_VARDESC = 0x2,
DESCKIND_TYPECOMP = 0x3,
DESCKIND_IMPLICITAPPOBJ = 0x4,
DESCKIND_MAX = 0x5,
}
;

typedef union tagBINDPTR BINDPTR
;

union tagBINDPTR
{
FUNCDESC *lpfuncdesc;
VARDESC *lpvardesc;
ITypeComp *lptcomp;
}
;

typedef struct tagFUNCDESC FUNCDESC
;

struct tagFUNCDESC
{
MEMBERID memid;
SCODE *lprgscode;
ELEMDESC *lprgelemdescParam;
FUNCKIND funckind;
INVOKEKIND invkind;
CALLCONV callconv;
SHORT cParams;
SHORT cParamsOpt;
SHORT oVft;
SHORT cScodes;
ELEMDESC elemdescFunc;
WORD wFuncFlags;
}
;

typedef struct tagELEMDESC ELEMDESC
;

struct tagELEMDESC
{
TYPEDESC tdesc;
union
{
IDLDESC idldesc;
PARAMDESC paramdesc;
};
}
;

union tagELEMDESC::$7C8F4CED1424251743D09680A1A0B07D
{
IDLDESC idldesc;
PARAMDESC paramdesc;
}
;

typedef struct tagPARAMDESC PARAMDESC
;

struct tagPARAMDESC
{
LPPARAMDESCEX pparamdescex;
USHORT wParamFlags;
}
;

typedef struct tagPARAMDESCEX *LPPARAMDESCEX
;

struct tagPARAMDESCEX
{
ULONG cBytes;
VARIANTARG varDefaultValue;
}
;

typedef VARIANT VARIANTARG
;

typedef struct tagVARIANT VARIANT
;

struct tagVARIANT
{
union
{
struct
{
VARTYPE vt;
WORD wReserved1;
WORD wReserved2;
WORD wReserved3;
union
{
LONGLONG llVal;
LONG lVal;
BYTE bVal;
SHORT iVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
BSTR bstrVal;
IUnknown *punkVal;
IDispatch *pdispVal;
SAFEARRAY *parray;
BYTE *pbVal;
SHORT *piVal;
LONG *plVal;
LONGLONG *pllVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
SAFEARRAY **pparray;
VARIANT *pvarVal;
PVOID byref;
CHAR cVal;
USHORT uiVal;
ULONG ulVal;
ULONGLONG ullVal;
INT intVal;
UINT uintVal;
DECIMAL *pdecVal;
CHAR *pcVal;
USHORT *puiVal;
ULONG *pulVal;
ULONGLONG *pullVal;
INT *pintVal;
UINT *puintVal;
struct
{
PVOID pvRecord;
IRecordInfo *pRecInfo;
};
};
};
DECIMAL decVal;
};
}
;

union tagVARIANT::$E93DC971A089CC95F6C875332324C1E7
{
struct
{
VARTYPE vt;
WORD wReserved1;
WORD wReserved2;
WORD wReserved3;
union
{
LONGLONG llVal;
LONG lVal;
BYTE bVal;
SHORT iVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
BSTR bstrVal;
IUnknown *punkVal;
IDispatch *pdispVal;
SAFEARRAY *parray;
BYTE *pbVal;
SHORT *piVal;
LONG *plVal;
LONGLONG *pllVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
SAFEARRAY **pparray;
VARIANT *pvarVal;
PVOID byref;
CHAR cVal;
USHORT uiVal;
ULONG ulVal;
ULONGLONG ullVal;
INT intVal;
UINT uintVal;
DECIMAL *pdecVal;
CHAR *pcVal;
USHORT *puiVal;
ULONG *pulVal;
ULONGLONG *pullVal;
INT *pintVal;
UINT *puintVal;
struct
{
PVOID pvRecord;
IRecordInfo *pRecInfo;
};
};
};
DECIMAL decVal;
}
;

struct tagVARIANT::$E93DC971A089CC95F6C875332324C1E7::$65D68C826D16CA47CF95571D7BFCD657
{
VARTYPE vt;
WORD wReserved1;
WORD wReserved2;
WORD wReserved3;
union
{
LONGLONG llVal;
LONG lVal;
BYTE bVal;
SHORT iVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
BSTR bstrVal;
IUnknown *punkVal;
IDispatch *pdispVal;
SAFEARRAY *parray;
BYTE *pbVal;
SHORT *piVal;
LONG *plVal;
LONGLONG *pllVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
SAFEARRAY **pparray;
VARIANT *pvarVal;
PVOID byref;
CHAR cVal;
USHORT uiVal;
ULONG ulVal;
ULONGLONG ullVal;
INT intVal;
UINT uintVal;
DECIMAL *pdecVal;
CHAR *pcVal;
USHORT *puiVal;
ULONG *pulVal;
ULONGLONG *pullVal;
INT *pintVal;
UINT *puintVal;
struct
{
PVOID pvRecord;
IRecordInfo *pRecInfo;
};
};
}
;

union tagVARIANT::$::$65D68C826D16CA47CF95571D7BFCD657::$E09503A454170B491AC1C4312CE36FE6
{
LONGLONG llVal;
LONG lVal;
BYTE bVal;
SHORT iVal;
FLOAT fltVal;
DOUBLE dblVal;
VARIANT_BOOL boolVal;
SCODE scode;
CY cyVal;
DATE date;
BSTR bstrVal;
IUnknown *punkVal;
IDispatch *pdispVal;
SAFEARRAY *parray;
BYTE *pbVal;
SHORT *piVal;
LONG *plVal;
LONGLONG *pllVal;
FLOAT *pfltVal;
DOUBLE *pdblVal;
VARIANT_BOOL *pboolVal;
SCODE *pscode;
CY *pcyVal;
DATE *pdate;
BSTR *pbstrVal;
IUnknown **ppunkVal;
IDispatch **ppdispVal;
SAFEARRAY **pparray;
VARIANT *pvarVal;
PVOID byref;
CHAR cVal;
USHORT uiVal;
ULONG ulVal;
ULONGLONG ullVal;
INT intVal;
UINT uintVal;
DECIMAL *pdecVal;
CHAR *pcVal;
USHORT *puiVal;
ULONG *pulVal;
ULONGLONG *pullVal;
INT *pintVal;
UINT *puintVal;
struct
{
PVOID pvRecord;
IRecordInfo *pRecInfo;
};
}
;

typedef struct tagSAFEARRAY SAFEARRAY
;

struct tagSAFEARRAY
{
USHORT cDims;
USHORT fFeatures;
ULONG cbElements;
ULONG cLocks;
PVOID pvData;
SAFEARRAYBOUND rgsabound[1];
}
;

typedef struct tagDEC DECIMAL
;

struct tagDEC
{
USHORT wReserved;
union
{
struct
{
BYTE scale;
BYTE sign;
};
USHORT signscale;
};
ULONG Hi32;
union
{
struct
{
ULONG Lo32;
ULONG Mid32;
};
ULONGLONG Lo64;
};
}
;

union tagDEC::$64EC678C49E7BE49873AFBFB7A849D34
{
struct
{
BYTE scale;
BYTE sign;
};
USHORT signscale;
}
;

struct tagDEC::$64EC678C49E7BE49873AFBFB7A849D34::$7F8459940C2B08BD5D82B0F27239141B
{
BYTE scale;
BYTE sign;
}
;

union tagDEC::$D28E26DEC3EC762C06C2AA9D0F7AC301
{
struct
{
ULONG Lo32;
ULONG Mid32;
};
ULONGLONG Lo64;
}
;

struct tagDEC::$D28E26DEC3EC762C06C2AA9D0F7AC301::$674876891A86A76F12C10005982BCA56
{
ULONG Lo32;
ULONG Mid32;
}
;

struct tagVARIANT::$::$::$E09503A454170B491AC1C4312CE36FE6::$0FDBD249F1AECD6A49409B6B82281578
{
PVOID pvRecord;
IRecordInfo *pRecInfo;
}
;

struct IRecordInfo
{
struct IRecordInfoVtbl *lpVtbl;
}
;

struct IRecordInfoVtbl
{
HRESULT (__stdcall *QueryInterface)(IRecordInfo *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IRecordInfo *This);
ULONG (__stdcall *Release)(IRecordInfo *This);
HRESULT (__stdcall *RecordInit)(IRecordInfo *This, PVOID pvNew);
HRESULT (__stdcall *RecordClear)(IRecordInfo *This, PVOID pvExisting);
HRESULT (__stdcall *RecordCopy)(IRecordInfo *This, PVOID pvExisting, PVOID pvNew);
HRESULT (__stdcall *GetGuid)(IRecordInfo *This, GUID *pguid);
HRESULT (__stdcall *GetName)(IRecordInfo *This, BSTR *pbstrName);
HRESULT (__stdcall *GetSize)(IRecordInfo *This, ULONG *pcbSize);
HRESULT (__stdcall *GetTypeInfo)(IRecordInfo *This, ITypeInfo **ppTypeInfo);
HRESULT (__stdcall *GetField)(IRecordInfo *This, PVOID pvData, LPCOLESTR szFieldName, VARIANT *pvarField);
HRESULT (__stdcall *GetFieldNoCopy)(IRecordInfo *This, PVOID pvData, LPCOLESTR szFieldName, VARIANT *pvarField, PVOID *ppvDataCArray);
HRESULT (__stdcall *PutField)(IRecordInfo *This, ULONG wFlags, PVOID pvData, LPCOLESTR szFieldName, VARIANT *pvarField);
HRESULT (__stdcall *PutFieldNoCopy)(IRecordInfo *This, ULONG wFlags, PVOID pvData, LPCOLESTR szFieldName, VARIANT *pvarField);
HRESULT (__stdcall *GetFieldNames)(IRecordInfo *This, ULONG *pcNames, BSTR *rgBstrNames);
BOOL (__stdcall *IsMatchingType)(IRecordInfo *This, IRecordInfo *pRecordInfo);
PVOID (__stdcall *RecordCreate)(IRecordInfo *This);
HRESULT (__stdcall *RecordCreateCopy)(IRecordInfo *This, PVOID pvSource, PVOID *ppvDest);
HRESULT (__stdcall *RecordDestroy)(IRecordInfo *This, PVOID pvRecord);
}
;

typedef const OLECHAR *LPCOLESTR
;

typedef enum tagFUNCKIND FUNCKIND
;

enum tagFUNCKIND
{
FUNC_VIRTUAL = 0x0,
FUNC_PUREVIRTUAL = 0x1,
FUNC_NONVIRTUAL = 0x2,
FUNC_STATIC = 0x3,
FUNC_DISPATCH = 0x4,
}
;

typedef enum tagINVOKEKIND INVOKEKIND
;

enum __bitmask tagINVOKEKIND
{
INVOKE_FUNC = 0x1,
INVOKE_PROPERTYGET = 0x2,
INVOKE_PROPERTYPUT = 0x4,
INVOKE_PROPERTYPUTREF = 0x8,
}
;

typedef enum tagCALLCONV CALLCONV
;

enum tagCALLCONV
{
CC_FASTCALL = 0x0,
CC_CDECL = 0x1,
CC_MSCPASCAL = 0x2,
CC_PASCAL = 0x2,
CC_MACPASCAL = 0x3,
CC_STDCALL = 0x4,
CC_FPFASTCALL = 0x5,
CC_SYSCALL = 0x6,
CC_MPWCDECL = 0x7,
CC_MPWPASCAL = 0x8,
CC_MAX = 0x9,
}
;

typedef struct tagVARDESC VARDESC
;

struct tagVARDESC
{
MEMBERID memid;
LPOLESTR lpstrSchema;
union
{
ULONG oInst;
VARIANT *lpvarValue;
};
ELEMDESC elemdescVar;
WORD wVarFlags;
VARKIND varkind;
}
;

union tagVARDESC::$E6274BD6A7149C9CC2413444FF769F0B
{
ULONG oInst;
VARIANT *lpvarValue;
}
;

typedef enum tagVARKIND VARKIND
;

enum tagVARKIND
{
VAR_PERINSTANCE = 0x0,
VAR_STATIC = 0x1,
VAR_CONST = 0x2,
VAR_DISPATCH = 0x3,
}
;

typedef struct tagDISPPARAMS DISPPARAMS
;

struct tagDISPPARAMS
{
VARIANTARG *rgvarg;
DISPID *rgdispidNamedArgs;
UINT cArgs;
UINT cNamedArgs;
}
;

typedef struct tagEXCEPINFO EXCEPINFO
;

struct tagEXCEPINFO
{
WORD wCode;
WORD wReserved;
BSTR bstrSource;
BSTR bstrDescription;
BSTR bstrHelpFile;
DWORD dwHelpContext;
PVOID pvReserved;
HRESULT (__stdcall *pfnDeferredFillIn)(struct tagEXCEPINFO *);
SCODE scode;
}
;

struct ITypeLib
{
struct ITypeLibVtbl *lpVtbl;
}
;

struct ITypeLibVtbl
{
HRESULT (__stdcall *QueryInterface)(ITypeLib *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(ITypeLib *This);
ULONG (__stdcall *Release)(ITypeLib *This);
UINT (__stdcall *GetTypeInfoCount)(ITypeLib *This);
HRESULT (__stdcall *GetTypeInfo)(ITypeLib *This, UINT index, ITypeInfo **ppTInfo);
HRESULT (__stdcall *GetTypeInfoType)(ITypeLib *This, UINT index, TYPEKIND *pTKind);
HRESULT (__stdcall *GetTypeInfoOfGuid)(ITypeLib *This, const GUID *const guid, ITypeInfo **ppTinfo);
HRESULT (__stdcall *GetLibAttr)(ITypeLib *This, TLIBATTR **ppTLibAttr);
HRESULT (__stdcall *GetTypeComp)(ITypeLib *This, ITypeComp **ppTComp);
HRESULT (__stdcall *GetDocumentation)(ITypeLib *This, INT index, BSTR *pBstrName, BSTR *pBstrDocString, DWORD *pdwHelpContext, BSTR *pBstrHelpFile);
HRESULT (__stdcall *IsName)(ITypeLib *This, LPOLESTR szNameBuf, ULONG lHashVal, BOOL *pfName);
HRESULT (__stdcall *FindName)(ITypeLib *This, LPOLESTR szNameBuf, ULONG lHashVal, ITypeInfo **ppTInfo, MEMBERID *rgMemId, USHORT *pcFound);
void (__stdcall *ReleaseTLibAttr)(ITypeLib *This, TLIBATTR *pTLibAttr);
}
;

typedef struct tagTLIBATTR TLIBATTR
;

struct tagTLIBATTR
{
GUID guid;
LCID lcid;
SYSKIND syskind;
WORD wMajorVerNum;
WORD wMinorVerNum;
WORD wLibFlags;
}
;

typedef enum tagSYSKIND SYSKIND
;

enum tagSYSKIND
{
SYS_WIN16 = 0x0,
SYS_WIN32 = 0x1,
SYS_MAC = 0x2,
SYS_WIN64 = 0x3,
}
;

struct IStream
{
struct IStreamVtbl *lpVtbl;
}
;

struct IStreamVtbl
{
HRESULT (__stdcall *QueryInterface)(IStream *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IStream *This);
ULONG (__stdcall *Release)(IStream *This);
HRESULT (__stdcall *Read)(IStream *This, void *pv, ULONG cb, ULONG *pcbRead);
HRESULT (__stdcall *Write)(IStream *This, const void *pv, ULONG cb, ULONG *pcbWritten);
HRESULT (__stdcall *Seek)(IStream *This, LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER *plibNewPosition);
HRESULT (__stdcall *SetSize)(IStream *This, ULARGE_INTEGER libNewSize);
HRESULT (__stdcall *CopyTo)(IStream *This, IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead, ULARGE_INTEGER *pcbWritten);
HRESULT (__stdcall *Commit)(IStream *This, DWORD grfCommitFlags);
HRESULT (__stdcall *Revert)(IStream *This);
HRESULT (__stdcall *LockRegion)(IStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
HRESULT (__stdcall *UnlockRegion)(IStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
HRESULT (__stdcall *Stat)(IStream *This, STATSTG *pstatstg, DWORD grfStatFlag);
HRESULT (__stdcall *Clone)(IStream *This, IStream **ppstm);
}
;

typedef struct tagSTATSTG STATSTG
;

struct tagSTATSTG
{
LPOLESTR pwcsName;
DWORD type;
ULARGE_INTEGER cbSize;
FILETIME mtime;
FILETIME ctime;
FILETIME atime;
DWORD grfMode;
DWORD grfLocksSupported;
CLSID clsid;
DWORD grfStateBits;
DWORD reserved;
}
;

struct IStorage
{
struct IStorageVtbl *lpVtbl;
}
;

struct IStorageVtbl
{
HRESULT (__stdcall *QueryInterface)(IStorage *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IStorage *This);
ULONG (__stdcall *Release)(IStorage *This);
HRESULT (__stdcall *CreateStream)(IStorage *This, const OLECHAR *pwcsName, DWORD grfMode, DWORD reserved1, DWORD reserved2, IStream **ppstm);
HRESULT (__stdcall *OpenStream)(IStorage *This, const OLECHAR *pwcsName, void *reserved1, DWORD grfMode, DWORD reserved2, IStream **ppstm);
HRESULT (__stdcall *CreateStorage)(IStorage *This, const OLECHAR *pwcsName, DWORD grfMode, DWORD reserved1, DWORD reserved2, IStorage **ppstg);
HRESULT (__stdcall *OpenStorage)(IStorage *This, const OLECHAR *pwcsName, IStorage *pstgPriority, DWORD grfMode, SNB snbExclude, DWORD reserved, IStorage **ppstg);
HRESULT (__stdcall *CopyTo)(IStorage *This, DWORD ciidExclude, const IID *rgiidExclude, SNB snbExclude, IStorage *pstgDest);
HRESULT (__stdcall *MoveElementTo)(IStorage *This, const OLECHAR *pwcsName, IStorage *pstgDest, const OLECHAR *pwcsNewName, DWORD grfFlags);
HRESULT (__stdcall *Commit)(IStorage *This, DWORD grfCommitFlags);
HRESULT (__stdcall *Revert)(IStorage *This);
HRESULT (__stdcall *EnumElements)(IStorage *This, DWORD reserved1, void *reserved2, DWORD reserved3, IEnumSTATSTG **ppenum);
HRESULT (__stdcall *DestroyElement)(IStorage *This, const OLECHAR *pwcsName);
HRESULT (__stdcall *RenameElement)(IStorage *This, const OLECHAR *pwcsOldName, const OLECHAR *pwcsNewName);
HRESULT (__stdcall *SetElementTimes)(IStorage *This, const OLECHAR *pwcsName, const FILETIME *pctime, const FILETIME *patime, const FILETIME *pmtime);
HRESULT (__stdcall *SetClass)(IStorage *This, const IID *const clsid);
HRESULT (__stdcall *SetStateBits)(IStorage *This, DWORD grfStateBits, DWORD grfMask);
HRESULT (__stdcall *Stat)(IStorage *This, STATSTG *pstatstg, DWORD grfStatFlag);
}
;

typedef LPOLESTR *SNB
;

struct IEnumSTATSTG
{
struct IEnumSTATSTGVtbl *lpVtbl;
}
;

struct IEnumSTATSTGVtbl
{
HRESULT (__stdcall *QueryInterface)(IEnumSTATSTG *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IEnumSTATSTG *This);
ULONG (__stdcall *Release)(IEnumSTATSTG *This);
HRESULT (__stdcall *Next)(IEnumSTATSTG *This, ULONG celt, STATSTG *rgelt, ULONG *pceltFetched);
HRESULT (__stdcall *Skip)(IEnumSTATSTG *This, ULONG celt);
HRESULT (__stdcall *Reset)(IEnumSTATSTG *This);
HRESULT (__stdcall *Clone)(IEnumSTATSTG *This, IEnumSTATSTG **ppenum);
}
;

typedef struct tagVersionedStream *LPVERSIONEDSTREAM
;

struct tagVersionedStream
{
GUID guidVersion;
IStream *pStream;
}
;

typedef SAFEARRAY *LPSAFEARRAY
;

typedef struct tagCAC CAC
;

struct tagCAC
{
ULONG cElems;
CHAR *pElems;
}
;

typedef struct tagCAUB CAUB
;

struct tagCAUB
{
ULONG cElems;
UCHAR *pElems;
}
;

typedef struct tagCAI CAI
;

struct tagCAI
{
ULONG cElems;
SHORT *pElems;
}
;

typedef struct tagCAUI CAUI
;

struct tagCAUI
{
ULONG cElems;
USHORT *pElems;
}
;

typedef struct tagCAL CAL
;

struct tagCAL
{
ULONG cElems;
LONG *pElems;
}
;

typedef struct tagCAUL CAUL
;

struct tagCAUL
{
ULONG cElems;
ULONG *pElems;
}
;

typedef struct tagCAH CAH
;

struct tagCAH
{
ULONG cElems;
LARGE_INTEGER *pElems;
}
;

typedef struct tagCAUH CAUH
;

struct tagCAUH
{
ULONG cElems;
ULARGE_INTEGER *pElems;
}
;

typedef struct tagCAFLT CAFLT
;

struct tagCAFLT
{
ULONG cElems;
FLOAT *pElems;
}
;

typedef struct tagCADBL CADBL
;

struct tagCADBL
{
ULONG cElems;
DOUBLE *pElems;
}
;

typedef struct tagCABOOL CABOOL
;

struct tagCABOOL
{
ULONG cElems;
VARIANT_BOOL *pElems;
}
;

typedef struct tagCASCODE CASCODE
;

struct tagCASCODE
{
ULONG cElems;
SCODE *pElems;
}
;

typedef struct tagCACY CACY
;

struct tagCACY
{
ULONG cElems;
CY *pElems;
}
;

typedef struct tagCADATE CADATE
;

struct tagCADATE
{
ULONG cElems;
DATE *pElems;
}
;

typedef struct tagCAFILETIME CAFILETIME
;

struct tagCAFILETIME
{
ULONG cElems;
FILETIME *pElems;
}
;

typedef struct tagCACLSID CACLSID
;

struct tagCACLSID
{
ULONG cElems;
CLSID *pElems;
}
;

typedef struct tagCACLIPDATA CACLIPDATA
;

struct tagCACLIPDATA
{
ULONG cElems;
CLIPDATA *pElems;
}
;

typedef struct tagCABSTR CABSTR
;

struct tagCABSTR
{
ULONG cElems;
BSTR *pElems;
}
;

typedef struct tagCABSTRBLOB CABSTRBLOB
;

struct tagCABSTRBLOB
{
ULONG cElems;
BSTRBLOB *pElems;
}
;

typedef struct tagCALPSTR CALPSTR
;

struct tagCALPSTR
{
ULONG cElems;
LPSTR *pElems;
}
;

typedef struct tagCALPWSTR CALPWSTR
;

struct tagCALPWSTR
{
ULONG cElems;
LPWSTR *pElems;
}
;

typedef struct tagCAPROPVARIANT CAPROPVARIANT
;

struct tagCAPROPVARIANT
{
ULONG cElems;
PROPVARIANT *pElems;
}
;

typedef enum _MF_ATTRIBUTE_TYPE MF_ATTRIBUTE_TYPE
;

enum _MF_ATTRIBUTE_TYPE
{
MF_ATTRIBUTE_UINT32 = 0x13,
MF_ATTRIBUTE_UINT64 = 0x15,
MF_ATTRIBUTE_DOUBLE = 0x5,
MF_ATTRIBUTE_GUID = 0x48,
MF_ATTRIBUTE_STRING = 0x1F,
MF_ATTRIBUTE_BLOB = 0x1011,
MF_ATTRIBUTE_IUNKNOWN = 0xD,
}
;

struct IMFAttributes
{
struct IMFAttributesVtbl *lpVtbl;
}
;

struct IMFAttributesVtbl
{
HRESULT (__stdcall *QueryInterface)(IMFAttributes *This, const IID *const riid, void **ppvObject);
ULONG (__stdcall *AddRef)(IMFAttributes *This);
ULONG (__stdcall *Release)(IMFAttributes *This);
HRESULT (__stdcall *GetItem)(IMFAttributes *This, const GUID *const guidKey, PROPVARIANT *pValue);
HRESULT (__stdcall *GetItemType)(IMFAttributes *This, const GUID *const guidKey, MF_ATTRIBUTE_TYPE *pType);
HRESULT (__stdcall *CompareItem)(IMFAttributes *This, const GUID *const guidKey, const PROPVARIANT *const Value, BOOL *pbResult);
HRESULT (__stdcall *Compare)(IMFAttributes *This, IMFAttributes *pTheirs, MF_ATTRIBUTES_MATCH_TYPE MatchType, BOOL *pbResult);
HRESULT (__stdcall *GetUINT32)(IMFAttributes *This, const GUID *const guidKey, UINT32 *punValue);
HRESULT (__stdcall *GetUINT64)(IMFAttributes *This, const GUID *const guidKey, UINT64 *punValue);
HRESULT (__stdcall *GetDouble)(IMFAttributes *This, const GUID *const guidKey, double *pfValue);
HRESULT (__stdcall *GetGUID)(IMFAttributes *This, const GUID *const guidKey, GUID *pguidValue);
HRESULT (__stdcall *GetStringLength)(IMFAttributes *This, const GUID *const guidKey, UINT32 *pcchLength);
HRESULT (__stdcall *GetString)(IMFAttributes *This, const GUID *const guidKey, LPWSTR pwszValue, UINT32 cchBufSize, UINT32 *pcchLength);
HRESULT (__stdcall *GetAllocatedString)(IMFAttributes *This, const GUID *const guidKey, LPWSTR *ppwszValue, UINT32 *pcchLength);
HRESULT (__stdcall *GetBlobSize)(IMFAttributes *This, const GUID *const guidKey, UINT32 *pcbBlobSize);
HRESULT (__stdcall *GetBlob)(IMFAttributes *This, const GUID *const guidKey, UINT8 *pBuf, UINT32 cbBufSize, UINT32 *pcbBlobSize);
HRESULT (__stdcall *GetAllocatedBlob)(IMFAttributes *This, const GUID *const guidKey, UINT8 **ppBuf, UINT32 *pcbSize);
HRESULT (__stdcall *GetUnknown)(IMFAttributes *This, const GUID *const guidKey, const IID *const riid, LPVOID *ppv);
HRESULT (__stdcall *SetItem)(IMFAttributes *This, const GUID *const guidKey, const PROPVARIANT *const Value);
HRESULT (__stdcall *DeleteItem)(IMFAttributes *This, const GUID *const guidKey);
HRESULT (__stdcall *DeleteAllItems)(IMFAttributes *This);
HRESULT (__stdcall *SetUINT32)(IMFAttributes *This, const GUID *const guidKey, UINT32 unValue);
HRESULT (__stdcall *SetUINT64)(IMFAttributes *This, const GUID *const guidKey, UINT64 unValue);
HRESULT (__stdcall *SetDouble)(IMFAttributes *This, const GUID *const guidKey, double fValue);
HRESULT (__stdcall *SetGUID)(IMFAttributes *This, const GUID *const guidKey, const GUID *const guidValue);
HRESULT (__stdcall *SetString)(IMFAttributes *This, const GUID *const guidKey, LPCWSTR wszValue);
HRESULT (__stdcall *SetBlob)(IMFAttributes *This, const GUID *const guidKey, const UINT8 *pBuf, UINT32 cbBufSize);
HRESULT (__stdcall *SetUnknown)(IMFAttributes *This, const GUID *const guidKey, IUnknown *pUnknown);
HRESULT (__stdcall *LockStore)(IMFAttributes *This);
HRESULT (__stdcall *UnlockStore)(IMFAttributes *This);
HRESULT (__stdcall *GetCount)(IMFAttributes *This, UINT32 *pcItems);
HRESULT (__stdcall *GetItemByIndex)(IMFAttributes *This, UINT32 unIndex, GUID *pguidKey, PROPVARIANT *pValue);
HRESULT (__stdcall *CopyAllItems)(IMFAttributes *This, IMFAttributes *pDest);
}
;

typedef enum _MF_ATTRIBUTES_MATCH_TYPE MF_ATTRIBUTES_MATCH_TYPE
;

enum _MF_ATTRIBUTES_MATCH_TYPE
{
MF_ATTRIBUTES_MATCH_OUR_ITEMS = 0x0,
MF_ATTRIBUTES_MATCH_THEIR_ITEMS = 0x1,
MF_ATTRIBUTES_MATCH_ALL_ITEMS = 0x2,
MF_ATTRIBUTES_MATCH_INTERSECTION = 0x3,
MF_ATTRIBUTES_MATCH_SMALLER = 0x4,
}
;

typedef unsigned __int64 UINT64
;

typedef unsigned __int8 UINT8
;

typedef unsigned __int8 *RPC_CSTR
;

typedef ULONGLONG REGHANDLE
;

typedef HANDLE HLOCAL
;

typedef struct _SP_DEVICE_INTERFACE_DATA *PSP_DEVICE_INTERFACE_DATA
;

typedef PVOID HDEVINFO
;

struct _SP_DEVINFO_DATA
{
DWORD cbSize;
GUID ClassGuid;
DWORD DevInst;
ULONG_PTR Reserved;
}
;

struct tagWAVEOUTCAPSW
{
WORD wMid;
WORD wPid;
MMVERSION vDriverVersion;
WCHAR szPname[32];
DWORD dwFormats;
WORD wChannels;
WORD wReserved1;
DWORD dwSupport;
}
;

typedef UINT MMVERSION
;

struct tagWAVEINCAPSW
{
WORD wMid;
WORD wPid;
MMVERSION vDriverVersion;
WCHAR szPname[32];
DWORD dwFormats;
WORD wChannels;
WORD wReserved1;
}
;

struct _TIME_ZONE_INFORMATION
{
LONG Bias;
WCHAR StandardName[32];
SYSTEMTIME StandardDate;
LONG StandardBias;
WCHAR DaylightName[32];
SYSTEMTIME DaylightDate;
LONG DaylightBias;
}
;

typedef struct _SYSTEMTIME SYSTEMTIME
;

typedef struct _SP_DEVINFO_DATA *PSP_DEVINFO_DATA
;

typedef struct _CERT_EXTENSION CERT_EXTENSION
;

struct _CERT_EXTENSION
{
LPSTR pszObjId;
BOOL fCritical;
CRYPT_OBJID_BLOB Value;
}
;

typedef struct _CRYPTOAPI_BLOB CRYPT_OBJID_BLOB
;

struct _CRYPTOAPI_BLOB
{
DWORD cbData;
BYTE *pbData;
}
;

typedef struct _CERT_CONTEXT CERT_CONTEXT
;

struct _CERT_CONTEXT
{
DWORD dwCertEncodingType;
BYTE *pbCertEncoded;
DWORD cbCertEncoded;
PCERT_INFO pCertInfo;
HCERTSTORE hCertStore;
}
;

typedef struct _CERT_INFO *PCERT_INFO
;

struct _CERT_INFO
{
DWORD dwVersion;
CRYPT_INTEGER_BLOB SerialNumber;
CRYPT_ALGORITHM_IDENTIFIER SignatureAlgorithm;
CERT_NAME_BLOB Issuer;
FILETIME NotBefore;
FILETIME NotAfter;
CERT_NAME_BLOB Subject;
CERT_PUBLIC_KEY_INFO SubjectPublicKeyInfo;
CRYPT_BIT_BLOB IssuerUniqueId;
CRYPT_BIT_BLOB SubjectUniqueId;
DWORD cExtension;
PCERT_EXTENSION rgExtension;
}
;

typedef struct _CRYPTOAPI_BLOB CRYPT_INTEGER_BLOB
;

typedef struct _CRYPT_ALGORITHM_IDENTIFIER CRYPT_ALGORITHM_IDENTIFIER
;

struct _CRYPT_ALGORITHM_IDENTIFIER
{
LPSTR pszObjId;
CRYPT_OBJID_BLOB Parameters;
}
;

typedef struct _CRYPTOAPI_BLOB CERT_NAME_BLOB
;

typedef struct _CERT_PUBLIC_KEY_INFO CERT_PUBLIC_KEY_INFO
;

struct _CERT_PUBLIC_KEY_INFO
{
CRYPT_ALGORITHM_IDENTIFIER Algorithm;
CRYPT_BIT_BLOB PublicKey;
}
;

typedef struct _CRYPT_BIT_BLOB CRYPT_BIT_BLOB
;

struct _CRYPT_BIT_BLOB
{
DWORD cbData;
BYTE *pbData;
DWORD cUnusedBits;
}
;

typedef struct _CERT_EXTENSION *PCERT_EXTENSION
;

typedef void *HCERTSTORE
;

typedef struct _EVENT_DATA_DESCRIPTOR *PEVENT_DATA_DESCRIPTOR
;

struct _EVENT_DATA_DESCRIPTOR
{
ULONGLONG Ptr;
ULONG Size;
union
{
ULONG Reserved;
struct
{
UCHAR Type;
UCHAR Reserved1;
USHORT Reserved2;
};
};
}
;

union _EVENT_DATA_DESCRIPTOR::$535316677C6A15A6ECBA40D88E1D787B
{
ULONG Reserved;
struct
{
UCHAR Type;
UCHAR Reserved1;
USHORT Reserved2;
};
}
;

struct _EVENT_DATA_DESCRIPTOR::$535316677C6A15A6ECBA40D88E1D787B::$AE424CE1AA1E88F41D16EB4A36C24CA2
{
UCHAR Type;
UCHAR Reserved1;
USHORT Reserved2;
}
;

struct _CERT_CHAIN_ENGINE_CONFIG
{
DWORD cbSize;
HCERTSTORE hRestrictedRoot;
HCERTSTORE hRestrictedTrust;
HCERTSTORE hRestrictedOther;
DWORD cAdditionalStore;
HCERTSTORE *rghAdditionalStore;
DWORD dwFlags;
DWORD dwUrlRetrievalTimeout;
DWORD MaximumCachedCertificates;
DWORD CycleDetectionModulus;
HCERTSTORE hExclusiveRoot;
HCERTSTORE hExclusiveTrustedPeople;
}
;

typedef struct _CRYPTOAPI_BLOB *PCERT_NAME_BLOB
;

typedef struct _SYSTEM_INFO *LPSYSTEM_INFO
;

struct _SYSTEM_INFO
{
union
{
DWORD dwOemId;
struct
{
WORD wProcessorArchitecture;
WORD wReserved;
};
};
DWORD dwPageSize;
LPVOID lpMinimumApplicationAddress;
LPVOID lpMaximumApplicationAddress;
DWORD_PTR dwActiveProcessorMask;
DWORD dwNumberOfProcessors;
DWORD dwProcessorType;
DWORD dwAllocationGranularity;
WORD wProcessorLevel;
WORD wProcessorRevision;
}
;

union _SYSTEM_INFO::$A707B71C060B6D10F73A71917EA8473F
{
DWORD dwOemId;
struct
{
WORD wProcessorArchitecture;
WORD wReserved;
};
}
;

struct _SYSTEM_INFO::$A707B71C060B6D10F73A71917EA8473F::$AA04DEB0C6383F89F13D312A174572A9
{
WORD wProcessorArchitecture;
WORD wReserved;
}
;

typedef struct addrinfoexW ADDRINFOEXW
;

struct addrinfoexW
{
int ai_flags;
int ai_family;
int ai_socktype;
int ai_protocol;
size_t ai_addrlen;
PWSTR ai_canonname;
struct sockaddr *ai_addr;
void *ai_blob;
size_t ai_bloblen;
LPGUID ai_provider;
struct addrinfoexW *ai_next;
}
;

typedef WCHAR *PWSTR
;

typedef GUID *LPGUID
;

typedef ULONG_PTR HCRYPTKEY
;

typedef struct _MEMORYSTATUS *LPMEMORYSTATUS
;

struct _MEMORYSTATUS
{
DWORD dwLength;
DWORD dwMemoryLoad;
SIZE_T dwTotalPhys;
SIZE_T dwAvailPhys;
SIZE_T dwTotalPageFile;
SIZE_T dwAvailPageFile;
SIZE_T dwTotalVirtual;
SIZE_T dwAvailVirtual;
}
;

typedef enum _LOGICAL_PROCESSOR_RELATIONSHIP LOGICAL_PROCESSOR_RELATIONSHIP
;

enum _LOGICAL_PROCESSOR_RELATIONSHIP
{
RelationProcessorCore = 0x0,
RelationNumaNode = 0x1,
RelationCache = 0x2,
RelationProcessorPackage = 0x3,
RelationGroup = 0x4,
RelationAll = 0xFFFF,
}
;

typedef PVOID BCRYPT_ALG_HANDLE
;

typedef PVOID BCRYPT_KEY_HANDLE
;

typedef union _SLIST_HEADER *PSLIST_HEADER
;

union __declspec(align(16)) _SLIST_HEADER
{
struct
{
ULONGLONG Alignment;
ULONGLONG Region;
};
struct _SLIST_HEADER::$F9F9EB832D628D73E611400623F67F2B HeaderX64;
}
;

struct _SLIST_HEADER::$2AAD3A9E0F86A5BF9BE50654CA710F62
{
ULONGLONG Alignment;
ULONGLONG Region;
}
;

struct _SLIST_HEADER::$F9F9EB832D628D73E611400623F67F2B
{
unsigned __int64 Depth : 16;
unsigned __int64 Sequence : 48;
unsigned __int64 Reserved : 4;
unsigned __int64 NextEntry : 60;
}
;

typedef struct _STARTUPINFOW *LPSTARTUPINFOW
;

struct _STARTUPINFOW
{
DWORD cb;
LPWSTR lpReserved;
LPWSTR lpDesktop;
LPWSTR lpTitle;
DWORD dwX;
DWORD dwY;
DWORD dwXSize;
DWORD dwYSize;
DWORD dwXCountChars;
DWORD dwYCountChars;
DWORD dwFillAttribute;
DWORD dwFlags;
WORD wShowWindow;
WORD cbReserved2;
LPBYTE lpReserved2;
HANDLE hStdInput;
HANDLE hStdOutput;
HANDLE hStdError;
}
;

typedef unsigned __int64 ULONG64
;

typedef enum _FILE_INFO_BY_HANDLE_CLASS FILE_INFO_BY_HANDLE_CLASS
;

enum _FILE_INFO_BY_HANDLE_CLASS
{
FileBasicInfo = 0x0,
FileStandardInfo = 0x1,
FileNameInfo = 0x2,
FileRenameInfo = 0x3,
FileDispositionInfo = 0x4,
FileAllocationInfo = 0x5,
FileEndOfFileInfo = 0x6,
FileStreamInfo = 0x7,
FileCompressionInfo = 0x8,
FileAttributeTagInfo = 0x9,
FileIdBothDirectoryInfo = 0xA,
FileIdBothDirectoryRestartInfo = 0xB,
FileIoPriorityHintInfo = 0xC,
FileRemoteProtocolInfo = 0xD,
FileFullDirectoryInfo = 0xE,
FileFullDirectoryRestartInfo = 0xF,
FileDispositionInfoEx = 0x10,
FileRenameInfoEx = 0x11,
MaximumFileInfoByHandleClass = 0x12,
}
;

struct _OSVERSIONINFOW
{
DWORD dwOSVersionInfoSize;
DWORD dwMajorVersion;
DWORD dwMinorVersion;
DWORD dwBuildNumber;
DWORD dwPlatformId;
WCHAR szCSDVersion[128];
}
;

typedef const ACTCTXW *PCACTCTXW
;

typedef struct tagACTCTXW ACTCTXW
;

struct tagACTCTXW
{
ULONG cbSize;
DWORD dwFlags;
LPCWSTR lpSource;
USHORT wProcessorArchitecture;
LANGID wLangId;
LPCWSTR lpAssemblyDirectory;
LPCWSTR lpResourceName;
LPCWSTR lpApplicationName;
HMODULE hModule;
}
;

typedef WORD LANGID
;

typedef void (__stdcall *LPWSAOVERLAPPED_COMPLETION_ROUTINE)(DWORD dwError, DWORD cbTransferred, LPWSAOVERLAPPED lpOverlapped, DWORD dwFlags)
;

typedef struct _OVERLAPPED *LPWSAOVERLAPPED
;

typedef PVOID BCRYPT_HASH_HANDLE
;

typedef struct _CERT_CHAIN_PARA *PCERT_CHAIN_PARA
;

struct _CERT_CHAIN_PARA
{
DWORD cbSize;
CERT_USAGE_MATCH RequestedUsage;
}
;

typedef struct _CERT_USAGE_MATCH CERT_USAGE_MATCH
;

struct _CERT_USAGE_MATCH
{
DWORD dwType;
CERT_ENHKEY_USAGE Usage;
}
;

typedef struct _CTL_USAGE CERT_ENHKEY_USAGE
;

struct _CTL_USAGE
{
DWORD cUsageIdentifier;
LPSTR *rgpszUsageIdentifier;
}
;

typedef struct _CRYPTOAPI_BLOB DATA_BLOB
;

typedef unsigned int u_long
;

typedef unsigned int GROUP
;

typedef struct sockaddr *LPSOCKADDR
;

typedef const CERT_CONTEXT *PCCERT_CONTEXT
;

typedef unsigned int ALG_ID
;

typedef ULONG_PTR HCRYPTHASH
;

typedef void (__stdcall *LPOVERLAPPED_COMPLETION_ROUTINE)(DWORD dwErrorCode, DWORD dwNumberOfBytesTransfered, LPOVERLAPPED lpOverlapped)
;

typedef unsigned __int64 uintptr_t
;

typedef ThrowInfo _ThrowInfo
;

typedef const struct _s_ThrowInfo ThrowInfo
;

struct _s_ThrowInfo
{
unsigned int attributes;
PMFN pmfnUnwind;
int pForwardCompat;
int pCatchableTypeArray;
}
;

typedef int PMFN
;

