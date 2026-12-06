
# ESP32-S3 Stratum 1 GPS NTP Server (ESPHome)

Relying on public NTP servers introduces two weaknesses to a local network: external dependency and asymmetric network jitter. If your internet connection drops, local timekeeping eventually drifts. Even when online, routing across multiple internet hops adds unpredictable latency. This project eliminates both bottlenecks by bringing a Stratum-1 time source directly in your local network. Driven by a uBlox NEO-M8N GPS receiver synchronized to Stratum-0 atomic clocks in orbit, this appliance delivers microsecond-level accuracy over wired PoE Ethernet—completely independent of the internet.
Built on a LilyGO ESP32-S3, it runs a custom low-latency C++ UDP NTP server triggered directly by hardware interrups (IRAM_ATTR) from the GPS 1 Pulse Per Second (1PPS) signal. I've integrated a 2.4" OLED display so it also functions as a physical reference clock. 

On the use of ESPHome: While ESPHome is used as a convenient deployment and monitoring tool, the NTP server itself runs baremetal on the ESP32. Home Assistent can go offline (or removed entirely) without affecting time synchronization on your network. Once set up, you could move this device to any location with GPS signal and offer accurate NTP services. 


<img width="1600" height="940" alt="ESP32-NTP" src="https://github.com/user-attachments/assets/ec35113e-9638-41fa-a7ee-9169c90582f7" />
---

# Features:
1. Actual Stratum-1 precision using hardware interrupts (IRAM_ATTR) on the 1PPS pin for microsecond precision.
2. Wired and PoE: using the ethernet chip on the LilyGO ESP32 for low latency communication without wifi jitter. So it's one cable for both power and comminucation. 
3. GPS PPS config: Sends UBX config bytes on boot to force a 1Hz 100ms PPS pulse. This way PPS even works on M8N-NEO clones without flash memory. 
4. OLED 2.4" screen shows the actual time, so it's not just another network device. 
5. Adds GPS latitude/longitude and sattelite count as sensors in Home Assistant 

---

# Bill of materials 
Microcontorller: LilyGO ESP32, model LILYGO-H744\
GPS Module: GY-GPSV3-NEO-M8N GNSS/GPS Module. There was no header on my module, so soldering is required .\
Display: 2.42" OLED Display 128x64 pixels (I2C, SSD1309/SSD1306 compatible)\
Wiring: F-F DuPont jumper wires. You could also solder the wires directly to the PCB. 

---

# Wiring & pinout

*| Component | Pin | LilyGO T-ETH Elite (ESP32-S3) | Notes \
*| NEO-M8N GPS | VCC | 3V3 (or 5V depending on board) | Check your GPS module's voltage regulator \
*| NEO-M8N GPS | GND | GND | Common ground \
*| NEO-M8N GPS | TX | GPIO43 | UART RX on ESP32 \
*| NEO-M8N GPS | RX | GPIO44 | UART TX on ESP32 \
*| NEO-M8N GPS | PPS | GPIO41 | Hardware interrupt for 1Hz time pulse \
*| 2.42" OLED | VCC | 3V3 | Power \
*| 2.42" OLED | GND | GND | Common ground \
*| 2.42" OLED | SDA | GPIO17 | I2C Data \
*| 2.42" OLED | SCL | GPIO18 | I2C Clock 


# Tapping the 1PPS Signal
Most generic NEO-M8N boards omit a dedicated PPS header pin to save board space. However, the signal is always present on pin 3 of the uBlox IC itself. Start counting counter-clockwise from the black dot in the bottom-left corner to find pin3. Instead of risking bridged pins on the fine IC legs, trace the line from pin 3 to a SMD resistor and solder your PPS wire there instead. It gives you a much larger mechanical anchor point. I used a PTO7 tip 0.8mm / 1/32" at 370°C / 700°F for this connection. 

<img width="1205" height="577" alt="inzoom-pin3" src="https://github.com/user-attachments/assets/95e4f238-4867-4d5b-b519-9c007611ed91" />

Here's the grey PPS wire I've soldered to the resistor:

<img width="645" height="479" alt="soldering" src="https://github.com/user-attachments/assets/cf643c71-c0bf-4c68-8244-3bfb8da27edc" />

> Note: The W5500 Ethernet pins (GPIO48, GPIO21, GPIO47, GPIO45, GPIO14) are internally routed on the LilyGO T-ETH Elite board and require no manual wiring.\
> Second note: GPIO pins and pin header are not the same! GPIO01 does NOT mean pin 1, please check the pinout from your ESP32. 

# Can it also offer wireless NTP services?
Technically yes since there’s a WiFi chip on the ESP32. However we’re putting in all this effort to achieve sub-millisecond precision and I don’t want to lose that to WiFi jitter. 

---

# Installation & setup
1. Copy stratum1-ntp.yaml and ntp_server.h into your Home Assistant /config/esphome/ directory, ideally in a subdirectory. 
2. Rename secrets.yaml.example to secrets.yaml (or add the entry to your existing ESPHome secrets.yaml) and paste your own API encryption key.
3. (Optional) Configure the manual_ip section in stratum1-ntp.yaml to give your NTP server a static IP address.
4. Compile and flash the firmware to your LilyGO via ESPHome.
5. Place the GPS antenna near a window or outdoors. Once at least 4 satellites (ideally 6–12+) are locked, the PPS LED will start blinking once per second and the NTP server will become active on UDP Port 123.


> Note: I've had M8N-NEOs where the LED did not blink while I picked up a PPS signal. The LED might have been broken, placed the wrong way, or incorrect resistors were used. This can be confusing as you might think the PPS is not working while it’s actually the LED that’s not working.  

---

## Testing the NTP server 

I highly recommend using Linux for testing the NTP server as Windows w32time was designed for Kerberos authentication where up to 5 minutes of time skew is acceptable.Windows is (in my opinion) not meant for microsecond accuracy as it has aggresive clock skewing and uses coarse polling intervals. To see the real accuracy of this NTP server, please test it from a Linux client using ntpdate or chrony. 

You can verify the offset and responsiveness from a prompt:

Linux: ntpdate -q 192.168.x.x\
Linux: chronyd -Q 'server 192.168.x.x iburst'\
Windows: w32tm /stripchart /computer:192.168.x.x /dataonly /samples:5


