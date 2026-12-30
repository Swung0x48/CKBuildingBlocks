#include "CKAll.h"

#include "ObjectEmitter.h"

void ObjectEmitter::InitiateParticle(Particle *p)
{
    CK3dEntity *entity = (CK3dEntity *)m_Context->GetObject(m_Entity);
    int nbface = m_Shape ? m_Shape->GetFaceCount() : 0;
    if (!entity || nbface <= 0)
    {
        p->pos = p->dir = VxVector(0.0f);
        return;
    }
    int face = m_Context->Random() % nbface;

    VxVector av, bv, cv, fn;
    fn = m_Shape->GetFaceNormal(face);
    av = m_Shape->GetFaceVertex(face, 0);
    bv = m_Shape->GetFaceVertex(face, 1);
    cv = m_Shape->GetFaceVertex(face, 2);
    float af, bf, cf;
    af = (float)fabs(ParticleRandomSigned(m_Context));
    bf = (float)fabs(ParticleRandomSigned(m_Context));
    cf = (float)fabs(ParticleRandomSigned(m_Context));
    av *= af;
    bv *= bf;
    cv *= cf;

    VxVector entpos = av + bv + cv;
    entpos /= (af + bf + cf);
    entity->Transform(&(p->pos), &entpos);

    // CALCULATE THE STARTING DIRECTION VECTOR
    VxVector endPoint = entpos + fn;
    VxVector newStart, newEnd, newDir;
    entity->Transform(&newStart, &entpos);
    entity->Transform(&newEnd, &endPoint);
    newDir = newEnd - newStart;
    VxMatrix mat;
    Vx3DMatrixFromEulerAngles(mat, m_YawVariation * ParticleRandomSigned(m_Context), m_PitchVariation * ParticleRandomSigned(m_Context), 0.0);
    Vx3DRotateVector(&(p->dir), mat, &newDir);
}

void ObjectEmitter::InitiateDirection(Particle *p)
{
    // Do nothing because already done in the InitiateParticle
    // TODO : may be change this
    // with TransformVector....
}
