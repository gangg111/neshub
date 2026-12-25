/*
 * Kunio-kun no Nekketsu Soccer League (Japan, Technos 1993), mapper 4 (MMC3) 128K/128K --
 * the user's ROM with the English translation v1.1 (PentarouZero, 2002). The signature uses
 * banks the translation leaves alone (0, 12, 13 and 15), so the Japanese cartridge gets the
 * same module; everything patched below is identical in both.
 *
 * RAM:  $05C1:$05C0$05BF match clock m:ss, $05BE its 20-frame divider (bank 14 $D70A);
 *       all zero = the half is over ($05C2-$05C5: the next clock)
 *       $052E / $052F goals of the left team (player 1) / the other team, BCD (bank 13 $BA83)
 *       players: even index = player 1's team, odd = the other; 0-9 field, 10/11 keepers,
 *       12 = the ball. $0459,Y action ($2D/$3C knocked down)
 * Half length: LDA #2 at $BC18 (bank 11), minutes.
 * Knock-downs: bank 12 $9D65: $B151 finds the victim Y hit by X, strength $1F against $20,
 *       then $9E4A / $9E54 put the loser (or both) down. "steady_players" leaves the
 *       routine for victims 0,2..8 and does not put a player-1 attacker down either; the
 *       detours live in $FE10 (unused $FF in the fixed bank). No foul on such a victim, so
 *       no penalty kick from it.
 * Slowdown: the match runs one step every 3 frames (20 steps = one clock second), but on
 *       a real console more than half of the steps are late and take 4 (measured: 672 on time,
 *       1115 late); with 2x-VBlank all of them take 3, so the clock shows real seconds.
 */
#include <stdio.h>
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0xc83c6b75u}, {12, 0x751f5003u}, {13, 0x1fead89eu}, {15, 0x760d07d8u}};
const GameSig game_sig = {4, 128, 128, sig_banks, 4};

const GameOption game_options[] = {
    {"fceumm_overclocking", "2x-VBlank"},
    {0, 0},
};

static uint8_t* g_ram;
static int freeze_clock, steady, half_minutes = 2;

static void apply_cheats(void) {
  char codes[640] = "";
  if (freeze_clock) strcat(codes, "SZXITNVK+");   /* $D726 DEC $05BF -> LDA */
  if (half_minutes != 2) sprintf(codes + strlen(codes), "BC19?02:%02X+", half_minutes);
  if (steady) strcat(codes,
      /* $9D6D STX $1C, STY $1D -> JMP $FE10 */
      "9D6D?86:4C+9D6E?1C:10+9D6F?84:FE+"
      /* $FE10 STX $1C  STY $1D  CPY #$0A  BCS go  TYA  LSR  BCS go  JMP $9E6A  go: JMP $9D71 */
      "FE10:86+FE11:1C+FE12:84+FE13:1D+FE14:C0+FE15:0A+FE16:B0+FE17:07+FE18:98+FE19:4A+"
      "FE1A:B0+FE1B:03+FE1C:4C+FE1D:6A+FE1E:9E+FE1F:4C+FE20:71+FE21:9D+"
      /* $9E54 LDY $1C, JSR -> JMP $FE22 */
      "9E54?A4:4C+9E55?1C:22+9E56?20:FE+"
      /* $FE22 LDY $1C  TYA  LSR  BCC own  JSR $9E71  own: JMP $9E59 */
      "FE22:A4+FE23:1C+FE24:98+FE25:4A+FE26:90+FE27:03+FE28:20+FE29:71+FE2A:9E+FE2B:4C+FE2C:59+FE2D:9E+");
  size_t n = strlen(codes);
  if (n) codes[n - 1] = 0;
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) { g_ram = ram; (void)b1; (void)b2; }
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int half_get(void) { return half_minutes; }
static void half_set(int n) { half_minutes = n < 1 ? 1 : n > 9 ? 9 : n; apply_cheats(); }
static int freeze_get(void) { return freeze_clock; }
static void freeze_set(int on) { freeze_clock = on; apply_cheats(); }
static int steady_get(void) { return steady; }
static void steady_set(int on) { steady = on; apply_cheats(); }
static int clock_running(void) { return g_ram && (g_ram[0x5C1] | g_ram[0x5C0] | g_ram[0x5BF]); }
static int goal_get(void) { return g_ram ? (g_ram[0x52E] >> 4) * 10 + (g_ram[0x52E] & 15) : 0; }
static void goal_set(int v) {
  if (!v || !clock_running() || g_ram[0x52E] >= 0x99) return;
  int g = goal_get() + 1;
  g_ram[0x52E] = (uint8_t)(g / 10 << 4 | g % 10);
}
static int end_get(void) { return 0; }
static void end_set(int v) {
  if (!v || !clock_running()) return;
  g_ram[0x5C1] = g_ram[0x5C0] = 0; g_ram[0x5BF] = 1;   /* one second left: the game ends it itself */
}

const GameMod game_mods[] = {
    {"steady_players", "Moi zawodnicy nie do przewrócenia", MOD_TOGGLE, 0, 1, 1, 0, steady_get, steady_set},
    {"half_length", "Długość połowy (min)", MOD_STEPPER, 1, 9, 1, 0, half_get, half_set},
    {"freeze_clock", "Zatrzymany zegar", MOD_TOGGLE, 0, 1, 0, 0, freeze_get, freeze_set},
    {"extra_goal", "Dodaj gola", MOD_ACTION, 0, 1, 0, "Drużyna gracza 1 dostaje gola (ma teraz: %d)", goal_get, goal_set},
    {"end_half", "Zakończ połowę", MOD_ACTION, 0, 1, 0, "Zegar przeskoczy na ostatnią sekundę tej połowy", end_get, end_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
