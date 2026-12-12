@echo off
C:\mingw64\bin\g++.exe client.cpp -o client.exe -lws2_32 -lgdiplus -lshell32 -O2
C:\mingw64\bin\g++.exe server.cpp -o server.exe -lws2_32 -lshell32 -O2
echo BUILD DONE
pause