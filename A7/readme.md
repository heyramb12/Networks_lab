# README

## Overview
This project implements the Custom Lightweight Discovery Protocol (CLDP) using raw sockets in posix C. The solution includes two programs:
- **cldp_client.c:** Sends QUERY messages to discover metadata (hostname, system time, CPU load) from nodes.
- **cldp_server.c:** Listens for HELLO and QUERY messages, announces its presence, and responds with the requested metadata.

## Files Included
- **cldp_client.c:** Source code for the client.
- **cldp_server.c:** Source code for the server.
- **cldp_spec.pdf:** Protocol specification document.
- **raw_capture.pcap:** Packet capture file demonstrating protocol traffic.

## Build Instructions
1. **Compilation:**
   - To compile the client:
     ```
     gcc cldp_client.c -o cldp_client
     ```
   - To compile the server:
     ```
     gcc cldp_server.c -o cldp_server
     ```
2. **Execution:**
   - Run both executables with root privileges (required for raw socket operations). For example:
     ```
     sudo ./cldp_server
     sudo ./cldp_client
     ```
   - The server will start and broadcast HELLO messages every 10 seconds.
   - The client provides a menu with options to send various queries (hostname, system time, CPU load) to all or specific nodes.

## Run Instructions
- **Server:**
  - Launch the server application. It will listen for incoming CLDP packets and periodically send HELLO messages.
  - To exit the server, press `Ctrl+C`.
- **Client:**
  - Launch the client application.
  - The client displays a menu with options:
    1. Query all nodes for hostname.
    2. Query all nodes for system time.
    3. Query all nodes for CPU load.
    4. Query a specific node for hostname.
    5. Query a specific node for system time.
    6. Query a specific node for CPU load.
    7. Exit.
  - Select an option by entering the corresponding number. For specific node queries, enter the target IP address when prompted.

## Assumptions and Limitations
- **Network Environment:** Assumes a closed network environment where broadcasting is permitted.
- **Privileges:** Must run with sudo due to raw socket requirements.
- **Packet Loss:** The implementation does not include advanced error recovery; packet loss may occur in noisy network environments.
- **Security:** No encryption or authentication is implemented, as the protocol is intended for controlled lab environments.
- **Extensibility:** While the current implementation supports three query types, additional metadata queries can be added with minor modifications.

## Demo Output
A sample terminal output of server is provided below for demonstration:
```
Server running...
Press Ctrl+C to exit
Hello message sent to 255.255.255.255 with pid:2177
Hello message sent to 255.255.255.255 with pid:2177
Received query QUERY_HOSTNAME from 172.31.1.101(pid = 2185)
LAPTOP-KRIMC4HR Response sent to 172.31.1.101 with 2185
Received query QUERY_SYSTIME from 172.31.1.101(pid = 2185)
1743408133.481418 Response sent to 172.31.1.101 with 2185
Received query QUERY_CPULOAD from 172.31.1.101(pid = 2185)
0.00 Response sent to 172.31.1.101 with 2185
Hello message sent to 255.255.255.255 with pid:2177
Received query QUERY_HOSTNAME from 172.31.1.101(pid = 2185)
LAPTOP-KRIMC4HR Response sent to 172.31.1.101 with 2185
Hello message sent to 255.255.255.255 with pid:2177
Received query QUERY_SYSTIME from 172.31.1.101(pid = 2185)
1743408152.501057 Response sent to 172.31.1.101 with 2185
Hello message sent to 255.255.255.255 with pid:2177
Received query QUERY_CPULOAD from 172.31.1.101(pid = 2185)
0.00 Response sent to 172.31.1.101 with 2185
```

A sample terminal output of client is provided below for demonstration:
```
Usage Instructions:
1. Query all nodes for hostname
2. Query all nodes for system time
3. Query all nodes for CPU load
4. Query a specific node for hostname
5. Query a specific node for system time
6. Query a specific node for CPU load
7. Exit
Received HELLO (hostname:LAPTOP-KRIMC4HR) from 172.31.1.101
Received HELLO (hostname:LAPTOP-KRIMC4HR) from 172.31.1.101
1
Sent query for Hostname 
Received RESPONSE LAPTOP-KRIMC4HR from 172.31.1.101
2
Sent query for System Time 
Received RESPONSE 1743408133.481418 from 172.31.1.101
3
Sent query for CPU Load 
Received RESPONSE 0.00 from 172.31.1.101
4
Enter IP address: 172.31.1.101
Sent query for Hostname 

Received HELLO (hostname:LAPTOP-KRIMC4HR) from 172.31.1.101
Received RESPONSE LAPTOP-KRIMC4HR from 172.31.1.101
5
Enter IP address: 172.31.1.101
Sent query for System Time 

Received HELLO (hostname:LAPTOP-KRIMC4HR) from 172.31.1.101
Received RESPONSE 1743408152.501057 from 172.31.1.101
6
Enter IP address: 172.31.1.101
Sent query for CPU Load

Received HELLO (hostname:LAPTOP-KRIMC4HR) from 172.31.1.101
Received RESPONSE 0.00 from 172.31.1.101
7
```
Use `tcpdump` or `Wireshark` to capture and verify the raw packets exchanged between the client and server.

