#pragma once
#include "mesh.h"
#include "model.h"
#include "vector3.h"
#include <charconv>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <numeric>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

namespace flow
{
    class ObjLoader
    {
    public:
        static Model LoadModel(const std::string& assetLocation);
    };

}