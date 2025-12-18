#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/msg.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>


#include "../include/config.h"
#include "../include/shared_memory.h"
#include "../include/semafori.h"
#include "../include/message_queue.h"
#include "../include/stazioni.h"
#include "../include/utils.h"

SharedData* shm;
int semid;
int msgid;
Config config;
Config menu_config;  // Config separato per menu

void cleanup() {
    detach_shared_memory(shm);
}

void handle_signal(int sig) {
    (void)sig;
    cleanup();
    exit(0);
}

int leggi_menu_utente(const char* filename, Config* menu_cfg) {
    // Inizializza struttura menu
    menu_cfg->num_primi = 0;
    menu_cfg->num_secondi = 0;
    menu_cfg->num_caffe = 0;
    
    for (int i = 0; i < 10; i++) {
        menu_cfg->primi_nomi[i][0] = '\0';
        menu_cfg->secondi_nomi[i][0] = '\0';
        menu_cfg->caffe_nomi[i][0] = '\0';
    }
    
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Utente %d: ERRORE - file menu.txt non trovato\n", getpid());
        return -1;
    }
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        // Rimuovi newline
        line[strcspn(line, "\n")] = '\0';
        
        // Salta commenti e linee vuote
        if (line[0] == '#' || line[0] == '\0') continue;
        
        char* sep = strchr(line, '=');
        if (!sep) continue;
        
        *sep = '\0';
        char* key = line;
        char* value = sep + 1;
        
        // Pulisci spazi
        char* end_key = key + strlen(key) - 1;
        while (end_key > key && isspace(*end_key)) *end_key-- = '\0';
        while (*value && isspace(*value)) value++;
        
        if (strcmp(key, "PRIMI") == 0) {
            menu_cfg->num_primi = atoi(value);
            printf("Utente %d: menu contiene %d primi\n", getpid(), menu_cfg->num_primi);
        } 
        else if (strcmp(key, "SECONDI") == 0) {
            menu_cfg->num_secondi = atoi(value);
            printf("Utente %d: menu contiene %d secondi\n", getpid(), menu_cfg->num_secondi);
        }
        else if (strcmp(key, "CAFFEE") == 0) {
            menu_cfg->num_caffe = atoi(value);
            printf("Utente %d: menu contiene %d tipi di caffè\n", getpid(), menu_cfg->num_caffe);
        }
        else if (strncmp(key, "PRIMO_", 6) == 0) {
            int index = atoi(key + 6) - 1;
            if (index >= 0 && index < 10) {
                strncpy(menu_cfg->primi_nomi[index], value, 49);
                menu_cfg->primi_nomi[index][49] = '\0';
            }
        }
        else if (strncmp(key, "SECONDO_", 8) == 0) {
            int index = atoi(key + 8) - 1;
            if (index >= 0 && index < 10) {
                strncpy(menu_cfg->secondi_nomi[index], value, 49);
                menu_cfg->secondi_nomi[index][49] = '\0';
            }
        }
        else if (strncmp(key, "CAFFEE_", 7) == 0) {
            int index = atoi(key + 7) - 1;
            if (index >= 0 && index < 10) {
                strncpy(menu_cfg->caffe_nomi[index], value, 49);
                menu_cfg->caffe_nomi[index][49] = '\0';
            }
        }
    }
    
    fclose(file);
    
    // Verifica requisiti minimi
    if (menu_cfg->num_primi < 2) {
        printf("Utente %d: AVVISO - menu deve avere almeno 2 primi, trovati %d\n", getpid(), menu_cfg->num_primi);
        menu_cfg->num_primi = 2; // Fallback
    }
    if (menu_cfg->num_secondi < 2) {
        printf("Utente %d: AVVISO - menu deve avere almeno 2 secondi, trovati %d\n", getpid(), menu_cfg->num_secondi);
        menu_cfg->num_secondi = 2; // Fallback
    }
    if (menu_cfg->num_caffe < 4) {
        printf("Utente %d: AVVISO - menu deve avere almeno 4 caffè, trovati %d\n", getpid(), menu_cfg->num_caffe);
        menu_cfg->num_caffe = 4; // Fallback
    }
    
    return 0;
}

