# Wireless automatic weather station
<img width="1005" height="562" alt="image" src="https://github.com/user-attachments/assets/8c45eb0b-4f2a-4ad0-bdef-91fae38665bd" />

## Compnents Used

### BME680

### GILL WINDSONIC

### ARDUINO MEGA 2560

### DS3231 RTC

### MAX233 IC

### 20x4 LCD

### MicroSD Card Adapter

### Xbee USB Adapter

### XBee Module

## METHODOLOGY

### Data Acquisition:
BME680 sensor is interfaced via I²C to Arduino Mega for environmental data.

Gill Windsonic wind sensor uses RS232, with voltage levels converted to TTL using
MAX233 IC.

Wind sensor is connected to Arduino Mega’s Software serial (Pin 10, 7).

DS3231 RTC shares the same I²C bus to provide timestamps.

### Data Visualization:
The environmental data collected by sensors is displayed on the 20x4 LCD which is
connected using 4-bit parallel mode.

The collected data is stored in SD Card which is connected to Arduino through SPI.

### Wireless Data Transmission:
XBee Series 3 is connected through hardware serial port (e.g., Serial1) and placing it on
Xbee USB Adapter for wireless data transmission.

XBee modules are configured using XCTU software.

### Power Consumption Technique:
Power-down sleep mode is used to reduce power consumption.

Watchdog timer + external interrupt are used to wake the Arduino periodically.

The system runs for 30 seconds, then enters sleep mode automatically.

After waking, all sensors are read, data is displayed and transmitted, and the cycle repeats.

## RESULTS

<img width="938" height="507" alt="image" src="https://github.com/user-attachments/assets/bf885f88-2afb-4b64-8e89-c12a09bb223a" />
<img width="945" height="412" alt="image" src="https://github.com/user-attachments/assets/1172923f-565b-4dd0-9da9-6f7126e7e623" />
<img width="907" height="447" alt="image" src="https://github.com/user-attachments/assets/d7cbbaa8-80e3-4f21-b03f-dede641030c4" />
<img width="906" height="503" alt="image" src="https://github.com/user-attachments/assets/dd137664-3765-4c91-bb54-97ed4930fdf7" />






