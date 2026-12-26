<div align="center">

# 🧪 Kalibrasi Sensor pH-4502C

**Kalibrasi sensor pH langsung dari Serial Monitor, tanpa mengubah kode dan tanpa unggah ulang.**

<p>
<img src="docs/ui/label-arduino-uno.png" alt="Arduino Uno" height="30">
<img src="docs/ui/label-ph-4502c.png" alt="pH-4502C" height="30">
<img src="docs/ui/label-titik.png" alt="2 atau 3 titik" height="30">
<img src="docs/ui/label-eeprom.png" alt="EEPROM" height="30">
</p>

<p><img src="docs/langkah-kalibrasi.png" alt="Langkah kalibrasi: buffer pH 7 ketik CAL7, bilas, buffer pH 4 ketik CAL4, bilas, lalu opsional buffer pH 10 ketik CAL10" width="860"></p>

<p>
<a href="#3-rangkaian"><img src="docs/ui/menu-rangkaian.png" alt="Rangkaian" width="180"></a>
<a href="#7-kalibrasi-lewat-serial-monitor"><img src="docs/ui/menu-kalibrasi.png" alt="Kalibrasi" width="180"></a>
<a href="#6-program-arduino"><img src="docs/ui/menu-program.png" alt="Program" width="180"></a>
<br>
<a href="#9-pengujian-dan-evaluasi"><img src="docs/ui/menu-pengujian.png" alt="Pengujian" width="180"></a>
<a href="#masalah-umum"><img src="docs/ui/menu-masalah-umum.png" alt="Masalah umum" width="180"></a>
<a href="#referensi"><img src="docs/ui/menu-referensi.png" alt="Referensi" width="180"></a>
</p>

</div>

## Kenapa perlu dikalibrasi?

Setiap modul dan probe pH menghasilkan tegangan yang sedikit berbeda, dan nilainya berubah seiring umur probe. Tanpa kalibrasi, angka pH di layar bisa terlihat wajar padahal salah.

Program ini mengukur sensormu sendiri di larutan buffer, lalu menyimpan hasilnya di EEPROM:

- 🎯 **Kalibrasi 2 atau 3 titik** dengan perintah `CAL7`, `CAL4`, dan `CAL10`
- 💾 **Tersimpan di EEPROM**, tidak hilang saat listrik mati
- 🛡️ **Menolak kalibrasi yang keliru**, misalnya saat pembacaan belum stabil atau arah tegangan buffer tidak sesuai
- 〰️ **Filter median dan moving average** untuk meredam gangguan
- 🌡️ **Kompensasi suhu** untuk sensitivitas elektroda
- 📈 **Data CSV** yang bisa dibuka di Excel

Tidak perlu library tambahan. Daftar perintah dan rumus lengkap ada di [Panduan Program](docs/panduan-program.md).

## 1. Pendahuluan

pH menunjukkan tingkat keasaman atau kebasaan cairan. Pada suhu ruang, nilai di bawah 7 bersifat asam, sekitar 7 netral, dan di atas 7 basa.

Sistem ini punya dua bagian:

- **Probe elektroda** menghasilkan tegangan sangat kecil yang berubah sesuai pH. Secara teori perubahannya 59,16 mV per satuan pH pada 25 °C [2].
- **Modul pH-4502C** memperkuat dan menggeser tegangan itu supaya bisa dibaca pin analog Arduino. Hambatan dalam probe sangat besar, sekitar 10–1000 MΩ [2], jadi probe tidak bisa disambungkan langsung ke Arduino.

Pada modul yang diuji majalah Silicon Chip, penguatannya 3 kali dan tegangan PO **turun** saat pH naik [3]. Karena itu, buffer pH 4 biasanya menghasilkan tegangan lebih tinggi daripada buffer pH 7.

## 2. Komponen

- Arduino Uno dan kabel USB
- Modul pH-4502C dan probe elektroda pH (konektor BNC)
- Larutan buffer pH 4.00 dan pH 7.00
- Larutan buffer pH 10.00 (opsional, untuk kalibrasi tiga titik atau pengujian)
- Akuades atau air deionisasi
- Gelas bersih, satu untuk tiap larutan
- Kabel jumper dan tisu halus
- Komputer dengan Arduino IDE
- Termometer (opsional, untuk kompensasi suhu)
- Multimeter (opsional, tetapi sangat membantu)

## 3. Rangkaian

![Diagram pengkabelan pH-4502C ke Arduino Uno](docs/pengkabelan.png)

| Modul pH-4502C | Arduino Uno | Fungsi |
|---|---|---|
| VCC (V+) | 5V | Catu daya |
| GND (keduanya) | GND | Ground modul dan ground probe |
| PO | A0 | Tegangan analog yang mewakili pH |
| DO | – | Keluaran batas, tidak dipakai |
| TO | – | Keluaran suhu, tidak dipakai |

