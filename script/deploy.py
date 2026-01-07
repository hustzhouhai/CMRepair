#!/usr/bin/python
import subprocess
import threading
import sys
import copy
import os

def read_cluster_node_ip():
    ip = []
    with open("./cluster_ip.txt","r") as f:
        for line in f.readlines():
            line = line.strip()
            if line != '':
                ip.append(line)
          
    return ip

def generate_node_config(node_ip):
    with open("../metadata/config.xml","r") as f1:
        Lines = f1.readlines()
    f2 = open("config.xml", "w")
    for i in range(len(Lines)):
        line = Lines[i].strip()
        if line == '<attribute><name>local_ip</name><value>172.17.0.2</value></attribute>':
            f2.write('<attribute><name>local_ip</name><value>'+node_ip+'</value></attribute>\n')
        else:
            f2.write(Lines[i])

def send_file_to_node(ip):
    cmd = "scp -r ../metadata ../CMRepairPeerNode ../killprocess.sh root@{}:/root".format(ip)
    os.system(cmd)

    cmd = "scp ../script/config.xml root@{}:/root/metadata".format(ip)
    os.system(cmd)


if __name__ == "__main__":
    node_ip = read_cluster_node_ip()
    for i in range(len(node_ip)):
        print(node_ip[i])
        generate_node_config(node_ip[i])
        send_file_to_node(node_ip[i])