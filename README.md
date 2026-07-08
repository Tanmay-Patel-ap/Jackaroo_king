# Jackaroo King

C++17 card-and-marble board game engine with a WebSocket multiplayer server and HTML5 Canvas web client.

## Condensed Design Summary

4-player team race game (Blue+Green vs Red+Yellow). Each player controls 4 marbles. Goal: move all marbles from graveyard → 77-cell circular track → colored safe lane (4 cells) → home.

**Deck:** 15 ranks (Plus1–Plus13, Swap, Discard) × 4 copies = 60 cards. 4-card hand, redeal 4 when all hands empty.

**Card actions:**
- Plus1–Plus13: move forward N steps (Plus1/Plus13 also spawn). Minus4 moves backward 4.
- Plus5: move *any* marble (own or opponent) 5 forward.
- Split7: split 7 steps between 1–2 marbles (min 1 each).
- Plus10: move 10 *or* force next player to discard a card of their choice.
- Swap: swap any two marbles (not in safe zone or home).
- Plus13 King sweep: captures *all* marbles in path — no blocking applies.
- Discard: force next player to discard a card of their choice.

**Key rules:**
- No valid move → discard a card of choice.
- Blocking: cannot pass through any marble. Safe lane entry blocked if occupied.
- Capture: land on opponent marble → send to graveyard + extra turn.
- Home entry: exact count only → extra turn.

## Project Structure

```
zakaru_king/
├── server/                         ← C++ engine + WebSocket server
│   ├── include/
│   │   ├── types.h                 ← enums: Color, CardId, MarbleState, ...
│   │   ├── card.h                  ← 15 ranks, deck creation, ability queries
│   │   ├── deck.h                  ← shuffled deck, draw
│   │   ├── board.h                 ← 77-cell track, safe lanes, homes, entry indices
│   │   ├── marble.h                ← state machine: Graveyard→OnTrack→InSafeZone→AtHome
│   │   ├── player.h                ← 4 marbles, card hand
│   │   ├── rule_engine.h           ← validation and execution
│   │   ├── turn_manager.h          ← cyclic turns, extra-turn
│   │   ├── game.h                  ← orchestrator: playCard, playForceDiscard, discardCard
│   │   └── room_manager.h          ← room CRUD, player management, game lifecycle
│   ├── src/
│   │   ├── card.cpp, deck.cpp, board.cpp, player.cpp
│   │   ├── rule_engine.cpp         ← +13 sweep, blocking, capture, safe lane walk
│   │   ├── turn_manager.cpp, game.cpp
│   │   ├── room_manager.cpp        ← 6-digit codes, team assignment, password validation
│   │   └── main.cpp                ← crow WebSocket server on port 8080
│   ├── tests/
│   │   └── test_all.cpp            ← 54 unit tests (GTest)
│   ├── third_party/
│   │   ├── crow_all.h              ← Crow v1.3.3 amalgamated header
│   │   ├── json.hpp                ← nlohmann/json v3.12.0
│   │   └── asio/                   ← standalone ASIO headers
│   ├── build/                      ← CMake output
│   └── CMakeLists.txt
├── client/
│   ├── index.html                  ← entry point (34 lines, loads split files)
│   ├── css/
│   │   └── jackaroo.css            ← all styles
│   ├── js/
│   │   ├── jackaroo.state.js       ← global mutable state
│   │   ├── jackaroo.constants.js   ← game constants (CARD_NAMES, TRACK_POS, ...)
│   │   ├── jackaroo.engine.js      ← core game logic (createGame, isValidMove, applyMove)
│   │   ├── jackaroo.renderer.js    ← canvas drawing and UI rendering
│   │   ├── jackaroo.input.js       ← user interaction handlers
│   │   ├── jackaroo.multiplayer.js ← WebSocket lobby, overrides
│   │   └── jackaroo.main.js        ← entry point
│   ├── jackaroo_board.html         ← static board reference
│   └── favicon.ico
└── deep-research-report.md         ← full game spec and design analysis
```

## Server Architecture

| Component | Role |
|-----------|------|
| `crow_all.h` | C++ HTTP/WebSocket framework (Crow v1.3.3) |
| `json.hpp` | JSON serialization (nlohmann/json) |
| `asio/` | Networking library (standalone ASIO) |
| `room_manager.h/cpp` | In-memory room system: 6-digit codes, team-based color assignment (alternating Green→Yellow→Blue→Red), password validation, game lifecycle |
| `main.cpp` | WebSocket message router with `requireField`/`requireNonEmpty`/`requireInt` validators |

### Room Protocol

