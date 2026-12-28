#include "CKAll.h"
#include "../CollisionManager.h"
#include "../FloorManager.h"

static int Value(CKParameter *parameter)
{
    int value = -1;
    parameter->GetValue(&value);
    return value;
}

int main()
{
    if (CKStartUp() != CK_OK) return 2;
    CKContext *context = nullptr;
    if (CKCreateContext(&context, nullptr, 0, 0) != CK_OK || !context) return 2;
    CKParameterManager *types = context->GetParameterManager();
    types->RegisterNewEnum(CKPGUID_OBSTACLEPRECISION, "Precision", "Faces=2");
    types->RegisterNewEnum(CKPGUID_FLOORGEOMETRY, "Geometry", "Box=1");
    auto *collision = new CollisionManager(context);
    auto *floor = new FloorManager(context);
    auto *obstacle = context->CreateCKParameterLocal(nullptr, CKPGUID_OBSTACLEPRECISION);
    auto *geometry = context->CreateCKParameterOut(nullptr, CKPGUID_FLOORGEOMETRY);
    if (!obstacle || !geometry) return 2;
    int four = 4, two = 2;
    obstacle->SetValue(&four);
    geometry->SetValue(&two);
    collision->PostLoad();
    floor->PostLoad();
    bool first = Value(obstacle) == 2 && Value(geometry) == 1;

    // A second file must not rewrite a value changed by a running script.
    obstacle->SetValue(&four);
    geometry->SetValue(&two);
    auto *added = context->CreateCKParameterOut(nullptr, CKPGUID_OBSTACLEPRECISION);
    if (!added) return 2;
    added->SetValue(&four);
    collision->PostLoad();
    floor->PostLoad();
    bool second = Value(obstacle) == 4 && Value(geometry) == 2 && Value(added) == 2;
    CKCloseContext(context);
    CKShutdown();
    return first && second ? 0 : 1;
}
