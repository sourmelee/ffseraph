#include "lan_save_transfer.h"
#include "native_save.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <thread>

namespace {
using namespace seraph;
using namespace std::chrono_literals;
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
LanSaveStatus until(LanSaveTransfer& transfer,LanSavePhase phase,bool needPeer=false){
    const auto deadline=std::chrono::steady_clock::now()+4s;
    do{
        const auto status=transfer.status();
        if(status.phase==LanSavePhase::failed)throw std::runtime_error(status.error);
        if(status.phase==phase&&(!needPeer||!status.peers.empty()))return status;
        std::this_thread::sleep_for(20ms);
    }while(std::chrono::steady_clock::now()<deadline);
    const auto last=transfer.status();
    throw std::runtime_error("Timed out waiting for step "+std::to_string(int(phase))+(needPeer?" with a peer":"")+
        ": at step "+std::to_string(int(last.phase))+" with "+std::to_string(last.peers.size())+" peers.");
}
void rejected(const std::vector<std::uint8_t>& bytes){
    try{decodeNativeSaveTransfer(bytes);}
    catch(const std::exception&){return;}
    throw std::runtime_error("Transfer accepted a damaged, session or debug file.");
}
std::string copySave(const std::vector<std::uint8_t>& bytes,bool senderFirst){
    LanSaveTransfer sender(bytes);
    LanSaveTransfer receiver;
    receiver.choose(until(receiver,LanSavePhase::waiting,true).peers.front());
    const auto code=until(sender,LanSavePhase::pairing).code;
    check(code.size()==23&&code==until(receiver,LanSavePhase::pairing).code,"Pairing codes differ");
    auto& first=senderFirst?sender:receiver;
    auto& second=senderFirst?receiver:sender;
    first.confirmPair();
    until(first,LanSavePhase::transferring);
    check(second.status().phase==LanSavePhase::pairing&&receiver.takeReceived().empty(),
          "A save arrived without confirmation on both devices.");
    second.confirmPair();
    until(receiver,LanSavePhase::received);
    until(sender,LanSavePhase::sent);
    check(receiver.takeReceived()==bytes,"The received save differs from the original.");
    check(receiver.takeReceived().empty(),"The same transfer could be consumed twice.");
    return code;
}
}

int main(int argc,char** argv){
    try{
        check(argc==2,"A golden save fixture is required.");
        std::ifstream file(argv[1],std::ios::binary);
        check(bool(file),"Could not open the golden save.");
        const std::vector<std::uint8_t> fixture{std::istreambuf_iterator<char>(file),{}};
        auto save=decodeNativeSave(fixture);
        rejected(fixture); // Authenticated session payloads still do not belong in Save Transfer.
        save.suspend.reset();
        save.debugProfile=1;rejected(encodeNativeSave(save));
        save.debugProfile=0;
        auto ordinary=encodeNativeSave(save);
        auto damaged=ordinary;damaged.back()^=1;rejected(damaged);
        const auto code=copySave(ordinary,true);
        save.kind=NativeSaveKind::quick;
        check(copySave(encodeNativeSave(save),false)!=code,"Two sessions reused the same pairing code.");
        std::cout<<"Ordinary save and Quick Save copied unchanged after mutual confirmation.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
