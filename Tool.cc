#include "Tool.hh"
#include <iostream>
#include <stdio.h>
#include <fcntl.h>

using namespace std;


void readData(char* buff, string path, size_t file_size)
{
    int fd = open((char*)path.c_str(), O_RDONLY);
    if(fd<0)
        perror("open_file_fails");
    size_t read_size = 0;
    size_t ret = read(fd, buff + read_size, file_size - read_size);
    if(ret != file_size)
        perror("read error");
    close(fd);
}

void saveData(char* buff, string path, size_t file_size)
{
    int fd;
    if(NULL == (fd = open((char*)path.c_str(), O_RDWR | O_CREAT, 0755))) 
    {
        fprintf(stderr, "can not create file %s\n", path);
        exit(-1);
    }
    size_t ret = write(fd, buff, file_size);
    if(ret != file_size)
        perror("write error");
    close(fd);
}

void display(int col, int row, int* array){
    for(int i=0; i<row; i++){
        for(int j=0; j<col; j++)
            printf("%d\t", array[i*col+j]);
        printf("\n");
    }
    printf("\n");
}

string get_ip_from_inet_address(sockpp::inet_address peer)
{
    std::stringstream buffer;
    buffer << peer;
    string str = buffer.str();
    string ip = str.substr(0, str.find(':'));
    
    return ip;
}