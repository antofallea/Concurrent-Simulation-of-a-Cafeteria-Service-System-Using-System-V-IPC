#ifndef SEMAFORI_H
#define SEMAFORI_H

#include <sys/sem.h>
#include "shared_memory.h"  

#define SEM_KEY 0x5678

#define SEM_SHM 0
#define SEM_POSTAZIONI_PRIMI 1
#define SEM_POSTAZIONI_SECONDI 2
#define SEM_POSTAZIONI_COFFEE 3
#define SEM_POSTAZIONI_CASSA 4
#define SEM_TAVOLI 5
#define SEM_REFILL_PRIMI 6
#define SEM_REFILL_SECONDI 7
#define SEM_STATISTICHE 8
#define SEM_PAUSE_CONTROL 9  // Nuovo semaforo per controllo pause

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

int create_semaphores();
int delete_semaphores();
void wait_semaphore(int semid, int sem_num);
void signal_semaphore(int semid, int sem_num);

#endif