#include "PeerNode.hh"

PeerNode::PeerNode(Config* conf)
{
    _conf = conf;
}

void PeerNode::deploy_block(Task task)
{
    vector<string> blk_name_vec = task.get_block_vector();
    string cmd;
    string path = _conf->_localDataPath;
    int block_size = _conf->_block_size;

    cmd = "mkdir " + path;
    system((char*)cmd.c_str());

    for (int i=0; i<blk_name_vec.size(); i++)
    {
        string blk_name = blk_name_vec[i];
        cmd = "dd if=/dev/urandom of=" + path+"/"+blk_name + " bs=1M count=" + to_string(block_size);
        system((char*)cmd.c_str());
    }

    string coor_ip = _conf->_coordinatorIP;
    char* ack = "ack";
    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)coor_ip.c_str(), ACK_PORT))))
        sleep(0.001);
    conn.write_n(ack, 3);
    conn.close();
}

int PeerNode::get_local_rack_id()  // get rack id for only only only proxy node !!!
{
    for (int i=0; i<_conf->_rack_num; i++)
        if (_conf->_localIP == _conf->_proxyIPs[i])
            return i;
}

string PeerNode::get_local_rack_ip() // get local rack ip for only only only helper node !!!
{
    int rackID, i;
    int node_num_per_rack = _conf->_peer_node_num / _conf->_rack_num;
    for(i=0; i<_conf->_peer_node_num; i++)
        if (_conf->_localIP == _conf->_peerNodeIPs[i])
            break;
    rackID = i / node_num_per_rack;
    return _conf->_proxyIPs[rackID];
}

int PeerNode::get_blk_local(vector<string> blk_vec, string blk_name)
{
	for(int i=0; i<blk_vec.size(); i++)
		if (blk_vec[i] == blk_name)
			return i;
}

