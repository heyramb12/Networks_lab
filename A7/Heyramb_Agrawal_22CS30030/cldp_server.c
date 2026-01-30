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
#include <sys/time.h>
#include <sys/types.h>
#include <sys/sysinfo.h>
#include <net/if.h>
#include <signal.h>
#include <errno.h>

#define CUSTOM_PROTOCOL_NUM 253 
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
struct cldp_header{
    uint8_t type;           
    uint8_t payload_len;    
    uint32_t transaction_id; 
    uint32_t reserved;      
};

volatile int running = 1;

//signal handler for clean termination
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

//Function to send HELLO message
void send_hello(int sockfd, struct sockaddr_in* dest_addr, int trans, int pid){
    char hostname[256];
    memset(hostname, 0, sizeof(hostname));

    if(gethostname(hostname, sizeof(hostname)) != 0){
        perror("gethostname failed");
        close(sockfd);
        exit(1);
    }

    int packet_size = sizeof(struct iphdr) + sizeof(struct cldp_header) + strlen(hostname);
    char* packet = malloc(packet_size);
    if(!packet){
        perror("malloc failed");
        close(sockfd);
        exit(1);
    }

    memset(packet, 0, packet_size);

    // Set up IP header
    struct iphdr* ip_header = (struct iphdr*)packet;
    ip_header->ihl = 5;
    ip_header->version = 4;
    ip_header->tos = 0;
    ip_header->tot_len = htons(packet_size);
    ip_header->id = htons(rand());
    ip_header->frag_off = 0;
    ip_header->ttl = 64;
    ip_header->protocol = CUSTOM_PROTOCOL_NUM;
    ip_header->saddr = INADDR_ANY;
    ip_header->daddr = dest_addr->sin_addr.s_addr;
    ip_header->check = calculate_checksum((unsigned short*)ip_header, sizeof(struct iphdr) / 2);
    

    // Set up CLDP header
    struct cldp_header *cldp_hdr = (struct cldp_header *)(packet + sizeof(struct iphdr));
    cldp_hdr->type = HELLO;
    cldp_hdr->payload_len = strlen(hostname);
    cldp_hdr->transaction_id = htonl((uint32_t)trans);
    cldp_hdr->reserved = htonl((uint32_t)pid);

    memcpy(packet + sizeof(struct iphdr) + sizeof(struct cldp_header), hostname, strlen(hostname));

    //sending the packet
    if(sendto(sockfd, packet, packet_size, 0, (struct sockaddr*)dest_addr, sizeof(struct sockaddr_in)) < 0){
        perror("sendto failed");
        free(packet);
        close(sockfd);
        exit(1);
    }else{
        printf("Hello message sent to %s with pid:%d\n", inet_ntoa(dest_addr->sin_addr), pid);
    }

    free(packet);
}

void send_response(int sockfd, struct sockaddr_in* dest_addr, int trans, int pid, uint8_t query_type){
    char payload[256];
    memset(payload, 0, sizeof(payload));

    // if query type is hostname
    if(query_type == QUERY_HOSTNAME){
        if(gethostname(payload, sizeof(payload)) != 0){
            perror("gethostname failed");
            close(sockfd);
            exit(1);
        }
    }else if(query_type == QUERY_SYSTIME){   // if query type is systime
        struct timeval tv;
        gettimeofday(&tv, NULL);
        sprintf(payload, "%ld.%ld", tv.tv_sec, tv.tv_usec);
    }else if(query_type == QUERY_CPULOAD){    // if query type is cpuload
        struct sysinfo info;
        if (sysinfo(&info) != 0)
        {
            perror("sysinfo failed");
            close(sockfd);
            exit(1);
        }

        float load = (float)info.loads[0] / 65536.0;
        // printf("%f\n", load);
        sprintf(payload, "%.2f", load);
    }else{   // unknown query type
        strcpy(payload, "Unsupported query type");
    }

    int packet_size = sizeof(struct iphdr) + sizeof(struct cldp_header) + strlen(payload);
    char* packet = malloc(packet_size);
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
    ip_header->saddr = INADDR_ANY;
    ip_header->daddr = dest_addr->sin_addr.s_addr;
    ip_header->check = calculate_checksum((unsigned short *)ip_header, sizeof(struct iphdr) / 2);

    // Set up CLDP header
    struct cldp_header *cldp_hdr = (struct cldp_header *)(packet + sizeof(struct iphdr));
    cldp_hdr->type = RESPONSE;
    cldp_hdr->payload_len = strlen(payload);
    cldp_hdr->transaction_id = htonl((uint32_t)trans);
    cldp_hdr->reserved = htonl((uint32_t)pid);

    memcpy(packet + sizeof(struct iphdr) + sizeof(struct cldp_header), payload, strlen(payload));

    //sending the packet
    if(sendto(sockfd, packet, packet_size, 0, (struct sockaddr*)dest_addr, sizeof(struct sockaddr_in)) < 0){
        perror("sendto failed");
        free(packet);
        close(sockfd);
        exit(1);
    }else{
        printf("%s Response sent to %s with %d\n",payload, inet_ntoa(dest_addr->sin_addr), pid);
    }

    free(packet);
}

