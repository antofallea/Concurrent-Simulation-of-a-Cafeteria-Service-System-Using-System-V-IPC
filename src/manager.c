
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <signal.h>
#include <semaphore.h>
#include <fcntl.h>
#include <time.h>
#include <sys/wait.h>
#include <errno.h>

#define SEM_TABLE "/mensa_table"
#define SEM_MUTEX "/mensa_mutex"

sim_state_t *state = NULL;
int shmid = -1;
int msq_ord = -1, msq_pay = -1;
sem_t *sem_table = NULL, *sem_mutex = NULL;
pid_t *children = NULL;
int child_count = 0;

void safe_unlink(const char *name) { sem_unlink(name); }

void write_csv(sim_state_t *s) {
    char fname[128];
    snprintf(fname,sizeof(fname),"sim_day_%02d.csv", s->day);
    FILE *f = fopen(fname,"w");
    if(!f) return;
    fprintf(f,"day,users_served,users_not_served,total_revenue,primi_served,secondi_served,coffee_served,primi_left,secondi_left,operators_active_today,pauses_today,avg_wait_primi,avg_wait_secondi,avg_wait_coffee\n");
    double avg_wp = s->total_primi_served? s->total_wait_time_primi / s->total_primi_served : 0.0;
    double avg_ws = s->total_secondi_served? s->total_wait_time_secondi / s->total_secondi_served : 0.0;
    double avg_wc = s->total_coffee_served? s->total_wait_time_coffee / s->total_coffee_served : 0.0;
    fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f\n",
        s->day, s->users_served, s->users_not_served, s->total_revenue,
        s->total_primi_served, s->total_secondi_served, s->total_coffee_served,
        s->total_primi_left, s->total_secondi_left, s->operators_active_today, s->pauses_today,
        avg_wp, avg_ws, avg_wc);
    fclose(f);
}

void cleanup_all() {
    if(state) shmdt(state);
    if(shmid>=0) shmctl(shmid, IPC_RMID, NULL);
    if(msq_ord>=0) msgctl(msq_ord, IPC_RMID, NULL);
    if(msq_pay>=0) msgctl(msq_pay, IPC_RMID, NULL);
    if(sem_table) { sem_close(sem_table); sem_unlink(SEM_TABLE); }
    if(sem_mutex) { sem_close(sem_mutex); sem_unlink(SEM_MUTEX); }
}

void sigint(int s) {
    if(state) state->terminate_flag = 1;
    cleanup_all();
    exit(0);
}

