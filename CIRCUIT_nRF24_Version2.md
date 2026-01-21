# SolMate nRF24L01+ Complete Circuit Connections

## ⚠️ CRITICAL NOTES BEFORE WIRING

1. **nRF24L01+ MUST use 3.3V** - Using 5V will damage the module!
2. **Add 10µF capacitor** between VCC and GND on nRF24 module (very close to module)
3. **Use nRF24L01+ with +PA +LNA** version for better range (external antenna)
4. **Keep wires short** between ESP32/Arduino and nRF24 module
5. **Common ground** - All grounds must be connected together

---

## RECEIVER SIDE (Robot - ESP32)

### Complete Pin Connections Table

| Component | Pin | ESP32 GPIO | Notes |
|-----------|-----|------------|-------|
| **nRF24L01+ Module** ||||
| VCC | - | 3.3V | ⚠️ NOT 5V! Add 10µF cap |
| GND | - | GND | Common ground |
| CE | - | GPIO 22 | Chip Enable |
| CSN | - | GPIO 21 | Chip Select |
| SCK | - | GPIO 18 | SPI Clock |
| MOSI | - | GPIO 23 | SPI Master Out |
| MISO | - | GPIO 19 | SPI Master In |
| **Motor Driver L298N** ||||
| IN1 | - | GPIO 26 | Left Motor Forward |
| IN2 | - | GPIO 27 | Left Motor Backward |
| IN3 | - | GPIO 32 | Right Motor Forward |
| IN4 | - | GPIO 33 | Right Motor Backward |
| ENA | - | GPIO 25 | Left Motor Speed (PWM) |
| ENB | - | GPIO 14 | Right Motor Speed (PWM) |
| 12V | - | Battery+ | Motor power supply |
| GND | - | Common GND | Ground |
| 5V Out | - | (Optional) | Can power ESP32 |
| **Cleaning System** ||||
| Brush Motor | - | GPIO 13 | Via MOSFET/Driver |
| Water Pump | - | GPIO 12 | Via MOSFET/Relay |
| **Status LEDs** ||||
| Red LED | Anode | GPIO 2 → 220Ω → LED → GND |
| Green LED | Anode | GPIO 4 → 220Ω → LED → GND |
| Blue LED | Anode | GPIO 5 → 220Ω → LED → GND |
| **Battery Monitor** ||||
| Voltage Divider | - | GPIO 34 | Analog input |

### Detailed Circuit Diagrams

#### 1. nRF24L01+ Connection to ESP32

```
┌─────────────────┐
│   nRF24L01+     │
│   +PA +LNA      │
├─────────────────┤
│ 1  GND    ●─────┼─── GND (ESP32)
│ 2  VCC    ●─────┼─── 3.3V (ESP32) ⚠️
│ 3  CE     ●─────┼─── GPIO 22
│ 4  CSN    ●─────┼─── GPIO 21
│ 5  SCK    ●─────┼─── GPIO 18
│ 6  MOSI   ●─────┼─── GPIO 23
│ 7  MISO   ●─────┼─── GPIO 19
│ 8  IRQ    ○     │    (Not used)
└─────────────────┘
         │
    [10µF Cap]  ← CRITICAL!  Add between VCC & GND
         │
        GND

⚠️ Power Requirement: 
   - Voltage: 3.3V ONLY
   - Current: Up to 115mA (peak)
   - Use dedicated 3.3V regulator if possible
```

#### 2. Motor Driver L298N Complete Wiring

```
┌────────────────────────────────────┐
│          L298N Motor Driver         │
├────────────────────────────────────┤
│                                     │
│  [IN1] ●─── GPIO 26 (ESP32)        │
│  [IN2] ●─── GPIO 27                │
│  [IN3] ●─── GPIO 32                │
│  [IN4] ●─── GPIO 33                │
│  [ENA] ●─── GPIO 25 (PWM)          │
│  [ENB] ●─── GPIO 14 (PWM)          │
│                                     │
│  [12V] ●─── Battery+ (12V)         │
│  [GND] ●─── Common GND             │
│  [5V]  ○─── (Optional:  Power ESP32)│
│                                     │
│  [OUT1]●───┐                       │
│  [OUT2]●───┼─── Left Motor         │
│            └                        │
│  [OUT3]●───┐                       │
│  [OUT4]●───┼─── Right Motor        │
│            └                        │
└────────────────────────────────────┘

Motor Connections:
  - OUT1 & OUT2: Left Drive Motor
  - OUT3 & OUT4: Right Drive Motor
  - Motor polarity can be reversed if direction is wrong
```

#### 3. Cleaning System with MOSFET (IRF540N)

