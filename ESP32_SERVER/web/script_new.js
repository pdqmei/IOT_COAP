// Global variables with better state management
let isPeriodic = false;
let isDeviceOn = false;
let isFirebaseConnected = false;
let frameRate = 1; // Hz
let temperatureData = [];
let humidityData = [];
let statusQueue = [];
let maxDataPoints = 50;
let maxStatusItems = 5;
let firebaseDb = null;

// Current values for display
let currentTemp = null;
let currentHumi = null;

// State management
let stateSync = {
    lastKnownState: null,
    syncInProgress: false,
    syncRetryCount: 0,
    maxSyncRetries: 3,
    deviceOffLock: false,
    deviceOffLockTimeout: null,
    lastSyncMessage: '' // Track duplicate messages
};

// Firebase Configuration
let FIREBASE_CONFIG = {
    apiKey: "AIzaSyAxEhTb1cNHTwmVWh4vbpA5MZSF0Vf0l0U",
    databaseURL: "https://datalogger-8c5d5-default-rtdb.firebaseio.com/",
    projectId: "datalogger-8c5d5"
};

// CoAP Configuration
const COAP_CONFIG = {
    host: '127.0.0.1',
    port: 5683,
    endpoints: {
        command: "sensor/sht3x/command",
        deviceControl: "control/relay",
        periodicTemp: "sensor/sht3x/periodic/temperature",
        periodicHumi: "sensor/sht3x/periodic/humidity",
        singleTemp: "sensor/sht3x/single/temperature", 
        singleHumi: "sensor/sht3x/single/humidity",
        stateSync: "state"
    }
};

// Enhanced Chart configurations
const chartTempConfig = {
    type: 'line',
    data: {
        labels: [],
        datasets: [{
            label: 'Temperature (°C)',
            data: [],
            borderColor: 'rgba(255, 99, 132, 1)',
            backgroundColor: 'rgba(255, 99, 132, 0.1)',
            tension: 0.4,
            pointRadius: 4,
            pointHoverRadius: 8,
            borderWidth: 3,
            fill: true,
            pointBackgroundColor: 'rgba(255, 99, 132, 1)',
            pointBorderColor: 'white',
            pointBorderWidth: 2
        }]
    },
    options: {
        responsive: true,
        maintainAspectRatio: false,
        interaction: {
            intersect: false,
            mode: 'index'
        },
        plugins: {
            legend: {
                display: true,
                position: 'top',
                labels: {
                    color: '#2c3e50',
                    font: { size: 12, weight: 'bold' },
                    usePointStyle: true,
                    pointStyle: 'circle'
                }
            }
        }
    }
};

const chartHumiConfig = {
    type: 'line',
    data: {
        labels: [],
        datasets: [{
            label: 'Humidity (%)',
            data: [],
            borderColor: 'rgba(54, 162, 235, 1)',
            backgroundColor: 'rgba(54, 162, 235, 0.1)',
            tension: 0.4,
            pointRadius: 4,
            pointHoverRadius: 8,
            borderWidth: 3,
            fill: true,
            pointBackgroundColor: 'rgba(54, 162, 235, 1)',
            pointBorderColor: 'white',
            pointBorderWidth: 2
        }]
    },
    options: chartTempConfig.options
};

// CoAP communication functions
async function sendCoapRequest(endpoint, message, method = 'PUT') {
    try {
        const url = `coap://${COAP_CONFIG.host}:${COAP_CONFIG.port}/${COAP_CONFIG.endpoints[endpoint]}`;
        const response = await fetch(url, {
            method: method,
            body: message
        });
        
        if (!response.ok) {
            throw new Error(`CoAP request failed: ${response.status}`);
        }
        
        console.log(`CoAP ${method} to ${url}: ${message}`);
        return response;
        
    } catch (error) {
        addStatus(`CoAP request failed: ${error.message}`, 'ERROR');
        throw error;
    }
}

