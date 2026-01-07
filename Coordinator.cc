#include "Coordinator.hh"

Coordinator::Coordinator(Config* conf)
{
    _conf = conf;
    init();
}

void Coordinator::init()
{
    int stripe_num = _conf->_stripe_num;
    int ecN = _conf->_ecN;
    int ecK = _conf->_ecK;
    // read the placement
    _placement = (int*)malloc(sizeof(int)* stripe_num * ecN); 
    
    ifstream readplacement("metadata/placement");
    for(int i=0; i<stripe_num; i++)
    	for(int j=0; j<ecN; j++)
    		readplacement >> _placement[i*ecN+j];
    readplacement.close();
    
    printf("_placement:\n");
    for(int i=0; i<stripe_num; i++)
    {
        for(int j=0; j<ecN; j++)
            printf("%d ", _placement[i*ecN+j]);
        printf("\n");          
    }
    printf("\n");

    // read the repair solution  (k helper nodes + one requestor node)
    _solution = (int*)malloc(sizeof(int)* stripe_num * (ecK+1)); 
    
    ifstream readsolu("metadata/solution");
    for(int i=0; i<stripe_num; i++)
    	for(int j=0; j<ecK+1; j++)
    		readsolu >> _solution[i*(ecK+1)+j];
    readsolu.close();
    
    printf("_solution:\n");
    for(int i=0; i<stripe_num; i++)
    {
        for(int j=0; j<ecK+1; j++)
            printf("%d ", _solution[i*(ecK+1)+j]);
        printf("\n");          
    }
    printf("\n");

    // read the fail block
    _fail_block = (int*)malloc(sizeof(int)* stripe_num); 
    
    ifstream readfail("metadata/fail_block");
    for(int i=0; i<stripe_num; i++)
    	readfail >> _fail_block[i];
    readfail.close();
    
    printf("_fail_block:\n");
    for(int i=0; i<stripe_num; i++)
        printf("%d\n", _fail_block[i]);         
    printf("\n");
}

void Coordinator::recvACK(int ack_num)
{
    cout << "---> Enter recvACK" << endl;
    /*
    // 方法一
    int i=0;
    char ack[3];
    while (i<ack_num)
    {
        sockpp::tcp_acceptor acc(ACK_PORT);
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
        sock.read_n(ack, 3);  // get ack
        sock.close();
        acc.close();
        i++;
    }
    
    // 方法二
    int i=0;
    char ack[3*ack_num];
    thread recv_thrds[ack_num];
    while (i<ack_num)
    {
        sockpp::tcp_acceptor acc(ACK_PORT);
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
        cout << "Received a connection request from " << send_ip << endl;
        recv_thrds[i] = thread(&sockpp::tcp_socket::read_n, move(sock), ack+i*3, 3);
        acc.close();
        i++;
    }

    for (i=0; i<ack_num; i++)
        recv_thrds[i].join();
    */
    // 方法三
    int i=0;
    char ack[3*ack_num];
    thread recv_thrds[ack_num];

    sockpp::tcp_acceptor acc(ACK_PORT);
    if (!acc)
        perror("tcp_acceptor fails");
    sockpp::inet_address peer;
    sockpp::tcp_socket sock[ack_num];

    while (i<ack_num)
    {
        sock[i] = acc.accept(&peer);
        if (!sock) 
        {
            std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
            exit(-1);
        } 
        
        string send_ip = get_ip_from_inet_address(peer);
        cout << "Received a connection request from " << send_ip << endl;
        recv_thrds[i] = thread(&sockpp::tcp_socket::read_n, move(sock[i]), ack+i*3, 3);
        i++;
    }

    for (i=0; i<ack_num; i++)
        recv_thrds[i].join();

    for(i=0; i<ack_num; i++)
        sock[i].close();
    acc.close();

    cout << ack_num << " ack cmds have been recived!" << endl;
}

