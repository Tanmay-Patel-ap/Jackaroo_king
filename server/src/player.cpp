#include "player.h"
#include <algorithm>

Player::Player(int id, Color color, const std::string& name)
    : id_(id), color_(color), name_(name)
{
    for (int i = 0; i < 4; ++i) {
        marbles_[i].id = i;
        marbles_[i].color = color;
        marbles_[i].state = MarbleState::InGraveyard;
    }
}

Marble& Player::marble(int idx) {
    return marbles_[idx];
}

const Marble& Player::marble(int idx) const {
    return marbles_[idx];
}

int Player::marblesInGraveyard() const {
    int count = 0;
    for (auto& m : marbles_) {
        if (m.state == MarbleState::InGraveyard) ++count;
    }
    return count;
}

int Player::marblesAtHome() const {
    int count = 0;
    for (auto& m : marbles_) {
        if (m.state == MarbleState::AtHome) ++count;
    }
    return count;
}

bool Player::allMarblesAtHome() const {
    return marblesAtHome() == 4;
}

bool Player::hasMarbleOnTrack() const {
    for (auto& m : marbles_) {
        if (m.state == MarbleState::OnTrack || m.state == MarbleState::InSafeZone) return true;
    }
    return false;
}

void Player::addToHand(const Card& c) {
    hand_.push_back(c);
}

void Player::removeFromHand(CardId id) {
    auto it = std::find_if(hand_.begin(), hand_.end(),
                           [id](const Card& c) { return c.id == id; });
    if (it != hand_.end()) {
        hand_.erase(it);
    }
}

bool Player::hasCard(CardId id) const {
    return std::any_of(hand_.begin(), hand_.end(),
                       [id](const Card& c) { return c.id == id; });
}

std::vector<int> Player::onTrackMarbleIds() const {
    std::vector<int> ids;
    for (int i = 0; i < 4; ++i) {
        if (marbles_[i].state == MarbleState::OnTrack ||
            marbles_[i].state == MarbleState::InSafeZone) {
            ids.push_back(i);
        }
    }
    return ids;
}