async function startCoapObserve() {
    try {
        // Create EventSource connections for observing CoAP resources
        const endpointsToObserve = [
            'periodicTemp',
            'periodicHumi',
            'singleTemp',
            'singleHumi',
            'deviceControl',
            'stateSync'
        ];
        
        for (const endpoint of endpointsToObserve) {
            const url = `coap://${COAP_CONFIG.host}:${COAP_CONFIG.port}/${COAP_CONFIG.endpoints[endpoint]}`;
            const eventSource = new EventSource(url);
            
            eventSource.onmessage = (event) => {
                const data = event.data;
                console.log(`CoAP Observe ${endpoint}:`, data);
                
                if (endpoint === 'stateSync') {
                    handleStateSync(data);
                } else {
                    // Handle other messages based on endpoint
                    switch (endpoint) {
                        case 'periodicTemp':
                            updateChartData('temp', parseFloat(data));
                            currentTemp = parseFloat(data);
                            break;
                        case 'periodicHumi':
                            updateChartData('humi', parseFloat(data));
                            currentHumi = parseFloat(data);
                            break;
                        case 'singleTemp':
                            currentTemp = parseFloat(data);
                            break;
                        case 'singleHumi':
                            currentHumi = parseFloat(data);
                            break;
                    }
                    updateDisplayValues();
                }
            };
            
            eventSource.onerror = (error) => {
                console.error(`CoAP Observe Error for ${endpoint}:`, error);
                addStatus(`CoAP observe error for ${endpoint}`, 'ERROR');
            };
        }
        
        updateConnectionStatus(true);
        addStatus('CoAP observe started successfully');
        
    } catch (error) {
        console.error('CoAP Init Error:', error);
        updateConnectionStatus(false);
        addStatus('CoAP init failed: ' + error.message, 'ERROR');
        throw error;
    }
}

// Modal Functions
function openModal() {
    document.getElementById('settingsModal').style.display = 'flex';
    document.getElementById('coapHost').value = COAP_CONFIG.host;
    document.getElementById('coapPort').value = COAP_CONFIG.port;
    document.getElementById('firebaseUrl').value = FIREBASE_CONFIG.databaseURL;
    document.getElementById('firebaseApiKey').value = FIREBASE_CONFIG.apiKey;
    document.getElementById('firebaseProject').value = FIREBASE_CONFIG.projectId;
}

function closeModal() {
    document.getElementById('settingsModal').style.display = 'none';
}

function saveAndConnect() {
    const host = document.getElementById('coapHost').value.trim();
    const port = document.getElementById('coapPort').value.trim();
    
    const firebaseUrl = document.getElementById('firebaseUrl').value.trim();
    const firebaseApiKey = document.getElementById('firebaseApiKey').value.trim();
    const firebaseProject = document.getElementById('firebaseProject').value.trim();
    
    if (!host || !port) {
        addStatus('Please enter valid host and port', 'ERROR');
        return;
    }
    
    COAP_CONFIG.host = host;
    COAP_CONFIG.port = port;
    
    FIREBASE_CONFIG.databaseURL = firebaseUrl;
    FIREBASE_CONFIG.apiKey = firebaseApiKey;
    FIREBASE_CONFIG.projectId = firebaseProject;
    
    closeModal();
    addStatus(`Connecting to ${host}:${port}...`, 'COAP');
    
    startCoapObserve();
    
    if (firebaseUrl && firebaseApiKey && firebaseProject) {
        addStatus('Initializing Firebase...', 'FIREBASE');
        initializeFirebase();
    }
}

// Device validation function
function validateDeviceState(operation) {
    if (!isDeviceOn) {
        addStatus(`[WARNING] Turn on device first`, 'WARNING');
        return false;
    }
    return true;
}

