
#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <string>
#include <sstream>
#include <cstdint>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Receive exactly the requested number of bytes
bool recvAll(SOCKET sock, char* data, int size) {
    int total = 0;

    while (total < size) {
        int received = recv(sock, data + total, size - total, 0);

        if (received <= 0)
            return false;

        total += received;
    }

    return true;
}

// Send exactly the requested number of bytes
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

// Receive a header ending with newline
bool recvLine(SOCKET sock, string& line) {
    line.clear();
    char ch;

    while (true) {
        if (!recvAll(sock, &ch, 1))
            return false;

        if (ch == '\n')
            break;

        line += ch;

        if (line.size() > 512)
            return false;
    }

    return true;
}

int main() {

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54002);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr,
         sizeof(serverAddr));

    listen(serverSocket, 5);

    cout << "TCP Media File Transfer Server\n";
    cout << "Waiting for client connection...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully!\n";

    // Receive filename and file size
    string header;

    if (!recvLine(clientSocket, header)) {
        cout << "Failed to receive file header.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    size_t separator = header.rfind('|');

    if (separator == string::npos) {
        cout << "Invalid file header.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string filename = header.substr(0, separator);
    uint64_t fileSize;

    try {
        fileSize = stoull(header.substr(separator + 1));
    }
    catch (...) {
        cout << "Invalid file size.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Keep only the filename, not any supplied path
    size_t slash = filename.find_last_of("\\/");
    if (slash != string::npos)
        filename = filename.substr(slash + 1);

    if (filename.empty() || filename == "." ||
        filename == ".." || filename.find('|') != string::npos) {
        cout << "Invalid filename.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

  system("if not exist received mkdir received");

    string outputPath = "received/" + filename;

    ofstream outputFile(outputPath, ios::binary);

    if (!outputFile) {
        cout << "Cannot create output file.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nReceiving file: " << filename << endl;
    cout << "File size: " << fileSize << " bytes\n";

    char buffer[4096];
    uint64_t remaining = fileSize;

    while (remaining > 0) {

        int chunkSize = static_cast<int>(
            min(remaining, static_cast<uint64_t>(sizeof(buffer)))
        );

        if (!recvAll(clientSocket, buffer, chunkSize)) {
            cout << "File transfer interrupted.\n";
            outputFile.close();
            closesocket(clientSocket);
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }

        outputFile.write(buffer, chunkSize);
        remaining -= chunkSize;
    }

    outputFile.close();

    cout << "\nFile received successfully!\n";
    cout << "Saved at: " << outputPath << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
