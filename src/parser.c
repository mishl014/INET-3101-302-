#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

static void trim_newline(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

ParsedSms parse_sms_line(const char *line, int next_id) {
    ParsedSms result;
    memset(&result, 0, sizeof(ParsedSms));
    result.type = CMD_INVALID;

    char buf[512];
    strncpy(buf, line, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    trim_newline(buf);

    char *saveptr = NULL;
    char *cmd = strtok_r(buf, "|", &saveptr);
    if (!cmd) return result;

    if (strcmp(cmd, "NEW") == 0) {
        char *provider = strtok_r(NULL, "|", &saveptr);
        char *title    = strtok_r(NULL, "|", &saveptr);
        char *date     = strtok_r(NULL, "|", &saveptr);
        char *time     = strtok_r(NULL, "|", &saveptr);
        char *dur_str  = strtok_r(NULL, "|", &saveptr);
        char *location = strtok_r(NULL, "|", &saveptr);

        if (provider && title && date && time && dur_str && location) {
            result.type = CMD_NEW;
            result.event.id = next_id;
            strncpy(result.event.provider, provider, MAX_STR - 1);
            strncpy(result.event.title, title, MAX_STR - 1);
            strncpy(result.event.date, date, sizeof(result.event.date) - 1);
            strncpy(result.event.start_time, time, sizeof(result.event.start_time) - 1);
            result.event.duration_mins = atoi(dur_str);
            strncpy(result.event.location, location, MAX_STR - 1);
            result.event.status = STATUS_CONFIRMED;
        }
    } else if (strcmp(cmd, "UPD") == 0) {
        char *provider = strtok_r(NULL, "|", &saveptr);
        char *date     = strtok_r(NULL, "|", &saveptr);
        char *new_time = strtok_r(NULL, "|", &saveptr);

        if (provider && date && new_time) {
            result.type = CMD_UPDATE;
            strncpy(result.event.provider, provider, MAX_STR - 1);
            strncpy(result.event.date, date, sizeof(result.event.date) - 1);
            strncpy(result.event.start_time, new_time, sizeof(result.event.start_time) - 1);
        }
    } else if (strcmp(cmd, "DEL") == 0) {
        char *provider = strtok_r(NULL, "|", &saveptr);
        char *date     = strtok_r(NULL, "|", &saveptr);

        if (provider && date) {
            result.type = CMD_DELETE;
            strncpy(result.event.provider, provider, MAX_STR - 1);
            strncpy(result.event.date, date, sizeof(result.event.date) - 1);
        }
    }

    return result;
}
