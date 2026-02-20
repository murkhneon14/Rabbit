// =============================================
// 🐰 Rabbit Productivity Companion - Web App
// BLE (Web Bluetooth) Connection
// =============================================

// ======== STATE ========
let tasks = JSON.parse(localStorage.getItem('rabbit_tasks') || '[]');
let connected = false;
let bleDevice = null;
let bleChar = null;      // status characteristic
let bleCmdChar = null;   // command characteristic

let deviceState = {
    m: 'offline', p: 'idle', r: 0,
    s: 0, f: 0, t: 'No task set', k: 0, d: 0
};
let lastDeviceMessage = 0;
let focusTask = '';      // currently focused task text
let lastPomoState = 'idle';
let focusStartTime = 0;  // timestamp when focus session started

// Per-task pomodoro counts (persisted)
let taskPomoCount = {};
try { taskPomoCount = JSON.parse(localStorage.getItem('rabbit_pomo_counts') || '{}'); } catch (e) { }

// Per-task focus time in seconds (persisted)
let taskFocusTime = {};
try { taskFocusTime = JSON.parse(localStorage.getItem('rabbit_focus_time') || '{}'); } catch (e) { }

// BLE UUIDs (must match firmware — hex only!)
const SERVICE_UUID = '0000ab10-1234-5678-abcd-0123456789ab';
const STATUS_CHAR_UUID = '0000ab11-1234-5678-abcd-0123456789ab';
const COMMAND_CHAR_UUID = '0000ab12-1234-5678-abcd-0123456789ab';

// ======== INIT ========
document.addEventListener('DOMContentLoaded', () => {
    setupNavigation();
    renderTasks();

    // Device heartbeat check
    setInterval(() => {
        const now = Date.now();
        const online = lastDeviceMessage > 0 && (now - lastDeviceMessage) < 4000;
        const modeText = document.getElementById('current-mode-text');
        const modeDot = document.querySelector('.mode-dot');
        if (!online) {
            if (modeText) modeText.textContent = 'DEVICE OFFLINE';
            if (modeDot) modeDot.style.background = 'var(--warning)';
        } else {
            if (modeDot) modeDot.style.background = 'var(--accent)';
        }
    }, 2000);

    // Enter key for task inputs
    document.getElementById('dash-task-input')?.addEventListener('keypress', e => {
        if (e.key === 'Enter') sendTask();
    });
    document.getElementById('task-input')?.addEventListener('keypress', e => {
        if (e.key === 'Enter') addTask();
    });

    // Connect button
    document.getElementById('btn-ble-connect')?.addEventListener('click', connectBLE);
});

// ======== NAVIGATION ========
function setupNavigation() {
    document.querySelectorAll('.nav-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            switchToView(btn.dataset.view);
        });
    });
}

function switchToView(viewName) {
    document.querySelectorAll('.nav-btn').forEach(b => b.classList.remove('active'));
    document.querySelectorAll('.view').forEach(v => v.classList.remove('active'));
    const navBtn = document.querySelector(`.nav-btn[data-view="${viewName}"]`);
    if (navBtn) navBtn.classList.add('active');
    const view = document.getElementById(`view-${viewName}`);
    if (view) view.classList.add('active');
}

