# ExterCore v3.0

Mod menu untuk GTA V (single player). Dibangun di atas basis MinHook + native invoker.

## Build (satu klik)
1. Pasang Visual Studio dengan workload **Desktop development with C++**.
2. Jalankan **`Build.bat`**. Skrip ini menghapus cache lama, lalu membuild `ExterCore.dll` dan `Loader.exe` (Release x64).
3. Hasil ada di `Build\Release\`.

## Pemakaian
1. Buka GTA V sampai masuk game (story mode disarankan).
2. Jalankan `Build\Release\Loader.exe` (otomatis meminta Administrator). Loader menunggu game siap, memeriksa DLL, lalu memuatnya.
3. Buka menu dengan **`*` (Numpad)**. Semua tombol bisa diganti di *Settings > Hotkey*.

| Tombol | Fungsi |
|---|---|
| Numpad 8 / 2  atau  Panah atas / bawah | Naik / turun |
| Numpad 4 / 6  atau  Panah kiri / kanan | Kurangi / tambah nilai |
| Numpad 5  atau  Enter | Pilih |
| Numpad 0  atau  Backspace | Kembali |
| `*` | Buka / tutup menu (bisa diganti) |
| `Delete` | Unload menu (bisa diganti) |

Opsi Loader: `Loader.exe --delay 15` (tambah waktu tunggu), `Loader.exe --eject` (lepas DLL dari game).

## Discord Rich Presence (opsional)
Loader bisa menampilkan status "ExterCore - GTA V" di profil Discord kamu selama game berjalan.
1. Buka https://discord.com/developers/applications, buat Application baru (namanya akan tampil sebagai "Playing ...").
2. Salin **Application ID** ke `ExterCoreLoader.ini` pada baris `ClientId=` (file dibuat otomatis di folder Loader.exe; sudah terisi ID bawaan Exter).
3. (Opsional) Di *Rich Presence > Art Assets* unggah gambar dengan nama `exter_logo` agar muncul sebagai ikon.
4. Buka aplikasi Discord desktop, lalu jalankan Loader. Biarkan jendela Loader terbuka selama bermain; presence hilang otomatis saat game ditutup.
Matikan dengan `Enabled=0` di ini atau jalankan `Loader.exe --no-discord`. Teks bisa diubah lewat `Details=` dan `State=`.

## File yang dibuat otomatis (di folder DLL)
| File | Isi |
|---|---|
| `ExterCore.ini` | Pengaturan: tema, hotkey, kecepatan animasi, toggle Self/Vehicle/Extras. Disimpan otomatis saat unload; juga lewat *Settings > Simpan Pengaturan*. |
| `ExterCore.log` | Log kerja menu, termasuk versi menu dan versi GTA V. |
| `ExterCore_crash.log` / `.dmp` | Hanya dibuat bila terjadi crash yang berasal dari ExterCore.dll (alamat, register, minidump). |

Hapus `ExterCore.ini` untuk mengembalikan semua pengaturan ke awal, atau pakai *Settings > Reset ke Awal*.

## Fitur utama
Player (Local, Self, Extras, Skin Changer) | Weapons (Give All, Custom Damage, Tint & Attachment) | Vehicle (Spawn katalog, opsi, Extras) | World & Teleport (lokasi populer, 5 slot, waktu & slow motion, cuaca) | Story Mode | Online | Protections | Settings (tema, hotkey, overlay, profil).

## Settings menu
Tema warna (default Exter Hijau, 9+ preset, Rainbow), kecepatan animasi, notifikasi toggle, hotkey, simpan / muat / reset pengaturan.

## Jika game di-update
Menu memeriksa pola memori penting saat dimuat. Bila tidak ketemu, muncul pesan "versi GTA V belum didukung" dan menu dibatalkan agar game tidak crash. Pola perlu diperbarui untuk versi game baru.

## Peringatan
Gunakan di story mode atau sesi pribadi. Memakai mod menu di GTA Online melanggar aturan Rockstar dan dapat menyebabkan akun dibanned. Fitur Online/troll yang memengaruhi pemain lain sepenuhnya risiko pengguna.

## Struktur
- `src/core`     : entry point, log, config, crash handler, memory
- `src/hooking`  : hook dan input
- `src/game`     : native, tipe, dan enum game
- `src/ui`       : tampilan, animasi, dan navigasi menu
- `src/features` : fitur lokal, Story Mode, Extras
- `src/online`   : modul Online
- `Loader`       : Loader.exe
- `vendor`       : library pihak ketiga (MinHook)

## Lisensi
GPL v3, lihat `LICENSE`. Dimodifikasi dari proyek asli MH-Base-v1.

## Logo
`Resources/exter_logo.png` adalah logo resmi (dipakai sebagai ikon Loader.exe; di dalam game digambar langsung di banner menu).

## Skrip Lua (seperti YimMenu)
Taruh file `.lua` di folder `scripts` (di samping `ExterCore.dll`). Di game, **Menu Utama > Lua Scripts** (paling bawah) otomatis berisi satu submenu per skrip. Tersedia "Muat Ulang Semua Skrip" tanpa restart game. `Build.bat` mengunduh Lua 5.4.7 otomatis sekali (butuh internet); tanpa Lua, DLL tetap jalan tanpa fitur skrip. Daftar API dan contoh: `scripts\README_SCRIPTS.txt`, `scripts\ultimate_tool.lua`.
Skrip berjalan di sandbox (tanpa akses file/OS, ada batas instruksi dan memori), dan API hanya untuk diri sendiri, kendaraan, dan dunia lokal.

## Pembaruan v3
- **Cari Fitur** dan **Favorit** (Menu Utama, di atas Lua Scripts): cari dengan kata kunci (mis. "neon", "teleport"), lalu tandai fitur favorit lewat Favorit > Kelola Favorit. Favorit tersimpan di config.
- **Drift & Neon** (Vehicle), **Animasi & Gaya Jalan** (Player), **Kamera & Cuaca Lanjutan** (World: Freecam, kepadatan lalu lintas/pejalan, hujan, angin).
- **HUD & Crosshair** (Settings): arah mata angin, jam game, jarak waypoint, crosshair kustom.
- **Tema**: 5 preset baru (Cyberpunk, Sunset, Ice, Lime Neon, Monokrom) dan **Editor Warna** (RGB + transparansi panel).
- **Lua**: pengaturan toggle/angka skrip tersimpan otomatis, `game.spawn_vehicle`, pesan error dengan nomor baris.
- **Loader**: menampilkan versi GTA V dan memperingatkan bila berbeda dari versi yang diuji (1.0.3889.0).
