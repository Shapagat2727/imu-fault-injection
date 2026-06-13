import serial
import csv
from datetime import datetime

PORT = "/dev/ttyACM0"      
BAUD = 115200

with serial.Serial(PORT, BAUD, timeout=1) as ser:
    filename = f"imu_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
    with open(filename, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["timestamp_ms", "Ax", "Ay", "Az", "Gx", "Gy", "Gz"])
        print(f"Saving to {filename} — Ctrl+C to stop")
        try:
            while True:
                line = ser.readline().decode("utf-8").strip()
                if line and len(line.split(",")) == 7:
                    writer.writerow(line.split(","))
                    f.flush()
                    print(line)
        except KeyboardInterrupt:
            print("Done.")