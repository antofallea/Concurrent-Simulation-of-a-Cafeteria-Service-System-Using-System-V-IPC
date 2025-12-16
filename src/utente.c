#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/msg.h>
#include <string.h>
#include "../include/config.h"
#include "../include/shared_memory.h"
#include "../include/semafori.h"
#include "../include/message_queue.h"
#include "../include/stazioni.h"
#include "../include/utils.h"
#include <errno.h>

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

int scegli_menu() {
    int menu_scelto = 0;
    
    // 80% sceglie primo+secondo, 20% solo uno dei due
    if (rand() % 100 < 80) {
        menu_scelto |= 1; // Primo
        menu_scelto |= 2; // Secondo
    } else if (rand() % 100 < 50) {
        menu_scelto |= 1; // Solo primo
    } else {
        menu_scelto |= 2; // Solo secondo
    }
    
    // 60% sceglie caffè/dolce
    if (rand() % 100 < 60) {
        menu_scelto |= 4; // Caffè/dolce
    }
    
    return menu_scelto;
}

int visita_stazione(int tipo_stazione, int sem_stazione, const char* nome_stazione) {
    if (!shm->simulazione_attiva) {
        return 0;
    }
    wait_semaphore(semid, SEM_STATISTICHE);
        switch(tipo_stazione) {
            case 0: shm->utenti_in_coda_primi++; break;
            case 1: shm->utenti_in_coda_secondi++; break;
            case 2: shm->utenti_in_coda_coffee++; break;
            case 3: shm->utenti_in_coda_cassa++; break;
        }
    signal_semaphore(semid, SEM_STATISTICHE);
    printf("Utente %d: in arrivo alla stazione %s\n", getpid(), nome_stazione);
    
    // DEBUG: Stampa semaforo prima del tentativo
    int val_iniziale = semctl(semid, sem_stazione, GETVAL);
    printf("Utente %d: semaforo %s valore iniziale = %d\n", getpid(), nome_stazione, val_iniziale);
    
    double start_time = get_current_time();
    int tentativi = 0;
    int postazione_ottenuta = 0;
    const int max_tentativi = 10;  // Ridotto per test
    
    while (tentativi < max_tentativi && shm->simulazione_attiva && !postazione_ottenuta) {
        struct sembuf op = {sem_stazione, -1, IPC_NOWAIT};
        if (semop(semid, &op, 1) == 0) {
            postazione_ottenuta = 1;
            printf("Utente %d: POSTAZIONE OTTENUTA alla stazione %s (tentativo %d)\n", 
                   getpid(), nome_stazione, tentativi + 1);
            break;
        }
        
        if (!shm->simulazione_attiva) break;
        
        tentativi++;
        usleep(50000); // Solo 0.05 secondi tra tentativi (più veloce)
    }
    
    if (!postazione_ottenuta) {
        printf("Utente %d: TIMEOUT stazione %s dopo %d tentativi\n", 
               getpid(), nome_stazione, tentativi);
        return 0;
    }
    
    int servito = 0;
    int piatto_scelto = rand() % 3;  // Scegli un piatto casuale (0-2)
    
    // 1. INVIARE LA RICHIESTA ALL'OPERATORE
    MessaggioPiatto richiesta;
    
    switch(tipo_stazione) {
        case 0: // PRIMI
            richiesta.mtype = MSG_TYPE_PRIMO;
            printf("Utente %d: invia richiesta PRIMI (piatto %d)\n", getpid(), piatto_scelto);
            break;
        case 1: // SECONDI
            richiesta.mtype = MSG_TYPE_SECONDO;
            printf("Utente %d: invia richiesta SECONDI (piatto %d)\n", getpid(), piatto_scelto);
            break;
        case 2: // COFFEE
            richiesta.mtype = MSG_TYPE_COFFEE;
            printf("Utente %d: invia richiesta COFFEE (piatto %d)\n", getpid(), piatto_scelto);
            break;
        case 3: // CASSA - qui non inviamo richiesta
            break;
    }
    
    if (tipo_stazione != 3) {  // Non inviare per la cassa
        richiesta.pid_utente = getpid();
        richiesta.piatto_scelto = piatto_scelto;
        richiesta.alternativo = (piatto_scelto + 1) % 3;
        
        printf("Utente %d: DEBUG - prima di msgsnd per %s\n", getpid(), nome_stazione);
        
        // Invia la richiesta in modo BLOCCANTE per assicurarsi che arrivi
        if (msgsnd(msgid, &richiesta, sizeof(MessaggioPiatto) - sizeof(long), 0) == -1) {
            printf("Utente %d: ERRORE invio richiesta %s: %s\n", 
                   getpid(), nome_stazione, strerror(errno));
            
            // Libera postazione e esci
            signal_semaphore(semid, sem_stazione);
            return 0;
        }
        
        printf("Utente %d: richiesta %s INVIATA con successo!\n", getpid(), nome_stazione);
    }
    
    // 2. SIMULA TEMPO DI ATTESA PER IL SERVIZIO
    switch(tipo_stazione) {
        case 0: // PRIMI
            simulate_work(config.AVG_SRVC_PRIMI, 30);  // Più breve per test
            break;
        case 1: // SECONDI
            simulate_work(config.AVG_SRVC_MAIN_COURSE, 30);
            break;
        case 2: // COFFEE
            simulate_work(config.AVG_SRVC_COFFEE, 20);
            break;
        case 3: // CASSA
            simulate_work(config.AVG_SRVC_CASSA, 15);
            break;
    }
    
    // 3. VERIFICA SE IL PIATTO È STATO SERVITO (semplificato)
    if (tipo_stazione != 3) {  // Non per la cassa
        // Per primi e secondi, verifica se ci sono ancora porzioni
        if (tipo_stazione == 0 || tipo_stazione == 1) {
            wait_semaphore(semid, SEM_SHM);
            
            int porzioni_totali = 0;
            if (tipo_stazione == 0) { // PRIMI
                for (int i = 0; i < config.num_primi; i++) {
                    porzioni_totali += shm->porzioni_primi[i];
                }
            } else { // SECONDI
                for (int i = 0; i < config.num_secondi; i++) {
                    porzioni_totali += shm->porzioni_secondi[i];
                }
            }
            
            signal_semaphore(semid, SEM_SHM);
            
            if (porzioni_totali > 0) {
                servito = 1;
                printf("Utente %d: %s servito (porzioni rimaste: %d)\n", 
                       getpid(), nome_stazione, porzioni_totali - 1);
                
                // Aggiorna statistiche
                wait_semaphore(semid, SEM_STATISTICHE);
                if (tipo_stazione == 0) {
                    shm->piatti_primi_totali++;
                    shm->piatti_primi_giornata++;
                } else {
                    shm->piatti_secondi_totali++;
                    shm->piatti_secondi_giornata++;
                }
                signal_semaphore(semid, SEM_STATISTICHE);
            } else {
                servito = 0;
                printf("Utente %d: %s non servito (esaurito)\n", getpid(), nome_stazione);
            }
        } else { // COFFEE - sempre disponibile
            servito = 1;
            printf("Utente %d: coffee/dolce servito\n", getpid());
            
            // Aggiorna statistiche
            wait_semaphore(semid, SEM_STATISTICHE);
            shm->piatti_coffee_totali++;
            shm->piatti_coffee_giornata++;
            signal_semaphore(semid, SEM_STATISTICHE);
        }
    } else { // CASSA - sempre servito
        servito = 1;
        printf("Utente %d: pagamento completato\n", getpid());
    }
    
    // 4. STATISTICHE TEMPO ATTESA
    double wait_time = get_current_time() - start_time;
    wait_semaphore(semid, SEM_STATISTICHE);
    shm->tempo_attesa_totale += wait_time;
    shm->count_attese++;
    
    switch(tipo_stazione) {
        case 0: shm->tempo_attesa_primi += wait_time; break;
        case 1: shm->tempo_attesa_secondi += wait_time; break;
        case 2: shm->tempo_attesa_coffee += wait_time; break;
        case 3: shm->tempo_attesa_cassa += wait_time; break;
    }
    signal_semaphore(semid, SEM_STATISTICHE);
    wait_semaphore(semid, SEM_STATISTICHE);
    switch(tipo_stazione) {
        case 0: shm->utenti_in_coda_primi--; break;
        case 1: shm->utenti_in_coda_secondi--; break;
        case 2: shm->utenti_in_coda_coffee--; break;
        case 3: shm->utenti_in_coda_cassa--; break;
    }
    signal_semaphore(semid, SEM_STATISTICHE);
    
    // 5. LIBERA POSTAZIONE
    signal_semaphore(semid, sem_stazione);
    printf("Utente %d: postazione %s liberata\n", getpid(), nome_stazione);
    
    return servito;
}

