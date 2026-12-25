# Board and pinout

The [LCDWiki product page](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display), [schematic](https://www.lcdwiki.com/res/ES3C28P/2.8inch_ESP32-S3_Display_Schematic.pdf), [Arduino examples guide](https://www.lcdwiki.com/res/ES3C28P/2.8inch_ES3C28P_ES3N28P_arduino_Demo_Instructions.pdf) and [LCD initialization](https://www.lcdwiki.com/res/ES3C28P/ILI9341V_Init.txt) describe this board profile. The tested unit matches the pinout below. Similar-looking ESP32 displays can use different wiring.

Compare both sides of the board with the manufacturer photos. Confirm **ES3C28P**, touch variant, ESP32-S3 with 16 MB flash and 8 MB OPI PSRAM. Stop on ES3N28P, ESP32-2432S028, a different revision with changed wiring, or an unreadable marking. Request review with photos if uncertain.

| Function | Configuration |
|---|---|
| ILI9341V | SPI 20 MHz, RGB565, CS 10, DC 46, clock 12, MOSI 11, MISO 13 |
| Reset and light | Shared EN, software reset, PWM 45 active high |
| FT6336G | Address 0x38, SDA 16, SCL 15, reset 18, polling, IRQ 17 unused |
| Optional DS3231 | Address 0x68 on the same I²C bus as touch. SDA → GPIO 16, SCL → GPIO 15, GND → GND, 3.3 V → VCC on a 3.3 V-compatible module |
| Landscape | TFT_eSPI rotation 5 selects vendor MADCTL 0x68. Touch assumes x = raw y, y = 239 − raw x. Flipped mode uses rotation 7, x = 319 − raw y and y = raw x |
| Audio | GPIO1 high to disable amplifier. Codec unused |
| USB | Native USB CDC, no external wiring to strapping pins |

Use regulated USB 5 V power. Never connect to vehicle 12 V. Test on the bench or while parked. Keep the installation clear of the driver's view and airbags.
