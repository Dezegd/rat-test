#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <shellapi.h>
#include <gdiplus.h>
#include <algorithm>
#include "protocol.h"
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")
using namespace Gdiplus;

SOCKET sock;

void hideConsole() {
HWND hwnd = GetConsoleWindow();
if (hwnd) ShowWindow(hwnd, SW_HIDE);
}

void sendAll(const char* data, int len) {
int total = 0;
while (total < len) {
int sent = send(sock, data + total, len - total, 0);
if (sent <= 0) break;
total += sent;
}
}

void recvAll(char* data, int len) {
int total = 0;
while (total < len) {
int got = recv(sock, data + total, len - total, 0);
if (got <= 0) return;
total += got;
}
}

std::vector<BYTE> captureScreen(int quality = 40) {
HDC hScreen = GetDC(NULL);
int w = GetSystemMetrics(SM_CXSCREEN);
int h = GetSystemMetrics(SM_CYSCREEN);
HDC hMem = CreateCompatibleDC(hScreen);
HBITMAP hBmp = CreateCompatibleBitmap(hScreen, w, h);
SelectObject(hMem, hBmp);
BitBlt(hMem, 0, 0, w, h, hScreen, 0, 0, SRCCOPY);
Bitmap bmp(hBmp, NULL);
IStream* stream = NULL;
CreateStreamOnHGlobal(NULL, TRUE, &stream);
CLSID jpegClsid;
CLSIDFromString(L"{557CF401-1A04-11D3-9A73-0000F81EF32E}", &jpegClsid);
bmp.Save(stream, &jpegClsid, NULL);
STATSTG stat;
stream->Stat(&stat, STATFLAG_NONAME);
ULONG size = stat.cbSize.LowPart;
std::vector<BYTE> data(size);
LARGE_INTEGER zero = {0};
stream->Seek(zero, STREAM_SEEK_SET, NULL);
ULONG read;
stream->Read(data.data(), size, &read);
stream->Release();
DeleteObject(hBmp);
DeleteDC(hMem);
ReleaseDC(NULL, hScreen);
return data;
}

void handleMouse(const MouseEvent& ev) {
INPUT input = {0};
input.type = INPUT_MOUSE;
input.mi.dx = ev.x;
input.mi.dy = ev.y;
switch (ev.button) {
case 0: input.mi.dwFlags = MOUSEEVENTF_MOVE; break;
case 1: input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN; break;
case 2: input.mi.dwFlags = MOUSEEVENTF_LEFTUP; break;
case 3: input.mi.dwFlags = MOUSEEVENTF_RIGHTDOWN; break;
case 4: input.mi.dwFlags = MOUSEEVENTF_RIGHTUP; break;
}
SendInput(1, &input, sizeof(INPUT));
}

void handleKey(const KeyEvent& ev) {
INPUT input = {0};
input.type = INPUT_KEYBOARD;
input.ki.wVk = ev.vk;
input.ki.dwFlags = ev.down ? 0 : KEYEVENTF_KEYUP;
SendInput(1, &input, sizeof(INPUT));
}

void recvLoop() {
char type;
while (true) {
if (recv(sock, &type, 1, 0) <= 0) break;

    if (type == MSG_SCREEN) {
        auto frame = captureScreen();
        uint32_t len = (uint32_t)frame.size();
        char hdr[5];
        hdr[0] = MSG_FRAME;
        memcpy(hdr + 1, &len, 4);
        sendAll(hdr, 5);
        sendAll((char*)frame.data(), len);
    } else if (type == MSG_MOUSE) {
        MouseEvent ev;
        recvAll((char*)&ev, sizeof(ev));
        handleMouse(ev);
    } else if (type == MSG_KEY) {
        KeyEvent ev;
        recvAll((char*)&ev, sizeof(ev));
        handleKey(ev);
    } else if (type == MSG_FILE_DOWN) {
        uint32_t len;
        recvAll((char*)&len, 4);
        std::string path(len, 0);
        recvAll(&path[0], len);

        std::ifstream f(path, std::ios::binary);
        if (!f) {
            uint32_t zero = 0;
            sendAll((char*)&zero, 4);
            continue;
        }
        f.seekg(0, std::ios::end);
        uint32_t size = (uint32_t)f.tellg();
        f.seekg(0, std::ios::beg);
        sendAll((char*)&size, 4);
        
        std::vector<char> buf(65536);
        while (f.read(buf.data(), buf.size()) || f.gcount()) {
            sendAll(buf.data(), (int)f.gcount());
        }
    } else if (type == MSG_FILE_UP) {
        uint32_t len, size;
        recvAll((char*)&len, 4);
        std::string path(len, 0);
        recvAll(&path[0], len);
        recvAll((char*)&size, 4);
        
        std::ofstream f(path, std::ios::binary);
        std::vector<char> buf(65536);
        uint32_t remaining = size;
        while (remaining > 0) {
            int toRead = std::min((uint32_t)buf.size(), remaining);
            int got = recv(sock, buf.data(), toRead, 0);
            if (got <= 0) break;f.write(buf.data(), got);
            remaining -= got;
        }
    } else if (type == MSG_OPEN) {
        uint32_t len;
        recvAll((char*)&len, 4);
        std::string path(len, 0);
        recvAll(&path[0], len);
        ShellExecuteA(NULL, "open", path.c_str(), NULL, NULL, SW_SHOWNORMAL);
    }
}
}

int main() {
hideConsole();
GdiplusStartupInput gdiIn;
ULONG_PTR gdiToken;
GdiplusStartup(&gdiToken, &gdiIn, NULL);
WSADATA wsa;
WSAStartup(MAKEWORD(2,2), &wsa);
sock = socket(AF_INET, SOCK_STREAM, 0);
sockaddr_in server;
server.sin_family = AF_INET;
server.sin_port = htons(4444);
server.sin_addr.s_addr = inet_addr("127.0.0.1");
while (connect(sock, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
Sleep(3000);
}
recvLoop();
closesocket(sock);
GdiplusShutdown(gdiToken);
WSACleanup();
return 0;
}