int read_conf(const char *fn) {
    FILE *f = fopen(fn,"r");
    if(!f) return -1;
    char line[256];
    while(fgets(line,sizeof(line),f)) {
        if(line[0]=='#' || strlen(line)<3) continue;
        char key[128], val[128];
        if(sscanf(line,"%127[^=]=%127s",key,val)==2) {
            if(strcmp(key,"SIM_DURATION_DAYS")==0) state->SIM_DURATION_DAYS = atoi(val);
            else if(strcmp(key,"MINUTES_PER_DAY")==0) state->MINUTES_PER_DAY = atoi(val);
            else if(strcmp(key,"N_NANO")==0) state->N_NANO = atol(val);
            else if(strcmp(key,"NOF_WORKERS")==0) state->NOF_WORKERS = atoi(val);
            else if(strcmp(key,"NOF_USERS")==0) state->NOF_USERS = atoi(val);
            else if(strcmp(key,"NOF_TABLE_SEATS")==0) state->NOF_TABLE_SEATS = atoi(val);
            else if(strcmp(key,"NOF_WK_SEATS_PRIMI")==0) state->NOF_WK_SEATS_PRIMI = atoi(val);
            else if(strcmp(key,"NOF_WK_SEATS_SECONDI")==0) state->NOF_WK_SEATS_SECONDI = atoi(val);
            else if(strcmp(key,"NOF_WK_SEATS_COFFEE")==0) state->NOF_WK_SEATS_COFFEE = atoi(val);
            else if(strcmp(key,"NOF_WK_SEATS_CASSA")==0) state->NOF_WK_SEATS_CASSA = atoi(val);
            else if(strcmp(key,"OVERLOAD_THRESHOLD")==0) state->OVERLOAD_THRESHOLD = atoi(val);
            else if(strcmp(key,"PRICE_PRIMI")==0) state->PRICE_PRIMI = atoi(val);
            else if(strcmp(key,"PRICE_SECONDI")==0) state->PRICE_SECONDI = atoi(val);
            else if(strcmp(key,"PRICE_COFFEE")==0) state->PRICE_COFFEE = atoi(val);
            else if(strcmp(key,"AVG_REFILL_PRIMI")==0) state->AVG_REFILL_PRIMI = atoi(val);
            else if(strcmp(key,"AVG_REFILL_SECONDI")==0) state->AVG_REFILL_SECONDI = atoi(val);
            else if(strcmp(key,"MAX_PORZIONI_PRIMI")==0) state->MAX_PORZIONI_PRIMI = atoi(val);
            else if(strcmp(key,"MAX_PORZIONI_SECONDI")==0) state->MAX_PORZIONI_SECONDI = atoi(val);
            else if(strcmp(key,"AVG_REFILL_TIME_SECONDS")==0) state->AVG_REFILL_TIME_SECONDS = atoi(val);
            else if(strcmp(key,"AVG_SRVC_PRIMI")==0) state->AVG_SRVC_PRIMI = atoi(val);
            else if(strcmp(key,"AVG_SRVC_MAIN_COURSE")==0) state->AVG_SRVC_MAIN_COURSE = atoi(val);
            else if(strcmp(key,"AVG_SRVC_COFFEE")==0) state->AVG_SRVC_COFFEE = atoi(val);
            else if(strcmp(key,"AVG_SRVC_CASSA")==0) state->AVG_SRVC_CASSA = atoi(val);
            else if(strcmp(key,"NOF_PAUSE")==0) state->NOF_PAUSE = atoi(val);
        }
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv) {
    signal(SIGINT, sigint);
    // create shm
    shmid = shmget(SHM_KEY, sizeof(sim_state_t), IPC_CREAT | 0666);
    if(shmid<0) { perror("shmget"); exit(1); }
    state = (sim_state_t*) shmat(shmid, NULL, 0);
    if(state==(void*)-1) { perror("shmat"); exit(1); }
    memset(state,0,sizeof(sim_state_t));
    // default config then read config file
    state->SIM_DURATION_DAYS = 1;
    state->MINUTES_PER_DAY = 120;
    state->N_NANO = 1000000;
    state->NOF_WORKERS = 4;
    state->NOF_USERS = 50;
    state->NOF_TABLE_SEATS = 12;
    state->AVG_REFILL_PRIMI = 40;
    state->AVG_REFILL_SECONDI = 40;
    state->MAX_PORZIONI_PRIMI = 200;
    state->MAX_PORZIONI_SECONDI = 200;
    state->AVG_REFILL_TIME_SECONDS = 600;
    state->AVG_SRVC_PRIMI = 5;
    state->AVG_SRVC_MAIN_COURSE = 6;
    state->AVG_SRVC_COFFEE = 2;
    state->AVG_SRVC_CASSA = 3;
    state->NOF_PAUSE = 2;
    // read config file if present
    read_conf("config/sim.conf");
    // initialize dynamic parts
    state->day = 1;
    state->portions_primi = state->AVG_REFILL_PRIMI;
    state->portions_secondi = state->AVG_REFILL_SECONDI;
    state->total_primi_left = 0;
    state->total_secondi_left = 0;
    state->terminate_flag = 0;
    state->stop_payments = 0;

    // create message queues
    msq_ord = msgget(ORD_KEY, IPC_CREAT | 0666);
    if(msq_ord<0) { perror("msgget ord"); cleanup_all(); exit(1); }
    msq_pay = msgget(PAY_KEY, IPC_CREAT | 0666);
    if(msq_pay<0) { perror("msgget pay"); cleanup_all(); exit(1); }

    // create semaphores
    sem_unlink(SEM_TABLE); sem_unlink(SEM_MUTEX);
    sem_table = sem_open(SEM_TABLE, O_CREAT, 0666, state->NOF_TABLE_SEATS);
    sem_mutex = sem_open(SEM_MUTEX, O_CREAT, 0666, 1);
    if(sem_table==SEM_FAILED || sem_mutex==SEM_FAILED) { perror("sem_open"); cleanup_all(); exit(1); }

    // spawn cashier
    children = calloc(1 + state->NOF_WORKERS + state->NOF_USERS + 5, sizeof(pid_t));
    int idx=0;
    pid_t p = fork();
    if(p==0) {
        execl("./cashier","cashier",NULL);
        perror("execl cashier"); exit(1);
    } else children[idx++]=p;

    // spawn operators
    for(int i=0;i<state->NOF_WORKERS;i++) {
        pid_t q = fork();
        if(q==0) {
            char id[16]; snprintf(id,sizeof(id),"%d",i+1);
            execl("./operator","operator",id,NULL);
            perror("execl operator"); exit(1);
        } else children[idx++]=q;
    }

    // spawn add_users to generate users gradually
    p = fork();
    if(p==0) {
        execl("./add_users","add_users",NULL);
        perror("execl add_users"); exit(1);
    } else children[idx++]=p;

    child_count = idx;

    // simulation main loop: simulate minutes; refill every AVG_REFILL_TIME_SECONDS with +/-20%
    time_t sim_start = time(NULL);
    int minutes_total = state->SIM_DURATION_DAYS * state->MINUTES_PER_DAY;
    int minute=0;
    while(minute < minutes_total && !state->terminate_flag) {
        // sleep scaled: use N_NANO nanoseconds per minute as microseconds approximate
        usleep( (useconds_t)(state->N_NANO/1000) );
        minute++;
        // periodic refill: every 10 minutes for minimal version, or using AVG_REFILL_TIME_SECONDS for complete
        if(minute % 10 == 0) {
            sem_wait(sem_mutex);
            if(state->portions_primi < state->MAX_PORZIONI_PRIMI) {
                state->portions_primi += state->AVG_REFILL_PRIMI;
                if(state->portions_primi > state->MAX_PORZIONI_PRIMI) state->portions_primi = state->MAX_PORZIONI_PRIMI;
            }
            if(state->portions_secondi < state->MAX_PORZIONI_SECONDI) {
                state->portions_secondi += state->AVG_REFILL_SECONDI;
                if(state->portions_secondi > state->MAX_PORZIONI_SECONDI) state->portions_secondi = state->MAX_PORZIONI_SECONDI;
            }
            sem_post(sem_mutex);
        }
        // check end-of-day conditions at end of day
        if(minute % state->MINUTES_PER_DAY == 0) {
            // compute leftovers
            sem_wait(sem_mutex);
            state->total_primi_left += state->portions_primi;
            state->total_secondi_left += state->portions_secondi;
            // write csv for day
            write_csv(state);
            // check overload termination
            if(state->current_waiting > state->OVERLOAD_THRESHOLD) {
                printf("[manager] Termination by OVERLOAD threshold: waiting=%d threshold=%d\\n", state->current_waiting, state->OVERLOAD_THRESHOLD);
                state->terminate_flag = 1;
                sem_post(sem_mutex);
                break;
            }
            sem_post(sem_mutex);
            // if timeout days reached, break
            if(minute >= minutes_total) break;
            state->day++;
        }
    }

    // set terminate flag and wait children to exit gracefully
    state->terminate_flag = 1;
    sleep(1);
    for(int i=0;i<child_count;i++) if(children[i]>0) kill(children[i], SIGTERM);
    // wait for children
    for(int i=0;i<child_count;i++) {
        if(children[i]>0) waitpid(children[i], NULL, 0);
    }

    // final write and cleanup
    write_csv(state);
    printf("[manager] Simulation finished. served=%d not_served=%d revenue=%d\\n", state->users_served, state->users_not_served, state->total_revenue);
    cleanup_all();
    return 0;
}