typedef struct {
    int scelta_primo;
    int scelta_secondo;
    int scelta_caffe;
    int vuole_primo;
    int vuole_secondo;
    int vuole_caffe;
} MenuScelto;

MenuScelto scegli_menu_utente(Config* menu_cfg) {
    MenuScelto menu;
    
    srand(time(NULL) ^ getpid() ^ clock());
    
    // Requisito: almeno un primo e un secondo (PDF 5.5)
    // 80% sceglie primo+secondo, 20% solo primo O solo secondo
    int probabilita_completo = 80;
    
    if (rand() % 100 < probabilita_completo) {
        menu.vuole_primo = 1;
        menu.vuole_secondo = 1;
    } else {
        if (rand() % 2 == 0) {
            menu.vuole_primo = 1;
            menu.vuole_secondo = 0;
        } else {
            menu.vuole_primo = 0;
            menu.vuole_secondo = 1;
        }
    }
    
    // 60% sceglie caffè/dolce
    menu.vuole_caffe = (rand() % 100 < 60) ? 1 : 0;
    
    // Scegli piatti specifici dal menu
    if (menu.vuole_primo && menu_cfg->num_primi > 0) {
        menu.scelta_primo = rand() % menu_cfg->num_primi;
        printf("Utente %d: sceglie primo '%s' (indice %d)\n", 
               getpid(), menu_cfg->primi_nomi[menu.scelta_primo], menu.scelta_primo);
    }
    
    if (menu.vuole_secondo && menu_cfg->num_secondi > 0) {
        menu.scelta_secondo = rand() % menu_cfg->num_secondi;
        printf("Utente %d: sceglie secondo '%s' (indice %d)\n", 
               getpid(), menu_cfg->secondi_nomi[menu.scelta_secondo], menu.scelta_secondo);
    }
    
    if (menu.vuole_caffe && menu_cfg->num_caffe > 0) {
        menu.scelta_caffe = rand() % menu_cfg->num_caffe;
        printf("Utente %d: sceglie caffè '%s' (indice %d)\n", 
               getpid(), menu_cfg->caffe_nomi[menu.scelta_caffe], menu.scelta_caffe);
    }
    
    return menu;
}

