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
#define MAX_CAPACITY 1024

int main(){
    char buffer[1000];
    char message[1000];

    int serverfd;
    socklen_t len;
    struct sockaddr_in servaddr, cliaddr;
    bzero(&servaddr, sizeof(servaddr));

    serverfd = socket(AF_INET, SOCK_DGRAM, 0);
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    servaddr.sin_port = htons(PORT);

    bind(serverfd, (struct sockaddr*)&servaddr,sizeof(servaddr));

    printf("\n server running _______\n");
    len = sizeof(cliaddr);
    int n = recvfrom(serverfd, buffer, sizeof(buffer), 0, (struct sockaddr*)&cliaddr, &len );
    buffer[n] = '\0';
    buffer[strcspn(buffer,"\r\n")] = '\0';
    printf("\n received message from client: %s\n", buffer);

    strcpy(message, "hello client");
    sendto(serverfd, message,sizeof(message),0,(struct sockaddr*)&cliaddr, sizeof(cliaddr));
    close(serverfd);
    return 0;
}