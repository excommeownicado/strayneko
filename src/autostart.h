#ifndef STRAYNEKO_AUTOSTART_H
#define STRAYNEKO_AUTOSTART_H

#include <stddef.h>

/* XDG autostart entry. This module is pure logic: it only builds text
 and paths and never touches the* file system. */

#define AUTOSTART_FILE_NAME "strayneko.desktop"

/* Where the entry lives: $XDG_CONFIG_HOME/autostart/ or, if that is not
 s et, ~/.config/autostart/. conf*ig_home and home may be NULL or empty.
 Returns 1 on success, 0 if there is no usable directory or the buffer
 is too small. */
int AutostartPath(
    char *buffer,
    size_t size,
    const char *config_home,
    const char *home
);

/* Text of the entry that starts the program at program_path (which must
 b e absolute). Returns 1 on succ*ess, 0 if the path cannot be written
 safely into an Exec line or the buffer is too small. */
int AutostartEntry(
    char *buffer,
    size_t size,
    const char *program_path
);

#endif /* STRAYNEKO_AUTOSTART_H */
