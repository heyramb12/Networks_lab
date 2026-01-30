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

// Main server program to handle client connections and file encryption
int main(){
    // Create a socket for server communication
    int sockid = socket(AF_INET, SOCK_STREAM, 0);
    if(sockid<0){
        perror("Socket creation failed\n");
        exit(0);
    }

    // Define server address and port details
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serv_addr.sin_port = htons(20000);

    // Bind the socket to the server address
    if(bind(sockid, (struct sockaddr*)&serv_addr, sizeof(serv_addr))<0){
        perror("Bind failed\n");
        exit(0);
    }

    // Set the socket to listen for client connections
    listen(sockid, 6);

    struct sockaddr_in cli_addr;
    int newsockid;

    while(1){
        // Accept a new client connection
        socklen_t clilen = sizeof(cli_addr);
        newsockid = accept(sockid, (struct sockaddr*)&cli_addr, &clilen);
        if(newsockid<0){
            perror("Accept failed\n");
            exit(0);
        }

        // Create a child process to handle the client request
        if(fork()==0){
            close(sockid);  // Close server socket in child process

            char filename[MAX_FILENAME_LEN];

            // Generate a filename based on client address and port
            inet_ntop(AF_INET, &(cli_addr.sin_addr), filename, INET_ADDRSTRLEN);
            strcat(filename, ".");
            int portno = ntohs(cli_addr.sin_port);
            sprintf(filename+strlen(filename), "%d", portno);
            strcat(filename, ".txt");

            // Open the file to store received data
            int f = open(filename, O_WRONLY | O_CREAT , 0666);
            if (f < 0) {
                perror("Error opening file.\n");
                exit(0);
            }

            char buffer[MAX_BUFFER_SIZE+1];
            char key[27];
            int bytes_received = 0;
            int temp;

            // Receive encryption key from the client
            while (bytes_received < 27) {
                temp = recv(newsockid, key + bytes_received, 27 - bytes_received, 0);
                if (temp < 0) {
                    perror("Error in receiving data");
                    exit(1);
                } else if (temp == 0) {
                    printf("Client closed the connection.\n");
                    break;
                }
                bytes_received += temp;
            }

            buffer[0] = '\0';
            int count = 0;

            // Receive and write data to the file until the END character is encountered
            while(buffer[count] != END){
                temp = recv(newsockid, buffer, MAX_BUFFER_SIZE, 0);
                count = 0;
                while (count < temp && buffer[count] != END) count++;
                write(f, buffer, count);
                read()
            }

            close(f);  // Close the original file
            f = open(filename, O_RDONLY);

            int new_fd;
            strcat(filename, ".enc");  // Create a new filename for the encrypted file
            new_fd = open(filename, O_WRONLY | O_CREAT, 0666);

            // Read the file, encrypt the content using the key, and write to the new file
            while((temp = read(f, buffer, MAX_BUFFER_SIZE)) > 0){
                for(int i = 0; i < temp; i++){
                    if(buffer[i] >= 'A' && buffer[i] <= 'Z'){
                        int ind = buffer[i] - 'A';
                        buffer[i] = (key[ind] >= 'A' && key[ind] <= 'Z') ? key[ind] : key[ind] - 'a' + 'A';
                    } else if(buffer[i] >= 'a' && buffer[i] <= 'z'){
                        int ind = buffer[i] - 'a';
                        buffer[i] = (key[ind] >= 'a' && key[ind] <= 'z') ? key[ind] : key[ind] - 'A' + 'a';
                    }
                }
                write(new_fd, buffer, temp);
                send(newsockid, buffer, temp, 0);  // Send encrypted data back to the client
            }

            char str[1];
            str[0] = END;
            send(newsockid, str, 1, 0);  // Notify client of completion
            close(f);
            close(newsockid);
            exit(0);
        }
        close(newsockid);  // Close the client socket in the parent process
    }

    return 0;
}
