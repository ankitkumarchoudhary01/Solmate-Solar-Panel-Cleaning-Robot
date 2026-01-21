# Required Libraries

## For Both Transmitter and Receiver

### nRF24L01+ Library
**Library**: RF24 by TMRh20
**Installation**:
1. Arduino IDE → Sketch → Include Library → Manage Libraries
2. Search "RF24"
3. Install "RF24 by TMRh20"

**Or download**: https://github.com/nRF24/RF24

### SPI Library
- Built-in with Arduino IDE (no installation needed)

## Hardware Requirements

### nRF24L01+ Module
- **Standard version**: ~100m range (indoor)
- **+PA +LNA version** (recommended): ~300m range (outdoor)
- **Important**:  Requires 3.3V power, draws up to 115mA

### Power Considerations
- Add 10µF capacitor across VCC/GND near nRF24 module
- Use dedicated 3.3V regulator (not Arduino 3.3V pin - insufficient current)
- Recommended: AMS1117-3.3V regulator

### Antenna
- Standard PCB antenna:  ~100m
- External antenna (+PA +LNA): 300-1000m