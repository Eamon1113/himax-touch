/* HimaxTouch.c - TB331FC HX83102J touch driver (M1: load + MMIO probe)
 *
 * Stage M1 goal: prove the driver builds, loads on the device, and can
 * map the QUP0 SE0 (GENI SPI) register block at 0x04A80000, dumping raw
 * register values to C:\HimaxTouch.log for offline inspection.
 */
#include <ntddk.h>
#include <wdf.h>
#include <ntstrsafe.h>

#define HIMAX_TAG  'xmiH'
#define GENI_SE0_PHYS  0x04A80000ULL
#define GENI_MAP_SIZE  0x1000

static HANDLE g_Log = NULL;

static NTSTATUS HimaxOpenLog(VOID)
{
    UNICODE_STRING name;
    OBJECT_ATTRIBUTES oa;
    IO_STATUS_BLOCK iosb;
    RtlInitUnicodeString(&name, L"\\??\\C:\\HimaxTouch.log");
    InitializeObjectAttributes(&oa, &name,
        OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);
    return ZwCreateFile(&g_Log,
        FILE_APPEND_DATA | SYNCHRONIZE, &oa, &iosb, NULL,
        FILE_ATTRIBUTE_NORMAL, 0, FILE_OPEN_IF,
        FILE_SYNCHRONOUS_IO_NONALERT, NULL, 0);
}

static VOID HimaxLog(PCSTR fmt, ...)
{
    CHAR buf[512];
    va_list ap;
    IO_STATUS_BLOCK iosb;
    size_t len = 0;

    if (g_Log == NULL) return;
    va_start(ap, fmt);
    RtlStringCbVPrintfA(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    RtlStringCbLengthA(buf, sizeof(buf), &len);
    if (len) {
        ZwWriteFile(g_Log, NULL, NULL, NULL, &iosb, buf, (ULONG)len, NULL, NULL);
    }
}

static VOID HimaxProbe(VOID)
{
    PHYSICAL_ADDRESS pa;
    PUCHAR base;
    int i;

    pa.QuadPart = (LONGLONG)GENI_SE0_PHYS;
    base = (PUCHAR)MmMapIoSpace(pa, GENI_MAP_SIZE, MmNonCached);
    if (base == NULL) {
        HimaxLog("[M1] MmMapIoSpace(0x%llx) FAILED\r\n", GENI_SE0_PHYS);
        return;
    }
    HimaxLog("[M1] mapped GENI SE0 at %p\r\n", base);
    for (i = 0; i < 8; i++) {
        ULONG off = (ULONG)(i * 4);
        ULONG v = READ_REGISTER_ULONG((PULONG)(base + off));
        HimaxLog("[M1] reg+0x%02X = 0x%08X\r\n", off, v);
    }
    MmUnmapIoSpace(base, GENI_MAP_SIZE);
    HimaxLog("[M1] unmap done\r\n");
}

NTSTATUS
DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
    WDF_DRIVER_CONFIG cfg;
    NTSTATUS status;
    UNREFERENCED_PARAMETER(RegistryPath);

    status = HimaxOpenLog();
    if (!NT_SUCCESS(status)) {
        g_Log = NULL;
        return status;
    }
    HimaxLog("==== HimaxTouch M1 build %s %s ====\r\n", __DATE__, __TIME__);

    HimaxProbe();

    WDF_DRIVER_CONFIG_INIT(&cfg, WDF_NO_EVENT_CALLBACK);
    cfg.DriverInitFlags |= WdfDriverInitNonPnpDriver;
    cfg.EvtDriverUnload = NULL;

    status = WdfDriverCreate(DriverObject, RegistryPath,
        WDF_NO_OBJECT_ATTRIBUTES, &cfg, WDF_NO_HANDLE);
    HimaxLog("[M1] WdfDriverCreate = 0x%08X\r\n", status);
    if (!NT_SUCCESS(status)) {
        ZwClose(g_Log);
        g_Log = NULL;
    }
    return status;
}
