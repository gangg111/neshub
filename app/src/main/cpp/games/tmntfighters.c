/*
 * Teenage Mutant Ninja Turtles: Tournament Fighters (USA, Konami 1993), mapper 4 (MMC3)
 * 128K/128K -- the user's dump.
 *
 * RAM:  $0590,X energy (player 1, 2; $B0 = full), $0672/$0673 clock digits, $0674 frames to
 *       the next second, $2C mode (0 story, 1 VS player, 2 VS CPU, 3 tournament)
 *       $94 == 4 in the matches, $95 their step (1 pick the opponent, 7 fight), $A2/$A3 fighters
 *       of players 1/2 (0 Leo, 1 Raph, 2 Mike, 3 Don, 4 Casey, 5 Hothead, 6 Shredder)
 *       $9E story opponent; the player's own number is skipped
 * Story picks: the select table at bank 6 $8362/$8364 (4 -> 7 fighters). Shredder would then
 *       skip past the last opponent into garbage, so he meets himself instead.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{6, 0xc229e962u}, {12, 0x17251fecu}, {14, 0x83e53205u}, {15, 0xbed0ccc8u}};
const GameSig game_sig = {4, 128, 128, sig_banks, 4};

const GameOption game_options[] = {
    {"fceumm_overclocking", "2x-VBlank"},   /* late frames 0.16% -> 0.05% */
    {0, 0},
};

static int invincible, weak_rival, infinite_time, story_fighters;
static int stage_pick = 1, force_stage, own_hidden;

static void apply_cheats(void) { core_cheats(story_fighters ? "8362?04:07+8364?03:06" : ""); }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  (void)b1; (void)b2;
  if (ram[0x94] != 4) return;
  if (ram[0x95] == 1 && ram[0x2C] == 0) {
    if (force_stage) {
      int own = ram[0xA2], n = force_stage - 1;
      ram[0x9E] = (uint8_t)(n + (own <= n && n < 6));
      force_stage = 0;
    }
    if (ram[0xA2] == 6 && ram[0x9E] == 6) { own_hidden = 1; ram[0xA2] = 0xFF; }
  }
  if (ram[0x95] == 7) {
    if (invincible) ram[0x590] = 0xB0;
    if (weak_rival && ram[0x591] > 0x10) ram[0x591] = 0x10;
    if (infinite_time) ram[0x674] = 0x4E;
  }
}
void game_post_frame(uint8_t* ram) { if (own_hidden) { ram[0xA2] = 6; own_hidden = 0; } }
void game_after_load(uint8_t* ram) { (void)ram; force_stage = own_hidden = 0; }
void game_on_power(uint8_t* ram) { (void)ram; force_stage = own_hidden = 0; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; }
static int weak_get(void) { return weak_rival; }
static void weak_set(int on) { weak_rival = on; }
static int time_get(void) { return infinite_time; }
static void time_set(int on) { infinite_time = on; }
static int story_get(void) { return story_fighters; }
static void story_set(int on) { story_fighters = on; apply_cheats(); }
static int stage_get(void) { return stage_pick; }
static void stage_set(int s) { stage_pick = s < 1 ? 1 : s > 6 ? 6 : s; }
static void start_stage_run(int unused) {
  (void)unused;
  core_power_cycle();               /* calls game_on_power, which clears force_stage */
  force_stage = stage_pick;
  stage_pick = 1;
}

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, "Gracz 1 nie traci energii", inv_get, inv_set},
    {"weak_rival", "Słaby rywal", MOD_TOGGLE, 0, 1, 1, "Gracz 2 zaczyna z resztką energii", weak_get, weak_set},
    {"infinite_time", "Nieskończony czas", MOD_TOGGLE, 0, 1, 1, 0, time_get, time_set},
    {"story_fighters", "Wszyscy w trybie Story", MOD_TOGGLE, 0, 1, 1, "Wybór postaci: w prawo za Donem są Casey, Hothead i Shredder (bez portretów)", story_get, story_set},
    {"stage", "Walka", MOD_STEPPER, 1, 6, 0, "Kolejna walka w trybie Story", stage_get, stage_set},
    {"start_stage", "Zacznij od walki", MOD_ACTION, 0, 0, 0, "Nowa gra, Story od walki %d", stage_get, start_stage_run},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
