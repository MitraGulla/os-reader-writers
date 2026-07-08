#include "common.h"

static int read_count=0;
static int write_count=0;
static int shared=0;

static sem_t resource;
static sem_t service_queue;
static sem_t read_lock;
static sem_t print_lock;

static double start_time;

FILE *logs_fair;

// Fair reader-writers

void *reader_fair(void *arg) {

    ThreadInfo *info = (ThreadInfo *)arg;
    for(int var=0;var<kr;var++){

        sem_wait(&print_lock);
        info->arrival = currentTime();
        fprintf(logs_fair,"%s time CS Request by Reader Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->arrival - start_time);
        sem_post(&print_lock);

        sem_wait(&service_queue);
        sem_wait(&read_lock);

        read_count++;
        if(read_count==1){
            sem_wait(&resource);
        }
        sem_post(&service_queue);
        sem_post(&read_lock);


        sem_wait(&print_lock);
        info->entry=currentTime();
        info->waiting+=info->entry - info->arrival;

        fprintf(logs_fair,"%s time CS Entry by Reader Thread %d at %.6f (Value=%d)\n",getOrdinal(var + 1),info->id,info->entry - start_time,shared);
        sem_post(&print_lock);

        double delay_cs = exponential_delay(cs);
        sleep_time((int)(delay_cs * 1000));


        sem_wait(&print_lock);
        info->exit=currentTime();

        fprintf(logs_fair,"%s time CS Exit by Reader Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->exit - start_time);
        sem_post(&print_lock);

        sem_wait(&read_lock);
        read_count--;
        if(read_count==0){
            sem_post(&resource);
        }
        sem_post(&read_lock);

        double delay_rem = exponential_delay(rem);
        sleep_time((int)(delay_rem * 1000));

    }
    info->waiting/=kr;
}

void *writer_fair(void *arg) {
    ThreadInfo *info = (ThreadInfo *)arg;
    for(int var=0;var<kw;var++){

        sem_wait(&print_lock);
        info->arrival=currentTime();

        fprintf(logs_fair,"%s time CS Request by Writer Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->arrival - start_time);
        sem_post(&print_lock);

        sem_wait(&service_queue);
        sem_wait(&resource);
        sem_post(&service_queue);


        sem_wait(&print_lock);
        info->entry=currentTime();
        info->waiting+=info->entry-info->arrival;
        shared++;
        
        fprintf(logs_fair,"%s time CS Entry by Writer Thread %d at %.6f (Value=%d)\n",getOrdinal(var + 1),info->id,info->entry - start_time,shared);
        sem_post(&print_lock);

        double delay_cs = exponential_delay(cs);
        sleep_time((int)(delay_cs * 1000));


        sem_wait(&print_lock);
        info->exit=currentTime();
        fprintf(logs_fair,"%s time CS Exit by Writer Thread %d at %.6f\n",getOrdinal(var + 1),info->id,info->exit - start_time);
        sem_post(&print_lock);

        sem_post(&resource);

        double delay_rem = exponential_delay(rem);
        sleep_time((int)(delay_rem * 1000));

    }
    info->waiting/=kw;
}



int run_fair(){
    read_count=0;
    write_count=0;
    shared=0;

    sem_init(&resource,0,1);
    sem_init(&read_lock,0,1);
    sem_init(&service_queue,0,1);
    sem_init(&print_lock,0,1);

    start_time=currentTime();
    logs_fair=fopen("log-fair.txt","w");
    if (!logs_fair){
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


    void *(*read)(void*)=reader_fair;
    void *(*write)(void*)=writer_fair;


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
    sem_destroy(&read_lock);
    sem_destroy(&service_queue);
    sem_destroy(&print_lock);

    getstats(reader_info,writer_info,num_r,num_w,"Fair Reader-Writer");

    fclose(logs_fair);

    free(reader_info);
    free(writer_info);
    free(readers);
    free(writers);

    return 0;
}