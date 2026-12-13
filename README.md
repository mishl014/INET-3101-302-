# VA Appointment Companion: Automated SMS Calendar System (INET 3101 Capstone)

A C-based calendar management application designed for Veterans Affairs (VA) healthcare scheduling, built to help veterans and individuals living with memory challenges automatically capture, organize, and track their medical appointments without manual data entry.
---
https://www.youtube.com/watch?v=z7y2qKREWvw&t=15s
---

## 1. Problem Statement
Managing frequent VA clinic visits, specialty referrals, and follow-up appointments can be overwhelming—especially for veterans dealing with memory issues (such as TBI, cognitive fatigue, or post-traumatic stress). VA clinics send automated text message reminders, rescheduling notices, and cancellations, yet relying on a patient to manually read every text, transcribe dates and times into a calendar, and spot overlapping appointments often leads to missed care or double-booking.

This project solves that problem by acting as an automated scheduling bridge: it listens for incoming clinic SMS feeds over a TCP socket, parses appointment details automatically, checks for time conflicts, stores records in a persistent `gdbm` database, and exports `.ics` calendar files so appointments appear directly in the user's everyday phone or desktop calendar.

---

## 2. Design and Architecture Details
The application is structured into modular header (`include/`) and source (`src/`) files and compiled with a `Makefile` into two executables: `cal_server` (the main calendar engine and interactive menu) and `sms_sim` (the simulated VA clinic text message sender).

* **Calendar ADT & Conflict Detection (`include/event.h`, `src/event.c`)**
  * Models each VA visit with an `Event` struct containing `id`, `title`, `provider`, `location`, `date` (`YYYY-MM-DD`), `start_time` (`HH:MM`), `duration_mins`, and `status`.
  * Maintains appointments in a chronologically sorted singly linked list (`EventNode`) so the user always sees their upcoming schedule in order.
  * Automatically runs `has_time_conflict()` upon insertion, converting start and end times into minutes from midnight to catch overlapping appointments on the same day and flag them as `STATUS_CONFLICT` before a double-booking happens.
* **Simulated Clinic SMS Feed & Parser (`src/sms_sim.c`, `include/parser.h`, `src/parser.c`)**
  * `sms_sim` streams simulated VA clinic text messages (`NEW`, `UPD`, and `DEL` commands) from `data/sample_texts.txt` over a TCP connection to `cal_server`.
  * `parser.c` uses reentrant string tokenization (`strtok_r`) to safely parse pipe-delimited messages into `ParsedSms` command structs, automatically updating or cancelling existing appointments when a clinic sends a schedule change.
* **Concurrent Socket Server & CLI (`include/net.h`, `src/net.c`, `src/main.c`)**
  * Uses POSIX TCP sockets (`AF_INET`, `SOCK_STREAM`) running inside a detached background `pthread` (`sms_listener_thread`) so incoming clinic texts update the calendar automatically without interrupting the user's terminal menu.
  * Synchronizes access to the shared linked list and database with a `pthread_mutex_t` lock to prevent race conditions.
  * Supports CLI flags (`--port`, `--import-sms <file>`, `--export-ics <file>`) alongside a straightforward numbered menu designed to minimize cognitive load.
* **Persistent Storage & `.ics` Calendar Export (`include/db.h`, `src/db.c`)**
  * Backs the schedule with GNU `gdbm` (`calendar.db`) so appointments survive system restarts and support full Create, Read, Update, and Delete (CRUD) operations.
  * Exports active appointments to standard iCalendar format (`appointments.ics`) so users can load their VA schedule directly into Outlook, Apple Calendar, or Google Calendar for native device notifications.

### Build & Run Instructions
```bash
# Compile both cal_server and sms_sim
make

# Terminal 1: Start the VA calendar server and menu
./cal_server

# Terminal 2: Stream simulated VA clinic text messages
./sms_sim data/sample_texts.txt


eof
