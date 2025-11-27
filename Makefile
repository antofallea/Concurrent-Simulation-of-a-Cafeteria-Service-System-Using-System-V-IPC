
CC=gcc
CFLAGS=-Wall -Wextra -Wvla -Werror -D_GNU_SOURCE -pthread
LDFLAGS=-lrt

SRCDIR=src
BINS=manager operator cashier user add_users comm_disorder

all: $(BINS)

manager: $(SRCDIR)/manager.c $(SRCDIR)/common.h
	$(CC) $(CFLAGS) -o manager $(SRCDIR)/manager.c $(LDFLAGS)

operator: $(SRCDIR)/operator.c $(SRCDIR)/common.h
	$(CC) $(CFLAGS) -o operator $(SRCDIR)/operator.c $(LDFLAGS)

cashier: $(SRCDIR)/cashier.c $(SRCDIR)/common.h
	$(CC) $(CFLAGS) -o cashier $(SRCDIR)/cashier.c $(LDFLAGS)

user: $(SRCDIR)/user.c $(SRCDIR)/common.h
	$(CC) $(CFLAGS) -o user $(SRCDIR)/user.c $(LDFLAGS)

add_users: $(SRCDIR)/add_users.c $(SRCDIR)/common.h
	$(CC) $(CFLAGS) -o add_users $(SRCDIR)/add_users.c $(LDFLAGS)

comm_disorder: $(SRCDIR)/comm_disorder.c $(SRCDIR)/common.h
	$(CC) $(CFLAGS) -o comm_disorder $(SRCDIR)/comm_disorder.c $(LDFLAGS)

clean:
	rm -f $(BINS) *.o *.csv sim_day_*.csv shm_* msg_* sem_*

.PHONY: all clean
