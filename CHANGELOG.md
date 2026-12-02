# Changelog

## 2.2

- Weapons page in the menu: put single weapons and ammo in a list and choose whether each one hurts ghosts. On: it
  always does; off: it never does, even if it is silver, Dawnbreaker or has an undead bane enchantment. Add what you
  hold with one click, or find any loaded weapon or arrow by name. The list counts for everyone who uses the weapon and
  is kept in `SKSE/Plugins/IncorporealGhosts_Weapons.json`, so updating the mod keeps it
- Simplified Chinese translation (pick it on the Language page; Chinese is now shown as Traditional Chinese)

## 2.1

- The Witcher Signs is optional: it is no longer a master of IncorporealGhosts.esp. Without it there is no Yrden, and
  ghost weapons and Spectral Poison are the ways to hurt ghosts; with it, Yrden works as before
- No "The Witcher Signs is missing" message on loading a game any more

## 2.0

- Spectral Poison: coat your weapon and for 12 seconds it hurts ghosts anywhere (melee, and arrows from a coated bow).
  It runs on its own fixed timer, independent of vanilla poisons: no charges, poison perks don't change it, and its
  effect never reaches anyone. Sold by apothecaries together with its recipe; with the recipe read, brew it at an
  alchemy lab from Ectoplasm, Salt Pile and Deathbell. The coated weapon glows while drawn
- Silver weapons and Dawnbreaker are options of their own (menu and ini, on by default)
- Dawnbreaker is recognized by the weapon itself and by the enchantment it has in your load order, so mods that change
  it (Zim's Immersive Artifacts...) or add their own versions with that enchantment work

## 1.0

First release.

- Ghosts and Wispmothers are incorporeal: weapons pass through them and damaging magic, shouts and enchantments do
  nothing, for every attacker (you, followers, enemies), also with Precision / Valhalla Combat
- Ghost weapons hurt them anywhere: silver weapons, Ghostblade, Dawnbreaker, bound weapons, Turn Undead / undead bane
  enchantments
- The Witcher Signs' Yrden makes them vulnerable: inside the sign they take physical form (their ghost shader comes off
  and they turn solid) and every attack hurts them; outside it they are ghosts again
- Data-driven detection (keywords, races, ghost abilities found by their effect shader) with compatibility files
- Spectral sound when an attack passes through
- SKSE Menu Framework settings and status page, in the 9 languages Skyrim ships with
- Skyrim SE 1.5.97 and AE (1.6.x / 1.7.x)
