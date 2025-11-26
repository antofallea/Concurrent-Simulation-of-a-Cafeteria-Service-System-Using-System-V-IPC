#ifndef COMMON_H
#define COMMON_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <time.h>

#define SHM_KEY 0x1234
#define PAY_KEY 0x5678
#define ORD_KEY 0x7777

#define MAX_USERS 1000
#define MAX_MENU 20

typedef struct {
    int sim_days;
    int minutes_per_day;
    int nnano;
    int nof_workers;
    int nof_users;
    int nof_table_seats;
    int overload_threshold;
    int price_primi;
    int price_secondi;
    int price_coffee;
    int avg_refill_primi;
    int avg_refill_secondi;
    int max_porzioni_primi;
    int max_porzioni_secondi;
    // dynamic state
    int portions_primi;
    int portions_secondi;
    int users_served;
    int users_not_served;
    int total_revenue;
    int current_waiting;
    int ticket_counter;
    int next_ticket_to_serve;
    int terminate_flag;
    int day;
} sim_state_t;

struct order_msg {
    long mtype; // 1 for orders
    int user_pid;
    int ticket_no;
    int wants_primo;
    int wants_secondo;
    int wants_coffee;
};

struct payment_msg {
    long mtype; // 1 payment type
    int user_pid;
    int amount;
};

#endif