**PO** tidak mengirim angka pH, melainkan tegangan. Program harus mengubahnya menjadi pH memakai hasil kalibrasi.

Ikuti tulisan pada modul, karena urutan pin tiap varian bisa berbeda.

## 4. Persiapan

1. **Bilas probe** dengan akuades, lalu tempelkan tisu perlahan untuk menyerap sisa air. Jangan menggosok bola kacanya.
2. **Pastikan modul dan konektor BNC kering.** Lapisan air tipis saja bisa mengganggu sinyal dari probe yang hambatannya sangat besar.
3. **Rendam probe kering** sesuai petunjuk produsennya sebelum dipakai.
4. **Tunggu beberapa menit** setelah alat menyala dan samakan suhu kedua buffer.
5. **Tuang buffer ke gelas bersih.** Jangan mencelupkan probe ke botol aslinya dan jangan mengembalikan buffer bekas ke botol.

Akuades hanya untuk membilas. Jangan menyimpan probe di dalamnya. Prosedur EPA memakai larutan KCl 3M atau buffer untuk penyimpanan [4].

## 5. Kalibrasi hardware (offset)

Modul ini punya dua potensiometer kecil (trimmer). Banyak panduan menyebutnya pengatur offset dan sensitivitas, tetapi sumber yang dibandingkan di sini menunjukkan hal lain:

| Trimmer | Fungsi menurut sumber [3] [5] [6] | Memengaruhi pembacaan pH? |
|---|---|---|
| Umumnya dekat BNC | Offset: menggeser tegangan PO | Ya |
| Umumnya dekat pin | Batas: menentukan kapan DO aktif | Tidak |

Pada varian tersebut **tidak ada trimmer sensitivitas**. Sensitivitas dikoreksi lewat program di langkah 7. Varian lain bisa berbeda, jadi pastikan dulu dengan pengujian berikut.

**Mengenali trimmer offset:** pantau tegangan PO, lalu putar satu trimmer sedikit. Kalau tegangan PO berubah, itu trimmer offset. Kalau tidak, kembalikan ke posisi semula.

**Mengatur offset:**

1. Cabut kabel USB, lalu lepas probe dari modul.
2. Hubungkan pin tengah BNC ke cincin luarnya dengan kawat pendek. Ini meniru probe ideal di pH 7, yang keluarannya 0 mV.
3. Pasang USB dan ukur tegangan **PO–GND** dengan multimeter, atau lihat kolom `tegangan_V` di Serial Monitor.
4. Putar trimmer offset perlahan sampai sekitar **2,5 V**.
5. Cabut USB, lepas kawat, lalu pasang kembali probe.

Beberapa modul tidak bisa mencapai tepat 2,5 V [3]. Itu masih bisa dipakai asalkan tegangan di semua buffer berada di antara 0 dan 5 V, karena selisihnya dikoreksi oleh kalibrasi software.

**Setelah kalibrasi software selesai, jangan putar trimmer offset lagi.** Kalau terputar, ulangi langkah 7.

## 6. Program Arduino

1. Buka [`ph4502c_kalibrasi.ino`](ph4502c_kalibrasi/ph4502c_kalibrasi.ino) di Arduino IDE.
2. Ukur tegangan pin 5V Arduino dengan multimeter, lalu isi `ADC_REF_VOLT`. Tanpa multimeter, biarkan `5.00`.
3. Sesuaikan `BUFFER_PH_4`, `BUFFER_PH_7`, dan `BUFFER_PH_10` dengan label buffermu, misalnya 4,01 atau 6,86.
4. Pilih board **Arduino Uno**, lalu unggah. Tidak perlu memasang library; `EEPROM` sudah bawaan Arduino.

Sebelum dikalibrasi, kolom pH sengaja kosong, karena angka pH tanpa kalibrasi menyesatkan.

### Penjelasan kode

<details>
<summary><b>Lihat fungsi setiap bagian kode</b></summary>

| Bagian | Fungsi |
|---|---|
| `readSensor()` | Mengambil 10 pembacaan selama 20 ms, yaitu satu gelombang listrik PLN 50 Hz, untuk meredam dengung listrik |
| `addToMedian()` | Mengambil nilai tengah dari 5 sampel untuk membuang lonjakan sesaat |
| `addToWindow()` | Moving average 20 nilai terakhir (sekitar 2 detik) |
| `averageVoltage()` | Mengubah rata-rata ADC menjadi tegangan |
| `isStable()` | Memberi tanda `STABIL` jika tegangan berubah tidak lebih dari 10 mV selama 30 detik |
| `calibratePH7()`, `calibrateSecondPoint()` | Memeriksa lalu mencatat titik kalibrasi |
| `saveCalibration()`, `loadCalibration()` | Menyimpan dan membaca kalibrasi di EEPROM, dengan pemeriksaan kerusakan data |
| `voltageToPH()` | Menghitung pH dengan interpolasi linear dan kompensasi suhu |
| `readCommand()` | Membaca perintah dari Serial Monitor |
| `printData()` | Menampilkan data CSV tiap detik |