// Enhanced helper functions with Firebase integration
function pushTemperature(newTemp, isPeriodicData = false, timestamp = Date.now()) {
    currentTemp = newTemp;
    updateCurrentDisplay();
    
    // Save to Firebase if enabled and is periodic data
    if (isFirebaseConnected && isPeriodicData) {
        saveToFirebase('temperature', newTemp, timestamp);
    }
    
    // Only update chart if in periodic mode AND the data is from periodic source
    if (isPeriodicData && isPeriodic && chart1) {
        const timeString = new Date(timestamp).toLocaleTimeString('en-US', {
            hour12: false,
            hour: '2-digit',
            minute: '2-digit',
            second: '2-digit'
        });
        
        chart1.data.labels.push(timeString);
        chart1.data.datasets[0].data.push(newTemp);
        
        if (chart1.data.labels.length > maxDataPoints) {
            chart1.data.labels.shift();
            chart1.data.datasets[0].data.shift();
        }
        chart1.update('none');
        
        // Store data for statistics
        temperatureData.push(newTemp);
        if (temperatureData.length > maxDataPoints) {
            temperatureData.shift();
        }
        updateTempStats();
    }
}

function pushHumidity(newHumi, isPeriodicData = false, timestamp = Date.now()) {
    currentHumi = newHumi;
    updateCurrentDisplay();
    
    // Save to Firebase if enabled and is periodic data
    if (isFirebaseConnected && isPeriodicData) {
        saveToFirebase('humidity', newHumi, timestamp);
    }
    
    // Only update chart if in periodic mode AND the data is from periodic source
    if (isPeriodicData && isPeriodic && chart2) {
        const timeString = new Date(timestamp).toLocaleTimeString('en-US', {
            hour12: false,
            hour: '2-digit',
            minute: '2-digit',
            second: '2-digit'
        });
        
        chart2.data.labels.push(timeString);
        chart2.data.datasets[0].data.push(newHumi);
        
        if (chart2.data.labels.length > maxDataPoints) {
            chart2.data.labels.shift();
            chart2.data.datasets[0].data.shift();
        }
        chart2.update('none');
        
        // Store data for statistics
        humidityData.push(newHumi);
        if (humidityData.length > maxDataPoints) {
            humidityData.shift();
        }
        updateHumiStats();
    }
}

// Update combined display
function updateCurrentDisplay() {
    const el = document.getElementById('currentDisplay');
    if (el) {
        // Show -- when device is OFF or values are null
        if (!isDeviceOn || currentTemp === null || currentHumi === null) {
            el.textContent = `Current: --°C & --% RH`;
        } else {
            el.textContent = `Current: ${currentTemp.toFixed(1)}°C & ${currentHumi.toFixed(1)}% RH`;
        }
        el.classList.add('pulse');
        setTimeout(() => el.classList.remove('pulse'), 800);
    }
}

// Status management with enhanced performance
function addStatus(message, type = 'INFO') {
    const timestamp = new Date().toLocaleTimeString('en-US', {
        hour12: false,
        hour: '2-digit',
        minute: '2-digit',
        second: '2-digit'
    });
    const statusItem = {
        text: `[${type}] ${timestamp}: ${message}`,
        type: type
    };
    
    statusQueue.push(statusItem);
    if (statusQueue.length > maxStatusItems) {
        statusQueue.shift();
    }
    
    requestAnimationFrame(updateStatusDisplay);
}

function updateStatusDisplay() {
    const statusDisplay = document.getElementById('statusDisplay');
    if (statusDisplay) {
        statusDisplay.innerHTML = statusQueue.map(item => {
            let className = 'status-item';
            if (item.type === 'WARNING') {
                className += ' status-warning';
            } else if (item.type === 'ERROR') {
                className += ' status-error';
            } else if (item.type === 'COAP') {
                className += ' status-coap';
            } else if (item.type === 'FIREBASE') {
                className += ' status-firebase';
            } else if (item.type === 'SYNC') {
                className += ' status-sync';
            }
            return `<div class="${className}">${item.text}</div>`;
        }).join('');
        statusDisplay.scrollTop = statusDisplay.scrollHeight;
    }
}

// Control Functions
async function startPeriodicMode() {
    if (!validateDeviceState('periodic mode')) return;
    
    const command = `SHT3X PERIODIC ${frameRate} HIGH`;
    try {
        await sendCoapRequest('command', command);
        
        // Update UI immediately (will be synced with hardware via state sync)
        isPeriodic = true;
        document.getElementById('stopBtn').style.display = 'block';
        document.getElementById('periodicBtn').style.display = 'none';
        
        addStatus(`Started periodic mode at ${frameRate} Hz`, 'START');
    } catch (error) {
        addStatus(`Failed to start periodic mode: ${error.message}`, 'ERROR');
    }
}

