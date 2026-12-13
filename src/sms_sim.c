#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int main(int argc, char *argv[]) {
    const char *file_path = (argc > 1) ? argv[1] : "data/sample_texts.txt";
    int port = (argc > 2) ? atoi(argv[2]) : 8080;

    FILE *fp = fopen(file_path, "r");
    if (!fp) {
        perror("Failed to open test SMS file");
        return 1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        fclose(fp);
        return 1;
    }

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection to cal_server failed (is ./cal_server running?)");
        close(sock);
        fclose(fp);
        return 1;
    }

    printf("[SMS SIMULATOR] Connected to Calendar Server on port %d.\n", port);

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        if (strlen(line) <= 1) continue;
        printf("[SMS SIMULATOR] Sending -> %s", line);
        send(sock, line, strlen(line), 0);
        sleep(1); // Pause 1s between texts to simulate real-time arrival
    }

    printf("[SMS SIMULATOR] Finished sending all test messages.\n");
    close(sock);
    fclose(fp);
    return 0;
}
