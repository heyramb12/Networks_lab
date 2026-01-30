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
  
int main() 
{    
    char buffer[100]; 
    char message[256]; 
    int sockfd, n;
    struct sockaddr_in servaddr; 
      
    // clear servaddr 
    bzero(&servaddr, sizeof(servaddr)); 
    servaddr.sin_addr.s_addr = inet_addr("127.0.0.1"); 
    servaddr.sin_port = htons(PORT); 
    servaddr.sin_family = AF_INET; 
      
    // create datagram socket 
    sockfd = socket(AF_INET, SOCK_DGRAM, 0); 
      
    // request to send datagram 
    strcpy(message,"22CS30030_File1.txt");
    // strcat(message,"example.txt");
    sendto(sockfd, message, MAXLINE, 0, (struct sockaddr*)&servaddr, sizeof(servaddr)); 
      
    // waiting for response 
    int q = recvfrom(sockfd, buffer, sizeof(buffer), 0, NULL, NULL); 
    buffer[q] = '\0'; 
    buffer[strcspn(buffer, "\r\n")] = '\0';
    // printf("Received message: %s\n", buffer);
    if(strcmp(buffer,"HELLO")==0){
        // printf("File received\n");
        FILE* fp = fopen("output.txt","w");
        fprintf(fp,"%s\n",buffer);
        strcpy(message,"WORD");
        sendto(sockfd, message, MAXLINE, 0, (struct sockaddr*)&servaddr, sizeof(servaddr)); 
        while(1){
            int temp = recvfrom(sockfd, buffer, sizeof(buffer), 0, NULL, NULL);
            buffer[temp] = '\0'; 
            buffer[strcspn(buffer, "\r\n")] = '\0';
            if(strcmp(buffer,"FINISH")==0){
                fprintf(fp,"%s\n",buffer);
                break;
            }else{
                fprintf(fp,"%s\n",buffer);
                strcpy(message,"WORD");
                sendto(sockfd, message, MAXLINE, 0, (struct sockaddr*)&servaddr, sizeof(servaddr)); 
            }
        }
        fclose(fp);
    }else{
         printf("\n %s",buffer); 
    }
    // printf("\nReceived from Server:%s",buffer); 
  
    // close the descriptor 
    close(sockfd); 
} 
