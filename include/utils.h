#ifndef UTILS_H
#define UTILS_H

#include <sys/time.h>
#include <stdlib.h>
#include <unistd.h>

double get_current_time();
void simulate_work(int base_time, double variation_percent);
int choose_random_item(int num_items);
void print_timestamp();

#endif