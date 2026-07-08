#include "card.h"

static int valueForId(CardId id) {
    switch (id) {
        case CardId::Plus1:   return 1;
        case CardId::Plus2:   return 2;
        case CardId::Plus3:   return 3;
        case CardId::Minus4:  return 4;
        case CardId::Plus5:   return 5;
        case CardId::Plus6:   return 6;
        case CardId::Split7:  return 7;
        case CardId::Plus8:   return 8;
        case CardId::Plus9:   return 9;
        case CardId::Plus10:  return 10;
        case CardId::Plus11:  return 11;
        case CardId::Plus12:  return 12;
        case CardId::Swap:    return 0;
        case CardId::Plus13:  return 13;
        case CardId::Discard: return 0;
        case CardId::Spawn:   return 0;
        default:              return 0;
    }
}

Card Card::fromId(CardId id, bool isRed) {
    return {id, valueForId(id), isRed};
}

std::vector<Card> Card::createDeck() {
    std::vector<Card> deck;
    deck.reserve(60);

    for (int id = 0; id < static_cast<int>(CardId::Count); ++id) {
        CardId rank = static_cast<CardId>(id);
        if (rank == CardId::Spawn) continue; // dealt separately, not in deck
        int value = valueForId(rank);
        for (int copy = 0; copy < 2; ++copy) {
            deck.push_back({rank, value, true});
        }
        for (int copy = 0; copy < 2; ++copy) {
            deck.push_back({rank, value, false});
        }
    }
    return deck;
}

bool Card::canSpawn() const {
    return id == CardId::Plus1 || id == CardId::Plus13 || id == CardId::Spawn;
}

bool Card::canSplit() const {
    return id == CardId::Split7;
}

bool Card::canMoveAny() const {
    return id == CardId::Plus5;
}

bool Card::isBackward() const {
    return id == CardId::Minus4;
}

bool Card::canSwap() const {
    return id == CardId::Swap;
}

bool Card::canForceDiscard() const {
    return id == CardId::Plus10 || id == CardId::Discard;
}
