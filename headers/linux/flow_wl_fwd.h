#pragma once

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>
#include <flow_linux_fwd.h>
#include <wayland-client.h>
#include <flow_xdg_shell_client_protocol.h>
#include <flow_fwd.h>

namespace flow::wayland
{
    class WaylandContext;
    class WaylandWindow;
    class WaylandInput;
    struct WaylandGlobalInfo;
}