</details>

Konversi ADC ke tegangan pada Arduino Uno (10 bit):

```
Tegangan = (ADC / 1023) × ADC_REF_VOLT
```

## 7. Kalibrasi lewat Serial Monitor

1. Buka **Serial Monitor** pada **9600 baud** dan pilih akhiran baris **Newline**.
2. Ukur suhu buffer, lalu ketik misalnya `SUHU 27`. Tanpa termometer, lewati langkah ini.
3. Bilas probe, keringkan perlahan, lalu masukkan ke buffer **pH 7**. Tunggu `STABIL`, lalu ketik **`CAL7`**.
4. Bilas dan keringkan lagi, masukkan ke buffer **pH 4**. Tunggu `STABIL`, lalu ketik **`CAL4`**.
5. Untuk tiga titik, ulangi dengan buffer **pH 10**, lalu ketik **`CAL10`**.
6. Ketik **`INFO`** untuk melihat hasilnya.

Contoh tampilan di Serial Monitor:

```
45,2.520,27.0,,STABIL
# pH 7 dicatat: 2.520 V. Bilas probe, lalu lanjutkan dengan CAL4 atau CAL10.
130,3.020,27.0,,STABIL
# Kalibrasi tersimpan di EEPROM.
```

Kalibrasi langsung dipakai dan tersimpan di EEPROM, jadi tidak perlu unggah ulang dan tidak hilang saat listrik mati. Kalau muncul `DITOLAK`, ikuti penjelasan pada pesannya.

Gunakan sumber daya yang sama saat kalibrasi dan pemakaian. Kalau tegangan 5V berubah, hasil ADC ikut bergeser.

### Rumus interpolasi linear

Untuk tegangan terukur V, dengan V7 dan V4 tegangan di buffer pH 7 dan pH 4:

```
pH = 7 + (V − V7) × (4 − 7) / (V4 − V7)
```

**Contoh hitungan:** jika V7 = 2,52 V, V4 = 3,02 V, dan V = 2,77 V:

```
pH = 7 + (2,77 − 2,52) × (−3) / (3,02 − 2,52)
   = 7 + 0,25 × (−6)
   = 5,50
```

<div align="center">
<img src="docs/grafik-kalibrasi.png" alt="Grafik contoh: 2,52 V untuk pH 7, 3,02 V untuk pH 4, dan 2,77 V terbaca pH 5,5" width="640">
</div>

