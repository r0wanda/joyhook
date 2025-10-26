#pragma once
#include <string>
#include <cstring>
#include <stdexcept>
#include <libudev.h>
#include "modules/crc.h"
#include "utils.hpp"

using namespace std;

class SwitchDevice;

class BaseMessage {
public:
    size_t bufSize;
    unsigned char *buffer;
    static const unsigned char version[4];
    static const unsigned char ports[4];
    static const unsigned char data[4];

    BaseMessage(): bufSize(0) {};
    BaseMessage(unsigned char *buf, size_t sz): bufSize(sz) {
        buffer = (unsigned char*)malloc(sz);
        memcpy(buffer, buf, sz);
    }
    ~BaseMessage() {
        free(buffer);
        bufSize = 0;
    }
    const uint32_t unpackI(int start) const {
        unsigned char uc[4];
        memcpy(uc, buffer + start, 4);
        return utils::uc2i<uint32_t>(uc);
    }
protected:
    void init(string type, unsigned char *data, size_t sz) {
        bufSize = 20 + sz;
        if (bufSize != 0) {
            buffer = (unsigned char*)realloc(buffer, sz);
        } else {
            buffer = (unsigned char *)malloc(bufSize);
        }
        // DSUS
        buffer[0] = 0x44;
        buffer[1] = 0x53;
        buffer[2] = 0x55;
        buffer[3] = 0x53;
        // protocol
        buffer[4] = 0xE9;
        buffer[5] = 0x03;
        // data length
        const unsigned char *len = utils::i2uc<uint16_t>(static_cast<uint16_t>(sz));
        memcpy(buffer + 6, len, 2);
        free((void*)len);
        // CRC32 placeholder
        buffer[8] = 0x00; buffer[9] = 0x00; buffer[10] = 0x00; buffer[11] = 0x00;
        // id
        buffer[12] = 0xff; buffer[13] = 0xff; buffer[14] = 0xff; buffer[15] = 0xff;
        // type
        const unsigned char *t = get_type(type);
        memcpy(buffer + 16, t, 4);
        // data
        memcpy(buffer + 20, data, sz);
        // CRC32
        uint32_t crc = CRC::Calculate(buffer, 20 + sz, CRC::CRC_32()) & 0xffffffff;
        const unsigned char *crcuc = utils::i2uc<uint32_t>(crc);
        memcpy(buffer + 8, crcuc, 4);
        free((void*)crcuc);
    }
private:
    const unsigned char *get_type(string type) {
        if (type == "version") return BaseMessage::version;
        else if (type == "ports") return BaseMessage::ports;
        else return BaseMessage::data;
    }
};

class Message: public BaseMessage {
public:
    Message(string type, const SwitchDevice *dev, const unsigned char *_data = {0x00}, size_t sz = 1);
private:
    const unsigned char stouc(const char *str, bool clamp = false) {
        int raw = stoi(string(str));
        if (clamp) raw &= 0xff;
        else if (raw > 255 || raw < 0) throw range_error("property is out of range");
        return static_cast<const unsigned char>(raw);
    }
};