// client.c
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


#define CONNECT       10   
#define MSG_SEND       1   
#define MSG_RECEIVE    4   
#define MQ_OPEN        5   
#define QUIT           0   
#define SHUTDOWN      -1   
#define P_REQUEST     20   
#define V_REQUEST     21   

void removeFifo(const char *fifoName) {
    unlink(fifoName);
}


void P(int serverFd, int clientFd, int clientNum) {
    char buf[BUFFER_SIZE], resp[BUFFER_SIZE];
    snprintf(buf, BUFFER_SIZE, "%d,%d,", clientNum, P_REQUEST);
    write(serverFd, buf, strlen(buf) + 1);
    if (read(clientFd, resp, BUFFER_SIZE) > 0) {
        printf("P: %s\n", resp);
    }
}


void V(int serverFd, int clientFd, int clientNum) {
    char buf[BUFFER_SIZE], resp[BUFFER_SIZE];
    snprintf(buf, BUFFER_SIZE, "%d,%d,", clientNum, V_REQUEST);
    write(serverFd, buf, strlen(buf) + 1);
    if (read(clientFd, resp, BUFFER_SIZE) > 0) {
        printf("V: %s\n", resp);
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
    write(serverFd, sendBuffer, strlen(sendBuffer) + 1);

    clientFd = open(clientFifo, O_RDONLY);
    if (clientFd == -1) {
        perror("Error opening client FIFO for reading");
        close(serverFd);
        removeFifo(clientFifo);
        exit(EXIT_FAILURE);
    }

    if (read(clientFd, recvBuffer, BUFFER_SIZE) > 0) {
        printf("Server: %s\n", recvBuffer);
    }

    while (1) {
        printf("\nSelect an option:\n");
        printf("1 - Send Message\n");
        printf("2 - Quit\n");
        printf("3 - Shutdown Server\n");
        printf("4 - Receive Message\n");
        printf("5 - Open/Create Msg Queue\n");
        printf("6 - Critical Section Demo\n");
        printf("Choice: ");
        if (scanf("%d", &choice) != 1) {
            fprintf(stderr, "Invalid input.\n");
            while(getchar()!='\n');
            continue;
        }
        while(getchar()!='\n');

        if (choice == 1) {
            int mqId, msgType;
            char message[BUFFER_SIZE];
            int msgLength;
            printf("Enter MQ ID: "); scanf("%d", &mqId); while(getchar()!='\n');
            printf("Enter Msg Type: "); scanf("%d", &msgType); while(getchar()!='\n');
            printf("Enter Message: "); fgets(message, BUFFER_SIZE, stdin);
            message[strcspn(message, "\n")] = '\0';
            msgLength = strlen(message);
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,%d,%d,%d,%s",
                     clientNum, MSG_SEND, mqId, msgType, msgLength, message);
            write(serverFd, sendBuffer, strlen(sendBuffer) + 1);
        }
        else if (choice == 4) {
            int mqId, msgType;
            printf("Enter MQ ID: "); scanf("%d", &mqId); while(getchar()!='\n');
            printf("Enter Msg Type to receive: "); scanf("%d", &msgType); while(getchar()!='\n');
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,%d,%d",
                     clientNum, MSG_RECEIVE, mqId, msgType);
            write(serverFd, sendBuffer, strlen(sendBuffer) + 1);
        }
        else if (choice == 5) {
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,", clientNum, MQ_OPEN);
            write(serverFd, sendBuffer, strlen(sendBuffer) + 1);
        }
        else if (choice == 2) {
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,", clientNum, QUIT);
            write(serverFd, sendBuffer, strlen(sendBuffer) + 1);
        }
        else if (choice == 3) {
            snprintf(sendBuffer, BUFFER_SIZE, "%d,%d,", clientNum, SHUTDOWN);
            write(serverFd, sendBuffer, strlen(sendBuffer) + 1);
        }
        else if (choice == 6) {
            // Non-critical section (simulate some work)
            for (int i = 1; i <= 20; i++) {
                printf("Client %d non-critical iteration %d\n", clientNum, i);
                sleep(1);
            }
            printf("WAITING TO GET INTO THE CRITICAL SECTION\n");
            P(serverFd, clientFd, clientNum);
            // Critical section
            for (int i = 1; i <= 20; i++) {
                printf("Client %d critical iteration %d\n", clientNum, i);
                sleep(1);
            }
            printf("LEAVING THE CRITICAL SECTION\n");
            V(serverFd, clientFd, clientNum);
        }
        else {
            printf("Unknown option.\n");
            continue;
        }

        // Read reply (except while looping in the critical section demo)
        if (choice != 6) {
            if (read(clientFd, recvBuffer, BUFFER_SIZE) > 0) {
                printf("Reply: %s\n", recvBuffer);
            }
            if (choice == 2 || choice == 3) break;
        }
    }

    close(clientFd);
    close(serverFd);
    removeFifo(clientFifo);
    return 0;
}
