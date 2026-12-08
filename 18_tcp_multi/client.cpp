
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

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

// Continuously receive messages from server
void receiveMessages(SOCKET sock) {

    string message;

    while (recvLine(sock, message)) {
        cout << "\n" << message << endl;
        cout << "You: ";
        cout.flush();
    }

    cout << "\nDisconnected from server.\n";
}

int main() {

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54003);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Connection failed.\n";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Chat Server!\n";

    string username;

    cout << "Enter your name: ";
    getline(cin, username);

    // Start receiving thread
    thread receiver(receiveMessages, clientSocket);

    cout << "\nChat started. Type /exit to leave.\n";

    string message;

    while (true) {

        cout << "You: ";
        getline(cin, message);

        if (message == "/exit") {
            string exitMessage = "/exit\n";

            sendAll(clientSocket, exitMessage.c_str(),
                    static_cast<int>(exitMessage.size()));

            break;
        }

        string fullMessage = username + ": " + message + "\n";

        if (!sendAll(clientSocket, fullMessage.c_str(),
                     static_cast<int>(fullMessage.size()))) {
            cout << "Message could not be sent.\n";
            break;
        }
    }

    // Stop both directions of communication
    shutdown(clientSocket, SD_BOTH);

    if (receiver.joinable())
        receiver.join();

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
