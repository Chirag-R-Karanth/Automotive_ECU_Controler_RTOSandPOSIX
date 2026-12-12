#include "trace.h"
#include <unistd.h>

static void gauge(const char *name, int value, int scale, const char *unit)
{
    int count = (int)(30.0 * value / scale);
    printf("  %-9s [", name);
    for (int i = 0; i < 30; ++i) putchar(i < count ? '#' : '.');
    printf("] %5d %-4s\n", value, unit);
}

int main(void)
{
    int terminal = isatty(STDOUT_FILENO);
    int misses = 0, rows = 0, changes = 0;
    double peak = 0;
    Sample s;
    char previous[20] = "";
    while (read_sample(&s)) {
        ++rows;
        misses += s.miss;
        if (s.response > peak) peak = s.response;
        int changed = strcmp(previous, s.mode);
        if (changed && rows > 1) ++changes;
        strcpy(previous, s.mode);
        if (terminal) {
            if (rows == 1) printf("\033[2J");
            printf("\033[H\033[J");
        }
        printf("  ECU MONITOR    %5.2f s    %s    FAN %s\n", s.time / 1000.0,
               s.mode, s.fan ? "ON" : "OFF");
        puts("  -------------------------------------------------------");
        gauge("Engine", s.rpm, 6500, "rpm");
        gauge("Pedal", s.pedal, 100, "%");
        gauge("Torque", s.torque, 100, "%");
        if (s.valid) gauge("Coolant", s.temp, 150, "C");
        else puts("  Coolant   [     SENSOR DISCONNECTED      ]");
        printf("  Response %6.2f ms    Peak %6.2f ms    Budget 20 ms\n",
               s.response, peak);
        printf("  Misses %d/%d    Mode changes %d\n", misses, rows, changes);
        if (fflush(stdout) || ferror(stdout)) return 1;
    }
    return rows ? 0 : 1;
}
