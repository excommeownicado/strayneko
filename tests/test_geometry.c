#include <assert.h>
#include <stdio.h>

#include "geometry.h"

#define SPRITE 32

/* Two monitors side by side: 1920x1080 and 1280x1024 starting at x=1920. */
static Layout
TwoMonitors(void)
{
    Layout layout = { .count = 2, .restrict_monitor = -1 };

    layout.monitors[0] = (MonitorRect){ 0, 0, 1920, 1080 };
    layout.monitors[1] = (MonitorRect){ 1920, 0, 1280, 1024 };

    return layout;
}

static void
TestEmptyLayout(void)
{
    Layout layout = { .restrict_monitor = -1 };
    MonitorBounds bounds;

    assert(GetMonitorRect(&layout, 0).width == 0);
    assert(ConfinedMonitor(&layout) == -1);
    assert(!RectOnMonitor(&layout, 0, 0, SPRITE, SPRITE));
    assert(FindMonitorFor(&layout, 0, 0) == -1);

    bounds = GetMonitorBounds(&layout, 0, SPRITE, SPRITE);
    assert(bounds.max_x == 0 && bounds.max_y == 0);
}

static void
TestSingleMonitor(void)
{
    Layout layout = { .count = 1, .restrict_monitor = -1 };

    layout.monitors[0] = (MonitorRect){ 0, 0, 800, 600 };

    assert(ConfinedMonitor(&layout) == 0);

    assert(RectOnMonitor(&layout, 0, 0, SPRITE, SPRITE));
    assert(RectOnMonitor(&layout, 768, 568, SPRITE, SPRITE));
    assert(!RectOnMonitor(&layout, 769, 0, SPRITE, SPRITE));
    assert(!RectOnMonitor(&layout, 0, 569, SPRITE, SPRITE));
    assert(!RectOnMonitor(&layout, -1, 0, SPRITE, SPRITE));
}

static void
TestConfinedMonitor(void)
{
    Layout layout = TwoMonitors();

    assert(ConfinedMonitor(&layout) == -1);

    layout.restrict_monitor = 1;
    assert(ConfinedMonitor(&layout) == 1);

    /* an out-of-range restriction is ignored */
    layout.restrict_monitor = 5;
    assert(ConfinedMonitor(&layout) == -1);
}

static void
TestMonitorRect(void)
{
    Layout layout = TwoMonitors();

    assert(GetMonitorRect(&layout, 1).x == 1920);
    assert(GetMonitorRect(&layout, 1).width == 1280);
    assert(GetMonitorRect(&layout, -1).width == 0);
    assert(GetMonitorRect(&layout, 2).width == 0);
}

static void
TestRectOnMonitor(void)
{
    Layout layout = TwoMonitors();

    assert(RectOnMonitor(&layout, 0, 0, SPRITE, SPRITE));
    assert(RectOnMonitor(&layout, 1920, 0, SPRITE, SPRITE));

    /* touching the bottom-right corner of the first monitor */
    assert(RectOnMonitor(&layout, 1888, 1048, SPRITE, SPRITE));
    assert(!RectOnMonitor(&layout, 1889, 1048, SPRITE, SPRITE));

    /* a rectangle straddling two monitors is not on either of them */
    assert(!RectOnMonitor(&layout, 1900, 0, SPRITE, SPRITE));

    /* invalid sizes */
    assert(!RectOnMonitor(&layout, 0, 0, -1, SPRITE));
    assert(!RectOnMonitor(&layout, 0, 0, SPRITE, -1));
}

static void
TestRestrictMonitor(void)
{
    Layout layout = TwoMonitors();

    layout.restrict_monitor = 1;

    assert(!RectOnMonitor(&layout, 0, 0, SPRITE, SPRITE));
    assert(RectOnMonitor(&layout, 1920, 0, SPRITE, SPRITE));
}

static void
TestFindMonitorFor(void)
{
    Layout layout = TwoMonitors();

    assert(FindMonitorFor(&layout, 10, 10) == 0);
    assert(FindMonitorFor(&layout, 1919, 0) == 0);
    assert(FindMonitorFor(&layout, 1920, 0) == 1);
    assert(FindMonitorFor(&layout, 5000, 0) == -1);
    assert(FindMonitorFor(&layout, 0, 1080) == -1);
}

static void
TestMonitorBounds(void)
{
    Layout layout = TwoMonitors();
    MonitorBounds bounds;

    bounds = GetMonitorBounds(&layout, 0, SPRITE, SPRITE);
    assert(bounds.min_x == 0);
    assert(bounds.min_y == 0);
    assert(bounds.max_x == 1920 - SPRITE);
    assert(bounds.max_y == 1080 - SPRITE);

    bounds = GetMonitorBounds(&layout, 1, SPRITE, SPRITE);
    assert(bounds.min_x == 1920);
    assert(bounds.max_x == 1920 + 1280 - SPRITE);
    assert(bounds.max_y == 1024 - SPRITE);

    /* a monitor smaller than the sprite must not give max < min */
    layout.monitors[0].width = 16;
    layout.monitors[0].height = 16;
    bounds = GetMonitorBounds(&layout, 0, SPRITE, SPRITE);
    assert(bounds.max_x == bounds.min_x);
    assert(bounds.max_y == bounds.min_y);

    /* invalid monitor index */
    bounds = GetMonitorBounds(&layout, 5, SPRITE, SPRITE);
    assert(bounds.max_x == 0 && bounds.max_y == 0);
}

