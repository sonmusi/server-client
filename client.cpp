#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <iostream>
#include <fstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    while (true) {
        SOCKET clientSock = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
        serverAddr.sin_port = htons(9000);

        if (connect(clientSock, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
            std::cerr << "[클라이언트] 서버 연결 실패\n";
            closesocket(clientSock);
            break;
        }

        std::cout << "\n===== 명령 입력 =====\n";
        std::cout << "list  : 파일 목록\n";
        std::cout << "get 파일명 : 파일 가져오기\n";
        std::cout << "exit : 종료\n";
        std::cout << ">> ";

        std::string command;
        std::getline(std::cin, command);

        if (command == "exit") break;

        // 서버로 명령 전송
        send(clientSock, command.c_str(), command.size(), 0);

        // list 명령 처리
        if (command == "list") {
            char buffer[1024];
            int len = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
            buffer[len] = '\0';
            std::cout << "\n[서버 응답]\n" << buffer << "\n";
        }

        // get 파일명 처리
        else if (command.rfind("get ", 0) == 0) {
            std::string filename = command.substr(4);

            std::ofstream outFile(filename, std::ios::binary);
            char buffer[1024];
            int bytesReceived;

            while ((bytesReceived = recv(clientSock, buffer, sizeof(buffer), 0)) > 0) {
                outFile.write(buffer, bytesReceived);
            }

            outFile.close();
            std::cout << "[클라이언트] " << filename << " 다운로드 완료!\n";
        }

        closesocket(clientSock);
    }

    WSACleanup();
    std::cout << "\n[클라이언트 종료]\n";
    return 0;
}
