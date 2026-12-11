CC = gcc
CFLAGS = -Wall -Wextra -std=c11

all: Client Server

Client: Client.c
	$(CC) $(CFLAGS) Client.c -o Client

Server: Server.c
	$(CC) $(CFLAGS) Server.c -o Server

clean:
	rm -f Client Server
