#ifndef BEHAVIORTEST_H
#define BEHAVIORTEST_H

#include "CKAll.h"

#include <stdio.h>

static int RunBehaviorTest(bool (*test)(CKContext *))
{
    if (CKStartUp() != CK_OK)
    {
        fprintf(stderr, "CKStartUp failed\n");
        return 2;
    }
    CKContext *context = NULL;
    int result = 2;
    if (CKCreateContext(&context, NULL, 0, 0) == CK_OK && context)
        result = test(context) ? 0 : 1;
    else
        fprintf(stderr, "CKCreateContext failed\n");
    if (context)
        CKCloseContext(context);
    CKShutdown();
    return result;
}

#define CHECK_BEHAVIOR(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "%s(%d): %s failed\n", __FILE__, __LINE__, #condition); \
            return false; \
        } \
    } while (0)

#endif // BEHAVIORTEST_H
