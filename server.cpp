// server.cpp
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <string>
#include <map>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

struct Client {
    SOCKET sock;
    std::string username;
};

std::vector<Client> clients;
std::mutex clients_mutex;

void broadcast(const std::string& msg, SOCKET sender = INVALID_SOCKET) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (auto& client : clients) {
        if (client.sock != sender) {
            send(client.sock, msg.c_str(), msg.size(), 0);
        }
    }
}

void send_to_user(const std::string& target, const std::string& msg) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (auto& client : clients) {
        if (client.username == target) {
            send(client.sock, msg.c_str(), msg.size(), 0);
            return;
        }
    }
}

void handle_client(SOCKET client_sock) {
    char buffer[BUFFER_SIZE];
    std::string username;

    // Получаем имя пользователя
    int bytes = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes <= 0) {
        closesocket(client_sock);
        return;
    }
    buffer[bytes] = '\0';
    username = std::string(buffer);

    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        clients.push_back({client_sock, username});
    }

    std::string join_msg = "[SERVER] " + username + " joined the chat.\n";
    broadcast(join_msg, client_sock);

    std::cout << "[INFO] User '" << username << "' connected.\n";

    while (true) {
        bytes = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0) break;

        buffer[bytes] = '\0';
        std::string message(buffer);

        // Проверка на личное сообщение: формат "/msg username текст"
        if (message.substr(0, 4) == "/msg") {
            size_t first_space = message.find(' ', 5);
            if (first_space != std::string::npos) {
                std::string target = message.substr(5, first_space - 5);
                std::string private_msg = "[PM from " + username + "] " + message.substr(first_space + 1) + "\n";
                send_to_user(target, private_msg);
                // Подтверждение отправителю
                std::string confirm = "[PM to " + target + "] " + message.substr(first_space + 1) + "\n";
                send(client_sock, confirm.c_str(), confirm.size(), 0);
            } else {
                std::string err = "[SERVER] Invalid /msg format. Use: /msg username message\n";
                send(client_sock, err.c_str(), err.size(), 0);
            }
        } else {
            // Обычное сообщение всем
            std::string full_msg = "[" + username + "] " + message + "\n";
            broadcast(full_msg, client_sock);
        }
    }

    // Удаление клиента
    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        clients.erase(std::remove_if(clients.begin(), clients.end(),
            [client_sock](const Client& c) { return c.sock == client_sock; }),
            clients.end());
    }

    std::string leave_msg = "[SERVER] " + username + " left the chat.\n";
    broadcast(leave_msg);
    std::cout << "[INFO] User '" << username << "' disconnected.\n";
    closesocket(client_sock);
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET server_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed.\n";
        closesocket(server_sock);
        WSACleanup();
        return 1;
    }

    if (listen(server_sock, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Listen failed.\n";
        closesocket(server_sock);
        WSACleanup();
        return 1;
    }

    std::cout << "[SERVER] Chat server started on port " << PORT << "\n";

    while (true) {
        SOCKET client_sock = accept(server_sock, nullptr, nullptr);
        if (client_sock == INVALID_SOCKET) continue;

        std::thread(handle_client, client_sock).detach();
    }

    closesocket(server_sock);
    WSACleanup();
    return 0;
}