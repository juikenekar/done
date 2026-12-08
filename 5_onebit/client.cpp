
#include <iostream>
#include <string>
#include <sstream>
#include <winsock2.h>
using namespace std;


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
    server.sin_port = htons(54006);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to ARQ server.\n";

    // Set receive timeout to 2 seconds
    DWORD timeout = 2000;

    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    int totalFrames;

    cout << "\nEnter total number of frames: ";
    cin >> totalFrames;

    if (totalFrames <= 0) {
        cout << "Invalid number of frames.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    int seqNo = 0;
    const int MAX_ATTEMPTS = 5;

    // Send frames using Stop-and-Wait ARQ
    for (int i = 1; i <= totalFrames; i++) {

        bool acknowledged = false;
        int attempts = 0;

        while (!acknowledged && attempts < MAX_ATTEMPTS) {

            attempts++;

            cout << "\n-----------------------------\n";
            cout << "Sending Frame: " << i << endl;
            cout << "Sequence Number: " << seqNo << endl;
            cout << "Attempt: " << attempts << endl;

            // Prepare frame message
            string message = "FRAME " + to_string(i) + " " +
                             to_string(seqNo) + " " +
                             to_string(attempts) + "\n";

            // Send frame
            if (!sendAll(clientSocket, message)) {
                cout << "Frame transmission failed.\n";
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            cout << "Sender: Frame " << i
                 << " sent. Waiting for ACK...\n";

            // Receive acknowledgement
            string response;

            if (!recvLine(clientSocket, response)) {
                cout << "Sender: Timeout occurred. "
                     << "Retransmitting frame...\n";
                continue;
            }

            // Extract ACK information
            stringstream ss(response);

            string type;
            int ackNo;

            ss >> type >> ackNo;

            if (!ss.fail() && type == "ACK" && ackNo == seqNo) {

                cout << "Sender: ACK " << ackNo
                     << " received successfully.\n";

                cout << "Sender: Frame " << i
                     << " transmission completed.\n";

                acknowledged = true;
            }
            else {
                cout << "Sender: Invalid ACK received. "
                     << "Retransmitting frame...\n";
            }
        }

        if (!acknowledged) {
            cout << "\nMaximum retransmission attempts reached.\n";
            cout << "Frame " << i << " transmission failed.\n";
            break;
        }

        // Alternate sequence number
        seqNo = 1 - seqNo;
    }

    // Inform server that transmission is finished
    sendAll(clientSocket, "END\n");

    cout << "\nTransmission process completed.\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
