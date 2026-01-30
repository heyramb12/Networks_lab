#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<strings.h>
#include<fcntl.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<arpa/inet.h>
#include<netinet/in.h>
// #include"ktpsocket.h"

#define END '#'
#define BUFFER_SIZE 512
#define MAX_FILENAME_LENGTH 100

int main(int argc, char* argv[]){
    if(argc!=5){
        printf("Usage: %s <src_IP> <src_port> <dest_IP> <dest_port>\n", argv[0]);
        return 1;
    }

    char src_ip[16];
    strcpy(src_ip, argv[1]);
    char dest_ip[16];
    strcpy(dest_ip, argv[3]);
    int src_port=atoi(argv[2]);
    int dest_port=atoi(argv[4]);

    pid_t process_id = getpid();
    int sockfd;
    struct sockaddr_in servaddr, cliaddr;
    char buffer[1024];

    if((sockfd = ktp_socket(AF_INET, SOCK_KTP, 0, process_id))){
        perror("Error in socket creation\n");
        return 1;
    }

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(dest_port);
    inet_aton(dest_ip, &servaddr.sin_addr);

    cliaddr.sin_family = AF_INET;
    cliaddr.sin_port = htons(src_port);
    inet_aton(src_ip, &cliaddr.sin_addr);

    if(ktp_bind(sockfd, (struct sockaddr*)&cliaddr, (struct sockaddr*)&servaddr)){
        perror("Error in binding\n");
        return 1;
    }

    char endtsr[1];
    endtsr[0] = END;

    char filename[MAX_FILENAME_LEN];
    printf("Enter filename: ");
    scanf("%s", filename);  // Get the filename from the user

    // Try to open the file, prompt again if it does not exist
    int fd;
    while((fd = open(filename, O_RDONLY))<0){
        printf("\n File not found\n");
        printf("Enter filename: ");
        scanf("%s", filename);
    }

    char buffer[BUFFER_SIZE];
    int readbytes;

    while((readbytes = read(fd, buffer, BUFFER_SIZE)) > 0){
        k_sendto(sockid, buffer, readbytes, 0,(struct sockaddr*)&servaddr);
    }
    k_sendto(sockid, endstr, 1, 0);
    close(fd);

    k_close(sockid,(struct sockaddr*)&cliaddr);

    return 0;

}