void PeerNode::proxy_recv_data(Task task)
{
    int node_num_per_rack = _conf->_peer_node_num / _conf->_rack_num;
    vector<string> blk_name_vec = task.get_block_vector();
    vector<string> blk_coff_vec = task.get_coeff_vector();
    int recv_blk_num[node_num_per_rack];
    Task t[node_num_per_rack];
    string rs_block[node_num_per_rack];  // 每个节点应该发送的块名称
    string rs_coff[node_num_per_rack];  // 每个发送的块对应的解码系数
    string blk_name, coff, filename, cmd;
    int node, loc;
    int local_rack_id = get_local_rack_id();

    for (int i=0; i<node_num_per_rack; i++)
        recv_blk_num[i] = 0;
    
    for (int i=0; i<blk_name_vec.size(); i++)
    {
        blk_name = blk_name_vec[i];
        coff = blk_coff_vec[i];
        node = atoi((blk_name.substr(blk_name.find('_')+1)).c_str());
        recv_blk_num[node - local_rack_id * node_num_per_rack] ++;
        rs_block[node - local_rack_id * node_num_per_rack] += (blk_name + "-");
        rs_coff[node - local_rack_id * node_num_per_rack] += (coff + "-");
    }

    // init node command
    for (int i=0; i<node_num_per_rack; i++)
    {
        if (recv_blk_num[i])
        {
            t[i].role = 3; // node send data to proxy
            strcpy(t[i].rs_block, (rs_block[i] + '\0').c_str());
            strcpy(t[i].coefficient, (rs_coff[i] + '\0').c_str());
        }
    }

    
    cout << "rs_block:" << endl;
    for (int i=0; i<node_num_per_rack; i++)
        cout << rs_block[i] << endl;

    cout << "rs_coff:" << endl;
    for (int i=0; i<node_num_per_rack; i++)
        cout << rs_coff[i] << endl;

    // send command for each node in the local rack
    int recv_num = 0;
    for (int i=0; i<node_num_per_rack; i++)
    {
        if (recv_blk_num[i])
        {
            string dest_ip = _conf->_peerNodeIPs[local_rack_id * node_num_per_rack + i];
            cout << "send task to " << dest_ip << endl;
            sockpp::tcp_connector conn;
            while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)dest_ip.c_str(), TASK_PORT))))
                sleep(0.001);
            conn.write_n(&(t[i]), sizeof(t[i]));
            conn.close();
            recv_num ++;
        }
    }

    cout << "recv data from node" << endl;

    int i=0;
    int j;
    size_t blocksize = _conf->_block_size * 1024 * 1024;
    thread recv_thrds[recv_num];
    size_t* buffer_size = (size_t*)malloc(sizeof(size_t) * recv_num);
    char** buffer = (char**)malloc(sizeof(char*) * recv_num);

    cout << "recv_num = " << recv_num << endl;

    map<string, int> ip_to_buffer_i;
    
    while (i<recv_num)
    {
        cout << "proxy recv thread " << i << endl;
        sockpp::tcp_acceptor acc(DATA_PORT);
        if (!acc)
            perror("tcp_acceptor fails");
        sockpp::inet_address peer;
        sockpp::tcp_socket sock = acc.accept(&peer);
        if (!sock) 
        {
            std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
            exit(-1);
        } 
        
        string send_ip = get_ip_from_inet_address(peer);
        ip_to_buffer_i[send_ip] = i;
        cout << "Received a connection request from " << send_ip << endl;
        for (j=0; j<node_num_per_rack; j++)
            if (send_ip == _conf->_peerNodeIPs[local_rack_id * node_num_per_rack + j])
                break;
        buffer_size[i] = recv_blk_num[j] * blocksize;

        buffer[i] = (char*)malloc(sizeof(char) * buffer_size[i]);
        recv_thrds[i] = thread(&sockpp::tcp_socket::read_n, move(sock), buffer[i], buffer_size[i]);
        acc.close();
        i++;
    }

    for (int i=0; i<recv_num; i++)
        recv_thrds[i].join();
    
    map<int, vector<string> > stripe_id_mapto_blk;  // 将属于同一个条带的块的名称，放在同一个vector中
	set<int> stripe_id_set;
    int stripe_id;
    for(i=0; i<blk_name_vec.size(); i++)
    {
        blk_name = blk_name_vec[i];
        stripe_id = stoi(blk_name.substr(0, blk_name.find('_')));
		stripe_id_mapto_blk[stripe_id].push_back(blk_name);
		stripe_id_set.insert(stripe_id);
    }

    cout << "stripe_id_mapto_blk:" << endl;
    set<int>::iterator it;
	for (it = stripe_id_set.begin(); it != stripe_id_set.end(); it++)
	{
		stripe_id = *it;
		for (i=0; i<stripe_id_mapto_blk[stripe_id].size(); i++)
			cout << stripe_id_mapto_blk[stripe_id][i] << "  ";
		cout << endl;
	}

    cmd = "mkdir " + _conf->_localDataPath;
    system((char*)cmd.c_str());
    
    for (it = stripe_id_set.begin(); it != stripe_id_set.end(); it++)  // 对同一个条带中的块进行聚合编码成一个块
	{
		stripe_id = *it;
        cout << "aggre stripe " << stripe_id << " and has " << stripe_id_mapto_blk[stripe_id].size() << " block" << endl;
        char** stripe_buffer = (char**)malloc(sizeof(char*) * stripe_id_mapto_blk[stripe_id].size());
        char** aggre_buffer = (char**)malloc(sizeof(char*) * 1);
        for (i=0; i<stripe_id_mapto_blk[stripe_id].size(); i++)
            stripe_buffer[i] = (char*)malloc(sizeof(char) * blocksize);
        aggre_buffer[0] = (char*)malloc(sizeof(char) * blocksize);
        int* aggre_coeff = (int*)malloc(sizeof(int) * stripe_id_mapto_blk[stripe_id].size());
		for (i=0; i<stripe_id_mapto_blk[stripe_id].size(); i++)
		{
			blk_name = stripe_id_mapto_blk[stripe_id][i];
			node = atoi((blk_name.substr(blk_name.find("_")+1)).c_str());
			loc = get_blk_local(t[node - local_rack_id * node_num_per_rack].get_block_vector(), blk_name);
            int buffer_i = ip_to_buffer_i[_conf->_peerNodeIPs[node]];
            memcpy(stripe_buffer[i], buffer[buffer_i] + loc * blocksize, blocksize);
            aggre_coeff[i] = 1;
            cout << blk_name << " node: " << node << " loc: " << loc << " buffer_i: " << buffer_i << endl;
		}
        jerasure_matrix_encode(stripe_id_mapto_blk[stripe_id].size(), 1, 8, aggre_coeff, stripe_buffer, aggre_buffer, blocksize);
        filename = _conf->_localDataPath + "/r" + to_string(stripe_id);  // 命名为 r + stripe_id
        saveData(aggre_buffer[0], filename, blocksize);

        for (i=0; i<stripe_id_mapto_blk[stripe_id].size(); i++)
            free(stripe_buffer[i]);
        free(stripe_buffer);
        free(aggre_buffer[0]);
        free(aggre_buffer);
        free(aggre_coeff);
	}


    for (int i=0; i<recv_num; i++)
        free(buffer[i]);
    free(buffer_size);
    free(buffer); 


    string coor_ip = _conf->_coordinatorIP;
    char* ack = "ack";
    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)coor_ip.c_str(), ACK_PORT))))
        sleep(0.001);
    conn.write_n(ack, 3);
    conn.close();

    cout << "proxy recv data from node complete!" << endl;
    
}

