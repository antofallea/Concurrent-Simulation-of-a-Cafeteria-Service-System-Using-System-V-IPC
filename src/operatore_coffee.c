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
        printf("Operatore coffee %d: detach shared memory\n", getpid());
        detach_shared_memory(shm);
    }
}

void handle_signal(int sig) {
    (void)sig;
    printf("Operatore coffee %d: segnale ricevuto, terminazione...\n", getpid());
    cleanup();
    exit(0);
}

int main(int argc, char* argv[]) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    printf("Operatore coffee %d: avviato\n", getpid());
    
    const char* config_path = (argc > 1) ? argv[1] : "config/config_timeout.conf";
    if (load_config(config_path, &config) == -1) {
        printf("Operatore coffee %d: errore caricamento configurazione\n", getpid());
        exit(1);
    }
    
    shm = attach_shared_memory();
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    msgid = msgget(MSG_KEY, 0644);
    
    if (!shm || semid == -1 || msgid == -1) {
        printf("Operatore coffee %d: errore risorse IPC\n", getpid());
        exit(1);
    }
    
    srand(time(NULL) ^ getpid());
    int pause_rimanenti = config.NOF_PAUSE;
    int caffe_serviti = 0;
    
    while (shm->simulazione_attiva) {
        printf("Operatore coffee %d: in attesa di postazione...\n", getpid());
        
        wait_semaphore(semid, SEM_POSTAZIONI_COFFEE);
        
        printf("Operatore coffee %d: postazione ottenuta!\n", getpid());
        
        wait_semaphore(semid, SEM_SHM);
        shm->postazioni_coffee_libere--;
        shm->operatori_attivi_giornata++;
        shm->operatori_attivi_totali++;
        signal_semaphore(semid, SEM_SHM);
        
        int in_pausa = 0;
        int cicli_servizio = 0;
        
        while (!in_pausa && shm->simulazione_attiva && cicli_servizio < 10) {
            printf("Operatore coffee %d: servizio %d in corso...\n", getpid(), cicli_servizio + 1);
            
            // ATTENDE ATTIVAMENTE un messaggio (bloccante)
            MessaggioPiatto richiesta;
            int msg_result = msgrcv(msgid, &richiesta, sizeof(MessaggioPiatto) - sizeof(long), 
                                   MSG_TYPE_COFFEE, 0);
            
            if (msg_result == -1) {
                if (errno == EINTR) {
                    printf("Operatore coffee %d: interrotto da segnale\n", getpid());
                    continue;
                } else if (errno == EIDRM) {
                    printf("Operatore coffee %d: coda cancellata, termino\n", getpid());
                    break;
                } else {
                    perror("Operatore coffee: errore ricezione messaggio");
                    break;
                }
            }
            
            // MESSAGGIO RICEVUTO!
            printf("Operatore coffee %d: ricevuta richiesta da utente %d (piatto: %d)\n", 
                   getpid(), richiesta.pid_utente, richiesta.piatto_scelto);
            
            // Simula il lavoro (SOLO se c'è messaggio)
            simulate_work(config.AVG_SRVC_COFFEE, 80);
            
            // Coffee/dolce è sempre disponibile
            wait_semaphore(semid, SEM_STATISTICHE);
            shm->piatti_coffee_totali++;
            shm->piatti_coffee_giornata++;
            caffe_serviti++;
            signal_semaphore(semid, SEM_STATISTICHE);
            
            printf("Operatore coffee %d: caffè/dolce servito (totale: %d) all'utente %d\n", 
                   getpid(), caffe_serviti, richiesta.pid_utente);
            
            cicli_servizio++;
            
            if (pause_rimanenti > 0 && caffe_serviti > 0 && (rand() % 100) < 15) {
                wait_semaphore(semid, SEM_PAUSE_CONTROL);
                wait_semaphore(semid, SEM_SHM);
                
                if (shm->operatori_in_pausa < shm->max_operatori_in_pausa) {
                    shm->operatori_in_pausa++;
                    in_pausa = 1;
                    pause_rimanenti--;
                    
                    wait_semaphore(semid, SEM_STATISTICHE);
                    shm->pause_totali++;
                    shm->pause_giornata++;
                    signal_semaphore(semid, SEM_STATISTICHE);
                    
                    shm->postazioni_coffee_libere++;
                    signal_semaphore(semid, SEM_SHM);
                    
                    printf("Operatore coffee %d: inizia pausa (%d rimanenti, %d in pausa totale)\n", 
                        getpid(), pause_rimanenti, shm->operatori_in_pausa);
                    
                    sleep(rand() % 3 + 1);
                    
                    wait_semaphore(semid, SEM_SHM);
                    shm->operatori_in_pausa--;
                    signal_semaphore(semid, SEM_SHM);
                    signal_semaphore(semid, SEM_PAUSE_CONTROL);
                    
                    printf("Operatore coffee %d: fine pausa\n", getpid());
                    break;
                } else {
                    signal_semaphore(semid, SEM_SHM);
                    signal_semaphore(semid, SEM_PAUSE_CONTROL);
                    printf("Operatore coffee %d: rimanda pausa (troppi operatori in pausa: %d/%d)\n", 
                        getpid(), shm->operatori_in_pausa, shm->max_operatori_in_pausa);
                }
            }
            
            usleep(100000);
        }
        
        if (!in_pausa) {
            wait_semaphore(semid, SEM_SHM);
            shm->postazioni_coffee_libere++;
            signal_semaphore(semid, SEM_SHM);
            signal_semaphore(semid, SEM_POSTAZIONI_COFFEE);
            printf("Operatore coffee %d: postazione liberata\n", getpid());
        }
        
        usleep(1000000);
    }
    
    printf("Operatore coffee %d: terminato dopo %d caffè/dolci\n", getpid(), caffe_serviti);
    cleanup();
    return 0;
}