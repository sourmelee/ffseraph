#include "lan_save_transfer.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <bcrypt.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#ifdef __PS3__
#include <lv2/system.h>
#include <net/net.h>
#include <net/poll.h>
extern "C" int closesocket(int); // the SDK declares it nowhere
#endif
#ifdef __3DS__
#include <3ds.h>
#include <malloc.h>
#elif defined(__SWITCH__)
#include <switch.h>
#elif defined(__vita__)
// Hidden by -std=c++17 in newlib's <unistd.h>.
extern "C" int getentropy(void*,std::size_t);
#elif defined(__PS4__)
// OpenOrbis has no <sys/sysctl.h>; libkernel exports the FreeBSD call.
extern "C" int sysctlbyname(const char*,void*,std::size_t*,const void*,std::size_t);
#elif defined(__WIIU__)
#include <coreinit/time.h>
#elif defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__)
#include <ifaddrs.h>
#include <net/if.h>
#endif

#include "native_save.h"
#include "monocypher.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace seraph {
namespace {
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr std::uint16_t discoveryPort=39127;
constexpr std::string_view protocol="FFSERAPH-SAVE-1";
constexpr std::size_t tagSize=16;
#ifdef _WIN32
using Handle=SOCKET;
using AddrLength=int;
constexpr Handle invalid=INVALID_SOCKET;
int socketError(){return WSAGetLastError();}
bool waiting(int error){return error==WSAEWOULDBLOCK||error==WSAEINPROGRESS||error==WSAEINTR;}
void closeSocket(Handle fd){closesocket(fd);}
#else
using Handle=int;
using AddrLength=socklen_t;
constexpr Handle invalid=-1;
int socketError(){return errno;}
bool waiting(int error){return error==EAGAIN||error==EWOULDBLOCK||error==EINPROGRESS||error==EINTR;}
#ifdef __PS3__
void closeSocket(Handle fd){closesocket(fd);}
#else
void closeSocket(Handle fd){close(fd);}
#endif
#endif
void check(bool good,const char* message){if(!good)throw std::runtime_error(message);}
constexpr std::uint8_t deviceType(){
#if defined(__XSDK__)
    return 11;
#elif defined(__PS3__)
    return 10;
#elif defined(__WIIU__)
    return 9;
#elif defined(__vita__)
    return 8;
#elif defined(__PS4__)
    return 7;
#elif defined(__3DS__)
    return 6;
#elif defined(__SWITCH__)
    return 5;
#elif defined(__ANDROID__)
    return 4;
#elif defined(__APPLE__)
    return 3;
#elif defined(_WIN32)
    return 2;
#else
    return 1;
#endif
}
struct Network {
#ifdef __3DS__
    std::unique_ptr<void,decltype(&std::free)> buffer{nullptr,std::free};
#endif
    Network(){
#ifdef _WIN32
        WSADATA data{};
        check(WSAStartup(MAKEWORD(2,2),&data)==0,"Could not start the network.");
#elif defined(__3DS__)
        constexpr unsigned size=1024*1024;
        buffer.reset(memalign(4096,size));
        check(buffer&&R_SUCCEEDED(socInit(static_cast<u32*>(buffer.get()),size)),"Could not start the 3DS network.");
#elif defined(__SWITCH__)
        check(R_SUCCEEDED(socketInitializeDefault()),"Could not start the Switch network.");
#elif defined(__PS3__)
        check(netInitialize()==0,"Could not start the PS3 network.");
#endif
    }
    ~Network(){
#ifdef _WIN32
        WSACleanup();
#elif defined(__3DS__)
        socExit();
#elif defined(__SWITCH__)
        socketExit();
#elif defined(__PS3__)
        netDeinitialize();
#endif
    }
};
void randomBytes(std::uint8_t* bytes,std::size_t size) {
#ifdef _WIN32
    check(BCryptGenRandom(nullptr,bytes,static_cast<ULONG>(size),BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0,
          "Could not initialize secure pairing.");
#elif defined(__3DS__)
    check(R_SUCCEEDED(psInit()),"Could not initialize secure pairing.");
    const auto rc=PS_GenerateRandomBytes(bytes,size);
    psExit();
    check(R_SUCCEEDED(rc),"Could not initialize secure pairing.");
#elif defined(__SWITCH__)
    randomGet(bytes,size);
#elif defined(__PS3__)
    // The system's generator gives at most 4 KiB at a time.
    for(std::size_t done=0;done<size;done+=4096)
        check(sysGetRandomNumber(bytes+done,std::min<std::size_t>(4096,size-done))==0,"Could not initialize secure pairing.");
#elif defined(__vita__) || defined(__XSDK__)
    // The systems' own random numbers, by way of the SDKs' getentropy.
    for(std::size_t done=0;done<size;done+=256)
        check(getentropy(bytes+done,std::min<std::size_t>(256,size-done))==0,"Could not initialize secure pairing.");
#elif defined(__PS4__)
    // The FreeBSD kernel's kern.arandom; /dev/urandom if the sandbox refuses it.
    for(std::size_t done=0;done<size;){
        std::size_t length=size-done;
        if(sysctlbyname("kern.arandom",bytes+done,&length,nullptr,0)!=0||!length){
            std::ifstream source("/dev/urandom",std::ios::binary);
            check(bool(source.read(reinterpret_cast<char*>(bytes+done),std::streamsize(size-done))),"Could not initialize secure pairing.");
            return;
        }
        done+=length;
    }
#elif defined(__WIIU__)
    // wut offers no random source. Timing noise of the processor's caches and
    // of the other two cores, measured with the 62 MHz time base, is hashed;
    // each block of output takes 4096 fresh measurements.
    static volatile std::uint32_t scratch[4096];
    std::array<std::uint8_t,64> state{};
    for(std::size_t done=0;done<size;){
        crypto_blake2b_ctx hash;
        crypto_blake2b_init(&hash,state.size());
        crypto_blake2b_update(&hash,state.data(),state.size());
        std::uint32_t at=0;
        for(int sample=0;sample<4096;++sample){
            const auto before=OSGetSystemTime();
            for(int i=0;i<16;++i){at=(at*1664525U+1013904223U+scratch[at%4096])&0xffffffffU;scratch[at%4096]=at;}
            if(sample%256==0)std::this_thread::yield();
            const std::int64_t times[]{before,OSGetSystemTime(),OSGetTime()};
            crypto_blake2b_update(&hash,reinterpret_cast<const std::uint8_t*>(times),sizeof times);
        }
        crypto_blake2b_final(&hash,state.data());
        // Half goes out, all of it feeds the next block.
        const auto count=std::min<std::size_t>(32,size-done);
        std::copy_n(state.data(),count,bytes+done);
        done+=count;
    }
    crypto_wipe(state.data(),state.size());
#else
    std::ifstream source("/dev/urandom",std::ios::binary);
    check(bool(source.read(reinterpret_cast<char*>(bytes),std::streamsize(size))),"Could not initialize secure pairing.");
#endif
}
class Socket {
    Handle fd_=invalid;
public:
    explicit Socket(Handle fd):fd_(fd){
        check(fd_!=invalid,"Could not open a local network socket.");
#ifdef _WIN32
        u_long mode=1;
        const bool ok=ioctlsocket(fd_,FIONBIO,&mode)==0;
#elif defined(__PS3__)
        const int nonblocking=1;
        const bool ok=setsockopt(fd_,SOL_SOCKET,SO_NBIO,&nonblocking,sizeof nonblocking)==0;
#else
        const bool ok=fcntl(fd_,F_SETFL,O_NONBLOCK)==0;
#endif
        if(!ok){closeSocket(fd_);throw std::runtime_error("Could not configure the local network.");}
#ifdef SO_NOSIGPIPE
        int yes=1;
        if(setsockopt(fd_,SOL_SOCKET,SO_NOSIGPIPE,reinterpret_cast<const char*>(&yes),sizeof yes)!=0){
            closeSocket(fd_);
            throw std::runtime_error("Could not configure the local network.");
        }
#endif
    }
    ~Socket(){closeSocket(fd_);}
    Socket(const Socket&)=delete;
    Socket& operator=(const Socket&)=delete;
    Handle fd() const{return fd_;}
    void enable(int option){
        int yes=1;
        check(setsockopt(fd_,SOL_SOCKET,option,reinterpret_cast<const char*>(&yes),sizeof yes)==0,
              "Could not configure local discovery.");
    }
};
sockaddr_in ipv4(std::uint32_t address,std::uint16_t port) {
    sockaddr_in out{};
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__) || defined(__PS4__) || defined(__PS3__)
    out.sin_len=sizeof out;
#endif
    out.sin_family=AF_INET;
    out.sin_addr.s_addr=address;
    out.sin_port=htons(port);
    return out;
}
// Where to announce a sender: everyone on the local network. FreeBSD before 15
// sends 255.255.255.255 to the router when there is a default route, so the
// networks' own broadcast addresses go with it there. Seeing a sender twice
// does no harm: the receiver lists an address and port once.
std::vector<std::uint32_t> broadcastAddresses() {
    std::vector<std::uint32_t> result{INADDR_BROADCAST};
#if defined(__PS4__) || defined(__PS3__)
    // No list of interfaces here. The systems derive from FreeBSD, so
    // add the usual home network of this console's address, a /24. Connecting
    // a datagram socket sends nothing; it only picks the address.
    const Handle probe=::socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(probe!=invalid){
        const auto outside=ipv4(htonl(0x08080808U),53);
        sockaddr_in local{};AddrLength length=sizeof local;
        if(connect(probe,reinterpret_cast<const sockaddr*>(&outside),sizeof outside)==0&&
           getsockname(probe,reinterpret_cast<sockaddr*>(&local),&length)==0&&local.sin_addr.s_addr)
            result.push_back(local.sin_addr.s_addr|htonl(0xffU));
        closeSocket(probe);
    }
#elif defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__)
    ifaddrs* list=nullptr;
    if(getifaddrs(&list)==0){
        for(const auto* i=list;i;i=i->ifa_next){
            if(!i->ifa_addr||!i->ifa_broadaddr||i->ifa_addr->sa_family!=AF_INET||
               !(i->ifa_flags&IFF_UP)||!(i->ifa_flags&IFF_BROADCAST))continue;
            sockaddr_in address{};
            std::memcpy(&address,i->ifa_broadaddr,std::min<std::size_t>(sizeof address,i->ifa_broadaddr->sa_len));
            const auto value=address.sin_addr.s_addr;
            if(value&&std::find(result.begin(),result.end(),value)==result.end())result.push_back(value);
        }
        freeifaddrs(list);
    }
#endif
    return result;
}
void bindPort(const Socket& socket,std::uint16_t port){
    const auto address=ipv4(INADDR_ANY,port);
    check(bind(socket.fd(),reinterpret_cast<const sockaddr*>(&address),sizeof address)==0,
          "Could not listen on the local network. Close other transfer screens and try again.");
}
std::string peerLabel(unsigned device,std::uint32_t address,std::uint16_t port) {
    constexpr const char* names[]{"FFSeraph","Linux","Windows","Mac","Android","Switch","New 3DS","PS4","PS Vita","Wii U","PS3","Xbox 360"};
    std::string result=names[device<std::size(names)?device:0];
    auto digits=ntohl(address);
    result+="  ";
    for(unsigned shift:{24,16,8,0}){
        result+=std::to_string((digits>>shift)&255);
        result+=shift?".":":";
    }
    return result+std::to_string(port);
}
struct Keys {
    std::array<std::uint8_t,32> secret{},local{},remote{};
    std::array<std::uint8_t,64> material{};
    Keys(){randomBytes(secret.data(),secret.size());crypto_x25519_public_key(local.data(),secret.data());}
    ~Keys(){crypto_wipe(secret.data(),secret.size());crypto_wipe(material.data(),material.size());}
    void derive(bool sender){
        std::array<std::uint8_t,32> shared{};
        crypto_x25519(shared.data(),secret.data(),remote.data());
        crypto_wipe(secret.data(),secret.size());
        if(std::all_of(shared.begin(),shared.end(),[](auto n){return n==0;})){
            crypto_wipe(shared.data(),shared.size());
            throw std::runtime_error("The other device sent an invalid pairing key.");
        }
        std::string transcript(protocol);
        const auto& first=sender?local:remote;
        const auto& second=sender?remote:local;
        transcript.append(reinterpret_cast<const char*>(first.data()),first.size());
        transcript.append(reinterpret_cast<const char*>(second.data()),second.size());
        crypto_blake2b_keyed(material.data(),material.size(),shared.data(),shared.size(),
                             reinterpret_cast<const std::uint8_t*>(transcript.data()),transcript.size());
        crypto_wipe(shared.data(),shared.size());
    }
    std::string code() const{
        // Compare the entire code on both devices. Only the authentication
        // string is disclosed. It is separate from the encryption key.
        constexpr std::string_view label="FFSeraph LAN pairing confirmation";
        constexpr char alphabet[]="0123456789ABCDEFGHJKMNPQRSTVWXYZ";
        std::array<std::uint8_t,13> digest{};
        crypto_blake2b_keyed(digest.data(),digest.size(),material.data()+32,32,
                             reinterpret_cast<const std::uint8_t*>(label.data()),label.size());
        std::string result;
        std::uint32_t value=0;
        unsigned bits=0,digits=0;
        for(auto byte:digest){
            value=(value<<8)|byte;
            bits+=8;
            while(bits>=5){
                bits-=5;
                if(digits&&digits%5==0)result+='-';
                result+=alphabet[(value>>bits)&31];
                ++digits;
            }
        }
        crypto_wipe(digest.data(),digest.size());
        return result;
    }
};
}

