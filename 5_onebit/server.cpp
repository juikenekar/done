
#include <iostream>
#include <string>
#include <sstream>
#include <winsock2.h>
using namespace std;


// Receive one complete line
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

    int lostFrame, lostACK;

    cout << "ONE-BIT ARQ SERVER\n";

    cout << "Enter frame number to simulate frame loss (0 for none): ";
    cin >> lostFrame;

    cout << "Enter frame number whose ACK should be lost (0 for none): ";
    cin >> lostACK;

    if (lostFrame < 0 || lostACK < 0 ||
        (lostFrame != 0 && lostFrame == lostACK)) {
        cout << "Invalid loss configuration.\n";
        return 1;
    }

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
    server.sin_port = htons(54006);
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

    cout << "\nServer waiting for client...\n";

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

    int expectedSeq = 0;
    string received;

    // Receive frames until client sends END
    while (recvLine(clientSocket, received)) {

        if (received == "END") {
            cout << "\nAll frames processed.\n";
            break;
        }

        stringstream ss(received);

        string type;
        int frameNo, seqNo, attempt;

        ss >> type >> frameNo >> seqNo >> attempt;

        if (ss.fail() || type != "FRAME" ||
            (seqNo != 0 && seqNo != 1) || attempt <= 0) {
            cout << "Invalid frame received.\n";
            received.clear();
            continue;
        }

        cout << "\n-----------------------------\n";
        cout << "Received Frame: " << frameNo << endl;
        cout << "Sequence Number: " << seqNo << endl;
        cout << "Attempt: " << attempt << endl;

        // Simulate frame loss on first attempt
        if (frameNo == lostFrame && attempt == 1) {
            cout << "Network: Frame " << frameNo
                 << " lost!\n";

            cout << "Receiver: No ACK sent.\n";

            received.clear();
            continue;
        }

        // Check sequence number
        if (seqNo == expectedSeq) {
            cout << "Receiver: Frame accepted successfully.\n";

            expectedSeq = 1 - expectedSeq;
        }
        else {
            cout << "Receiver: Duplicate frame detected.\n";
            cout << "Receiver: Discarding duplicate frame.\n";
        }

        // Simulate ACK loss on first attempt
        if (frameNo == lostACK && attempt == 1) {
            cout << "Network: ACK " << seqNo
                 << " lost!\n";

            cout << "Receiver: ACK not sent.\n";

            received.clear();
            continue;
        }

        // Send acknowledgement
        string response = "ACK|" + to_string(seqNo) + "\n";

        if (!sendAll(clientSocket, response)) {
            cout << "ACK transmission failed.\n";
            break;
        }

        cout << "Receiver: ACK " << seqNo
             << " sent successfully.\n";

        received.clear();
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
