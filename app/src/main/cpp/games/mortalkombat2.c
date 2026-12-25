/*
 * Mortal Kombat II (unlicensed, board JY830623C), mapper 91 128K/256K -- the user's dump.
 *
 * RAM:  $4E mode (0 fight), $48 = 1 from the start of a fight to the end of the match,
 *       $A5 / $A6 damage taken by player 1 / 2 (88 = knocked out), $9F seconds left (binary)
 *       $4E mode 2 fighter select, 3 "versus" screen; $5F part of the tournament (0 the seven
 *       fighters, 1 pairs, 2 Goro, 3 Shang Tsung), $61 fight within the part; $63 / $64 portrait
 *       chosen by player 1 / 2 (0 Shang Tsung, 1 Goro: the cursor never reaches them; bit 7 = CPU)
 *       $66 = 1: a second select screen with 18 fighters, complete but never switched on
 *       $0403-4 / $0406-7 score of player 1 / 2 in tens, $040D / $040E rounds won
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0xb9f81362u}, {14, 0x2c4df410u}, {15, 0x493b9e58u}};
const GameSig game_sig = {91, 128, 256, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

enum { KO = 88 };
static uint8_t* g_ram;
static int invincible, infinite_time, weak_rival;
static int all_fighters;
static int start_part = 1, fighter, prev_mode;
static int prev_dmg, prev_time;

static int fighting(const uint8_t* ram) { return ram[0x48] == 1 && ram[0x4E] == 0 && ram[0x9F] > 0 && ram[0x9F] <= 99; }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (ram[0x4E] == 2 && prev_mode != 2) ram[0x66] = (uint8_t)all_fighters;
  if (ram[0x4E] == 3 && prev_mode == 2) {   /* fighters just chosen, the rival is picked next */
    if (fighter && !(ram[0x63] & 0x80)) ram[0x63] = (uint8_t)(fighter == 2 ? 0 : ram[0x66] ? 3 : 1);
    if (start_part > 1 && !ram[0x5F] && !ram[0x61]) ram[0x5F] = (uint8_t)(start_part - 1);
  }
  prev_mode = ram[0x4E];
  if (!fighting(ram)) { prev_dmg = prev_time = 0; return; }
  if (invincible) ram[0xA5] = 0;
  if (weak_rival && ram[0xA6] > prev_dmg && ram[0xA6] < KO - 1) ram[0xA6] = KO - 1;
  prev_dmg = ram[0xA6];
  /* after a knock-out the clock has to run out: it is the bonus, and it ends the round */
  if (infinite_time && ram[0xA5] < KO && ram[0xA6] < KO && ram[0x9F] == prev_time - 1) ram[0x9F] = prev_time;
  prev_time = ram[0x9F];
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; prev_dmg = ram[0xA6]; prev_time = ram[0x9F]; prev_mode = ram[0x4E]; }
void game_on_power(uint8_t* ram) { g_ram = ram; prev_dmg = prev_time = prev_mode = 0; }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; }
static int time_get(void) { return infinite_time; }
static void time_set(int on) { infinite_time = on; }
static int weak_get(void) { return weak_rival; }
static void weak_set(int on) { weak_rival = on; }
static int part_get(void) { return start_part; }
static void part_set(int n) { start_part = n; }
static int fighter_get(void) { return fighter; }
static void fighter_set(int n) { fighter = n; }
static int score_get(void) { return g_ram && !(g_ram[0xF2] & 0x80) ? (g_ram[0x403] | g_ram[0x404] << 8) * 10 : 0; }
static void score_set(int v) { (void)v; }
static int all_get(void) { return all_fighters; }
static void all_set(int on) { all_fighters = on; }

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_time", "Nieskończony czas", MOD_TOGGLE, 0, 1, 1, 0, time_get, time_set},
    {"weak_rival", "Słaby rywal", MOD_TOGGLE, 0, 1, 1, 0, weak_get, weak_set},
    {"boss_fighter", "Graj bossem", MOD_STEPPER, 0, 2, 0, "1 Goro, 2 Shang Tsung", fighter_get, fighter_set},
    {"all_fighters", "18 zawodników", MOD_TOGGLE, 0, 1, 1, 0, all_get, all_set},
    {"stage", "Start turnieju", MOD_STEPPER, 1, 4, 0, "2 pary, 3 Goro, 4 Shang Tsung", part_get, part_set},
    {"score", "Wynik", MOD_STAT, 0, 0, 0, 0, score_get, score_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
