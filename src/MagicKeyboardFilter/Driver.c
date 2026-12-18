// Driver.c: KMDF keyboard upper filter for the Apple Magic Keyboard.
//
// Installed by MagicKeyboardFilter.inf as a device upper filter on the
// Magic Keyboard only. It sits between kbdhid (below) and kbdclass (above):
// when kbdclass connects with IOCTL_INTERNAL_KEYBOARD_CONNECT, the filter
// substitutes its own service callback, remaps scancodes in place, and
// hands them on to kbdclass. Other keyboards are never touched.
//
// Copyright (c) 2026 Mark Mendez. MIT License, see LICENSE-MagicAdapter.md.

#include <ntddk.h>
#include <wdf.h>
#include <ntddkbd.h>
#include <kbdmou.h>

#include "Remap.h"

typedef struct _MKF_DEVICE_CONTEXT {
    CONNECT_DATA UpperConnectData; // kbdclass's callback and device object
    BOOLEAN SwapCommandControl;
} MKF_DEVICE_CONTEXT, *PMKF_DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(MKF_DEVICE_CONTEXT, MkfGetContext)

DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD MkfEvtDeviceAdd;
EVT_WDF_IO_QUEUE_IO_INTERNAL_DEVICE_CONTROL MkfEvtInternalDeviceControl;

static BOOLEAN MkfReadSwapSetting(_In_ WDFDEVICE Device);

_IRQL_requires_max_(DISPATCH_LEVEL)
static VOID MkfServiceCallback(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PKEYBOARD_INPUT_DATA InputDataStart,
    _In_ PKEYBOARD_INPUT_DATA InputDataEnd,
    _Inout_ PULONG InputDataConsumed);

#ifdef ALLOC_PRAGMA
#pragma alloc_text(INIT, DriverEntry)
#pragma alloc_text(PAGE, MkfEvtDeviceAdd)
#pragma alloc_text(PAGE, MkfReadSwapSetting)
#endif

NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath)
{
    WDF_DRIVER_CONFIG config;

    WDF_DRIVER_CONFIG_INIT(&config, MkfEvtDeviceAdd);
    return WdfDriverCreate(DriverObject, RegistryPath, WDF_NO_OBJECT_ATTRIBUTES,
                           &config, WDF_NO_HANDLE);
}

// Reads "SwapCommandControl" (REG_DWORD) from the device's
// "Device Parameters" key. Missing value means on.
static BOOLEAN
MkfReadSwapSetting(_In_ WDFDEVICE Device)
{
    DECLARE_CONST_UNICODE_STRING(valueName, L"SwapCommandControl");
    WDFKEY key;
    ULONG value = 1;

    PAGED_CODE();

    if (NT_SUCCESS(WdfDeviceOpenRegistryKey(Device, PLUGPLAY_REGKEY_DEVICE, KEY_READ,
                                            WDF_NO_OBJECT_ATTRIBUTES, &key))) {
        ULONG stored;
        if (NT_SUCCESS(WdfRegistryQueryULong(key, &valueName, &stored))) {
            value = stored;
        }
        WdfRegistryClose(key);
    }
    return value != 0;
}

NTSTATUS
MkfEvtDeviceAdd(
    _In_ WDFDRIVER Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit)
{
    NTSTATUS status;
    WDF_OBJECT_ATTRIBUTES attributes;
    WDF_IO_QUEUE_CONFIG queueConfig;
    WDFDEVICE device;

    UNREFERENCED_PARAMETER(Driver);
    PAGED_CODE();

    WdfFdoInitSetFilter(DeviceInit);
    WdfDeviceInitSetDeviceType(DeviceInit, FILE_DEVICE_KEYBOARD);

    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attributes, MKF_DEVICE_CONTEXT);
    status = WdfDeviceCreate(&DeviceInit, &attributes, &device);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    MkfGetContext(device)->SwapCommandControl = MkfReadSwapSetting(device);

    // Only internal IOCTLs are handled; the framework forwards every other
    // request type of a filter device to the next lower driver.
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&queueConfig, WdfIoQueueDispatchParallel);
    queueConfig.EvtIoInternalDeviceControl = MkfEvtInternalDeviceControl;
    return WdfIoQueueCreate(device, &queueConfig, WDF_NO_OBJECT_ATTRIBUTES, WDF_NO_HANDLE);
}

VOID
MkfEvtInternalDeviceControl(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t OutputBufferLength,
    _In_ size_t InputBufferLength,
    _In_ ULONG IoControlCode)
{
    WDFDEVICE device = WdfIoQueueGetDevice(Queue);
    PMKF_DEVICE_CONTEXT context = MkfGetContext(device);
    WDF_REQUEST_SEND_OPTIONS options;
    NTSTATUS status = STATUS_SUCCESS;

    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);

    switch (IoControlCode) {
    case IOCTL_INTERNAL_KEYBOARD_CONNECT: {
        PCONNECT_DATA connectData;
        size_t length;

        // kbdclass connects once per device.
        if (context->UpperConnectData.ClassService != NULL) {
            status = STATUS_SHARING_VIOLATION;
            break;
        }

        status = WdfRequestRetrieveInputBuffer(Request, sizeof(CONNECT_DATA),
                                               (PVOID *)&connectData, &length);
        if (!NT_SUCCESS(status)) {
            break;
        }

        context->UpperConnectData = *connectData;
        connectData->ClassDeviceObject = WdfDeviceWdmGetDeviceObject(device);
#pragma warning(push)
#pragma warning(disable : 4152) // function pointer to data pointer
        connectData->ClassService = MkfServiceCallback;
#pragma warning(pop)
        goto forward;
    }

    case IOCTL_INTERNAL_KEYBOARD_DISCONNECT:
        // Not supported by kbdhid/i8042prt either; kbdclass never sends it.
        status = STATUS_NOT_IMPLEMENTED;
        break;

    default:
        goto forward;
    }

    WdfRequestComplete(Request, status);
    return;

forward:
    WDF_REQUEST_SEND_OPTIONS_INIT(&options, WDF_REQUEST_SEND_OPTION_SEND_AND_FORGET);
    if (!WdfRequestSend(Request, WdfDeviceGetIoTarget(device), &options)) {
        WdfRequestComplete(Request, WdfRequestGetStatus(Request));
    }
}

// Called by kbdhid at DISPATCH_LEVEL with a batch of key events.
_IRQL_requires_max_(DISPATCH_LEVEL)
static VOID
MkfServiceCallback(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PKEYBOARD_INPUT_DATA InputDataStart,
    _In_ PKEYBOARD_INPUT_DATA InputDataEnd,
    _Inout_ PULONG InputDataConsumed)
{
    PMKF_DEVICE_CONTEXT context =
        MkfGetContext(WdfWdmDeviceGetWdfDeviceHandle(DeviceObject));
    PKEYBOARD_INPUT_DATA data;

    if (context->SwapCommandControl) {
        for (data = InputDataStart; data < InputDataEnd; data++) {
            MkfSwapCommandControl(data);
        }
    }

    (*(PSERVICE_CALLBACK_ROUTINE)(ULONG_PTR)context->UpperConnectData.ClassService)(
        context->UpperConnectData.ClassDeviceObject,
        InputDataStart,
        InputDataEnd,
        InputDataConsumed);
}
