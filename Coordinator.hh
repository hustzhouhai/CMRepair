#ifndef _COORDINATOR_HH_
#define _COORDINATOR_HH_

#include <algorithm>
#include <fstream>
#include <iostream> 
#include <map>
#include <set>
#include <thread>
#include <unordered_map>
#include <sstream>
#include <string>

#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <math.h>

#include "Config.hh"
#include "Socket.hh"
#include "Tool.hh"
#include "task.hh"

#include "sockpp/tcp_acceptor.h"
#include "sockpp/tcp_connector.h"

extern "C"{
#include "Jerasure/jerasure.h"
#include "Jerasure/galois.h"
#include "Jerasure/reed_sol.h"
#include "Jerasure/cauchy.h"
}

#define DEBUG_COORD 0
#define PEER_NODE_CMD 1
#define PROXY_NODE_CMD 2
#define UPPER_INFI 9999
#define print(value) std::cout << value.c_str() << " = " << value << std::endl

using namespace std;

class Coordinator
{
  protected:
    Config* _conf; 
    int* _placement;
    int* _solution;
    int* _fail_block;
    void init();

  public:
    Coordinator(Config* conf);
    void deploy_cluster();
    void recvACK(int ack_num);
    void proxy_recv_data();
    int get_logical_block_id(int stripe_id, int helper);
    int* getDecodeCoeff(int* remain_chunks, int* complete_enc_mat, int repair_chunk_id);
    void schedule_cross_link();
    void migrate_requestor();
    void freeGlobal();
    void clear();
};

#endif