async function stopPeriodicMode() {
    try {
        await sendCoapRequest('command', 'SHT3X PERIODIC STOP');
        
        // Update UI immediately (will be synced with hardware via state sync)
        isPeriodic = false;
        document.getElementById('stopBtn').style.display = 'none';
        document.getElementById('periodicBtn').style.display = 'block';
        
        addStatus('Stopped periodic mode', 'STOP');
    } catch (error) {
        addStatus(`Failed to stop periodic mode: ${error.message}`, 'ERROR');
    }
}

async function singleRead() {
    if (!validateDeviceState('single read')) return;
    
    try {
        await sendCoapRequest('command', 'SHT3X SINGLE HIGH');
        addStatus('Single read command sent', 'SINGLE');
    } catch (error) {
        addStatus(`Failed to send single read command: ${error.message}`, 'ERROR');
    }
}

async function toggleDevice() {
    const command = isDeviceOn ? 'RELAY OFF' : 'RELAY ON';
    const willBeDeviceOn = !isDeviceOn; // Store the future state
    
    try {
        await sendCoapRequest('deviceControl', command);
        
        // Update UI state immediately
        isDeviceOn = willBeDeviceOn;
        const deviceBtn = document.getElementById('deviceBtn');
        if (deviceBtn) {
            deviceBtn.textContent = isDeviceOn ? 'DEVICE ON' : 'DEVICE OFF';
            deviceBtn.classList.toggle('on', isDeviceOn);
        }
        
        // CRITICAL: Handle periodic mode BEFORE any async operations
        // This ensures periodic mode is stopped immediately when device is turned off
        if (!isDeviceOn && isPeriodic) {
            console.log('Device turned OFF - stopping periodic mode immediately');
            isPeriodic = false; // Set flag immediately to prevent race conditions
            
            // Update UI immediately
            const periodicBtn = document.getElementById('periodicBtn');
            const stopBtn = document.getElementById('stopBtn');
            if (periodicBtn) periodicBtn.style.display = 'block';
            if (stopBtn) stopBtn.style.display = 'none';
            
            // Send command to stop periodic mode
            await sendCoapRequest('command', 'SHT3X PERIODIC STOP');
            addStatus('Periodic mode stopped (device OFF)', 'STOP');
        }
        
        // Reset current values when device is turned off
        if (!isDeviceOn) {
            currentTemp = null;
            currentHumi = null;
            updateCurrentDisplay();
            addStatus('Device turned OFF - current values reset', 'POWER');
            
            // Prevent state sync from interfering during device OFF transition
            setDeviceOffLock(2000); // 2 second lock
        } else {
            // When device is turned ON, request a single read to get current values
            addStatus('Device turned ON - requesting current sensor values', 'POWER');
            setTimeout(async () => {
                if (isDeviceOn) {
                    await sendCoapRequest('command', 'SHT3X SINGLE HIGH');
                    addStatus('Requesting latest sensor readings...', 'SINGLE');
                }
            }, 1000); // Wait 1 second for device to be ready
        }
        
        addStatus(`Device command sent: ${command}`, 'POWER');
        
    } catch (error) {
        addStatus(`Failed to toggle device: ${error.message}`, 'ERROR');
        // Revert UI state on error
        isDeviceOn = !willBeDeviceOn;
        const deviceBtn = document.getElementById('deviceBtn');
        if (deviceBtn) {
            deviceBtn.textContent = isDeviceOn ? 'DEVICE ON' : 'DEVICE OFF';
            deviceBtn.classList.toggle('on', isDeviceOn);
        }
    }
}

// Resize handler for charts
function handleResize() {
    if (chart1) chart1.resize();
    if (chart2) chart2.resize();
}

