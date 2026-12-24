# Perbaikan ExterCore (ringkasan)
Tidak ada fitur yang dihapus; yang salah diperbaiki, yang kurang ditambah.

## Struktur / build
- stdafx.h: tambah include yang kurang (intrin, shlwapi, atomic, cstdint, dll) + lib shlwapi/shell32; hapus include ganda.
- Memory.h tidak lagi bergantung ke Hooking.h (urutan include sebelumnya melingkar) -> `Memory::get_world_ptr()`.
- Features.h/.cpp ada di folder tapi tidak terdaftar di project -> ditambahkan ke .vcxproj/.filters dan dipanggil dari loop utama.
- `extern Hooking hooks;` tidak pernah didefinisikan -> didefinisikan di Hooking.cpp.
- GUI.h: `extern enum SubMenus;` (invalid) dihapus; typedef struct anonim dirapikan; enum ditambah MiscTrollMenu, OnlineSelf/Vehicle/WeaponMenu.
- subs.h: enum SubMenus ganda yang bentrok -> kini hanya meneruskan ke GUI.h.
- Konflik nama: fungsi `GodMode()` vs flag `GodMode` (fungsi -> `ApplyGodMode`); `NeverWanted` terdefinisi dua kali; variabel StoryMode (explosiveAmmo/fireAmmo/noRagdoll) bentrok dgn fungsi global (diberi prefix sm).
- Online.cpp memakai `SDK::Vector3`, `ENTITY_HANDLE`, `WorldProbe::Cast`, `TROLL_CONTROLS`, `savedPos`, `HUD::GET_WAYPOINT_COORDS`, dll yang tidak ada -> diganti native/tipe proyek ini.
- Native salah namespace / tidak ada: ATTACH_ENTITY_TO_ENTITY, IS_PED_ARMED, GET_CURRENT_PED_WEAPON, SET_PLAYER_STAMINA, SET_WEAPON_DAMAGE_TYPE, RESET_PED_STRAFE_CLOTHES.
- Jumlah argumen salah: ADD_EXPLOSION (9->8), GET_CLOSEST_PED (9->10), SET_ENTITY_HEALTH.
- Prototype fungsi dipindah ke Online.h (sebelumnya forward-declare di tengah .cpp); `Levels` dideklarasikan sebelum dipakai.

## Bug logika
- IsKeyPressed macro tanpa kurung (presedensi salah); duplikat di keyboard.cpp dihapus.
- Numpad kiri/kanan tertukar; Menu::Int arah kiri/kanan terbalik.
- keyboard.cpp: switch suara tanpa break.
- Log: format-string (`printf(buf)`), console tidak tampil bila file log mati.
- dllmain: loop 100% CPU, thread tidak return, DELETE memakai bit LSB.
- Hooking: scanner pattern crash saat tidak ketemu, loop event tanpa batas, null-deref di setPat, handler event membaca args tanpa cek jumlah/rentang, shift `1<<sender` tidak dicek, log "CEO Kick" salah untuk Ban, Cleanup/defuseEvent tanpa batas array, patch memori tanpa VirtualProtect.
- Online loop memanggil fungsi "else" tiap frame (noClip teleport ke tanah tiap frame, SET_PLAYER_INVINCIBLE(false) menimpa godmode lain, melee godmode tidak pernah dilepas).
- Set_RP: kondisi `<0 && >8000` mustahil + indeks 8000 di luar array.
- noRecoil lama menyetel defense modifier 0.5 permanen.
- Functions: get_distance (z tidak dikuadratkan), warna title (rect_col[2] ditulis dua kali), update_status_text tidak pernah tampil, Add_Strings buffer 69 byte overflow, `for each`, default argument di definisi.
- Menu: Clone Player (operator koma), Teleport in Vehicle (index pemain dipakai sebagai ped, seat salah), custom coords {1,1,1} salah (Vector3 ada padding), "Misc Troll" menu menunjuk dirinya sendiri dan tidak ada di enum, `#pragma once` di .cpp, `fstream` sia-sia.
- Daftar senjata: duplikat/placeholder diganti hash benar + dedupe.

