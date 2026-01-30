// ===================================== 
// Assignment 5 Submission 
// Name: Heyramb Agrawal
// Roll number: 22CS30030 
// ===================================== 

#include "header.h"  

int compute_result(int k1, int k2, char op){
    int res;
    switch(op){
        case '+': res = k1 + k2; break;
        case '-': res = k1 - k2; break;
        case '*': res = k1*k2; break;
        case '/': res = k1/k2; break;
        case '%': res = k1%k2; break;
        default: res = 0;
    }
    return res;
}

int main(int argc, char *argv[]){
    if(argc != 2){
        printf("Usage: %s <max times Get_task should be sent>\n", argv[0]);
        return 1;
    }

    // int port = atoi(argv[1]);
    int max_times = atoi(argv[1]);

    //creating a socket
    int sockid = socket(AF_INET, SOCK_STREAM, 0);
    if(sockid < 0){
        perror("socket creation failed");
        return 1;
    }

    //defining the server
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    //establishing the connection
    if(connect(sockid, (struct sockaddr *)& server_addr, sizeof(server_addr)) < 0){
        perror("connection failed");
        close(sockid);
        return 1;
    }
    
    //setting it non-blocking
    int flags = fcntl(sockid, F_GETFL, 0);
    if(flags < 0){
        perror("fcntl F_GETFL");
        close(sockid);
        return 1;
    }
    flags |= O_NONBLOCK;
    if(fcntl(sockid, F_SETFL, flags) < 0){
        perror("fcntl F_SETFL");
        close(sockid);
        return 1;
    }

    printf("Connection establised \n");
    
    // main logic for client
    for(int i=0;i<max_times;i++){
        char buffer[20];
        memset(buffer, 0, 20);

        //sending the GET_TASK message
        strcpy(buffer, "GET_TASK");
        printf("sending GET_TASK \n");
        buffer[strcspn(buffer,"\r\n")] = '\0';
        if(send(sockid, buffer, strlen(buffer)+1, 0) < 0){
            perror("sending get task failed");
            close(sockid);
            return 1;
        }

        //receiving the task or error message
        // int n=0;
        // int total_bytes=0;
        // int count=0;
        memset(buffer, 0, 20);
        
        char temp;
        int last_pos = 0;
        while (1) {
            int n = recv(sockid, &temp, 1, 0);
            if (n<0 && (errno==EAGAIN || errno==EWOULDBLOCK)) {
                sleep(1);
                continue;
            }
            else if (n<0) {
                perror("recv");
                close(sockid);
                exit(1);
            }
            else if (n==0) {
                printf("server disconnected\n");
                close(sockid);
                exit(1);
            }
            else {
                buffer[last_pos++] = temp;
                buffer[last_pos] = '\0';
                if (temp == '\0') {
                    break;
                }
            }
        }
        // printf("received %s.", buffer);
        // while((n = recv(sockid, buffer + total_bytes, 20 -total_bytes-1,0)) > 0 || (errno == EAGAIN || errno == EWOULDBLOCK)){
        //     if(count > 5){
        //         printf("No response from the server for a long time\n");
        //         printf("Exiting \n");
        //         close(sockid);
        //         return 1;
        //     }

        //     if(n > 0){
        //         buffer[strcspn(buffer,"\r\n")] = '\0';
        //         total_bytes += n;
        //         count = 0;
        //         if(buffer[total_bytes-1] == '\0') break;
        //     }else if(errno == EAGAIN || errno == EWOULDBLOCK){
        //         count++;
        //         sleep(1);
        //         continue;
        //     }else{
        //         perror("receiving task failed");
        //         close(sockid);
        //         return 1;
        //     }
        // }

        // buffer[total_bytes] = '\0';
        buffer[strcspn(buffer,"\r\n")] = '\0';

        // printf("%s\n",buffer);

        // exiting if no task is available
        if(strcmp(buffer, "No tasks available") == 0){
            printf("No tasks available\n");
            printf("Exiting \n");
            close(sockid);
            return 0;
        }


        // parsing and calculating the result
        int k1, k2, result;
        char op;
        if (sscanf(buffer, "%d %c %d", &k1, &op, &k2) != 3){
            perror("Parsing failed");
            close(sockid);
            return 1;
        }
        printf("Task: %d %c %d received\n", k1, op, k2);
        result = compute_result(k1, k2, op);

        // sending the result;
        memset(buffer, 0, 20);
        sprintf(buffer, "RESULT %d", result);

        buffer[strcspn(buffer,"\r\n")] = '\0';
        if(send(sockid, buffer, strlen(buffer)+1, 0) < 0){
            perror("sending result failed");
            close(sockid);
            return 1;
        }

        printf("result sent: %d\n", result);
        
    }

    //exiting
    char buffer[20];
    memset(buffer, 0, 20);
    strcpy(buffer, "EXIT");
    buffer[strcspn(buffer,"\r\n")] = '\0';
    send(sockid, buffer, strlen(buffer)+1, 0);
    close(sockid);

    return 0;
}