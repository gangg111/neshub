/*
 * Double Dragon III: The Sacred Stones (USA, Acclaim / Technos 1991), mapper 4 (MMC3)
 * 128K/128K -- the user's dump.
 *
 * There are no lives: each fighter is one, and START swaps them. X = player 0/1:
 *       $3C,X bit 7 = on screen, $74,X fighter (0 Billy, 1 Jimmy, 2 Ranzou, 3 Chin),
 *       $045D,X energy, $FE,X = 0 when nobody is left for that player
 *       $0405,X counts up after a fighter appears; until $FF he blinks and nothing hits him
 * By fighter: $04D3 $80 waiting, $81 playing, 0 dead or not in the team; $04D8 energy while
 *       waiting; $06DF weapon uses left (5, Ranzou 20)
 *       $04D2 bits 0-3 the same fighters have joined, 4 Hiruko, 5-7 the sacred stones on the
 *       select screen; $0470 continues. The story ($BCAE bank 13): section 5 |= $28 (Chin),
 *       section 8 |= $D4 and a continue (Ranzou), skipped when bit 2 is already set
 *       $F4 mission 0-4 (the last scenes with Hiruko wait for ever unless it is 4)
 *       $F3 section: missions 1-5 start at 0, 3, 5, 8, 10 ($F690); $E327 clears it for a new game
 * Invincible: the counter stops at 1 instead of $FF (PAXEAENY, bank 4 $8028), so no hit and
 *       no blinking. Weapon: DEC / STA of $06DF -> LDA (bank 5 $B329, bank 4 $9406).
 * Fighters who never drop out: bank 4 $8C00 no longer marks the player as out when nobody
 *       waits, bank 12 $864C (fell off the screen) stores $80 instead of 0, and the hook does
 *       the same after bank 4 $8C16; the game then brings the fighter in 2 frames later.
 * GAME BUG FIXED: $B2 (the boss's action, kept while he talks; bit 7 = already kept, bank 12
 *       $99E8) is never cleared. FCEUmm fills RAM with $FF at power-on, so the boss of mission 2
 *       got action $7F back and stood still for ever. A console starts with random values there;
 *       here the RAM starts at 0.
 * GAME BUG FIXED: a fighter who jumps off the high wall in Rome falls out of the picture and dies;
 *       if the camera stops where no floor is in view, $F75A finds no place for the next one
 *       ($0405 stays at $14) and the screen stays empty for ever. After a second the next
 *       fighter now comes in where the last one stood (same writes as $F79A-$F7F4).
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{4, 0x8f842378u}, {5, 0x84682cdfu}, {12, 0xb6ca4c98u}, {15, 0x811a93aau}};
const GameSig game_sig = {4, 128, 128, sig_banks, 4};

const GameOption game_options[] = {
    {"fceumm_overclocking", "2x-VBlank"},   /* late steps: 22 of 7990 in mission 3 -> 1 */
    {0, 0},
};

static const char* const section_hex[5] = {"00", "03", "05", "08", "0A"};
static const uint8_t section[5] = {0, 3, 5, 8, 10};

static uint8_t* g_ram;
static int invincible, infinite_fighters, infinite_weapon;
static int stage_pick = 1, force_stage;

static void apply_cheats(void) {
  char codes[128] = "";
  if (invincible) strcat(codes, "8028?FF:01+");
  if (infinite_fighters) strcat(codes, "8C00?95:B5+864C?00:80+");
  if (infinite_weapon) strcat(codes, "B329?DE:BD+9406?99:B9+");
  if (force_stage) { strcat(codes, "E328?00:"); strcat(codes, section_hex[force_stage - 1]); strcat(codes, "+"); }
  size_t n = strlen(codes);
  if (n) codes[n - 1] = 0;
  core_cheats(codes);
}

/* where each player last stood: surface, x, y, height (16-bit parts as the game keeps them) */
static const uint16_t place_at[7] = {0x382, 0xB7, 0xC1, 0xCB, 0xD5, 0xDF, 0xE9};
static struct { uint8_t v[7], section, known; int waiting; } place[2];

