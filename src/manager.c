#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/shm.h>
#include <string.h>
#include <signal.h>
#include <semaphore.h>
#include <errno.h>

#define SHM_KEY 0x1234
#define SHM_SIZE sizeof(sim_state_t)
#define SEM_TABLE_NAME "/sem_table_mensa"
#define SEM_MUTEX_NAME "/sem_mutex_mensa"

typedef struct {
    int day;
    int users_served;
    int users_not_served;
    int total_revenue;
    int portions_primi;
    int portions_secondi;
    int max_porzioni_primi;
    int max_porzioni_secondi;
    int avg_refill_primi;
    int avg_refill_secondi;
    int terminate_flag;
} sim_state_t;

sim_state_t *state = NULL;
int shmid = -1;
sem_t *sem_mutex = NULL;

void write_csv_day(sim_state_t *s) {
    char fname[128];
    snprintf(fname, sizeof(fname), "sim_day_%02d.csv", s->day);
    FILE *f = fopen(fname, "w");
    if (!f) { perror("fopen csv"); return; }
    fprintf(f, "day,users_served,users_not_served,total_revenue,portions_primi,portions_secondi\n");
    fprintf(f, "%d,%d,%d,%d,%d,%d\n",
            s->day, s->users_served, s->users_not_served,
            s->total_revenue, s->portions_primi, s->portions_secondi);
    fclose(f);
    printf("[manager] CSV written: %s\n", fname);
}

void cleanup() {
    if (state) shmdt(state);
    if (shmid >= 0) shmctl(shmid, IPC_RMID, NULL);
    if (sem_mutex) { sem_close(sem_mutex); sem_unlink(SEM_MUTEX_NAME); }
}

void sigint_handler() {
    printf("[manager] SIGINT received, cleaning up...\n");
    if (state) state->terminate_flag = 1;
    cleanup();
    exit(0);
}

int main() {
    signal(SIGINT, sigint_handler);

    // create shared memory
    shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid < 0) { perror("shmget"); exit(1); }
    state = (sim_state_t *)shmat(shmid, NULL, 0);
    if (state == (void *)-1) { perror("shmat"); exit(1); }

    // initialize state
    memset(state, 0, SHM_SIZE);
    state->day = 1;
    state->users_served = 0;
    state->users_not_served = 0;
    state->total_revenue = 0;
    state->portions_primi = 10;
    state->portions_secondi = 10;
    state->max_porzioni_primi = 50;
    state->max_porzioni_secondi = 50;
    state->avg_refill_primi = 10;
    state->avg_refill_secondi = 10;
    state->terminate_flag = 0;

    // create mutex semaphore
    sem_unlink(SEM_MUTEX_NAME);
    sem_mutex = sem_open(SEM_MUTEX_NAME, O_CREAT, 0666, 1);
    if (sem_mutex == SEM_FAILED) { perror("sem_open"); cleanup(); exit(1); }

    printf("[manager] starting simulation...\n");

    // simulate users being served (for demo)
    for (int t = 0; t < 5; t++) {
        sleep(1);
        sem_wait(sem_mutex);

        int served = rand() % 3 + 1; // 1-3 utenti serviti per ciclo
        state->users_served += served;
        state->total_revenue += served * (5 + 7 + 1); // prezzo fisso demo
        state->portions_primi -= served;
        state->portions_secondi -= served;

        // refill if low
        if (state->portions_primi < state->avg_refill_primi / 2) {
            state->portions_primi += state->avg_refill_primi;
            if (state->portions_primi > state->max_porzioni_primi)
                state->portions_primi = state->max_porzioni_primi;
            printf("[manager] refilled primi -> %d\n", state->portions_primi);
        }
        if (state->portions_secondi < state->avg_refill_secondi / 2) {
            state->portions_secondi += state->avg_refill_secondi;
            if (state->portions_secondi > state->max_porzioni_secondi)
                state->portions_secondi = state->max_porzioni_secondi;
            printf("[manager] refilled secondi -> %d\n", state->portions_secondi);
        }

        sem_post(sem_mutex);
    }

    // write CSV at the end of the day
    write_csv_day(state);

    printf("[manager] Simulation finished. served=%d not_served=%d revenue=%d\n",
           state->users_served, state->users_not_served, state->total_revenue);

    cleanup();
    return 0;
}
