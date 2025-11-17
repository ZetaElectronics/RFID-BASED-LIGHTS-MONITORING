#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>

// MFRC522 pins
#define SS_PIN 5
#define RST_PIN 27

// LED / output toggles
#define LED_PIN 2
#define ACCESS_GRANTED_LED 15
#define ACCESS_DENIED_LED 4

// WiFi credentials
const char* ssid = "ESP32_Access_Control";
const char* password = "access1234";

// Web server
WebServer server(80);

// RFID
MFRC522 rfid(SS_PIN, RST_PIN);

// User management
struct User {
  String username;
  String password;
  byte uid[4];
  bool isLoggedIn;
  String lastAccess;
};

// Predefined users with RFID cards
User users[3] = {
  {"admin", "admin123", {0xC0, 0xE8, 0x1F, 0x5F}, false, ""},
  {"john_doe", "password123", {0x12, 0x34, 0x56, 0x78}, false, ""},
  {"jane_smith", "secure456", {0xAB, 0xCD, 0xEF, 0x12}, false, ""}
};

User* currentUser = nullptr;
bool systemActive = false;
bool lastD2State = false;

void setup() {
  Serial.begin(115200);
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(ACCESS_GRANTED_LED, OUTPUT);
  pinMode(ACCESS_DENIED_LED, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(ACCESS_GRANTED_LED, LOW);
  digitalWrite(ACCESS_DENIED_LED, LOW);
  
  // Initialize SPI and RFID
  SPI.begin();
  rfid.PCD_Init();
  
  // Start WiFi Access Point
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  
  Serial.println("\n=== RFID Access Control System ===");
  Serial.print("AP SSID: ");
  Serial.println(ssid);
  Serial.print("AP IP address: ");
  Serial.println(IP);
  Serial.println("System Ready - Please login via web interface");
  Serial.println("------------------------------------------\n");
  
  // Setup web server routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/login", HTTP_POST, handleLogin);
  server.on("/logout", HTTP_POST, handleLogout);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/access-log", HTTP_GET, handleAccessLog);
  server.on("/rfid-scan", HTTP_POST, handleRFIDScan);
  
  server.begin();
  
  // Blink LED to indicate system ready
  for(int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    delay(200);
  }
}

void loop() {
  server.handleClient();
  
  // Only process RFID if user is logged in and system is active
  if (systemActive && currentUser != nullptr) {
    processRFID();
  }
  
  delay(100);
}

void processRFID() {
  // Check for new RFID card
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  Serial.print("\n[RFID SCAN] Card detected - UID: ");
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }
  Serial.println();

  // Check if card matches current user's registered card
  bool accessGranted = false;
  if (rfid.uid.size == 4) {
    accessGranted = true;
    for (byte i = 0; i < 4; i++) {
      if (rfid.uid.uidByte[i] != currentUser->uid[i]) {
        accessGranted = false;
        break;
      }
    }
  }

  // Process access control - TOGGLE D2 immediately
  if (accessGranted) {
    grantAccess();
  } else {
    denyAccess();
  }

  // Halt PICC
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

void grantAccess() {
  // Toggle D2 immediately without delay
  lastD2State = !lastD2State;
  digitalWrite(LED_PIN, lastD2State);
  
  digitalWrite(ACCESS_GRANTED_LED, HIGH);
  digitalWrite(ACCESS_DENIED_LED, LOW);
  
  String timestamp = getTimestamp();
  currentUser->lastAccess = timestamp;
  
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║         ACCESS GRANTED              ║");
  Serial.println("╠══════════════════════════════════════╣");
  Serial.print("║ User: "); Serial.print(currentUser->username); 
  for(int i = currentUser->username.length(); i < 28; i++) Serial.print(" ");
  Serial.println("║");
  Serial.print("║ Time: "); Serial.print(timestamp);
  for(int i = timestamp.length(); i < 28; i++) Serial.print(" ");
  Serial.println("║");
  Serial.print("║ D2 State: "); Serial.print(lastD2State ? "ON" : "OFF");
  for(int i = (lastD2State ? 2 : 3); i < 23; i++) Serial.print(" ");
  Serial.println("║");
  Serial.println("╚══════════════════════════════════════╝");
  
  // No delay here - immediate response
  delay(100); // Small delay to prevent multiple reads
  digitalWrite(ACCESS_GRANTED_LED, LOW);
}

void denyAccess() {
  digitalWrite(ACCESS_DENIED_LED, HIGH);
  digitalWrite(ACCESS_GRANTED_LED, LOW);
  
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║         ACCESS DENIED               ║");
  Serial.println("╠══════════════════════════════════════╣");
  Serial.println("║ Card not registered for this user   ║");
  Serial.println("╚══════════════════════════════════════╝");
  
  delay(1000);
  digitalWrite(ACCESS_DENIED_LED, LOW);
}

String getTimestamp() {
  unsigned long seconds = millis() / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  
  char timestamp[20];
  sprintf(timestamp, "%02lu:%02lu:%02lu", hours % 24, minutes % 60, seconds % 60);
  return String(timestamp);
}

// Web Server Handlers
void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Smart Light Control System</title>
    <style>
        * { 
            margin: 0; 
            padding: 0; 
            box-sizing: border-box; 
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
        }
        
        body { 
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 20px;
            color: #333;
        }
        
        .container {
            max-width: 900px;
            margin: 0 auto;
        }
        
        .header {
            text-align: center;
            margin-bottom: 30px;
            color: white;
            text-shadow: 0 2px 4px rgba(0,0,0,0.3);
        }
        
        .header h1 {
            font-size: 2.5em;
            margin-bottom: 10px;
        }
        
        .header p {
            font-size: 1.2em;
            opacity: 0.9;
        }
        
        .card {
            background: rgba(255, 255, 255, 0.95);
            border-radius: 15px;
            padding: 25px;
            margin-bottom: 25px;
            box-shadow: 0 8px 25px rgba(0,0,0,0.15);
            backdrop-filter: blur(10px);
            border: 1px solid rgba(255,255,255,0.2);
        }
        
        .card h2 {
            color: #4a5568;
            margin-bottom: 20px;
            font-size: 1.5em;
            border-bottom: 2px solid #e2e8f0;
            padding-bottom: 10px;
        }
        
        .login-form {
            display: grid;
            gap: 15px;
            margin-bottom: 20px;
        }
        
        .form-group {
            display: flex;
            flex-direction: column;
            gap: 5px;
        }
        
        .form-group label {
            font-weight: 600;
            color: #4a5568;
        }
        
        input {
            padding: 12px 15px;
            border: 2px solid #e2e8f0;
            border-radius: 8px;
            font-size: 16px;
            transition: all 0.3s ease;
        }
        
        input:focus {
            outline: none;
            border-color: #4299e1;
            box-shadow: 0 0 0 3px rgba(66, 153, 225, 0.2);
        }
        
        .btn {
            padding: 12px 25px;
            border: none;
            border-radius: 8px;
            font-size: 16px;
            font-weight: 600;
            cursor: pointer;
            transition: all 0.3s ease;
            text-align: center;
            text-decoration: none;
            display: inline-block;
        }
        
        .btn-primary {
            background: #4299e1;
            color: white;
        }
        
        .btn-primary:hover {
            background: #3182ce;
            transform: translateY(-2px);
            box-shadow: 0 4px 12px rgba(66, 153, 225, 0.4);
        }
        
        .btn-danger {
            background: #e53e3e;
            color: white;
        }
        
        .btn-danger:hover {
            background: #c53030;
            transform: translateY(-2px);
            box-shadow: 0 4px 12px rgba(229, 62, 62, 0.4);
        }
        
        .btn-success {
            background: #38a169;
            color: white;
        }
        
        .status-panel {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 15px;
            margin-bottom: 20px;
        }
        
        .status-item {
            background: #f7fafc;
            padding: 15px;
            border-radius: 10px;
            border-left: 4px solid #4299e1;
        }
        
        .status-item h3 {
            font-size: 0.9em;
            color: #718096;
            margin-bottom: 5px;
        }
        
        .status-item .value {
            font-size: 1.2em;
            font-weight: 600;
            color: #2d3748;
        }
        
        .status-indicator {
            display: flex;
            align-items: center;
            gap: 10px;
            margin-bottom: 20px;
            padding: 15px;
            border-radius: 10px;
            background: #f7fafc;
        }
        
        .indicator-dot {
            width: 16px;
            height: 16px;
            border-radius: 50%;
            background: #e53e3e;
            animation: pulse 2s infinite;
        }
        
        .indicator-dot.active {
            background: #38a169;
        }
        
        @keyframes pulse {
            0% { opacity: 1; }
            50% { opacity: 0.5; }
            100% { opacity: 1; }
        }
        
        .access-log {
            background: #f7fafc;
            padding: 15px;
            border-radius: 10px;
            font-family: 'Courier New', monospace;
            min-height: 120px;
            max-height: 250px;
            overflow-y: auto;
            border: 1px solid #e2e8f0;
        }
        
        .log-entry {
            padding: 8px 0;
            border-bottom: 1px solid #e2e8f0;
        }
        
        .log-entry:last-child {
            border-bottom: none;
        }
        
        .log-time {
            color: #718096;
            font-weight: 600;
        }
        
        .log-action {
            color: #2d3748;
        }
        
        .light-control {
            text-align: center;
            padding: 20px;
            background: linear-gradient(135deg, #fed6e3 0%, #a8edea 100%);
            border-radius: 10px;
            margin: 20px 0;
        }
        
        .light-status {
            font-size: 1.5em;
            font-weight: bold;
            margin: 15px 0;
            padding: 10px;
            border-radius: 8px;
            background: rgba(255,255,255,0.8);
        }
        
        .light-on {
            color: #38a169;
            background: rgba(56, 161, 105, 0.1);
        }
        
        .light-off {
            color: #e53e3e;
            background: rgba(229, 62, 62, 0.1);
        }
        
        .user-card {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 20px;
            border-radius: 10px;
            margin-bottom: 20px;
        }
        
        .alert {
            padding: 15px;
            border-radius: 10px;
            margin-bottom: 20px;
            display: none;
            animation: slideIn 0.3s ease;
        }
        
        .alert.success {
            background: #c6f6d5;
            color: #22543d;
            border: 1px solid #9ae6b4;
        }
        
        .alert.error {
            background: #fed7d7;
            color: #742a2a;
            border: 1px solid #feb2b2;
        }
        
        @keyframes slideIn {
            from { transform: translateY(-10px); opacity: 0; }
            to { transform: translateY(0); opacity: 1; }
        }
        
        .instructions {
            background: #fffaf0;
            border: 1px solid #fed7aa;
            border-radius: 10px;
            padding: 20px;
            margin: 20px 0;
        }
        
        .instructions h3 {
            color: #dd6b20;
            margin-bottom: 10px;
        }
        
        .instructions ol {
            margin-left: 20px;
        }
        
        .instructions li {
            margin-bottom: 8px;
            line-height: 1.5;
        }
        
        .hidden {
            display: none;
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>💡 Smart Light Control System</h1>
            <p>Secure RFID-based lighting control</p>
        </div>
        
        <div id="alert" class="alert"></div>
        
        <div class="card" id="loginSection">
            <h2>🔐 System Login</h2>
            <div class="instructions">
                <h3>How to Use:</h3>
                <ol>
                    <li>Login with your username and password</li>
                    <li>System will activate for RFID scanning</li>
                    <li>Tap your registered RFID card to toggle the lights</li>
                    <li>Monitor light status and access logs below</li>
                </ol>
            </div>
            <form class="login-form" id="loginForm">
                <div class="form-group">
                    <label for="username">Username:</label>
                    <input type="text" id="username" placeholder="Enter your username" required>
                </div>
                <div class="form-group">
                    <label for="password">Password:</label>
                    <input type="password" id="password" placeholder="Enter your password" required>
                </div>
                <button type="submit" class="btn btn-primary">Login to Control Lights</button>
            </form>
        </div>
        
        <div class="card hidden" id="dashboard">
            <div class="user-card">
                <h2>Welcome, <span id="userName">User</span>! 👋</h2>
                <p>You are now controlling the lighting system</p>
            </div>
            
            <div class="status-indicator">
                <div class="indicator-dot" id="statusDot"></div>
                <div>
                    <strong id="statusText">System Ready - Tap your RFID card</strong>
                    <p style="font-size: 0.9em; opacity: 0.8;" id="statusSubtext">Lights will toggle on successful scan</p>
                </div>
            </div>
            
            <div class="light-control">
                <h3>🏠 Main Light Control</h3>
                <div class="light-status" id="lightStatus">
                    Waiting for RFID scan...
                </div>
                <p>Current light state: <strong id="currentLightState">UNKNOWN</strong></p>
            </div>
            
            <div class="status-panel">
                <div class="status-item">
                    <h3>👤 Logged in User</h3>
                    <div class="value" id="displayUser">-</div>
                </div>
                <div class="status-item">
                    <h3>🆔 RFID Card ID</h3>
                    <div class="value" id="displayCardId">-</div>
                </div>
                <div class="status-item">
                    <h3>🕒 Last Access</h3>
                    <div class="value" id="displayLastAccess">-</div>
                </div>
                <div class="status-item">
                    <h3>💡 Light State</h3>
                    <div class="value" id="displayLightState">-</div>
                </div>
            </div>
            
            <button class="btn btn-danger" onclick="logout()">Logout from System</button>
        </div>
        
        <div class="card">
            <h2>📋 Access History</h2>
            <div class="access-log" id="accessLog">
                <div class="log-entry">
                    <span class="log-time">[System]</span>
                    <span class="log-action"> Waiting for activity...</span>
                </div>
            </div>
        </div>
        
        <div class="card">
            <h2>ℹ️ System Information</h2>
            <div class="status-panel">
                <div class="status-item">
                    <h3>📶 Network</h3>
                    <div class="value">ESP32_Access_Control</div>
                </div>
                <div class="status-item">
                    <h3>🔧 Device</h3>
                    <div class="value">Smart Light Controller</div>
                </div>
                <div class="status-item">
                    <h3>🛡️ Security</h3>
                    <div class="value">RFID + Password</div>
                </div>
            </div>
        </div>
    </div>

    <script>
        let updateInterval;
        
        function showAlert(message, type) {
            const alert = document.getElementById('alert');
            alert.textContent = message;
            alert.className = `alert ${type}`;
            alert.style.display = 'block';
            setTimeout(() => alert.style.display = 'none', 5000);
        }
        
        async function login() {
            const username = document.getElementById('username').value;
            const password = document.getElementById('password').value;
            
            if (!username || !password) {
                showAlert('Please enter both username and password', 'error');
                return;
            }
            
            try {
                const response = await fetch('/login', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({username, password})
                });
                
                const result = await response.json();
                
                if (result.success) {
                    showAlert('✅ Login successful! System is now active.', 'success');
                    document.getElementById('loginSection').classList.add('hidden');
                    document.getElementById('dashboard').classList.remove('hidden');
                    startStatusUpdates();
                } else {
                    showAlert('❌ Login failed: ' + result.message, 'error');
                }
            } catch (error) {
                showAlert('🔌 Network error - please check connection', 'error');
            }
        }
        
        async function logout() {
            try {
                await fetch('/logout', { method: 'POST' });
                showAlert('👋 Logged out successfully', 'success');
                document.getElementById('loginSection').classList.remove('hidden');
                document.getElementById('dashboard').classList.add('hidden');
                stopStatusUpdates();
                document.getElementById('username').value = '';
                document.getElementById('password').value = '';
            } catch (error) {
                showAlert('❌ Logout error', 'error');
            }
        }
        
        async function updateStatus() {
            try {
                const response = await fetch('/status');
                const status = await response.json();
                
                const statusDot = document.getElementById('statusDot');
                const statusText = document.getElementById('statusText');
                const statusSubtext = document.getElementById('statusSubtext');
                const lightStatus = document.getElementById('lightStatus');
                const currentLightState = document.getElementById('currentLightState');
                
                // Update user info
                document.getElementById('userName').textContent = status.current_user || 'User';
                document.getElementById('displayUser').textContent = status.current_user || '-';
                document.getElementById('displayCardId').textContent = status.card_uid || '-';
                document.getElementById('displayLastAccess').textContent = status.last_access || '-';
                
                if (status.logged_in) {
                    statusDot.classList.add('active');
                    statusText.textContent = '✅ System Active - Ready for RFID';
                    statusSubtext.textContent = 'Tap your registered card to toggle lights';
                    statusText.style.color = '#38a169';
                    
                    if (status.last_access) {
                        lightStatus.textContent = '💡 Light Control Active';
                        lightStatus.className = 'light-status light-on';
                        currentLightState.textContent = 'TOGGLED - Check physical light';
                        document.getElementById('displayLightState').textContent = 'TOGGLED';
                    } else {
                        lightStatus.textContent = '👆 Tap RFID Card to Toggle Lights';
                        lightStatus.className = 'light-status';
                        currentLightState.textContent = 'Waiting for scan...';
                        document.getElementById('displayLightState').textContent = 'READY';
                    }
                } else {
                    statusDot.classList.remove('active');
                    statusText.textContent = '❌ System Inactive - Please Login';
                    statusSubtext.textContent = 'Login to enable RFID light control';
                    statusText.style.color = '#e53e3e';
                }
            } catch (error) {
                console.error('Status update error:', error);
            }
        }
        
        async function loadAccessLog() {
            try {
                const response = await fetch('/access-log');
                const log = await response.json();
                const logElement = document.getElementById('accessLog');
                
                if (log.entries && log.entries.length > 0) {
                    logElement.innerHTML = log.entries.map(entry => 
                        `<div class="log-entry">
                            <span class="log-time">[${entry.time}]</span>
                            <span class="log-action"> ${entry.user}: ${entry.action}</span>
                        </div>`
                    ).join('');
                } else {
                    logElement.innerHTML = `
                        <div class="log-entry">
                            <span class="log-time">[System]</span>
                            <span class="log-action"> No access records yet</span>
                        </div>
                    `;
                }
            } catch (error) {
                console.error('Error loading log:', error);
                logElement.innerHTML = `
                    <div class="log-entry">
                        <span class="log-time">[System]</span>
                        <span class="log-action"> Error loading access log</span>
                    </div>
                `;
            }
        }
        
        function startStatusUpdates() {
            updateStatus();
            loadAccessLog();
            updateInterval = setInterval(() => {
                updateStatus();
                loadAccessLog();
            }, 2000);
        }
        
        function stopStatusUpdates() {
            if (updateInterval) {
                clearInterval(updateInterval);
                updateInterval = null;
            }
        }
        
        // Event listeners
        document.getElementById('loginForm').addEventListener('submit', function(e) {
            e.preventDefault();
            login();
        });
        
        // Enter key support for login
        document.getElementById('password').addEventListener('keypress', function(e) {
            if (e.key === 'Enter') {
                login();
            }
        });
        
        // Initial load
        loadAccessLog();
        
        // Show welcome message
        setTimeout(() => {
            showAlert('🔒 Welcome to Smart Light Control System! Please login to begin.', 'success');
        }, 1000);
    </script>
</body>
</html>
)rawliteral";
  
  server.send(200, "text/html", html);
}

