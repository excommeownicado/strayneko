#include <assert.h>
#include <stdio.h>

#include "strayneko.h"

/* geometry.c reads these globals. They are defined here so the test
 *  needs neither an X server nor the rest of the program. */
XRRMonitorInfo *Monitors = NULL;
int MonitorCount = 0;
ConfigData Config = { .restrict_monitor = -1 };
unsigned int WindowWidth = 0;
unsigned int WindowHeight = 0;

static XRRMonitorInfo TestMonitors[2];

static void
UseNoMonitors(void)
{
    Monitors = NULL;
    MonitorCount = 0;
    WindowWidth = 800;
    WindowHeight = 600;
    Config.restrict_monitor = -1;
}

/* Two monitors side by side: 1920x1080 and 1280x1024 starting at x=1920. */
static void
UseTwoMonitors(void)
{
    TestMonitors[0].x = 0;
    TestMonitors[0].y = 0;
    TestMonitors[0].width = 1920;
    TestMonitors[0].height = 1080;

    TestMonitors[1].x = 1920;
    TestMonitors[1].y = 0;
    TestMonitors[1].width = 1280;
    TestMonitors[1].height = 1024;

    Monitors = TestMonitors;
    MonitorCount = 2;
    Config.restrict_monitor = -1;
}

static void
TestNoMonitors(void)
{
    UseNoMonitors();

    assert(GetMonitorRect(0).width == 0);

    assert(RectOnMonitor(0, 0, BITMAP_WIDTH, BITMAP_HEIGHT));
    assert(RectOnMonitor(768, 568, BITMAP_WIDTH, BITMAP_HEIGHT));
    assert(!RectOnMonitor(769, 0, BITMAP_WIDTH, BITMAP_HEIGHT));
    assert(!RectOnMonitor(0, 569, BITMAP_WIDTH, BITMAP_HEIGHT));
    assert(!RectOnMonitor(-1, 0, BITMAP_WIDTH, BITMAP_HEIGHT));
}

static void
TestMonitorRect(void)
{
    UseTwoMonitors();

    assert(GetMonitorRect(1).x == 1920);
    assert(GetMonitorRect(1).width == 1280);
    assert(GetMonitorRect(-1).width == 0);
    assert(GetMonitorRect(2).width == 0);
}

static void
TestRectOnMonitor(void)
{
    UseTwoMonitors();

    assert(RectOnMonitor(0, 0, BITMAP_WIDTH, BITMAP_HEIGHT));
    assert(RectOnMonitor(1920, 0, BITMAP_WIDTH, BITMAP_HEIGHT));

    /* touching the bottom-right corner of the first monitor */
    assert(RectOnMonitor(1888, 1048, BITMAP_WIDTH, BITMAP_HEIGHT));
    assert(!RectOnMonitor(1889, 1048, BITMAP_WIDTH, BITMAP_HEIGHT));

    /* a rectangle straddling two monitors is not on either of them */
    assert(!RectOnMonitor(1900, 0, BITMAP_WIDTH, BITMAP_HEIGHT));

    /* invalid sizes */
    assert(!RectOnMonitor(0, 0, -1, BITMAP_HEIGHT));
    assert(!RectOnMonitor(0, 0, BITMAP_WIDTH, -1));
}

static void
TestRestrictMonitor(void)
{
    UseTwoMonitors();
    Config.restrict_monitor = 1;

    assert(!RectOnMonitor(0, 0, BITMAP_WIDTH, BITMAP_HEIGHT));
    assert(RectOnMonitor(1920, 0, BITMAP_WIDTH, BITMAP_HEIGHT));

    Config.restrict_monitor = -1;
}

static void
TestFindMonitorFor(void)
{
    UseTwoMonitors();

    assert(FindMonitorFor(10, 10) == 0);
    assert(FindMonitorFor(1919, 0) == 0);
    assert(FindMonitorFor(1920, 0) == 1);
    assert(FindMonitorFor(5000, 0) == -1);
    assert(FindMonitorFor(0, 1080) == -1);
}

static void
TestMonitorBounds(void)
{
    MonitorBounds bounds;

    UseTwoMonitors();

    bounds = GetMonitorBounds(0);
    assert(bounds.min_x == 0);
    assert(bounds.min_y == 0);
    assert(bounds.max_x == 1920 - BITMAP_WIDTH);
    assert(bounds.max_y == 1080 - BITMAP_HEIGHT);

    bounds = GetMonitorBounds(1);
    assert(bounds.min_x == 1920);
    assert(bounds.max_x == 1920 + 1280 - BITMAP_WIDTH);
    assert(bounds.max_y == 1024 - BITMAP_HEIGHT);

    /* a monitor smaller than the sprite must not give max < min */
    TestMonitors[0].width = 16;
    TestMonitors[0].height = 16;
    bounds = GetMonitorBounds(0);
    assert(bounds.max_x == bounds.min_x);
    assert(bounds.max_y == bounds.min_y);

    /* invalid monitor index */
    bounds = GetMonitorBounds(5);
    assert(bounds.max_x == 0 && bounds.max_y == 0);
}

int
main(void)
{
    TestNoMonitors();
    TestMonitorRect();
    TestRectOnMonitor();
    TestRestrictMonitor();
    TestFindMonitorFor();
    TestMonitorBounds();

    printf("geometry tests passed\n");

    return 0;
}