// node send data to proxy
void PeerNode::node_send_data(Task task)
{
    vector<string> blk_name_vec = task.get_block_vector();
    vector<string> blk_coff_vec = task.get_coeff_vector();
    int send_num = blk_name_vec.size();
    size_t blocksize = _conf->_block_size * 1024 * 1024;
    char* origin_buffer = (char*)malloc(sizeof(char) * send_num * blocksize);
    char* encode_buffer = (char*)malloc(sizeof(char) * send_num * blocksize);
    
    string path = _conf->_localDataPath;
    string filename;

    assert(blk_name_vec.size() == blk_coff_vec.size());

    for (int i=0; i<send_num; i++)
    {
        filename = path + "/" + blk_name_vec[i];
        readData(origin_buffer + i * blocksize, filename, blocksize);
        cout << blk_name_vec[i] << " read success!" << endl;
        galois_w08_region_multiply(origin_buffer + i * blocksize, atoi(blk_coff_vec[i].c_str()), blocksize, encode_buffer + i * blocksize, 0);
    }


    string proxy_ip = get_local_rack_ip();
    cout << "send data to proxy " << proxy_ip << endl; 
    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)proxy_ip.c_str(), DATA_PORT))))
    {
        cout << "connect ..." << proxy_ip << endl;
        sleep(0.01);
    }
    cout << "have been connect proxy " << endl; 
    conn.write_n(encode_buffer, send_num * blocksize);
    conn.close();

    free(origin_buffer);
    free(encode_buffer);
}

void PeerNode::send_recv_for_proxy(Task task)
{
    vector<string> rs_block = task.get_block_vector();
    size_t blocksize = _conf->_block_size * 1024 * 1024;
    char* buffer = (char*)malloc(sizeof(char) * rs_block.size() * blocksize);
    int i;
    string blk_name, filename, ip;

    if (_conf->_localIP == _conf->_proxyIPs[task.source])  // 针对本机代理为发送数据到别的代理
    {
        for (i=0; i<rs_block.size(); i++)
        {
            blk_name = rs_block[i];
            filename = _conf->_localDataPath + "/" + blk_name;
            readData(buffer + i * blocksize, filename, blocksize);
            cout << "read " << blk_name << " success" << endl;
        }

        ip = _conf->_proxyIPs[task.target];
        sockpp::tcp_connector conn;
        while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), DATA_PORT))))
        {
            //cout << "connect ..." << ip << endl;
            sleep(0.01);
        }
        conn.write_n(buffer, rs_block.size() * blocksize);
        conn.close();
        cout << "send data to " << ip << endl; 
    }
    else if (_conf->_localIP == _conf->_proxyIPs[task.target]) // 针对本机代理为接收数据从别的代理
    {
        sockpp::tcp_acceptor acc(DATA_PORT);
        if (!acc)
            perror("tcp_acceptor fails");
        sockpp::inet_address peer;
        sockpp::tcp_socket sock = acc.accept(&peer);
        if (!sock) 
        {
            std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
            exit(-1);
        } 
        cout << "Received a connection request from " << get_ip_from_inet_address(peer) << endl;
        sock.read_n(buffer, rs_block.size() * blocksize);
        sock.close();
        acc.close();
        cout << "recv data from " << get_ip_from_inet_address(peer) << endl; 

        string cmd = "mkdir " + _conf->_localDataPath;
        system((char*)cmd.c_str());

        for (i=0; i<rs_block.size(); i++)
        {
            blk_name = rs_block[i];
            filename = _conf->_localDataPath + "/" + blk_name;
            int fd = open((char*)filename.c_str(), O_RDONLY);
            if (fd < 0)  // 表明该 proxy 中没有对应的块文件
            {
                cout << "save " << blk_name << endl;
                saveData(buffer + i * blocksize, filename, blocksize);
            }
            else
            {
                cout << "aggre and save " << blk_name << endl;
                close(fd);
                char** data_buffer = (char**)malloc(sizeof(char*) * 2);
                data_buffer[0] = (char*)malloc(sizeof(char) * blocksize);
                data_buffer[1] = (char*)malloc(sizeof(char) * blocksize);
                char** aggre_buffer = (char**)malloc(sizeof(char*) * 1);
                aggre_buffer[0] = (char*)malloc(sizeof(char) * blocksize);
                int coff[2] = {1, 1};
                memcpy(data_buffer[0], buffer + i * blocksize, blocksize);
                readData(data_buffer[1], filename, blocksize);
                jerasure_matrix_encode(2, 1, 8, coff, data_buffer, aggre_buffer, blocksize);
                saveData(aggre_buffer[0], filename, blocksize);

                free(data_buffer[0]);
                free(data_buffer[1]);
                free(data_buffer);
                free(aggre_buffer[0]);
                free(aggre_buffer);
            }
        }

        cout << "send finish message to coor" << endl;
        ip = _conf->_coordinatorIP;
        sockpp::tcp_connector conn;
        while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
            sleep(0.01);
            //perror("connect fails");
        conn.write_n(&task, sizeof(task));
        conn.close();

    }

    free(buffer);
}

