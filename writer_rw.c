#include "common.h"

static int read_count=0;
static int write_count=0;
static int shared=0;

static sem_t resource;
static sem_t reader_gate;     // Writer blocks the readers
static sem_t read_lock;
static sem_t write_lock;
static sem_t print_lock;

static double start_time;

FILE *logs_writer;

// Writer preference reader-writers

void *reader_wp(void *arg){
    ThreadInfo *info = (ThreadInfo *)arg;

    for(int var=0;var<kr;var++){

        info->arrival = currentTime();
        sem_wait(&print_lock);
        fprintf(logs_writer,"%s CS Request by Reader Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->arrival - start_time);
        sem_post(&print_lock);


        sem_wait(&reader_gate);

        sem_wait(&read_lock);
        read_count++;
        if(read_count==1){
            sem_wait(&resource);
        }
        sem_post(&read_lock);

        sem_post(&reader_gate);


        sem_wait(&print_lock);
        info->entry = currentTime();
        info->waiting+=info->entry - info->arrival;

        fprintf(logs_writer,"%s CS Entry by Reader Thread %d at %.6f (Value=%d)\n",getOrdinal(var + 1),info->id,info->entry - start_time,shared);
        sem_post(&print_lock);


        double delay_cs = exponential_delay(cs);
        sleep_time((int)(delay_cs * 1000));

        sem_wait(&print_lock);
        info->exit = currentTime();
        fprintf(logs_writer,"%s CS Exit by Reader Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->exit - start_time);
        sem_post(&print_lock);

        sem_wait(&read_lock);
        read_count--;
        if (read_count==0){
            sem_post(&resource);
        }
        sem_post(&read_lock);

        double delay_rem = exponential_delay(rem);
        sleep_time((int)(delay_rem * 1000));
    }
    info->waiting/=kr;
}
// w,r,w,r,w

void *writer_wp(void *arg){

    ThreadInfo *info = (ThreadInfo *)arg;
    for(int var=0;var<kw;var++){

        info->arrival = currentTime();

        sem_wait(&print_lock);
        fprintf(logs_writer,"%s CS Request by Writer Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->arrival - start_time);
        sem_post(&print_lock);

        sem_wait(&write_lock);

        write_count++;
        if(write_count==1){
            sem_wait(&reader_gate);
        }

        sem_post(&write_lock);

        sem_wait(&resource);

        sem_wait(&print_lock);
        info->entry=currentTime();
        info->waiting+=info->entry - info->arrival;

        shared++;
        fprintf(logs_writer,"%s CS Entry by Writer Thread %d at %.6f (Value=%d)\n",getOrdinal(var + 1),info->id,info->entry - start_time,shared);
        sem_post(&print_lock);

        double delay_cs = exponential_delay(cs);
        sleep_time((int)(delay_cs * 1000));


        sem_wait(&print_lock);
        info->exit = currentTime();
        fprintf(logs_writer,"%s CS Exit by Writer Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->exit - start_time);
        sem_post(&print_lock);

        sem_post(&resource);

        sem_wait(&write_lock);

        write_count--;
        if(write_count==0){
            sem_post(&reader_gate);
        }

        sem_post(&write_lock);

        double delay_rem = exponential_delay(rem);
        sleep_time((int)(delay_rem * 1000));
    }
    info->waiting/=kw;
}


int run_writer_pref(){
    read_count=0;
    write_count=0;
    shared=0;

    sem_init(&resource,0,1);
    sem_init(&read_lock,0,1);
    sem_init(&write_lock,0,1);
    sem_init(&reader_gate,0,1);
    sem_init(&print_lock,0,1);

    start_time=currentTime();
    logs_writer=fopen("log-writer.txt","w");
    if (!logs_writer){
        perror("Error opening output file");
        return 1;
    }

    ThreadInfo *reader_info=malloc(num_r*sizeof(ThreadInfo));
    ThreadInfo *writer_info=malloc(num_w*sizeof(ThreadInfo));

    pthread_t *readers=malloc(num_r*sizeof(pthread_t));
    pthread_t *writers=malloc(num_w*sizeof(pthread_t));


    for(int i=0;i<num_r;i++){
        reader_info[i].id=i;
        reader_info[i].waiting=0.0;
    }   

    for(int i=0;i<num_w;i++){
        writer_info[i].id=i;
        writer_info[i].waiting=0.0;
    }


    void *(*read)(void*)=reader_wp;
    void *(*write)(void*)=writer_wp;


    for(int i=0;i<num_w;i++){
        pthread_create(&writers[i],NULL,write,&writer_info[i]);
    }

    for(int i=0;i<num_r;i++){
        pthread_create(&readers[i],NULL,read,&reader_info[i]);
    }


    for(int i=0;i<num_r;i++){
        pthread_join(readers[i],NULL);
    }
    for(int i=0;i<num_w;i++){
        pthread_join(writers[i],NULL);
    }


    sem_destroy(&resource);
    sem_destroy(&reader_gate);
    sem_destroy(&read_lock);
    sem_destroy(&write_lock);
    sem_destroy(&print_lock);

    getstats(reader_info,writer_info,num_r,num_w,"Writer Preference");

    fclose(logs_writer);

    free(reader_info);
    free(writer_info);
    free(readers);
    free(writers);

    return 0;
}