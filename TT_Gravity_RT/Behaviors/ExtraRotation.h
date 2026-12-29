#pragma once

#include "VxMath.h"
#include "VxFPUControlWord.h"
#include <cstring>

namespace TTExtra
{
// 0x100026C6: the rotation of small ball i while idle.
inline void GetIdleRotation(VxMatrix &rotation, int i, float angle)
{
    static const float axes[6][3] = {{0.0f, 1.0f, 0.0f},   {0.0f, 0.0f, 1.0f},     {1.0f, 0.0f, 0.0f},
                                     {0.5f, 0.5f, 0.707f}, {0.707f, -0.707f, 0.0f}, {-0.5f, -0.5f, 0.707f}};
    if (i >= 6) // the original sets no axis from the seventh ball on: the sixth's stays
        i = 5;
    const VxVector axis(axes[i][0], axes[i][1], axes[i][2]);
    // Intel RSQRTSS estimates for the unit and diagonal axes in the original game.
    const float inverseLength = i < 3 ? 0.999755859375f : 1.000244140625f;
    Vx3DMatrixFromRotationWithAxisEstimate(rotation, axis, angle, inverseLength);
}

// Each linked ball keeps its last idle matrix. A removal can change the
// axis of every following ball. Compare angle bits to distinguish signed zero.
class IdleRotation
{
public:
    const VxMatrix &Get(int index, float angle)
    {
#if VXMATH_ENABLE_X87_EMULATION
        XDWORD bits;
        std::memcpy(&bits, &angle, sizeof(bits));
        const XWORD control = VxGetFPUControlWord();
        if (m_Index == index && m_Angle == bits && m_Control == control)
            return m_Matrix;
        m_Index = index;
        m_Angle = bits;
        m_Control = control;
#endif
        GetIdleRotation(m_Matrix, index, angle);
        return m_Matrix;
    }

private:
    VxMatrix m_Matrix;
#if VXMATH_ENABLE_X87_EMULATION
    int m_Index = -1;
    XDWORD m_Angle = 0;
    XWORD m_Control = 0;
#endif
};
} // namespace TTExtra
