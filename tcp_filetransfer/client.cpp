
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Send all requested bytes
bool sendAll(SOCKET sock, const char* data, int size)
{
    int total = 0;

    while (total < size)
    {
        int n = send(sock, data + total, size - total, 0);

        if (n == SOCKET_ERROR || n == 0)
            return false;

        total += n;
    }

    return true;
}

int main()
{
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    // 1. Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    // 2. Create socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // 3. Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // 4. Connect
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Connection failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

    // 5. Open source file
    ifstream input("sample.txt", ios::binary);

    if (!input)
    {
        cout << "Unable to open sample.txt\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // 6. Calculate file size
    input.seekg(0, ios::end);
    unsigned long long fileSize = input.tellg();
    input.seekg(0, ios::beg);

    cout << "File size: " << fileSize << " bytes\n";

    // 7. Send 20-byte file size header
    ostringstream header;
    header << setw(20) << setfill('0') << fileSize;

    string sizeString = header.str();

    if (!sendAll(clientSocket, sizeString.c_str(), 20))
    {
        cout << "Failed to send file size\n";
        input.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // 8. Read and send file in chunks
    char buffer[1024];
    unsigned long long sent = 0;

    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0)
    {
        int bytes = (int)input.gcount();

        if (!sendAll(clientSocket, buffer, bytes))
        {
            cout << "File transfer failed\n";
            break;
        }

        sent += bytes;
    }

    input.close();

    if (sent == fileSize)
        cout << "File sent successfully!\n";
    else
        cout << "File transfer incomplete.\n";

    cout << "Sent: " << sent << " bytes\n";

    // 9. Close socket
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
