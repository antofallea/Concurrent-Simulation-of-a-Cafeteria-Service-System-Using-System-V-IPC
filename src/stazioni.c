#include "../include/stazioni.h"
#include "../include/semafori.h"
void inizializza_stazioni(Config* config, SharedData* shm) {
    
    for (int i = 0; i < config->num_primi; i++) {
        shm->porzioni_primi[i] = config->AVG_REFILL_PRIMI;
    }
    shm->postazioni_primi_libere = config->NOF_WK_SEATS_PRIMI;
    
    for (int i = 0; i < config->num_secondi; i++) {
        shm->porzioni_secondi[i] = config->AVG_REFILL_SECONDI;
    }
    shm->postazioni_secondi_libere = config->NOF_WK_SEATS_SECONDI;
    
    shm->postazioni_coffee_libere = config->NOF_WK_SEATS_COFFEE;
    shm->postazioni_cassa_libere = config->NOF_WK_SEATS_CASSA;
    shm->tavoli_liberi = config->NOF_TABLE_SEATS;
    
    // Inizializza controllo pause
    shm->operatori_in_pausa = 0;
    


    // Calcola max operatori in pausa: tutti tranne 1 (almeno 1 operatore attivo)
    shm->max_operatori_in_pausa = config->NOF_WORKERS - 1;
    // Garantisce almeno 1 operatore può andare in pausa (se NOF_WORKERS > 1)
    if (shm->max_operatori_in_pausa < 1) {
        shm->max_operatori_in_pausa = 1;
    }

    
    printf("STAZIONI INIZIALIZZATE: %d primi, %d secondi per tipo piatto\n", 
           config->AVG_REFILL_PRIMI, config->AVG_REFILL_SECONDI);
    printf("Controllo pause attivo: max %d operatori in pausa simultaneamente\n", 
           shm->max_operatori_in_pausa);
}



int richiedi_piatto(TipoStazione stazione, int tipo_piatto, SharedData* shm, int semid) {
    int* porzioni;
    
    if (stazione == STAZIONE_PRIMI) porzioni = shm->porzioni_primi;
    else if (stazione == STAZIONE_SECONDI) porzioni = shm->porzioni_secondi;
    else return 1;
    
    wait_semaphore(semid, SEM_SHM);
    int disponibile = (porzioni[tipo_piatto] > 0);
    if (disponibile) porzioni[tipo_piatto]--;
    signal_semaphore(semid, SEM_SHM);
    
    return disponibile;
}

void refill_stazione(TipoStazione stazione, SharedData* shm, Config* config, int semid) {
    int* porzioni;
    int max_porzioni;
    int refill_amount;
    
    wait_semaphore(semid, SEM_SHM);
    
    if (stazione == STAZIONE_PRIMI) {
        porzioni = shm->porzioni_primi;
        max_porzioni = config->MAX_PORZIONI_PRIMI;
        refill_amount = config->AVG_REFILL_PRIMI;
        
        printf("REFILL PRIMI: ");
        for (int i = 0; i < config->num_primi; i++) {
            int prima = porzioni[i];
            porzioni[i] += refill_amount;
            if (porzioni[i] > max_porzioni) {
                porzioni[i] = max_porzioni;
            }
            printf("[%d: %d->%d] ", i, prima, porzioni[i]);
        }
        printf("\n");
        
    } else if (stazione == STAZIONE_SECONDI) {
        porzioni = shm->porzioni_secondi;
        max_porzioni = config->MAX_PORZIONI_SECONDI;
        refill_amount = config->AVG_REFILL_SECONDI;
        
        printf("REFILL SECONDI: ");
        for (int i = 0; i < config->num_secondi; i++) {
            int prima = porzioni[i];
            porzioni[i] += refill_amount;
            if (porzioni[i] > max_porzioni) {
                porzioni[i] = max_porzioni;
            }
            printf("[%d: %d->%d] ", i, prima, porzioni[i]);
        }
        printf("\n");
    }
    
    signal_semaphore(semid, SEM_SHM);
}