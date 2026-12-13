#ifndef EVENT_H
#define EVENT_H

#include <stdbool.h>

#define MAX_STR 128

typedef enum {
    STATUS_CONFIRMED,
    STATUS_TENTATIVE,
    STATUS_CANCELLED,
    STATUS_CONFLICT
} EventStatus;

typedef struct {
    int id;
    char title[MAX_STR];       // e.g., "Dental Cleaning"
    char provider[MAX_STR];    // e.g., "Dr. Sarah Jenkins"
    char location[MAX_STR];    // e.g., "Downtown Dental"
    char date[16];             // YYYY-MM-DD
    char start_time[8];        // HH:MM (24-hour)
    int duration_mins;         // e.g., 60
    EventStatus status;
} Event;

typedef struct EventNode {
    Event data;
    struct EventNode *next;
} EventNode;

// Core ADT operations
EventNode* create_event_node(Event e);
void insert_event_sorted(EventNode **head, Event e);
bool has_time_conflict(EventNode *head, const Event *candidate);
void print_calendar(const EventNode *head);
void free_calendar(EventNode **head);

#endif