void PeerNode::proxy_send_blk_to_node()
{
    int stripe_num = _conf->_stripe_num;
    int ecK = _conf->_ecK;
    int* solution = (int*)malloc(sizeof(int)* stripe_num * (ecK+1)); 
    int local_rack_id = get_local_rack_id();
    int node_num_per_rack = _conf->_peer_node_num / _conf->_rack_num;
    int i, requestor_node, requestor_rack;
    string filename, ip, blk_name;
    Task task;
    size_t blocksize = _conf->_block_size * 1024 * 1024;
    char* buffer = (char*)malloc(sizeof(char) * blocksize);
    
    ifstream readsolu("metadata/solution");
    for(int i=0; i<stripe_num; i++)
    	for(int j=0; j<ecK+1; j++)
    		readsolu >> solution[i*(ecK+1)+j];
    readsolu.close();

    for (i=0; i<stripe_num; i++)
    {
        requestor_node = solution[i*(ecK+1)+ecK];
        requestor_rack = requestor_node / node_num_per_rack;
        if (requestor_rack != local_rack_id)
            continue;
        blk_name = "r" + to_string(i);
        task.role = 8;
        strcpy(task.rs_block, (blk_name + '\0').c_str());
        
        ip = _conf->_peerNodeIPs[requestor_node];
        sockpp::tcp_connector conn;
        while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
        {    
            sleep(0.1);
            cout << "connect " << ip << endl;
        }
        conn.write_n(&task, sizeof(task));
        conn.close();

        filename = _conf->_localDataPath + "/" + blk_name;
        readData(buffer, filename, blocksize);

        while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), DATA_PORT))))
        {    
            sleep(0.1);
            cout << "connect " << ip << endl;
        }
        conn.write_n(buffer, blocksize);
        conn.close();

        cout << blk_name << " has send to node " << requestor_node << endl; 
        sleep(0.1);
    }

    string coor_ip = _conf->_coordinatorIP;
    char* ack = "ack";
    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)coor_ip.c_str(), ACK_PORT))))
        sleep(0.001);
    conn.write_n(ack, 3);
    conn.close();

    free(buffer);
}

void PeerNode::recv_requestor(Task task)
{
    string cmd = "mkdir " + _conf->_localDataPath;
    system((char*)cmd.c_str());

    string blk_name = task.rs_block;
    string filename = _conf->_localDataPath + "/" + blk_name;
    size_t blocksize = _conf->_block_size * 1024 * 1024;
    char* buffer = (char*)malloc(sizeof(char) * blocksize);

    sockpp::tcp_acceptor acc(DATA_PORT);
    if (!acc)
        perror("tcp_acceptor fails");
    sockpp::inet_address peer;
    sockpp::tcp_socket sock = acc.accept(&peer);
    if (!sock) 
    {
        std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
        exit(-1);
    } 
    cout << "Received a connection request from " << get_ip_from_inet_address(peer) << endl;
    sock.read_n(buffer, blocksize);
    sock.close();
    acc.close();

    saveData(buffer, filename, blocksize);

    free(buffer);

    cout << blk_name << " has save" << endl;    
}

