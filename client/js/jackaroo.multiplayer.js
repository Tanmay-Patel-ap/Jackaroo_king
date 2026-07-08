// ---- Dialog management ----
function openCreateRoomDialog() {
  document.getElementById('dialogOverlay').style.display = 'flex';
  document.getElementById('createRoomDialog').style.display = 'block';
  document.getElementById('joinRoomDialog').style.display = 'none';
  document.getElementById('modeSelect').style.display = 'none';
}

function openJoinRoomDialog() {
  document.getElementById('dialogOverlay').style.display = 'flex';
  document.getElementById('createRoomDialog').style.display = 'none';
  document.getElementById('joinRoomDialog').style.display = 'block';
  document.getElementById('joinRoomCode').value = '';
  document.getElementById('joinRoomPassword').value = '';
  document.getElementById('joinPlayerName').value = 'Player';
  document.getElementById('joinRoomInfo').style.display = 'none';
  document.getElementById('modeSelect').style.display = 'none';
}

function closeDialog(e) {
  if (e && e.target !== document.getElementById('dialogOverlay') && e.target.closest('.dialog') !== null) return;
  document.getElementById('dialogOverlay').style.display = 'none';
  document.getElementById('createRoomDialog').style.display = 'none';
  document.getElementById('joinRoomDialog').style.display = 'none';
  document.getElementById('modeSelect').style.display = 'flex';
}

function updateRoomTypeUI() {}

function submitCreateRoom() {
  const name = document.getElementById('createRoomName').value.trim() || 'Unnamed Room';
  const password = document.getElementById('createRoomPassword').value;
  const roomType = document.querySelector('input[name="roomType"]:checked').value;
  const playerName = document.getElementById('createPlayerName').value.trim() || 'Player';

  if (playerName.length > 20) { setMsg('Name too long (max 20 chars)'); return; }

  if (!ws || ws.readyState !== WebSocket.OPEN) {
    wsReconnectAttempts = 0;
    wsConnect();
    document.getElementById('lobbyMsg').textContent = 'Connecting to server...';
    return;
  }

  closeDialog(null);
  document.getElementById('lobbyMsg').textContent = '';
  showWaitingRoom();

  wsSend({type: 'create_room', player_name: playerName, room_name: name, password: password, room_type: roomType});
}

function submitJoinRoom() {
  const code = document.getElementById('joinRoomCode').value.trim().toUpperCase();
  const password = document.getElementById('joinRoomPassword').value;
  const playerName = document.getElementById('joinPlayerName').value.trim() || 'Player';

  if (!code || code.length !== 6) {
    document.getElementById('joinRoomInfo').textContent = 'Enter a 6-digit room code';
    document.getElementById('joinRoomInfo').style.display = 'block';
    return;
  }
  if (playerName.length > 20) { setMsg('Name too long (max 20 chars)'); return; }

  if (!ws || ws.readyState !== WebSocket.OPEN) {
    wsReconnectAttempts = 0;
    wsConnect();
    setTimeout(function() { submitJoinRoom(); }, 1500);
    return;
  }

  closeDialog(null);
  document.getElementById('lobbyMsg').textContent = '';
  showWaitingRoom();

  wsSend({type: 'join_room', room_code: code, player_name: playerName, password: password});
}

function lookupRoom() {
  const code = document.getElementById('joinRoomCode').value.trim().toUpperCase();
  if (code.length === 6 && ws && ws.readyState === WebSocket.OPEN) {
    wsSend({type: 'get_room_info', room_code: code});
  }
}

