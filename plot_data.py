import os
import glob
import csv

try:
    import matplotlib.pyplot as plt
except ImportError:
    print("Matplotlib belum terinstal. Silakan jalankan 'pip install matplotlib' terlebih dahulu.")
    exit(1)

def plot_rssi_snr(directory_path):
    # Cari semua file CSV hasil parsing
    file_pattern = os.path.join(directory_path, "*_Node_*.csv")
    csv_files = glob.glob(file_pattern)
    
    if not csv_files:
        print("Tidak ada file CSV yang ditemukan.")
        return

    for csv_file in csv_files:
        filename = os.path.basename(csv_file)
        base_name = os.path.splitext(filename)[0]
        
        rssi_data = []
        snr_data = []
        
        # Baca file CSV, deteksi delimiter secara otomatis (koma atau titik koma)
        with open(csv_file, 'r', encoding='utf-8') as f:
            # Deteksi delimiter
            first_line = f.readline()
            delim = ';' if ';' in first_line else ','
            f.seek(0)
            
            reader = csv.DictReader(f, delimiter=delim)
            for row in reader:
                try:
                    rssi = float(row["RSSI (dBm)"])
                    snr = float(row["SNR (dB)"])
                    rssi_data.append(rssi)
                    snr_data.append(snr)
                except (ValueError, KeyError) as e:
                    # Lewati baris jika data tidak valid/kosong atau tidak ada kolom
                    continue
        
        if not rssi_data or not snr_data:
            print(f"Data kosong di {filename}, dilewati.")
            continue
            
        print(f"Membuat grafik untuk {filename}...")
        
        # Buat figure dan subplots (2 baris, 1 kolom)
        fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 8), sharex=True)
        
        # Plot RSSI
        ax1.plot(rssi_data, color='blue', label='RSSI (dBm)', linewidth=1.5)
        ax1.set_title(f'Grafik RSSI dan SNR - {base_name}')
        ax1.set_ylabel('RSSI (dBm)')
        ax1.grid(True, linestyle='--', alpha=0.7)
        ax1.legend(loc='upper right')
        
        # Plot SNR
        ax2.plot(snr_data, color='orange', label='SNR (dB)', linewidth=1.5)
        ax2.set_xlabel('Index Data (Waktu)')
        ax2.set_ylabel('SNR (dB)')
        ax2.grid(True, linestyle='--', alpha=0.7)
        ax2.legend(loc='upper right')
        
        # Rapikan layout
        plt.tight_layout()
        
        # Simpan grafik sebagai gambar PNG
        output_image = os.path.join(directory_path, f"grafik_{base_name}.png")
        plt.savefig(output_image, dpi=150)
        plt.close()
        
        print(f"  -> Disimpan: {os.path.basename(output_image)}")

if __name__ == "__main__":
    current_directory = os.path.dirname(os.path.abspath(__file__))
    
    # Periksa dan buat direktori untuk menyimpan gambar jika diinginkan
    # (Di sini kita simpan di folder yang sama)
    
    print("Memulai pembuatan grafik...")
    plot_rssi_snr(current_directory)
    print("\nProses selesai!")