## Menu baru (fitur lama yang tadinya tak terjangkau)
Online Self / Vehicle / Weapon, Misc Troll di menu utama, Rainbow Menu di Settings.

Catatan: belum dikompilasi (tidak ada MSVC di sini). Build dengan Visual Studio dan kirim error bila ada.

## Fitur tambahan (modul Extras: src/features/Extras.cpp/.h)
- Self: Health Regen, Bullet/Fire/Explosion/Melee Proof, Police/Everyone Ignore, Fast Swim/Walk, Semi Transparent, Melee Damage x10, Wanted Level, Clear Wanted, Clear Tasks.
- Vehicle: Engine Power Boost, Auto Repair, Rainbow Color, Strong Vehicle, Seat Belt, Speed Boost (Shift), Max Upgrade, Random Color, License Plate, Spawn By Name, Start Engine.
- World: Set Hour, Freeze Time, No Traffic, No Peds, 9 jenis cuaca, Clear Area.
- Misc: Show Coordinates, Hide HUD, Hide Radar, Copy Coords To Log.

## Upgrade GUI (animasi premium)
- Animasi masuk per baris (stagger fade + slide) saat buka menu / pindah submenu.
- Highlight berdenyut dengan kilau atas + aksen kiri bercahaya; teks opsi terpilih bergeser halus.
- Garis aksen di bawah judul berdenyut dengan kilau yang bergerak; garis aksen footer.
- Thumb scrollbar bergerak halus (eksponensial).
- Semua mengikuti warna titleRect (ikut Rainbow Menu). Kode lama tidak dihapus.

