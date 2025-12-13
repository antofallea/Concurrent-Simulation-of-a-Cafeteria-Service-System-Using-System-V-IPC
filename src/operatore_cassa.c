#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/msg.h>
#include <errno.h>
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
    printf("Operatore cassa %d inizia\n", getpid());
    
    int pause_rimanenti = config.NOF_PAUSE;
    int clienti_serviti = 0;
    
    while (shm->simulazione_attiva) {
        wait_semaphore(semid, SEM_POSTAZIONI_CASSA);
        
        wait_semaphore(semid, SEM_SHM);
        shm->postazioni_cassa_libere--;
        shm->operatori_attivi_giornata++;
        shm->operatori_attivi_totali++;
        signal_semaphore(semid, SEM_SHM);
        
        printf("Operatore cassa %d occupa postazione\n", getpid());
        
        int in_pausa = 0;
        int cicli_senza_messaggi = 0;
        const int MAX_CICLI_SENZA_MESSAGGI = 10;
        
        while (!in_pausa && shm->simulazione_attiva && 
               cicli_senza_messaggi < MAX_CICLI_SENZA_MESSAGGI) {
            
            // PROVA a ricevere messaggio (non bloccante)
            MessaggioPagamento msg;
            int msg_result = msgrcv(msgid, &msg, sizeof(MessaggioPagamento) - sizeof(long), 
                                   MSG_TYPE_PAGAMENTO, IPC_NOWAIT);
            
            if (msg_result == -1) {
                if (errno == ENOMSG) {
                    // Nessun messaggio disponibile
                    cicli_senza_messaggi++;
                    printf("Operatore cassa %d: nessun messaggio (ciclo %d/%d)\n", 
                           getpid(), cicli_senza_messaggi, MAX_CICLI_SENZA_MESSAGGI);
                    usleep(300000); // Attendi 0.3 secondi
                    continue;
                } else if (errno == EINTR) {
                    continue; // Interrotto da segnale
                } else {
                    perror("Operatore cassa: errore ricezione messaggio");
                    break;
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
            shm->utenti_serviti_totali++;
            shm->utenti_serviti_giornata++;
            signal_semaphore(semid, SEM_STATISTICHE);
            
            printf("Operatore cassa %d: processato pagamento utente %d: €%.2f\n", 
                   getpid(), msg.pid_utente, importo);
            
            clienti_serviti++;
            
            // Logica pausa
            if (pause_rimanenti > 0 && clienti_serviti > 0 && (rand() % 100) < 10) {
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
            
            usleep(50000); // Piccola pausa tra clienti
        }
        
        if (!in_pausa) {
            wait_semaphore(semid, SEM_SHM);
            shm->postazioni_cassa_libere++;
            signal_semaphore(semid, SEM_SHM);
            signal_semaphore(semid, SEM_POSTAZIONI_CASSA);
        }
        
        usleep(100000);
    }
    
    printf("Operatore cassa %d: terminato dopo %d clienti serviti\n", getpid(), clienti_serviti);
    cleanup();
    return 0;
}