#pragma once
#include <vector>
#include <flow_linux_fwd.h>

namespace flow::linux
{
    static std::vector<std::string> list_joystick_nodes()
    {
        std::vector<std::string> nodes;

        udev* ctx = udev_new();
        if (!ctx) return nodes;

        udev_enumerate* en = udev_enumerate_new(ctx);
        udev_enumerate_add_match_subsystem(en, "input");
        udev_enumerate_add_match_property(en, "ID_INPUT_JOYSTICK", "1");
        udev_enumerate_scan_devices(en);

        udev_list_entry* entry;
        udev_list_entry_foreach(entry, udev_enumerate_get_list_entry(en))
        {
            udev_device* d = udev_device_new_from_syspath(ctx, udev_list_entry_get_name(entry));
            if (!d) continue;

            const char* node = udev_device_get_devnode(d);
            if (node && std::strncmp(node, "/dev/input/event", 16) == 0)
            {
                nodes.emplace_back(node);
            }
            udev_device_unref(d);
        }

        udev_enumerate_unref(en);
        udev_unref(ctx);
        return nodes;
    }
}
