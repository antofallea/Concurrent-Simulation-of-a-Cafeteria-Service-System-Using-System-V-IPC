
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/shm.h>
#include <string.h>
#include <time.h>
int main(int argc, char **argv) {
    int total = 50;
    // read config for NOF_USERS if available
    FILE *f = fopen("config/sim.conf","r");
    if(f) {
        char line[256];
        while(fgets(line,sizeof(line),f)) {
            char key[128], val[128];
            if(sscanf(line,"%127[^=]=%127s",key,val)==2) {
                if(strcmp(key,"NOF_USERS")==0) total = atoi(val);
            }
        }
        fclose(f);
    }
    if(argc>1) total = atoi(argv[1]);
    srand(time(NULL));
    for(int i=0;i<total;i++) {
        pid_t p = fork();
        if(p==0) {
            execl("./user","user",NULL);
            perror("execl user"); exit(1);
        }
        usleep(100000); // spawn every 100ms to distribute load
    }
    return 0;
}
