/*
 * Excitebike (Nintendo 1984), mapper 0 (NROM) 16K/8K -- the user's dump.
 *
 * RAM:  $03B6 engine temperature ($20 = overheated), $68-$6A clock (min, s, 1/100)
 *       $45 next screen ($10 SAVE, $11 LOAD, 0 while it works), $48 1 = save, 2 = load, $FF = done
 *       designed track: $60-$9F and $05E0-$06DF (what the tape routines $C716/$C726 pick)
 * Game bug: SAVE and LOAD are for the Famicom tape recorder, never sold outside Japan; LOAD
 *       waits for it for ever and only RESET helps. Here both return at once (JSR $C6C8 ->
 *       $C6C7, JSR $C739 -> $C738, each an RTS) and the track goes to battery RAM, which the
 *       app keeps on disk like any battery save.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x03fca8e3u}, {1, 0x2895ee6bu}};
const GameSig game_sig = {0, 16, 8, sig_banks, 2};

const GameOption game_options[] = {
    {"nes_battery", "enabled"},
    {0, 0},
};

#define TAPE_FIX "C1EB?C8:C7+C1F8?39:38+"
static const char MAGIC[4] = {'E', 'B', 'T', '1'};
enum { TAPE = 4 + 0x40 + 0x100 };

static int never_crash, never_overheat, freeze_clock;
static uint8_t tape[TAPE], last48, screen;

static void apply_cheats(void) {
  char codes[128] = TAPE_FIX;
  if (never_crash) strcat(codes, "E05D?95:60+E063?95:60+DC6B?95:60+CEBC?F6:B5+");
  if (never_overheat) strcat(codes, "E3A7?EE:AD+");
  if (freeze_clock) strcat(codes, "DF59?E6:A5+");
  codes[strlen(codes) - 1] = 0;
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  (void)ram; (void)b1; (void)b2;
  uint8_t* bat = core_battery();
  if (bat) memcpy(tape, bat, TAPE);
}
void game_post_frame(uint8_t* ram) {
  uint8_t* bat = core_battery();
  if (bat && ram[0x48] == 0xFF && last48 != 0xFF) {
    if (screen == 0x10) {
      memcpy(bat, MAGIC, 4); memcpy(bat + 4, ram + 0x60, 0x40); memcpy(bat + 0x44, ram + 0x5E0, 0x100);
    } else if (screen == 0x11 && !memcmp(bat, MAGIC, 4)) {
      memcpy(ram + 0x60, bat + 4, 0x40); memcpy(ram + 0x5E0, bat + 0x44, 0x100);
    }
  }
  last48 = ram[0x48];
  if (ram[0x45]) screen = ram[0x45];
}
/* a save state or rewind must not bring back an older tape */
void game_after_load(uint8_t* ram) {
  uint8_t* bat = core_battery();
  if (bat) memcpy(bat, tape, TAPE);
  last48 = ram[0x48];
  screen = ram[0x45];
}
void game_on_power(uint8_t* ram) { (void)ram; last48 = 0xFF; apply_cheats(); }

static int crash_get(void) { return never_crash; }
static void crash_set(int on) { never_crash = on; apply_cheats(); }
static int heat_get(void) { return never_overheat; }
static void heat_set(int on) { never_overheat = on; apply_cheats(); }
static int clock_get(void) { return freeze_clock; }
static void clock_set(int on) { freeze_clock = on; apply_cheats(); }

const GameMod game_mods[] = {
    {"never_crash", "Bez wywrotek", MOD_TOGGLE, 0, 1, 1, 0, crash_get, crash_set},
    {"never_overheat", "Silnik się nie przegrzewa", MOD_TOGGLE, 0, 1, 1, "Turbo (B) bez ograniczeń", heat_get, heat_set},
    {"freeze_clock", "Zatrzymany zegar", MOD_TOGGLE, 0, 1, 1, 0, clock_get, clock_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
