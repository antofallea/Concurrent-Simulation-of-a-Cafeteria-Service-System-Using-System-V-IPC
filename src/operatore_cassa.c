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

int main() {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    if (load_config("config/config_timeout.conf", &config) == -1) {
        if (load_config("../config/config_timeout.conf", &config) == -1) {
            printf("Operatore %d: errore caricamento configurazione\n", getpid());
            exit(1);
        }
    }
    
    shm = attach_shared_memory();
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    msgid = msgget(MSG_KEY, 0644);
    
    if (!shm || semid == -1 || msgid == -1) {
        printf("Operatore cassa %d: errore risorse IPC\n", getpid());
        exit(1);
    }
    
    srand(time(NULL) ^ getpid());
    printf("Operatore cassa %d iniziato\n", getpid());
    
    int pause_rimanenti = config.NOF_PAUSE;
    
    while (shm->simulazione_attiva) {
        wait_semaphore(semid, SEM_POSTAZIONI_CASSA);
        
        wait_semaphore(semid, SEM_SHM);
        shm->postazioni_cassa_libere--;
        shm->operatori_attivi_giornata++;
        shm->operatori_attivi_totali++;
        signal_semaphore(semid, SEM_SHM);
        
        printf("Operatore cassa %d occupa postazione\n", getpid());
        
        int in_pausa = 0;
        
        while (!in_pausa && shm->simulazione_attiva) {
            simulate_work(config.AVG_SRVC_CASSA, 20);
            
            double importo = 0;
            if (rand() % 100 < 80) importo += config.PRICE_PRIMI;
            if (rand() % 100 < 70) importo += config.PRICE_SECONDI;
            if (rand() % 100 < 40) importo += config.PRICE_COFFEE;
            
            wait_semaphore(semid, SEM_STATISTICHE);
            shm->ricavo_totale += importo;
            shm->ricavo_giornata += importo;
            shm->utenti_serviti_totali++;
            shm->utenti_serviti_giornata++;
            signal_semaphore(semid, SEM_STATISTICHE);
            
            printf("Operatore cassa %d ha processato pagamento: €%.2f\n", getpid(), importo);
            
            if (pause_rimanenti > 0 && (rand() % 100) < 10) {
                in_pausa = 1;
                pause_rimanenti--;
                
                wait_semaphore(semid, SEM_STATISTICHE);
                shm->pause_totali++;
                shm->pause_giornata++;
                signal_semaphore(semid, SEM_STATISTICHE);
                
                wait_semaphore(semid, SEM_SHM);
                shm->postazioni_cassa_libere++;
                signal_semaphore(semid, SEM_SHM);
                
                printf("Operatore cassa %d in pausa (%d rimanenti)\n", getpid(), pause_rimanenti);
                sleep(rand() % 3 + 1);
                printf("Operatore cassa %d ritorno dalla pausa\n", getpid());
                break;
            }
        }
        
        if (!in_pausa) {
            wait_semaphore(semid, SEM_SHM);
            shm->postazioni_cassa_libere++;
            signal_semaphore(semid, SEM_SHM);
            signal_semaphore(semid, SEM_POSTAZIONI_CASSA);
        }
        
        usleep(100000);
    }
    
    cleanup();
    return 0;
}