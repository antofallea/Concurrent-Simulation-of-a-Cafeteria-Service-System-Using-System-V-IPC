#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>
#include <sys/msg.h>
#include <string.h>
#include <ctype.h>
#include "../include/config.h"
#include "../include/shared_memory.h"
#include "../include/semafori.h"
#include "../include/message_queue.h"
#include "../include/stazioni.h"

SharedData* shm;
int semid;
int msgid;
Config config;

double old_totale=0;
double old_primi=0;
double old_secondi=0;
double old_coffe=0;
double old_cassa=0;

// Struttura per configurazione stazioni
typedef struct {
    char nome[20];
    float avg_srvc;
    int indice_originale;
} StazioneConfig;


void cleanup();
void handle_signal(int sig);
void termina_processi_figli();
void reset_semafori_giornalieri(int semid, Config* config);
void stampa_statistiche_giornaliere(int giorno);
void stampa_statistiche_finali(const char* causa_terminazione);
int leggi_config_avg_srvc(const char* filename, float* avg_primi, float* avg_secondi, 
                         float* avg_coffee, float* avg_cassa);
int compara_config(const void* a, const void* b);

void cleanup() {
    printf("\n=== PULIZIA RISORSE ===\n");
    if (shm) detach_shared_memory(shm);
    delete_semaphores();
    delete_message_queue();
    destroy_shared_memory();
}

void handle_signal(int sig) {
    (void)sig;
    printf("\nTerminazione forzata...\n");
    cleanup();
    exit(0);
}

void termina_processi_figli() {
    system("pkill -f operatore_");
    system("pkill -f utente");
    printf("Processi figli terminati\n");
}

void reset_semafori_giornalieri(int semid, Config* config) {
    printf("Reset semafori per nuovo giorno...\n");
    
    struct sembuf ops[4];
    ops[0].sem_num = SEM_POSTAZIONI_PRIMI;
    ops[0].sem_op = config->NOF_WK_SEATS_PRIMI;
    ops[0].sem_flg = 0;
    
    ops[1].sem_num = SEM_POSTAZIONI_SECONDI;
    ops[1].sem_op = config->NOF_WK_SEATS_SECONDI;
    ops[1].sem_flg = 0;
    
    ops[2].sem_num = SEM_POSTAZIONI_COFFEE;
    ops[2].sem_op = config->NOF_WK_SEATS_COFFEE;
    ops[2].sem_flg = 0;
    
    ops[3].sem_num = SEM_POSTAZIONI_CASSA;
    ops[3].sem_op = config->NOF_WK_SEATS_CASSA;
    ops[3].sem_flg = 0;
    
    semop(semid, ops, 4);
    printf("Semafori resettati per nuovo giorno\n");
}

void stampa_statistiche_giornaliere(int giorno) {
    printf("\n=== STATISTICHE GIORNO %d ===\n", giorno);
    printf("Utenti serviti oggi: %d\n", shm->utenti_serviti_giornata);
    printf("Utenti non serviti oggi: %d\n", shm->utenti_non_serviti_giornata);
    printf("Piatti primi distribuiti: %d\n", shm->piatti_primi_giornata);
    printf("Piatti secondi distribuiti: %d\n", shm->piatti_secondi_giornata);
    printf("Piatti coffee distribuiti: %d\n", shm->piatti_coffee_giornata);
    printf("Pause effettuate: %d\n", shm->pause_giornata);
    printf("Ricavo giornaliero: €%.2f\n", shm->ricavo_giornata);
    printf("Tempo di attesa stazione complessivo: %.2f\n", shm->tempo_attesa_totale-old_totale);
    printf("Tempo di attesa stazione primi: %.2f\n", shm->tempo_attesa_primi-old_primi);
    printf("Tempo di attesa stazione secondi: %.2f\n", shm->tempo_attesa_secondi-old_secondi);
    printf("Tempo di attesa stazione coffe: %.2f\n", shm->tempo_attesa_coffee-old_coffe);
    printf("Tempo di attesa stazione cassa: %.2f\n", shm->tempo_attesa_cassa-old_cassa);
    printf("Numero Operatori Attivi in giornata: %d\n",shm->operatori_attivi_giornata);
    printf("Operatori in pausa simultaneamente (massimo consentito): %d/%d\n", 
       shm->operatori_in_pausa, shm->max_operatori_in_pausa);

    old_totale = shm->tempo_attesa_totale;
    old_primi = shm->tempo_attesa_primi;
    old_secondi = shm->tempo_attesa_secondi;
    old_coffe = shm->tempo_attesa_coffee;
    old_cassa = shm->tempo_attesa_cassa;

    shm->utenti_serviti_giornata = 0;
    shm->utenti_non_serviti_giornata = 0;
    shm->pause_giornata = 0;
    shm->ricavo_giornata = 0;
    shm->operatori_attivi_giornata = 0;
    shm->piatti_primi_giornata = 0;
    shm->piatti_secondi_giornata = 0;
    shm->piatti_coffee_giornata = 0;
}