struct LanSaveTransfer::Session {
    std::atomic<bool> closing{false};
    mutable std::mutex mutex;
    LanSaveStatus current;
    std::optional<LanSavePeer> selected;
    bool approved=false;
    std::vector<std::uint8_t> incoming;
    std::thread worker;
    // Each step has its own limit, so time spent reading the pairing code on
    // a slow device does not use up the time of the next step. The data
    // steps restart their limit whenever bytes move.
    Clock::time_point deadline=Clock::now()+5min;
    void limit(Clock::duration time){deadline=Clock::now()+time;}

    explicit Session(std::vector<std::uint8_t> outgoing){
        worker=std::thread([this,bytes=std::move(outgoing)]() mutable {
            try{
                Network network;
                if(bytes.empty())receive();
                else sendSave(std::move(bytes));
            }catch(const std::exception& e){
                if(!closing){std::lock_guard<std::mutex> guard(mutex);current.phase=LanSavePhase::failed;current.error=e.what();}
            }
        });
    }
    ~Session(){closing=true;worker.join();}
    void tick() const{
        check(!closing,"Transfer cancelled.");
        check(Clock::now()<deadline,"Transfer timed out. Start a new transfer on both devices.");
    }
    void wait() const{tick();std::this_thread::sleep_for(20ms);}
    // step names what was happening, for the message when it fails.
    void exchange(const Socket& socket,std::uint8_t* data,std::size_t size,bool writing,const char* step,
                  Clock::duration idle=30s){
#ifdef MSG_NOSIGNAL
        constexpr int sendFlags=MSG_NOSIGNAL;
#else
        constexpr int sendFlags=0;
#endif
#ifdef __3DS__
        // Larger requests take a different 3DS socket service path.
        constexpr std::size_t chunk=0x1000;
#else
        constexpr std::size_t chunk=16384;
#endif
        limit(idle);
        while(size){
            tick();
            const auto count=static_cast<int>(std::min(size,chunk));
            const auto n=writing?send(socket.fd(),reinterpret_cast<const char*>(data),count,sendFlags):
                recv(socket.fd(),reinterpret_cast<char*>(data),count,0);
            if(n>0){data+=n;size-=static_cast<std::size_t>(n);limit(idle);continue;}
            const int error=n<0?socketError():0;
            if(n<0&&(waiting(error)||notConnectedYet(error)))wait();
            else if(n==0)throw std::runtime_error(std::string("The other device closed the connection while ")+step+
                ". It may have timed out or been cancelled there.");
            else throw std::runtime_error(std::string("Network error ")+std::to_string(error)+" while "+step+".");
        }
    }
    // Some console network stacks report a connected socket as writable a
    // moment before sends are accepted.
    bool notConnectedYet(int error) const{
#ifdef _WIN32
        return error==WSAENOTCONN&&Clock::now()<connectedAt+3s;
#else
        return error==ENOTCONN&&Clock::now()<connectedAt+3s;
#endif
    }
    Clock::time_point connectedAt{};
    void connectPeer(const Socket& socket,const LanSavePeer& peer){
        const auto address=ipv4(peer.address,peer.port);
        limit(20s);connectedAt=Clock::now();
        if(connect(socket.fd(),reinterpret_cast<const sockaddr*>(&address),sizeof address)==0)return;
        check(waiting(socketError()),"Could not connect to the sending device.");
#if !defined(_WIN32) && !defined(__PS3__)
        check(socket.fd()<FD_SETSIZE,"The local network socket cannot be monitored.");
#endif
        for(;;){
            tick();
#ifdef __PS3__
            // Its socket numbers do not fit in an fd_set.
            pollfd watched{socket.fd(),POLLOUT,0};
            const int count=poll(&watched,1,50);
#else
            fd_set writable,failed;FD_ZERO(&writable);FD_ZERO(&failed);
            FD_SET(socket.fd(),&writable);FD_SET(socket.fd(),&failed);
            timeval interval{0,50000};
#ifdef _WIN32
            const int count=select(0,nullptr,&writable,&failed,&interval);
#else
            const int count=select(socket.fd()+1,nullptr,&writable,&failed,&interval);
#endif
#endif
            if(count>0){
                int error=0;AddrLength size=sizeof error;
                check(getsockopt(socket.fd(),SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&error),&size)==0&&error==0,
                      "Could not connect to the sending device.");
                connectedAt=Clock::now();
                return;
            }
            if(count<0&&!waiting(socketError()))throw std::runtime_error("Could not connect to the sending device.");
        }
    }
    void pair(const Socket& socket,Keys& keys,bool sender){
        std::array<std::uint8_t,protocol.size()+32> hello{},other{};
        std::copy(protocol.begin(),protocol.end(),hello.begin());
        std::copy(keys.local.begin(),keys.local.end(),hello.begin()+protocol.size());
        exchange(socket,hello.data(),hello.size(),true,"starting the pairing");
        exchange(socket,other.data(),other.size(),false,"starting the pairing");
        check(std::equal(protocol.begin(),protocol.end(),other.begin()),"The other device uses an incompatible transfer protocol.");
        std::copy(other.begin()+protocol.size(),other.end(),keys.remote.begin());
        keys.derive(sender);
        {
            std::lock_guard<std::mutex> guard(mutex);
            current.code=keys.code();current.phase=LanSavePhase::pairing;
        }
        limit(5min);
        for(;;){
            tick();
            {
                std::lock_guard<std::mutex> guard(mutex);
                if(approved){current.phase=LanSavePhase::transferring;return;}
            }
            wait();
        }
    }
    // Exactly one record of each kind per session. A kind is bound into the
    // authenticated data and into its nonce, so records cannot be substituted.
    static const char* recordStep(std::uint8_t id){
        return id==1?"confirming the pairing":id==2?"copying the save":"confirming the copy";
    }
    void sendRecord(const Socket& socket,const Keys& keys,std::uint8_t id,std::vector<std::uint8_t>& data){
        const auto size=static_cast<std::uint32_t>(data.size());
        std::array<std::uint8_t,5> header{id,std::uint8_t(size>>24),std::uint8_t(size>>16),std::uint8_t(size>>8),std::uint8_t(size)};
        std::array<std::uint8_t,24> nonce{};nonce[0]=id;
        std::array<std::uint8_t,tagSize> tag{};
        crypto_aead_lock(data.data(),tag.data(),keys.material.data(),nonce.data(),header.data(),header.size(),data.data(),data.size());
        exchange(socket,header.data(),header.size(),true,recordStep(id));
        exchange(socket,tag.data(),tag.size(),true,recordStep(id));
        exchange(socket,data.data(),data.size(),true,recordStep(id));
    }
    std::vector<std::uint8_t> readRecord(const Socket& socket,const Keys& keys,std::uint8_t id,std::size_t limit){
        std::array<std::uint8_t,5> header{};
        // Records 1 and 2 each follow the other player's code comparison
        // (record 1 the receiver's, record 2 the sender's), so wait as long
        // as a pairing may take.
        exchange(socket,header.data(),header.size(),false,recordStep(id),id<=2?Clock::duration(5min):Clock::duration(30s));
        const auto size=(std::uint32_t(header[1])<<24)|(std::uint32_t(header[2])<<16)|(std::uint32_t(header[3])<<8)|header[4];
        check(header[0]==id&&size>0&&size<=limit,"Invalid save transfer record.");
        std::array<std::uint8_t,tagSize> tag{};
        exchange(socket,tag.data(),tag.size(),false,recordStep(id));
        std::vector<std::uint8_t> data(size);
        exchange(socket,data.data(),data.size(),false,recordStep(id));
        std::array<std::uint8_t,24> nonce{};nonce[0]=id;
        check(crypto_aead_unlock(data.data(),tag.data(),keys.material.data(),nonce.data(),header.data(),header.size(),
                                 data.data(),data.size())==0,"Transfer authentication failed. Check the pairing code.");
        return data;
    }
    Handle offer(){
        Socket listener(::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP));
        bindPort(listener,0);
        check(listen(listener.fd(),1)==0,"Could not listen for the receiving device.");
        sockaddr_in bound{};AddrLength length=sizeof bound;
        check(getsockname(listener.fd(),reinterpret_cast<sockaddr*>(&bound),&length)==0,"Could not find the listening port.");
        const auto port=ntohs(bound.sin_port);
        std::array<std::uint8_t,protocol.size()+3> beacon{};
        std::copy(protocol.begin(),protocol.end(),beacon.begin());
        beacon[protocol.size()]=deviceType();
        beacon[protocol.size()+1]=std::uint8_t(port>>8);
        beacon[protocol.size()+2]=std::uint8_t(port);
        Socket discovery(::socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP));
        discovery.enable(SO_BROADCAST);
        auto next=Clock::now();limit(10min);
        for(;;){
            tick();
            if(Clock::now()>=next){
                for(const auto address:broadcastAddresses()){
                    const auto broadcast=ipv4(address,discoveryPort);
                    sendto(discovery.fd(),reinterpret_cast<const char*>(beacon.data()),int(beacon.size()),0,
                           reinterpret_cast<const sockaddr*>(&broadcast),sizeof broadcast);
                }
                next=Clock::now()+500ms;
            }
            // Some console stacks refuse a null address here.
            sockaddr_in from{};AddrLength fromLength=sizeof from;
            const auto client=accept(listener.fd(),reinterpret_cast<sockaddr*>(&from),&fromLength);
            if(client!=invalid)return client;
            const int error=socketError();
            if(!waiting(error))throw std::runtime_error("Could not accept the receiving device (network error "+std::to_string(error)+").");
            wait();
        }
    }
    LanSavePeer discover(){
        Socket discovery(::socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP));
        bindPort(discovery,discoveryPort);
        limit(10min);
        for(;;){
            tick();
            {
                std::lock_guard<std::mutex> guard(mutex);
                if(selected)return *selected;
            }
            std::array<std::uint8_t,protocol.size()+4> beacon{};
            sockaddr_in source{};AddrLength length=sizeof source;
            const auto n=recvfrom(discovery.fd(),reinterpret_cast<char*>(beacon.data()),int(beacon.size()),0,
                                  reinterpret_cast<sockaddr*>(&source),&length);
            if(n==int(beacon.size())-1&&std::equal(protocol.begin(),protocol.end(),beacon.begin())&&source.sin_family==AF_INET){
                const auto port=std::uint16_t((unsigned(beacon[protocol.size()+1])<<8)|beacon[protocol.size()+2]);
                if(port){
                    const auto address=source.sin_addr.s_addr;
                    std::lock_guard<std::mutex> guard(mutex);
                    if(current.peers.size()<6&&std::none_of(current.peers.begin(),current.peers.end(),
                            [&](const auto& peer){return peer.address==address&&peer.port==port;}))
                        current.peers.push_back({address,port,peerLabel(beacon[protocol.size()],address,port)});
                }
            }
            if(n<0&&!waiting(socketError()))throw std::runtime_error("Could not discover nearby devices.");
            wait();
        }
    }
    void sendSave(std::vector<std::uint8_t> data){
        Socket socket(offer());
        Keys keys;pair(socket,keys,true);
        check(readRecord(socket,keys,1,1)==std::vector<std::uint8_t>{1},"The receiving device did not confirm pairing.");
        sendRecord(socket,keys,2,data);
        check(readRecord(socket,keys,3,1)==std::vector<std::uint8_t>{1},"The receiving device rejected the copy.");
        std::lock_guard<std::mutex> guard(mutex);
        current.phase=LanSavePhase::sent;
    }
    void receive(){
        const auto peer=discover();
        Socket socket(::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP));
        connectPeer(socket,peer);
        Keys keys;pair(socket,keys,false);
        std::vector<std::uint8_t> ready{1};
        sendRecord(socket,keys,1,ready);
        auto data=readRecord(socket,keys,2,nativeSaveMaxBytes);
        decodeNativeSaveTransfer(data);
        std::vector<std::uint8_t> received{1};
        sendRecord(socket,keys,3,received);
        std::lock_guard<std::mutex> guard(mutex);
        incoming=std::move(data);current.phase=LanSavePhase::received;
    }
};

LanSaveTransfer::LanSaveTransfer(std::vector<std::uint8_t> outgoing) {
    if(!outgoing.empty())decodeNativeSaveTransfer(outgoing);
    session_=std::make_unique<Session>(std::move(outgoing));
}
LanSaveTransfer::~LanSaveTransfer()=default;
LanSaveStatus LanSaveTransfer::status() const {
    std::lock_guard<std::mutex> guard(session_->mutex);
    return session_->current;
}
void LanSaveTransfer::choose(const LanSavePeer& peer) {
    std::lock_guard<std::mutex> guard(session_->mutex);
    if(session_->current.phase==LanSavePhase::waiting&&!session_->selected)session_->selected=peer;
}
void LanSaveTransfer::confirmPair() {
    std::lock_guard<std::mutex> guard(session_->mutex);
    if(session_->current.phase==LanSavePhase::pairing)session_->approved=true;
}
std::vector<std::uint8_t> LanSaveTransfer::takeReceived() {
    std::lock_guard<std::mutex> guard(session_->mutex);
    return std::move(session_->incoming);
}
}
