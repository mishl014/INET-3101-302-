#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "event.h"

static int time_to_minutes(const char *hhmm) {
    int h = 0, m = 0;
    if (sscanf(hhmm, "%d:%d", &h, &m) != 2) return 0;
    return h * 60 + m;
}

static const char* status_to_str(EventStatus s) {
    switch (s) {
        case STATUS_CONFIRMED: return "CONFIRMED";
        case STATUS_TENTATIVE: return "TENTATIVE";
        case STATUS_CANCELLED: return "CANCELLED";
        case STATUS_CONFLICT:  return "CONFLICT!";
        default:               return "UNKNOWN";
    }
}

EventNode* create_event_node(Event e) {
    EventNode *node = (EventNode*)malloc(sizeof(EventNode));
    if (!node) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }
    node->data = e;
    node->next = NULL;
    return node;
}

bool has_time_conflict(EventNode *head, const Event *candidate) {
    int cand_start = time_to_minutes(candidate->start_time);
    int cand_end   = cand_start + candidate->duration_mins;

    for (EventNode *curr = head; curr != NULL; curr = curr->next) {
        if (curr->data.status == STATUS_CANCELLED) continue;
        if (strcmp(curr->data.date, candidate->date) == 0) {
            int exist_start = time_to_minutes(curr->data.start_time);
            int exist_end   = exist_start + curr->data.duration_mins;
            if (cand_start < exist_end && cand_end > exist_start) {
                return true;
            }
        }
    }
    return false;
}

void insert_event_sorted(EventNode **head, Event e) {
    if (has_time_conflict(*head, &e)) {
        e.status = STATUS_CONFLICT;
    }

    EventNode *new_node = create_event_node(e);

    if (*head == NULL ||
        strcmp(e.date, (*head)->data.date) < 0 ||
        (strcmp(e.date, (*head)->data.date) == 0 &&
         strcmp(e.start_time, (*head)->data.start_time) < 0)) {
        new_node->next = *head;
        *head = new_node;
        return;
    }

    EventNode *curr = *head;
    while (curr->next != NULL) {
        int cmp_date = strcmp(e.date, curr->next->data.date);
        if (cmp_date < 0 || (cmp_date == 0 && strcmp(e.start_time, curr->next->data.start_time) < 0)) {
            break;
        }
        curr = curr->next;
    }
    new_node->next = curr->next;
    curr->next = new_node;
}

void print_calendar(const EventNode *head) {
    printf("\n=========================================================================================\n");
    printf("%-4s | %-10s | %-5s | %-4s | %-20s | %-18s | %-10s\n",
           "ID", "Date", "Time", "Dur", "Provider", "Title", "Status");
    printf("-----------------------------------------------------------------------------------------\n");

    if (!head) {
        printf("  (No appointments scheduled)\n");
    }

    for (const EventNode *curr = head; curr != NULL; curr = curr->next) {
        const Event *e = &curr->data;
        printf("%-4d | %-10s | %-5s | %3dm | %-20s | %-18s | %-10s\n",
               e->id, e->date, e->start_time, e->duration_mins,
               e->provider, e->title, status_to_str(e->status));
    }
    printf("=========================================================================================\n\n");
}

void free_calendar(EventNode **head) {
    EventNode *curr = *head;
    while (curr != NULL) {
        EventNode *tmp = curr;
        curr = curr->next;
        free(tmp);
    }
    *head = NULL;
}
