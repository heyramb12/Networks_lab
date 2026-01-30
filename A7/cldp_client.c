/*
=====================================
Assignment 7 Submission
Name: Heyramb Agrawal
Roll number: 22CS30030
Drive link for pcap file:https://drive.google.com/file/d/128i1iUkfpQJ9eYLWjARdjb58G0IMrPMo/view?usp=sharing
=====================================
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <signal.h>
#include <errno.h>
#include <netdb.h>

#define CUSTOM_PROTOCOL_NUM 253 // Custom protocol number
#define MAX_PACKET_SIZE 1024
#define HEADER_SIZE 10

// Message types
#define HELLO 0x01
#define QUERY 0x02
#define RESPONSE 0x03

// Query types
#define QUERY_HOSTNAME 0x01
#define QUERY_SYSTIME 0x02
#define QUERY_CPULOAD 0x03

// CLDP Header structure
struct cldp_header
{
    uint8_t type;            // Message type
    uint8_t payload_len;     // Length of payload
    uint32_t transaction_id; // Transaction ID
    uint32_t reserved;       // Reserved for future use
};

// Global variables
volatile int running = 1;
uint32_t current_transaction_id = 0;

// Signal handler
void handle_signal(int sig){
    running = 0;
}

// Function to calculate IP checksum
unsigned short calculate_checksum(unsigned short *buf, int nwords)
{
    unsigned long sum = 0;
    for (sum = 0; nwords > 0; nwords--)
        sum += *buf++;
    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);
    return (unsigned short)(~sum);
}

void send_query(int sockfd, struct sockaddr_in *dest_addr, uint8_t query_type){
    int packet_size = sizeof(struct iphdr) + sizeof(struct cldp_header) + 1; // +1 for query type
    char *packet = malloc(packet_size);
    if(!packet){
        perror("malloc failed");
        close(sockfd);
        exit(1);
    }

    memset(packet, 0, packet_size);

    // Set up IP header
    struct iphdr *ip_header = (struct iphdr *)packet;
    ip_header->ihl = 5;
    ip_header->version = 4;
    ip_header->tos = 0;
    ip_header->tot_len = htons(packet_size);
    ip_header->id = htons(rand());
    ip_header->frag_off = 0;
    ip_header->ttl = 64;
    ip_header->protocol = CUSTOM_PROTOCOL_NUM;
    // ip_header->saddr = inet_addr(src_ip);
    ip_header->saddr = INADDR_ANY;
    ip_header->daddr = dest_addr->sin_addr.s_addr;
    ip_header->check = calculate_checksum((unsigned short *)ip_header, sizeof(struct iphdr) / 2);

    // Set up CLDP header
    struct cldp_header *cldp_hdr = (struct cldp_header *)(packet + sizeof(struct iphdr));
    cldp_hdr->type = QUERY;
    cldp_hdr->payload_len = 1; // 1 byte for query type
    int q1 = current_transaction_id++;
    cldp_hdr->transaction_id = htonl((uint32_t)q1);
    cldp_hdr->reserved = htonl((uint32_t)getpid());

    packet[sizeof(struct iphdr) + sizeof(struct cldp_header)] = query_type;

    // Sending the packet
    if(sendto(sockfd, packet, packet_size, 0, (struct sockaddr *)dest_addr, sizeof(struct sockaddr_in)) < 0){
        perror("sendto failed");
    }else{
        char q[26];
        memset(q, 0, 26);
        if(query_type == QUERY_HOSTNAME){
            strcpy(q, "Hostname");
        }else if(query_type == QUERY_SYSTIME){
            strcpy(q, "System Time");
        }else if(query_type == QUERY_CPULOAD){
            strcpy(q, "CPU Load");
        }else{
            strcpy(q, "Unknown Query");
        }
        printf("Sent query for %s \n",q);
    }

    free(packet);
}

void print_help(){
    printf("Usage Instructions:\n");
    printf("1. Query all nodes for hostname\n");
    printf("2. Query all nodes for system time\n");
    printf("3. Query all nodes for CPU load\n");
    printf("4. Query a specific node for hostname\n");
    printf("5. Query a specific node for system time\n");
    printf("6. Query a specific node for CPU load\n");
    printf("7. Exit\n");
}

int main(){
    // printf("%d   %d", htonl(getpid()), getppid());
    int sockfd;
    struct sockaddr_in dest_addr;

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    //creating raw socket
    if((sockfd = socket(AF_INET, SOCK_RAW, CUSTOM_PROTOCOL_NUM)) < 0){
        perror("socket creation failed");
        exit(1);
    }

    // Set socket option to include IP header
    int one = 1;
    if (setsockopt(sockfd, IPPROTO_IP, IP_HDRINCL, &one, sizeof(one)) < 0)
    {
        perror("setsockopt failed");
        close(sockfd);
        exit(1);
    }

    one = 1;
    if(setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one)) < 0){
        perror("setsockopt failed");
        close(sockfd);
        exit(1);
    }

    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_addr.s_addr = inet_addr("255.255.255.255");

    print_help();

    //main logic of client
    while(running){
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        FD_SET(STDIN_FILENO, &readfds);

        struct timeval timeout;
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;

        int temp = (STDIN_FILENO > sockfd) ? STDIN_FILENO : sockfd;
        int activity = select(temp+1, &readfds, NULL, NULL, &timeout);

        if(activity < 0){
            perror("select failed");
            close(sockfd);
            exit(1);
        }

        // Handle user input
        if(activity>0 && FD_ISSET(STDIN_FILENO, &readfds)){
            int choice;
            scanf("%d", &choice);

            if(choice == 1){
                send_query(sockfd, &dest_addr, QUERY_HOSTNAME);
            }else if(choice == 2){
                send_query(sockfd, &dest_addr, QUERY_SYSTIME);
            }else if(choice == 3){
                send_query(sockfd, &dest_addr, QUERY_CPULOAD);
            }else if(choice == 4){
                char ip[16];
                memset(ip, 0, 16);
                printf("Enter IP address: ");
                scanf("%s", ip);
                struct sockaddr_in dest_temp;
                memset(&dest_temp, 0, sizeof(dest_temp));
                dest_temp.sin_family = AF_INET;
                dest_temp.sin_addr.s_addr = inet_addr(ip);
                send_query(sockfd, &dest_temp, QUERY_HOSTNAME);
                printf("\n");
            }else if(choice == 5){
                char ip[16];
                memset(ip, 0, 16);
                printf("Enter IP address: ");
                scanf("%s", ip);
                struct sockaddr_in dest_temp;
                memset(&dest_temp, 0, sizeof(dest_temp));
                dest_temp.sin_family = AF_INET;
                dest_temp.sin_addr.s_addr = inet_addr(ip);
                send_query(sockfd, &dest_temp, QUERY_SYSTIME);
                printf("\n");
            }else if(choice == 6){
                char ip[16];
                memset(ip, 0, 16);
                printf("Enter IP address: ");
                scanf("%s", ip);
                struct sockaddr_in dest_temp;
                memset(&dest_temp, 0, sizeof(dest_temp));
                dest_temp.sin_family = AF_INET;
                dest_temp.sin_addr.s_addr = inet_addr(ip);
                send_query(sockfd, &dest_temp, QUERY_CPULOAD);
                printf("\n");
            }else if(choice == 7){
                running = 0;
            }else{
                printf("Invalid choice\n");
            }
        }

        // Handle received packets
        if(activity > 0 && FD_ISSET(sockfd, &readfds)){
            struct sockaddr_in source_addr;
            socklen_t source_addr_len = sizeof(source_addr);
            char buffer[MAX_PACKET_SIZE];

            int bytes_received = recvfrom(sockfd, buffer, MAX_PACKET_SIZE, 0, (struct sockaddr *)&source_addr, &source_addr_len);
            if(bytes_received < 0){
                perror("recvfrom failed");
                continue;
            }

            struct iphdr* ip_header = (struct iphdr*)buffer;
            struct cldp_header* cldp_hdr = (struct cldp_header*)(buffer + sizeof(struct iphdr));

            //Handling Hello packets
            if(ip_header->protocol == CUSTOM_PROTOCOL_NUM && cldp_hdr->type == HELLO){
                char hostname[256];
                memset(hostname, 0, sizeof(hostname));
                memcpy(hostname, buffer + sizeof(struct iphdr) + sizeof(struct cldp_header), cldp_hdr->payload_len);
                printf("Received HELLO (hostname:%s) from %s\n", hostname, inet_ntoa(source_addr.sin_addr));
            }

            //Handling Response packets
            // printf("Received packet, %d\n",ntohl(cldp_hdr->reserved));
            if(ip_header->protocol == CUSTOM_PROTOCOL_NUM && cldp_hdr->type == RESPONSE && ntohl(cldp_hdr->reserved) == (uint32_t)getpid()) {
                char payload[256];
                memset(payload, 0, sizeof(payload));
                memcpy(payload, buffer + sizeof(struct iphdr) + sizeof(struct cldp_header), cldp_hdr->payload_len);
                printf("Received RESPONSE %s from %s\n", payload, inet_ntoa(source_addr.sin_addr));
            }
        }
    }

    close(sockfd);
    return 0;
}