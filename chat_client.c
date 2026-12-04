#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "port_utils.h"
#include <pthread.h>

// stu.cs.jmu.edu IP address
#define SERVER_IP "134.126.141.221"
#define BUFFER_SIZE 1024
void print_menu(void);

void *write_worker(void *arg)
{
    char buffer[BUFFER_SIZE];
    char out[BUFFER_SIZE + 3];
    int server_fd = *(int*) arg;

    size_t n;
    while ((n = read(STDIN_FILENO, buffer, BUFFER_SIZE)) > 0)
    {
        buffer[strcspn(buffer, "\r\n")] = '\0';
        int len = snprintf(out, sizeof(out), "%s\r\n", buffer);
        if(write(server_fd, out, len) < 0)
            break;
    }
    shutdown(server_fd, SHUT_WR);
    return NULL;
}
int main(int argc, char *argv[]) {
    int client_fd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    int port;

    // Check command line arguments
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [optional_port]\n", argv[0]);
        exit(1);
    } else if (argc == 2) {
        // Override with user provided port
        port = atoi(argv[1]);
    } else {
        // Fetch default port from utility function
        char *port_str = get_port();
        port = atoi(port_str);
    }

    // Create the socket
    client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd < 0) {
        perror("[-] Socket creation failed");
        exit(1);
    }
    // Fill out the sockaddr struct
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    // Fill the IP address field in the sockaddr struct
    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) <= 0) {
        perror("[-] Invalid address");
        close(client_fd);
        exit(1);
    }
    // Connect to the server
    printf("[*] Connecting to %s:%d...\n", SERVER_IP, port);
    if (connect(client_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("[-] Connection failed");
        close(client_fd);
        exit(1);
    }
    printf("[+] Connected successfully.\n");
    print_menu();

    pthread_t thrid;
    pthread_create(&thrid, NULL, write_worker, &client_fd);

    // Read the response from the socket
    memset(buffer, 0, BUFFER_SIZE);
    int n;
    while ((n = read(client_fd, buffer, BUFFER_SIZE - 1)) > 0)
    {
        buffer[n] = '\0';
        printf("%s", buffer);
        fflush(stdout);
    }

    printf("server disconnected.\n");
    close(client_fd);
    return 0;
}

void print_menu(void)
{
    printf("\n===== Chat Menu =====\n");
    printf("Type the number, then any arguments the command needs.\n");
    printf("  1  JOIN <name>                  join the group\n");
    printf("  2  WHO                          list everyone in the group\n");
    printf("  3  MSG <text>                   send a message to the group\n");
    printf("  4  WHISPER <name> <text>        send a private message to one user\n");
    printf("  5  HEARTBEAT                    tell the server you're still here\n");
    printf("  6  LEAVE                        leave the group and disconnect\n");
    printf("Example: \"3 hello everyone\" sends MSG hello everyone\n");
    printf("=====================\n\n");
    fflush(stdout);
}
