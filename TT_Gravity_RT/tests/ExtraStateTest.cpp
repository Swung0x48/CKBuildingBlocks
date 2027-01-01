#include "../Behaviors/ExtraState.h"
#include <cstring>

static bool Check(CKContext *context)
{
    auto *local = context->CreateCKParameterLocal("Smallballlist", CKPGUID_POINTER);
    if (TTExtra::SmallBalls::Get(local, 12))
        return false;
    CKDWORD stale = 0xdeadbeef;
    local->SetValue(&stale, sizeof(stale));
    if (TTExtra::SmallBalls::Get(local, 12))
        return false;

    TTExtra::SmallBalls data{};
    data.owner = 12;
    data.count = 9;
    auto *original = context->CreateObject(CKCID_OBJECT);
    const auto handle = context->GetObjectHandle(original->GetID());
    data.items[8].ball = handle.Id;
    data.items[8].lifetime = handle.Lifetime;
    data.items[8].position = VxVector(1, 2, 3);
    data.items[8].force = 0.5f;
    data.items[8].flag = TRUE;
    data.items[8].rotation.Get(8, 0.125f, VxGetFPUControlWord());
    TTExtra::SmallBalls::Set(local, data);
    CKStateChunk *saved = CKSaveObjectState(local);
    local->SetValue(&stale, sizeof(stale));
    if (!saved || TTExtra::SmallBalls::Get(local, 12))
        return false;
    saved->StartRead();
    CKERROR result = CKReadObjectState(local, saved);
    DeleteCKStateChunk(saved);
    auto restored = TTExtra::SmallBalls::Get(local, 12);
    if (result != CK_OK || !restored || std::memcmp(&restored[0], &data, sizeof(data)) ||
        TTExtra::SmallBalls::Get(local, 13))
        return false;

    const auto savedBall = restored->items[8];
    if (context->DestroyObject(original, CK_DESTROY_FREEID) != CK_OK || savedBall.Resolve(context))
        return false;
    auto *replacement = context->CreateObject(CKCID_OBJECT);
    return replacement && replacement->GetID() == handle.Id && !savedBall.Resolve(context);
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
