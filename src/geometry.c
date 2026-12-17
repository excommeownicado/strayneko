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

/* The most cut lines on one axis: the rectangle's two edges and the two
 * edges of every monitor. */
#define CUTS_MAX (2 + 2 * LAYOUT_MAX_MONITORS)

static int
PointOnAnyMonitor(const Layout *layout, int64_t x, int64_t y)
{
    for (int i = 0; i < layout->count; i++) {
        MonitorRect rect = layout->monitors[i];

        if (x >= rect.x && y >= rect.y &&
            x < (int64_t)rect.x + rect.width &&
            y < (int64_t)rect.y + rect.height) {
            return 1;
        }
    }

    return 0;
}

/* Remembers a cut line if it lies strictly between low and high. */
static void
AddCut(int64_t *cuts, int *count, int64_t value, int64_t low, int64_t high)
{
    if (value > low && value < high) {
        cuts[(*count)++] = value;
    }
}

static void
SortCuts(int64_t *cuts, int count)
{
    for (int i = 1; i < count; i++) {
        int64_t value = cuts[i];
        int j = i - 1;

        while (j >= 0 && cuts[j] > value) {
            cuts[j + 1] = cuts[j];
            j--;
        }
        cuts[j + 1] = value;
    }
}

int
RectCovered(const Layout *layout, int x, int y, int width, int height)
{
    int64_t xs[CUTS_MAX];
    int64_t ys[CUTS_MAX];
    int x_count = 1;
    int y_count = 1;

    if (width <= 0 || height <= 0 || ConfinedMonitor(layout) >= 0) {
        return RectOnMonitor(layout, x, y, width, height);
    }

    /* Cut the rectangle along the edges of every monitor. Each piece is
     * then either completely on a monitor or completely off it, so one
     * point of the piece is enough to tell. */
    xs[0] = x;
    ys[0] = y;

    for (int i = 0; i < layout->count; i++) {
        MonitorRect rect = layout->monitors[i];

        AddCut(xs, &x_count, rect.x, x, (int64_t)x + width);
        AddCut(xs, &x_count, (int64_t)rect.x + rect.width, x,
               (int64_t)x + width);
        AddCut(ys, &y_count, rect.y, y, (int64_t)y + height);
        AddCut(ys, &y_count, (int64_t)rect.y + rect.height, y,
               (int64_t)y + height);
    }

    SortCuts(xs, x_count);
    SortCuts(ys, y_count);
    xs[x_count++] = (int64_t)x + width;
    ys[y_count++] = (int64_t)y + height;

    for (int i = 0; i + 1 < x_count; i++) {
        for (int j = 0; j + 1 < y_count; j++) {
            if (xs[i] == xs[i + 1] || ys[j] == ys[j + 1]) {
                continue;
            }

            if (!PointOnAnyMonitor(layout, xs[i], ys[j])) {
                return 0;
            }
        }
    }

    return 1;
}

int
PathClear(const Layout *layout, int x0, int y0, int x1, int y1,
          int width, int height)
{
    int64_t dx = (int64_t)x1 - x0;
    int64_t dy = (int64_t)y1 - y0;
    int64_t length = dx < 0 ? -dx : dx;
    int64_t steps;
    int step = (width < height ? width : height) / 4;

    if ((dy < 0 ? -dy : dy) > length) {
        length = dy < 0 ? -dy : dy;
    }

    if (step < 1) {
        step = 1;
    }

    steps = (length + step - 1) / step;
    if (steps < 1) {
        steps = 1;
    }

    for (int64_t i = 0; i <= steps; i++) {
        int x = (int)(x0 + dx * i / steps);
        int y = (int)(y0 + dy * i / steps);

        if (!RectCovered(layout, x, y, width, height)) {
            return 0;
        }
    }

    return 1;
}
