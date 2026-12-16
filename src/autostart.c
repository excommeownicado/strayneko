#include "autostart.h"

#include <stdio.h>

int
AutostartPath(char *buffer, size_t size,
              const char *config_home, const char *home)
{
    int length;

    if (config_home != NULL && config_home[0] != '\0') {
        length = snprintf(buffer, size, "%s/autostart/%s",
                          config_home, AUTOSTART_FILE_NAME);
    } else if (home != NULL && home[0] != '\0') {
        length = snprintf(buffer, size, "%s/.config/autostart/%s",
                          home, AUTOSTART_FILE_NAME);
    } else {
        return 0;
    }

    return length >= 0 && (size_t)length < size;
}

/* Characters that can stay in an Exec line as they are. */
static int
IsPlainPathChar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') ||
           c == '/' || c == '_' || c == '.' || c == '-' || c == '+';
}

/* Characters that would need several levels of escaping in a desktop
 *  entry. Such paths are refused instead of risking a broken entry. */
static int
IsForbiddenPathChar(char c)
{
    return c == '"' || c == '`' || c == '$' || c == '\\' || c == '%' ||
           (unsigned char)c < 0x20 || (unsigned char)c == 0x7f;
}

int
AutostartEntry(char *buffer, size_t size, const char *program_path)
{
    int quote = 0;
    int length;

    if (program_path == NULL || program_path[0] != '/') {
        return 0;
    }

    for (const char *p = program_path; *p != '\0'; p++) {
        if (IsForbiddenPathChar(*p)) {
            return 0;
        }
        if (!IsPlainPathChar(*p)) {
            quote = 1;
        }
    }

    length = snprintf(buffer, size,
                      "[Desktop Entry]\n"
                      "Type=Application\n"
                      "Name=strayneko\n"
                      "Comment=A cat that wanders around your screen\n"
                      "Exec=%s%s%s\n"
                      "Terminal=false\n"
                      "StartupNotify=false\n"
                      "X-GNOME-Autostart-enabled=true\n",
                      quote ? "\"" : "", program_path, quote ? "\"" : "");

    return length >= 0 && (size_t)length < size;
}
