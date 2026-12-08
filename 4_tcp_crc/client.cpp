
#include <iostream>
#include <vector>
#include <string>
#include <winsock2.h>
using namespace std;


// Generate CRC codeword
vector<int> CRC(const vector<int>& data, const vector<int>& divisor) {
    int m = data.size();
    int n = divisor.size();

    // Append n-1 zeros
    vector<int> augmentedData(m + n - 1, 0);

    for (int i = 0; i < m; i++) {
        augmentedData[i] = data[i];
    }

    // Perform modulo-2 division
    for (int i = 0; i < m; i++) {
        if (augmentedData[i] == 1) {
            for (int j = 0; j < n; j++) {
                augmentedData[i + j] ^= divisor[j];
            }
        }
    }

    // Create codeword = data + remainder
    vector<int> codeword = data;

    for (int i = m; i < m + n - 1; i++) {
        codeword.push_back(augmentedData[i]);
    }

    return codeword;
}


// Display binary vector
void display(const vector<int>& bits) {
    for (int bit : bits) {
        cout << bit;
    }
    cout << endl;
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


int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    server.sin_family = AF_INET;
    server.sin_port = htons(54005);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to CRC server.\n";

    int m, n;

    // Input dataword
    cout << "\nEnter number of data bits: ";
    cin >> m;

    if (m <= 0) {
        cout << "Invalid data length.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    vector<int> data(m);

    cout << "Enter data bits: ";

    for (int i = 0; i < m; i++) {
        cin >> data[i];

        if (data[i] != 0 && data[i] != 1) {
            cout << "Invalid binary input.\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }
    }

    // Input divisor
    cout << "Enter number of divisor bits: ";
    cin >> n;

    if (n < 2) {
        cout << "Invalid divisor length.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    vector<int> divisor(n);

    cout << "Enter divisor bits: ";

    for (int i = 0; i < n; i++) {
        cin >> divisor[i];

        if (divisor[i] != 0 && divisor[i] != 1) {
            cout << "Invalid binary input.\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }
    }

    if (divisor[0] != 1 || divisor[n - 1] != 1) {
        cout << "Invalid generator polynomial.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Generate CRC codeword
    vector<int> codeword = CRC(data, divisor);

    cout << "\nOriginal Dataword: ";
    display(data);

    cout << "Generated CRC Codeword: ";
    display(codeword);

    // Convert divisor and codeword into string
    string message;

    for (int bit : divisor) {
        message += to_string(bit);
    }

    message += "|";

    for (int bit : codeword) {
        message += to_string(bit);
    }

    message += '\n';

    // Send data to server
    if (!sendAll(clientSocket, message)) {
        cout << "Data transmission failed.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nCRC Codeword sent to server.\n";

    // Receive server response
    string response;

    if (!recvLine(clientSocket, response)) {
        cout << "No response received from server.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Extract remainder and status
    size_t separator = response.find('|');

    if (separator == string::npos) {
        cout << "Invalid server response.\n";
    }
    else {
        string remainder = response.substr(0, separator);
        string status = response.substr(separator + 1);

        cout << "\nRemainder received from server: ";
        cout << remainder << endl;

        if (status == "NO_ERROR") {
            cout << "Server result: No error detected.\n";
        }
        else {
            cout << "Server result: Error detected in received data.\n";
        }
    }

    // Close socket
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
