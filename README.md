# WARVA — Warung Java

WARVA adalah game manajemen waktu desktop berlatar warung makan bernuansa Jawa. Pelanggan datang, menunggu meja bersih, duduk, lalu memesan. Klik pesanan yang berstatus **SIAP** untuk mengantarkannya. Pelanggan makan atau minum lalu membayar di meja. Setelah mereka beranjak, pelayan otomatis mengangkat gelas atau piring kotor dan mengelap meja sebelum tamu berikutnya duduk.

Versi ini adalah purwarupa **3D** dengan C++17 dan OpenGL 3.3 langsung, tanpa game engine.

## Yang sudah berjalan

- Adegan 3D satu sudut pandang (kamera perspektif, depth buffer, pencahayaan sederhana, langit senja prosedural).
- Warung, meja, bangku, tanaman, drum, peti, dan lampu jalan sebagai geometri low-poly prosedural.
- **Lahan parkir 3D** di halaman yang sama: tiga jalur parkir bertanda "P", motor, mobil, kerucut, pos jaga, dan papan PARKIR.
- **Tukang parkir** berseragam rompi oranye mengatakan **"Mas, 2 ribu Mas"** dan menerima pembayaran dari pelanggan yang selesai makan.
- Dapur memasak sesuai antrean tiket dan stok. Penjualan masuk saat pelanggan membayar, dengan harga dan durasi saji sesuai menu.
- Target penjualan mengikuti level usaha. Saat warung tutup, tamu yang sudah dilayani menyelesaikan pesanan dan pelayan membereskan meja sebelum layar hasil muncul.
- Cuaca harian berganti antara cerah, panas, dan hujan; efek visual serta laju kedatangan pelanggan ikut berubah.
- Siklus shift bergerak dari pagi ke siang, sore, lalu malam dengan banner transisi seperti **PAGI TELAH TIBA** dan **MALAM TELAH TIBA**.
- Informasi utama ditampilkan di tepi layar. Tombol **DAPUR**, **PARKIR**, dan **SHIFT** membuka detail.
- Menu utama, layar kredit, pengaturan (layar penuh), F11, dan jeda otomatis saat jendela kehilangan fokus.
- Adegan pembuka dengan Pak Darno atau Emak Sri sesuai pilihan karakter. Nama yang dimasukkan saat dialog dipakai pada profil di pojok kanan atas.
- Profil disimpan lokal. Pesanan yang sudah dibayar memberi 20 EXP, shift yang berhasil memberi bonus 50 EXP, dan setiap 100 EXP menaikkan level.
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