function showWaitingRoom() {
  document.getElementById('modeSelect').style.display = 'none';
  document.getElementById('dialogOverlay').style.display = 'none';
  document.getElementById('lobby').style.display = 'flex';
  document.getElementById('boardCanvas').style.display = 'none';
  document.getElementById('turnIndicator').style.display = 'none';
  document.getElementById('handArea').style.display = 'none';
  document.getElementById('actions').style.display = 'none';
  document.getElementById('backToLobby').style.display = 'none';
  document.getElementById('roomCodeDisplay').textContent = '------';
  document.getElementById('roomNameDisplay').textContent = '';
  document.getElementById('roomModeDisplay').textContent = '';
  document.getElementById('roomPasswordDisplay').textContent = '';
  document.getElementById('lobbyActions').innerHTML = '';
  document.getElementById('lobbyMsg').textContent = '';
  ['Green','Blue','Yellow','Red'].forEach(function(c) {
    document.getElementById('player' + c).textContent = 'Waiting...';
    document.getElementById('player' + c).className = 'player-cell';
    document.getElementById('status' + c).textContent = '';
    document.getElementById('status' + c).className = 'status-cell';
  });
}

function showLocal() {
  document.getElementById('lobby').style.display = 'none';
  document.getElementById('modeSelect').style.display = 'flex';
}

function wsConnect() {
  if (wsReconnectTimer) { clearTimeout(wsReconnectTimer); wsReconnectTimer = null; }
  document.getElementById('wsStatus').textContent = 'Connecting...';
  try {
    ws = new WebSocket(WS_URL);
  } catch(e) {
    document.getElementById('wsStatus').textContent = 'Connection failed';
    scheduleReconnect();
    return;
  }
  wsConnectionTimeout = setTimeout(function() {
    if (ws && ws.readyState === WebSocket.CONNECTING) {
      ws.close();
      document.getElementById('wsStatus').textContent = 'Connection timeout';
      scheduleReconnect();
    }
  }, 5000);
  ws.onopen = function() {
    wsReconnectAttempts = 0;
    wsConnectionTimeout = null;
    document.getElementById('wsStatus').textContent = 'Connected';
    if (mpState.roomCode && mpState.playerId >= 0) {
      setMsg('Reconnected to server');
    }
  };
  ws.onclose = function(ev) {
    if (wsConnectionTimeout) { clearTimeout(wsConnectionTimeout); wsConnectionTimeout = null; }
    document.getElementById('wsStatus').textContent = 'Disconnected (code: ' + ev.code + ')';
    ws = null;
    if (mpState.gameActive) {
      setMsg('Connection lost! Trying to reconnect...');
    }
    scheduleReconnect();
  };
  ws.onerror = function() {
    document.getElementById('wsStatus').textContent = 'Connection error';
  };
  ws.onmessage = function(ev) {
    try {
      const msg = JSON.parse(ev.data);
      handleWsMessage(msg);
    } catch(e) {
      console.error('WS message parse error:', e);
    }
  };
}

function scheduleReconnect() {
  if (wsReconnectTimer) clearTimeout(wsReconnectTimer);
  wsReconnectAttempts++;
  const delay = Math.min(1000 * Math.pow(2, wsReconnectAttempts - 1), 30000);
  document.getElementById('wsStatus').textContent = 'Reconnecting in ' + (delay/1000).toFixed(0) + 's (attempt ' + wsReconnectAttempts + ')';
  wsReconnectTimer = setTimeout(wsConnect, delay);
}

function wsSend(obj) {
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send(JSON.stringify(obj));
  } else if (mpState.gameActive) {
    setMsg('Cannot send: not connected to server');
  }
}

function setReady() {
  const readyBtn = document.getElementById('readyBtn');
  const isReady = readyBtn && readyBtn.dataset.ready === 'true';
  wsSend({type: 'set_ready', ready: !isReady});
}

function startMultiplayerGame() {
  wsSend({type: 'start_game'});
  document.getElementById('lobbyMsg').textContent = 'Starting game...';
}

function leaveGame() {
  if (mpState.gameActive) {
    wsSend({type: 'leave_room'});
  }
  mpState = {roomCode: '', playerId: -1, players: [], gameActive: false};
  showWaitingRoom();
  document.getElementById('lobby').style.display = 'none';
  document.getElementById('modeSelect').style.display = 'flex';
}

