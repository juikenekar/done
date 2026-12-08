
#include <iostream>
#include <vector>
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


// Receive one complete line, preserving incomplete data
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


// Send one frame
bool sendFrame(SOCKET sock, int frameNo, int seqNo,
               int dataBit, int& attempts) {

    attempts++;

    cout << "\nSending Frame " << frameNo << endl;
    cout << "Sequence Number: " << seqNo << endl;
    cout << "Data: " << dataBit << endl;
    cout << "Attempt: " << attempts << endl;

    string message = "FRAME " + to_string(frameNo) + " " +
                     to_string(seqNo) + " " +
                     to_string(attempts) + " " +
                     to_string(dataBit) + "\n";

    return sendAll(sock, message);
}


int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server;

    // Data to be transmitted
    vector<int> data = {1, 0, 1, 1, 0, 1};

    int totalFrames = data.size();
    int windowSize, lostFrame, lostACK;

    cout << "GO-BACK-N CLIENT (SENDER)\n";

    cout << "Data: ";
    for (int bit : data) {
        cout << bit << " ";
    }

    cout << "\nEnter window size: ";
    cin >> windowSize;

    cout << "Enter frame number to simulate loss (0 for none): ";
    cin >> lostFrame;

    cout << "Enter frame number whose ACK should be lost (0 for none): ";
    cin >> lostACK;

    if (windowSize <= 0 || lostFrame < 0 ||
        lostFrame > totalFrames || lostACK < 0 ||
        lostACK > totalFrames) {
        cout << "Invalid input.\n";
        return 1;
    }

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
    server.sin_port = htons(54007);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to Go-Back-N server.\n";

    // Set receive timeout to 2 seconds
    DWORD timeout = 2000;

    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    // Send configuration to server
    string config = "CONFIG " + to_string(totalFrames) + " " +
                    to_string(windowSize) + " " +
                    to_string(lostFrame) + " " +
                    to_string(lostACK) + "\n";

    if (!sendAll(clientSocket, config)) {
        cout << "Configuration transmission failed.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Go-Back-N sender variables
    int base = 0;
    int nextSeq = 0;

    vector<int> attempts(totalFrames, 0);

    string buffer, response;
    bool needRetransmission = false;

    while (base < totalFrames) {

        // If timeout occurred, retransmit all outstanding frames
        if (needRetransmission) {

            cout << "\nTIMEOUT!\n";
            cout << "Go-Back-N: Retransmitting all outstanding "
                 << "frames from Frame " << base + 1 << ".\n";

            for (int i = base; i < nextSeq; i++) {

                if (!sendFrame(clientSocket, i + 1, i,
                               data[i], attempts[i])) {
                    cout << "Retransmission failed.\n";
                    closesocket(clientSocket);
                    WSACleanup();
                    return 1;
                }
            }

            needRetransmission = false;
        }
        else {
            // Send new frames while the window has space
            while (nextSeq < base + windowSize &&
                   nextSeq < totalFrames) {

                if (!sendFrame(clientSocket, nextSeq + 1,
                               nextSeq, data[nextSeq],
                               attempts[nextSeq])) {
                    cout << "Frame transmission failed.\n";
                    closesocket(clientSocket);
                    WSACleanup();
                    return 1;
                }

                nextSeq++;
            }
        }

        int sentUntil = nextSeq;

        cout << "\nSender: Waiting for cumulative ACKs...\n";

        // Receive ACKs until all frames in this batch are acknowledged
        while (base < sentUntil) {

            if (!recvLine(clientSocket, buffer, response)) {

                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT ||
                    error == WSAEWOULDBLOCK) {

                    cout << "Sender: ACK timeout occurred.\n";
                    needRetransmission = true;
                    break;
                }

                cout << "Connection lost while receiving ACK.\n";
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            stringstream ss(response);

            string type;
            int ackNo;

            ss >> type >> ackNo;

            if (ss.fail() || type != "ACK") {
                cout << "Invalid ACK received.\n";
                continue;
            }

            cout << "Sender: Cumulative ACK "
                 << ackNo << " received.\n";

            if (ackNo > base && ackNo <= sentUntil) {
                base = ackNo;

                cout << "Sender: Window moved forward.\n";
                cout << "New base: " << base << endl;
            }
            else {
                cout << "Sender: Duplicate ACK received. "
                     << "Waiting for the required ACK.\n";
            }
        }
    }

    // Tell server that all frames have been acknowledged
    sendAll(clientSocket, "END\n");

    cout << "\nAll frames transmitted successfully!\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
