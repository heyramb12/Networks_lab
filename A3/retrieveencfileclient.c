// ===================================== 
// Assignment 3 Submission 
// Name: Heyramb Agrawal
// Roll number: 22CS30030 
// Link of the pcap file: https://drive.google.com/drive/folders/1cu2h5x5B9nsjSpmKI2Nz9Aae2bW1Aplt?usp=sharing
// ===================================== 

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_FILENAME_LEN 100
#define MAX_BUFFER_SIZE 60
#define END '#'

// Main client program to send files for encryption and retrieve encrypted files
int main(){
    while(1){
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

        // Get the encryption key from the user
        char key[30];
        printf("\nEnter key: ");
        scanf("%s", key);
        while(strlen(key) != 26){  // Ensure the key length is valid
            printf("Key should be of length 26\n");
            printf("Enter key: ");
            scanf("%s", key);
        }

        // Create a socket to connect to the server
        int sockid = socket(AF_INET, SOCK_STREAM, 0);
        if(sockid<0){
            perror("Socket creation failed\n");
            exit(0);
        }

        // Define the server address and port details
        struct sockaddr_in serv_addr;
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
        serv_addr.sin_port = htons(20000);

        // Establish connection to the server
        if(connect(sockid, (struct sockaddr*)&serv_addr, sizeof(serv_addr))<0){
            perror("Connection failed\n");
            exit(0);
        }

        char endstr[1];
        endstr[0] = END;  // Define the END character

        char buffer[MAX_BUFFER_SIZE+1];
        send(sockid, key, 27, 0);  // Send the encryption key to the server

        // Read the file content and send it to the server
        int readbytes;
        while((readbytes = read(fd, buffer, MAX_BUFFER_SIZE)) > 0){
            send(sockid, buffer, readbytes, 0);
        }
        send(sockid, endstr, 1, 0);  // Notify the server that the file transfer is complete
        close(fd);  // Close the original file descriptor

        char newfilename[MAX_FILENAME_LEN+5];
        strcpy(newfilename, filename);
        strcat(newfilename, ".enc");  // Create a new filename for the encrypted file

        int new_fd;
        int temp;

        new_fd = open(newfilename, O_WRONLY|O_CREAT, 0666);  // Open the encrypted file for writing

        buffer[0] = '\0';
        int count = 0;

        // Receive the encrypted content from the server and write it to the file
        while(buffer[count] != END){
            temp = recv(sockid, buffer, MAX_BUFFER_SIZE, 0);
            count = 0;
            while(count < temp && buffer[count] != END) count++;
            write(new_fd, buffer, count);
        }

        close(new_fd);  // Close the encrypted file
        printf("\n File Encryption is successfully completed\n");
        printf("Original Filename: %s \n", filename);
        printf("Encrypted Filename: %s \n", newfilename);
        close(sockid);  // Close the socket

        char response[10];
        printf("\n Do you want to continue? (Yes/No): ");
        scanf("%s", response);
        if(strcmp(response, "No") == 0) break;  // Exit the loop if the user chooses not to continue
    }
    return 0;
}
