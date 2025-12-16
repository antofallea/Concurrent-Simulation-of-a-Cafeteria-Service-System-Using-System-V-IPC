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
        
        while (!in_pausa && shm->simulazione_attiva && cicli_servizio < 8) {
            printf("Operatore primi %d: servizio %d in corso...\n", getpid(), cicli_servizio + 1);
            
            // ATTENDE ATTIVAMENTE un messaggio (bloccante)
            MessaggioPiatto richiesta;
            int msg_result = msgrcv(msgid, &richiesta, sizeof(MessaggioPiatto) - sizeof(long), 
                                   MSG_TYPE_PRIMO, 0);
            
            if (msg_result == -1) {
                if (errno == EINTR) {
                    printf("Operatore primi %d: interrotto da segnale\n", getpid());
                    continue;
                } else if (errno == EIDRM) {
                    printf("Operatore primi %d: coda cancellata, termino\n", getpid());
                    break;
                } else {
                    perror("Operatore primi: errore ricezione messaggio");
                    break;
                }
            }
            
            // MESSAGGIO RICEVUTO!
            printf("Operatore primi %d: ricevuta richiesta da utente %d (piatto: %d, alternativo: %d)\n", 
                   getpid(), richiesta.pid_utente, richiesta.piatto_scelto, richiesta.alternativo);
            
            // Simula il lavoro (SOLO se c'è messaggio)
            simulate_work(config.AVG_SRVC_PRIMI, 50);
            
            // CORREZIONE: Controlla disponibilità e SERVE IL PIATTO
            int piatto_servito = 0;
            int piatto_da_servire = richiesta.piatto_scelto;
            
            wait_semaphore(semid, SEM_SHM);
            
            // Verifica il piatto scelto dall'utente
            if (piatto_da_servire < 0 || piatto_da_servire >= config.num_primi) {
                piatto_da_servire = 0;  // Default al primo piatto se fuori range
            }
            
            // Se il piatto scelto non è disponibile, prova l'alternativo
            if (shm->porzioni_primi[piatto_da_servire] <= 0 && 
                richiesta.alternativo >= 0 && richiesta.alternativo < config.num_primi &&
                shm->porzioni_primi[richiesta.alternativo] > 0) {
                piatto_da_servire = richiesta.alternativo;
                printf("Operatore primi %d: piatto %d esaurito, uso alternativo %d\n",
                       getpid(), richiesta.piatto_scelto, piatto_da_servire);
            }
            
            // Servi il piatto
            if (shm->porzioni_primi[piatto_da_servire] > 0) {
                shm->porzioni_primi[piatto_da_servire]--;
                piatto_servito = 1;
                printf("Operatore primi %d: servito piatto %d all'utente %d (rimaste: %d)\n", 
                       getpid(), piatto_da_servire, richiesta.pid_utente, 
                       shm->porzioni_primi[piatto_da_servire]);
            } else {
                // Se neanche l'alternativo è disponibile, prova qualsiasi piatto disponibile
                for (int i = 0; i < config.num_primi; i++) {
                    if (shm->porzioni_primi[i] > 0) {
                        shm->porzioni_primi[i]--;
                        piatto_servito = 1;
                        piatto_da_servire = i;
                        printf("Operatore primi %d: piatto %d esaurito, servito piatto %d all'utente %d\n",
                               getpid(), richiesta.piatto_scelto, i, richiesta.pid_utente);
                        break;
                    }
                }
            }
            
            // Debug: mostra porzioni rimanenti
            printf("Operatore primi %d: porzioni rimanenti - ", getpid());
            for (int i = 0; i < config.num_primi; i++) {
                printf("[%d]=%d ", i, shm->porzioni_primi[i]);
            }
            printf("\n");
            
            signal_semaphore(semid, SEM_SHM);
            
            if (piatto_servito) {
                wait_semaphore(semid, SEM_STATISTICHE);
                shm->piatti_primi_totali++;
                shm->piatti_primi_giornata++;
                pasti_serviti++;
                signal_semaphore(semid, SEM_STATISTICHE);
                
                printf("Operatore primi %d: piatto servito (totale: %d)\n", getpid(), pasti_serviti);
            } else {
                printf("Operatore primi %d: NESSUN piatto disponibile per utente %d\n", 
                       getpid(), richiesta.pid_utente);
            }
            
            cicli_servizio++;
            
            if (pause_rimanenti > 0 && pasti_serviti > 0 && (rand() % 100) < 30) {
                // Controlla se può andare in pausa
                wait_semaphore(semid, SEM_PAUSE_CONTROL);
                wait_semaphore(semid, SEM_SHM);
                
                if (shm->operatori_in_pausa < shm->max_operatori_in_pausa) {
                    shm->operatori_in_pausa++;
                    in_pausa = 1;
                    pause_rimanenti--;
                    
                    // Statistiche pause
                    wait_semaphore(semid, SEM_STATISTICHE);
                    shm->pause_totali++;
                    shm->pause_giornata++;
                    signal_semaphore(semid, SEM_STATISTICHE);
                    
                    // Libera postazione
                    shm->postazioni_primi_libere++;
                    signal_semaphore(semid, SEM_SHM);
                    
                    printf("Operatore primi %d: inizia pausa (%d rimanenti, %d in pausa totale)\n", 
                        getpid(), pause_rimanenti, shm->operatori_in_pausa);
                    
                    // Simula pausa
                    sleep(rand() % 3 + 2); // Pausa tra 2-4 secondi
                    
                    // Fine pausa
                    wait_semaphore(semid, SEM_SHM);
                    shm->operatori_in_pausa--;
                    signal_semaphore(semid, SEM_SHM);
                    signal_semaphore(semid, SEM_PAUSE_CONTROL);
                    
                    printf("Operatore primi %d: fine pausa\n", getpid());
                    break;
                } else {
                    // Troppi operatori in pausa, aspetta
                    signal_semaphore(semid, SEM_SHM);
                    signal_semaphore(semid, SEM_PAUSE_CONTROL);
                    printf("Operatore primi %d: rimanda pausa (troppi operatori in pausa: %d/%d)\n", 
                        getpid(), shm->operatori_in_pausa, shm->max_operatori_in_pausa);
                }
            }
            
            usleep(100000);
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