#pragma once
#include "float4x4.h"
#include "vector3.h"

namespace flow
{
    struct viewprojection_buffer
    {
        matrix4x4a view;
        matrix4x4a projection;
    };
}