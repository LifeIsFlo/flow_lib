#pragma once
#include "fwd.h"

namespace flow
{
    struct alignas(16) matrix4x4a
    {
        float data[4][4];

        static matrix4x4a identity()
        {
            return {{{1, 0, 0, 0},
                     {0, 1, 0, 0},
                     {0, 0, 1, 0},
                     {0, 0, 0, 1}}};
        }
    };
}