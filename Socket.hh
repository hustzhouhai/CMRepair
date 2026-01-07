#ifndef _SOCKET_HH
#define _SOCKET_HH

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <string.h>

#include <string>
#include <iostream>
#include <thread>

#define DATA_CHUNK 0
#define META_CHUNK 1
#define ACK_INFO   2
#define TASK_INFO 3

#define ACK_PORT  23453
#define TASK_PORT  24672
#define DATA_PORT 42146

#define DATA_PACKET_SIZE  1024*1024  //1M

using namespace std;

class Socket{

  public:
    Socket(void);
    int initClient(int);
    int initServer(int);
    string recvCmd();
    void sendCmd(char* cmd, int cmd_len, char* des_ip);
    void sendData(char* sent_data, size_t data_size, char* des_ip, int des_port);
    void recvData(char* recv_data, size_t data_size);
};

#endif