int main(){
    int sockfd;
    struct sockaddr_in dest_addr;

    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_addr.s_addr = inet_addr("255.255.255.255");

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
        perror("setsockopt for IP_HDRINCL failed");
        close(sockfd);
        exit(1);
    }

    // set socket option to allow broadcasting
    one = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one)) < 0) {
        perror("setsockopt for broadcast failed");
        close(sockfd);
        exit(1);
    }

    printf("Server running...\n");
    printf("Press Ctrl+C to exit\n");

    struct timeval last_hello_time;
    gettimeofday(&last_hello_time, NULL);

    while(running){
        fd_set readfds;
        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);

        // Check if it's time to send a HELLO message (every 10 seconds)
        struct timeval now;
        gettimeofday(&now, NULL);
        if (now.tv_sec - last_hello_time.tv_sec >= 10)
        {
            send_hello(sockfd, &dest_addr,0, getpid());
            gettimeofday(&last_hello_time, NULL);
        }

        int activity = select(sockfd + 1, &readfds, NULL, NULL, &timeout);

        if(activity < 0){
            perror("select failed");
            close(sockfd);
            exit(1);
        }

        if(activity > 0 && FD_ISSET(sockfd, &readfds)){
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);
            char buffer[MAX_PACKET_SIZE];
            int received = recvfrom(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr *)&client_addr, &client_len);

            if(received < 0){
                perror("recvfrom failed");
                continue;
            }

            struct iphdr *ip_header = (struct iphdr *)buffer;
            struct cldp_header *cldp_hdr = (struct cldp_header *)(buffer + sizeof(struct iphdr));

            if(ip_header->protocol == CUSTOM_PROTOCOL_NUM && cldp_hdr->type == QUERY){
                struct sockaddr_in temp;
                temp.sin_family = AF_INET;
                temp.sin_addr.s_addr = ip_header->saddr;
                uint8_t query_type = buffer[(ip_header->ihl * 4) + sizeof(struct cldp_header)];
                
                char q[26];
                memset(q, 0, 26);
                if(query_type == QUERY_HOSTNAME) strcpy(q, "QUERY_HOSTNAME");
                else if(query_type == QUERY_SYSTIME) strcpy(q, "QUERY_SYSTIME");
                else if(query_type == QUERY_CPULOAD) strcpy(q, "QUERY_CPULOAD");
                else strcpy(q, "UNKNOWN_QUERY_TYPE");

                printf("Received query %s from %s(pid = %d)\n",q, inet_ntoa(temp.sin_addr), ntohl(cldp_hdr->reserved));
                send_response(sockfd, &temp, ntohl(cldp_hdr->transaction_id), ntohl(cldp_hdr->reserved), query_type);
            }
        }

    }

    printf("Server stopped....exiting\n");
    close(sockfd);
    return 0;
}