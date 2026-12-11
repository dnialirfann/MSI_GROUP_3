"""MCTA3203 Week 8: Bluetooth temperature monitor + fan control (PC side)

1. Pair the HC-05 (PIN 1234 or 0000) or ESP32_TempMonitor with your PC first.
2. Set PORT below to its Bluetooth serial port:
     Windows: Bluetooth settings > More Bluetooth options > COM Ports tab
              -> use the 'Outgoing' port (e.g. COM5)
     macOS:   '/dev/cu.HC-05' or '/dev/cu.ESP32_TempMonitor'
3. Run:  pip install pyserial matplotlib   then   python bt_monitor.py
4. Type FAN ON / FAN OFF and press Enter. Type q to stop, save CSV and plot.
"""
import csv
import threading
import time

import matplotlib.pyplot as plt
import serial

PORT = 'COM11'   # <-- change this
BAUD = 9600

ser = serial.Serial(PORT, BAUD, timeout=1)
times, temps = [], []
events = []          # (time, command) so you can show commands on the graph
running = True
t0 = time.time()


def reader():
    """Runs in the background: reads temperatures while you type commands."""
    while running:
        try:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
        except serial.SerialException:
            break
        if not line:
            continue
        if line.startswith('#'):                 # status message from Arduino
            print(f"[Arduino] {line[1:].strip()}")
            continue
        try:
            temp = float(line)
        except ValueError:
            continue                             # ignore partial/garbled lines
        times.append(time.time() - t0)
        temps.append(temp)
        print(f"t = {times[-1]:6.1f} s   Temperature: {temp:.1f} °C")


threading.Thread(target=reader, daemon=True).start()
print("Commands: FAN ON | FAN OFF | q (quit)")

try:
    while True:
        cmd = input().strip()
        if cmd.lower() == 'q':
            break
        if cmd:
            ser.write((cmd.upper() + '\n').encode('utf-8'))
            events.append((time.time() - t0, cmd.upper()))
except KeyboardInterrupt:
    pass
finally:
    running = False
    time.sleep(1.2)
    ser.close()

# Save data for the report
with open('temperature_log.csv', 'w', newline='') as f:
    writer = csv.writer(f)
    writer.writerow(['time_s', 'temperature_C'])
    writer.writerows(zip(times, temps))
print("Saved temperature_log.csv")

# Plot temperature vs time, with command markers
plt.plot(times, temps, marker='o', label='Temperature')
for t, c in events:
    plt.axvline(t, linestyle='--', color='green' if c == 'FAN ON' else 'red')
    plt.text(t, max(temps, default=0), c, rotation=90, va='top', fontsize=8)
plt.title('Remote Temperature Monitoring via Bluetooth')
plt.xlabel('Time (s)')
plt.ylabel('Temperature (°C)')
plt.grid(True)
plt.show()