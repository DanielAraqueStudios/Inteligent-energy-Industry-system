# Intelligent Energy Industry System

An ESP32-based intelligent automation and energy monitoring system designed for industrial and educational applications. This system integrates multiple sensors and actuators to demonstrate IoT principles, energy management, and automated control in industrial environments.

## 🎯 Project Overview

This embedded system combines environmental monitoring, automated climate control, door automation, and real-time energy consumption tracking. Built on the ESP32 microcontroller platform using the Arduino framework, it provides a practical demonstration of smart industrial automation concepts.

## 🔧 Hardware Components

### Sensors
- **DHT11**: Temperature and humidity monitoring
- **LDR (Light Dependent Resistor)**: Ambient light detection with digital filtering
- **HC-SR04 Ultrasonic**: Distance measurement for proximity detection
- **Solar Panel Voltage Monitor**: Real-time power generation monitoring via voltage divider circuit

### Actuators
- **Servo Motor**: Automated door mechanism (0-90° range)
- **DC Fan with MOSFET Control**: Temperature-based climate control using IRFZ44N MOSFET
- **3x Status LEDs**: Visual indicators with individual timing control

## 📐 Pin Configuration

| Component | ESP32 Pin | Type |
|-----------|-----------|------|
| DHT11 | GPIO 4 | Digital I/O |
| Solar Panel | GPIO 34 (ADC1_CH6) | Analog Input |
| LDR | GPIO 35 (ADC1_CH7) | Analog Input |
| LED 1 | GPIO 12 | Digital Output |
| LED 2 | GPIO 14 | Digital Output |
| LED 3 | GPIO 27 | Digital Output |
| Ultrasonic TRIG | GPIO 5 | Digital Output |
| Ultrasonic ECHO | GPIO 18 | Digital Input |
| Servo Motor | GPIO 19 | PWM Output |
| Fan Control | GPIO 25 (DAC1) | DAC Output |

### Voltage Divider Configuration (Solar Panel)
- R1: 10kΩ
- R2: 5.6kΩ
- Divider Gain: 2.786
- Max Input Voltage: ~9.2V

## ⚡ System Features

### Automated Control
1. **Climate Control**
   - Automatic fan activation when temperature exceeds 30°C
   - Full-speed operation (255/255 PWM)
   - Auto-shutdown when temperature normalizes

2. **Door Automation**
   - Opens when object detected within 5cm
   - 90° servo rotation for door opening
   - 5-second auto-close timer
   - LED1 activation during door operation

3. **Timed LED Control**
   - LED1: 10-second automatic shutoff
   - LED2: 15-second automatic shutoff
   - LED3: 5-second automatic shutoff

### Energy Monitoring
- Real-time tracking of individual LED operation time
- Voltage-minute (V·min) calculation
- Watt-hour (Wh) energy consumption computation
- Cumulative energy statistics per LED

**LED Power Specifications:**
- Operating Voltage: 3.3V
- Current Draw: 20mA per LED
- Power Consumption: 0.066W per LED

## 🖥️ Serial Commands

Connect via Serial Monitor at **115200 baud** to control and monitor the system:

### LED Control
```
led1 on    - Activate LED1 with 10s timer
led2 on    - Activate LED2 with 15s timer
led3 on    - Activate LED3 with 5s timer
led1 off   - Manually turn off LED1
led2 off   - Manually turn off LED2
led3 off   - Manually turn off LED3
```

### Fan Control
```
fan <0-255>  - Set fan speed (0=off, 255=max)
             Example: fan 128
```

### System Monitoring
```
status     - Display timer states, fan status, and energy consumption
sensores   - Show all sensor readings (temp, humidity, voltage, light, distance)
```

## 📊 Monitoring Output Examples

### Status Command Output
```
⟹ Timers activos:
LED1 queda: 7234 ms
LED2 queda: 0 ms
LED3 queda: 3891 ms

Ventilador: ENCENDIDO  Velocidad DAC: 255

===== CONSUMO DE ENERGÍA =====

LED1:
  Tiempo encendido: 2.3456 min
  Voltaje-minuto:   7.7405 V·min
  Consumo Wh:       0.002581 Wh

LED2:
  Tiempo encendido: 1.8920 min
  Voltaje-minuto:   6.2436 V·min
  Consumo Wh:       0.002082 Wh

LED3:
  Tiempo encendido: 0.9812 min
  Voltaje-minuto:   3.2380 V·min
  Consumo Wh:       0.001080 Wh
==============================
```

