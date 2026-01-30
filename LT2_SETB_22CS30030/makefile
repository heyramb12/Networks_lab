all: server client

server: udp_logger_server.c
	gcc -Wall -o server udp_logger_server.c

client: udp_client.c
	gcc -Wall -o client udp_client.c

clean:
	rm -f server client