#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "net.h"
#include "parser.h"
#include "db.h"

void process_sms_message(CalendarContext *ctx, const char *raw_msg) {
    pthread_mutex_lock(&ctx->lock);

    ParsedSms cmd = parse_sms_line(raw_msg, ctx->next_id);

    if (cmd.type == CMD_NEW) {
        ctx->next_id++;
        insert_event_sorted(&ctx->head, cmd.event);
        db_save_event(&cmd.event);
        printf("\n[SMS INGEST] Added: %s (%s) on %s at %s %s\n> ",
               cmd.event.title, cmd.event.provider,
               cmd.event.date, cmd.event.start_time,
               has_time_conflict(ctx->head, &cmd.event) ? "[WARNING: TIME CONFLICT]" : "");
        fflush(stdout);
    } else if (cmd.type == CMD_UPDATE) {
        bool found = false;
        for (EventNode *curr = ctx->head; curr != NULL; curr = curr->next) {
            if (strcmp(curr->data.provider, cmd.event.provider) == 0 &&
                strcmp(curr->data.date, cmd.event.date) == 0 &&
                curr->data.status != STATUS_CANCELLED) {
                strncpy(curr->data.start_time, cmd.event.start_time, sizeof(curr->data.start_time) - 1);
                curr->data.status = STATUS_CONFIRMED;
                db_save_event(&curr->data);
                found = true;
                printf("\n[SMS INGEST] Rescheduled %s on %s to %s\n> ",
                       curr->data.provider, curr->data.date, curr->data.start_time);
                fflush(stdout);
                break;
            }
        }
        if (!found) {
            printf("\n[SMS INGEST] Update ignored (no matching appointment for %s on %s)\n> ",
                   cmd.event.provider, cmd.event.date);
            fflush(stdout);
        }
    } else if (cmd.type == CMD_DELETE) {
        bool found = false;
        for (EventNode *curr = ctx->head; curr != NULL; curr = curr->next) {
            if (strcmp(curr->data.provider, cmd.event.provider) == 0 &&
                strcmp(curr->data.date, cmd.event.date) == 0) {
                curr->data.status = STATUS_CANCELLED;
                db_save_event(&curr->data);
                found = true;
                printf("\n[SMS INGEST] Cancelled appointment with %s on %s\n> ",
                       curr->data.provider, curr->data.date);
                fflush(stdout);
                break;
            }
        }
        if (!found) {
            printf("\n[SMS INGEST] Cancel ignored (no matching appointment for %s)\n> ",
                   cmd.event.provider);
            fflush(stdout);
        }
    } else {
        printf("\n[SMS INGEST] Unrecognized message format: %s\n> ", raw_msg);
        fflush(stdout);
    }

    pthread_mutex_unlock(&ctx->lock);
}

void* sms_listener_thread(void *arg) {
    CalendarContext *ctx = (CalendarContext *)arg;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        return NULL;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(ctx->port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        return NULL;
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        close(server_fd);
        return NULL;
    }

    printf("[SERVER] Listening for simulated doctor SMS texts on port %d...\n", ctx->port);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) continue;

        char buffer[1024];
        ssize_t n;
        while ((n = recv(client_fd, buffer, sizeof(buffer) - 1, 0)) > 0) {
            buffer[n] = '\0';
            char *saveptr = NULL;
            char *line = strtok_r(buffer, "\n", &saveptr);
            while (line != NULL) {
                if (strlen(line) > 0) {
                    process_sms_message(ctx, line);
                }
                line = strtok_r(NULL, "\n", &saveptr);
            }
        }
        close(client_fd);
    }

    close(server_fd);
    return NULL;
}
