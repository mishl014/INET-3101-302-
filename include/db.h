#ifndef DB_H
#define DB_H

#include "event.h"

#define DB_FILE "calendar.db"

// Full CRUD operations backed by gdbm
bool db_save_event(const Event *e);
bool db_delete_event(int id);
int  db_load_all(EventNode **head);

// Export current calendar to standard iCalendar (.ics) format
bool export_calendar_ics(const EventNode *head, const char *filename);

#endif
