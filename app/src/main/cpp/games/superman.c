/*
 * Superman (USA, Kemco 1988), mapper 1 (MMC1) 128K/128K -- the user's dump.
 *
 * RAM:  $05CC / $05CD super power now / maximum, $05C0-$05C5 / $05C6-$05CB the six items
 *       (X-ray, flight, spin, heat vision, breath 1, breath 2) now / maximum,
 *       $05BA / $05BC attack and defence (ATP / DFP). Full bars: $A0, points up to $FA.
 * Damage: $DCF0 adds the signed $E0 to $05CC; at 0 it raises $EF bit 7 ($DD27, Superman is
 *         out of power). AAXSEIEA takes that bit away, the power itself is topped up here.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x9a355cb0u}, {14, 0xd7004569u}, {15, 0xb67a6e95u}};
const GameSig game_sig = {1, 128, 128, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_power;

static void apply_cheats(void) { core_cheats(invincible ? "AAXSEIEA" : ""); }
/* a game is on: the maxima are set and sane */
static int in_game(const uint8_t* ram) { return ram[0x5CD] >= 0x10 && ram[0x5CD] <= 0xA0 && ram[0x5C6] && ram[0x5C6] <= 0xA0; }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (!in_game(ram)) return;
  if (invincible) ram[0x5CC] = ram[0x5CD];
  if (infinite_power) memcpy(ram + 0x5C0, ram + 0x5C6, 6);
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int power_get(void) { return infinite_power; }
static void power_set(int on) { infinite_power = on; }
static int max_get(void) { return 0; }
static void max_set(int v) {
  (void)v;
  if (!g_ram || !in_game(g_ram)) return;
  memset(g_ram + 0x5C0, 0xA0, 14);          /* items, their maxima, super power and its maximum */
  g_ram[0x5BA] = g_ram[0x5BC] = 0xFA;
  g_ram[0x5BB] = g_ram[0x5BD] = 0;
}

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_power", "Nieskończona moc", MOD_TOGGLE, 0, 1, 1, "Supermoce (lot, wzrok, oddech) się nie zużywają", power_get, power_set},
    {"max_power", "Pełna siła", MOD_ACTION, 0, 1, 0, "Najwyższa energia, supermoce, atak i obrona", max_get, max_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