| Message | Direction | Purpose |
|---------|-----------|---------|
| `create_room` | Client→Server | Room name, password, type (1v1/2v2), player name → returns 6-digit code |
| `join_room` | Client→Server | Room code + password + player name → joins room |
| `get_room_info` | Client→Server | Lookup room name/type by code (for join dialog) |
| `set_ready` / `start_game` | Client→Server | Ready up / host starts game |
| `play_card` / `discard_card` / `play_force_discard` | Client→Server | Game actions (server-authoritative validation) |
| `room_created` / `joined` / `room_info` | Server→Client | Room state broadcast |
| `game_state` | Server→Client | Per-player filtered game state (own hand visible) |

## Client Architecture

The web client is split into 7 JS modules loaded in dependency order:

| File | Depends On | Provides |
|------|-----------|----------|
| `jackaroo.state.js` | — | Global vars (`state`, `canvas`, `selectedCardIdx`, `mpState`, `ws`, ...) |
| `jackaroo.constants.js` | — | `CARD_NAMES`, `CARD_IDS`, `COLOR_NAMES`, `TRACK_POS`, `SAFE_LANE_POS`, `HOMES` |
| `jackaroo.engine.js` | state, constants | `createGame`, `isValidMove`, `applyMove`, `executeSpawn`, `executeSwap`, `viableCount`, `autoPlay` |
| `jackaroo.renderer.js` | state, constants, engine | `render`, `drawBoard`, `drawHand`, `drawTurnIndicator`, `setMsg`, `showActions` |
| `jackaroo.input.js` | state, constants, engine, renderer | `clickCard`, `canvasClick`, `handleMarbleSelected`, `finishTurn`, `startGame` |
| `jackaroo.multiplayer.js` | state, constants, engine, renderer, input | `wsConnect`, dialogs, waiting room, overrides of `finishTurn`/`handleMarbleSelected`/`clickCard`/`autoPlay` |
| `jackaroo.main.js` | multiplayer | Calls `wsConnect()` on page load |

### Multiplayer Function Overrides

`jackaroo.multiplayer.js` wraps the originals from `jackaroo.input.js`:

| Original | Override | Multiplayer behavior |
|----------|----------|---------------------|
| `finishTurn` | Sends `get_state` to server | Server handles turn advancement |
| `handleMarbleSelected` | Sends `play_card` to server | Server validates and executes |
| `clickCard` | Sends `play_card`/`discard_card`/`play_force_discard` | Server-authoritative flow |
| `autoPlay` | Sends `play_card` vs `discard_card` | Server handles single-viable-target auto-play |

## Build & Run

### Server

Requires: CMake 3.16+, GCC 15+, GTest 1.17+.

```bash
cd server
cmake -B build
cmake --build build
# Run server (default port 8080):
./build/jackaroo_server.exe
```

### Tests

```bash
cd server/build
./jackaroo_tests.exe              # 54 unit tests
```

### Web Client

Open `client/index.html` in any modern browser.

## Room System

- **Create Room**: Dialog asks for player name, room type (1v1 or 2v2), room name, optional password
- **Join Room**: Enter 6-digit code + password + player name
- **Waiting Room**: Shows two team tables (Blue+Green vs Red+Yellow) with player names, ready status, and star indicator for host
- **Color assignment**: Alternates teams — Green (T1), Yellow (T2), Blue (T1), Red (T2)
- **1v1 mode**: 2 players (Green vs Yellow), 2 slots total
- **2v2 mode**: 4 players (Green+Blue vs Yellow+Red), 4 slots total
- **Start**: Host clicks Start when all connected players are ready

## Board Coordinates

| Item | Value |
|------|-------|
| Board canvas | 520×520 px (center 260,260) |
| Track cells | 77 positions (x range 50–470, y range 50–470) |
| Entry indices | Blue=0, Yellow=19, Green=38, Red=57 |
| Safe entry indices | Yellow=17, Green=36, Red=55, Blue=74 |
| Home zone centers | Yellow=(105,175), Green=(345,105), Red=(415,345), Blue=(175,415) |
| Marble slot offsets | ±10.5 px in 2×2 grid from home center |
| Safe lane positions | Yellow x:70–130,y:260; Green x:260,y:70–130; Red x:390–450,y:260; Blue x:260,y:390–450 |

Track positions are hardcoded in `board.cpp` and `jackaroo.constants.js` (matching `jackaroo_board.html`).

## Dependencies

- **Server**: C++17, CMake 3.16+, GCC 15+, GTest 1.17+, Crow v1.3.3, nlohmann/json v3.12.0, standalone ASIO
- **Web client**: any modern browser (zero external dependencies)
