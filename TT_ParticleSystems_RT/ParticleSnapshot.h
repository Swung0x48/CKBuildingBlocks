#pragma once
#include "../SnapshotSupport.h"

#if CKBB_SNAPSHOTS
#include "ParticleManager.h"

// The simulation walks the active list, never pool addresses. Rebuild a
// packed list and a free suffix.
namespace {
bool is_system(CKBehavior* b) {
    if (!b || !b->IsUsingFunction()) return false;
    // A block's current function can be a substitute. Check its declaration.
    auto* proto = CKGetPrototypeFromGuid(b->GetPrototypeGuid());
    return proto && proto->GetFunction() == GeneralParticleSystem;
}

ParticleEmitter* emitter_of(CKBehavior* b) {
    if (!is_system(b)) return nullptr;
    auto* p = b->GetLocalParameter(0);
    ParticleEmitter* emitter = nullptr;
    if (p && p->GetDataSize() == int(sizeof(emitter))) p->GetValue(&emitter, FALSE);
    return emitter;
}

bool pool(ckbb::Archive& io, ParticleEmitter& e) {
    int n = e.particleCount;
    if (!io.Match(e.m_MaximumParticles) || !io.Match(e.m_PlaceDraws) ||
        !io.Match(e.m_AgeOnly) || !io.Read(n) || n < 0 || n > e.m_MaximumParticles)
        return false;
    if (io.loading) e.particleCount = n;
    if (e.m_PlaceDraws) {
        if (io.in && !io.loading) {
            std::vector<float> lives(n);
            return io.Bytes(lives.data(), n * sizeof(float));
        }
        return io.Bytes(e.GetLives(), n * sizeof(float));
    }
    if (!io.Match(e.m_BackPool != nullptr)) return false;
    if (!e.m_BackPool) return n == 0;
    auto* base = reinterpret_cast<Particle*>((uintptr_t(e.m_BackPool) + 15) & ~uintptr_t(15));
    auto* live = e.particles;
    const bool texture = e.m_RenderMode == PR_SPRITE ||
        (e.m_RenderMode >= PR_OSPRITE && e.m_RenderMode <= PR_PSPRITE);
    const bool wind = e.m_InteractorsFlags & (PI_LOCALWIND | PI_GLOBALWIND | PI_ATMOSPHERE);
    for (int i = 0; i < n; ++i) {
        if (io.out && !live) return false;
        Particle scratch;
        auto* p = io.loading ? base + i : &scratch;
        if (io.out) {
            // Inactive fields may still contain bytes from a previous occupant.
            // Normalize only the copy, preserving the object renderer's group index.
            std::memcpy(&scratch, live, sizeof(scratch));
            if (!e.m_DeflectorsFlags) scratch.m_Bounce = 0;
            if (!wind) scratch.m_Surface = 0;
            if (!texture) {
                if (e.m_RenderMode != PR_OBJECT) scratch.m_CurrentFrame = 0;
                scratch.m_CurrentFrametime = 0;
            }
        }
        // Two numeric spans, with neither the link pointers nor their padding.
        if (!io.Bytes(&p->m_Color, offsetof(Particle, m_Life) + sizeof(float)) ||
            !io.Bytes(&p->m_DeltaTime, offsetof(Particle, prevpos) + sizeof(VxVector) -
                                          offsetof(Particle, m_DeltaTime))) return false;
        if (io.out) live = live->next;
        if (io.loading) {
            p->prev = i ? base + i - 1 : nullptr;
            p->next = i + 1 < n ? base + i + 1 : nullptr;
        }
    }
    if (io.out && live) return false;
    if (io.loading) {
        e.particles = n ? base : nullptr;
        e.m_Pool = n < e.m_MaximumParticles ? base + n : nullptr;
        for (int i = n; i < e.m_MaximumParticles; ++i)
            base[i].next = i + 1 < e.m_MaximumParticles ? base + i + 1 : nullptr;
    }
    return true;
}

bool emitter(ckbb::Archive& io, ParticleEmitter& e) {
    io.Field(e.m_Entity, e.m_Texture, e.m_Group, e.m_MessageType, e.m_YawVariation, e.m_PitchVariation,
             e.m_Speed, e.m_SpeedVariation, e.m_AngularSpeed, e.m_AngularSpeedVariation,
             e.m_StartSize, e.m_StartSizeVar, e.m_EndSize, e.m_EndSizeVar, e.m_Weight, e.m_WeightVariation,
             e.m_Surface, e.m_SurfaceVariation, e.m_Bounce, e.m_BounceVariation);
    io.Field(e.totalParticles, e.emitsPerFrame, e.emitsVar, e.m_Life, e.m_LifeVariation,
             e.m_SrcBlend, e.m_DestBlend, e.m_StartColor, e.m_StartColorVar, e.m_EndColor, e.m_EndColorVar,
             e.m_InitialTextureFrame, e.m_InitialTextureFrameVariance, e.m_SpeedTextureFrame,
             e.m_SpeedTextureFrameVariance, e.m_TextureFrameCount, e.m_TextureFrameloop);
    io.Field(e.m_EvolutionsFlags, e.m_VariancesFlags, e.m_InteractorsFlags, e.m_DeflectorsFlags,
             e.m_Mesh, e.m_Flag0x10C, e.m_DeltaTime, e.m_Active, e.m_CurrentImpact);
    // The render function is bound to the mode when the system is attached.
    if (!io.Match(e.m_RenderMode)) return false;
    if (auto* t = dynamic_cast<TimePointEmitter*>(&e))
        io.Field(t->m_Position, t->m_EmissionDelay, t->m_Time);
    if (auto* w = dynamic_cast<WaveEmitter*>(&e))
        io.Field(w->m_Position, w->m_Angle);
    if (auto* c = dynamic_cast<CurveEmitter*>(&e))
        if (!io.Match(c->m_Curve ? c->m_Curve->GetID() : CK_ID(0))) return false;
    if (auto* o = dynamic_cast<ObjectEmitter*>(&e))
        if (!io.Match(o->m_Shape ? o->m_Shape->GetID() : CK_ID(0))) return false;
    if (!io.good || !pool(io, e)) return false;
    int count = e.m_Impacts.Size();
    if (!io.Read(count) || count < 0 || (io.in && count > int(io.in->Remaining() / sizeof(CK_ID)))) return false;
    if (io.loading) e.m_Impacts.Resize(count);
    for (int i = 0; i < count; ++i) {
        ParticleImpact impact{};
        if (io.out) impact = e.m_Impacts[i];
        CK_ID key = io.out && impact.m_Object ? impact.m_Object->GetID() : 0;
        if (!io.Read(impact.m_Position) || !io.Read(impact.m_Direction) || !io.Read(impact.m_UVs) ||
            !io.Read(key)) return false;
        if (io.loading) {
            impact.m_Object = static_cast<CK3dEntity*>(e.m_Context->GetObject(key));
            e.m_Impacts[i] = impact;
        }
    }
    return io.good;
}

class ParticleState final : public ParticleManager, public ckbb::Support {
public:
    explicit ParticleState(CKContext* context) : ParticleManager(context) {}
    CKBOOL Owns(CKParameter* p) const override {
        auto* b = ckbb::Owner(p);
        return b && b->GetLocalParameter(0) == p && emitter_of(b);
    }
    CKSTRING Transfer(ckbb::Archive io) override {
        io.Field(m_ShowInteractors, m_TotalParticleCount);
        return ckbb::Blocks(m_Context, io, m_Systems, is_system,
            [](CKBehavior* b) { return emitter_of(b) != nullptr; },
            [&](CKBehavior* b) { return emitter(io, *emitter_of(b)); });
    }

private:
    ckbb::BlockList m_Systems;
};
}

CKSnapshotSupport* ParticleManager::GetSnapshotSupport() {
    return dynamic_cast<CKSnapshotSupport*>(this);
}
#endif
