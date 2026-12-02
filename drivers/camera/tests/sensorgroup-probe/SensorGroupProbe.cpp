// SensorGroupProbe: read-only diagnostic for "no frame-source group" on the Lumia 950 XL camera.
//
// Calls the Media Foundation APIs that MediaFrameSourceGroup.FromIdAsync relies on and prints each
// HRESULT and every attribute it gets back. Nothing is streamed and nothing is written.
//
//   SensorGroupProbe.exe [symbolic-link]      (default: the QC Back Camera interface)
//
// Steps:
//   1. MFCreateSensorGroup(link): flags, group attributes, devices, per-device output stream attributes.
//   2. MFCreateDeviceSource(link): presentation descriptor, per-stream descriptor attributes and media types.
//   3. IMFSensorGroup::CreateMediaSource, if step 1 produced a group.
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mferror.h>
#include <ks.h>
#include <ksmedia.h>
#include <stdio.h>
#include <wchar.h>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mf.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "mfsensorgroup.lib")
#pragma comment(lib, "ole32.lib")

static const wchar_t* kDefaultLink =
    L"\\\\?\\DISPLAY#QCOM_AVStream_8994#3&24fd9f5c&0&UID32768#{e5323777-f976-4f5b-9b55-b94699c46e44}\\{5584F823-3830-4CFD-947F-78DE17A8B14C}";

struct NamedGuid { const GUID* g; const char* name; };

// Names come from the SDK headers (mfidl.h / mfapi.h / ksmedia.h); unknown GUIDs print raw.
static const NamedGuid kNames[] = {
    { &MF_DEVICESTREAM_STREAM_CATEGORY, "MF_DEVICESTREAM_STREAM_CATEGORY" },
    { &MF_DEVICESTREAM_STREAM_ID, "MF_DEVICESTREAM_STREAM_ID" },
    { &MF_DEVICESTREAM_FRAMESERVER_SHARED, "MF_DEVICESTREAM_FRAMESERVER_SHARED" },
    { &MF_DEVICESTREAM_ATTRIBUTE_FRAMESOURCE_TYPES, "MF_DEVICESTREAM_ATTRIBUTE_FRAMESOURCE_TYPES" },
    { &MF_DEVICESTREAM_MAX_FRAME_BUFFERS, "MF_DEVICESTREAM_MAX_FRAME_BUFFERS" },
    { &MF_DEVICESTREAM_EXTENSION_PLUGIN_CLSID, "MF_DEVICESTREAM_EXTENSION_PLUGIN_CLSID" },
    { &MF_DEVICESTREAM_EXTENSION_PLUGIN_CONNECTION_POINT, "MF_DEVICESTREAM_EXTENSION_PLUGIN_CONNECTION_POINT" },
    { &MF_DEVICESTREAM_TAKEPHOTO_TRIGGER, "MF_DEVICESTREAM_TAKEPHOTO_TRIGGER" },
    { &MF_DEVICESTREAM_TRANSFORM_STREAM_ID, "MF_DEVICESTREAM_TRANSFORM_STREAM_ID" },
    { &MF_DEVICESTREAM_IMAGE_STREAM, "MF_DEVICESTREAM_IMAGE_STREAM" },
    { &MF_DEVICESTREAM_INDEPENDENT_IMAGE_STREAM, "MF_DEVICESTREAM_INDEPENDENT_IMAGE_STREAM" },
    { &MF_DEVICESTREAM_SENSORSTREAM_ID, "MF_DEVICESTREAM_SENSORSTREAM_ID" },
    { &MF_DEVICESTREAM_REQUIRED_CAPABILITIES, "MF_DEVICESTREAM_REQUIRED_CAPABILITIES" },
    { &MF_DEVICESTREAM_REQUIRED_SDDL, "MF_DEVICESTREAM_REQUIRED_SDDL" },
    { &MF_DEVICEMFT_SENSORPROFILE_COLLECTION, "MF_DEVICEMFT_SENSORPROFILE_COLLECTION" },
    { &MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK, "MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK" },
    { &MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME, "MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME" },
    { &MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, "MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE" },
    { &MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_CATEGORY, "MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_CATEGORY" },
    { &MF_SD_STREAM_NAME, "MF_SD_STREAM_NAME" },
    { &MF_MT_MAJOR_TYPE, "MF_MT_MAJOR_TYPE" },
    { &MF_MT_SUBTYPE, "MF_MT_SUBTYPE" },
    { &MF_MT_FRAME_SIZE, "MF_MT_FRAME_SIZE" },
    { &MF_MT_FRAME_RATE, "MF_MT_FRAME_RATE" },
    { &PINNAME_VIDEO_CAPTURE, "PINNAME_VIDEO_CAPTURE" },
    { &PINNAME_VIDEO_PREVIEW, "PINNAME_VIDEO_PREVIEW" },
    { &PINNAME_IMAGE, "PINNAME_IMAGE" },
    { &PINNAME_VIDEO_STILL, "PINNAME_VIDEO_STILL" },
    { &KSCATEGORY_VIDEO_CAMERA, "KSCATEGORY_VIDEO_CAMERA" },
    { &KSCATEGORY_VIDEO, "KSCATEGORY_VIDEO" },
    { &KSCATEGORY_CAPTURE, "KSCATEGORY_CAPTURE" },
    { &MFMediaType_Video, "MFMediaType_Video" },
    { &MFVideoFormat_NV12, "MFVideoFormat_NV12" },
    { &MFVideoFormat_MJPG, "MFVideoFormat_MJPG" },
    { &MFVideoFormat_YUY2, "MFVideoFormat_YUY2" },
};

