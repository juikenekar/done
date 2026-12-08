
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <winsock2.h>
using namespace std;


// Receive one complete line
bool recvLine(SOCKET sock, string& buffer, string& line) {
    while (true) {
        size_t pos = buffer.find('\n');

        if (pos != string::npos) {
            line = buffer.substr(0, pos);
            buffer.erase(0, pos + 1);
            return true;
        }

        char temp[256];

        int bytesReceived = recv(sock, temp, sizeof(temp), 0);

        if (bytesReceived <= 0) {
            return false;
        }

        buffer.append(temp, bytesReceived);
    }
}


// Send complete message
bool sendAll(SOCKET sock, const string& message) {
    int totalSent = 0;
    int length = message.size();

    while (totalSent < length) {
        int bytesSent = send(sock, message.c_str() + totalSent,
                             length - totalSent, 0);

        if (bytesSent <= 0) {
            return false;
        }

        totalSent += bytesSent;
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
    server.sin_port = htons(54008);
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
    if (listen(serverSocket, 1) == SOCKET_ERROR) {
        cout << "Listen failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "SELECTIVE REPEAT SERVER (RECEIVER)\n";
    cout << "Waiting for client...\n";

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

    string buffer, message;
    string command;

    int totalFrames, windowSize, lostFrame, lostACK;

    // Receive configuration
    if (!recvLine(clientSocket, buffer, message)) {
        cout << "Configuration not received.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    stringstream config(message);

    config >> command >> totalFrames >> windowSize
           >> lostFrame >> lostACK;

    if (config.fail() || command != "CONFIG" ||
        totalFrames <= 0 || windowSize <= 0 ||
        lostFrame < 0 || lostFrame > totalFrames ||
        lostACK < 0 || lostACK > totalFrames) {

        cout << "Invalid configuration.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nTotal frames: " << totalFrames;
    cout << "\nWindow size: " << windowSize;
    cout << "\nSimulated lost frame: " << lostFrame;
    cout << "\nSimulated lost ACK: " << lostACK << "\n";

    // Receiver buffer
    vector<bool> received(totalFrames, false);

    bool frameLossDone = false;
    bool ackLossDone = false;

    // Receive frames
    while (recvLine(clientSocket, buffer, message)) {

        if (message == "END") {
            cout << "\nAll frames processed.\n";
            break;
        }

        stringstream ss(message);

        int frameNo, seqNo, attempt, dataBit;

        ss >> command >> frameNo >> seqNo >> attempt >> dataBit;

        if (ss.fail() || command != "FRAME" ||
            frameNo < 1 || frameNo > totalFrames ||
            seqNo != frameNo - 1 ||
            attempt <= 0 ||
            (dataBit != 0 && dataBit != 1)) {

            cout << "Invalid frame received.\n";
            continue;
        }

        int index = frameNo - 1;

        cout << "\n-----------------------------\n";
        cout << "Received Frame: " << frameNo << endl;
        cout << "Sequence Number: " << seqNo << endl;
        cout << "Data: " << dataBit << endl;
        cout << "Attempt: " << attempt << endl;

        // Simulate frame loss on first reception
        if (frameNo == lostFrame && !frameLossDone) {

            frameLossDone = true;

            cout << "Network: Frame " << frameNo
                 << " lost!\n";

            cout << "Receiver: Frame not accepted.\n";

            continue;
        }

        // Accept and buffer frame
        if (!received[index]) {

            received[index] = true;

            cout << "Receiver: Frame " << frameNo
                 << " accepted and buffered.\n";
        }
        else {

            cout << "Receiver: Duplicate Frame "
                 << frameNo << " received.\n";
        }

        // Simulate ACK loss on first ACK attempt
        if (frameNo == lostACK && !ackLossDone) {

            ackLossDone = true;

            cout << "Network: ACK for Frame "
                 << frameNo << " lost!\n";

            cout << "Receiver: ACK not sent.\n";

            continue;
        }

        // Send individual ACK
        string response = "ACK " + to_string(frameNo) + "\n";

        if (!sendAll(clientSocket, response)) {
            cout << "ACK transmission failed.\n";
            break;
        }

        cout << "Receiver: Individual ACK "
             << frameNo << " sent.\n";
    }

    // Display received frames
    cout << "\nReceiver Buffer Status:\n";

    for (int i = 0; i < totalFrames; i++) {
        cout << "Frame " << i + 1 << ": "
             << (received[i] ? "Received" : "Missing")
             << endl;
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