function handleWsMessage(msg) {
  switch (msg.type) {
    case 'room_created':
    case 'joined':
      mpState.roomCode = msg.room_code;
      mpState.playerId = msg.player_id;
      mpState.players = msg.players || [];
      updateWaitingRoomUI(msg);
      break;

    case 'room_info':
      mpState.roomCode = msg.room_code;
      mpState.players = msg.players || [];
      updateWaitingRoomUI(msg);
      break;

    case 'room_info_lookup':
      if (msg.room_name) {
        document.getElementById('joinRoomInfo').textContent = msg.room_name + ' (' + msg.room_type + ')';
        document.getElementById('joinRoomInfo').style.display = 'block';
      } else {
        document.getElementById('joinRoomInfo').style.display = 'none';
      }
      break;

    case 'player_joined':
      break;

    case 'player_left':
      if (mpState.gameActive) {
        setMsg('A player disconnected');
      }
      break;

    case 'left_room':
      mpState = {roomCode: '', playerId: -1, players: [], gameActive: false};
      setMsg('Left the room');
      document.getElementById('lobby').style.display = 'none';
      document.getElementById('modeSelect').style.display = 'flex';
      break;

    case 'error':
      document.getElementById('lobbyMsg').textContent = msg.message || 'Error';
      setMsg(msg.message || 'Error');
      break;

    case 'game_state':
      if (!msg.state) { setMsg('Received empty game state'); break; }
      if (msg.state.error) { setMsg('Server error: ' + msg.state.error); break; }
      mpState.gameActive = true;
      state = msg.state;
      canvas = document.getElementById('boardCanvas');
      canvas.style.display = 'block';
      document.getElementById('turnIndicator').style.display = '';
      document.getElementById('handArea').style.display = 'flex';
      document.getElementById('actions').style.display = '';
      document.getElementById('lobby').style.display = 'none';
      document.getElementById('backToLobby').style.display = '';
      document.getElementById('modeSelect').style.display = 'none';
      document.getElementById('dialogOverlay').style.display = 'none';
      if (!ctx) {
        ctx = canvas.getContext('2d');
        canvas.onclick = canvasClick;
      }
      if (state.game_over) {
        const winner = state.winner >= 0 ? COLOR_NAMES[state.players[state.winner].color] : 'Unknown';
        setMsg(winner + ' WINS!');
        document.getElementById('turnIndicator').textContent = 'Game Over';
        const area = document.getElementById('handArea');
        area.innerHTML = '';
        showActions('<button onclick="showWaitingRoom()" class="secondary">Back to Lobby</button>');
        drawBoard(state);
        return;
      }
      if (!state.players || !state.board) {
        setMsg('Invalid game state from server');
        return;
      }
      selectedCardIdx = -1;
      selectedMarbleId = -1;
      phase = 'select';
      forceDiscardTarget = -1;
      splitFirstMarble = -1;
      render();
      setMsg(COLOR_NAMES[state.players[state.turn].color] + "'s turn");
      break;

    default:
      console.warn('Unknown message type:', msg.type);
  }
}