static void GuidText(REFGUID g, char* out, size_t cch) {
    for (const auto& n : kNames) {
        if (IsEqualGUID(*n.g, g)) { snprintf(out, cch, "%s", n.name); return; }
    }
    snprintf(out, cch, "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", g.Data1, g.Data2, g.Data3,
             g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
}

static void Step(const char* what, HRESULT hr) {
    printf("%-58s hr=0x%08lX%s\n", what, (unsigned long)hr, hr == MF_E_NOT_AVAILABLE ? " (MF_E_NOT_AVAILABLE)" : "");
}

static void DumpAttributes(IMFAttributes* a, const char* indent) {
    if (!a) { printf("%s(null attributes)\n", indent); return; }
    UINT32 count = 0;
    HRESULT hr = a->GetCount(&count);
    if (FAILED(hr)) { printf("%sGetCount hr=0x%08lX\n", indent, (unsigned long)hr); return; }
    printf("%s%u attribute(s)\n", indent, count);
    for (UINT32 i = 0; i < count; i++) {
        GUID key = {};
        PROPVARIANT v;
        PropVariantInit(&v);
        if (FAILED(a->GetItemByIndex(i, &key, &v))) continue;
        char k[96];
        GuidText(key, k, sizeof k);
        switch (v.vt) {
        case VT_UI4: printf("%s  %s = %u (0x%X)\n", indent, k, v.ulVal, v.ulVal); break;
        case VT_UI8: printf("%s  %s = %llu (hi %u lo %u)\n", indent, k, v.uhVal.QuadPart,
                            (unsigned)(v.uhVal.QuadPart >> 32), (unsigned)(v.uhVal.QuadPart & 0xFFFFFFFF)); break;
        case VT_R8: printf("%s  %s = %f\n", indent, k, v.dblVal); break;
        case VT_CLSID: { char g[96]; GuidText(*v.puuid, g, sizeof g); printf("%s  %s = %s\n", indent, k, g); break; }
        case VT_LPWSTR: printf("%s  %s = \"%ls\"\n", indent, k, v.pwszVal); break;
        case VT_VECTOR | VT_UI1: printf("%s  %s = blob %lu bytes\n", indent, k, v.caub.cElems); break;
        case VT_UNKNOWN: printf("%s  %s = IUnknown %p\n", indent, k, (void*)v.punkVal); break;
        default: printf("%s  %s = vt %u\n", indent, k, v.vt); break;
        }
        PropVariantClear(&v);
    }
}

static void ProbeSensorGroup(const wchar_t* link, IMFSensorGroup** keep) {
    printf("\n== 1. MFCreateSensorGroup\n");
    IMFSensorGroup* sg = nullptr;
    HRESULT hr = MFCreateSensorGroup(link, &sg);
    Step("MFCreateSensorGroup", hr);
    if (FAILED(hr) || !sg) return;
    ULONGLONG flags = 0;
    Step("IMFSensorGroup::GetFlags", sg->GetFlags(&flags));
    printf("  group flags 0x%llX\n", flags);
    wchar_t sl[1024] = {};
    LONG written = 0;
    Step("IMFSensorGroup::GetSymbolicLink", sg->GetSymbolicLink(sl, ARRAYSIZE(sl), &written));
    printf("  group link %ls\n", sl);
    IMFAttributes* ga = nullptr;
    hr = sg->GetSensorGroupAttributes(&ga);
    Step("IMFSensorGroup::GetSensorGroupAttributes", hr);
    if (SUCCEEDED(hr)) { DumpAttributes(ga, "  "); if (ga) ga->Release(); }
    DWORD devices = 0;
    Step("IMFSensorGroup::GetSensorDeviceCount", sg->GetSensorDeviceCount(&devices));
    printf("  devices: %lu\n", devices);
    for (DWORD d = 0; d < devices; d++) {
        IMFSensorDevice* dev = nullptr;
        hr = sg->GetSensorDevice(d, &dev);
        printf(" device %lu\n", d);
        Step("  IMFSensorDevice (GetSensorDevice)", hr);
        if (FAILED(hr) || !dev) continue;
        MFSensorDeviceType type = MFSensorDeviceType_Unknown;
        ULONGLONG dflags = 0;
        Step("  GetDeviceType", dev->GetDeviceType(&type));
        Step("  GetFlags", dev->GetFlags(&dflags));
        printf("   type %d flags 0x%llX\n", (int)type, dflags);
        IMFAttributes* da = nullptr;
        hr = dev->GetDeviceAttributes(&da);
        Step("  GetDeviceAttributes", hr);
        if (SUCCEEDED(hr)) { DumpAttributes(da, "   "); if (da) da->Release(); }
        for (int t = MFSensorStreamType_Input; t <= MFSensorStreamType_Output; t++) {
            DWORD n = 0;
            hr = dev->GetStreamAttributesCount((MFSensorStreamType)t, &n);
            printf("  %s streams: %lu (hr=0x%08lX)\n", t == MFSensorStreamType_Input ? "input" : "output", n, (unsigned long)hr);
            for (DWORD s = 0; s < n; s++) {
                IMFAttributes* sa = nullptr;
                hr = dev->GetStreamAttributes((MFSensorStreamType)t, s, &sa);
                printf("   stream %lu: hr=0x%08lX\n", s, (unsigned long)hr);
                if (SUCCEEDED(hr)) { DumpAttributes(sa, "    "); if (sa) sa->Release(); }
            }
        }
        dev->Release();
    }
    *keep = sg;
}

static void ProbeDeviceSource(const wchar_t* link) {
    printf("\n== 2. MFCreateDeviceSource\n");
    IMFAttributes* cfg = nullptr;
    HRESULT hr = MFCreateAttributes(&cfg, 2);
    if (FAILED(hr)) { Step("MFCreateAttributes", hr); return; }
    cfg->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);
    cfg->SetString(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK, link);
    IMFMediaSource* src = nullptr;
    hr = MFCreateDeviceSource(cfg, &src);
    Step("MFCreateDeviceSource", hr);
    cfg->Release();
    if (FAILED(hr) || !src) return;
    IMFPresentationDescriptor* pd = nullptr;
    hr = src->CreatePresentationDescriptor(&pd);
    Step("IMFMediaSource::CreatePresentationDescriptor", hr);
    if (SUCCEEDED(hr) && pd) {
        printf(" presentation descriptor attributes:\n");
        DumpAttributes(pd, "  ");
        DWORD n = 0;
        pd->GetStreamDescriptorCount(&n);
        printf(" streams: %lu\n", n);
        for (DWORD i = 0; i < n; i++) {
            BOOL selected = FALSE;
            IMFStreamDescriptor* sd = nullptr;
            if (FAILED(pd->GetStreamDescriptorByIndex(i, &selected, &sd)) || !sd) continue;
            DWORD id = 0;
            sd->GetStreamIdentifier(&id);
            printf(" stream %lu (id %lu, selected %d)\n", i, id, selected);
            DumpAttributes(sd, "   ");
            IMFMediaTypeHandler* th = nullptr;
            if (SUCCEEDED(sd->GetMediaTypeHandler(&th)) && th) {
                DWORD types = 0;
                th->GetMediaTypeCount(&types);
                printf("   media types: %lu\n", types);
                for (DWORD m = 0; m < types && m < 3; m++) {
                    IMFMediaType* mt = nullptr;
                    if (SUCCEEDED(th->GetMediaTypeByIndex(m, &mt)) && mt) {
                        GUID sub = {};
                        UINT64 size = 0, rate = 0;
                        mt->GetGUID(MF_MT_SUBTYPE, &sub);
                        mt->GetUINT64(MF_MT_FRAME_SIZE, &size);
                        mt->GetUINT64(MF_MT_FRAME_RATE, &rate);
                        char s[96];
                        GuidText(sub, s, sizeof s);
                        printf("    type %lu: %s %ux%u %u/%u\n", m, s, (unsigned)(size >> 32), (unsigned)size,
                               (unsigned)(rate >> 32), (unsigned)rate);
                        mt->Release();
                    }
                }
                th->Release();
            }
            sd->Release();
        }
        pd->Release();
    }
    src->Shutdown();
    src->Release();
}

int wmain(int argc, wchar_t** argv) {
    const wchar_t* link = argc > 1 ? argv[1] : kDefaultLink;
    setvbuf(stdout, nullptr, _IONBF, 0);
    printf("SensorGroupProbe (read-only)\nlink: %ls\n", link);
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    Step("CoInitializeEx", hr);
    hr = MFStartup(MF_VERSION, MFSTARTUP_FULL);
    Step("MFStartup", hr);
    if (FAILED(hr)) return 1;

    IMFSensorGroup* sg = nullptr;
    ProbeSensorGroup(link, &sg);
    ProbeDeviceSource(link);
    if (sg) {
        printf("\n== 3. IMFSensorGroup::CreateMediaSource\n");
        IMFMediaSource* src = nullptr;
        hr = sg->CreateMediaSource(&src);
        Step("IMFSensorGroup::CreateMediaSource", hr);
        if (src) { src->Shutdown(); src->Release(); }
        sg->Release();
    }
    MFShutdown();
    CoUninitialize();
    printf("\ndone\n");
    return 0;
}
