#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static pthread_mutex_t lock;
static sem_t medium_ready, high_ready;
static double waited;

static void check(int rc)
{
    if (rc) {
        fprintf(stderr, "Scheduling lab: %s\n", strerror(rc));
        exit(1);
    }
}

static double ms(clockid_t clock)
{
    struct timespec t;
    if (clock_gettime(clock, &t)) check(errno);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

static void work(int duration)
{
    double end = ms(CLOCK_THREAD_CPUTIME_ID) + duration;
    while (ms(CLOCK_THREAD_CPUTIME_ID) < end) { /* bounded CPU load */ }
}

static void *run(void *arg)
{
    int role = *(int *)arg;
    if (role == 1) {
        check(pthread_mutex_lock(&lock));
        if (sem_post(&medium_ready)) check(errno);
        work(5);
        check(pthread_mutex_unlock(&lock));
    } else if (role == 2) {
        if (sem_wait(&medium_ready)) check(errno);
        if (sem_post(&high_ready)) check(errno);
        work(30);
    } else {
        if (sem_wait(&high_ready)) check(errno);
        double start = ms(CLOCK_MONOTONIC);
        check(pthread_mutex_lock(&lock));
        waited = ms(CLOCK_MONOTONIC) - start;
        check(pthread_mutex_unlock(&lock));
    }
    return NULL;
}

static void experiment(int protocol, int fifo)
{
    pthread_mutexattr_t attr;
    check(pthread_mutexattr_init(&attr));
    check(pthread_mutexattr_setprotocol(&attr, protocol));
    check(pthread_mutex_init(&lock, &attr));
    check(pthread_mutexattr_destroy(&attr));
    pthread_t threads[3];
    int roles[] = {3, 2, 1};
    pthread_attr_t a;
    check(pthread_attr_init(&a));
    if (fifo) {
        check(pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED));
        check(pthread_attr_setschedpolicy(&a, SCHED_FIFO));
    }
    for (int i = 0; i < 3; ++i) {
        struct sched_param p = {.sched_priority = roles[i]};
        if (fifo) check(pthread_attr_setschedparam(&a, &p));
        check(pthread_create(&threads[i], &a, run, &roles[i]));
    }
    for (int i = 0; i < 3; ++i) check(pthread_join(threads[i], NULL));
    printf("%s / %s wait %.3f ms\n", fifo ? "FIFO" : "default",
           protocol == PTHREAD_PRIO_NONE ? "normal" : "inherit", waited);
    check(pthread_attr_destroy(&a));
    check(pthread_mutex_destroy(&lock));
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fifo"))) return 2;
    cpu_set_t mask;
    int cpu = sched_getcpu();
    if (cpu < 0 || cpu >= CPU_SETSIZE) return 1;
    CPU_ZERO(&mask);
    CPU_SET(cpu, &mask);
    check(pthread_setaffinity_np(pthread_self(), sizeof mask, &mask));
    if (sem_init(&medium_ready, 0, 0) || sem_init(&high_ready, 0, 0)) check(errno);
    experiment(PTHREAD_PRIO_NONE, argc == 2);
    experiment(PTHREAD_PRIO_INHERIT, argc == 2);
    if (sem_destroy(&medium_ready) || sem_destroy(&high_ready)) check(errno);
}