function updateWaitingRoomUI(msg) {
  const players = msg.players || mpState.players;
  const roomCode = msg.room_code || mpState.roomCode;
  mpState.players = players;
  mpState.roomCode = roomCode;

  document.getElementById('roomCodeDisplay').textContent = roomCode;
  document.getElementById('roomNameDisplay').textContent = msg.room_name || '';
  document.getElementById('roomModeDisplay').textContent = (msg.room_type === '2v2' ? '2v2 (4 players)' : '1v1 (2 players)') || '';
  const pwDisplay = msg.password || '';
  document.getElementById('roomPasswordDisplay').textContent = pwDisplay ? '****' : '(none)';

  // Reset all slots
  const slotOrder = ['Green', 'Yellow', 'Blue', 'Red'];
  var slots = {};
  slotOrder.forEach(function(c) {
    slots[c] = null;
  });

  // Fill from connected players
  var hostIdVal = msg.host_id;
  players.forEach(function(p) {
    if (!p.connected) return;
    var colorName = '';
    if (p.color === 0) colorName = 'Yellow';
    else if (p.color === 1) colorName = 'Green';
    else if (p.color === 2) colorName = 'Red';
    else if (p.color === 3) colorName = 'Blue';
    slots[colorName] = {name: p.name, id: p.id, ready: p.ready, isHost: p.id === hostIdVal, isMe: p.id === mpState.playerId};
  });

  // Render team tables
  slotOrder.forEach(function(c) {
    var s = slots[c];
    var el = document.getElementById('player' + c);
    var statusEl = document.getElementById('status' + c);
    if (s) {
      var nameDisplay = s.name;
      if (s.isMe) nameDisplay += ' (you)';
      if (s.isHost) nameDisplay += ' ★';
      el.textContent = nameDisplay;
      el.className = 'player-cell';
      statusEl.textContent = s.ready ? '✓' : '...';
      statusEl.className = 'status-cell ' + (s.ready ? 'status-ready' : 'status-waiting');
    } else {
      el.textContent = 'Waiting...';
      el.className = 'player-cell';
      statusEl.textContent = '';
      statusEl.className = 'status-cell';
    }
  });

  // Build action buttons
  var myPlayer = null;
  for (var i = 0; i < players.length; i++) {
    if (players[i].id === mpState.playerId) { myPlayer = players[i]; break; }
  }
  var isReady = myPlayer && myPlayer.ready;
  var isHost = mpState.playerId === hostIdVal;

  var actionsDiv = document.getElementById('lobbyActions');
  if (msg.game_started) {
    actionsDiv.innerHTML = '<span style="opacity:.7">Game starting...</span>';
    return;
  }

  var html = '';
  html += '<button id="readyBtn" data-ready="' + (isReady ? 'true' : 'false') + '" onclick="setReady()" style="background:' + (isReady ? '#8b3a3a' : '#4a7c3f') + '">' + (isReady ? 'Unready' : 'Ready') + '</button>';

  if (isHost) {
    var connectedPlayers = 0;
    var allReady = true;
    for (var j = 0; j < players.length; j++) {
      if (players[j].connected) {
        connectedPlayers++;
        if (!players[j].ready) allReady = false;
      }
    }
    if (connectedPlayers >= 2 && allReady) {
      html += '<button onclick="startMultiplayerGame()" style="background:#2d8a3e;font-weight:bold">Start Game</button>';
    } else if (connectedPlayers < 2) {
      html += '<span style="font-size:12px;opacity:.7">Need at least 2 players</span>';
    }
  }

  html += '<button onclick="leaveGame()" class="secondary" style="background:#555;color:#fff">Leave Room</button>';
  actionsDiv.innerHTML = html;
  document.getElementById('lobbyMsg').textContent = '';
}

// ---- Override finishTurn for multiplayer ----
const _origFinishTurn = finishTurn;
finishTurn = function(extra) {
  if (mpState.gameActive) {
    selectedCardIdx = -1;
    selectedMarbleId = -1;
    phase = 'select';
    forceDiscardTarget = -1;
    splitFirstMarble = -1;
    showActions('');
    wsSend({type: 'get_state'});
    return;
  }
  _origFinishTurn(extra);
};

