#include "CKAll.h"
#include "RCKRenderObject.h"
#include "RCK3dEntity.h"
#include "../ParticleManager.h"
#include "../PointEmitter.h"
#include "../WaveEmitter.h"
#include <cmath>
#include <limits>

extern void SetProcessorSpecific_FunctionsPtr();

// Capture the submitted box. Reading it back from the scene can transform
// the coordinates and lose the sign of zero.
class BoundsReceiver : public RCK3dEntity
{
public:
    explicit BoundsReceiver(CKContext *context) : RCK3dEntity(context) {}

    CKBOOL SetBoundingBox(const VxBbox *box, CKBOOL) override
    {
        if (box)
            submitted = *box;
        return TRUE;
    }

    VxBbox submitted;
};

static bool Bounds(ParticleEmitter &emitter, BoundsReceiver &entity, bool wave)
{
    Particle first = {}, second = {};
    first.next = &second;
    second.prev = &first;
    first.m_Life = second.m_Life = 2.0f;
    first.pos = VxVector(-2, 4, -0.0f);
    first.dir = VxVector(10, -12, 0);
    second.pos = VxVector(3, -1, 0);
    second.dir = VxVector(-7, 3, 0);
    emitter.particles = &first;
    emitter.particleCount = 2;
    if (wave)
        emitter.UpdateParticles2(1.0f);
    else
        emitter.UpdateParticles(1.0f);
    const VxBbox box = entity.submitted;
    if (box.Min != (wave ? VxVector(-2, -1, 0) : VxVector(-4, -8, 0)) ||
        box.Max != (wave ? VxVector(3, 4, 0) : VxVector(8, 4, 0)))
        return false;
    if (!std::signbit(box.Min.z) || !std::signbit(box.Max.z))
        return false;

    second.pos.x = std::numeric_limits<float>::quiet_NaN();
    first.dir = VxVector(0, 0, 0);
    if (wave)
        emitter.UpdateParticles2(1.0f);
    else
        emitter.UpdateParticles(1.0f);
    const VxBbox &next = entity.submitted;
    emitter.particles = NULL;
    return next.Min.x == first.pos.x && next.Max.x == first.pos.x;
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
    new ParticleManager(context);
    bool ok;
    {
        BoundsReceiver entity(context);
        PointEmitter point(context, entity.GetID(), "point");
        WaveEmitter wave(context, entity.GetID(), "wave");
        ok = Bounds(point, entity, false) && Bounds(wave, entity, true);
    }
    CKCloseContext(context);
    CKShutdown();
    return ok ? 0 : 1;
}
