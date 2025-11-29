#ifndef CONFIG_H
#define CONFIG_H

// Rimuovi la definizione duplicata di _GNU_SOURCE
// #define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>  // Aggiungi per getpid()

typedef struct {
    int SIM_DURATION;
    int N_NANO_SECS;
    int NOF_WORKERS;
    int NOF_USERS;
    int OVERLOAD_THRESHOLD;
    int NOF_WK_SEATS_PRIMI;
    int NOF_WK_SEATS_SECONDI;
    int NOF_WK_SEATS_COFFEE;
    int NOF_WK_SEATS_CASSA;
    int NOF_TABLE_SEATS;
    int AVG_SRVC_PRIMI;
    int AVG_SRVC_MAIN_COURSE;
    int AVG_SRVC_COFFEE;
    int AVG_SRVC_CASSA;
    int AVG_REFILL_PRIMI;
    int AVG_REFILL_SECONDI;
    int MAX_PORZIONI_PRIMI;
    int MAX_PORZIONI_SECONDI;
    double PRICE_PRIMI;
    double PRICE_SECONDI;
    double PRICE_COFFEE;
    int NOF_PAUSE;
    
    int num_primi;
    int num_secondi;
    int num_caffe;
    char primi_nomi[10][50];
    char secondi_nomi[10][50];
    char caffe_nomi[10][50];
} Config;

int load_config(const char* filename, Config* config);
int load_menu(const char* filename, Config* config);

#endif