#ifndef NET_H
#define NET_H

#include <pthread.h>
#include "event.h"

#define DEFAULT_PORT 8080

typedef struct {
    EventNode *head;
    int next_id;
    pthread_mutex_t lock;
    int port;
} CalendarContext;

void* sms_listener_thread(void *arg);
void process_sms_message(CalendarContext *ctx, const char *raw_msg);

#endif