// ======== BLE CONNECTION ========
async function connectBLE() {
    try {
        const connectBtn = document.getElementById('btn-ble-connect');
        if (connectBtn) connectBtn.textContent = 'Scanning...';

        showToast('Scanning for Rabbit...', 'info');

        // Request BLE device (opens browser's Bluetooth picker)
        bleDevice = await navigator.bluetooth.requestDevice({
            filters: [{ name: 'Rabbit' }],
            optionalServices: [SERVICE_UUID]
        });

        showToast('Connecting...', 'info');
        if (connectBtn) connectBtn.textContent = 'Connecting...';

        // Listen for disconnect
        bleDevice.addEventListener('gattserverdisconnected', onDisconnected);

        // Connect to GATT server
        const server = await bleDevice.gatt.connect();
        const service = await server.getPrimaryService(SERVICE_UUID);

        // Get characteristics
        bleChar = await service.getCharacteristic(STATUS_CHAR_UUID);
        bleCmdChar = await service.getCharacteristic(COMMAND_CHAR_UUID);

        // Subscribe to status notifications
        await bleChar.startNotifications();
        bleChar.addEventListener('characteristicvaluechanged', onStatusNotification);

        // Connected!
        connected = true;
        updateConnectionUI(true);
        if (connectBtn) connectBtn.textContent = 'Connected ✓';
        showToast('Connected to Rabbit! 🐰', 'success');

        // Sync time immediately + every 5 minutes
        syncTime();
        setInterval(syncTime, 5 * 60 * 1000);
        console.log('BLE connected!');

    } catch (error) {
        console.log('BLE error:', error);
        const connectBtn = document.getElementById('btn-ble-connect');
        if (connectBtn) connectBtn.textContent = 'Connect via Bluetooth';

        if (error.name === 'NotFoundError') {
            showToast('Rabbit not found — is it powered on?', 'error');
        } else if (error.name === 'SecurityError') {
            showToast('Bluetooth blocked — use HTTPS or localhost', 'error');
        } else {
            showToast('Connection failed: ' + error.message, 'error');
        }
        updateConnectionUI(false);
    }
}

function onDisconnected() {
    connected = false;
    bleChar = null;
    bleCmdChar = null;
    updateConnectionUI(false);
    const connectBtn = document.getElementById('btn-ble-connect');
    if (connectBtn) connectBtn.textContent = 'Reconnect';
    showToast('Rabbit disconnected', 'error');
    console.log('BLE disconnected');
}

function onStatusNotification(event) {
    const decoder = new TextDecoder('utf-8');
    const value = decoder.decode(event.target.value);

    try {
        const data = JSON.parse(value);

        // Check if it's an event notification
        if (data.event) {
            handleEvent(data.event);
            return;
        }

        // Status update
        handleStatusUpdate(data);
    } catch (e) {
        console.log('Parse error:', e, value);
    }
}

// ======== DATA HANDLERS ========
function handleStatusUpdate(data) {
    deviceState = { ...deviceState, ...data };
    lastDeviceMessage = Date.now();

    // Map compact keys to UI
    updateElement('stat-focus-val', formatSeconds(data.f || 0));
    updateElement('stat-sessions-val', data.s || 0);
    updateElement('stat-tasks-val', data.d || 0);
    updateElement('stat-streak-val', data.k || 0);

    // Mode badge
    const modeText = document.getElementById('current-mode-text');
    if (modeText && data.m) {
        const modeLabels = {
            pet: '🎭 PET', clock: '🕐 CLOCK', pomodoro: '🍅 FOCUS',
            task: '📋 TASK', stats: '📊 STATS', mochi: '🍡 MOCHI'
        };
        modeText.textContent = modeLabels[data.m] || data.m.toUpperCase();
    }

    // Timer
    const remain = data.r || 0;
    const mins = Math.floor(remain / 60);
    const secs = remain % 60;
    const timeStr = `${String(mins).padStart(2, '0')}:${String(secs).padStart(2, '0')}`;

    updateElement('dash-timer-time', timeStr);
    updateElement('timer-time', timeStr);

    // Timer label
    const pomoLabels = {
        idle: 'Ready', work: 'Focus', break: 'Break',
        longbreak: 'Long Break', paused: 'Paused'
    };
    const label = pomoLabels[data.p] || 'Ready';
    updateElement('dash-timer-label', label);
    updateElement('timer-label', label);
    updateElement('timer-session', `#${(data.s || 0) + 1}`);

    // Ring progress
    const totalSec = data.p === 'work' ? 1500 :
        data.p === 'break' ? 300 :
            data.p === 'longbreak' ? 900 : 1500;
    const progress = totalSec > 0 ? (totalSec - remain) / totalSec : 0;

    updateRing('dash-ring', progress, 326.73);
    updateRing('timer-ring', progress, 553.0);

    // Toggle button text
    const toggleBtn = document.getElementById('btn-pomo-toggle');
    if (toggleBtn) {
        if (data.p === 'idle') toggleBtn.textContent = 'Start';
        else if (data.p === 'paused') toggleBtn.textContent = 'Resume';
        else toggleBtn.textContent = 'Pause';
    }

    // Dashboard start button
    const dashBtn = document.getElementById('dash-start-btn');
    if (dashBtn) {
        if (data.p === 'idle') {
            dashBtn.textContent = 'Start Focus';
            dashBtn.onclick = () => sendCommand('pomo:start');
        } else if (data.p === 'paused') {
            dashBtn.textContent = 'Resume';
            dashBtn.onclick = () => sendCommand('pomo:resume');
        } else {
            dashBtn.textContent = 'Pause';
            dashBtn.onclick = () => sendCommand('pomo:pause');
        }
    }

    // Current task
    updateElement('dash-current-task', data.t || 'No task set');

    // Track pomodoro completions + focus time per task
    if (focusTask && lastPomoState === 'work' && data.p !== 'work' && data.p !== 'paused') {
        // Work phase just ended (transitioned to break/idle)
        taskPomoCount[focusTask] = (taskPomoCount[focusTask] || 0) + 1;
        localStorage.setItem('rabbit_pomo_counts', JSON.stringify(taskPomoCount));

        // Accumulate focus time
        if (focusStartTime > 0) {
            const elapsed = Math.round((Date.now() - focusStartTime) / 1000);
            taskFocusTime[focusTask] = (taskFocusTime[focusTask] || 0) + elapsed;
            localStorage.setItem('rabbit_focus_time', JSON.stringify(taskFocusTime));
            focusStartTime = 0;
        }
        renderTasks();
    }
    // If work phase just started (for resumed sessions or new work after break)
    if (data.p === 'work' && lastPomoState !== 'work' && focusTask && focusStartTime === 0) {
        focusStartTime = Date.now();
    }
    lastPomoState = data.p;
}

