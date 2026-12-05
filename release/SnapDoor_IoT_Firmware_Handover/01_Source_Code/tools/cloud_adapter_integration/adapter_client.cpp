// Test-only loopback HTTP wire. Never compiled into ESP32 firmware.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "cloud/FirebaseService.h"
#include "cloud/SupabaseService.h"
#include "network/HttpsTransport.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using Socket = SOCKET;
static const Socket invalidSocket = INVALID_SOCKET;
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
using Socket = int;
static const Socket invalidSocket = -1;
#endif

using namespace snapdoor;

class LoopbackWire : public IHttpWire {
public:
    explicit LoopbackWire(int port) : port_(port), start_(std::chrono::steady_clock::now()) {
#ifdef _WIN32
        WSADATA data{}; WSAStartup(MAKEWORD(2,2),&data);
#endif
    }
    ~LoopbackWire() override {
        close();
#ifdef _WIN32
        WSACleanup();
#endif
    }
    uint32_t nowMs() const override {
        return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-start_).count());
    }
    HttpError open(const char* host,const char*,uint32_t timeoutMs) override {
        close();
        if (std::strcmp(host,"127.0.0.1")) return HttpError::InvalidEndpoint;
        socket_=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        if (socket_==invalidSocket) return HttpError::ConnectTimeout;
        sockaddr_in address{}; address.sin_family=AF_INET;
        address.sin_port=htons(static_cast<uint16_t>(port_));
        inet_pton(AF_INET,"127.0.0.1",&address.sin_addr);
        if (::connect(socket_,reinterpret_cast<sockaddr*>(&address),sizeof(address))!=0) {
            close(); return HttpError::ConnectTimeout;
        }
        (void)timeoutMs;
        return HttpError::None;
    }
    size_t write(const uint8_t* data,size_t len) override {
        const int n=::send(socket_,reinterpret_cast<const char*>(data),
                           static_cast<int>(len),0);
        return n>0?static_cast<size_t>(n):0;
    }
    WireRead readByte(uint8_t& out,uint32_t timeoutMs) override {
        fd_set readSet; FD_ZERO(&readSet); FD_SET(socket_,&readSet);
        timeval tv{}; tv.tv_sec=timeoutMs/1000; tv.tv_usec=(timeoutMs%1000)*1000;
#ifdef _WIN32
        const int ready=select(0,&readSet,nullptr,nullptr,&tv);
#else
        const int ready=select(socket_+1,&readSet,nullptr,nullptr,&tv);
#endif
        if (ready==0) return WireRead::Timeout;
        if (ready<0) return WireRead::Closed;
        char byte=0;
        const int n=::recv(socket_,&byte,1,0);
        if (n<=0) return WireRead::Closed;
        out=static_cast<uint8_t>(byte);
        return WireRead::Byte;
    }
    void close() override {
        if (socket_==invalidSocket) return;
#ifdef _WIN32
        closesocket(socket_);
#else
        ::close(socket_);
#endif
        socket_=invalidSocket;
    }
private:
    int port_;
    Socket socket_=invalidSocket;
    std::chrono::steady_clock::time_point start_;
};

static void release(void*,void*) {}

#ifndef SNAPDOOR_ADAPTER_WIRE_ONLY
int main(int argc,char** argv) {
    if (argc!=4) return 2;
    const std::string provider=argv[1];
    const int port=std::atoi(argv[2]);
    const std::string mode=argv[3];
    if ((provider!="firebase" && provider!="supabase") || port<1 || port>65535) return 2;
    LoopbackWire wire(port);
    HttpsTransport transport(wire);
    FirebaseService firebase(transport);
    SupabaseService supabase(transport);
    ICloudService& service=provider=="firebase" ? static_cast<ICloudService&>(firebase)
                                                  : static_cast<ICloudService&>(supabase);
    CloudEndpoint endpoint{"127.0.0.1",
        "-----BEGIN CERTIFICATE-----\nMOCK TEST ONLY\n-----END CERTIFICATE-----",
        "MOCK-ONLY-sd001-not-a-real-token","SD001"};
    EventRecord event{};
    std::strcpy(event.event_id,"SD001-00000000-0000-4000-8000-000000000001");
    std::strcpy(event.boot_id,"B-0000000000000001");
    event.type=EventType::DoorOpen;
    event.door=DoorState::Open;
    event.config={ArmMode::Armed,true,30,true,1};
    event.confirmed_ms=1234;
    event.image_status=mode=="error" ? ImageStatus::Error : ImageStatus::Ok;
    static const uint8_t jpeg[]={0xff,0xd8,0x00,0xff,0xd9};
    CameraFrame frame=CameraFrame::adopt(jpeg,sizeof(jpeg),(void*)jpeg,nullptr,release);
    const int attempts=mode=="retry" ? 2 : 1;
    for(int i=0;i<attempts;++i) {
        const CloudResult result=service.send(event,mode=="error"?nullptr:&frame,
                                               endpoint,true,true);
        std::printf("%u,%u,%u,%d,%d,%u,%u,%u\n",
                    static_cast<unsigned>(result.outcome),
                    static_cast<unsigned>(result.error),
                    static_cast<unsigned>(result.provider),
                    result.image_http.status,result.metadata_http.status,
                    result.image_http.retry_after_sec,
                    result.image_committed?1U:0U,
                    result.metadata_committed?1U:0U);
    }
    return 0;
}
#endif
