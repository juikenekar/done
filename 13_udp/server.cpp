
#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 54003;
const int BUFFER_SIZE = 1500;

// Send an acknowledgement to the client
void sendAck(SOCKET sock, sockaddr_in &client,
             int clientLen, const string &message) {

    sendto(sock, message.c_str(),
           static_cast<int>(message.size()), 0,
           (sockaddr*)&client, clientLen);
}

int main() {

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Bind failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP File Transfer Server Started\n";
    cout << "Waiting for client...\n";

    char buffer[BUFFER_SIZE];

    sockaddr_in clientAddr{};
    int clientLen = sizeof(clientAddr);

    // Receive file metadata
    int received = recvfrom(
        serverSocket, buffer, BUFFER_SIZE, 0,
        (sockaddr*)&clientAddr, &clientLen
    );

    if (received <= 0) {
        cout << "Failed to receive metadata.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string metadata(buffer, received);

    // Format: META|filename|filesize
    if (metadata.rfind("META|", 0) != 0) {
        cout << "Invalid metadata.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    size_t separator = metadata.rfind('|');

    if (separator == string::npos || separator <= 5) {
        cout << "Invalid metadata format.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string filename = metadata.substr(5, separator - 5);
    uint64_t fileSize = 0;

    try {
        fileSize = stoull(metadata.substr(separator + 1));
    }
    catch (...) {
        cout << "Invalid file size.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Prevent directory traversal
    if (filename.find('/') != string::npos ||
        filename.find('\\') != string::npos ||
        filename == "." || filename == ".." ||
        filename.empty()) {

        cout << "Invalid filename.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Create received directory if it does not exist
    system("if not exist received mkdir received");

    string outputPath = "received/" + filename;

    ofstream outputFile(outputPath, ios::binary);

    if (!outputFile) {
        cout << "Unable to create output file.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nClient connected!\n";
    cout << "File name: " << filename << endl;
    cout << "File size: " << fileSize << " bytes\n";

    sendAck(serverSocket, clientAddr, clientLen, "READY");

    uint64_t totalReceived = 0;
    uint32_t expectedSeq = 0;

    while (totalReceived < fileSize) {

        clientLen = sizeof(clientAddr);

        received = recvfrom(
            serverSocket, buffer, BUFFER_SIZE, 0,
            (sockaddr*)&clientAddr, &clientLen
        );

        if (received <= 0)
            continue;

        string packet(buffer, received);

        // Client may retransmit metadata if READY was lost
        if (packet.rfind("META|", 0) == 0) {
            sendAck(serverSocket, clientAddr,
                    clientLen, "READY");
            continue;
        }

        // Data packet format: D|sequence|size\n<data>
        size_t newlinePos = packet.find('\n');

        if (newlinePos == string::npos)
            continue;

        string header = packet.substr(0, newlinePos);

        unsigned int seq = 0;
        unsigned int dataSize = 0;

        if (sscanf(header.c_str(), "D|%u|%u",
                   &seq, &dataSize) != 2)
            continue;

        size_t actualDataSize = received - newlinePos - 1;

        if (dataSize != actualDataSize ||
            dataSize > 1024)
            continue;

        if (seq == expectedSeq &&
            totalReceived + dataSize <= fileSize) {

            outputFile.write(
                packet.data() + newlinePos + 1,
                dataSize
            );

            totalReceived += dataSize;
            expectedSeq++;

            cout << "\rReceived: " << totalReceived
                 << "/" << fileSize << " bytes"
                 << flush;
        }

        // Acknowledge the received or duplicate packet
        if (seq < expectedSeq) {
            sendAck(
                serverSocket, clientAddr, clientLen,
                "ACK|" + to_string(seq)
            );
        }
    }

    outputFile.close();

    cout << "\n\nFile received successfully!\n";
    cout << "Saved at: " << outputPath << endl;

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