void Coordinator::deploy_cluster()
{
    cout << "---> Enter deploy_cluster" << endl;
    int node_num = _conf->_peer_node_num;
    int stripe_num = _conf->_stripe_num;
    int ecN = _conf->_ecN;
    int ack_num = 0;
    Task task[node_num];
    int blk_num_per_node[node_num];

    memset(blk_num_per_node, 0, sizeof(int) * node_num);

    
    string deploy_blk[node_num];
    for(int i=0; i<stripe_num; i++)
    {
        for(int j=0; j<ecN; j++)
        {
            int node = _placement[i*ecN+j];
            string blk_name = to_string(i) + "_" + to_string(node) + "-";
            deploy_blk[node] += blk_name;
            blk_num_per_node[node] ++;
        }           
    }

    // construct the initial task
    for (int i=0; i<node_num; i++)
    {
        if (blk_num_per_node[i])
        {
            task[i].role = 1;
            strcpy(task[i].rs_block, (deploy_blk[i] + '\0').c_str());
            //task[i].show_task();
        }
    }

    // send the deploy task to each node
    for (int i=0; i<node_num; i++)
    {
        if (blk_num_per_node[i])
        {
            string dest_ip = _conf->_peerNodeIPs[i];
            sockpp::tcp_connector conn;
            while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)dest_ip.c_str(), TASK_PORT))))
                perror("connect fails");
            conn.write_n(&(task[i]), sizeof(task[i]));
            conn.close();
            ack_num++;
        }
    }
    cout << "waitting " << ack_num << " node return ack!" << endl;
    recvACK(ack_num);

    cout << "deploy complete!" << endl;

}

int Coordinator::get_logical_block_id(int stripe_id, int helper)
{
    int ecN = _conf->_ecN;
    for (int i=0; i<ecN; i++)
    {
        if (_placement[stripe_id*ecN+i] == helper)
            return i;
    }
}

// get decoding coefficient 
int* Coordinator::getDecodeCoeff(int* remain_chunks, int* complete_enc_mat, int repair_chunk_id)
{
    int ecK = _conf->_ecK;
    int i;
    int remain_chunk_id;
    //cout << "complete_matrix:" << std::endl;
    //display(_ecK, _ecN, complete_enc_mat);

    //get remaining matrix
    int* remain_mat = (int*)malloc(sizeof(int)*ecK*ecK);
    for(i=0; i<ecK; i++){
        remain_chunk_id = remain_chunks[i];
        memcpy((char*)remain_mat + i*ecK*sizeof(int), (char*)complete_enc_mat + remain_chunk_id*ecK*sizeof(int), sizeof(int)*ecK);
    }
    //cout << "remain_matrix:" << std::endl;
    //display(ecK, ecK, remain_mat);

    //get inverted matrix
    int *invert_mat = (int*)malloc(sizeof(int)*ecK*ecK);
    jerasure_invert_matrix(remain_mat, invert_mat, ecK, 8);

    //get coeff 
    return jerasure_matrix_multiply(complete_enc_mat + repair_chunk_id*ecK, invert_mat, 1, ecK, ecK, ecK, 8);
}

int* get_complete_matrix(int ecK, int ecM)
{
    int ecN = ecK + ecM;
    int* matrix = (int*)malloc(sizeof(int) * ecK * ecN);
    
    memset(matrix, 0, sizeof(int) * ecK * ecN);
    for(int i=0; i<ecK; i++)
        matrix[i*ecK+i]=1;
    int *matrix2 = reed_sol_vandermonde_coding_matrix(ecK, ecM, 8);
    for(int i=ecK; i<ecN; i++)
        for(int j=0; j<ecK; j++)
            matrix[i*ecK+j] = matrix2[(i-ecK)*ecK+j];

    free(matrix2);

    return matrix;
}

