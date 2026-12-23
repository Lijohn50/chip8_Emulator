#include<bits/stdc++.h>
#include "chip8.hpp"
#include "chip8.cpp"
using namespace std;

int main(){


    chip8 emulator;
    if(!emulator.loadRom("/home/lee/Projects/chip8/roms/programs/IBM Logo.ch8")){

        cout << "Failed to load ROM" << endl;
        return 1;
    }

    for(int i = 0; i < 20; i++){

        emulator.cycle();
    }
    for (int y = 0; y < 32; y++) {
    for (int x = 0; x < 64; x++) {

        if (emulator.display[y * 64 + x] != 0){

            cout << '#';
        } else{

            cout << ' ';
        }
    }
    cout << '\n';
}
}