int visita_stazione(int tipo_stazione, int sem_stazione, const char* nome_stazione, int piatto_scelto, int alternativo) {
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
    
    printf("Utente %d: in arrivo alla stazione %s (piatto scelto: %d, alternativo: %d)\n", 
           getpid(), nome_stazione, piatto_scelto, alternativo);
    
    double start_time = get_current_time();
    int tentativi = 0;
    int postazione_ottenuta = 0;
    const int max_tentativi = 15;  // Aumentato per maggiore tolleranza
    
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
        usleep(100000); // 0.1 secondi tra tentativi
    }
    
    if (!postazione_ottenuta) {
        printf("Utente %d: TIMEOUT stazione %s dopo %d tentativi\n", 
               getpid(), nome_stazione, tentativi);
        
        wait_semaphore(semid, SEM_STATISTICHE);
        switch(tipo_stazione) {
            case 0: shm->utenti_in_coda_primi--; break;
            case 1: shm->utenti_in_coda_secondi--; break;
            case 2: shm->utenti_in_coda_coffee--; break;
            case 3: shm->utenti_in_coda_cassa--; break;
        }
        signal_semaphore(semid, SEM_STATISTICHE);
        
        return 0;
    }
    
    int servito = 0;
    
    // Invio richiesta a operatore (solo per stazioni cibo)
    if (tipo_stazione != 3) {  // Non per la cassa
        MessaggioPiatto richiesta;
        
        switch(tipo_stazione) {
            case 0: 
                richiesta.mtype = MSG_TYPE_PRIMO;
                break;
            case 1:
                richiesta.mtype = MSG_TYPE_SECONDO;
                break;
            case 2: 
                richiesta.mtype = MSG_TYPE_COFFEE;
                break;
        }
        
        richiesta.pid_utente = getpid();
        richiesta.piatto_scelto = piatto_scelto;
        richiesta.alternativo = alternativo;
        
        printf("Utente %d: invia richiesta a %s: piatto %d, alternativo %d\n", 
               getpid(), nome_stazione, piatto_scelto, alternativo);
        
        // Invia la richiesta
        if (msgsnd(msgid, &richiesta, sizeof(MessaggioPiatto) - sizeof(long), 0) == -1) {
            printf("Utente %d: ERRORE invio richiesta %s: %s\n", 
                   getpid(), nome_stazione, strerror(errno));
            
            // Libera postazione e aggiorna statistiche
            signal_semaphore(semid, sem_stazione);
            wait_semaphore(semid, SEM_STATISTICHE);
            switch(tipo_stazione) {
                case 0: shm->utenti_in_coda_primi--; break;
                case 1: shm->utenti_in_coda_secondi--; break;
                case 2: shm->utenti_in_coda_coffee--; break;
                case 3: shm->utenti_in_coda_cassa--; break;
            }
            signal_semaphore(semid, SEM_STATISTICHE);
            
            return 0;
        }
        
        printf("Utente %d: richiesta %s inviata con successo!\n", getpid(), nome_stazione);
    }
    
    // Simulazione tempo attesa per servizio
    switch(tipo_stazione) {
        case 0: 
            simulate_work(config.AVG_SRVC_PRIMI, 30);  
            break;
        case 1: 
            simulate_work(config.AVG_SRVC_MAIN_COURSE, 30);
            break;
        case 2: 
            simulate_work(config.AVG_SRVC_COFFEE, 20);
            break;
        case 3: 
            simulate_work(config.AVG_SRVC_CASSA, 15);
            break;
    }
    
    // Verifica se il piatto è stato servito
    if (tipo_stazione != 3) {  // Non per la cassa
        if (tipo_stazione == 0 || tipo_stazione == 1) {
            // Per primi e secondi, verifica se ci sono ancora porzioni
            wait_semaphore(semid, SEM_SHM);
            
            int porzioni_totali = 0;
            int* porzioni_array = (tipo_stazione == 0) ? shm->porzioni_primi : shm->porzioni_secondi;
            int num_piatti = (tipo_stazione == 0) ? config.num_primi : config.num_secondi;
            
            for (int i = 0; i < num_piatti; i++) {
                porzioni_totali += porzioni_array[i];
            }
            
            signal_semaphore(semid, SEM_SHM);
            
            if (porzioni_totali > 0) {
                servito = 1;
                printf("Utente %d: %s servito (porzioni rimaste: %d)\n", 
                       getpid(), nome_stazione, porzioni_totali - 1);
            } else {
                servito = 0;
                printf("Utente %d: %s non servito (esaurito)\n", getpid(), nome_stazione);
            }
        } else { // Coffee
            servito = 1; // Coffee è sempre disponibile
            printf("Utente %d: coffee/dolce servito\n", getpid());
        }
    } else { // Cassa
        servito = 1;
        printf("Utente %d: pagamento completato\n", getpid());
    }
    
    // Statistiche tempo attesa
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
    
    // Rimuovi dalla coda
    switch(tipo_stazione) {
        case 0: shm->utenti_in_coda_primi--; break;
        case 1: shm->utenti_in_coda_secondi--; break;
        case 2: shm->utenti_in_coda_coffee--; break;
        case 3: shm->utenti_in_coda_cassa--; break;
    }
    
    if (servito && tipo_stazione != 3) {
        // Aggiorna contatori piatti
        if (tipo_stazione == 0) {
            shm->piatti_primi_totali++;
            shm->piatti_primi_giornata++;
        } else if (tipo_stazione == 1) {
            shm->piatti_secondi_totali++;
            shm->piatti_secondi_giornata++;
        } else if (tipo_stazione == 2) {
            shm->piatti_coffee_totali++;
            shm->piatti_coffee_giornata++;
        }
    }
    
    signal_semaphore(semid, SEM_STATISTICHE);
    
    // Libera postazione
    signal_semaphore(semid, sem_stazione);
    printf("Utente %d: postazione %s liberata\n", getpid(), nome_stazione);
    
    return servito;
}

