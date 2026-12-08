
#include <iostream>
#include <vector>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Check and correct received Hamming Code
vector<int> check(vector<int> hammingCode) {
    int m = hammingCode.size();
    int r = 0;

    while ((1 << r) < (m + 1)) r++;

    int errorPos = 0;

    for (int i = 0; i < r; i++) {
        int parityPos = (1 << i);
        int parityValue = 0;

        for (int j = parityPos; j <= m; j++) {
            if (j & parityPos) {
                parityValue ^= hammingCode[j - 1];
            }
        }

        if (parityValue != 0) {
            errorPos += parityPos;
        }
    }

    if (errorPos == 0) {
        cout << "\nNo error detected. Hamming code is correct.\n";
    }
    else if (errorPos <= m) {
        cout << "\nError detected at position: " << errorPos << endl;

        hammingCode[errorPos - 1] ^= 1;

        cout << "Error corrected successfully.\n";
    }
    else {
        cout << "\nInvalid error position. Unable to correct.\n";
    }

    return hammingCode;
}


// Display binary vector
void display(const vector<int>& bits) {
    for (int bit : bits) {
        cout << bit;
    }
    cout << endl;
}


int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;

    sockaddr_in server, client;
    int clientSize = sizeof(client);

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    server.sin_family = AF_INET;
    server.sin_port = htons(54004);
    server.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Binding failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for client
    listen(serverSocket, 1);

    cout << "Server waiting for client...\n";

    // Accept connection
    clientSocket = accept(serverSocket, (sockaddr*)&client, &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully.\n";

    // Receive Hamming code
    string received;
    char buffer[1024];
    int bytesReceived;

    while ((bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        received.append(buffer, bytesReceived);

        if (received.find('\n') != string::npos) {
            break;
        }
    }

    if (bytesReceived <= 0 || received.empty()) {
        cout << "No data received.\n";
    }
    else {
        // Remove newline
        received.erase(received.find('\n'));

        cout << "\nReceived Hamming Code: " << received << endl;

        // Convert string into vector
        vector<int> hammingCode;

        for (char ch : received) {
            if (ch != '0' && ch != '1') {
                cout << "Invalid Hamming code received.\n";
                closesocket(clientSocket);
                closesocket(serverSocket);
                WSACleanup();
                return 1;
            }

            hammingCode.push_back(ch - '0');
        }

        // Check and correct code
        vector<int> correctedCode = check(hammingCode);

        cout << "\nCorrected Hamming Code: ";
        display(correctedCode);

        // Send corrected code back to client
        string response;

        for (int bit : correctedCode) {
            response += to_string(bit);
        }

        response += '\n';

        send(clientSocket, response.c_str(), response.size(), 0);
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