void stampa_statistiche_finali(const char* causa_terminazione) {
    printf("\n=== STATISTICHE FINALI - Terminazione per: %s ===\n", causa_terminazione);
    printf("Utenti serviti totali: %d\n", shm->utenti_serviti_totali);
    printf("Utenti non serviti totali: %d\n", shm->utenti_non_serviti_totali);
    
    if (shm->giorno_corrente > 0) {
        printf("Utenti serviti medi al giorno: %.1f\n", (double)shm->utenti_serviti_totali / shm->giorno_corrente);
        printf("Utenti non serviti medi al giorno: %.1f\n", (double)shm->utenti_non_serviti_totali / shm->giorno_corrente);
    }
    
    printf("Piatti primi totali: %d\n", shm->piatti_primi_totali);
    printf("Piatti secondi totali: %d\n", shm->piatti_secondi_totali);
    printf("Piatti coffee totali: %d\n", shm->piatti_coffee_totali);
    printf("Ricavo totale: €%.2f\n", shm->ricavo_totale);
    printf("Pause Totali %d\n",shm->pause_totali);
    printf("Ricavo medio per giornata: €%.2f\n", shm->ricavo_totale/config.SIM_DURATION);
    printf("Tempo di attesa complessivo totale: %.2f\n", shm->tempo_attesa_totale);
    printf("Operatori attivi totali: %d\n", shm->operatori_attivi_totali);
    printf("Tempo di attesa stazione primi: %.2f\n", shm->tempo_attesa_primi);
    printf("Tempo di attesa stazione secondi: %.2f\n", shm->tempo_attesa_secondi);
    printf("Tempo di attesa stazione coffe: %.2f\n", shm->tempo_attesa_coffee);
    printf("Tempo di attesa stazione cassa: %.2f\n", shm->tempo_attesa_cassa);
    
    int tot = 0;
    printf("Porzioni Primi Avanzati: ");
    for (int i = 0; i < config.num_primi; i++) {
        printf("%d ", shm->porzioni_primi[i]);
        tot += shm->porzioni_primi[i];
    }
    printf("\n");

    printf("Porzioni Secondi Avanzati: ");
    for (int i = 0; i < config.num_secondi; i++) {
        printf("%d ", shm->porzioni_secondi[i]);
        tot += shm->porzioni_secondi[i];
    }
    printf("\n");
    printf("Porzioni avanzate in totale: %d \n",tot);
    printf("Numero di piatti avanzati in media al giorno %d \n",tot/shm->giorno_corrente);
    printf("Limite operatori in pausa simultaneamente: %d\n", shm->max_operatori_in_pausa);
   

}

