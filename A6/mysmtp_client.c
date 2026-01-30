/*
    ===================================== 
    Assignment 6 Submission 
    Name: Heyramb Agrawal 
    Roll number: 22CS30030
    ===================================== 
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/stat.h>

#define BUFFER_SIZE 1024

// Helper function to send a null-terminated string over a socket.
void send_command(int sockfd, const char *cmd) {
    if(send(sockfd, cmd, strlen(cmd)+1, 0) == -1) {
        perror("send");
        exit(1);
    }
}

// Helper function to receive a null-terminated message from the socket.
void recv_response(int sockfd, char *buffer, int size) {
    memset(buffer, 0, size);
    int total = 0;
    while(total < size - 1) {
        int n = recv(sockfd, buffer + total, 1, 0);
        if(n <= 0) break;
        if(buffer[total] == '\0') break;
        total++;
    }
}

int main(int argc, char *argv[]){
    if(argc != 3){
        printf("Usage: %s <Server_IP> <Port>\n", argv[0]);
        exit(1);
    }
    
    char *server_ip = argv[1];
    int port = atoi(argv[2]);
    
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd == -1){
        perror("socket");
        exit(1);
    }
    
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    if(inet_pton(AF_INET, server_ip, &serv_addr.sin_addr) <= 0){
        perror("inet_pton");
        exit(1);
    }
    
    if(connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0){
        perror("connect");
        exit(1);
    }
    
    printf("Connected to My_SMTP server.\n");
    
    char sendBuf[BUFFER_SIZE];
    char recvBuf[BUFFER_SIZE];
    
    while(1) {
        printf("> ");
        if(fgets(sendBuf, sizeof(sendBuf), stdin) == NULL) break;
        sendBuf[strcspn(sendBuf, "\n")] = '\0';
        
        // If the command is DATA, handle multi-line input.
        if(strncmp(sendBuf, "DATA", 4) == 0) {
            send_command(sockfd, sendBuf);
            recv_response(sockfd, recvBuf, sizeof(recvBuf));
            printf("%s", recvBuf);
            printf("Enter your message (end with a single dot '.'):\n");
            while(1) {
                char dataLine[BUFFER_SIZE];
                if(fgets(dataLine, sizeof(dataLine), stdin) == NULL) break;
                send_command(sockfd, dataLine);
                if(strcmp(dataLine, ".\n") == 0 )
                    break;
            }

            recv_response(sockfd, recvBuf, sizeof(recvBuf));
            printf("%s", recvBuf);
        } else {

            send_command(sockfd, sendBuf);
            // For LIST and GET_MAIL, we expect two messages (an OK and then data)
            if(strncmp(sendBuf, "LIST", 4) == 0 || strncmp(sendBuf, "GET_MAIL", 8) == 0) {
                // First response: expected "200 OK" or error message
                recv_response(sockfd, recvBuf, sizeof(recvBuf));
                printf("%s", recvBuf);
                
                // If the response is "200 OK", then loop until the termination message is received.
                if(strncmp(recvBuf, "200 OK", 6) == 0) {
                    while(1) {
                        memset(recvBuf, 0, sizeof(recvBuf));
                        recv_response(sockfd, recvBuf, sizeof(recvBuf));
                        // Check if termination marker (e.g., "300 END") is received.
                        if(strncmp(recvBuf, "300", 3) == 0) {
                            break;
                        }
                        // Otherwise, print the received data.
                        printf("%s", recvBuf);
                    }
                }
            } else {
                // For other commands, one response is expected.
                recv_response(sockfd, recvBuf, sizeof(recvBuf));
                printf("%s", recvBuf);
            }
            // If QUIT command is sent, exit the loop.
            if(strncmp(sendBuf, "QUIT", 4) == 0){
                char message[20];
                memset(message, 0, 20);
                strcpy(message, "QUIT");
                send(sockfd, message, strlen(message)+1, 0);
                break;
            }
               
        }
    }
    
    close(sockfd);
    return 0;
}
