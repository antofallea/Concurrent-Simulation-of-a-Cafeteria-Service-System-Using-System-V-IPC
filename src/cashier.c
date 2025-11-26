#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <unistd.h>
#include <semaphore.h>
#include <fcntl.h>

#define SEM_MUTEX_NAME "/sem_mutex_mensa"

int main() {
    int msqid = msgget(PAY_KEY, 0666);
    if (msqid < 0) { perror("cashier msgget"); exit(1); }
    int shmid = shmget(SHM_KEY, sizeof(sim_state_t), 0666);
    if (shmid < 0) { perror("cashier shmget"); exit(1); }
    sim_state_t *s = (sim_state_t*) shmat(shmid,NULL,0);
    if (s==(void*)-1) { perror("cashier shmat"); exit(1); }

    sem_t *sem_mutex = sem_open(SEM_MUTEX_NAME, 0);
    if (sem_mutex==SEM_FAILED) { perror("cashier sem_open"); exit(1); }

    struct payment_msg msg;
    while (1) {
        if (s->terminate_flag) break;
        if (msgrcv(msqid, &msg, sizeof(msg)-sizeof(long), 0, 0) < 0) {
            perror("msgrcv cashier"); break;
        }
        sem_wait(sem_mutex);
        s->total_revenue += msg.amount;
        sem_post(sem_mutex);
        printf("[cashier] collected %d from pid %d. Total=%d\n", msg.amount, msg.user_pid, s->total_revenue);
    }

    shmdt(s);
    return 0;
}
