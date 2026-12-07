#define _WINSOCK_DEPRECATED_NO_WARNINGS // Чтобы VS не ругался на inet_ntoa

#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdio>

// Говорим линковщику Visual Studio подключить библиотеку ws2_32.lib
#pragma comment(lib, "ws2_32.lib")

static void serveClient(SOCKET clientFd) {
    char buf[4096];
    while (true) {
        // В Windows recv возвращает int
        int n = recv(clientFd, buf, sizeof(buf), 0);

        if (n > 0) {
            std::cout.write(buf, n);
            std::cout.flush();

            int sent = 0;
            while (sent < n) {
                // В Windows send возвращает int, флаг MSG_NOSIGNAL не нужен
                int s = send(clientFd, buf + sent, n - sent, 0);
                if (s == SOCKET_ERROR) {
                    std::cout << "send failed: " << WSAGetLastError() << "\n";
                    return;
                }
                sent += s;
            }
        }
        else if (n == 0) {
            std::cout << "Client disconnected.\n";
            return;
        }
        else {
            std::cout << "recv failed: " << WSAGetLastError() << "\n";
            return;
        }
    }
}

int main() {
    // 1. Инициализация Winsock (обязательно для Windows)
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cout << "WSAStartup failed.\n";
        return 1;
    }

    // 2. Создание сокета
    SOCKET serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd == INVALID_SOCKET) {
        std::cout << "socket failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    // 3. Настройка SO_REUSEADDR
    int opt = 1;
    if (setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt)) == SOCKET_ERROR) {
        std::cout << "setsockopt failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    // 4. Заполнение структуры адреса
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(5555);

    // 5. Bind
    if (bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cout << "bind failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    // 6. Listen
    if (listen(serverFd, SOMAXCONN) == SOCKET_ERROR) {
        std::cout << "listen failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    std::cout << "Listening on 5555...\n";

    // 7. Главный цикл accept
    while (true) {
        sockaddr_in clientAddr{};
        int clientLen = sizeof(clientAddr); // В Windows используется int, а не socklen_t

        SOCKET clientFd = accept(serverFd,
            reinterpret_cast<sockaddr*>(&clientAddr),
            &clientLen);

        if (clientFd == INVALID_SOCKET) {
            std::cout << "accept failed: " << WSAGetLastError() << "\n";
            break;
        }

        // Вывод IP-адреса клиента
        char* ip = inet_ntoa(clientAddr.sin_addr);
        std::cout << "Client connected: " << ip
            << ":" << ntohs(clientAddr.sin_port) << "\n";

        serveClient(clientFd);
        closesocket(clientFd); // В Windows закрываем так!
    }

    // 8. Очистка
    closesocket(serverFd);
    WSACleanup();
    return 0;
}