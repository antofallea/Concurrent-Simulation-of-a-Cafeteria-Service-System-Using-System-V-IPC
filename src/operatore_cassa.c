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
        printf("Operatore cassa %d: detach shared memory\n", getpid());
        detach_shared_memory(shm);
    }
}

void handle_signal(int sig) {
    (void)sig;
    printf("Operatore cassa %d: segnale ricevuto, terminazione...\n", getpid());
    cleanup();
    exit(0);
}

int main(int argc, char* argv[]) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    printf("Operatore cassa %d: avviato\n", getpid());
    
    const char* config_path = (argc > 1) ? argv[1] : "config/config_timeout.conf";
    if (load_config(config_path, &config) == -1) {
        printf("Operatore cassa %d: errore caricamento configurazione\n", getpid());
        exit(1);
    }
    
    shm = attach_shared_memory();
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    msgid = msgget(MSG_KEY, 0644);
    
    if (!shm || semid == -1 || msgid == -1) {
        printf("Operatore cassa %d: errore risorse IPC\n", getpid());
        exit(1);
    }
    
    srand(time(NULL) ^ getpid());
    int pause_rimanenti = config.NOF_PAUSE;
    int clienti_serviti = 0;
    
    while (shm->simulazione_attiva) {
        printf("Operatore cassa %d: in attesa di postazione...\n", getpid());
        
        wait_semaphore(semid, SEM_POSTAZIONI_CASSA);
        
        printf("Operatore cassa %d: postazione ottenuta!\n", getpid());
        
        wait_semaphore(semid, SEM_SHM);
        shm->postazioni_cassa_libere--;
        shm->operatori_attivi_giornata++;
        shm->operatori_attivi_totali++;
        signal_semaphore(semid, SEM_SHM);
        
        int in_pausa = 0;
        int cicli_senza_messaggi = 0;
        const int MAX_CICLI_SENZA_MESSAGGI = 15;
        
        while (!in_pausa && shm->simulazione_attiva && 
               cicli_senza_messaggi < MAX_CICLI_SENZA_MESSAGGI) {
            
            printf("Operatore cassa %d: in attesa pagamento (ciclo %d/%d)...\n", 
                   getpid(), cicli_senza_messaggi + 1, MAX_CICLI_SENZA_MESSAGGI);
            
            // ATTENDE ATTIVAMENTE un messaggio di pagamento (bloccante)
            MessaggioPagamento msg;
            int msg_result = msgrcv(msgid, &msg, sizeof(MessaggioPagamento) - sizeof(long), 
                                   MSG_TYPE_PAGAMENTO, 0);
            
            if (msg_result == -1) {
                if (errno == EINTR) {
                    // Interrotto da segnale
                    printf("Operatore cassa %d: interrotto da segnale\n", getpid());
                    continue;
                } else if (errno == EIDRM) {
                    // Coda cancellata
                    printf("Operatore cassa %d: coda cancellata, termino\n", getpid());
                    break;
                } else {
                    perror("Operatore cassa: errore ricezione messaggio");
                    cicli_senza_messaggi++;
                    usleep(100000);  // Attendi 0.1 secondi
                    continue;
                }
            }
            
            // Reset contatore se abbiamo ricevuto un messaggio
            cicli_senza_messaggi = 0;
            
            printf("Operatore cassa %d: ricevuto pagamento da utente %d\n", 
                   getpid(), msg.pid_utente);
            printf("  - Primi: %d, Secondi: %d, Coffee: %d, Importo: €%.2f\n",
                   msg.num_primi, msg.num_secondi, msg.num_coffee, msg.importo);
            
            // Simula il tempo di elaborazione
            simulate_work(config.AVG_SRVC_CASSA, 20);
            
            // Usa l'importo dal messaggio
            double importo = msg.importo;
            
            // Aggiorna statistiche
            wait_semaphore(semid, SEM_STATISTICHE);
            shm->ricavo_totale += importo;
            shm->ricavo_giornata += importo;
            //shm->utenti_serviti_totali++;
            //shm->utenti_serviti_giornata++;
            signal_semaphore(semid, SEM_STATISTICHE);
            
            printf("Operatore cassa %d: processato pagamento utente %d: €%.2f\n", 
                   getpid(), msg.pid_utente, importo);
            
            clienti_serviti++;
            
            // Logica pausa
            if (pause_rimanenti > 0 && clienti_serviti > 0 && (rand() % 100) < 10) {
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
                    
                    shm->postazioni_cassa_libere++;
                    signal_semaphore(semid, SEM_SHM);
                    
                    printf("Operatore cassa %d: inizia pausa (%d rimanenti, %d in pausa totale)\n", 
                        getpid(), pause_rimanenti, shm->operatori_in_pausa);
                    
                    sleep(rand() % 3 + 1);
                    
                    wait_semaphore(semid, SEM_SHM);
                    shm->operatori_in_pausa--;
                    signal_semaphore(semid, SEM_SHM);
                    signal_semaphore(semid, SEM_PAUSE_CONTROL);
                    
                    printf("Operatore cassa %d: fine pausa\n", getpid());
                    break;
                } else {
                    signal_semaphore(semid, SEM_SHM);
                    signal_semaphore(semid, SEM_PAUSE_CONTROL);
                    printf("Operatore cassa %d: rimanda pausa (troppi operatori in pausa: %d/%d)\n", 
                        getpid(), shm->operatori_in_pausa, shm->max_operatori_in_pausa);
                }
            }
            
            usleep(50000); // Piccola pausa tra clienti
        }
        
        if (!in_pausa) {
            wait_semaphore(semid, SEM_SHM);
            shm->postazioni_cassa_libere++;
            signal_semaphore(semid, SEM_SHM);
            signal_semaphore(semid, SEM_POSTAZIONI_CASSA);
            printf("Operatore cassa %d: postazione liberata\n", getpid());
        }
        
        usleep(1000000);
    }
    
    printf("Operatore cassa %d: terminato dopo %d clienti serviti\n", getpid(), clienti_serviti);
    cleanup();
    return 0;
}