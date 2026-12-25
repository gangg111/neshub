/*
 * Home Alone 2: Lost in New York (USA, THQ / Imagineering 1992), mapper 4 (MMC3) 128K/128K --
 * the user's dump.
 *
 * RAM:  $31 mode: 3 phone picture before a new game, 9 hotel, 11 Central Park, 12 the house,
 *       10 the way to the end, 4 ending, 7 game over; $26 bit 0 = go to that mode, with
 *       $0718 = $FF and $0410 = $0F (what $C4EF does)
 *       $063C lives, $063F energy (5), $0787 demo, $0719 / $0788 place in the part / checkpoint
 *       $077D darts, $077E flying fists, $077F super fists, $0780 slides, $077C bits 3-0
 *       owned, bits 7-5 in flight; $077B weapon in
 *       hand (bits 3-0 in that order; the same in bits 7-4 for the HUD; 0 until the first pick-up)
 *       $0634-$0639 score digits (without the last 0)
 * Damage: $FD6F takes 1 energy; pits set it to 1 first (bank 8 $9CEC), so holding it at 5
 *         keeps the pits deadly. The crooks do not hurt, they grab Kevin and take a life when
 *         the timer runs out (bank 5 $AF95, bank 8 $99F6); no enemy touches him while the
 *         after-hit timer $0784 runs. Vacuum cleaner: ASVPEPEI (bank 0 $99E0).
 * Lives: SZEYKVVK. Items: DEC -> LDA at bank 12 $841B, $842F, $8450, $846E.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x68c6f57eu}, {14, 0x51f25dc2u}, {15, 0xc402973fu}};
const GameSig game_sig = {4, 128, 128, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static const uint8_t PART[] = {9, 11, 12, 10};   /* in the order of play */
static uint8_t* g_ram;
static int invincible, infinite_lives, infinite_ammo;
static int stage_pick = 1, force_stage;

static void apply_cheats(void) {
  char codes[96] = "";
  if (invincible) strcat(codes, "ASVPEPEI+");
  if (infinite_lives) strcat(codes, "SZEYKVVK+");
  if (infinite_ammo) strcat(codes, "SZOELKVK+842F?CE:AD+SZSAAKVK+SZVETKVK+");
  size_t n = strlen(codes);
  if (n) codes[n - 1] = 0;
  core_cheats(codes);
}
static int playing(const uint8_t* ram) { return ram[0x31] >= 9 && ram[0x31] <= 12 && !ram[0x787] && ram[0x63C]; }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  /* "start from part": START on the title goes to the phone picture; go to the part instead,
     with the lives, energy and empty pockets the hotel would have set (bank 0 $9384) */
  if (force_stage && ram[0x31] == 3) {
    ram[0x63C] = 3; ram[0x63F] = 5;
    memset(ram + 0x77D, 0, 6);
    memset(ram + 0x784, 0, 3);
    ram[0x63D] = ram[0x719] = ram[0x788] = ram[0x787] = ram[0xB3] = 0;
    ram[0x31] = PART[force_stage - 1];
    ram[0x26] |= 1; ram[0x718] = 0xFF; ram[0x410] = 0x0F;
    force_stage = 0;
  }
  if (invincible && playing(ram) && ram[0x63F]) {
    ram[0x63F] = 5;
    if (ram[0x784] < 2) ram[0x784] = 2;   /* counts down by 1 a frame: enemies cannot touch or grab */
  }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; force_stage = 0; }
void game_on_power(uint8_t* ram) { g_ram = ram; force_stage = 0; apply_cheats(); }

static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int lives_get(void) { return infinite_lives; }
static void lives_set(int on) { infinite_lives = on; apply_cheats(); }
static int ammo_get(void) { return infinite_ammo; }
static void ammo_set(int on) { infinite_ammo = on; apply_cheats(); }
static int weapon_get(void) { return 0; }
static void weapon_set(int v) {
  (void)v;
  if (!g_ram || !playing(g_ram)) return;
  memset(g_ram + 0x77D, 9, 4);
  g_ram[0x77C] |= 15;
  if (!(g_ram[0x77B] & 15)) g_ram[0x77B] = 0x88;
}
static int stage_get(void) { return stage_pick; }
static void stage_set(int s) { stage_pick = s < 1 ? 1 : s > 4 ? 4 : s; }
static void start_stage_run(int unused) {
  (void)unused;
  core_power_cycle();               /* calls game_on_power, which clears force_stage */
  force_stage = stage_pick;
  stage_pick = 1;
}
static int score_get(void) {
  int s = 0;
  if (!g_ram || g_ram[0x31] < 9 || g_ram[0x31] > 12 || g_ram[0x787]) return 0;
  for (int i = 0x634; i <= 0x639; i++) s = s * 10 + (g_ram[i] < 10 ? g_ram[i] : 0);
  return s * 10;
}
static void score_set(int v) { (void)v; }

const GameMod game_mods[] = {
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, "Wrogowie nie zabierają energii; w dziurę dalej można wpaść", inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, lives_get, lives_set},
    {"infinite_ammo", "Nieskończona amunicja", MOD_TOGGLE, 0, 1, 1, "Strzałki, pięści i ślizgi się nie kończą", ammo_get, ammo_set},
    {"best_weapon", "Cała broń", MOD_ACTION, 0, 1, 0, "Po 9 strzałek, pięści, superpięści i ślizgów (SELECT wybiera)", weapon_get, weapon_set},
    {"stage", "Część", MOD_STEPPER, 1, 4, 0, "1 hotel, 2 Central Park, 3 dom, 4 finał", stage_get, stage_set},
    {"start_stage", "Zacznij od części", MOD_ACTION, 0, 0, 0, "Nowa gra od części %d", stage_get, start_stage_run},
    {"score", "Wynik", MOD_STAT, 0, 0, 0, 0, score_get, score_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