static void next_fighter(uint8_t* ram) {
  for (int p = 0; p < 2; ++p) {
    int act = ram[0x44 + p] & 0x7F;
    if (ram[0x3C + p] & 0x80) {
      place[p].waiting = 0;
      if (act > 1) continue;                    /* 0 standing, 1 walking */
      for (int i = 0; i < 7; ++i) place[p].v[i] = ram[place_at[i] + p];
      place[p].section = ram[0xF3];
      place[p].known = 1;
      continue;
    }
    if (!ram[0xFE + p] || ram[0x405 + p] != 0x14 || (ram[0x34] & 7) || (ram[0x35] & 0x80)) { place[p].waiting = 0; continue; }
    if (++place[p].waiting < 60 || !place[p].known || place[p].section != ram[0xF3]) continue;
    int f = 3;
    while (f >= 0 && ram[0x4D3 + f] != 0x80) --f;
    if (f < 0) continue;
    for (int i = 0; i < 7; ++i) ram[place_at[i] + p] = place[p].v[i];
    ram[0x4D3 + f] = 0x81; ram[0x45D + p] = ram[0x4D8 + f]; ram[0x74 + p] = (uint8_t)f;
    ++ram[0xFE + p];
    ram[0x405 + p] = 0x15; ram[0x3C + p] = 0x80; ram[0x4C + p] = 8; ram[0x44 + p] = 0x25;
    ram[0x7D + p] = ram[0x407 + p] = 0x7F;
    ram[0x485 + p] = ram[0x481 + p] = ram[0x4C4 + p] = 0;
    place[p].waiting = 0;
  }
}

static int playing(void) { return g_ram && ((g_ram[0x3C] | g_ram[0x3D]) & 0x80) && (g_ram[0x4D2] & 1); }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (force_stage && playing() && ram[0xF3] == section[force_stage - 1]) {
    ram[0xF4] = (uint8_t)(force_stage - 1);
    if (force_stage >= 3) { ram[0x4D2] |= 0x28; ram[0x4D6] = 0x80; }   /* Chin: his scene was skipped */
    force_stage = 0;
    apply_cheats();
  }
  /* Ranzou's scene, when a mission start or an early Ranzou ("full team") made the game skip it */
  if (playing() && ram[0xF3] >= 8 && ram[0xF3] < 14 && !(ram[0x4D2] & 0x10)) {
    if (!(ram[0x4D2] & 0x04)) ram[0x4D5] = 0x80;
    ram[0x4D2] |= 0xD4; ram[0x4D7] = 0x80; ram[0x470] = 1;
  }
}
void game_post_frame(uint8_t* ram) {
  static const uint8_t full[4] = {0x54, 0x54, 0x4A, 0x64};
  next_fighter(ram);
  if (!infinite_fighters) return;
  for (int p = 0; p < 2; ++p) {
    int f = ram[0x74 + p];
    if (!ram[0xFE + p] || f > 3 || ram[0x45D + p]) continue;
    if (!ram[0x4D3 + f]) ram[0x4D3 + f] = 0x80;
    if (ram[0x4D3 + f] == 0x80) ram[0x4D8 + f] = full[f];
  }
}
void game_after_load(uint8_t* ram) { g_ram = ram; memset(place, 0, sizeof place); if (force_stage) { force_stage = 0; apply_cheats(); } }
void game_on_power(uint8_t* ram) { g_ram = ram; memset(ram, 0, 0x800); memset(place, 0, sizeof place); force_stage = 0; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int fighters_get(void) { return infinite_fighters; }
static void fighters_set(int on) { infinite_fighters = on; apply_cheats(); }
static int weapon_get(void) { return infinite_weapon; }
static void weapon_set(int on) { infinite_weapon = on; apply_cheats(); }
static int team_get(void) { return 0; }
static void team_set(int v) {
  if (!v || !playing()) return;
  if (!(g_ram[0x4D2] & 0x08)) { g_ram[0x4D2] |= 0x08; g_ram[0x4D6] = 0x80; }
  if (!(g_ram[0x4D2] & 0x04)) { g_ram[0x4D2] |= 0x04; g_ram[0x4D5] = 0x80; }
}
static int stage_get(void) { return stage_pick; }
static void stage_set(int s) { stage_pick = s < 1 ? 1 : s > 5 ? 5 : s; }
static void start_stage_run(int unused) {
  (void)unused;
  core_power_cycle();               /* calls game_on_power, which clears force_stage */
  force_stage = stage_pick;
  stage_pick = 1;
  apply_cheats();
}

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_fighters", "Postacie nie odpadają", MOD_TOGGLE, 0, 1, 1, 0, fighters_get, fighters_set},
    {"infinite_ammo", "Nieskończona broń", MOD_TOGGLE, 0, 1, 1, 0, weapon_get, weapon_set},
    {"full_team", "Cała drużyna", MOD_ACTION, 0, 1, 0, "Chin i Ranzou dołączają od razu (zmiana postaci: SELECT)", team_get, team_set},
    {"stage", "Misja", MOD_STEPPER, 1, 5, 0, 0, stage_get, stage_set},
    {"start_stage", "Zacznij od misji", MOD_ACTION, 0, 0, 0, "Nowa gra od misji %d", stage_get, start_stage_run},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