void Coordinator::proxy_recv_data()
{
    cout << "---> Enter proxy_recv_data" << endl;
    int rack_num = _conf->_rack_num;
    int stripe_num = _conf->_stripe_num;
    int node_num_per_rack = _conf->_peer_node_num / rack_num;
    int ecN = _conf->_ecN;
    int ecK = _conf->_ecK;
    int ecM = ecN - ecK;
    int helper, rackID, ack_num;
    string block_name, coff;
    Task task[rack_num];
    string rs_block[rack_num];  // 每个代理节点应该接收到的块名称
    string rs_coff[rack_num];  // 每个接收到的块对应的解码系数

    int* matrix = get_complete_matrix(ecK, ecM);

    //display(ecK, ecN, matrix);

    int** decode_coeff = (int**)malloc(sizeof(int*) * stripe_num);
    int** helper_logical_id = (int**)malloc(sizeof(int*) * stripe_num);

    // obtain helper block logical id and decode coff
    for (int i=0; i<stripe_num; i++)
    {
        helper_logical_id[i] = (int*)malloc(sizeof(int) * ecK);
        for (int j=0; j<ecK; j++)
        {
            helper = _solution[i*(ecK+1)+j];
            helper_logical_id[i][j] = get_logical_block_id(i, helper);
        }
        //display(ecK, 1, helper_logical_id[i]);
        decode_coeff[i] = getDecodeCoeff(helper_logical_id[i], matrix, _fail_block[i]); 
    }

    /*
    cout << "decode coff:" << endl;
    for (int i=0; i<stripe_num; i++)
    {
        for (int j=0; j<ecK; j++)
            cout << decode_coeff[i][j] << " ";
        cout << endl;
    }
    */

    // init proxy command
    for (int i=0; i<stripe_num; i++)
    {
        for (int j=0; j<ecK; j++)
        {
            helper = _solution[i*(ecK+1)+j];
            rackID = helper / node_num_per_rack;
            block_name = to_string(i) + "_" + to_string(helper);
            coff = to_string(decode_coeff[i][j]);
            rs_block[rackID] += (block_name + "-");
            rs_coff[rackID] += (coff + "-");
        }
    }

    for (int i=0; i<rack_num; i++)
    {
        if (rs_block[i].length())
        {
            task[i].role = 2; // proxy recv data
            strcpy(task[i].rs_block, (rs_block[i] + '\0').c_str());
            strcpy(task[i].coefficient, (rs_coff[i] + '\0').c_str());
        }
    }

    /*
    cout << "rs_block:" << endl;
    for (int i=0; i<rack_num; i++)
        cout << rs_block[i] << endl;

    cout << "rs_coff:" << endl;
    for (int i=0; i<rack_num; i++)
        cout << rs_coff[i] << endl;
    */

    // send the recv task to each proxy
    ack_num = 0;
    for (int i=0; i<rack_num; i++)
    {
        if (rs_block[i].length())
        {
            string dest_ip = _conf->_proxyIPs[i];
            sockpp::tcp_connector conn;
            while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)dest_ip.c_str(), TASK_PORT))))
                sleep(0.001);
            conn.write_n(&(task[i]), sizeof(task[i]));
            conn.close();
            ack_num++;
        }
    }

    cout << "waitting " << ack_num << " proxy return ack!" << endl;
    recvACK(ack_num);

    cout << "proxy recv data complete!" << endl;

    for (int i=0; i< stripe_num; i++)
    {
        free(decode_coeff[i]);
        free(helper_logical_id[i]);
    }
    free(matrix);
    free(decode_coeff);
    free(helper_logical_id);

    
}

