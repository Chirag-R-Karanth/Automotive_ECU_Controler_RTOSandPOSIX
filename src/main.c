#define _POSIX_C_SOURCE 200809L
#include "ecu.h"
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MS 1000000LL
#define SECOND 1000000000LL
enum { PERIOD = 20, STEPS = 250 };
typedef enum { DRIVE, HEAT, FAULT, DELAY, DEMO } Scenario;

typedef struct {
    Inputs input;
    int rpm;
    Controller output;
    int64_t response;
} Record;

typedef struct {
    sem_t sample, command;
    Scenario scenario;
    bool live;
    int64_t start;
    Record trace[STEPS];
} Simulation;

static void check(int error)
{
    if (error) {
        fprintf(stderr, "%s\n", strerror(error));
        exit(EXIT_FAILURE);
    }
}

static int64_t now(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts)) check(errno);
    return ts.tv_sec * SECOND + ts.tv_nsec;
}

static void sleep_until(int64_t ns)
{
    struct timespec ts = { ns / SECOND, ns % SECOND };
    int rc;
    do {
        rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL);
    } while (rc == EINTR);
    check(rc);
}

static void take(sem_t *s)
{
    while (sem_wait(s))
        if (errno != EINTR) check(errno);
}

static void give(sem_t *s)
{
    if (sem_post(s)) check(errno);
}

static int64_t release(const Simulation *sim, int i)
{
    return sim->start + i * PERIOD * MS;
}

static void emit(const Record *r, int i)
{
    const char *names[] = {"NORMAL", "HOT", "SENSOR_FAULT"};
    Controller c = r->output;
    double ms = (double)r->response / MS;
    bool late = r->response > PERIOD * MS;
        printf("%d,%d,%d,%d,%d,%s,%d,%d,%.3f,%d\n", i * PERIOD,
               r->input.pedal_pct, r->rpm, r->input.coolant_c,
               r->input.sensor_valid, names[c.mode], c.torque_pct, c.fan, ms, late);
}

static void *engine(void *arg)
{
    Simulation *sim = arg;
    double rpm = 800, temp = 90;
    Scenario mode = sim->scenario;
    for (int i = 0; i < STEPS; ++i) {
        sleep_until(release(sim, i));
        Record *r = &sim->trace[i];
        bool disconnected = (mode == DEMO || mode == FAULT) && i >= 150 && i < 175;
        int pedal = i < 40 ? 30 : i < 200 ? 85 : 10;
        r->input = (Inputs){pedal, (int)temp, !disconnected};
        r->rpm = (int)rpm;
        give(&sim->sample);
        take(&sim->command);
        if (sim->live) emit(r, i);

        // Accelerated toy plant. Each command affects the next sample.
        rpm += (800 + 55 * r->output.torque_pct - rpm) * 0.09;
        temp += 0.003 * r->output.torque_pct - 0.015 * (temp - 85);
        if (r->output.fan) temp -= 0.4;
        if ((mode == DEMO || mode == HEAT) && i >= 50 && i < 85)
            temp += 1.2;
    }
    return NULL;
}

static void *control(void *arg)
{
    Simulation *sim = arg;
    Controller ecu = {0};
    for (int i = 0; i < STEPS; ++i) {
        take(&sim->sample);
        Record *r = &sim->trace[i];
        if ((sim->scenario == DEMO || sim->scenario == DELAY) && i == 210)
            sleep_until(now() + 35 * MS);
        ecu_step(&ecu, r->input);
        r->output = ecu;
        r->response = now() - release(sim, i);
        give(&sim->command);
    }
    return NULL;
}

static int report(const Simulation *sim)
{
    const char *names[] = {"NORMAL", "HOT", "SENSOR_FAULT"};
    int missed = 0;
    double worst = 0;
    for (int i = 0; i < STEPS; ++i) {
        const Record *r = &sim->trace[i];
        Controller c = r->output;
        double ms = (double)r->response / MS;
        bool late = r->response > PERIOD * MS;
        missed += late;
        if (ms > worst) worst = ms;
        if (!i || c.mode != sim->trace[i-1].output.mode)
            fprintf(stderr, "%4d ms  %s\n", i * PERIOD, names[c.mode]);
        if (!sim->live) emit(r, i);
    }
    fprintf(stderr, "Peak response %.3f ms | missed %d/%d deadlines\n",
            worst, missed, STEPS);
    return fflush(stdout) || ferror(stdout) ? EXIT_FAILURE : EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    const char *names[] = {"drive", "heat", "fault", "delay", "demo"};
    Simulation sim = {.scenario = DEMO};
    if (argc > 1) {
        int i = 0;
        while (i <= DEMO && strcmp(argv[1], names[i])) ++i;
        if (argc > 2 || i > DEMO) {
            fprintf(stderr, "Usage: %s [drive|heat|fault|delay|demo]\n", argv[0]);
            return EXIT_FAILURE;
        }
        sim.scenario = (Scenario)i;
    }
    if (sem_init(&sim.sample, 0, 0) || sem_init(&sim.command, 0, 0)) check(errno);
    sim.live = getenv("ECU_LIVE") != NULL;
    if (sim.live) setvbuf(stdout, NULL, _IOLBF, 0);
    puts("time_ms,pedal_pct,rpm,coolant_c,valid,mode,torque_pct,fan,response_ms,miss");
    pthread_t plant, worker;
    sim.start = now() + 50 * MS;
    check(pthread_create(&worker, NULL, control, &sim));
    check(pthread_create(&plant, NULL, engine, &sim));
    check(pthread_join(plant, NULL));
    check(pthread_join(worker, NULL));
    if (sem_destroy(&sim.sample) || sem_destroy(&sim.command)) check(errno);
    return report(&sim);
}
