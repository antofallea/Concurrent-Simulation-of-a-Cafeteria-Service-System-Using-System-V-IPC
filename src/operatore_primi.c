#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/msg.h>
#include <errno.h>
#include <string.h>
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
    if (shm) {
        printf("Operatore primi %d: detach shared memory\n", getpid());
        detach_shared_memory(shm);
    }
}

void handle_signal(int sig) {
    (void)sig;
    printf("Operatore primi %d: segnale ricevuto, terminazione...\n", getpid());
    cleanup();
    exit(0);
}

int main(int argc, char* argv[]) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    printf("Operatore primi %d: avviato\n", getpid());
    
    const char* config_path = (argc > 1) ? argv[1] : "config/config_timeout.conf";
    if (load_config(config_path, &config) == -1) {
        printf("Operatore primi %d: errore caricamento configurazione\n", getpid());
        exit(1);
    }
    
    shm = attach_shared_memory();
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    msgid = msgget(MSG_KEY, 0644);
    
    if (!shm || semid == -1 || msgid == -1) {
        printf("Operatore primi %d: errore risorse IPC\n", getpid());
        exit(1);
    }
    
    srand(time(NULL) ^ getpid());
    int pause_rimanenti = config.NOF_PAUSE;
    int pasti_serviti = 0;
    
    while (shm->simulazione_attiva) {
        printf("Operatore primi %d: in attesa di postazione...\n", getpid());
        
        wait_semaphore(semid, SEM_POSTAZIONI_PRIMI);
        
        printf("Operatore primi %d: postazione ottenuta!\n", getpid());
        
        wait_semaphore(semid, SEM_SHM);
        shm->postazioni_primi_libere--;
        shm->operatori_attivi_giornata++;
        shm->operatori_attivi_totali++;
        signal_semaphore(semid, SEM_SHM);
        
        int in_pausa = 0;
        int cicli_servizio = 0;
        
        while (!in_pausa && shm->simulazione_attiva && cicli_servizio < 5) {
            printf("Operatore primi %d: servizio %d in corso...\n", getpid(), cicli_servizio + 1);
            simulate_work(config.AVG_SRVC_PRIMI, 50);
            
            wait_semaphore(semid, SEM_STATISTICHE);
            shm->piatti_primi_totali++;
            shm->piatti_primi_giornata++;
            pasti_serviti++;
            signal_semaphore(semid, SEM_STATISTICHE);
            
            printf("Operatore primi %d: piatto servito (totale: %d)\n", getpid(), pasti_serviti);
            // DEBUG: Stampa porzioni rimanenti
            wait_semaphore(semid, SEM_SHM);
            printf("Operatore primi %d: porzioni rimanenti - ", getpid());
            for (int i = 0; i < config.num_primi; i++) {
                printf("[%d]=%d ", i, shm->porzioni_primi[i]);
            }
            printf("\n");
            signal_semaphore(semid, SEM_SHM);
            cicli_servizio++;
            
            if (pause_rimanenti > 0 && (rand() % 100) < 30) {
                in_pausa = 1;
                pause_rimanenti--;
                
                wait_semaphore(semid, SEM_STATISTICHE);
                shm->pause_totali++;
                shm->pause_giornata++;
                signal_semaphore(semid, SEM_STATISTICHE);
                
                wait_semaphore(semid, SEM_SHM);
                shm->postazioni_primi_libere++;
                signal_semaphore(semid, SEM_SHM);
                
                printf("Operatore primi %d: pausa (%d rimanenti)\n", getpid(), pause_rimanenti);
                sleep(2);
                printf("Operatore primi %d: fine pausa\n", getpid());
                break;
            }
            
            usleep(500000);
        }
        
        if (!in_pausa) {
            wait_semaphore(semid, SEM_SHM);
            shm->postazioni_primi_libere++;
            signal_semaphore(semid, SEM_SHM);
            signal_semaphore(semid, SEM_POSTAZIONI_PRIMI);
            printf("Operatore primi %d: postazione liberata\n", getpid());
        }
        
        usleep(1000000);
    }
    
    printf("Operatore primi %d: terminato dopo %d pasti\n", getpid(), pasti_serviti);
    cleanup();
    return 0;
}