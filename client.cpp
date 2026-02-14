// client.cpp
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>
#include <windows.h> // Для Sleep()

#pragma comment(lib, "ws2_32.lib")

#define SERVER_IP "127.0.0.1"
#define PORT 8080
#define BUFFER_SIZE 1024

// Функция приёма сообщений (должна быть объявлена до main)
void receive_messages(SOCKET sock) {
    char buffer[BUFFER_SIZE];
    while (true) {
        int bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0) {
            std::cout << "\n[SYSTEM] Connection closed by server.\n";
            break;
        }
        buffer[bytes] = '\0';
        std::cout << "\r" << buffer << std::flush; // \r для корректного отображения при вводе
        std::cout << "You: " << std::flush;        // Восстанавливаем приглашение ввода
    }
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client_sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    
    // Совместимость с разными версиями MinGW
    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) <= 0) {
        // Альтернативный метод для старых версий MinGW
        server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
        if (server_addr.sin_addr.s_addr == INADDR_NONE) {
            std::cerr << "Invalid server IP address.\n";
            closesocket(client_sock);
            WSACleanup();
            return 1;
        }
    }

    if (connect(client_sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Connection failed. Is server running?\n";
        closesocket(client_sock);
        WSACleanup();
        return 1;
    }

    std::cout << "Connected to server at " << SERVER_IP << ":" << PORT << "\n";
    std::cout << "Enter your username: ";
    std::string username;
    std::getline(std::cin, username);
    if (username.empty()) username = "User";

    if (send(client_sock, username.c_str(), username.size(), 0) == SOCKET_ERROR) {
        std::cerr << "Failed to send username.\n";
        closesocket(client_sock);
        WSACleanup();
        return 1;
    }

    // ✅ ПРАВИЛЬНОЕ СОЗДАНИЕ ПОТОКА:
    std::thread recv_thread(receive_messages, client_sock);
    recv_thread.detach();

    // Небольшая пауза для получения приветственного сообщения от сервера
    Sleep(100);

    std::cout << "\n--- Chat started ---\n";
    std::cout << "Commands:\n";
    std::cout << "  /msg <user> <text>  - private message\n";
    std::cout << "  /quit               - exit chat\n";
    std::cout << "---------------------\n\n";

    std::string input;
    while (true) {
        std::cout << "You: " << std::flush;
        std::getline(std::cin, input);

        if (input == "/quit") {
            break;
        }
        if (input.empty()) {
            continue;
        }

        if (send(client_sock, input.c_str(), input.size(), 0) == SOCKET_ERROR) {
            std::cerr << "\n[ERROR] Send failed. Connection lost.\n";
            break;
        }
    }

    closesocket(client_sock);
    WSACleanup();
    std::cout << "\nDisconnected from server. Press Enter to exit...";
    std::cin.get();
    return 0;
}