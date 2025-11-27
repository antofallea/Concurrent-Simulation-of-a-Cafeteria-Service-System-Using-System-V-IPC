
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>

#define SEM_TABLE "/mensa_table"
#define SEM_MUTEX "/mensa_mutex"

int main(int argc, char **argv) {
    pid_t pid = getpid();
    int shmid = shmget(SHM_KEY, sizeof(sim_state_t), 0666);
    if(shmid<0) { perror("user shmget"); exit(1); }
    sim_state_t *s = (sim_state_t*) shmat(shmid, NULL, 0);
    if(s==(void*)-1) { perror("user shmat"); exit(1); }
    int msq_ord = msgget(ORD_KEY, 0666);
    if(msq_ord<0) { perror("user msgget ord"); exit(1); }

    sem_t *sem_table = sem_open(SEM_TABLE, 0);
    sem_t *sem_mutex = sem_open(SEM_MUTEX, 0);
    if(sem_table==SEM_FAILED || sem_mutex==SEM_FAILED) { perror("user sem_open"); exit(1); }

    srand(time(NULL) ^ pid);
    // decide ticket or not: 80% ticket users
    int has_ticket = ( (rand()%100) < 80 ) ? 1 : 0;
    // choose menu: must include at least one primo and one secondo; coffee optional
    int wants_primo = 1;
    int wants_secondo = 1;
    int wants_coffee = (rand()%100) < 40;

    // obtain ticket number if ticket user
    int myticket = 0;
    sem_wait(sem_mutex);
    myticket = ++(s->ticket_counter);
    s->current_waiting++;
    sem_post(sem_mutex);

    // wait for table seat (simulating entering and waiting in cafeteria)
    sem_wait(sem_table); // block until a seat available

    // prepare order and send to queue
    struct order_msg om; om.mtype = 1; om.pid = pid; om.ticket_no = myticket; om.wants_primo = wants_primo; om.wants_secondo = wants_secondo; om.wants_coffee = wants_coffee; om.ticket_user = has_ticket; om.enqueue_time = time(NULL);
    msgsnd(msq_ord, &om, sizeof(om)-sizeof(long), 0);

    // wait for eating time: proportional to plates
    int plates = wants_primo + wants_secondo + (wants_coffee?1:0);
    sleep(1 + plates); // simplified eating time

    // leave table
    sem_post(sem_table);
    sem_wait(sem_mutex);
    if(s->current_waiting>0) s->current_waiting--;
    sem_post(sem_mutex);

    shmdt(s);
    return 0;
}
