#include "command_line.h"
#include "module.h"
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

namespace seraph::neutral {
std::optional<int> commandLine(int argc,char** argv){
    if(argc<2)return std::nullopt;
    const std::string first=argv[1];
    if(argc==2&&first=="--list-providers"){std::cout<<listProviders();return 0;}
    if(argc==3&&first=="--check-module"){
        try{std::cout<<describe(loadModule(std::filesystem::u8path(argv[2])));}
        catch(const std::exception& error){std::cerr<<"Wrong: "<<error.what()<<'\n';return 1;}
        return 0;
    }
    return std::nullopt;
}
}
