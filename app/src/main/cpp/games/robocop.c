/*
 * RoboCop (USA, Data East 1989), mapper 4 (MMC3) 128K/128K -- the user's dump.
 *
 * RAM:  $10 game state: 4 title, 8 intro pictures, $0A play, $0E pause, $0F end of stage,
 *       $12 ending, $13 new game / shooting range
 *       $66 stage 0..5 (stages 3 and 5 start with the shooting range), 6 = ending
 *       $6E damage taken, $82 time used (HUD "P" and "T"; $17 = dead, $E2B2)
 *       $85-$87 score, binary, low byte first
 *       $05DF weapon in hand (0 Auto 9, 1 machine gun, 2 Cobra gun), $062E weapons owned
 *       (bits 0-2; UP / DOWN during the pause goes round them, bank 12 $B2E0), $05EF / $05F0 their ammunition
 *       (max 255 / 6), $65 |= $A0 redraws the weapon in the HUD
 * Damage: $EF6E bullets, $EE49 touch (Game Genie SZVVVYSA, SZKVOTSA); $6E is held at 0 too.
 * Time:   SXKXYIVT (bank 12 $A5CF INC $82 -> LDA). Ammunition: DEC $05EE,X at $E92B, $EB2B
 *         and $ECA4 -> LDA.
 * No slowdown: 1 late frame in 20000 of play, so no overclock.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{12, 0x36de8d52u}, {14, 0x46692ca5u}, {15, 0xe8c3c0f9u}};
const GameSig game_sig = {4, 128, 128, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

enum { TITLE = 4, INTRO = 8, PLAY = 0x0A, NEW_GAME = 0x13 };

static uint8_t* g_ram;
static int invincible, infinite_time, infinite_ammo;
static int stage_pick = 1, force_stage, seen_title;

static void apply_cheats(void) {
  char codes[96] = "";
  if (invincible) strcat(codes, "SZVVVYSA+SZKVOTSA+");
  if (infinite_time) strcat(codes, "SXKXYIVT+");
  if (infinite_ammo) strcat(codes, "E92B?DE:BD+EB2B?DE:BD+ECA4?DE:BD+");
  size_t n = strlen(codes);
  if (n) codes[n - 1] = 0;
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (invincible && ram[0x10] == PLAY) ram[0x6E] = 0;
  /* "start from stage": the new game clears $66 and goes to state $13; put the stage there */
  if (force_stage) {
    if (ram[0x10] == TITLE) seen_title = 1;
    else if (seen_title && (ram[0x10] == NEW_GAME || ram[0x10] == INTRO)) {
      ram[0x66] = (uint8_t)(force_stage - 1);
      force_stage = 0;
    }
  }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; force_stage = 0; }
void game_on_power(uint8_t* ram) { g_ram = ram; force_stage = seen_title = 0; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int time_get(void) { return infinite_time; }
static void time_set(int on) { infinite_time = on; apply_cheats(); }
static int ammo_get(void) { return infinite_ammo; }
static void ammo_set(int on) { infinite_ammo = on; apply_cheats(); }
static int weapon_get(void) { return 0; }
static void weapon_set(int v) {
  if (!v || !g_ram || g_ram[0x10] != PLAY) return;
  g_ram[0x5EF] = 255; g_ram[0x5F0] = 6;
  g_ram[0x62E] |= 7;
  g_ram[0x5DF] = 1;
  g_ram[0x65] |= 0xA0;
}
static int stage_get(void) { return stage_pick; }
static void stage_set(int s) { stage_pick = s < 1 ? 1 : s > 6 ? 6 : s; }
static void start_stage_run(int unused) {
  (void)unused;
  core_power_cycle();               /* calls game_on_power, which clears force_stage */
  force_stage = stage_pick;
  stage_pick = 1;
}
static int score_get(void) { return g_ram ? g_ram[0x85] | g_ram[0x86] << 8 | g_ram[0x87] << 16 : 0; }
static void score_set(int v) { (void)v; }

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_time", "Nieskończony czas", MOD_TOGGLE, 0, 1, 1, 0, time_get, time_set},
    {"infinite_ammo", "Nieskończona amunicja", MOD_TOGGLE, 0, 1, 1, 0, ammo_get, ammo_set},
    {"best_weapon", "Cała broń", MOD_ACTION, 0, 1, 0, "Karabin maszynowy i Cobra Gun z pełną amunicją (zmiana broni: pauza, GÓRA lub DÓŁ)", weapon_get, weapon_set},
    {"stage", "Etap", MOD_STEPPER, 1, 6, 0, 0, stage_get, stage_set},
    {"start_stage", "Zacznij od etapu", MOD_ACTION, 0, 0, 0, "Nowa gra od etapu %d", stage_get, start_stage_run},
    {"score", "Wynik", MOD_STAT, 0, 0, 0, 0, score_get, score_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
