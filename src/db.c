#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gdbm.h>
#include "db.h"

bool db_save_event(const Event *e) {
    GDBM_FILE dbf = gdbm_open(DB_FILE, 0, GDBM_WRCREAT, 0644, NULL);
    if (!dbf) {
        fprintf(stderr, "gdbm_open failed: %s\n", gdbm_strerror(gdbm_errno));
        return false;
    }

    char key_buf[32];
    snprintf(key_buf, sizeof(key_buf), "%d", e->id);

    datum key = { key_buf, (int)strlen(key_buf) + 1 };
    datum content = { (char *)e, sizeof(Event) };

    int rc = gdbm_store(dbf, key, content, GDBM_REPLACE);
    gdbm_close(dbf);
    return rc == 0;
}

bool db_delete_event(int id) {
    GDBM_FILE dbf = gdbm_open(DB_FILE, 0, GDBM_WRCREAT, 0644, NULL);
    if (!dbf) return false;

    char key_buf[32];
    snprintf(key_buf, sizeof(key_buf), "%d", id);
    datum key = { key_buf, (int)strlen(key_buf) + 1 };

    int rc = gdbm_delete(dbf, key);
    gdbm_close(dbf);
    return rc == 0;
}

int db_load_all(EventNode **head) {
    GDBM_FILE dbf = gdbm_open(DB_FILE, 0, GDBM_READER, 0644, NULL);
    if (!dbf) {
        // First run before calendar.db exists
        return 1;
    }

    int max_id = 0;
    datum key = gdbm_firstkey(dbf);
    while (key.dptr != NULL) {
        datum content = gdbm_fetch(dbf, key);
        if (content.dptr != NULL && content.dsize == sizeof(Event)) {
            Event e;
            memcpy(&e, content.dptr, sizeof(Event));
            if (e.id > max_id) max_id = e.id;
            insert_event_sorted(head, e);
            free(content.dptr);
        }
        datum next_key = gdbm_nextkey(dbf, key);
        free(key.dptr);
        key = next_key;
    }

    gdbm_close(dbf);
    return max_id + 1;
}

bool export_calendar_ics(const EventNode *head, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        perror("fopen .ics failed");
        return false;
    }

    fprintf(fp, "BEGIN:VCALENDAR\r\n");
    fprintf(fp, "VERSION:2.0\r\n");
    fprintf(fp, "PRODID:-//INET3101//DoctorTextCalendar//EN\r\n");

    for (const EventNode *curr = head; curr != NULL; curr = curr->next) {
        const Event *e = &curr->data;
        if (e->status == STATUS_CANCELLED) continue;

        // Convert YYYY-MM-DD and HH:MM into iCalendar basic format YYYYMMDDTHHMM00
        int y = 0, m = 0, d = 0, hr = 0, min = 0;
        sscanf(e->date, "%d-%d-%d", &y, &m, &d);
        sscanf(e->start_time, "%d:%d", &hr, &min);

        int end_total = hr * 60 + min + e->duration_mins;
        int end_hr = (end_total / 60) % 24;
        int end_min = end_total % 60;

        fprintf(fp, "BEGIN:VEVENT\r\n");
        fprintf(fp, "UID:appt-%d@inet3101.local\r\n", e->id);
        fprintf(fp, "DTSTART:%04d%02d%02dT%02d%02d00\r\n", y, m, d, hr, min);
        fprintf(fp, "DTEND:%04d%02d%02dT%02d%02d00\r\n", y, m, d, end_hr, end_min);
        fprintf(fp, "SUMMARY:%s - %s\r\n", e->title, e->provider);
        fprintf(fp, "LOCATION:%s\r\n", e->location);
        fprintf(fp, "STATUS:%s\r\n",
                e->status == STATUS_CONFLICT ? "TENTATIVE" : "CONFIRMED");
        fprintf(fp, "END:VEVENT\r\n");
    }

    fprintf(fp, "END:VCALENDAR\r\n");
    fclose(fp);
    return true;
}