function handleEvent(event) {
    console.log('Device event:', event);
    if (event === 'break_start') {
        showToast('🍅 Great focus session! Take a break.', 'success');
    } else if (event === 'work_start') {
        showToast('⏰ Break over — time to focus!', 'info');
    } else if (event === 'task_done') {
        showToast('✅ Task completed!', 'success');
    } else if (event === 'focus_started') {
        showToast('😤 Let\'s go! Timer started.', 'success');
    }
}

// ======== COMMANDS ========
async function sendCommand(cmd) {
    if (!connected || !bleCmdChar) {
        showToast('Not connected — click "Connect via Bluetooth"', 'error');
        return;
    }
    try {
        const encoder = new TextEncoder();
        await bleCmdChar.writeValue(encoder.encode(cmd));
        console.log('Sent:', cmd);
    } catch (e) {
        console.log('Send failed:', e);
        showToast('Failed to send command', 'error');
    }
}

function togglePomo() {
    if (deviceState.p === 'idle') sendCommand('pomo:start');
    else if (deviceState.p === 'paused') sendCommand('pomo:resume');
    else sendCommand('pomo:pause');
}

// ======== TIME SYNC ========
function syncTime() {
    if (!connected || !bleCmdChar) return;
    // Send current epoch in seconds (includes timezone via JS Date)
    // We add IST offset (+5:30 = 19800 seconds) since ESP32 has no timezone
    const epoch = Math.floor(Date.now() / 1000) + 19800;
    sendCommand('time:' + epoch);
    console.log('Time synced:', epoch);
}

function sendTask() {
    const input = document.getElementById('dash-task-input');
    if (input && input.value.trim()) {
        sendCommand('task:' + input.value.trim());
        showToast('Task sent to device!', 'success');
        input.value = '';
    }
}

// ======== TASK → FOCUS FLOW ========
function startFocusOnTask(taskText) {
    focusTask = taskText;
    focusStartTime = Date.now();  // Start tracking time

    // Switch to timer/pomodoro view
    switchToView('timer');

    // Send focus command to device (sets task + shows emote + starts pomo)
    sendCommand('focus:' + taskText);

    showToast(`🎯 Focusing on: ${taskText}`, 'success');
}

// ======== TASKS (Local) ========
function addTask() {
    const input = document.getElementById('task-input');
    if (!input || !input.value.trim()) return;
    tasks.push({ text: input.value.trim(), done: false, id: Date.now() });
    input.value = '';
    saveTasks();
    renderTasks();
}

