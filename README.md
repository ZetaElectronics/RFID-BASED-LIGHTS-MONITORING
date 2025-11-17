# RFID Smart Light Control System

![ESP32](https://img.shields.io/badge/ESP32-WROOM--32-blue)
![RFID](https://img.shields.io/badge/RFID-MFRC522-green)
![Web Interface](https://img.shields.io/badge/Web%20Interface-Responsive-orange)
![Security](https://img.shields.io/badge/Security-Multi--Layer-yellow)

A secure, web-based smart lighting control system using RFID authentication. Control lights remotely with RFID card access through an elegant web interface.

## 🌟 Features

- **🔐 Multi-layer Security**: Username/password + RFID card authentication
- **📱 Responsive Web Interface**: Beautiful, mobile-friendly control panel
- **💡 Smart Light Control**: Toggle lights instantly with RFID taps
- **👥 Multi-user Support**: Pre-configured users with individual RFID cards
- **📊 Real-time Monitoring**: Live status updates and access logs
- **🔒 Access Control**: Granular user permissions and session management

## 🛠️ Hardware Requirements

### Components
| Component | Quantity | Specifications |
|-----------|----------|----------------|
| ESP32 Dev Board | 1 | WiFi + Bluetooth |
| MFRC522 RFID Module | 1 | 13.56MHz |
| RFID Cards/Tags | 3+ | ISO 14443A |
| 5V Buzzer | 1 | Active buzzer |
| LEDs | 2 | Access status indicators |
| Breadboard/Jumper Wires | - | For connections |

### Pin Configuration
| ESP32 Pin | Component | Purpose |
|-----------|-----------|---------|
| 5 | MFRC522 | SS (Slave Select) |
| 27 | MFRC522 | RST (Reset) |
| 18 | MFRC522 | SCK (SPI Clock) |
| 19 | MFRC522 | MISO (SPI) |
| 23 | MFRC522 | MOSI (SPI) |
| 2 | LED | System Status (D2) |
| 15 | LED | Access Granted Indicator |
| 4 | LED | Access Denied Indicator |

## 📦 Installation

### 1. Library Dependencies
Install the required Arduino libraries:
```cpp
// PlatformIO (platformio.ini)
lib_deps = 
    miguelbalboa/rfid@^1.4.9
    bblanchon/ArduinoJson@^6.21.3
    links2004/WebSockets@^2.3.6

// Arduino IDE
// Sketch -> Include Library -> Manage Libraries
// - MFRC522 by Miguel Balboa
// - ArduinoJson by Benoit Blanchon
// - WebServer by Arduino (built-in)
```

### 2. Hardware Setup
1. Connect ESP32 to MFRC522 RFID module via SPI
2. Connect status LEDs to specified pins
3. Connect 5V buzzer for audio feedback
4. Power the system with 5V supply

### 3. Upload Code
- Compile and upload the provided code to ESP32
- Open Serial Monitor at 115200 baud for debugging

## 🚀 Usage

### Initial Setup
1. **Power On**: System creates WiFi Access Point
2. **Connect**: Join network `ESP32_Access_Control` (password: `access1234`)
3. **Access Web Interface**: Navigate to `192.168.4.1`
4. **Login**: Use predefined credentials (see below)

### Predefined Users & RFID Cards
| Username | Password | RFID Card UID |
|----------|----------|---------------|
| admin | admin123 | C0 E8 1F 5F |
| john_doe | password123 | 12 34 56 78 |
| jane_smith | secure456 | AB CD EF 12 |

### Operation Flow
1. **Login** via web interface with username/password
2. **System activates** for RFID scanning
3. **Tap registered RFID card** to toggle lights
4. **Monitor** real-time status and access logs
5. **Logout** when done for security

## 🔧 Configuration

### Customizing Users
Modify the users array in the code:
```cpp
User users[3] = {
  {"your_username", "your_password", {0xAA, 0xBB, 0xCC, 0xDD}, false, ""},
  // Add more users as needed
};
```

### Network Settings
Change WiFi credentials:
```cpp
const char* ssid = "Your_Network_Name";
const char* password = "Your_Password";
```

### Pin Configuration
Update pin assignments in the defines section:
```cpp
#define SS_PIN 5        // RFID Slave Select
#define RST_PIN 27      // RFID Reset
#define LED_PIN 2       // System Status LED
// ... etc
```

## 📡 Web Interface

### Features
- **Real-time Status**: Live updates every 2 seconds
- **Access History**: Complete log of all RFID scans
- **Light Control**: Visual feedback of light state
- **User Management**: Session control and logout
- **Responsive Design**: Works on desktop and mobile

### API Endpoints
- `GET /` - Main web interface
- `POST /login` - User authentication
- `POST /logout` - Session termination
- `GET /status` - System status JSON
- `GET /access-log` - Access history JSON

## 🔒 Security Features

- **Dual Authentication**: Password + RFID card required
- **Session Management**: Automatic logout capability
- **Access Logging**: Complete audit trail
- **Network Isolation**: Dedicated WiFi access point
- **User Isolation**: Users can only access their registered cards

## 🐛 Troubleshooting

### Common Issues

1. **RFID Not Detecting Cards**
   - Check SPI connections
   - Verify card is 13.56MHz compatible
   - Ensure proper power supply

2. **Web Interface Not Loading**
   - Confirm connected to ESP32 AP
   - Check IP address (192.168.4.1)
   - Verify no firewall blocking

3. **Login Fails**
   - Check username/password combination
   - Verify user exists in predefined list
   - Check serial monitor for error messages

4. **LEDs Not Lighting**
   - Verify pin connections
   - Check resistor values
   - Confirm correct pin definitions

### Serial Debugging
Open Serial Monitor (115200 baud) for detailed logs:
```
=== RFID Access Control System ===
AP SSID: ESP32_Access_Control
AP IP address: 192.168.4.1
System Ready - Please login via web interface
------------------------------------------
```

## 📊 Technical Specifications

| Parameter | Specification |
|-----------|---------------|
| Microcontroller | ESP32-WROOM-32 |
| RFID Frequency | 13.56 MHz |
| Communication | WiFi 802.11b/g/n |
| Web Server | Async HTTP Server |
| Maximum Users | Configurable (3 predefined) |
| Power Supply | 5V DC |
| Operating Range | RFID: 5-10cm |

## 🔄 Future Enhancements

- [ ] Database integration for user management
- [ ] OTA (Over-the-Air) updates
- [ ] MQTT support for home automation
- [ ] Time-based access controls
- [ ] SMS/email notifications
- [ ] Backup power support

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🤝 Contributing

Contributions, issues, and feature requests are welcome! Feel free to check [issues page](https://github.com/your-repo/issues).

## 🙏 Acknowledgments

- [MFRC522 Library](https://github.com/miguelbalboa/rfid) by Miguel Balboa
- [ArduinoJson](https://github.com/bblanchon/ArduinoJson) by Benoit Blanchon
- ESP32 Arduino Core development team

---

**⚠️ Security Notice**: Change default passwords before deployment in production environments. This system is designed for educational and personal use.
