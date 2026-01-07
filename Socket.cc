#include "Socket.hh"

Socket::Socket(void){
}

// for sending data 
int Socket::initClient(int client_port)
{

    // set client_addr infor
    struct sockaddr_in client_addr;
    bzero(&client_addr, sizeof(client_addr));
    client_addr.sin_family = AF_INET;
    client_addr.sin_addr.s_addr = htons(INADDR_ANY);
    client_addr.sin_port = htons(client_port);

    // create client socket
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    int on=1;
    if(client_socket < 0)
        perror("Create Client Socket Fails!");

    setsockopt(client_socket, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    return client_socket;
}

// init the socket information of a server 
int Socket::initServer(int port_num)
{
    
    int server_socket;
    int opt = 1;
    int ret;

    struct sockaddr_in server_addr;
    bzero(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htons(INADDR_ANY);
    server_addr.sin_port = htons(port_num);

    server_socket = socket(PF_INET, SOCK_STREAM, 0);
    if(server_socket < 0)
        perror("Create server socket fails!");

    ret = setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    if(ret!=0)
        perror("setsockopt error!");

    if(bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)))
        perror("Server bind port fails");

    return server_socket;
}

// receive command 
string Socket::recvCmd()
{
    char recv_cmd[10];
	memset(recv_cmd,0,sizeof(recv_cmd));
	int max_conn = 10;
    int connfd;
    // init the server socket info
    int server_socket = initServer(CMD_PORT);
    struct sockaddr_in sender_addr;
    socklen_t length = sizeof(sender_addr);

    if(listen(server_socket, max_conn) == -1)
        perror("listen fails");

    connfd = accept(server_socket, (struct sockaddr*)&sender_addr, &length);
    cout  << "--recv_connection_from " << inet_ntoa(sender_addr.sin_addr) << endl;
	read(connfd, recv_cmd, 10);
	string str = recv_cmd;
	
	close(connfd);
    close(server_socket);
	return str;
}

//send command
void Socket::sendCmd(char* cmd, int cmd_len, char* des_ip)
{
    int client_socket = initClient(0);
    // set server_addr info
    struct sockaddr_in server_addr;
    bzero(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(CMD_PORT);
    if(inet_aton(des_ip, &server_addr.sin_addr) == 0)
        perror("inet_aton fails");

    while(connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0);
	
    send(client_socket, cmd, cmd_len, 0);
    cout << "finish send command" << endl;
	close(client_socket);
}


// send data 
void Socket::sendData(char* sent_data, size_t data_size, char* des_ip, int des_port)
{

    int client_socket = initClient(0);
    int ret;

    // set server_addr info
    struct sockaddr_in server_addr;
    bzero(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(des_port);
    if(inet_aton(des_ip, &server_addr.sin_addr) == 0)
        perror("inet_aton fails");

    while(connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0);

    size_t sent_len = 0;
    while(sent_len < data_size)
    {
        ret = write(client_socket, sent_data + sent_len, data_size-sent_len);
        sent_len += ret;
    }
    ret=close(client_socket);
    if(ret == -1)
    {
        cout << "ERR: close client_socket" << endl;
        exit(1);
    }
    cout << "finish send data" << endl;
}


void Socket::recvData(char* recv_data, size_t data_size)
{
	int max_conn = 10;
    int connfd;
    // init the server socket info
    int server_socket = initServer(DATA_PORT);
    struct sockaddr_in sender_addr;
    socklen_t length = sizeof(sender_addr);

    if(listen(server_socket, max_conn) == -1)
        perror("listen fails");

    connfd = accept(server_socket, (struct sockaddr*)&sender_addr, &length);
    cout  << "--recv_connection_from " << inet_ntoa(sender_addr.sin_addr) << endl;

	size_t recv_len=0;
    while(recv_len < data_size)
    {
        recv_len += read(connfd, recv_data + recv_len, data_size);       
    }
	close(server_socket);

}