### Sensores Command Output
```
=== SENSORES ===
Temperatura: 28.50 °C
Humedad: 65.30 %
Panel: 5.47 V
LDR: 2847
Distancia: 12.45 cm
```

## 🚀 Getting Started

### Prerequisites
- Arduino IDE (1.8.x or newer) or PlatformIO
- ESP32 Board Support Package
- Required libraries:
  - `DHT sensor library` by Adafruit
  - `ESP32Servo` library

### Installation

1. **Install ESP32 Board Support**
   - Open Arduino IDE → File → Preferences
   - Add to Additional Board Manager URLs:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Go to Tools → Board → Boards Manager
   - Search "ESP32" and install

2. **Install Required Libraries**
   - Go to Sketch → Include Library → Manage Libraries
   - Search and install:
     - "DHT sensor library" by Adafruit
     - "Adafruit Unified Sensor" (dependency)
     - "ESP32Servo"

3. **Upload Code**
   - Connect ESP32 via USB
   - Select board: Tools → Board → ESP32 Dev Module
   - Select port: Tools → Port → (your COM port)
   - Click Upload

### Hardware Setup

1. **Power Supply**: Use regulated 5V/3.3V power supply
2. **Voltage Divider**: Install 10kΩ and 5.6kΩ resistors for solar panel monitoring
3. **MOSFET Circuit**: Connect IRFZ44N with gate to GPIO25, drain to fan ground, source to system ground
4. **Pull-up Resistors**: DHT11 requires 4.7kΩ-10kΩ pull-up on data line
5. **Current Limiting**: Use 220Ω-330Ω resistors for LEDs

## 🔬 Technical Details

### Signal Processing
- **LDR Filtering**: Exponential moving average (α = 0.15) for noise reduction
- **Ultrasonic Timeout**: 30ms maximum pulse duration
- **Non-blocking Timers**: Millisecond-based timing without delay blocking

### Power Consumption Calculation
```
Energy (Wh) = Power (W) × Time (hours)
Power = Voltage × Current
Time = accumulated_milliseconds / 3,600,000
```

## 📁 Project Structure

```
Inteligent-energy-Industry-system/
│
├── main.ino              # Main Arduino sketch
└── README.md             # Project documentation
```

## 🎓 Educational Applications

This project demonstrates:
- ADC and DAC usage on ESP32
- Sensor interfacing and signal conditioning
- PWM servo control
- Real-time energy monitoring algorithms
- State machine implementation
- Serial communication protocols
- Non-blocking concurrent task management

## 🔄 System Operation Flow

```
1. Initialize hardware and sensors
2. Continuous loop:
   ├─ Read temperature → Auto-control fan
   ├─ Check ultrasonic → Auto-open/close door
   ├─ Monitor LED timers → Auto-shutoff
   ├─ Process serial commands → Manual control
   └─ Update energy consumption tracking
```

## ⚠️ Safety Considerations

- Ensure proper voltage levels for all components (3.3V logic)
- Use appropriate current limiting resistors for LEDs
- Verify MOSFET heat dissipation for fan control
- Implement overcurrent protection on power supply
- Avoid direct connection of high-voltage solar panels without regulation

## 🐛 Troubleshooting

| Issue | Solution |
|-------|----------|
| DHT11 reads NaN | Check wiring and pull-up resistor |
| Servo jitters | Ensure stable 5V power supply |
| Fan doesn't respond | Verify MOSFET gate voltage and connections |
| LDR unstable readings | Increase filtering coefficient (alpha_ldr) |
| Serial commands ignored | Check baud rate (115200) and line ending settings |

## 📝 License

This project is developed for educational purposes at Universidad Militar Nueva Granada - Mechatronics Engineering Program.

## 👤 Author

**Daniel Araque**  
Mechatronics Engineering Student  
Universidad Militar Nueva Granada

## 🤝 Contributing

This is an educational project. Suggestions and improvements are welcome for learning purposes.

## 📧 Contact

For questions or collaboration:
- Repository: [DanielAraqueStudios/Inteligent-energy-Industry-system](https://github.com/DanielAraqueStudios/Inteligent-energy-Industry-system)

---

**Last Updated:** November 2025  
**Version:** 1.0  
**Status:** Active Development
