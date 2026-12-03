
# ESP32-S3 Stratum 1 GPS NTP Server (ESPHome)

This is a minimum viable product for a home-build stratum 1 Network Time Protocol (NTP) server. It will receive GPS time from a Stratum 0 atomic clock satellite. This way you will be able to provide accurate NTP services on your local network, even when there’s no internet to reach public NTP servers. It will also provide more accurate time than using public NTP servers on the Internet. This appliance connects to your local network so there’s less distance and less network hops compared to public NTP servers.

It runs on an ESP32-S3 with PoE ethernet. For GPS time the M8N-NEO GPS module is used and I've added an 2.4" OLED screen so it's not just some network device but is also usable for checking the time. It's designed to integrate with Home Assistent using ESPhome. It runs a custom low-latency UDP NTP server written in C++ driven by hardware interrups from the GPS 1 Pulse Per Second (PPS) signal. 

<img width="1600" height="940" alt="ESP32-NTP" src="https://github.com/user-attachments/assets/ec35113e-9638-41fa-a7ee-9169c90582f7" />
---

# Features:
Actual Stratum-1 precision using hardware interrupts (IRAM_ATTR) on the 1PPS pin for microsecond precision.\
Wired and PoE: using the W5500 ethernet chip on the LilyGO T-ETH Elite for low latency communication without wifi jitter. So it's one cable for both power and comminucation. \
GPS PPS config: Sends UBX config bytes on boot to force a 1Hz 100ms PPS pulse. This way PPS even works on M8N-NEO clones without flash memory. \
OLED 2.4" screen shows the actual time, so it's not just a network device. You could use it to sync your automatic/quartz watch! \
Adds GPS latitude/longitude and sattelite count as sensors in Home Assistant 

---

# Bill of Materials 
Microcontroller: LilyGO T-ETH Elite ESP32-S3 model: LILYGO-H744\
GPS Module: GY-GPSV3-NEO-M8N GNSS/GPS Module (If it has no PPS pin, you can solder it directly to pin 3 of the uBlox IC)\
Display: 2.42" OLED Display 128x64 pixels (I2C, SSD1309/SSD1306 compatible, Model: ZJY-2.42OLEDWHITE\
Wiring: F-F DuPont jumper wires. You could also solder the wires directly to the PCB. 

---

# Wiring & Pinout

*| Component | Pin | LilyGO T-ETH Elite (ESP32-S3) | Notes \
*| NEO-M8N GPS | VCC | 3V3 (or 5V depending on board) | Check your GPS module's voltage regulator \
*| NEO-M8N GPS | GND | GND | Common ground \ 
*| NEO-M8N GPS | TX | GPIO43 | UART RX on ESP32 \
*| NEO-M8N GPS | RX | GPIO44 | UART TX on ESP32 \
*| NEO-M8N GPS | PPS | GPIO41 | Hardware interrupt for 1Hz time pulse \
*| 2.42" OLED | VCC | 3V3 | Power \
*| 2.42" OLED | GND | GND | Common ground \
*| 2.42" OLED | SDA | GPIO17 | I2C Data \
*| 2.42" OLED | SCL | GPIO18 | I2C Clock \

> Note: The W5500 Ethernet pins (GPIO48, GPIO21, GPIO47, GPIO45, GPIO14) are internally routed on the LilyGO T-ETH Elite board and require no manual wiring.\
> Second note: GPIO17 does not mean pin 17 on the header of the ESP32, please check the pinout before connecting things. 

---

# Installation & Setup

1. Copy stratum1-ntp.yaml and ntp_server.h into your Home Assistant /config/esphome/ directory, ideally in a subdirectory. \
2. Rename secrets.yaml.example to secrets.yaml (or add the entry to your existing ESPHome secrets.yaml) and paste your own API encryption key.\
3. (Optional) Configure the manual_ip section in stratum1-ntp.yaml to give your NTP server a static IP address.\
4. Compile and flash the firmware to your LilyGO T-ETH Elite via ESPHome.\
5. Place the GPS antenna near a window or outdoors. Once at least 4 satellites (ideally 6–12+) are locked, the PPS LED will start blinking once per second and the NTP server will become active on UDP Port 123.

> Note: I've had M8N-NEOs where the LED did not blink while I picked up a PPS signal. The LED might have been broken, placed the wrong way, or incorrect resistors were used. This can be confusing as you might think the PPS is not working while it’s actually the LED that’s not working.  

---

## Testing Your NTP Server 

I highly recommend using Linux for testing the NTP server as Windows w32time was designed for Kerberos authentication where up to 5 minutes of time skew is acceptable.Windows is (in my opinion) not meant for microsecond accuracy as it has aggresive clock skewing and uses coarse polling intervals. To see the real accuracy of this NTP server, please test it from a Linux client using ntpdate or chrony. 

You can verify the offset and responsiveness from a prompt:

Linux: ntpdate -q 192.168.x.x\
Linux: chronyd -Q 'server 192.168.x.x iburst'\
Windows: w32tm /stripchart /computer:192.168.x.x /dataonly /samples:5


