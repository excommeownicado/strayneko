#include "strayneko.h"

#include <stdlib.h>

void
PlaceBedOnMonitor(void)
{
    int monitor = ConfinedMonitor(&ScreenLayout);
    MonitorBounds bounds;

    if (monitor < 0) {
        monitor = rand() % ScreenLayout.count;
    }

    bounds = GetMonitorBounds(&ScreenLayout, monitor,
                              SPRITE_WIDTH, SPRITE_HEIGHT);

    Bed.x = bounds.min_x + rand() % (bounds.max_x - bounds.min_x + 1);
    Bed.y = bounds.min_y + rand() % (bounds.max_y - bounds.min_y + 1);
}
