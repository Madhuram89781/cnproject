#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#define PORT 8081
#define BUFFER_SIZE 1024
int main(int argc, char *argv[]) {
    WSADATA wsa;
    int sock_fd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    char filename[256];
    if (argc != 3) {
        printf("Usage: %s <server_ip> <filename>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    strcpy(filename, argv[2]);
    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
        exit(EXIT_FAILURE);
    }
    // Create socket
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("Socket creation failed");
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    // Convert IP address from text to binary
    server_addr.sin_addr.s_addr = inet_addr(argv[1]);
    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
        printf("Invalid address\n");
        closesocket(sock_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    // Connect to server
    if (connect(sock_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        closesocket(sock_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Connected to server %s:%d\n", argv[1], PORT);
    // Send filename to server
    if (send(sock_fd, filename, strlen(filename), 0) < 0) {
        perror("Send failed");
        closesocket(sock_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Requested file: %s\n", filename);
    // Receive status from server (either "OK" (2 bytes) or "ERROR" (5 bytes))
    memset(buffer, 0, BUFFER_SIZE);
    int status_bytes = recv(sock_fd, buffer, 10, 0);
    if (status_bytes <= 0) {
        printf("Failed to receive status from server. Error: %d\n", WSAGetLastError());
        closesocket(sock_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    buffer[status_bytes] = '\0';
    printf("Server response: '%s' (%d bytes)\n", buffer, status_bytes);

    if (strncmp(buffer, "ERROR", 5) == 0) {
        printf("Error: File not found on server\n");
        closesocket(sock_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    // Receive file size
    long file_size = 0;
    int size_received = 0;
    while (size_received < sizeof(file_size)) {
        int size_bytes = recv(sock_fd, ((char*)&file_size) + size_received,
                             sizeof(file_size) - size_received, 0);
        if (size_bytes <= 0) {
            printf("Failed to receive file size\n");
            closesocket(sock_fd);
            WSACleanup();
            exit(EXIT_FAILURE);
        }
        size_received += size_bytes;
    }
    printf("File size: %ld bytes\n", file_size);
    
    // Create output filename
    char output_filename[300];
    snprintf(output_filename, sizeof(output_filename), "received_%s", filename);
    // Open file for writing
    FILE *file = fopen(output_filename, "wb");
    if (file == NULL) {
        perror("Failed to create output file");
        closesocket(sock_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    
    // Receive file contents
    long total_received = 0;
    int bytes_received;
    
    while (total_received < file_size) {
        bytes_received = recv(sock_fd, buffer, BUFFER_SIZE, 0);
        if (bytes_received <= 0) {
            break;
        }
        
        fwrite(buffer, 1, bytes_received, file);
        total_received += bytes_received;
        
        // Show progress
        printf("\rProgress: %ld/%ld bytes (%.1f%%)", 
               total_received, file_size, 
               (total_received * 100.0) / file_size);
        fflush(stdout);
    }
    
    printf("\nFile received successfully: %s\n", output_filename);

    fclose(file);
    closesocket(sock_fd);
    WSACleanup();

    return 0;
}