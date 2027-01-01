#pragma once

#include "VxMath.h"
#include "VxFPUControlWord.h"
#include <cstring>

namespace TTExtra
{
// 0x100026C6: the rotation of small ball i while idle.
inline void GetIdleRotation(VxMatrix &rotation, int i, float angle)
{
    static const VxVector axes[] = {
        VxVector(0.0f, 1.0f, 0.0f),
        VxVector(0.0f, 0.0f, 1.0f),
        VxVector(1.0f, 0.0f, 0.0f),
        VxVector(0.5f, 0.5f, 0.707f),
        VxVector(0.707f, -0.707f, 0.0f),
        VxVector(-0.5f, -0.5f, 0.707f)
    };
    // All remaining balls keep the sixth rotation axis.
    Vx3DMatrixFromRotation(rotation, axes[i < 6 ? i : 5], angle);
}

// Each ball keeps its last idle matrix. Compare angle bits to distinguish signed zero.
class IdleRotation
{
public:
    const VxMatrix &Get(int index, float angle, XWORD control)
    {
#if VXMATH_ENABLE_X87_EMULATION
        XDWORD bits;
        std::memcpy(&bits, &angle, sizeof(bits));
        if (m_Index == index && m_Angle == bits && m_Control == control)
            return m_Matrix;
        m_Index = static_cast<short>(index);
        m_Angle = bits;
        m_Control = control;
#endif
        GetIdleRotation(m_Matrix, index, angle);
        return m_Matrix;
    }

private:
    VxMatrix m_Matrix;
#if VXMATH_ENABLE_X87_EMULATION
    XDWORD m_Angle = 0;
    short m_Index = -1;
    XWORD m_Control = 0;
#endif
};
} // namespace TTExtra
