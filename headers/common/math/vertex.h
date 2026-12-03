#pragma once
#include "vector2.h"
#include "vector3.h"

namespace flow
{
    struct Vertex
    {
        Vector3 position;
        Vector3 normal;
        Vector2 uv;
    };
}
