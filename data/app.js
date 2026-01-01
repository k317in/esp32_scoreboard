// --- CONFIG ---
const CONFIG = {
    wsUrl: `ws://${window.location.hostname}/ws`
};

// --- STATE (Single Source of Truth is ESP32) ---
// We mirror the state here for display.
let localState = {
    h: 0, // Score A
    a: 0, // Score B
    s: 0, // 0=Stop, 1=Run, 2=Pause
    t: 600, // Time in seconds
    timestamp: Date.now()
};

// --- DOM ELEMENTS ---
const elScoreA = document.getElementById('scoreA');
const elScoreB = document.getElementById('scoreB');
const elConn = document.getElementById('conn-status');

// --- INIT ---
window.addEventListener('resize', updateBackground);
window.addEventListener('load', () => {
    createPixels();
    connectWs();
    // Initial Render
    updateDisplay();
});

// --- WEBSOCKET LOGIC ---
let socket;

function connectWs() {
    socket = new WebSocket(CONFIG.wsUrl);

    socket.onopen = () => {
        elConn.style.backgroundColor = '#00e676'; // Green
        console.log("Connected");
    };

    socket.onclose = () => {
        elConn.style.backgroundColor = '#ff4081'; // Red
        console.log("Disconnected, retrying...");
        setTimeout(connectWs, 3000);
    };

    socket.onmessage = (event) => {
        try {
            const data = JSON.parse(event.data);
            handleStateUpdate(data);
        } catch (e) {
            console.error("JSON Error", e);
        }
    };
}

function sendCommand(cmd) {
    if (socket && socket.readyState === WebSocket.OPEN) {
        socket.send(JSON.stringify({ cmd: cmd }));
    }
}

// --- STATE HANDLING ---
function handleStateUpdate(data) {
    localState = data;
    localState.timestamp = Date.now();
    updateDisplay();
}

function updateDisplay() {
    // Update Scores
    elScoreA.innerText = localState.h;
    elScoreB.innerText = localState.a;

    // Update Background visuals
    updateBackground();

    // Timer is updated in the loop, but force instantaneous sync too
    // updateClockDisplay(localState.t); // Optional, loop handles it
}

// --- VISUAL LOGIC (User Provided + Adapted) ---

function updateBackground() {
    let scoreA = localState.h;
    let scoreB = localState.a;

    const total = scoreA + scoreB;
    let percentA = (total === 0) ? 50 : (scoreA / total) * 100;

    const isPortrait = window.matchMedia("(orientation: portrait)").matches;
    const direction = isPortrait ? '180deg' : '90deg';

    // 背景漸變
    document.body.style.background =
        `linear-gradient(${direction}, black ${percentA}%, #FFD700 ${percentA}%)`;

    const home = document.querySelector('.team-a-style');
    const away = document.querySelector('.team-b-style');

    if (percentA >= 75) {
        // Home Dominant
        home.style.color = '#FFFFFF';
        home.style.textShadow = '6px 6px 0 #FFD700';

        away.style.color = '#FFD700';
        away.style.textShadow = '6px 6px 0 #FFFFFF';
    } else {
        // Away Dominant or Neutral
        // Tweaked logic: If Neutral (50%), user code had 'Away Dominant' logic which makes Home white+black shadow. 
        home.style.color = '#FFFFFF';
        home.style.textShadow = '6px 6px 0 #000000';

        away.style.color = '#000000';
        away.style.textShadow = '6px 6px 0 #FFFFFF';
    }
}

// --- CLOCK RENDERER ---
function createPixels() {
    const digits = ['min1', 'min2', 'sec1', 'sec2'];
    digits.forEach(id => {
        const container = document.getElementById(id);
        container.innerHTML = ''; // Clear existing if any
        for (let i = 1; i <= 15; i++) {
            const div = document.createElement('div');
            div.classList.add('pixel', `p${i}`);
            container.appendChild(div);
        }
    });
}

function updateClockDisplay(secondsIn) {
    const minutes = Math.floor(secondsIn / 60);
    const seconds = secondsIn % 60;
    const mStr = minutes.toString().padStart(2, '0');
    const sStr = seconds.toString().padStart(2, '0');

    document.getElementById('min1').className = `digit digit__${mStr[0]}`;
    document.getElementById('min2').className = `digit digit__${mStr[1]}`;
    document.getElementById('sec1').className = `digit digit__${sStr[0]}`;
    document.getElementById('sec2').className = `digit digit__${sStr[1]}`;
}

// --- MAIN LOOP ---
// Updates timer visual based on state + drift
setInterval(() => {
    let displayTime = localState.t;

    if (localState.s === 1) { // RUNNING
        const now = Date.now();
        const elapsed = (now - localState.timestamp) / 1000;
        displayTime = Math.max(0, localState.t - elapsed);
    }

    // Round for display
    updateClockDisplay(Math.floor(displayTime));

}, 100); // 10 FPS
