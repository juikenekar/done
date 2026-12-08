#include <iostream>
#include <vector>
#include <string>
#include <winsock2.h>
using namespace std;


// Check received data using CRC
vector<int> checkCRC(const vector<int>& receivedData,
                     const vector<int>& divisor) {

    int m = receivedData.size();
    int n = divisor.size();

    vector<int> augmentedData = receivedData;

    // Perform modulo-2 division
    for (int i = 0; i <= m - n; i++) {
        if (augmentedData[i] == 1) {
            for (int j = 0; j < n; j++) {
                augmentedData[i + j] ^= divisor[j];
            }
        }
    }

    // Extract remainder
    vector<int> remainder;

    for (int i = m - n + 1; i < m; i++) {
        remainder.push_back(augmentedData[i]);
    }

    return remainder;
}


// Display binary vector
void display(const vector<int>& bits) {
    for (int bit : bits) {
        cout << bit;
    }
    cout << endl;
}


// Receive data until newline
bool recvLine(SOCKET sock, string& received) {
    char ch;

    while (true) {
        int bytesReceived = recv(sock, &ch, 1, 0);

        if (bytesReceived <= 0) {
            return false;
        }

        if (ch == '\n') {
            return true;
        }

        received += ch;
    }
}


// Send all bytes
bool sendAll(SOCKET sock, const string& message) {
    int totalSent = 0;
    int length = message.size();

    while (totalSent < length) {
        int bytesSent = send(sock, message.c_str() + totalSent,
                             length - totalSent, 0);

        if (bytesSent == SOCKET_ERROR || bytesSent == 0) {
            return false;
        }

        totalSent += bytesSent;
    }

    return true;
}


// Convert binary string into vector
bool convertBits(const string& str, vector<int>& bits) {
    if (str.empty()) return false;

    for (char ch : str) {
        if (ch != '0' && ch != '1') {
            return false;
        }

        bits.push_back(ch - '0');
    }

    return true;
}


int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in server, client;

    int clientSize = sizeof(client);

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    server.sin_family = AF_INET;
    server.sin_port = htons(54005);
    server.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&server,
             sizeof(server)) == SOCKET_ERROR) {
        cout << "Binding failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for client
    listen(serverSocket, 1);

    cout << "CRC Server waiting for client...\n";

    // Accept connection
    clientSocket = accept(serverSocket, (sockaddr*)&client,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully.\n";

    // Receive divisor and codeword
    string received;

    if (!recvLine(clientSocket, received)) {
        cout << "Data reception failed.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Separate divisor and codeword
    size_t separator = received.find('|');

    if (separator == string::npos) {
        cout << "Invalid message format.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string divisorString = received.substr(0, separator);
    string codewordString = received.substr(separator + 1);

    vector<int> divisor, receivedData;

    if (!convertBits(divisorString, divisor) ||
        !convertBits(codewordString, receivedData)) {
        cout << "Invalid binary data received.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Validate divisor and codeword
    if (divisor.size() < 2 ||
        divisor.front() != 1 ||
        divisor.back() != 1 ||
        receivedData.size() < divisor.size()) {

        cout << "Invalid divisor or codeword length.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nReceived Divisor: ";
    display(divisor);

    cout << "Received CRC Codeword: ";
    display(receivedData);

    // Check CRC
    vector<int> remainder = checkCRC(receivedData, divisor);

    cout << "Remainder after CRC checking: ";
    display(remainder);

    // Check whether remainder is zero
    bool isCorrect = true;

    for (int bit : remainder) {
        if (bit != 0) {
            isCorrect = false;
            break;
        }
    }

    string status;

    if (isCorrect) {
        cout << "\nNo error detected. Received data is accepted.\n";
        status = "NO_ERROR";
    }
    else {
        cout << "\nError detected in received data.\n";
        status = "ERROR";
    }

    // Send result back to client
    string response;

    for (int bit : remainder) {
        response += to_string(bit);
    }

    response += "|" + status + "\n";

    sendAll(clientSocket, response);

    cout << "\nResult sent to client.\n";

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
