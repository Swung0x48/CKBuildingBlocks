#include "CKAll.h"
#include "RCKRenderObject.h"
#include "RCK3dEntity.h"
#include "../ParticleManager.h"
#include "../ParticleGuids.h"
#include "../PlanarEmitter.h"
#include "../SphericalEmitter.h"
#include "../TimePointEmitter.h"
#include <vector>

extern void SetProcessorSpecific_FunctionsPtr();

static std::vector<int> Run(ParticleManager &manager, ParticleEmitter &emitter, CKGUID guid, int mode)
{
    manager.SetUnseen(mode != 0, mode == 2);
    emitter.ConfigureStorage(manager, guid);
    emitter.InitParticleSystem();
    emitter.m_Context->SetRandomSeed(17);
    emitter.m_Active = TRUE;
    emitter.emitsPerFrame = 3;
    emitter.totalParticles = 7;
    emitter.m_Life = 0.03f;
    emitter.m_LifeVariation = 0.025f;
    emitter.m_TextureFrameCount = 2;
    emitter.m_VariancesFlags = PV_SPEED | PV_INITIALSIZE | PV_LIFESPAN | PV_ANGULARSPEED |
                               PV_INITIALCOLOR | PV_ENDINGCOLOR | PV_INITIALTEXTURE | PV_SPEEDTEXTURE;
    emitter.m_EvolutionsFlags = PE_COLOR | PE_TEXTURE;
    emitter.m_DeltaTime = 16;
    if (emitter.m_IsTimePointEmitter)
    {
        auto &point = static_cast<TimePointEmitter &>(emitter);
        point.m_Time = 0;
        point.m_EmissionDelay = 120;
        point.m_Flag0x10C = TRUE;
    }
    std::vector<int> trace;
    for (int i = 0; i < 25; ++i)
    {
        if (i < 16)
        {
            if (emitter.m_IsTimePointEmitter)
                emitter.AddParticles2();
            else
                emitter.AddParticles();
        }
        emitter.UpdateParticles(0.01f);
        trace.push_back(emitter.particleCount);
        trace.push_back(emitter.m_Context->Random());
    }
    return trace;
}

static bool Compare(ParticleManager &manager, ParticleEmitter &emitter, CKGUID guid)
{
    const auto full = Run(manager, emitter, guid, 0);
    if (full[4] == 0 || full[48] != 0 || Run(manager, emitter, guid, 1) != full)
        return false;
    if (Run(manager, emitter, guid, 2) != full || !emitter.m_PlaceDraws)
        return false;
    emitter.m_InteractorsFlags = PI_GRAVITY;
    emitter.ConfigureStorage(manager, guid);
    if (emitter.m_PlaceDraws || emitter.m_AgeOnly)
        return false;
    emitter.m_InteractorsFlags = 0;
    emitter.m_DeflectorsFlags = PD_PLANE;
    emitter.ConfigureStorage(manager, guid);
    return !emitter.m_PlaceDraws && !emitter.m_AgeOnly;
}

int main()
{
    SetProcessorSpecific_FunctionsPtr();
    if (CKStartUp() != CK_OK)
        return 2;
    CKCLASSREGISTERCID(RCKRenderObject, CKCID_BEOBJECT);
    CKCLASSREGISTERCID(RCK3dEntity, CKCID_RENDEROBJECT);
    CKBuildClassHierarchyTable();
    CKContext *context = NULL;
    if (CKCreateContext(&context, NULL, 0, 0) != CK_OK || !context)
        return 2;

    auto *manager = new ParticleManager(context);
    bool ok = !manager->IsUnseen() && !manager->IsDrawsOnly();
    {
        auto *entity = context->CreateObject(CKCID_3DENTITY);
        if (!entity)
            return 2;
        PointEmitter point(context, entity->GetID(), "point");
        PlanarEmitter plane(context, entity->GetID(), "plane");
        SphericalEmitter sphere(context, entity->GetID(), "sphere");
        TimePointEmitter timed(context, entity->GetID(), "time");
        ok = ok && Compare(*manager, point, POINTSYSTEM_GUID) && Compare(*manager, plane, PLANARSYSTEM_GUID) &&
             Compare(*manager, sphere, SPHERICALSYSTEM_GUID) && Compare(*manager, timed, TIMEPOINTSYSTEM_GUID);
    }
    CKCloseContext(context);
    CKShutdown();
    return ok ? 0 : 1;
}
