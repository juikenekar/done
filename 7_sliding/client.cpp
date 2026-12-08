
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


// Receive one complete line
// Preserves extra data received in the same TCP read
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

    int windowSize;
    int lostFrame;
    int lostACK;

    cout << "SELECTIVE REPEAT CLIENT (SENDER)\n";

    cout << "\nData: ";
    for (int bit : data) {
        cout << bit << " ";
    }

    cout << "\nEnter window size: ";
    cin >> windowSize;

    cout << "Enter frame number to simulate loss (0 for none): ";
    cin >> lostFrame;

    cout << "Enter frame number whose ACK should be lost (0 for none): ";
    cin >> lostACK;

    if (windowSize <= 0 ||
        lostFrame < 0 || lostFrame > totalFrames ||
        lostACK < 0 || lostACK > totalFrames) {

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
    server.sin_port = htons(54008);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR) {

        cout << "Connection failed. Start the server first.\n";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to Selective Repeat server.\n";

    // Set receive timeout to 2 seconds
    DWORD timeout = 2000;

    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    // Send configuration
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

    // Sender acknowledgement tracking
    vector<bool> acknowledged(totalFrames, false);

    // Track number of attempts for each frame
    vector<int> attempts(totalFrames, 0);

    int base = 0;

    string buffer, response;

    const int MAX_ATTEMPTS = 5;

    // Selective Repeat transmission
    while (base < totalFrames) {

        int end = min(base + windowSize, totalFrames);

        cout << "\n================================\n";
        cout << "Current Window: ";

        for (int i = base; i < end; i++) {
            cout << i + 1 << " ";
        }

        cout << "\n================================\n";

        // Send all frames that have not been sent yet
        for (int i = base; i < end; i++) {

            if (acknowledged[i]) {
                continue;
            }

            if (attempts[i] == 0) {

                if (!sendFrame(clientSocket, i + 1, i,
                               data[i], attempts[i])) {

                    cout << "Frame transmission failed.\n";

                    closesocket(clientSocket);
                    WSACleanup();
                    return 1;
                }
            }
        }

        // Wait for individual acknowledgements
        while (true) {

            bool allAcknowledged = true;

            for (int i = base; i < end; i++) {
                if (!acknowledged[i]) {
                    allAcknowledged = false;
                    break;
                }
            }

            if (allAcknowledged) {
                break;
            }

            if (!recvLine(clientSocket, buffer, response)) {

                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT ||
                    error == WSAEWOULDBLOCK) {

                    cout << "\nTIMEOUT!\n";
                    cout << "Sender: Retransmitting only "
                         << "unacknowledged frames.\n";

                    for (int i = base; i < end; i++) {

                        if (acknowledged[i]) {
                            continue;
                        }

                        if (attempts[i] >= MAX_ATTEMPTS) {

                            cout << "Maximum attempts reached for "
                                 << "Frame " << i + 1 << ".\n";

                            sendAll(clientSocket, "END\n");

                            closesocket(clientSocket);
                            WSACleanup();
                            return 1;
                        }

                        if (!sendFrame(clientSocket, i + 1, i,
                                       data[i], attempts[i])) {

                            cout << "Retransmission failed.\n";

                            closesocket(clientSocket);
                            WSACleanup();
                            return 1;
                        }
                    }

                    continue;
                }

                cout << "Connection lost while receiving ACK.\n";

                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            // Process individual ACK
            stringstream ss(response);

            string type;
            int ackNo;

            ss >> type >> ackNo;

            if (ss.fail() || type != "ACK" ||
                ackNo < 1 || ackNo > totalFrames) {

                cout << "Invalid ACK received.\n";
                continue;
            }

            cout << "\nSender: ACK " << ackNo
                 << " received.\n";

            int index = ackNo - 1;

            if (index >= base && index < end) {

                if (!acknowledged[index]) {

                    acknowledged[index] = true;

                    cout << "Sender: Frame " << ackNo
                         << " acknowledged.\n";
                }
                else {
                    cout << "Sender: Duplicate ACK "
                         << ackNo << " received.\n";
                }
            }
            else {
                cout << "Sender: ACK outside current window.\n";
            }
        }

        // Slide window forward
        cout << "\nAll frames in current window acknowledged.\n";

        base = end;

        cout << "Sender: Window slides forward.\n";
    }

    // Inform server that transmission is complete
    sendAll(clientSocket, "END\n");

    cout << "\nAll frames transmitted successfully!\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
