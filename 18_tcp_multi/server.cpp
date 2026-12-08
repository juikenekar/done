
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <vector>
#include <mutex>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

vector<SOCKET> clients;
mutex clientsMutex;

// Send all bytes of a message
bool sendAll(SOCKET sock, const char* data, int size) {
    int total = 0;

    while (total < size) {
        int sent = send(sock, data + total, size - total, 0);

        if (sent <= 0)
            return false;

        total += sent;
    }

    return true;
}

// Receive one newline-terminated message
bool recvLine(SOCKET sock, string& message) {
    message.clear();
    char ch;

    while (true) {
        int received = recv(sock, &ch, 1, 0);

        if (received <= 0)
            return false;

        if (ch == '\n')
            return true;

        if (ch != '\r')
            message += ch;

        if (message.size() > 4096)
            return false;
    }
}

// Broadcast message to all connected clients
void broadcastMessage(const string& message) {

    string data = message + "\n";

    lock_guard<mutex> lock(clientsMutex);

    for (SOCKET client : clients) {
        sendAll(client, data.c_str(),
                static_cast<int>(data.size()));
    }
}

// Handle an individual client
void handleClient(SOCKET clientSocket) {

    string message;

    while (recvLine(clientSocket, message)) {

        if (message == "/exit")
            break;

        cout << message << endl;

        broadcastMessage(message);
    }

    // Remove disconnected client
    {
        lock_guard<mutex> lock(clientsMutex);

        for (auto it = clients.begin();
             it != clients.end(); ++it) {

            if (*it == clientSocket) {
                clients.erase(it);
                break;
            }
        }
    }

    closesocket(clientSocket);

    cout << "A client disconnected.\n";
}

int main() {

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54003);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Bind failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 5);

    cout << "TCP Multithreaded Chat Server Started!\n";
    cout << "Waiting for clients...\n";

    while (true) {

        SOCKET clientSocket = accept(serverSocket, NULL, NULL);

        if (clientSocket == INVALID_SOCKET)
            continue;

        {
            lock_guard<mutex> lock(clientsMutex);
            clients.push_back(clientSocket);
        }

        cout << "New client connected!\n";

        thread clientThread(handleClient, clientSocket);
        clientThread.detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
