/*================================================================================================================================
Assignment 2 Submission 
Name: Heyramb Agarwal
Roll number: 22CS30030 
Link of the pcap file: https://drive.google.com/file/d/1R645ehJwtrzEyy4LGgRc5CuYFxzjOF4N/view?usp=sharing
================================================================================================================================
*/

#include <stdio.h> 
#include <strings.h> 
#include <sys/types.h> 
#include <arpa/inet.h> 
#include <sys/socket.h> 
#include <netinet/in.h> 
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#define PORT 5000 
#define MAXLINE 1000 
#define MAX_CAPACITY 1024
  
int main() 
{    
    //max buffer size is taken 100 (for each string)
    char *buffer =(char*) malloc(100*sizeof(char)); 
    char **data = (char**)malloc(MAX_CAPACITY*sizeof(char*));
    if (data == NULL) {
        printf("Memory allocation failed.\n");
        return 1;
    }
    int count =0;

    int serverfd; 
    socklen_t len;
    struct sockaddr_in servaddr, cliaddr; 
    bzero(&servaddr, sizeof(servaddr)); 
  
    // Create a UDP Socket 
    serverfd = socket(AF_INET, SOCK_DGRAM, 0);         
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY); 
    servaddr.sin_port = htons(PORT); 
    servaddr.sin_family = AF_INET;  
   
    // bind server address to socket descriptor 
    bind(serverfd, (struct sockaddr*)&servaddr, sizeof(servaddr)); 
    
    printf("\nServer Running .........\n");
   
    //receive the datagram 
    len = sizeof(cliaddr);
    int n = recvfrom(serverfd, buffer,100, 
            0, (struct sockaddr*)&cliaddr, &len); //receive message from client
    buffer[n] = '\0'; 
    buffer[strcspn(buffer, "\r\n")] = '\0';

    printf("\n Received from Client: %s\n",buffer);
    FILE* fp = fopen(buffer,"r");
//     if (fp == NULL) {
//     perror("File opening failed");
//     // Example output: File opening failed: No such file or directory
//     exit(1);
// }
    if(fp==NULL){
        char message[256]; 
        // char* message = "NOT FOUND ";
        // printf("ekdvkd");
        strcat(message,"NOTFOUND ");
        strcat(message,buffer);
        sendto(serverfd, message, MAXLINE, 0, 
          (struct sockaddr*)&cliaddr, sizeof(cliaddr));
        close(serverfd);

        return 0;
    }else{
        while(fgets(buffer,100,fp)!=NULL){
            buffer[strcspn(buffer,"\n")] = '\0';
            data[count] = malloc((strlen(buffer)+1)*sizeof(char));
            strcpy(data[count],buffer);
            count++;

        }
        fclose(fp);
        char message[256];
        strcpy(message,data[0]);
        sendto(serverfd, message, MAXLINE, 0, 
          (struct sockaddr*)&cliaddr, sizeof(cliaddr));
        
        int i=1;
        while(1){
            if(i==count) break;

            int n = recvfrom(serverfd, buffer,100, 
                    0, (struct sockaddr*)&cliaddr, &len); //receive message from client
            buffer[n] = '\0';
            buffer[strcspn(buffer, "\r\n")] = '\0';
            if(strcmp(buffer,"WORD")==0){
                strcpy(message,data[i++]);
                sendto(serverfd, message, MAXLINE, 0, 
                    (struct sockaddr*)&cliaddr, sizeof(cliaddr));
            }else break;
        }
        // for(int i=0;i<count;i++){
        //     printf("\n %s",data[i]);
        // }

    }


    // printf("\nReceived from Client: %s\n",buffer); 
           
    // // send the response 
    
    // printf("\nMessage sent to client"); 

    close(serverfd);

    return 0;
} 
