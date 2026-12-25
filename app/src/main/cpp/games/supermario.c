/*
 * Super Mario Bros. (World, Nintendo 1985), mapper 0, 32K/8K -- the user's dump.
 *
 * RAM:  $0770 mode (0 title and demo, 1 game, 2 castle won, 3 game over), $0E player routine
 *       (8 = under control), $0754 size (0 big, 1 small), $0756 power (0, 1 big, 2 fire)
 *       $075A lives - 1, $075F world - 1, $075C level - 1 as shown, $0760 area index;
 *       the player who waits (2P): $0763 level, $0766 world, $0767 area
 *       $07DD-$07E2 score digits (without the last 0), $0300 / $0773 PPU upload buffer
 * Lives: SXIOPO ($91D9 DEC $075A -> LDA). Time: EISLZYEY ($B752 leaves the timer alone).
 * Late frames (the shaking status bar and slow music of 6-4, 7-4, 8-4): 0.05-0.17% -> 0 with
 * a longer VBlank.
 * Damage: InjurePlayer $D92C -> JMP $D955, its own "still blinking" exit. Pits still kill.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x13783feau}, {1, 0x5c6ed50bu}, {2, 0xeea7b4a8u}, {3, 0xd79b6c3du}};
const GameSig game_sig = {0, 32, 8, sig_banks, 4};

const GameOption game_options[] = {
    {"fceumm_overclocking", "2x-VBlank"},
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_lives, infinite_time, want_fire;
static int world_pick = 1, level_pick = 1, force_world, force_level, seen_title;

static void apply_cheats(void) {
  char codes[96] = "";
  if (invincible) strcat(codes, "D92C:4C+D92D:55+D92E:D9+");
  if (infinite_lives) strcat(codes, "SXIOPO+");
  if (infinite_time) strcat(codes, "EISLZYEY+");
  size_t n = strlen(codes);
  if (n) codes[n - 1] = 0;
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b2;
  if (force_world) {
    if (ram[0x770] == 0) {
      seen_title = 1;
      if (*b1 & 0x08) {   /* START: the new game takes world and area as they stand here */
        /* worlds 1, 2, 4, 7: the walk into the pipe is an area of its own before level 2 */
        int walk = force_level > 1 && (force_world == 1 || force_world == 2 || force_world == 4 || force_world == 7);
        ram[0x75F] = ram[0x766] = (uint8_t)(force_world - 1);
        ram[0x75C] = ram[0x763] = (uint8_t)(force_level - 1);
        ram[0x760] = ram[0x767] = (uint8_t)(force_level - 1 + walk);
      }
    } else if (seen_title && ram[0x770] == 1) force_world = 0;
  }
  if (want_fire && ram[0x770] == 1 && ram[0x0E] == 8 && !ram[0x300] && !ram[0x773]) {
    static const uint8_t pal[] = {0x3F, 0x11, 3, 0x37, 0x27, 0x16, 0};
    memcpy(ram + 0x301, pal, sizeof pal);
    ram[0x300] = sizeof pal - 1;
    ram[0x754] = 0; ram[0x756] = 2;
    want_fire = 0;
  }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; force_world = want_fire = 0; }
void game_on_power(uint8_t* ram) { g_ram = ram; force_world = want_fire = seen_title = 0; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int lives_get(void) { return infinite_lives; }
static void lives_set(int on) { infinite_lives = on; apply_cheats(); }
static int time_get(void) { return infinite_time; }
static void time_set(int on) { infinite_time = on; apply_cheats(); }
static int fire_get(void) { return 0; }
static void fire_set(int v) { (void)v; want_fire = g_ram && g_ram[0x770] == 1; }
static int world_get(void) { return world_pick; }
static void world_set(int v) { world_pick = v < 1 ? 1 : v > 8 ? 8 : v; }
static int level_get(void) { return level_pick; }
static void level_set(int v) { level_pick = v < 1 ? 1 : v > 4 ? 4 : v; }
static void start_run(int unused) {
  (void)unused;
  core_power_cycle();               /* calls game_on_power, which clears force_world */
  force_world = world_pick; force_level = level_pick;
  world_pick = level_pick = 1;
}
static int score_get(void) {
  int s = 0;
  if (!g_ram || g_ram[0x770] == 0) return 0;
  for (int i = 0x7DD; i <= 0x7E2; i++) s = s * 10 + (g_ram[i] & 15);
  return s * 10;
}
static void score_set(int v) { (void)v; }

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, "Wrogowie i ogień nie ranią; w przepaść dalej można spaść", inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, lives_get, lives_set},
    {"infinite_time", "Nieskończony czas", MOD_TOGGLE, 0, 1, 1, 0, time_get, time_set},
    {"fire_flower", "Ognisty Mario", MOD_ACTION, 0, 1, 0, "Od razu duży Mario z ognistymi kulami", fire_get, fire_set},
    {"world", "Świat", MOD_STEPPER, 1, 8, 0, 0, world_get, world_set},
    {"level", "Poziom", MOD_STEPPER, 1, 4, 0, 0, level_get, level_set},
    {"start_level", "Zacznij od poziomu", MOD_ACTION, 0, 0, 0, "Nowa gra od wybranego świata i poziomu", level_get, start_run},
    {"score", "Wynik", MOD_STAT, 0, 0, 0, 0, score_get, score_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
