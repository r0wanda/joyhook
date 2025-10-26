#pragma once
#include <map>
#include <array>
#include <cmath>
#include <future>
#include <cstdio>
#include <vector>
#include <string>
#include <atomic>
#include <locale>
#include <cstring>
#include <iostream>
#include <algorithm>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include "utils.hpp"
#include "Message.hpp"
#define MAX_PADS 4
#define TIMEOUT_UDP 5
#define UDP_DEF_PORT 26760

using namespace std;

struct UDPClient {
    unsigned long ts;
    array<bool, 4> controllers;
};

class SwitchDevice;
struct SwitchState;

class UDPServer: public Logger {
public:
    array<SwitchDevice*, MAX_PADS> slots;
    UDPServer(bool verbose = false, const char *host = nullptr, unsigned int _port = UDP_DEF_PORT): 
    Logger::Logger(verbose),
    port(_port),
    running(false), stopEvent(true) {
        slots.fill(nullptr);
        THROWERR(sock = socket(AF_INET, SOCK_DGRAM, 0), "socket creation error");
        memset(&servaddr, 0, sizeof(servaddr));
        servaddr.sin_family = AF_INET;
        servaddr.sin_addr.s_addr = host == nullptr ? INADDR_ANY : inet_addr(host);
        servaddr.sin_port = htons(port);
        THROWERR(bind(sock, (const struct sockaddr*)&servaddr, sizeof(servaddr)), "socket bind failed");
        running = true;
        VPRINT("Started UDP server on port " + to_string(port));
    }
    void report(const SwitchDevice *dev, bool reportMotion = false);
    void reportClean(const SwitchDevice *dev);
    int addDevice(struct libevdev *dev, struct libevdev *motionDevice, bool motionOnly = false);
    int addDevices(struct libevdev *dev, vector<struct libevdev*> motionDevices, bool motionOnly = false);
    void printSlots();
    size_t connectedDevices() {
        return 4 - count(slots.cbegin(), slots.cend(), nullptr);
    }
    void start() {
        thread = async(launch::async, &UDPServer::_worker, this);
    }
    void stop();
    static void initLocale() {
        locale::global(locale(""));
    }
protected:
    Message _resPorts(size_t index);
    Message _resPorts(SwitchDevice *dev);
    void _reqPorts(const BaseMessage *msg, const struct sockaddr *addr, socklen_t len) {
        const unsigned int reqCount = msg->unpackI(20);
        for (size_t i = 24; i < 24 + reqCount; i++) {
            unsigned char c = msg->buffer[i];
            try {
                Message m = _resPorts(c);
                THROW(sendto(sock, m.buffer, m.bufSize, MSG_CONFIRM, addr, len));
            } catch (...) {
                cout << "UDP: Recieved malformed ports request" << endl;
                return;
            }
        }
    }
    void _reqData(const BaseMessage *msg, const struct sockaddr *addr, socklen_t len) {
        unsigned char regId = msg->buffer[20];
        unsigned char slotId = msg->buffer[21];
        
        string key = ip2s(addr);

        if (clients.find(key) == clients.end()) {
            cout << "UDP: Client connected: " << key << endl;
            clients[key].controllers.fill(false);
        }
        struct timeval tv = utils::now();
        clients[key].ts = tv.tv_sec;
        if (regId == 0) {
            clients[key].controllers.fill(true);
        } else if (regId == 1) {
            clients[key].controllers[slotId] = true;
        } else if (regId == 2) {
            cout << "UDP: Ignored request for MAC-based registration (unimplemented)" << endl;
        } else {
            cout << "UDP: Unknown data request type: " << regId << endl;
        }
    }
    void _resData(size_t controller_index, const BaseMessage &msg) {
        struct timeval tv = utils::now();
        map<string, struct UDPClient> clis(clients);
        for (auto &cli : clis) {
            if (tv.tv_sec - cli.second.ts > TIMEOUT_UDP) {
                cout << "UDP: Client disconnected: " << cli.first << endl;
                clients.erase(cli.first);
            } else if (cli.second.controllers[controller_index]) {
                struct sockaddr_in addr = s2ip(cli.first);
                sendto(sock, msg.buffer, msg.bufSize, MSG_CONFIRM, (struct sockaddr*)&addr, sizeof(addr));
            }
        }
    }
    void _handleRequest(const BaseMessage *msg, struct sockaddr *addr, socklen_t len) {
        if (msg->bufSize == 0) return;
        unsigned char msgType[4];
        memcpy(msgType, msg->buffer + 16, 4);
        if (memcmp(msgType, Message::version, 4) == 0) return;
        else if (memcmp(msgType, Message::ports, 4) == 0) _reqPorts(msg, addr, len);
        else if (memcmp(msgType, Message::data, 4) == 0) _reqData(msg, addr, len);
        else cout << "UDP: Unknown message type" << endl;
    }
    void _worker() {
        while (stopEvent) {
            unsigned char buf[1024];
            struct sockaddr addr;
            socklen_t aLen = sizeof(addr);
            if (recvfrom(sock, buf, 1024, 0, &addr, &aLen) < 0) continue;
            BaseMessage msg(buf, 1024);
            _handleRequest(&msg, &addr, aLen);
        }
        close(sock);
    }
private:
    int sock;
    unsigned int port;
    struct sockaddr_in servaddr;
    bool running;
    atomic_bool stopEvent;
    future<void> thread;

    uint32_t counter;
    map<string, struct UDPClient> clients;

    string ip2s(const struct sockaddr *addr) {
        char *s = (char*)malloc(sizeof(char) * 64);
        int port;

        switch(addr->sa_family) {
            case AF_INET: {
                struct sockaddr_in *ad = (struct sockaddr_in *)addr;
                unsigned long len = sizeof(*ad);
                s = (char*)malloc(sizeof(char) * len);
                inet_ntop(AF_INET, &(ad->sin_addr), s, len);
                port = ad->sin_port;
                break;
            }
            case AF_INET6:
                throw runtime_error("UDP: Error: IPv6 is not supported");
                break;
            default:
                strncpy(s, "Unknown", 8);
                return NULL;
        }
        string str(s);
        free(s);
        str += ":" + to_string(port);
        return str;
    }
    struct sockaddr_in s2ip(string str) {
        const char *adStr = str.substr(0, str.find(":")).c_str();
        int port = stoi(str.substr(str.find(":") + 1));
        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, adStr, &(addr.sin_addr));
        return addr;
    }
    inline const uint8_t getBtns(struct SwitchState sw, string key, int lshift = 0);
    inline const uint8_t getBtns255(struct SwitchState sw, string key);
};