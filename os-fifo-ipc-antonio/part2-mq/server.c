//new server homework 3
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define SERVER_FIFO "/tmp/serverFifo"
#define MAX_CLIENTS 10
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


typedef struct {
    int clientNum;
    int fifoFd;
    char fifoName[FIFO_NAME_SIZE];
} client_info;

client_info clients[MAX_CLIENTS];
int numClients = 0;


typedef struct Message {
    int msgType;
    int msgLength;
    char data[BUFFER_SIZE];
    struct Message *next;
} Message;

Message *msgQueueHead = NULL;
Message *msgQueueTail = NULL;
int globalMQId = 0;


int semCount = 1;  
int semOwner = 0;
int waitQueue[MAX_CLIENTS];
int waitCount = 0; 

void add_client(int clientNum, const char *fifoName) {
    if (numClients >= MAX_CLIENTS) return;
    int fd = open(fifoName, O_WRONLY);
    if (fd == -1) return;
    clients[numClients++] = (client_info){clientNum, fd, ""};
    strncpy(clients[numClients-1].fifoName, fifoName, FIFO_NAME_SIZE);
}

void remove_client(int clientNum) {
    for (int i = 0; i < numClients; i++) {
        if (clients[i].clientNum == clientNum) {
            close(clients[i].fifoFd);
            for (int j = i; j < numClients-1; j++) clients[j] = clients[j+1];
            numClients--;
            return;
        }
    }
}

void send_reply(int clientNum, const char *reply) {
    for (int i = 0; i < numClients; i++) {
        if (clients[i].clientNum == clientNum) {
            write(clients[i].fifoFd, reply, strlen(reply) + 1);
            return;
        }
    }
}

void enqueue_message(int type, int len, const char *data) {
    Message *m = (Message*)malloc(sizeof(Message));
    m->msgType = type;
    m->msgLength = len;
    strncpy(m->data, data, BUFFER_SIZE);
    m->next = NULL;
    if (!msgQueueTail) msgQueueHead = m;
    else msgQueueTail->next = m;
    msgQueueTail = m;
}

Message *dequeue_by_type(int type) {
    Message *prev = NULL, *cur = msgQueueHead;
    while (cur) {
        if (cur->msgType == type) {
            if (!prev) msgQueueHead = cur->next;
            else prev->next = cur->next;
            if (cur == msgQueueTail) msgQueueTail = prev;
            return cur;
        }
        prev = cur;
        cur = cur->next;
    }
    return NULL;
}

int main() {
    srand((unsigned)time(NULL));
    unlink(SERVER_FIFO);
    mkfifo(SERVER_FIFO, 0666);
    int serverFd = open(SERVER_FIFO, O_RDWR);
    char buf[BUFFER_SIZE];
    int shutdownServer = 0;
    while (!shutdownServer) {
        if (read(serverFd, buf, BUFFER_SIZE) <= 0) continue;
        int clientNum, sc;
        char *tok = strtok(buf, ","); if(!tok) continue;
        clientNum = atoi(tok);
        tok = strtok(NULL, ","); if(!tok) continue;
        sc = atoi(tok);
        printf("Received request from %d: sc=%d\n", clientNum, sc);
        char reply[BUFFER_SIZE] = "";
        switch (sc) {
            case CONNECT: {
                tok = strtok(NULL, ",");
                add_client(clientNum, tok);
                snprintf(reply, BUFFER_SIZE, "Connected");
                send_reply(clientNum, reply);
                break;
            }
            case MQ_OPEN: {
                if (!globalMQId) globalMQId = rand()%10000+1;
                snprintf(reply, BUFFER_SIZE, "MQ_ID=%d", globalMQId);
                send_reply(clientNum, reply);
                break;
            }
            case MSG_SEND: {
                int mqId = atoi(strtok(NULL, ","));
                int mType = atoi(strtok(NULL, ","));
                int mLen  = atoi(strtok(NULL, ","));
                char *data = strtok(NULL, ""); if(!data) data = "";
                if (mqId != globalMQId) {
                    snprintf(reply, BUFFER_SIZE, "NACK: Invalid MQ id for send");
                    send_reply(clientNum, reply);
                } else {
                    enqueue_message(mType, mLen, data);
                    snprintf(reply, BUFFER_SIZE, "ACK: Msg stored");
                    send_reply(clientNum, reply);
                }
                break;
            }
            case MSG_RECEIVE: {
                int mqId = atoi(strtok(NULL, ","));
                int want  = atoi(strtok(NULL, ","));
                if (mqId != globalMQId) {
                    snprintf(reply, BUFFER_SIZE, "NACK: Invalid MQ id for receive");
                    send_reply(clientNum, reply);
                } else {
                    Message *m = dequeue_by_type(want);
                    if (!m) {
                        snprintf(reply, BUFFER_SIZE, "NACK: No message of type %d", want);
                        send_reply(clientNum, reply);
                    } else {
                        snprintf(reply, BUFFER_SIZE, "%s", m->data);
                        send_reply(clientNum, reply);
                        free(m);
                    }
                }
                break;
            }
            case P_REQUEST: {
                if (semCount) {
                    semCount = 0; semOwner = clientNum;
                    snprintf(reply, BUFFER_SIZE, "ACK: Semaphore locked");
                    send_reply(clientNum, reply);
                } else if (semOwner == clientNum) {
                    snprintf(reply, BUFFER_SIZE, "Error: Already own semaphore");
                    send_reply(clientNum, reply);
                } else {
                    if (waitCount < MAX_CLIENTS) waitQueue[waitCount++] = clientNum;
                }
                break;
            }
            case V_REQUEST: {
                if (semOwner != clientNum) {
                    snprintf(reply, BUFFER_SIZE, "NACK: Not owner");
                    send_reply(clientNum, reply);
                } else if (!waitCount) {
                    semCount = 1; semOwner = 0;
                    snprintf(reply, BUFFER_SIZE, "ACK: Semaphore unlocked");
                    send_reply(clientNum, reply);
                } else {
                    int next = waitQueue[0];
                    for (int i = 1; i < waitCount; i++) waitQueue[i-1] = waitQueue[i];
                    waitCount--;
                    semOwner = next;
                    snprintf(reply, BUFFER_SIZE, "ACK: Unlocked & passed");
                    send_reply(clientNum, reply);
                    snprintf(reply, BUFFER_SIZE, "ACK: Semaphore locked for you");
                    send_reply(next, reply);
                }
                break;
            }
            case QUIT: {
                snprintf(reply, BUFFER_SIZE, "Connection closed");
                send_reply(clientNum, reply);
                remove_client(clientNum);
                break;
            }
            case SHUTDOWN: {
                snprintf(reply, BUFFER_SIZE, "Server shutting down");
                send_reply(clientNum, reply);
                remove_client(clientNum);
                shutdownServer = 1;
                break;
            }
            default: {
                snprintf(reply, BUFFER_SIZE, "Unknown SC %d", sc);
                send_reply(clientNum, reply);
                break;
            }
        }
    }

    for (int i = 0; i < numClients; i++) close(clients[i].fifoFd);
    close(serverFd);
    unlink(SERVER_FIFO);
    while (msgQueueHead) { Message *t = msgQueueHead; msgQueueHead = t->next; free(t); }
    return 0;
}
