// Name: Heyramb Agrawal
// Roll No: 22CS30030
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/select.h>

int main(){
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(sockfd < 0){
        perror("socket");
        exit(1);
    }

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(9090);
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    while(1){
        char buffer[4096];
        memset(buffer, 0, 4096);
        struct sockaddr_in temp;
        socklen_t len = sizeof(serv_addr);

        printf("\n>");

        fgets(buffer, sizeof(buffer), stdin);
        sendto(sockfd, buffer, strlen(buffer)+1, 0, (struct sockaddr*)&serv_addr, sizeof(serv_addr));

        memset(buffer, 0, 4096);
        int n = recvfrom(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr*)&temp, &len);
        if(n<=0){
            perror("recvfrom");
            close(sockfd);
            exit(1);
        }

        buffer[strcspn(buffer, "\n\r")] = '\0';
        printf("Received: %s \n", buffer);
    }

    return 0;
}