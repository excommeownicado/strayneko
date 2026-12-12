#ifndef STRAYNEKO_GEOMETRY_H
#define STRAYNEKO_GEOMETRY_H

/* More monitors than this are ignored. */
#define LAYOUT_MAX_MONITORS 16

typedef struct {
    int x;
    int y;
    int width;
    int height;
} MonitorRect;

typedef struct {
    int min_x;
    int min_y;
    int max_x;
    int max_y;
} MonitorBounds;

/* Plain description of the screen: no X11 types, no global state.
   restrict_monitor is -1 when the cat may use any monitor. */
typedef struct {
    MonitorRect monitors[LAYOUT_MAX_MONITORS];
    int count;
    int restrict_monitor;
} Layout;

MonitorRect GetMonitorRect(const Layout *layout, int monitor);

/* Index of the only monitor the cat may use, or -1 if it may roam freely
   (several monitors and no restriction). */
int ConfinedMonitor(const Layout *layout);

/* Range of top-left positions at which a sprite of the given size fits
   completely on the monitor. */
MonitorBounds GetMonitorBounds(
    const Layout *layout,
    int monitor,
    int sprite_width,
    int sprite_height
);

int RectOnMonitor(
    const Layout *layout,
    int x,
    int y,
    int width,
    int height
);

int FindMonitorFor(const Layout *layout, int x, int y);

#endif /* STRAYNEKO_GEOMETRY_H */
