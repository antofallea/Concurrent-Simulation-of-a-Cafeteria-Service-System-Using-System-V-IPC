
#ifndef COMMON_H
#define COMMON_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <time.h>

#define SHM_KEY 0x1234
#define ORD_KEY 0x2345
#define PAY_KEY 0x3456

#define MAX_MENU 32
#define MAX_USERS 2000

typedef struct {
    // config
    int SIM_DURATION_DAYS;
    int MINUTES_PER_DAY;
    long N_NANO; // nanoseconds per simulated minute (speed)
    int NOF_WORKERS;
    int NOF_USERS;
    int NOF_TABLE_SEATS;
    int NOF_WK_SEATS_PRIMI;
    int NOF_WK_SEATS_SECONDI;
    int NOF_WK_SEATS_COFFEE;
    int NOF_WK_SEATS_CASSA;
    int OVERLOAD_THRESHOLD;
    int PRICE_PRIMI;
    int PRICE_SECONDI;
    int PRICE_COFFEE;
    int AVG_REFILL_PRIMI;
    int AVG_REFILL_SECONDI;
    int MAX_PORZIONI_PRIMI;
    int MAX_PORZIONI_SECONDI;
    int AVG_REFILL_TIME_SECONDS;
    int AVG_SRVC_PRIMI;
    int AVG_SRVC_MAIN_COURSE;
    int AVG_SRVC_COFFEE;
    int AVG_SRVC_CASSA;
    int NOF_PAUSE;

    // dynamic state (protected by mutex semaphore)
    int day;
    int portions_primi;
    int portions_secondi;
    int total_primi_served;
    int total_secondi_served;
    int total_coffee_served;
    int total_primi_left;
    int total_secondi_left;
    int users_served;
    int users_not_served;
    int total_revenue;
    int current_waiting; // users currently waiting in queues
    int ticket_counter;
    int tickets_served;
    int operators_active_today;
    int operators_active_total;
    int pauses_today;
    int pauses_total;

    // timing/stat accumulators (in seconds)
    double total_wait_time_primi;
    double total_wait_time_secondi;
    double total_wait_time_coffee;
    double total_wait_time_overall;

    int terminate_flag; // set by manager or comm_disorder to stop payments
    int stop_payments; // flag set by comm_disorder to block payments
} sim_state_t;

struct order_msg {
    long mtype; // 1
    pid_t pid;
    int ticket_no;
    int wants_primo;
    int wants_secondo;
    int wants_coffee;
    int ticket_user; // 1 if has ticket (discount)
    time_t enqueue_time;
};

struct payment_msg {
    long mtype; //1
    pid_t pid;
    int amount;
    time_t pay_time;
};

#endif
