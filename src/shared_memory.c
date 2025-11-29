#include <sys/shm.h>
#include <stdio.h>
#include <string.h>
#include "../include/shared_memory.h"

SharedData* attach_shared_memory() {
    int shmid = shmget(SHM_KEY, sizeof(SharedData), 0644 | IPC_CREAT);
    if (shmid == -1) return NULL;
    
    SharedData* shm = shmat(shmid, NULL, 0);
    if (shm == (void*)-1) return NULL;
    
    if (shm->responsabile_pid == 0) {
        memset(shm, 0, sizeof(SharedData));
        shm->simulazione_attiva = 1;
        shm->responsabile_pid = getpid();
    }
    
    return shm;
}

int detach_shared_memory(SharedData* shm) {
    return shmdt(shm);
}

int destroy_shared_memory() {
    int shmid = shmget(SHM_KEY, sizeof(SharedData), 0644);
    if (shmid == -1) return 0;
    return shmctl(shmid, IPC_RMID, NULL);
}