Angka dan grafik di atas hanya contoh. Tiap modul dan probe menghasilkan tegangan berbeda. Rumus dengan kompensasi suhu ada di [Panduan Program](docs/panduan-program.md#rumus).

## 8. Menstabilkan pembacaan

- **Median** membuang lonjakan sesaat, sedangkan **moving average** meredam noise acak. Keduanya membuat respons sedikit lebih lambat.
- **Catu daya stabil:** hindari berbagi 5V dengan motor, pompa, atau relay.
- **Kabel dan ground:** pakai jumper pendek yang kencang, dan sambungkan kedua GND modul.
- **Jauhkan kabel probe** dari adaptor, kabel PLN, motor, dan pompa.
- **Jaga modul tetap kering**, terutama di sekitar konektor BNC.
- **Beri waktu respons.** Elektroda butuh puluhan detik atau lebih untuk stabil. Tunggu tanda `STABIL`.
- **Perhatikan suhu.** Sensitivitas elektroda berubah mengikuti suhu:

| Suhu | Sensitivitas teoretis probe [7] |
|---|---|
| 20 °C | 58,16 mV/pH |
| 25 °C | 59,16 mV/pH |
| 30 °C | 60,15 mV/pH |

Ketik suhu cairan dengan perintah `SUHU` supaya sensitivitasnya dikoreksi. Kalau suhunya sering berubah, tambahkan sensor suhu tahan air di cairan. Pin TO tidak cocok untuk ini, karena yang diukur adalah suhu modul, bukan cairan [3].

**Moving average tidak menjamin akurasi.** Filter hanya membuat angka lebih tenang. Kalau probe rusak atau kalibrasinya salah, hasilnya tetap salah, hanya terlihat stabil.

## 9. Pengujian dan evaluasi

1. Ukur lagi buffer pH 7.00 dan pH 4.00. Bilas probe setiap berganti larutan.
2. Tunggu `STABIL`, lalu catat hasilnya.
3. Hitung selisihnya: `Selisih = pH terbaca − pH buffer`

| Larutan | pH standar | pH terbaca | Selisih |
|---|---|---|---|
| Buffer A | 7.00 | | |
| Buffer B | 4.00 | | |
| Buffer C (opsional) | 10.00 | | |

**Cara menilai**, sebagai patokan praktis untuk proyek hobi:

| Selisih | Artinya |
|---|---|
| Sampai ±0,1 | Baik |
| ±0,1 sampai ±0,2 | Cukup; coba ulangi kalibrasi dengan buffer baru |
| Lebih dari ±0,2 | Belum berhasil; periksa probe, buffer, dan rangkaian |

Buffer yang dipakai saat kalibrasi hanya membuktikan pembacaannya **konsisten**. Untuk menguji **akurasi**, pakai larutan yang tidak ikut dikalibrasi, misalnya buffer pH 10 setelah kalibrasi dua titik. Kalau cairanmu sering di atas pH 7, sertakan `CAL10`.

### Memeriksa kondisi probe

Ketik `INFO` untuk melihat **sensitivitas** hasil kalibrasi dan persentasenya. Untuk modul berpenguatan 3 kali, nilai teoretisnya sekitar 177 mV/pH pada 25 °C (3 × 59,16).

```
Persentase = sensitivitas terukur / 177 × 100%
```

Prosedur EPA mensyaratkan 95–105% untuk pH meter laboratoriumnya [4]. Modul hobi belum tentu mencapainya, tetapi nilai yang jauh lebih rendah bisa menandakan probe kotor, kering, atau aus.

### Masalah umum

| Gejala | Yang perlu diperiksa |
|---|---|
| Tegangan hampir sama di semua buffer | Probe retak atau kering, atau konektor BNC longgar |
| Tidak pernah `STABIL` | Gangguan listrik, modul lembap, atau probe belum siap |
| pH naik padahal cairan makin asam | Buffer tertukar saat `CAL7` dan `CAL4` |
| Status `CEK_SENSOR` | Tegangan mendekati 0 V atau 5 V: periksa offset, kabel, dan probe |
| Hasil bergeser setelah beberapa hari | Kalibrasi ulang; elektroda berubah seiring waktu |

## 10. Kesimpulan

Hasil pengukuran pH yang akurat tidak hanya bergantung pada sensor, tetapi juga pada proses kalibrasi, kualitas probe, kestabilan rangkaian, pengolahan sinyal, dan kondisi pengukuran. Moving average membantu membuat pembacaan tenang, sedangkan kalibrasi dengan buffer yang baik membuatnya mendekati nilai sebenarnya. Ulangi kalibrasi secara berkala dan setiap kali mengganti probe, modul, atau posisi trimmer.

Alat ini untuk belajar dan proyek hobi, bukan untuk keputusan medis, keamanan pangan, atau kelayakan air minum.

## Struktur folder

```
ph4502c_kalibrasi/   Program Arduino
docs/                Diagram dan panduan program
```

## Perbandingan sumber

Untuk sensitivitas PO, Silicon Chip memberi nilai nominal sekitar 0,1775 V/pH [3], sedangkan CimpleO memakai 0,18 V/pH [5]. Namun, probe yang diuji Silicon Chip ternyata jauh lebih rendah daripada nilai nominalnya. Itulah alasan tutorial ini memakai hasil pengukuran langsung, bukan rumus dengan angka tetap.

## Referensi

1. Mohamad Zulfa Zakariya, [Monitoring Kualitas Air](https://github.com/mzfa-zakariya/Monitoring-Kualitas-Air) (proyek sebelumnya)
2. Texas Instruments, [AN-1852: Designing With pH Electrodes](https://ti.com/lit/pdf/SNOA529)
3. Silicon Chip, [pH Meter Module](https://siliconchip.com.au/Issue/2023/September/pH+Meter+Module)
4. US EPA, [SOP EQ-01: Calibration and Maintenance of pH Meters](https://www.epa.gov/system/files/documents/2021-12/eq-01-09.pdf)
5. CimpleO, [PH-4502C with Arduino: Pinout, Calibration, Code](https://cimpleo.com/blog/arduino-ph-meter-using-ph-4502c/)
6. raaflahar, [PH-4502C Sensor DIYMORE: How To Use and Calibrate](https://raaflahar.medium.com/ph-4502c-sensor-diymore-how-to-use-and-calibrate-using-arduino-uno-r3-3afc2b96631)
7. Metrohm, [How temperature influences the pH value](https://www.metrohm.com/en/discover/blog/2023/how-temperature-influences-the-ph-value.html)

<div align="center">

---

**Dibuat oleh Mohamad Zulfa Zakariya**

</div>