// ---- Override handleMarbleSelected for multiplayer ----
const _origHandleMarbleSelected = handleMarbleSelected;
handleMarbleSelected = function(pi, mi) {
  if (mpState.gameActive) {
    const g = state;
    const p = g.players[g.turn];
    const c = p.hand && p.hand[selectedCardIdx];
    if (!c) return;

    if (pi !== g.turn && c.id !== 4 && c.id !== 12) {
      setMsg('Not your marble!');
      return;
    }

    if (c.id === 12) {
      if (phase === 'chooseMarble') {
        if (pi !== g.turn) { setMsg('Select your own marble first'); return; }
        selectedMarbleId = mi;
        phase = 'swapTarget';
        setMsg('Now click the opponent marble to swap with');
        showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
        render();
        return;
      }
      if (phase === 'swapTarget') {
        if (pi === g.turn) { setMsg('Click an opponent\'s marble'); return; }
        wsSend({type: 'play_card', marble_id: selectedMarbleId, card_id: 12, split1: mi, split2: 0});
        selectedCardIdx = -1;
        selectedMarbleId = -1;
        phase = 'select';
        showActions('');
        setMsg('Waiting for server...');
        return;
      }
    }

    if (c.id === 6) {
      if (pi !== g.turn) { setMsg('Select your own marble'); return; }
      splitFirstMarble = mi;
      phase = 'splitMode';
      setMsg(`Marble ${mi+1} selected. Enter split steps (1-6):`);
      showActions(`
        <input type="number" id="splitInput" min="1" max="6" value="3" style="width:60px">
        <button onclick="doSplitMP()">Go</button>
        <button onclick="cancelCard()" class="secondary">Cancel</button>
      `);
      render();
      return;
    }

    const m = mi !== undefined && pi !== undefined ? g.players[pi].marbles[mi] : null;
    if (m) {
      if (m.state === 'graveyard' && (c.id === 0 || c.id === 13 || c.id === 15)) {
        wsSend({type: 'play_card', marble_id: mi, card_id: c.id, split1: 0, split2: 0});
        selectedCardIdx = -1;
        phase = 'select';
        showActions('');
        setMsg('Waiting for server...');
        return;
      }
      if (m.state === 'track') {
        const steps = c.id === 3 ? 4 : (c.id >= 0 && c.id <= 13 ? c.id + 1 : 0);
        if (steps > 0 && pi === g.turn) {
          const entry = SAFE_ENTRY[g.players[pi].color];
          const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
          if (steps > dist + 5) { setMsg('Card overshoots home'); return; }
        }
        wsSend({type: 'play_card', marble_id: mi, card_id: c.id, split1: 0, split2: 0});
        selectedCardIdx = -1;
        phase = 'select';
        showActions('');
        setMsg('Waiting for server...');
        return;
      }
    }
    setMsg('Invalid move');
    return;
  }
  _origHandleMarbleSelected(pi, mi);
};

