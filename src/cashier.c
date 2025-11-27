
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <fcntl.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>

#define SEM_MUTEX "/mensa_mutex"

volatile sig_atomic_t running = 1;
void sigterm(int s) { running = 0; }

int main() {
    signal(SIGTERM, sigterm);
    int msq = msgget(PAY_KEY, 0666);
    if(msq<0) { perror("cashier msgget"); exit(1); }
    int shmid = shmget(SHM_KEY, sizeof(sim_state_t), 0666);
    if(shmid<0) { perror("cashier shmget"); exit(1); }
    sim_state_t *s = (sim_state_t*) shmat(shmid, NULL, 0);
    if(s==(void*)-1) { perror("cashier shmat"); exit(1); }
    sem_t *sem_mutex = sem_open(SEM_MUTEX, 0);
    if(sem_mutex==SEM_FAILED) { perror("cashier sem_open"); exit(1); }

    struct payment_msg pm;
    while(running && !s->terminate_flag) {
        if(msgrcv(msq, &pm, sizeof(pm)-sizeof(long), 0, 0) < 0) { perror("msgrcv"); break; }
        // if payments are blocked, wait until unblocked
        while(s->stop_payments && !s->terminate_flag) { sleep(1); }
        sem_wait(sem_mutex);
        s->total_revenue += pm.amount;
        sem_post(sem_mutex);
        // simulate cashier service time
        sleep( (unsigned int) (s->AVG_SRVC_CASSA/2 + (rand()% (s->AVG_SRVC_CASSA +1))) );
    }

    shmdt(s);
    return 0;
}
