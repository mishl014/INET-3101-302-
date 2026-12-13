#ifndef PARSER_H
#define PARSER_H

#include "event.h"

typedef enum {
    CMD_NEW,
    CMD_UPDATE,
    CMD_DELETE,
    CMD_INVALID
} SmsCommandType;

typedef struct {
    SmsCommandType type;
    Event event;
} ParsedSms;

ParsedSms parse_sms_line(const char *line, int next_id);

#endif
