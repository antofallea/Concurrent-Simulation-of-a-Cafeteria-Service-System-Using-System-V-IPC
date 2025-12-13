#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>
#include <sys/msg.h>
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
    printf("Operatori attivi: %d\n", shm->operatori_attivi_giornata);
    printf("Pause effettuate: %d\n", shm->pause_giornata);
    printf("Ricavo giornaliero: €%.2f\n", shm->ricavo_giornata);
    printf("Tempo di attesa stazione complessivo: %.2f\n", shm->tempo_attesa_totale-old_totale);
    printf("Tempo di attesa stazione primi: %.2f\n", shm->tempo_attesa_primi-old_primi);
    printf("Tempo di attesa stazione secondi: %.2f\n", shm->tempo_attesa_secondi-old_secondi);
    printf("Tempo di attesa stazione coffe: %.2f\n", shm->tempo_attesa_coffee-old_coffe);
    printf("Tempo di attesa stazione cassa: %.2f\n", shm->tempo_attesa_cassa-old_cassa);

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
        printf("Utenti serviti medi al giorno: %.1f\n", 
               (double)shm->utenti_serviti_totali / shm->giorno_corrente);
        printf("Utenti non serviti medi al giorno: %.1f\n", 
               (double)shm->utenti_non_serviti_totali / shm->giorno_corrente);
    }
    
    printf("Piatti primi totali: %d\n", shm->piatti_primi_totali);
    printf("Piatti secondi totali: %d\n", shm->piatti_secondi_totali);
    printf("Piatti coffee totali: %d\n", shm->piatti_coffee_totali);
    printf("Ricavo totale: €%.2f\n", shm->ricavo_totale);
    printf("Pause Totali %d\n",shm->pause_totali);
    printf("Ricavo medio per giornata: €%.2f\n", shm->ricavo_totale/config.SIM_DURATION);
    printf("Tempo di attesa complessivo totale: %.2f\n", shm->tempo_attesa_totale);

    printf("Tempo di attesa stazione primi: %.2f\n", shm->tempo_attesa_primi);
    printf("Tempo di attesa stazione secondi: %.2f\n", shm->tempo_attesa_secondi);
    printf("Tempo di attesa stazione coffe: %.2f\n", shm->tempo_attesa_coffee);
    printf("Tempo di attesa stazione cassa: %.2f\n", shm->tempo_attesa_cassa);
    /*
    "numero di piatti avanzati totali e per tipo" - non calcolato

    "numero di piatti avanzati in media al giorno" - non calcolato

    "numero di operatori attivi durante la simulazione" - parzialmente (solo giornata)
    */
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
        printf("WARNING: Usando menu di default\n");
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
    
    printf("=== CONFIGURAZIONE ===\n");
    printf("SIM_DURATION: %d giorni\n", config.SIM_DURATION);
    printf("NOF_WORKERS: %d operatori\n", config.NOF_WORKERS);
    printf("NOF_USERS: %d utenti\n", config.NOF_USERS);
    printf("Menu: %d primi, %d secondi, %d caffe\n", 
           config.num_primi, config.num_secondi, config.num_caffe);
    
    printf("\nCreazione processi operatori...\n");
    for (int i = 0; i < config.NOF_WORKERS; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            /*
            "all'inizio della giornata, gli operatori sono associati a una stazione dal responsabile_mensa 
            che assegna sempre almeno un operatore a ciascuna stazione, e poi utilizza come criterio preferenziale 
            quello di assegnare più operatori a mansioni il cui tempo medio di svolgimento (AVG_SRVC.*) è più alto"*/
            if (i % 4 == 0) {
                execl("./bin/operatore_primi", "operatore_primi", argv[1], NULL);
            } else if (i % 4 == 1) {
                execl("./bin/operatore_secondi", "operatore_secondi", argv[1], NULL);
            } else if (i % 4 == 2) {
                execl("./bin/operatore_coffee", "operatore_coffee", argv[1], NULL);
            } else {
                execl("./bin/operatore_cassa", "operatore_cassa", argv[1], NULL);
            }
            perror("execl");
            exit(1);
        } else if (pid > 0) {
            printf("Creato operatore PID: %d\n", pid);
        } else {
            perror("fork operatori");
        }
    }
    
    printf("Creazione processi utenti...\n");
    for (int i = 0; i < config.NOF_USERS; i++) {
        pid_t pid = fork();
        if (pid == 0) {        
            execl("./bin/utente", "utente", argv[1], NULL);
            perror("execl utente");
            printf("Tentativo fallito per utente %d\n", i);
            exit(1);
        } else if (pid > 0) {
            printf("Creato utente PID: %d\n", pid);
        } else {
            perror("fork utenti");
        }
    }
    //Aspetto avvio processi
    printf("Attendendo avvio processi...\n");
    sleep(5);
    shm->simulazione_attiva = 1;  // Flag di inizio
    sleep(1);  // Attendo che tutti vedano il flag
    wait_semaphore(semid, SEM_SHM);
    shm->giorno_corrente = 1;
    shm->utenti_in_coda_fine_giornata = 0;
    signal_semaphore(semid, SEM_SHM);

    printf("=== INIZIO SIMULAZIONE - GIORNO 1 ===\n");
    
    for (int giorno = 1; giorno <= config.SIM_DURATION; giorno++) {
        printf("\n--- INIZIO GIORNO %d ---\n", giorno);
        reset_semafori_giornalieri(semid, &config);
        shm->giorno_corrente = giorno;
        shm->utenti_in_coda_fine_giornata = 0;

        // Giorno più lungo per permettere a tutti gli utenti di partecipare
        for (int minuto = 0; minuto < 15; minuto++) { // 15 minuti per giorno
            usleep(config.N_NANO_SECS / 1000); 
            
            if (minuto % 10 == 0) { // Refill ogni 10 minuti
                refill_stazione(STAZIONE_PRIMI, shm, &config, semid);
                refill_stazione(STAZIONE_SECONDI, shm, &config, semid);
                printf("🔄 Refill stazioni al minuto %d\n", minuto);
            }
            
            
        }
        //Aspettiamo vari delay per far aggiornare
        sleep(10);
        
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
        
        // Breve pausa tra giorni
        if (giorno < config.SIM_DURATION) {
            sleep(1);
        }
    }
    
    printf("\nSimulazione completata dopo %d giorni\n", config.SIM_DURATION);
    
    
    shm->simulazione_attiva = 0;
    
    printf("Attendendo terminazione processi figli...\n");
    sleep(2);
    
    termina_processi_figli();

    
    
    stampa_statistiche_finali("TIMEOUT");
    cleanup();
    
    
    
    printf("=== SIMULAZIONE TERMINATA ===\n");
    return 0;
}