void handleLogin() {
  if (server.hasArg("plain")) {
    String body = server.arg("plain");
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, body);
    
    if (error) {
      server.send(400, "application/json", "{\"success\": false, \"message\": \"Invalid JSON\"}");
      return;
    }
    
    String username = doc["username"];
    String password = doc["password"];
    
    Serial.println("\n=== LOGIN ATTEMPT ===");
    Serial.print("Username: "); Serial.println(username);
    Serial.print("IP: "); Serial.println(server.client().remoteIP());
    
    // Check credentials
    for (int i = 0; i < 3; i++) {
      if (users[i].username == username && users[i].password == password) {
        currentUser = &users[i];
        currentUser->isLoggedIn = true;
        systemActive = true;
        lastD2State = false; // Reset D2 state on login
        
        Serial.println("✅ LOGIN SUCCESSFUL");
        Serial.print("User: "); Serial.println(currentUser->username);
        Serial.print("Card UID: ");
        for (int j = 0; j < 4; j++) {
          Serial.print(currentUser->uid[j] < 0x10 ? " 0" : " ");
          Serial.print(currentUser->uid[j], HEX);
        }
        Serial.println("\n=== RFID SYSTEM ACTIVATED ===");
        Serial.println("Ready for RFID scanning - D2 will toggle on successful scan");
        
        String response = "{\"success\": true, \"message\": \"Login successful\", \"user\": \"" + username + "\"}";
        server.send(200, "application/json", response);
        return;
      }
    }
    
    Serial.println("❌ LOGIN FAILED - Invalid credentials");
    server.send(401, "application/json", "{\"success\": false, \"message\": \"Invalid username or password\"}");
  }
}

