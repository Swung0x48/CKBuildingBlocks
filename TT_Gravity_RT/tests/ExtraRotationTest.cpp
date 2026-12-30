#include "../Behaviors/ExtraRotation.h"

int main()
{
    const XWORD initial = VxGetFPUControlWord();
    TTExtra::IdleRotation last;
    struct Step
    {
        int index;
        float angle;
        XWORD control;
    };
    const Step steps[] = {
        {3, 0.02f, 0x037f}, {3, 0.02f, 0x037f}, {2, 0.02f, 0x037f},
        {2, 0.05f, 0x037f}, {2, 0.05f, 0x077f}, {2, 0.05f, 0x007f},
        {2, 0.0f, 0x037f}, {2, -0.0f, 0x037f}, {7, 0.04f, 0x037f}
    };
    int result = 0;
    for (const Step &step : steps)
    {
        VxSetFPUControlWord(step.control);
        VxMatrix expected;
        TTExtra::GetIdleRotation(expected, step.index, step.angle);
        if (std::memcmp(&last.Get(step.index, step.angle, VxGetFPUControlWord()), &expected, sizeof(expected)) != 0)
            result = 1;
    }
    VxSetFPUControlWord(initial);
    return result;
}
