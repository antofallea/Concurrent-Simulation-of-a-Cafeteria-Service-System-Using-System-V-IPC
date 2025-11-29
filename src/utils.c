#include <stdio.h>
#include <time.h>
#include "../include/utils.h"

double get_current_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

void simulate_work(int base_time, double variation_percent) {
    double variation = base_time * (variation_percent / 100.0);
    double min = base_time - variation;
    double max = base_time + variation;
    double work_time = ((double)rand() / RAND_MAX) * (max - min) + min;
    if (work_time < 0.1) work_time = 0.1;
    usleep(work_time * 1000000);
}

int choose_random_item(int num_items) {
    if (num_items <= 0) return 0;
    return rand() % num_items;
}

void print_timestamp() {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    printf("[%02d:%02d:%02d] ", t->tm_hour, t->tm_min, t->tm_sec);
}