void PeerNode::remove_local_data()
{
    string cmd = "rm -r " + _conf->_localDataPath;
    system((char*)cmd.c_str());
}

void PeerNode::test(Task task)
{
    int node_num_per_rack = _conf->_peer_node_num / _conf->_rack_num;
    vector<string> blk_name_vec = task.get_block_vector();
    vector<string> blk_coff_vec = task.get_coeff_vector();
    int recv_blk_num[node_num_per_rack];
    Task t[node_num_per_rack];
    string rs_block[node_num_per_rack];  // 每个节点应该发送的块名称
    string rs_coff[node_num_per_rack];  // 每个发送的块对应的解码系数
    string blk_name, coff;
    int node;
    int local_rack_id = get_local_rack_id();

    for (int i=0; i<node_num_per_rack; i++)
        recv_blk_num[i] = 0;
    
    for (int i=0; i<blk_name_vec.size(); i++)
    {
        blk_name = blk_name_vec[i];
        coff = blk_coff_vec[i];
        node = atoi((blk_name.substr(blk_name.find('_')+1)).c_str());
        recv_blk_num[node - local_rack_id * node_num_per_rack] ++;
        rs_block[node - local_rack_id * node_num_per_rack] += (blk_name + "-");
        rs_coff[node - local_rack_id * node_num_per_rack] += (coff + "-");
    }

    // init node command
    for (int i=0; i<node_num_per_rack; i++)
    {
        cout << "recv_blk_num[i] = " << recv_blk_num[i] << endl;
        if (recv_blk_num[i])
        {
            t[i].role = 3; // node send data to proxy
            strcpy(t[i].rs_block, (rs_block[i] + '\0').c_str());
            strcpy(t[i].coefficient, (rs_coff[i] + '\0').c_str());
        }
    }

    
    cout << "rs_block:" << endl;
    for (int i=0; i<node_num_per_rack; i++)
        cout << rs_block[i] << endl;

    cout << "rs_coff:" << endl;
    for (int i=0; i<node_num_per_rack; i++)
        cout << rs_coff[i] << endl;

    // send command for each node in the local rack
    int recv_num = 0;
    for (int i=0; i<node_num_per_rack; i++)
    {
        if (recv_blk_num[i])
        {
            string dest_ip = _conf->_peerNodeIPs[local_rack_id * node_num_per_rack + i];
            cout << "send task to " << dest_ip << endl;
            sockpp::tcp_connector conn;
            while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)dest_ip.c_str(), TASK_PORT))))
                sleep(0.001);
            conn.write_n(&(t[i]), sizeof(t[i]));
            recv_num ++;
            conn.close();
        }
    }

    cout << "recv data from node" << endl;

    int i=0;
    int j;
    size_t blocksize = _conf->_block_size * 1024 * 1024;
    thread recv_thrds[recv_num];
    size_t* buffer_size = (size_t*)malloc(sizeof(size_t) * recv_num);
    char** buffer = (char**)malloc(sizeof(char*) * recv_num);

    cout << "recv_num = " << recv_num << endl;
    
    sockpp::tcp_acceptor acc(DATA_PORT);
    if (!acc)
        perror("tcp_acceptor fails");
    sockpp::inet_address peer;
    cout << "waiting for connecting!"<< endl;
    sockpp::tcp_socket sock = acc.accept(&peer);
    cout << "have been connected!"<< endl;
    if (!sock) 
    {
        std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
        exit(-1);
    } 
    
    string send_ip = get_ip_from_inet_address(peer);
    cout << "Received a connection request from " << send_ip << endl;
    buffer_size[0] = blocksize;

    buffer[0] = (char*)malloc(sizeof(char) * buffer_size[i]);
    sock.read_n(buffer[0], buffer_size[0]);

    acc.close();
    sock.close();
    
    
    for (int i=0; i<recv_num; i++)
    {
        saveData(buffer[i], to_string(i), buffer_size[i]);
        free(buffer[i]);
    }
    free(buffer_size);
    free(buffer); 

    string coor_ip = _conf->_coordinatorIP;
    char* ack = "ack";
    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)coor_ip.c_str(), ACK_PORT))))
        sleep(0.001);
    conn.write_n(ack, 3);

    conn.close();

    cout << "proxy recv data from node complete!" << endl;
}

