import serial
import serial.tools.list_ports
import csv
import time
import os
import sys

def find_pico_port():
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        print("[-] No COM ports detected. Please plug in your Pico 2 W.")
        sys.exit(1)
    
    print("\nAvailable COM Ports:")
    for i, p in enumerate(ports):
        print(f"  [{i+1}] {p.device} - {p.description}")
    
    if len(ports) == 1:
        print(f"[+] Auto-selected: {ports[0].device}")
        return ports[0].device
    
    choice = input("\nSelect Port Number (or type COM port name e.g. COM15): ").strip()
    if choice.isdigit() and 1 <= int(choice) <= len(ports):
        return ports[int(choice)-1].device
    return choice

def main():
    port = find_pico_port()
    baud = 115200

    print("\n" + "="*55)
    print("  Industrial Thermal Runaway Dataset Collector")
    print("="*55)

    labels = ["normal", "load_heating", "runaway"]
    print("\nSelect Label to record:")
    print("  [1] normal       (Resting / gentle turn, 25°C - 35°C)")
    print("  [2] load_heating (Steady continuous turn, 35°C - 65°C)")
    print("  [3] runaway      (Fast aggressive spin, >80°C surge)")
    
    choice = input("\nEnter choice [1/2/3]: ").strip()
    if choice == "1":
        label = "normal"
    elif choice == "2":
        label = "load_heating"
    elif choice == "3":
        label = "runaway"
    else:
        label = choice if choice else "normal"

    duration_sec = 20
    dur_input = input(f"Recording duration in seconds [default: {duration_sec}s]: ").strip()
    if dur_input.isdigit():
        duration_sec = int(dur_input)

    # Create dataset directory
    out_dir = "dataset"
    os.makedirs(out_dir, exist_ok=True)
    
    # Generate unique filename: dataset/normal.1724123456.csv
    filename = os.path.join(out_dir, f"{label}.{int(time.time())}.csv")

    try:
        ser = serial.Serial(port, baud, timeout=1)
        ser.reset_input_buffer()  # Flush old buffered data
    except Exception as e:
        print(f"[-] Error opening {port}: {e}")
        print("[-] Please ensure no other Serial Monitor is open.")
        sys.exit(1)

    print(f"\n[+] Connected to {port} at {baud} baud.")
    print(f"[+] Recording class: '{label}' for {duration_sec} seconds...")
    print("    Get ready to turn the knob...")
    
    for count in range(3, 0, -1):
        print(f"    Starting in {count}...", end="\r")
        time.sleep(1)
    print("    >>> RECORDING NOW! Turn the knob! <<<          ")

    with open(filename, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["timestamp", "temperature", "dT_dt", "thermal_energy"])

        start_time = time.time()
        sample_count = 0

        while (time.time() - start_time) < duration_sec:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not line:
                continue

            # Skip header or status text if any
            if "CSV_HEADER" in line or "===" in line or "[" in line or "Rotary" in line:
                continue

            parts = line.split(",")
            if len(parts) != 3:
                continue

            try:
                temp = float(parts[0])
                dT_dt = float(parts[1])
                energy = float(parts[2])
            except ValueError:
                continue

            # Exact 50ms interval per sample (20 Hz)
            timestamp_ms = sample_count * 50
            writer.writerow([timestamp_ms, temp, dT_dt, energy])
            sample_count += 1

            elapsed = int(time.time() - start_time)
            remaining = max(0, duration_sec - elapsed)
            print(f"    [{remaining:02d}s left] Temp: {temp:6.2f} °C | Rate: {dT_dt:6.2f} °C/s | Samples: {sample_count}", end="\r")

    ser.close()
    print(f"\n\n[✓] Recording complete!")
    print(f"[✓] Saved {sample_count} samples to: {filename}")
    print(f"[✓] You can upload this file directly to Edge Impulse Studio under 'Data Acquisition' -> 'Upload existing data'!\n")

if __name__ == "__main__":
    main()
