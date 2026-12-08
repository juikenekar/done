
#include <iostream>
using namespace std;


// Simulate sending a frame
void sendFrame(int frameNo, int seqNo) {
    cout << "\nSender: Sending Frame " << frameNo
         << " with Sequence Number " << seqNo << endl;
}


// Simulate receiving a frame
void receiveFrame(int frameNo, int seqNo, int& expectedSeq) {

    if (seqNo == expectedSeq) {
        cout << "Receiver: Frame " << frameNo
             << " received successfully." << endl;

        cout << "Receiver: Accepting Frame " << frameNo << endl;

        expectedSeq = 1 - expectedSeq;
    }
    else {
        cout << "Receiver: Duplicate frame detected."
             << " Discarding Frame " << frameNo << endl;
    }

    cout << "Receiver: Sending ACK " << seqNo << endl;
}


// Simulate One-Bit ARQ
void stopAndWait(int totalFrames, int lostFrame, int lostACK) {

    int seqNo = 0;
    int expectedSeq = 0;

    for (int i = 1; i <= totalFrames; i++) {

        bool acknowledged = false;
        int attempts = 0;

        while (!acknowledged) {

            attempts++;

            cout << "\n-----------------------------";
            cout << "\nAttempt " << attempts
                 << " for Frame " << i << endl;

            // Sender transmits frame
            sendFrame(i, seqNo);

            // Simulate frame loss
            if (i == lostFrame && attempts == 1) {
                cout << "Network: Frame " << i
                     << " lost!" << endl;

                cout << "Sender: Timeout occurred."
                     << " Retransmitting frame..." << endl;

                continue;
            }

            // Receiver processes frame
            receiveFrame(i, seqNo, expectedSeq);

            // Simulate ACK loss
            if (i == lostACK && attempts == 1) {
                cout << "Network: ACK " << seqNo
                     << " lost!" << endl;

                cout << "Sender: Timeout occurred."
                     << " Retransmitting frame..." << endl;

                continue;
            }

            // Sender receives ACK
            cout << "Sender: ACK " << seqNo
                 << " received successfully." << endl;

            acknowledged = true;

            cout << "Sender: Frame " << i
                 << " transmission completed." << endl;
        }

        // Alternate sequence number
        seqNo = 1 - seqNo;
    }

    cout << "\nAll frames transmitted successfully!" << endl;
}


int main() {

    int totalFrames;
    int lostFrame, lostACK;

    cout << "ONE-BIT SLIDING WINDOW ARQ SIMULATION\n";

    cout << "\nEnter total number of frames: ";
    cin >> totalFrames;

    if (totalFrames <= 0) {
        cout << "Invalid number of frames.\n";
        return 0;
    }

    cout << "Enter frame number to simulate frame loss (0 for none): ";
    cin >> lostFrame;

    cout << "Enter frame number whose ACK should be lost (0 for none): ";
    cin >> lostACK;

    if (lostFrame < 0 || lostFrame > totalFrames ||
        lostACK < 0 || lostACK > totalFrames) {
        cout << "Invalid frame number.\n";
        return 0;
    }

    stopAndWait(totalFrames, lostFrame, lostACK);

    return 0;
}
