-- Ultimate Tool (port aman untuk ExterCore): fitur diri sendiri + teleport.
script.info("Ultimate Tool", "Exter Interactive")

local auto_heal, auto_armor, fast_run, super_jump = false, false, false, false
local run_mult = 15   -- 1.5x (dibagi 10)

menu.separator("Self")
menu.toggle("Auto Heal", function(on) auto_heal = on end)
menu.toggle("Auto Armor", function(on) auto_armor = on end)
menu.toggle("Fast Run", function(on) fast_run = on end)
menu.int("Fast Run x0.1", 11, 40, 15, function(v) run_mult = v end)
menu.toggle("Super Jump (boost)", function(on) super_jump = on end)
menu.button("Heal + Armor Sekarang", function()
  game.set_health(game.max_health())
  game.set_armor(100)
  game.notify("Health & armor penuh")
end)

menu.separator("Senjata")
menu.button("Isi Amunisi Penuh", function() game.refill_ammo(); game.notify("Amunisi penuh") end)

menu.separator("Lokasi Cepat")
local places = {
  {"Maze Bank (atap)", -75.0, -818.0, 326.0},
  {"Los Santos Customs", -365.4, -131.8, 38.7},
  {"Mount Chiliad", 501.8, 5604.0, 797.9},
  {"Paleto Bay", -275.5, 6635.0, 7.5},
  {"Diamond Casino (depan)", 925.3, 46.8, 81.1},
  {"Ammu-Nation (kota)", 21.0, -1106.0, 29.8},
}
for _, p in ipairs(places) do
  menu.button(p[1], function()
    game.teleport(p[2], p[3], p[4])
    game.notify("Teleport: " .. p[1])
  end)
end

script.on_tick(function()
  if auto_heal and game.health() < game.max_health() then game.set_health(game.max_health()) end
  if auto_armor and game.armor() < 50 then game.set_armor(100) end
  if fast_run and (game.is_running() or game.is_sprinting()) then
    local x, y, z = game.velocity()
    local m = run_mult / 10
    -- batasi agar tidak melontarkan terus-menerus
    if (x*x + y*y) < 120 then game.set_velocity(x * (1 + (m - 1) * 0.1), y * (1 + (m - 1) * 0.1), z) end
  end
  if super_jump and game.is_jumping() then
    local x, y, z = game.velocity()
    if z < 8 then game.set_velocity(x, y, z + 1.5) end
  end
end)
