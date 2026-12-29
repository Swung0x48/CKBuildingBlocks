#pragma once

#include "CKAll.h"
#include <string.h>

struct Effect_ProjMat
{
    float effect;     // Distortion Effect
    VxMatrix projmat; // Projection Matrix
    CK3dEntity *entity;
    CK3dEntity *orientation;
    CKBOOL is_on;

    // The whole record is copied to a behavior local before the first
    // render callback supplies the projection. Include alignment bytes.
    Effect_ProjMat() { memset(this, 0, sizeof(*this)); }
};
