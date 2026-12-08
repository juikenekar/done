
#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

void goBackN(const vector<int>& data, int windowSize, int lostFrame) {
    int n = data.size();

    int base = 0;              // First unacknowledged frame
    int expectedSeq = 0;       // Next frame expected by receiver
    bool frameLost = false;    // Ensures selected frame is lost only once

    while (base < n) {

        int end = min(base + windowSize, n);

        cout << "\nCurrent Window: ";
        for (int i = base; i < end; i++) {
            cout << i + 1 << " ";
        }
        cout << "\n";

        // Sender transmits all frames in the current window
        for (int i = base; i < end; i++) {

            cout << "\nSending Frame " << i + 1
                 << " (Data: " << data[i] << ")\n";

            // Simulate loss of a selected frame
            if (i + 1 == lostFrame && !frameLost) {
                cout << "Frame " << i + 1 << " LOST!\n";
                frameLost = true;
                continue;
            }

            // Receiver checks the sequence number
            if (i == expectedSeq) {
                cout << "Receiver: Frame " << i + 1
                     << " accepted.\n";

                expectedSeq++;
                cout << "Receiver: ACK " << expectedSeq
                     << " sent.\n";
            }
            else {
                cout << "Receiver: Frame " << i + 1
                     << " discarded (out of order).\n";

                cout << "Receiver: Duplicate ACK "
                     << expectedSeq << " sent.\n";
            }
        }

        // Cumulative ACK for all consecutively received frames
        int ack = expectedSeq;

        cout << "\nSender: Cumulative ACK " << ack
             << " received.\n";

        if (ack > base) {
            base = ack;
            cout << "Sender: Window slides forward.\n";
        }

        // If some frames remain unacknowledged, timeout occurs
        if (base < end) {
            cout << "\nTIMEOUT! ACK not received for all frames.\n";
            cout << "Go-Back-N: Retransmitting all unacknowledged "
                 << "frames from Frame " << base + 1 << ".\n";

            // Next iteration retransmits from the updated base.
        }
    }

    cout << "\nAll frames transmitted successfully!\n";
}


int main() {
    vector<int> data = {1, 0, 1, 1, 0, 1};

    int windowSize;
    int lostFrame;

    cout << "GO-BACK-N SLIDING WINDOW PROTOCOL\n";

    cout << "Data frames: ";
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

    if (lostFrame < 0 || lostFrame > data.size()) {
        cout << "Invalid frame number.\n";
        return 1;
    }

    goBackN(data, windowSize, lostFrame);

    return 0;
}
