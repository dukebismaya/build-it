// Read height and width (1..20), then row clues followed by column clues.
// Each clue is a count followed by positive run lengths; 0 means an empty line.
// Print one solution (# filled, . empty) or IMPOSSIBLE. Search one cell at
// a time, pruning prefixes that leave too little space for unfinished clues.
#include <iostream>
#include <string>
#include <vector>

struct Clue {
    std::vector<int> runs;
    std::vector<int> suffix;  // Total filled cells required from each run onward.
};

struct Progress {
    int index = 0;
    int filled = 0;
};

bool advance(const Clue& clue, Progress& state, bool ink, int spaceLeft) {
    int count = static_cast<int>(clue.runs.size());
    if (ink) {
        if (state.index == count || state.filled == clue.runs[state.index]) return false;
        ++state.filled;
    } else if (state.filled > 0) {
        if (state.filled != clue.runs[state.index]) return false;
        ++state.index;
        state.filled = 0;
    }
    if (state.index == count) return true;
    int separators = count - state.index - 1;
    return clue.suffix[state.index] - state.filled + separators <= spaceLeft;
}

class Puzzle {
public:
    int height, width;
    std::vector<Clue> rows, columns;
    std::vector<Progress> columnState;
    std::vector<std::string> grid;

    Puzzle(int h, int w) : height(h), width(w), rows(h), columns(w),
        columnState(w), grid(h, std::string(w, '.')) {}

    bool solve(int cell, Progress rowState) {
        if (cell == height * width) return true;
        int r = cell / width, c = cell % width;
        Progress original = columnState[c];
        for (bool ink : {false, true}) {
            Progress row = rowState, column = original;
            if (!advance(rows[r], row, ink, width - c - 1) ||
                !advance(columns[c], column, ink, height - r - 1)) continue;
            grid[r][c] = ink ? '#' : '.';
            columnState[c] = column;
            if (solve(cell + 1, c + 1 == width ? Progress{} : row)) return true;
            columnState[c] = original;
        }
        return false;
    }
};

bool readClue(Clue& clue, int length, bool& possible) {
    int count;
    if (!(std::cin >> count) || count < 0) return false;
    if (count > length) possible = false;
    for (int i = 0; i < count; ++i) {
        int run;
        if (!(std::cin >> run) || run < 1) return false;
        if (run > length) possible = false;
        if (possible) clue.runs.push_back(run);
    }
    if (possible) {
        clue.suffix.resize(count + 1);
        for (int i = count - 1; i >= 0; --i) clue.suffix[i] = clue.suffix[i + 1] + clue.runs[i];
        if (clue.suffix[0] + count - 1 > length) possible = false;
    }
    return true;
}

int main() {
    int height, width;
    if (!(std::cin >> height >> width) || height < 1 || height > 20 || width < 1 || width > 20)
        return 1;
    Puzzle puzzle(height, width);
    bool possible = true;
    for (Clue& row : puzzle.rows)
        if (!readClue(row, width, possible)) return 1;
    for (Clue& column : puzzle.columns)
        if (!readClue(column, height, possible)) return 1;
    if (!possible || !puzzle.solve(0, {})) std::cout << "IMPOSSIBLE\n";
    else for (const auto& row : puzzle.grid) std::cout << row << '\n';
}
