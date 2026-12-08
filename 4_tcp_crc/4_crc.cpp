
#include <iostream>
#include <vector>
using namespace std;


// Generate CRC codeword
vector<int> CRC(const vector<int>& data, const vector<int>& divisor) {
    int m = data.size();
    int n = divisor.size();

    // Append n-1 zeros to the data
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

    // Create codeword = original data + CRC remainder
    vector<int> codeword = data;

    for (int i = m; i < m + n - 1; i++) {
        codeword.push_back(augmentedData[i]);
    }

    return codeword;
}


// Check received data using CRC
vector<int> checkCRC(const vector<int>& receivedData,
                     const vector<int>& divisor) {

    int m = receivedData.size();
    int n = divisor.size();

    vector<int> augmentedData = receivedData;

    // Perform modulo-2 division
    for (int i = 0; i <= m - n; i++) {
        if (augmentedData[i] == 1) {
            for (int j = 0; j < n; j++) {
                augmentedData[i + j] ^= divisor[j];
            }
        }
    }

    // Extract remainder
    vector<int> remainder;

    for (int i = m - n + 1; i < m; i++) {
        remainder.push_back(augmentedData[i]);
    }

    return remainder;
}


// Display binary vector
void display(const vector<int>& bits) {
    for (int bit : bits) {
        cout << bit;
    }
    cout << endl;
}


int main() {
    int n, m;

    // Input dataword
    cout << "Enter number of data bits: ";
    cin >> m;

    if (m <= 0) {
        cout << "Invalid data length.\n";
        return 0;
    }

    vector<int> data(m);

    cout << "Enter data bits: ";

    for (int i = 0; i < m; i++) {
        cin >> data[i];

        if (data[i] != 0 && data[i] != 1) {
            cout << "Invalid input. Enter only 0s and 1s.\n";
            return 0;
        }
    }

    // Input generator polynomial
    cout << "Enter number of divisor bits: ";
    cin >> n;

    if (n < 2 || n > m + n - 1) {
        cout << "Invalid divisor length.\n";
        return 0;
    }

    vector<int> divisor(n);

    cout << "Enter divisor bits: ";

    for (int i = 0; i < n; i++) {
        cin >> divisor[i];

        if (divisor[i] != 0 && divisor[i] != 1) {
            cout << "Invalid input. Enter only 0s and 1s.\n";
            return 0;
        }
    }

    if (divisor[0] != 1 || divisor[n - 1] != 1) {
        cout << "Invalid generator polynomial.\n";
        return 0;
    }

    // Generate CRC codeword
    vector<int> codeword = CRC(data, divisor);

    cout << "\nGenerated CRC Codeword: ";
    display(codeword);


    // Take received codeword as input
    vector<int> receivedData(codeword.size());

    cout << "\nEnter received codeword ("
         << codeword.size() << " bits): ";

    for (int i = 0; i < receivedData.size(); i++) {
        cin >> receivedData[i];

        if (receivedData[i] != 0 && receivedData[i] != 1) {
            cout << "Invalid input. Enter only 0s and 1s.\n";
            return 0;
        }
    }

    // Check received codeword
    vector<int> remainder = checkCRC(receivedData, divisor);

    cout << "\nRemainder after CRC checking: ";
    display(remainder);

    // Check whether remainder is zero
    bool isCorrect = true;

    for (int bit : remainder) {
        if (bit != 0) {
            isCorrect = false;
            break;
        }
    }

    if (isCorrect) {
        cout << "\nNo error detected. Received data is accepted.\n";
    }
    else {
        cout << "\nError detected in received data.\n";
    }

    return 0;
}
