/*
 * CPE2600 Lab 14 - Sockets
 * Name: nick erdmann
 * Date: 12/3/26
 * File: Server.c
 * Processes requests
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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
#define MAX_ACCOUNTS 100

typedef struct
{
    char number[32];
    double balance;
} Account;

Account accounts[MAX_ACCOUNTS];
int account_count = 0;

char line[BUFLEN];
struct sockaddr_in server_addr, client_addr;
int mysock, csock, r, len, n;

int server_init(void);
Account *get_account(char *number);
void write_log(char *account, char *action, double amount, double balance);
void handle_client(void);

int main(void)
{
    server_init();

    while (1)
    {
        printf("server: accepting new connection ...\n");

        len = sizeof(client_addr);
        csock = accept(mysock, (struct sockaddr *)&client_addr, (socklen_t *)&len);

        if (csock < 0)
        {
            printf("server accept error\n");
            continue;
        }

        printf("server accepted a client connection\n");

        printf("client: IP= %s port=%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        handle_client();
        close(csock);
    }

    close(mysock);

    return 0;
}

void handle_client(void)
{
    char account_number[32];
    char action[MAX];
    char response[MAX];
    char command[32];
    double amount;
    Account *account;

    // get account number
    memset(line, 0, MAX);
    n = read(csock, line, MAX);

    if (n <= 0)
        return;

    sscanf(line, "%31s", account_number);

    account = get_account(account_number);

    if (account == NULL)
    {
        snprintf(response, MAX, "account limit reached");

        memset(line, 0, MAX);
        snprintf(line, MAX, "%s", response);

        write(csock, line, MAX);
        return;
    }

    while (1)
    {
        memset(action, 0, MAX);
        n = read(csock, action, MAX);

        if (n <= 0)
        {
            printf("server client disconnected\n");
            break;
        }

        sscanf(action, "%31s", command);
        memset(response, 0, MAX);

        if (!strcmp(command, "exit"))
        {
            printf("client requested exit\n");
            break;
        }
        else if (!strcmp(command, "balance"))
        {
            snprintf(response, MAX,
                     "current balance: $%.2f",
                     account->balance);
        }
        else if (!strcmp(command, "deposit") ||
                 !strcmp(command, "withdraw"))
        {
            if (sscanf(action, "%*s %lf", &amount) != 1 || amount <= 0)
            {
                snprintf(response, MAX, "invalid amount");
            }
            else if (!strcmp(command, "withdraw") &&
                     amount > account->balance)
            {
                snprintf(response, MAX,
                         "withdrawal denied, insufficient funds");
            }
            else
            {
                if (!strcmp(command, "deposit"))
                {
                    account->balance += amount;

                    snprintf(response, MAX,
                             "deposit of $%.2f successful, new balance: $%.2f",
                             amount, account->balance);

                    write_log(account_number, "Deposit",
                              amount, account->balance);
                }
                else
                {
                    account->balance -= amount;

                    snprintf(response, MAX,
                             "withdrawal of $%.2f successful, new balance: $%.2f",
                             amount, account->balance);

                    write_log(account_number, "Withdrawal",
                              amount, account->balance);
                }
            }
        }
        else
        {
            snprintf(response, MAX, "invalid command");
        }

        // send response to client
        memset(line, 0, MAX);
        snprintf(line, MAX, "%s", response);

        write(csock, line, MAX);
    }
}

Account *get_account(char *number)
{
    int i;

    for (i = 0; i < account_count; i++)
    {
        if (!strcmp(accounts[i].number, number))
            return &accounts[i];
    }

    if (account_count >= MAX_ACCOUNTS)
        return NULL;

    strcpy(accounts[account_count].number, number);
    accounts[account_count].balance = 1000.00;

    account_count++;

    return &accounts[account_count - 1];
}

void write_log(char *account, char *action, double amount, double balance)
{
    FILE *file;
    time_t now;
    struct tm *time_info;
    char timestamp[64];

    file = fopen("transactions.log", "a");

    if (file == NULL)
    {
        printf("could not open log file\n");
        return;
    }

    now = time(NULL);
    time_info = localtime(&now);

    strftime(timestamp, sizeof(timestamp),
             "%a %b %d %H:%M:%S %Y", time_info);

    fprintf(file,
            "%s - Account: %s - %s of $%.2f successful. New balance: $%.2f\n",
            timestamp, account, action, amount, balance);

    fclose(file);
}

int server_init(void)
{
    int option = 1;

    printf("create stream socket\n");

    mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (mysock < 0)
    {
        printf("socket call failed\n");
        exit(1);
    }

    setsockopt(mysock, SOL_SOCKET, SO_REUSEADDR,
               &option, sizeof(option));

    printf("fill server address with host IP and Port number\n");

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);

    printf("bind the socket\n");

    r = bind(mysock, (struct sockaddr *)&server_addr,
             sizeof(server_addr));

    if (r < 0)
    {
        printf("bind failed\n");
        close(mysock);
        exit(1);
    }

    printf("server is listening\n");

    listen(mysock, 5);

    printf("server init done\n");

    return 0;
}