#include "Message.hpp"
#include "SwitchDevice.hpp"

const unsigned char BaseMessage::version[4] = {0x00, 0x00, 0x10, 0x00};
const unsigned char BaseMessage::ports[4] = {0x01, 0x00, 0x10, 0x00};
const unsigned char BaseMessage::data[4] = {0x02, 0x00, 0x10, 0x00};

Message::Message(string type, const SwitchDevice *dev, const unsigned char *_data, size_t sz) {
    unsigned char *data = (unsigned char*)malloc(11 + sz);
    data[0] = dev->index; // index
    if (dev->connected()) data[1] = 0x02;
    else data[1] = 0x00;
    data[2] = 0x02;
    data[3] = dev->connection_type;
    for (int i = 4; i < 10; i++) {
        data[i] = dev->mac[i - 4];
    }
    data[10] = dev->battery_status();
    memcpy(data + 11, _data, sz);
    init(type, data, 11 + sz);
    free(data);
}