#include "CKAll.h"
#include "../Particle.h"
#include "../ParticleGuids.h"
#include "../ParticleManager.h"

static CKBehavior *MakeSystem(CKContext *context)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Point system");
    proto->SetGuid(POINTSYSTEM_GUID);
    for (int i = 0; i <= DISPLAYINTERACTORS; ++i)
        proto->DeclareLocalParameter(nullptr, CKPGUID_BOOL);
    auto *system = static_cast<CKBehavior *>(context->CreateObject(CKCID_BEHAVIOR));
    bool ready = system && system->InitFromPrototype(proto) == CK_OK;
    delete proto;
    return ready ? system : nullptr;
}

static CKBOOL Visible(CKBehavior *system)
{
    CKBOOL visible = FALSE;
    system->GetLocalParameterValue(DISPLAYINTERACTORS, &visible);
    return visible;
}

int main()
{
    if (CKStartUp() != CK_OK) return 2;
    CKContext *context = nullptr;
    if (CKCreateContext(&context, nullptr, 0, 0) != CK_OK || !context) return 2;
    auto *manager = new ParticleManager(context);
    CKBehavior *first = MakeSystem(context);
    if (!first) return 2;
    manager->ShowInteractors(TRUE);
    CKBehavior *second = MakeSystem(context);
    if (!second) return 2;
    manager->ShowInteractors(TRUE);
    bool added = Visible(first) && Visible(second);
    manager->ShowInteractors(FALSE);
    bool hidden = !Visible(first) && !Visible(second);
    manager->ShowInteractors(TRUE);
    bool shown = Visible(first) && Visible(second);
    CKCloseContext(context);
    CKShutdown();
    return added && hidden && shown ? 0 : 1;
}
