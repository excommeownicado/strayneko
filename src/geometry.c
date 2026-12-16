#include "geometry.h"

#include <stdint.h>

MonitorRect
GetMonitorRect(const Layout *layout, int monitor)
{
    MonitorRect empty = { 0 };

    if (monitor < 0 || monitor >= layout->count) {
        return empty;
    }

    return layout->monitors[monitor];
}

int
ConfinedMonitor(const Layout *layout)
{
    if (layout->restrict_monitor >= 0 &&
        layout->restrict_monitor < layout->count) {
        return layout->restrict_monitor;
    }

    return layout->count == 1 ? 0 : -1;
}

static int
RectInsideMonitor(MonitorRect monitor, int x, int y, int w, int h)
{
    int64_t right = (int64_t)x + w;
    int64_t bottom = (int64_t)y + h;

    return x >= monitor.x &&
           y >= monitor.y &&
           right <= (int64_t)monitor.x + monitor.width &&
           bottom <= (int64_t)monitor.y + monitor.height;
}

int
RectOnMonitor(const Layout *layout, int x, int y, int w, int h)
{
    int confined;

    if (w < 0 || h < 0) {
        return 0;
    }

    confined = ConfinedMonitor(layout);
    if (confined >= 0) {
        return RectInsideMonitor(layout->monitors[confined], x, y, w, h);
    }

    for (int i = 0; i < layout->count; i++) {
        if (RectInsideMonitor(layout->monitors[i], x, y, w, h)) {
            return 1;
        }
    }

    return 0;
}

int
FindMonitorFor(const Layout *layout, int x, int y)
{
    for (int i = 0; i < layout->count; i++) {
        MonitorRect rect = layout->monitors[i];

        if (x >= rect.x &&
            y >= rect.y &&
            (int64_t)x < (int64_t)rect.x + rect.width &&
            (int64_t)y < (int64_t)rect.y + rect.height) {
            return i;
        }
    }

    return -1;
}

MonitorBounds
GetMonitorBounds(const Layout *layout, int monitor,
                 int sprite_width, int sprite_height)
{
    MonitorBounds bounds = { 0 };
    MonitorRect rect;
    int64_t max_x;
    int64_t max_y;

    if (monitor < 0 || monitor >= layout->count) {
        return bounds;
    }

    rect = layout->monitors[monitor];

    max_x = (int64_t)rect.x + rect.width - sprite_width;
    max_y = (int64_t)rect.y + rect.height - sprite_height;

    bounds.min_x = rect.x;
    bounds.min_y = rect.y;
    bounds.max_x = max_x > rect.x ? (int)max_x : rect.x;
    bounds.max_y = max_y > rect.y ? (int)max_y : rect.y;

    return bounds;
}
