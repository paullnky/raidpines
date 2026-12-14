// Raidpines - WLAN-Mehrspieler (POSIX-Sockets, nicht blockierend)
#include "net.h"
#include "platform.h"
#include "game.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <cstdio>
#include <algorithm>

static void nonBlock(int fd){ int f=fcntl(fd,F_GETFL,0); fcntl(fd,F_SETFL,f|O_NONBLOCK); }

std::string Net::localIp(){
    struct ifaddrs*ifs=nullptr; std::string best;
    if(getifaddrs(&ifs)!=0) return "";
    for(auto*i=ifs;i;i=i->ifa_next){
        if(!i->ifa_addr||i->ifa_addr->sa_family!=AF_INET) continue;
        if(i->ifa_flags&IFF_LOOPBACK) continue;
        char buf[64]; inet_ntop(AF_INET,&((sockaddr_in*)i->ifa_addr)->sin_addr,buf,sizeof(buf));
        std::string ip=buf, nm=i->ifa_name?i->ifa_name:"";
        if(best.empty()||nm.find("wlan")!=std::string::npos) best=ip;
    }
    freeifaddrs(ifs); return best;
}

bool Net::startHost(const std::string&name,uint32_t sd,int sz){
    close(); gameName=name; seed=sd; size=sz; error.clear();
    listenFd=socket(AF_INET,SOCK_STREAM,0); if(listenFd<0){ error="Socket-Fehler"; return false; }
    int one=1; setsockopt(listenFd,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
    sockaddr_in a{}; a.sin_family=AF_INET; a.sin_port=htons(GAME_PORT); a.sin_addr.s_addr=htonl(INADDR_ANY);
    if(bind(listenFd,(sockaddr*)&a,sizeof(a))<0||listen(listenFd,8)<0){ error="Port belegt"; ::close(listenFd); listenFd=-1; return false; }
    nonBlock(listenFd);
    udpFd=socket(AF_INET,SOCK_DGRAM,0); if(udpFd>=0){ setsockopt(udpFd,SOL_SOCKET,SO_BROADCAST,&one,sizeof(one)); nonBlock(udpFd); }
    role=HOST; players=1; lastBeacon=0;
    logMsg("Host gestartet auf %s:%d",localIp().c_str(),GAME_PORT);
    return true;
}

bool Net::startDiscovery(){
    stopDiscovery(); found.clear();
    discFd=socket(AF_INET,SOCK_DGRAM,0); if(discFd<0) return false;
    int one=1; setsockopt(discFd,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one)); setsockopt(discFd,SOL_SOCKET,SO_BROADCAST,&one,sizeof(one));
#ifdef SO_REUSEPORT
    setsockopt(discFd,SOL_SOCKET,SO_REUSEPORT,&one,sizeof(one));
#endif
    sockaddr_in a{}; a.sin_family=AF_INET; a.sin_port=htons(DISC_PORT); a.sin_addr.s_addr=htonl(INADDR_ANY);
    if(bind(discFd,(sockaddr*)&a,sizeof(a))<0){ ::close(discFd); discFd=-1; return false; }
    nonBlock(discFd); return true;
}
void Net::stopDiscovery(){ if(discFd>=0) ::close(discFd); discFd=-1; }

bool Net::connectTo(const std::string&ip,int port){
    close(); error.clear();
    int fd=socket(AF_INET,SOCK_STREAM,0); if(fd<0){ error="Socket-Fehler"; return false; }
    nonBlock(fd); int one=1; setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,&one,sizeof(one));
    sockaddr_in a{}; a.sin_family=AF_INET; a.sin_port=htons(port);
    if(inet_pton(AF_INET,ip.c_str(),&a.sin_addr)!=1){ ::close(fd); error="Ungültige IP-Adresse"; return false; }
    int r=::connect(fd,(sockaddr*)&a,sizeof(a));
    if(r<0&&errno!=EINPROGRESS){ ::close(fd); error="Verbindung fehlgeschlagen"; return false; }
    Peer p; p.fd=fd; p.id=0; peers.push_back(p);
    role=CLIENT; connecting=true; connected=(r==0);
    return true;
}

void Net::close(){
    for(auto&p:peers) if(p.fd>=0) ::close(p.fd);
    peers.clear(); if(listenFd>=0) ::close(listenFd); if(udpFd>=0) ::close(udpFd); listenFd=udpFd=-1;
    role=NONE; connecting=connected=false; nextPeer=1; joined.clear(); left.clear();
}

void Net::queue(Peer&p,uint8_t type,const NetWriter&w){
    uint32_t len=(uint32_t)w.b.size()+1; const uint8_t*l=(const uint8_t*)&len;
    p.tx.insert(p.tx.end(),l,l+4); p.tx.push_back(type); p.tx.insert(p.tx.end(),w.b.begin(),w.b.end());
}
void Net::send(int peer,uint8_t type,const NetWriter&w){ for(auto&p:peers) if(p.id==peer){ queue(p,type,w); flush(p); } }
void Net::broadcast(uint8_t type,const NetWriter&w,int except){ for(auto&p:peers) if(p.id!=except){ queue(p,type,w); flush(p); } }
std::vector<int> Net::peerIds()const{ std::vector<int> r; for(auto&p:peers) r.push_back(p.id); return r; }
void Net::dropPeer(int id){ for(size_t i=0;i<peers.size();i++) if(peers[i].id==id){ ::close(peers[i].fd); left.push_back(id); peers.erase(peers.begin()+i); return; } }

