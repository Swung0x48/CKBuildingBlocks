#include "../Behaviors/SkyState.h"
#include <new>

int main()
{
    alignas(Effect_ProjMat) unsigned char storage[sizeof(Effect_ProjMat)];
    memset(storage, 0xa5, sizeof(storage));
    auto *state = new (storage) Effect_ProjMat;
    for (unsigned char byte : storage)
        if (byte != 0)
            return 1;
    state->~Effect_ProjMat();
    return 0;
}
