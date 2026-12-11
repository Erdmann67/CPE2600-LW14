/*
 * CPE2600 Lab 14 - Sockets
 * Name: nick erdmann
 * Date: 12/3/26
 * File: Client.c
 * prompts client to send requests
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

// define some constants
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1"
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr;
int sock, r;

int client_init(void);

int main(void)
{
    char account[MAX];
    char action[MAX];
    char ans[MAX];

    client_init();

    // get the account number
    printf("enter account number: ");
    if (fgets(account, MAX, stdin) == NULL)
        return 1;

    account[strcspn(account, "\n")] = 0;
    memset(line, 0, MAX);
    snprintf(line, MAX, "%s", account);
    write(sock, line, MAX);

    while (1)
    {
        printf("enter command (withdraw <amount>, deposit <amount>, balance, exit): ");

        if (fgets(action, MAX, stdin) == NULL)
            break;

        action[strcspn(action, "\n")] = 0;

        if (strlen(action) == 0)
            continue;

        memset(line, 0, MAX);
        snprintf(line, MAX, "%s", action);

        // send command to server
        write(sock, line, MAX);

        if (!strcmp(action, "exit"))
            break;

        // get server response
        memset(ans, 0, MAX);
        r = read(sock, ans, MAX);

        if (r <= 0)
        {
            printf("server disconnected\n");
            break;
        }

        printf("server response: %s\n", ans);
    }

    close(sock);
    printf("client closed\n");

    return 0;
}

int client_init(void)
{
    printf("create stream socket\n");

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (sock < 0)
    {
        printf("socket call failed\n");
        exit(1);
    }

    printf("fill server address with host IP and Port number\n");

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
    server_addr.sin_port = htons(SERVER_PORT);

    printf("connect to server\n");

    r = connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr));

    if (r < 0)
    {
        printf("connect failed\n");
        close(sock);
        exit(1);
    }

    printf("connected ok\n");
    printf("client init done\n");

    return 0;
}