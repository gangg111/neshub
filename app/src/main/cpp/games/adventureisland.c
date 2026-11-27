/*
 * Hudson's Adventure Island (USA, Hudson Soft 1988), mapper 3 (CNROM) 32K/32K -- the
 * user's dump (NES 2.0 header, vertical mirroring: correct for this board).
 *
 * RAM:  $003F lives including the current one (new game $808A = 3, HUD top-left shows
 *       $3F-1, the round card "x n" shows $3F; DEC $811C on death; 1UP at $89E4 stops at 9)
 *       $0076/$0077 energy hi/lo (new life $0A, max $0528 = $0C set at $812F); the bar
 *       drains every frame at $C0C5, a trip over a rock takes 2 at $C0E9; 0 -> $78 = 1
 *       (starving) -> death
 *       $0075 bee (invincible fairy), $006E skateboard
 *       $069B-$06A2 score as 8 digit tiles ($F5 '0' .. $FE '9', $FF blank), $06A4-$06AB TOP
 * Enemy touch: $C055 collision routine; ATVKLAAL turns the BMI at $C06B (the "player
 *       dies" branch) into RTS: enemies pass through. The skateboard is still lost on a
 *       hit ($C067 runs first). Pits and water still kill.
 * Infinite lives: SZOEGPVG ($811C DEC $3F -> LDA).
 * No slowdown measured (see the audit in the commit) -> no overclock.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x266bee64u}, {2, 0x50c2d6fdu}, {3, 0xbc437499u}};
const GameSig game_sig = {3, 32, 32, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_lives, infinite_energy;

static void apply_cheats(void) {
  char codes[32] = "";
  if (invincible) strcat(codes, "ATVKLAAL");
  if (infinite_lives) { if (codes[0]) strcat(codes, "+"); strcat(codes, "SZOEGPVG"); }
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  /* keep the bar full while alive: max is set for every life, 0 = not in a round */
  uint8_t max = ram[0x528];
  if (infinite_energy && max && max <= 0x20 && !ram[0x78] && ram[0x76] < max) { ram[0x76] = max; ram[0x77] = 0xFF; }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int lives_get(void) { return g_ram ? g_ram[0x3F] : 0; }
static void lives_set(int n) { if (g_ram) g_ram[0x3F] = (uint8_t)(n < 1 ? 1 : n > 9 ? 9 : n); }
static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int inf_get(void) { return infinite_lives; }
static void inf_set(int on) { infinite_lives = on; apply_cheats(); }
static int en_get(void) { return infinite_energy; }
static void en_set(int on) { infinite_energy = on; }
static int score_get(void) {
  if (!g_ram) return 0;
  int v = 0;
  for (int i = 0; i < 8; i++) { uint8_t t = g_ram[0x69B + i]; v = v * 10 + (t >= 0xF5 && t <= 0xFE ? t - 0xF5 : 0); }
  return v;
}
static void score_set(int v) { (void)v; }

const GameMod game_mods[] = {
    {"lives", "Życia", MOD_STEPPER, 1, 9, 0, 0, lives_get, lives_set},
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, inf_get, inf_set},
    {"infinite_energy", "Nieskończona energia", MOD_TOGGLE, 0, 1, 1, 0, en_get, en_set},
    {"score", "Wynik", MOD_STAT, 0, 0, 0, 0, score_get, score_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
