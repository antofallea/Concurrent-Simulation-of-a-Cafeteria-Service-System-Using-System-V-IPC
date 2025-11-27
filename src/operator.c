
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <fcntl.h>
#include <time.h>
#include <signal.h>

#define SEM_MUTEX "/mensa_mutex"

volatile sig_atomic_t running = 1;
void sigterm(int s) { running = 0; }

int main(int argc, char **argv) {
    signal(SIGTERM, sigterm);
    int id = 1;
    if(argc>1) id = atoi(argv[1]);
    int shmid = shmget(SHM_KEY, sizeof(sim_state_t), 0666);
    if(shmid<0) { perror("op shmget"); exit(1); }
    sim_state_t *s = (sim_state_t*) shmat(shmid, NULL, 0);
    if(s==(void*)-1) { perror("op shmat"); exit(1); }

    int msq_ord = msgget(ORD_KEY, 0666);
    if(msq_ord<0) { perror("op msgget ord"); exit(1); }
    int msq_pay = msgget(PAY_KEY, 0666);
    if(msq_pay<0) { perror("op msgget pay"); exit(1); }

    sem_t *sem_mutex = sem_open(SEM_MUTEX, 0);
    if(sem_mutex==SEM_FAILED) { perror("op sem_open"); exit(1); }

    srand(time(NULL) ^ getpid());
    struct order_msg om;
    while(running && !s->terminate_flag) {
        if(msgrcv(msq_ord, &om, sizeof(om)-sizeof(long), 0, IPC_NOWAIT) < 0) {
            usleep(20000);
            continue;
        }
        // record wait time
        time_t now = time(NULL);
        double wait = difftime(now, om.enqueue_time);
        sem_wait(sem_mutex);
        s->total_wait_time_overall += wait;
        if(om.wants_primo) s->total_wait_time_primi += wait;
        if(om.wants_secondo) s->total_wait_time_secondi += wait;
        if(om.wants_coffee) s->total_wait_time_coffee += wait;
        // attempt to serve: primi and secondi limited by portions; coffee unlimited
        int served_any = 0; int cost = 0;
        if(om.wants_primo && s->portions_primi>0) { s->portions_primi--; s->total_primi_served++; served_any=1; cost += s->PRICE_PRIMI; }
        if(om.wants_secondo && s->portions_secondi>0) { s->portions_secondi--; s->total_secondi_served++; served_any=1; cost += s->PRICE_SECONDI; }
        if(om.wants_coffee) { s->total_coffee_served++; cost += s->PRICE_COFFEE; served_any=1; }
        if(!served_any) { s->users_not_served++; }
        else { s->users_served++; }
        sem_post(sem_mutex);

        if(served_any) {
            // send payment to cashier unless payments are blocked
            struct payment_msg pm; pm.mtype = 1; pm.pid = om.pid; pm.amount = cost; pm.pay_time = time(NULL);
            // if comm disorder blocks payments, cashier will not process but msgs will queue
            msgsnd(msq_pay, &pm, sizeof(pm)-sizeof(long), 0);
            // simulate service time based on types: approximate average
            int avg = 1;
            if(om.wants_primo) avg = s->AVG_SRVC_PRIMI;
            else if(om.wants_secondo) avg = s->AVG_SRVC_MAIN_COURSE;
            else if(om.wants_coffee) avg = s->AVG_SRVC_COFFEE;
            int delta = (avg/2) + (rand() % (avg)); // approx +/-50%
            sleep( (unsigned int) (delta>0?delta:1) );
        }
    }
    shmdt(s);
    return 0;
}
