
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <string>
#include <iomanip>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Receive exactly the requested number of bytes
bool recvAll(SOCKET sock, char* data, int size)
{
    int total = 0;

    while (total < size)
    {
        int n = recv(sock, data + total, size - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

int main()
{
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr;

    // 1. Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    // 2. Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // 3. Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // 4. Bind
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Binding failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // 5. Listen
    listen(serverSocket, 5);

    cout << "Server waiting for client...\n";

    // 6. Accept
    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // 7. Receive 20-byte file size header
    char sizeBuffer[20];

    if (!recvAll(clientSocket, sizeBuffer, 20))
    {
        cout << "Failed to receive file size\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string sizeString(sizeBuffer, 20);
    unsigned long long fileSize = stoull(sizeString);

    cout << "File size: " << fileSize << " bytes\n";

    // 8. Open destination file
    ofstream output("received_sample.txt", ios::binary);

    if (!output)
    {
        cout << "Unable to create destination file\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // 9. Receive file in chunks
    char buffer[1024];
    unsigned long long received = 0;

    while (received < fileSize)
    {
        int chunkSize = (int)min(
            (unsigned long long)sizeof(buffer),
            fileSize - received
        );

        int bytes = recv(clientSocket, buffer, chunkSize, 0);

        if (bytes <= 0)
        {
            cout << "File transfer interrupted\n";
            break;
        }

        output.write(buffer, bytes);
        received += bytes;
    }

    output.close();

    if (received == fileSize)
        cout << "File received successfully!\n";
    else
        cout << "Incomplete file received.\n";

    cout << "Received: " << received << " bytes\n";

    // 10. Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
