#pragma once
#include <cstdint>

enum MsgType : uint8_t {
    MSG_SCREEN = 1,
    MSG_FRAME  = 2,
    MSG_MOUSE  = 3,
    MSG_KEY    = 4,
    MSG_FILE_DOWN = 5,
    MSG_FILE_UP   = 6,
    MSG_OPEN   = 7,
    MSG_FILE_DATA = 8,
    MSG_FILE_ACK  = 9,
};

struct MouseEvent {
    int32_t x, y;
    uint8_t button;
};

struct KeyEvent {
    uint16_t vk;
    uint8_t down;
};

struct FileHeader {
    uint32_t nameLen;
    uint32_t size;
};