#include <stdio.h>
#include <stdlib.h>

static void log_line(const char *line)
{
    const char *path = getenv("BABET_FAKE_GTK_LOG");
    if (!path || !*path) return;
    FILE *stream = fopen(path, "a");
    if (!stream) return;
    fputs(line, stream); fputc('\n', stream); fclose(stream);
}

void gtk_disable_setlocale(void) { log_line("disable_setlocale"); }
int gtk_init_check(void)
{
    /* GTK 4.18 can report itself initialized on retry without a display. */
    static int attempted;
    log_line("init_check");
    if (attempted) return 1;
    attempted = 1;
    return 0;
}
#define BABET_FAKE_GTK_NO_DISPLAY
#include "fake_gtk4_surface.inc"
