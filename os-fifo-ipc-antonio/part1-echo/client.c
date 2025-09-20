#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define SERVER_FIFO "/tmp/serverFifo"
#define FIFO_NAME_SIZE 256
#define BUFFER_SIZE 512


#define CONNECT 1
#define ECHO 2
#define QUIT 0
#define SHUTDOWN -1

void removeFifo(const char *fifoName) {
    if (unlink(fifoName) == -1) {
        perror("Error removing client FIFO");
    }
}

int main() {
    int clientNum;
    char clientFifo[FIFO_NAME_SIZE];
    char sendBuffer[BUFFER_SIZE], recvBuffer[BUFFER_SIZE];
    int serverFd, clientFd;
    int choice;
    
    
    printf("Enter client number: ");
    if (scanf("%d", &clientNum) != 1) {
        fprintf(stderr, "Invalid client number.\n");
        exit(EXIT_FAILURE);
    }
    
    
    snprintf(clientFifo, FIFO_NAME_SIZE, "/tmp/Client%dFifo", clientNum);
    
    
    unlink(clientFifo);
    
    if (mkfifo(clientFifo, 0666) == -1) {
        perror("Error creating client FIFO");
        exit(EXIT_FAILURE);
    }
    
    
    serverFd = open(SERVER_FIFO, O_WRONLY);
    if (serverFd == -1) {
        perror("Error opening server FIFO");
        removeFifo(clientFifo);
        exit(EXIT_FAILURE);
    }
    
    
    snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,%s", clientNum, CONNECT, clientFifo);
    if (write(serverFd, sendBuffer, strlen(sendBuffer) + 1) == -1) {
        perror("Error sending CONNECT request to server");
        close(serverFd);
        removeFifo(clientFifo);
        exit(EXIT_FAILURE);
    }
    
    
    clientFd = open(clientFifo, O_RDONLY);
    if (clientFd == -1) {
        perror("Error opening client FIFO for reading");
        close(serverFd);
        removeFifo(clientFifo);
        exit(EXIT_FAILURE);
    }
    
    
    if (read(clientFd, recvBuffer, BUFFER_SIZE) <= 0) {
        perror("Error reading connect acknowledgement");
    } else {
        printf("Server: %s\n", recvBuffer);
    }
    
    
    while (1) {
        printf("\nSelect an option:\n");
        printf("1 - Send data for echo service\n");
        printf("2 - Quit (end connection)\n");
        printf("3 - Shutdown server (last client)\n");
        printf("Choice: ");
        if (scanf("%d", &choice) != 1) {
            fprintf(stderr, "Invalid input.\n");
            continue;
        }
        

        while (getchar() != '\n');
        
        if (choice == 1) {
            char data[BUFFER_SIZE];
            printf("Enter data to echo: ");
            if (fgets(data, BUFFER_SIZE, stdin) == NULL) {
                fprintf(stderr, "Error reading data.\n");
                continue;
            }
            
            data[strcspn(data, "\n")] = '\0';
            
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,%s", clientNum, ECHO, data);
        } else if (choice == 2) {
            
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,", clientNum, QUIT);
        } else if (choice == 3) {
            
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,", clientNum, SHUTDOWN);
        } else {
            printf("Unknown option. Try again.\n");
            continue;
        }
        
        
        if (write(serverFd, sendBuffer, strlen(sendBuffer) + 1) == -1) {
            perror("Error sending request to server");
        }
        
        
        if (choice == 1) {
            if (read(clientFd, recvBuffer, BUFFER_SIZE) <= 0) {
                perror("Error reading reply from server");
            } else {
                printf("Reply from server: %s\n", recvBuffer);
            }
        } else {
            
            if (read(clientFd, recvBuffer, BUFFER_SIZE) > 0) {
                printf("Server: %s\n", recvBuffer);
            }
            break;
        }
    }
    
    
    close(clientFd);
    close(serverFd);
    removeFifo(clientFifo);
    
    return 0;
}
