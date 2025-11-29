#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/msg.h>
#include "../include/config.h"
#include "../include/shared_memory.h"
#include "../include/semafori.h"
#include "../include/message_queue.h"
#include "../include/utils.h"

SharedData* shm;
int semid;
int msgid;
Config config;

void cleanup() {
    detach_shared_memory(shm);
}

void handle_signal(int sig) {
    (void)sig; 
    cleanup();
    exit(0);
}

int main(int argc, char* argv[]) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    const char* config_path = (argc > 1) ? argv[1] : "config/config_timeout.conf";
    if (load_config(config_path, &config) == -1) {
        printf("Operatore secondi %d: errore caricamento configurazione\n", getpid());
        exit(1);
    }
    
    shm = attach_shared_memory();
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    msgid = msgget(MSG_KEY, 0644);
    
    if (!shm || semid == -1 || msgid == -1) {
        printf("Operatore secondi %d: errore risorse IPC\n", getpid());
        exit(1);
    }
    
    srand(time(NULL) ^ getpid());
    printf("Operatore secondi %d iniziato\n", getpid());
    
    int pause_rimanenti = config.NOF_PAUSE;
    
    while (shm->simulazione_attiva) {
        wait_semaphore(semid, SEM_POSTAZIONI_SECONDI);
        
        wait_semaphore(semid, SEM_SHM);
        shm->postazioni_secondi_libere--;
        shm->operatori_attivi_giornata++;
        shm->operatori_attivi_totali++;
        signal_semaphore(semid, SEM_SHM);
        
        printf("Operatore secondi %d occupa postazione\n", getpid());
        
        int in_pausa = 0;
        
        while (!in_pausa && shm->simulazione_attiva) {
            simulate_work(config.AVG_SRVC_MAIN_COURSE, 50);
            
            wait_semaphore(semid, SEM_STATISTICHE);
            shm->piatti_secondi_totali++;
            shm->piatti_secondi_giornata++;
            signal_semaphore(semid, SEM_STATISTICHE);
            
            printf("Operatore secondi %d ha servito un piatto\n", getpid());
            
            if (pause_rimanenti > 0 && (rand() % 100) < 20) {
                in_pausa = 1;
                pause_rimanenti--;
                
                wait_semaphore(semid, SEM_STATISTICHE);
                shm->pause_totali++;
                shm->pause_giornata++;
                signal_semaphore(semid, SEM_STATISTICHE);
                
                wait_semaphore(semid, SEM_SHM);
                shm->postazioni_secondi_libere++;
                signal_semaphore(semid, SEM_SHM);
                
                printf("Operatore secondi %d in pausa (%d rimanenti)\n", getpid(), pause_rimanenti);
                sleep(rand() % 5 + 1);
                printf("Operatore secondi %d ritorno dalla pausa\n", getpid());
                break;
            }
        }
        
        if (!in_pausa) {
            wait_semaphore(semid, SEM_SHM);
            shm->postazioni_secondi_libere++;
            signal_semaphore(semid, SEM_SHM);
            signal_semaphore(semid, SEM_POSTAZIONI_SECONDI);
        }
        
        usleep(100000);
    }
    
    cleanup();
    return 0;
}