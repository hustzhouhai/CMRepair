#ifndef _CONFIG_HH_
#define _CONFIG_HH_

#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <string.h>
#include <queue>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/fcntl.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "Util/tinyxml2.h"

#define ROLE_LEN 2
#define ACK_LEN 3

#define BLK_NAME_LEN 24
#define STRIPE_NAME_LEN 4 
#define NEXT_IP_LEN 10
#define COEFF_LEN 3

#define RECV_UNIT_CMD_LEN BLK_NAME_LEN+STRIPE_NAME_LEN

using namespace tinyxml2; 
using namespace std;

class Config
{
  public: 
    
    // variables
    int _ecK; 
    int _ecN;
    int _peer_node_num;
    int _rack_num;
    int _stripe_num;
    int _block_size;  //in MB

    std::vector<string> _peerNodeIPs;
    std::vector<string> _proxyIPs;
	  std::string _localDataPath;
    string _coordinatorIP;
    string _localIP;

    // functions
    Config(std::string confFile);
    void display();
};

#endif
