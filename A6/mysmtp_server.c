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
#define MAX_CLIENTS 5
#define DOMAINS 5
#define USERS 15

// global variables
int sem_id;
char *valid_domains[] = {"gmail.com", "yahoo.com", "outlook.com", "example.com", "ktp.com"};
char *valid_users[] = {"bob@gmail.com", "alice@gmail.com","hey@gmail.com","mirchi@yahoo.com","92.7@yahoo.com","redfm@yahoo.com",
                "eren@outlook.com","armin@outlook.com","mikasa@outlook.com","annie@example.com","reiner@example.com","betherdolt@example.com",
                "dbms@ktp.com","network@ktp.com","os@ktp.com"};
char q[100];    // ip address of client(for reach child)
char q1[50];    // ip address of port(for each child)

//semaphore functins for each user
void P(int sem_num){
    struct sembuf sop;
    sop.sem_num = sem_num;
    sop.sem_op = -1;
    sop.sem_flg = 0;
    if(semop(sem_id, &sop, 1) == -1){
        perror("semop_P");
        exit(1);
    }
}

void V(int sem_num){
    struct sembuf sop;
    sop.sem_num = sem_num;
    sop.sem_op = 1;
    sop.sem_flg = 0;
    if(semop(sem_id, &sop, 1) == -1){
        perror("semop_V");
        exit(1);
    }
}

int check_domain(char *domain){
    for(int i=0; i<DOMAINS; i++){
        if(strcmp(domain, valid_domains[i]) == 0) return 1;
    }
    return -1;
}

int check_user(char *user, char* domain){
    // checking domain of the user
    char temp[100];
    strcpy(temp,user);
    char *token = strtok(temp, "@");
    token = strtok(NULL, "@");
    // printf("token : %s   domain: %s\n",token,domain);
    if(token == NULL) return -2;
    if(strcmp(token, domain) != 0){
        
        return -2;
    }

    for(int i=0; i<USERS ;i++){
        if(strcmp(user, valid_users[i]) == 0) return i;
    }
    return -1;
}

