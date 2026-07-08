#pragma once

#include <cstdint>

enum class GameMode : uint8_t {
    Duel1v1,
    TwoVTwo  // Complex 2v2
};

enum class Color : uint8_t {
    Yellow,
    Green,
    Red,
    Blue
};

// Card types (15 functional ranks × 4 copies = 60 cards + 1 Spawn rank per player)
enum class CardId : uint8_t {
    Plus1,     // spawn or move 1
    Plus2,
    Plus3,
    Minus4,    // backward 4
    Plus5,     // any marble 5
    Plus6,
    Split7,    // split 7 between 1-2 marbles
    Plus8,
    Plus9,
    Plus10,    // move 10 or force next discard/skip
    Plus11,
    Plus12,
    Swap,      // swap any two marbles on path
    Plus13,    // spawn or move 13 capture-all
    Discard,   // force next to discard
    Spawn,     // first-round spawn-only card (dealt separately, not in deck)
    Count      // sentinel — always last
};

enum class CellType : uint8_t {
    Normal,
    SafeSq,     // white-border square entry point
    SafeZone,   // colored-border safe lane cell
    Home        // final home slot
};

enum class MarbleState : uint8_t {
    InGraveyard,
    OnTrack,
    InSafeZone,
    AtHome
};

struct MoveResult {
    bool captured   = false;
    bool killed     = false;  // passed-over kills (+13)
    bool reachedHome = false;
    bool extraTurn  = false;
};

struct SplitChoice {
    int steps1 = 0;
    int steps2 = 0;
};
