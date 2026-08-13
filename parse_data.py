import os
import glob
import csv
import re

def parse_pengujian_files(directory_path):
    """
    Mencari semua file yang berawalan 'pengujian' dan berekstensi .txt di directory_path,
    kemudian memparsing datanya dan menyimpannya ke dalam file CSV terpisah berdasarkan
    nama file pengujian dan Node.
    """
    # Cari semua file txt yang dimulai dengan "pengujian"
    file_pattern = os.path.join(directory_path, "pengujian*.txt")
    files = glob.glob(file_pattern)
    
    if not files:
        print("Tidak ada file txt pengujian yang ditemukan.")
        return

    # Siapkan header untuk tabel CSV
    headers = [
        "File Sumber", "Node", "SO2", "H2S", "Temperature (*C)", "Humidity (%)", 
        "Kecepatan Angin (kph)", "RSSI (dBm)", "SNR (dB)"
    ]
    
    total_data = 0
    # Iterasi setiap file txt
    for file_path in files:
        filename = os.path.basename(file_path)
        base_filename = os.path.splitext(filename)[0]
        print(f"\nMengakses file {filename}...")
        
        with open(file_path, 'r', encoding='utf-8') as f:
            content = f.read()
            
        # Bagi teks berdasarkan blok "----- DATA DITERIMA -----"
        blocks = content.split("----- DATA DITERIMA -----")
        
        # Dictionary untuk mengelompokkan data berdasarkan Node untuk file ini
        data_per_node = {}
        
        for block in blocks:
            if not block.strip():
                continue
                
            # Ekstrak data menggunakan regular expression
            node_match = re.search(r"Dari Node\s+:\s*(\d+)", block)
            if node_match:
                node = node_match.group(1)
                
                so2_match = re.search(r"Param 1 \(SO2\)\s+:\s*([0-9.]+)", block)
                h2s_match = re.search(r"Param 2 \(H2S\)\s+:\s*([0-9.]+)", block)
                temp_match = re.search(r"Param 3 \(Temp\):\s*([0-9.]+)", block)
                hum_match = re.search(r"Param 4 \(Hum\)\s+:\s*([0-9.]+)", block)
                wind_match = re.search(r"Param 5 \(Wind\):\s*([0-9.]+)", block)
                rssi_match = re.search(r"RSSI\s+:\s*([-\d.]+)", block)
                snr_match = re.search(r"SNR\s+:\s*([-\d.]+)", block)
                
                row_data = {
                    "File Sumber": filename,
                    "Node": node,
                    "SO2": so2_match.group(1) if so2_match else "",
                    "H2S": h2s_match.group(1) if h2s_match else "",
                    "Temperature (*C)": temp_match.group(1) if temp_match else "",
                    "Humidity (%)": hum_match.group(1) if hum_match else "",
                    "Kecepatan Angin (kph)": wind_match.group(1) if wind_match else "",
                    "RSSI (dBm)": rssi_match.group(1) if rssi_match else "",
                    "SNR (dB)": snr_match.group(1) if snr_match else ""
                }
                
                if node not in data_per_node:
                    data_per_node[node] = []
                data_per_node[node].append(row_data)
                total_data += 1
                
        # Simpan data dari masing-masing node ke file CSV terpisah
        for node, rows in data_per_node.items():
            output_csv = os.path.join(directory_path, f"{base_filename}_Node_{node}.csv")
            with open(output_csv, mode='w', newline='', encoding='utf-8') as csv_file:
                writer = csv.DictWriter(csv_file, fieldnames=headers)
                writer.writeheader()
                writer.writerows(rows)
            print(f"  -> Menyimpan {len(rows)} baris ke {os.path.basename(output_csv)}")
                
    print(f"\nSelesai! Total {total_data} baris data berhasil diparsing dan dipisahkan.")

if __name__ == "__main__":
    # Direktori tempat script dijalankan
    current_directory = os.path.dirname(os.path.abspath(__file__))
    
    parse_pengujian_files(current_directory)