void Net::flush(Peer&p){
    while(!p.tx.empty()){
        ssize_t n=::send(p.fd,p.tx.data(),p.tx.size(),MSG_NOSIGNAL);
        if(n>0) p.tx.erase(p.tx.begin(),p.tx.begin()+n); else break;
    }
}

bool Net::readPeer(Peer&p,std::vector<std::pair<int,NetMsg>>&in){
    uint8_t buf[16384];
    while(true){
        ssize_t n=::recv(p.fd,buf,sizeof(buf),0);
        if(n>0){ p.rx.insert(p.rx.end(),buf,buf+n); continue; }
        if(n==0) return false;
        if(errno==EAGAIN||errno==EWOULDBLOCK) break;
        return false;
    }
    size_t off=0;
    while(p.rx.size()-off>=5){
        uint32_t len; std::memcpy(&len,&p.rx[off],4);
        if(len==0||len>4*1024*1024) return false;
        if(p.rx.size()-off<4+len) break;
        NetMsg m; m.type=p.rx[off+4]; m.data.assign(p.rx.begin()+off+5,p.rx.begin()+off+4+len);
        in.push_back({p.id,std::move(m)}); off+=4+len;
    }
    if(off) p.rx.erase(p.rx.begin(),p.rx.begin()+off);
    return true;
}

void Net::poll(std::vector<std::pair<int,NetMsg>>&in){
    double now=nowSeconds();
    // Spielsuche: Ankündigungen empfangen
    if(discFd>=0){
        char buf[512]; sockaddr_in from{}; socklen_t fl=sizeof(from);
        while(true){ ssize_t n=recvfrom(discFd,buf,sizeof(buf)-1,0,(sockaddr*)&from,&fl); if(n<=0) break; buf[n]=0;
            std::string s(buf); if(s.compare(0,10,"RAIDPINES|")!=0) continue;
            std::vector<std::string> f; size_t a=0; while(true){ size_t b=s.find('|',a); f.push_back(s.substr(a,b==std::string::npos?std::string::npos:b-a)); if(b==std::string::npos) break; a=b+1; }
            if(f.size()<7) continue;
            char ip[64]; inet_ntop(AF_INET,&from.sin_addr,ip,sizeof(ip));
            FoundGame g; g.ip=ip; g.version=f[1]; g.name=f[2]; g.seed=(uint32_t)strtoul(f[3].c_str(),nullptr,10); g.size=atoi(f[4].c_str()); g.players=atoi(f[5].c_str()); g.port=atoi(f[6].c_str()); g.lastSeen=now;
            // dasselbe Spiel nicht doppelt zeigen (z. B. über Loopback und WLAN empfangen)
            bool upd=false;
            for(auto&e:found) if(e.ip==g.ip||(e.name==g.name&&e.seed==g.seed&&e.port==g.port)){ if(e.ip=="127.0.0.1"||g.ip!="127.0.0.1") e=g; else e.lastSeen=now; upd=true; }
            if(!upd) found.push_back(g);
        }
        found.erase(std::remove_if(found.begin(),found.end(),[&](const FoundGame&g){return now-g.lastSeen>4.0;}),found.end());
    }
    if(role==HOST){
        // Spiel im WLAN ankündigen (jede Sekunde)
        if(udpFd>=0&&now-lastBeacon>1.0){ lastBeacon=now;
            char msg[256]; snprintf(msg,sizeof(msg),"RAIDPINES|%s|%s|%u|%d|%d|%d",RAIDPINES_VERSION,gameName.c_str(),seed,size,(int)peers.size()+1,GAME_PORT);
            sockaddr_in b{}; b.sin_family=AF_INET; b.sin_port=htons(DISC_PORT); b.sin_addr.s_addr=htonl(INADDR_BROADCAST);
            sendto(udpFd,msg,strlen(msg),0,(sockaddr*)&b,sizeof(b));
            b.sin_addr.s_addr=htonl(INADDR_LOOPBACK); sendto(udpFd,msg,strlen(msg),0,(sockaddr*)&b,sizeof(b));
        }
        while(true){ int fd=accept(listenFd,nullptr,nullptr); if(fd<0) break; nonBlock(fd); int one=1; setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,&one,sizeof(one));
            Peer p; p.fd=fd; p.id=nextPeer++; peers.push_back(p); joined.push_back(p.id); }
    }
    if(role==CLIENT&&connecting&&!connected&&!peers.empty()){
        int err=0; socklen_t el=sizeof(err);
        // Verbindung fertig, wenn schreibbar ohne Fehler
        char probe; ssize_t r=::recv(peers[0].fd,&probe,0,MSG_PEEK); (void)r;
        getsockopt(peers[0].fd,SOL_SOCKET,SO_ERROR,&err,&el);
        if(err!=0){ error="Verbindung fehlgeschlagen"; close(); return; }
        sockaddr_in pa{}; socklen_t pl=sizeof(pa);
        if(getpeername(peers[0].fd,(sockaddr*)&pa,&pl)==0) connected=true;
    }
    for(size_t i=0;i<peers.size();){
        Peer&p=peers[i];
        if(role==CLIENT&&!connected){ i++; continue; }
        flush(p);
        if(!readPeer(p,in)){ ::close(p.fd); left.push_back(p.id); peers.erase(peers.begin()+i); if(role==CLIENT){ connected=false; error="Verbindung zum Host verloren"; } continue; }
        i++;
    }
    players=(int)peers.size()+1;
}