// Page initialization
function initializePage() {
    // Reset all states to default
    isPeriodic = false;
    isDeviceOn = false;
    currentTemp = null;
    currentHumi = null;
    stateSync.syncInProgress = false;
    stateSync.syncRetryCount = 0;
    stateSync.lastKnownState = null;
    stateSync.lastSyncMessage = '';
    stateSync.deviceOffLock = false;
    
    // Clear any existing timeouts
    if (stateSync.deviceOffLockTimeout) {
        clearTimeout(stateSync.deviceOffLockTimeout);
        stateSync.deviceOffLockTimeout = null;
    }
    
    // Reset UI to default state
    const deviceBtn = document.getElementById('deviceBtn');
    if (deviceBtn) {
        deviceBtn.textContent = 'DEVICE OFF';
        deviceBtn.classList.remove('on');
    }
    
    const periodicBtn = document.getElementById('periodicBtn');
    const stopBtn = document.getElementById('stopBtn');
    if (periodicBtn) periodicBtn.style.display = 'block';
    if (stopBtn) stopBtn.style.display = 'none';
    
    // Initialize current display
    updateCurrentDisplay();
    
    addStatus('System initialized - waiting for hardware sync...', 'INIT');
}

// Event listeners
document.addEventListener('DOMContentLoaded', function() {
    // Initialize page
    initializePage();
    
    // Initialize charts
    const ctx1 = document.getElementById('tempChart1');
    const ctx2 = document.getElementById('tempChart2');
    
    if (ctx1) chart1 = new Chart(ctx1.getContext('2d'), chartTempConfig);
    if (ctx2) chart2 = new Chart(ctx2.getContext('2d'), chartHumiConfig);
    
    // Modal event listeners
    document.getElementById('settingsBtn').addEventListener('click', openModal);
    document.getElementById('cancelBtn').addEventListener('click', closeModal);
    document.getElementById('saveBtn').addEventListener('click', saveAndConnect);
    
    // Close modal when clicking outside
    document.getElementById('settingsModal').addEventListener('click', function(e) {
        if (e.target === this) closeModal();
    });
    
    // Frame rate selector
    document.querySelectorAll('.frame-btn').forEach(btn => {
        btn.addEventListener('click', function() {
            const activeBtn = document.querySelector('.frame-btn.active');
            if (activeBtn) activeBtn.classList.remove('active');
            this.classList.add('active');
            frameRate = parseFloat(this.dataset.rate);
            addStatus(`Frame rate: ${frameRate}Hz`, 'SETTING');
            
            // If periodic mode is active, restart with new rate
            if (isPeriodic && isDeviceOn) {
                startPeriodicMode();
            }
        });
    });
    
    // Control buttons
    const periodicBtn = document.getElementById('periodicBtn');
    const stopBtn = document.getElementById('stopBtn');
    const singleBtn = document.getElementById('singleBtn');
    const deviceBtn = document.getElementById('deviceBtn');
    const loadDataBtn = document.getElementById('loadDataBtn');
    const clearDataBtn = document.getElementById('clearDataBtn');
    
    if (periodicBtn) periodicBtn.addEventListener('click', startPeriodicMode);
    if (stopBtn) stopBtn.addEventListener('click', stopPeriodicMode);
    if (singleBtn) singleBtn.addEventListener('click', singleRead);
    if (deviceBtn) deviceBtn.addEventListener('click', toggleDevice);
    if (loadDataBtn) loadDataBtn.addEventListener('click', loadHistoricalData);
    if (clearDataBtn) clearDataBtn.addEventListener('click', clearChartData);
    
    // Window resize handler
    window.addEventListener('resize', handleResize);
    
    // Initialize status
    setTimeout(() => {
        addStatus('SHT31 Monitor ready', 'INIT');
        addStatus('Configure CoAP server to connect', 'INFO');
        addStatus('[WARNING] Firebase needed for data persistence', 'WARNING');
        updateConnectionStatus(false);
        updateFirebaseStatus(false);
    }, 500);
    
    // Auto-connect CoAP
    setTimeout(() => {
        startCoapObserve();
    }, 1000);
});