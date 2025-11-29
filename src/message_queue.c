#include <sys/msg.h>
#include <stdio.h>
#include "../include/message_queue.h"

int create_message_queue() {
    int msgid = msgget(MSG_KEY, 0644 | IPC_CREAT);
    return msgid;
}

int delete_message_queue() {
    int msgid = msgget(MSG_KEY, 0644);
    if (msgid == -1) return 0;
    return msgctl(msgid, IPC_RMID, NULL);
}