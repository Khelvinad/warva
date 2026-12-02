# WARVA | Warung Java

WARVA adalah game manajemen warung Jawa untuk satu pemain. Pilih Bapak atau Emak, kenalan lewat dialog pembuka, lalu kelola pesanan, stok, pegawai, dan parkir dari pagi sampai tutup. Dunia 3D ditampilkan dengan gaya pixel art.

## Main di Windows

Buka `WARVA.exe` dari paket `WARVA-Windows-x64`. Game memerlukan Windows x64 dan driver grafis dengan OpenGL 3.3. Font, potret, model yang digunakan game, dan animasi menu sudah tertanam di executable. Suara hujan, kendaraan, dapur, dan pelayanan dibuat oleh game. Atur volumenya melalui **Setting**.

## Alur satu shift

1. Pilih **New Game**. Pilih karakter, ikuti perkenalan, dan masukkan nama profil. **Continue** membuka persiapan dari simpanan bisnis.
2. Atur posisi meja dan tarif parkir, beli bahan melalui **Supplier**, lalu rekrut pegawai atau tingkatkan fasilitas jika saldo cukup. Pilih **Buka Warung**. Pada hari pertama, satu pelanggan latihan memandu pemain dari kasir sampai meja bersih. Tekan **F1** untuk melewati.
3. Pelanggan datang berjalan kaki atau membawa kendaraan, lalu berbaris di kasir. Jika terlalu lama menunggu, pelanggan pergi dan antrean maju. Dekati kasir dan tekan **E**. Pesanan bisa diterima jika bahan cukup dan ada meja bersih.
4. Pilih tiket di kompor. Setelah matang, ambil pesanan dari meja saji, pilih slot bawaan **1–4**, lalu antar ke meja tujuan dengan **E**.
5. Pelanggan membayar setelah selesai makan atau minum. Bersihkan gelas dan piring dengan **E** atau biarkan pelayan yang aktif mengerjakannya. Pengunjung yang membawa kendaraan kembali ke parkiran sebelum pergi.
6. Shift normal berjalan dari pukul **08.00–21.00** selama tiga menit permainan. Pada pukul **21.00**, pilih tutup atau lanjut satu menit hingga tengah malam. Selesaikan pesanan yang tersisa, lalu lihat laporan dan tekan **R** untuk persiapan besok.

## Sistem

Angka berakhiran **K** ditampilkan dalam ribuan rupiah.

| Sistem | Cara kerja |
| --- | --- |
| Menu dan bahan | Nasi goreng, mie goreng, sate ayam, dan kopi tersedia sejak awal. Kopi gula Jawa terbuka saat usaha mencapai level 2. Bahan dicadangkan ketika tiket diterima dan dipakai saat mulai memasak. |
| Rombongan | Mulai hari kedua, satu rombongan berisi 2–3 orang bisa datang saat Jam Ramai jika bahan dan meja tersedia. Mereka duduk semeja dan memesan menu yang sama. Satu tiket mencakup seluruh porsi dan dibayar dalam satu tagihan. |
| Ekonomi | Saldo awal bisnis baru 150 K. Pemasukan berasal dari penjualan, tip, dan parkir. Target penjualan awal 60 K dan naik bersama level usaha. Laporan akhir menampilkan saldo buka dan tutup, biaya bahan, gaji, laba, serta alasan pelanggan pergi. |
| Parkir | Motor dan mobil memakai jenis petak yang sesuai. Petak mobil terbuka setelah perluasan. Tarif awal Rp2.000 untuk motor dan Rp4.000 untuk mobil. Pemain dapat mengatur tarif dan kebijakan titip kendaraan ketika parkiran penuh. |
| Pegawai dan fasilitas | Kasir menerima pesanan, koki memasak, dan pelayan mengantar serta membersihkan. Gaji dibayar saat shift dimulai. Saldo juga dapat digunakan untuk pelatihan, kompor tambahan, dan perluasan. |
| Progres | Profil mendapat EXP dari pesanan selesai dan bonus saat target tercapai. Level profil ditampilkan di HUD. Level usaha mengikuti jumlah layanan dan menentukan target penjualan serta beberapa pembukaan fasilitas. |
| Simpanan | Di Windows, progres bisnis, profil, dan volume disimpan di `%LOCALAPPDATA%\WARVA`. Mode **Continue** melanjutkan melalui persiapan hari yang tersimpan. |

