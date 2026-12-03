#pragma once
#include "float4x4.h"

namespace flow
{
    struct transform_buffer
    {
        matrix4x4a transformMatrix;
        matrix4x4a rotationMatrix;
    };
}