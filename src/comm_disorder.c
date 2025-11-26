#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <unistd.h>

int main(int argc, char **argv) {
    int duration = 5;
    if (argc>1) duration = atoi(argv[1]);
    int shmid = shmget(SHM_KEY, sizeof(sim_state_t), 0666);
    if (shmid < 0) { perror("cd shmget"); exit(1); }
    sim_state_t *s = (sim_state_t*) shmat(shmid,NULL,0);
    if (s==(void*)-1) { perror("cd shmat"); exit(1); }
    printf("[comm_disorder] setting terminate_flag for %d seconds\n", duration);
    s->terminate_flag = 1;
    sleep(duration);
    s->terminate_flag = 0;
    printf("[comm_disorder] cleared terminate_flag\n");
    shmdt(s);
    return 0;
}
