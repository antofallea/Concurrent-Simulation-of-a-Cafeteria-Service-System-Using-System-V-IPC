#include "../include/config.h"

int load_config(const char* filename, Config* config) {
    FILE* file = fopen(filename, "r");
    if (!file) return -1;
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        
        char key[50], value[50];
        //parsa riga di testo chiave=valore
        if (sscanf(line, "%[^=]=%s", key, value) == 2) {
            if (strcmp(key, "SIM_DURATION") == 0) config->SIM_DURATION = atoi(value);
            else if (strcmp(key, "SIM_DAY_SERVICE_DURATION") == 0) config->SIM_DAY_SERVICE_DURATION = atoi(value);
            else if (strcmp(key, "N_NANO_SECS") == 0) config->N_NANO_SECS = atoi(value);
            else if (strcmp(key, "NOF_WORKERS") == 0) config->NOF_WORKERS = atoi(value);
            else if (strcmp(key, "NOF_USERS") == 0) config->NOF_USERS = atoi(value);
            else if (strcmp(key, "OVERLOAD_THRESHOLD") == 0) config->OVERLOAD_THRESHOLD = atoi(value);
            else if (strcmp(key, "NOF_WK_SEATS_PRIMI") == 0) config->NOF_WK_SEATS_PRIMI = atoi(value);
            else if (strcmp(key, "NOF_WK_SEATS_SECONDI") == 0) config->NOF_WK_SEATS_SECONDI = atoi(value);
            else if (strcmp(key, "NOF_WK_SEATS_COFFEE") == 0) config->NOF_WK_SEATS_COFFEE = atoi(value);
            else if (strcmp(key, "NOF_WK_SEATS_CASSA") == 0) config->NOF_WK_SEATS_CASSA = atoi(value);
            else if (strcmp(key, "NOF_TABLE_SEATS") == 0) config->NOF_TABLE_SEATS = atoi(value);
            else if (strcmp(key, "AVG_SRVC_PRIMI") == 0) config->AVG_SRVC_PRIMI = atoi(value);
            else if (strcmp(key, "AVG_SRVC_MAIN_COURSE") == 0) config->AVG_SRVC_MAIN_COURSE = atoi(value);
            else if (strcmp(key, "AVG_SRVC_COFFEE") == 0) config->AVG_SRVC_COFFEE = atoi(value);
            else if (strcmp(key, "AVG_SRVC_CASSA") == 0) config->AVG_SRVC_CASSA = atoi(value);
            else if (strcmp(key, "AVG_REFILL_PRIMI") == 0) config->AVG_REFILL_PRIMI = atoi(value);
            else if (strcmp(key, "AVG_REFILL_SECONDI") == 0) config->AVG_REFILL_SECONDI = atoi(value);
            else if (strcmp(key, "MAX_PORZIONI_PRIMI") == 0) config->MAX_PORZIONI_PRIMI = atoi(value);
            else if (strcmp(key, "MAX_PORZIONI_SECONDI") == 0) config->MAX_PORZIONI_SECONDI = atoi(value);
            else if (strcmp(key, "PRICE_PRIMI") == 0) config->PRICE_PRIMI = atof(value);
            else if (strcmp(key, "PRICE_SECONDI") == 0) config->PRICE_SECONDI = atof(value);
            else if (strcmp(key, "PRICE_COFFEE") == 0) config->PRICE_COFFEE = atof(value);
            else if (strcmp(key, "NOF_PAUSE") == 0) config->NOF_PAUSE = atoi(value);
        }
    }
    
    fclose(file);
    return 0;
}

int load_menu(const char* filename, Config* config) {
    FILE* file = fopen(filename, "r");
    if (!file) return -1;
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        
        char key[50], value[100];
        //parsa riga di testo chiave=valore
        if (sscanf(line, "%[^=]=%[^\n]", key, value) == 2) {
            if (strcmp(key, "PRIMI") == 0) config->num_primi = atoi(value);
            else if (strcmp(key, "SECONDI") == 0) config->num_secondi = atoi(value);
            else if (strcmp(key, "CAFFEE") == 0) config->num_caffe = atoi(value);
            else if (strncmp(key, "PRIMO_", 6) == 0) {
                int index = atoi(key + 6) - 1;
                if (index >= 0 && index < 10) strcpy(config->primi_nomi[index], value);
            }
            else if (strncmp(key, "SECONDO_", 8) == 0) {
                int index = atoi(key + 8) - 1;
                if (index >= 0 && index < 10) strcpy(config->secondi_nomi[index], value);
            }
            else if (strncmp(key, "CAFFEE_", 7) == 0) {
                int index = atoi(key + 7) - 1;
                if (index >= 0 && index < 10) strcpy(config->caffe_nomi[index], value);
            }
        }
    }
    
    fclose(file);
    return 0;
}