// Funzione per leggere i valori di configurazione AVG_SRVC
int leggi_config_avg_srvc(const char* filename, float* avg_primi, float* avg_secondi, 
                         float* avg_coffee, float* avg_cassa) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("File config.txt non trovato, uso valori di default\n");
        // Valori di default come specificato
        *avg_primi = 2.0;
        *avg_secondi = 3.0;
        *avg_coffee = 1.0;
        *avg_cassa = 1.5;
        return 0; 
    }
    
    // Valori di default
    *avg_primi = 2.0;
    *avg_secondi = 3.0;
    *avg_coffee = 1.0;
    *avg_cassa = 1.5;
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        // Rimuovi spazi all'inizio
        char* p = line;
        while (*p && isspace(*p)) p++;
        
        // Salta commenti e linee vuote
        if (*p == '#' || *p == '\0' || *p == '\n') continue;
        
        // Trova '='
        char* equal_sign = strchr(p, '=');
        if (!equal_sign) continue;
        
        *equal_sign = '\0';
        char* key = p;
        char* value = equal_sign + 1;
        
        // Pulisci key (rimuovi spazi alla fine)
        char* end_key = key + strlen(key) - 1;
        while (end_key > key && isspace(*end_key)) {
            *end_key = '\0';
            end_key--;
        }
        
        // Pulisci value (rimuovi spazi all'inizio e alla fine)
        while (*value && isspace(*value)) value++;
        char* end_value = value + strlen(value) - 1;
        while (end_value > value && isspace(*end_value)) {
            *end_value = '\0';
            end_value--;
        }
        
        // Assegna valori
        if (strcmp(key, "AVG_SRVC_PRIMI") == 0) {
            *avg_primi = atof(value);
        } else if (strcmp(key, "AVG_SRVC_MAIN_COURSE") == 0) {
            *avg_secondi = atof(value);
        } else if (strcmp(key, "AVG_SRVC_COFFEE") == 0) {
            *avg_coffee = atof(value);
        } else if (strcmp(key, "AVG_SRVC_CASSA") == 0) {
            *avg_cassa = atof(value);
        }
    }
    
    fclose(file);
    return 0;
}

