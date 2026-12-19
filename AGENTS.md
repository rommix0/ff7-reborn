# Notes for agents (and for picking the work back up)

A matching decompilation of FF7 (PS1, NTSC-U) plus a PC port built from it. README.md covers extracting the discs,
the toolchain and the build; docs/knowledge_base.md is the reference for how the game works and how each module is
built; docs/pc_port.md is the port's plan and milestones.

## Where it stands (2026-12-03)

- **Decompilation: every module is in C.** The exe, the 13 menus, every overlay (field, world map, battle, BATINI,
  BATRES, BROM, ENDING, DSCHANGE), all seven mini-games and the 289 magic effects. About 720 functions are parked:
  C under `#ifdef NON_MATCHING`, the build using the game's asm (`#else INCLUDE_ASM`). Counts per module are in the
  status table of docs/knowledge_base.md.
- **Magic effects** (`src/magic/`, `config/magic/`): 4,028 functions, 3,767 match, 261 parked. `magic.h` declares
  what they use of BATTLE.X and the libraries. The Makefile lists the files built with other settings than GCC 2.6.3
  / ASPSX 2.21: `MAGIC_EXPAND_DIV`, `MAGIC_ASPSX_234`, `MAGIC_GCC_272`.
- **PC port:** milestone 1 (the exe boots) done; the rest under way: NEW GAME plays into the first field, the field
  menu and saving work, battles, the world map and the mini-games run, and saves from every story stop load and
  play. See docs/pc_port.md.

## Next, best first

1. Play-test the effect files' C, now in the PC build, against the all-asm build: spells, summons and limits, from
   saves that reach varied battles. Only magic 0x00-0x0D is compared so far (first battle, same pictures).
2. Milestone 5: play further through the story on the PC and fix what breaks.
3. Parked functions. The best lead: 24 big effect draw functions (`*_draw_part`, `*_draw_pieces` in alex, antlion,
   catastro, knights, kujata, sting, tupon, vahamut2, frog, gaisei, hyper, nadare, nonoshi, reito, sekika, to_seki)
   come out right but for one register: GCC's loop pass takes the packet pointer's argument register, which the game
   left alone. A plain-C form that puts a label between the argument copy and the first loop would likely fix all 24.

## Rules

- `make` must end all OK (318 targets, byte-identical to the discs) and `make pc-test` must pass before a commit.
  Only a byte-identical build counts as matching.
- No game data in the repo (discs, extracted files, recompiled game code). Game tables are rebuilt from their formula
  or read from the user's own files.
- Work from the asm and this repo's docs; don't copy from other decompilation projects or the web.
- Comments say why, not what; real structs over overlapping externs; keep address names (`func_801B...`,
  `D_801B...`) until a name is applied through the module's symbol file.
- Run the MIPS toolchain through WSL (`MSYS_NO_PATHCONV=1 wsl bash -c "cd <repo> && make -j8"` from Git Bash).
- `build/` holds only what the build makes: `make clean` deletes it and `asm/` (`make split` redoes `asm/`).
  Scratch tools go in `scratch/` (e.g. `scratch/mnu/`), git-ignored and local only.
