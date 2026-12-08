
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <string>
#include <iomanip>
#include <sstream>
#include <cstdint>
#include <algorithm>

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
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

    int choice;

    cout << "\n===== TCP COMMUNICATION MENU =====\n";
    cout << "1. Say Hello\n";
    cout << "2. Transfer File\n";
    cout << "Enter your choice: ";
    cin >> choice;

    if (choice == 1) {

        // Operation 1: Say Hello
        char command = 'H';

        string message;
        cin.ignore();

        cout << "Enter message: ";
        getline(cin, message);

        if (message.size() > 4096) {
            cout << "Message too large.\n";
        }
        else {
            uint32_t length =
                htonl((uint32_t)message.size());

            if (sendAll(clientSocket, &command, 1) &&
                sendAll(clientSocket, (char*)&length,
                        sizeof(length)) &&
                sendAll(clientSocket, message.c_str(),
                        (int)message.size())) {

                cout << "Message sent to server.\n";

                uint32_t replyLength;

                if (recvAll(clientSocket,
                            (char*)&replyLength,
                            sizeof(replyLength))) {

                    uint32_t size = ntohl(replyLength);

                    if (size <= 4096) {
                        string reply(size, '\0');

                        if (recvAll(clientSocket,
                                    &reply[0], (int)size)) {
                            cout << "Server: " << reply << endl;
                        }
                    }
                }
            }
            else {
                cout << "Message transmission failed.\n";
            }
        }
    }
    else if (choice == 2) {

        // Operation 2: File Transfer
        char command = 'F';

        ifstream input("sample.txt", ios::binary);

        if (!input) {
            cout << "Cannot open sample.txt.\n";
        }
        else {
            input.seekg(0, ios::end);
            unsigned long long fileSize =
                (unsigned long long)input.tellg();
            input.seekg(0, ios::beg);

            ostringstream header;
            header << setw(20) << setfill('0') << fileSize;
            string sizeHeader = header.str();

            if (sizeHeader.size() != 20 ||
                !sendAll(clientSocket, &command, 1) ||
                !sendAll(clientSocket, sizeHeader.c_str(), 20)) {

                cout << "Failed to send file header.\n";
            }
            else {
                char buffer[1024];
                unsigned long long sent = 0;
                bool success = true;

                while (input.read(buffer, sizeof(buffer)) ||
                       input.gcount() > 0) {

                    int bytes = (int)input.gcount();

                    if (!sendAll(clientSocket, buffer, bytes)) {
                        success = false;
                        break;
                    }

                    sent += bytes;
                }

                if (success && sent == fileSize) {
                    cout << "File sent successfully!\n";
                    cout << "Total bytes sent: " << sent << endl;
                }
                else {
                    cout << "File transfer failed.\n";
                }
            }

            input.close();
        }
    }
    else {
        cout << "Invalid choice.\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
