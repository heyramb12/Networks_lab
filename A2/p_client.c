#include<stdio.h>
#include<string.h>
#include<strings.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>

#define PORT 5000
#define MAXLINE 1000

int main(){
    char buffer[1000];
    char message[1000];

    int sockfd, n;
    struct sockaddr_in servaddr;

    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    strcpy(message, "hello server");
    sendto(sockfd, message, sizeof(message), 0, (struct sockaddr*)&servaddr,sizeof(servaddr));

    int q = recvfrom(sockfd, buffer, sizeof(buffer), 0, NULL, NULL);
    buffer[q] = '\0';
    buffer[strcspn(buffer, "\r\n")] = '\0';
    printf("Received message: %s\n", buffer);

    close(sockfd);
    return 0;
}