#include "field_modes_replay.h"
#include <iostream>
int main(int argc,char** argv) {
    try {if(argc!=2) throw std::runtime_error("Expected scene fixture");const auto b=seraph::Bytes::load(argv[1]);const auto doc=oracle::Reader(b).read();
        std::cout<<modes_test::replay(doc.at("document"))<<" original pause-mode records, 0 failures\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
