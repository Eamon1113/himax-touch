/* HimaxTouch.c - TB331FC HX83102J touch driver
 * M2b: single proven window (GENI SE 0x04A80000) with flushed logging
 */
#include <ntddk.h>
#include <wdf.h>
#include <ntstrsafe.h>

#define HIMAX_TAG  'xmiH'

NTKERNELAPI NTSTATUS ZwFlushBuffersFile(_In_ HANDLE FileHandle, _Out_ PIO_STATUS_BLOCK IoStatusBlock);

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
    if (len) {
        ZwWriteFile(g_Log, NULL, NULL, NULL, &iosb, buf, (ULONG)len, NULL, NULL);
        ZwFlushBuffersFile(g_Log, &iosb);
    }
}

NTSTATUS
DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
    WDF_DRIVER_CONFIG cfg;
    NTSTATUS status;
    PHYSICAL_ADDRESS pa;
    PUCHAR base;
    int i;

    UNREFERENCED_PARAMETER(RegistryPath);

    status = HimaxOpenLog();
    if (!NT_SUCCESS(status)) { g_Log = NULL; return status; }
    HimaxLog("==== HimaxTouch M2b (0x04A80000 only) ====\r\n");

    pa.QuadPart = 0x04A80000LL;
    base = (PUCHAR)MmMapIoSpace(pa, 0x1000, MmNonCached);
    HimaxLog("[M2b] MmMapIoSpace -> %p\r\n", base);
    if (base != NULL) {
        for (i = 0; i < 16; i++) {
            ULONG v = READ_REGISTER_ULONG((PULONG)(base + i * 4));
            HimaxLog("[M2b] +0x%03X = 0x%08X\r\n", i * 4, v);
        }
        MmUnmapIoSpace(base, 0x1000);
        HimaxLog("[M2b] unmapped\r\n");
    }

    WDF_DRIVER_CONFIG_INIT(&cfg, WDF_NO_EVENT_CALLBACK);
    cfg.DriverInitFlags |= WdfDriverInitNonPnpDriver;
    status = WdfDriverCreate(DriverObject, RegistryPath, WDF_NO_OBJECT_ATTRIBUTES, &cfg, WDF_NO_HANDLE);
    HimaxLog("[M2b] WdfDriverCreate = 0x%08X\r\n", status);
    if (!NT_SUCCESS(status)) { ZwClose(g_Log); g_Log = NULL; }
    return status;
}
