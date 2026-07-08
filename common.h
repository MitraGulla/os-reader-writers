#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>

typedef struct{
    int id;
    double arrival;
    double entry;
    double exit;
    double waiting;
} ThreadInfo;

extern int num_r;
extern int num_w;
extern int kr;
extern int kw;
extern int cs;
extern int rem;


extern FILE *stats;


double currentTime();

void sleep_time(int us);

double exponential_delay(double mean);

void getstats(ThreadInfo *reader_info,ThreadInfo *writer_info,int NUM_READERS,int NUM_WRITERS,const char *algorithm);

int run_writer_pref(void);
int run_fair(void);

const char *getOrdinal(int n);

#endif