void handleLogout() {
  if (currentUser != nullptr) {
    Serial.println("\n=== USER LOGOUT ===");
    Serial.print("User: "); Serial.println(currentUser->username);
    Serial.println("=== RFID SYSTEM DEACTIVATED ===\n");
    
    currentUser->isLoggedIn = false;
    currentUser = nullptr;
    systemActive = false;
    lastD2State = false;
    
    // Turn off all LEDs
    digitalWrite(LED_PIN, LOW);
    digitalWrite(ACCESS_GRANTED_LED, LOW);
    digitalWrite(ACCESS_DENIED_LED, LOW);
  }
  
  server.send(200, "application/json", "{\"success\": true, \"message\": \"Logged out\"}");
}

void handleStatus() {
  StaticJsonDocument<512> doc;
  
  doc["logged_in"] = (currentUser != nullptr);
  doc["system_active"] = systemActive;
  
  if (currentUser != nullptr) {
    doc["current_user"] = currentUser->username;
    
    // Convert UID to hex string
    char uidStr[9];
    sprintf(uidStr, "%02X%02X%02X%02X", 
            currentUser->uid[0], currentUser->uid[1], 
            currentUser->uid[2], currentUser->uid[3]);
    doc["card_uid"] = uidStr;
    doc["last_access"] = currentUser->lastAccess;
  } else {
    doc["current_user"] = "";
    doc["card_uid"] = "";
    doc["last_access"] = "";
  }
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleAccessLog() {
  StaticJsonDocument<1024> doc;
  JsonArray entries = doc.createNestedArray("entries");
  
  // Add current user's last access if available
  if (currentUser != nullptr && !currentUser->lastAccess.isEmpty()) {
    JsonObject entry = entries.createNestedObject();
    entry["user"] = currentUser->username;
    entry["action"] = "RFID Access Granted - Light Toggled";
    entry["time"] = currentUser->lastAccess;
  }
  
  // Add login entry for current session
  if (currentUser != nullptr) {
    JsonObject entry = entries.createNestedObject();
    entry["user"] = currentUser->username;
    entry["action"] = "User Login - System Activated";
    entry["time"] = getTimestamp();
  }
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleRFIDScan() {
  server.send(200, "application/json", "{\"status\": \"RFID processing handled in main loop\"}");
}