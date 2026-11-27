/*
 * Eliminator Boat Duel (USA, Electro Brain 1991), mapper 1 (MMC1) 128K/128K -- the user's dump.
 *
 * RAM (X = 0 player 1 / red boat, 1 player 2 or the computer / green boat):
 *   $0456,X money in thousands ($0..$255,000; DRYDOCK shows "$ 64,000" for 64)
 *   $045A,X nitros               $040C,X hull: 5 = undamaged, a damaged boat is slower
 *   $040E,X engine  $0410,X turbo  $0412,X hull strength  $0414,X steering (upgrades, max 5)
 * The nitro / hull Game Genie codes (SZVSVNVS DEC $045A,X, SXUGOEVS DEC $040C,X, bank 14)
 * would help the opponent too, so the mods hold player 1's bytes instead.
 */
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x6751262eu}, {14, 0xc564d151u}, {15, 0xf731324cu}};
const GameSig game_sig = {1, 128, 128, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int nitro, no_damage;

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (nitro) ram[0x45A] = 9;
  if (no_damage) ram[0x40C] = 5;
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; }

static int money_get(void) { return g_ram ? g_ram[0x456] : 0; }
static void money_set(int v) {
  if (!g_ram || !v) return;
  int m = g_ram[0x456] + 50;
  g_ram[0x456] = (uint8_t)(m > 255 ? 255 : m);
}
static int upg_get(void) { return 0; }
static void upg_set(int v) {
  if (!g_ram || !v) return;
  g_ram[0x40C] = g_ram[0x40E] = g_ram[0x410] = g_ram[0x412] = g_ram[0x414] = 5;
}
static int nitro_get(void) { return nitro; }
static void nitro_set(int on) { nitro = on; }
static int dmg_get(void) { return no_damage; }
static void dmg_set(int on) { no_damage = on; }

const GameMod game_mods[] = {
    {"money", "Pieniądze +50 000 $", MOD_ACTION, 0, 1, 0, "Gracz 1 dostaje 50 000 $ (ma teraz %d 000 $, najwięcej 255 000 $)", money_get, money_set},
    {"max_upgrades", "Pełne ulepszenia", MOD_ACTION, 0, 1, 0, "Łódź gracza 1: najlepszy silnik, turbo, kadłub i sterowanie, naprawiona", upg_get, upg_set},
    {"infinite_nitro", "Nieskończone nitro", MOD_TOGGLE, 0, 1, 1, 0, nitro_get, nitro_set},
    {"no_damage", "Łódź bez uszkodzeń", MOD_TOGGLE, 0, 1, 1, 0, dmg_get, dmg_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
