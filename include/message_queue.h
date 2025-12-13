#ifndef MESSAGE_QUEUE_H
#define MESSAGE_QUEUE_H

#include <sys/msg.h>

#define MSG_KEY 0x9ABC
#define MSG_TYPE_PAGAMENTO 1
#define MSG_TYPE_PRIMO 2      // Cambiato da PRIMO a PRIMI
#define MSG_TYPE_SECONDO 3
#define MSG_TYPE_COFFEE 4

typedef struct {
    long mtype;
    int pid_utente;
    int num_primi;
    int num_secondi;
    int num_coffee;
    double importo;
} MessaggioPagamento;

typedef struct {
    long mtype;
    int pid_utente;
    int piatto_scelto;  // indice del piatto scelto (0, 1, 2...)
    int alternativo;    // piatto alternativo se il primo non disponibile
} MessaggioPiatto;


int create_message_queue();
int delete_message_queue();

#endif