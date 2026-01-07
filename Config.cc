#include "Config.hh"

Config::Config(std::string confFile)
{
    XMLDocument doc; 
    doc.LoadFile(confFile.c_str());
    XMLElement* element;

    for(element = doc.FirstChildElement("setting")->FirstChildElement("attribute"); element!=NULL; element = element->NextSiblingElement("attribute"))
    {
        
        XMLElement* ele = element->FirstChildElement("name");
        std::string attName = ele->GetText();
        if(attName == "erasure_code_k")
            _ecK = std::stoi(ele-> NextSiblingElement("value")-> GetText());

        else if (attName == "erasure_code_n") 
            _ecN = std::stoi(ele-> NextSiblingElement("value")-> GetText());
        
        else if (attName == "peer_node_num") 
            _peer_node_num = std::stoi(ele-> NextSiblingElement("value")-> GetText());

        else if (attName == "rack_num") 
            _rack_num = std::stoi(ele-> NextSiblingElement("value")-> GetText());

        else if (attName == "block_size")
            _block_size = std::stoi(ele-> NextSiblingElement("value")-> GetText());

        else if (attName == "stripe_num")
            _stripe_num = std::stoi(ele-> NextSiblingElement("value")-> GetText());

        else if (attName == "local_data_path")
            _localDataPath = ele-> NextSiblingElement("value")-> GetText();

        else if (attName == "coordinator_ip")
            _coordinatorIP = ele-> NextSiblingElement("value")-> GetText();
        
        else if (attName == "local_ip")
            _localIP = ele-> NextSiblingElement("value")-> GetText();

        else if (attName == "peer_node_ips")
        {
            for(ele = ele->NextSiblingElement("value"); ele!=NULL; ele=ele->NextSiblingElement("value"))
            {
                std::string tempstr = ele->GetText();
                int pos = tempstr.find("/");
                int len = tempstr.length();
                std::string ip = tempstr.substr(pos+1, len-pos-1);
                _peerNodeIPs.push_back(ip);
            }
        }
        else if (attName == "proxy_ips")
        {
            for(ele = ele->NextSiblingElement("value"); ele!=NULL; ele=ele->NextSiblingElement("value"))
            {
                std::string tempstr = ele->GetText();
                int pos = tempstr.find("/");
                int len = tempstr.length();
                std::string ip = tempstr.substr(pos+1, len-pos-1);
                _proxyIPs.push_back(ip);
            }
        }
    }
    display();
}

void Config::display()
{
    std::cout << "Global info:"<< std::endl;
    std::cout << "_ecK = "<< _ecK << std::endl;
    std::cout << "_ecN = "<< _ecN << std::endl;
    std::cout << "_block_size = "<< _block_size << std::endl;
    std::cout << "_stripe_num = "<< _stripe_num << std::endl;
    std::cout << "local_ip = "<< _localIP << std::endl;
}
