
#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 54003;
const int CHUNK_SIZE = 1024;
const int MAX_RETRIES = 5;
const int TIMEOUT_MS = 2000;

// Wait for a response with a timeout
bool receiveResponse(SOCKET sock, string &response) {

    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(sock, &readSet);

    timeval timeout{};
    timeout.tv_sec = TIMEOUT_MS / 1000;
    timeout.tv_usec = (TIMEOUT_MS % 1000) * 1000;

    int result = select(
        0, &readSet, NULL, NULL, &timeout
    );

    if (result <= 0)
        return false;

    char buffer[256];

    int received = recv(sock, buffer,
                        sizeof(buffer), 0);

    if (received <= 0)
        return false;

    response.assign(buffer, received);
    return true;
}

// Send a datagram and retry if acknowledgement is not received
bool sendReliable(SOCKET sock, const string &packet,
                  const string &expectedResponse) {

    for (int attempt = 1; attempt <= MAX_RETRIES; attempt++) {

        send(sock, packet.c_str(),
             static_cast<int>(packet.size()), 0);

        string response;

        if (receiveResponse(sock, response) &&
            response == expectedResponse) {

            return true;
        }

        cout << "Timeout or incorrect ACK. Retry "
             << attempt << "/" << MAX_RETRIES << endl;
    }

    return false;
}

int main() {

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Set the default destination for UDP send/receive
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "UDP connection setup failed.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "===== UDP FILE TRANSFER =====\n";
    cout << "1. Script File\n";
    cout << "2. Text File\n";
    cout << "3. Audio File\n";
    cout << "4. Video File\n";

    cout << "Enter your choice: ";

    int choice;
    cin >> choice;

    if (choice < 1 || choice > 4) {
        cout << "Invalid choice.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cin.ignore(10000, '\n');

    string filePath;

    cout << "Enter file path: ";
    getline(cin, filePath);

    ifstream inputFile(filePath, ios::binary);

    if (!inputFile) {
        cout << "Unable to open file.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Get file size
    inputFile.seekg(0, ios::end);
    uint64_t fileSize =
        static_cast<uint64_t>(inputFile.tellg());
    inputFile.seekg(0, ios::beg);

    // Extract filename
    size_t pos = filePath.find_last_of("\\/");

    string filename = (pos == string::npos)
                    ? filePath
                    : filePath.substr(pos + 1);

    if (filename.empty() ||
        filename.find('|') != string::npos ||
        filename.find('\n') != string::npos ||
        filename.find('\r') != string::npos) {

        cout << "Invalid filename.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nSelected file: " << filename << endl;
    cout << "File size: " << fileSize << " bytes\n";

    // Send metadata and wait for READY
    string metadata =
        "META|" + filename + "|" + to_string(fileSize);

    cout << "\nSending file information...\n";

    if (!sendReliable(clientSocket, metadata, "READY")) {
        cout << "Server did not acknowledge metadata.\n";
        inputFile.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server is ready to receive the file.\n";

    char dataBuffer[CHUNK_SIZE];
    uint32_t seq = 0;
    uint64_t totalSent = 0;

    while (totalSent < fileSize) {

        inputFile.read(dataBuffer, CHUNK_SIZE);

        streamsize bytesRead = inputFile.gcount();

        if (bytesRead <= 0) {
            cout << "File reading failed.\n";
            inputFile.close();
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        // Construct a datagram with header and data
        string packet =
            "D|" + to_string(seq) + "|" +
            to_string(bytesRead) + "\n";

        packet.append(dataBuffer, bytesRead);

        string expectedACK = "ACK|" + to_string(seq);

        if (!sendReliable(clientSocket, packet, expectedACK)) {

            cout << "\nTransfer failed at packet "
                 << seq << endl;

            inputFile.close();
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        totalSent += static_cast<uint64_t>(bytesRead);
        seq++;

        cout << "\rSent: " << totalSent
             << "/" << fileSize << " bytes"
             << flush;
    }

    inputFile.close();

    cout << "\n\nFile transferred successfully!\n";
    cout << "Total bytes sent: " << totalSent << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
