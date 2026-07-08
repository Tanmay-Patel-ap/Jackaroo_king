#include "board.h"
#include <cassert>

Board::Board() {
    initTrack();
    initSafeLanes();
    initHomeCells();
}

// ---- Track positions (77 cells, circular) matching HTML ----
// Seg 1: Blue → Yellow  (index 0-19)
// Seg 2: Yellow → Green (index 20-38)
// Seg 3: Green → Red  (index 39-57)
// Seg 4: Red → Blue   (index 58-76)
static const Position kTrackCoords[Board::kTrackSize] = {
    // Seg 1: Blue → Yellow — N5 → NW5(14) → W5 → N4
    {220,470},  //  0  safe-sq Blue entry
    {220,450},  //  1
    {220,430},  //  2
    {220,410},  //  3
    {220,390},  //  4
    {220,370},  //  5
    {206,356},  //  6
    {192,342},  //  7
    {178,328},  //  8
    {164,314},  //  9
    {150,300},  // 10
    {130,300},  // 11
    {110,300},  // 12
    {90,300},   // 13
    {70,300},   // 14
    {50,300},   // 15
    {50,280},   // 16
    {50,260},   // 17
    {50,240},   // 18
    {50,220},   // 19  safe-sq Yellow entry

    // Seg 2: Yellow → Green — E5 → NE5(14) → N5 → E4
    {70,220},   // 20
    {90,220},   // 21
    {110,220},  // 22
    {130,220},  // 23
    {150,220},  // 24
    {164,206},  // 25
    {178,192},  // 26
    {192,178},  // 27
    {206,164},  // 28
    {220,150},  // 29
    {220,130},  // 30
    {220,110},  // 31
    {220,90},   // 32
    {220,70},   // 33
    {220,50},   // 34
    {240,50},   // 35
    {260,50},   // 36
    {280,50},   // 37
    {300,50},   // 38  safe-sq Green entry

    // Seg 3: Green → Red — S5 → SE5(14) → E5 → S4
    {300,70},   // 39
    {300,90},   // 40
    {300,110},  // 41
    {300,130},  // 42
    {300,150},  // 43
    {314,164},  // 44
    {328,178},  // 45
    {342,192},  // 46
    {356,206},  // 47
    {370,220},  // 48
    {390,220},  // 49
    {410,220},  // 50
    {430,220},  // 51
    {450,220},  // 52
    {470,220},  // 53
    {470,240},  // 54
    {470,260},  // 55
    {470,280},  // 56
    {470,300},  // 57  safe-sq Red entry

    // Seg 4: Red → Blue — W5 → SW5(14) → S5 → W4
    {450,300},  // 58
    {430,300},  // 59
    {410,300},  // 60
    {390,300},  // 61
    {370,300},  // 62
    {356,314},  // 63
    {342,328},  // 64
    {328,342},  // 65
    {314,356},  // 66
    {300,370},  // 67
    {300,390},  // 68
    {300,410},  // 69
    {300,430},  // 70
    {300,450},  // 71
    {300,470},  // 72
    {280,470},  // 73
    {260,470},  // 74
    {240,470},  // 75
    {220,470},  // 76  safe-sq Blue entry (same as index 0, loop wrap)
};

// Safe lane positions (4 per color) matching HTML
static const Position kSafeLanePos[4][4] = {
    // Yellow: east from 50,260
    { {70,260}, {90,260}, {110,260}, {130,260} },
    // Green: south from 260,50
    { {260,70}, {260,90}, {260,110}, {260,130} },
    // Red: west from 470,260
    { {450,260}, {430,260}, {410,260}, {390,260} },
    // Blue: north from 260,470
    { {260,450}, {260,430}, {260,410}, {260,390} },
};

// Home cell positions (center of each colored home zone in HTML)
// CSS: .home.tl{top:150;left:80} .home.tr{top:80;right:150}
//      .home.bl{bottom:80;left:150} .home.br{bottom:150;right:80}
// All 50x50, centers computed accordingly.
static const Position kHomePos[4] = {
    {105, 175}, // Yellow  — center of .home.tl (150+25, 80+25)
    {345, 105}, // Green — center of .home.tr (520-150-50+25, 80+25)
    {415, 345}, // Red   — center of .home.br (520-80-50+25, 520-150-50+25)
    {175, 415}, // Blue  — center of .home.bl (150+25, 520-80-50+25)
};