```
Brush Motor Circuit:
                           +12V (Battery)
                             │
                          [Brush]
                          [Motor]
                             │
    ESP32                    D (Drain)
    GPIO 13 ──[1kΩ]──── G ──┤ IRF540N
                            │  MOSFET
                            S (Source)
                            │
          ┌─────────────────┴────── GND
          │
       [10kΩ] (Pull-down)
          │
         GND

Water Pump Circuit (same as above):
                           +12V
                             │
                          [Water]
                          [Pump ]
                             │
    ESP32                    D
    GPIO 12 ──[1kΩ]──── G ──┤ IRF540N
                            │
                            S
                            │
          ┌─────────────────┴────── GND
          │
       [10kΩ]
          │
         GND

Alternative:  Use 5V Relay Module
    GPIO 12/13 → Relay IN
    Relay COM  → Battery+
    Relay NO   → Motor/Pump +
    Motor/Pump - → GND
```

#### 4. Battery Voltage Monitor (Voltage Divider)

```
Battery Voltage Monitoring: 

    Battery+ (12.6V max)
         │
         ├──[R1: 10kΩ]──┬──[R2: 10kΩ]── GND
         │              │
         │           GPIO 34
         │           (ADC Input)
         │
         │
    To Motor Driver
    & Power System

Calculation:
  - Input:  12.6V (max)
  - Divided by 2: 6.3V
  - Need another divider or use 30kΩ + 10kΩ
  
Better Configuration (for 12V battery):
    Battery+ ──[30kΩ]──┬──[10kΩ]── GND
                        │
                     GPIO 34
                     (reads max 3.15V)

Formula:  Vout = Vin × (R2 / (R1 + R2))
         3.15V = 12.6V × (10k / 40k)
```

#### 5. Status LED Connections

```
Each LED Circuit (same for all 3):

ESP32                      
GPIO 2 ────[220Ω]────┬──►|──── GND  (Red LED)
GPIO 4 ────[220Ω]────┬──►|��─── GND  (Green LED)
GPIO 5 ────[220Ω]────┬──►|──── GND  (Blue LED)

LED Orientation:
  ──►|──  = Anode(+) to resistor, Cathode(-) to GND
```

#### 6. Complete Power System

```
Power Distribution Diagram:

                    ┌──── Solar Panel (12V, 10W+)
                    │
                    ↓
    ┌───────────────────────────┐
    │  Solar Charge Controller  │
    └───────────────────────────┘
                    │
                    ↓
    ┌───────────────────────────┐
    │  3S LiPo Battery (11.1V)  │
    │      2200-5000mAh         │
    └───────────────────────────┘
            │               │
            │               └────→ Voltage Divider → GPIO 34
            │
            ├──────────→ L298N Motor Driver (12V input)
            │                 │
            │                 └──→ 4x Drive Motors
            │
            ├──────────→ MOSFETs → Brush Motor + Water Pump
            │
            │           ┌──────────────────┐
            └──────────→│ Buck Converter   │
                        │ 12V → 5V, 2A     │
                        └──────────────────┘
                                │
                                ├──→ ESP32 VIN (5V)
                                │
                                └──→ 3.3V LDO Regulator
                                      │
                                      └──→ nRF24L01+ (3.3V)

Capacitors to Add:
  - 100µF near ESP32 power input
  - 10µF near nRF24L01+ power pins
  - 100µF near motor driver power input
```

---

## TRANSMITTER SIDE (Remote - Arduino Nano)

### Complete Pin Connections Table

| Component | Pin | Arduino | Notes |
|-----------|-----|---------|-------|
| **nRF24L01+ Module** ||||
| VCC | - | 3.3V | Via AMS1117 regulator |
| GND | - | GND | Common ground |
| CE | - | D9 | Chip Enable |
| CSN | - | D10 | Chip Select |
| SCK | - | D13 | SPI Clock |
| MOSI | - | D11 | SPI Master Out |
| MISO | - | D12 | SPI Master In |
| **Joystick Module** ||||
| VCC | - | 5V | Joystick power |
| GND | - | GND | Ground |
| VRx | - | A0 | X-axis analog |
| VRy | - | A1 | Y-axis analog |
| SW | - | D2 | Button (optional) |
| **Control Buttons** ||||
| Clean Button | - | D3 → GND | Internal pull-up |
| E-Stop Button | - | D4 → GND | Internal pull-up |
| **Status LEDs** ||||
| Power LED (Green) | - | D5 → 220Ω → LED → GND |
| TX LED (Blue) | - | D6 → 220Ω → LED → GND |
| Error LED (Red) | - | D7 → 220Ω → LED → GND |

### Detailed Circuit Diagrams

#### 1. nRF24L01+ with 3.3V Regulator (Arduino Nano)

