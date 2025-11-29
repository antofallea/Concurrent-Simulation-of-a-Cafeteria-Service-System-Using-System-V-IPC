#ifndef STAZIONI_H
#define STAZIONI_H

#include "config.h"
#include "shared_memory.h"

typedef enum {
    STAZIONE_PRIMI,
    STAZIONE_SECONDI,
    STAZIONE_COFFEE,
    STAZIONE_CASSA
} TipoStazione;

void inizializza_stazioni(Config* config, SharedData* shm);
int richiedi_piatto(TipoStazione stazione, int tipo_piatto, SharedData* shm, int semid);
void refill_stazione(TipoStazione stazione, SharedData* shm, Config* config, int semid);

#endif