
#include <iostream>
#include <vector>
using namespace std;

// Generate Hamming Code
vector<int> calculateHamming(const vector<int>& data) {
    int m = data.size();
    int r = 0;

    while ((1 << r) < (m + r + 1)) r++;

    vector<int> hammingCode(m + r);

    int j = 0, k = 0;

    // Place parity bits at positions 1, 2, 4, 8, etc.
    // Place data bits in remaining positions
    for (int i = 1; i <= m + r; i++) {
        if (i == (1 << k)) {
            hammingCode[i - 1] = 0;
            k++;
        }
        else {
            hammingCode[i - 1] = data[j];
            j++;
        }
    }

    // Calculate parity bits using even parity
    for (int i = 0; i < r; i++) {
        int parityPos = (1 << i);
        int parityValue = 0;

        for (int j = parityPos; j <= m + r; j++) {
            if (j & parityPos) {
                parityValue ^= hammingCode[j - 1];
            }
        }

        hammingCode[parityPos - 1] = parityValue;
    }

    return hammingCode;
}


// Check and correct received Hamming Code
vector<int> check(vector<int> hammingCode) {
    int m = hammingCode.size();
    int r = 0;

    while ((1 << r) < (m + 1)) r++;

    int errorPos = 0;

    // Calculate syndrome
    for (int i = 0; i < r; i++) {
        int parityPos = (1 << i);
        int parityValue = 0;

        for (int j = parityPos; j <= m; j++) {
            if (j & parityPos) {
                parityValue ^= hammingCode[j - 1];
            }
        }

        if (parityValue != 0) {
            errorPos += parityPos;
        }
    }

    // Check and correct error
    if (errorPos == 0) {
        cout << "\nNo error detected. Hamming code is correct.\n";
    }
    else if (errorPos <= m) {
        cout << "\nError detected at position: " << errorPos << endl;

        // Correct the incorrect bit
        hammingCode[errorPos - 1] ^= 1;

        cout << "Error corrected successfully.\n";
    }
    else {
        cout << "\nInvalid error position. Unable to correct.\n";
    }

    return hammingCode;
}


// Display binary vector
void display(const vector<int>& bits) {
    for (int bit : bits) {
        cout << bit;
    }
    cout << endl;
}


int main() {
    int n;
    cout << "Enter number of data bits: ";
    cin >> n;

    if (n <= 0) {
        cout << "Invalid data length.\n";
        return 0;
    }

    vector<int> data(n);

    cout << "Enter data bits: ";
    for (int i = 0; i < n; i++) {
        cin >> data[i];

        if (data[i] != 0 && data[i] != 1) {
            cout << "Invalid input. Enter only 0s and 1s.\n";
            return 0;
        }
    }

    // Generate Hamming Code
    vector<int> hammingCode = calculateHamming(data);

    cout << "\nGenerated Hamming Code: ";
    display(hammingCode);


    // Take received Hamming Code as input
    vector<int> receivedCode(hammingCode.size());

    cout << "\nEnter received Hamming Code ("
         << hammingCode.size() << " bits): ";

    for (int i = 0; i < receivedCode.size(); i++) {
        cin >> receivedCode[i];

        if (receivedCode[i] != 0 && receivedCode[i] != 1) {
            cout << "Invalid input. Enter only 0s and 1s.\n";
            return 0;
        }
    }

    // Check and correct received code
    vector<int> correctedCode = check(receivedCode);

    cout << "\nCorrected Hamming Code: ";
    display(correctedCode);

    return 0;
}
