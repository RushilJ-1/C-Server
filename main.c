#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUFFER_SIZE 1024
#define PORT 9090

char* parseRoute(const char* route) {
    if (strcmp(route, "/") == 0) {
        return "./static/index.html";
    }

    if (strcmp(route, "/about") == 0) {
        return "./static/about.html";
    }

    return "./static/notFound.html";
}

void sendHtml(int clientSocket, const char* filePath) {
    FILE* html = fopen(filePath, "r");
    if (!html) {
        perror("Error opening html file");
        return;
    }

    const char* header =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html\r\n"
        "\r\n";

    send(clientSocket, header, strlen(header), 0);
    char buffer[BUFFER_SIZE];
    size_t bytesRead;
    while ((bytesRead = fread(buffer, 1, BUFFER_SIZE, html)) > 0) {
        send(clientSocket, buffer, bytesRead, 0);
    }

    fclose(html);
}

int main() {
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        perror("socket failed");
        return 1;
    }

    int opt = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt,
        sizeof(opt)) < 0) {
        perror("setsockopt failed");
        close(serverSocket);
        return 1;
    }

    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);

    if (bind(serverSocket, (struct sockaddr*)&serverAddr,
        sizeof(serverAddr)) < 0) {
        printf("errno = %d\n", errno);
        perror("bind failed");
        close(serverSocket);
        return 1;
    }

    if (listen(serverSocket, 5) < 0) {
        perror("listen failed");
        close(serverSocket);
        return 1;
    }

    printf("Server listening on port %d\n", PORT);
    while (1) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);

        int clientSocket =
            accept(serverSocket, (struct sockaddr*)&clientAddr, &clientLen);

        if (clientSocket < 0) {
            perror("accept failed");
            continue;
        }

        char request[BUFFER_SIZE] = { 0 };
        recv(clientSocket, request, BUFFER_SIZE - 1, 0);
        printf("\nREQUEST:\n%s\n", request);
        char method[16];
        char route[256];
        sscanf(request, "%15s %255s", method, route);
        printf("Method: %s\n", method);
        printf("Route: %s\n", route);
        const char* file = parseRoute(route)
        sendHtml(clientSocket, file)
        close(clientSocket)
        printf("Disconnected client\n");
    }
    close(serverSocket);
    return 0;
}