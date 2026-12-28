<html><body>
<!--StartFragment--><html><head></head><body><h1>Remote Management System using (ESP-32D)</h1>
<p>Remote monitoring and control for a mains appliance. An ESP32 measures voltage, current, power, frequency, temperature, humidity and pressure, switches the appliance through a relay, and reports through Telegram and an optional website. It keeps running on a battery during grid or generator outages.</p>
<h2>Features</h2>
<ul>
<li><strong>Electrical readings:</strong> voltage (V), frequency (Hz), current (A), real power (W), apparent power (VA), power factor and energy (kWh, saved to flash).</li>
<li><strong>Environment:</strong> temperature and humidity (AHT10/AHT20), pressure (BMP280).</li>
<li><strong>Remote control:</strong> <code>/on</code>, <code>/off</code> and <code>/status</code> through a Telegram bot, limited to authorized chat IDs.</li>
<li><strong>Daily CSV log:</strong> one row every 5 minutes, sent automatically between 23:50 and 23:59 and on demand with <code>/report</code>.</li>
<li><strong>Battery backup:</strong> the ESP32 and voltage sensor run from an 18650 cell, so outages are detected and reported.</li>
</ul>
<h2>Hardware</h2>

Part | Purpose | ESP32 pin
-- | -- | --
ZMPT101B | Mains voltage and frequency (parallel tap, L and N) | GPIO34
ACS712-30A | Appliance current (in series with Live) | GPIO35 (via 10k/20k divider and 0.1µF)
Relay module | Switches the appliance Live | GPIO26 (IN1)
BMP280 | Pressure | I2C, GPIO21 (SDA), GPIO22 (SCL)
AHT10/AHT20 | Temperature and humidity | I2C, same bus
ESP32-D (38-pin) | Controller, WiFi and Telegram |  


<h2>Safety</h2>
<ul>
<li><strong>Mains voltage is lethal.</strong> Disconnect mains before wiring or adjusting the ZMPT101B or ACS712. Keep the mains side inside an insulated enclosure.</li>
<li><strong>Test the relay without an appliance first</strong>, and check the wiring with a multimeter before connecting mains.</li>
<li><strong>Use proper fusing and insulated terminals</strong> on the mains side.</li>
</ul>
<h2>Troubleshooting</h2>
<ul>
<li><strong>Voltage reads non-zero with nothing connected:</strong> check <code>MAINS_PRESENT_V</code>, and that the ZMPT101B is powered from 3V3.</li>
<li><strong>Current reads a steady offset:</strong> check the ACS712 gets a clean 5V, and that the divider junction sits near 1.67V with no current.</li>
<li><strong>Power reads negative under load:</strong> swap the ACS712's IP+ and IP- wires.</li>
<li><strong>Environment shows "not responding":</strong> check I2C wiring on GPIO21 and GPIO22, and that both modules are on 3V3.</li>
<li><strong>Telegram doesn't reply:</strong> check the bot token, and that your chat ID is in <code>AUTHORIZED_CHAT_IDS</code>.</li>
</ul>
<h2>Licence</h2>
<p>Incoming!!</p></body></html><!--EndFragment-->
</body>
</html>
