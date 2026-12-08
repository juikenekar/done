
#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

void selectiveRepeat(const vector<int>& data, int windowSize,
                     int lostFrame, int lostACK) {

    int n = data.size();

    int base = 0;

    // Track frames received by the receiver
    vector<bool> received(n, false);

    // Track ACKs received by the sender
    vector<bool> acknowledged(n, false);

    bool frameLost = false;
    bool ackLost = false;

    while (base < n) {

        int end = min(base + windowSize, n);

        cout << "\n================================\n";
        cout << "Current Window: ";

        for (int i = base; i < end; i++) {
            cout << i + 1 << " ";
        }

        cout << "\n================================\n";

        // Send all frames in the current window
        for (int i = base; i < end; i++) {

            if (acknowledged[i]) {
                continue;
            }

            cout << "\nSending Frame " << i + 1
                 << " (Data: " << data[i] << ")\n";

            // Simulate frame loss
            if (i + 1 == lostFrame && !frameLost) {

                cout << "Frame " << i + 1 << " LOST!\n";

                frameLost = true;
                continue;
            }

            // Receiver accepts or identifies duplicate
            if (!received[i]) {

                received[i] = true;

                cout << "Receiver: Frame " << i + 1
                     << " accepted and buffered.\n";
            }
            else {

                cout << "Receiver: Duplicate Frame "
                     << i + 1 << " received.\n";
            }

            // Simulate ACK loss
            if (i + 1 == lostACK && !ackLost) {

                cout << "ACK for Frame " << i + 1
                     << " LOST!\n";

                ackLost = true;
                continue;
            }

            // Send individual ACK
            cout << "Receiver: ACK " << i + 1
                 << " sent.\n";

            acknowledged[i] = true;
        }

        // Retransmit only unacknowledged frames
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

            cout << "\nTIMEOUT! Retransmitting only "
                 << "unacknowledged frames.\n";

            for (int i = base; i < end; i++) {

                if (acknowledged[i]) {
                    continue;
                }

                cout << "\nRetransmitting Frame "
                     << i + 1 << endl;

                if (!received[i]) {

                    received[i] = true;

                    cout << "Receiver: Frame " << i + 1
                         << " accepted and buffered.\n";
                }
                else {

                    cout << "Receiver: Duplicate Frame "
                         << i + 1 << " received.\n";
                }

                cout << "Receiver: ACK " << i + 1
                     << " sent.\n";

                acknowledged[i] = true;
            }
        }

        // Slide the window forward
        cout << "\nAll frames in current window acknowledged.\n";

        base = end;

        cout << "Sender: Window slides forward.\n";
    }

    cout << "\nAll frames transmitted successfully!\n";
}


int main() {

    vector<int> data = {1, 0, 1, 1, 0, 1};

    int windowSize;
    int lostFrame;
    int lostACK;

    cout << "SELECTIVE REPEAT SLIDING WINDOW PROTOCOL\n";

    cout << "\nData frames: ";

    for (int bit : data) {
        cout << bit << " ";
    }

    cout << "\nEnter window size: ";
    cin >> windowSize;

    if (windowSize <= 0) {
        cout << "Invalid window size.\n";
        return 1;
    }

    cout << "Enter frame number to simulate loss (0 for none): ";
    cin >> lostFrame;

    cout << "Enter frame number whose ACK should be lost (0 for none): ";
    cin >> lostACK;

    if (lostFrame < 0 || lostFrame > data.size() ||
        lostACK < 0 || lostACK > data.size()) {

        cout << "Invalid frame number.\n";
        return 1;
    }

    selectiveRepeat(data, windowSize, lostFrame, lostACK);

    return 0;
}