int main(int argc, char* argv[]) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    const char* config_path = (argc > 1) ? argv[1] : "config/config_timeout.conf";
    if (load_config(config_path, &config) == -1) {
        printf("Utente %d: errore caricamento configurazione\n", getpid());
        exit(1);
    }
    
    shm = attach_shared_memory();
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    msgid = msgget(MSG_KEY, 0644);
    
    if (!shm || semid == -1 || msgid == -1) {
        printf("Utente %d: errore risorse IPC\n", getpid());
        exit(1);
    }
    
    srand(time(NULL) ^ getpid());
    printf("UTENTE %d CREATO\n", getpid());
    
    // Attesa che la simulazione inizi completamente
    int attesa_massima = 10;  // Ridotto per test
    while (attesa_massima > 0 && (shm->giorno_corrente == 0 || !shm->simulazione_attiva)) {
        sleep(1);
        attesa_massima--;
    }
    
    if (shm->giorno_corrente == 0 || !shm->simulazione_attiva) {
        printf("Utente %d: simulazione non iniziata - terminazione\n", getpid());
        cleanup();
        exit(0);
    }
    
    printf("Utente %d: in attesa giorni simulazione...\n", getpid());
    
    
    for (int giorno = 1; giorno <= config.SIM_DURATION && shm->simulazione_attiva; giorno++) {
        
        // Aspetta che il giorno corrente sia quello target
        while (shm->simulazione_attiva && shm->giorno_corrente < giorno) {
            usleep(100000); // 0.1 secondi
        }
        
        if (!shm->simulazione_attiva || shm->giorno_corrente > giorno) {
            break; // Simulazione terminata o saltata giorno
        }
        
        printf("UTENTE %d: INIZIA GIORNATA %d\n", getpid(), giorno);
        
        // Scegli menu per questo giorno
        int menu = scegli_menu();
        printf("Utente %d menu giorno %d: %s%s%s\n", getpid(), giorno,
               (menu & 1) ? "PRIMO " : "",
               (menu & 2) ? "SECONDO " : "",
               (menu & 4) ? "CAFFE " : "");
        
        int pasti_ottenuti = 0;
        int primi_ottenuti = 0;
        int secondi_ottenuti = 0;
        int coffee_ottenuti = 0;
        
        
        // Visita stazioni in ordine logico
        if (menu & 1) {
            printf("Utente %d giorno %d: tentativo accesso PRIMI\n", getpid(), giorno);
            if (visita_stazione(0, SEM_POSTAZIONI_PRIMI, "PRIMI")) {
                pasti_ottenuti++;
                primi_ottenuti++;
            }
        }
        
        if (menu & 2 && shm->simulazione_attiva) {
            printf("Utente %d giorno %d: tentativo accesso SECONDI\n", getpid(), giorno);
            if (visita_stazione(1, SEM_POSTAZIONI_SECONDI, "SECONDI")) {
                pasti_ottenuti++;
                secondi_ottenuti++;
            }
        }
        
        if (menu & 4 && shm->simulazione_attiva) {
            printf("Utente %d giorno %d: tentativo accesso COFFEE\n", getpid(), giorno);
            if (visita_stazione(2, SEM_POSTAZIONI_COFFEE, "COFFEE")) {
                pasti_ottenuti++;
                coffee_ottenuti++;
            }
        }
        
        printf("Utente %d giorno %d: ottenuti %d pasti (%d primi, %d secondi, %d coffee)\n", 
               getpid(), giorno, pasti_ottenuti, primi_ottenuti, secondi_ottenuti, coffee_ottenuti);
        
        // Vai alla cassa solo se hai ottenuto almeno un piatto
        if (pasti_ottenuti > 0 && shm->simulazione_attiva) {
            // Cerca tavolo
            printf("Utente %d giorno %d: cerca tavolo...\n", getpid(), giorno);
            wait_semaphore(semid, SEM_TAVOLI);
            wait_semaphore(semid, SEM_SHM);

            if (shm->tavoli_liberi > 0) {
                shm->tavoli_liberi--;
                int tavoli_rimanenti = shm->tavoli_liberi;
                signal_semaphore(semid, SEM_SHM);
                signal_semaphore(semid, SEM_TAVOLI);
                
                printf("Utente %d giorno %d si siede a tavolo (tavoli rimanenti: %d)\n", 
                    getpid(), giorno, tavoli_rimanenti);
                
                // Simula consumo pasto
                sleep(1);
                
                // Libera tavolo
                wait_semaphore(semid, SEM_SHM);
                shm->tavoli_liberi++;
                int nuovi_tavoli_liberi = shm->tavoli_liberi;
                signal_semaphore(semid, SEM_SHM);
                
                printf("Utente %d giorno %d ha finito di mangiare (tavoli liberi: %d)\n", 
                    getpid(), giorno, nuovi_tavoli_liberi);

            }
            // SEMPLIFICAZIONE: Salta tavolo per ora
            //printf("Utente %d giorno %d: mangia in piedi (semplificato)\n", getpid(), giorno);
            usleep(200000); // 0.2 secondi
            
            // Invia messaggio di pagamento
            printf("Utente %d giorno %d: procede alla cassa\n", getpid(), giorno);
            MessaggioPagamento msg;
            msg.mtype = MSG_TYPE_PAGAMENTO;
            msg.pid_utente = getpid();
            msg.num_primi = primi_ottenuti;
            msg.num_secondi = secondi_ottenuti;
            msg.num_coffee = coffee_ottenuti;
            
            // Calcola l'importo
            msg.importo = (primi_ottenuti * config.PRICE_PRIMI) +
                        (secondi_ottenuti * config.PRICE_SECONDI) +
                        (coffee_ottenuti * config.PRICE_COFFEE);
            
            printf("Utente %d: invio pagamento alla coda: €%.2f (P:%d, S:%d, C:%d)\n",
                   getpid(), msg.importo, msg.num_primi, msg.num_secondi, msg.num_coffee);
            
            // Invia il messaggio (bloccante)
            if (msgsnd(msgid, &msg, sizeof(MessaggioPagamento) - sizeof(long), 0) == -1) {
                printf("Utente %d: errore invio messaggio cassa: %s\n", getpid(), strerror(errno));
            } else {
                printf("Utente %d: pagamento inviato con successo\n", getpid());
                
                // Visita la cassa
                if (visita_stazione(3, SEM_POSTAZIONI_CASSA, "CASSA")) {
                    // Aggiorna statistiche utente servito
                    wait_semaphore(semid, SEM_STATISTICHE);
                    shm->utenti_serviti_totali++;
                    shm->utenti_serviti_giornata++;
                    shm->ricavo_totale += msg.importo;
                    shm->ricavo_giornata += msg.importo;
                    signal_semaphore(semid, SEM_STATISTICHE);
                    printf("Utente %d: pagamento completato\n", getpid());
                }
            }
            
            printf("Utente %d: giornata %d completata con successo\n", getpid(), giorno);
            
        } else {
            // Nessun piatto ottenuto
            printf("Utente %d giorno %d: esce senza aver mangiato\n", getpid(), giorno);
            
            wait_semaphore(semid, SEM_STATISTICHE);
            shm->utenti_in_coda_fine_giornata++;
            shm->utenti_non_serviti_totali++;
            shm->utenti_non_serviti_giornata++;
            signal_semaphore(semid, SEM_STATISTICHE);
        }
        
        printf("UTENTE %d: TERMINATA GIORNATA %d\n", getpid(), giorno);
        
        // Breve pausa tra giorni
        if (giorno < config.SIM_DURATION) {
            usleep(200000);  // Ridotto a 0.2 secondi
        }
    }
    
    printf("UTENTE %d: TERMINATO dopo %d giorni\n", getpid(), config.SIM_DURATION);
    cleanup();
    return 0;
}