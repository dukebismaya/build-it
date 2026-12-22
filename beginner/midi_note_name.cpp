// Read a MIDI note number (0..127). Print its pitch using sharps and C4=60.
// Example: 61 -> C#4.
#include <iostream>

int main() {
    int note;
    if (!(std::cin >> note) || note < 0 || note > 127) return 1;
    const char* names[] = {"C", "C#", "D", "D#", "E", "F",
                           "F#", "G", "G#", "A", "A#", "B"};
    std::cout << names[note % 12] << note / 12 - 1 << '\n';
}
