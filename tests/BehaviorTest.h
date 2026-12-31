#ifndef BEHAVIORTEST_H
#define BEHAVIORTEST_H

#include "CKAll.h"

#include <stdio.h>

// The test can close and recreate the first context while the second stays alive.
static inline bool CheckContextPair(CKContext *&first, bool (*test)(CKContext *&, CKContext *))
{
    CKContext *context = NULL;
    bool passed = false;
    if (CKCreateContext(&context, NULL, 0, 0) == CK_OK && context)
        passed = test(first, context);
    else
        fprintf(stderr, "CKCreateContext failed for the second context\n");
    if (context)
        CKCloseContext(context);
    return passed;
}

static int RunBehaviorTest(bool (*test)(CKContext *&))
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