## Event dan cuaca

| Event | Dampak |
| --- | --- |
| Hujan | Kedatangan lebih jarang dan pelanggan lebih sering memilih kopi. |
| Warung Viral | Laju kedatangan naik 50% selama event. |
| Pelanggan Royal | Tagihan yang dibayar saat event mendapat tambahan tip 2 K. |
| Jam Ramai | Laju kedatangan naik 35%. Rombongan juga bisa datang mulai hari kedua. |
| Gas Lemah | Kecepatan masak turun 25% selama event. |
| Mati Lampu | Muncul menjelang malam pada hari 2, 5, 8, dan seterusnya. Lampu padam sekitar 14 detik dan kecepatan masak turun 40%. Pesanan yang sedang dimasak berlanjut setelah listrik kembali. |
| Gangguan Gaib | Saat lembur, pocong dan kuntilanak bisa datang dan membuat pelanggan biasa kabur. Dukun yang bertugas bisa mengusir mereka. |

## Karakter

- **Bapak dan Emak** adalah dua pilihan karakter pemain. Keduanya punya model 3D dan potret dialog pembuka. Nama yang dimasukkan saat perkenalan dipakai sebagai nama profil.
- **Pelanggan** mencakup Anak Skena, Anak Motor, Ibu Daster, Ibu Hijab, Anak Muda, Mahasiswa, Bapak Tetangga, Ojol, dan Pekerja Kantoran. Mereka punya preferensi menu, kesabaran, dan peluang memberi tip yang berbeda.
- **Tukang parkir** mengurus parkir serta kendaraan titipan. **Kasir**, **koki**, dan **pelayan** dapat direkrut saat persiapan.
- **Pocong dan Kuntilanak** adalah tamu lembur. **Dukun** bisa direkrut sebelum shift untuk menghadapi tamu gaib dan bisa cedera saat bertugas.

## Kontrol

| Tombol | Fungsi |
| --- | --- |
| WASD atau tombol arah | Bergerak |
| Shift | Berlari |
| E | Berinteraksi dengan kasir, kompor, meja saji, atau meja pelanggan |
| Q | Tutup dialog layanan atau kembalikan pesanan ke meja saji |
| 1–4 | Pilih slot bawaan |
| Tab | Ganti fokus kamera antara warung dan parkir |
| Enter | Konfirmasi pada menu atau perkenalan |
| Esc | Tutup dialog atau jeda |
| F1 | Lewati tutorial hari pertama |
| F11 | Aktifkan atau keluar dari mode layar penuh |
| R | Mulai persiapan hari berikutnya dari laporan |

## Build dari sumber

WARVA memakai C++17, CMake, GLFW, GLM, dan OpenGL 3.3. Di Windows, pasang toolchain MSVC dengan komponen **Desktop development with C++** serta CMake. Jika GLFW dan GLM belum tersedia, CMake mengambil versi yang ditetapkan di proyek saat konfigurasi pertama.

Jalankan dari terminal x64 Visual Studio dengan generator Visual Studio bawaan.

```powershell
cmake -S . -B build -A x64 -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\warva.exe
```

CMake menyematkan GIF menu, font Galmuri11 Bold, dan atlas potret. Direktori `tools/` berisi generator untuk membangun kembali mesh, atlas, dan header karakter dari sumber prosedural. Jalankan generator dengan Python dan Pillow dari root repo. Pemberitahuan dependensi ada di [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
