#include <iostream>
#include <string> 
#include "PeerNode.hh"

#include "task.hh"
#include "Tool.hh"
#include "Socket.hh"
#include "sockpp/tcp_acceptor.h"
#include "sockpp/tcp_connector.h"

using namespace std;

void fun1()
{
    Task task;
    sockpp::tcp_acceptor acc(TASK_PORT);
    if (!acc)
        perror("tcp_acceptor fails");
    sockpp::inet_address peer;
    cout << "listen task port ..." << endl;
    sockpp::tcp_socket sock = acc.accept(&peer);
    if (!sock) 
    {
        std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
        exit(-1);
    } 
    cout << "fun1 Received a connection request from " << get_ip_from_inet_address(peer) << endl;
    sock.read_n(&task, sizeof(task));

    cout << task.role << endl;
}

void fun2()
{
    Task task;
    sockpp::tcp_acceptor acc(DATA_PORT);
    if (!acc)
        perror("tcp_acceptor fails");
    sockpp::inet_address peer;
    cout << "listen data port ..." << endl;
    sockpp::tcp_socket sock = acc.accept(&peer);
    if (!sock) 
    {
        std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
        exit(-1);
    } 
    cout << "fun2 Received a connection request from " << get_ip_from_inet_address(peer) << endl;
    sock.read_n(&task, sizeof(task));

    cout << task.role << endl;
}

void test(Task task)
{
    //thread t1(fun1);
    //thread t2(fun2);

    //t1.join();
    //t2.join();
    cout << "enter function" << endl;
    for(int i=0; i<10; i++)
    {
        sleep(1);
        cout << task.source << endl;
    }
    cout << "exit function" << endl;

    /*
    Task task;
    strcpy(task.rs_block, "0_4-0_5-3_5-");
    strcpy(task.coefficient, "2-0-33-");
    PeerNode* pn = new PeerNode(conf);
    pn->proxy_recv_data(task);

    string coor_ip = "172.17.0.2";
    string local_ip = conf->_localIP;
    size_t buffer_size;
    char* buffer;
    if (local_ip == "172.17.0.3")
        buffer_size = 20 * 1024 * 1024;
    else if (local_ip == "172.17.0.4")
        buffer_size = 30 * 1024 * 1024;
    else if (local_ip == "172.17.0.5")
        buffer_size = 40 * 1024 * 1024;
    
    buffer = (char*)malloc(sizeof(char) * buffer_size);

    readData(buffer, "testfile", buffer_size);

    cout << "read success!" << endl;

    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)coor_ip.c_str(), DATA_PORT))))
        sleep(0.001);
    
    conn.write_n(buffer, buffer_size);
    */
}

int main(int argc, char**argv)
{
    //test();
    //return 0;
    Config* conf = new Config("./metadata/config.xml");
    PeerNode* pn = new PeerNode(conf);

    int max_thread_num = 100;
    thread thd[max_thread_num];
    int index = 0;
    
	while(1)
	{
        Task task;
        sockpp::tcp_acceptor acc(TASK_PORT);
        if (!acc)
            perror("tcp_acceptor fails");
        sockpp::inet_address peer;
		cout << "listen command ..." << endl;
        sockpp::tcp_socket sock = acc.accept(&peer);
        if (!sock) 
        {
            std::cerr << "Error accepting incoming connection: "<< acc.last_error_str() << std::endl;
            exit(-1);
        } 
		cout << "Received a connection request from " << get_ip_from_inet_address(peer) << endl;
        sock.read_n(&task, sizeof(task));
        int role = task.role;

        sock.close();
        acc.close();
        

        if (role == 1) // deploy block
        {
            cout << "---> Enter deploy block (role = 1)" << endl;
            pn->deploy_block(task);
        }
        else if (role == 2) // recv data from node for proxy
        {
            cout << "---> Enter recv data from node for proxy (role = 2)" << endl;
            pn->proxy_recv_data(task);
        }
        else if (role == 3) // send data to proxy for node
        {
            cout << "---> Enter send data to proxy for node (role = 3)" << endl;
            pn->node_send_data(task);
        }
        else if (role == 4) // remove local data
        {
            cout << "---> Enter remove local data (role = 4)" << endl;
            pn->remove_local_data();
        }
        else if (role == 5) // send data to requestor proxy
        {
            cout << "---> Enter send data to requestor proxy (role = 5)" << endl;
            thd[index] = thread(&PeerNode::send_recv_for_proxy, pn, task);
            index ++;
            if (index >= max_thread_num)
            {
                cout << "thread num insufficient" << endl;
                break;
            }
        }
        else if (role == 7) 
        {
            cout << "---> Enter proxy_send_blk_to_node (role = 7)" << endl;
            pn->proxy_send_blk_to_node();
        }
        else if (role == 8) 
        {
            cout << "---> Enter recv_requestor (role = 8)" << endl;
            pn->recv_requestor(task);
        }
        else if (role == 0) // test
        {
            cout << "---> Enter test (role = 0)" << endl;
            pn->test(task);
        }

	}

    
    
    return 0;

    
}

