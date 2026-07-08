let state = null;
let canvas, ctx;
let selectedCardIdx = -1;
let selectedMarbleId = -1;
let phase = 'select';
let forceDiscardTarget = -1;
let splitFirstMarble = -1;

let ws = null;
let mpState = { roomCode: '', playerId: -1, players: [], gameActive: false };
let wsReconnectTimer = null;
let wsReconnectAttempts = 0;
const WS_URL = 'ws://localhost:8080/ws';
let wsConnectionTimeout = null;
let cardPlayedForDiscard = -1;
