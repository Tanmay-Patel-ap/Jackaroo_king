#pragma once

#include "card.h"
#include <vector>
#include <random>

class Deck {
public:
    Deck();

    void shuffle();
    Card draw();
    void reshuffleDiscard();

    int remaining() const { return static_cast<int>(drawPile_.size()); }

private:
    std::vector<Card> drawPile_;
    std::vector<Card> discardPile_;
    std::mt19937 rng_;
};
