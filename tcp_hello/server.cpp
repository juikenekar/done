
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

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

    // 2. Create TCP socket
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

    // 4. Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Binding failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // 5. Listen for clients
    listen(serverSocket, 5);
    cout << "Server waiting for client...\n";

    // 6. Accept client connection
    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // 7. Receive message
    char buffer[1024] = {0};
    int bytesReceived = recv(clientSocket, buffer,
                             sizeof(buffer) - 1, 0);

    if (bytesReceived > 0)
    {
        buffer[bytesReceived] = '\0';
        cout << "Client: " << buffer << endl;
    }

    // 8. Send reply
    string message = "Hello Client! Message received.";

    send(clientSocket, message.c_str(),
         (int)message.length(), 0);

    cout << "Reply sent to client.\n";

    // 9. Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
