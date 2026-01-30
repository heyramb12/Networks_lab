// ===================================== 
// Assignment 5 Submission 
// Name: Heyramb Agrawal
// Roll number: 22CS30030 
// ===================================== 

#include "header.h" 
#include <unistd.h>

#define TASK_FILE "config.txt"

int semid, key;
int stdout_fd, stdin_fd;

// function to reap off zombie child processes
void child_handler(int sig){
    while(waitpid(-1, NULL, WNOHANG) > 0);
}

// P(s) opeartion
void P(){
    struct sembuf sop;
    sop.sem_num = 0;
    sop.sem_op = -1;
    sop.sem_flg = 0;
    if(semop(semid, &sop, 1) == -1){
        perror("semop P");
        exit(1);
    }
}

// V(s) operation
void V(){
    struct sembuf sop;
    sop.sem_num = 0;
    sop.sem_op = 1;
    sop.sem_flg = 0;
    if(semop(semid, &sop, 1) == -1){
        perror("semop V");
        exit(1);
    }
}

//setting a file descriptor to non-blocking mode
int set_nonblocking(int fd){
    int flags = fcntl(fd, F_GETFL, 0);
    if(flags < 0){
        perror("fcntl F_GETFL");
        return -1;
    }
    flags |= O_NONBLOCK;
    if(fcntl(fd, F_SETFL, flags) < 0){
        perror("fcntl F_SETFL");
        return -1;
    }
    return 0;
}

//getting the number of tasks
int get_task_count(){
    P();
    FILE* fp = fopen(TASK_FILE, "r");
    if(fp == NULL){
        perror("File opening using fopen");
        V();
        exit(1);
    }

    char buffer[1024];
    int res=0;
    while(fgets(buffer, sizeof(buffer),fp)) res++;

    fclose(fp);
    V();
    return res;
}

// getting the task or empty message from the file
void get_task(int k[2], char *task) {
    int q1 = get_task_count();
    if(q1 == 1){
        P();
        memset(task, 0, 20);
        char buff[20];
        memset(buff, 0, 20);
        int file_fd = open(TASK_FILE, O_RDWR);
        read(file_fd, buff , 19);
        

        char *token = strtok(buff, " ");
        if (token != NULL) k[0] = atoi(token);

        token = strtok(NULL, " ");
        if (token != NULL) strcpy(task, token);

        token = strtok(NULL, " ");
        if (token != NULL) k[1] = atoi(token);

        ftruncate(file_fd, 0);
        close(file_fd);
        V();
        return ;
    }


    P();
    memset(task, 0, 20);
    
    int file_fd = open(TASK_FILE, O_RDWR);
    if (file_fd < 0) {
        perror("Error opening file");
        strcpy(task, "error");
        V();
        return;
    }

    // Read the entire file into buffer
    char buffer[23*(q1+2)];
    int bytesRead = read(file_fd, buffer, BUFFER_SIZE - 1);
    if (bytesRead <= 0) {
        printf("File is empty\n");
        close(file_fd);
        strcpy(task, "empty");
        V();
        return;
    }
    buffer[bytesRead] = '\0'; // Null-terminate the buffer

    // Find the first line using strchr()
    char *lineEnd = strchr(buffer, '\n');
    if (lineEnd != NULL) {
        *lineEnd = '\0'; 

        // Parse the first line
        char *token = strtok(buffer, " ");
        if (token != NULL) k[0] = atoi(token);

        token = strtok(NULL, " ");
        if (token != NULL) strcpy(task, token);

        token = strtok(NULL, " ");
        if (token != NULL) k[1] = atoi(token);
    } else {
        strcpy(task, "empty");
        close(file_fd);
        V();
        return;
    }

    // Truncate file (clear it)
    if (ftruncate(file_fd, 0) == -1) {
        perror("Error truncating file");
        close(file_fd);
        V();
        return;
    }
    lseek(file_fd, 0, SEEK_SET);

    char *remainingData = lineEnd + 1; 
    size_t remainingSize = strlen(remainingData);

    if (remainingSize > 0) {
        if (write(file_fd, remainingData, remainingSize) != remainingSize) {
            perror("Error writing to file");
            close(file_fd);
            V();
            return;
        }
    }

    close(file_fd);
    V();
}

// adding the task back to file
void add_task(int k[2], char op) {
    P();

    int file_fd = open(TASK_FILE, O_RDWR | O_APPEND);
    if(file_fd<0){
        perror("Error opening file");
        V();
        return;
    }

    char buffer[20];
    memset(buffer, 0, 20);
    sprintf(buffer, "\n%d %c %d", k[0], op, k[1]);

    if(write(file_fd, buffer, strlen(buffer)) < 0){
        perror("Error writing to file");
        close(file_fd);
        V();
        return;
    }
    V();
}

