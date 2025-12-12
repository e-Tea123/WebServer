#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 4096

int main(){

    //TEST
    printf("HELLO FROM CLIENT\n");
    fflush(stdout);
    //TEST

    int client_fd;
    struct sockaddr_in serv_addr;
    socklen_t addrlen = sizeof(serv_addr);
    char buffer[1024] = {0};
    const char* hello = "hello from client\0";
    int read_val;
    char str[100];

    //make a socket
    if ((client_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0){
        perror("SOCKET CREATION ERROR\n");
        return 0;
    }

    //assign address fields
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    //connect
    if(connect(client_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) < 0){
        perror("CONNECTION ERROR\n");
        return 0;
    }

    //send & receive
    while(true){
        fgets(str, sizeof(str), stdin);
        write(client_fd, str, strlen(str));

        read_val = read(client_fd, buffer, sizeof(buffer)-1);
        buffer[read_val] = '\0';
        printf("client recieved: %s\n", buffer);
        fflush(stdout);
    }

    //cleanup
    close(client_fd);

    printf("END OF PROGRAM\n");
    return 0;
}