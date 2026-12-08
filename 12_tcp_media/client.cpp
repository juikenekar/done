
#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <string>
#include <sstream>
#include <cstdint>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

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

int main() {

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54002);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Connection to server failed.\n";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to TCP Media Transfer Server!\n";

    cout << "\n===== MEDIA FILE TRANSFER =====\n";
    cout << "1. Audio File Transfer\n";
    cout << "2. Video File Transfer\n";
    cout << "Enter your choice: ";

    int choice;
    cin >> choice;

    if (choice != 1 && choice != 2) {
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
uint64_t fileSize = static_cast<uint64_t>(inputFile.tellg());
inputFile.seekg(0, ios::beg);

// Extract filename from path
size_t pos = filePath.find_last_of("\\/");
string filename = (pos == string::npos)
                  ? filePath
                  : filePath.substr(pos + 1);

    if (filename.empty() || filename.find('|') != string::npos ||
        filename.find('\n') != string::npos ||
        filename.find('\r') != string::npos) {
        cout << "Invalid filename.\n";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send filename and file size as header
    string header = filename + "|" + to_string(fileSize) + "\n";

    if (!sendAll(clientSocket, header.c_str(),
                 static_cast<int>(header.size()))) {

        cout << "Failed to send file header.\n";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nSending file: " << filename << endl;
    cout << "File size: " << fileSize << " bytes\n";

    char buffer[4096];
    uint64_t totalSent = 0;

    while (inputFile) {

        inputFile.read(buffer, sizeof(buffer));

        streamsize bytesRead = inputFile.gcount();

        if (bytesRead <= 0)
            break;

        if (!sendAll(clientSocket, buffer,
                     static_cast<int>(bytesRead))) {

            cout << "File transfer failed.\n";

            inputFile.close();
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        totalSent += static_cast<uint64_t>(bytesRead);
    }

    inputFile.close();

    if (totalSent != fileSize) {
        cout << "File transfer incomplete.\n";
    }
    else {
        cout << "\nFile transferred successfully!\n";
        cout << "Total bytes sent: " << totalSent << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
