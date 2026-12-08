#include<iostream>
#include<string>
using namespace std;


//Unipolar NRZ. 1: HIGH above ref line; 0: LOW at ref line
void unipolarNRZ(string bits){
    cout<<"\n=========== UNIPOLAR NRZ ===========\n";
    cout<<"above: ";
    for(char bit: bits){
        if(bit=='1') cout<<"__";
        else cout<<"  ";
        cout<<" ";
    }
    cout<<"\n";
    cout<<"ref  : ";

    for(char bit: bits){
        if(bit=='0') cout<<"__";
        else cout<<"  ";
        cout<<" ";
    }
    cout<<"\n";
}

//polarNRZ_L. 1: LOW below ref line; 0: HIGH above ref line
void polarNRZ_L(string bits){
    cout<<"\n=========== POLAR NRZ-L ===========\n";
    cout<<"above: ";
    for(char bit: bits){
        if(bit=='0') cout<<"__";
        else cout<<"  ";
        cout<<" ";
    }
    cout<<"\n";
    cout<<"ref  :_____________________________________ \n";
    cout<<"below: ";

    for(char bit: bits){
        if(bit=='1') cout<<"__";
        else cout<<"  ";
        cout<<" ";
    }
    cout<<"\n";
}

//Polar NRZ-Z: 1: transition(change direction); 0: no transition; starts with HIGH
void polarNRZ_z(string bits){
    cout<<"=========== POLAR NRZ-Z ===========\n";
    bool currentHigh=true;
    cout<<"above: ";
    for(char bit: bits){
        if(bit=='1') currentHigh=!currentHigh;
        if(currentHigh) cout<<"__";
        else cout<<"  ";
        cout<<" ";
    }
    cout<<"\n";
    cout<<"ref  :_____________________________________ \n";
    cout<<"below: ";
    currentHigh=true;
    for(char bit: bits){
        if(bit=='1') currentHigh=!currentHigh;
        if(!currentHigh) cout<<"__";
        else cout<<"  ";
        cout<<" ";
    }
    cout<<"\n";
}

//Polar RZ: 1: -|_ above ref line; 0: _|- below ref line; each bit has a transition in the middle

void polarRZ(string bits){
    cout << "\n=========== POLAR RZ ===========\n";

    // Top part
    cout << "above: ";
    for(char bit : bits){
        if(bit == '1')
            cout << "_ ";
        else
            cout << "  ";
    }
    cout << "\n       ";

    for(char bit : bits){
        if(bit == '1')
            cout << "|_";
        else
            cout << "  ";
        cout << " ";
    }
    cout << "\n";

    // Reference line
    cout << "ref  : ";
    for(char bit : bits)
        cout << "---";
    cout << "\n";

    // Bottom part
    cout << "below: ";
    for(char bit : bits){
        if(bit == '0')
            cout << "_ ";
        else
            cout << "  ";
    }
    cout << "\n       ";

    for(char bit : bits){
        if(bit == '0')
            cout << "_|";
        else
            cout << "  ";
        cout << " ";
    }
    cout << "\n";
}


int main(){
    string data;
    cout<<"Enter binary data: ";
    cin>>data;

    polarNRZ_L(data);
    polarNRZ_z(data);

    return 0;
}