```
CRITICAL:  Arduino Nano 3.3V pin cannot supply enough current!
Use dedicated regulator: 

Battery/VIN (7-12V)
      │
      ├────→ Arduino VIN pin
      │
      │   ┌──────────────────┐
      └──→│  AMS1117-3.3V    │
          │  Voltage Reg.     │
          │                  │
          │ IN ●      ● OUT  │──→ nRF24 VCC (3.3V)
          │          │       │       │
          │ GND●     ● GND   │       ├─[10µF]─ GND
          └──────────────────┘       │
                                [100nF]
                                     │
                                    GND

nRF24L01+ Pinout (Top View):
    ┌─────────────┐
    │  ●●●●       │ ← Antenna
    │  ●●●●       │
    └─────────────┘
    │││││││││
    │││││││└── IRQ (not used)
    ││││││└─── MISO → D12
    │││││└──── MOSI → D11
    ││││��───── SCK  → D13
    │││└────── CSN  → D10
    ││└─────── CE   → D9
    │└──────── VCC  → 3.3V (via regulator)
    └───────── GND  → GND

⚠️ Add capacitors: 
   - 10µF electrolytic (close to nRF24)
   - 100nF ceramic (parallel to 10µF)
```

#### 2. Joystick Module Connection

```
Analog Joystick Module: 

    ┌─────────────────┐
    │   [Joystick]    │
    │                 │
    │  VCC  ●────────┼─── 5V (Arduino)
    │  GND  ●────────┼─── GND
    │  VRx  ●────────┼─── A0 (X-axis)
    │  VRy  ●────────┼─── A1 (Y-axis)
    │  SW   ●────────┼─── D2 (optional button)
    └─────────────────┘

Typical Values:
  - Center Position: ~512 (10-bit ADC)
  - X-axis: 0 (left) to 1023 (right)
  - Y-axis: 0 (down) to 1023 (up)
  - SW: LOW when pressed (use INPUT_PULLUP)
```

#### 3. Control Buttons with Internal Pull-ups

```
Simple Button Connections (no external resistors needed):

Clean Button: 
    D3 (INPUT_PULLUP) ──┬── [Button] ── GND
                         │
                    (Internal 20kΩ 
                     pull-up enabled)

Emergency Stop Button:
    D4 (INPUT_PULLUP) ──┬── [Button] ── GND
                         │
                    (Internal pull-up)

Button Logic:
  - Not Pressed: Pin reads HIGH (5V via pull-up)
  - Pressed: Pin reads LOW (connected to GND)

Alternative with External Pull-ups:
    5V ──[10kΩ]──┬── Button Pin (D3/D4)
                 │
             [Button]
                 │
                GND
```

#### 4. Status LED Indicators

```
LED Circuits:

Power LED (Green - Always ON when powered):
    D5 ──[220Ω]──┬──►|── GND
                  └─ Green LED

TX LED (Blue - Blinks when transmitting):
    D6 ──[220Ω]──┬──►|── GND
                  └─ Blue LED

Error LED (Red - ON when connection lost):
    D7 ──[220Ω]──┬──►|── GND
                  └─ Red LED

LED Resistor Calculation:
  Vf (LED forward voltage): ~2V (red), ~3V (blue/green)
  If (LED current): 10-20mA
  R = (Vsource - Vf) / If
  R = (5V - 2V) / 0.015A = 200Ω → Use 220Ω
```

#### 5. Remote Controller Power System

```
Power Options:

Option 1: 2S LiPo Battery (7. 4V)
    Battery+ ──[Switch]── VIN (Arduino)
    Battery- ───────────── GND
         │
    [100µF Cap]
         │
        GND

Option 2: 9V Battery (simple but shorter life)
    9V+ ──[Switch]── VIN (Arduino)
    9V- ───────────── GND

Option 3: 3x AA or 18650 (recommended for long life)
    Battery Pack (6-8.4V) ──[Switch]── VIN
    Battery- ──────────────────────── GND

Complete Power Distribution:
    Battery+
        │
    [Switch]
        │
        ├───→ Arduino VIN
        │       │
        │       ├───→ 5V Rail → Joystick
        │       │
        │       └───→ Internal 3.3V (insufficient!)
        │
        └───→ AMS1117-3.3V Regulator
                  │
                  └───→ nRF24L01+ (3.3V)
```

#### 6. Complete Remote Controller Schematic

