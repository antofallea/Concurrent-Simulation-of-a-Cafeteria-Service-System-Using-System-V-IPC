#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <unistd.h>
#include <signal.h>
#include <semaphore.h>
#include <fcntl.h>
#include <string.h>
#include <time.h>

#define SEM_MUTEX_NAME "/sem_mutex_mensa"

volatile sig_atomic_t paused = 0;
void sigusr1() { paused = !paused; }

int main() {
    
    signal(SIGUSR1, sigusr1);

    int shmid = shmget(SHM_KEY, sizeof(sim_state_t), 0666);
    if (shmid < 0) { perror("op shmget"); exit(1); }
    sim_state_t *s = (sim_state_t*) shmat(shmid,NULL,0);
    if (s==(void*)-1) { perror("op shmat"); exit(1); }

    int msqid_ord = msgget(ORD_KEY, 0666);
    if (msqid_ord < 0) { perror("op msgget ord"); exit(1); }
    int msqid_pay = msgget(PAY_KEY, 0666);
    if (msqid_pay < 0) { perror("op msgget pay"); exit(1); }

    sem_t *sem_mutex = sem_open(SEM_MUTEX_NAME, 0);
    if (sem_mutex==SEM_FAILED) { perror("op sem_open"); exit(1); }

    srand(time(NULL) ^ getpid());
    struct order_msg om;
    while (1) {
        if (s->terminate_flag) break;
        if (paused) { sleep(1); continue; }
        // non-blocking check for orders
        ssize_t r = msgrcv(msqid_ord, &om, sizeof(om)-sizeof(long), 0, IPC_NOWAIT);
        if (r < 0) { usleep(50000); continue; }
        // try to serve
        sem_wait(sem_mutex);
        int served_any = 0;
        int cost = 0;
        if (om.wants_primo && s->portions_primi>0) { s->portions_primi--; served_any=1; cost += s->price_primi; }
        if (om.wants_secondo && s->portions_secondi>0) { s->portions_secondi--; served_any=1; cost += s->price_secondi; }
        if (om.wants_coffee) { cost += s->price_coffee; /* coffee unlimited */ }
        if (served_any) {
            s->users_served++;
            // if ticket logic: advance next_ticket
            s->next_ticket_to_serve++;
        } else {
            s->users_not_served++;
        }
        sem_post(sem_mutex);

        // send payment only if served_any
        if (served_any) {
            struct payment_msg pm; pm.mtype = 1; pm.user_pid = om.user_pid; pm.amount = cost;
            msgsnd(msqid_pay, &pm, sizeof(pm)-sizeof(long), 0);
            // simulate time to serve
            usleep(80000);
        }
    }

    shmdt(s);
    return 0;
}
