#include "deck.h"
#include <algorithm>
#include <chrono>

Deck::Deck()
    : drawPile_(Card::createDeck())
    , rng_(static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()))
{
    shuffle();
}

void Deck::shuffle() {
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
}

Card Deck::draw() {
    if (drawPile_.empty()) {
        reshuffleDiscard();
    }
    if (drawPile_.empty()) return Card{}; // sentinel empty
    Card c = drawPile_.back();
    drawPile_.pop_back();
    return c;
}

void Deck::reshuffleDiscard() {
    drawPile_ = std::move(discardPile_);
    discardPile_.clear();
    shuffle();
}