// ---- Override clickCard for multiplayer +10/discard ----
const _origClickCard = clickCard;
clickCard = function(idx) {
  if (mpState.gameActive) {
    if (!state || state.game_over) return;
    if (phase === 'forceDiscard') {
      const g = state;
      const target = forceDiscardTarget;
      if (target >= 0 && target < g.players.length) {
        const tp = g.players[target];
        if (idx < (tp.hand ? tp.hand.length : 0)) {
          const card = tp.hand[idx];
          wsSend({type: 'play_force_discard', card_played: cardPlayedForDiscard, victim_card: card.id});
          phase = 'select';
          forceDiscardTarget = -1;
          cardPlayedForDiscard = -1;
          showActions('');
          setMsg('Waiting for server...');
          render();
          return;
        }
      }
      return;
    }

    const g = state;
    const p = g.players[g.turn];
    if (!p.hand) return;

    if (phase === 'select') {
      selectedCardIdx = idx;
      phase = 'cardSelected';
      render();

      const c = p.hand[idx];
      if (!c) return;

      if (c.id === 9) {
        showActions(`
          <button onclick="doPlus10MoveMP()">Move +10</button>
          <button onclick="doPlus10ForceDiscardMP()" class="danger">Force Discard</button>
          <button onclick="cancelCard()" class="secondary">Cancel</button>
        `);
        setMsg('+10: Move or force discard?');
        return;
      }

      if (c.id === 14) {
        showActions(`
          <button onclick="doDiscardForceMP()" class="danger">Force Discard</button>
          <button onclick="cancelCard()" class="secondary">Cancel</button>
        `);
        setMsg('Discard: force next player to discard a card');
        return;
      }

      if (c.id === 15) {
        for (let mi = 0; mi < 4; mi++) {
          if (p.marbles[mi].state === 'graveyard') {
            wsSend({type: 'play_card', marble_id: mi, card_id: 15, split1: 0, split2: 0});
            selectedCardIdx = -1;
            phase = 'select';
            showActions('');
            setMsg('Waiting for server...');
            return;
          }
        }
        setMsg('No marble to spawn!');
        return;
      }

      const count = viableCount(g, c);
      if (count === 0) {
        wsSend({type: 'discard_card', card_id: c.id});
        selectedCardIdx = -1;
        phase = 'select';
        setMsg('Discarding - no valid move...');
        return;
      }

      if (count === 1) {
        autoPlay(g, c);
        return;
      }

      setMsg(`Click again or tap a marble to play ${CARD_NAMES[c.id]}`);
      showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
      return;
    }

    if (phase === 'cardSelected') {
      if (idx !== selectedCardIdx) {
        selectedCardIdx = idx;
        phase = 'select';
        clickCard(idx);
        return;
      }
      phase = 'chooseMarble';
      const c = p.hand[idx];
      if (c.id === 12 || c.id === 6) {
        setMsg(`Select a marble for ${CARD_NAMES[c.id]}`);
        showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
        render();
        return;
      }
      showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
      setMsg(`Select a marble to move with ${CARD_NAMES[c.id]}`);
      render();
      return;
    }
    return;
  }
  _origClickCard(idx);
};

let cardPlayedForDiscard = -1;

function doPlus10MoveMP() {
  phase = 'chooseMarble';
  setMsg('Select marble for +10 move');
  showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
  render();
}

function doPlus10ForceDiscardMP() {
  const g = state;
  const nextIdx = (g.turn + 1) % g.players.length;
  const tp = g.players[nextIdx];
  if (!tp.hand || tp.hand.length === 0) {
    setMsg('Target has no cards to discard!');
    return;
  }
  const c = g.players[g.turn].hand[selectedCardIdx];
  if (!c) return;
  cardPlayedForDiscard = c.id;
  phase = 'forceDiscard';
  forceDiscardTarget = nextIdx;
  g.players[g.turn].hand.splice(selectedCardIdx, 1);
  selectedCardIdx = -1;
  showActions('');
  const colorName = COLOR_NAMES[g.players[nextIdx].color];
  setMsg(`${colorName}: choose a card to discard`);
  const area = document.getElementById('handArea');
  let html = `<div style="width:100%;text-align:center;font-size:12px;opacity:.7;margin-bottom:4px">${colorName}'s hand — click card to discard</div>`;
  for (let i = 0; i < tp.hand.length; i++) {
    const cc = tp.hand[i];
    const suitClass = cc.red ? ' red' : ' black';
    html += `<div class="card${suitClass}" onclick="clickCard(${i})">
      <div class="value">${CARD_NAMES[cc.id]}</div>
    </div>`;
  }
  area.innerHTML = html;
  drawTurnIndicator(g);
  drawBoard(g);
}

