#pragma once

#include "types.h"
#include "position.h"

struct Marble {
    int          id = 0;       // 0-3 within a player
    Color        color = Color::Blue;
    MarbleState  state = MarbleState::InGraveyard;
    int          trackIndex = -1;   // cell index on track (0-76) when OnTrack
    int          safeZoneStep = -1; // 0-3 when InSafeZone

    bool isOnBoard() const {
        return state == MarbleState::OnTrack || state == MarbleState::InSafeZone;
    }

    bool isAtHome() const {
        return state == MarbleState::AtHome;
    }

    bool isInGraveyard() const {
        return state == MarbleState::InGraveyard;
    }
};
