/*
    Heyramb Agrawal
    22CS30030
    Networks Lab Assignment 4 final submission
*/

#include "ktpsocket.h"

#define BLOCK_SIZE 512 // Define the block size for reading and sending data

int main(int argc, char *argv[])
{
    // Check if command line arguments are provided for source IP, source port, destination IP, and destination port
    if (argc < 5)
    {
        printf("Usage <source IP> <source port> <destination IP> <destination port>\n");
        exit(0);
    }

    // Variables to store source and destination IP addresses and ports
    char source_IP[INET_ADDRSTRLEN], dest_IP[INET_ADDRSTRLEN];
    strcpy(source_IP, argv[1]);
    strcpy(dest_IP, argv[3]);
    unsigned short source_port = atoi(argv[2]);
    unsigned short dest_port = atoi(argv[4]);

    // Create an KTP socket
    int sockfd = ktp_socket(AF_INET, SOCK_KTP, 0);
    if (sockfd < 0)
    {
        printf("Socket creation failed!\n");
        exit(EXIT_FAILURE);
    }

    // Bind the socket to the specified source and destination IP addresses and ports
    int bind_status = ktp_bind(sockfd, inet_addr(source_IP), htons(source_port), inet_addr(dest_IP), htons(dest_port));
    if (bind_status < 0)
    {
        printf("Socket bind failed.\n");
        exit(EXIT_FAILURE);
    }

    // Set up the destination address structure
    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_addr.s_addr = inet_addr(dest_IP);
    dest_addr.sin_port = htons(dest_port);

    // Open the file for reading
    int file_descriptor = open("input.txt", O_RDONLY);
    if (file_descriptor == -1)
    {
        printf("Error opening the file.\n");
        exit(EXIT_FAILURE);
    }

    char buff[BLOCK_SIZE];          // Buffer to read file contents
    ssize_t bytes_read, bytes_sent; // Variables to store the number of bytes read and sent

    // Send file contents in blocks of size 512 bytes
    printf("User 1 (IP: %s, Port: %d) sending..............\n", source_IP, source_port);
    memset(buff, 0, sizeof(buff)); // Clear the buffer
    while ((bytes_read = read(file_descriptor, buff, BLOCK_SIZE - 1)) > 0)
    {
        // Send data block
        while ((bytes_sent = ktp_sendto(sockfd, buff, strlen(buff), 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr))) < 0)
        {
            if (errno == ENOBUFS)
                continue; // Retry if the error is due to lack of buffer space
            else
            {
                printf("Send failed from user 1\n");
                close(file_descriptor);
                exit(EXIT_FAILURE);
            }
        }
        memset(buff, 0, sizeof(buff)); // Clear the buffer
    }

    // Send termination block
    char termination_block[] = "\r\n.\r\n";
    while ((bytes_sent = ktp_sendto(sockfd, termination_block, strlen(termination_block), 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr))) < 0)
    {
        if (errno == ENOBUFS)
            continue; // Retry if the error is due to lack of buffer space
        else
        {
            printf("Send failed from user 1\n");
            close(file_descriptor);
            exit(EXIT_FAILURE);
        }
    }
    printf(" Completed from this side !!!.\n");

    close(file_descriptor); // Close the file descriptor

    sleep(100); // Sleep for 100 seconds to allow the receiver to finish receiving the file

    ktp_close(sockfd); // Close the KTP socket

    return 0;
}