//main logic 
void handle_client(int fd){
    char buffer[BUFFER_SIZE];
    int state = 0;

    char domain[100];
    memset(domain, 0, 100);
    char email_from[100];
    memset(email_from, 0, 100);
    char email_rcpt[100];
    memset(email_rcpt, 0, 100);

    while(1){
        memset(buffer, 0, BUFFER_SIZE);

        // receiving the command from the client
        char temp;
        int last_pos = 0;
        while(1){
            int n = recv(fd, &temp, 1, 0);
            if(n < 0){
                perror("recv");
                close(fd);
                exit(1);
            }else if(n == 0){
                printf("Client %s %s disconnected \n",q,q1);
                close(fd);
                exit(1);
            }else{
                buffer[last_pos++] = temp;
                buffer[last_pos] = '\0';
                if(temp == '\0'){
                    break;
                }
            }
        }
        printf("Received: %s from client %s %s\n", buffer, q,q1);

        if(strncmp(buffer, "HELO ", 5) == 0){
            // out of order HELo is received
            if(state !=  0){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN HELO already received once\n");
                send(fd,message, strlen(message)+1, 0);
                // printf("out of order helo is received from client %s\n", q)
                continue;
            }

            //processing HElo command
            char domain_temp[100];
            memset(domain_temp, 0, 100);
            sscanf(buffer+5, "%s", domain_temp);

            // checking if the domian is empty or not
            if(strlen(domain_temp) == 0){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "400 ERR empty domain is received\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            int temp = check_domain(domain_temp);
            if(temp == 1){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "200 OK\n");
                send(fd,message, strlen(message)+1, 0);
                state = 1;
                strcpy(domain, domain_temp);
                // printf("")
                // printf("HELO received from %s\n",domain);
                continue;
            }else{
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN domain not allowed\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }
        }else if(strncmp(buffer, "MAIL FROM: ", 11) == 0){
            // received out of order 
            if(state != 1){ 
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN Command out of order\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            char email[100];
            memset(email, 0, 100);
            sscanf(buffer+11, "%s", email);
            // printf("%s\n",email);

            if(strlen(email) == 0){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "400 ERR empty email is received\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            int temp = check_user(email, domain);


            if(temp == -1){
                char message[256];
                memset(message, 0, 256);
                
                sprintf(message, "401 user %s not found\n", email);
                send(fd,message, strlen(message)+1, 0);
                continue;
            }else if(temp == -2){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN domain is recived\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }else{
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "200 OK\n");
                send(fd,message, strlen(message)+1, 0);
                state = 2;
                strcpy(email_from, email);
                // printf("MAIL FROM: %s\n", email_from);
                continue;
            }
        }else if(strncmp(buffer, "RCPT TO: ", 9) == 0){
            // received out of order 
            if(state != 2){ 
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN Command out of order\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            char email[100];
            memset(email, 0, 100);
            sscanf(buffer+9, "%s", email);

            if(strlen(email) == 0){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "400 ERR empty email is received\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            int temp = check_user(email, domain);

            if(temp == -1){
                char message[256];
                memset(message, 0, 256);
                sprintf(message, "401 user %s not found\n", email);
                send(fd,message, strlen(message)+1, 0);
                continue;
            }else if(temp == -2){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN domain is recived\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }else{
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "200 OK\n");
                send(fd,message, strlen(message)+1, 0);
                state = 3;
                strcpy(email_rcpt, email);
                // printf("RCPT TO: %s\n", email_rcpt);
                continue;
            }
        }else if(strncmp(buffer, "DATA", 4) == 0){
            if(state != 3){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN Command out of order\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }
        
            // Create the mailbox directory if not present
            mkdir("mailbox", 0777);
            
            char filename[150];
            memset(filename, 0, 150);
            sprintf(filename, "mailbox/%s.txt", email_rcpt);

            int ind = check_user(email_rcpt, domain);
            P(ind);

            FILE *file = fopen(filename, "a");
            if(file == NULL){
                perror("file opening");
                strcpy(buffer, "500 SERVER ERROR\n");
                send(fd, buffer, strlen(buffer) + 1, 0);
                V(ind);
                continue;
            }

            time_t t;
            struct tm *tm_info;
            time(&t);
            tm_info = localtime(&t);
            // printf("Current date: %04d-%02d-%02d\n", 
            //         tm_info->tm_year + 1900,  // tm_year is years since 1900
            //         tm_info->tm_mon + 1,      // tm_mon is months since January (0-11)
            //         tm_info->tm_mday);

            memset(buffer, 0, 100);
            sprintf(buffer, "FROM: %s\n", email_from);
            fprintf(file, "%s", buffer);

            memset(buffer, 0, 100);
            sprintf(buffer, "DATE: %02d-%02d-%04d\n",tm_info->tm_mday, tm_info->tm_mon+1, tm_info->tm_year+1900);
            fprintf(file, "%s", buffer);
        
            // Writing message to file
            char message[100];
            memset(message, 0, 100);
            strcpy(message, "301 Start mail input; end with .\n");
            send(fd, message, strlen(message)+1, 0);
        
            while(1){
                memset(buffer, 0, BUFFER_SIZE);
                recv(fd, buffer, BUFFER_SIZE, 0);
                if(strcmp(buffer, ".\n") == 0) break;
                fprintf(file, "%s", buffer);
            }
            fclose(file);
            V(ind);
        
            strcpy(buffer, "200 Message stored successfully\n");
            send(fd, buffer, strlen(buffer) + 1, 0);
            state = 1; 
            printf("DATA received, message stored\n");
        }else if(strncmp(buffer, "LIST ", 5) == 0){
            if(state != 1){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN Command out of order\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            char email[100];
            memset(email, 0, 100);
            sscanf(buffer + 5, "%s", email);

            if(strlen(email) == 0){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "400 ERR empty email is received\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }
            int temp = check_user(email, domain);

            if(temp == -1){
                char message[256];
                memset(message, 0, 256);
                sprintf(message, "401 user %s not found\n", email);
                send(fd,message, strlen(message)+1, 0);
                continue;
            }else if(temp == -2){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN domain is recived\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            char filename[150];
            sprintf(filename, "mailbox/%s.txt", email);
            P(temp);

            FILE *file = fopen(filename, "r");
            if(file == NULL){
                strcpy(buffer, "401 NOT FOUND No emails found\n");
                send(fd, buffer, strlen(buffer) + 1, 0);
                V(temp);
                continue;
            }

            memset(buffer, 0, 100);
            strcpy(buffer, "200 OK\n");
            send(fd, buffer, strlen(buffer) + 1, 0);
             
            int count = 0;
            char line[256];
            char sender[100];
            char date[100];
            memset(line, 0, 256);
            memset(sender, 0, 100);
            memset(date, 0, 100);
            while(fgets(line, sizeof(line), file) != NULL){
                if(strncmp(line, "FROM:", 5) == 0){
                    count++;
                    // Extract sender from line "FROM: <sender>\n"
                    sscanf(line, "FROM: %s", sender);
                    // Get next line for date
                    if(fgets(line, sizeof(line), file) != NULL){
                        if(strncmp(line, "DATE:", 5) == 0){
                            sscanf(line, "DATE: %[^\n]", date);
                        } else {
                            strcpy(date, "unknown");
                        }
                    }
                    // Append this email info to listBuffer
                    char entry[256];
                    memset(entry, 0, 256);
                    sprintf(entry, "%d: Email from %s (%s)\n", count, sender, date);
                    
                    send(fd, entry, strlen(entry)+1, 0);
                }
            }
            fclose(file);
            V(temp);

            if(count == 0){
                strcpy(buffer, "401 NOT FOUND No emails found\n");
                send(fd, buffer, strlen(buffer) + 1, 0);
            } 

            // printf("LIST %s\n", email);
            memset(buffer, 0, 100);
            strcpy(buffer, "300"); // To mark the end of messages
            send(fd, buffer, strlen(buffer)+1, 0);
            printf("Emails retrieved: list sent\n");

        }else if(strncmp(buffer, "GET_MAIL ", 9) == 0){
            if(state != 1){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "403 FORBIDDEN Command out of order\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            // printf("%s\n", buffer);
            // Parse the command: GET_MAIL <email> <id>
            char email[100], id_str[10];
            memset(email, 0, sizeof(email));
            memset(id_str, 0, sizeof(id_str));
            sscanf(buffer + 9, "%s %s", email, id_str);

            if(strlen(email) == 0 || strlen(id_str) == 0){
                char message[100];
                memset(message, 0, 100);
                strcpy(message, "400 ERR empty email or id is received\n");
                send(fd,message, strlen(message)+1, 0);
                continue;
            }

            int mail_id = atoi(id_str);
            if(mail_id <= 0){
                strcpy(buffer, "403 FORBIDDEN Invalid mail id\n");
                send(fd, buffer, strlen(buffer)+1, 0);
                continue;
            }

            int temp = check_user(email, domain);
            if(temp == -1){
                char message[256];
                memset(message, 0, sizeof(message));
                sprintf(message, "401 user %s not found\n", email);
                send(fd, message, strlen(message)+1, 0);
                continue;
            } else if(temp == -2){
                char message[100];
                memset(message, 0, sizeof(message));
                strcpy(message, "403 FORBIDDEN domain is recived\n");
                send(fd, message, strlen(message)+1, 0);
                continue;
            }

            char filename[150];
            sprintf(filename, "mailbox/%s.txt", email);
            P(temp);
            FILE *file = fopen(filename, "r");
            if(file == NULL){
                strcpy(buffer, "401 NOT FOUND No emails found\n");
                send(fd, buffer, strlen(buffer) + 1, 0);
                V(temp);
                continue;
            }

            // Iterate through the file to locate the requested email
            int count = 0;
            char mailBuffer[4096];
            memset(mailBuffer, 0, sizeof(mailBuffer));
            int found = 0;
            char line[256];
            while(fgets(line, sizeof(line), file) != NULL){
                if(strncmp(line, "FROM:", 5) == 0){
                    count++;
                    if(count == mail_id){
                        found = 1;
                        strcat(mailBuffer, line); 
                        if(fgets(line, sizeof(line), file) != NULL){
                            strcat(mailBuffer, line); 
                        }
                        // Now include the rest of the email body until next email header or EOF.
                        while(fgets(line, sizeof(line), file) != NULL){
                            // If a new email block starts, break out.
                            if(strncmp(line, "FROM:", 5) == 0)
                                break;
                            strcat(mailBuffer, line);
                        }
                        break;
                    }
                }
            }
            fclose(file);
            V(temp);

            if(!found){
                strcpy(buffer, "401 NOT FOUND Requested email does not exist\n");
                send(fd, buffer, strlen(buffer)+1, 0);
                printf("Email with id %d not found\n", mail_id);
            } else {
                // Send OK and then the email content.
                strcpy(buffer, "200 OK\n");
                send(fd, buffer, strlen(buffer)+1, 0);
                send(fd, mailBuffer, strlen(mailBuffer)+1, 0);
                memset(buffer, 0, 100);
                strcpy(buffer, "300"); // To mark the end of messages
                send(fd, buffer, strlen(buffer)+1, 0);
                printf("Email with id %d sent\n", mail_id);
            }

            
        }else if(strncmp(buffer, "QUIT", 4) == 0){
            char message[100];
            memset(message, 0, 100);
            strcpy(message, "200 OK\n");
            send(fd,message, strlen(message)+1, 0);
            close(fd);
            printf("Client %s %s disconnected\n",q,q1);
            exit(0);
        }else{
            char message[100];
            memset(message, 0, 100);
            strcpy(message, "400 ERR Invalid command\n");
            send(fd,message, strlen(message)+1, 0);
        }

    }
}

int main(int argc, char* argv[]){
    if(argc != 2){
        printf("Usage: %s <Port>\n",argv[0]);
        exit(1);
    }

    //semaphores for each user's file
    key_t sem_key = ftok("makefile",'A');
    sem_id = semget(sem_key, USERS, IPC_CREAT | 0666);
    if(sem_id == -1){
        perror("semget");
        exit(1);
    }

    //initialising each semaphore to 1
    for(int i=0;i<15;i++){
        if(semctl(sem_id,i,SETVAL, 1) == -1){
            perror("semctl");
            exit(1);
        }
    }

    int port = atoi(argv[1]);
    int sock_fd = socket(AF_INET,SOCK_STREAM, 0);
    if(sock_fd == -1){
        perror("socket creation failed");
        exit(1);
    }

    // struct sockaddr_in serv_addr = {AF_INET, htons(port), INADDR_ANY};
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if(bind(sock_fd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) == -1){
        perror("bind");
        exit(1);
    }

    listen(sock_fd, MAX_CLIENTS);

    printf("Server listening on port %d ...\n", port);

    while(1){
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int new_fd = accept(sock_fd, (struct sockaddr*)&client_addr, &len);

        if(fork() == 0){ // child process 
            close(sock_fd);
            printf("Client connected %s \n", inet_ntoa(client_addr.sin_addr));
            memset(q, 0, 100);
            strcpy(q, inet_ntoa(client_addr.sin_addr));
            memset(q1, 0, 50);
            sprintf(q1, "%d", ntohs(client_addr.sin_port));
            handle_client(new_fd);
            exit(0);
        }
        close(new_fd);
    }

    //cleaning the resources
    close(sock_fd);
    for(int i=0;i<USERS;i++){
        if(semctl(sem_id,i,IPC_RMID, 0) == -1){
            perror("semctl");
            exit(1);
        }
    }
    return 0;
}