function toggleTask(id) {
    const task = tasks.find(t => t.id === id);
    if (task) {
        task.done = !task.done;
        if (task.done && connected) {
            // Send task:done to device → triggers happy mochi emote celebration!
            sendCommand('task:done');
        }
        saveTasks();
        renderTasks();
    }
}

function deleteTask(id) {
    tasks = tasks.filter(t => t.id !== id);
    saveTasks();
    renderTasks();
}

function saveTasks() {
    localStorage.setItem('rabbit_tasks', JSON.stringify(tasks));
}

function renderTasks() {
    const activeList = document.getElementById('task-list');
    const completedList = document.getElementById('completed-list');
    const completedSection = document.getElementById('completed-section');
    if (!activeList) return;

    const active = tasks.filter(t => !t.done);
    const done = tasks.filter(t => t.done);

    activeList.innerHTML = active.map(t => {
        const pomosDone = taskPomoCount[t.text] || 0;
        const pomoBadge = pomosDone > 0 ? `<span class="task-pomo-badge">🍅 ${pomosDone}</span>` : '';
        const focusSec = taskFocusTime[t.text] || 0;
        const timeBadge = focusSec > 0 ? `<span class="task-time-badge">${formatFocusTime(focusSec)} worked</span>` : '';
        const escapedText = t.text.replace(/'/g, "\\'").replace(/"/g, '&quot;');
        return `
        <div class="task-item" id="task-${t.id}">
            <button class="task-check" onclick="toggleTask(${t.id})">○</button>
            <span class="task-text">${t.text}</span>
            ${timeBadge}
            ${pomoBadge}
            <button class="task-play" onclick="startFocusOnTask('${escapedText}')" title="Start focus session">▶</button>
            <button class="task-delete" onclick="deleteTask(${t.id})" title="Delete task">×</button>
        </div>`;
    }).join('');

    if (completedList) {
        completedList.innerHTML = done.map(t => {
            const pomosDone = taskPomoCount[t.text] || 0;
            const pomoBadge = pomosDone > 0 ? `<span class="task-pomo-badge">🍅 ${pomosDone}</span>` : '';
            const focusSec = taskFocusTime[t.text] || 0;
            const timeBadge = focusSec > 0 ? `<span class="task-time-badge">${formatFocusTime(focusSec)} worked</span>` : '';
            return `
            <div class="task-item done" id="task-${t.id}">
                <button class="task-check" onclick="toggleTask(${t.id})">✓</button>
                <span class="task-text">${t.text}</span>
                ${timeBadge}
                ${pomoBadge}
                <button class="task-delete" onclick="deleteTask(${t.id})">×</button>
            </div>`;
        }).join('');
    }

    if (completedSection) {
        completedSection.style.display = done.length > 0 ? 'block' : 'none';
    }
}

// ======== UI HELPERS ========
function updateElement(id, value) {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
}

function updateRing(id, progress, circumference) {
    const ring = document.getElementById(id);
    if (ring) {
        const offset = circumference * (1 - Math.min(progress, 1));
        ring.style.strokeDashoffset = offset;
    }
}

function updateConnectionUI(isConnected) {
    const dot = document.querySelector('.status-dot');
    const text = document.querySelector('.status-text');
    if (dot) {
        dot.classList.toggle('online', isConnected);
        dot.classList.toggle('offline', !isConnected);
    }
    if (text) text.textContent = isConnected ? 'BLE Connected' : 'Disconnected';
}

function formatSeconds(totalSec) {
    const hrs = Math.floor(totalSec / 3600);
    const mins = Math.floor((totalSec % 3600) / 60);
    if (hrs > 0) return `${hrs}h ${mins}m`;
    return `${mins}m`;
}

function showToast(message, type = 'info') {
    const toast = document.getElementById('toast');
    if (!toast) return;
    toast.textContent = message;
    toast.className = `toast ${type}`;
    setTimeout(() => toast.classList.add('hidden'), 3000);
}

function formatFocusTime(totalSec) {
    const hrs = Math.floor(totalSec / 3600);
    const mins = Math.floor((totalSec % 3600) / 60);
    if (hrs > 0 && mins > 0) return `${hrs}h ${mins}m`;
    if (hrs > 0) return `${hrs}h`;
    if (mins > 0) return `${mins}m`;
    return `${totalSec}s`;
}