void Coordinator::schedule_cross_link()
{
    cout << "---> Enter schedule_cross_link" << endl;
    int stripe_num = _conf->_stripe_num;
    int rack_num = _conf->_rack_num;
    int node_num_per_rack = _conf->_peer_node_num / rack_num;
    int ecK = _conf->_ecK;
    int i, j, requestor_rack, requestor_node, node, rackID;
    string link, agg_blk_name, ip;

    map<string, vector<string> > link_mapto_aggre_blk_vec;  // 将每条跨架链路映射到传输的块名称(ri--代理接收到的聚合块名称)上
    set<string> link_set;   // 具有传输任务的链路的名称
    for(i=0; i<stripe_num; i++)
    {
        int is_aggre_blk[rack_num]; // 对应的机架内是否有条带 i 的聚合的块
        for (j=0; j<rack_num; j++)
            is_aggre_blk[j] = 0;
        
        for (j=0; j<ecK+1; j++)
        {
            if (j != ecK)
            {
                node = this->_solution[i*(ecK+1)+j];
                rackID = node / node_num_per_rack;
                is_aggre_blk[rackID] = 1;
            }
            else
            {
                requestor_node = this->_solution[i*(ecK+1)+j];
                requestor_rack = requestor_node / node_num_per_rack;
            }
        }

        for (j=0; j<rack_num; j++)
        {
            if (is_aggre_blk[j] != 0 && j != requestor_rack)
            {
                link = to_string(j) + "-" + to_string(requestor_rack);
                agg_blk_name = "r" + to_string(i);
                link_mapto_aggre_blk_vec[link].push_back(agg_blk_name);
                link_set.insert(link);
            }
        }
    }

    cout << "crocc-rack link and transmission aggre block:" << endl;
    set<string>::iterator it;
    for (it = link_set.begin(); it != link_set.end(); it++)
    {
        link = *it;
        cout << link << " : ";
        for (i=0; i<link_mapto_aggre_blk_vec[link].size(); i++)
            cout << link_mapto_aggre_blk_vec[link][i] << "  ";
        cout << endl;
    }

    // construct task
    vector<Task> task_vec;
    for (it = link_set.begin(); it != link_set.end(); it++)
    {
        Task task;
        string rs_block;
        link = *it;
        task.role = 5;
		task.source = atoi((link.substr(0, link.find('-'))).c_str());
		task.target = atoi((link.substr(link.find('-')+1)).c_str());
        for (i=0; i<link_mapto_aggre_blk_vec[link].size(); i++)
            rs_block += (link_mapto_aggre_blk_vec[link][i] + "-");
        strcpy(task.rs_block, (rs_block + '\0').c_str());
        task_vec.push_back(task);
    }

    cout << "display cross-rack task:" << endl;
    for (i=0; i<task_vec.size(); i++)
        task_vec[i].show_task();
    
    set<string> finish_link_set;
    set<int16_t> sending_node, recving_node;
    int16_t sn, tn;
    while (finish_link_set.size() != link_set.size())
    {
        for (i=0; i<task_vec.size(); i++)
        {
            sn = task_vec[i].source;
			tn = task_vec[i].target;
            link = to_string(sn) + "-" + to_string(tn);
            if (finish_link_set.find(link) != finish_link_set.end())
                continue;
			
            if (sending_node.find(sn) == sending_node.end() && recving_node.find(tn) == recving_node.end())
            {
                sleep(0.2);
                cout << link << " begin schedule" << endl;
                {
                    ip = _conf->_proxyIPs[tn];
                    cout << "send task to " << ip << endl;
                    sockpp::tcp_connector conn;
                    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
                    {    
                        sleep(1);
                        cout << "connect " << ip << endl;
                    }
                    conn.write_n(&(task_vec[i]), sizeof(task_vec[i]));
                    conn.close();
                }
                sleep(0.2);
                {
                    ip = _conf->_proxyIPs[sn];
                    cout << "send task to " << ip << endl;
                    sockpp::tcp_connector conn;
                    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
                    {    
                        sleep(1);
                        cout << "connect " << ip << endl;
                    }
                    conn.write_n(&(task_vec[i]), sizeof(task_vec[i]));
                    conn.close();
                }
                sending_node.insert(sn);
                recving_node.insert(tn);
                cout << link << " begin transmission" << endl;
            }
        }

        // listening finish task
        Task t;
        sockpp::tcp_acceptor acc(TASK_PORT);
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
        sock.read_n(&t, sizeof(t));
        sock.close();
        acc.close();

        sn = t.source;
        tn = t.target;
        link = to_string(sn) + "-" + to_string(tn);
        cout << link << " has been complete" << endl;

        finish_link_set.insert(link);
        sending_node.erase(sn);
        recving_node.erase(tn);

    }
    
    
    cout << "schedule cross-rack links complete!" << endl;

}

void Coordinator::migrate_requestor()
{
    cout << "---> Enter migrate_requestor" << endl;
    int i, ack_num;
    string ip;
    Task task;
    task.role = 7;

    for (i=0; i<_conf->_rack_num; i++)
    {
        ip = _conf->_proxyIPs[i];
        sockpp::tcp_connector conn;
        while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
        {    
            sleep(0.1);
            cout << "connect " << ip << endl;
        }
        conn.write_n(&task, sizeof(task));
        conn.close();
    }

    ack_num = _conf->_rack_num;
    cout << "waitting " << ack_num << " node return ack!" << endl;
    recvACK(ack_num);

    cout << "migrate_requestor complete!" << endl;


}

void Coordinator::freeGlobal()
{
    cout << "---> Enter freeGlobal" << endl;
    // free the FINAL global memory
    free(_placement);
    free(_solution);
    free(_fail_block);
}

void Coordinator::clear()
{
    cout << "---> Enter clear" << endl;
    Task task;
    task.role = 4; // clean local data

    for (int i=0; i<_conf->_peer_node_num; i++)
    {
        string ip = _conf->_peerNodeIPs[i];
        sockpp::tcp_connector conn;
        while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
            sleep(0.001);
        conn.write_n(&(task), sizeof(task));
        conn.close();
    }

    for (int i=0; i<_conf->_rack_num; i++)
    {
        string ip = _conf->_proxyIPs[i];
        sockpp::tcp_connector conn;
        while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
            sleep(0.001);
        conn.write_n(&(task), sizeof(task));
        conn.close();
    }
}