## Loader.exe (tanpa injector luar)
- Folder `Loader/`: `Loader.cpp` + `build_loader.bat`. Meminta Administrator, menunggu GTA5.exe, lalu memuat ExterCore.dll sendiri.
- `ExterCore.sln` kini berisi 2 project (ExterCore.dll + Loader.exe). Build Release|x64 -> keduanya keluar di `Build\Release\`.

## Build.bat
- Satu klik: hapus cache (.vs, Build, ipch, obj/pdb, dll) lalu build ExterCore.dll dan Loader.exe langsung dari .vcxproj (tanpa .sln), selalu Release x64. Output: `Build\Release\`.

## v2.0 - Profesional
- Config: `ExterCore.ini` (simpan/muat/reset), validasi nilai; menyimpan tema, hotkey, animasi, toggle aman (Self/Vehicle/Extras).
- Hotkey bisa diganti dari menu (Settings > Hotkey): tombol buka menu dan tombol unload.
- Tema warna (9 preset), kecepatan animasi, notifikasi toggle (bisa dimatikan).
- Crash handler (vectored, hanya untuk crash dari ExterCore.dll): `ExterCore_crash.log` + `.dmp`. Log mencatat versi menu & versi GTA V.
- Pengecekan pola memori: pesan jelas "versi GTA V belum didukung" lalu batal dimuat.
- Loader v2: menunggu jendela game, cek DLL 64-bit, retry 3x, warna status, `--delay`, `--eject`.
- README lengkap, versi di menu (Settings).

## Loader UI (by Exter Interactive)
- Banner ASCII bergradasi, branding "Exter Interactive", status berformat (OK/WAIT/LOADED), spinner animasi, progress bar saat menunggu game, kotak hasil sukses/gagal. Ukuran jendela diatur otomatis. Logika loader tidak berubah.

## Banner & menu utama dikelompokkan
- Banner "EXTER / I N T E R A C T I V E" digambar langsung (tanpa tergantung texture): latar gelap, glow, strip aksen, kilau bergerak, ikut warna tema.
- Menu utama dari 17 entri jadi 8 kategori: Player, Weapons, Vehicle, World & Teleport, Story Mode, Online, Protections, Settings. Isi lama tetap ada di dalam kategori.

## Update: senjata, kontrol, tema Exter
- Give All Weapons diperbaiki: pemberian langsung (GIVE_WEAPON_TO_PED) berbasis nama senjata, melewati senjata yang tidak valid; jumlah senjata ditampilkan.
- Custom Damage: toggle + pengali x1/2/5/10/25/50/100/500 (kiri/kanan atau pilih) untuk damage senjata & melee; otomatis kembali normal saat dimatikan. Disimpan di config.
- Kontrol: Numpad ATAU panah (Enter = pilih, Backspace = kembali). Tahan tombol: jeda awal 360 ms lalu ulang 130 ms (lebih berat/terkontrol). Navigasi dinonaktifkan saat menangkap hotkey baru.
- Tema default Exter Hijau (21,174,112), panel lebih gelap, pemisah baris, subtitle bar bergaya, footer "EXTER INTERACTIVE".
- Logo Exter: digambar di banner menu dan jadi ikon + info versi Loader.exe (Loader.rc). File logo: Resources/exter_logo.png.

## Console (DLL) bergaya Exter
- Banner "PRO MOD" lama diganti banner EXTER hijau + "by Exter Interactive". Log berformat `WAKTU │ LEVEL │ pesan` dengan warna (INFO/OK/ERR), pembungkus "[ ... ]" dan "<!>" dirapikan. Ukuran jendela diatur, judul memuat versi. File log tetap teks biasa.
- Logo di banner menu dalam game dimatikan (tulisan EXTER / INTERACTIVE kembali di tengah). Ikon Loader.exe tetap memakai logo.

## Fitur baru v2 (features/More.cpp) + pembersihan duplikat
Baru: Spawn Vehicle (9 kategori, ~130 kendaraan, opsi masuk/max upgrade), Tint & Attachment senjata, Teleport Lokasi Populer (16) + 5 Slot Posisi (tersimpan di config), Skin Changer (20), Slow Motion, Jam Berjalan Cepat, Kecepatan NoClip, Overlay (FPS, km/h, koordinat), Profil Pengaturan (3 slot).
Duplikat dihapus dari menu (kode tetap ada): Player Invincible (sama dengan Godmode), Heal/Armor di Online Self (sama dengan Fix player), Teleport To Waypoint & Save/Load Position di Online Self, menu Online Weapon digabung ke Weapons, Rainbow Menu ganda di Settings, toggle Show Coordinates ganda di Extras: Misc.
Perbaikan: Pull From Sky sebelumnya malah menaikkan pemain +50, sekarang menurunkan ke tanah.

## Discord Rich Presence (Loader)
- Presence lewat IPC Discord langsung (tanpa library). Pengaturan di ExterCoreLoader.ini (ClientId, Details, State, LargeImage). Loader tetap terbuka selama game berjalan; --no-discord untuk mematikan.

## Porting dari skrip Lua "Ultimate Tool"
Ditambahkan (hanya yang belum ada di menu): Auto Armor (Self Extras), Teleport ke Objective dan Auto TP ke Waypoint (menu Teleport), Isi Amunisi Penuh (menu Weapons), lokasi Diamond Casino dan Ammu-Nation. Fitur lain di skrip (God Mode, Super Jump, No Clip, Never Wanted, Invisible, dll.) sudah ada sehingga tidak diduplikasi.
Tidak dipindahkan: troll ke pemain lain dan "Service Transactions".

## Dukungan skrip Lua
Modul `features/LuaHost` (Lua 5.4, state terpisah per skrip, sandbox, batas instruksi 3 juta dan memori 64 MB, auto-nonaktif setelah 5 error). Submenu "Lua Scripts" di paling bawah Menu Utama. `Build.bat` mengunduh Lua dan menyalin folder `scripts`. Contoh: `scripts/ultimate_tool.lua`.

## v3.0: pencarian, favorit, fitur baru, tema (juga memuat dukungan Lua dan port skrip)
Modul baru `features/Quick` (katalog 90+ entri: menu, toggle, aksi; pencarian multi-kata; favorit tersimpan per label) dan `features/Plus` (drift, neon, animasi, gaya jalan, freecam, kepadatan, hujan/angin, overlay HUD, crosshair, editor warna). Lua: persist pengaturan, spawn_vehicle, error ringkas. Loader: cek versi game. Nitro tidak ditambahkan karena sudah ada "Speed Boost (hold Shift)".