function doDiscardForceMP() {
  const g = state;
  const p = g.players[g.turn];
  const c = p.hand[selectedCardIdx];
  if (!c || c.id !== 14) return;
  const nextIdx = (g.turn + 1) % g.players.length;
  const tp = g.players[nextIdx];
  if (!tp.hand || tp.hand.length === 0) {
    setMsg('Target has no cards to discard!');
    return;
  }
  cardPlayedForDiscard = c.id;
  phase = 'forceDiscard';
  forceDiscardTarget = nextIdx;
  p.hand.splice(selectedCardIdx, 1);
  selectedCardIdx = -1;
  showActions('');
  const colorName = COLOR_NAMES[g.players[nextIdx].color];
  setMsg(`${colorName}: choose a card to discard`);
  const area = document.getElementById('handArea');
  let html = `<div style="width:100%;text-align:center;font-size:12px;opacity:.7;margin-bottom:4px">${colorName}'s hand — click card to discard</div>`;
  for (let i = 0; i < tp.hand.length; i++) {
    const cc = tp.hand[i];
    const suitClass = cc.red ? ' red' : ' black';
    html += `<div class="card${suitClass}" onclick="clickCard(${i})">
      <div class="value">${CARD_NAMES[cc.id]}</div>
    </div>`;
  }
  area.innerHTML = html;
  drawTurnIndicator(g);
  drawBoard(g);
}

function doSplitMP() {
  const inp = document.getElementById('splitInput');
  if (!inp) return;
  const val = parseInt(inp.value) || 3;
  if (val < 1 || val > 6) { setMsg('Split must be 1-6'); return; }
  wsSend({type: 'play_card', marble_id: splitFirstMarble, card_id: 6, split1: val, split2: 7-val});
  splitFirstMarble = -1;
  selectedCardIdx = -1;
  phase = 'select';
  showActions('');
  setMsg('Waiting for server...');
}

// ---- Override autoPlay for multiplayer ----
const _origAutoPlay = autoPlay;
autoPlay = function(g, c) {
  if (mpState.gameActive) {
    const p = g.players[g.turn];
    const steps = c.id === 3 ? 4 : (c.id === 12 || c.id === 14 ? 0 : c.id + 1);
    const sweep = c.id === 13 && steps > 0;

    if (c.id === 0 || c.id === 13 || c.id === 15) {
      for (let mi = 0; mi < 4; mi++) {
        if (p.marbles[mi].state === 'graveyard') {
          wsSend({type: 'play_card', marble_id: mi, card_id: c.id, split1: 0, split2: 0});
          selectedCardIdx = -1;
          phase = 'select';
          showActions('');
          setMsg('Waiting for server...');
          return;
        }
      }
    }
    for (let mi = 0; mi < 4; mi++) {
      const m = p.marbles[mi];
      if (m.state === 'track' && (c.id === 3 || !isBlocked(g, m.track, steps, g.turn))) {
        if (c.id === 3) {
          wsSend({type: 'play_card', marble_id: mi, card_id: c.id, split1: 0, split2: 0});
          selectedCardIdx = -1;
          phase = 'select';
          showActions('');
          setMsg('Waiting for server...');
          return;
        }
        if (steps > 0) {
          const entry = SAFE_ENTRY[g.players[g.turn].color];
          const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
          if (steps > dist + 5) continue;
        }
        wsSend({type: 'play_card', marble_id: mi, card_id: c.id, split1: 0, split2: 0});
        selectedCardIdx = -1;
        phase = 'select';
        showActions('');
        setMsg('Waiting for server...');
        return;
      }
    }
    if (c.id === 4) {
      for (let pi = 0; pi < g.players.length; pi++) {
        if (pi === g.turn) continue;
        for (let mi = 0; mi < 4; mi++) {
          const opp = g.players[pi];
          const m = opp.marbles[mi];
          if (m.state === 'track') {
            const entry = SAFE_ENTRY[opp.color];
            const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
            if (steps > 0 && steps > dist + 5) continue;
            if (!isBlocked(g, m.track, steps, pi)) {
              wsSend({type: 'play_card', marble_id: mi, card_id: c.id, split1: 0, split2: 0});
              selectedCardIdx = -1;
              phase = 'select';
              showActions('');
              setMsg('Waiting for server...');
              return;
            }
          }
        }
      }
    }
    wsSend({type: 'discard_card', card_id: c.id});
    selectedCardIdx = -1;
    phase = 'select';
    setMsg('Discarding - no valid move...');
    return;
  }
  _origAutoPlay(g, c);
};
