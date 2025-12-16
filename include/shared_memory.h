#ifndef SHARED_MEMORY_H
#define SHARED_MEMORY_H

#include "config.h"

#define SHM_KEY 0x1234
#define NUM_SEMAFORI 10  // Aggiornato da 9 a 10  

typedef struct {
    int simulazione_attiva;
    int giorno_corrente;
    int responsabile_pid;
    
    int postazioni_primi_libere;
    int postazioni_secondi_libere;
    int postazioni_coffee_libere;
    int postazioni_cassa_libere;
    int tavoli_liberi;
    
    int porzioni_primi[10];
    int porzioni_secondi[10];
    
    int utenti_serviti_totali;
    int utenti_non_serviti_totali;
    int utenti_serviti_giornata;
    int utenti_non_serviti_giornata;

    int utenti_in_coda_primi;
    int utenti_in_coda_secondi;
    int utenti_in_coda_coffee;
    int utenti_in_coda_cassa;

    
    int piatti_primi_totali;
    int piatti_secondi_totali;
    int piatti_coffee_totali;
    int piatti_primi_giornata;
    int piatti_secondi_giornata;
    int piatti_coffee_giornata;
    
    int operatori_attivi_totali;
    int operatori_attivi_giornata;
    int pause_totali;
    int pause_giornata;
    
    double ricavo_totale;
    double ricavo_giornata;
    
    double tempo_attesa_totale;
    double tempo_attesa_primi;
    double tempo_attesa_secondi;
    double tempo_attesa_coffee;
    double tempo_attesa_cassa;
    int count_attese;
    
    int utenti_in_coda_fine_giornata;
    
    // Nuove variabili per controllo pause
    int operatori_in_pausa;
    int max_operatori_in_pausa;
    
} SharedData;

SharedData* attach_shared_memory();
int detach_shared_memory(SharedData* shm);
int destroy_shared_memory();

#endif