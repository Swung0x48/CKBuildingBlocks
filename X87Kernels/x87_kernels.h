#ifndef X87_KERNELS_H
#define X87_KERNELS_H

// Complete movement expressions shared by TT Extra and TT Set Dynamic Position.
// Native builds and ambiguous results use the scalar implementation.

#include "VxMath.h"

struct X87Follow
{
    float time;
    VxVector force, damping, offset;
    VxVector target;      // where the follower is
    VxVector position;    // the followed object, from there
    VxVector delta;       // the follower's last move
};

struct X87Flight
{
    VxVector position, previous;
    VxVector other;       // the point flown away from, or the ball chased
    float damping, force;
    float time;           // of the chase only: the other force has it already
};

VxVector X87FollowStep(const X87Follow &in);
VxVector X87OrbitStep(const VxVector &position, const VxMatrix &rotation);
VxVector X87FlyAwayStep(const X87Flight &in);
VxVector X87ChaseStep(const X87Flight &in);
bool X87WithinSquare(const VxVector &a, const VxVector &b, float square);

#endif
