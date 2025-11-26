#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/shm.h>
#include <time.h>

int main(int argc, char **argv) {
    int total = 50;
    if (argc>1) total = atoi(argv[1]);
    int delay_ms = 100; // delay between spawns
    srand(time(NULL));
    for (int i=0;i<total;i++) {
        pid_t p = fork();
        if (p==0) {
            char id[16]; snprintf(id,sizeof(id),"%d", (int)getpid());
            execl("./user","user",id,NULL);
            perror("execl user"); exit(1);
        }
        usleep(delay_ms * 1000);
    }
    return 0;
}
