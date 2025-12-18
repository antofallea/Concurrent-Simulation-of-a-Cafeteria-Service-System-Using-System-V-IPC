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
    
    // 1. Statistiche base
    printf("--- STATISTICHE BASE ---\n");
    printf("Utenti serviti oggi: %d\n", shm->utenti_serviti_giornata);
    printf("Utenti non serviti oggi: %d\n", shm->utenti_non_serviti_giornata);
    
    if (shm->utenti_serviti_giornata + shm->utenti_non_serviti_giornata > 0) {
        double percentuale_serviti = 100.0 * (double)shm->utenti_serviti_giornata / 
                                     (shm->utenti_serviti_giornata + shm->utenti_non_serviti_giornata);
        printf("Percentuale utenti serviti: %.1f%%\n", percentuale_serviti);
    }
    
    // 2. Statistiche piatti
    printf("\n--- STATISTICHE PIATTI ---\n");
    printf("Piatti primi distribuiti: %d\n", shm->piatti_primi_giornata);
    printf("Piatti secondi distribuiti: %d\n", shm->piatti_secondi_giornata);
    printf("Piatti coffee distribuiti: %d\n", shm->piatti_coffee_giornata);
    
    int piatti_totali_oggi = shm->piatti_primi_giornata + shm->piatti_secondi_giornata + shm->piatti_coffee_giornata;
    printf("Piatti TOTALI distribuiti oggi: %d\n", piatti_totali_oggi);
    
    // 3. Calcola piatti avanzati oggi
    int primi_avanzati_oggi = 0;
    int secondi_avanzati_oggi = 0;
    
    wait_semaphore(semid, SEM_SHM);
    for (int i = 0; i < config.num_primi; i++) {
        primi_avanzati_oggi += shm->porzioni_primi[i];
    }
    for (int i = 0; i < config.num_secondi; i++) {
        secondi_avanzati_oggi += shm->porzioni_secondi[i];
    }
    signal_semaphore(semid, SEM_SHM);
    
    printf("\nPiatti avanzati oggi:\n");
    printf("  Primi avanzati: %d\n", primi_avanzati_oggi);
    printf("  Secondi avanzati: %d\n", secondi_avanzati_oggi);
    printf("  TOTALI avanzati oggi: %d\n", primi_avanzati_oggi + secondi_avanzati_oggi);
    
    // 4. Statistiche economiche giornaliere
    printf("\n--- STATISTICHE ECONOMICHE ---\n");
    printf("Ricavo giornaliero: €%.2f\n", shm->ricavo_giornata);
    
    if (shm->utenti_serviti_giornata > 0) {
        double ricavo_medio_per_utente = shm->ricavo_giornata / shm->utenti_serviti_giornata;
        printf("Ricavo medio per utente servito: €%.2f\n", ricavo_medio_per_utente);
    }
    
    if (piatti_totali_oggi > 0) {
        double costo_medio_pasto = shm->ricavo_giornata / piatti_totali_oggi;
        printf("Costo medio per piatto: €%.2f\n", costo_medio_pasto);
    }
    
    // 5. Tempi di attesa GIORNALIERI (PDF 5.1 richiede "tempo medio di attesa nella giornata")
    printf("\n--- TEMPI DI ATTESA GIORNALIERI ---\n");
    double tempo_attesa_totale_oggi = (shm->tempo_attesa_totale - old_totale);
    double tempo_attesa_primi_oggi = (shm->tempo_attesa_primi - old_primi);
    double tempo_attesa_secondi_oggi = (shm->tempo_attesa_secondi - old_secondi);
    double tempo_attesa_coffee_oggi = (shm->tempo_attesa_coffee - old_coffe);
    double tempo_attesa_cassa_oggi = (shm->tempo_attesa_cassa - old_cassa);
    
    printf("Tempo di attesa complessivo oggi: %.2f secondi\n", tempo_attesa_totale_oggi);
    printf("Tempo di attesa stazione primi: %.2f secondi\n", tempo_attesa_primi_oggi);
    printf("Tempo di attesa stazione secondi: %.2f secondi\n", tempo_attesa_secondi_oggi);
    printf("Tempo di attesa stazione coffee: %.2f secondi\n", tempo_attesa_coffee_oggi);
    printf("Tempo di attesa stazione cassa: %.2f secondi\n", tempo_attesa_cassa_oggi);
    
    // Calcola medie giornaliere se ci sono state attese
    int attese_oggi = shm->utenti_serviti_giornata + shm->utenti_non_serviti_giornata;
    if (attese_oggi > 0) {
        double tempo_medio_oggi = tempo_attesa_totale_oggi / attese_oggi;
        printf("Tempo medio di attesa oggi: %.2f secondi (su %d utenti)\n", tempo_medio_oggi, attese_oggi);
    }
    
    // 6. Statistiche operatori giornaliere
    printf("\n--- STATISTICHE OPERATORI ---\n");
    printf("Numero Operatori Attivi in giornata: %d\n", shm->operatori_attivi_giornata);
    printf("Pause effettuate oggi: %d\n", shm->pause_giornata);
    printf("Operatori in pausa simultaneamente (massimo consentito): %d/%d\n", 
           shm->operatori_in_pausa, shm->max_operatori_in_pausa);
    
    if (config.NOF_WORKERS > 0) {
        double percentuale_operatori_attivi = 100.0 * (double)shm->operatori_attivi_giornata / config.NOF_WORKERS;
        printf("Percentuale operatori attivi: %.1f%%\n", percentuale_operatori_attivi);
    }
    
    // 7. Aggiorna valori per il prossimo giorno
    old_totale = shm->tempo_attesa_totale;
    old_primi = shm->tempo_attesa_primi;
    old_secondi = shm->tempo_attesa_secondi;
    old_coffe = shm->tempo_attesa_coffee;
    old_cassa = shm->tempo_attesa_cassa;
    
    // 8. Reset contatori giornalieri
    shm->utenti_serviti_giornata = 0;
    shm->utenti_non_serviti_giornata = 0;
    shm->pause_giornata = 0;
    shm->ricavo_giornata = 0;
    shm->operatori_attivi_giornata = 0;
    shm->piatti_primi_giornata = 0;
    shm->piatti_secondi_giornata = 0;
    shm->piatti_coffee_giornata = 0;
    
    printf("\n=== FINE STATISTICHE GIORNO %d ===\n", giorno);
}


