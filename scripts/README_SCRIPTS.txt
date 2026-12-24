SKRIP LUA EXTERCORE
===================
Taruh file .lua di folder ini. Di game: Menu Utama > Lua Scripts (paling bawah).
"Muat Ulang Semua Skrip" memuat ulang tanpa restart. Skrip yang error 5x dinonaktifkan otomatis.

Pengaturan toggle/angka tiap skrip tersimpan otomatis di scripts\settings.ini.
Pesan error menampilkan nama file dan nomor baris (mis. contoh.lua:12).

API
  script.info(nama, penulis)            nama tampil di menu
  script.on_tick(fn)                    dipanggil tiap frame
  menu.button(label, fn)
  menu.toggle(label, fn(on), default)   default opsional
  menu.int(label, min, max, default, fn(nilai))
  menu.separator(teks)

  game.notify(teks)                     game.coords() -> x,y,z
  game.teleport(x,y,z)                  game.ground_z(x,y) -> z / nil
  game.health() max_health() set_health(n)
  game.armor() set_armor(n)             game.wanted() set_wanted(0..5)
  game.in_vehicle() repair_vehicle()    game.speed()
  game.velocity() -> x,y,z              game.set_velocity(x,y,z)
  game.is_running() is_sprinting() is_jumping() is_swimming()
  game.give_weapon("WEAPON_PISTOL", ammo)   game.refill_ammo()
  game.spawn_vehicle("adder") -> true/false
  game.set_weather("CLEAR")             game.set_time(jam, menit)
  game.key_down(vk)  game.key_pressed(vk)   (kode tombol Windows, mis. 0x75 = F6)
  util.log(teks)  util.now_ms()
Tersedia juga: string, table, math, utf8 dan fungsi dasar Lua.

KEAMANAN
  Skrip berjalan di sandbox: tidak ada io/os/require/load/debug, tidak bisa membaca atau
  menulis file, dan ada batas instruksi + memori. API sengaja hanya untuk diri sendiri,
  kendaraan sendiri, dan dunia lokal (tidak ada fungsi untuk menarget pemain lain,
  transaksi/uang online, atau memanggil native sembarang).
