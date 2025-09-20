#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define SERVER_FIFO "/tmp/serverFifo"
#define MAX_CLIENTS 10
#define FIFO_NAME_SIZE 256
#define BUFFER_SIZE 512


#define CONNECT 1
#define ECHO 2
#define QUIT 0
#define SHUTDOWN -1

typedef struct {
    int clientNum;
    int fifoFd;           
    char fifoName[FIFO_NAME_SIZE];
} client_info;

client_info clients[MAX_CLIENTS];
int numClients = 0;

void add_client(int clientNum, const char *fifoName) {
    if (numClients >= MAX_CLIENTS) {
        fprintf(stderr, "Max clients reached. Cannot add client %d\n", clientNum);
        return;
    }
    
    int fd = open(fifoName, O_WRONLY);
    if (fd == -1) {
        perror("Error opening client FIFO for writing");
        return;
    }
    clients[numClients].clientNum = clientNum;
    strncpy(clients[numClients].fifoName, fifoName, FIFO_NAME_SIZE);
    clients[numClients].fifoFd = fd;
    numClients++;
    printf("Client %d connected (FIFO: %s).\n", clientNum, fifoName);
}

void remove_client(int clientNum) {
    int found = 0;
    for (int i = 0; i < numClients; i++) {
        if (clients[i].clientNum == clientNum) {
            close(clients[i].fifoFd);
            printf("Client %d disconnected.\n", clientNum);
            
            for (int j = i; j < numClients - 1; j++) {
                clients[j] = clients[j+1];
            }
            numClients--;
            found = 1;
            break;
        }
    }
    if (!found) {
        printf("Client %d not found for removal.\n", clientNum);
    }
}

void send_reply(int clientNum, const char *reply) {
    for (int i = 0; i < numClients; i++) {
        if (clients[i].clientNum == clientNum) {
            if (write(clients[i].fifoFd, reply, strlen(reply) + 1) == -1) {
                perror("Error writing reply to client FIFO");
            }
            return;
        }
    }
    printf("Client %d not found to send reply.\n", clientNum);
}

int main() {
    int serverFd;
    char buffer[BUFFER_SIZE];
    int shutdownServer = 0;

    
    unlink(SERVER_FIFO);
    if (mkfifo(SERVER_FIFO, 0666) == -1) {
        perror("Error creating server FIFO");
        exit(EXIT_FAILURE);
    }

    
    serverFd = open(SERVER_FIFO, O_RDWR);
    if (serverFd == -1) {
        perror("Error opening server FIFO");
        unlink(SERVER_FIFO);
        exit(EXIT_FAILURE);
    }

    printf("Server started. Waiting for client requests...\n");

    
    while (!shutdownServer) {
        ssize_t bytesRead = read(serverFd, buffer, BUFFER_SIZE);
        if (bytesRead <= 0) {
            
            if (bytesRead == 0) {
                printf("No more clients. Shutting down server.\n");
                break;
            }
            perror("Error reading from server FIFO");
            continue;
        }
        
        
        int clientNum, reqType;
        char data[BUFFER_SIZE] = "";
        
        if (sscanf(buffer, "%d,%d,%[^\n]", &clientNum, &reqType, data) < 2) {
            fprintf(stderr, "Malformed request: %s\n", buffer);
            continue;
        }
        
        printf("\nReceived request from client %d: type %d, data: '%s'\n", clientNum, reqType, data);
        
        switch (reqType) {
            case CONNECT:
                
                add_client(clientNum, data);
                
                send_reply(clientNum, "Connection established.");
                break;
            case ECHO:
                
                send_reply(clientNum, data);
                break;
            case QUIT:
                
                send_reply(clientNum, "Connection closed.");
                remove_client(clientNum);
                break;
            case SHUTDOWN:
                
                send_reply(clientNum, "Server shutting down.");
                remove_client(clientNum);
                shutdownServer = 1;
                break;
            default:
                printf("Unknown request type %d from client %d.\n", reqType, clientNum);
                send_reply(clientNum, "Error: Unknown request type.");
                break;
        }
    }
    
    
    for (int i = 0; i < numClients; i++) {
        close(clients[i].fifoFd);
    }
    
    close(serverFd);
    unlink(SERVER_FIFO);
    
    printf("Server terminated.\n");
    return 0;
}
