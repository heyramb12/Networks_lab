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

int create_udp_server_socket(int port){
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(sockfd < 0){
        perror("socket");
        exit(1);
    }
    return sockfd;
}

void log_message(const char* client_ip, int client_port, const char* msg){
    //finding timestamp
    time_t curr;
    time(&curr); 

    struct tm* local_time;
    local_time = localtime(&curr);

    char time_[40];
    memset(time_, 0, 40);
    strftime(time_, sizeof(time_), "%Y-%m-%d-%H-%M-%s",local_time);
    // printf("%s \n", time_);

    printf("[%s]",time_);
    printf(" From %s :%d ", client_ip, client_port);
    printf("- %s \n", msg);

    FILE* fp = fopen("udp_server.log", "a");
    fprintf(fp,"[%s]",time_);
    fprintf(fp," From %s :%d ", client_ip, client_port);
    fprintf(fp,"- %s \n", msg);
    fclose(fp);
}

void set_udp_socket_options(int sockfd){
    int flags = fcntl(sockfd, F_GETFL, 0);
    if(flags < 0){
        perror("fcntl");
        close(sockfd);
        exit(1);
    }
    flags = flags | O_NONBLOCK;
    flags = fcntl(sockfd, F_SETFL, flags);
    if(flags < 0){
        perror("fcntl");
        close(sockfd);
        exit(1);
    }
}

int main(){
    
    int sockfd = create_udp_server_socket(9090);

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(9090);
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if(bind(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0){
        perror("bind");
        close(sockfd);    
        exit(1);
    }
    set_udp_socket_options(sockfd);

    printf("Server running ...\n");
    fd_set readfds;
    int maxfd = 0;

    struct timeval timeout;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;

    while(1){
        FD_ZERO(&readfds);
        maxfd = 0;

        FD_SET(sockfd, &readfds);
        maxfd = sockfd;

        int activity = select(maxfd+1, &readfds, NULL,NULL, &timeout);
        if(activity < 0){
            perror("select");
            close(sockfd);
            exit(1);
        }else if(activity == 0){
            printf("Timeout has occured\n");
            sleep(1);
            continue;
        }else{
            char buffer[4096];
            memset(buffer, 0, 4096);
            struct sockaddr_in temp;
            socklen_t len = sizeof(serv_addr);

            //RECEIVING MESSAGE FROM CLIENT 
            while(1){
                int n = recvfrom(sockfd, buffer, sizeof(buffer), 0,(struct sockaddr*)&temp, &len );
                if(n<0 && (errno==EAGAIN || errno==EWOULDBLOCK)){
                    sleep(1);
                    continue;
                }else if(n <= 0){
                    perror("recv");
                    close(sockfd);
                    exit(1);
                }else{
                    buffer[strcspn(buffer, "\n\r")] = '\0';
                    break;
                }
            }

            int client_port;
            char client_ip[20];
            memset(client_ip, 0, 20);
            strcpy(client_ip, inet_ntoa(temp.sin_addr));
            client_port = ntohs(temp.sin_port);

            log_message(client_ip, client_port, buffer);

            char msg[4096];
            memset(msg, 0, 4096);

            sprintf(msg, "ACKED %s", buffer);
            sendto(sockfd, msg, strlen(msg)+1, 0, (struct sockaddr*)&temp, sizeof(temp));

        }
        
        
    }

    return 0;
}