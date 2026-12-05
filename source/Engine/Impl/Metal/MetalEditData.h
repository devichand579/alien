#pragma once

#include "MetalTypes.h"

namespace AlienMetal
{
    enum SelectionEditOperation : UInt
    {
        SELECTION_EDIT_COLOR,
        SELECTION_EDIT_STICKY,
        SELECTION_EDIT_STATIC,
        SELECTION_EDIT_DETACHED,
        SELECTION_EDIT_VELOCITY
    };

    struct SelectionEditData
    {
        UInt objectCount;
        UInt energyCount;
        UInt operation;
        UInt value;
        Float2 velocity;
    };
}
