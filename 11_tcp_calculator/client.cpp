
#include <iostream>
#include <winsock2.h>
#include <string>
#include <sstream>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

bool sendAll(SOCKET sock, const char* data, int size) {
    int sent = 0;

    while (sent < size) {
        int result = send(sock, data + sent,
                          size - sent, 0);

        if (result <= 0)
            return false;

        sent += result;
    }

    return true;
}

bool recvAll(SOCKET sock, char* data, int size) {
    int received = 0;

    while (received < size) {
        int result = recv(sock, data + received,
                          size - received, 0);

        if (result <= 0)
            return false;

        received += result;
    }

    return true;
}

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54001);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to calculator server!\n";

    int category, operation;
    double a, b = 0;

    cout << "\n===== TCP CALCULATOR =====\n";
    cout << "1. Arithmetic Calculator\n";
    cout << "2. Trigonometry Calculator\n";
    cout << "Enter category: ";
    cin >> category;

    if (category == 1) {

        cout << "\n--- ARITHMETIC OPERATIONS ---\n";
        cout << "1. Addition\n";
        cout << "2. Subtraction\n";
        cout << "3. Multiplication\n";
        cout << "4. Division\n";
        cout << "Enter operation: ";
        cin >> operation;

        if (operation < 1 || operation > 4) {
            cout << "Invalid operation.\n";
            closesocket(clientSocket);
            WSACleanup();
            return 0;
        }

        cout << "Enter first number: ";
        cin >> a;

        cout << "Enter second number: ";
        cin >> b;

    }
    else if (category == 2) {

        cout << "\n--- TRIGONOMETRY OPERATIONS ---\n";
        cout << "1. sin(x)\n";
        cout << "2. cos(x)\n";
        cout << "3. tan(x)\n";
        cout << "Enter operation: ";
        cin >> operation;

        if (operation < 1 || operation > 3) {
            cout << "Invalid operation.\n";
            closesocket(clientSocket);
            WSACleanup();
            return 0;
        }

        cout << "Enter angle in degrees: ";
        cin >> a;

        operation += 4;
        b = 0;

    }
    else {
        cout << "Invalid category.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 0;
    }

    // Prepare and send request
    ostringstream requestStream;
    requestStream << operation << " " << a << " " << b;

    string request = requestStream.str();

    char requestBuffer[128] = {0};
    strncpy(requestBuffer, request.c_str(),
            sizeof(requestBuffer) - 1);

    if (sendAll(clientSocket, requestBuffer,
                sizeof(requestBuffer))) {

        cout << "\nRequest sent to server.\n";

        char response[128] = {0};

        if (recvAll(clientSocket, response,
                    sizeof(response))) {

            cout << "Server Response: "
                 << response << endl;
        }
        else {
            cout << "Failed to receive result.\n";
        }
    }
    else {
        cout << "Failed to send request.\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