void stampa_statistiche_finali(const char* causa_terminazione) {
    printf("\n=== STATISTICHE FINALI - Terminazione per: %s ===\n", causa_terminazione);
    
    // 1. Statistiche utenti (PDF 5.1)
    printf("\n--- STATISTICHE UTENTI ---\n");
    printf("Utenti serviti totali: %d\n", shm->utenti_serviti_totali);
    printf("Utenti non serviti totali: %d\n", shm->utenti_non_serviti_totali);
    
    if (shm->giorno_corrente > 0) {
        double utenti_serviti_medio = (double)shm->utenti_serviti_totali / shm->giorno_corrente;
        double utenti_non_serviti_medio = (double)shm->utenti_non_serviti_totali / shm->giorno_corrente;
        printf("Utenti serviti medi al giorno: %.2f\n", utenti_serviti_medio);
        printf("Utenti non serviti medi al giorno: %.2f\n", utenti_non_serviti_medio);
    }
    
    // 2. Statistiche piatti distribuiti (PDF 5.1)
    printf("\n--- STATISTICHE PIATTI DISTRIBUITI ---\n");
    printf("Piatti primi totali distribuiti: %d\n", shm->piatti_primi_totali);
    printf("Piatti secondi totali distribuiti: %d\n", shm->piatti_secondi_totali);
    printf("Piatti coffee/dolce totali distribuiti: %d\n", shm->piatti_coffee_totali);
    
    int piatti_totali_distribuiti = shm->piatti_primi_totali + shm->piatti_secondi_totali + shm->piatti_coffee_totali;
    printf("Piatti TOTALI distribuiti: %d\n", piatti_totali_distribuiti);
    
    if (shm->giorno_corrente > 0) {
        double primi_medio = (double)shm->piatti_primi_totali / shm->giorno_corrente;
        double secondi_medio = (double)shm->piatti_secondi_totali / shm->giorno_corrente;
        double coffee_medio = (double)shm->piatti_coffee_totali / shm->giorno_corrente;
        double totali_medio = (double)piatti_totali_distribuiti / shm->giorno_corrente;
        
        printf("\nPiatti distribuiti MEDI al giorno:\n");
        printf("  Primi: %.2f\n", primi_medio);
        printf("  Secondi: %.2f\n", secondi_medio);
        printf("  Coffee/Dolce: %.2f\n", coffee_medio);
        printf("  TOTALI: %.2f\n", totali_medio);
    }
    
    // 3. Statistiche piatti avanzati (PDF 5.1)
    printf("\n--- STATISTICHE PIATTI AVANZATI ---\n");
    
    int primi_avanzati = 0;
    printf("Porzioni Primi Avanzati per tipo: ");
    for (int i = 0; i < config.num_primi; i++) {
        printf("%d ", shm->porzioni_primi[i]);
        primi_avanzati += shm->porzioni_primi[i];
    }
    printf("\nTotale primi avanzati: %d\n", primi_avanzati);
    
    int secondi_avanzati = 0;
    printf("Porzioni Secondi Avanzati per tipo: ");
    for (int i = 0; i < config.num_secondi; i++) {
        printf("%d ", shm->porzioni_secondi[i]);
        secondi_avanzati += shm->porzioni_secondi[i];
    }
    printf("\nTotale secondi avanzati: %d\n", secondi_avanzati);
    
    // Coffee non ha avanzi (illimitato per specifica PDF 5.2)
    int piatti_totali_avanzati = primi_avanzati + secondi_avanzati;
    printf("Piatti TOTALI avanzati: %d\n", piatti_totali_avanzati);
    
    if (shm->giorno_corrente > 0) {
        double primi_avanzati_medio = (double)primi_avanzati / shm->giorno_corrente;
        double secondi_avanzati_medio = (double)secondi_avanzati / shm->giorno_corrente;
        double totali_avanzati_medio = (double)piatti_totali_avanzati / shm->giorno_corrente;
        
        printf("\nPiatti avanzati MEDI al giorno:\n");
        printf("  Primi: %.2f\n", primi_avanzati_medio);
        printf("  Secondi: %.2f\n", secondi_avanzati_medio);
        printf("  TOTALI: %.2f\n", totali_avanzati_medio);
    }
    
    // 4. Statistiche tempo di attesa (PDF 5.1)
    printf("\n--- STATISTICHE TEMPI DI ATTESA ---\n");
    printf("Tempo di attesa complessivo TOTALE: %.2f secondi\n", shm->tempo_attesa_totale);
    
    if (shm->count_attese > 0) {
        double tempo_medio_complessivo = shm->tempo_attesa_totale / shm->count_attese;
        printf("Tempo di attesa MEDIO complessivo: %.2f secondi (su %d attese)\n", 
               tempo_medio_complessivo, shm->count_attese);
    }
    
    printf("\nTempi di attesa per stazione (totali):\n");
    printf("  Stazione Primi: %.2f secondi\n", shm->tempo_attesa_primi);
    printf("  Stazione Secondi: %.2f secondi\n", shm->tempo_attesa_secondi);
    printf("  Stazione Coffee: %.2f secondi\n", shm->tempo_attesa_coffee);
    printf("  Stazione Cassa: %.2f secondi\n", shm->tempo_attesa_cassa);
    
    // Calcola tempi medi per stazione (se ci sono state attese)
    if (shm->count_attese > 0) {
        // Nota: count_attese è totale, ma per precisione servirebbe contatore per stazione
        // Usiamo una stima
        printf("\nTempi di attesa MEDI per stazione (stima):\n");
        printf("  Stazione Primi: %.2f secondi\n", shm->tempo_attesa_primi / (shm->count_attese / 4.0));
        printf("  Stazione Secondi: %.2f secondi\n", shm->tempo_attesa_secondi / (shm->count_attese / 4.0));
        printf("  Stazione Coffee: %.2f secondi\n", shm->tempo_attesa_coffee / (shm->count_attese / 4.0));
        printf("  Stazione Cassa: %.2f secondi\n", shm->tempo_attesa_cassa / (shm->count_attese / 4.0));
    }
    
    // 5. Statistiche operatori (PDF 5.1)
    printf("\n--- STATISTICHE OPERATORI ---\n");
    printf("Operatori attivi TOTALI durante la simulazione: %d\n", shm->operatori_attivi_totali);
    
    if (shm->giorno_corrente > 0) {
        double operatori_attivi_medio = (double)shm->operatori_attivi_totali / shm->giorno_corrente;
        printf("Operatori attivi MEDI al giorno: %.2f\n", operatori_attivi_medio);
    }
    
    // 6. Statistiche pause (PDF 5.1)
    printf("\n--- STATISTICHE PAUSE ---\n");
    printf("Pause TOTALI effettuate: %d\n", shm->pause_totali);
    
    if (shm->giorno_corrente > 0) {
        double pause_medie_giornaliere = (double)shm->pause_totali / shm->giorno_corrente;
        printf("Pause MEDIE al giorno: %.2f\n", pause_medie_giornaliere);
    }
    
    // 7. Statistiche economiche (PDF 5.1)
    printf("\n--- STATISTICHE ECONOMICHE ---\n");
    printf("Ricavo TOTALE: €%.2f\n", shm->ricavo_totale);
    
    if (shm->giorno_corrente > 0) {
        double ricavo_medio_giornaliero = shm->ricavo_totale / shm->giorno_corrente;
        printf("Ricavo MEDIO per giornata: €%.2f\n", ricavo_medio_giornaliero);
        
        // Calcola ricavo medio per utente servito (se ci sono utenti serviti)
        if (shm->utenti_serviti_totali > 0) {
            double ricavo_medio_per_utente = shm->ricavo_totale / shm->utenti_serviti_totali;
            printf("Ricavo MEDIO per utente servito: €%.2f\n", ricavo_medio_per_utente);
        }
    }
    
    // 8. Informazioni di configurazione e controllo
    printf("\n--- INFORMAZIONI DI SISTEMA ---\n");
    printf("Giorni simulati: %d\n", shm->giorno_corrente);
    printf("Durata configurata simulazione: %d giorni\n", config.SIM_DURATION);
    printf("Numero totale di utenti: %d\n", config.NOF_USERS);
    printf("Numero totale di operatori: %d\n", config.NOF_WORKERS);
    printf("Limite operatori in pausa simultaneamente: %d\n", shm->max_operatori_in_pausa);
    
    // 9. Statistiche di utilizzo stazioni (aggiuntive utili)
    printf("\n--- UTILIZZO STAZIONI (stime) ---\n");
    if (shm->giorno_corrente > 0 && config.SIM_DAY_SERVICE_DURATION > 0) {
        double occupazione_media_primi = 100.0 * (1.0 - ((double)shm->postazioni_primi_libere / config.NOF_WK_SEATS_PRIMI)) / shm->giorno_corrente;
        double occupazione_media_secondi = 100.0 * (1.0 - ((double)shm->postazioni_secondi_libere / config.NOF_WK_SEATS_SECONDI)) / shm->giorno_corrente;
        double occupazione_media_coffee = 100.0 * (1.0 - ((double)shm->postazioni_coffee_libere / config.NOF_WK_SEATS_COFFEE)) / shm->giorno_corrente;
        double occupazione_media_cassa = 100.0 * (1.0 - ((double)shm->postazioni_cassa_libere / config.NOF_WK_SEATS_CASSA)) / shm->giorno_corrente;
        
        printf("Occupazione media stazione Primi: %.1f%%\n", occupazione_media_primi);
        printf("Occupazione media stazione Secondi: %.1f%%\n", occupazione_media_secondi);
        printf("Occupazione media stazione Coffee: %.1f%%\n", occupazione_media_coffee);
        printf("Occupazione media stazione Cassa: %.1f%%\n", occupazione_media_cassa);
    }
    
    // 10. Efficienza sistema
    printf("\n--- INDICATORI DI EFFICIENZA ---\n");
    if (config.NOF_USERS > 0) {
        double percentuale_serviti = 100.0 * (double)shm->utenti_serviti_totali / (shm->utenti_serviti_totali + shm->utenti_non_serviti_totali);
        printf("Percentuale utenti serviti: %.1f%%\n", percentuale_serviti);
    }
    
    if (piatti_totali_distribuiti > 0) {
        double costo_medio_pasto = shm->ricavo_totale / piatti_totali_distribuiti;
        printf("Costo medio per piatto distribuito: €%.2f\n", costo_medio_pasto);
    }
    
    printf("\n=== FINE STATISTICHE ===\n");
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