#ifndef TRACE_H
#define TRACE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int time, pedal, rpm, temp, valid;
    char mode[20];
    int torque, fan;
    double response;
    int miss;
} Sample;

static int read_sample(Sample *s)
{
    char line[256];
    while (fgets(line, sizeof line, stdin)) {
        if (!strncmp(line, "time_ms,", 8)) continue;
        if (sscanf(line, "%d,%d,%d,%d,%d,%19[^,],%d,%d,%lf,%d",
                   &s->time, &s->pedal, &s->rpm, &s->temp, &s->valid,
                   s->mode, &s->torque, &s->fan, &s->response, &s->miss) == 10)
            return 1;
        fprintf(stderr, "Invalid ECU CSV row\n");
        exit(1);
    }
    if (ferror(stdin)) exit(1);
    return 0;
}
#endif
