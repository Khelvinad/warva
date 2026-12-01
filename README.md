# WARVA — Warung Java

WARVA adalah game manajemen waktu desktop berlatar warung makan bernuansa Jawa. Pemain menjadi satu pelayan: pelanggan datang, duduk, memesan, lalu menunggu. Saat pesanan siap (bubble **PESANAN!**), klik pelanggan tersebut dan pelayan akan berjalan sendiri untuk mengantar pesanan. Setelah selesai makan, pelanggan mampir ke lahan parkir dan tukang parkirnya berkata **"Mas 2 ribu Mas"** sebelum pelanggan pulang.

Versi ini adalah purwarupa **3D** dengan C++17 dan OpenGL 3.3 langsung, tanpa game engine.

## Yang sudah berjalan

- Adegan 3D satu sudut pandang (kamera perspektif, depth buffer, pencahayaan sederhana, langit senja prosedural).
- Warung, meja, bangku, tanaman, drum, peti, dan lampu jalan sebagai geometri low-poly prosedural.
- **Lahan parkir 3D** di halaman yang sama: tiga jalur parkir bertanda "P", motor, mobil, kerucut, pos jaga, dan papan PARKIR.
- **Tukang parkir** berseragam rompi oranye; setiap pelanggan yang selesai dari warung berjalan keposnya dan ia berkata "Mas 2 ribu Mas" lewat bubble dialog.
- Satu shift 90 detik dengan target 100 koin.
- Alur pelanggan: datang → duduk → memasak (3 detik) → pesanan siap → diklik pemain → pelayan berjalan → pesanan diantar (+20 koin) → makan → pulang.
- Kesabaran pelanggan 16 detik; pelanggan yang pergi mengurangi 1 reputasi (maksimum 3).
- Menang saat target koin tercapai; kalah saat waktu habis di bawah target atau reputasi habis.
- HUD: koin/target, waktu, reputasi, jumlah dilayani/hilang, toast, dan layar hasil.
- Menu utama, layar kredit, pengaturan (layar penuh), F11, dan jeda otomatis saat jendela kehilangan fokus.
- Adegan pembuka dengan Pak Darno atau Emak Sri sesuai pilihan karakter. Nama yang dimasukkan saat dialog dipakai pada profil di pojok kanan atas.
- Profil disimpan lokal. Pesanan yang diantar memberi 20 EXP, shift yang berhasil memberi bonus 50 EXP, dan setiap 100 EXP menaikkan level.
- Resolusi virtual 1280×720 dengan pixelation 2× agar tampilan tetap bergaya pixel art.

## Kontrol

| Tombol | Fungsi |
| --- | --- |
| Klik kiri | Layani pelanggan yang pesanannya siap |
| `Esc` | Kembali ke menu (dari permainan) / keluar dari menu |
| `F11` | Aktifkan/nonaktifkan layar penuh |
| `R` | Ulangi shift setelah shift selesai |
| `Enter` | Mulai dari menu utama, lanjutkan percakapan, atau konfirmasi nama |

## Menjalankan

```powershell
cmake -S . -B build
cmake --build build
.\build\warva.exe
```

Panduan lengkap (termasuk Linux dan pengujian) ada di `BUILDING.md`.

## Berkas perencanaan

| Berkas | Kegunaan |
| --- | --- |
| `01-Game-Design-Document.md` | Identitas game, pengalaman pemain, aturan, dan cakupan. |
| `02-Technical-Documentation.md` | Arsitektur, grafika, alur data, dan pengujian. |
| `03-Tech-Stack.md` | Pilihan teknologi dan alasan. |
| `04-Sprint-Board.csv` | Backlog yang dapat diimpor ke aplikasi board. |
| `05-Panduan-Sprint-Board.md` | Aturan penggunaan board dan pembagian sprint. |
| `06-Character-Art-Direction.md` | Panduan gaya karakter. |
| `BUILDING.md` | Cara build, kontrol, dan tata letak sumber. |

## Keputusan kerja

- Target: Windows PC, mouse, offline, satu pemain.
- Grafika: C++17 + OpenGL 3.3; kamera perspektif dan geometri 3D asli, bukan sprite isometrik.
- Tanpa game engine; GLFW, GLM, GLAD, `stb_image`, dan `stb_truetype` dipakai langsung.
- Fokus purwarupa: satu interaksi inti yang jelas (klik pelanggan saat pesanan siap), bukan banyak stasiun; lahan parkir dan tukang parkir tetap berada di page world yang sama, bukan page terpisah.
- Aset gambar, animasi menu, dan font ditanam ke executable oleh CMake; runtime tidak membutuhkan folder aset atau jaringan.
