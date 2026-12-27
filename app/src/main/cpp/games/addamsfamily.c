/*
 * The Addams Family (USA, Ocean 1991), mapper 1 (MMC1) 128K/128K -- the user's dump.
 *
 * RAM:  $04E9 energy (7), $04E8 its last eighth, $04EA damage waiting, $04ED lives, $71 room,
 *       $70 dead, $5C protected, $0608 uses of Thing, $04DB-$04E1 money digits
 *       $0630 snorkel, $0631 umbrella, $0633 house key, $0634 tree key, $0635 attic key
 * Damage: bank 14 $C5BB INC $04E8 -> LDA; water, spikes and pits set $70 instead and still kill.
 * Lives: $E3D8, Thing: $E68B DEC -> LDA.
 * No slowdown in play (late frames are the room changes), so no overclock.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0xa5e9c5dau}, {14, 0x0853ce04u}, {15, 0xe1320c70u}};
const GameSig game_sig = {1, 128, 128, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_lives, infinite_thing;

static void apply_cheats(void) {
  char codes[64] = "";
  if (invincible) strcat(codes, "C5BB?EE:AD+");
  if (infinite_lives) strcat(codes, "E3D8?CE:AD+");
  if (infinite_thing) strcat(codes, "E68B?CE:AD+");
  size_t n = strlen(codes);
  if (n) codes[n - 1] = 0;
  core_cheats(codes);
}
static int playing(const uint8_t* ram) { return ram[0x80] == 0 && ram[0x4E9] <= 8 && ram[0x4ED] && ram[0x4ED] < 100; }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) { g_ram = ram; (void)b1; (void)b2; }
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int lives_get(void) { return infinite_lives; }
static void lives_set(int on) { infinite_lives = on; apply_cheats(); }
static int thing_get(void) { return infinite_thing; }
static void thing_set(int on) { infinite_thing = on; apply_cheats(); }
static int keys_get(void) { return 0; }
static void keys_set(int v) {
  (void)v;
  if (!g_ram || !playing(g_ram)) return;
  g_ram[0x630] = g_ram[0x631] = g_ram[0x633] = g_ram[0x634] = g_ram[0x635] = 1;
}

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, "Wrogowie nie zabierają energii; woda, kolce i przepaście dalej zabijają", inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, lives_get, lives_set},
    {"infinite_thing", "Rączka bez ograniczeń", MOD_TOGGLE, 0, 1, 1, 0, thing_get, thing_set},
    {"all_keys", "Klucze i sprzęt", MOD_ACTION, 0, 1, 0, "Trzy klucze, fajka do nurkowania i parasol", keys_get, keys_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
