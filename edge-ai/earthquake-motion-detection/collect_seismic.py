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
    print("  Seismic Wave & Earthquake Dataset Collector")
    print("="*55)

    labels = ["ambient_quiet", "traffic_vibration", "seismic_earthquake"]
    print("\nSelect Label to record:")
    print("  [1] ambient_quiet       (Table completely still, geological baseline)")
    print("  [2] traffic_vibration   (Light table tapping / human footsteps)")
    print("  [3] seismic_earthquake  (Violent multi-axis shaking / lateral shock)")
    
    choice = input("\nEnter choice [1/2/3]: ").strip()
    if choice == "1":
        label = "ambient_quiet"
    elif choice == "2":
        label = "traffic_vibration"
    elif choice == "3":
        label = "seismic_earthquake"
    else:
        label = choice if choice else "ambient_quiet"

    duration_sec = 20
    dur_input = input(f"Recording duration in seconds [default: {duration_sec}s]: ").strip()
    if dur_input.isdigit():
        duration_sec = int(dur_input)

    # Create dataset directory
    out_dir = "dataset"
    os.makedirs(out_dir, exist_ok=True)
    
    # Generate unique filename: dataset/ambient_quiet.1724123456.csv
    filename = os.path.join(out_dir, f"{label}.{int(time.time())}.csv")

    try:
        ser = serial.Serial(port, baud, timeout=1)
        ser.reset_input_buffer()
    except Exception as e:
        print(f"[-] Error opening {port}: {e}")
        print("[-] Please ensure Thonny or Serial Monitor is disconnected.")
        sys.exit(1)

    print(f"\n[+] Connected to {port} at {baud} baud.")
    print(f"[+] Recording class: '{label}' for {duration_sec} seconds (50 Hz)...")
    print("    Get ready...")
    
    for count in range(3, 0, -1):
        print(f"    Starting in {count}...", end="\r")
        time.sleep(1)
    print("    >>> RECORDING NOW! <<<                          ")

    with open(filename, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["timestamp", "ax", "ay", "az", "amag", "sensitivity"])

        start_time = time.time()
        sample_count = 0

        while (time.time() - start_time) < duration_sec:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not line:
                continue

            # Skip header or banners
            if "CSV_HEADER" in line or "===" in line or "Ready" in line or "[" in line:
                continue

            parts = line.split(",")
            if len(parts) != 5:
                continue

            try:
                ax = float(parts[0])
                ay = float(parts[1])
                az = float(parts[2])
                amag = float(parts[3])
                sensitivity = float(parts[4])
            except ValueError:
                continue

            # Exact 20ms interval per sample (50 Hz)
            timestamp_ms = sample_count * 20
            writer.writerow([timestamp_ms, ax, ay, az, amag, sensitivity])
            sample_count += 1

            elapsed = int(time.time() - start_time)
            remaining = max(0, duration_sec - elapsed)
            print(f"    [{remaining:02d}s left] Amag: {amag:6.2f} m/s² | Sens: {sensitivity:4.2f}x | Samples: {sample_count}", end="\r")

    ser.close()
    print(f"\n\n[OK] Recording complete!")
    print(f"[OK] Saved {sample_count} samples to: {filename}")
    print(f"[OK] Ready to upload to Edge Impulse Studio!\n")

if __name__ == "__main__":
    main()
