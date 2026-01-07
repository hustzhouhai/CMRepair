#include <iostream>
#include <thread>
#include <vector>

#include "Coordinator.hh"
#include "task.hh"
#include "Tool.hh"
#include "Socket.hh"
#include "sockpp/tcp_acceptor.h"
#include "sockpp/tcp_connector.h"

using namespace std; 

void test()
{
    /*
    int i=0;
    thread recv_thrds[recv_num];
    size_t* buffer_size = (size_t*)malloc(sizeof(size_t) * recv_num);
    char** buffer = (char**)malloc(sizeof(char*) * recv_num);
    
    while (i<recv_num)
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
        else 
        {
            string send_ip = get_ip_from_inet_address(peer);
            cout << send_ip << endl;
            if (send_ip == "172.17.0.3")
                buffer_size[i] = 20 * 1024 * 1024;
            else if (send_ip == "172.17.0.4")
                buffer_size[i] = 30 * 1024 * 1024;
            else if (send_ip == "172.17.0.5")
                buffer_size[i] = 40 * 1024 * 1024;

            buffer[i] = (char*)malloc(sizeof(char) * buffer_size[i]);
            recv_thrds[i] = thread(&sockpp::tcp_socket::read_n, move(sock), buffer[i], buffer_size[i]);
        }
        i++;
        
    }

    for (int i=0; i<recv_num; i++)
        recv_thrds[i].join();
    
    for (int i=0; i<recv_num; i++)
    {
        saveData(buffer[i], to_string(i), buffer_size[i]);
        free(buffer[i]);
    }
    free(buffer_size);
    free(buffer); 

    cout << recv_num << " links have been recived!" << endl;

    Task task;
    task.role = 0;
    strcpy(task.rs_block, "0_2-");
    strcpy(task.coefficient, "1-");
    string proxy_ip = "172.17.0.10";
    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)proxy_ip.c_str(), DATA_PORT))))
    {
        sleep(1);
        cout << "connect " << proxy_ip << endl;
    }
        
    cout << "send task" << endl;
    conn.write_n(&(task), sizeof(task));

    Coordinator *coor = new Coordinator(conf);
    coor->recvACK(1);

    cout << "proxy recv data complete!" << endl;
    */
    string ip = "172.17.0.10";
    Task task;
    task.role = 5;
    task.source = 0;
    sockpp::tcp_connector conn;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
    {    
        sleep(1);
        cout << "connect " << ip << endl;
    }
    conn.write_n(&task, sizeof(task));
    cout << "task send" << endl; 
    conn.close();
    //sleep(5);

    task.source = 1;
    while (!(conn = sockpp::tcp_connector(sockpp::inet_address((char*)ip.c_str(), TASK_PORT))))
    {    
        sleep(1);
        cout << "connect " << ip << endl;
    }
    conn.write_n(&task, sizeof(task));
    cout << "task send" << endl; 
    conn.close();
    
}

int main(int argc, char** argv)
{
    //test();
    
    struct timeval tv1, tv2;
    gettimeofday(&tv1, NULL);

	Config* conf = new Config("./metadata/config.xml");

    Coordinator *coor = new Coordinator(conf);

    coor->deploy_cluster();
    
    coor->proxy_recv_data();

    coor->schedule_cross_link();

    coor->migrate_requestor();

    coor->freeGlobal();

    coor->clear();
    
    gettimeofday(&tv2, NULL);
	cout << "-------------------------Time: " << ((tv2.tv_sec - tv1.tv_sec) * 1000000.0 + tv2.tv_usec - tv1.tv_usec) / 1000000.0 << "s" << endl;
    cout << "stripe repair finish !" << endl;
    

    return 0;

}