```
┌────────────────────────────────────────────────────────┐
│               REMOTE CONTROLLER SCHEMATIC               │
└────────────────────────────────────────────────────────┘

         Battery (7.4V - 9V)
              │
          [Switch]
              │
              ├─────────────┐
              │             │
              VIN       ┌───┴────┐
               │        │AMS1117 │
          ┌────┴────┐   │  3.3V  │
          │ Arduino │   └───┬────┘
          │  Nano   │       │ 3.3V
          │         │       │
          │ D9  ────┼───────┼─── CE  ┐
          │ D10 ────┼───────┼─── CSN │
          │ D11 ────┼───────┼─── MOSI│  nRF24L01+
          │ D12 ────┼───────┼─── MISO│  +PA +LNA
          │ D13 ────┼───────┼─── SCK │
          │         │       └─── VCC ┘
          │         │        ├─[10µF]─ GND
          │         │
          │ A0  ────┼─────── VRx ┐
          │ A1  ────┼─────── VRy │ Joystick
          │ D2  ────┼─────── SW  │ Module
          │ 5V  ────┼─────── VCC ┘
          │         │
          │ D3  ────┼───[Button]─── GND (Clean)
          │ D4  ────┼───[Button]─── GND (E-Stop)
          │         │
          │ D5  ────┼───[220Ω]───►|─ GND (Power LED)
          │ D6  ────┼───[220Ω]───►|─ GND (TX LED)
          │ D7  ────┼───[220Ω]───►|─ GND (Error LED)
          │         │
          │ GND ────┼─────────── Common GND
          └─────────┘
```

---

## ASSEMBLY TIPS

### 1. nRF24L01+ Module Preparation
```
✓ Solder header pins if not pre-soldered
✓ Solder 10µF capacitor directly on module (VCC to GND)
✓ Use short, thick wires (< 10cm)
✓ Test module with example code before full assembly
```

### 2. Wire Gauge Recommendations
```
- Power (12V): 18-20 AWG
- Motors: 20-22 AWG  
- Signal (GPIO): 24-26 AWG
- nRF24 connections: 26-28 AWG (short as possible)
```

### 3. Testing Sequence
```
1. Test nRF24 modules separately (ping/pong example)
2. Test motor driver with manual switches
3. Test joystick readings (Serial monitor)
4. Test each GPIO output individually
5. Integrate and test complete system
```

### 4. Troubleshooting Guide

| Problem | Solution |
|---------|----------|
| nRF24 not detected | Check 3.3V power, add capacitor, shorten wires |
| Short range (<10m) | Use +PA +LNA version, check antenna orientation |
| Random disconnections | Add 10µF cap, use shielded wires, separate power |
| Joystick jittery | Add 100nF caps on VRx/VRy, increase deadzone |
| Motors not spinning | Check L298N jumpers, verify PWM pins, test voltage |
| ESP32 resets randomly | Add 100µF cap on power, use separate motor power |

---

## COMPONENT SPECIFICATIONS

### nRF24L01+ Modules
```
Standard Version:
  - Range: ~100m (open space)
  - Power: 3.3V, 13mA (RX), 11mA (TX)
  - Not recommended for this project

+PA +LNA Version (Recommended):
  - Range: 300-1000m (open space)
  - Power: 3.3V, 115mA (peak)
  - External antenna
  - Cost: $3-5
```

### Power Regulators
```
AMS1117-3.3V: 
  - Input: 4.5V - 12V
  - Output: 3.3V, 1A
  - Dropout: 1.2V
  - Cost: $0.50

Alternative: LM1117-3.3V (same specs)
```

### Motor Driver L298N
```
Specifications:
  - Logic voltage: 5V
  - Motor voltage: 5V - 35V
  - Max current: 2A per channel
  - Built-in 5V regulator (for low power loads)
```

---

## SAFETY WARNINGS

⚠️ **CRITICAL SAFETY NOTES**: 

1. **Never connect nRF24L01+ to 5V** - Permanent damage! 
2. **Always add capacitors** near nRF24 and ESP32
3. **Separate motor and logic grounds** at power source only
4. **Use proper MOSFETs** - Ensure Vgs < 5V for logic level
5. **Add flyback diodes** across motors (included in L298N)
6. **Battery protection** - Use charge controller with over-discharge protection
7. **Emergency stop** - Always accessible and tested
8. **Fuse protection** - Add 5A fuse on battery positive line

---

## PCB LAYOUT TIPS (If designing custom PCB)

```
✓ Keep nRF24 traces short and thick
✓ Ground plane under nRF24 module
✓ Separate analog and digital grounds (star ground)
✓ Place decoupling caps close to IC power pins
✓ Route motor traces away from RF section
✓ Use 2-layer board minimum
✓ Add mounting holes for nRF24 module
```

---

## FINAL WIRING CHECKLIST

Before powering on: 

□ All grounds connected together (common ground)
□ nRF24 powered from 3.3V (NOT 5V!)
□ 10µF capacitor on nRF24 VCC/GND
□ Voltage divider values verified (won't exceed 3.3V)
□ Motor driver power connected to battery
□ All GPIO pins double-checked against code
□ No short circuits (check with multimeter)
□ Battery voltage correct (11.1V - 12.6V)
□ Emergency stop button accessible
□ LEDs have current-limiting resistors

---

**📌 REMEMBER**:  Test each subsystem individually before connecting everything! 

Good luck with your SolMate robot!  🤖🌞