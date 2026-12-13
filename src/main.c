#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "event.h"
#include "parser.h"
#include "db.h"
#include "net.h"

static void import_file(CalendarContext *ctx, const char *path) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        perror("Failed to open SMS import file");
        return;
    }
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        if (strlen(line) > 1) {
            process_sms_message(ctx, line);
        }
    }
    fclose(fp);
}

static void add_manual_event(CalendarContext *ctx) {
    Event e;
    memset(&e, 0, sizeof(Event));

    printf("Appointment Title: ");
    fgets(e.title, MAX_STR, stdin);
    e.title[strcspn(e.title, "\n")] = '\0';

    printf("Doctor/Provider: ");
    fgets(e.provider, MAX_STR, stdin);
    e.provider[strcspn(e.provider, "\n")] = '\0';

    printf("Location: ");
    fgets(e.location, MAX_STR, stdin);
    e.location[strcspn(e.location, "\n")] = '\0';

    printf("Date (YYYY-MM-DD): ");
    fgets(e.date, sizeof(e.date), stdin);
    e.date[strcspn(e.date, "\n")] = '\0';

    printf("Start Time (HH:MM 24h): ");
    fgets(e.start_time, sizeof(e.start_time), stdin);
    e.start_time[strcspn(e.start_time, "\n")] = '\0';

    char dur[16];
    printf("Duration (minutes): ");
    fgets(dur, sizeof(dur), stdin);
    e.duration_mins = atoi(dur);
    e.status = STATUS_CONFIRMED;

    pthread_mutex_lock(&ctx->lock);
    e.id = ctx->next_id++;
    insert_event_sorted(&ctx->head, e);
    db_save_event(&e);
    pthread_mutex_unlock(&ctx->lock);

    printf("Appointment saved (ID %d).\n", e.id);
}

static void delete_event_by_id(CalendarContext *ctx) {
    char buf[32];
    printf("Enter Event ID to permanently delete: ");
    fgets(buf, sizeof(buf), stdin);
    int target_id = atoi(buf);

    pthread_mutex_lock(&ctx->lock);
    EventNode *curr = ctx->head;
    EventNode *prev = NULL;
    bool removed = false;

    while (curr != NULL) {
        if (curr->data.id == target_id) {
            if (prev) prev->next = curr->next;
            else ctx->head = curr->next;
            free(curr);
            db_delete_event(target_id);
            removed = true;
            break;
        }
        prev = curr;
        curr = curr->next;
    }
    pthread_mutex_unlock(&ctx->lock);

    if (removed) printf("Deleted appointment ID %d from database.\n", target_id);
    else printf("Event ID %d not found.\n", target_id);
}

int main(int argc, char *argv[]) {
    CalendarContext ctx;
    ctx.head = NULL;
    ctx.port = DEFAULT_PORT;
    pthread_mutex_init(&ctx.lock, NULL);

    // Load persisted appointments from gdbm
    ctx.next_id = db_load_all(&ctx.head);

    // Handle optional CLI arguments (--port, --import-sms, --export-ics)
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            ctx.port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--import-sms") == 0 && i + 1 < argc) {
            import_file(&ctx, argv[++i]);
        } else if (strcmp(argv[i], "--export-ics") == 0 && i + 1 < argc) {
            const char *out = argv[++i];
            if (export_calendar_ics(ctx.head, out)) {
                printf("Exported calendar to %s\n", out);
            }
            return 0;
        }
    }

    // Start background TCP listener for simulated doctor texts
    pthread_t net_tid;
    pthread_create(&net_tid, NULL, sms_listener_thread, &ctx);
    pthread_detach(net_tid);

    char choice[16];
    while (1) {
        printf("\n--- Doctor-Text Calendar Management System ---\n");
        printf("1. View All Appointments\n");
        printf("2. Add Manual Appointment\n");
        printf("3. Delete Appointment by ID\n");
        printf("4. Import Test SMS File (data/sample_texts.txt)\n");
        printf("5. Export Calendar to .ics (appointments.ics)\n");
        printf("6. Exit\n> ");

        if (!fgets(choice, sizeof(choice), stdin)) break;

        switch (atoi(choice)) {
            case 1:
                pthread_mutex_lock(&ctx.lock);
                print_calendar(ctx.head);
                pthread_mutex_unlock(&ctx.lock);
                break;
            case 2:
                add_manual_event(&ctx);
                break;
            case 3:
                delete_event_by_id(&ctx);
                break;
            case 4:
                import_file(&ctx, "data/sample_texts.txt");
                break;
            case 5:
                pthread_mutex_lock(&ctx.lock);
                if (export_calendar_ics(ctx.head, "appointments.ics")) {
                    printf("Exported appointments.ics successfully!\n");
                }
                pthread_mutex_unlock(&ctx.lock);
                break;
            case 6:
                pthread_mutex_lock(&ctx.lock);
                free_calendar(&ctx.head);
                pthread_mutex_unlock(&ctx.lock);
                pthread_mutex_destroy(&ctx.lock);
                printf("Goodbye!\n");
                return 0;
            default:
                printf("Invalid option.\n");
        }
    }
    return 0;
}
