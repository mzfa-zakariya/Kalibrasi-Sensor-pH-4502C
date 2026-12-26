# Panduan Program

Penjelasan rinci untuk [`ph4502c_kalibrasi.ino`](../ph4502c_kalibrasi/ph4502c_kalibrasi.ino): perintah, rumus, dan format data. Tutorial lengkapnya ada di [README](../README.md).

## Alur program

```mermaid
flowchart TD
    A[Baca ADC 10 kali dalam 20 ms] --> B[Median 5 sampel]
    B --> C[Moving average 20 nilai]
    C --> D[Tegangan PO]
    D --> E{Tegangan wajar?}
    E -- Tidak --> F[CEK_SENSOR]
    E -- Ya --> G{Sudah dikalibrasi?}
    G -- Belum --> H[Kolom pH dikosongkan]
    G -- Sudah --> I[Interpolasi dan kompensasi suhu]
    I --> J[Tampilkan pH]
```

## Persiapan

1. Isi `ADC_REF_VOLT` dan nilai buffer sesuai alatmu, lalu unggah program.
2. Buka Serial Monitor pada **9600 baud** dengan akhiran baris **Newline**.
3. Atur offset modul seperti di [README bagian 5](../README.md#5-kalibrasi-hardware-offset).

## Perintah

| Perintah | Fungsi |
|---|---|
| `CAL7` | Mencatat titik pH 7 dan memulai kalibrasi baru |
| `CAL4` | Mencatat titik pH 4 |
| `CAL10` | Mencatat titik pH 10 |
| `SUHU 28.5` | Mengatur suhu cairan dalam °C (pakai titik, bukan koma) |
| `INFO` | Menampilkan data kalibrasi dan sensitivitas |
| `HAPUS` | Menghapus kalibrasi dari EEPROM |
| `BANTUAN` | Menampilkan daftar perintah |

Huruf besar atau kecil sama saja.

## Langkah kalibrasi

1. Ukur suhu buffer, lalu ketik misalnya `SUHU 27`.
2. Masukkan probe ke buffer pH 7, tunggu `STABIL`, lalu ketik `CAL7`.
3. Bilas probe, masukkan ke buffer pH 4, tunggu `STABIL`, lalu ketik `CAL4`.
4. Untuk tiga titik, bilas lagi, masukkan ke buffer pH 10, tunggu `STABIL`, lalu ketik `CAL10`.

Hasilnya tersimpan di EEPROM setelah titik kedua, jadi tidak hilang saat listrik mati. Kalibrasi lama tetap dipakai sampai titik kedua berhasil dicatat.

Program menolak titik kalibrasi jika:

- pembacaan belum stabil atau tegangannya di luar batas,
- tegangannya terlalu dekat dengan titik pH 7,
- pH 4 dan pH 10 berada di arah tegangan yang sama, atau
- suhu yang dimasukkan berbeda lebih dari 2 °C dari saat `CAL7`.

## Rumus

Tiap sisi memakai sensitivitasnya sendiri:

```
S = (V_buffer − V7) / (pH_buffer − 7)
```

Dengan tiga titik, sisi asam memakai buffer 4 dan sisi basa memakai buffer 10. Dengan dua titik, satu sensitivitas dipakai untuk semua pH.

Sensitivitas elektroda sebanding dengan suhu mutlak, sehingga:

```
pH = 7 + (V − V7) / (S × (T + 273,15) / (Tkal + 273,15))
```

`T` adalah suhu cairan dan `Tkal` suhu saat kalibrasi. Rumus ini menganggap titik tetap elektroda berada di pH 7, yang merupakan pendekatan untuk probe umum.

> Kompensasi ini hanya mengoreksi **elektroda**. pH cairan sendiri juga bisa berubah karena suhu, dan perubahan itu tidak dikoreksi.

## Membaca sensitivitas

`INFO` membandingkan sensitivitasmu dengan nilai teoretis (59,16 mV × `MODULE_GAIN` pada 25 °C). Hasil di luar 85–105% diberi peringatan. Nilai `MODULE_GAIN` 3 berasal dari modul yang diuji Silicon Chip, jadi sesuaikan kalau modulmu berbeda. Peringatan ini tidak mengubah hasil pH.

## Menyimpan data

Data keluar tiap detik dalam format CSV:

```
detik,tegangan_V,suhu_C,pH,status
171,2.770,25.0,5.50,STABIL
```

Salin dari Serial Monitor ke file `.csv`, lalu buka di Excel atau Google Sheets. Baris berawalan `#` adalah pesan dan bisa dihapus.

| Status | Arti |
|---|---|
| `TUNGGU` | Pembacaan masih berubah |
| `STABIL` | Tegangan berubah tidak lebih dari 10 mV selama 30 detik |
| `CEK_SENSOR` | Tegangan mendekati 0 V atau 5 V |

## Batasan

- Suhu dimasukkan manual. Untuk pemantauan terus-menerus, perlu sensor suhu tahan air.
- Kalau tegangan 5V Arduino berubah, pembacaan ikut bergeser.
- Median dan moving average tidak memperbaiki probe rusak atau kalibrasi yang salah.
