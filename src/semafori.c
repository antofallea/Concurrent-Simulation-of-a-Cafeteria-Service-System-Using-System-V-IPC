#include <sys/sem.h>
#include <stdio.h>
#include "../include/semafori.h"

int create_semaphores() {
    int semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    if (semid != -1) {
        semctl(semid, 0, IPC_RMID);
    }
    
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644 | IPC_CREAT | IPC_EXCL);
    if (semid == -1) {
        perror("semget CREAT");
        return -1;
    }
    
    printf("Semafori creati con ID: %d\n", semid);
    
    union semun arg;
    unsigned short values[NUM_SEMAFORI] = {1, 3, 3, 2, 2, 10, 1, 1, 1, 5}; // Aggiunto valore per SEM_PAUSE_CONTROL
    
    arg.array = values;
    if (semctl(semid, 0, SETALL, arg) == -1) {
        perror("semctl SETALL");
        return -1;
    }
    
    printf("Semafori inizializzati: ");
    for (int i = 0; i < NUM_SEMAFORI; i++) {
        int val = semctl(semid, i, GETVAL);
        printf("S%d=%d ", i, val);
    }
    printf("\n");
    
    return semid;
}

int delete_semaphores() {
    int semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    if (semid == -1) {
        return 0;
    }
    
    if (semctl(semid, 0, IPC_RMID) == -1) {
        perror("semctl IPC_RMID");
        return -1;
    }
    return 0;
}

void wait_semaphore(int semid, int sem_num) {
    struct sembuf op = {sem_num, -1, 0};
    if (semop(semid, &op, 1) == -1) {
        perror("semop wait");
    }
}

void signal_semaphore(int semid, int sem_num) {
    struct sembuf op = {sem_num, 1, 0};
    if (semop(semid, &op, 1) == -1) {
        perror("semop signal");
    }
}