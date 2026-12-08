
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <string>
#include <iomanip>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdint>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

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
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Binding failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 1);

    cout << "Server waiting for client...\n";

    clientSocket = accept(serverSocket, nullptr, nullptr);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // Receive operation command
    char command;

    if (!recvAll(clientSocket, &command, 1)) {
        cout << "Failed to receive command.\n";
    }
    else if (command == 'H') {

        // Operation 1: Say Hello
        uint32_t networkLength;

        if (recvAll(clientSocket,
                    (char*)&networkLength,
                    sizeof(networkLength))) {

            uint32_t length = ntohl(networkLength);

            if (length > 4096) {
                cout << "Message too large.\n";
            }
            else {
                vector<char> buffer(length + 1, '\0');

                if (recvAll(clientSocket, buffer.data(),
                            (int)length)) {

                    cout << "Client: " << buffer.data() << endl;

                    string reply = "Hello Client! Message received.";

                    uint32_t replyLength =
                        htonl((uint32_t)reply.size());

                    sendAll(clientSocket,
                            (char*)&replyLength,
                            sizeof(replyLength));

                    sendAll(clientSocket, reply.c_str(),
                            (int)reply.size());

                    cout << "Reply sent to client.\n";
                }
            }
        }
    }
    else if (command == 'F') {

        // Operation 2: File Transfer
        char sizeHeader[20];

        if (recvAll(clientSocket, sizeHeader, 20)) {

            unsigned long long fileSize = 0;

            try {
                fileSize = stoull(string(sizeHeader, 20));
            }
            catch (...) {
                cout << "Invalid file size header.\n";
                fileSize = 0;
            }

            if (fileSize > 100ULL * 1024 * 1024) {
                cout << "File exceeds 100 MB limit.\n";
            }
            else {
                ofstream output("received_sample.txt",
                                ios::binary);

                if (!output) {
                    cout << "Cannot create output file.\n";
                }
                else {
                    char buffer[1024];
                    unsigned long long received = 0;

                    while (received < fileSize) {
                        int chunkSize =
                            (int)min(1024ULL,
                                     fileSize - received);

                        if (!recvAll(clientSocket, buffer,
                                     chunkSize)) {
                            break;
                        }

                        output.write(buffer, chunkSize);
                        received += chunkSize;
                    }

                    output.close();

                    if (received == fileSize) {
                        cout << "File received successfully!\n";
                        cout << "Total bytes received: "
                             << received << endl;
                    }
                    else {
                        cout << "File transfer incomplete.\n";
                    }
                }
            }
        }
    }
    else {
        cout << "Unknown operation.\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
