"""Merekam data akselerometer dari ESP32 lewat serial dan menyimpannya ke CSV."""
import csv
import os

import serial

PORT = "COM12"  # sesuaikan dengan port ESP32 kamu
FILE = "dataset_aktivitas.csv"
POSISI = "pergelangan"
FS = 50
BUANG = 3  # detik awal yang dibuang

ser = serial.Serial(PORT, 115200, timeout=2)

if not os.path.exists(FILE):
    with open(FILE, "w", newline="") as f:
        csv.writer(f).writerow(
            ["timestamp_ms", "subjek", "sesi", "posisi", "ax", "ay", "az", "label"]
        )


def ts_awal(subjek, sesi, label):
    # kalau subjek, sesi, dan label sudah ada (diam duduk lalu berdiri),
    # timestamp dilanjutkan
    terakhir = -1000 // FS
    with open(FILE) as f:
        for r in csv.DictReader(f):
            if r["subjek"] == subjek and r["sesi"] == sesi and r["label"] == label:
                terakhir = max(terakhir, int(r["timestamp_ms"]))
    return terakhir + 1000 // FS


while True:
    subjek = input("subjek (kosong = selesai): ").strip()
    if subjek == "":
        break
    sesi = input("sesi (1 atau 2): ").strip()
    label = input("label (diam/jalan/lari): ").strip().lower()
    durasi = int(input("durasi detik: "))

    awal = ts_awal(subjek, sesi, label)
    if awal > 0 and label != "diam":
        print("peringatan: data ini sudah ada. Hapus barisnya di CSV dulu kalau mau rekam ulang")

    input("tekan Enter lalu langsung mulai bergerak")
    ser.reset_input_buffer()
    data = []
    while len(data) < (durasi + BUANG) * FS:
        p = ser.readline().decode(errors="ignore").strip().split(",")
        if len(p) == 3:
            try:
                data.append([float(x) for x in p])
            except ValueError:
                pass
    data = data[BUANG * FS:]

    with open(FILE, "a", newline="") as f:
        w = csv.writer(f)
        for i, (ax, ay, az) in enumerate(data):
            w.writerow([awal + i * 1000 // FS, subjek, sesi, POSISI, ax, ay, az, label])
    print("tersimpan", len(data), "baris")
