#pragma once

#include "types.h"
#include <vector>

struct Card {
    CardId id;
    int    value;   // numeric value (0..13)
    bool   isRed;   // suit

    static std::vector<Card> createDeck();
    static Card fromId(CardId id, bool isRed = true);

    bool canSpawn() const;
    bool canSplit() const;
    bool canMoveAny() const;   // +5
    bool isBackward() const;   // -4
    bool canSwap() const;
    bool canForceDiscard() const;
};
