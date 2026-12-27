/*
 * Teenage Mutant Ninja Turtles (USA, Ultra / Konami 1989), mapper 1 (MMC1) 128K/128K --
 * the user's dump.
 *
 * RAM:  $77-$7A energy of Leonardo, Raphael, Michelangelo, Donatello ($80 = full, 0 = captured)
 *       $67 turtle in play, $73-$76 extra weapon, $A8-$AB its count, $A7 ropes, $BF missiles
 *       $48 area 0-5, $5C 1 = inside, $5D place, $34 step of the game (2 = load the place)
 *       $46 continues, $BB seconds left at the dam
 * Damage: STA $0077,Y -> LDA at bank 9 $A5E4 (inside), bank 12 $98E3 (enemies), bank 8 $9A62
 *         (run over). What takes a turtle at once (bank 9 $A42C) is left alone.
 * Items: DEC -> LDA at $E07A (weapon), bank 13 $AB71 (missile), $A3EE (rope); dam: bank 9 $A95A.
 * Area start: what the game's own continue sets (bank 14 $CD77); area 6 starts inside.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{9, 0xfbcb2ec8u}, {12, 0xdfa85b6eu}, {14, 0x15dc0b1au}, {15, 0x699f79c4u}};
const GameSig game_sig = {1, 128, 128, sig_banks, 4};

const GameOption game_options[] = {
    {"fceumm_overclocking", "2x-VBlank"},   /* late frames 0.52% -> 0.05% */
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_weapons, infinite_time;
static int stage_pick = 1, force_stage;

static void apply_cheats(void) {
  char codes[128] = "";
  if (invincible) strcat(codes, "A5E4?99:B9+98E3?99:B9+9A62?99:B9+");
  if (infinite_weapons) strcat(codes, "E07A?D6:B5+AB71?C6:A5+A3EE?C6:A5+");
  if (infinite_time) strcat(codes, "A95A?C6:A5+");
  size_t n = strlen(codes);
  if (n) codes[n - 1] = 0;
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  /* a new game is about to load its first place: send it to the chosen area instead */
  if (force_stage && ram[0x34] == 2 && ram[0x77] == 0x80) {
    ram[0x48] = (uint8_t)(force_stage - 1);
    if (force_stage == 6) { ram[0x5C] = 1; ram[0x5D] = 0; }
    else if (force_stage > 1) { ram[0x5C] = 0; ram[0x5D] = ram[0x48]; }
    force_stage = 0;
  }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; force_stage = 0; }
void game_on_power(uint8_t* ram) { g_ram = ram; force_stage = 0; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int weapon_get(void) { return infinite_weapons; }
static void weapon_set(int on) { infinite_weapons = on; apply_cheats(); }
static int time_get(void) { return infinite_time; }
static void time_set(int on) { infinite_time = on; apply_cheats(); }
static int team_get(void) { return 0; }
static void team_set(int v) {
  (void)v;
  if (g_ram && g_ram[0x34] > 2) memset(g_ram + 0x77, 0x80, 4);
}
static int stage_get(void) { return stage_pick; }
static void stage_set(int s) { stage_pick = s < 1 ? 1 : s > 6 ? 6 : s; }
static void start_stage_run(int unused) {
  (void)unused;
  core_power_cycle();               /* calls game_on_power, which clears force_stage */
  force_stage = stage_pick;
  stage_pick = 1;
}

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, "Wrogowie nie zabierają energii; śmiertelne pułapki dalej działają", inv_get, inv_set},
    {"infinite_weapons", "Nieskończona broń", MOD_TOGGLE, 0, 1, 1, "Broń dodatkowa, pociski i liny się nie kończą", weapon_get, weapon_set},
    {"infinite_time", "Nieskończony czas", MOD_TOGGLE, 0, 1, 1, "Bomby pod tamą nie wybuchają", time_get, time_set},
    {"full_team", "Cała drużyna", MOD_ACTION, 0, 1, 0, "Wszystkie cztery żółwie wracają z pełną energią", team_get, team_set},
    {"stage", "Etap", MOD_STEPPER, 1, 6, 0, 0, stage_get, stage_set},
    {"start_stage", "Zacznij od etapu", MOD_ACTION, 0, 0, 0, "Nowa gra od etapu %d", stage_get, start_stage_run},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