int main(){

    stdout_fd = dup(1);
    stdin_fd = dup(0);

    //creating the semaphore required for accessing the file across many processes
    key = ftok(TASK_FILE, 'A');
    semid = semget(key, 1, IPC_CREAT | 0666);
    if(semid == -1){
        perror("Semaphore creation failed");
        exit(1);
    }
    semctl(semid, 0, SETVAL, 1);

    signal(SIGCHLD, child_handler);

    int sockfd, new_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t socklen;

    // creating a socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd == -1){
        perror("socket creation failed");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    //setting the socket non-blocking
    if(set_nonblocking(sockfd) < 0){
        perror("set-nonblocking failed");
        exit(1);
    }

    //binding the server
    if(bind(sockfd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr)) == -1){
        perror("binding failed");
        close(sockfd);
        exit(1);
    }

    if(listen(sockfd, 5) == -1){
        perror("listen");
        close(sockfd);
        exit(1);
    }

    printf("Server waiting for connection requests at port - 5000 \n");

    while(1){
        //terminating condition
        printf("task count : %d \n",get_task_count());
        if(get_task_count() == 0){
            printf("All tasks completed. Waiting for clients to disconnect...\n");
            sleep(5); 
            printf("Server shutting down.\n");
            break;
        }
        socklen = sizeof(client_addr);
        new_fd = accept(sockfd, (struct sockaddr*)&client_addr,&socklen );
        if(new_fd == -1){
            if(errno == EWOULDBLOCK || errno == EAGAIN){
                sleep(1);
                continue;
            }else{
                perror("accept failed");
                close(sockfd);
                exit(1);
            }
        }


        printf("Client with port %d connected\n", ntohs(client_addr.sin_port));
        //child process for every new client
        if(fork() == 0){
            close(sockfd);
            if(set_nonblocking(new_fd) < 0){
                perror("set non-blocking failed for new_fd");
                close(new_fd);
                exit(1);
            }

            char buffer[20];
            int is_processing = 0;
            int k[2];
            char op;
            
            while(1){
                memset(buffer, 0, 20);

                char temp;
                int last_pos = 0;
                int count = 0;
                while (1) {
                    int n = recv(new_fd, &temp, 1, 0);
                    if(count > 5){
                        printf("Client with port %d is not responding since long time \n",ntohs(client_addr.sin_port));
                        close(new_fd);
                        exit(0);
                    }
                    if (n<0 && (errno==EAGAIN || errno==EWOULDBLOCK)) {
                        count++;
                        sleep(1);
                        continue;
                    }
                    else if (n<0) {
                        perror("recv");
                        close(new_fd);
                        exit(1);
                    }
                    else if (n==0) {
                        printf("client disconnected\n");
                        close(new_fd);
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
                printf("received %s.", buffer);

                

                // buffer[total_bytes] = '\0';
                buffer[strcspn(buffer,"\r\n")] = '\0';

                // printf("%s\n",buffer);

                //handling message from client
                if(strcmp(buffer,"GET_TASK") == 0){
                    //Client requested task
                    if(is_processing == 1){
                        printf("Client with port %d is already processing some task \n",ntohs(client_addr.sin_port));
                        continue;
                    }else{
                        char task[20];
                        get_task(k, task);

                        if(strcmp(task, "empty") == 0){
                            char no_task_msg[20];
                            memset(no_task_msg, 0, 20);
                            strcpy(no_task_msg, "No tasks available");
                            printf("Sending %s to client with port %d \n", no_task_msg, ntohs(client_addr.sin_port));
                            buffer[strcspn(buffer,"\r\n")] = '\0';
                            send(new_fd, no_task_msg, strlen(no_task_msg)+1, 0);
                        }else if(strcmp(task, "error") == 0){
                            continue;
                        }else{
                            op = task[0];
                            memset(task,0,20);
                            sprintf(task, "%d %c %d",k[0],op, k[1]);
                            buffer[strcspn(buffer,"\r\n")] = '\0';
                            send(new_fd,task,strlen(task)+1, 0);
                            is_processing = 1;
                            printf("Sending task: %d %c %d to client with port %d \n", k[0], op, k[1], ntohs(client_addr.sin_port));
                        }
                    }
                }else if(strncmp(buffer, "RESULT", 6) == 0){
                    //Received some result from the client
                    if(is_processing == 0){
                        printf("Some malfunction happened \n");
                        continue;
                    }else{
                        //normal case : received some result
                        int res = 0;
                        sscanf(buffer+7, "%d", &res);
                        printf("Result %d received for task: %d %c %d \n", res, k[0], op, k[1]);
                        is_processing = 0;
                    }
                }else if(strcmp(buffer,"EXIT") == 0){
                    // received exit 
                    printf("Client with port %d requested exit \n",ntohs(client_addr.sin_port));
                    if(is_processing == 1){
                        printf("Adding the task: %d %c %d, back to queue\n", k[0], op, k[1]);
                        add_task(k,op);
                    }
                    close(new_fd);
                    exit(0);
                }else{
                    //unknown command
                    printf("Unknwon message %s received from client with port %d \n", buffer, ntohs(client_addr.sin_port));
                }
            }

        }

        close(new_fd);

        
    }
    
    //clean up before exiting
    close(sockfd);
    semctl(semid, 0, IPC_RMID);
    return 0;
}