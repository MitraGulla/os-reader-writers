#define _POSIX_C_SOURCE 199309L
#include "common.h"

int num_r;
int num_w;
int kr;
int kw;
int cs;
int rem;

FILE *stats;

double currentTime(){
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return ts.tv_sec + ts.tv_nsec / 1e9;
}

void getstats(ThreadInfo *reader_info,ThreadInfo *writer_info,int num_r,int num_w,const char *algorithm){
    double readerSum = 0.0, writerSum = 0.0;
    double readerWorst = 0.0, writerWorst = 0.0;

    for(int i = 0; i < num_r; i++){
        readerSum += reader_info[i].waiting;

        if(reader_info[i].waiting > readerWorst)
            readerWorst = reader_info[i].waiting;
    }

    for(int i = 0; i < num_w; i++){
        writerSum += writer_info[i].waiting;

        if(writer_info[i].waiting > writerWorst)
            writerWorst = writer_info[i].waiting;
    }

    double readerAvg = readerSum / num_r;
    double writerAvg = writerSum / num_w;

    double overallAvg =(readerSum + writerSum)/(num_r + num_w);

    double overallWorst =(readerWorst > writerWorst)?readerWorst : writerWorst;

    fprintf(stats,"\n========== %s ==========\n",algorithm);

    fprintf(stats,"\n=========================================\n");
    fprintf(stats,"            PERFORMANCE RESULTS\n");
    fprintf(stats,"=========================================\n");

    fprintf(stats,"\nReaders\n");
    fprintf(stats,"Average Waiting Time : %.6f seconds\n", readerAvg);
    fprintf(stats,"Worst Waiting Time   : %.6f seconds\n", readerWorst);

    fprintf(stats,"\nWriters\n");
    fprintf(stats,"Average Waiting Time : %.6f seconds\n", writerAvg);
    fprintf(stats,"Worst Waiting Time   : %.6f seconds\n", writerWorst);

    fprintf(stats,"\nOverall\n");
    fprintf(stats,"Average Waiting Time : %.6f seconds\n", overallAvg);
    fprintf(stats,"Worst Waiting Time   : %.6f seconds\n", overallWorst);

    fprintf(stats,"=========================================\n");
}

const char *getOrdinal(int n){
    static char suffix[16];

    if (n % 100 >= 11 && n % 100 <= 13){
        sprintf(suffix, "%dth", n);
    }
    else{
        switch (n % 10){
        case 1:
            sprintf(suffix, "%dst", n);
            break;
        case 2:
            sprintf(suffix, "%dnd", n);
            break;
        case 3:
            sprintf(suffix, "%drd", n);
            break;
        default:
            sprintf(suffix, "%dth", n);
        }
    }

    return suffix;
}

void sleep_time(int us){
    struct timespec ts;

    ts.tv_sec = us / 1000000;
    ts.tv_nsec = (us % 1000000) * 1000;

    nanosleep(&ts, NULL);
}


double exponential_delay(double mean){
    double u;

    do{
        u = (double)rand() / RAND_MAX;
    }while(u == 0.0);

    return -mean * log(u);
}


int main(){

    FILE *input = fopen("inp-params.txt", "r");

    if (input==NULL){
        perror("Error opening input file");
        return 1;
    }

    if (fscanf(input, "%d %d %d %d %d %d",&num_r,&num_w,&kr,&kw,&cs,&rem) != 6){
        printf("Invalid input file format\n");
        fclose(input);
        return 1;
    }

    fclose(input);

    stats=fopen("stats.txt","w");
    if (stats==NULL){
        perror("Error opening stats file");
        return 1;
    }


    // Writer preference
    srand(time(NULL));
    run_writer_pref();

    // Fair reader writer
    run_fair();

    fclose(stats);
}
