#include <stdio.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <string>
#include <string.h>
#include <sys/stat.h>
#include <iostream>
#include <thread>
#include <sstream>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <assert.h>
#include <fcntl.h>
#include <dirent.h>
#include <net/if.h>
#include <netinet/in.h>
#include <net/if_arp.h>

#include "sockpp/tcp_acceptor.h"
#include "sockpp/tcp_connector.h"

using namespace std;

void readData(char* buff, string path, size_t file_size);

void saveData(char* buff, string path, size_t file_size);

void display(int col, int row, int* array);

string get_ip_from_inet_address(sockpp::inet_address peer);