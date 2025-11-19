#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#define PORT 8081
#define BUFFER_SIZE 1024

int main() {
    WSADATA wsa;
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
        exit(EXIT_FAILURE);
    }

    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    // Set socket options to reuse address
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt)) < 0) {
        perror("Setsockopt failed");
        closesocket(server_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    
    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    // Bind socket
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        closesocket(server_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }

    // Listen for connections
    if (listen(server_fd, 5) < 0) {
        perror("Listen failed");
        closesocket(server_fd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    
    printf("Server listening on port %d...\n", PORT);
    
    while (1) {
        // Accept client connection
        client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("Accept failed");
            continue;
        }
        
        printf("Client connected from %s:%d\n", 
               inet_ntoa(client_addr.sin_addr), 
               ntohs(client_addr.sin_port));
        
        // Receive filename from client
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_received <= 0) {
            printf("Failed to receive filename. Bytes: %d\n", bytes_received);
            closesocket(client_fd);
            continue;
        }

        buffer[bytes_received] = '\0';  // Ensure null termination
        printf("Client requested file: '%s' (%d bytes)\n", buffer, bytes_received);

        // Open the requested file
        FILE *file = fopen(buffer, "rb");
        if (file == NULL) {
            printf("File not found: %s\n", buffer);
            int sent = send(client_fd, "ERROR", 5, 0);
            printf("Sent ERROR response: %d bytes\n", sent);
            closesocket(client_fd);
            continue;
        }

        // Send success message
        int sent = send(client_fd, "OK", 2, 0);
        printf("Sent OK response: %d bytes\n", sent);

        // Get file size
        fseek(file, 0, SEEK_END);
        long file_size = ftell(file);
        fseek(file, 0, SEEK_SET);

        // Send file size
        send(client_fd, (const char*)&file_size, sizeof(file_size), 0);
        
        // Send file contents
        size_t bytes_read;
        long total_sent = 0;
        while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, file)) > 0) {
            if (send(client_fd, buffer, bytes_read, 0) < 0) {
                perror("Send failed");
                break;
            }
            total_sent += bytes_read;
        }
        
        printf("File sent successfully: %ld bytes\n", total_sent);

        fclose(file);
        closesocket(client_fd);
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}