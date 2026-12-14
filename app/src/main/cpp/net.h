// Raidpines - WLAN-Mehrspieler: Spielsuche per UDP-Broadcast, Spiel per TCP
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <algorithm>

struct NetWriter {
    std::vector<uint8_t> b;
    template<class T> void v(const T&x){ const uint8_t*p=(const uint8_t*)&x; b.insert(b.end(),p,p+sizeof(T)); }
    void str(const std::string&s){ uint16_t n=(uint16_t)std::min<size_t>(s.size(),1000); v(n); b.insert(b.end(),s.begin(),s.begin()+n); }
};
struct NetMsg {
    uint8_t type=0; std::vector<uint8_t> data; size_t pos=0; bool ok=true;
    template<class T> T v(){ T x{}; if(pos+sizeof(T)>data.size()){ ok=false; return x; } std::memcpy(&x,&data[pos],sizeof(T)); pos+=sizeof(T); return x; }
    std::string str(){ uint16_t n=v<uint16_t>(); if(!ok||pos+n>data.size()){ ok=false; return ""; } std::string s((const char*)&data[pos],n); pos+=n; return s; }
};

struct FoundGame { std::string ip, name, version; uint32_t seed=0; int size=0, players=0, port=0; double lastSeen=0; };

class Net {
public:
    enum Role { NONE=0, HOST, CLIENT };
    Role role=NONE;
    static const int DISC_PORT=47777, GAME_PORT=47778;
    std::string gameName; uint32_t seed=0; int size=0; int players=1;
    std::vector<FoundGame> found;
    std::vector<int> joined, left;      // neue/verlorene Verbindungen seit letztem poll (nur Host)
    bool connecting=false, connected=false; std::string error;

    bool startHost(const std::string&name,uint32_t seed,int size);
    bool startDiscovery();
    void stopDiscovery();
    bool connectTo(const std::string&ip,int port=GAME_PORT);
    void close();
    void poll(std::vector<std::pair<int,NetMsg>>&in);
    void send(int peer,uint8_t type,const NetWriter&w);
    void broadcast(uint8_t type,const NetWriter&w,int except=-1);
    std::vector<int> peerIds()const;
    void dropPeer(int id);
    static std::string localIp();
private:
    struct Peer { int fd=-1; int id=0; std::vector<uint8_t> rx, tx; };
    int listenFd=-1, udpFd=-1, discFd=-1;
    std::vector<Peer> peers; int nextPeer=1;
    double lastBeacon=0;
    void flush(Peer&p);
    bool readPeer(Peer&p,std::vector<std::pair<int,NetMsg>>&in);
    void queue(Peer&p,uint8_t type,const NetWriter&w);
};
