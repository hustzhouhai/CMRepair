#ifndef _PEERNODE_HH_
#define _PEERNODE_HH_

#include <iostream>
#include <map>
#include <thread>
#include <queue>
#include <vector>
#include <set>
#include <fstream>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <assert.h>
#include <fcntl.h>
#include <dirent.h>
#include <net/if.h>
#include <netinet/in.h>
#include <net/if_arp.h>

#include "Socket.hh"
#include "Config.hh"
#include "task.hh"
#include "Tool.hh"

#include "sockpp/tcp_acceptor.h"
#include "sockpp/tcp_connector.h"

extern "C"{
#include "Jerasure/jerasure.h"
#include "Jerasure/galois.h"
#include "Jerasure/reed_sol.h"
#include "Jerasure/cauchy.h"
}

#define DEBUG_PEERNODE true
#define PARTIAL_REPAIR 0 
#define FULL_REPAIR    1

using namespace std;

class PeerNode
{
  protected:
    Config* _conf;

  public:
    PeerNode(Config* conf); 
    void deploy_block(Task task);
    void proxy_recv_data(Task task);
    int get_local_rack_id();
    string get_local_rack_ip();
    int get_blk_local(vector<string> blk_vec, string blk_name);
    void node_send_data(Task task);
    void remove_local_data();
    void send_recv_for_proxy(Task task);
    void proxy_send_blk_to_node();
    void recv_requestor(Task task);
    void test(Task task);
};
#endif
