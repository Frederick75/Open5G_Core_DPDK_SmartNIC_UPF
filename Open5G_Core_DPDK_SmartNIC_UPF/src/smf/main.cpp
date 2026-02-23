#include "smf/smf.hpp"
#include <string>
#include <iostream>
static void usage(){ std::cout << "smf [--upf <ip:port>] [--bind <ip>]\n"; }
int main(int argc, char** argv){
    cg::smf::Config cfg{};
    for (int i=1;i<argc;i++){
        std::string a=argv[i];
        if (a=="--help"||a=="-h"){ usage(); return 0; }
        if (a=="--upf" && i+1<argc){
            std::string v=argv[++i];
            auto pos=v.find(':');
            cfg.upf_ip=v.substr(0,pos);
            cfg.upf_pfcp_port = pos==std::string::npos ? 8805 : (uint16_t)std::stoi(v.substr(pos+1));
        } else if (a=="--bind" && i+1<argc){
            cfg.bind_ip=argv[++i];
        }
    }
    return cg::smf::run(cfg);
}
