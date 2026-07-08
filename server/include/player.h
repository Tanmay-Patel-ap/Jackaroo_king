#pragma once

#include "types.h"
#include "marble.h"
#include "card.h"
#include <array>
#include <vector>
#include <string>

class Player {
public:
    Player(int id, Color color, const std::string& name);

    int id() const { return id_; }
    Color color() const { return color_; }
    const std::string& name() const { return name_; }

    Marble& marble(int idx);
    const Marble& marble(int idx) const;
    int marblesInGraveyard() const;
    int marblesAtHome() const;
    bool allMarblesAtHome() const;
    bool hasMarbleOnTrack() const;

    const std::vector<Card>& hand() const { return hand_; }
    void addToHand(const Card& c);
    void removeFromHand(CardId id);
    int  handSize() const { return static_cast<int>(hand_.size()); }
    bool hasCard(CardId id) const;

    // Returns marbles that are on track (excluding graveyard, home, safe zone)
    std::vector<int> onTrackMarbleIds() const;

private:
    int id_;
    Color color_;
    std::string name_;
    std::array<Marble, 4> marbles_;
    std::vector<Card> hand_;
};
