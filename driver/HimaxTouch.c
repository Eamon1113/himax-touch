/* HimaxTouch.c - TB331FC HX83102J touch driver
 * M2 probe: dump register windows around QUP0/GENI/GCC to locate the SE block
 */
#include <ntddk.h>
#include <wdf.h>
#include <ntstrsafe.h>

#define HIMAX_TAG  'xmiH'

static HANDLE g_Log = NULL;

static NTSTATUS HimaxOpenLog(VOID)
{
    UNICODE_STRING name; OBJECT_ATTRIBUTES oa; IO_STATUS_BLOCK iosb;
    RtlInitUnicodeString(&name, L"\\??\\C:\\HimaxTouch.log");
    InitializeObjectAttributes(&oa, &name, OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);
    return ZwCreateFile(&g_Log, FILE_APPEND_DATA | SYNCHRONIZE, &oa, &iosb, NULL,
        FILE_ATTRIBUTE_NORMAL, 0, FILE_OPEN_IF, FILE_SYNCHRONOUS_IO_NONALERT, NULL, 0);
}

static VOID HimaxLog(PCSTR fmt, ...)
{
    CHAR buf[512]; va_list ap; IO_STATUS_BLOCK iosb; size_t len = 0;
    if (g_Log == NULL) return;
    va_start(ap, fmt);
    RtlStringCbVPrintfA(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    RtlStringCbLengthA(buf, sizeof(buf), &len);
    if (len) ZwWriteFile(g_Log, NULL, NULL, NULL, &iosb, buf, (ULONG)len, NULL, NULL);
}

static VOID DumpBlock(ULONG64 phys, PCSTR tag, int n)
{
    PHYSICAL_ADDRESS pa; PUCHAR base; int i;
    pa.QuadPart = (LONGLONG)phys;
    base = (PUCHAR)MmMapIoSpace(pa, 0x1000, MmNonCached);
    if (base == NULL) { HimaxLog("[M2] %s map 0x%llx FAILED\r\n", tag, phys); return; }
    HimaxLog("[M2] %s base=0x%llx\r\n", tag, phys);
    for (i = 0; i < n; i++) {
        ULONG v = READ_REGISTER_ULONG((PULONG)(base + i * 4));
        HimaxLog("[M2] %s +0x%03X = 0x%08X\r\n", tag, i * 4, v);
    }
    MmUnmapIoSpace(base, 0x1000);
}

NTSTATUS
DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
    WDF_DRIVER_CONFIG cfg;
    NTSTATUS status;
    UNREFERENCED_PARAMETER(RegistryPath);

    status = HimaxOpenLog();
    if (!NT_SUCCESS(status)) { g_Log = NULL; return status; }
    HimaxLog("==== HimaxTouch M2 probe ====\r\n");

    DumpBlock(0x04A00000ULL, "QUPWRAP0", 8);
    DumpBlock(0x04A80000ULL, "GENI0",    24);
    DumpBlock(0x04AC0000ULL, "QUPWRAP1", 4);
    DumpBlock(0x01400000ULL, "GCC",      8);

    WDF_DRIVER_CONFIG_INIT(&cfg, WDF_NO_EVENT_CALLBACK);
    cfg.DriverInitFlags |= WdfDriverInitNonPnpDriver;
    status = WdfDriverCreate(DriverObject, RegistryPath, WDF_NO_OBJECT_ATTRIBUTES, &cfg, WDF_NO_HANDLE);
    HimaxLog("[M2] WdfDriverCreate = 0x%08X\r\n", status);
    if (!NT_SUCCESS(status)) { ZwClose(g_Log); g_Log = NULL; }
    return status;
}