int main(int argc, char* argv[]) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    const char* config_path;
    if (argc > 1) {
        config_path = argv[1];
    } else {
        config_path = "config/config_timeout.conf";
    }
    
    if (load_config(config_path, &config) == -1) {
        printf("Utente %d: errore caricamento configurazione\n", getpid());
        exit(1);
    }
    
    // Leggi il menu
    if (leggi_menu_utente("config/menu.txt", &menu_config) == -1) {
        printf("Utente %d: usando menu di default\n", getpid());
        // Valori di default
        menu_config.num_primi = 2;
        menu_config.num_secondi = 2;
        menu_config.num_caffe = 4;
        
        strcpy(menu_config.primi_nomi[0], "Pasta al pomodoro");
        strcpy(menu_config.primi_nomi[1], "Risotto ai funghi");
        
        strcpy(menu_config.secondi_nomi[0], "Pollo arrosto");
        strcpy(menu_config.secondi_nomi[1], "Salmone al forno");
        
        strcpy(menu_config.caffe_nomi[0], "Caffè normale");
        strcpy(menu_config.caffe_nomi[1], "Caffè macchiato");
        strcpy(menu_config.caffe_nomi[2], "Caffè decaffeinato");
        strcpy(menu_config.caffe_nomi[3], "Caffè ginseng");
    }
    
    shm = attach_shared_memory();
    semid = semget(SEM_KEY, NUM_SEMAFORI, 0644);
    msgid = msgget(MSG_KEY, 0644);
    
    if (!shm || semid == -1 || msgid == -1) {
        printf("Utente %d: errore risorse IPC\n", getpid());
        exit(1);
    }
    
    printf("UTENTE %d CREATO - Menu disponibile: %d primi, %d secondi, %d caffè\n", 
           getpid(), menu_config.num_primi, menu_config.num_secondi, menu_config.num_caffe);
    
    // Attesa che la simulazione inizi completamente
    int attesa_massima = 10;  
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
            usleep(100000); 
        }
        
        if (!shm->simulazione_attiva || shm->giorno_corrente > giorno) {
            break; // Simulazione terminata o saltata giorno
        }
        
        printf("\n=== UTENTE %d: INIZIA GIORNATA %d ===\n", getpid(), giorno);
        
        // Scegli il menu per oggi
        MenuScelto menu = scegli_menu_utente(&menu_config);
        
        printf("Utente %d menu giorno %d:\n", getpid(), giorno);
        if (menu.vuole_primo) 
            printf("  - Primo: %s (indice %d)\n", menu_config.primi_nomi[menu.scelta_primo], menu.scelta_primo);
        if (menu.vuole_secondo) 
            printf("  - Secondo: %s (indice %d)\n", menu_config.secondi_nomi[menu.scelta_secondo], menu.scelta_secondo);
        if (menu.vuole_caffe) 
            printf("  - Caffè: %s (indice %d)\n", menu_config.caffe_nomi[menu.scelta_caffe], menu.scelta_caffe);
        
        int pasti_ottenuti = 0;
        int primi_ottenuti = 0;
        int secondi_ottenuti = 0;
        int coffee_ottenuti = 0;
        
        // Visita stazioni in ordine logico
        if (menu.vuole_primo) {
            printf("Utente %d giorno %d: tentativo accesso PRIMI\n", getpid(), giorno);
            int alternativo = (menu.scelta_primo + 1) % menu_config.num_primi;
            if (visita_stazione(0, SEM_POSTAZIONI_PRIMI, "PRIMI", menu.scelta_primo, alternativo)) {
                pasti_ottenuti++;
                primi_ottenuti++;
            }
        }
        
        if (menu.vuole_secondo && shm->simulazione_attiva) {
            printf("Utente %d giorno %d: tentativo accesso SECONDI\n", getpid(), giorno);
            int alternativo = (menu.scelta_secondo + 1) % menu_config.num_secondi;
            if (visita_stazione(1, SEM_POSTAZIONI_SECONDI, "SECONDI", menu.scelta_secondo, alternativo)) {
                pasti_ottenuti++;
                secondi_ottenuti++;
            }
        }
        
        if (menu.vuole_caffe && shm->simulazione_attiva) {
            printf("Utente %d giorno %d: tentativo accesso COFFEE\n", getpid(), giorno);
            int alternativo = (menu.scelta_caffe + 1) % menu_config.num_caffe;
            if (visita_stazione(2, SEM_POSTAZIONI_COFFEE, "COFFEE", menu.scelta_caffe, alternativo)) {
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
                simulate_work(pasti_ottenuti * 2, 10); // 2 secondi per piatto
                
                // Libera tavolo
                wait_semaphore(semid, SEM_SHM);
                shm->tavoli_liberi++;
                int nuovi_tavoli_liberi = shm->tavoli_liberi;
                signal_semaphore(semid, SEM_SHM);
                
                printf("Utente %d giorno %d ha finito di mangiare (tavoli liberi: %d)\n", 
                    getpid(), giorno, nuovi_tavoli_liberi);
            } else {
                signal_semaphore(semid, SEM_SHM);
                signal_semaphore(semid, SEM_TAVOLI);
                printf("Utente %d giorno %d: nessun tavolo disponibile, mangia in piedi\n", 
                       getpid(), giorno);
            }

            usleep(200000);
            
            // Invia messaggio di pagamento
            printf("Utente %d giorno %d: procede alla cassa\n", getpid(), giorno);
            MessaggioPagamento msg;
            msg.mtype = MSG_TYPE_PAGAMENTO;
            msg.pid_utente = getpid();
            msg.num_primi = primi_ottenuti;
            msg.num_secondi = secondi_ottenuti;
            msg.num_coffee = coffee_ottenuti;
            
            msg.importo = (primi_ottenuti * config.PRICE_PRIMI) + 
                          (secondi_ottenuti * config.PRICE_SECONDI) + 
                          (coffee_ottenuti * config.PRICE_COFFEE);
            
            printf("Utente %d: invio pagamento: €%.2f (P:%d, S:%d, C:%d)\n",
                   getpid(), msg.importo, msg.num_primi, msg.num_secondi, msg.num_coffee);
            
            // Invia il messaggio (bloccante)
            if (msgsnd(msgid, &msg, sizeof(MessaggioPagamento) - sizeof(long), 0) == -1) {
                printf("Utente %d: errore invio messaggio cassa: %s\n", getpid(), strerror(errno));
            } else {
                printf("Utente %d: pagamento inviato con successo\n", getpid());
                
                // Va in cassa
                if (visita_stazione(3, SEM_POSTAZIONI_CASSA, "CASSA", 0, 0)) {
                    wait_semaphore(semid, SEM_STATISTICHE);
                    shm->utenti_serviti_totali++;
                    shm->utenti_serviti_giornata++;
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
        
        printf("=== UTENTE %d: TERMINATA GIORNATA %d ===\n", getpid(), giorno);
        wait_semaphore(semid, SEM_STATISTICHE);
        shm->utenti_completati_giornata++;
        signal_semaphore(semid, SEM_STATISTICHE);

        printf("Utente %d: segnalato completamento giornata %d (%d/%d utenti)\n", 
               getpid(), giorno, shm->utenti_completati_giornata, config.NOF_USERS);
        
        // Breve pausa tra giorni
        if (giorno < config.SIM_DURATION) {
            usleep(200000);  
        }
    }
    
    printf("\n=== UTENTE %d: TERMINATO dopo %d giorni ===\n", getpid(), config.SIM_DURATION);
    cleanup();
    return 0;
}
