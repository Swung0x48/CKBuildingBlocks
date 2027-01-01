#include "../Behaviors/SimpleShadowState.h"
#include <cstring>

static bool Check(CKContext *context)
{
    auto *local = context->CreateCKParameterLocal("Data", CKPGUID_POINTER);
    if (SimpleShadowStruct::Get(local, 12))
        return false;
    CKDWORD stale = 0xdeadbeef;
    local->SetValue(&stale, sizeof(stale));
    if (SimpleShadowStruct::Get(local, 12))
        return false;

    SimpleShadowStruct data{};
    data.owner = 12;
    data.matID = 42;
    data.zoom = 1.5f;
    data.floor[0] = 7;
    data.nb_floors_under = 1;
    SimpleShadowStruct::Set(local, data);
    CKStateChunk *saved = CKSaveObjectState(local);
    local->SetValue(&stale, sizeof(stale));
    if (!saved || SimpleShadowStruct::Get(local, 12))
        return false;
    saved->StartRead();
    CKERROR result = CKReadObjectState(local, saved);
    DeleteCKStateChunk(saved);
    auto restored = SimpleShadowStruct::Get(local, 12);
    return result == CK_OK && restored && !std::memcmp(&restored[0], &data, sizeof(data)) &&
           !SimpleShadowStruct::Get(local, 13);
}

int main()
{
    CKContext *context = nullptr;
    if (CKStartUp() != CK_OK || CKCreateContext(&context, nullptr, 0, 0) != CK_OK)
        return 2;
    bool ok = Check(context);
    CKCloseContext(context);
    CKShutdown();
    return ok ? 0 : 1;
}