void Board::initTrack() {
    for (int i = 0; i < kTrackSize; ++i) {
        track_[i].pos = kTrackCoords[i];
        track_[i].type = CellType::Normal;
        track_[i].occupantMarbleId = -1;
        track_[i].occupantPlayerId = -1;
    }
    // Mark safe-sq entry points
    track_[0].type  = CellType::SafeSq;  // Blue
    track_[0].safeColor = Color::Blue;
    track_[19].type = CellType::SafeSq;  // Yellow
    track_[19].safeColor = Color::Yellow;
    track_[38].type = CellType::SafeSq;  // Green
    track_[38].safeColor = Color::Green;
    track_[57].type = CellType::SafeSq;  // Red
    track_[57].safeColor = Color::Red;
    track_[76].type = CellType::SafeSq;  // Blue (same as 0)
    track_[76].safeColor = Color::Blue;
}

void Board::initSafeLanes() {
    for (int c = 0; c < 4; ++c) {
        for (int s = 0; s < 4; ++s) {
            safeLanes_[c][s].pos = kSafeLanePos[c][s];
            safeLanes_[c][s].type = CellType::SafeZone;
            safeLanes_[c][s].safeColor = static_cast<Color>(c);
            safeLanes_[c][s].occupantMarbleId = -1;
            safeLanes_[c][s].occupantPlayerId = -1;
        }
    }
}

void Board::initHomeCells() {
    for (int c = 0; c < 4; ++c) {
        homeCells_[c].pos = kHomePos[c];
        homeCells_[c].type = CellType::Home;
        homeCells_[c].safeColor = static_cast<Color>(c);
        homeCells_[c].occupantMarbleId = -1;
        homeCells_[c].occupantPlayerId = -1;
    }
}

const Cell& Board::trackCell(int index) const {
    return track_[index];
}

Cell& Board::trackCell(int index) {
    return track_[index];
}

const Cell& Board::safeCell(Color color, int step) const {
    return safeLanes_[static_cast<int>(color)][step];
}

Cell& Board::safeCell(Color color, int step) {
    return safeLanes_[static_cast<int>(color)][step];
}

const Cell& Board::homeCell(Color color) const {
    return homeCells_[static_cast<int>(color)];
}

Cell& Board::homeCell(Color color) {
    return homeCells_[static_cast<int>(color)];
}

int Board::entryIndex(Color color) {
    switch (color) {
        case Color::Blue:  return 0;
        case Color::Yellow:  return 19;
        case Color::Green: return 38;
        case Color::Red:   return 57;
    }
    return 0;
}

int Board::safeLaneEntry(Color color) {
    // Track index where a marble leaves the loop to enter the safe lane.
    // Yellow: (50,260) = idx 17, Green: (260,50) = idx 36,
    // Blue: (260,470) = idx 74, Red: (470,260) = idx 55
    switch (color) {
        case Color::Yellow:  return 17;
        case Color::Green: return 36;
        case Color::Blue:  return 74;
        case Color::Red:   return 55;
    }
    return 0;
}

int Board::nextTrackIndex(int from, int steps) const {
    return (from + steps) % kTrackSize;
}

int Board::prevTrackIndex(int from, int steps) const {
    return (from - steps + kTrackSize * steps) % kTrackSize;
}

void Board::placeMarble(int cellIndex, int playerId, int marbleId) {
    track_[cellIndex].occupantPlayerId = playerId;
    track_[cellIndex].occupantMarbleId = marbleId;
}

void Board::removeMarble(int cellIndex) {
    track_[cellIndex].occupantPlayerId = -1;
    track_[cellIndex].occupantMarbleId = -1;
}

bool Board::isOccupied(int cellIndex) const {
    return track_[cellIndex].occupantPlayerId >= 0;
}

bool Board::isOccupiedBy(int cellIndex, int playerId) const {
    return track_[cellIndex].occupantPlayerId == playerId;
}

bool Board::hasMarbleBetween(int from, int to, int steps) const {
    // Check if any marble occupies cells between from and from+steps (exclusive of target)
    for (int s = 1; s < steps; ++s) {
        int idx = (from + s) % kTrackSize;
        if (idx < 0) idx += kTrackSize;
        if (track_[idx].occupantPlayerId >= 0) return true;
    }
    return false;
}
