#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

#pragma comment(lib, "ws2_32.lib")

namespace fs = std::filesystem;

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(9000);

    bind(serverSock, (SOCKADDR*)&serverAddr, sizeof(serverAddr));
    listen(serverSock, 5);

    std::cout << "[서버] 클라이언트 접속 대기...\n";

    while (true) {
        sockaddr_in clientAddr;
        int clientAddrSize = sizeof(clientAddr);
        SOCKET clientSock = accept(serverSock, (SOCKADDR*)&clientAddr, &clientAddrSize);

        std::cout << "[서버] 클라이언트 연결됨!\n";

        char command[256];
        int recvLen = recv(clientSock, command, sizeof(command) - 1, 0);
        if (recvLen <= 0) {
            closesocket(clientSock);
            continue;
        }

        command[recvLen] = '\0';
        std::string cmdStr(command);
        std::cout << "[서버] 받은 명령 : " << cmdStr << "\n";

        // LIST
        if (cmdStr == "list") {
            std::string fileList = "";

            for (auto& p : fs::directory_iterator(fs::current_path())) {
                if (p.path().extension() == ".txt" ||
                    p.path().extension() == ".png")
                {
                    fileList += p.path().filename().string() + "\n";
                }
            }

            if (fileList.empty())
                fileList = "파일 없음\n";

            send(clientSock, fileList.c_str(), fileList.size(), 0);

            std::cout << "[서버] 목록 전송 완료\n";
        }

        // GET
        else if (cmdStr.rfind("get ", 0) == 0) {
            std::string filename = cmdStr.substr(4);

            std::ifstream file(filename, std::ios::binary);
            if (!file) {
                std::string err = "ERROR: 파일 없음";
                send(clientSock, err.c_str(), err.size(), 0);
            }
            else {
                char buffer[1024];
                while (!file.eof()) {
                    file.read(buffer, sizeof(buffer));
                    int bytesRead = file.gcount();
                    send(clientSock, buffer, bytesRead, 0);
                }
                std::cout << "[서버] " << filename << " 전송 완료!\n";
            }
        }

        else {
            const char* msg = "ERROR: 잘못된 명령";
            send(clientSock, msg, strlen(msg), 0);
        }

        closesocket(clientSock);
        std::cout << "[서버] 클라이언트 연결 종료. 다음 접속 대기...\n";
    }

    closesocket(serverSock);
    WSACleanup();
    return 0;
}
