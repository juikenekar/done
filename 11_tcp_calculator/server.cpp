
#include <iostream>
#include <winsock2.h>
#include <string>
#include <sstream>
#include <cmath>
#include <cstring>
#include <cstdio>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const double PI = 3.14159265358979323846;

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

int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54001);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Binding failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 1);

    cout << "Calculator server waiting for client...\n";

    clientSocket = accept(serverSocket, nullptr, nullptr);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    char request[128] = {0};
    char response[128] = {0};

    if (recvAll(clientSocket, request, sizeof(request))) {

        int operation;
        double a, b = 0;

        istringstream input(request);
        input >> operation >> a >> b;

        double result = 0;
        bool valid = true;
        string message;

        switch (operation) {

            // Arithmetic Calculator
            case 1:
                result = a + b;
                message = "Addition";
                break;

            case 2:
                result = a - b;
                message = "Subtraction";
                break;

            case 3:
                result = a * b;
                message = "Multiplication";
                break;

            case 4:
                if (b == 0) {
                    valid = false;
                    message = "Error: Division by zero!";
                } else {
                    result = a / b;
                    message = "Division";
                }
                break;

            // Trigonometry Calculator
            case 5:
                result = sin(a * PI / 180.0);
                message = "Sine";
                break;

            case 6:
                result = cos(a * PI / 180.0);
                message = "Cosine";
                break;

            case 7:
                if (fabs(cos(a * PI / 180.0)) < 1e-12) {
                    valid = false;
                    message = "Error: Tangent is undefined!";
                } else {
                    result = tan(a * PI / 180.0);
                    message = "Tangent";
                }
                break;

            default:
                valid = false;
                message = "Invalid operation!";
        }

        cout << "\nOperation: " << message << endl;

        if (valid) {
            cout << "Result: " << result << endl;

            snprintf(response, sizeof(response),
                     "RESULT: %.10f", result);
        } else {
            cout << message << endl;

            snprintf(response, sizeof(response),
                     "%s", message.c_str());
        }

        sendAll(clientSocket, response, sizeof(response));
        cout << "Result sent to client.\n";
    }
    else {
        cout << "Failed to receive request.\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
