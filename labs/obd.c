#include "trace.h"

// Emit application payloads. Each input row represents a new scan.
int main(int argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1], "010C") && strcmp(argv[1], "0105") &&
                      strcmp(argv[1], "0149") && strcmp(argv[1], "03"))) {
        fprintf(stderr, "Usage: obd 010C|0105|0149|03 < run.csv\n");
        return 1;
    }
    Sample s;
    int hot = 0, fault = 0;
    while (read_sample(&s)) {
        hot |= !strcmp(s.mode, "HOT");
        fault |= !s.valid || s.temp < -40 || s.temp > 150;
        printf("%d ", s.time);
        if (!strcmp(argv[1], "010C")) {
            unsigned rpm = (unsigned)s.rpm * 4;
            printf("41 0C %02X %02X\n", rpm >> 8, rpm & 255);
        } else if (!strcmp(argv[1], "0105")) {
            if (!s.valid || s.temp < -40 || s.temp > 150) puts("NO DATA");
            else printf("41 05 %02X\n", s.temp + 40);
        } else if (!strcmp(argv[1], "0149")) {
            printf("41 49 %02X\n", (s.pedal * 255 + 50) / 100);
        } else {
            printf("43 %02X", hot + fault);
            if (hot) printf(" 02 17");
            if (fault) printf(" 01 15");
            puts("");
        }
    }
}
