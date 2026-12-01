# Game Design Document — WARVA

**Versi:** 0.3 (purwarupa 3D) · **Genre:** simulasi manajemen waktu · **Platform:** Windows PC offline · **Pemain:** satu orang

## 1. Konsep dan daya tarik

WARVA (Warung Java) menempatkan pemain sebagai satu pelayan warung yang menangani pelanggan dari kedatangan sampai pulang. Suasana warung Jawa dibangun lewat bentuk bangunan, papan menu, perabot, warna lampu, dan detail lingkungan. Adegan dirender sebagai **3D asli** dengan kamera perspektif dari sudut tinggi, sehingga meja, pelanggan, dan bangunan memiliki kedalaman nyata.

**Janji pengalaman:** satu shift singkat yang langsung bisa dimainkan. Pemain hanya perlu memperhatikan siapa yang pesanannya sudah siap dan mengkliknya sebelum kesabarannya habis.

## 2. Layar dan alur sesi

- Satu adegan 3D menampilkan seluruh warung dan area depannya dalam resolusi virtual 1280 × 720.
- Menu utama menyediakan Mulai, Setting (layar penuh), Kredit, dan Keluar. `Enter` memulai, `Esc` kembali/keluar, `F11` mengatur layar penuh.
- Satu shift berlangsung **90 detik** dengan target **100 koin**. Setiap pesanan yang berhasil diantar bernilai **20 koin**.
- Pemain menang saat koin mencapai target. Pemain kalah saat waktu habis di bawah target atau reputasi mencapai nol.
- Layar hasil menampilkan koin, pelanggan dilayani, pelanggan hilang, dan reputasi akhir. `R` mengulang shift; `Esc` kembali ke menu.

## 3. Putaran permainan utama

1. Pelanggan masuk dari jalan, berjalan ke meja kosong, lalu duduk.
2. Pelanggan "memasak" pesanannya selama **3 detik**. Selama menunggu, indikator kesabaran mengecil.
3. Saat pesanan siap, muncul bubble **PESANAN!** di atas pelanggan.
4. Pemain **mengklik pelanggan** tersebut. Pelayan otomatis berjalan ke meja dan mengantar pesanan.
5. Pesanan diantar: **+20 koin**, pelanggan makan sekitar **2,6 detik**, lalu berjalan pulang dan mejanya kembali kosong.
6. Jika kesabaran habis sebelum pesanan diantar, pelanggan pergi dan reputasi berkurang 1.

Tidak ada langkah parkir, kasir, stasiun masak, atau membersihkan meja. Semua aksi dilakukan dengan satu klik pada pelanggan yang tepat; bubble dan bar kesabaran memberi tahu kapan waktunya.

## 4. Aturan purwarupa

| Sistem | Nilai saat ini |
| --- | --- |
| Durasi shift | 90 detik |
| Target koin | 100 koin |
| Nilai pesanan | 20 koin |
| Meja | 3 meja, masing-masing satu pelanggan |
| Waktu masak | 3 detik setelah pelanggan duduk |
| Waktu makan | 2,6 detik setelah pesanan diantar |
| Kesabaran | 16 detik sejak pelanggan duduk |
| Kedatangan | 5–8 detik, hanya jika ada meja kosong |
| Reputasi | Mulai 3; pelanggan yang pergi mengurangi 1; habis berarti kalah |
| Kecepatan | Pelayan 3,7; pelanggan 2,5 (satuan tile/detik) |

Angka-angka ini adalah nilai awal prototipe dan disimpan di `src/World.cpp` agar mudah disetel setelah uji main. Tidak ada pembelian upgrade, multiplayer, atau level tambahan.

## 5. Prioritas tugas dan tantangan

Tantangan utama bukan mengelola banyak stasiun, melainkan **memantau tiga meja sekaligus** dan memilih pelanggan mana yang paling mendesak. Bubble pesanan dan bar kesabaran menjadi sinyal utama; pelayan hanya bisa mengantar satu pesanan dalam satu waktu, sehingga klik pada saat pelayan masih berjalan akan menampilkan pesan "PELAYAN MASIH JALAN".

**Pengembangan lanjutan (belum termasuk purwarupa):** meja kotor yang perlu dibersihkan, rush hour yang mempercepat kedatangan pada menit terakhir, parkir kendaraan, dan kasir. Fitur-fitur ini hanya ditambahkan jika alur inti sudah stabil dan waktu pengembangan mencukupi.

## 6. Arah visual dan audio

- Adegan memakai geometri 3D low-poly prosedural dengan pencahayaan sederhana dan bayangan di bawah objek. Palet senja hangat (cokelat kayu, oranye lampu, hijau dedaunan) dengan langit bergradasi ungu–oranye.
- Karakter staf dan pelanggan saat ini berupa model low-poly berwarna palette; nama, pakaian, dan detail wajah belum final. Rencana jangka panjang tetap memakai dua gaya: potret pixel art detail untuk dialog/preview dan model/sprite sederhana untuk permainan aktif. Yang diambil hanya bahasa visualnya; desain tokoh WARVA dibuat orisinal.
- Kamera tetap pada satu sudut pandang selama shift sehingga pemain tidak perlu mengatur kamera. Objek penting (bubble pesanan, bar kesabaran, label PELAYAN) digambar sebagai overlay agar tetap terbaca dari sudut 3D.
- UI memakai Gohu Pixel dan pass pixelation 2× agar nuansa pixel art tetap terjaga meski dunia 3D.
- Uap makanan, koin melayang, lampu kendaraan, dan audio baru ditambahkan setelah mekanik inti selesai.

## 7. Cakupan rilis

**Sudah ada di purwarupa:** menu utama, satu shift 90 detik, tiga meja, alur pelanggan lengkap (datang–duduk–masak–pesanan siap–diantar–makan–pulang), koin, reputasi, kesabaran, layar hasil, HUD, kontrol klik, F11, dan adegan 3D lengkap dengan pixelation.

**Tambahan berurutan:** meja kotor → rush hour → parkir dan kasir → potret karakter detail → partikel/audio.

## 8. Kriteria pengalaman

Pemain baru harus memahami tindakan pertama hanya dari bubble **PESANAN!** dan petunjuk singkat "KLIK PELANGGAN SAAT PESANAN SIAP". Satu sesi dapat diselesaikan dari menu sampai layar hasil tanpa penjelasan lisan. Setiap kehilangan reputasi harus punya sebab yang terlihat (pelanggan berjalan pergi dengan bar kesabaran habis), dan objek 3D tidak boleh saling menutupi secara keliru berkat depth buffer.
