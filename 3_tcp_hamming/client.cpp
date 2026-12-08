
#include <iostream>
#include <vector>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Generate Hamming Code
vector<int> calculateHamming(const vector<int>& data) {
    int m = data.size();
    int r = 0;

    while ((1 << r) < (m + r + 1)) r++;

    vector<int> hammingCode(m + r);

    int j = 0, k = 0;

    for (int i = 1; i <= m + r; i++) {
        if (i == (1 << k)) {
            hammingCode[i - 1] = 0;
            k++;
        }
        else {
            hammingCode[i - 1] = data[j];
            j++;
        }
    }

    // Calculate parity bits using even parity
    for (int i = 0; i < r; i++) {
        int parityPos = (1 << i);
        int parityValue = 0;

        for (int j = parityPos; j <= m + r; j++) {
            if (j & parityPos) {
                parityValue ^= hammingCode[j - 1];
            }
        }

        hammingCode[parityPos - 1] = parityValue;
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
    SOCKET clientSocket;
    sockaddr_in server;

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Server address
    server.sin_family = AF_INET;
    server.sin_port = htons(54004);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed. Make sure the server is running.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server.\n";

    // Take dataword input
    int n;

    cout << "Enter number of data bits: ";
    cin >> n;

    if (n <= 0) {
        cout << "Invalid data length.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    vector<int> data(n);

    cout << "Enter data bits: ";

    for (int i = 0; i < n; i++) {
        cin >> data[i];

        if (data[i] != 0 && data[i] != 1) {
            cout << "Invalid input. Enter only 0s and 1s.\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }
    }

    // Generate Hamming Code
    vector<int> hammingCode = calculateHamming(data);

    cout << "\nGenerated Hamming Code: ";
    display(hammingCode);

    // Convert codeword into string
    string message;

    for (int bit : hammingCode) {
        message += to_string(bit);
    }

    message += '\n';

    // Send Hamming Code to server
    send(clientSocket, message.c_str(), message.size(), 0);

    cout << "\nHamming Code sent to server.\n";

    // Receive corrected code from server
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
        cout << "No response received from server.\n";
    }
    else {
        received.erase(received.find('\n'));

        cout << "\nCorrected Hamming Code received from server: ";
        cout << received << endl;
    }

    // Close connection
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
