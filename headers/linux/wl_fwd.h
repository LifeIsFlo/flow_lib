#pragma once

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>
#include <linux_fwd.h>
#include <wayland-client.h>
#include <xdg_shell_client_protocol.h>
#include <fwd.h>

namespace flow::wayland
{
    class WaylandContext;
    class WaylandWindow;
    class WaylandInput;
    struct WaylandGlobalInfo;
}