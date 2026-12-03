#pragma once
#include <wl_fwd.h>

namespace flow::wayland
{
    struct WaylandGlobalInfo
    {
        uint32_t name;
        uint32_t version;
    };
}