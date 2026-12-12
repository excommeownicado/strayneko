#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "autostart.h"

static void
TestPath(void)
{
    char buffer[256];
    char tiny[10];
    int ok;

    ok = AutostartPath(buffer, sizeof(buffer), "/cfg", "/home/u");
    assert(ok);
    assert(strcmp(buffer, "/cfg/autostart/strayneko.desktop") == 0);

    ok = AutostartPath(buffer, sizeof(buffer), NULL, "/home/u");
    assert(ok);
    assert(strcmp(buffer, "/home/u/.config/autostart/strayneko.desktop") == 0);

    /* an empty XDG_CONFIG_HOME counts as unset */
    ok = AutostartPath(buffer, sizeof(buffer), "", "/home/u");
    assert(ok);
    assert(strcmp(buffer, "/home/u/.config/autostart/strayneko.desktop") == 0);

    ok = AutostartPath(buffer, sizeof(buffer), NULL, NULL);
    assert(!ok);
    ok = AutostartPath(buffer, sizeof(buffer), "", "");
    assert(!ok);

    /* a buffer that is too small is refused, not truncated */
    ok = AutostartPath(tiny, sizeof(tiny), "/cfg", "/home/u");
    assert(!ok);
}

static void
TestEntry(void)
{
    const char *header = "[Desktop Entry]\n";
    char buffer[512];
    char tiny[20];
    int ok;

    ok = AutostartEntry(buffer, sizeof(buffer), "/usr/bin/strayneko");
    assert(ok);
    assert(strncmp(buffer, header, strlen(header)) == 0);
    assert(strstr(buffer, "\nType=Application\n") != NULL);
    assert(strstr(buffer, "\nExec=/usr/bin/strayneko\n") != NULL);
    assert(strstr(buffer, "\nTerminal=false\n") != NULL);
    assert(strstr(buffer, "\nX-GNOME-Autostart-enabled=true\n") != NULL);

    /* spaces and non-ASCII characters are legal, but the path is quoted */
    ok = AutostartEntry(buffer, sizeof(buffer), "/home/my user/bin/strayneko");
    assert(ok);
    assert(strstr(buffer, "\nExec=\"/home/my user/bin/strayneko\"\n") != NULL);

    ok = AutostartEntry(buffer, sizeof(buffer),
                        "/home/\xd0\xb8\xd0\xb2\xd0\xb0\xd0\xbd/bin/strayneko");
    assert(ok);
    assert(strstr(buffer, "\nExec=\"/home/") != NULL);

    /* the path must be absolute */
    ok = AutostartEntry(buffer, sizeof(buffer), "strayneko");
    assert(!ok);
    ok = AutostartEntry(buffer, sizeof(buffer), "");
    assert(!ok);
    ok = AutostartEntry(buffer, sizeof(buffer), NULL);
    assert(!ok);

    /* a buffer that is too small is refused, not truncated */
    ok = AutostartEntry(tiny, sizeof(tiny), "/usr/bin/strayneko");
    assert(!ok);
}

static void
TestUnsafePaths(void)
{
    static const char *const unsafe[] = {
        "/opt/\"x\"/strayneko",
        "/opt/$HOME/strayneko",
        "/opt/`x`/strayneko",
        "/opt/a\\b/strayneko",
        "/opt/100%/strayneko",
        "/opt/a\nb/strayneko"
    };
    char buffer[512];

    for (size_t i = 0; i < sizeof(unsafe) / sizeof(unsafe[0]); i++) {
        int ok = AutostartEntry(buffer, sizeof(buffer), unsafe[i]);

        assert(!ok);
    }
}

int
main(void)
{
    TestPath();
    TestEntry();
    TestUnsafePaths();

    printf("autostart tests passed\n");

    return 0;
}
