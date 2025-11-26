#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <unistd.h>
#include <semaphore.h>
#include <fcntl.h>
#include <time.h>

#define SEM_TABLE_NAME "/sem_table_mensa"
#define SEM_MUTEX_NAME "/sem_mutex_mensa"

int main(int argc, char **argv) {
    int uid = getpid();
    if (argc>1) uid = atoi(argv[1]);
    int msqid_ord = msgget(ORD_KEY, 0666);
    if (msqid_ord < 0) { perror("user msgget ord"); exit(1); }
    int shmid = shmget(SHM_KEY, sizeof(sim_state_t), 0666);
    if (shmid < 0) { perror("user shmget"); exit(1); }
    sim_state_t *s = (sim_state_t*) shmat(shmid,NULL,0);
    if (s==(void*)-1) { perror("user shmat"); exit(1); }

    sem_t *sem_table = sem_open(SEM_TABLE_NAME, 0);
    sem_t *sem_mutex = sem_open(SEM_MUTEX_NAME, 0);
    if (sem_table==SEM_FAILED || sem_mutex==SEM_FAILED) { perror("user sem_open"); exit(1); }

    srand(time(NULL) ^ getpid());
    // take ticket number atomically
    sem_wait(sem_mutex);
    int myticket = ++(s->ticket_counter);
    s->current_waiting++;
    sem_post(sem_mutex);

    // wait for available table seat
    if (sem_wait(sem_table) != 0) { perror("sem_wait table"); }

    // prepare order (random)
    struct order_msg om; om.mtype = 1; om.user_pid = uid; om.ticket_no = myticket;
    om.wants_primo = (rand()%100) < 80;
    om.wants_secondo = (rand()%100) < 60;
    om.wants_coffee = (rand()%100) < 40;

    // send order to operators
    if (msgsnd(msqid_ord, &om, sizeof(om)-sizeof(long), 0) < 0) { perror("msgsnd ord"); }

    // simulate eating time
    int plates = om.wants_primo + om.wants_secondo + (om.wants_coffee?1:0);
    usleep(50000 * plates);

    // leave table
    sem_post(sem_table);

    // update waiting count
    sem_wait(sem_mutex);
    if (s->current_waiting>0) s->current_waiting--;
    sem_post(sem_mutex);

    shmdt(s);
    return 0;
}
