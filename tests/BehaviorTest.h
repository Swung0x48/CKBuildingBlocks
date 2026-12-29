#ifndef BEHAVIORTEST_H
#define BEHAVIORTEST_H

#include "CKAll.h"

#include <stdio.h>

#define CHECK_BEHAVIOR(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "%s(%d): %s failed\n", __FILE__, __LINE__, #condition); \
            return false; \
        } \
    } while (0)

#endif // BEHAVIORTEST_H
