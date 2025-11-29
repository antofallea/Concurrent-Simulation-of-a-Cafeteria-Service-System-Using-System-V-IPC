#ifndef MESSAGE_QUEUE_H
#define MESSAGE_QUEUE_H

#include <sys/msg.h>

#define MSG_KEY 0x9ABC
#define MSG_TYPE_PAGAMENTO 1

typedef struct {
    long mtype;
    int pid_utente;
    int num_primi;
    int num_secondi;
    int num_coffee;
    double importo;
} MessaggioPagamento;

int create_message_queue();
int delete_message_queue();

#endif