static void
TestRectCovered(void)
{
    Layout layout = TwoMonitors();
    Layout gap = { .count = 2, .restrict_monitor = -1 };
    Layout mirror = { .count = 2, .restrict_monitor = -1 };

    /* inside one monitor */
    assert(RectCovered(&layout, 0, 0, SPRITE, SPRITE));
    assert(RectCovered(&layout, 1920, 0, SPRITE, SPRITE));

    /* across the border of two touching monitors, where both have screen */
    assert(RectCovered(&layout, 1900, 0, SPRITE, SPRITE));
    assert(RectCovered(&layout, 1900, 990, SPRITE, SPRITE));

    /* the second monitor is lower: the strip beside it has no screen */
    assert(!RectCovered(&layout, 1900, 1000, SPRITE, SPRITE));
    assert(!RectCovered(&layout, 1920, 1000, SPRITE, SPRITE));
    assert(RectCovered(&layout, 1800, 1000, SPRITE, SPRITE));

    /* outside everything, and invalid sizes */
    assert(!RectCovered(&layout, 5000, 0, SPRITE, SPRITE));
    assert(!RectCovered(&layout, -1, 0, SPRITE, SPRITE));
    assert(!RectCovered(&layout, 0, 0, -1, SPRITE));

    /* a cat restricted to one monitor may not use the other one */
    layout.restrict_monitor = 1;
    assert(!RectCovered(&layout, 1900, 0, SPRITE, SPRITE));
    assert(RectCovered(&layout, 1920, 0, SPRITE, SPRITE));

    /* a gap between monitors */
    gap.monitors[0] = (MonitorRect){ 0, 0, 800, 600 };
    gap.monitors[1] = (MonitorRect){ 900, 0, 800, 600 };
    assert(RectCovered(&gap, 768, 0, SPRITE, SPRITE));
    assert(!RectCovered(&gap, 790, 0, SPRITE, SPRITE));
    assert(!RectCovered(&gap, 850, 0, SPRITE, SPRITE));
    assert(RectCovered(&gap, 900, 0, SPRITE, SPRITE));

    /* two monitors showing the same area must not count twice */
    mirror.monitors[0] = (MonitorRect){ 0, 0, 800, 600 };
    mirror.monitors[1] = (MonitorRect){ 0, 0, 800, 600 };
    assert(RectCovered(&mirror, 100, 100, SPRITE, SPRITE));
    assert(!RectCovered(&mirror, 790, 0, SPRITE, SPRITE));

    /* no monitors at all */
    {
        Layout empty = { .restrict_monitor = -1 };

        assert(!RectCovered(&empty, 0, 0, SPRITE, SPRITE));
    }
}

static void
TestPathClear(void)
{
    Layout layout = TwoMonitors();
    Layout gap = { .count = 2, .restrict_monitor = -1 };

    /* inside one monitor, and between two touching monitors */
    assert(PathClear(&layout, 0, 0, 1888, 1048, SPRITE, SPRITE));
    assert(PathClear(&layout, 100, 100, 2500, 100, SPRITE, SPRITE));
    assert(PathClear(&layout, 100, 1040, 2500, 100, SPRITE, SPRITE));

    /* a way that runs over the strip beside the lower monitor */
    assert(!PathClear(&layout, 100, 1040, 2500, 990, SPRITE, SPRITE));

    /* a way that stays where it is */
    assert(PathClear(&layout, 50, 50, 50, 50, SPRITE, SPRITE));

    /* across a gap */
    gap.monitors[0] = (MonitorRect){ 0, 0, 800, 600 };
    gap.monitors[1] = (MonitorRect){ 900, 0, 800, 600 };
    assert(PathClear(&gap, 0, 0, 768, 568, SPRITE, SPRITE));
    assert(!PathClear(&gap, 100, 100, 1000, 100, SPRITE, SPRITE));
    assert(!PathClear(&gap, 1000, 100, 100, 100, SPRITE, SPRITE));
}

int
main(void)
{
    TestEmptyLayout();
    TestSingleMonitor();
    TestConfinedMonitor();
    TestMonitorRect();
    TestRectOnMonitor();
    TestRestrictMonitor();
    TestFindMonitorFor();
    TestMonitorBounds();
    TestRectCovered();
    TestPathClear();

    printf("geometry tests passed\n");

    return 0;
}
