#pragma once
#include "color.h"
#include <string>
#include <span>
#include <vector>

namespace flow
{
    struct Material
    {
        std::string shaderLocation;
        std::string textureLocation;
        Color baseColor;
    };
}