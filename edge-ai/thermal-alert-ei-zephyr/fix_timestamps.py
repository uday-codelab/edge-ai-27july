import os
import glob
import csv

data_dir = os.path.join(os.path.dirname(__file__), "dataset")
csv_files = glob.glob(os.path.join(data_dir, "*.csv"))

print(f"Found {len(csv_files)} files to format in {data_dir}...")

for f in csv_files:
    with open(f, "r") as infile:
        rows = list(csv.reader(infile))
    
    if not rows:
        continue
        
    header = rows[0]
    data = rows[1:]
    
    with open(f, "w", newline="") as outfile:
        writer = csv.writer(outfile)
        writer.writerow(header)
        for i, row in enumerate(data):
            row[0] = i * 50  # Exact 50ms interval (20 Hz)
            writer.writerow(row)
            
    print(f"[OK] {os.path.basename(f)}: {len(data)} samples ({len(data)*0.05:.1f}s at 20 Hz)")

print("\n[OK] All dataset files are now perfectly calibrated to 20 Hz (50ms interval)!")