// Funzione di confronto per ordinamento decrescente
int compara_config(const void* a, const void* b) {
    StazioneConfig* sa = (StazioneConfig*)a;
    StazioneConfig* sb = (StazioneConfig*)b;
    
    if (sb->avg_srvc > sa->avg_srvc) return 1;
    if (sb->avg_srvc < sa->avg_srvc) return -1;
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("Usage: %s <config_file>\n", argv[0]);
        exit(1);
    }
    
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    printf("=== INIZIALIZZAZIONE MENSA 'OASI DEL GOLFO' ===\n");
    
    if (load_config(argv[1], &config) == -1) {
        printf("ERRORE: Impossibile caricare configurazione\n");
        exit(1);
    }
    
    if (load_menu("config/menu.txt", &config) == -1) {
        printf("Usando menu di default\n");
    }
    
    printf("Creazione risorse IPC...\n");
    shm = attach_shared_memory();
    if (!shm) {
        printf("ERRORE: Impossibile creare shared memory\n");
        exit(1);
    }
    
    semid = create_semaphores();
    if (semid == -1) {
        printf("ERRORE: Impossibile creare semafori\n");
        cleanup();
        exit(1);
    }
    
    msgid = create_message_queue();
    if (msgid == -1) {
        printf("ERRORE: Impossibile creare message queue\n");
        cleanup();
        exit(1);
    }
    
    printf("Risorse IPC create con successo\n");
    
    printf("Inizializzazione memoria condivisa...\n");
    inizializza_stazioni(&config, shm);
    // Inizializza controllo pause
    shm->operatori_in_pausa = 0;

    // Calcola max operatori in pausa: tutti tranne 1 (almeno 1 operatore attivo)
    shm->max_operatori_in_pausa = config.NOF_WORKERS - 1;
    // Garantisce almeno 1 operatore può andare in pausa (se NOF_WORKERS > 1)
    if (shm->max_operatori_in_pausa < 1) {
        shm->max_operatori_in_pausa = 1;
    }
    printf("Controllo pause: max %d operatori possono essere in pausa contemporaneamente\n", shm->max_operatori_in_pausa);
    printf("=== CONFIGURAZIONE ===\n");
    printf("SIM_DURATION: %d giorni\n", config.SIM_DURATION);
    printf("NOF_WORKERS: %d operatori\n", config.NOF_WORKERS);
    printf("NOF_USERS: %d utenti\n", config.NOF_USERS);
    printf("Menu: %d primi, %d secondi, %d caffe\n", 
           config.num_primi, config.num_secondi, config.num_caffe);
    
    // Leggi la configurazione dei tempi medi
    float avg_primi, avg_secondi, avg_coffee, avg_cassa;
    if (leggi_config_avg_srvc("config.txt", &avg_primi, &avg_secondi, &avg_coffee, &avg_cassa) != 0) {
        printf("Errore lettura config.txt, uso valori di default\n");
    }
    
    printf("Tempi medi di servizio letti da config.txt:\n");
    printf("  PRIMI: %.1f\n", avg_primi);
    printf("  SECONDI: %.1f\n", avg_secondi);
    printf("  COFFEE: %.1f\n", avg_coffee);
    printf("  CASSA: %.1f\n", avg_cassa);
    printf("\n");
    
    // Crea array di configurazione per le stazioni
    StazioneConfig configs[4] = {
        {"primi", avg_primi, 0},
        {"secondi", avg_secondi, 1},
        {"coffee", avg_coffee, 2},
        {"cassa", avg_cassa, 3}
    };
    
    // Ordina per avg_srvc decrescente
    qsort(configs, 4, sizeof(StazioneConfig), compara_config);
    
    printf("Ordine di priorità per assegnazione operatori:\n");
    for (int i = 0; i < 4; i++) {
        printf("%d. %s (avg_srvc: %.1f)\n", i+1, configs[i].nome, configs[i].avg_srvc);
    }
    printf("\n");
    
    // Calcola la distribuzione degli operatori
    int total_operators = config.NOF_WORKERS;
    int num_stazioni = 4;
    
    // Assegna almeno 1 operatore a ciascuna stazione 
    int operators_per_station[4] = {1, 1, 1, 1};
    total_operators -= num_stazioni;
    
    if (total_operators < 0) {
        printf("ERRORE: Numero di operatori (%d) insufficiente per 4 stazioni\n", config.NOF_WORKERS);
        printf("Almeno 4 operatori sono necessari (1 per stazione)\n");
        cleanup();
        exit(1);
    }
    
    // Crea l'array di priorità basato sull'ordinamento
    int priority_order[4];
    for (int i = 0; i < 4; i++) {
        priority_order[i] = configs[i].indice_originale;
    }
    
    // Distribuisci gli operatori rimanenti in base alla priorità 
    int index = 0;
    while (total_operators > 0) {
        operators_per_station[priority_order[index % 4]]++;
        total_operators--;
        index++;
    }
    
    printf("Distribuzione operatori (%d totali):\n", config.NOF_WORKERS);
    char* nomi_stazioni[] = {"primi", "secondi", "coffee", "cassa"};
    for (int i = 0; i < 4; i++) {
        printf("  %s: %d operatori\n", nomi_stazioni[i], operators_per_station[i]);
    }
    printf("\n");
    
    printf("\nCreazione processi operatori...\n");
    int processi_operatori_creati = 0;
    
    // Crea i processi operatori secondo la distribuzione calcolata
    for (int stazione = 0; stazione < 4; stazione++) {
        for (int op = 0; op < operators_per_station[stazione]; op++) {
            pid_t pid = fork();
            if (pid == 0) {
                // Processo figlio operatore
                switch (stazione) {
                    case 0: 
                        execl("./bin/operatore_primi", "operatore_primi", argv[1], NULL);
                        break;
                    case 1: 
                        execl("./bin/operatore_secondi", "operatore_secondi", argv[1], NULL);
                        break;
                    case 2: 
                        execl("./bin/operatore_coffee", "operatore_coffee", argv[1], NULL);
                        break;
                    case 3: 
                        execl("./bin/operatore_cassa", "operatore_cassa", argv[1], NULL);
                        break;
                }
                perror("execl");
                exit(1);
            } else if (pid > 0) {
                processi_operatori_creati++;
                printf("Creato operatore PID: %d per stazione %s\n", pid, nomi_stazioni[stazione]);
            } else {
                perror("fork operatori");
            }
        }
    }
    
    printf("Creati %d processi operatori su %d richiesti\n", processi_operatori_creati, config.NOF_WORKERS);
    int counter_user = 0;
    printf("Creazione processi utenti...\n");
    for (int i = 0; i < config.NOF_USERS; i++) {
        pid_t pid = fork();
        if (pid == 0) {        
            execl("./bin/utente", "utente", argv[1], NULL);
            perror("execl utente");
            printf("Tentativo fallito per utente %d\n", i);
            exit(1);
        } else if (pid > 0) {
            counter_user++;
            printf("Creato utente PID: %d\n", pid);
        } else {
            perror("fork utenti");
        }
    }
    
    
    printf("Attendendo avvio processi...\n");
    
    shm->simulazione_attiva = 1;  // Flag di inizio
   
    wait_semaphore(semid, SEM_SHM);
    shm->giorno_corrente = 1;
    shm->utenti_in_coda_fine_giornata = 0;
    signal_semaphore(semid, SEM_SHM);

    printf("=== INIZIO SIMULAZIONE - GIORNO 1 ===\n");
    
    for (int giorno = 1; giorno <= config.SIM_DURATION; giorno++) {
        shm->utenti_completati_giornata = 0;
        printf("\n--- INIZIO GIORNO %d ---\n", giorno);
        reset_semafori_giornalieri(semid, &config);
        shm->giorno_corrente = giorno;
        shm->utenti_in_coda_fine_giornata = 0;

        
        for (int minuto = 0; minuto < config.SIM_DAY_SERVICE_DURATION; minuto++) { 
            usleep(config.N_NANO_SECS / 1000); 
            
            if (minuto % 10 == 0) { // Refill ogni 10 minuti
                refill_stazione(STAZIONE_PRIMI, shm, &config, semid);
                refill_stazione(STAZIONE_SECONDI, shm, &config, semid);
                printf("Refill stazioni al minuto %d\n", minuto);
            }
        }    
        int utenti_completati = 0;
        while (utenti_completati < config.NOF_USERS && shm->simulazione_attiva) {
            // Controlla statistiche per vedere quanti utenti hanno completato
            wait_semaphore(semid, SEM_STATISTICHE);
            int utenti_serviti_oggi = shm->utenti_serviti_giornata;
            int utenti_non_serviti_oggi = shm->utenti_non_serviti_giornata;
            signal_semaphore(semid, SEM_STATISTICHE);
            
            utenti_completati = utenti_serviti_oggi + utenti_non_serviti_oggi;
            
            if (utenti_completati < config.NOF_USERS) {
                printf("In attesa che gli utenti completino la giornata: %d/%d\n", 
                    utenti_completati, config.NOF_USERS);
                sleep(1);  // Controlla ogni secondo (non è usato per sincronizzare)
            }
        }
        
        if (shm->utenti_in_coda_fine_giornata > config.OVERLOAD_THRESHOLD) {
                printf("OVERLOAD rilevato: %d utenti in coda\n", shm->utenti_in_coda_fine_giornata);
                stampa_statistiche_finali("OVERLOAD");
                termina_processi_figli();
                cleanup();
                exit(0);
        }
        stampa_statistiche_giornaliere(giorno);
        inizializza_stazioni(&config, shm);
        
        printf("--- FINE GIORNO %d ---\n", giorno);
        
        
    }
    
    printf("\nSimulazione completata dopo %d giorni\n", config.SIM_DURATION);
    
    shm->simulazione_attiva = 0;
    
    printf("Attendendo terminazione processi figli...\n");
   
    
    termina_processi_figli();
    
    stampa_statistiche_finali("TIMEOUT");
    cleanup();
    
    printf("=== SIMULAZIONE TERMINATA ===\n");
    return 0;
}