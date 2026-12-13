CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude
LDFLAGS = -lgdbm -lpthread

SRC_DIR = src
OBJ_DIR = build

SERVER_SRCS = $(SRC_DIR)/main.c $(SRC_DIR)/event.c $(SRC_DIR)/parser.c $(SRC_DIR)/db.c $(SRC_DIR)/net.c
SERVER_OBJS = $(SERVER_SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

CLIENT_SRCS = $(SRC_DIR)/sms_sim.c
CLIENT_OBJS = $(CLIENT_SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

all: $(OBJ_DIR) cal_server sms_sim

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

cal_server: $(SERVER_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

sms_sim: $(CLIENT_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) cal_server sms_sim *.db *.ics

.PHONY: all clean
