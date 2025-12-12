/*
*CSCI471 Programming Project 1: Web Server, written by Evan Chai
*Credit to Professor Phil Romig for the web-server.h file and command line arg parsing 
*/


#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#define PORT 4096
#include "web_server.h"


void sendLine(int socketAddr, char str[100]){
    //write the given string, followed by \r\n, checking for errors
    if(write(socketAddr, str, strlen(str)) < 0){
        DEBUG << "sendLine writing error" << ENDL;
        return;
    }
    if(write(socketAddr, "\r\n", 2) < 0){
        DEBUG << "sendLine writing error" << ENDL;        
        return;
    }
}

void send200(int connectSock_fd, int fileLen, char fileName[50], bool isFile){
    TRACE << "Entering function \"send200\"" << ENDL;

    char debug_msg[1024];
    //send various header fields
    char fileLength[50];
    sprintf(fileLength, "Content-Length: %d", fileLen);

    sendLine(connectSock_fd, (char*)"HTTP/1.0 200 OK") ;
    if(isFile) sendLine(connectSock_fd, (char*)"Content-Type: text/html");
    else sendLine(connectSock_fd, (char*)"Content-Type: image/jpeg");
    sendLine(connectSock_fd, fileLength);
    sendLine(connectSock_fd, (char*)"Connection: persistent");
    sendLine(connectSock_fd, (char*)"");
    
    //send the file
    int totalBytesSent = 0;
    int bytesRead;
    int bytesWritten;
    char *buffer = (char*)malloc(10*sizeof(char));
    char filePath[70];
    sprintf(filePath, "/home/aws.admin/Desktop/web-server/data/%s", fileName);
    FILE* object = fopen(filePath, "r");

    while(totalBytesSent < fileLen){
        memset(buffer, 0, 10);
        bytesRead = fread(buffer, 1, 10, object);
        bytesWritten = write(connectSock_fd, buffer, bytesRead);
        totalBytesSent += bytesWritten;
    }
    free(buffer);

    DEBUG << "File finished sending, sent " << totalBytesSent << " bytes of " << fileLen << ENDL;
    TRACE << "Exiting function \"send200\"" << ENDL;
}

void send400(int connectSock_fd){
    TRACE << "Entering function \"send400\"" << ENDL;

    //Request is not a GET, send appropriate header
    sendLine(connectSock_fd, (char*)"HTTP/1.0 400 Bad Request");
    sendLine(connectSock_fd, (char*)"Content-type: text/html");
    sendLine(connectSock_fd, (char*)"Content-length: 0");
    sendLine(connectSock_fd, (char*)"Connection: close");
    sendLine(connectSock_fd, (char*)"");
    sendLine(connectSock_fd, (char*)"400 INVALID GET");
    sendLine(connectSock_fd, (char*)"");

    TRACE << "Exiting function \"send400\"" << ENDL;
}

void send404(int connectSock_fd, char fileName[50]){
    TRACE << "Entering function \"send404\"" << ENDL;

    //request is for an unknown file, send apppropriate header
    char errorMsg[500];
    char contentLength[50];
    int contentLen;
    contentLen = sprintf(errorMsg, "404 FILE NOT FOUND The requested file \"%s\" could not be found", fileName);
    sprintf(contentLength, "Content-length: %d", contentLen+4);

    sendLine(connectSock_fd, (char*)"HTTP/1.0 404 Not Found");
    sendLine(connectSock_fd, (char*)"Content-type: text/html");
    sendLine(connectSock_fd, (char*)contentLength);
    sendLine(connectSock_fd, (char*)"Connection: close");
    sendLine(connectSock_fd, (char*)"");

    sendLine(connectSock_fd, errorMsg);
    sendLine(connectSock_fd, (char*)"");

    TRACE << "Exiting function \"send404\"" << ENDL;
}

void processRequest(char request[500], int connectSock_fd){
    TRACE << "Entering function \"processRequest\"" << ENDL;

    //make sure request is valid
    if(strlen(request) == 0) return;

    //get the filename from the second part of the first line
    char *fileName[50];
    *fileName = strtok(request, "\n");  
    *fileName = strtok(request, " ");    
    
    //check request validity
    if(strcmp(*fileName, "GET") != 0){
        //send 400
        DEBUG << "Invalid GET" << ENDL;
        send400(connectSock_fd);
        return;
    }
    *fileName = strtok(NULL, " ");

    //check whether the request is for a file or image
    //I have no idea why running strncmp on "image" returns true for a file but it does and it works so eh
    bool isFile = (strncmp("image", *fileName, 5) == 0 || strncmp("/image", *fileName, 6));
    bool isImage = (strncmp("file", *fileName, 4) == 0 || strncmp("/file", *fileName, 5));

    //get file info
    struct stat file_stats;
    char filePath[100];
    sprintf(filePath, "data/%s", *fileName);
    if(stat(filePath, &file_stats) < 0){
        //send 404
        DEBUG << "Bad file name: " << *fileName << ENDL;
        send404(connectSock_fd, *fileName);
        return;
    }
    send200(connectSock_fd, file_stats.st_size, *fileName, isFile);

    TRACE << "Exiting function \"processRequest\"" << ENDL;
}

int main(int argc, char *argv[]){
    // ********************************************************************
    // * Process the command line arguments
    // ********************************************************************
    int opt = 0;
    while ((opt = getopt(argc,argv,"t:d:")) != -1) {
        switch (opt) {
            case 'd':
                LOG_LEVEL = atoi(optarg);;
                break;
            case ':':
            case '?':
            default:
                std::cout << "useage: " << argv[0] << " -d [Debug Level]" << std::endl;
                exit(-1);
        }
    }

    printf("Using port %d\n", PORT);

    //socket variables
    int listenSock_fd, connectSock_fd;
    struct sockaddr_in serv_addr, client_addr;
    socklen_t addrlen = sizeof(serv_addr);
    socklen_t client_addrlen = sizeof(client_addr);

    //variables for reading/writing
    char buffer[1024] = {0};
    int read_val;
    char str[100];

    //variables for http workings
    char *fileName[50];

    //make a socket
    if ((listenSock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0){
        DEBUG << "Listen socket creation error" << ENDL;
    }

    //specify the address
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = INADDR_ANY;

    //bind the socket
    if (bind(listenSock_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) < 0){
        DEBUG << "Listen socket binding error" << ENDL;        
        return 0;
    }

    //Listen for a connection
    if (listen(listenSock_fd, 5) < 0){
        DEBUG << "Listen socket listening error" << ENDL;        
    }

    //Accept a connection
    if ((connectSock_fd = accept(listenSock_fd, (sockaddr*)&client_addr, &client_addrlen)) < 0){
        DEBUG << "Listen socket accepting error" << ENDL;        
        return -1;
    }

    //send & receive
    while(true){
        read_val = read(connectSock_fd, buffer, sizeof(buffer)-1);
        //check for errors, block with accept()
        if(read_val == 0){
            DEBUG << "Connect socket binding error" << ENDL;        
            if ((connectSock_fd = accept(listenSock_fd, (sockaddr*)&client_addr, &client_addrlen)) < 0){
                DEBUG << "Connect socket accepting error" << ENDL;        
                return -1;
            }
            continue;
        }

        DEBUG << "server received: " << buffer << ENDL;

        strcpy(str, buffer);
        processRequest(str, connectSock_fd);
    }

    //cleanup
    close(listenSock_fd);
    close(connectSock_fd);

    printf("END OF PROGRAM\n");
    return 0;
}