/**
lin 3D Printer Firmware
 *Copyright (c) 2020 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
 *
 *Based on Sprinter and grbl.
 *Copyright (c) 2011 Camiel Gubbels /Erik van der Zalm
 *
 *This program is free software: you can redistribute it and/or modify
 *it under the terms of the GNU General Public License as published by
 *the Free Software Foundation, ANY version 3 of the License, or
 *(at your option) any later version.
 *
 *This program is distributed in the hope that it will be useful,
 *but WITHOUT ANY WARRANTY; without even the implied warranty of
 *MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *GNU General Public License for more details.
 *
 *You should have received a copy of the GNU General Public License
 *along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */
/**
 *DWIN by Creality3D
 */
#include "../../../inc/MarlinConfigPre.h"
#include "../../../inc/MarlinConfig.h"
#if ENABLED(DWIN_CREALITY_LCD)
#include "dwin.h"
#if ENABLED(BED_LEVEL_VISUALIZER)
  #include "bed_level_visualizer.h"
#endif
#include "ui_position.h" //Ui position
#if ANY(AUTO_BED_LEVELING_BILINEAR, AUTO_BED_LEVELING_LINEAR, AUTO_BED_LEVELING_3POINT) && DISABLED(PROBE_MANUALLY)
#define HAS_ONESTEP_LEVELING 1
#endif
#if ANY(BABYSTEPPING, HAS_BED_PROBE, HAS_WORKSPACE_OFFSET)
#define HAS_ZOFFSET_ITEM 1
#endif
#if !HAS_BED_PROBE && ENABLED(BABYSTEPPING)
#define JUST_BABYSTEP 1
#endif
#include <stdio.h>
#include <string.h>
#include "fontutils.h"
#include "../../marlinui.h"
#include "../../../sd/cardreader.h"
#include "../../../MarlinCore.h"
#include "../../../core/serial.h"
#include "../../../core/macros.h"
#include "../../../gcode/queue.h"
#include "../../../module/temperature.h"
#include "../../../module/printcounter.h"
#include "../../../module/motion.h"
#include "../../../module/planner.h"
#if ENABLED(EEPROM_SETTINGS)
#include "../../../module/settings.h"
#endif
#if ENABLED(HOST_ACTION_COMMANDS)
#include "../../../feature/host_actions.h"
#endif
#if HAS_ONESTEP_LEVELING
#include "../../../feature/bedlevel/bedlevel.h"
#endif
#if HAS_BED_PROBE
#include "../../../module/probe.h"
#endif
#include "../../../feature/babystep.h"
#if HAS_FILAMENT_SENSOR
  #include "../../../feature/runout.h"
#endif

#if ENABLED(POWER_LOSS_RECOVERY)
#include "../../../feature/powerloss.h"
#endif

#include "../../../e3v3se/AutoOffset.h"
#include "../../../e3v3se/OctoHost.h"
#if ENABLED(M9001_DRAW_PROTOCOL)
  #include "../../../e3v3se/HostBrowser.h"
#endif
#if ENABLED(M9001_DRAW_PROTOCOL)
  #include "../../../e3v3se/LcdDraw.h"
#endif
#include "../../../e3v3se/PLRSettings.h"

// #include <QRCodeGenerator.h>

#ifndef MACHINE_SIZE
#define MACHINE_SIZE STRINGIFY(X_BED_SIZE) "x" STRINGIFY(Y_BED_SIZE) "x" STRINGIFY(Z_MAX_POS)
#endif
#ifndef CORP_WEBSITE
#define CORP_WEBSITE WEBSITE_URL
#endif

#define CORP_WEBSITE_C "github.com/navaismo"
#define CORP_WEBSITE_E "github.com/navaismo"
#define PAUSE_HEAT
#define CHECKFILAMENT true

#define USE_STRING_HEADINGS
// #define USE_STRING_TITLES

#define DWIN_FONT_MENU font8x16
#define DWIN_FONT_STAT font10x20
#define DWIN_FONT_HEAD font10x20
#define DWIN_MIDDLE_FONT_STAT font8x16
#define MENU_CHAR_LIMIT 24

// Print speed limit
#define MIN_PRINT_SPEED 10
#define MAX_PRINT_SPEED 999

// Feedspeed limit (max feedspeed = DEFAULT_MAX_FEEDRATE *2)
#define MIN_MAXFEEDSPEED 1
#define MIN_MAXACCELERATION 1
#define MIN_MAXJERK 0.1
#define MIN_STEP 1

#define FEEDRATE_E (60)

// Minimum unit (0.1) : multiple (10)
#define UNITFDIGITS 1
#define MINUNITMULT pow(10, UNITFDIGITS)

#define ENCODER_WAIT_MS 20
#define DWIN_VAR_UPDATE_INTERVAL 1024
#define DACAI_VAR_UPDATE_INTERVAL 4048
#define HEAT_ANIMATION_FLASH 150                   // Heating animation refresh
#define DWIN_SCROLL_UPDATE_INTERVAL SEC_TO_MS(0.5) // Rock 20210819
#define DWIN_REMAIN_TIME_UPDATE_INTERVAL SEC_TO_MS(20)

#define PRINT_SET_OFFSET 4 // Rock 20211115
#define TEMP_SET_OFFSET 2  // Rock 20211115
#define PID_VALUE_OFFSET 10
#if ENABLED(DWIN_CREALITY_480_LCD)
#define JPN_OFFSET -13                           // Rock 20211115
constexpr uint16_t TROWS = 6, MROWS = TROWS - 1, // Total rows, and other-than-Back
    TITLE_HEIGHT = 30,                           // Title bar height
    MLINE = 53,                                  // Menu line height
    LBLX = 58,                                   // Menu item label X
    MENU_CHR_W = 8, STAT_CHR_W = 10;
#define MBASE(L) (49 + MLINE * (L))
#elif ENABLED(DWIN_CREALITY_320_LCD)
#define JPN_OFFSET -5 // Rock 20211115
constexpr uint16_t TROWS = 6, MROWS = TROWS - 1, // Total rows, and other-than-Back
    TITLE_HEIGHT = 24,                           // Title bar height
    MLINE = 36,                                  // Menu line height
    LBLX = 42,                                   // Menu item label X
    MENU_CHR_W = 8, STAT_CHR_W = 10,
                   MROWS2 = 6;
#define MBASE(L) (34 + MLINE * (L))
#endif

#define font_offset 19
#define BABY_Z_VAR TERN(HAS_BED_PROBE, probe.offset.z, dwin_zoffset)

char shift_name[101];
char current_file_name[30];
#if HAS_MEDIA
static char *print_name = card.longest_filename();
static uint8_t print_len_name = strlen(print_name);
#endif
int8_t shift_amt;  // = 0
millis_t shift_ms; // = 0
static uint8_t left_move_index = 0;

bool isPaused = false;

// bool qrShown = false;
#if ENABLED(PREHEAT_ALERT)
  static bool preheat_flag = false;
  static celsius_t preheat_hotend_target = 0, preheat_bed_target = 0;
  static uint8_t preheat_beep_phase = 0;
  static millis_t preheat_beep_ms = 0;
#endif



/* Value Init */
HMI_value_t HMI_ValueStruct;
HMI_Flag_t HMI_flag{0};
bool reset_flag = false;
millis_t dwin_heat_time = 0;
uint8_t G29_level_num = 0; // Record how many points g29 has been leveled to determine whether g29 is leveled normally.
bool end_flag = false;     // Prevent repeated refresh of curve completion instructions
enum DC_language current_language;
volatile uint8_t checkkey = 0;
// 0 Without interruption, 1 runout filament paused 2 remove card pause
static bool temp_remove_card_flag = false, temp_cutting_line_flag = false /*,temp wifi print flag=false*/;


bool hasThumbnail = false;
bool OctoRefresh = false;
    
typedef struct
{
  uint8_t now, last;
  void set(uint8_t v) { now = last = v; }
  void reset() { set(0); }
  bool changed()
  {
    bool c = (now != last);
    if (c)
      last = now;
    return c;
  }
  bool dec()
  {
    if (now)
      now--;
    return changed();
  }
  bool inc(uint8_t v)
  {
    if (now < (v - 1))
      now++;
    else
      now = (v - 1);
    return changed();
  }
} select_t;

#if HAS_MEDIA
typedef struct
{
  char filename[FILENAME_LENGTH];
  char longfilename[LONG_FILENAME_BYTES];
} PrintFile_InfoTypeDef;
#endif

select_t select_page{0}, select_file{0}, select_print{0}, select_prepare{0}, select_control{0}, select_axis{0}, select_temp{0}, select_motion{0}, select_tune{0}, select_advset{0}, select_PLA{0}, select_ABS{0}, select_TPU{0},  select_PETG{0},  
        select_speed{0}, select_acc{0}, select_jerk{0}, select_step{0}, 
        select_input_shaping{0}, 
        select_skew{0}, 
        select_cextr{0}, 
        select_display{0}, 
        select_item{0}, select_language{0}, select_hm_set_pid{0}, select_set_pid{0}, select_level{0}, select_show_pic{0};


uint8_t index_file = MROWS,
        index_prepare = MROWS,
        index_control = MROWS,
        index_leveling = MROWS,
        index_tune = MROWS,
        index_advset = MROWS,
        index_language = MROWS + 2,
        index_temp = MROWS,
        index_pid = MROWS,
        index_select = 0;
bool dwin_abort_flag = false; // Flag to reset feedrate, return to Home

#if ENABLED(DWIN_PRINT_DONE_SOUND)
  namespace PrintDoneSound {
    bool enabled = false; // Completion alert is independent of encoder clicks.
    static uint8_t phase = 0;
    static millis_t deadline = 0;

    void cancel() {
      #if PIN_EXISTS(BEEPER)
        if (phase) WRITE(BEEPER_PIN, LOW);
      #endif
      phase = 0;
    }

    void start() {
      if (!enabled || phase) return;
      phase = 6;
      deadline = millis();
    }

    void tick() {
      if (!enabled) { cancel(); return; }
      if (!phase || PENDING(millis(), deadline)) return;
      // Fixed-frequency confirmation: short, short, long (80 / 80 / 240 ms),
      // with 80 ms gaps. No delays, tone queue, samples or serial traffic.
      const bool sounding = !(phase & 1);
      #if PIN_EXISTS(BEEPER)
        WRITE(BEEPER_PIN, sounding ? HIGH : LOW);
      #endif
      deadline = millis() + (phase == 2 ? 240 : 80);
      --phase;
    }
  }
#endif

constexpr float default_max_feedrate[] = DEFAULT_MAX_FEEDRATE;

#if ALL(SKEW_CORRECTION, DWIN_SKEW_MENU)
  float xyskew_d_ac = XY_DIAG_AC,
        xyskew_d_bd = XY_DIAG_BD,
        xyskew_s_ad = XY_SIDE_AD,
        skew_factor = 0.0f;
#endif
constexpr float default_max_acceleration[] = DEFAULT_MAX_ACCELERATION;

#if HAS_CLASSIC_JERK
constexpr float default_max_jerk[] = {DEFAULT_XJERK, DEFAULT_YJERK, DEFAULT_ZJERK, DEFAULT_EJERK};
#endif

uint8_t Cloud_Progress_Bar = 0; // The cloud prints the transmitted progress bar data

float default_nozzle_ptemp = DEFAULT_KP;
float default_nozzle_itemp = DEFAULT_KI;
float default_nozzle_dtemp = DEFAULT_KD;

float default_hotbed_ptemp = DEFAULT_BED_KP;
float default_hotbed_itemp = DEFAULT_BED_KI;
float default_hotbed_dtemp = DEFAULT_BED_KD;
uint16_t auto_bed_pid = 100, auto_nozzle_pid = 260;

#if ENABLED(PAUSE_HEAT)
#if ENABLED(HAS_HOTEND)
uint16_t resume_hotend_temp = 0;
#endif
#if ENABLED(HAS_HEATED_BED)
uint16_t resume_bed_temp = 0;
#endif
#endif

#if HAS_ZOFFSET_ITEM
float dwin_zoffset = 0, last_zoffset = 0;
float dwin_zoffset_edit = 0, last_zoffset_edit = 0, temp_zoffset_single = 0; // The leveling value before adjustment of the current point;
#endif

int16_t temphot = 0;
uint8_t afterprobe_fan0_speed = 0;
bool home_flag = false;
bool G29_flag = false;

#if ENABLED(DWIN_ZHOME_MENU)
  uint8_t CZ_AFTER_HOMING = Z_AFTER_HOMING;
#endif

#define DWIN_BOOT_STEP_EEPROM_ADDRESS 0x01 // Set up boot steps
#define DWIN_LANGUAGE_EEPROM_ADDRESS 0x02  // Between 0x01 and 0x63 (EEPROM_OFFSET-1)
#define DWIN_AUTO_BED_EEPROM_ADDRESS 0x03  // Hot bed automatic pid target value
#define DWIN_AUTO_NOZZ_EEPROM_ADDRESS 0x05 // Nozzle automatic pid target value

void Draw_Leveling_Highlight(const bool sel)
{
  HMI_flag.select_flag = sel;
  const uint16_t c1 = sel ? Button_Select_Color : Color_Bg_Black,
                 c2 = sel ? Color_Bg_Black : Button_Select_Color;
  // DWIN_Draw_Rectangle(0, c1, 25, 306, 126, 345);
  // DWIN_Draw_Rectangle(0, c1, 24, 305, 127, 346);
  DWIN_Draw_Rectangle(0, c1, BUTTON_EDIT_X, BUTTON_EDIT_Y, BUTTON_EDIT_X + BUTTON_W - 1, BUTTON_OK_Y + BUTTON_H - 1);
  DWIN_Draw_Rectangle(0, c1, BUTTON_EDIT_X - 1, BUTTON_EDIT_Y - 1, BUTTON_EDIT_X + BUTTON_W, BUTTON_EDIT_Y + BUTTON_H);
  // DWIN_Draw_Rectangle(0, c2, 146, 306, 246, 345);
  // DWIN_Draw_Rectangle(0, c2, 145, 305, 247, 346);
  DWIN_Draw_Rectangle(0, c2, BUTTON_OK_X, BUTTON_OK_Y, BUTTON_OK_X + BUTTON_W - 1, BUTTON_OK_Y + BUTTON_H - 1);
  DWIN_Draw_Rectangle(0, c2, BUTTON_OK_X - 1, BUTTON_OK_Y - 1, BUTTON_OK_X + BUTTON_W, BUTTON_OK_Y + BUTTON_H);
}
// RUN_AND_WAIT_GCODE_CMD("M24", true);
// pause_resume_feedstock(FEEDING_DEF_DISTANCE,FEEDING_DEF_SPEED);
static void pause_resume_feedstock(uint16_t _distance, uint16_t _feedRate)
{
  char cmd[20], str_1[16];
  motion.position[E_AXIS] += _distance;
  motion.goto_current_position(feedRate_t(_feedRate));
  motion.position[E_AXIS] -= _distance;
  memset(cmd, 0, sizeof(cmd));
  sprintf_P(cmd, PSTR("G92.9E%s"), dtostrf(motion.position[E_AXIS], 1, 3, str_1));
  gcode.process_subcommands_now(cmd);
  memset(cmd, 0, sizeof(cmd));
  // Resume the feedrate
  sprintf_P(cmd, PSTR("G1 F%d"), int(MMS_TO_MMM(motion.feedrate_mm_s) + 0.5f));
  gcode.process_subcommands_now(cmd);
}

void In_out_feedtock_level(uint16_t _distance, uint16_t _feedRate, bool dir)
{
  char cmd[20]; //str_1[16];
  const float olde = motion.position.e;
  if (dir)
  {
    motion.position.e += _distance;
    motion.goto_current_position(feedRate_t(_feedRate));
  }
  else // Withdraw
  {
    motion.position.e -= _distance;
    motion.goto_current_position(feedRate_t(_feedRate));
  }
  motion.position.e = olde;
  planner.set_e_position_mm(olde);
  planner.synchronize();
  sprintf_P(cmd, PSTR("G1 F%s"), getStr(motion.feedrate_mm_s)); // Set original speed
  gcode.process_subcommands_now(cmd);
}

void In_out_feedtock(uint16_t _distance, uint16_t _feedRate, bool dir)
{
  char cmd[20]; //str_1[16];
  float olde = motion.position.e, differ_value = 0;
  if (motion.position.e < _distance)
    differ_value = (_distance - motion.position.e);
  else
    differ_value = 0;
  if (dir)
  {
    motion.position.e += _distance;
    motion.goto_current_position(feedRate_t(_feedRate));
  }
  else // Withdraw
  {
    if (differ_value)
    {
      motion.position.e += differ_value;
      motion.goto_current_position(feedRate_t(FEEDING_DEF_SPEED)); // The speed is too fast and there is noise
      planner.synchronize();
    }
    motion.position.e -= _distance;
    motion.goto_current_position(feedRate_t(_feedRate));
  }
  motion.position.e = olde;
  planner.set_e_position_mm(olde);
  planner.synchronize();
  sprintf_P(cmd, PSTR("G1 F%s"), getStr(motion.feedrate_mm_s)); // Set original speed
  gcode.process_subcommands_now(cmd);
  // RUN_AND_WAIT_GCODE_CMD(cmd, true);                  //Rock_20230821
}
/*
0 Automatic return: Preparation->Automatic return --->Heat to 260℃--"A pop-up box prompts that the material is being returned --->
            E-axis feeds 15mm---> E-axis withdraws 90mm---》A pop-up window prompts to manually remove the material and cool it to 140℃----》
           The window returns to the preparation page
1 Automatic feeding: Preparation -> Automatic feeding ---> First heat to 240℃--》The pop-up box prompts to manually insert the material (oblique mouth 45°) and press
           ----> Click OK ---> E-axis feeds 90mm ----》 The window returns to the preparation page and cools down to 140℃
*/
static void Auto_in_out_feedstock(bool dir) // 0 returns material, 1 feeds
{
  if (dir) // Feed
  {
    Popup_Window_Feedstork_Tip(1); // Feeding tips
    // show
    SET_HOTEND_TEMP(FEED_TEMPERATURE, 0); // First heat to 240℃
    WAIT_HOTEND_TEMP(60 * 5 * 1000, 5);   // Wait for the nozzle temperature to reach the set value
    Popup_Window_Feedstork_Finish(1);     // Feed confirmation
    HMI_flag.Auto_inout_end_flag = true;
    checkkey = AUTO_IN_FEEDSTOCK;
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 79, 264); // OK button
    // Return to preparation page
  }
  else // Return material
  {
    Popup_Window_Feedstork_Tip(0);                                    // Return tips
    SET_HOTEND_TEMP(EXIT_TEMPERATURE, 0);                             // First heat to 260℃
    WAIT_HOTEND_TEMP(60 * 5 * 1000, 5);                               // Wait for the nozzle temperature to reach the set value
    In_out_feedtock(FEEDING_DEF_DISTANCE_1, FEEDING_DEF_SPEED, true); // Feed 15mm
    In_out_feedtock(IN_DEF_DISTANCE, FEEDING_DEF_SPEED / 2, false);   // Withdraw 90mm
    Popup_Window_Feedstork_Finish(0);                                 // Return confirmation
    HMI_flag.Auto_inout_end_flag = true;
    checkkey = AUTO_OUT_FEEDSTOCK;
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 79, 264); // OK button
    SET_HOTEND_TEMP(STOP_TEMPERATURE, 0);                                    // Cool down to 140℃
    // WAIT_HOTEND_TEMP(60 *5 *1000, 5); //Wait for the nozzle temperature to reach the set value
  }
}

#if ENABLED(PREHEAT_ALERT)
  static void Cancel_Preheat_Alert() {
    preheat_flag = false;
    #if PIN_EXISTS(BEEPER)
      if (preheat_beep_phase) WRITE(BEEPER_PIN, LOW);
    #endif
    preheat_beep_phase = 0;
  }

  static void Start_Preheat_Alert() {
    Cancel_Preheat_Alert();
    // Capture the applied targets, including any limits enforced by Temperature.
    preheat_hotend_target = TERN(HAS_HOTEND, thermalManager.degTargetHotend(0), 0);
    preheat_bed_target = TERN(HAS_HEATED_BED, thermalManager.degTargetBed(), 0);
    preheat_flag = preheat_hotend_target > 0 || preheat_bed_target > 0;
  }

  static void Preheat_alert() {
    if (!preheat_flag && !preheat_beep_phase) return;

    if (marlin.printingIsActive() || marlin.printingIsPaused() || HMI_flag.cloud_printing_flag
        || preheat_hotend_target != TERN(HAS_HOTEND, thermalManager.degTargetHotend(0), 0)
        || preheat_bed_target != TERN(HAS_HEATED_BED, thermalManager.degTargetBed(), 0)) {
      Cancel_Preheat_Alert();
      return;
    }

    const millis_t ms = millis();
    if (preheat_flag) {
      #if HAS_HOTEND
        if (preheat_hotend_target > 0 && thermalManager.degHotend(0) < preheat_hotend_target) return;
      #endif
      #if HAS_HEATED_BED
        if (preheat_bed_target > 0 && thermalManager.degBed() < preheat_bed_target) return;
      #endif
      preheat_flag = false;
      preheat_beep_phase = 6; // Three 200 ms beeps, separated by 200 ms pauses.
      preheat_beep_ms = ms;
    }

    if (preheat_beep_phase && ELAPSED(ms, preheat_beep_ms)) {
      #if PIN_EXISTS(BEEPER)
        WRITE(BEEPER_PIN, (preheat_beep_phase & 1) ? LOW : HIGH);
      #endif
      --preheat_beep_phase;
      preheat_beep_ms = ms + 200;
    }
  }
#endif

#if ENABLED(DWIN_CUSTOM_EXTRUDE)
    // Custom Extrude Process
    static void Custom_Extrude_Process(uint16_t temp, uint16_t length) // Extrude material based on user temp & length
    {
      HMI_flag.Refresh_bottom_flag = false;
      char str[25]; // Sufficient buffer for string and number
      snprintf(str, sizeof(str), "Extruding %u mm", length);
      Popup_Window_Feedstork_Tip(1); // Feeding tips
      // SERIAL_ECHOLNPGM("Extruding: ", str);
      // SERIAL_ECHOLNPGM("CurrTEMP: ", thermalManager.degHotend(0));
      // SERIAL_ECHOLNPGM("TargetTEMP: ", temp);
      // SERIAL_ECHOLNPGM("Length: ", length);
      // SERIAL_ECHOLNPGM("Termal Temp", thermalManager.degTargetHotend(0));
      SET_HOTEND_TEMP(temp, 0);           // First heat to Target Temp
      WAIT_HOTEND_TEMP(60 * 5 * 1000, 3); // Wait until the hotend temperature reaches the target temperature

      delay(1000);                                                                          // Wait for 1s
      Clear_Title_Bar();                                                                    // Clear title bar
      DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_Red, Color_Bg_Blue, 10, 4, str); // Draw title

      In_out_feedtock(length, FEEDING_DEF_SPEED, true);                        // Feed material
      delay(1000);                                                             // Wait for 1s
      Clear_Title_Bar();                                                       // Clear title bar
      Popup_Window_Feedstork_Finish(1);                                        // Feed confirmation
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 79, 264); // OK button

      SET_HOTEND_TEMP(STOP_TEMPERATURE, 0); // Cool down to 140℃
      checkkey = M117Info;
    }
#endif    



#if ENABLED(OCTOPRINT_PLUGIN)
  #if DISABLED(M9001_DRAW_PROTOCOL)
  uint16_t OctoImageLine[OctoIMAGE_WIDTH];
  #endif
  //vars to scroll title when octoprinting
  uint8_t scrollOffset = 0;
  millis_t lastScrollTime = 0;
  const int scrollDelay2 = 250; // this to move chars
  char visibleText[31] = {0};

  //clear the image map to black
  #if DISABLED(M9001_DRAW_PROTOCOL)
  void initializeImageMap() {
    memset(OctoImageLine, 0, sizeof(OctoImageLine));
    //SERIAL_ECHOLN("OctoImageLine initialized to 0:");
  }

  #endif

  // Function to create a shortened filename without extension
  void octo_make_name_without_ext(char *dst, char *src, size_t maxlen = MENU_CHAR_LIMIT)
  {    
    size_t pos = strlen(src); // index of ending nul
    // For files, remove the extension
    // which may be .gcode, .gco, or .g
      while (pos && src[pos] != '.')
        pos--; // find last '.' (stop at 0)

    size_t len = pos; // nul or '.'
    if (len > maxlen)
    {                     // Keep the name short
      pos = len = maxlen; // move nul down
      dst[--pos] = '.';   // insert dots
      dst[--pos] = '.';
      dst[--pos] = '.';
    }

    dst[len] = '\0'; // end it

    // Copy down to 0
    while (pos--)
      dst[pos] = src[pos];
  }

  // Draw the octoprint title
  void Draw_OctoTitle(const char *const title)
  {
    char* nTitle = const_cast<char*>(title);
    octo_make_name_without_ext(shift_name, nTitle, sizeof(shift_name) - 1); // Copy to bounded buffer
    DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_Yellow, Color_Bg_Black, 4, 4, shift_name);
  }

  //scroll title name
  void octoUpdateScroll() {
      if (strlen(shift_name) <= 30) return; // No need to update if filename is less than 30chars

      const uint8_t maxOffset = strlen(shift_name) - 30;
      const millis_t currentTime = millis(); // check interval
      if (currentTime - lastScrollTime >= scrollDelay2) {
          lastScrollTime = currentTime;
          
          Clear_Title_Bar(); //clear title bar to avoid ghosting text
          strncpy(visibleText, shift_name + scrollOffset, 30); // copy the text to shift left
          visibleText[30] = '\0';
          // Draw the string
          DWIN_Draw_String(false, false, DWIN_FONT_HEAD, TERN(M9001_DRAW_PROTOCOL, HostPrint::title_color(), Color_Yellow), Color_Bg_Black, 4, 4, visibleText);
          
          // Inc and reset
          scrollOffset++;
          if (scrollOffset > maxOffset) {
              scrollOffset = 0;  // Restart
          }
      }
  }

#endif

/*Get the specified g file information *short_file_name: short file name *file: file information pointer Return value*/
#if HAS_MEDIA
void get_file_info(char *short_file_name, PrintFile_InfoTypeDef *file)
{
  if (!card.isMounted())
  {
    return;
  }
  // Get root directory
  card.getWorkDirName();
  if (card.filename[0] != '/')
  {
    card.cdup();
  }
  // Select file
  card.selectFileByName(short_file_name);
  // Get gcode file information
  strcpy(file->filename, card.filename);
  strcpy(file->longfilename, card.longFilename);
}
#endif


inline bool HMI_IsJapanese() { return HMI_flag.language == DACAI_JAPANESE; }

void HMI_SetLanguageCache()
{
  // DWIN_JPG_CacheTo1(HMI_IsJapanese() ? Language_Chinese : Language_English);
}

void HMI_ResetLanguage()
{
  HMI_flag.language = Language_Max;
  HMI_flag.boot_step = Set_language;
  Save_Boot_Step_Value(); // Save boot steps
  BL24CXX::write(DWIN_LANGUAGE_EEPROM_ADDRESS, (uint8_t *)&HMI_flag.language, sizeof(HMI_flag.language));
  HMI_SetLanguageCache();
}
static void __attribute__((unused)) HMI_ResetDevice()
{
  // uint8_t current_device = DEVICE_UNKNOWN; //Add this way temporarily
  // BL24CXX::write(LASER_FDM_ADDR, (uint8_t *)&current_device, 1);
}
static void Read_Boot_Step_Value()
{
  // SERIAL_ECHOLNPGM(" >>> Read_Boot_Step_Value");
#if ENABLED(EEPROM_SETTINGS) && ENABLED(IIC_BL24CXX_EEPROM)
  // First read the value of hmi flag.boot step to determine whether booting is required.
  BL24CXX::read(DWIN_BOOT_STEP_EEPROM_ADDRESS, (uint8_t *)&HMI_flag.boot_step, sizeof(HMI_flag.boot_step));
  // Read language configuration items
  BL24CXX::read(DWIN_LANGUAGE_EEPROM_ADDRESS, (uint8_t *)&HMI_flag.language, sizeof(HMI_flag.language));
#endif
  // SERIAL_ECHOLNPGM(" HMI_flag.boot_step: ", HMI_flag.boot_step);
  // SERIAL_ECHOLNPGM(" HMI_flag.language: ", HMI_flag.language);
  if (HMI_flag.boot_step != Boot_Step_Max)
  {
    HMI_flag.Need_boot_flag = true; // Requires booting
    HMI_flag.boot_step = Set_language;
    HMI_flag.language = English;
  }
  else
  {
    HMI_flag.Need_boot_flag = false; // No boot required
    HMI_StartFrame(true);            // Jump to the main interface
  }
}

void Save_Boot_Step_Value()
{
  // SERIAL_ECHOLNPGM(" >>> Save_Boot_Step_Value");
  // SERIAL_ECHOLNPGM(" HMI_flag.boot_step: ", HMI_flag.boot_step);
#if ENABLED(EEPROM_SETTINGS) && ENABLED(IIC_BL24CXX_EEPROM)

  BL24CXX::write(DWIN_BOOT_STEP_EEPROM_ADDRESS, (uint8_t *)&HMI_flag.boot_step, sizeof(HMI_flag.boot_step));
  // SERIAL_ECHOLNPGM(" Saved HMI_flag.boot_step to EEPROM ", HMI_flag.boot_step);
#endif
}
static void Read_Auto_PID_Value()
{
  BL24CXX::read(DWIN_AUTO_BED_EEPROM_ADDRESS, (uint8_t *)&HMI_ValueStruct.Auto_PID_Value + 2, sizeof(HMI_ValueStruct.Auto_PID_Value[1]));
  BL24CXX::read(DWIN_AUTO_NOZZ_EEPROM_ADDRESS, (uint8_t *)&HMI_ValueStruct.Auto_PID_Value + 4, sizeof(HMI_ValueStruct.Auto_PID_Value[2]));
  LIMIT(HMI_ValueStruct.Auto_PID_Value[1], 60, BED_MAX_TARGET);
  LIMIT(HMI_ValueStruct.Auto_PID_Value[2], 100, thermalManager.hotend_max_target(0));
}
static void Save_Auto_PID_Value()
{
  BL24CXX::write(DWIN_AUTO_BED_EEPROM_ADDRESS, (uint8_t *)&HMI_ValueStruct.Auto_PID_Value + 2, sizeof(HMI_ValueStruct.Auto_PID_Value[1]));
  BL24CXX::write(DWIN_AUTO_NOZZ_EEPROM_ADDRESS, (uint8_t *)&HMI_ValueStruct.Auto_PID_Value + 4, sizeof(HMI_ValueStruct.Auto_PID_Value[2]));
}

void HMI_SetLanguage()
{
  // rock_901122 Solve the problem of language confusion when powering on for the first time
  // if(HMI_flag.language > Portuguese)
  reset_flag = true;
  if (HMI_flag.Need_boot_flag || (HMI_flag.language < Chinese) || (HMI_flag.language >= Language_Max))
  {
    // Draw_Mid_Status_Area(true); //rock_20230529
    HMI_flag.language = English;
    select_language.reset();
    index_language = MROWS + 1;
    Draw_Poweron_Select_language();
    checkkey = Poweron_select_language;
  }
  else
  {
    // Hmi start frame(true);
  }
  // Hmi set language cache();
}

static uint8_t Move_Language(uint8_t curr_language)
{
  switch (curr_language)
  {
  case Chinese:
    curr_language = English;
    break;

  case English:
    curr_language = German;
    break;

  case German:
    curr_language = Russian;
    break;

  case Russian:
    curr_language = French;
    break;

  case French:
    curr_language = Turkish;
    break;

  case Turkish:
    curr_language = Spanish;
    break;

  case Spanish:
    curr_language = Italian;
    break;

  case Italian:
    curr_language = Portuguese;
    break;

  case Portuguese:
    curr_language = Japanese;
    break;

  case Japanese:
    curr_language = Korean;
    break;
  case Korean:
    curr_language = Chinese;
    break;

  default:
    curr_language = English;
    break;
  }
  return curr_language;
}

void HMI_ToggleLanguage()
{
  HMI_flag.language = Move_Language(HMI_flag.language);
  // SERIAL_ECHOLNPGM("HMI_flag.language=: ", HMI_flag.language);
// HMI_flag.language = HMI_IsJapanese() ? DWIN_ENGLISH : DACAI_JAPANESE;

// Hmi set language cache();
#if ENABLED(EEPROM_SETTINGS) && ENABLED(IIC_BL24CXX_EEPROM)
  BL24CXX::write(DWIN_LANGUAGE_EEPROM_ADDRESS, (uint8_t *)&HMI_flag.language, sizeof(HMI_flag.language));
#endif
}

// Show title in print
static void Show_JPN_print_title(void)
{
  if (HMI_flag.language < Language_Max)
  {
    Clear_Title_Bar();
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Printing, TITLE_X, TITLE_Y);
  }
}

static void Show_JPN_pause_title(void)
{
  if (HMI_flag.language < Language_Max)
  {
    Clear_Title_Bar();
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Pausing, TITLE_X, TITLE_Y);
  }
}

#if ENABLED(SHOW_GRID_VALUES) //

void DWIN_Draw_Z_Offset_Float(uint8_t size, uint16_t color, uint16_t bcolor, uint8_t iNum, uint8_t fNum, uint16_t x, uint16_t y, long value)
{
#if ENABLED(COMPACT_GRID_VALUES)
  char valueStr[48] = "\0";
  if (value < 0)
  {
    DWIN_Draw_String(false, true, font6x12, bcolor == Color_Bg_Black ? Color_Blue : color, bcolor, x + 5, y, F("-")); // draw minus sign above
    value *= -1;
  }
  else
  {
    DWIN_Draw_String(false, true, font6x12, bcolor == Color_Bg_Black ? Color_Red : color, bcolor, x + 5, y, F("+")); // draw plus sign above
  }
  if (value < 100)
  {
    sprintf_P(valueStr, ".%02d", static_cast<int>(value & 0xFF));
  }
  else
  {
    sprintf_P(valueStr, "%d.%d", static_cast<int>((value & 0xFF) / 100), static_cast<int>(((value & 0xFF) % 100) / 10));
  }
  DWIN_Draw_String(false, true, size, color, bcolor, x, y + 8, F(valueStr));
#else  // COMPACT_GRID_VALUES
  if (value < 0)
  {
    DWIN_Draw_FloatValue(true, true, 0, size, color, bcolor, iNum, fNum, x + 1, y, -value);
    DWIN_Draw_String(false, true, font6x12, color, bcolor, x, y, F("-"));
  }
  else
  {
    DWIN_Draw_FloatValue(true, true, 0, size, color, bcolor, iNum, fNum, x, y, value);
  }
#endif // COMPACT_GRID_VALUES
}
#endif
void DWIN_Draw_Signed_Float(uint8_t size, uint16_t bColor, uint8_t iNum, uint8_t fNum, uint16_t x, uint16_t y, long value, uint16_t color)
{
  if (value < 0)
  {
    DWIN_Draw_FloatValue(true, true, 0, size, color, bColor, iNum, fNum, x, y + 2, -value);
    DWIN_Draw_String(false, true, font6x12, color, bColor, x + 2, y + 2, F("-"));
  }
  else
  {
    DWIN_Draw_FloatValue(true, true, 0, size, color, bColor, iNum, fNum, x, y + 2, value);
    DWIN_Draw_String(false, true, font6x12, color, bColor, x + 2, y + 2, F(""));
  }
}
void DWIN_Draw_Signed_Float_Temp(uint8_t size, uint16_t bColor, uint8_t iNum, uint8_t fNum, uint16_t x, uint16_t y, long value)
{
  if (value < 0)
  {
    DWIN_Draw_FloatValue(true, true, 0, size, Color_Cyan, bColor, iNum, fNum, x, y + 2, -value);
    DWIN_Draw_String(false, true, font6x12, Color_Cyan, bColor, x + 2, y + 2, F("-"));
  }
  else
  {
    DWIN_Draw_FloatValue(true, true, 0, size, Color_Cyan, bColor, iNum, fNum, x, y + 2, value);
    DWIN_Draw_String(false, true, font6x12, Color_Cyan, bColor, x + 2, y + 2, F(""));
  }
}
void ICON_Print()
{
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Pausing, TITLE_X, TITLE_Y);
  if (select_page.now == 0)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Print_1, ICON_PRINT_X, ICON_PRINT_Y);
    // DWIN_Draw_Rectangle(0, Color_White, ICON_PRINT_X, ICON_PRINT_Y, ICON_PRINT_X + ICON_W, ICON_PRINT_Y + ICON_H);
    if (HMI_flag.language < Language_Max)
    {
      // rock_j print 1
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Print_1, WORD_PRINT_X, WORD_PRINT_Y);
    }
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Print_0, ICON_PRINT_X, ICON_PRINT_Y);
    if (HMI_flag.language < Language_Max)
    {
      // rock_j print 0
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Print_0, WORD_PRINT_X, WORD_PRINT_Y);
    }
  }
#endif
}

void ICON_Prepare()
{
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (select_page.now == 1)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Prepare_1, ICON_PREPARE_X, ICON_PREPARE_Y);
    // DWIN_Draw_Rectangle(0, Color_White, ICON_PREPARE_X, ICON_PREPARE_Y, ICON_PREPARE_X + ICON_W, ICON_PREPARE_Y + ICON_H);
    if (HMI_flag.language < Language_Max)
    {
      // DWIN_Frame_AreaCopy(1, 31, 447, 58, 460, 186, 201);
      // rock_j prepare 1
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Prepare_1, WORD_PREPARE_X, WORD_PREPARE_Y);
    }
    else
    {
      DWIN_Frame_AreaCopy(1, 13, 239, 55, 241, 117, 109);
    }
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Prepare_0, ICON_PREPARE_X, ICON_PREPARE_Y);
    if (HMI_flag.language < Language_Max)
    {
      // DWIN_Frame_AreaCopy(1, 31, 405, 58, 420, 186, 201);
      // rock_j prepare 0
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Prepare_0, WORD_PREPARE_X, WORD_PREPARE_Y);
    }
    else
    {
      DWIN_Frame_AreaCopy(1, 13, 203, 55, 205, 117, 109);
    }
  }
#endif
}

void ICON_Control()
{
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (select_page.now == 2)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Control_1, ICON_CONTROL_X, ICON_CONTROL_Y);
    // DWIN_Draw_Rectangle(0, Color_White, ICON_CONTROL_X, ICON_CONTROL_Y, ICON_CONTROL_X + ICON_W, ICON_CONTROL_Y + ICON_H);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Control_1, WORD_CONTROL_X, WORD_CONTROL_Y);
    }
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Control_0, ICON_CONTROL_X, ICON_CONTROL_Y);
    if (HMI_flag.language < Language_Max)
    {
      // rock_j control 0
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Control_0, WORD_CONTROL_X, WORD_CONTROL_Y);
    }
    else
    {
      DWIN_Frame_AreaCopy(1, 56, 203, 88, 205, 32, 195);
    }
  }
#endif
}

void ICON_StartInfo(bool show)
{
  if (show)
  {
    // DWIN_ICON_Not_Filter_Show(ICON, ICON_Info_1, 145, 246);
    DWIN_Draw_Rectangle(0, Color_White, 145, 246, 254, 345);
    if (HMI_flag.language < Language_Max)
    {
      // Rock j
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Info_1, 150, 318);
    }
    else
    {
      DWIN_Frame_AreaCopy(1, 132, 451, 159, 466, 186, 318);
    }
  }
  else
  {
    // DWIN_ICON_Not_Filter_Show(ICON, ICON_Info_0, 145, 246);
    if (HMI_flag.language < Language_Max)
    {
      // DWIN_Frame_AreaCopy(1, 91, 405, 118, 420, 186, 318);
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Info_0, 150, 318);
    }
    else
    {
      DWIN_Frame_AreaCopy(1, 132, 423, 159, 435, 186, 318);
    }
  }
}
void Draw_Menu_Line_UP(uint8_t line, uint8_t icon, uint8_t picID, bool more)
{
  // Draw_Menu_Item(line, icon, picID, more);
  if (picID)
    DWIN_ICON_Show(HMI_flag.language, picID, 60, MBASE(line) + JPN_OFFSET);
  if (icon)
    Draw_Menu_Icon(line, icon);
  if (more)
    Draw_More_Icon(line);
  DWIN_Draw_Line(Line_Color, 16, MBASE(line) + 34, 256, MBASE(line) + 34);
}
// Rock 20210726
void ICON_Leveling(bool show)
{
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (show)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Leveling_1, ICON_LEVEL_X, ICON_LEVEL_Y);
    // DWIN_Draw_Rectangle(0, Color_White, ICON_LEVEL_X, ICON_LEVEL_Y, ICON_LEVEL_X + ICON_W, ICON_LEVEL_Y + ICON_H);
    if (HMI_flag.language < Language_Max)
    {
      if (HMI_flag.language == Russian)
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Level_1, WORD_LEVEL_X, WORD_LEVEL_Y);
      }
      else
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Level_1, WORD_LEVEL_X, WORD_LEVEL_Y);
      }
    }
    else
    {
      // Rock
      DWIN_Frame_AreaCopy(1, 56, 242, 80, 238, 121, 195);
    }
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Leveling_0, ICON_LEVEL_X, ICON_LEVEL_Y);
    if (HMI_flag.language < Language_Max)
    {
      // The Russian entry is too long and moved forward by 30 pixels.
      if (HMI_flag.language == Russian)
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Level_0, WORD_LEVEL_X, WORD_LEVEL_Y);
      }
      else
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Level_0, WORD_LEVEL_X, WORD_LEVEL_Y);
      }
    }
    else
    {
      DWIN_Frame_AreaCopy(1, 56, 169, 80, 170, 121, 195);
      // DWIN_Frame_AreaCopy(1, 84, 465, 120, 478, 182, 318);
    }
  }
#endif
}

void ICON_Tune()
{

#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (select_print.now == 0)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Setup_1, ICON_SET_X, ICON_SET_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Setup_1, WORD_SET_X, WORD_SET_Y);
    }
    //DWIN_Draw_Rectangle(0, Color_White, RECT_SET_X1, RECT_SET_Y1, RECT_SET_X2 - 1, RECT_SET_Y2 - 1);
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Setup_0, ICON_SET_X, ICON_SET_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Setup_0, WORD_SET_X, WORD_SET_Y);
    }
  }
#endif
}

// Printing paused
void ICON_Pause()
{
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (select_print.now == 1)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Pause_1, ICON_PAUSE_X, ICON_PAUSE_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Pause_1, WORD_PAUSE_X, WORD_PAUSE_Y);
    }
    //DWIN_Draw_Rectangle(0, Color_White, ICON_PAUSE_X, ICON_PAUSE_Y, ICON_PAUSE_X + 68 - 1, ICON_PAUSE_Y + 64 - 1);
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Pause_0, ICON_PAUSE_X, ICON_PAUSE_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Pause_0, WORD_PAUSE_X, WORD_PAUSE_Y);
    }
  }
#endif
}
void Item_Control_Reset(const uint16_t line)
{
  if (HMI_flag.language < Language_Max)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Reset, LBLX, line + JPN_OFFSET); // Rock j info
}
// Continue printing
void ICON_Continue()
{
  // Rock 20211118
  Show_JPN_pause_title();
#if ENABLED(DWIN_CREALITY_480_LCD)
#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (select_print.now == 1)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Continue_1, ICON_PAUSE_X, ICON_PAUSE_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_keep_print_1, WORD_PAUSE_X, WORD_PAUSE_Y);
    }
    //DWIN_Draw_Rectangle(0, Color_White, ICON_PAUSE_X, ICON_PAUSE_Y, ICON_PAUSE_X + 68 - 1, ICON_PAUSE_Y + 64 - 1);
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Continue_0, ICON_PAUSE_X, ICON_PAUSE_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_keep_print_0, WORD_PAUSE_X, WORD_PAUSE_Y);
    }
  }
#endif
}

void ICON_Stop()
{

#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (select_print.now == 2)
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Stop_1, ICON_STOP_X, ICON_STOP_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Stop_1, WORD_STOP_X, WORD_STOP_Y);
    }

    //DWIN_Draw_Rectangle(0, Color_White, ICON_STOP_X, ICON_STOP_Y, ICON_STOP_X + 68 - 1, ICON_STOP_Y + 64 - 1);
  }
  else
  {
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Stop_0, ICON_STOP_X, ICON_STOP_Y);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Stop_0, WORD_STOP_X, WORD_STOP_Y);
    }
  }
#endif
}

void Clear_Title_Bar()
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Blue, 0, 0, DWIN_WIDTH, 30);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Blue, 0, 0, DWIN_WIDTH - 1, 24);
  delay(2);
#endif
}

void Clear_Remain_Time()
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 176, 212, 200 + 20, 212 + 30);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, NUM_RAMAIN_TIME_X, NUM_RAMAIN_TIME_Y, NUM_RAMAIN_TIME_X + 87, NUM_RAMAIN_TIME_Y + 24);
#endif
}

void Clear_Print_Time()
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 42, 212, 66 + 20, 212 + 30);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, NUM_PRINT_TIME_X, NUM_PRINT_TIME_Y, NUM_PRINT_TIME_X + 87, NUM_PRINT_TIME_Y + 24);
#endif
}

void Draw_Title(const char *const title)
{
  DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_White, Color_Bg_Blue, 14, 4, (char *)title);
}

void Draw_Title(const __FlashStringHelper *title)
{
  DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_White, Color_Bg_Blue, 14, 4, (char *)title);
}


// void Draw_Title2(const char *const title)
// {
//   DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_Red, Color_Bg_Blue, 14, 4, (char *)title);
// }

// void Draw_Title2(const __FlashStringHelper *title)
// {
//   DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_Red, Color_Bg_Blue, 14, 4, (char *)title);
// }


void Clear_Menu_Area()
{
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (checkkey == Show_gcode_pic)
  {
    DWIN_Draw_Rectangle(1, All_Black, 0, 25, DWIN_WIDTH, STATUS_Y - 1);
  }
  else
  {
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, DWIN_WIDTH, STATUS_Y - 1);
  }
#endif
  delay(2);
}

void Clear_Main_Window()
{
  TERN_(M9001_DRAW_PROTOCOL, LcdDraw::cancel());
  Clear_Title_Bar();
  Clear_Menu_Area();
  // DWIN_ICON_Show(ICON ,ICON_Clear_Screen, TITLE_X, TITLE_Y);  //rock_20220718
  // Draw_Mid_Status_Area(true); //rock_20230529 //rock_20220729
}

void Clear_Below_Area()
{
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 123, 240, 319);
}


void Clear_Popup_Area()
{
  Clear_Title_Bar();
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 31, DWIN_WIDTH, DWIN_HEIGHT);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, DWIN_WIDTH, DWIN_HEIGHT);
#endif
}

void Draw_Popup_Bkgd_105()
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Window, 14, 105, 258, 374);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Window, 8, 30, 232, 240);
#endif
  delay(2);
}



void Draw_ThumbPopup_Bkgd_60()
{
  DWIN_Draw_Rectangle(1, Color_Bg_Window, 0, 123, 240, 320);
}


void Draw_More_Icon(uint8_t line)
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Show(ICON, ICON_More, 226, MBASE(line) - 3);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(line) - 3);
#endif
}

void Draw_Language_Icon_AND_Word(uint8_t language, uint16_t line)
{
// DWIN_ICON_Show(ICON, ICON_Word_CN + language, 65, line);
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Show(ICON, ICON_Word_CN + language, 25, line);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Show(ICON, ICON_Word_CN + language, FIRST_X, line);
#endif
  // DWIN_ICON_Not_Filter_Show(ICON, ICON_FLAG_CN + language, 25,line + 10);
}

void Draw_Menu_Cursor(const uint8_t line)
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Rectangle_Color, 0, MBASE(line) - 18, 14, MBASE(line + 1) - 20);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  // DWIN_Draw_Rectangle(1, Rectangle_Color, 0, MBASE(line) -8, 14, MBASE(line + 1) -10);
  DWIN_Draw_Rectangle(1, Rectangle_Color, 0, MBASE(line) - 8, 10, MBASE(line + 1) - 12);
  // DWIN_ICON_Not_Filter_Show(ICON, ICON_Rectangle, 17, 130);
#endif
}
void Draw_laguage_Cursor(uint8_t line)
{
  DWIN_Draw_Rectangle(1, Rectangle_Color, REC_X1, line * LINE_INTERVAL + REC_Y1, REC_X2, REC_Y2 + line * LINE_INTERVAL);
}
void Erase_Menu_Cursor(const uint8_t line)
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, MBASE(line) - 18, 14, MBASE(line + 1) - 20);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, MBASE(line) - 8, 10, MBASE(line + 1) - 12);
#endif
}

void Move_Highlight(const int16_t from, const uint16_t newline)
{
  Erase_Menu_Cursor(newline - from);
  Draw_Menu_Cursor(newline);
}
void Move_Highlight_Lguage(const int16_t from, const uint16_t newline)
{
  // Erase_Menu_Cursor(newline -from);
  uint8_t next_line = newline - from;
  // Draw menu cursor(newline);
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, next_line * REC_INTERVAL + REC_Y1, 10, REC_Y2 + next_line * REC_INTERVAL);
  //  DWIN_Draw_Rectangle(1, Rectangle_Color, 0, MBASE(line) -8, 10, MBASE(line + 1) -12);
  DWIN_Draw_Rectangle(1, Rectangle_Color, REC_X1, newline * LINE_INTERVAL + REC_Y1, REC_X2, REC_Y2 + newline * LINE_INTERVAL);
}
void Add_Menu_Line()
{
  Move_Highlight(1, MROWS);
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Line(Line_Color, 16, MBASE(MROWS + 1) - 19, BLUELINE_X, MBASE(MROWS + 1) - 19);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Line(Line_Color, 16, MBASE(MROWS + 1) - 10, BLUELINE_X, MBASE(MROWS + 1) - 10);
#endif
}

void Scroll_Menu(const uint8_t dir)
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Frame_AreaMove(1, dir, MLINE, Color_Bg_Black, 15, 31, DWIN_WIDTH, 349);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (checkkey == Selectlanguage)
    DWIN_Frame_AreaMove(1, dir, MLINE, Color_Bg_Black, 11, 25, DWIN_WIDTH - 1, 315 - 1); // Pan interface
  else
    DWIN_Frame_AreaMove(1, dir, MLINE, Color_Bg_Black, 11, 25, DWIN_WIDTH - 1, 240); // Pan interface
#endif
  switch (dir)
  {
  case DWIN_SCROLL_DOWN:
    Move_Highlight(-1, 0);
    break;
  case DWIN_SCROLL_UP:
    Add_Menu_Line();
    break;
  }
}

void Scroll_Menu_Full(const uint8_t dir)
{
  // DWIN_Frame_AreaMove(1, dir, MLINE, Color_Bg_Black, 11, 25, DWIN_WIDTH-1, 240); //Translation interface
  DWIN_Frame_AreaMove(1, dir, MLINE, Color_Bg_Black, 11, 25, DWIN_WIDTH - 1, 320 - 1); // Pan interface
  switch (dir)
  {
    // case DWIN_SCROLL_DOWN: Move_Highlight(-1, 0); break;
    // case DWIN_SCROLL_UP:   Add_Menu_Line();    break;
  }
}
void Scroll_Menu_Language(uint8_t dir)
{
  DWIN_Frame_AreaMove(1, dir, REC_INTERVAL, Color_Bg_Black, 11, 25, LINE_END_X + 2, LINE_END_Y + 6 * LINE_INTERVAL); // Pan interface
  switch (dir)
  {
    // case DWIN_SCROLL_DOWN: Move_Highlight_Lguage(-1, 0); break;
    // case DWIN_SCROLL_UP:   Add_Menu_Line(); break;
  }
}
// Convert grid points
static xy_int8_t Converted_Grid_Point(uint8_t select_num)
{
  xy_int8_t grid_point;
  grid_point.x = select_num / GRID_MAX_POINTS_X;
  grid_point.y = select_num % GRID_MAX_POINTS_Y;
  return grid_point;
}
static void __attribute__((unused)) Toggle_Checkbox(xy_int8_t mesh_Curr, xy_int8_t mesh_Last, uint8_t dir)
{
  if (dir == DWIN_SCROLL_DOWN)
  {
    // Set the background of the previous point to the corresponding color
    // Display the data of the previous point again
    // Change the current box background to black
    // Display the current point data again
  }
  else // Dir==dwin scroll up
  {
    // Set the background of the previous point to the corresponding color
    // Display the data of the previous point again
    // Change the current box background to black
    // Display the current point data again
  }
}
// Leveling interface switches selected state
static void Level_Scroll_Menu(const uint8_t dir, uint8_t select_num)
{
  xy_int8_t mesh_Count, mesh_Last;
  mesh_Count = Converted_Grid_Point(select_num); // Convert grid points
  if (dir == DWIN_SCROLL_DOWN)
    mesh_Last = Converted_Grid_Point(select_num + 1);
  else
    mesh_Last = Converted_Grid_Point(select_num - 1); // dir==DWIN_SCROLL_UP
  //  // PRINT_LOG("mesh_Count.x = ", mesh_Count.x, " mesh_Count.y = ", mesh_Count.y);
  //  // PRINT_LOG("mesh_Last.x = ",mesh_Last.x, " mesh_Last.y = ",mesh_Last.y);
  // Display the data of the previous point again
  Draw_Dots_On_Screen(&mesh_Last, 0, 0);
  // Change the current box background to black
  // Display the current point data again
  Draw_Dots_On_Screen(&mesh_Count, 1, Select_Block_Color);
}
#if HAS_MEDIA
inline uint16_t nr_sd_menu_items()
{
  return card.get_num_items() + !card.flag.workDirIsRoot;
}
#endif


void Draw_Menu_Icon(const uint8_t line, const uint8_t icon)
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Not_Filter_Show(ICON, icon, 26, MBASE(line) - 3);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Not_Filter_Show(ICON, icon, 20, MBASE(line));
#endif
  // DWIN_ICON_Show(ICON, icon, 26, MBASE(line) -3);
}

void Erase_Menu_Text(const uint8_t line)
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, LBLX, MBASE(line) - 14, 271, MBASE(line) + 28);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Black, LBLX, MBASE(line) - 8, 239, MBASE(line) + 18); // Solve the problem of long file names being overwritten
#endif
}

void Draw_Menu_Item(const uint8_t line, const uint8_t icon = 0, const char *const label = nullptr, bool more = false)
{
  if (label)
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, LBLX, MBASE(line) - 1, (char *)label);
  if (icon)
    Draw_Menu_Icon(line, icon);
  if (more)
    Draw_More_Icon(line);
}

void Draw_Menu_Line(const uint8_t line, const uint8_t icon = 0, const char *const label = nullptr, bool more = false)
{
  Draw_Menu_Item(line, icon, label, more);
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Line(Line_Color, 16, MBASE(line) + 34, 256, MBASE(line) + 34);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Line(Line_Color, 16, MBASE(line) + 26, BLUELINE_X, MBASE(line) + 26);
#endif
}

void Draw_Chkb_Line(const uint8_t line, const bool mode)
{
  DWIN_Draw_Checkbox(Color_White, Color_Bg_Black, 225, MBASE(line) - 1, mode);
}

// The "Back" label is always on the first line
void Draw_Back_Label()
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 60, MBASE(0) + JPN_OFFSET + 6); // rock_j back
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, MBASE(0) + JPN_OFFSET); // rock_j back
#endif
  }
  else
  {
    DWIN_Frame_AreaCopy(1, 226, 179, BLUELINE_X, 189, LBLX, MBASE(0));
  }
}

// Draw "Back" line at the top
void Draw_Back_First(const bool is_sel = true)
{
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 10, MBASE(0) - 9, 239, MBASE(0) + 18);
  Draw_Menu_Line(0, ICON_Back);
  Draw_Back_Label();
  if (is_sel)
    Draw_Menu_Cursor(0);
}

// Draw "temp" line at the top
static void __attribute__((unused)) Draw_Nozzle_Temp_Label(const bool is_sel = true)
{
  Draw_Menu_Line(0, ICON_SetEndTemp);
  HMI_ValueStruct.E_Temp = thermalManager.degTargetHotend(0);
  LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(0) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, 42, MBASE(0) + JPN_OFFSET);
}

template <typename T>
inline bool Apply_Encoder(const ENCODER_DiffState &encoder_diffState, T &valref)
{
  bool temp_var = false;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    valref += EncoderRate.encoderMoveValue;
    if (Extruder == checkkey)
    {
      if (valref > (EXTRUDE_MAXLENGTH_e * MINUNITMULT))
      {
        valref = (EXTRUDE_MAXLENGTH_e * MINUNITMULT);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    valref -= EncoderRate.encoderMoveValue;
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    temp_var = true;
  }
  return temp_var;
}

//
// Draw Menus
//

#define MOTION_CASE_RATE 1
#define MOTION_CASE_ACCEL 2
#define MOTION_CASE_JERK (MOTION_CASE_ACCEL + ENABLED(HAS_CLASSIC_JERK))
#define MOTION_CASE_STEPS (MOTION_CASE_JERK + 1)

// Define motion menu cases based on enabled features
#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  #define MOTION_CASE_INPUT_SHAPING (MOTION_CASE_STEPS + 1)
  #define _MOTION_LAST_CASE MOTION_CASE_INPUT_SHAPING
#else
  #define _MOTION_LAST_CASE MOTION_CASE_STEPS
#endif

#if ENABLED(DWIN_SKEW_MENU)
  #define MOTION_CASE_SKEW (_MOTION_LAST_CASE + 1)
  #define MOTION_CASE_TOTAL MOTION_CASE_SKEW
#else
  #define MOTION_CASE_TOTAL _MOTION_LAST_CASE
#endif



#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  #define INPUT_SHAPING_CASE_XFREQ 1
  #define INPUT_SHAPING_CASE_YFREQ (INPUT_SHAPING_CASE_XFREQ + 1)
  #define INPUT_SHAPING_CASE_XZETA (INPUT_SHAPING_CASE_YFREQ + 1)
  #define INPUT_SHAPING_CASE_YZETA (INPUT_SHAPING_CASE_XZETA + 1)
#endif
// #define LINEAR_ADV_KFACTOR 1

#define PREPARE_CASE_MOVE 1
#define PREPARE_CASE_DISA 2
#define PREPARE_CASE_HOME 3
// #define PREPARE_CASE_HEIH (PREPARE_CASE_HOME + ENABLED(USE_AUTOZ_TOOL))
// #define PREPARE_CASE_HEIH (PREPARE_CASE_HOME + 1)
#define PREPARE_CASE_ZOFF (PREPARE_CASE_HOME + ENABLED(HAS_ZOFFSET_ITEM))
#define PREPARE_CASE_INSTORK (PREPARE_CASE_ZOFF + ENABLED(HAS_HOTEND))
#define PREPARE_CASE_OUTSTORK (PREPARE_CASE_INSTORK + ENABLED(HAS_HOTEND))
#define PREPARE_CASE_PLA (PREPARE_CASE_OUTSTORK + ENABLED(HAS_HOTEND))
#define PREPARE_CASE_TPU (PREPARE_CASE_PLA + ENABLED(HAS_HOTEND))

#if ENABLED(EXTRA_PREHEAT_LABELS)
  #define PREPARE_CASE_PETG (PREPARE_CASE_TPU + ENABLED(HAS_HOTEND))
  #define PREPARE_CASE_ABS (PREPARE_CASE_PETG + ENABLED(HAS_HOTEND))
  #define PREPARE_CASE_COOL (PREPARE_CASE_ABS + ANY(HAS_HOTEND, HAS_HEATED_BED))
#else
  #define PREPARE_CASE_COOL (PREPARE_CASE_TPU + ENABLED(HAS_HOTEND))
#endif

#define PREPARE_CASE_LANG (PREPARE_CASE_COOL + 1)

#define PREPARE_CASE_DISPLAY (PREPARE_CASE_LANG + 1)

#if ENABLED(DWIN_CUSTOM_EXTRUDE)
  #define PREPARE_CASE_CUSTOM_EXTRUDE (PREPARE_CASE_DISPLAY + 1)
  #define _PREPARE_LAST_CASE PREPARE_CASE_CUSTOM_EXTRUDE
#else
  #define _PREPARE_LAST_CASE PREPARE_CASE_DISPLAY
#endif

#if ENABLED(DWIN_ZHOME_MENU)  
  #define PREPARE_CASE_ZHEIGHT (_PREPARE_LAST_CASE + 1)
  #define PREPARE_CASE_TOTAL PREPARE_CASE_ZHEIGHT
#else
  #define PREPARE_CASE_TOTAL _PREPARE_LAST_CASE
#endif


#define CONTROL_CASE_TEMP 1
#define CONTROL_CASE_MOVE (CONTROL_CASE_TEMP + 1)
#define CONTROL_CASE_SAVE (CONTROL_CASE_MOVE + ENABLED(EEPROM_SETTINGS))
#define CONTROL_CASE_LOAD (CONTROL_CASE_SAVE + ENABLED(EEPROM_SETTINGS))
// #define CONTROL_CASE_SHOW_DATA (CONTROL_CASE_LOAD + 1) // Leveling data display
#define CONTROL_CASE_RESET (CONTROL_CASE_LOAD + ENABLED(EEPROM_SETTINGS))

// #define CONTROL_CASE_ADVSET (CONTROL_CASE_RESET + 1)  //rock_20210726
// #define CONTROL_CASE_INFO  (CONTROL_CASE_ADVSET + 1)
#define CONTROL_CASE_INFO (CONTROL_CASE_RESET + 1)
#define CONTROL_CASE_STATS (CONTROL_CASE_INFO + 1)
#define CONTROL_CASE_PLR (CONTROL_CASE_STATS + ENABLED(DWIN_PLR_MENU))
#define CONTROL_CASE_TOTAL CONTROL_CASE_PLR

#define LEVEL_CASE_BEDVIS 4
#define LEVEL_CASE_TOTAL (3 + ENABLED(BED_LEVEL_VISUALIZER))

#define TUNE_CASE_SPEED 1
#define TUNE_CASE_TEMP (TUNE_CASE_SPEED + ENABLED(HAS_HOTEND))
#define TUNE_CASE_FLOW (TUNE_CASE_TEMP + ENABLED(HAS_HOTEND))
#define TUNE_CASE_BED (TUNE_CASE_FLOW + ENABLED(HAS_HEATED_BED))
#define TUNE_CASE_FAN (TUNE_CASE_BED + ENABLED(HAS_FAN))
#define TUNE_CASE_ZOFF (TUNE_CASE_FAN + ENABLED(HAS_ZOFFSET_ITEM))
#define TUNE_CASE_TOTAL TUNE_CASE_ZOFF

#define TEMP_CASE_TEMP (0 + ENABLED(HAS_HOTEND))
#define TEMP_CASE_BED (TEMP_CASE_TEMP + ENABLED(HAS_HEATED_BED))
#define TEMP_CASE_FAN (TEMP_CASE_BED + ENABLED(HAS_FAN))
#define TEMP_CASE_PLA (TEMP_CASE_FAN + ENABLED(HAS_HOTEND))
#define TEMP_CASE_TPU (TEMP_CASE_PLA + ENABLED(HAS_HOTEND))

#if ENABLED(EXTRA_PREHEAT_LABELS)
  #define TEMP_CASE_PETG (TEMP_CASE_TPU + ENABLED(HAS_HOTEND))
  #define TEMP_CASE_ABS (TEMP_CASE_PETG + ENABLED(HAS_HOTEND))
  #define TEMP_CASE_HM_PID (TEMP_CASE_ABS + 1)      // Manual PID setting hand movement
#else
  #define TEMP_CASE_HM_PID (TEMP_CASE_TPU + 1)      //
#endif

#define TEMP_CASE_Auto_PID (TEMP_CASE_HM_PID + 1) // Automatic pid setting
#define TEMP_CASE_TOTAL TEMP_CASE_Auto_PID

// Manual pid related macro definitions
#define HM_PID_CASE_NOZZ_P 1
#define HM_PID_CASE_NOZZ_I (1 + HM_PID_CASE_NOZZ_P)
#define HM_PID_CASE_NOZZ_D (1 + HM_PID_CASE_NOZZ_I)
#define HM_PID_CASE_BED_P (1 + HM_PID_CASE_NOZZ_D)
#define HM_PID_CASE_BED_I (1 + HM_PID_CASE_BED_P)
#define HM_PID_CASE_BED_D (1 + HM_PID_CASE_BED_I)
#define HM_PID_CASE_TOTAL HM_PID_CASE_BED_D

#define PREHEAT_CASE_TEMP (0 + ENABLED(HAS_HOTEND))
#define PREHEAT_CASE_BED (PREHEAT_CASE_TEMP + ENABLED(HAS_HEATED_BED))
#define PREHEAT_CASE_FAN (PREHEAT_CASE_BED + ENABLED(HAS_FAN))
#define PREHEAT_CASE_SAVE (PREHEAT_CASE_FAN + ENABLED(EEPROM_SETTINGS))
#define PREHEAT_CASE_TOTAL PREHEAT_CASE_SAVE

#define ADVSET_CASE_HOMEOFF 1
#define ADVSET_CASE_PROBEOFF (ADVSET_CASE_HOMEOFF + ENABLED(HAS_ONESTEP_LEVELING))
#define ADVSET_CASE_HEPID (ADVSET_CASE_PROBEOFF + ENABLED(HAS_HOTEND))
#define ADVSET_CASE_BEDPID (ADVSET_CASE_HEPID + ENABLED(HAS_HEATED_BED))
#define ADVSET_CASE_PWRLOSSR (ADVSET_CASE_BEDPID + ENABLED(POWER_LOSS_RECOVERY))
#define ADVSET_CASE_TOTAL ADVSET_CASE_PWRLOSSR

//
// Draw Menus
//
void DWIN_Draw_Label(const uint16_t y, char *string)
{
  DWIN_Draw_String(false, true, font8x16, Color_White, Color_Bg_Black, LBLX, y, string);
}
void DWIN_Draw_Label(const uint16_t y, const __FlashStringHelper *title)
{
  DWIN_Draw_Label(y, (char *)title);
}

void DWIN_Draw_Small_Label(const uint16_t y, char *string)
{
  DWIN_Draw_String(false, true, font6x12, Color_Yellow, Color_Bg_Black, LBLX, y, string);
}
void DWIN_Draw_Small_Label(const uint16_t y, const __FlashStringHelper *title)
{
  DWIN_Draw_Small_Label(y, (char *)title);
}

void draw_move_en(const uint16_t line)
{
#ifdef USE_STRING_TITLES
  DWIN_Draw_Label(line, F("Move"));
#else
  DWIN_Frame_AreaCopy(1, 69, 61, 102, 71, LBLX, line); // "move"
#endif
}

void DWIN_Frame_TitleCopy(uint8_t id, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2) { DWIN_Frame_AreaCopy(id, x1, y1, x2, y2, 14, 8); }
void Item_Prepare_Move(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
// DWIN_Frame_AreaCopy(1, 159, 70, 200, 84, LBLX, MBASE(row));
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Move, 52, MBASE(row) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Move, 42, MBASE(row) + JPN_OFFSET);
#endif
  }
  else
  {
    // "move"
    draw_move_en(MBASE(row));
  }
  Draw_Menu_Line(row, ICON_Axis);
  Draw_More_Icon(row);
}

void Item_Prepare_Disable(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
// DWIN_Frame_AreaCopy(1, 204, 70, 259, 82, LBLX, MBASE(row));
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_CloseMotion, 52, MBASE(row) + JPN_OFFSET + 2);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_CloseMotion, 42, MBASE(row) + JPN_OFFSET + 2);
#endif
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), GET_TEXT_F(MSG_DISABLE_STEPPERS));
#else
    DWIN_Frame_AreaCopy(1, 103, 59, 200, 74, LBLX, MBASE(row)); // "Disable Stepper"
#endif
  }
  Draw_Menu_Line(row, ICON_CloseMotor);
}

void Item_Prepare_Home(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
// DWIN_Frame_AreaCopy(1, 0, 89, 41, 101, LBLX, MBASE(row));
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Home, 52, MBASE(row) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Home, 42, MBASE(row) + JPN_OFFSET);
#endif
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), GET_TEXT_F(MSG_AUTO_HOME));
#else
    DWIN_Frame_AreaCopy(1, 202, 61, 271, 71, LBLX, MBASE(row)); // "Auto Home"
#endif
  }
  Draw_Menu_Line(row, ICON_Homing);
}

#if ANY(USE_AUTOZ_TOOL, USE_AUTOZ_TOOL_2)



void Item_Prepare_Height(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
// DWIN_Frame_AreaCopy(1, 0, 89, 41, 101, LBLX, MBASE(row));
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_align_height, 52, MBASE(row) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_align_height, 42, MBASE(row) + JPN_OFFSET);
#endif
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), GET_TEXT_F(MSG_PRESSURE_HEIGHT));
#else
    DWIN_Frame_AreaCopy(1, 202, 61, 271, 71, LBLX, MBASE(row)); // "Pressure height"
#endif
  }
  Draw_Menu_Line(row, ICON_Alignheight);
}

#endif

#if HAS_ZOFFSET_ITEM

void Item_Prepare_Offset(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if HAS_BED_PROBE
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Zoffset, 52, MBASE(row) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Zoffset, 42, MBASE(row) + JPN_OFFSET);
#endif
    DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 2, 2, VALUERANGE_X - 14, MBASE(row), probe.offset.z * 100);
#else
    DWIN_Frame_AreaCopy(1, 43, 89, 98, 101, LBLX, MBASE(row));
#endif
  }
  else
  {
#if HAS_BED_PROBE
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), GET_TEXT_F(MSG_ZPROBE_ZOFFSET));
#else
    DWIN_Frame_AreaCopy(1, 93, 179, 141, 189, LBLX, MBASE(row)); // "with offset"
#endif
    DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 2, 2, VALUERANGE_X - 14, MBASE(row), probe.offset.z * 100);
#else
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), GET_TEXT_F(MSG_SET_HOME_OFFSETS));
#else
    DWIN_Frame_AreaCopy(1, 1, 76, 106, 86, LBLX, MBASE(row)); // "Set home offsets"
#endif
#endif
  }
  Draw_Menu_Line(row, ICON_SetHome);
}

#endif
void Item_Prepare_instork(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_IN_STORK, 42, MBASE(row) + JPN_OFFSET);
    DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(row) - 3);
  }
  Draw_Menu_Line(row, ICON_IN_STORK);
}
void Item_Prepare_outstork(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_OUT_STORK, 42, MBASE(row) + JPN_OFFSET);
    DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(row) - 3);
  }
  Draw_Menu_Line(row, ICON_OUT_STORK);
}
#if HAS_HOTEND
void Item_Prepare_PLA(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
// DWIN_Frame_AreaCopy(1, 100, 89, 151, 101, LBLX, MBASE(row));
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLA, 52, MBASE(row) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLA, 42, MBASE(row) + JPN_OFFSET);
#endif
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), F("Preheat " PREHEAT_1_LABEL));
#else
    DWIN_Frame_AreaCopy(1, 107, 76, 156, 86, LBLX, MBASE(row));      // "preheat"
    DWIN_Frame_AreaCopy(1, 157, 76, 181, 86, LBLX + 52, MBASE(row)); // "pla"
#endif
  }
  Draw_Menu_Line(row, ICON_PLAPreheat);
}

void Item_Prepare_TPU(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS, 52, MBASE(row) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS, 42, MBASE(row) + JPN_OFFSET);
#endif
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), F("Preheat " PREHEAT_2_LABEL));
#else
    DWIN_Frame_AreaCopy(1, 107, 76, 156, 86, LBLX, MBASE(row));      // "preheat"
    DWIN_Frame_AreaCopy(1, 172, 76, 198, 86, LBLX + 52, MBASE(row)); // "abs"
#endif
  }
  Draw_Menu_Line(row, ICON_ABSPreheat);
}

void Item_Prepare_PETG(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {

    DWIN_Draw_Label(MBASE(row) + 2, F("Preheat PETG"));
    // DWIN_Frame_AreaCopy(1,   1, 104,  56, 117, LBLX, MBASE(row));
  }

  Draw_Menu_Icon(row, ICON_SetBedTemp);
  Draw_Menu_Line(row, ICON_SetBedTemp);
}

void Item_Prepare_ABS(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {

    DWIN_Draw_Label(MBASE(row) + 2, F("Preheat ABS"));
    // DWIN_Frame_AreaCopy(1,   1, 104,  56, 117, LBLX, MBASE(row));
  }

  Draw_Menu_Icon(row, ICON_SetBedTemp);
  Draw_Menu_Line(row, ICON_SetBedTemp);
}

#endif

#if HAS_PREHEAT
void Item_Prepare_Cool(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Cool, 52, MBASE(row) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Cool, 42, MBASE(row) + JPN_OFFSET);
#endif
    // DWIN_Frame_AreaCopy(1,   1, 104,  56, 117, LBLX, MBASE(row));
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), GET_TEXT_F(MSG_COOLDOWN));
#else
    DWIN_Frame_AreaCopy(1, 200, 76, 264, 86, LBLX, MBASE(row)); // "cooldown"
#endif
  }
  Draw_Menu_Line(row, ICON_Cool);
}
#endif

void Item_Prepare_Lang(const uint8_t row)
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_language, 52, MBASE(row) + JPN_OFFSET);
    DWIN_ICON_Show(ICON, ICON_More, 225, 314 - 3);
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), F("UI Language"));
#else
    DWIN_Frame_AreaCopy(1, 0, 194, 121, 207, LBLX, MBASE(row)); // "Language selection"
#endif
  }
#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_language, 42, MBASE(row) + JPN_OFFSET);
    DWIN_ICON_Show(ICON, ICON_More, 208, 212);
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(row), F("UI Language"));
#else
    DWIN_Frame_AreaCopy(1, 0, 194, 121, 207, LBLX, MBASE(row)); // "Language selection"
#endif
  }
#endif
  Draw_Menu_Icon(row, ICON_Language);
  Draw_Menu_Line(row, ICON_Language);
}



  void Item_Prepare_Display(const uint8_t row)
  {
    if (HMI_flag.language < Language_Max)
    {

      DWIN_Draw_Label(MBASE(row) + 2, F("Display Settings"));
      // DWIN_Frame_AreaCopy(1,   1, 104,  56, 117, LBLX, MBASE(row));
      DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(row) - 3);
    }

    Draw_Menu_Icon(row, ICON_Contact);
    Draw_Menu_Line(row, ICON_Contact);
  }

void Item_Prepare_CExtrude(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
    DWIN_Draw_Label(MBASE(row) + 2, F("Custom Extrude"));
    // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_IN_STORK, 42, MBASE(row) + JPN_OFFSET);
    DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(row) - 3);
  }
  Draw_Menu_Line(row, ICON_IN_STORK);
}

#if ENABLED(DWIN_ZHOME_MENU) 
    void Item_Prepare_Homeheight(const uint8_t row)
    {
      if (HMI_flag.language < Language_Max)
      {
        DWIN_Draw_Label(MBASE(row) + 2, F("Homing Height(mm)"));
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_IN_STORK, 42, MBASE(row) + JPN_OFFSET);
        // DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(row) - 3);
      }
      Draw_Menu_Line(row, ICON_MoveZ);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(row), CZ_AFTER_HOMING);
    }
#endif

void Draw_Prepare_Menu()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true);                   // rock_20230529 //Update all parameters once
  HMI_flag.Refresh_bottom_flag = false;         // Flag does not refresh bottom parameters
  const int16_t scroll = MROWS - index_prepare; // Scrolled-up lines
#define PSCROL(L) (scroll + (L))
#define PVISI(L) WITHIN(PSCROL(L), 0, MROWS)

  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Prepare, TITLE_X, TITLE_Y);
  }
  else
  {
#ifdef USE_STRING_HEADINGS
    Draw_Title(GET_TEXT_F(MSG_PREPARE));
#else
    DWIN_Frame_TitleCopy(1, 178, 2, 229, 14); // "prepare"
#endif
  }

  if (PVISI(0))
    Draw_Back_First(select_prepare.now == 0); // < Back
  if (PVISI(PREPARE_CASE_MOVE))
    Item_Prepare_Move(PSCROL(PREPARE_CASE_MOVE)); // Move >
  if (PVISI(PREPARE_CASE_DISA))
    Item_Prepare_Disable(PSCROL(PREPARE_CASE_DISA)); // Disable Stepper
  if (PVISI(PREPARE_CASE_HOME))
    Item_Prepare_Home(PSCROL(PREPARE_CASE_HOME)); // Auto Home
// #if ENABLED(USE_AUTOZ_TOOL)
//   if (PVISI(PREPARE_CASE_HEIH)) Item_Prepare_Height(PSCROL(PREPARE_CASE_HEIH)); //pressure test height to obtain the Z offset value
// #endif
// #if ENABLED(USE_AUTOZ_TOOL_2)
//   if (PVISI(PREPARE_CASE_HEIH)) Item_Prepare_Height(PSCROL(PREPARE_CASE_HEIH)); //pressure test height to obtain the Z offset value
// #endif
#if HAS_ZOFFSET_ITEM
  if (PVISI(PREPARE_CASE_ZOFF))
    Item_Prepare_Offset(PSCROL(PREPARE_CASE_ZOFF)); // Edit Z-Offset /Babystep /Set Home Offset
#endif
  if (PVISI(PREPARE_CASE_INSTORK))
    Item_Prepare_instork(PSCROL(PREPARE_CASE_INSTORK)); // Edit Z-Offset /Babystep /Set Home Offset
  if (PVISI(PREPARE_CASE_OUTSTORK))
    Item_Prepare_outstork(PSCROL(PREPARE_CASE_OUTSTORK)); // Edit Z-Offset /Babystep /Set Home Offset
#if HAS_HOTEND
  if (PVISI(PREPARE_CASE_PLA))
    Item_Prepare_PLA(PSCROL(PREPARE_CASE_PLA)); // Preheat PLA
  if (PVISI(PREPARE_CASE_TPU))
    Item_Prepare_TPU(PSCROL(PREPARE_CASE_TPU)); // Preheat TPU

#if ENABLED(EXTRA_PREHEAT_LABELS)    
  if (PVISI(PREPARE_CASE_PETG))
    Item_Prepare_PETG(PSCROL(PREPARE_CASE_PETG)); // Preheat PETG
  if (PVISI(PREPARE_CASE_ABS))
    Item_Prepare_ABS(PSCROL(PREPARE_CASE_ABS)); // Preheat ABS
#endif
#endif
#if HAS_PREHEAT
  if (PVISI(PREPARE_CASE_COOL))
    Item_Prepare_Cool(PSCROL(PREPARE_CASE_COOL)); // Cooldown
#endif
  if (PVISI(PREPARE_CASE_LANG))
    Item_Prepare_Lang(PSCROL(PREPARE_CASE_LANG)); // Language CN/EN

  if (PVISI(PREPARE_CASE_DISPLAY))
    Item_Prepare_Display(PSCROL(PREPARE_CASE_DISPLAY)); // Disable LCD Beeper

#if ENABLED(DWIN_CUSTOM_EXTRUDE)
  if (PVISI(PREPARE_CASE_CUSTOM_EXTRUDE))
    Item_Prepare_CExtrude(PSCROL(PREPARE_CASE_CUSTOM_EXTRUDE)); // Custom Extrude
#endif

#if ENABLED(DWIN_ZHOME_MENU)     
  if (PVISI(PREPARE_CASE_ZHEIGHT))
    Item_Prepare_Homeheight(PSCROL(PREPARE_CASE_ZHEIGHT)); // Custom Z height
#endif

  if (select_prepare.now)
    Draw_Menu_Cursor(PSCROL(select_prepare.now));
}

void Item_Control_Info(const uint16_t line)
{
  if (HMI_flag.language < Language_Max)
  {
// DWIN_Frame_AreaCopy(1, 231, 102, 258, 116, LBLX, line);  //rock_20210726
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_info_new, LBLX, line + JPN_OFFSET); // Rock j info
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_info_new, LBLX, line + JPN_OFFSET); // Rock j info
#endif
  }
  else
  {
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(line, F("Info"));
#else
    DWIN_Frame_AreaCopy(1, 0, 104, 24, 114, LBLX, line);
#endif
  }
}

void Item_Control_Stats(const uint8_t row)
{
  Erase_Menu_Text(row);
  if (HMI_flag.language < Language_Max)
  {
    DWIN_Draw_Label(MBASE(row), F("Printer Statistics"));
  }
  Draw_Menu_Line(row, ICON_Info);
  Draw_More_Icon(row);
}

#if ENABLED(DWIN_PLR_MENU)
  void Item_Control_PLR(const uint8_t row) {
    Erase_Menu_Text(row);
    Draw_Menu_Line(row, ICON_Motion, "Power-loss recovery", true);
  }
#endif

#if ENABLED(DWIN_PLR_MENU)
  static void Goto_PLRSettings();
#endif

static void Item_Temp_HMPID(const uint16_t line)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, LBLX + 2, line + JPN_OFFSET); // Rock j info
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, 42, line + JPN_OFFSET); // Rock j info
#endif
  }
}
static void Item_Temp_AutoPID(const uint16_t line)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_PID, LBLX - 10, line + JPN_OFFSET + 5); // Rock j info
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_PID, 42, line + JPN_OFFSET); // Rock j info
#endif
  }
}

void Draw_Control_Menu()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true);           // rock_20230529 //Update all parameters once
  HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
#if CONTROL_CASE_TOTAL >= 6
  const int16_t scroll = MROWS - index_control; // Scrolled-up lines
#define CSCROL(L) (scroll + (L))
#else
#define CSCROL(L) (L)
#endif
#define CLINE(L) MBASE(CSCROL(L))
#define CVISI(L) WITHIN(CSCROL(L), 0, MROWS)

  if (CVISI(0))
    Draw_Back_First(select_control.now == 0); // < Back

  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Control, TITLE_X, TITLE_Y);
#if ENABLED(DWIN_CREALITY_480_LCD)
    if (CVISI(CONTROL_CASE_TEMP))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Temp, 60, CLINE(CONTROL_CASE_TEMP) + JPN_OFFSET);
    if (CVISI(CONTROL_CASE_MOVE))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Motion, 60, CLINE(CONTROL_CASE_MOVE) + JPN_OFFSET);
#if ENABLED(EEPROM_SETTINGS)
    if (CVISI(CONTROL_CASE_SAVE))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Store, 60, CLINE(CONTROL_CASE_SAVE) + JPN_OFFSET);
    if (CVISI(CONTROL_CASE_LOAD))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Read, 60, CLINE(CONTROL_CASE_LOAD) + JPN_OFFSET);
    if (CVISI(CONTROL_CASE_RESET))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Reset, 60, CLINE(CONTROL_CASE_RESET) + JPN_OFFSET);
#endif
#elif ENABLED(DWIN_CREALITY_320_LCD)
    if (CVISI(CONTROL_CASE_TEMP))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Temp, 42, CLINE(CONTROL_CASE_TEMP) + JPN_OFFSET);
    if (CVISI(CONTROL_CASE_MOVE))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Motion, 42, CLINE(CONTROL_CASE_MOVE) + JPN_OFFSET);
#if ENABLED(EEPROM_SETTINGS)
    if (CVISI(CONTROL_CASE_SAVE))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Store, 42, CLINE(CONTROL_CASE_SAVE) + JPN_OFFSET);
    if (CVISI(CONTROL_CASE_LOAD))
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Read, 42, CLINE(CONTROL_CASE_LOAD) + JPN_OFFSET);
    // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_EDIT_LEVEL_DATA, 42, CLINE(CONTROL_CASE_SHOW_DATA) + JPN_OFFSET);
    // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Reset, 42, CLINE(CONTROL_CASE_RESET) + JPN_OFFSET);
#endif
#endif
  }
  if (CVISI(CONTROL_CASE_RESET))
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Reset, 42, CLINE(CONTROL_CASE_RESET) + JPN_OFFSET);
  if (CVISI(CONTROL_CASE_INFO))
    Item_Control_Info(CLINE(CONTROL_CASE_INFO));
  if (CVISI(CONTROL_CASE_STATS))
    Item_Control_Stats(CSCROL(CONTROL_CASE_STATS));
#if ENABLED(DWIN_PLR_MENU)
  if (CVISI(CONTROL_CASE_PLR))
    Item_Control_PLR(CSCROL(CONTROL_CASE_PLR));
#endif
  if (select_control.now && CVISI(select_control.now))
    Draw_Menu_Cursor(CSCROL(select_control.now));

// Draw icons and lines
#define _TEMP_ICON(N, I, M)         \
  do                                \
  {                                 \
    if (CVISI(N))                   \
    {                               \
      Draw_Menu_Line(CSCROL(N), I); \
      if (M)                        \
      {                             \
        Draw_More_Icon(CSCROL(N));  \
      }                             \
    }                               \
  } while (0)

  _TEMP_ICON(CONTROL_CASE_TEMP, ICON_Temperature, true);
  _TEMP_ICON(CONTROL_CASE_MOVE, ICON_Motion, true);

#if ENABLED(EEPROM_SETTINGS)
  _TEMP_ICON(CONTROL_CASE_SAVE, ICON_WriteEEPROM, false);
  _TEMP_ICON(CONTROL_CASE_LOAD, ICON_ReadEEPROM, false);
  // _TEMP_ICON(CONTROL_CASE_SHOW_DATA, ICON_Edit_Level_Data, false);
  _TEMP_ICON(CONTROL_CASE_RESET, ICON_ResumeEEPROM, false);
#endif
  _TEMP_ICON(CONTROL_CASE_INFO, ICON_Info, true);
}

static void Show_Temp_Default_Data(const uint8_t line, uint8_t index)
{
  switch (index)
  {
  case TEMP_CASE_TEMP:
    HMI_ValueStruct.E_Temp = thermalManager.degTargetHotend(0);
    LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(line) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
    break;
  case TEMP_CASE_BED:
    HMI_ValueStruct.Bed_Temp = thermalManager.degTargetBed();
    LIMIT(HMI_ValueStruct.Bed_Temp, BED_MINTEMP, BED_MAX_TARGET);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(line) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
    break;
  case TEMP_CASE_FAN:
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(line) + TEMP_SET_OFFSET, fans[0].speed);
    break;
  default:
    break;
  }
}

void Item_Tune_Speed(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PrintSpeed, 42, MBASE(row) + JPN_OFFSET);
#endif
    Draw_Menu_Line(row, ICON_Speed);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(row) + PRINT_SET_OFFSET, motion.feedrate_percentage);
  }
}

void Item_Tune_Temp(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_320_LCD)
#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, 42, MBASE(row) + JPN_OFFSET);
#endif
#endif
    Draw_Menu_Line(row, ICON_HotendTemp);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(row) + PRINT_SET_OFFSET, thermalManager.degTargetHotend(0));
  }
}

void Item_Tune_Flow(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_320_LCD)
#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveE, 42, MBASE(row) + JPN_OFFSET);
#endif
#endif
    Draw_Menu_Line(row, ICON_StepE);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(row) + PRINT_SET_OFFSET, planner.flow_percentage[0]);
  }
}

void Item_Tune_Bed(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PrintSpeed, 42, MBASE(row) + JPN_OFFSET);
#if HAS_HEATED_BED
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bedend, 42, MBASE(row) + JPN_OFFSET);
#endif
#endif
    Draw_Menu_Line(row, ICON_BedTemp);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(row) + PRINT_SET_OFFSET, thermalManager.degTargetBed());
  }
}

void Item_Tune_Fan(const uint8_t row)
{
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(DWIN_CREALITY_320_LCD)
#if HAS_FAN
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Fan, 42, MBASE(row) + JPN_OFFSET);
#endif
#endif
    Draw_Menu_Line(row, ICON_FanSpeed);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(row) + PRINT_SET_OFFSET, fans[0].speed);
  }
}

void Item_Tune_Zoffset(const uint8_t row)
{
#if ENABLED(DWIN_CREALITY_320_LCD)
#if HAS_ZOFFSET_ITEM
  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Zoffset, 42, MBASE(row) + JPN_OFFSET);
#endif
#endif
  if (HMI_flag.language < Language_Max)
  {
    Draw_Menu_Icon(row, ICON_Zoffset);
    Draw_Menu_Line(row, ICON_Zoffset);
    DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 2, 2, VALUERANGE_X - 14, MBASE(row), BABY_Z_VAR * 100);
  }
}

void Draw_Tune_Menu()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true); // rock_20230529 //Update all parameters once

  const int16_t scroll = MROWS - index_tune; // Scrolled-up lines
#define TSCROL(L) (scroll + (L))
#define TVISI(L) WITHIN(TSCROL(L), 0, MROWS)

  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Setup, TITLE_X, TITLE_Y); // Title
  }
  else
  {
    ;
  }

  if (TVISI(0))
    Draw_Back_First(select_tune.now == 0); // < Back
  if (TVISI(TUNE_CASE_SPEED))
    Item_Tune_Speed(TSCROL(TUNE_CASE_SPEED)); // Speed

#if HAS_HOTEND
  if (TVISI(TUNE_CASE_TEMP))
    Item_Tune_Temp(TSCROL(TUNE_CASE_TEMP)); // Hotend Temp

  if (TVISI(TUNE_CASE_FLOW))
    Item_Tune_Flow(TSCROL(TUNE_CASE_FLOW)); // Flow
#endif

#if HAS_HEATED_BED
  if (TVISI(TUNE_CASE_BED))
    Item_Tune_Bed(TSCROL(TUNE_CASE_BED)); // Bed Temp
#endif

#if HAS_FAN
  if (TVISI(TUNE_CASE_FAN))
    Item_Tune_Fan(TSCROL(TUNE_CASE_FAN)); // Fan Speed
#endif
#if HAS_ZOFFSET_ITEM
  if (TVISI(TUNE_CASE_ZOFF))
    Item_Tune_Zoffset(TSCROL(TUNE_CASE_ZOFF)); // Z offset
#endif

  if (select_tune.now)
    Draw_Menu_Cursor(TSCROL(select_tune.now));
}

// ! Start new menu tests <<<<<<<<<<<<<<
#if ENABLED(DWIN_RENDER_THUMBNAIL)
    constexpr uint16_t TUNE_MENU_START_X = 0;
    constexpr uint16_t TUNE_MENU_START_Y = 123;
    constexpr uint16_t ThumbMROWS = 3;
    uint8_t thumb_index_tune = ThumbMROWS,
            thumb_index_prepare = ThumbMROWS,
            thumb_index_temp = ThumbMROWS;
    #define THUMB_MBASE(L) (TUNE_MENU_START_Y + 36 + MLINE * (L))


    void Thumb_Draw_Menu_Cursor(const uint8_t line) {
      DWIN_Draw_Rectangle(1, Rectangle_Color, 0, THUMB_MBASE(line) - 8, 10, THUMB_MBASE(line + 1) - 12);
    }

    void Erase_Menu_Cursor_Thumb(const uint8_t line) {
      DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, THUMB_MBASE(line) - 8, 10, THUMB_MBASE(line + 1) - 12);
    }

    void Move_Highlight_Thumb(const int16_t from, const uint16_t newline) {
      Erase_Menu_Cursor_Thumb(newline - from);
      Thumb_Draw_Menu_Cursor(newline);
    }

    void Add_Menu_Line_Thumb() {
      Move_Highlight_Thumb(1, ThumbMROWS);
      DWIN_Draw_Line(Line_Color, 16, THUMB_MBASE(ThumbMROWS + 1) - 10, BLUELINE_X, THUMB_MBASE(ThumbMROWS + 1) - 10);
    }

    void Scroll_Menu_Thumb(const uint8_t dir) {
      HMI_flag.Refresh_bottom_flag = false;
      DWIN_Frame_AreaMove(1, dir, MLINE, Color_Bg_Black, 11, TUNE_MENU_START_Y +30, DWIN_WIDTH - 1, 320 - 1); // Pan interface
      // Ensure the header stays in place
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Setup, 27, TUNE_MENU_START_Y);
      switch (dir) {
        case DWIN_SCROLL_DOWN:
          Move_Highlight_Thumb(-1, 0);
          break;
        case DWIN_SCROLL_UP:
          Add_Menu_Line_Thumb();
          break;
      }
    }

    void Thumb_Draw_Menu_Icon(const uint8_t line, const uint8_t icon) {
      DWIN_ICON_Not_Filter_Show(ICON, icon, 20, THUMB_MBASE(line));
    }

    void Thumb_Draw_More_Icon(uint8_t line) {
        DWIN_ICON_Show(ICON, ICON_More, 208,  THUMB_MBASE(line) - 3);
      }

    void Thumb_Draw_Menu_Line(const uint8_t line, const uint8_t icon = 0, const char *const label = nullptr, bool more = false) {
      if (label)
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, LBLX, THUMB_MBASE(line) - 1, (char *)label);
      if (icon)
        Thumb_Draw_Menu_Icon(line, icon);
      if (more)
        Thumb_Draw_More_Icon(line);

      DWIN_Draw_Line(Line_Color, 16, THUMB_MBASE(line) + 26, BLUELINE_X, THUMB_MBASE(line) + 26);  
    }


    void Thumb_Draw_Back_Label() {
      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, THUMB_MBASE(0) + JPN_OFFSET);
      } else {
        DWIN_Frame_AreaCopy(1, 226, 179, BLUELINE_X, 189, LBLX, THUMB_MBASE(0));
      }
    }


    void Thumb_Draw_Back_First(const bool is_sel = true) {
      DWIN_Draw_Rectangle(1, Color_Bg_Black, TUNE_MENU_START_X + 10, THUMB_MBASE(0) - 9, 239, THUMB_MBASE(0) + 18);
      Thumb_Draw_Menu_Line(0, ICON_Back);
      Thumb_Draw_Back_Label();
      if (is_sel)
        Thumb_Draw_Menu_Cursor(0);
    }

    void Thumb_Item_Tune_Speed(const uint8_t row) {
      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PrintSpeed, TUNE_MENU_START_X + 42, THUMB_MBASE(row) + JPN_OFFSET);
        Thumb_Draw_Menu_Line(row, ICON_Speed);
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(row) + PRINT_SET_OFFSET, motion.feedrate_percentage);
      }
    }

    void Thumb_Item_Tune_Temp(const uint8_t row) {
      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, TUNE_MENU_START_X + 42, THUMB_MBASE(row) + JPN_OFFSET);
        Thumb_Draw_Menu_Line(row, ICON_HotendTemp);
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(row) + PRINT_SET_OFFSET, thermalManager.degTargetHotend(0));
      }
    }

    void Thumb_Item_Tune_Flow(const uint8_t row) {
      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveE, TUNE_MENU_START_X + 42, THUMB_MBASE(row) + JPN_OFFSET);
        Thumb_Draw_Menu_Line(row, ICON_StepE);
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(row) + PRINT_SET_OFFSET, planner.flow_percentage[0]);
      }
    }

    void Thumb_Item_Tune_Bed(const uint8_t row) {
      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bedend, TUNE_MENU_START_X + 42, THUMB_MBASE(row) + JPN_OFFSET);
        Thumb_Draw_Menu_Line(row, ICON_BedTemp);
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(row) + PRINT_SET_OFFSET, thermalManager.degTargetBed());
      }
    }

    void Thumb_Item_Tune_Fan(const uint8_t row) {
      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Fan, TUNE_MENU_START_X + 42, THUMB_MBASE(row) + JPN_OFFSET);
        Thumb_Draw_Menu_Line(row, ICON_FanSpeed);
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(row) + PRINT_SET_OFFSET, fans[0].speed);
      }
    }

    void Thumb_Item_Tune_Zoffset(const uint8_t row) {
      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Zoffset, TUNE_MENU_START_X + 42, THUMB_MBASE(row) + JPN_OFFSET);
        Thumb_Draw_Menu_Icon(row, ICON_Zoffset);
        Thumb_Draw_Menu_Line(row, ICON_Zoffset);
        DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 2, 2, VALUERANGE_X - 14, THUMB_MBASE(row), BABY_Z_VAR * 100);
      }
    }



    void Draw_ThumbTune_Menu() {
      // Draw_ThumbTitle(vvfilename); 
      OctoRefresh = false; 
      Clear_Below_Area();
      HMI_flag.Refresh_bottom_flag = true;
      const int16_t Oscroll = ThumbMROWS - thumb_index_tune; // Scrolled-up lines
      #define OTSCROL(L) (Oscroll + (L))
      #define OTVISI(L) WITHIN(OTSCROL(L), 0, ThumbMROWS)

      if (HMI_flag.language < Language_Max) {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Setup, 27, TUNE_MENU_START_Y); // Title
      } else {
        ;
      }

      if (OTVISI(0))
        Thumb_Draw_Back_First(select_tune.now == 0);  // < Back
      if (OTVISI(TUNE_CASE_SPEED))
        Thumb_Item_Tune_Speed(OTSCROL(TUNE_CASE_SPEED));  // Speed

      #if HAS_HOTEND
        if (OTVISI(TUNE_CASE_TEMP))
          Thumb_Item_Tune_Temp(OTSCROL(TUNE_CASE_TEMP));  // Hotend Temp

        if (OTVISI(TUNE_CASE_FLOW))
          Thumb_Item_Tune_Flow(OTSCROL(TUNE_CASE_FLOW));  // Flow
      #endif

      #if HAS_HEATED_BED
        if (OTVISI(TUNE_CASE_BED))
          Thumb_Item_Tune_Bed(OTSCROL(TUNE_CASE_BED));  // Bed Temp

        if (OTVISI(TUNE_CASE_FAN))
          Thumb_Item_Tune_Fan(OTSCROL(TUNE_CASE_FAN));  // Fan Speed
      #endif
      #if HAS_ZOFFSET_ITEM
        if (OTVISI(TUNE_CASE_ZOFF))
          Thumb_Item_Tune_Zoffset(OTSCROL(TUNE_CASE_ZOFF));  // Z offset
      #endif

      if (select_tune.now)
        Thumb_Draw_Menu_Cursor(OTSCROL(select_tune.now));
    }
#endif    
// ! End new menu tests <<<<<<<<<<<<<<

void draw_max_en(const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 245, 119, 271, 130, LBLX, line); // "max"
}
void draw_max_accel_en(const uint16_t line)
{
  draw_max_en(line);
  DWIN_Frame_AreaCopy(1, 1, 135, 79, 145, LBLX + 30, line); // "Acceleration" rock_20210919
}
void draw_speed_en(const uint16_t inset, const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 184, 119, 224, 132, LBLX + 30, line); // "speed"
}
void draw_jerk_en(const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 64, 119, 106, 129, LBLX + 30, line); // "jerk"
}
void draw_steps_per_mm(const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 1, 149, 120, 161, LBLX, line); // "steps per mm"
}


#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  void draw_input_shaping(const uint16_t line)
  {
    // There's no graphical asset for this label, so we just write it as string
    DWIN_Draw_Label(line, GET_TEXT_F(MSG_INPUT_SHAPING));
  }
#endif
// void draw_lin_adv(const uint16_t line)
// {
//   // There's no graphical asset for this label, so we just write it as string
//   DWIN_Draw_Label(line, F("Linear Advance"));
//   Draw_Menu_Line(line - 2, ICON_Motion);
// }

#if ENABLED(DWIN_SKEW_MENU)
  void Draw_Skew_Menu(const uint16_t line)
  {
    // There's no graphical asset for this label, so we just write it as string
    DWIN_Draw_Label(line, F("Skew Correction"));
  }
#endif


void say_x(const uint16_t inset, const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 95, 104, 102, 114, LBLX + inset, line); // "x"
}
void say_y(const uint16_t inset, const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 104, 104, 110, 114, LBLX + inset, line); // "y"
}
void say_z(const uint16_t inset, const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 112, 104, 120, 114, LBLX + inset, line); // "z"
}
void say_e(const uint16_t inset, const uint16_t line)
{
  DWIN_Frame_AreaCopy(1, 237, 119, 244, 129, LBLX + inset, line); // "e"
}

void Draw_Motion_Menu()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true);           // Rock 20230529
  HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
  if (HMI_flag.language < Language_Max)
  {
    // DWIN_Frame_TitleCopy(1, 1, 16, 28, 28);                                              //"Motion"
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Motion_Title, TITLE_X, TITLE_Y);
    // DWIN_Frame_AreaCopy(1, 173, 133, 228, 147, LBLX, MBASE(MOTION_CASE_RATE));           //Max speed
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MaxSpeed, 42, MBASE(MOTION_CASE_RATE) + JPN_OFFSET);
    // DWIN_Frame_AreaCopy(1, 173, 133, 200, 147, LBLX, MBASE(MOTION_CASE_ACCEL));         //Max...
    // DWIN_Frame_AreaCopy(1, 28, 149, 69, 161, LBLX + 27, MBASE(MOTION_CASE_ACCEL) + 1);  //Acceleration
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Acc, 42, MBASE(MOTION_CASE_ACCEL) + JPN_OFFSET);
#if HAS_CLASSIC_JERK
    // DWIN_Frame_AreaCopy(1, 173, 133, 200, 147, LBLX, MBASE(MOTION_CASE_JERK));        //Max
    // DWIN_Frame_AreaCopy(1, 1, 180, 28, 192, LBLX + 27, MBASE(MOTION_CASE_JERK) + 1);
    // DWIN_Frame_AreaCopy(1, 202, 133, 228, 147, LBLX + 54, MBASE(MOTION_CASE_JERK));   //Jerk
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Corner, 42, MBASE(MOTION_CASE_JERK) + JPN_OFFSET);
#endif
    // DWIN_Frame_AreaCopy(1, 153, 148, 194, 161, LBLX, MBASE(MOTION_CASE_STEPS));         //Flow ratio
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Step, 42, MBASE(MOTION_CASE_STEPS) + JPN_OFFSET);

    #if ENABLED(DWIN_INPUT_SHAPING_MENU)
      draw_input_shaping(MBASE(MOTION_CASE_INPUT_SHAPING) + 2); // "Input shaping"
    #endif  
    
    #if ENABLED(DWIN_SKEW_MENU)
      Draw_Skew_Menu(MBASE(MOTION_CASE_SKEW) + 2);              // "Skew Correction"
      // draw_lin_adv(MBASE(MOTION_CASE_LINADV) + 2); // "Linear Advance"
    #endif  
  }
  else
  {
#ifdef USE_STRING_HEADINGS
    Draw_Title(GET_TEXT_F(MSG_MOTION));
#else
    DWIN_Frame_TitleCopy(1, 144, 16, 189, 26); // "motion"
#endif
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(MOTION_CASE_RATE), F("Feedrate"));
    DWIN_Draw_Label(MBASE(MOTION_CASE_ACCEL), GET_TEXT_F(MSG_ACCELERATION));
#if HAS_CLASSIC_JERK
    DWIN_Draw_Label(MBASE(MOTION_CASE_JERK), GET_TEXT_F(MSG_JERK));
#endif // HAS_CLASSIC_JERK
    DWIN_Draw_Label(MBASE(MOTION_CASE_STEPS), GET_TEXT_F(MSG_STEPS_PER_MM));
    #if ENABLED(DWIN_INPUT_SHAPING_MENU)
    DWIN_Draw_Label(MBASE(MOTION_CASE_INPUT_SHAPING), GET_TEXT_F(MSG_INPUT_SHAPING));
    #endif
#else // USE_STRING_TITLES
    draw_max_en(MBASE(MOTION_CASE_RATE));
    draw_speed_en(27, MBASE(MOTION_CASE_RATE));  // "Max Speed"
    draw_max_accel_en(MBASE(MOTION_CASE_ACCEL)); // "Max Acceleration"
#if HAS_CLASSIC_JERK
    draw_max_en(MBASE(MOTION_CASE_JERK));
    draw_jerk_en(MBASE(MOTION_CASE_JERK)); // "Max Jerk"
#endif // HAS_CLASSIC_JERK
    draw_steps_per_mm(MBASE(MOTION_CASE_STEPS));              // "steps per mm"

    
    #if ENABLED(DWIN_INPUT_SHAPING_MENU)
      draw_input_shaping(MBASE(MOTION_CASE_INPUT_SHAPING) + 2); // "Input shaping"
    #endif  
    // draw_lin_adv(MBASE(MOTION_CASE_LINADV) + 2); // "Linear Advance"
    #if ENABLED(DWIN_SKEW_MENU)
      Draw_Skew_Menu(MBASE(MOTION_CASE_SKEW) + 2);    // "Skew Correction"
    #endif  
#endif // USE_STRING_TITLES
  }

  Draw_Back_First(select_motion.now == 0);
  if (select_motion.now)
    Draw_Menu_Cursor(select_motion.now);

  uint8_t i = 0;
#define _MOTION_ICON(N) Draw_Menu_Line(++i, ICON_MaxSpeed + (N) - 1)
  _MOTION_ICON(MOTION_CASE_RATE); // max speed line
  Draw_More_Icon(i); //  max speed more icon

  _MOTION_ICON(MOTION_CASE_ACCEL); // max acceleration line
  Draw_More_Icon(i); // max acceleration more icon

#if HAS_CLASSIC_JERK
  _MOTION_ICON(MOTION_CASE_JERK);
  Draw_More_Icon(i);
  Draw_Menu_Icon(MOTION_CASE_JERK, ICON_MaxJerk);
#endif

  _MOTION_ICON(MOTION_CASE_STEPS); // steps per mm line
  Draw_More_Icon(i); // steps per mm more icon

  #if ENABLED(DWIN_INPUT_SHAPING_MENU)
    Draw_Menu_Line(++i, ICON_Setspeed); // input shaping line
    Draw_More_Icon(i); // input shaping more icon
  #endif  

  #if ENABLED(DWIN_SKEW_MENU)
    Draw_Menu_Line(++i, ICON_PrintSize); // skew correction line
    Draw_More_Icon(i); // skew correction more icon
  #endif  
}

//
// Draw Popup Windows
//
#if HAS_HOTEND || HAS_HEATED_BED
/*
  toohigh: alarm type: 1 too high 0 too low
  Error_id: 0 nozzle non-0 heating bed
*/
void DWIN_Popup_Temperature(const bool toohigh, int8_t Error_id)
{
  Clear_Popup_Area();
  Draw_Popup_Bkgd_105();
#if ENABLED(DWIN_CREALITY_480_LCD)
  if (toohigh)
  {
    DWIN_ICON_Show(ICON, ICON_TempTooHigh, 102, 165);
    delay(2);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempHigh, 14, 222);
      delay(2);
    }
    else
    {
      DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Window, 36, 300, F("Nozzle or Bed temperature"));
      DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Window, 92, 300, F("is too high"));
    }
  }
  else
  {
    DWIN_ICON_Show(ICON, ICON_TempTooLow, 102, 165);
    delay(2);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempLow, 14, 222);
      delay(5);
    }
  }
#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (toohigh) // too high
  {
    DWIN_ICON_Show(ICON, ICON_TempTooHigh, 82, 45);
    delay(5);
    if (Error_id) // hot bed
    {
      if (HMI_flag.language < Language_Max)
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bed_HIGH, 14, 134);
        delay(5);
      }
    }
    else // nozzle
    {
      if (HMI_flag.language < Language_Max)
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempHigh, 14, 134);
        delay(5);
      }
    }
  }
  else // too low
  {
    DWIN_ICON_Show(ICON, ICON_TempTooLow, 82, 45);
    delay(2);
    if (Error_id) // hot bed
    {
      if (HMI_flag.language < Language_Max)
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bed_LOW, 14, 134);
        delay(5);
      }
    }
    else // nozzle
    {
      if (HMI_flag.language < Language_Max)
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempLow, 14, 134);
        delay(5);
      }
    }
  }
#endif
}

#endif

void Draw_Popup_Bkgd_60()
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Window, 14, 60, 258, 330);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Window, 6, 30, 232, 240);
#endif
}

#if HAS_HOTEND
void Popup_Window_ETempTooLow()
{
  Clear_Main_Window();
  Draw_Popup_Bkgd_60();
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Not_Filter_Show(ICON, ICON_TempTooLow, 94, 44);
  delay(2);
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempLow, 14, 136);
    delay(2);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 79, 194);
    delay(2);
  }
#endif
}
#endif

void Draw_PID_Error()
{
  Clear_Main_Window();
  Draw_Popup_Bkgd_60();
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Show(ICON, ICON_TempTooLow, 102, 105);
  if (HMI_flag.language < Language_Max)
  {
    if (1 == HMI_flag.PID_ERROR_FLAG)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempLow, 14, 190);
    }
    else
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bed_LOW, 14, 190);
    }
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 86, 280);
  }
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Show(ICON, ICON_TempTooLow, 94, 44);
  if (HMI_flag.language < Language_Max)
  {
    if (1 == HMI_flag.PID_ERROR_FLAG)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempLow, 14, 136);
    }
    else
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bed_LOW, 14, 136);
    }
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 79, 194);
  }
#endif
}

void Popup_Window_Resume()
{
  Clear_Popup_Area();
  Draw_Popup_Bkgd_105();
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PowerLoss, 14, 25 + 20);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, 26, 194);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Powerloss_go, 132, 194);
  }
  else
  {
  }
#endif
}

void Leveling_Error()
{
  Clear_Main_Window();
  Draw_Popup_Bkgd_60();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  // DWIN_ICON_Show(ICON, ICON_TempTooHigh, 82, 45);
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_LEVEL_ERROR, WORD_LEVELING_ERR_X, WORD_LEVELING_ERR_Y);
    //  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_TempHigh, 14, 134);
  }
  delay(2);
  DWIN_ICON_Not_Filter_Show(ICON, ICON_LEVELING_ERR, ICON_LEVELING_ERR_X, ICON_LEVELING_ERR_Y);
  delay(2);
}
// 参数：state:
// enum Auto_Hight_Stage:uint8_t{Nozz_Start,Nozz_Hot,Nozz_Clear,Nozz_Hight,Nozz_Finish};
void Popup_Window_Height(uint8_t state)
{
  Clear_Main_Window();
  // Draw popup bkgd 60();
  HMI_flag.High_Status = state;        // Assign value to high state and display dynamically
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
                                       //  DWIN_ICON_Show(ICON, ICON_BLTouch, 82, 45);

  // Nozzle heating; nozzle cleaning; nozzle height entry
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_NOZZLE_HOT, WORD_NOZZ_HOT_X, WORD_NOZZ_HOT_Y);                                 // Nozzle heating entry
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_NOZZLE_CLRAR, WORD_NOZZ_HOT_X, WORD_NOZZ_HOT_Y + WORD_Y_SPACE);                // Nozzle cleaning entry
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_NOZZLE_HIGHT, WORD_NOZZ_HOT_X, WORD_NOZZ_HOT_Y + WORD_Y_SPACE + WORD_Y_SPACE); // Nozzle cleaning entry
  }
  // Nozzle heating; nozzle cleaning; nozzle height entry
  switch (state)
  {
  case Nozz_Start:
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_AUTO_HIGHT_TITLE, WORD_TITLE_X, WORD_TITLE_Y);                              // to high school
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HEAT_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y);                               // Nozzle not heated icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_CLEAR_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE);               // Nozzle dirty icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HIGH_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE + ICON_Y_SPACE); // Nozzle not aligned icon
    break;
  case Nozz_Hot:
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_AUTO_HIGHT_TITLE, WORD_TITLE_X, WORD_TITLE_Y);                              // to high school
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HEAT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y);                                   // Nozzle heating unfinished icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_CLEAR_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE);               // Nozzle cleaning icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HIGH_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE + ICON_Y_SPACE); // Nozzle to height icon
    break;
  case Nozz_Clear:
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_AUTO_HIGHT_TITLE, WORD_TITLE_X, WORD_TITLE_Y);                              // to high school
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HEAT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y);                                   // Nozzle heating unfinished icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_CLEAR, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE);                   // Nozzle cleaning icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HIGH_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE + ICON_Y_SPACE); // Nozzle to height icon
    break;
  case Nozz_Hight:
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_AUTO_HIGHT_TITLE, WORD_TITLE_X, WORD_TITLE_Y);                          // to high school
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HEAT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y);                               // Nozzle heating unfinished icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_CLEAR, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE);               // Nozzle cleaning icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HIGH, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE + ICON_Y_SPACE); // Nozzle to height icon
    break;
  case Nozz_Finish:
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_LEVEL_FINISH, WORD_TITLE_X, WORD_TITLE_Y);                              // finish high
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HEAT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y);                               // Nozzle heating unfinished icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_CLEAR, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE);               // Nozzle cleaning icon
    DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HIGH, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE + ICON_Y_SPACE); // Nozzle to height icon
    break;

  default:
    break;
  }

  DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_LINE, LINE_X, LINE_Y);
  DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_LINE, LINE_X, LINE_Y + LINE_Y_SPACE);
#endif
}

void Popup_Window_Home(const bool parking /*=false*/)
{
  Clear_Main_Window();
  Draw_Popup_Bkgd_60();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Show(ICON, ICON_BLTouch, 82, 45);
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Homeing, 14, 134);
  }
#endif
}

void Popup_Window_Feedstork_Tip(bool parking /*=false*/)
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true); // rock_20230529
// Draw_Popup_Bkgd_60();
#if ENABLED(DWIN_CREALITY_320_LCD)
  if (parking)
  {
    DWIN_ICON_Show(ICON, ICON_STORKING_TIP, 50, 25);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_STORKING_TIP1, 24, 174); // Tips for 45° oblique cutting supplies
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_IN_TITLE, 29, 1);        // Feed title
    }
  }
  else
  {
    DWIN_ICON_Show(ICON, ICON_OUT_STORKING_TIP, 50, 25);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_OUT_STORKING_TIP2, 24, 174); // Tips for 45° oblique cutting supplies
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_OUT_TITLE, 29, 1);           // Feed title
    }
  }
#endif
}
void Popup_Window_Feedstork_Finish(bool parking /*=false*/)
{
  // Clear main window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, DWIN_WIDTH - 1, 320 - 1);
// Draw popup bkgd 60();
#if ENABLED(DWIN_CREALITY_320_LCD)
  if (parking) // Feed confirmation
  {
    DWIN_ICON_Show(ICON, ICON_STORKED_TIP, 50, 25);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_STORKING_TIP2, 24, 174); // free zhi
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_IN_TITLE, 29, 1);        // Feed title
    }
  }
  else // Return confirmation
  {
    DWIN_ICON_Show(ICON, ICON_OUT_STORKED_TIP, 50, 25);
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_OUT_STORKED_TIP2, 24, 174); // Tips for 45° oblique cutting supplies
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_OUT_TITLE, 29, 1);          // Feed title
    }
  }

#endif
}
// rock_20211025 上电回零提示
// static void Electricity_back_to_zero(const bool parking/*=false*/)
// {
//   Clear_Main_Window();
//   Draw_Popup_Bkgd_60();
//   DWIN_ICON_Show(ICON, ICON_BLTouch, 101, 105);
//   if (HMI_flag.language<Language_Max)
//   {
//     // rock_20211025
//     DWIN_ICON_Show(ICON, ICON_Power_On_Home_C, 14, 205);
//   }
//   else
//   {
//     DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Window, (250 -8 *(parking ? 7 : 15)) /2, 230, parking ? F("Parking") : F("Moving axis init..."));
//     DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Window, (250 -8 *23) /2, 260, F("This operation is forbidden!"));
//     DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Window, (250 -8 *23) /2, 290, F("We need to go back to zero."));
//   }
// }
#if ENABLED(SHOW_GRID_VALUES) // If the leveling value is displayed
static uint16_t Choose_BG_Color(float offset_value)
{
  uint16_t fill_color;
  // fill color
  if (HMI_flag.Need_boot_flag)
    fill_color = Flat_Color;
  else
  {
    if ((offset_value > Slope_Big_Max) || (offset_value < Slope_Big_Min))
      fill_color = Slope_Big; //
    else if ((offset_value > Slope_Small_Max) || (offset_value < Slope_Small_Min))
      fill_color = Slope_Small; //
    else if ((offset_value > Relatively_Flat_Max) || (offset_value < Relatively_Flat_Min))
      fill_color = Relatively_Flat; //
    else
      fill_color = Flat_Color; //
  }
  return fill_color;
}
/*
   mesh_Count: The coordinates of the mesh points that need to be processed
  Set_En: 1 Need to set the background color manually 0 Set the background color automatically 2
  Set_BG_Color: The background color that needs to be set manually.
  Note: if(0==Set_En && 0!=Set_BG_Color) means that only the background color of the font is changed to Set_BG_Color, and the color of the selected block is not changed.
*/
void Draw_Dots_On_Screen(xy_int8_t *mesh_Count, uint8_t Set_En, uint16_t Set_BG_Color)
{ // Calculate position, fill color, fill value

  uint16_t value_LU_x, value_LU_y;
  uint16_t rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y;
  uint16_t rec_fill_color;
  float z_offset_value = 0;
  // static float first_num = 0;
  if (HMI_flag.Need_boot_flag)
    z_offset_value = G29_level_num;
  else
    z_offset_value = bedlevel.z_values[mesh_Count->x][mesh_Count->y];
  if (checkkey != Leveling && checkkey != Level_Value_Edit)
    return; // The leveling value is displayed only when running in the leveling interface.

  // Calculate rectangular area
  rec_LU_x = Rect_LU_X_POS + mesh_Count->x * X_Axis_Interval;
  // Rec lu y=rect lu y pos+mesh count >y*y axis interval;
  rec_LU_y = Rect_LU_Y_POS - mesh_Count->y * Y_Axis_Interval;
  rec_RD_x = Rect_RD_X_POS + mesh_Count->x * X_Axis_Interval; // Bottom right X
  rec_RD_y = Rect_RD_Y_POS - mesh_Count->y * Y_Axis_Interval; // Bottom right Y
  // The position of the compensation value
  value_LU_x = rec_LU_x + (rec_RD_x - rec_LU_x) / 2 - CELL_TEXT_WIDTH / 2;
  // Value read y=rec read y+4;
  value_LU_y = rec_LU_y + (rec_RD_y - rec_LU_y) / 2 - CELL_TEXT_HEIGHT / 2 + 1;

  // fill color
  if (!Set_En)
    rec_fill_color = Choose_BG_Color(z_offset_value); // Automatically set
  else if (1 == Set_En)
    rec_fill_color = Set_BG_Color; // Manually fill the selected block color,
  else
    rec_fill_color = Select_Color; //

  // if(mesh_Count->x==0 && mesh_Count->y==0) z_offset_value=-8.36;

  if (2 == Set_En) //  0==Set_En && 0==Set_BG_Color only fills the selected block color
  {
    DWIN_Draw_Rectangle(1, Color_Bg_Black, rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y);
    DWIN_Draw_Rectangle(0, rec_fill_color, rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y);                                      // The selected block is black
    DWIN_Draw_Z_Offset_Float(font6x12, Color_White, rec_fill_color, 1, 2, value_LU_x, value_LU_y, z_offset_value * 100); // Upper left corner coordinates
  }
  else if (1 == Set_En)
  {
    // DWIN_Draw_Rectangle(1, Color_Bg_Black, rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y);
    DWIN_Draw_Rectangle(1, rec_fill_color, rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y);
    DWIN_Draw_Z_Offset_Float(font6x12, Color_Bg_Black, rec_fill_color, 1, 2, value_LU_x, value_LU_y, z_offset_value * 100); // Upper left corner coordinates
  }
  else //  0==Set_En && 0==Set_BG_Color only fills the selected block color
  {
    // // PRINT_LOG("rec_LU_x = ", rec_LU_x, "rec_LU_y =", rec_LU_y," rec_RD_x = ", rec_RD_x,"rec_RD_y = ", rec_RD_y);
    DWIN_Draw_Rectangle(1, Color_Bg_Black, rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y);
    DWIN_Draw_Rectangle(0, rec_fill_color, rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y);
    if (HMI_flag.Need_boot_flag)
    {
      if (z_offset_value < 10)
        DWIN_Draw_Z_Offset_Float(font6x12, rec_fill_color, Color_Bg_Black, 2, 0, value_LU_x + 2, value_LU_y, z_offset_value); // Upper left corner coordinates
      else
        DWIN_Draw_Z_Offset_Float(font6x12, rec_fill_color, Color_Bg_Black, 2, 0, value_LU_x + 6, value_LU_y, z_offset_value); // Upper left corner coordinates
    }
    else
    {
      DWIN_Draw_Z_Offset_Float(font6x12, rec_fill_color /*Color white*/, Color_Bg_Black, 1, 2, value_LU_x, value_LU_y, z_offset_value * 100); // Upper left corner coordinates
    }
  }
}

void Refresh_Leveling_Value() // Refresh leveling values
{
  xy_int8_t Grid_Count = {0};
  for (Grid_Count.x = 0; Grid_Count.x < GRID_MAX_POINTS_X; Grid_Count.x++)
  {
    // if(2==Grid_Count.x)delay(50); //This parameter must be present, otherwise the refresh will be abnormal.
    for (Grid_Count.y = 0; Grid_Count.y < GRID_MAX_POINTS_Y; Grid_Count.y++)
    {
      Draw_Dots_On_Screen(&Grid_Count, 0, 0);
      delay(20); // This parameter must be present, otherwise the refresh will be abnormal.
    }
  }
}
#endif
#if HAS_ONESTEP_LEVELING

void Popup_Window_Leveling()
{
  Clear_Main_Window();
  Draw_Popup_Bkgd_60();
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, DWIN_WIDTH, 320 - 1);
  Clear_Menu_Area();
#if ENABLED(SHOW_GRID_VALUES) // Show grid values
  // Add a grid chart
  DWIN_Draw_Rectangle(0, Color_Yellow, OUTLINE_LEFT_X, OUTLINE_LEFT_Y, OUTLINE_RIGHT_X, OUTLINE_RIGHT_Y); // frame
  if (HMI_flag.Edit_Only_flag)
  {
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_LEVELING_EDIT, BUTTON_EDIT_X, BUTTON_EDIT_Y); // 0x97 Edit button
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_OK_X, BUTTON_OK_Y);           // Confirm button
    Draw_Leveling_Highlight(0);                                                                         // Default selection is 0
  }
#else                         //
  // Draw_Popup_Bkgd_60();
  // DWIN_ICON_Show(ICON, ICON_AutoLeveling, 82, 45);
#endif
  if (HMI_flag.language < Language_Max)
  {
#if ENABLED(SHOW_GRID_VALUES) // Show grid values
    if (checkkey == Control)
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_EDIT_DATA_TITLE, TITLE_X, TITLE_Y); // Show to top
    //  DWIN_ICON_Show(HMI_flag.language ,LANGUAGE_leveling, WORD_TITLE_X, WORD_TITLE_Y); //Show to top
    else
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_leveing, WORD_TITLE_X, WORD_TITLE_Y); // Show to top
#else
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_leveing, 14, 134);
#endif
  }
#endif
}
#endif

void Draw_Show_G_Select_Highlight(const bool sel)
{
  HMI_flag.select_flag = sel;
  uint16_t c1 = sel ? Button_Select_Color : All_Black,
           c2 = sel ? All_Black : Button_Select_Color,
           c3 = sel ? All_Black : Button_Select_Color;

#if ENABLED(DWIN_CREALITY_320_LCD)

  switch (select_show_pic.now)
  {
#if ENABLED(USER_LEVEL_CHECK)
  case 0:
    c1 = All_Black;
    c2 = All_Black;
    c3 = Button_Select_Color;
    break;
#else

#endif
  case 1:
    c1 = All_Black;
    c2 = Button_Select_Color;
    c3 = All_Black;
    break;
  case 2:
    c1 = Button_Select_Color;
    c2 = All_Black;
    c3 = All_Black;
    break;
  default:
    break;
  }
  DWIN_Draw_Rectangle(0, c1, BUTTON_X - 1, BUTTON_Y - 1, BUTTON_X + 82, BUTTON_Y + 32);
  DWIN_Draw_Rectangle(0, c1, BUTTON_X - 2, BUTTON_Y - 2, BUTTON_X + 83, BUTTON_Y + 33);
  DWIN_Draw_Rectangle(0, c2, BUTTON_X + BUTTON_OFFSET_X - 1, BUTTON_Y - 1, BUTTON_X + BUTTON_OFFSET_X + 82, BUTTON_Y + 32);
  DWIN_Draw_Rectangle(0, c2, BUTTON_X + BUTTON_OFFSET_X - 2, BUTTON_Y - 2, BUTTON_X + BUTTON_OFFSET_X + 83, BUTTON_Y + 33);
#if ENABLED(USER_LEVEL_CHECK) // Using the leveling calibration function
  DWIN_Draw_Rectangle(0, c3, ICON_ON_OFF_X - 1, ICON_ON_OFF_Y - 1, ICON_ON_OFF_X + 36, ICON_ON_OFF_Y + 21);
  DWIN_Draw_Rectangle(0, c3, ICON_ON_OFF_X - 2, ICON_ON_OFF_Y - 2, ICON_ON_OFF_X + 37, ICON_ON_OFF_Y + 22);
#endif
#endif
}

void Draw_Select_Highlight(const bool sel)
{
  HMI_flag.select_flag = sel;
  const uint16_t c1 = sel ? Button_Select_Color : Color_Bg_Window,
                 c2 = sel ? Color_Bg_Window : Button_Select_Color;
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_Rectangle(0, c1, 25, 279, 126, 318);
  DWIN_Draw_Rectangle(0, c1, 24, 278, 127, 319);
  DWIN_Draw_Rectangle(0, c2, 145, 279, 246, 318);
  DWIN_Draw_Rectangle(0, c2, 144, 278, 247, 319);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(0, c1, 25, 193, 108, 226);
  DWIN_Draw_Rectangle(0, c1, 24, 192, 109, 227);
  DWIN_Draw_Rectangle(0, c2, 131, 193, 214, 226);
  DWIN_Draw_Rectangle(0, c2, 130, 192, 215, 227);
#endif
}


#if ENABLED(DWIN_RENDER_THUMBNAIL)

void Draw_ThumbSelect_Highlight(const bool sel)
{
  HMI_flag.select_flag = sel;
  const uint16_t c1 = sel ? Button_Select_Color : Color_Bg_Window,
                 c2 = sel ? Color_Bg_Window : Button_Select_Color;

  DWIN_Draw_Rectangle(0, c1, 25, 193, 108, 226);
  DWIN_Draw_Rectangle(0, c1, 24, 192, 109, 227);
  DWIN_Draw_Rectangle(0, c2, 131, 193, 214, 226);
  DWIN_Draw_Rectangle(0, c2, 130, 192, 215, 227);

}

void Clear_Thumb_UpperArea(){
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, 240, 124);

}
void Clear_Thumb_Area()
{
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 123, 240, 319);
}
#endif

void Popup_window_PauseOrStop()
{
  OctoRefresh = false;
  Clear_Main_Window();
  Draw_Popup_Bkgd_60();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (HMI_flag.language < Language_Max)
  {
    if (select_print.now == 1)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PausePrint, 14, 45);
    }
    else if (select_print.now == 2)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_StopPrint, 14, 45);
    }
    else if (select_print.now == 20)
    {
      DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_White, Color_Bg_Window, 14, 45, F("Reset Settings?"));
    }

    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 26, 194);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, 132, 194);
    // DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 26, 194);
    // DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, 132, 194);
  }
  else
  {
  }
  Draw_Select_Highlight(true);
#endif
}
// Boot boot popup
void Popup_window_boot(uint8_t type_popup)
{
  Clear_Main_Window();
  // Draw popup bkgd 60();
  DWIN_Draw_Rectangle(1, Color_Bg_Window, POPUP_BG_X_LU, POPUP_BG_Y_LU, POPUP_BG_X_RD, POPUP_BG_Y_RD);
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
#if ENABLED(DWIN_CREALITY_480_LCD)
#elif ENABLED(DWIN_CREALITY_320_LCD)
  switch (type_popup)
  {
  case Clear_nozz_bed:
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_CLEAR_HINT, WORD_HINT_CLEAR_X, WORD_HINT_CLEAR_Y);
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_BOOT_X, BUTTON_BOOT_Y); // OK button
      // Add a white selection block
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 1, BUTTON_BOOT_Y - 1, BUTTON_BOOT_X + 82, BUTTON_BOOT_Y + 32);
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 2, BUTTON_BOOT_Y - 2, BUTTON_BOOT_X + 83, BUTTON_BOOT_Y + 33);
    }
    break;
  case High_faild_clear:
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Not_Filter_Show(ICON, ICON_HIGH_ERR, ICON_HIGH_ERR_X, ICON_HIGH_ERR_Y); // OK button
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_HIGH_ERR_CLEAR, WORD_HIGH_CLEAR_X, WORD_HIGH_CLEAR_Y);
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_BOOT_X, BUTTON_BOOT_Y); // OK button
      // Add a white selection block
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 1, BUTTON_BOOT_Y - 1, BUTTON_BOOT_X + 82, BUTTON_BOOT_Y + 32);
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 2, BUTTON_BOOT_Y - 2, BUTTON_BOOT_X + 83, BUTTON_BOOT_Y + 33);
    }
    break;
  case Level_faild_QR:
    if (HMI_flag.language < Language_Max)
    {
      if (Chinese == HMI_flag.language)
        DWIN_ICON_Not_Filter_Show(ICON, ICON_Level_ERR_QR_CH, ICON_LEVEL_ERR_X, ICON_LEVEL_ERR_Y);
      else
        DWIN_ICON_Not_Filter_Show(ICON, ICON_Level_ERR_QR_EN, ICON_LEVEL_ERR_X, ICON_LEVEL_ERR_Y);
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_SCAN_QR, WORD_SCAN_QR_X, WORD_SCAN_QR_Y);
    }
    break;
  case Boot_undone:
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_BOOT_undone, WORD_HINT_CLEAR_X, WORD_HINT_CLEAR_Y);
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_BOOT_X, BUTTON_BOOT_Y); // OK button
      // Add a white selection block
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 1, BUTTON_BOOT_Y - 1, BUTTON_BOOT_X + 82, BUTTON_BOOT_Y + 32);
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 2, BUTTON_BOOT_Y - 2, BUTTON_BOOT_X + 83, BUTTON_BOOT_Y + 33);
    }
  case CRTouch_err:
    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_CRTouch_error, WORD_HINT_CLEAR_X, WORD_HINT_CLEAR_Y);
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_BOOT_X, BUTTON_BOOT_Y); // OK button
      // Add a white selection block
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 1, BUTTON_BOOT_Y - 1, BUTTON_BOOT_X + 82, BUTTON_BOOT_Y + 32);
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 2, BUTTON_BOOT_Y - 2, BUTTON_BOOT_X + 83, BUTTON_BOOT_Y + 33);
    }
    break;
  case UnknownError:
    if (HMI_flag.language < Language_Max)
    {
      DWIN_Draw_String(false, false, font10x20, Color_Red, Color_Bg_Black, WORD_HINT_CLEAR_X, WORD_HINT_CLEAR_Y, F("Unknown error"));
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_BOOT_X, BUTTON_BOOT_Y); // OK button
      // Add a white selection block
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 1, BUTTON_BOOT_Y - 1, BUTTON_BOOT_X + 82, BUTTON_BOOT_Y + 32);
      DWIN_Draw_Rectangle(0, Button_Select_Color, BUTTON_BOOT_X - 2, BUTTON_BOOT_Y - 2, BUTTON_BOOT_X + 83, BUTTON_BOOT_Y + 33);
    }
    break;
  default:
    break;
  }
#endif
}
void Draw_Printing_Screen()
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Printing, TITLE_X, TITLE_Y); // Printing title
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PrintTime, 43, 181);         // Printing time
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_RemainTime, 177, 181);       // time left
  }
#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Printing, TITLE_X, TITLE_Y);                         // Printing title
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PrintTime, WORD_PRINT_TIME_X, WORD_PRINT_TIME_Y);    // Printing time
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_RemainTime, WORD_RAMAIN_TIME_X, WORD_RAMAIN_TIME_Y); // time left
  }
#endif
}

void Draw_Print_ProgressBar()
{
// DWIN_ICON_Not_Filter_Show(ICON, ICON_Bar, 15, 98);
// DWIN_Draw_Rectangle(1, BarFill_Color, 16 + ui.get_progress_percent() *240 /100, 98, 256, 110); //rock_20210917
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Not_Filter_Show(Background_ICON, Background_min + ui.get_progress_percent(), 15, 98);

  DWIN_Draw_IntValue(true, true, 0, font8x16, Percent_Color, Color_Bg_Black, 3, 109, 133, ui.get_progress_percent());
  DWIN_Draw_String(false, false, font8x16, Percent_Color, Color_Bg_Black, 133 + 15, 133 - 3, F("%")); // Rock 20220728
#elif ENABLED(DWIN_CREALITY_320_LCD)
  #if ENABLED(DWIN_RENDER_THUMBNAIL)
    if(hasThumbnail)
    {
      DWIN_ICON_Not_Filter_Show(Background_ICON, BG_PRINTING_CIRCLE_MIN + ui.get_progress_percent(), 125, 27);
      //TERN_(M9001_DRAW_PROTOCOL, HostPrint::progress_caption());
    }else{
      DWIN_ICON_Not_Filter_Show(Background_ICON, BG_PRINTING_CIRCLE_MIN + ui.get_progress_percent(), ICON_PERCENT_X, ICON_PERCENT_Y);
    }
  #else
    DWIN_ICON_Not_Filter_Show(Background_ICON, BG_PRINTING_CIRCLE_MIN + ui.get_progress_percent(), ICON_PERCENT_X, ICON_PERCENT_Y);
    // DWIN_Draw_IntValue(true, true, 0, font8x16, Percent_Color, Color_Bg_Black, 3, NUM_PRECENT_X, NUM_PRECENT_Y, ui.get_progress_percent());
    // DWIN_Draw_String(false, false, font8x16, Percent_Color, Color_Bg_Black, PRECENT_X, PRECENT_Y, F("%"));
  #endif
#endif
}

void Draw_Print_ProgressElapsed()
{
  bool temp_flash_elapsed_time = false;
  static bool temp_elapsed_record_flag = true;
  duration_t elapsed = print_job_timer.duration(); // print timer
#if ENABLED(DWIN_CREALITY_480_LCD)
  if (elapsed.value < 360000) // Rock 20210903
  {
    temp_flash_elapsed_time = false;
    // If the remaining time 》100h, fill it with black and refresh the time
    if (temp_elapsed_record_flag != temp_flash_elapsed_time)
    {
      Clear_Print_Time();
    }
    DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 42, 212 + 3, elapsed.value / 3600);
    DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 66, 212 + 3, (elapsed.value % 3600) / 60);
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 58 + 6, 211, F(":"));
  }
  else
  {
    temp_flash_elapsed_time = true;
    if (temp_elapsed_record_flag != temp_flash_elapsed_time)
    {
      Clear_Print_Time();
    }
    DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 42, 212 + 3, F(">100H"));
  }
#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (elapsed.value < 360000)
  {
    temp_flash_elapsed_time = false;
    // If the remaining time 》100h, fill it with black and refresh the time
    if (temp_elapsed_record_flag != temp_flash_elapsed_time)
    {
      Clear_Print_Time();
    }

    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
      {
        
          DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 126, 123, elapsed.value / 3600);
          DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 150, 123, (elapsed.value % 3600) / 60);
          DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 149, 121, F(":"));
        
      }else{
        DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_PRINT_TIME_X, NUM_PRINT_TIME_Y, elapsed.value / 3600);
        DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_PRINT_TIME_X + 24, NUM_PRINT_TIME_Y, (elapsed.value % 3600) / 60);
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, NUM_PRINT_TIME_X + 22, NUM_PRINT_TIME_Y - 3, F(":"));
      }
    #else
      DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_PRINT_TIME_X, NUM_PRINT_TIME_Y, elapsed.value / 3600);
      DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_PRINT_TIME_X + 24, NUM_PRINT_TIME_Y, (elapsed.value % 3600) / 60);
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, NUM_PRINT_TIME_X + 22, NUM_PRINT_TIME_Y - 3, F(":"));
    #endif  
  
  }
  else
  {
    temp_flash_elapsed_time = true;
    if (temp_elapsed_record_flag != temp_flash_elapsed_time)
    {
      Clear_Print_Time();
    }
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
      {
        DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 126, 123, F(">100H"));
      }else{
        DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, NUM_PRINT_TIME_X, NUM_PRINT_TIME_Y, F(">100H"));
      }
    #else
      DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, NUM_PRINT_TIME_X, NUM_PRINT_TIME_Y, F(">100H"));
    #endif
  }
#endif
  temp_elapsed_record_flag = temp_flash_elapsed_time;
}

#if ENABLED(DWIN_RENDER_THUMBNAIL)
 
    void Draw_Layer_Number(bool force_refresh = false)
    {

      #if ENABLED(M9001_DRAW_PROTOCOL)
        if (force_refresh) HostPrint::refresh(true);
        return;
      #else
      if(!hasThumbnail) return; // rerturn if no thumbnail

      static int last_current_layer = -1;
      static int last_total_layer = -1;
      
      int current_layer = ui.get_current_layer();
      int total_layer = ui.get_total_layer_count();
      
      if (!force_refresh) {
        // Only redraw if values have changed
        if (current_layer == last_current_layer && total_layer == last_total_layer) {
          return;
        }
      }
      
      last_current_layer = current_layer;
      last_total_layer = total_layer;
      
      char buffer_layer[20];
      snprintf(buffer_layer, sizeof(buffer_layer), "%d/%d", current_layer, total_layer);

      // Clear the area and draw the string
      DWIN_Draw_Rectangle(1, Color_Bg_Black, 75, 165, 240, 177);
      DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, (DWIN_WIDTH + 80 - strlen(buffer_layer) * MENU_CHR_W) / 2, 165, buffer_layer); 
      #endif
    }


    #if ENABLED(OCTOPRINT_PLUGIN)
      void Draw_Print_Time(){
        
          DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 126, 123, ui.get_print_time() / 3600);
          DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 150, 123, (ui.get_print_time() % 3600) / 60);
          DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 149, 121, F(":"));
        
      }
    #endif  

#endif



void Draw_Print_ProgressRemain()
{
  bool temp_flash_remain_time = false;
  static bool temp_record_flag = true;
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (HMI_flag.cloud_printing_flag)
  {
    Clear_Remain_Time();
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
      {
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 126, 144, F("------"));
      }else{
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 153, 131 + 3, F("------"));
      }
    #else
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 153, 131 + 3, F("------"));
    #endif  
    return;
  }
  if (ui.get_remaining_time() < 360000) // Rock 20210903
  {
    temp_flash_remain_time = false;
    if (temp_record_flag != temp_flash_remain_time)
    {
      Clear_Remain_Time();
    }
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
      {
        DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 126, 144, ui.get_remaining_time() / 3600);
        DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, 150, 144, (ui.get_remaining_time() % 3600) / 60);
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 149, 143, F(":"));
      }else{
        DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_RAMAIN_TIME_X, NUM_RAMAIN_TIME_Y, ui.get_remaining_time() / 3600);
        DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_RAMAIN_TIME_X + 24, NUM_RAMAIN_TIME_Y, (ui.get_remaining_time() % 3600) / 60);
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, NUM_RAMAIN_TIME_X + 22, NUM_RAMAIN_TIME_Y - 3, F(":"));
      }
    #else
      DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_RAMAIN_TIME_X, NUM_RAMAIN_TIME_Y, ui.get_remaining_time() / 3600);
      DWIN_Draw_IntValue(true, true, 1, font8x16, Color_White, Color_Bg_Black, 2, NUM_RAMAIN_TIME_X + 24, NUM_RAMAIN_TIME_Y, (ui.get_remaining_time() % 3600) / 60);
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, NUM_RAMAIN_TIME_X + 22, NUM_RAMAIN_TIME_Y - 3, F(":"));
    #endif  
  }
  else
  {
    temp_flash_remain_time = true;
    if (temp_record_flag != temp_flash_remain_time)
    {
      Clear_Remain_Time();
    }
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
      {
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 126, 144, F(">100H"));
      }else{
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, NUM_RAMAIN_TIME_X, NUM_RAMAIN_TIME_Y, F(">100H"));
      }
    #else
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, NUM_RAMAIN_TIME_X, NUM_RAMAIN_TIME_Y, F(">100H"));
    #endif
  }
#endif
  temp_record_flag = temp_flash_remain_time;
}

void Popup_window_Filament(void)
{
  Clear_Main_Window();
  Draw_Popup_Bkgd_60();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
#if ENABLED(DWIN_CREALITY_480_LCD)
#elif ENABLED(DWIN_CREALITY_320_LCD)
                                       //  DWIN_Draw_Rectangle(1, Color_Bg_Blue, 0, 0, 240, 24);
  // DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, 240, 240);
  // DWIN_Draw_Rectangle(1, Color_Bg_Window, 14, 36, 239-13, 204);
  if (HMI_flag.language < Language_Max)
  {
    if (HMI_flag.filament_recover_flag)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_FilamentLoad, 14, 99); // rock_20220302
      // DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Powerloss_go, 26, 194);
    }
    else
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_FilamentUseup, 14, 99);
      // DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 26, 194);   //LANGUAGE_Powerloss_go
    }
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 26, 194);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_filament_cancel, 132, 194);
  }
  else
  {
  }
  Draw_Select_Highlight(true);
  // DWIN_Draw_Rectangle(0, Color_Bg_Window, 133, 169, 226, 202);
  // DWIN_Draw_Rectangle(0, Color_Bg_Window, 132, 168, 227, 203);
  // DWIN_Draw_Rectangle(0, Select_Color, 25, 169, 126, 202);
  // DWIN_Draw_Rectangle(0, Select_Color, 24, 168, 127, 203);
#endif
}

void Popup_window_Remove_card(void)
{
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_Rectangle(1, Color_Bg_Blue, 0, 0, 240, 24);
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, 240, 240);
  DWIN_Draw_Rectangle(1, Color_Bg_Window, 16, 30, 234, 240);
  // If(hmi flag.language)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Card_Remove_JPN, 16, 44);     // Display card removal exception interface
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 79, 194); // Show confirmation button
  }
  else
  {
  }
  DWIN_Draw_Rectangle(0, Select_Color, 79, 194, 161, 226);
  DWIN_Draw_Rectangle(0, Select_Color, 78, 193, 162, 227);
#endif
}
#if ENABLED(USER_LEVEL_CHECK) // Using the leveling calibration function
// Reduced G29
static bool G29_small(void) //
{
  xy_pos_t probe_position_lf,
      probe_position_rb;
  const float x_min = probe.min_x(), x_max = probe.max_x(),
              y_min = probe.min_y(), y_max = probe.max_y();

  probe_position_lf.set(parser.linearval('L', x_min), parser.linearval('F', y_min));
  probe_position_rb.set(parser.linearval('R', x_max), parser.linearval('B', y_max));

  // // PRINT_LOG("probe_position_lf.x:",probe_position_lf.x,"probe_position_lf.y:",probe_position_lf.y);
  // // PRINT_LOG("probe_position_rb.x:",probe_position_rb.x,"probe_position_rb.y:",probe_position_rb.y);

  // // PRINT_LOG("probe_position_lf.x1:",(probe_position_rb.x-probe_position_lf.x)/3*1+probe_position_lf.x,"probe_position_lf.y1:",(probe_position_rb.y-probe_position_lf.y)/3*1+probe_position_lf.y);
  // // PRINT_LOG("probe_position_lf.x2:",(probe_position_rb.x-probe_position_lf.x)/3*2+probe_position_lf.x,"probe_position_lf.y2:",(probe_position_rb.y-probe_position_lf.y)/3*2+probe_position_lf.y);

  float temp_z_arr[4] = {0}, temp_crtouch_z = 0;
  uint8_t loop_index = 0;
  xyz_float_t position_arr[4] = {{probe_position_rb.x, probe_position_lf.y, 5}, {probe_position_lf.x, probe_position_lf.y, 5}, {probe_position_lf.x, probe_position_rb.y, 5}, {probe_position_rb.x, probe_position_rb.y, 5}};
  // xyz_float_t position_arr[4]={{190,0,0},{30,30,0},{30,190,0},{190,190,0}};
  uint8_t loop_j = 0;
  const xy_int8_t grid_temp[4] = {{GRID_MAX_POINTS_X - 1, 0}, {0, 0}, {0, GRID_MAX_POINTS_Y - 1}, {GRID_MAX_POINTS_X - 1, GRID_MAX_POINTS_Y - 1}};
  // //Z values[grid temp[0].x][grid temp[0].y]=0;
  RUN_AND_WAIT_GCODE_CMD(G28_STR, 1);
  if (!marlin.isRunning() || !motion.all_axes_trusted()) {
    HMI_flag.Need_g29_flag = true;
    return false;
  }
  set_bed_leveling_enabled(false);
  SET_BED_TEMP(65); // heated bed
  WAIT_BED_TEMP(60 * 5 * 1000, 2);
  DO_BLOCKING_MOVE_TO_Z(5, 5); // Lift the z-axis to 5mm
  for (loop_j = 0; loop_j < CHECK_POINT_NUM; loop_j++)
  {
    if (!probeByTouch(position_arr[loop_j], &temp_z_arr[loop_j])) {
      HMI_flag.Need_g29_flag = true;
      return false;
    }
    // temp_z_arr[loop_j]=PROBE_PPINT_BY_TOUCH(position_arr[loop_j].x, position_arr[loop_j].y);
    // PRINT_LOG("temp_z_arr[]:", temp_z_arr[loop_j]);
    // PRINT_LOG("bedlevel.z_values[]:", bedlevel.z_values[grid_temp[loop_j].x][grid_temp[loop_j].y]);
    temp_crtouch_z = fabs(temp_z_arr[loop_j] - bedlevel.z_values[grid_temp[loop_j].x][grid_temp[loop_j].y]); // Find the absolute value of a floating point number
    // PRINT_LOG("temp_crtouch_z:", temp_crtouch_z);
    // DO_BLOCKING_MOVE_TO_Z(10, 5); //Lift the z-axis to 5mm
    if (temp_crtouch_z >= CHECK_ERROR_MIN_VALUE)
    {
      loop_index++;
      if (loop_index >= CHECK_ERROR_NUM)
      {
        HMI_flag.Need_g29_flag = true; // Needs re-leveling
        break;                         // No other operations required
      }
    }
    else if (temp_crtouch_z >= CHECK_ERROR_MAX_VALUE)
    {
      HMI_flag.Need_g29_flag = true; // Needs re-leveling
      break;                         // No other operations required
    }
    // PRINT_LOG("loop_index:", loop_index);
  }

  set_bed_leveling_enabled(true);
  return true;
  // Calculate the coordinates of the four points that need to be verified
  // Calibrate the heights of the four points respectively and save them in a temporary array.
  // Compare the coordinates of the four points in the temporary array with the coordinates of the four points tested last time. If the coordinates of more than two points exceed 0.05, re-G29.
}
#endif

#if ENABLED(DWIN_RENDER_THUMBNAIL)
  // Function to render the print job details with Thumbnail in the LCD.
  void Goto_ThumbPrint(const bool reset_progress)
  {
    #if ENABLED(OCTOPRINT_PLUGIN)
      OctoRefresh = true;
      hasThumbnail = true; 
      #if ENABLED(M9001_DRAW_PROTOCOL)
        HostPrint::draw_title();
      #else
        Clear_Title_Bar();
        Draw_OctoTitle(title);
      #endif
    #endif
    
    checkkey = ThumbPrint;
    
    Clear_Below_Area();
    Draw_Mid_Status_Area(true);
    // clear_UpperArea++;
    HMI_flag.Refresh_bottom_flag = false;
    if (reset_progress) ui.progress_reset();
    ui.get_current_layer();
    Draw_Print_ProgressBar();
    
    #if ENABLED(M9001_DRAW_PROTOCOL)
      HostPrint::refresh(true);
    #else
    #if ENABLED(OCTOPRINT_PLUGIN)
      DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 123, F("Print Time:")); // Label Print Time
      Draw_Print_Time();
    #else
      DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 123, F("Elapsed Time:")); // Label Print Time
      Draw_Print_ProgressElapsed();
    #endif
    // DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 126, 123, F(vprint_time));   // value Print Time
    DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 144, F("Time Left:"));  // Label Time Left
    Draw_Print_ProgressRemain();
    // DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 126, 144, F(vptime_left));   // value Time Left
    DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 165, F("Layer:"));      // Label Print Time
    // DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 80, 165, F(show_layers));    // Label Print Time
    Draw_Layer_Number(true);

    #endif

    ICON_Tune();
    // Pause --Pause
    if (isPaused)
    {
      ICON_Continue();
    }
    else
    {
      ICON_Pause();
    }
    // Stop button --Stop
    ICON_Stop();
    
    #if ENABLED(OCTOPRINT_PLUGIN)
      SERIAL_ECHOLN("M9000 lcd-rendered");
    #endif

  }

#endif

#if ENABLED(M9001_DRAW_PROTOCOL)
  namespace HostPrint {
    static millis_t status_until;
    static bool status_active;

    void clear_status() { status_active = false; }
    uint16_t title_color() { return status_active ? Color_Blue : Color_Yellow; }

    static bool is_cancel_message(const char *text) {
      while (*text == ' ' || *text == '\t') ++text;
      size_t len = strlen(text);
      while (len && (text[len - 1] == ' ' || text[len - 1] == '\t'
                    || text[len - 1] == '.' || text[len - 1] == '!')) --len;
      // Match complete notices, including the usual host cancel-script text.
      // A generic mention of Cancel must remain an informational M117.
      #define CANCEL_NOTICE(S) (len == sizeof(S) - 1 && !strncasecmp(text, S, len))
      return CANCEL_NOTICE("Print was cancelled") || CANCEL_NOTICE("Print was canceled")
          || CANCEL_NOTICE("Print cancelled") || CANCEL_NOTICE("Print canceled")
          || CANCEL_NOTICE("Printing cancelled") || CANCEL_NOTICE("Printing canceled")
          || CANCEL_NOTICE("Impresion cancelada") || CANCEL_NOTICE("Impresión cancelada")
          || CANCEL_NOTICE("IMPRESIÓN CANCELADA");
      #undef CANCEL_NOTICE
    }

    bool cancel_status(const char * const text) {
      if (!is_cancel_message(text)) return false;
      const bool active = hasThumbnail || OctoRefresh || isPaused
                       || marlin.printJobOngoing() || marlin.printingIsPaused();
      clear_status();
      OctoRefresh = isPaused = HMI_flag.pause_flag = HMI_flag.pause_action = false;
      HMI_flag.print_finish = HMI_flag.done_confirm_flag = false;
      LcdDraw::cancel();
      TERN_(DWIN_PRINT_DONE_SOUND, PrintDoneSound::cancel());
      if (active) {
        SERIAL_ECHOLNPGM("M9000 cancel-job");
        marlin.end_waiting();
        ui.abort_print();
      }
      select_page.set(0);
      Goto_MainMenu();
      return true;
    }

    void draw_title() {
      if (status_active && ELAPSED(millis(), status_until)) status_active = false;
      scrollOffset = 0;
      lastScrollTime = millis();
      Clear_Title_Bar();
      if (status_active) {
        strncpy(visibleText, shift_name, sizeof(visibleText) - 1);
        visibleText[sizeof(visibleText) - 1] = '\0';
        DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_Blue, Color_Bg_Black, 4, 4, visibleText);
      }
      else
        Draw_OctoTitle(title);
    }

    bool show_status(const char * const text) {
      if (!hasThumbnail || !(OctoRefresh || isPaused || marlin.printJobOngoing() || marlin.printingIsPaused())) return false;
      // Reuse the scrolling title buffer; keep the original job title intact.
      strncpy(shift_name, text, sizeof(shift_name) - 1);
      shift_name[sizeof(shift_name) - 1] = '\0';
      status_until = millis() + 15000UL;
      status_active = true;
      if (checkkey == ThumbPrint && !LcdDraw::active()) draw_title();
      return true; // Native menus and safety prompts retain their own display.
    }

    void update_title() {
      if (status_active && ELAPSED(millis(), status_until) && checkkey == ThumbPrint && !LcdDraw::active()) {
        status_active = false;
        draw_title();
      }
    }

    void set_paused(const bool paused) {
      const bool changed = isPaused != paused;
      isPaused = paused;
      HMI_flag.pause_flag = paused;
      if (changed && checkkey == ThumbPrint) {
        OctoRefresh = true;
        draw_title();
        if (paused) ICON_Continue(); else ICON_Pause();
      }
    }
  }
#endif

void Goto_PrintProcess()
{
  checkkey = PrintProcess;
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  // Draw_Mid_Status_Area(true); //rock_20230529
  Draw_Mid_Status_Area(true); // Update all parameters once in the middle
  // DWIN_Draw_Rectangle(1, Line_Color, LINE_X_START, LINE_Y_START, LINE_X_END, LINE_Y_END); //Draw 1
  // DWIN_Draw_Rectangle(1, Line_Color, LINE_X_START, LINE_Y_START+LINE2_SPACE, LINE_X_END, LINE_Y_END+LINE2_SPACE); //Draw 2
  // DWIN_Draw_Rectangle(1, Line_Color, LINE_X_START, LINE_Y_START+LINE3_SPACE, LINE_X_END, LINE_Y_END+LINE3_SPACE); //Draw line 3
  // Entry: printing; printing time; remaining time
  Draw_Printing_Screen();
  // Setting interface
  ICON_Tune();
  if (marlin.printingIsPaused() && !HMI_flag.cloud_printing_flag)
    ICON_Continue();
  // pause
  if (marlin.printingIsPaused())
  {
    Show_JPN_pause_title(); // show title
    ICON_Continue();
  }
  else
  {
    // Printing
    Show_JPN_print_title();
    ICON_Pause();
  }
  // stop button
  ICON_Stop();
  // Copy into filebuf string before entry
  #if HAS_MEDIA
  char shift_name[31];
  char *name = card.longest_filename();

#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (strlen(name) > 30)
  {
    make_name_without_ext(shift_name, name, 30); // Paste long filenames longer than 30 characters into a new string
    print_name = name;
    print_len_name = strlen(name);
    left_move_index = 0;
    int8_t npos = _MAX(0U, DWIN_WIDTH - strlen(shift_name) * MENU_CHR_W) / 2;
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, npos, FIEL_NAME_Y, shift_name);
  }
  else
  {
    int8_t npos = _MAX(0U, DWIN_WIDTH - strlen(name) * MENU_CHR_W) / 2;
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, npos, FIEL_NAME_Y, name);
  }
  DWIN_ICON_Show(ICON, ICON_PrintTime, ICON_PRINT_TIME_X, ICON_PRINT_TIME_Y);    // Print time icon
  DWIN_ICON_Show(ICON, ICON_RemainTime, ICON_RAMAIN_TIME_X, ICON_RAMAIN_TIME_Y); // Remaining time icon
#endif
  #endif // HAS_MEDIA
  Draw_Print_ProgressBar();     // Show current printing progress
  Draw_Print_ProgressElapsed(); // Show current time
  Draw_Print_ProgressRemain();  // Show remaining time
}






void Goto_MainMenu()
{
  #if ENABLED(DWIN_RENDER_THUMBNAIL)
    ui.set_current_layer(0);    // Reset current layer
    ui.set_progress(0);         // Reset progress
    ui.set_remaining_time(0);   // Reset remaining time
    ui.set_total_layers(0);     // Reset total layers
    #if ENABLED(OCTOPRINT_PLUGIN)
      ui.set_print_time(0);     // Reset print time
      TERN_(M9001_DRAW_PROTOCOL, HostPrint::total_minutes = 0);
      #if ENABLED(M9001_DRAW_PROTOCOL)
        HostPrint::clear_status();
        isPaused = HMI_flag.pause_flag = false;
      #endif
      OctoRefresh = false;
    #endif
    
  #endif

  #if ENABLED(ONE_CLICK_PRINT)
    reset_flag = false;
    my_short_fn[0] = '\0'; // clear my_short_fn to avoid caching issues
    select_print.reset();  // Reset select_print to avoid issues
    select_file.reset();  // Reset select_file to avoid issues
    card.closefile();     // Close the file to avoid SD card issues
  #endif

  hasThumbnail = false; // Reset thumbnail flag
  DWIN_Backlight_SetLuminance(MAX_SCREEN_BRIGHTNESS);
  checkkey = MainMenu;
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Show(ICON, ICON_LOGO, 71, 52);
#elif ENABLED(DWIN_CREALITY_320_LCD)
                                       //  DWIN_ICON_Show(ICON, ICON_LOGO, LOGO_LITTLE_X, LOGO_LITTLE_Y);
  if (HMI_flag.language < Language_Max)
  {
    #if ENABLED(OCTOPRINT_PLUGIN)
      if (serial_connection_active){        
        DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_White, Color_Bg_Blue, 0, 4, F("     OctoPrint Connected"));
        // Add a small green rectangle to indicate connection status
        DWIN_Draw_Rectangle(1, Color_Blue, 20, 4, 30, 14);
      }else{
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Main, TITLE_X, TITLE_Y); // Rock j
    #else
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Main, TITLE_X, TITLE_Y); // Rock j
    #endif
      }  

    // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Main, TITLE_X, TITLE_Y); //rock_j
  }
#endif
  ICON_Print();
  ICON_Prepare();
  ICON_Control();
  TERN(HAS_ONESTEP_LEVELING, ICON_Leveling, ICON_StartInfo)(select_page.now == 3);
}

inline ENCODER_DiffState get_encoder_state(const bool cancel_drawing=true)
{
  static millis_t Encoder_ms = 0;
  const millis_t ms = millis();
  if (PENDING(ms, Encoder_ms))
    return ENCODER_DIFF_NO;
  const ENCODER_DiffState state = Encoder_ReceiveAnalyze();
  if (state != ENCODER_DIFF_NO) {
    #if ENABLED(M9001_DRAW_PROTOCOL)
      if (cancel_drawing) LcdDraw::cancel();
    #else
      (void)cancel_drawing;
    #endif
    Encoder_ms = ms + ENCODER_WAIT_MS;
  }
  return state;
}

void HMI_Plan_Move(const feedRate_t fr_mm_s)
{
  if (!planner.is_full())
  {
    planner.synchronize();
    planner.buffer_line(motion.position, fr_mm_s, motion.extruder);
    // Dwin update lcd();
  }
}

void HMI_Move_Done(const AxisEnum axis)
{
  // Jog moves are already queued. Waiting here calls idle(), which dispatches
  // this editor again before it has returned to the navigation state.
  EncoderRate.enabled = false;
  checkkey = AxisMove;
  switch (axis)
  {
  case X_AXIS:
    DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Move_X_scaled);
    break;
  case Y_AXIS:
    DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Move_Y_scaled);
    break;
  case Z_AXIS:
    DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
    break;
  case E_AXIS:
    DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(4), HMI_ValueStruct.Move_E_scaled);
    break;
  default:
    break;
  }
  DWIN_UpdateLCD();
}

void HMI_Move_X()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Move_X_scaled))
    {
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Move_X_scaled);
      return HMI_Move_Done(X_AXIS);
    }
    LIMIT(HMI_ValueStruct.Move_X_scaled, (XY_BED_MIN_ZERO)*MINUNITMULT, (X_BED_SIZE)*MINUNITMULT);
    motion.position.x = HMI_ValueStruct.Move_X_scaled / MINUNITMULT;
    DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Move_X_scaled);
    // delay(10); //Solve the problem that two values ​​​​are selected together during rapid rotation.
    // DWIN_UpdateLCD();
    HMI_Plan_Move(motion.homing_feedrate(X_AXIS));
  }
}

void HMI_Move_Y()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Move_Y_scaled))
    {
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Move_Y_scaled);
      return HMI_Move_Done(Y_AXIS);
    }
    LIMIT(HMI_ValueStruct.Move_Y_scaled, (XY_BED_MIN_ZERO)*MINUNITMULT, (Y_BED_SIZE)*MINUNITMULT);
    motion.position.y = HMI_ValueStruct.Move_Y_scaled / MINUNITMULT;
    DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Move_Y_scaled);
    // delay(10); //Solve the problem that two values ​​​​are selected together during rapid rotation.
    // DWIN_UpdateLCD();
    HMI_Plan_Move(motion.homing_feedrate(Y_AXIS));
  }
}

void HMI_Move_Z()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Move_Z_scaled))
    {
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
      return HMI_Move_Done(Z_AXIS);
    }
    // rock_20211025 Modified axis movement interface cannot move to negative values to prevent collisions
    LIMIT(HMI_ValueStruct.Move_Z_scaled, (Z_MIN_POS)*MINUNITMULT, (Z_MAX_POS)*MINUNITMULT);
    motion.position.z = HMI_ValueStruct.Move_Z_scaled / MINUNITMULT;

    DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
    // delay(10); //Solve the problem that two values ​​​​are selected together during rapid rotation.
    // DWIN_UpdateLCD();
    HMI_Plan_Move(motion.homing_feedrate(Z_AXIS));
  }
}

#if HAS_HOTEND

void HMI_Move_E()
{
  static float last_E_scaled = 0;
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Move_E_scaled))
    {
      last_E_scaled = HMI_ValueStruct.Move_E_scaled;
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(4), HMI_ValueStruct.Move_E_scaled);
      return HMI_Move_Done(E_AXIS);
    }
    LIMIT(HMI_ValueStruct.Move_E_scaled, last_E_scaled - (EXTRUDE_MAXLENGTH_e)*MINUNITMULT, last_E_scaled + (EXTRUDE_MAXLENGTH_e)*MINUNITMULT);
    motion.position.e = HMI_ValueStruct.Move_E_scaled / MINUNITMULT;
    DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(4), HMI_ValueStruct.Move_E_scaled);
    delay(10); // Solve the problem that rapid rotation will select two values ​​​​together.
    // DWIN_UpdateLCD();
    HMI_Plan_Move(MMM_TO_MMS(FEEDRATE_E));
  }
}

#endif

#if HAS_ZOFFSET_ITEM

// bool printer_busy() { return planner.movesplanned() || marlin.printingIsActive(); }

void HMI_Zoffset()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    uint8_t zoff_line;
    switch (HMI_ValueStruct.show_mode)
    {
    case -4:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
        zoff_line = PREPARE_CASE_ZOFF + ThumbMROWS - index_prepare;
      else
        zoff_line = PREPARE_CASE_ZOFF + MROWS - index_prepare;
    #else
      zoff_line = PREPARE_CASE_ZOFF + MROWS - index_prepare;
    #endif

      break;
    default:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
        zoff_line = TUNE_CASE_ZOFF + ThumbMROWS - thumb_index_tune;
      else
        zoff_line = TUNE_CASE_ZOFF + MROWS - index_tune;
    #else
      zoff_line = TUNE_CASE_ZOFF + MROWS - index_tune;
    #endif
    }
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.offset_value))
    {
      LIMIT(HMI_ValueStruct.offset_value, (PROBE_OFFSET_ZMIN) * 100, (PROBE_OFFSET_ZMAX) * 100);
      last_zoffset = dwin_zoffset;
      dwin_zoffset = HMI_ValueStruct.offset_value / 100.0f; // Rock 20210726
      EncoderRate.enabled = false;
#if HAS_BED_PROBE
      probe.offset.z = dwin_zoffset;
      // millis_t start = millis();
      TERN_(EEPROM_SETTINGS, settings.save());
      // millis_t end = millis();
      // SERIAL_ECHOLNPGM("pl write time:", end -start);
#endif
      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          checkkey = HMI_ValueStruct.show_mode == -4 ? Prepare : ThumbTune;
          DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 2, 2, VALUERANGE_X - 14, THUMB_MBASE(zoff_line), TERN(HAS_BED_PROBE, BABY_Z_VAR * 100, HMI_ValueStruct.offset_value));
        }else{
          checkkey = HMI_ValueStruct.show_mode == -4 ? Prepare : Tune;
          DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 2, 2, VALUERANGE_X - 14, MBASE(zoff_line), TERN(HAS_BED_PROBE, BABY_Z_VAR * 100, HMI_ValueStruct.offset_value));
        }  
      #else    
        checkkey = HMI_ValueStruct.show_mode == -4 ? Prepare : Tune;
        DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 2, 2, VALUERANGE_X - 14, MBASE(zoff_line), TERN(HAS_BED_PROBE, BABY_Z_VAR * 100, HMI_ValueStruct.offset_value));
      #endif  
      DWIN_UpdateLCD();
      return;
    }
    LIMIT(HMI_ValueStruct.offset_value, (PROBE_OFFSET_ZMIN) * 100, (PROBE_OFFSET_ZMAX) * 100);
    last_zoffset = dwin_zoffset;
    dwin_zoffset = HMI_ValueStruct.offset_value / 100.0f;
#if ANY(BABYSTEP_ZPROBE_OFFSET, JUST_BABYSTEP)
    // if (BABYSTEP_ALLOWED()) babystep.add_mm(Z_AXIS, dwin_zoffset -last_zoffset);   //rock_20220214
    // serialprintPGM("d:babystep\n");
    babystep.add_mm(Z_AXIS, dwin_zoffset - last_zoffset);
#endif
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail){
        DWIN_Draw_Signed_Float(font8x16, Select_Color, 2, 2, VALUERANGE_X - 14, THUMB_MBASE(zoff_line), HMI_ValueStruct.offset_value);
      }else{
        DWIN_Draw_Signed_Float(font8x16, Select_Color, 2, 2, VALUERANGE_X - 14, MBASE(zoff_line), HMI_ValueStruct.offset_value);
      }  
    #else
    DWIN_Draw_Signed_Float(font8x16, Select_Color, 2, 2, VALUERANGE_X - 14, MBASE(zoff_line), HMI_ValueStruct.offset_value);
    #endif
    DWIN_UpdateLCD();
  }
}

#endif // Has zoffset item

#if HAS_HOTEND
void HMI_ETemp()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    uint8_t temp_line;
    switch (HMI_ValueStruct.show_mode)
    {
    case -1:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
        temp_line = select_temp.now + ThumbMROWS - index_temp;
      else
        temp_line = select_temp.now + MROWS - index_temp; 
    #else
      temp_line = select_temp.now + MROWS - index_temp;
    #endif    
      break;
    case -2:
      temp_line = PREHEAT_CASE_TEMP;
      break;
    case -3:
      temp_line = PREHEAT_CASE_TEMP;
      break;
    case -7:
      temp_line = PREHEAT_CASE_TEMP;
      break;
    case -8:
      temp_line = PREHEAT_CASE_TEMP;
      break;
    default:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
        temp_line = TUNE_CASE_TEMP + ThumbMROWS - thumb_index_tune;
      else
        temp_line = TUNE_CASE_TEMP + MROWS - index_tune;
    #else
      temp_line = TUNE_CASE_TEMP + MROWS - index_tune;
    #endif    
    }

    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.E_Temp))
    {
      EncoderRate.enabled = false;
      // E_Temp limit
      LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
      if (HMI_ValueStruct.show_mode == -2)
      {
        checkkey = PLAPreheat;
        ui.material_preset[0].hotend_temp = HMI_ValueStruct.E_Temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, ui.material_preset[0].hotend_temp);
        DWIN_UpdateLCD();
        return;
      }
      else if (HMI_ValueStruct.show_mode == -3)
      {
        checkkey = TPUPreheat;
        ui.material_preset[1].hotend_temp = HMI_ValueStruct.E_Temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, ui.material_preset[1].hotend_temp);
        DWIN_UpdateLCD();
        return;
      }
    #if ENABLED(EXTRA_PREHEAT_LABELS)
      else if (HMI_ValueStruct.show_mode == -7)
      {
        checkkey = PETGPreheat;
        ui.material_preset[2].hotend_temp = HMI_ValueStruct.E_Temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, ui.material_preset[2].hotend_temp);
        DWIN_UpdateLCD();
        return;
      }
      else if (HMI_ValueStruct.show_mode == -8)
      {
        checkkey = ABSPreheat;
        ui.material_preset[3].hotend_temp = HMI_ValueStruct.E_Temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, ui.material_preset[3].hotend_temp);
        DWIN_UpdateLCD();
        return;
      }
    #endif
      else if (HMI_ValueStruct.show_mode == -1) // Temperature
      {
        checkkey = TemperatureID;
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(temp_line) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
        }
    #else
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
    #endif    
      }
      else
      {
        
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          checkkey = ThumbTune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(temp_line) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
        }else{
          checkkey = Tune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
        }
    #else
        checkkey = Tune;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(temp_line) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
    #endif
      }
#if ENABLED(USE_SWITCH_POWER_200W)
      while ((thermalManager.degTargetBed() > 0) && (ABS(thermalManager.degTargetBed() - thermalManager.degBed()) > TEMP_WINDOW))
      {
        idle();
      }
#endif
      thermalManager.setTargetHotend(HMI_ValueStruct.E_Temp, 0);
      return;
    }
    // E_Temp limit
    LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
    // E_Temp value

    if (0 == HMI_ValueStruct.show_mode)
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail){
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(temp_line) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
      }else{
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(temp_line) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
      }  
    #else 
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(temp_line) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
    #endif  
    else
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(temp_line) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
      }else{
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
      }  
    #else
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(temp_line) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
    #endif
  }
}


void HMI_EFlow()
{
   ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.E_Flow))
    {
      EncoderRate.enabled = false;
      ui.material_preset[0].flow_rate = HMI_ValueStruct.E_Flow;
      
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          checkkey = ThumbTune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(select_tune.now + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
        }else{
          checkkey = Tune;
           DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
        }
         planner.set_flow(0, HMI_ValueStruct.E_Flow);  
    #else
        checkkey = Tune;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
        planner.set_flow(0, HMI_ValueStruct.E_Flow);
    #endif
     


      return;
    }
    // E_Flow limit
    LIMIT(HMI_ValueStruct.E_Flow, FLOW_MINVAL, FLOW_MAXVAL);

    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
            DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(select_tune.now + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
        }  
    #else
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
    #endif


    // // E_Flow value
    // if (0 == HMI_ValueStruct.show_mode)
    //   DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
      
    // else
    //   DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
      
  }
}



#endif // Has hotend

#if HAS_HEATED_BED

void HMI_BedTemp()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    uint8_t bed_line;
    switch (HMI_ValueStruct.show_mode)
    {
    case -1:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
        bed_line = select_temp.now + ThumbMROWS - index_temp;
      else
        bed_line = select_temp.now + MROWS - index_temp;
    #else
      bed_line = select_temp.now + MROWS - index_temp;
    #endif
      break;
    case -2:
      bed_line = PREHEAT_CASE_BED;
      break;
    case -3:
      bed_line = PREHEAT_CASE_BED;
      break;
    case -7:
      bed_line = PREHEAT_CASE_BED;
      break;
    case -8:
      bed_line = PREHEAT_CASE_BED;
      break;
    default:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
        bed_line = TUNE_CASE_BED + ThumbMROWS - thumb_index_tune;
      else
        bed_line = TUNE_CASE_BED + MROWS - index_tune;
    #else
      bed_line = TUNE_CASE_BED + MROWS - index_tune;
    #endif
    }
    // Bed_Temp limit
    LIMIT(HMI_ValueStruct.Bed_Temp, BED_MINTEMP, BED_MAX_TARGET);
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Bed_Temp))
    {
      EncoderRate.enabled = false;
      // Bed_Temp limit
      LIMIT(HMI_ValueStruct.Bed_Temp, BED_MINTEMP, BED_MAX_TARGET);
      if (HMI_ValueStruct.show_mode == -2)
      {
        checkkey = PLAPreheat;
        ui.material_preset[0].bed_temp = HMI_ValueStruct.Bed_Temp;
      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[0].bed_temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[0].bed_temp);
        }  
      #else
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[0].bed_temp);
      #endif
        DWIN_UpdateLCD();
        return;
      }
      else if (HMI_ValueStruct.show_mode == -3)
      {
        checkkey = TPUPreheat;
        ui.material_preset[1].bed_temp = HMI_ValueStruct.Bed_Temp;
      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[1].bed_temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[1].bed_temp);
        }  
      #else
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[1].bed_temp);
      #endif
        DWIN_UpdateLCD();
        return;
      }
    #if ENABLED(EXTRA_PREHEAT_LABELS)
      else if (HMI_ValueStruct.show_mode == -7)
      {
        checkkey = PETGPreheat;
        ui.material_preset[2].bed_temp = HMI_ValueStruct.Bed_Temp;
      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[2].bed_temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[2].bed_temp);
        }  
      #else
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[2].bed_temp);
      #endif
        DWIN_UpdateLCD();
        return;
      }
      else if (HMI_ValueStruct.show_mode == -8)
      {
        checkkey = ABSPreheat;
        ui.material_preset[3].bed_temp = HMI_ValueStruct.Bed_Temp;
      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[3].bed_temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[3].bed_temp);
        }  
      #else
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, ui.material_preset[3].bed_temp);
      #endif
        DWIN_UpdateLCD();
        return;
      }
    #endif
      else if (HMI_ValueStruct.show_mode == -1)
      {
        checkkey = TemperatureID;
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
        }  
    #else
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
    #endif
      }
      else
      {
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          checkkey = ThumbTune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
        }else{
        checkkey = Tune;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
        }
    #else
        checkkey = Tune;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(bed_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
    #endif      
      }
#if ENABLED(USE_SWITCH_POWER_200W)
      while (((thermalManager.degTargetHotend(0) > 0) && ABS(thermalManager.degTargetHotend(0) - thermalManager.degHotend(0)) > TEMP_WINDOW))
      {
        idle();
      }
#endif
      thermalManager.setTargetBed(HMI_ValueStruct.Bed_Temp);
      return;
    }
    // Bed_Temp limit
    LIMIT(HMI_ValueStruct.Bed_Temp, BED_MINTEMP, BED_MAX_TARGET);
    // Bed_Temp value
    if (0 == HMI_ValueStruct.show_mode)
    {
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail){
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
      }else{
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(bed_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
      }  
    #else
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(bed_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
    #endif  
    }
    else
    {
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(bed_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
      }else{
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
      }  
    #else
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(bed_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
    #endif  
    }
  }
}

#endif // Has heated bed

#if HAS_PREHEAT && HAS_FAN

void HMI_FanSpeed()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    uint8_t fan_line;
    switch (HMI_ValueStruct.show_mode)
    {
    case -1:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail)
        fan_line = select_temp.now + ThumbMROWS - index_temp;
      else
        fan_line = select_temp.now + MROWS - index_temp;
    #else
      fan_line = select_temp.now + MROWS - index_temp;
    #endif
      break;
    case -2:
      fan_line = PREHEAT_CASE_FAN;
      break;
    case -3:
      fan_line = PREHEAT_CASE_FAN;
      break;
  #if ENABLED(EXTRA_PREHEAT_LABELS)
    case -7:
    case -8:
      fan_line = PREHEAT_CASE_FAN;
      break;
  #endif
    default:
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
      if(hasThumbnail){
        fan_line = TUNE_CASE_FAN + ThumbMROWS - thumb_index_tune;
      }else{
        fan_line = TUNE_CASE_FAN + MROWS - index_tune;
      }  
    #else
      fan_line = TUNE_CASE_FAN + MROWS - index_tune;
    #endif  
    }

    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Fan_speed))
    {
      EncoderRate.enabled = false;
      LIMIT(HMI_ValueStruct.Fan_speed, 0, 255);
      if (HMI_ValueStruct.show_mode == -2)
      {
        checkkey = PLAPreheat;
        ui.material_preset[0].fan_speed = HMI_ValueStruct.Fan_speed;
        #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
            DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[0].fan_speed);
          }else{
            DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[0].fan_speed);
          }  
        #else
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[0].fan_speed);
        #endif
        DWIN_UpdateLCD();
        return;
      }
      else if (HMI_ValueStruct.show_mode == -3)
      {
        checkkey = TPUPreheat;
        ui.material_preset[1].fan_speed = HMI_ValueStruct.Fan_speed;
        
        #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
            DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[1].fan_speed);
          }else{
            DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[1].fan_speed);
          }  
        #else
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[1].fan_speed);
        #endif
        DWIN_UpdateLCD();
        return;
      }
    #if ENABLED(EXTRA_PREHEAT_LABELS)
      else if (HMI_ValueStruct.show_mode == -7)
      {
        checkkey = PETGPreheat;
        ui.material_preset[2].fan_speed = HMI_ValueStruct.Fan_speed;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[2].fan_speed);
        DWIN_UpdateLCD();
        return;
      }
      else if (HMI_ValueStruct.show_mode == -8)
      {
        checkkey = ABSPreheat;
        ui.material_preset[3].fan_speed = HMI_ValueStruct.Fan_speed;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, ui.material_preset[3].fan_speed);
        DWIN_UpdateLCD();
        return;
      }
    #endif
      else if (HMI_ValueStruct.show_mode == -1)
      {
        checkkey = TemperatureID;
        #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if(hasThumbnail){
            DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(fan_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
          }else{
            DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
          }  
        #else
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        #endif
      }
      else
      {
      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          checkkey = ThumbTune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(fan_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }else{  
          checkkey = Tune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }
      #else
          checkkey = Tune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(fan_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
      #endif    
      }
      thermalManager.set_fan_speed(0, HMI_ValueStruct.Fan_speed);
      return;
    }
    // Fan_speed limit
    LIMIT(HMI_ValueStruct.Fan_speed, 0, 255);
    // Fan_speed value
    if (0 == HMI_ValueStruct.show_mode)
    {
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(fan_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(fan_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }  
    #else
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(fan_line) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
    #endif  
    }
    else
    {
    #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail && HMI_ValueStruct.show_mode >= -1){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(fan_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }  
    #else
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(fan_line) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
    #endif  
    }
  }
}

#endif // HAS_PREHEAT && HAS_FAN

void HMI_PrintSpeed()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.print_speed))
    {
      EncoderRate.enabled = false;
      motion.feedrate_percentage = HMI_ValueStruct.print_speed;

      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          checkkey = ThumbTune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, THUMB_MBASE(select_tune.now + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
        }else{
          checkkey = Tune;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
        }  
      #else
        checkkey = Tune;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
      #endif

      return;
    }
    // print_speed limit
    LIMIT(HMI_ValueStruct.print_speed, MIN_PRINT_SPEED, MAX_PRINT_SPEED);
    // print_speed value
     #if ENABLED(DWIN_RENDER_THUMBNAIL)
        if(hasThumbnail){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(select_tune.now + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
        }  
      #else
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_tune.now + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
      #endif          

  }
}

#define LAST_AXIS TERN(HAS_HOTEND, E_AXIS, Z_AXIS)

void HMI_MaxFeedspeedXYZE()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Max_Feedspeed))
    {
      checkkey = MaxSpeed;
      EncoderRate.enabled = false;
      if (WITHIN(HMI_flag.feedspeed_axis, X_AXIS, LAST_AXIS))
        planner.set_max_feedrate(HMI_flag.feedspeed_axis, HMI_ValueStruct.Max_Feedspeed);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, VALUERANGE_X, MBASE(select_speed.now) + 3, HMI_ValueStruct.Max_Feedspeed);
      return;
    }
    // MaxFeedspeed limit
    if (WITHIN(HMI_flag.feedspeed_axis, X_AXIS, LAST_AXIS))
      NOMORE(HMI_ValueStruct.Max_Feedspeed, default_max_feedrate[HMI_flag.feedspeed_axis] * 2);
    if (HMI_ValueStruct.Max_Feedspeed < MIN_MAXFEEDSPEED)
      HMI_ValueStruct.Max_Feedspeed = MIN_MAXFEEDSPEED;
    // MaxFeedspeed value
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 4, VALUERANGE_X, MBASE(select_speed.now) + 3, HMI_ValueStruct.Max_Feedspeed);
  }
}

void HMI_MaxAccelerationXYZE()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Max_Acceleration))
    {
      checkkey = MaxAcceleration;
      EncoderRate.enabled = false;
      if (WITHIN(HMI_flag.acc_axis, X_AXIS, LAST_AXIS))
        planner.set_max_acceleration(HMI_flag.acc_axis, HMI_ValueStruct.Max_Acceleration);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, VALUERANGE_X, MBASE(select_acc.now) + 3, HMI_ValueStruct.Max_Acceleration);
      return;
    }
    // MaxAcceleration limit
    if (WITHIN(HMI_flag.acc_axis, X_AXIS, LAST_AXIS))
      NOMORE(HMI_ValueStruct.Max_Acceleration, default_max_acceleration[HMI_flag.acc_axis] * 2);
    if (HMI_ValueStruct.Max_Acceleration < MIN_MAXACCELERATION)
      HMI_ValueStruct.Max_Acceleration = MIN_MAXACCELERATION;
    // MaxAcceleration value
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 4, VALUERANGE_X, MBASE(select_acc.now) + 3, HMI_ValueStruct.Max_Acceleration);
  }
}

#if HAS_CLASSIC_JERK

void HMI_MaxJerkXYZE()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Max_Jerk_scaled))
    {
      checkkey = MaxJerk;
      EncoderRate.enabled = false;
      if (WITHIN(HMI_flag.jerk_axis, X_AXIS, LAST_AXIS))
      {
        planner.set_max_jerk(HMI_flag.jerk_axis, HMI_ValueStruct.Max_Jerk_scaled / 10);
        planner.max_jerk[HMI_flag.jerk_axis] = HMI_ValueStruct.Max_Jerk_scaled / 10;
      }

      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(select_jerk.now) + 3, HMI_ValueStruct.Max_Jerk_scaled);
      return;
    }
    // MaxJerk limit
    if (WITHIN(HMI_flag.jerk_axis, X_AXIS, LAST_AXIS))
      NOMORE(HMI_ValueStruct.Max_Jerk_scaled, default_max_jerk[HMI_flag.jerk_axis] * 2 * MINUNITMULT);
    NOLESS(HMI_ValueStruct.Max_Jerk_scaled, (MIN_MAXJERK)*MINUNITMULT);
    // MaxJerk value
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(select_jerk.now) + 3, HMI_ValueStruct.Max_Jerk_scaled);
  }
}

#endif // Has classic jerk

#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  static void Draw_InputShaping_Value(const uint8_t row, const int32_t value, const bool frequency, const bool editing=false) {
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, editing ? Select_Color : Color_Bg_Black,
      frequency ? 3 : 1, 2, VALUERANGE_X, MBASE(row) + 3, value);
  }

  void HMI_InputShaping_Values() {
    const ENCODER_DiffState state = Encoder_ReceiveAnalyze();
    if (state == ENCODER_DIFF_NO) return;

    const bool frequency = checkkey == InputShaping_XFreq || checkkey == InputShaping_YFreq;
    const bool x_axis = checkkey == InputShaping_XFreq || checkkey == InputShaping_XZeta;
    const AxisEnum axis = x_axis ? X_AXIS : Y_AXIS;
    const uint8_t row = frequency
      ? (x_axis ? INPUT_SHAPING_CASE_XFREQ : INPUT_SHAPING_CASE_YFREQ)
      : (x_axis ? INPUT_SHAPING_CASE_XZETA : INPUT_SHAPING_CASE_YZETA);
    const bool accepted = Apply_Encoder(state, HMI_ValueStruct.InputShaping_scaled);
    int32_t &value = HMI_ValueStruct.InputShaping_scaled;
    LIMIT(value, 0, frequency ? 99999 : 100);

    if (frequency && value) {
      // M593 permits zero (off), or a delay representable by shaping_time_t.
      constexpr float min_freq = float(uint32_t(STEPPER_TIMER_RATE) / 2) / shaping_time_t(-2);
      const int32_t min_scaled = int32_t(floorf(min_freq * 100.0f)) + 1;
      if (value < min_scaled) value = state == ENCODER_DIFF_CCW ? 0 : min_scaled;
    }

    if (accepted) {
      if (frequency)
        stepper.set_shaping_frequency(axis, value / 100.0f);
      else
        stepper.set_shaping_damping_ratio(axis, value / 100.0f);
      checkkey = InputShaping;
      EncoderRate.enabled = false;
    }
    Draw_InputShaping_Value(row, value, frequency, !accepted);
    DWIN_UpdateLCD();
  }
#endif // DWIN_INPUT_SHAPING_MENU

////
// void HMI_LinearAdv_KFactor()
// {
//   ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
//   if (encoder_diffState == ENCODER_DIFF_NO)
//     return;

//   if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.LinearAdv_KFactor)) {
//     checkkey = LinearAdv;
//     EncoderRate.enabled = false;
//     LIMIT(HMI_ValueStruct.LinearAdv_KFactor, 0.000f, 500.0000f);
//     planner.extruder_advance_K[0] = HMI_ValueStruct.LinearAdv_KFactor / 1000.0f;
//     //SERIAL_ECHOLNPGM("Saved Value: ", planner.extruder_advance_K[0]);

//     // Display the saved value (multiplied by 100 for correct rendering)
//     DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 2, 3, (VALUERANGE_X - 10 ), MBASE(1) + 3, _MAX(HMI_ValueStruct.LinearAdv_KFactor, 0.0));
//     return;
//   }

//   //SERIAL_ECHOLNPGM("HMI_LinAdv_KFactor Editing: ", HMI_ValueStruct.LinearAdv_KFactor);
//   // Ensure the value is within limits **before** displaying
//   LIMIT(HMI_ValueStruct.LinearAdv_KFactor, 0.000f, 500.000f);  // Assuming the real range

//   // Scale for display (float to int conversion)
//   DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 2, 3, (VALUERANGE_X - 10 ), MBASE(1) + 3, _MAX(HMI_ValueStruct.LinearAdv_KFactor, 0.0));

// }
////

void HMI_StepXYZE()
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Max_Step_scaled))
    {
      checkkey = Step;
      EncoderRate.enabled = false;
      if (WITHIN(HMI_flag.step_axis, X_AXIS, LAST_AXIS))
        planner.settings.axis_steps_per_mm[HMI_flag.step_axis] = HMI_ValueStruct.Max_Step_scaled / 10;
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(select_step.now) + 3, HMI_ValueStruct.Max_Step_scaled);
      return;
    }
    // Step limit
    if (WITHIN(HMI_flag.step_axis, X_AXIS, LAST_AXIS))
      NOMORE(HMI_ValueStruct.Max_Step_scaled, 999.9 * MINUNITMULT);
    NOLESS(HMI_ValueStruct.Max_Step_scaled, MIN_STEP);
    // Step value
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(select_step.now) + 3, HMI_ValueStruct.Max_Step_scaled);
  }
}
static void Set_HM_Value_PID(uint8_t row)
{
  switch (row)
  {
  case 1:
    PID_PARAM(Kp, 0) = HMI_ValueStruct.HM_PID_Temp_Value / 100;
    break;
  case 2:
    PID_PARAM(Ki, 0) = scalePID_i(HMI_ValueStruct.HM_PID_Temp_Value / 100);
    break;
  case 3:
    PID_PARAM(Kd, 0) = scalePID_d(HMI_ValueStruct.HM_PID_Temp_Value / 100);
    break;
  case 4:
    thermalManager.temp_bed.pid.Kp = HMI_ValueStruct.HM_PID_Temp_Value / 100;
    break;
  case 5:
    thermalManager.temp_bed.pid.Ki = scalePID_i(HMI_ValueStruct.HM_PID_Temp_Value / 100);
    ;
    break;
  case 6:
    thermalManager.temp_bed.pid.Kd = scalePID_d(HMI_ValueStruct.HM_PID_Temp_Value / 100);
    break;
  default:
    break;
  }
}

void HMI_HM_PID_Value_Set() // Manually set pid value
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.HM_PID_Temp_Value))
    {
      // Clicked the confirm button
      checkkey = HM_SET_PID;
      EncoderRate.enabled = false;
      if (WITHIN(HMI_flag.HM_PID_ROW, 1, 6))
      {
        ;
      }
      HMI_ValueStruct.HM_PID_Value[select_hm_set_pid.now] = HMI_ValueStruct.HM_PID_Temp_Value / 100;
      Set_HM_Value_PID(select_hm_set_pid.now);
#if ENABLED(DWIN_CREALITY_480_LCD)
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, 200, MBASE(HMI_flag.HM_PID_ROW), HMI_ValueStruct.HM_PID_Temp_Value);
#elif ENABLED(DWIN_CREALITY_320_LCD)
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, 172, MBASE(HMI_flag.HM_PID_ROW), HMI_ValueStruct.HM_PID_Temp_Value);
#endif
      return;
    }
    HMI_ValueStruct.HM_PID_Value[select_hm_set_pid.now] = HMI_ValueStruct.HM_PID_Temp_Value / 100;
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 2, 200, MBASE(HMI_flag.HM_PID_ROW), HMI_ValueStruct.HM_PID_Temp_Value);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 2, 172, MBASE(HMI_flag.HM_PID_ROW), HMI_ValueStruct.HM_PID_Temp_Value);
#endif
  }
}

// Automatically set pid value
void HMI_AUTO_PID_Value_Set()
{
  char cmd[30] = {0};
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Auto_PID_Temp))
    {
      // Clicked the confirm button
      // Clear data subscript
      HMI_ValueStruct.Curve_index = 0;
      end_flag = false; // Prevent repeated refresh of curve completion command
      EncoderRate.enabled = false;
#if ENABLED(DWIN_CREALITY_480_LCD)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 210 + PID_VALUE_OFFSET, MBASE(select_set_pid.now), HMI_ValueStruct.Auto_PID_Temp);
#elif ENABLED(DWIN_CREALITY_320_LCD)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 192 + PID_VALUE_OFFSET, MBASE(select_set_pid.now), HMI_ValueStruct.Auto_PID_Temp);
#endif
      switch (select_set_pid.now)
      {
      case 1:
        checkkey = AUTO_SET_BED_PID;
        Draw_auto_bed_PID();
        LIMIT(HMI_ValueStruct.Auto_PID_Temp, 60, BED_MAX_TARGET);
        HMI_ValueStruct.Auto_PID_Value[select_set_pid.now] = HMI_ValueStruct.Auto_PID_Temp;
        sprintf_P(cmd, PSTR("M303 C8 E-1 S%d U1"), HMI_ValueStruct.Auto_PID_Temp);
        gcode.process_subcommands_now(cmd);
        break;
      case 2:
        checkkey = AUTO_SET_NOZZLE_PID;
        Draw_auto_nozzle_PID();
        LIMIT(HMI_ValueStruct.Auto_PID_Temp, 100, thermalManager.hotend_max_target(0));
        HMI_ValueStruct.Auto_PID_Value[select_set_pid.now] = HMI_ValueStruct.Auto_PID_Temp;
        // Hmi flag.pid autotune start=true;
        sprintf_P(cmd, PSTR("M303 C8 S%d U1"), HMI_ValueStruct.Auto_PID_Temp);
        gcode.process_subcommands_now(cmd);
        break;
      default:
        break;
      }
      return;
    }
    if (select_set_pid.now == 1)
    {
      LIMIT(HMI_ValueStruct.Auto_PID_Temp, 60, BED_MAX_TARGET);
    }
    else if (select_set_pid.now == 2)
    {
      LIMIT(HMI_ValueStruct.Auto_PID_Temp, 100, thermalManager.hotend_max_target(0));
    }
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 210 + PID_VALUE_OFFSET, MBASE(select_set_pid.now), HMI_ValueStruct.Auto_PID_Temp);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 192 + PID_VALUE_OFFSET, MBASE(select_set_pid.now), HMI_ValueStruct.Auto_PID_Temp);
#endif
  }
}

// Draw X, Y, Z and blink if in an un-homed or un-trusted state
void _update_axis_value(const AxisEnum axis, const uint16_t x, const uint16_t y, const bool blink, const bool force, const uint16_t color = Color_White)
{
  const bool draw_qmark = motion.axis_should_home(axis),
             draw_empty = NONE(HOME_AFTER_DEACTIVATE, DISABLE_REDUCED_ACCURACY_WARNING) && !draw_qmark && !motion.axis_is_trusted(axis);

  // Check for a position change
  static xyz_pos_t oldpos = {-1, -1, -1};
  const float p = motion.position[axis];
  const bool changed = oldpos[axis] != p;
  if (changed)
    oldpos[axis] = p;

  if (force || changed || draw_qmark || draw_empty)
  {
    if (blink && draw_qmark)
      DWIN_Draw_String(false, true, font8x16, color, Color_Bg_Black, x, y, F(" ???.?"));
    else if (blink && draw_empty)
      DWIN_Draw_String(false, true, font8x16, color, Color_Bg_Black, x, y, F("     "));
    else
      // DWIN_Draw_FloatValue(true, true, 0, font8x16, color, Color_Bg_Black, 3, 1, x, y, p *10);
      // DWIN_Draw_Signed_Float(uint8_t size, uint16_t bColor, uint8_t iNum, uint8_t fNum, uint16_t x, uint16_t y, long value)
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, x, y, p * 10, color);
  }
}

void _draw_xyz_position(const bool force)
{
  // SERIAL_ECHOPGM("Draw XYZ:");
  static bool _blink = false;
  const bool blink = !!(millis() & 0x400UL);
  if (force || blink != _blink)
  {
    _blink = blink;
// SERIAL_ECHOPGM(" (blink)");
#if ENABLED(DWIN_CREALITY_480_LCD)
    _update_axis_value(X_AXIS, 35, 459, blink, true);
    _update_axis_value(Y_AXIS, 120, 459, blink, true);
    _update_axis_value(Z_AXIS, 205, 459, blink, true);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    _update_axis_value(X_AXIS, 28, 296, blink, true);
    _update_axis_value(Y_AXIS, 119, 296, blink, true);
    _update_axis_value(Z_AXIS, 188, 296, blink, true);
#endif
  }
  // Serial eol();
}

void update_variable()
{
#if HAS_HOTEND
  static celsius_t _hotendtemp = 0, _hotendtarget = 0;
  const celsius_t hc = thermalManager.wholeDegHotend(0),
                  ht = thermalManager.degTargetHotend(0);
  const bool _new_hotend_temp = _hotendtemp != hc,
             _new_hotend_target = _hotendtarget != ht;
  if (_new_hotend_temp)
    _hotendtemp = hc;
  if (_new_hotend_target)
    _hotendtarget = ht;
#endif
#if HAS_HEATED_BED
  static celsius_t _bedtemp = 0, _bedtarget = 0;
  const celsius_t bc = thermalManager.wholeDegBed(),
                  bt = thermalManager.degTargetBed();
  const bool _new_bed_temp = _bedtemp != bc,
             _new_bed_target = _bedtarget != bt;
  if (_new_bed_temp)
    _bedtemp = bc;
  if (_new_bed_target)
    _bedtarget = bt;
#endif
#if HAS_FAN
  static uint8_t _fanspeed = 0;
  const bool _new_fanspeed = _fanspeed != fans[0].speed;
  if (_new_fanspeed)
    _fanspeed = fans[0].speed;
#endif

  if (!ht)
    DWIN_ICON_Show(ICON, ICON_HotendTemp, 6, 245);
  if (!bt)
    DWIN_ICON_Show(ICON, ICON_BedTemp, 6, 268);
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (checkkey == Tune)
  {
// Tune page temperature update
#if HAS_HOTEND
    if (_new_hotend_target)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TUNE_CASE_TEMP + MROWS - index_tune) + PRINT_SET_OFFSET, _hotendtarget);
#endif
#if HAS_HEATED_BED
    if (_new_bed_target)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TUNE_CASE_BED + MROWS - index_tune) + PRINT_SET_OFFSET, _bedtarget);
#endif
#if HAS_FAN
    if (_new_fanspeed)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TUNE_CASE_FAN + MROWS - index_tune) + PRINT_SET_OFFSET, _fanspeed);
#endif
  }
  else if (checkkey == TemperatureID)
  {
// Temperature page temperature update
#if HAS_HOTEND
    if (_new_hotend_target)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TEMP_CASE_TEMP), _hotendtarget);
#endif
#if HAS_HEATED_BED
    if (_new_bed_target)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TEMP_CASE_BED), _bedtarget);
#endif
#if HAS_FAN
    if (_new_fanspeed)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TEMP_CASE_FAN), _fanspeed);
#endif
  }

  // Bottom temperature update

#if HAS_HOTEND
  // if (_new_hotend_temp)
  // {
  //   DWIN_Draw_Signed_Float(DWIN_FONT_STAT, Color_Bg_Black, 3, 0, 25, 245, _hotendtemp);  //rock_20210820
  // }
  // update for power continue first display celsius temp
  DWIN_Draw_Signed_Float(DWIN_FONT_STAT, Color_Bg_Black, 3, 0, 25, 245, _hotendtemp);

  if (_new_hotend_target)
  {
    DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 9, 247, _hotendtarget);
  }

  static int16_t _flow = planner.flow_percentage[0];
  if (_flow != planner.flow_percentage[0])
  {
    _flow = planner.flow_percentage[0];
    DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 84 + 2 * STAT_CHR_W, 274, _flow);
  }
#endif

#if HAS_HEATED_BED
  // if (_new_bed_temp)
  // {
  //   DWIN_Draw_Signed_Float(DWIN_FONT_STAT, Color_Bg_Black, 3, 0, 25, 272, _bedtemp);  //rock_20210820
  // }
  // update for power continue first display celsius temp
  DWIN_Draw_Signed_Float(DWIN_FONT_STAT, Color_Bg_Black, 3, 0, 25, 272, _bedtemp);

  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 28, 417, _bedtemp);
  if (_new_bed_target)
  {
    DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 9, 274, _bedtarget);
  }
#endif

  static int16_t _feedrate = 100;
  if (_feedrate != motion.feedrate_percentage)
  {
    _feedrate = motion.feedrate_percentage;
    DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 99 + 2 * STAT_CHR_W, 247, _feedrate);
  }

#if HAS_FAN
  if (_new_fanspeed)
  {
    _fanspeed = fans[0].speed;
    ; // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 176 + 2 *STAT_CHR_W, 247, _fanspeed);
  }
#endif
  DWIN_ICON_Show(ICON, ICON_Zoffset, ICON_ZOFFSET_X, ICON_ZOFFSET_Y);
  _update_axis_value(Z_AXIS, NUM_ZOFFSET_X, NUM_ZOFFSET_Y, false, true, Color_Cyan);
#endif
  _draw_xyz_position(false);
}

void update_middle_variable()
{
#if HAS_HOTEND
  static celsius_t _hotendtemp = 0, _hotendtarget = 0;
  const celsius_t hc = thermalManager.wholeDegHotend(0),
                  ht = thermalManager.degTargetHotend(0);
  const bool _new_hotend_temp = _hotendtemp != hc,
             _new_hotend_target = _hotendtarget != ht;
  if (_new_hotend_temp)
    _hotendtemp = hc;
  if (_new_hotend_target)
    _hotendtarget = ht;
#endif
#if HAS_HEATED_BED
  static celsius_t _bedtemp = 0, _bedtarget = 0;
  const celsius_t bc = thermalManager.wholeDegBed(),
                  bt = thermalManager.degTargetBed();
  const bool _new_bed_temp = _bedtemp != bc,
             _new_bed_target = _bedtarget != bt;
  if (_new_bed_temp)
    _bedtemp = bc;
  if (_new_bed_target)
    _bedtarget = bt;
#endif
#if HAS_FAN
  static uint8_t _fanspeed = 0;
  const bool _new_fanspeed = _fanspeed != fans[0].speed;
  if (_new_fanspeed)
    _fanspeed = fans[0].speed;
#endif

  if (!ht)
    DWIN_ICON_Show(ICON, ICON_HotendTemp, ICON_NOZZ_X, ICON_NOZZ_Y);
  if (!bt)
    DWIN_ICON_Show(ICON, ICON_BedTemp, ICON_BED_X, ICON_BED_Y);
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (checkkey == Tune)
  {
// Tune page temperature update
#if HAS_HOTEND
    if (_new_hotend_target)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TUNE_CASE_TEMP + MROWS - index_tune) + PRINT_SET_OFFSET, _hotendtarget);
#endif
#if HAS_HEATED_BED
    if (_new_bed_target)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TUNE_CASE_BED + MROWS - index_tune) + PRINT_SET_OFFSET, _bedtarget);
#endif
#if HAS_FAN
    if (_new_fanspeed)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TUNE_CASE_FAN + MROWS - index_tune) + PRINT_SET_OFFSET, _fanspeed);
#endif
  }
  else if (checkkey == TemperatureID)
  {
#if HAS_HOTEND
    if (_new_hotend_target)
      ; // DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TEMP_CASE_TEMP)+TEMP_SET_OFFSET, _hotendtarget);
#endif
#if HAS_HEATED_BED
    if (_new_bed_target)
      ; // DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TEMP_CASE_BED)+TEMP_SET_OFFSET, _bedtarget);
#endif
#if HAS_FAN
    if (_new_fanspeed)
      ; // DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(TEMP_CASE_FAN)+TEMP_SET_OFFSET, _fanspeed);
#endif
  }

  // Bottom temperature update

#if HAS_HOTEND
  DWIN_Draw_Signed_Float_Temp(DWIN_FONT_STAT, Color_Bg_Black, 3, 0, 25, NUM_NOZZ_Y - 2, _hotendtemp);
  if (_new_hotend_target)
  {
    DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Green, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 6, NUM_NOZZ_Y, _hotendtarget);
  }
  static int16_t _flow = planner.flow_percentage[0];
  if (_flow != planner.flow_percentage[0])
  {
    _flow = planner.flow_percentage[0];
    DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Gray, Color_Bg_Black, 3, 99 + 2 * STAT_CHR_W + 2, NUM_STEP_E_Y, _flow);
  }
#endif

#if HAS_HEATED_BED
  DWIN_Draw_Signed_Float_Temp(DWIN_FONT_STAT, Color_Bg_Black, 3, 0, 25, NUM_BED_Y - 2, _bedtemp);
  if (_new_bed_target)
  {
    DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Green, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 6, NUM_BED_Y, _bedtarget);
  }
#endif

  static int16_t _feedrate = 100;
  if (_feedrate != motion.feedrate_percentage)
  {
    _feedrate = motion.feedrate_percentage;
    DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Gray, Color_Bg_Black, 3, 99 + 2 * STAT_CHR_W + 2, NUM_SPEED_Y, _feedrate);
  }

#if HAS_FAN
  if (_new_fanspeed)
  {
    _fanspeed = fans[0].speed;
    DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Cyan, Color_Bg_Black, 3, 175 + 2 * STAT_CHR_W, NUM_FAN_Y, _fanspeed);
  }
#endif
  DWIN_ICON_Show(ICON, ICON_Zoffset, ICON_ZOFFSET_X, ICON_ZOFFSET_Y);
  _update_axis_value(Z_AXIS, NUM_ZOFFSET_X, NUM_ZOFFSET_Y, false, true, Color_Cyan);
#endif
}
/**
 *Read and cache the working directory.
 *
 * TODO: New code can follow the pattern of menu_media.cpp
 *and rely on Marlin caching for performance. No need to
 *cache files here.
 */

#ifndef strcasecmp_P
#define strcasecmp_P(a, b) strcasecmp((a), (b))
#endif

#if HAS_MEDIA
void make_name_without_ext(char *dst, char *src, size_t maxlen = MENU_CHAR_LIMIT)
{
  char *const name = card.longest_filename();
  size_t pos = strlen(name); // index of ending nul

  // For files, remove the extension
  // which may be .gcode, .gco, or .g
  if (!card.flag.filenameIsDir)
    while (pos && src[pos] != '.')
      pos--; // find last '.' (stop at 0)

  size_t len = pos; // nul or '.'
  if (len > maxlen)
  {                     // Keep the name short
    pos = len = maxlen; // move nul down
    dst[--pos] = '.';   // insert dots
    dst[--pos] = '.';
    dst[--pos] = '.';
  }

  dst[len] = '\0'; // end it

  // Copy down to 0
  while (pos--)
    dst[pos] = src[pos];
}
#endif



#if HAS_MEDIA
void HMI_SDCardInit() { card.cdroot(); }
#endif


// void MarlinUI::refresh() { /* Nothing to see here */ }
// void MarlinUI::kill_screen(PGM_P lcd_error, PGM_P lcd_component) {
//   Popup_window_boot(UnknownError);

//   // RED ALERT. RED ALERT.
//   #ifdef HAS_COLOR_LEDS
//     #ifdef NEOPIXEL_BKGD_INDEX_FIRST
//       neo.set_background_color(255, 0, 0, 0);
//       neo.show();
//     #endif
//   #endif
// }

#define ICON_Folder ICON_More

#if ALL(SDSUPPORT, SCROLL_LONG_FILENAMES)

// Init the shift name based on the highlighted item
void Init_Shift_Name()
{
  const bool is_subdir = !card.flag.workDirIsRoot;
  const int8_t filenum = select_file.now - 1 - is_subdir; // Skip "Back" and ".."
  const uint16_t fileCnt = card.get_num_items();
  if (WITHIN(filenum, 0, fileCnt - 1))
  {
    card.selectFileByIndexSorted(filenum);
    char *const name = card.longest_filename();
    make_name_without_ext(shift_name, name, sizeof(shift_name) - 1);
  }
}

void Init_SDItem_Shift()
{
  shift_amt = 0;
  shift_ms = select_file.now > 0 && strlen(shift_name) > MENU_CHAR_LIMIT
                 ? millis() + 750UL
                 : 0;
}

#endif

/**
 *Display an SD item, adding a CDUP for subfolders.
 */
#if HAS_MEDIA
void Draw_SDItem(const uint16_t item, int16_t row = -1)
{
  if (row < 0)
    row = item + 1 + MROWS - index_file;
  const bool is_subdir = !card.flag.workDirIsRoot;
  if (is_subdir && item == 0)
  {
    Draw_Menu_Line(row, ICON_Folder, "..");
    return;
  }

  card.selectFileByIndexSorted(item - is_subdir);
  char *const name = card.longest_filename();

#if ALL(SDSUPPORT, SCROLL_LONG_FILENAMES)
  // Init the current selected name
  // This is used during scroll drawing
  if (item == select_file.now - 1)
  {
    make_name_without_ext(shift_name, name, sizeof(shift_name) - 1);
    Init_SDItem_Shift();
  }
#endif

  // Draw the file/folder with name aligned left
  char str[MENU_CHAR_LIMIT + 1];
  make_name_without_ext(str, name);
  Draw_Menu_Line(row, card.flag.filenameIsDir ? ICON_Folder : ICON_File, str);
}
#endif


#if ALL(SDSUPPORT, SCROLL_LONG_FILENAMES)

void Draw_SDItem_Shifted(uint8_t &shift)
{
  // Limit to the number of chars past the cutoff
  const size_t len = strlen(shift_name);
  NOMORE(shift, _MAX(len - MENU_CHAR_LIMIT, 0U));

  // Shorten to the available space
  const size_t lastchar = _MIN((signed)len, shift + MENU_CHAR_LIMIT);

  const char c = shift_name[lastchar];
  shift_name[lastchar] = '\0';

  const uint8_t row = select_file.now + MROWS - index_file; // skip "Back" and scroll
  Erase_Menu_Text(row);
  Draw_Menu_Line(row, 0, &shift_name[shift]);

  shift_name[lastchar] = c;
}

#endif

// Redraw the first set of SD Files
#if HAS_MEDIA
void Redraw_SD_List()
{
  select_file.reset();
  index_file = MROWS;

  // Leave title bar unchanged
  Clear_Menu_Area();
  Draw_Mid_Status_Area(true); // rock_20230529 //Update all parameters once
  Draw_Back_First();

  if (card.isMounted())
  {
    // As many files as will fit
    LOOP_L_N(i, _MIN(nr_sd_menu_items(), MROWS))
    Draw_SDItem(i, i + 1);

    TERN_(SCROLL_LONG_FILENAMES, Init_SDItem_Shift());
  }
  // else
  // {
  //   DWIN_Draw_Rectangle(1, Color_Bg_Red, 10, MBASE(3) -10, DWIN_WIDTH -10, MBASE(4));
  //   DWIN_Draw_String(false, false, font16x32, Color_Yellow, Color_Bg_Red, ((DWIN_WIDTH) -8 *16) /2, MBASE(3), F("No Media"));
  // }
}
#endif


bool DWIN_lcd_sd_status = false;
bool pause_action_flag = false;

#if HAS_MEDIA
void SDCard_Up()
{
  card.cdup();
  Redraw_SD_List();
  DWIN_lcd_sd_status = false; // On next DWIN_Update
}
#endif


#if HAS_MEDIA
void SDCard_Folder(char *const dirname)
{
  card.cd(dirname);
  Redraw_SD_List();
  DWIN_lcd_sd_status = false; // On next DWIN_Update
}
#endif


//
// Watch for media mount /unmount
//
#if HAS_MEDIA
void HMI_SDCardUpdate()
{
  // The card pulling action is not detected when the interface returns to home, add ||HMI_flag.disallow_recovery_flag
  if (HMI_flag.home_flag || HMI_flag.disallow_recovery_flag)
  {
    return;
  }
  if (DWIN_lcd_sd_status != card.isMounted()) // Flag.mounted
  {
    bool need_lcd_update = false;
    DWIN_lcd_sd_status = card.isMounted();
    if (DWIN_lcd_sd_status)
    {
      if (checkkey == SelectFile)
      {
        Redraw_SD_List();
        need_lcd_update = true;
      }
    }
    else
    {
      // clean file icon
      if (checkkey == SelectFile)
      {
        Redraw_SD_List();
        need_lcd_update = true;
      }

      #if ENABLED(DWIN_RENDER_THUMBNAIL)
        else if (checkkey == PrintProcess || checkkey == Tune || checkkey == ThumbPrint || checkkey == ThumbTune || marlin.printingIsActive())
      #else
        else if (checkkey == PrintProcess || checkkey == Tune || marlin.printingIsActive())
      #endif
      {
        // TODO: Move card removed abort handling
        //       to CardReader::manage_media.
        TERN_(SDSUPPORT, card.abortFilePrintSoon());
        // wait_for_heatup = wait_for_user = false;
        dwin_abort_flag = true; //Reset feedrate, return to Home
        need_lcd_update = true;
      }
    }
    if (need_lcd_update)
      DWIN_UpdateLCD();
  }
  else
  {
    // static uint8_t stat = uint8_t(card.isSDCardInserted());
    // if(stat)
    // {
    //   SERIAL_ECHOLNPGM("HMI_SDCardUpdate: ", DWIN_lcd_sd_status);
    //   card.mount();
    //   SERIAL_ECHOLNPGM("card.isMounted(): ", card.isMounted());
    // }

    // Flag.mounted
  }
}
#endif


//
// The status area is always on-screen, except during
// full-screen modal dialogs. (TODO: Keep alive during dialogs)
//
void Draw_Status_Area(bool with_update)
{
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, STATUS_Y, DWIN_WIDTH, DWIN_HEIGHT - 1);
#if ENABLED(DWIN_CREALITY_480_LCD)
#if HAS_HOTEND
  DWIN_ICON_Show(ICON, ICON_HotendTemp, 10, 383);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 32, 388, thermalManager.wholeDegHotend(0));
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 29 + 3 * STAT_CHR_W + 5, 388, F("/"));
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 29 + 4 * STAT_CHR_W + 6, 388, thermalManager.degTargetHotend(0));

  DWIN_ICON_Show(ICON, ICON_StepE, 112, 417);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 116 + 2 * STAT_CHR_W, 421, planner.flow_percentage[0]);
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 116 + 5 * STAT_CHR_W + 2, 419, F("%"));
#endif

#if HAS_HEATED_BED
  DWIN_ICON_Show(ICON, ICON_BedTemp, 10, 416);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 32, 421, thermalManager.wholeDegBed());
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 29 + 3 * STAT_CHR_W + 5, 419, F("/"));
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 29 + 4 * STAT_CHR_W + 6, 421, thermalManager.degTargetBed());
#endif

  DWIN_ICON_Show(ICON, ICON_Speed, 113, 383);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 116 + 2 * STAT_CHR_W, 388, motion.feedrate_percentage);
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 116 + 5 * STAT_CHR_W + 2, 386, F("%"));

#if HAS_FAN
  DWIN_ICON_Show(ICON, ICON_FanSpeed, 187, 383);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 195 + 2 * STAT_CHR_W, 388, fans[0].speed);
#endif

#if HAS_ZOFFSET_ITEM
  DWIN_ICON_Show(ICON, ICON_Zoffset, ICON_ZOFFSET_X, ICON_ZOFFSET_Y);
  _update_axis_value(Z_AXIS, NUM_ZOFFSET_X, NUM_ZOFFSET_Y, false, true, Color_Cyan);
#endif // HAS_ZOFFSET_ITEM
  DWIN_Draw_Rectangle(1, Line_Color, 0, 449, DWIN_WIDTH, 451);
  DWIN_ICON_Show(ICON, ICON_MaxSpeedX, 10, 456);
  DWIN_ICON_Show(ICON, ICON_MaxSpeedY, 95, 456);
  DWIN_ICON_Show(ICON, ICON_MaxSpeedZ, 180, 456);
#elif ENABLED(DWIN_CREALITY_320_LCD)
#if HAS_HOTEND
  DWIN_ICON_Show(ICON, ICON_HotendTemp, 6, 245);
  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 47, 245, thermalManager.wholeDegHotend(0));
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 22 + 3 * STAT_CHR_W + 5, 245, F("/"));
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 6, 247, thermalManager.degTargetHotend(0));

  DWIN_ICON_Show(ICON, ICON_StepE, 99, 268);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 99 + 2 * STAT_CHR_W, 273, planner.flow_percentage[0]);
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 99 + 5 * STAT_CHR_W + 2, 272, F("%"));
#endif

#if HAS_HEATED_BED
  DWIN_ICON_Show(ICON, ICON_BedTemp, 6, 268);
  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 47, 272, thermalManager.wholeDegBed());
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 22 + 3 * STAT_CHR_W + 5, 272, F("/"));
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 6, 274, thermalManager.degTargetBed());
#endif

  DWIN_ICON_Show(ICON, ICON_Speed, 99, 245);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 99 + 2 * STAT_CHR_W, 247, motion.feedrate_percentage);
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 99 + 5 * STAT_CHR_W + 2, 247, F("%"));

#if HAS_FAN
  DWIN_ICON_Show(ICON, ICON_FanSpeed, 171, 245);
  DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 175 + 2 * STAT_CHR_W, 247, fans[0].speed);
#endif

#if HAS_ZOFFSET_ITEM
  DWIN_ICON_Show(ICON, ICON_Zoffset, ICON_ZOFFSET_X, ICON_ZOFFSET_Y);
  _update_axis_value(Z_AXIS, NUM_ZOFFSET_X, NUM_ZOFFSET_Y, false, true, Color_Cyan);
#endif // HAS_ZOFFSET_ITEM

  DWIN_Draw_Rectangle(1, Line_Color, 0, 291, DWIN_WIDTH, 292);
  DWIN_ICON_Show(ICON, ICON_MaxSpeedX, 6, 296);
  DWIN_ICON_Show(ICON, ICON_MaxSpeedY, 99, 296);
  DWIN_ICON_Show(ICON, ICON_MaxSpeedZ, 171, 296);
#endif
  _draw_xyz_position(true);
  if (with_update)
  {
    // update_variable(); //The bottom parameter is refreshed only when the flag bit is 0
    update_middle_variable();
    DWIN_UpdateLCD();
    delay(5);
  }
}
// Update all parameters in the middle
void Draw_Mid_Status_Area(bool with_update)
{
  DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, STATUS_Y, DWIN_WIDTH, DWIN_HEIGHT - 1);
  HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
#if ENABLED(DWIN_CREALITY_480_LCD)
#elif ENABLED(DWIN_CREALITY_320_LCD)
#if HAS_HOTEND
  DWIN_ICON_Show(ICON, ICON_HotendTemp, ICON_NOZZ_X, ICON_NOZZ_Y);
  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, NUM_NOZZ_X, ICON_NOZZ_Y, thermalManager.wholeDegHotend(0));
  // DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black,NUM_NOZZ_X + 4 *MENU_CHR_W, ICON_NOZZ_Y, F("/"));
  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3,  NUM_NOZZ_X + 5 *MENU_CHR_W, ICON_NOZZ_Y, thermalManager.degTargetHotend(0));
  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 47, ICON_NOZZ_Y, thermalManager.wholeDegBed());;
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 22 + 3 * STAT_CHR_W + 5, NUM_NOZZ_Y - 1, F("/"));
  DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Green, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 6, NUM_NOZZ_Y, thermalManager.degTargetHotend(0));

  DWIN_ICON_Show(ICON, ICON_StepE, ICON_STEP_E_X, ICON_STEP_E_Y);
  DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Gray, Color_Bg_Black, 3, 99 + 2 * STAT_CHR_W + 2, NUM_STEP_E_Y, planner.flow_percentage[0]);
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_Gray, Color_Bg_Black, 99 + 5 * STAT_CHR_W, NUM_STEP_E_Y - 1, F("%"));
  // DWIN_Draw_IntValue(true, true, 0, DWIN_MIDDLE_FONT_STAT, Color_White, Color_Bg_Black, 3,NUM_STEP_E_X, ICON_STEP_E_Y, planner.flow_percentage[0]);
  // DWIN_Draw_String(false, false, DWIN_MIDDLE_FONT_STAT, Color_White, Color_Bg_Black, NUM_STEP_E_X + 4 *STAT_CHR_W, ICON_STEP_E_Y, F("%"));
#endif

#if HAS_HEATED_BED
  DWIN_ICON_Show(ICON, ICON_BedTemp, ICON_BED_X, ICON_BED_Y);
  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, NUM_BED_X + STAT_CHR_W, ICON_BED_Y, thermalManager.wholeDegBed());
  // DWIN_Draw_String(false, false, DWIN_MIDDLE_FONT_STAT, Color_White, Color_Bg_Black, NUM_BED_X +4 *MENU_CHR_W, ICON_BED_Y, F("/"));
  // DWIN_Draw_IntValue(true, true, 0, DWIN_MIDDLE_FONT_STAT, Color_White, Color_Bg_Black, 3, NUM_BED_X+ 5*MENU_CHR_W,ICON_BED_Y, thermalManager.degTargetBed());
  // DWIN_Draw_IntValue(true, true, 0, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 3, 47, ICON_BED_Y, thermalManager.wholeDegBed());
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_White, Color_Bg_Black, 22 + 3 * STAT_CHR_W + 5, NUM_BED_Y - 1, F("/"));
  DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Green, Color_Bg_Black, 3, 18 + 4 * STAT_CHR_W + 6, NUM_BED_Y, thermalManager.degTargetBed());
#endif

  DWIN_ICON_Show(ICON, ICON_Speed, ICON_SPEED_X, ICON_SPEED_Y);
  // DWIN_Draw_IntValue(true, true, 0, DWIN_MIDDLE_FONT_STAT, Color_White, Color_Bg_Black, 3,NUM_SPEED_X ,ICON_SPEED_Y, motion.feedrate_percentage);
  // DWIN_Draw_String(false, false, DWIN_MIDDLE_FONT_STAT, Color_White, Color_Bg_Black, NUM_SPEED_X + 4*MENU_CHR_W, ICON_SPEED_Y, F("%"));
  DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Gray, Color_Bg_Black, 3, 99 + 2 * STAT_CHR_W + 2, NUM_SPEED_Y, motion.feedrate_percentage);
  DWIN_Draw_String(false, false, DWIN_FONT_STAT, Color_Gray, Color_Bg_Black, 99 + 5 * STAT_CHR_W, NUM_SPEED_Y - 1, F("%"));

#if HAS_FAN
  DWIN_ICON_Show(ICON, ICON_FanSpeed, ICON_FAN_X, ICON_FAN_Y);
  DWIN_Draw_IntValue_N0SPACE(true, true, 0, DWIN_FONT_STAT, Color_Cyan, Color_Bg_Black, 3, 175 + 2 * STAT_CHR_W, NUM_FAN_Y, fans[0].speed);
  // DWIN_Draw_IntValue(true, true, 0, DWIN_MIDDLE_FONT_STAT, Color_White, Color_Bg_Black, 3, NUM_FAN_X , ICON_FAN_Y, fans[0].speed);
#endif

#if HAS_ZOFFSET_ITEM
  DWIN_ICON_Show(ICON, ICON_Zoffset, ICON_ZOFFSET_X, ICON_ZOFFSET_Y);
  _update_axis_value(Z_AXIS, NUM_ZOFFSET_X, NUM_ZOFFSET_Y, false, true, Color_Cyan);
#endif // HAS_ZOFFSET_ITEM

#endif

  if (with_update)
  {
    update_middle_variable(); //
    DWIN_UpdateLCD();
    delay(5);
  }
}
void HMI_StartFrame(const bool with_update)
{
  Goto_MainMenu();
  // Draw_Mid_Status_Area(true); //rock_20230529
}

void Draw_PStats_Menu()
{
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  char totalTime[22], longestJob[22], filamentUsed[16];

  // Retrieve print statistics
  printStatistics stats = print_job_timer.getStats();

  int totalPrints = stats.totalPrints;
  int finishedPrints = stats.finishedPrints;
  int failedPrints = totalPrints - finishedPrints - ((print_job_timer.isRunning() || print_job_timer.isPaused()) ? 1 : 0);

  // Convert print time durations to strings
  duration_t elapsed = stats.printTime;
  elapsed.toString(totalTime);
  const uint8_t totalTimeLen = strlen(totalTime);

  elapsed = stats.longestPrint;
  elapsed.toString(longestJob);
  const uint8_t longestJobLen = strlen(longestJob);

  // Convert filament used to string in meters
  snprintf(filamentUsed, sizeof(filamentUsed), "%lum", (unsigned long)(stats.filamentUsed / 1000UL));
  const uint8_t filamentUsedLen = strlen(filamentUsed);

  // Back option
  Draw_Back_First();

  // Title
  DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_White, Color_Bg_Blue, (DWIN_WIDTH - strlen("Printer Statistics") * MENU_CHR_W) / 2, 4, F("Printer Statistics"));
  // Total Prints
  DWIN_Draw_Small_Label(MBASE(1), F("Total Prints"));
  Draw_Menu_Line(1, ICON_Info);
  DWIN_Draw_IntValue(true, true, 0, font6x12, Color_White, Color_Bg_Black, 6, 152, MBASE(1) + 3, totalPrints);
  // Completed Prints
  DWIN_Draw_Small_Label(MBASE(2), F("Completed Prints"));
  Draw_Menu_Line(2, ICON_Info);
  DWIN_Draw_IntValue(true, true, 0, font6x12, Color_White, Color_Bg_Black, 6, 152, MBASE(2) + 3, finishedPrints);
  // Failed Prints
  DWIN_Draw_Small_Label(MBASE(3), F("Failed Prints"));
  Draw_Menu_Line(3, ICON_Info);
  DWIN_Draw_IntValue(true, true, 0, font6x12, Color_White, Color_Bg_Black, 6, 152, MBASE(3) + 3, failedPrints);
  // Total Time
  DWIN_Draw_Small_Label(MBASE(4), F("Total Time"));
  DWIN_ICON_Not_Filter_Show(ICON, ICON_Info, 20, MBASE(4));
  DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, (DWIN_WIDTH - totalTimeLen * MENU_CHR_W) / 2, (MBASE(4) + 20), totalTime);
  DWIN_Draw_Line(Line_Color, 16, MBASE(4) + 38, BLUELINE_X, MBASE(4) + 38);

  // Longest Job
  DWIN_Draw_Small_Label(MBASE(5) + 10, F("Longest Job"));
  DWIN_ICON_Not_Filter_Show(ICON, ICON_Info, 20, MBASE(5) + 10);
  DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, (DWIN_WIDTH - longestJobLen * MENU_CHR_W) / 2, (MBASE(5) + 30), longestJob);
  DWIN_Draw_Line(Line_Color, 16, MBASE(5) + 45, BLUELINE_X, MBASE(5) + 45);

  // Filament Used
  DWIN_Draw_Small_Label(MBASE(6) + 20, F("Filament Used"));
  DWIN_ICON_Not_Filter_Show(ICON, ICON_Info, 20, MBASE(6) + 20);
  DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, (DWIN_WIDTH - filamentUsedLen * MENU_CHR_W) / 2, (MBASE(6) + 40), filamentUsed);
  DWIN_Draw_Line(Line_Color, 16, MBASE(6) + 55, BLUELINE_X, MBASE(6) + 55);
}

void Draw_Info_Menu()
{
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
#if ENABLED(DWIN_CREALITY_480_LCD)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Info, TITLE_X, TITLE_Y);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 60, 42);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Size, 81, 87);     // size
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Version, 81, 158); // Version
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Contact, 81, 229); // Contact us

    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(MACHINE_SIZE) * MENU_CHR_W) / 2 + 20, 120, F(MACHINE_SIZE));
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(SHORT_BUILD_VERSION) * MENU_CHR_W) / 2 + 20, 195, F(SHORT_BUILD_VERSION));
    if (Chinese == HMI_flag.language)
    {
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(CORP_WEBSITE_C) * MENU_CHR_W) / 2 + 20, 268, F(CORP_WEBSITE_C));
    }
    else
    {
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(CORP_WEBSITE_E) * MENU_CHR_W) / 2 + 20, 268, F(CORP_WEBSITE_E));
    }
  }
  else
  {
    ;
  }
  Draw_Back_First();
  LOOP_L_N(i, 3)
  {
    DWIN_ICON_Show(ICON, ICON_PrintSize + i, 20, 79 + i * 39);
    DWIN_Draw_Line(Line_Color, 16, MBASE(2) + i * 73, BLUELINE_X, 156 + i * 73);
  }

#elif ENABLED(DWIN_CREALITY_320_LCD)
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Info, TITLE_X, TITLE_Y);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, 26);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Size, 66, 64);              // size
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Version, 66, 115);          // Version
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Contact, 66, 178);          // Contact us
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hardware_Version, 66, 247); // Contact us
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(MACHINE_SIZE) * MENU_CHR_W) / 2 + 20, 90, F(MACHINE_SIZE));
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(SHORT_BUILD_VERSION) * MENU_CHR_W) / 2 + 20, 149, F(SHORT_BUILD_VERSION));
    if (Chinese == HMI_flag.language)
    {
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(CORP_WEBSITE_C) * MENU_CHR_W) / 2 + 20, 215, F(CORP_WEBSITE_C));
    }
    else
    {
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(CORP_WEBSITE_E) * MENU_CHR_W) / 2 + 20, 215, F(CORP_WEBSITE_E));
    }
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(BOARD_INFO_NAME) * MENU_CHR_W) / 2 + 20, 283, F(BOARD_INFO_NAME));
  }
  else
  {
    ;
  }
  Draw_Back_First();
  LOOP_L_N(i, 3)
  {
    DWIN_Draw_Line(Line_Color, 16, MBASE(2) + i * 67, BLUELINE_X, 106 + i * 67);
  }
  DWIN_ICON_Show(ICON, ICON_PrintSize, ICON_SIZE_X, ICON_SIZE_Y);
  DWIN_ICON_Show(ICON, ICON_PrintSize + 1, ICON_SIZE_X, 261 - 67 * 2);
  DWIN_ICON_Show(ICON, ICON_PrintSize + 2, ICON_SIZE_X, 261 - 67);
  DWIN_ICON_Show(ICON, ICON_Hardware_version, ICON_SIZE_X, 261);
  DWIN_Draw_Line(Line_Color, 16, MBASE(2) + 3 * 67, BLUELINE_X, 106 + 3 * 67);
#endif
}

#if HAS_MEDIA
void Draw_Print_File_Menu()
{
  Clear_Title_Bar();
  HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_SelectFile, TITLE_X, TITLE_Y); // rock_j file select
  }
  Redraw_SD_List();
}
#elif ENABLED(M9001_DRAW_PROTOCOL)
namespace HostBrowser { namespace UI {
  bool visible() { return checkkey == SelectFile; }
  bool ready_to_start() {
    return marlin.isRunning() && !marlin.printJobOngoing() && !marlin.wait_for_user
        && !planner.has_blocks_queued();
  }
  bool supports_leveling() {
    return ALL(USER_LEVEL_CHECK, AUTO_BED_LEVELING_BILINEAR) && DISABLED(PROBE_MANUALLY);
  }
  bool level_bed() {
    #if ALL(USER_LEVEL_CHECK, AUTO_BED_LEVELING_BILINEAR) && DISABLED(PROBE_MANUALLY)
      Popup_Window_Home();
      RUN_AND_WAIT_GCODE_CMD(G28_STR, true);
      if (!visible()) return false;
      if (!marlin.isRunning() || !motion.all_axes_trusted()) {
        DWIN_CalibrationFailed(true);
        return false;
      }

      HMI_flag.G29_finish_flag = false;
      HMI_flag.G29_level_not_normal = true;
      Popup_Window_Leveling();
      RUN_AND_WAIT_GCODE_CMD("G29", true);
      if (!visible()) return false;
      const bool complete = marlin.isRunning() && motion.all_axes_trusted() && planner.leveling_active
                         && !HMI_flag.G29_level_not_normal && TERN1(SHOW_GRID_VALUES, HMI_flag.G29_finish_flag);
      HMI_flag.G29_finish_flag = false;
      if (!complete) DWIN_CalibrationFailed();
      return complete;
    #else
      return false;
    #endif
  }
  void back() { Goto_MainMenu(); }
  static void clear_menu() {
    Clear_Title_Bar();
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 25, 239, 265);
    HMI_flag.Refresh_bottom_flag = false;
  }
  void list() {
    clear_menu();
    if (HMI_flag.language < Language_Max)
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_SelectFile, TITLE_X, TITLE_Y);
  }
  void connecting() {
    const char *const lines[] = {
      "Please use OctoPrint", "to start the print or",
      "install the plugin to", "start prints from here"
    };
    for (uint8_t i = 0; i < COUNT(lines); ++i) {
      const uint16_t x = (DWIN_WIDTH - MENU_CHR_W * strlen(lines[i])) / 2;
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, x, 84 + 24 * i, (char *)lines[i]);
    }
    constexpr uint16_t center = DWIN_WIDTH / 2;
    DWIN_Draw_Rectangle(0, Button_Select_Color, center - 43, 207, center + 43, 241);
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, center - 24, 216, F("Cancel"));
  }
  void row(const uint8_t line, const RowIcon icon, const char *label, const bool selected) {
    // Limit erasure to the menu's native row. The status text has its own area.
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, MBASE(line) - 8, 239, MBASE(line) + 26);
    if (icon == BACK_ICON) Draw_Back_First(selected);
    else {
      Draw_Menu_Line(line, icon == FILE_ICON ? ICON_File : icon == FOLDER_ICON ? ICON_Folder : 0, label);
      if (selected) Draw_Menu_Cursor(line);
    }
  }
  void cursor(const uint8_t from, const uint8_t to) {
    Erase_Menu_Cursor(from);
    Draw_Menu_Cursor(to);
  }
  void preview() {
    clear_menu();
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 4, 4, F("File preview"));
    thumbnail_placeholder();
  }
  void thumbnail_placeholder() {
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 10, 25, 109, 122);
    DWIN_Draw_Rectangle(0, Line_Color, 10, 25, 109, 122);
    DWIN_ICON_Show(ICON, ICON_Defaut_Image, 12, 26);
  }
  void details(const uint32_t seconds, const uint32_t filament_mm) {
    char value[16];
    DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 124, 32, F("Estimated time"));
    if (seconds)
      snprintf(value, sizeof(value), "%lu:%02lu", (unsigned long)(seconds / 3600),
               (unsigned long)(seconds / 60 % 60));
    else strcpy(value, "--");
    DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 124, 51, value);
    DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 124, 76, F("Filament"));
    if (filament_mm)
      snprintf(value, sizeof(value), "%lu.%02lu m", (unsigned long)(filament_mm / 1000),
               (unsigned long)(filament_mm / 10 % 100));
    else strcpy(value, "--");
    DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 124, 95, value);
  }
  void filename(const uint8_t line, char *text) {
    const uint16_t y = 126 + 18 * line;
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 8, y, 231, y + 16);
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 12, y, text);
  }
  void preview_controls(const PreviewChoice choice, const bool ready, const bool level_before_print) {
    constexpr uint8_t y = 209;
    if (ready && supports_leveling()) {
      DWIN_Draw_Rectangle(0, choice == PreviewChoice::LEVEL_BED ? Button_Select_Color : Color_Bg_Black,
                          22, 179, 216, 205);
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 30, 184, F("Bed leveling"));
      DWIN_ICON_Show(ICON, level_before_print ? ICON_LEVEL_CALIBRATION_ON : ICON_LEVEL_CALIBRATION_OFF, 173, 182);
    }
    if (HMI_flag.language < Language_Max) {
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, 24, y);
      if (ready) DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 132, y);
    }
    else {
      DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 41, y + 7, F("Cancel"));
      if (ready) DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 150, y + 7, F("Print"));
    }
    DWIN_Draw_Rectangle(0, choice == PreviewChoice::CANCEL ? Button_Select_Color : Color_Bg_Black, 22, y - 2, 108, y + 33);
    if (ready)
      DWIN_Draw_Rectangle(0, choice == PreviewChoice::PRINT ? Button_Select_Color : Color_Bg_Black, 130, y - 2, 216, y + 33);
  }
  void status(const char *text) {
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 244, 239, 265);
    if (*text) DWIN_Draw_String(false, false, font8x16, Color_Yellow, Color_Bg_Black, 8, 246, (char *)text);
  }
  void started() {
    HostPrint::clear_status();
    HMI_flag.done_confirm_flag = HMI_flag.print_finish = false;
    TERN_(DWIN_PRINT_DONE_SOUND, PrintDoneSound::cancel());
    Clear_Thumb_UpperArea();
    Clear_Title_Bar();
    Goto_ThumbPrint();
  }
} }

void Draw_Print_File_Menu() {
  HostBrowser::open();
  Draw_Mid_Status_Area(true);
}
#else
void Draw_Print_File_Menu() {
  Clear_Main_Window();
  Draw_Back_First();
  DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 64, 112, F("Upload to Host"));
  DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 36, 136, F("and start from there"));
}
#endif


void HMI_Select_language()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    // SERIAL_ECHOLNPGM("select_language.now1=: ", select_language.now);
    // SERIAL_ECHOLNPGM("index_language=: ", index_language);
    if (select_language.inc(1 + LANGUAGE_TOTAL))
    {
      if (select_language.now > (MROWS + 2) && select_language.now > index_language)
      {
        index_language = select_language.now;
        Scroll_Menu_Full(DWIN_SCROLL_UP);
#if ENABLED(DWIN_CREALITY_480_LCD)
        DWIN_ICON_Show(ICON, ICON_Word_CN + index_language - 1, 25, MBASE(MROWS + 2) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_ICON_Show(ICON, ICON_Word_CN + index_language - 1, WORD_LAGUAGE_X, MBASE(MROWS + 2) + JPN_OFFSET);
#endif
        // Draw menu line(mrows+2);
      }
      else
      {
        Move_Highlight(1, select_language.now + MROWS + 2 - index_language);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_language.dec())
    {
      if (select_language.now < index_language - (MROWS + 2))
      {
        index_language--;
        Scroll_Menu_Full(DWIN_SCROLL_DOWN);
        // Scroll menu(dwin scroll down);
        if (index_language == MROWS + 2)
        {
          DWIN_Draw_Rectangle(1, Color_Bg_Black, 12, MBASE(0) - 9, 239, MBASE(0) + 18);
          DWIN_ICON_Not_Filter_Show(ICON, ICON_Back, WORD_LAGUAGE_X, MBASE(0));
          DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, MBASE(0) + JPN_OFFSET); // rock_j back
        }
        else
        {
#if ENABLED(DWIN_CREALITY_480_LCD)
          DWIN_ICON_Show(ICON, ICON_Word_CN + select_language.now - 1, 25, MBASE(0) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
          DWIN_ICON_Show(ICON, ICON_Word_CN + select_language.now - 1, WORD_LAGUAGE_X, MBASE(0) + JPN_OFFSET);
#endif
        }
        // Draw menu line(0);
      }
      else
      {
        Move_Highlight(-1, select_language.now + MROWS + 2 - index_language);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_language.now)
    {
    case 0: // Back
      break;
    case 1: // Back
      HMI_flag.language = Chinese;
      break;
    case 2: // Back
      HMI_flag.language = English;
      break;
    case 3: // Back
      HMI_flag.language = German;
      break;
    case 4: // Back
      HMI_flag.language = Russian;
      break;
    case 5: // Back
      HMI_flag.language = French;
      break;
    case 6: // Back
      HMI_flag.language = Turkish;
      break;
    case 7: // Back
      HMI_flag.language = Spanish;
      break;
    case 8: // Back
      HMI_flag.language = Italian;
      break;
    case 9: // Back
      HMI_flag.language = Portuguese;
      break;
    case 10: // Back
      HMI_flag.language = Japanese;
      break;
    case 11: // Back
      HMI_flag.language = Korean;
      break;
    default:
    {
      HMI_flag.language = English;
    }
    break;
    }
#if ENABLED(EEPROM_SETTINGS) && ENABLED(IIC_BL24CXX_EEPROM)
    BL24CXX::write(DWIN_LANGUAGE_EEPROM_ADDRESS, (uint8_t *)&HMI_flag.language, sizeof(HMI_flag.language));
#endif
    checkkey = Prepare;
    select_prepare.set(10);
    Draw_Prepare_Menu();
    HMI_flag.Refresh_bottom_flag = false; // Flag does not refresh bottom parameters
  }
  DWIN_UpdateLCD();
}




#if ENABLED(BED_LEVEL_VISUALIZER)
  static void Item_Level_BedVisualizer(const uint8_t row) {
    Erase_Menu_Text(row);
    DWIN_Draw_Label(MBASE(row), F("Bed Level Map"));
    Draw_Menu_Line(row, ICON_Edit_Level_Data);
    Draw_More_Icon(row);
  }
#endif

void Draw_Level_Menu(){
  Clear_Main_Window();
  Draw_Mid_Status_Area(true);
  HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter

  // Back option
  Draw_Back_First(select_cextr.now == 0);
  // Title
  Draw_Title(F("Leveling Menu"));
  
  // There's no graphical asset for this label, so we just write it as string
  DWIN_Draw_Label(MBASE(1), F("Start Auto Z-Offset"));
  // Menu Line with Extrusion Icon
  Draw_Menu_Line(1, ICON_SetHome);
  

  // There's no graphical asset for this label, so we just write it as string
  DWIN_Draw_Label(MBASE(2), F("Start Bed Leveling"));
  // Menu Line with Extrusion Icon
  Draw_Menu_Line(2, ICON_Edit_Level_Data); 

  // Show Edit Level Data Icon
  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_EDIT_LEVEL_DATA, 42, MBASE(3) + JPN_OFFSET);
  // Draw Menu Line for Edit Level Data Icon
  Draw_Menu_Line(3, ICON_Edit_Level_Data);
#if ENABLED(BED_LEVEL_VISUALIZER)
  Item_Level_BedVisualizer(LEVEL_CASE_BEDVIS);
#endif
  if (select_cextr.now)
    Draw_Menu_Cursor(select_cextr.now);
}

void HMI_Level_Menu(){
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_cextr.inc(1 + LEVEL_CASE_TOTAL))
      Move_Highlight(1, select_cextr.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_cextr.dec())
      Move_Highlight(-1, select_cextr.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_cextr.now)
    {
      case 0: // Back
        select_page.set(3);
        select_cextr.reset();
        Goto_MainMenu();
        break;
      case 1: // Start Auto Z-Offset
        Popup_Window_Home();
        gcode.process_subcommands_now(F("M8015 S0"));
        break;
      case 2: // Start Bed Leveling
        Popup_Window_Home();
        RUN_AND_WAIT_GCODE_CMD("G28", true); // Home all axes
        HMI_flag.leveling_offset_flag = false; //Disable Offset Flag
        HMI_flag.Pressure_Height_end = true; // Enable Leveling Flag
        break;
      case 3: // Edit Level Data
        checkkey = Leveling;
        HMI_flag.G29_finish_flag = true;
        HMI_flag.Edit_Only_flag = true;
        Popup_Window_Leveling();
        Refresh_Leveling_Value(); // Flush leveling values ​​and colors to the screen
        break;    
#if ENABLED(BED_LEVEL_VISUALIZER)
      case LEVEL_CASE_BEDVIS:
        checkkey = BedLevelView;
        HMI_flag.Refresh_bottom_flag = true;
        BedLevelVisualizer::start();
        break;
#endif
    }
  }
  DWIN_UpdateLCD();
}




/* Main Process */
void HMI_MainMenu()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if ((encoder_diffState == ENCODER_DIFF_NO) || HMI_flag.abort_end_flag)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_page.inc(4))
    {
      switch (select_page.now)
      {
      case 0:
        ICON_Print();
        break;
      case 1:
        ICON_Print();
        ICON_Prepare();
        break;
      case 2:
        ICON_Prepare();
        ICON_Control();
        break;
      case 3:
        ICON_Control();
        TERN(HAS_ONESTEP_LEVELING, ICON_Leveling, ICON_StartInfo)(1);
        break;
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_page.dec())
    {
      switch (select_page.now)
      {
      case 0:
        ICON_Print();
        ICON_Prepare();
        break;
      case 1:
        ICON_Prepare();
        ICON_Control();
        break;
      case 2:
        ICON_Control();
        TERN(HAS_ONESTEP_LEVELING, ICON_Leveling, ICON_StartInfo)(0);
        break;
      case 3:
        TERN(HAS_ONESTEP_LEVELING, ICON_Leveling, ICON_StartInfo)(1);
        break;
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_page.now)
    {
    case 0: // Print File
      checkkey = SelectFile;
      Draw_Print_File_Menu();
      break;

    case 1: // Prepare
      checkkey = Prepare;
      select_prepare.reset();
      index_prepare = MROWS;
      Draw_Prepare_Menu();
      break;

    case 2: // Control
      checkkey = Control;
      select_control.reset();
      index_control = MROWS;
      Draw_Control_Menu();
      break;

    case 3: // Leveling or Info
#if HAS_ONESTEP_LEVELING
      checkkey = Level;
      select_cextr.reset();
      Draw_Level_Menu();
   

#else
      checkkey = Info;
      Draw_Info_Menu();
#endif
      break;
    }
  }

  DWIN_UpdateLCD();
}

void DC_Show_defaut_image()
{
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Show(ICON, ICON_Defaut_Image, 36, 35);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Show(ICON, ICON_Defaut_Image, ICON_Defaut_Image_X, ICON_Defaut_Image_Y);
#endif
}




static void Display_Estimated_Time(int time) // Display remaining time.
{
  int h, m, s;
  char cmd[30] = {0};
  h = time / 3600;
  m = time % 3600 / 60;
  s = time % 60;
  if (h > 0)
  {
    // sprintf_P(cmd, PSTR("%dh%dm%ds"), h,m,s);
    sprintf_P(cmd, PSTR("%dh%dm"), h, m);
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, WORD_TIME_X + DATA_OFFSET_X, WORD_TIME_Y + DATA_OFFSET_Y, cmd);
  }
  else
  {
    sprintf_P(cmd, PSTR("%dm%ds"), m, s);
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, WORD_TIME_X + DATA_OFFSET_X, WORD_TIME_Y + DATA_OFFSET_Y, cmd);
  }
}

// Picture preview details display
#if HAS_MEDIA
static void Image_Preview_Information_Show(uint8_t ret)
{

#if ENABLED(DWIN_CREALITY_480_LCD)
#elif ENABLED(DWIN_CREALITY_320_LCD)
  // show title
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Estimated_Time, WORD_TIME_X, WORD_TIME_Y);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Filament_Used, WORD_LENTH_X, WORD_LENTH_Y);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Layer_Height, WORD_HIGH_X, WORD_HIGH_Y);
#if ENABLED(USER_LEVEL_CHECK) // Using the leveling calibration function
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Level_Calibration, WORD_PRINT_CHECK_X, WORD_PRINT_CHECK_Y);
    if (HMI_flag.Level_check_flag)
      DWIN_ICON_Show(ICON, ICON_LEVEL_CALIBRATION_ON, ICON_ON_OFF_X, ICON_ON_OFF_Y);
    else
      DWIN_ICON_Show(ICON, ICON_LEVEL_CALIBRATION_OFF, ICON_ON_OFF_X, ICON_ON_OFF_Y);
#endif
  }
  if (ret == METADATA_PARSE_ERROR)
  {
    // No image preview data
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, WORD_TIME_X + DATA_OFFSET_X + 52, WORD_TIME_Y + DATA_OFFSET_Y, F("0"));
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, WORD_LENTH_X + DATA_OFFSET_X + 52, WORD_LENTH_Y + DATA_OFFSET_Y, F("0"));
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, WORD_HIGH_X + DATA_OFFSET_X + 52, WORD_HIGH_Y + DATA_OFFSET_Y, F("0"));
    // DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, 175, 183, F("0"));
  }
  else
  {
    // Display_Estimated_Time(atoi((char *)model_information.pre_time)); // Show remaining time
    Display_Estimated_Time(ui.get_remaining_time()); // Show remaining time
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, WORD_LENTH_X + DATA_OFFSET_X, WORD_LENTH_Y + DATA_OFFSET_Y, &model_information.filament[0]);
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Black, WORD_HIGH_X + DATA_OFFSET_X, WORD_HIGH_Y + DATA_OFFSET_Y, &model_information.height[0]);
  }

#endif
}
#endif



// Image preview interface
#if ENABLED(DWIN_RENDER_THUMBNAIL)
#if HAS_MEDIA
  void Goto_ThumbPreview(){

    // SERIAL_ECHOLNPGM("Image Preview Info");
    // SERIAL_ECHOLNPGM("File Name: ", my_short_fn);
    checkkey = Show_gcode_pic;
    select_show_pic.reset();
    HMI_flag.select_flag = true;
    Clear_Main_Window();
    Draw_Mid_Status_Area(true);

    if (HMI_flag.language < Language_Max)
    {
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_X, BUTTON_Y);
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, BUTTON_X + BUTTON_OFFSET_X, BUTTON_Y);
    }

    // 0 - bed level toggle, 1 - cancel, 2 - confirm
    select_show_pic.now = 2; // Default to Confirm

    Draw_Show_G_Select_Highlight(true);
    
    char *const name = card.longest_filename();
    char str[MENU_CHAR_LIMIT + 1];
    // Cancel the suffix. For example: filename.gcode and remove .gocde.
    make_name_without_ext(str, name);
    
    // Show gcode file information
    uint8_t ret = METADATA_PARSE_ERROR;
    ret = read_gcode_model_information(my_short_fn);
    Image_Preview_Information_Show(ret);    

    // search and render thumbnail  
    DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_Red, Color_Bg_Blue, 10, 4, F("Rendering Thumbnail... Wait"));
    hasThumbnail = DWIN_RenderThumb(my_short_fn);

    if (!hasThumbnail) {
      // SERIAL_ECHOLNPGM("No thumbnail found, displaying default image.");
      DC_Show_defaut_image(); // Show default image if no thumbnail is found
    } else {
      // SERIAL_ECHOLNPGM("Thumbnail displayed successfully.");
    }
    Clear_Title_Bar();
    Draw_Title(str);

  }
#endif

#endif

// Open the file preview dialog for the file currently selected in the card
// reader. Shared by manual file selection and One Click Print.
#if HAS_MEDIA
void Goto_FilePreview()
{
  strncpy(my_short_fn, card.filename, sizeof(my_short_fn) - 1);
  my_short_fn[sizeof(my_short_fn) - 1] = '\0';

  #if ENABLED(DWIN_RENDER_THUMBNAIL)

    Goto_ThumbPreview();

  #else

    checkkey = Show_gcode_pic;
    select_show_pic.reset();
    HMI_flag.select_flag = true;
    Clear_Main_Window();
    Draw_Mid_Status_Area(true); // Rock 20230529
    if (HMI_flag.language < Language_Max)
    {
      #if ENABLED(DWIN_CREALITY_480_LCD)
        DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 26, 315);
        DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, 146, 315);
      #elif ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, BUTTON_X, BUTTON_Y);
        DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, BUTTON_X + BUTTON_OFFSET_X, BUTTON_Y);
      #endif
    }
    #if ENABLED(USER_LEVEL_CHECK)
      select_show_pic.now = 0; // Default selection
    #else
      select_show_pic.now = 1; // Default selection
    #endif

    Draw_Show_G_Select_Highlight(true);

    char *const name = card.longest_filename();
    char str[MENU_CHAR_LIMIT + 1];
    // Cancel the suffix. For example: filename.gcode and remove .gocde.
    make_name_without_ext(str, name);
    Draw_Title(str);
    uint8_t ret = METADATA_PARSE_ERROR;
    // Ender-3v3 SE temporarily does not support the image preview function to prevent freezing and displays the default preview image.
    // ret = gcodePicDataSendToDwin(card.filename, VP_OVERLAY_PIC_PREVIEW_1, PRIWIEW_PIC_FORMAT_NEED, PRIWIEW_PIC_RESOLITION_NEED);
    ret = read_gcode_model_information(card.filename);
    // if(ret == PIC_MISS_ERR)
    DC_Show_defaut_image();              // Since this project does not have image preview data, the default small robot image is displayed.
    Image_Preview_Information_Show(ret); // Picture preview details display

  #endif
}
#endif


// Select (and Print) File
#if HAS_MEDIA
void HMI_SelectFile()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();

  const uint16_t hasUpDir = !card.flag.workDirIsRoot;

  if (encoder_diffState == ENCODER_DIFF_NO)
  {
#if ALL(SDSUPPORT, SCROLL_LONG_FILENAMES)
    if (shift_ms && select_file.now >= 1 + hasUpDir)
    {
      // Scroll selected filename every second
      const millis_t ms = millis();
      if (ELAPSED(ms, shift_ms))
      {
        const bool was_reset = shift_amt < 0;
        shift_ms = ms + 375UL + was_reset * 250UL; // ms per character
        uint8_t shift_new = shift_amt + 1;         // Try to shift by...
        Draw_SDItem_Shifted(shift_new);            // Draw the item
        if (!was_reset && shift_new == 0)          // Was it limited to 0?
          shift_ms = 0;                            // No scrolling needed
        else if (shift_new == shift_amt)           // Scroll reached the end
          shift_new = -1;                          // Reset
        shift_amt = shift_new;                     // Set new scroll
      }
    }
#endif
    return;
  }

  // First pause is long. Easy.
  // On reset, long pause must be after 0.

  const uint16_t fullCnt = nr_sd_menu_items();

  if (encoder_diffState == ENCODER_DIFF_CW && fullCnt)
  {
    if (select_file.inc(1 + fullCnt))
    {
      const uint8_t itemnum = select_file.now - 1; // -1 for "Back"
      if (TERN0(SCROLL_LONG_FILENAMES, shift_ms))
      {
        // If line was shifted
        Erase_Menu_Text(itemnum + MROWS - index_file); // Erase and
        Draw_SDItem(itemnum - 1);                      // Redraw
      }
      if (select_file.now > MROWS && select_file.now > index_file)
      {
        // Cursor past the bottom
        index_file = select_file.now; // New bottom line
        Scroll_Menu(DWIN_SCROLL_UP);
#if ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_Draw_Rectangle(1, All_Black, 42, MBASE(MROWS) - 2, DWIN_WIDTH, MBASE(MROWS + 1) - 12);
#endif
        Draw_SDItem(itemnum, MROWS); // Draw and init the shift name
      }
      else
      {
        Move_Highlight(1, select_file.now + MROWS - index_file); // Just move highlight
        TERN_(SCROLL_LONG_FILENAMES, Init_Shift_Name());         // ...and init the shift name
      }
      TERN_(SCROLL_LONG_FILENAMES, Init_SDItem_Shift());
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW && fullCnt)
  {
    if (select_file.dec())
    {
      const uint8_t itemnum = select_file.now - 1; // -1 for "Back"
      if (TERN0(SCROLL_LONG_FILENAMES, shift_ms))
      {
        // If line was shifted
        Erase_Menu_Text(select_file.now + 1 + MROWS - index_file); // Erase and
        Draw_SDItem(itemnum + 1);                                  // Redraw
      }
      if (select_file.now < index_file - MROWS)
      {
        // Cursor past the top
        index_file--; // New bottom line
        Scroll_Menu(DWIN_SCROLL_DOWN);
#if ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_Draw_Rectangle(1, All_Black, 42, 25, DWIN_WIDTH, 59);
#endif
        if (index_file == MROWS)
        {
          Draw_Back_First();
          TERN_(SCROLL_LONG_FILENAMES, shift_ms = 0);
        }
        else
        {
          Draw_SDItem(itemnum, 0); // Draw the item (and init shift name)
        }
      }
      else
      {
        Move_Highlight(-1, select_file.now + MROWS - index_file); // Just move highlight
        TERN_(SCROLL_LONG_FILENAMES, Init_Shift_Name());          // ...and init the shift name
      }
      TERN_(SCROLL_LONG_FILENAMES, Init_SDItem_Shift()); // Reset left. Init timer.
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (select_file.now == 0)
    {
      // Back
      select_page.set(0);
      Goto_MainMenu();
    }
    else if (hasUpDir && select_file.now == 1)
    {
      // Cd up
      SDCard_Up();
      DWIN_UpdateLCD();
      return;
    }
    else
    {
      const uint16_t filenum = select_file.now - 1 - hasUpDir;
      card.selectFileByIndexSorted(filenum);
      if (card.flag.filenameIsDir)
      {
        SDCard_Folder(card.filename);
        DWIN_UpdateLCD();
        return;
      }
      else
      {
      
      
        Goto_FilePreview();
      }
    }
  }
  DWIN_UpdateLCD();
}
#elif ENABLED(M9001_DRAW_PROTOCOL)
void HMI_SelectFile() {
  const ENCODER_DiffState state = get_encoder_state(false);
  HostBrowser::tick(state == ENCODER_DIFF_CW ? 1 : state == ENCODER_DIFF_CCW ? -1
                    : state == ENCODER_DIFF_ENTER ? 2 : 0);
}
#else
void HMI_SelectFile() {
  if (get_encoder_state() == ENCODER_DIFF_ENTER) Goto_MainMenu();
}
#endif


/* Printing */
void HMI_Printing()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO || HMI_flag.pause_action || HMI_flag.Level_check_start_flag)
    return;
  // Hmi flag.pause action
  if (HMI_flag.done_confirm_flag)
  {
    if (encoder_diffState == ENCODER_DIFF_ENTER)
    {
      HMI_flag.done_confirm_flag = false;
      dwin_abort_flag = true; // Reset feedrate, return to Home
    }
    return;
  }
  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_print.inc(3))
    {
      switch (select_print.now)
      {
      case 0:
        ICON_Tune();
        break;
      case 1:
        ICON_Tune();
        if (marlin.printingIsPaused())
        {
          ICON_Continue();
        }
        else
        {
          ICON_Pause();
        }
        break;
      case 2:
        if (marlin.printingIsPaused())
        {

          ICON_Continue();
        }
        else
        {
          ICON_Pause();
        }
        ICON_Stop();
        break;
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_print.dec())
    {
      switch (select_print.now)
      {
      case 0:
        ICON_Tune();
        if (marlin.printingIsPaused())
          ICON_Continue();
        else
          ICON_Pause();
        break;
      case 1:
        if (marlin.printingIsPaused())
          ICON_Continue();
        else
          ICON_Pause();
        ICON_Stop();
        break;
      case 2:
        ICON_Stop();
        break;
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_print.now)
    {
    case 0: // Tune
      OctoRefresh = false;
      checkkey = Tune;
      HMI_ValueStruct.show_mode = 0;
      select_tune.reset();
      HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
      index_tune = MROWS;
      Draw_Tune_Menu();
      break;
    case 1: // Pause
      OctoRefresh = false;
      #if ENABLED(OCTOPRINT_PLUGIN)
        if (isPaused){
          isPaused = false;
          SERIAL_ECHOLNPGM("M9000 resume-job");
          Goto_ThumbPrint(false);
          
        }else{

          HMI_flag.select_flag = true;
          checkkey = Print_window;
          Popup_window_PauseOrStop();
        }
      #else
        if (HMI_flag.pause_flag)
        { // Sure
          Show_JPN_print_title();
          ICON_Pause();
          if (HMI_flag.cloud_printing_flag && !HMI_flag.filement_resume_flag)
          {
            SERIAL_ECHOLN("M79 S3");
          }
          pause_resume_feedstock(FEEDING_DEF_DISTANCE, FEEDING_DEF_SPEED);
          // strcat_P(cmd, M24_STR);
          queue.inject("M24");
          // RUN_AND_WAIT_GCODE_CMD("M24", true);
          // queue.enqueue_now_P(PSTR("M24"));
          // gcode.process_subcommands_now(F("M24"));
          Goto_PrintProcess();
        }
        else
        {
          // Cancel
          HMI_flag.select_flag = true;
          checkkey = Print_window;
          Popup_window_PauseOrStop();
        }
      #endif 
      break;
    case 2: // Stop
      OctoRefresh = false;
      HMI_flag.select_flag = true;
      checkkey = Print_window;
      Popup_window_PauseOrStop();
      break;
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

/* Pause and Stop window */
void HMI_PauseOrStop()
{
  OctoRefresh = false;
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  if (encoder_diffState == ENCODER_DIFF_CW)
    Draw_Select_Highlight(false);
  else if (encoder_diffState == ENCODER_DIFF_CCW)
    Draw_Select_Highlight(true);
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (select_print.now == 1)
    { // pause window
      #if ENABLED(OCTOPRINT_PLUGIN)
        if (HMI_flag.select_flag)
        {  
          isPaused = true;
          SERIAL_ECHOLNPGM("M9000 pause-job");
          Goto_ThumbPrint(false);
        }
        else
        {
          Goto_ThumbPrint(false);
        }  
      #else
        if (HMI_flag.select_flag)
        {
          HMI_flag.pause_action = true;
          if (HMI_flag.cloud_printing_flag && !HMI_flag.filement_resume_flag)
          {
            SERIAL_ECHOLN("M79 S2"); // 3:cloud print pause
          }

          #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if(hasThumbnail){
            Goto_ThumbPrint(false);
          } else {
            Goto_PrintProcess();
          }  
          #else
            Goto_PrintProcess();
          #endif
          
          // Queue.inject p(pstr("m25"));
          RUN_AND_WAIT_GCODE_CMD("M25", true);
          ICON_Continue();
          // Queue.enqueue now p(pstr("m25"));
        }
        else
        {
          #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if(hasThumbnail){
            Goto_ThumbPrint(false);
          } else {
            Goto_PrintProcess();
          }  
          #else
            Goto_PrintProcess();
          #endif
        }
       #endif 
    }
    else if (select_print.now == 2)
    { // stop window
      #if ENABLED(OCTOPRINT_PLUGIN)
        if (HMI_flag.select_flag)
        {  
          isPaused = false;
          SERIAL_ECHOLNPGM("M9000 cancel-job");
          hostui.cancel();
          #if ENABLED(M9001_DRAW_PROTOCOL)
            // A selected host file may not be printing yet. Always leave its card.
            select_page.set(0);
            Goto_MainMenu();
          #endif
        }
        else
        {
          Goto_ThumbPrint(false);
        }

      #else
        if (HMI_flag.select_flag)
        {
          if (HMI_flag.home_flag)
            planner.synchronize();                 // Wait for planner moves to finish!
          marlin.end_waiting(); // Stop waiting for heating/user

          HMI_flag.disallow_recovery_flag = true; // Data recovery is not allowed
          print_job_timer.stop();
          thermalManager.disable_all_heaters();
          print_job_timer.reset();
          thermalManager.setTargetHotend(0, 0);
          thermalManager.setTargetBed(0);
          thermalManager.zero_fan_speeds();

          TERN_(POWER_LOSS_RECOVERY, recovery.info.sd_printing_flag = false); // rock_20210820
          // rock_20210830 The following sentence is absolutely not required. It will perform two main interface operations.
          // dwin_abort_flag = true; //Reset feedrate, return to Home
          #ifdef ACTION_ON_CANCEL
            hostui.cancel();
          #endif
                  // BL24CXX::EEPROM_Reset(PLR_ADDR, (uint8_t*)&recovery.info, sizeof(recovery.info));//rock_20210812  清空 EEPROM
          // checkkey = Popup_Window;
          Popup_Window_Home(true); // Rock 20221018

          TERN_(SDSUPPORT, card.abortFilePrintSoon()); // Let the main loop handle SD abort  //rock_20211020
          checkkey = Back_Main;
          if (HMI_flag.cloud_printing_flag)
          {
            HMI_flag.cloud_printing_flag = false;
            SERIAL_ECHOLN("M79 S4");
          }
        }
        else
        {
          #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if(hasThumbnail){
            Goto_ThumbPrint(false);
          } else {
            Goto_PrintProcess();
          }  
          #else
            Goto_PrintProcess();
          #endif
        }
      #endif  
    }
    else if (select_print.now == 20)
    {
      if (HMI_flag.select_flag)
      {
        // Reset EEPROM
        settings.reset();
        // After resetting, the language needs to be refreshed again.
        Clear_Main_Window();
        DWIN_ICON_Not_Filter_Show(Background_ICON, Background_reset, 0, 25);
        settings.save();
        delay(100);
        HMI_ResetLanguage();
        HMI_ValueStruct.Auto_PID_Value[1] = 100; // Pid number reset
        HMI_ValueStruct.Auto_PID_Value[2] = 260; // Pid number reset
        Save_Auto_PID_Value();
        hal.reboot(); // Mcu resets into bootloader
      }
      else
      {
        // cancel reset
        Goto_MainMenu();
      }
    }

  }
  DWIN_UpdateLCD();
}

#if ENABLED(HAS_CHECKFILAMENT)
/* Check filament */
void HMI_Filament()
{
  ENCODER_DiffState encoder_diffState;
  if (READ(CHECKFILAMENT_PIN) && HMI_flag.cloud_printing_flag)
  {
    // Prevent shaking rock_20210910
    delay(200);
    if (READ(CHECKFILAMENT_PIN))
    {
      SERIAL_ECHOLN(STR_BUSY_PAUSED_FOR_USER);
    }
  }
  else if (!READ(CHECKFILAMENT_PIN) && (!HMI_flag.filament_recover_flag))
  {
    // Prevent shaking rock_20210910
    delay(200);
    if (!READ(CHECKFILAMENT_PIN))
    {
      HMI_flag.filament_recover_flag = true;
      // Clear update area
      Popup_window_Filament();
    }
  }
  else if (READ(CHECKFILAMENT_PIN) && (HMI_flag.filament_recover_flag))
  {
    // Prevent shaking rock_20210910
    delay(200);
    if (READ(CHECKFILAMENT_PIN))
    {
      HMI_flag.filament_recover_flag = false;
      // Clear update area
      Popup_window_Filament();
    }
  }

  encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    HMI_flag.select_flag = 0;
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_Draw_Rectangle(0, Color_Bg_Window, 25, 279, 126, 318);
    DWIN_Draw_Rectangle(0, Color_Bg_Window, 24, 278, 127, 319);
    DWIN_Draw_Rectangle(0, Select_Color, 145, 279, 246, 318);
    DWIN_Draw_Rectangle(0, Select_Color, 144, 278, 247, 319);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    // DWIN_Draw_Rectangle(0, Color_Bg_Window, 25, 169, 126, 202);
    // DWIN_Draw_Rectangle(0, Color_Bg_Window, 24, 168, 127, 203);
    // DWIN_Draw_Rectangle(0, Select_Color, 133, 169, 228, 202);
    // DWIN_Draw_Rectangle(0, Select_Color, 132, 168, 229, 203);
    Draw_Select_Highlight(false);
// DWIN_Draw_Rectangle(0, Color_Bg_Window, 133, 169, 226, 202);
// DWIN_Draw_Rectangle(0, Color_Bg_Window, 132, 168, 227, 203);
// DWIN_Draw_Rectangle(0, Select_Color, 25, 169, 126, 202);
// DWIN_Draw_Rectangle(0, Select_Color, 24, 168, 127, 203);
#endif
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    // SERIAL_ECHOPGM("go to ENCODER_DIFF_CCW");
    HMI_flag.select_flag = 1;
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_Draw_Rectangle(0, Color_Bg_Window, 145, 279, 246, 318);
    DWIN_Draw_Rectangle(0, Color_Bg_Window, 144, 278, 247, 319);
    DWIN_Draw_Rectangle(0, Select_Color, 25, 279, 126, 318);
    DWIN_Draw_Rectangle(0, Select_Color, 24, 278, 127, 319);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    // DWIN_Draw_Rectangle(0, Color_Bg_Window, 145, 169, 228, 202);
    // DWIN_Draw_Rectangle(0, Color_Bg_Window, 144, 168, 229, 203);
    // DWIN_Draw_Rectangle(0, Select_Color, 25, 169, 126, 202);
    // DWIN_Draw_Rectangle(0, Select_Color, 24, 168, 127, 203);
    Draw_Select_Highlight(true);
#endif
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    // SERIAL_ECHOLNPGM("HMI_flag.select_flag=: ", HMI_flag.select_flag);
    if (HMI_flag.select_flag)
    {
      // If(read(checkfilament pin))
      if (READ(CHECKFILAMENT_PIN) == 0)
      {
        // Prevent shaking rock_20210910
        delay(200);
        // If(read(checkfilament pin))
        if (READ(CHECKFILAMENT_PIN) == 0)
        {
          // Resume
          HMI_flag.cutting_line_flag = false;
          temp_cutting_line_flag = false;
          if (HMI_flag.cloud_printing_flag)
          {
            // Release the material outage state and respond to cloud commands
            HMI_flag.filement_resume_flag = false;
            // SERIAL_ECHOLN("M79 S3");
            print_job_timer.start();
            gcode.process_subcommands_now(F("M24"));
            Goto_PrintProcess();
            // Pause interface
            ICON_Pause();
          }
          else
          {
            if ((!HMI_flag.remove_card_flag) && (!temp_remove_card_flag))
            {
              pause_resume_feedstock(FEEDING_DEF_DISTANCE, FEEDING_DEF_SPEED);
              gcode.process_subcommands_now(F("M24"));
              Goto_PrintProcess();
            }
          }
          // Can receive gcod instructions
          HMI_flag.disable_queued_cmd = false;
        }
      }
    }
    else
    {
      // Don't prompt again
      HMI_flag.cutting_line_flag = false;
      temp_cutting_line_flag = false;
      // HMI_flag.select_flag=1; //Set to select the OK button by default
      //  Goto_PrintProcess(); //rock_21010914
      if (HMI_flag.home_flag)
        planner.synchronize();                 // Wait for planner moves to finish!
      marlin.end_waiting(); // Stop waiting for heating/user
      // Data recovery is not allowed
      HMI_flag.disallow_recovery_flag = true;
      // Rock 20211017
      queue.clear();
      motion.quickstop_stepper();
      print_job_timer.stop();
      thermalManager.disable_all_heaters();
      print_job_timer.reset();
      thermalManager.setTargetHotend(0, 0);
      thermalManager.setTargetBed(0);
      thermalManager.zero_fan_speeds();

      // Rock 20210820
      TERN_(POWER_LOSS_RECOVERY, recovery.info.sd_printing_flag = false);
      // rock_20210830 The following sentence is absolutely not required, and the main interface operation will be performed twice.
      // Reset feedrate, return to Home
      // dwin_abort_flag = true;

#ifdef ACTION_ON_CANCEL
      hostui.cancel();
#endif
      Popup_Window_Home(true);
      // Let the main loop handle SD abort  //rock_20211020
      TERN_(SDSUPPORT, card.abortFilePrintSoon());
      checkkey = Back_Main;
      if (HMI_flag.cloud_printing_flag)
      {
        HMI_flag.cloud_printing_flag = false;
        SERIAL_ECHOLN("M79 S4");
        // rock_20211022  tell wif_box print stop
        // gcode.process_subcommands_now(F("M79 S4"));
      }
    }
    // Material break recovery flag cleared
    HMI_flag.filament_recover_flag = false;
  }
  DWIN_UpdateLCD();
}

/* Remove card window */
#if HAS_MEDIA
void HMI_Remove_card()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  // ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    // Have a card
    if (card.isSDCardInserted())
    {
      HMI_flag.remove_card_flag = false;
      temp_remove_card_flag = false;
      // #if ENABLED(PAUSE_HEAT)
      //   char cmd[20];
      // #endif
      gcode.process_subcommands_now(F("M24"));
      Goto_PrintProcess();
      // Recovery.info.sd printing flag=remove card flag;
    }
    else
    {
      // Remove card window check();
    }
  }
  DWIN_UpdateLCD();
}
#endif

#endif
void CR_Touch_error_func()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  // ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    // Hmi flag.cr touch error flag=false;
    // hal.reboot(); // Mcu resets into bootloader
    hal.reboot();
  }
}
// Calibration failures have their own state so acknowledging an error cannot
// retry M8015 or complete the first-boot wizard through HMI_Confirm.
static bool calibration_recovery_busy = false;

void DWIN_CalibrationFailed(const bool homing_failed) {
  HMI_flag.leveling_offset_flag = HMI_flag.Pressure_Height_end = false;
  HMI_flag.local_leveling_flag = HMI_flag.G29_finish_flag = false;
  HMI_flag.Level_check_start_flag = HMI_flag.Need_g29_flag = false;
  HMI_flag.Refresh_bottom_flag = true;
  motion.set_axis_untrusted(Z_AXIS);
  checkkey = CalibrationError;
  #if ENABLED(OCTOPRINT_PLUGIN)
    OctoRefresh = false;
  #endif
  Clear_Main_Window();
  Draw_Title(HMI_flag.language == Spanish ? F("Error de calibracion") : F("Calibration failed"));
  Draw_Popup_Bkgd_60();
  DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Window, 32, 92,
                   HMI_flag.language == Spanish ? F("Fallo al calcular") : F("Could not calculate"));
  DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Window, 32, 116,
                   HMI_flag.language == Spanish ? F("la calibracion.") : F("calibration data."));
  if (homing_failed)
    DWIN_Draw_String(false, false, font8x16, Color_Red, Color_Bg_Window, 24, 148,
                     HMI_flag.language == Spanish ? F("Homing fallo. Revisar.") : F("Homing failed. Check."));
  DWIN_Draw_Rectangle(1, Color_Bg_Blue, 16, 188, DWIN_WIDTH - 16, 220);
  DWIN_Draw_Rectangle(0, Color_Yellow, 16, 188, DWIN_WIDTH - 16, 220);
  DWIN_Draw_String(false, false, font8x16, Color_Yellow, Color_Bg_Blue, 48, 196,
                   HMI_flag.language == Spanish ? F("Homing y menu") : F("Home / Main menu"));
  DWIN_UpdateLCD();
}

static void HMI_CalibrationError() {
  const ENCODER_DiffState state = get_encoder_state();
  if (state != ENCODER_DIFF_ENTER || calibration_recovery_busy) return;
  calibration_recovery_busy = true;

  // A probe alarm may have stopped Marlin. This explicit click authorizes
  // homing only; do not flush/replay the host queue or resume a print.
  if (marlin.isStopped()) {
    marlin.setState(MF_RUNNING);
    ui.reset_alert_level();
  }
  if (marlin.isRunning()) {
    Popup_Window_Home();
    motion.set_axis_untrusted(Z_AXIS);
    gcode.home_all_axes();
    planner.synchronize();
  }
  if (marlin.isRunning() && motion.all_axes_trusted()) {
    select_page.set(0);
    Goto_MainMenu();
  }
  else
    DWIN_CalibrationFailed(true);
  calibration_recovery_busy = false;
}

// An interface with an OK button
void HMI_Confirm()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  // ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  // SERIAL_ECHOLNPGM("#### HMI_Confirm");
  // SERIAL_ECHOLNPGM("#### HMI_flag.boot_step:", HMI_flag.boot_step);
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (Set_language == HMI_flag.boot_step)
    {

      // SERIAL_ECHOLNPGM("#### HMI_Confirm 1st IF ", Set_language, " ", HMI_flag.boot_step);
      HMI_flag.boot_step = Set_high; // The current step switches to the high state
      // SERIAL_ECHOLNPGM(" #### HMI_flag.boot_step Language:", HMI_flag.boot_step);
      Popup_Window_Height(Nozz_Start); // Jump to height page
      checkkey = ONE_HIGH;             // Enter the high logic
#if ANY(USE_AUTOZ_TOOL, USE_AUTOZ_TOOL_2)
      queue.inject_P(PSTR("M8015 S1"));
#endif
      // Checkkey=max gui;
    }
    else if (Set_high == HMI_flag.boot_step) // Boot boot failed.
    {
      // SERIAL_ECHOLNPGM("#### HMI_Confirm 2nd IF ", Set_high, " ", HMI_flag.boot_step);
      HMI_flag.boot_step = Set_high; // After the current height adjustment fails, repeat the height adjustment operation.
      // SERIAL_ECHOLNPGM("### HMI_flag.boot_step set Offset:", HMI_flag.boot_step);
      Popup_Window_Height(Nozz_Start); // Jump to height page
      checkkey = ONE_HIGH;             // Enter the high logic
#if ANY(USE_AUTOZ_TOOL, USE_AUTOZ_TOOL_2)
      queue.inject_P(PSTR("M8015 S1"));
#endif
    }
    else if (Set_levelling == HMI_flag.boot_step) // Boot boot leveling successful
    {
      // SERIAL_ECHOLNPGM("### HMI_Confirm 3rd IF ", Set_levelling, " ", HMI_flag.boot_step);
      HMI_flag.boot_step = Boot_Step_Max; // Set the current step to the boot completion flag and save it
      Save_Boot_Step_Value();             // Save boot steps
      HMI_flag.Need_boot_flag = false;    // No need to boot in the future
      // HMI_flag.G29_finish_flag=false; //Exit the editing page and enter the leveling page. Turning the knob is not allowed at the beginning.
      select_page.set(0); // Action to jump to the main interface
      Goto_MainMenu();
    }
    else if (Boot_Step_Max == HMI_flag.boot_step) // After normal high altitude failure
    {
      // SERIAL_ECHOLNPGM("### HMI_Confirm 4th IF ", Boot_Step_Max, " ", HMI_flag.boot_step);
      // SERIAL_ECHOLNPGM("### HMI_flag.boot_step step Max:", HMI_flag.boot_step);
      Popup_Window_Height(Nozz_Start); // Jump to height page
      checkkey = ONE_HIGH;             // Enter the high logic
#if ANY(USE_AUTOZ_TOOL, USE_AUTOZ_TOOL_2)
      queue.inject_P(PSTR("M8015 S1"));
#endif
      // HMI_flag.Need_boot_flag=false; //No need to boot in the future
      // select_page.set(0);//The action of jumping to the main interface
      // Goto_MainMenu();
    }
    else // If you are not in the booting step, the height setting failure interface pops up and you click the "OK" button to restart the height setting.
    {
      // SERIAL_ECHOLNPGM("### HMI_Confirm ELSE IF ", HMI_flag.boot_step);
      Popup_Window_Height(Nozz_Start); // Jump to height page
      checkkey = ONE_HIGH;             // Enter the high logic
#if ANY(USE_AUTOZ_TOOL, USE_AUTOZ_TOOL_2)
      queue.inject_P(PSTR("M8015"));
#endif
    }
#if ENABLED(EEPROM_SETTINGS) && ENABLED(IIC_BL24CXX_EEPROM)
    // Save boot step value();//Save the boot step
#endif
  }
}
void HMI_Auto_In_Feedstock()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  // if (encoder_diffState == ENCODER_DIFF_NO /*|| (!HMI_flag.Auto_inout_end_flag)*/) return;
  if (!HMI_flag.Auto_inout_end_flag)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER) // Click to confirm that the feed is completed
  {
    //  checkkey = Prepare;
    //  select_prepare.set(PREPARE_CASE_INSTORK);
    //  Draw_Prepare_Menu();
    // SERIAL_ECHOLNPGM("HMI_flag.Auto_inout_end_flag:", HMI_flag.Auto_inout_end_flag);
    // if (planner.has_blocks_queued())return;
    HMI_flag.Auto_inout_end_flag = false;
    In_out_feedtock(50, FEEDING_DEF_SPEED * 2, true);               // 40mm/s feeding 30mm
    In_out_feedtock(IN_DEF_DISTANCE - 50, FEEDING_DEF_SPEED, true); // Feed 60mm

    HMI_flag.Refresh_bottom_flag = false; // Refresh bottom parameters
    checkkey = Prepare;
    select_prepare.set(PREPARE_CASE_INSTORK);
    Draw_Mid_Status_Area(true); // Rock 20230529

    Draw_Prepare_Menu();
    // HMI_Auto_IN_Out_Feedstock(); //Return to the preparation interface.
    SET_HOTEND_TEMP(STOP_TEMPERATURE, 0); // Cool down to 140℃
    // WAIT_HOTEND_TEMP(60 *5 *1000, 5); //Wait for the nozzle temperature to reach the set value
  }
}

void HMI_Auto_IN_Out_Feedstock()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  // if (encoder_diffState == ENCODER_DIFF_NO && HMI_flag.Auto_inout_end_flag) return;
  // if (encoder_diffState == ENCODER_DIFF_NO && (!HMI_flag.Auto_inout_end_flag)) return;
  if (!HMI_flag.Auto_inout_end_flag)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER) // Click to confirm that the return is completed
  {
    HMI_flag.Refresh_bottom_flag = false; // Refresh bottom parameters
    checkkey = Prepare;
    Draw_Mid_Status_Area(true); // Rock 20230529
    select_prepare.set(PREPARE_CASE_OUTSTORK);
    Draw_Prepare_Menu();
    HMI_flag.Auto_inout_end_flag = false;
  }
}
void Draw_Move_Menu()
{
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  if (HMI_flag.language < Language_Max)
  {
    // "move"
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Move_Title, TITLE_X, TITLE_Y);
// DWIN_Frame_AreaCopy(1, 58, 118, 106, 132, LBLX, MBASE(1));
// DWIN_Frame_AreaCopy(1, 109, 118, 157, 132, LBLX, MBASE(2));
// DWIN_Frame_AreaCopy(1, 160, 118, 209, 132, LBLX, MBASE(3));
#if ENABLED(DWIN_CREALITY_480_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveX, 60, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveY, 60, MBASE(2) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveZ, 60, MBASE(3) + JPN_OFFSET);
#if HAS_HOTEND
    // DWIN_Frame_AreaCopy(1, 212, 118, 253, 131, LBLX, MBASE(4));
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveE, 60, MBASE(4) + JPN_OFFSET);
#endif
#elif ENABLED(DWIN_CREALITY_320_LCD)
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveX, 50, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveY, 50, MBASE(2) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveZ, 50, MBASE(3) + JPN_OFFSET);
#if HAS_HOTEND
    // DWIN_Frame_AreaCopy(1, 212, 118, 253, 131, LBLX, MBASE(4));
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MoveE, 50, MBASE(4) + JPN_OFFSET);
#endif
    DWIN_Draw_Label(MBASE(5), F(" Probe Deploy"));
    DWIN_Draw_Label(MBASE(6), F(" Probe Stow"));
#endif
  }
  else
  {
#ifdef USE_STRING_HEADINGS
    Draw_Title(GET_TEXT_F(MSG_MOVE_AXIS));
#else
    DWIN_Frame_TitleCopy(1, 231, 2, 265, 12); // "move"
#endif
    draw_move_en(MBASE(1));
    say_x(36, MBASE(1)); // "Move X"
    draw_move_en(MBASE(2));
    say_y(36, MBASE(2)); // "Move Y"
    draw_move_en(MBASE(3));
    say_z(36, MBASE(3)); // "Move Z"
#if HAS_HOTEND
    DWIN_Frame_AreaCopy(1, 123, 192, 176, 202, LBLX, MBASE(4)); // "extruder"
#endif
  }

  Draw_Back_First(select_axis.now == 0);
  if (select_axis.now)
    Draw_Menu_Cursor(select_axis.now);

  // Draw separators and icons
  LOOP_L_N(i, 3 + ENABLED(HAS_HOTEND))
  Draw_Menu_Line(i + 1, ICON_MoveX + i);
  Draw_Menu_Line(5, ICON_Edit_Level_Data);
  Draw_Menu_Line(6, ICON_Edit_Level_Data);
}

void Draw_AdvSet_Menu()
{
  Clear_Main_Window();

#if ADVSET_CASE_TOTAL >= 6
  const int16_t scroll = MROWS - index_advset; // Scrolled-up lines
#define ASCROL(L) (scroll + (L))
#else
#define ASCROL(L) (L)
#endif

#define AVISI(L) WITHIN(ASCROL(L), 0, MROWS)

  Draw_Title(GET_TEXT_F(MSG_ADVANCED_SETTINGS));

  if (AVISI(0))
    Draw_Back_First(select_advset.now == 0);
  if (AVISI(ADVSET_CASE_HOMEOFF))
    Draw_Menu_Line(ASCROL(ADVSET_CASE_HOMEOFF), ICON_HomeOff, GET_TEXT(MSG_SET_HOME_OFFSETS), true); // Home Offset >
#if HAS_ONESTEP_LEVELING
  if (AVISI(ADVSET_CASE_PROBEOFF))
    Draw_Menu_Line(ASCROL(ADVSET_CASE_PROBEOFF), ICON_ProbeOff, GET_TEXT(MSG_ZPROBE_OFFSETS), true); // Probe Offset >
#endif
  if (AVISI(ADVSET_CASE_HEPID))
    Draw_Menu_Line(ASCROL(ADVSET_CASE_HEPID), ICON_PIDNozzle, "Hotend PID", false); // Nozzle PID
  if (AVISI(ADVSET_CASE_BEDPID))
    Draw_Menu_Line(ASCROL(ADVSET_CASE_BEDPID), ICON_PIDbed, "Bed PID", false); // Bed PID
#if ENABLED(POWER_LOSS_RECOVERY)
  if (AVISI(ADVSET_CASE_PWRLOSSR))
  {
    Draw_Menu_Line(ASCROL(ADVSET_CASE_PWRLOSSR), ICON_Motion, "Power-loss recovery", false); // Power-loss recovery
    Draw_Chkb_Line(ASCROL(ADVSET_CASE_PWRLOSSR), recovery.enabled);
  }
#endif
  if (select_advset.now)
    Draw_Menu_Cursor(ASCROL(select_advset.now));
}

void Draw_HomeOff_Menu()
{
  Clear_Main_Window();
  Draw_Title(GET_TEXT_F(MSG_SET_HOME_OFFSETS)); // Home Offsets
  Draw_Back_First(select_item.now == 0);
  Draw_Menu_Line(1, ICON_HomeOffX, GET_TEXT(MSG_HOME_OFFSET_X)); // Home X Offset
  DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Home_OffX_scaled);
  Draw_Menu_Line(2, ICON_HomeOffY, GET_TEXT(MSG_HOME_OFFSET_Y)); // Home Y Offset
  DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Home_OffY_scaled);
  Draw_Menu_Line(3, ICON_HomeOffZ, GET_TEXT(MSG_HOME_OFFSET_Z)); // Home Y Offset
  DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Home_OffZ_scaled);
  if (select_item.now)
    Draw_Menu_Cursor(select_item.now);
}

#if HAS_ONESTEP_LEVELING
void Draw_ProbeOff_Menu()
{
  Clear_Main_Window();
  Draw_Title(GET_TEXT_F(MSG_ZPROBE_OFFSETS)); // Probe Offsets
  Draw_Back_First(select_item.now == 0);
  Draw_Menu_Line(1, ICON_ProbeOffX, GET_TEXT(MSG_ZPROBE_XOFFSET)); // Probe X Offset
  DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Probe_OffX_scaled);
  Draw_Menu_Line(2, ICON_ProbeOffY, GET_TEXT(MSG_ZPROBE_YOFFSET)); // Probe Y Offset
  DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Probe_OffY_scaled);
  if (select_item.now)
    Draw_Menu_Cursor(select_item.now);
}
#endif

#if ENABLED(SPEAKER)
#include "../../../libs/buzzer.h"
#endif

void HMI_AudioFeedback(const bool success = true)
{
  if (success)
  {
#if ENABLED(SPEAKER)
    buzzer.tone(100, 659);
    buzzer.tone(10, 0);
    buzzer.tone(100, 698);
#endif
  }
  else
  {
#if ENABLED(SPEAKER)
    buzzer.tone(40, 440);
#endif
  }
}

void Draw_Display_Menu()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true);
  HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter

  // Back option
  const uint8_t scroll = select_display.now > MROWS ? select_display.now - MROWS : 0;
  if (!scroll) Draw_Back_First(select_display.now == 0);
  // Title
  Draw_Title(F("Display Settings"));

  const uint8_t beep_row = 1 - scroll;
  DWIN_Draw_Label(MBASE(beep_row), F("Mute/Unmute Beeper"));
  Draw_Menu_Line(beep_row, ICON_Contact);

  #if ENABLED(DWIN_DIMM_MENU)
    // There's no graphical asset for this label, so we just write it as string
    DWIN_Draw_Label(MBASE(2 - scroll), F("Max Brightness(%)"));
    Draw_Menu_Line(2 - scroll, ICON_PrintSize);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(2 - scroll) + 3, ((MAX_SCREEN_BRIGHTNESS - 164) * 100) / 66);

    // There's no graphical asset for this label, so we just write it as string
    DWIN_Draw_Label(MBASE(3 - scroll), F("Dimm Brightness(%)"));
    Draw_Menu_Line(3 - scroll, ICON_Hardware_version);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(3 - scroll) + 3, ((DIMM_SCREEN_BRIGHTNESS - 164) * 100) / 66);

    // There's no graphical asset for this label, so we just write it as string
    DWIN_Draw_Label(MBASE(4 - scroll), F(" Mins Before Dimm"));
    Draw_Menu_Line(4 - scroll, ICON_PrintTime);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(4 - scroll) + 3, TURN_OFF_TIME);
    constexpr uint8_t done_item = 5, store_item = 5 + ENABLED(DWIN_PRINT_DONE_SOUND);
  #else
    constexpr uint8_t done_item = 2, store_item = 2 + ENABLED(DWIN_PRINT_DONE_SOUND);
  #endif
  #if ENABLED(DWIN_PRINT_DONE_SOUND)
    DWIN_Draw_Label(MBASE(done_item - scroll), F("Print done sound"));
    Draw_Menu_Line(done_item - scroll, ICON_Contact);
    Draw_Chkb_Line(done_item - scroll, PrintDoneSound::enabled);
  #endif
  if (store_item <= MROWS + scroll) {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Store, 60, MBASE(store_item - scroll) + JPN_OFFSET);
    Draw_Menu_Line(store_item - scroll, ICON_WriteEEPROM);
  }
  if (select_display.now) Draw_Menu_Cursor(select_display.now - scroll);
}

void HMI_Display_Menu()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    #if ENABLED(DWIN_DIMM_MENU)
      const int16_t max_items = 5 + ENABLED(DWIN_PRINT_DONE_SOUND);
    #else
      const int16_t max_items = 2 + ENABLED(DWIN_PRINT_DONE_SOUND);
    #endif
    if (select_display.inc(1 + max_items)) {
      if (select_display.now > MROWS) Draw_Display_Menu();
      else Move_Highlight(1, select_display.now);
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    const bool scrolled = select_display.now > MROWS;
    if (select_display.dec()) {
      if (scrolled) Draw_Display_Menu();
      else Move_Highlight(-1, select_display.now);
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_display.now)
    {
    case 0: // Back
      checkkey = Prepare;
      select_prepare.now = PREPARE_CASE_DISPLAY;
      Draw_Prepare_Menu();
      break;
    case 1: // Toggle LCD Beeper
      toggle_LCDBeep = !toggle_LCDBeep;
      break;
  #if ENABLED(DWIN_DIMM_MENU)    
    case 2: // Max Brightness
      checkkey = Max_LCD_Bright;
      // LIMIT(HMI_ValueStruct.LCD_MaxBright, 0, 100);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(2) + 3, ((MAX_SCREEN_BRIGHTNESS - 164) * 100) / 66);
      EncoderRate.enabled = true;
      break;
    case 3: // Dim Brightness
      checkkey = Dimm_Bright;
      // LIMIT(HMI_ValueStruct.LCD_DimmBright, 0, 100);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(3) + 3, ((DIMM_SCREEN_BRIGHTNESS - 164) * 100) / 66);
      EncoderRate.enabled = true;
      break;
    case 4: // Dim Time
      checkkey = DimmTime;
      // LIMIT(HMI_ValueStruct.LCD_DimmBright, 0, 100);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(4) + 3, HMI_ValueStruct.Dimm_Time);
      EncoderRate.enabled = true;
      break;
  
    case 5 + ENABLED(DWIN_PRINT_DONE_SOUND):
      settings.save();
      break;
    #if ENABLED(DWIN_PRINT_DONE_SOUND)
    case 5:
    #endif
  #else
    case 2 + ENABLED(DWIN_PRINT_DONE_SOUND):
      settings.save();
      break;
    #if ENABLED(DWIN_PRINT_DONE_SOUND)
    case 2:
    #endif
  #endif
      #if ENABLED(DWIN_PRINT_DONE_SOUND)
        PrintDoneSound::enabled = !PrintDoneSound::enabled;
        if (!PrintDoneSound::enabled) PrintDoneSound::cancel();
        Draw_Chkb_Line(select_display.now, PrintDoneSound::enabled);
      #endif
      break;
    default:
      break;    
    }
  }
  DWIN_UpdateLCD();
}


#if ENABLED(DWIN_DIMM_MENU)
    void HMI_LCDBright()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO)
        return;

      if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.LCD_MaxBright))
      {
        EncoderRate.enabled = false;
        LIMIT(HMI_ValueStruct.LCD_MaxBright, 5, 100);
        checkkey = Display_Menu;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(2) + 3, HMI_ValueStruct.LCD_MaxBright);
        int16_t luminance = 164 + ((HMI_ValueStruct.LCD_MaxBright * 66) / 100);
        MAX_SCREEN_BRIGHTNESS = luminance;
        DWIN_Backlight_SetLuminance(luminance);
        // save to eeprom
        return;
      }

      LIMIT(HMI_ValueStruct.LCD_MaxBright, 5, 100);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(2) + 3, HMI_ValueStruct.LCD_MaxBright);
    }

    void HMI_LCDDimm()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO)
        return;

      if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.LCD_DimmBright))
      {
        EncoderRate.enabled = false;
        LIMIT(HMI_ValueStruct.LCD_DimmBright, 0, 100);
        checkkey = Display_Menu;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(3) + 3, HMI_ValueStruct.LCD_DimmBright);
        int16_t luminance = 164 + ((HMI_ValueStruct.LCD_DimmBright * 66) / 100);
        DIMM_SCREEN_BRIGHTNESS = luminance;
        // save to eeprom
        return;
      }

      LIMIT(HMI_ValueStruct.LCD_DimmBright, 0, 100);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(3) + 3, HMI_ValueStruct.LCD_DimmBright);
    }

    void HMI_DimmTime()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO)
        return;

      if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Dimm_Time))
      {
        EncoderRate.enabled = false;
        LIMIT(HMI_ValueStruct.Dimm_Time, 1, 60);
        checkkey = Display_Menu;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(4) + 3, HMI_ValueStruct.Dimm_Time);
        TURN_OFF_TIME = HMI_ValueStruct.Dimm_Time;
        // save to eeprom
        return;
      }

      LIMIT(HMI_ValueStruct.Dimm_Time, 1, 60);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(4) + 3, HMI_ValueStruct.Dimm_Time);
    }
#endif


#if ENABLED(DWIN_ZHOME_MENU)
  void HMI_ZHeight()
  {
    ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
    if (encoder_diffState == ENCODER_DIFF_NO)
      return;

    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Z_height))
    {
      EncoderRate.enabled = false;
      LIMIT(HMI_ValueStruct.Z_height, 10, 100);
      checkkey = Prepare;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(PREPARE_CASE_ZHEIGHT + MROWS - index_prepare), HMI_ValueStruct.Z_height);
      CZ_AFTER_HOMING = HMI_ValueStruct.Z_height;
      // save to eeprom
      return;
    }

    LIMIT(HMI_ValueStruct.Z_height, 10, 100);
    DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(PREPARE_CASE_ZHEIGHT + MROWS - index_prepare), HMI_ValueStruct.Z_height);
  }
#endif  

#if ENABLED(DWIN_CUSTOM_EXTRUDE)
    void Draw_CExtrude_Menu()
    {
      Clear_Main_Window();
      Draw_Mid_Status_Area(true);
      HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter

      // Back option
      Draw_Back_First();
      // Title
      Draw_Title(F("Custom Extrude"));
      // NoozleTemp String Icon
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, 42, MBASE(1) + JPN_OFFSET);
      // Menu Line with Nozzle Icon
      Draw_Menu_Line(1, ICON_HotendTemp);
      // Current Value of NoozleTemp
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(1) + 3, thermalManager.degTargetHotend(0));

      // There's no graphical asset for this label, so we just write it as string
      DWIN_Draw_Label(MBASE(2), F("Ext. Length(mm)"));
      // Menu Line with Extrusion Icon
      Draw_Menu_Line(2, ICON_StepE);
      // Current Value of Extrusion Length
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(2) + 3, HMI_ValueStruct.Extrusion_Length);

      // There's no graphical asset for this label, so we just write it as string
      DWIN_Draw_Label(MBASE(3), F("Proceed"));
      // Menu Line with Home Icon
      Draw_Menu_Line(3, ICON_Homing);

      // Help Info
      // Info Icon
      DWIN_ICON_Show(ICON, 56, 115, 175);
      const char *str = "Select Your";
      const char *str2 = "Desired Temperature";
      const char *str3 = "& Extrusion Lenght";
      // Draw Help Strings
      DWIN_Draw_String(true, true, font8x16, Color_Blue, Color_Bg_Black, (DWIN_WIDTH - strlen(str) * MENU_CHR_W) / 2, 195, F(str));   // Centered Received String
      DWIN_Draw_String(true, true, font8x16, Color_Blue, Color_Bg_Black, (DWIN_WIDTH - strlen(str2) * MENU_CHR_W) / 2, 215, F(str2)); // Centered Received String
      DWIN_Draw_String(true, true, font8x16, Color_Blue, Color_Bg_Black, (DWIN_WIDTH - strlen(str3) * MENU_CHR_W) / 2, 235, F(str3)); // Centered Received String
    }

    void HMI_CExtrude_Menu()
    {
      ENCODER_DiffState encoder_diffState = get_encoder_state();
      if (encoder_diffState == ENCODER_DIFF_NO)
        return;

      // Avoid flicker by updating only the previous menu
      if (encoder_diffState == ENCODER_DIFF_CW)
      {
        if (select_cextr.inc(1 + 3))
          Move_Highlight(1, select_cextr.now);
      }
      else if (encoder_diffState == ENCODER_DIFF_CCW)
      {
        if (select_cextr.dec())
          Move_Highlight(-1, select_cextr.now);
      }
      else if (encoder_diffState == ENCODER_DIFF_ENTER)
      {
        switch (select_cextr.now)
        {
        case 0: // Back
          checkkey = Prepare;
          select_prepare.now = PREPARE_CASE_CUSTOM_EXTRUDE;
          Draw_Prepare_Menu();
          break;
        case 1: // Nozzle Temp
          checkkey = custom_extrude_temp;
          HMI_ValueStruct.E_Temp = thermalManager.degTargetHotend(0);
          LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(1) + 3, HMI_ValueStruct.E_Temp);
          EncoderRate.enabled = true;
          break;
        case 2: // Extrusion Length
          checkkey = custom_extrude_length;
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(2) + 3, HMI_ValueStruct.Extrusion_Length);
          EncoderRate.enabled = true;
          break;
        case 3: // Confirm

          if (thermalManager.degTargetHotend(0) < 195)
          {
            DWIN_Draw_Rectangle(1, All_Black, 0, 174, 240, 237);
            // Help Info
            // Info Icon
            DWIN_ICON_Show(ICON, 56, 115, 175);
            const char *str = "Warning!";
            const char *str2 = "Desired Temperature";
            const char *str3 = "Too Low! Must be > 195°";
            // Draw Help Strings
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str) * MENU_CHR_W) / 2, 195, F(str));   // Centered Received String
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str2) * MENU_CHR_W) / 2, 215, F(str2)); // Centered Received String
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str3) * MENU_CHR_W) / 2, 235, F(str3)); // Centered Received String
          }
          else if (HMI_ValueStruct.Extrusion_Length < 10)
          {
            DWIN_Draw_Rectangle(1, All_Black, 0, 174, 240, 237);
            // Help Info
            // Info Icon
            DWIN_ICON_Show(ICON, 56, 115, 175);
            const char *str = "Warning!";
            const char *str2 = "Desired Length";
            const char *str3 = "Too short! Must be > 10mm";
            // Draw Help Strings
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str) * MENU_CHR_W) / 2, 195, F(str));   // Centered Received String
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str2) * MENU_CHR_W) / 2, 215, F(str2)); // Centered Received String
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str3) * MENU_CHR_W) / 2, 235, F(str3)); // Centered Received String
          }
          else
          {
            Custom_Extrude_Process(HMI_ValueStruct.E_Temp, HMI_ValueStruct.Extrusion_Length);
          }
          break;
        }
      }
      DWIN_UpdateLCD();
    }

    void HMI_CustomExtrudeTemp()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO)
        return;

      if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.E_Temp))
      {
        EncoderRate.enabled = false;
        LIMIT(HMI_ValueStruct.E_Temp, 190, thermalManager.hotend_max_target(0));
        checkkey = CExtrude_Menu;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(1) + 3, HMI_ValueStruct.E_Temp);
        thermalManager.setTargetHotend(HMI_ValueStruct.E_Temp, 0);

        return;
      }

      LIMIT(HMI_ValueStruct.E_Temp, 190, thermalManager.hotend_max_target(0));
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(1) + 3, HMI_ValueStruct.E_Temp);
    }

    void HMI_CustomExtrudeLength()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO)
        return;

      if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Extrusion_Length))
      {
        EncoderRate.enabled = false;
        LIMIT(HMI_ValueStruct.Extrusion_Length, 10, 500);
        checkkey = CExtrude_Menu;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(2) + 3, HMI_ValueStruct.Extrusion_Length);
        return;
      }

      LIMIT(HMI_ValueStruct.Extrusion_Length, 10, 500);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(2) + 3, HMI_ValueStruct.Extrusion_Length);
    }
#endif    

/* Prepare */
void HMI_Prepare()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_prepare.inc(1 + PREPARE_CASE_TOTAL))
    {
      if (select_prepare.now > MROWS && select_prepare.now > index_prepare)
      {
        index_prepare = select_prepare.now;
        // Scroll up and draw a blank bottom line
        Scroll_Menu(DWIN_SCROLL_UP);
#if ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_Draw_Rectangle(1, All_Black, 50, 206, DWIN_WIDTH, 236);
#endif
        // Show new icons
        Draw_Menu_Icon(MROWS, ICON_Axis + select_prepare.now - 1);
        // Draw "More" icon for sub-menus Show new more symbol to new line
        if (index_prepare < 7)
          Draw_More_Icon(MROWS - index_prepare + 1);
        if (index_prepare == PREPARE_CASE_OUTSTORK)
        {
          Item_Prepare_outstork(MROWS);
          // Draw_More_Icon(MROWS -index_prepare + 1);
        }
#if HAS_HOTEND
        if (index_prepare == PREPARE_CASE_PLA)
          Item_Prepare_PLA(MROWS);
        if (index_prepare == PREPARE_CASE_TPU)
          Item_Prepare_TPU(MROWS);
#if ENABLED(EXTRA_PREHEAT_LABELS)          
        if (index_prepare == PREPARE_CASE_PETG)
          Item_Prepare_PETG(MROWS);
        if (index_prepare == PREPARE_CASE_ABS)
          Item_Prepare_ABS(MROWS);
#endif          
#endif
#if HAS_PREHEAT
        if (index_prepare == PREPARE_CASE_COOL)
          Item_Prepare_Cool(MROWS);
#endif
        if (index_prepare == PREPARE_CASE_LANG)
          Item_Prepare_Lang(MROWS);

        if (index_prepare == PREPARE_CASE_DISPLAY)
          Item_Prepare_Display(MROWS);

#if ENABLED(DWIN_CUSTOM_EXTRUDE)
        if (index_prepare == PREPARE_CASE_CUSTOM_EXTRUDE)
          Item_Prepare_CExtrude(MROWS);
#endif

#if ENABLED(DWIN_ZHOME_MENU)
        if (index_prepare == PREPARE_CASE_ZHEIGHT)
          Item_Prepare_Homeheight(MROWS);
#endif
      }
      else
      {
        Move_Highlight(1, select_prepare.now + MROWS - index_prepare);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_prepare.dec())
    {
      if (select_prepare.now < index_prepare - MROWS)
      {
        index_prepare--;
        Scroll_Menu(DWIN_SCROLL_DOWN);
        DWIN_Draw_Rectangle(1, Color_Bg_Black, 180, MBASE(0) - 8, 238, MBASE(0 + 1) - 12); //
        if (index_prepare == MROWS)
          Draw_Back_First();
        // else
        // Draw_Menu_Line(0, ICON_Axis + select_prepare.now -1);

        // if (index_prepare < 6) Draw_More_Icon(MROWS -index_prepare + 1);
        else if (index_prepare == 6)
          Item_Prepare_Move(0);
        else if (index_prepare == 7)
          Item_Prepare_Disable(0);
        else if (index_prepare == 8)
          Item_Prepare_Home(0);
        else if (index_prepare == 9)
          Item_Prepare_Offset(0);
        else if (index_prepare == 10)
          Item_Prepare_instork(0);
        else if (index_prepare == 11)
          Item_Prepare_outstork(0);
        else if (index_prepare == 12)
          Item_Prepare_PLA(0);
        else if (index_prepare == 13)
          Item_Prepare_TPU(0);
#if ENABLED(EXTRA_PREHEAT_LABELS)          
        else if (index_prepare == 14)
          Item_Prepare_PETG(0);
        else if (index_prepare == 15)
          Item_Prepare_ABS(0);
#endif          
      }
      else
      {
        Move_Highlight(-1, select_prepare.now + MROWS - index_prepare);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_prepare.now)
    {
    case 0: // Back
      select_page.set(1);
      Goto_MainMenu();
      break;
    case PREPARE_CASE_MOVE: // Axis move
      if (!HMI_flag.power_back_to_zero_flag)
      {
        // HMI_flag.power_back_to_zero_flag = true;  //Rock_20230914
        HMI_flag.leveling_edit_home_flag = false;
        checkkey = Last_Prepare;
        index_prepare = MROWS;
        select_prepare.now = PREPARE_CASE_MOVE;
        queue.inject_P(G28_STR);
        Popup_Window_Home();
        break;
      }
      checkkey = AxisMove;
      select_axis.reset();
      Draw_Move_Menu();
      gcode.process_subcommands_now(F("G92 E0"));
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(1), motion.position.x * MINUNITMULT);
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(2), motion.position.y * MINUNITMULT);
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(3), motion.position.z * MINUNITMULT);
#if HAS_HOTEND
      HMI_ValueStruct.Move_E_scaled = motion.position.e * MINUNITMULT;
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(4), HMI_ValueStruct.Move_E_scaled);
#endif

      break;
    case PREPARE_CASE_DISA: // Disable steppers
      queue.inject_P(PSTR("M84"));
      // rock_20211224 Solve the problem of artificially dropping the Z axis and causing the platform to crash.
      gcode.process_subcommands_now(F("G92.9 Z0"));
      break;
    case PREPARE_CASE_HOME: // Homing
      // HMI_flag.power_back_to_zero_flag = true; //rock_20230914
      checkkey = Last_Prepare;
      index_prepare = MROWS;
      select_prepare.now = PREPARE_CASE_HOME;
      queue.inject_P(G28_STR); // G28 will set home_flag
      Popup_Window_Home();
      break;
    case PREPARE_CASE_INSTORK: // Pressure height
      checkkey = Last_Prepare;
      // checkkey = AUTO_OUT_FEEDSTOCK;
      Popup_Window_Home();
      gcode.process_subcommands_now(F("G28"));
      checkkey = Last_Prepare;
      // checkkey = AUTO_IN_FEEDSTOCK;
      index_prepare = select_prepare.now;
      // select_prepare.now = PREPARE_CASE_INSTORK;
      Auto_in_out_feedstock(true); // Feed
      break;
    case PREPARE_CASE_OUTSTORK:
      checkkey = Last_Prepare; // Prevent interface switching during the zero return process.
      // checkkey = AUTO_IN_FEEDSTOCK;
      Popup_Window_Home();
      gcode.process_subcommands_now(F("G28"));
      checkkey = Last_Prepare; // Prevent interface switching during the zero return process.
      // checkkey = AUTO_OUT_FEEDSTOCK;
      //  index_prepare = MROWS;
      // select_prepare.now = PREPARE_CASE_OUTSTORK;
      index_prepare = select_prepare.now;
      Auto_in_out_feedstock(false); // Return material
      break;
#if HAS_ZOFFSET_ITEM
    case PREPARE_CASE_ZOFF: // With offset
#if ANY(HAS_BED_PROBE, BABYSTEPPING)
      checkkey = Homeoffset;
      HMI_ValueStruct.show_mode = -4;
      HMI_ValueStruct.offset_value = BABY_Z_VAR * 100;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 2, 2, VALUERANGE_X - 14, MBASE(PREPARE_CASE_ZOFF + MROWS - index_prepare), HMI_ValueStruct.offset_value);
      EncoderRate.enabled = true;
#elif HAS_WORKSPACE_OFFSET
                            // Apply workspace offset, making the current position 0,0,0
      queue.inject_P(PSTR("G92 X0 Y0 Z0"));
      HMI_AudioFeedback();
#endif
      break;
#endif
#if HAS_PREHEAT
    case PREPARE_CASE_PLA: // PLA preheat
      TERN_(HAS_HEATED_BED, thermalManager.setTargetBed(ui.material_preset[0].bed_temp));
      TERN_(HAS_FAN, thermalManager.set_fan_speed(0, ui.material_preset[0].fan_speed));
#if ENABLED(USE_SWITCH_POWER_200W)
      while (ABS(thermalManager.degTargetBed() - thermalManager.degBed()) > TEMP_WINDOW)
      {
        idle();
      }
#endif
      TERN_(HAS_HOTEND, thermalManager.setTargetHotend(ui.material_preset[0].hotend_temp, 0));
      TERN_(PREHEAT_ALERT, Start_Preheat_Alert());
      break;
    case PREPARE_CASE_TPU: // TPU preheat
      TERN_(HAS_HEATED_BED, thermalManager.setTargetBed(ui.material_preset[1].bed_temp));
      TERN_(HAS_FAN, thermalManager.set_fan_speed(0, ui.material_preset[1].fan_speed));
#if ENABLED(USE_SWITCH_POWER_200W)
      while (ABS(thermalManager.degTargetBed() - thermalManager.degBed()) > TEMP_WINDOW)
      {
        idle();
      }
#endif
      TERN_(HAS_HOTEND, thermalManager.setTargetHotend(ui.material_preset[1].hotend_temp, 0));
      TERN_(PREHEAT_ALERT, Start_Preheat_Alert());
      break;
#if ENABLED(EXTRA_PREHEAT_LABELS)
    case PREPARE_CASE_PETG: // PETG preheat
      TERN_(HAS_HEATED_BED, thermalManager.setTargetBed(ui.material_preset[2].bed_temp));
      TERN_(HAS_FAN, thermalManager.set_fan_speed(0, ui.material_preset[2].fan_speed));
#if ENABLED(USE_SWITCH_POWER_200W)
      while (ABS(thermalManager.degTargetBed() - thermalManager.degBed()) > TEMP_WINDOW)
      {
        idle();
      }
#endif
      TERN_(HAS_HOTEND, thermalManager.setTargetHotend(ui.material_preset[2].hotend_temp, 0));
      TERN_(PREHEAT_ALERT, Start_Preheat_Alert());
      break;

    case PREPARE_CASE_ABS: // ABS preheat
      TERN_(HAS_HEATED_BED, thermalManager.setTargetBed(ui.material_preset[3].bed_temp));
      TERN_(HAS_FAN, thermalManager.set_fan_speed(0, ui.material_preset[3].fan_speed));
#if ENABLED(USE_SWITCH_POWER_200W)
      while (ABS(thermalManager.degTargetBed() - thermalManager.degBed()) > TEMP_WINDOW)
      {
        idle();
      }
#endif
      TERN_(HAS_HOTEND, thermalManager.setTargetHotend(ui.material_preset[3].hotend_temp, 0));
      TERN_(PREHEAT_ALERT, Start_Preheat_Alert());
      break;
#endif
    case PREPARE_CASE_COOL: // Cool
      TERN_(PREHEAT_ALERT, Cancel_Preheat_Alert());
      TERN_(HAS_FAN, thermalManager.zero_fan_speeds());
#if HAS_HOTEND || HAS_HEATED_BED
      thermalManager.disable_all_heaters();
#endif
      break;
#endif
    case PREPARE_CASE_LANG: // Toggle Language
      // HMI_ToggleLanguage();
      // Draw_Prepare_Menu();
      // break;
      select_language.reset();
      index_language = MROWS + 2;
      HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
      Draw_Select_language();
      checkkey = Selectlanguage;
      break;

#if ENABLED(DWIN_LCD_BEEP)
    case PREPARE_CASE_DISPLAY: // Toggle LCD sound
      // toggle_LCDBeep = !toggle_LCDBeep;
      select_display.reset();
      Draw_Display_Menu();
      checkkey = Display_Menu;
      break;
#endif

#if ENABLED(DWIN_CUSTOM_EXTRUDE)
    case PREPARE_CASE_CUSTOM_EXTRUDE: // Pressure height
      // checkkey = Last_Prepare;
      Popup_Window_Home();
      gcode.process_subcommands_now(F("G28")); // home
      delay(200);
      gcode.process_subcommands_now(F("G1 X-15 Z40 F3500")); // raise Z
      checkkey = CExtrude_Menu;
      select_cextr.reset();
      Draw_CExtrude_Menu();
      break;
#endif

#if ENABLED(DWIN_ZHOME_MENU)     
    case PREPARE_CASE_ZHEIGHT: // Z height
      checkkey = ZHeight;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(PREPARE_CASE_ZHEIGHT + MROWS - index_prepare), CZ_AFTER_HOMING);
      EncoderRate.enabled = true;
      break;
#endif

    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}
#if ENABLED(EXTRA_PREHEAT_LABELS)
static void Item_Temp_PETG(const uint16_t line)
{
  if (HMI_flag.language < Language_Max)
  {
    DWIN_Draw_Label(MBASE(line) + 2, F("Preheat PETG Settings"));
    DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(line) - 3);
  }
  Draw_Menu_Line(line, ICON_SetBedTemp);
}

static void Item_Temp_ABS(const uint16_t line)
{
  if (HMI_flag.language < Language_Max)
  {
    DWIN_Draw_Label(MBASE(line) + 2, F("Preheat ABS Settings"));
    DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(line) - 3);
  }
  Draw_Menu_Line(line, ICON_SetBedTemp);
}
#endif

void Draw_Temperature_Menu()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true); // Rock 20230529
#if TEMP_CASE_TOTAL >= 6
  const int16_t scroll = MROWS - index_temp; // Scrolled-up lines
#define CSCROL(L) (scroll + (L))
#else
#define CSCROL(L) (L)
#endif
#define CLINE(L) MBASE(CSCROL(L))
#define CVISI(L) WITHIN(CSCROL(L), 0, MROWS)

  if (CVISI(0))
    Draw_Back_First(select_temp.now == 0);
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Temp_Title, TITLE_X, TITLE_Y);
#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, 42, CLINE(TEMP_CASE_TEMP) + JPN_OFFSET);
#endif
#if HAS_HEATED_BED
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bedend, 42, CLINE(TEMP_CASE_BED) + JPN_OFFSET);
#endif
#if HAS_FAN
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Fan, 42, CLINE(TEMP_CASE_FAN) + JPN_OFFSET);
#endif
#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLASetup, 42, CLINE(TEMP_CASE_PLA) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABSSetup, 42, CLINE(TEMP_CASE_TPU) + JPN_OFFSET);
#endif
  }
  else
  {
    ;
  }

#if ENABLED(EXTRA_PREHEAT_LABELS)
  if (CVISI(TEMP_CASE_PETG))
    Item_Temp_PETG(CSCROL(TEMP_CASE_PETG));
  if (CVISI(TEMP_CASE_ABS))
    Item_Temp_ABS(CSCROL(TEMP_CASE_ABS));
#endif

  if (CVISI(TEMP_CASE_HM_PID))
    Item_Temp_HMPID(CLINE(TEMP_CASE_HM_PID));
  if (CVISI(TEMP_CASE_Auto_PID))
    Item_Temp_AutoPID(CLINE(TEMP_CASE_Auto_PID));

  // if (select_temp.now) Draw_Menu_Cursor(select_temp.now);
  if (select_temp.now && CVISI(select_temp.now))
    Draw_Menu_Cursor(CSCROL(select_temp.now));
// Draw icons and lines
#define _TEMP_SET_ICON(N, I, M, Q)            \
  do                                          \
  {                                           \
    if (CVISI(N))                             \
    {                                         \
      Draw_Menu_Line(CSCROL(N), I);           \
      if (M)                                  \
      {                                       \
        Draw_More_Icon(CSCROL(N));            \
      }                                       \
      if (Q)                                  \
      {                                       \
        Show_Temp_Default_Data(CSCROL(N), N); \
      }                                       \
    }                                         \
  } while (0)

  _TEMP_SET_ICON(TEMP_CASE_TEMP, ICON_SetEndTemp, false, true);
  _TEMP_SET_ICON(TEMP_CASE_BED, ICON_SetBedTemp, false, true);
  _TEMP_SET_ICON(TEMP_CASE_FAN, ICON_FanSpeed, false, true);
  _TEMP_SET_ICON(TEMP_CASE_PLA, ICON_SetPLAPreheat, true, false);
  _TEMP_SET_ICON(TEMP_CASE_TPU, ICON_SetABSPreheat, true, false);
#if ENABLED(EXTRA_PREHEAT_LABELS) 
  _TEMP_SET_ICON(TEMP_CASE_PETG, ICON_SetBedTemp, true, false);
  _TEMP_SET_ICON(TEMP_CASE_ABS, ICON_SetBedTemp, true, false);
#endif  
  _TEMP_SET_ICON(TEMP_CASE_HM_PID, ICON_HM_PID, true, false);
  _TEMP_SET_ICON(TEMP_CASE_Auto_PID, ICON_Auto_PID, true, false);
}

/* Control */
void HMI_Control()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_control.inc(1 + CONTROL_CASE_TOTAL))
    {
      if (select_control.now > MROWS && select_control.now > index_control)
      {
        index_control = select_control.now;
        // Scroll up and draw a blank bottom line
        Scroll_Menu(DWIN_SCROLL_UP);

        switch (index_control)
        { // Last menu items
        case CONTROL_CASE_RESET:
          Item_Control_Reset(MBASE(MROWS));
          Draw_Menu_Icon(MROWS, ICON_ResumeEEPROM);
          break;
        case CONTROL_CASE_INFO: // Info >
          Item_Control_Info(MBASE(MROWS));
          Draw_Menu_Icon(MROWS, ICON_Info);
          DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(MROWS) - 3);
          break;
        case CONTROL_CASE_STATS: // Printer Statistics >
          Item_Control_Stats(MROWS);
          break;
#if ENABLED(DWIN_PLR_MENU)
        case CONTROL_CASE_PLR:
          Item_Control_PLR(MROWS);
          break;
#endif

        default:
          break;
        }
      }
      else
      {
        Move_Highlight(1, select_control.now + MROWS - index_control);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_control.dec())
    {
      if (select_control.now < index_control - MROWS)
      {
        index_control--;
        Scroll_Menu(DWIN_SCROLL_DOWN);
        if (index_control == MROWS)
        {
          Draw_Back_First();
        }
        else if (index_control == 6)
        {
          if (HMI_flag.language < Language_Max)
          {
            Draw_Menu_Icon(0, ICON_Temperature);
            Draw_More_Icon(0);
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Temp, 42, MBASE(0) + JPN_OFFSET);
          }
        }
        else if (index_control == 7)
        {
          if (HMI_flag.language < Language_Max)
          {
            Draw_Menu_Icon(0, ICON_Motion);
            Draw_More_Icon(0);
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Motion, 42, MBASE(0) + JPN_OFFSET);
          }
        }
        else if (index_control == 8)
        {
          if (HMI_flag.language < Language_Max)
          {
            Draw_Menu_Icon(0, ICON_WriteEEPROM);
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Store, 42, MBASE(0) + JPN_OFFSET);
          }
        }

        // switch (index_control)
        // { // First menu items
        // case MROWS:
        //   Draw_Back_First();
        //   break;
        // case MROWS + 1: // Temperature >
        //   if (HMI_flag.language < Language_Max)
        //   {
        //     Draw_Menu_Icon(0, ICON_Temperature);
        //     Draw_More_Icon(0);
        //     // DWIN_Frame_AreaCopy(1, 57, 104, 84, 116, 60, 53); //Display the temperature to the upper left corner
        //     // DWIN_ICON_Show(HMI_flag.language ,LANGUAGE_Temp_Title, TITLE_X, TITLE_Y);
        //     DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Temp, 42, MBASE(0) + JPN_OFFSET);
        //     // DWIN_Draw_Line(Line_Color, 16, 49 + 33, BLUELINE_X, 49 + 34);
        //   }
        //   break;
        // case MROWS + 2: // Move >
        //   Draw_Menu_Line(0, ICON_Motion, GET_TEXT(MSG_MOTION), true);
        //   // DWIN_Frame_AreaCopy(1,  87, 104, 114, 116, 60, 155);   //Motion >
        // default:
        //   break;
        // }
      }
      else
      {
        Move_Highlight(-1, select_control.now + MROWS - index_control);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_control.now)
    {
#if ENABLED(DWIN_PLR_MENU)
    case CONTROL_CASE_PLR:
      Goto_PLRSettings();
      break;
#endif
    case 0: // Back
      select_page.set(2);
      Goto_MainMenu();
      break;
    case CONTROL_CASE_TEMP: // Temperature
      checkkey = TemperatureID;
      HMI_ValueStruct.show_mode = -1;
      select_temp.reset();
      Draw_Temperature_Menu();
      break;
    case CONTROL_CASE_MOVE: // Motion
      checkkey = MotionMenu;
      select_motion.reset();
      Draw_Motion_Menu();
      break;
#if ENABLED(EEPROM_SETTINGS)
    case CONTROL_CASE_SAVE:
    {
      // Write EEPROM
      const bool success = settings.save();
      HMI_AudioFeedback(success);
    }
    break;
    case CONTROL_CASE_LOAD:
    {
      // Read EEPROM
      const bool success = settings.load();
      HMI_AudioFeedback(success);
    }
    break;
// #if HAS_LEVELING
//     case CONTROL_CASE_SHOW_DATA:
//       HMI_flag.G29_finish_flag = true;
//       HMI_flag.Edit_Only_flag = true;
//       Popup_Window_Leveling();
//       checkkey = Leveling;
//       Refresh_Leveling_Value(); // Flush leveling values ​​and colors to the screen

//       break;
// #endif
    case CONTROL_CASE_RESET:
      // Reset EEPROM
      checkkey = Print_window;
      select_print.now = 20;
      HMI_flag.select_flag = true;
      Popup_window_PauseOrStop();
      break;
#endif
    /*
    // rock_20210727
    // Advanced Settings
    case CONTROL_CASE_ADVSET:
      checkkey = AdvSet;
      select_advset.reset();
      Draw_AdvSet_Menu();
      break;
    */
    case CONTROL_CASE_INFO: // Info
      checkkey = Info;
      Draw_Info_Menu();
      break;

    case CONTROL_CASE_STATS: // Printer Statistics
      checkkey = Pstats;
      Draw_PStats_Menu();
      break;
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

#if HAS_ONESTEP_LEVELING
// Change leveling value
void HMI_Levling_Change()
{
  uint16_t rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y, value_LU_x, value_LU_y;
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if ((encoder_diffState == ENCODER_DIFF_NO))
    return;
  else
  {
    xy_int8_t mesh_Count = Converted_Grid_Point(select_level.now); // Convert grid points
                                                                   // Calculate rectangular area
    rec_LU_x = Rect_LU_X_POS + mesh_Count.x * X_Axis_Interval;
    // Rec lu y=rect lu y pos+mesh count >y*y axis interval;
    rec_LU_y = Rect_LU_Y_POS - mesh_Count.y * Y_Axis_Interval;
    rec_RD_x = Rect_RD_X_POS + mesh_Count.x * X_Axis_Interval;
    // Rec rd y=rect rd y pos+mesh count.y*y axis interval;
    rec_RD_y = Rect_RD_Y_POS - mesh_Count.y * Y_Axis_Interval; // Bottom right Y
    // The position of the compensation value
    value_LU_x = rec_LU_x + (rec_RD_x - rec_LU_x) / 2 - CELL_TEXT_WIDTH / 2;
    // Value read y=rec read y+4;
    value_LU_y = rec_LU_y + (rec_RD_y - rec_LU_y) / 2 - CELL_TEXT_HEIGHT / 2 + 1;

    if (Apply_Encoder(encoder_diffState, HMI_ValueStruct.Temp_Leveling_Value)) // Clicked the confirm button
    {
      checkkey = Leveling;
      Draw_Leveling_Highlight(true); // Default select box to edit
      // Refresh_Leveling_Value(); //Refresh the leveling value and color to the screen
      bedlevel.z_values[mesh_Count.x][mesh_Count.y] = HMI_ValueStruct.Temp_Leveling_Value / 100;
      // refresh_bed_level();
      // xy_int8_t mesh_Count=Converted_Grid_Point(select_level.now); //Convert grid points
      // SERIAL_ECHOLNPGM("temp_zoffset_single:", temp_zoffset_single, );
      //  babystep.add_mm(Z_AXIS, -temp_zoffset_single); //Withdraw the moved baby_steper
      // DO_BLOCKING_MOVE_TO_Z(3-temp_zoffset_single, 5);//Rise to a height of 5mm each time before moving
      // HMI_ValueStruct.Temp_Leveling_Value=(HMI_ValueStruct.Temp_Leveling_Value/100-temp_zoffset_single)*100;
      // Draw_Dots_On_Screen(&mesh_Count,1,Select_Block_Color);
      HMI_ValueStruct.Temp_Leveling_Value = bedlevel.z_values[mesh_Count.x][mesh_Count.y] * 100;
      // SERIAL_ECHOLNPGM("HMI_ValueStruct.Temp_Leveling_Value22:", bedlevel.z_values[mesh_Count.x][mesh_Count.y]);
      DWIN_Draw_Z_Offset_Float(font6x12, Color_White, Select_Color, 1, 2, value_LU_x, value_LU_y, HMI_ValueStruct.Temp_Leveling_Value); // Upper left corner coordinates
      Draw_Dots_On_Screen(&mesh_Count, 0, 0);                                                                                           // Set the currently selected block to unselected
      DO_BLOCKING_MOVE_TO_Z(5, 5);                                                                                                      // Raise to a height of 5mm each time before moving
    }
    else
    {
      LIMIT(HMI_ValueStruct.Temp_Leveling_Value, (PROBE_OFFSET_ZMIN) * 100, (PROBE_OFFSET_ZMAX) * 100);
      last_zoffset_edit = dwin_zoffset_edit;
      dwin_zoffset_edit = HMI_ValueStruct.Temp_Leveling_Value / 100.0f;
      temp_zoffset_single += (dwin_zoffset_edit - last_zoffset_edit);
      // babystep.add_mm(Z_AXIS, dwin_zoffset_edit -last_zoffset_edit);
      DO_BLOCKING_MOVE_TO_Z(dwin_zoffset_edit, 5);
      DWIN_Draw_Z_Offset_Float(font6x12, Color_White, Select_Color, 1, 2, value_LU_x, value_LU_y, HMI_ValueStruct.Temp_Leveling_Value); // Upper left corner coordinates
      // Draw_Dots_On_Screen(&mesh_Count,2,Select_Color); //Set the font background color without changing the selected block color
    }
  }
}
// Edit Leveling Data Page
void HMI_Leveling_Edit()
{
  uint16_t rec_LU_x, rec_LU_y, rec_RD_x, rec_RD_y, value_LU_x, value_LU_y;
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if ((encoder_diffState == ENCODER_DIFF_NO))
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_level.inc(GRID_MAX_POINTS_X * GRID_MAX_POINTS_Y))
    {
      Level_Scroll_Menu(DWIN_SCROLL_UP, select_level.now);
    }
    // Select Add Logic
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    // Check reduce logic
    if (select_level.dec())
    {
      Level_Scroll_Menu(DWIN_SCROLL_DOWN, select_level.now);
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    xy_int8_t mesh_Count = Converted_Grid_Point(select_level.now); // Convert grid points
                                                                   // Calculate rectangular area
    rec_LU_x = Rect_LU_X_POS + mesh_Count.x * X_Axis_Interval;
    // Rec lu y=rect lu y pos+mesh count >y*y axis interval;
    rec_LU_y = Rect_LU_Y_POS - mesh_Count.y * Y_Axis_Interval;
    rec_RD_x = Rect_RD_X_POS + mesh_Count.x * X_Axis_Interval;
    // Rec rd y=rect rd y pos+mesh count.y*y axis interval;
    rec_RD_y = Rect_RD_Y_POS - mesh_Count.y * Y_Axis_Interval; // Bottom right Y
    // The position of the compensation value
    value_LU_x = rec_LU_x + (rec_RD_x - rec_LU_x) / 2 - CELL_TEXT_WIDTH / 2;
    // Value read y=rec read y+4;
    value_LU_y = rec_LU_y + (rec_RD_y - rec_LU_y) / 2 - CELL_TEXT_HEIGHT / 2 + 1;
    // Temporary code needs to continue to be optimized
    //  xy_int8_t mesh_Count=Converted_Grid_Point(select_level.now); //Convert grid points
    Draw_Dots_On_Screen(&mesh_Count, 2, Select_Color); // Set the font background color without changing the selected block color
    checkkey = Change_Level_Value;
    temp_zoffset_single = 0; // Leveling value before adjustment of current point
    dwin_zoffset_edit = bedlevel.z_values[mesh_Count.x][mesh_Count.y];
    HMI_ValueStruct.Temp_Leveling_Value = bedlevel.z_values[mesh_Count.x][mesh_Count.y] * 100;
    // SERIAL_ECHOLNPGM("HMI_ValueStruct.Temp_Leveling_Value11:", bedlevel.z_values[mesh_Count.x][mesh_Count.y]);
    DWIN_Draw_Z_Offset_Float(font6x12, Color_White, Select_Color, 1, 2, value_LU_x, value_LU_y, HMI_ValueStruct.Temp_Leveling_Value); // Upper left corner coordinates
    // Draw_Dots_On_Screen(&mesh_Count,1,Select_Block_Color);
    DO_BLOCKING_MOVE_TO_XY(mesh_Count.x * G29_X_INTERVAL + G29_X_MIN, mesh_Count.y * G29_Y_INTERVAL + G29_Y_MIN, 100);
    DO_BLOCKING_MOVE_TO_Z(bedlevel.z_values[mesh_Count.x][mesh_Count.y], 5);
  }
}

/* Leveling */
void HMI_Leveling()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if ((encoder_diffState == ENCODER_DIFF_NO) || !HMI_flag.G29_finish_flag)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
    Draw_Leveling_Highlight(false);
  else if (encoder_diffState == ENCODER_DIFF_CCW)
    Draw_Leveling_Highlight(true);
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (HMI_flag.select_flag) // Click to edit
    {
      if (!HMI_flag.power_back_to_zero_flag)
      {
        HMI_flag.leveling_edit_home_flag = true; // Leveling and editing are returning to zero, and other operations are prohibited.
        HMI_flag.power_back_to_zero_flag = true;
        checkkey = Last_Prepare;
        Popup_Window_Home();
        RUN_AND_WAIT_GCODE_CMD(G28_STR, 1);
      }
      else
      {
        gcode.process_subcommands_now(F("M420 S0"));
        checkkey = Level_Value_Edit;
        // select_level.reset();
        // xy_int8_t mesh_Count = {0, 0};
        xy_int8_t mesh_Count = Converted_Grid_Point(select_level.now);
        Draw_Dots_On_Screen(&mesh_Count, 1, Select_Block_Color);
        EncoderRate.enabled = true;
        DO_BLOCKING_MOVE_TO_Z(5, 5); // Raise to a height of 5mm each time before moving
      }
    }
    else // Click OK
    {
      gcode.process_subcommands_now(F("M420 S1"));
      // LevelingBilinear bd;
      bedlevel.refresh_bed_level();
      settings.save(); // Save the edited leveling data to eeprom
      delay(100);
      HMI_flag.G29_finish_flag = false; // Even after exiting the editing page and entering the leveling page, turning the knob is not allowed.
      if (HMI_flag.Edit_Only_flag)
      {
        HMI_flag.Edit_Only_flag = false;
        checkkey = Level;
        select_cextr.reset();
        select_cextr.set(0);
        Draw_Level_Menu();
      }
      else
      {
        Goto_MainMenu(); // Return to the main interface
      }
      select_level.reset();
      // HMI_flag.Refresh_bottom_flag=false;//The flag does not refresh the bottom parameters
      // Draw_Mid_Status_Area(true); //rock_20230529 //Update all parameters once
    }
  }
}

#endif

/* Axis Move */
void HMI_AxisMove()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

#if ENABLED(PREVENT_COLD_EXTRUSION)
  // popup window resume
  if (HMI_flag.ETempTooLow_flag)
  {
    if (encoder_diffState == ENCODER_DIFF_ENTER)
    {
      HMI_flag.ETempTooLow_flag = false;
      HMI_ValueStruct.Move_X_scaled = motion.position.x * MINUNITMULT; // Rock 20210827
      HMI_ValueStruct.Move_Y_scaled = motion.position.y * MINUNITMULT; // Rock 20210827
      HMI_ValueStruct.Move_Z_scaled = motion.position.z * MINUNITMULT;
      HMI_ValueStruct.Move_E_scaled = motion.position.e * MINUNITMULT;
      Draw_Move_Menu();
      // DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Move_X_scaled);
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Move_X_scaled);
      // DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Move_Y_scaled);
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Move_Y_scaled);
      // DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, UNITFDIGITS, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(4), HMI_ValueStruct.Move_E_scaled);
      DWIN_UpdateLCD();
      return;
    }
    else
      return; // Solve the problem of the pop-up low-temperature window that can also rotate the interface rock_20230602
  }
#endif

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_axis.inc(1 + 3 + ENABLED(HAS_HOTEND) + 2))
      Move_Highlight(1, select_axis.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_axis.dec())
      Move_Highlight(-1, select_axis.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_axis.now)
    {
    case 0: // Back
      checkkey = Prepare;
      select_prepare.set(1);
      index_prepare = MROWS;
      Draw_Prepare_Menu();
      break;
    case 1: // X axis move
      checkkey = Move_X;
      HMI_ValueStruct.Move_X_scaled = motion.position.x * MINUNITMULT;
      // DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 1, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Move_X_scaled);
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Move_X_scaled);
      EncoderRate.enabled = true;
      break;
    case 2: // Y axis move
      checkkey = Move_Y;
      HMI_ValueStruct.Move_Y_scaled = motion.position.y * MINUNITMULT;
      // DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 1, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Move_Y_scaled);
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Move_Y_scaled);
      EncoderRate.enabled = true;
      break;
    case 3: // Z axis move
      checkkey = Move_Z;
      HMI_ValueStruct.Move_Z_scaled = motion.position.z * MINUNITMULT;
      // DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 1, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Move_Z_scaled);
      EncoderRate.enabled = true;
      break;
#if HAS_HOTEND
    case 4: // Extruder
#ifdef PREVENT_COLD_EXTRUSION
      if (thermalManager.tooColdToExtrude(0))
      {
        HMI_flag.ETempTooLow_flag = true;
        Popup_Window_ETempTooLow();
        DWIN_UpdateLCD();
        return;
      }
#endif
      checkkey = Extruder;
      HMI_ValueStruct.Move_E_scaled = motion.position.e * MINUNITMULT;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, 1, VALUERANGE_X, MBASE(4), HMI_ValueStruct.Move_E_scaled);
      EncoderRate.enabled = true;
      break;
#endif

    case 5:
    { // Probe deploy
      gcode.process_subcommands_now(F("G0 Z40 F7000"));
      gcode.process_subcommands_now(F("G4 P1000"));
      bool r = probe.deploy();
      if (!r)
        {
          Clear_Title_Bar();
          Draw_Title(F("Probe Deployed"));
        }
        else
        {
          Clear_Title_Bar();
          Draw_Title(F("Probe Deploy Failed"));
        }
      break;
    }

    case 6:
    { // Probe Stow
      gcode.process_subcommands_now(F("G0 Z40 F7000"));
      gcode.process_subcommands_now(F("G4 P1000"));
      bool r2 = probe.stow();
      if (!r2)
        {
          Clear_Title_Bar();
          Draw_Title(F("Probe Stowed"));
        }
        else
        {
          Clear_Title_Bar();
          Draw_Title(F("Probe Stow Failed"));
        }
      break;
    }
    }
  }
  DWIN_UpdateLCD();
}

/* Temperature id */
void HMI_Temperature()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_temp.inc(1 + TEMP_CASE_TOTAL))
    {
      #if ENABLED(DWIN_RENDER_THUMBNAIL) // ? Thumb Enabled
        if(hasThumbnail){  // ! Has Thumb
          if (select_temp.now > ThumbMROWS && select_temp.now > index_temp)
          {
            index_temp = select_temp.now;

            // Scroll up and draw a blank bottom line
            Scroll_Menu_Thumb(DWIN_SCROLL_UP);
            switch (index_temp)
            {
            
          #if ENABLED(EXTRA_PREHEAT_LABELS)    
            case TEMP_CASE_PETG:
              Item_Temp_PETG(ThumbMROWS);
              Draw_Menu_Icon(ThumbMROWS, ICON_SetBedTemp);
              DWIN_ICON_Show(ICON, ICON_More, 208, THUMB_MBASE(ThumbMROWS) - 3);
              break;
            case TEMP_CASE_ABS:
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, THUMB_MBASE(ThumbMROWS) - 8, 240, THUMB_MBASE(6) - 12); // Clear the last line
              Item_Temp_ABS(ThumbMROWS);
              Draw_Menu_Icon(ThumbMROWS, ICON_SetBedTemp);
              DWIN_ICON_Show(ICON, ICON_More, 208, THUMB_MBASE(ThumbMROWS) - 3);
              break;
          #endif    
            // Manual pid setting
            case TEMP_CASE_HM_PID:
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, THUMB_MBASE(ThumbMROWS) - 8, 240, THUMB_MBASE(6) - 12); // Clear the last line

              Draw_Menu_Icon(ThumbMROWS, ICON_HM_PID);
              Draw_Menu_Line(ThumbMROWS, ICON_HM_PID);
              if (HMI_flag.language < Language_Max)
              {
    #if ENABLED(DWIN_CREALITY_480_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, 42, THUMB_MBASE(ThumbMROWS) + JPN_OFFSET);
    #elif ENABLED(DWIN_CREALITY_320_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, 42, THUMB_MBASE(ThumbMROWS) + JPN_OFFSET);
    #endif
              }
              break;
            case TEMP_CASE_Auto_PID:                                                            // Automatic pid setting
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, THUMB_MBASE(ThumbMROWS) - 8, 240, THUMB_MBASE(6) - 12); // Clear the last line

              Draw_Menu_Icon(ThumbMROWS, ICON_Auto_PID);
              Draw_Menu_Line(ThumbMROWS, ICON_Auto_PID);
              if (HMI_flag.language < Language_Max)
              {
    #if ENABLED(DWIN_CREALITY_480_LCD)
    #elif ENABLED(DWIN_CREALITY_320_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_PID, 42, THUMB_MBASE(ThumbMROWS) + JPN_OFFSET);
    #endif
              }
              // queue.inject_P(G28_STR); //G28 will set home_flag
              // // Popup_Window_Home();
              break;
            default:
              break;
            }
            Draw_More_Icon(ThumbMROWS);
          }
          else
          {
            Move_Highlight(1, select_temp.now + ThumbMROWS - index_temp);
          }

        }else{ // ! Not Thumb 
          if (select_temp.now > MROWS && select_temp.now > index_temp)
          {
            index_temp = select_temp.now;

            // Scroll up and draw a blank bottom line
            Scroll_Menu(DWIN_SCROLL_UP);
            switch (index_temp)
            {
            
          #if ENABLED(EXTRA_PREHEAT_LABELS)    
            case TEMP_CASE_PETG:
              Item_Temp_PETG(MROWS);
              Draw_Menu_Icon(MROWS, ICON_SetBedTemp);
              DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(MROWS) - 3);
              break;
            case TEMP_CASE_ABS:
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, MBASE(MROWS) - 8, 240, MBASE(6) - 12); // Clear the last line
              Item_Temp_ABS(MROWS);
              Draw_Menu_Icon(MROWS, ICON_SetBedTemp);
              DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(MROWS) - 3);
              break;
          #endif    
            // Manual pid setting
            case TEMP_CASE_HM_PID:
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, MBASE(MROWS) - 8, 240, MBASE(6) - 12); // Clear the last line

              Draw_Menu_Icon(MROWS, ICON_HM_PID);
              Draw_Menu_Line(MROWS, ICON_HM_PID);
              if (HMI_flag.language < Language_Max)
              {
    #if ENABLED(DWIN_CREALITY_480_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, 42, MBASE(MROWS) + JPN_OFFSET);
    #elif ENABLED(DWIN_CREALITY_320_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, 42, MBASE(MROWS) + JPN_OFFSET);
    #endif
              }
              break;
            case TEMP_CASE_Auto_PID:                                                            // Automatic pid setting
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, MBASE(MROWS) - 8, 240, MBASE(6) - 12); // Clear the last line

              Draw_Menu_Icon(MROWS, ICON_Auto_PID);
              Draw_Menu_Line(MROWS, ICON_Auto_PID);
              if (HMI_flag.language < Language_Max)
              {
    #if ENABLED(DWIN_CREALITY_480_LCD)
    #elif ENABLED(DWIN_CREALITY_320_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_PID, 42, MBASE(MROWS) + JPN_OFFSET);
    #endif
              }
              // queue.inject_P(G28_STR); //G28 will set home_flag
              // // Popup_Window_Home();
              break;
            default:
              break;
            }
            Draw_More_Icon(MROWS);
          }
          else
          {
            Move_Highlight(1, select_temp.now + MROWS - index_temp);
          }
        } // ! end Thumb 

      #else  // ? Thumb Not Enabled
         if (select_temp.now > MROWS && select_temp.now > index_temp)
          {
            index_temp = select_temp.now;

            // Scroll up and draw a blank bottom line
            Scroll_Menu(DWIN_SCROLL_UP);
            switch (index_temp)
            {
            
          #if ENABLED(EXTRA_PREHEAT_LABELS)    
            case TEMP_CASE_PETG:
              Item_Temp_PETG(MROWS);
              Draw_Menu_Icon(MROWS, ICON_SetBedTemp);
              DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(MROWS) - 3);
              break;
            case TEMP_CASE_ABS:
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, MBASE(MROWS) - 8, 240, MBASE(6) - 12); // Clear the last line
              Item_Temp_ABS(MROWS);
              Draw_Menu_Icon(MROWS, ICON_SetBedTemp);
              DWIN_ICON_Show(ICON, ICON_More, 208, MBASE(MROWS) - 3);
              break;
          #endif    
            // Manual pid setting
            case TEMP_CASE_HM_PID:
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, MBASE(MROWS) - 8, 240, MBASE(6) - 12); // Clear the last line

              Draw_Menu_Icon(MROWS, ICON_HM_PID);
              Draw_Menu_Line(MROWS, ICON_HM_PID);
              if (HMI_flag.language < Language_Max)
              {
    #if ENABLED(DWIN_CREALITY_480_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, 42, MBASE(MROWS) + JPN_OFFSET);
    #elif ENABLED(DWIN_CREALITY_320_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PID_Manually, 42, MBASE(MROWS) + JPN_OFFSET);
    #endif
              }
              break;
            case TEMP_CASE_Auto_PID:                                                            // Automatic pid setting
              DWIN_Draw_Rectangle(1, Color_Bg_Black, 60, MBASE(MROWS) - 8, 240, MBASE(6) - 12); // Clear the last line

              Draw_Menu_Icon(MROWS, ICON_Auto_PID);
              Draw_Menu_Line(MROWS, ICON_Auto_PID);
              if (HMI_flag.language < Language_Max)
              {
    #if ENABLED(DWIN_CREALITY_480_LCD)
    #elif ENABLED(DWIN_CREALITY_320_LCD)
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_PID, 42, MBASE(MROWS) + JPN_OFFSET);
    #endif
              }
              // queue.inject_P(G28_STR); //G28 will set home_flag
              // // Popup_Window_Home();
              break;
            default:
              break;
            }
            Draw_More_Icon(MROWS);
          }
          else
          {
            Move_Highlight(1, select_temp.now + MROWS - index_temp);
          }
    
      #endif // ? End Thumb Enabled
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_temp.dec())
    {
      #if ENABLED(DWIN_RENDER_THUMBNAIL) // ? Thumb Enabled
        if (hasThumbnail){ // ! has Thumb
          if (select_temp.now < index_temp - ThumbMROWS)
          {
            index_temp--;

            Scroll_Menu_Thumb(DWIN_SCROLL_DOWN);
            if (index_temp == ThumbMROWS)
            {
              Draw_Back_First();
              Show_Temp_Default_Data(1, 1);
              Show_Temp_Default_Data(2, 2);
              Show_Temp_Default_Data(3, 3);
              Draw_More_Icon(4);
            }
            else if (index_temp == 5)
            {
              Show_Temp_Default_Data(1, 1);
              Show_Temp_Default_Data(2, 2);
              Show_Temp_Default_Data(3, 3);
              Draw_More_Icon(4);
            }
            else if (index_temp == 6)
            {
              if (HMI_flag.language < Language_Max)
              {
                DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, THUMB_MBASE(0) - 8, 240, THUMB_MBASE(0 + 2) - 12); // Clear previos line
                Draw_Menu_Line(0, ICON_SetEndTemp);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, 42, THUMB_MBASE(0) + JPN_OFFSET);
                Show_Temp_Default_Data(0, 1);
                Show_Temp_Default_Data(1, 2);
                Show_Temp_Default_Data(2, 3);
              }
            }
            else if (index_temp == 7)
            {
              if (HMI_flag.language < Language_Max)
              {
                DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, THUMB_MBASE(0) - 8, 240, THUMB_MBASE(0 + 2) - 12); // Clear previos line
                Draw_Menu_Line(0, ICON_SetBedTemp);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bedend, 42, THUMB_MBASE(0) + JPN_OFFSET);
                Show_Temp_Default_Data(0, 2);
                Show_Temp_Default_Data(1, 3);
              }
            }
            else if (index_temp == 8)
            {
              if (HMI_flag.language < Language_Max)
              {
                DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, THUMB_MBASE(0) - 8, 240, THUMB_MBASE(0 + 2) - 12); // Clear previos line
                Draw_Menu_Line(0, ICON_FanSpeed);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Fan, 42, THUMB_MBASE(0) + JPN_OFFSET);
                Show_Temp_Default_Data(0, 3);
              }
            }
            else if (index_temp == 9)
            {
              if (HMI_flag.language < Language_Max)
              {
                Draw_Menu_Line(0, ICON_SetPLAPreheat);
                Draw_More_Icon(0);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLASetup, 42, THUMB_MBASE(0) + JPN_OFFSET);
              }
            }
            // switch (select_temp.now)
            // {
            // case 0:
            //   Draw_Back_First();
            //   break;
            // case 1:
            //   Draw_Nozzle_Temp_Label();
            //   break;
            // default:
            //   break;
            // }
          }
          else
          {
            Move_Highlight(-1, select_temp.now + ThumbMROWS - index_temp);
          }

        }else{ // ! hasnt Thumb
          if (select_temp.now < index_temp - MROWS)
          {
            index_temp--;

            Scroll_Menu(DWIN_SCROLL_DOWN);
            if (index_temp == MROWS)
            {
              Draw_Back_First();
              Show_Temp_Default_Data(1, 1);
              Show_Temp_Default_Data(2, 2);
              Show_Temp_Default_Data(3, 3);
              Draw_More_Icon(4);
            }
            else if (index_temp == 5)
            {
              Show_Temp_Default_Data(1, 1);
              Show_Temp_Default_Data(2, 2);
              Show_Temp_Default_Data(3, 3);
              Draw_More_Icon(4);
            }
            else if (index_temp == 6)
            {
              if (HMI_flag.language < Language_Max)
              {
                DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, MBASE(0) - 8, 240, MBASE(0 + 2) - 12); // Clear previos line
                Draw_Menu_Line(0, ICON_SetEndTemp);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, 42, MBASE(0) + JPN_OFFSET);
                Show_Temp_Default_Data(0, 1);
                Show_Temp_Default_Data(1, 2);
                Show_Temp_Default_Data(2, 3);
              }
            }
            else if (index_temp == 7)
            {
              if (HMI_flag.language < Language_Max)
              {
                DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, MBASE(0) - 8, 240, MBASE(0 + 2) - 12); // Clear previos line
                Draw_Menu_Line(0, ICON_SetBedTemp);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bedend, 42, MBASE(0) + JPN_OFFSET);
                Show_Temp_Default_Data(0, 2);
                Show_Temp_Default_Data(1, 3);
              }
            }
            else if (index_temp == 8)
            {
              if (HMI_flag.language < Language_Max)
              {
                DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, MBASE(0) - 8, 240, MBASE(0 + 2) - 12); // Clear previos line
                Draw_Menu_Line(0, ICON_FanSpeed);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Fan, 42, MBASE(0) + JPN_OFFSET);
                Show_Temp_Default_Data(0, 3);
              }
            }
            else if (index_temp == 9)
            {
              if (HMI_flag.language < Language_Max)
              {
                Draw_Menu_Line(0, ICON_SetPLAPreheat);
                Draw_More_Icon(0);
                DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLASetup, 42, MBASE(0) + JPN_OFFSET);
              }
            }
            // switch (select_temp.now)
            // {
            // case 0:
            //   Draw_Back_First();
            //   break;
            // case 1:
            //   Draw_Nozzle_Temp_Label();
            //   break;
            // default:
            //   break;
            // }
          }
          else
          {
            Move_Highlight(-1, select_temp.now + MROWS - index_temp);
          }
        } // ! End has Thumb 

      #else // ? Thumb not Enabled
        if (select_temp.now < index_temp - MROWS)
      {
        index_temp--;

        Scroll_Menu(DWIN_SCROLL_DOWN);
        if (index_temp == MROWS)
        {
          Draw_Back_First();
          Show_Temp_Default_Data(1, 1);
          Show_Temp_Default_Data(2, 2);
          Show_Temp_Default_Data(3, 3);
          Draw_More_Icon(4);
        }
        else if (index_temp == 5)
        {
          Show_Temp_Default_Data(1, 1);
          Show_Temp_Default_Data(2, 2);
          Show_Temp_Default_Data(3, 3);
          Draw_More_Icon(4);
        }
        else if (index_temp == 6)
        {
          if (HMI_flag.language < Language_Max)
          {
            DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, MBASE(0) - 8, 240, MBASE(0 + 2) - 12); // Clear previos line
            Draw_Menu_Line(0, ICON_SetEndTemp);
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Hotend, 42, MBASE(0) + JPN_OFFSET);
            Show_Temp_Default_Data(0, 1);
            Show_Temp_Default_Data(1, 2);
            Show_Temp_Default_Data(2, 3);
          }
        }
        else if (index_temp == 7)
        {
          if (HMI_flag.language < Language_Max)
          {
            DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, MBASE(0) - 8, 240, MBASE(0 + 2) - 12); // Clear previos line
            Draw_Menu_Line(0, ICON_SetBedTemp);
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bedend, 42, MBASE(0) + JPN_OFFSET);
            Show_Temp_Default_Data(0, 2);
            Show_Temp_Default_Data(1, 3);
          }
        }
        else if (index_temp == 8)
        {
          if (HMI_flag.language < Language_Max)
          {
            DWIN_Draw_Rectangle(1, Color_Bg_Black, 200, MBASE(0) - 8, 240, MBASE(0 + 2) - 12); // Clear previos line
            Draw_Menu_Line(0, ICON_FanSpeed);
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Fan, 42, MBASE(0) + JPN_OFFSET);
            Show_Temp_Default_Data(0, 3);
          }
        }
        else if (index_temp == 9)
        {
          if (HMI_flag.language < Language_Max)
          {
            Draw_Menu_Line(0, ICON_SetPLAPreheat);
            Draw_More_Icon(0);
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLASetup, 42, MBASE(0) + JPN_OFFSET);
          }
        }
        // switch (select_temp.now)
        // {
        // case 0:
        //   Draw_Back_First();
        //   break;
        // case 1:
        //   Draw_Nozzle_Temp_Label();
        //   break;
        // default:
        //   break;
        // }
      }
      else
      {
        Move_Highlight(-1, select_temp.now + MROWS - index_temp);
      }

      #endif // ? End ThumbEnabled

      
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_temp.now)
    {
    case 0: // Back
      checkkey = Control;
      select_control.set(1);
      index_control = MROWS;
      Draw_Control_Menu();
      break;
#if HAS_HOTEND
    case TEMP_CASE_TEMP: // Nozzle temperature
      checkkey = ETemp;
      HMI_ValueStruct.E_Temp = thermalManager.degTargetHotend(0);
      LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
      #if ENABLED(DWIN_RENDER_THUMBNAIL) // ? Thumb Enabled
        if (hasThumbnail){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(select_temp.now + ThumbMROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_temp.now + MROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
        }
      #else // ? Thumb Not Enabled
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_temp.now + MROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.E_Temp);
      #endif // ? End ThumbEnabled
        EncoderRate.enabled = true;
      HMI_ValueStruct.show_mode = -1;
      break;
#endif
#if HAS_HEATED_BED
    case TEMP_CASE_BED: // Bed temperature
      checkkey = BedTemp;
      HMI_ValueStruct.Bed_Temp = thermalManager.degTargetBed();
      LIMIT(HMI_ValueStruct.Bed_Temp, BED_MINTEMP, BED_MAX_TARGET);
      
      #if ENABLED(DWIN_RENDER_THUMBNAIL) // ? Thumb Enabled
        if (hasThumbnail){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(select_temp.now + ThumbMROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_temp.now + MROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
        }
      #else // ? Thumb Not Enabled
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_temp.now + MROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
      #endif // ? End ThumbEnabled
      EncoderRate.enabled = true;
      HMI_ValueStruct.show_mode = -1;
      break;

    case TEMP_CASE_FAN: // Fan speed
      checkkey = FanSpeed;
      HMI_ValueStruct.Fan_speed = fans[0].speed;
      #if ENABLED(DWIN_RENDER_THUMBNAIL) // ? Thumb Enabled
        if (hasThumbnail){
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(select_temp.now + ThumbMROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }else{
          DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_temp.now + MROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
        }
      #else // ? Thumb Not Enabled
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(select_temp.now + MROWS - index_temp) + TEMP_SET_OFFSET, HMI_ValueStruct.Fan_speed);
      #endif // ? End ThumbEnabled
      EncoderRate.enabled = true;
      HMI_ValueStruct.show_mode = -1; // Solve the problem of wrong rows of selected numbers 20230721
      break;
#endif
#if HAS_HOTEND
    case TEMP_CASE_PLA:
    { // PLA preheat setting
      checkkey = PLAPreheat;
      select_PLA.reset();
      HMI_ValueStruct.show_mode = -2;

      Clear_Main_Window();
      Draw_Mid_Status_Area(true);
      HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
      if (HMI_flag.language < Language_Max)
      {
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLASetup_Title, TITLE_X, TITLE_Y);
#if ENABLED(DWIN_CREALITY_480_LCD)

#elif ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, 26);                     // return
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLA_NOZZLE, 42, 84 - font_offset); // +jpn offset
#if HAS_HEATED_BED
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLA_BED, 42, 120 - font_offset);
#endif
#if HAS_FAN
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLA_FAN, 42, 156 - font_offset);
#endif
#if ENABLED(EEPROM_SETTINGS)
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PLASetupSave, 42, 192 - font_offset);
#endif
#endif
      }
      else
      {
      }

      Draw_Back_First();

      uint8_t i = 0;
      Draw_Menu_Line(++i, ICON_SetEndTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[0].hotend_temp);
#if HAS_HEATED_BED
      Draw_Menu_Line(++i, ICON_SetBedTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[0].bed_temp);
#endif
#if HAS_FAN
      Draw_Menu_Line(++i, ICON_FanSpeed);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[0].fan_speed);
#endif
#if ENABLED(EEPROM_SETTINGS)
      Draw_Menu_Line(++i, ICON_WriteEEPROM);
#endif
    }
    break;

    case TEMP_CASE_TPU:
    { // TPU preheat setting
      checkkey = TPUPreheat;
      select_TPU.reset();
      HMI_ValueStruct.show_mode = -3;
      Clear_Main_Window();
      Draw_Mid_Status_Area(true);
      HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
      if (HMI_flag.language < Language_Max)
      {
        // DWIN_Frame_TitleCopy(1, 142, 16, 223, 29);                                        //"ABS Settings"
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABSSetup_Title, TITLE_X, TITLE_Y);
#if ENABLED(DWIN_CREALITY_480_LCD)
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 60, 42);                      // return
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_NOZZLE, 60, 102 - font_offset); // +jpn offset
#if HAS_HEATED_BED
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_BED, 60, 155 - font_offset);
#endif
#if HAS_FAN
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_FAN, 60, 208 - font_offset);
#endif
#if ENABLED(EEPROM_SETTINGS)
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABSSetupSave, 60, 261 - font_offset);
#endif
#elif ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, 26);                     // return
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_NOZZLE, 42, 84 - font_offset); // +jpn offset
#if HAS_HEATED_BED
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_BED, 42, 120 - font_offset);
#endif
#if HAS_FAN
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_FAN, 42, 156 - font_offset);
#endif
#if ENABLED(EEPROM_SETTINGS)
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABSSetupSave, 42, 192 - font_offset);
#endif
#endif
      }
      else
      {
      }
      Draw_Back_First();
      uint8_t i = 0;
      Draw_Menu_Line(++i, ICON_SetEndTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[1].hotend_temp);
#if HAS_HEATED_BED
      Draw_Menu_Line(++i, ICON_SetBedTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[1].bed_temp);
#endif
#if HAS_FAN
      Draw_Menu_Line(++i, ICON_FanSpeed);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[1].fan_speed);
#endif
#if ENABLED(EEPROM_SETTINGS)
      Draw_Menu_Line(++i, ICON_WriteEEPROM);
#endif
    }
    break;


#if ENABLED(EXTRA_PREHEAT_LABELS)
    // PETG
    case TEMP_CASE_PETG:
    { // PETG preheat setting
      checkkey = PETGPreheat;
      select_PETG.reset();
      HMI_ValueStruct.show_mode = -7;
      Clear_Main_Window();
      Draw_Mid_Status_Area(true);
      HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
      if (HMI_flag.language < Language_Max)
      {
        Clear_Title_Bar();                                                                                  // Clear title bar
        DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_White, Color_Bg_Blue, 60, 4, "PETG SETTINGS"); // Draw title
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, 26);                                           // return
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_NOZZLE, 42, 84 - font_offset); // +jpn offset
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_TEMP), F("PETG Nozzle Temp"));
#if HAS_HEATED_BED
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_BED, 42, 120 - font_offset);
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_BED), F("PETG BED Temp"));
#endif
#if HAS_FAN
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_FAN, 42, 156 - font_offset);
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_FAN), F("PETG Fan Speed"));
#endif
#if ENABLED(EEPROM_SETTINGS)
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABSSetupSave, 42, 192 - font_offset);
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_SAVE), F("Save PETG Settings"));
#endif
      }
      else
      {
      }
      Draw_Back_First();
      uint8_t i = 0;
      Draw_Menu_Line(++i, ICON_SetEndTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[2].hotend_temp);
#if HAS_HEATED_BED
      Draw_Menu_Line(++i, ICON_SetBedTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[2].bed_temp);
#endif
#if HAS_FAN
      Draw_Menu_Line(++i, ICON_FanSpeed);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[2].fan_speed);
#endif
#if ENABLED(EEPROM_SETTINGS)
      Draw_Menu_Line(++i, ICON_WriteEEPROM);
#endif
    }
    break;

    // abs
    case TEMP_CASE_ABS:
    { // ABS preheat setting
      checkkey = ABSPreheat;
      select_ABS.reset();
      HMI_ValueStruct.show_mode = -8;
      Clear_Main_Window();
      Draw_Mid_Status_Area(true);
      HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
      if (HMI_flag.language < Language_Max)
      {
        Clear_Title_Bar();                                                                                 // Clear title bar
        DWIN_Draw_String(false, false, DWIN_FONT_HEAD, Color_White, Color_Bg_Blue, 60, 4, "ABS SETTINGS"); // Draw title
        DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, 26);                                          // return
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_NOZZLE, 42, 84 - font_offset); // +jpn offset
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_TEMP), F("ABS Nozzle Temp"));
#if HAS_HEATED_BED
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_BED, 42, 120 - font_offset);
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_BED), F("ABS BED Temp"));
#endif
#if HAS_FAN
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABS_FAN, 42, 156 - font_offset);
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_FAN), F("ABS Fan Speed"));
#endif
#if ENABLED(EEPROM_SETTINGS)
        // DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ABSSetupSave, 42, 192 - font_offset);
        DWIN_Draw_Label(MBASE(PREHEAT_CASE_SAVE), F("Save ABS Settings"));
#endif
      }
      else
      {
      }
      Draw_Back_First();
      uint8_t i = 0;
      Draw_Menu_Line(++i, ICON_SetEndTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[3].hotend_temp);
#if HAS_HEATED_BED
      Draw_Menu_Line(++i, ICON_SetBedTemp);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[3].bed_temp);
#endif
#if HAS_FAN
      Draw_Menu_Line(++i, ICON_FanSpeed);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, VALUERANGE_X, MBASE(i) + TEMP_SET_OFFSET, ui.material_preset[3].fan_speed);
#endif
#if ENABLED(EEPROM_SETTINGS)
      Draw_Menu_Line(++i, ICON_WriteEEPROM);
#endif
    }
    break;
#endif // EXTRA_PREHEAT_LABELS

    case TEMP_CASE_HM_PID: // Manual pid setting
      checkkey = HM_SET_PID;
      // HMI_ValueStruct.show_mode = -1;
      select_hm_set_pid.reset();
      Draw_HM_PID_Set();
      break;
    case TEMP_CASE_Auto_PID: // Automatic pid setting
      checkkey = AUTO_SET_PID;
      select_set_pid.reset();
      Draw_Auto_PID_Set();
      break;
#endif // Has hotend
    }
  }
  DWIN_UpdateLCD();
}

void Draw_auto_nozzle_PID()
{
  Clear_Main_Window();
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_ICON_Not_Filter_Show(Background_ICON, Auto_Set_Nozzle_PID, 0, 185);
  Draw_Mid_Status_Area(true); // Rock 20230529
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_Set_Nozzle_PID_Title, TITLE_X, TITLE_Y); // title
    Draw_Back_First(1);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Auto_PID_ING, 0, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Auto_NOZZ_EX, 26, 174 + JPN_OFFSET);
  }
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Not_Filter_Show(Background_ICON, Auto_Set_Nozzle_PID, ICON_AUTO_X, ICON_AUTO_Y);
  Draw_Mid_Status_Area(true); // Rock 20230529
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_Set_Nozzle_PID_Title, TITLE_X, TITLE_Y); // title
    Draw_Back_First(1);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Auto_PID_ING, WORD_AUTO_X, WORD_AUTO_Y);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Auto_NOZZ_EX, WORD_TEMP_X, WORD_TEMP_Y); // Nozzle temperature with selected color
  }
#endif
}

void Draw_auto_bed_PID()
{
  Clear_Main_Window();
#if ENABLED(DWIN_CREALITY_480_LCD)
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_ICON_Not_Filter_Show(Background_ICON, Auto_Set_Bed_PID, ICON_AUTO_X, ICON_AUTO_Y);
  Draw_Mid_Status_Area(true); // Rock 20230529
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_Set_Bed_PID_Title, TITLE_X, TITLE_Y); // title
    Draw_Back_First(1);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Auto_PID_ING, WORD_AUTO_X, WORD_AUTO_Y);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Auto_BED_EX, WORD_TEMP_X, WORD_TEMP_Y); // Heating bed temperature with selected color
  }
#endif
}

void Draw_HM_PID_Set()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true); // Rock 20230529
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Set_PID_Manually, TITLE_X, TITLE_Y); // sports
    Draw_Back_First();
    LOOP_L_N(i, 5)
    Draw_Menu_Line(i + 1, ICON_HM_PID_NOZZ_P + i);
    // The value read from Eeprom is displayed on the screen.
    HMI_ValueStruct.HM_PID_Value[1] = PID_PARAM(Kp, 0);
    HMI_ValueStruct.HM_PID_Value[2] = unscalePID_i(PID_PARAM(Ki, 0));
    HMI_ValueStruct.HM_PID_Value[3] = unscalePID_d(PID_PARAM(Kd, 0));
    HMI_ValueStruct.HM_PID_Value[4] = thermalManager.temp_bed.pid.Kp;
    HMI_ValueStruct.HM_PID_Value[5] = unscalePID_i(thermalManager.temp_bed.pid.Ki);
    HMI_ValueStruct.HM_PID_Value[6] = unscalePID_d(thermalManager.temp_bed.pid.Kd);
    for (uint8_t i = 1; i < 6; i++)
    {
#if ENABLED(DWIN_CREALITY_480_LCD)
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Nozz_P + i - 1, 60 - 5, MBASE(i) + JPN_OFFSET);
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, 200, MBASE(i), HMI_ValueStruct.HM_PID_Value[i] * 100);
#elif ENABLED(DWIN_CREALITY_320_LCD)
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Nozz_P + i - 1, 60 - 5, MBASE(i) + JPN_OFFSET);
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, 172, MBASE(i), HMI_ValueStruct.HM_PID_Value[i] * 100);
#endif
    }
  }
}

void Draw_Auto_PID_Set()
{
  Clear_Main_Window();
  Draw_Mid_Status_Area(true); // Rock 20230529
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Set_Auto_PID, TITLE_X, TITLE_Y); // sports
    Draw_Back_First();
    LOOP_L_N(i, 2)
    Draw_Menu_Line(i + 1, ICON_FLAG_MAX); // Don't draw icon
    // Draw the icon once alone
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Auto_PID_Bed, 26, MBASE(1) - 3);
    DWIN_ICON_Not_Filter_Show(ICON, ICON_Auto_PID_Nozzle, 26, MBASE(2) - 3);

    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_Set_Bed_PID, 60 - 5, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Auto_Set_Nozzle_PID, 60 - 5, MBASE(2) + JPN_OFFSET);
  }
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 210 + PID_VALUE_OFFSET, MBASE(1), HMI_ValueStruct.Auto_PID_Value[1]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 210 + PID_VALUE_OFFSET, MBASE(2), HMI_ValueStruct.Auto_PID_Value[2]);
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 192 + PID_VALUE_OFFSET, MBASE(1), HMI_ValueStruct.Auto_PID_Value[1]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 192 + PID_VALUE_OFFSET, MBASE(2), HMI_ValueStruct.Auto_PID_Value[2]);
#endif
  Erase_Menu_Cursor(0);
  Draw_Menu_Cursor(select_set_pid.now);
}

void Draw_Max_Speed_Menu()
{
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag refresh bottom parameter
  if (HMI_flag.language < Language_Max)
  {
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_mspeed_title, TITLE_X, TITLE_Y); // sports
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_SPEEDX, 42, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_SPEEDY, 42, MBASE(2) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_SPEEDZ, 42, MBASE(3) + JPN_OFFSET); // "Max speed"
#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_SPEEDE, 42, MBASE(4) + JPN_OFFSET); // "Max speed"
#endif
  }
  Draw_Back_First();
  LOOP_L_N(i, 3 + ENABLED(HAS_HOTEND))
  Draw_Menu_Line(i + 1, ICON_MaxSpeedX + i);
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(1) + 3, planner.settings.max_feedrate_mm_s[X_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(2) + 3, planner.settings.max_feedrate_mm_s[Y_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(3) + 3, planner.settings.max_feedrate_mm_s[Z_AXIS]);
#if HAS_HOTEND
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(4) + 3, planner.settings.max_feedrate_mm_s[E_AXIS]);
#endif
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(1) + 3, planner.settings.max_feedrate_mm_s[X_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(2) + 3, planner.settings.max_feedrate_mm_s[Y_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(3) + 3, planner.settings.max_feedrate_mm_s[Z_AXIS]);
#if HAS_HOTEND
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(4) + 3, planner.settings.max_feedrate_mm_s[E_AXIS]);
#endif
#endif
}

void Draw_Max_Accel_Menu()
{
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag refresh bottom parameter
  if (HMI_flag.language < Language_Max)
  {
    // DWIN_Frame_TitleCopy(1, 1, 16, 28, 28); //"Acceleration"
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_maccel_title, TITLE_X, TITLE_Y);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_ACCX, 42, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_ACCY, 42, MBASE(2) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_ACCZ, 42, MBASE(3) + JPN_OFFSET);
#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_ACCE, 42, MBASE(4) + JPN_OFFSET);
#endif
  }
  else
  {
#ifdef USE_STRING_HEADINGS
    Draw_Title(GET_TEXT_F(MSG_ACCELERATION));
#else
    DWIN_Frame_TitleCopy(1, 144, 16, 189, 26); // "acceleration"
#endif
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(1), F("Max Accel X"));
    DWIN_Draw_Label(MBASE(2), F("Max Accel Y"));
    DWIN_Draw_Label(MBASE(3), F("Max Accel Z"));
#if HAS_HOTEND
    DWIN_Draw_Label(MBASE(4), F("Max Accel E"));
#endif
#else
    draw_max_accel_en(MBASE(1));
    say_x(110, MBASE(1)); // "Max Acceleration X"
    draw_max_accel_en(MBASE(2));
    say_y(110, MBASE(2)); // "Max Acceleration Y"
    draw_max_accel_en(MBASE(3));
    say_z(110, MBASE(3)); // "Max Acceleration Z"
#if HAS_HOTEND
    draw_max_accel_en(MBASE(4));
    say_e(110, MBASE(4)); // "Max Acceleration E"
#endif
#endif
  }
  Draw_Back_First();
  LOOP_L_N(i, 3 + ENABLED(HAS_HOTEND))
  Draw_Menu_Line(i + 1, ICON_MaxAccX + i);
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(1) + 3, planner.settings.max_acceleration_mm_per_s2[X_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(2) + 3, planner.settings.max_acceleration_mm_per_s2[Y_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(3) + 3, planner.settings.max_acceleration_mm_per_s2[Z_AXIS]);
#if HAS_HOTEND
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 210, MBASE(4) + 3, planner.settings.max_acceleration_mm_per_s2[E_AXIS]); // Rock 20211009
#endif
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(1) + 3, planner.settings.max_acceleration_mm_per_s2[X_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(2) + 3, planner.settings.max_acceleration_mm_per_s2[Y_AXIS]);
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(3) + 3, planner.settings.max_acceleration_mm_per_s2[Z_AXIS]);
#if HAS_HOTEND
  DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 4, 192, MBASE(4) + 3, planner.settings.max_acceleration_mm_per_s2[E_AXIS]); // Rock 20211009
#endif
#endif
}

#if HAS_CLASSIC_JERK
void Draw_Max_Jerk_Menu()
{
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag refresh bottom parameter
  if (HMI_flag.language < Language_Max)
  {
    // DWIN_Frame_TitleCopy(1, 1, 16, 28, 28); //"Jerk"
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_mjerk_title, TITLE_X, TITLE_Y); // movement jerk
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_CORNERX, 42, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_CORNERY, 42, MBASE(2) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_CORNERZ, 42, MBASE(3) + JPN_OFFSET);

#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_MAX_CORNERE, 42, MBASE(4) + JPN_OFFSET);
#endif
  }
  else
  {
#ifdef USE_STRING_HEADINGS
    Draw_Title(GET_TEXT_F(MSG_JERK));
#else
    DWIN_Frame_TitleCopy(1, 144, 16, 189, 26); // "jerk"
#endif
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(1), F("Max Jerk X"));
    DWIN_Draw_Label(MBASE(2), F("Max Jerk Y"));
    DWIN_Draw_Label(MBASE(3), F("Max Jerk Z"));
#if HAS_HOTEND
    DWIN_Draw_Label(MBASE(4), F("Max Jerk E"));
#endif
#else
    draw_max_en(MBASE(1));                                           // "max"
    draw_jerk_en(MBASE(1));                                          // "jerk"
    DWIN_Frame_AreaCopy(1, 184, 119, 224, 132, LBLX + 77, MBASE(1)); // "Speed"
    // draw_speed_en(80, MBASE(1));    //"Speed"
    say_x(115 + 6, MBASE(1)); // "x"

    draw_max_en(MBASE(2));  // "max"
    draw_jerk_en(MBASE(2)); // "Jerk"
    // draw_speed_en(80, MBASE(2));    //"Speed"
    DWIN_Frame_AreaCopy(1, 184, 119, 224, 132, LBLX + 77, MBASE(2)); // "speed"
    say_y(115 + 6, MBASE(2));                                        // "y"

    draw_max_en(MBASE(3));  // "max"
    draw_jerk_en(MBASE(3)); // "Jerk"
    // draw_speed_en(80, MBASE(3));    //"Speed"
    DWIN_Frame_AreaCopy(1, 184, 119, 224, 132, LBLX + 77, MBASE(3)); // "speed"
    say_z(115 + 6, MBASE(3));                                        // "z"

#if HAS_HOTEND
    draw_max_en(MBASE(4));  // "max"
    draw_jerk_en(MBASE(4)); // "Jerk"
    // draw_speed_en(72, MBASE(4));  //"Speed"
    DWIN_Frame_AreaCopy(1, 184, 119, 224, 132, LBLX + 77, MBASE(4)); // "speed"
    say_e(115 + 6, MBASE(4));                                        // "e"
#endif
#endif
  }

  Draw_Back_First();
  LOOP_L_N(i, 3 + ENABLED(HAS_HOTEND))
  Draw_Menu_Line(i + 1, ICON_MaxSpeedJerkX + i);
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(1) + 3, planner.max_jerk[X_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(2) + 3, planner.max_jerk[Y_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(3) + 3, planner.max_jerk[Z_AXIS] * MINUNITMULT + 0.0002);
#if HAS_HOTEND
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(4) + 3, planner.max_jerk[E_AXIS] * MINUNITMULT + 0.0002);
#endif
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(1) + 3, planner.max_jerk[X_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(2) + 3, planner.max_jerk[Y_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(3) + 3, planner.max_jerk[Z_AXIS] * MINUNITMULT + 0.0002);
#if HAS_HOTEND
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(4) + 3, planner.max_jerk[E_AXIS] * MINUNITMULT + 0.0002);
#endif
#endif
}
#endif

void Draw_Steps_Menu()
{
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag refresh bottom parameter
  if (HMI_flag.language < Language_Max)
  {
    // DWIN_Frame_TitleCopy(1, 1, 16, 28, 28); //"Steps per mm"
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_ratio_title, TITLE_X, TITLE_Y);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Step_Per_X, 42, MBASE(1) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Step_Per_Y, 42, MBASE(2) + JPN_OFFSET);
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Step_Per_Z, 42, MBASE(3) + JPN_OFFSET);
#if HAS_HOTEND
    DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Step_Per_E, 42, MBASE(4) + JPN_OFFSET);
#endif
  }
  else
  {
#ifdef USE_STRING_HEADINGS
    Draw_Title(GET_TEXT_F(MSG_STEPS_PER_MM));
#else
    DWIN_Frame_TitleCopy(1, 144, 16, 189, 26); // "Steps per mm"
#endif
#ifdef USE_STRING_TITLES
    DWIN_Draw_Label(MBASE(1), F("Steps/mm X"));
    DWIN_Draw_Label(MBASE(2), F("Steps/mm Y"));
    DWIN_Draw_Label(MBASE(3), F("Steps/mm Z"));
#if HAS_HOTEND
    DWIN_Draw_Label(MBASE(4), F("Steps/mm E"));
#endif
#else
    draw_steps_per_mm(MBASE(1));
    say_x(103 + 16, MBASE(1)); // "Steps-per-mm X"  rock_20210907
    draw_steps_per_mm(MBASE(2));
    say_y(103 + 16, MBASE(2)); // "y"
    draw_steps_per_mm(MBASE(3));
    say_z(103 + 16, MBASE(3)); // "z"
#if HAS_HOTEND
    draw_steps_per_mm(MBASE(4));
    say_e(103 + 16, MBASE(4)); // "e"
#endif
#endif
  }

  Draw_Back_First();
  LOOP_L_N(i, 3 + ENABLED(HAS_HOTEND))
  Draw_Menu_Line(i + 1, ICON_StepX + i);
#if ENABLED(DWIN_CREALITY_480_LCD)
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(1) + 3, planner.settings.axis_steps_per_mm[X_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(2) + 3, planner.settings.axis_steps_per_mm[Y_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(3) + 3, planner.settings.axis_steps_per_mm[Z_AXIS] * MINUNITMULT + 0.0002);
#if HAS_HOTEND
  // rock_20210907 The DWIN screen displays an abnormal floating point number of 424.9, so +0.0002
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 210, MBASE(4) + 3, (planner.settings.axis_steps_per_mm[E_AXIS] * MINUNITMULT + 0.0002));
#endif
#elif ENABLED(DWIN_CREALITY_320_LCD)
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(1) + 3, planner.settings.axis_steps_per_mm[X_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(2) + 3, planner.settings.axis_steps_per_mm[Y_AXIS] * MINUNITMULT + 0.0002);
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(3) + 3, planner.settings.axis_steps_per_mm[Z_AXIS] * MINUNITMULT + 0.0002);
#if HAS_HOTEND
  // rock_20210907 The DWIN screen displays an abnormal floating point number of 424.9, so +0.0002
  DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, UNITFDIGITS, 192, MBASE(4) + 3, (planner.settings.axis_steps_per_mm[E_AXIS] * MINUNITMULT + 0.0002));
#endif
#endif
}

#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  void Draw_InputShaping_Menu()
  {
    Clear_Main_Window();
    HMI_flag.Refresh_bottom_flag = true; // Flag refresh bottom parameter

    Draw_Title(GET_TEXT_F(MSG_INPUT_SHAPING));
    DWIN_Draw_Label(MBASE(INPUT_SHAPING_CASE_XFREQ), GET_TEXT_F(MSG_SHAPING_A_FREQ));
    DWIN_Draw_Label(MBASE(INPUT_SHAPING_CASE_YFREQ), GET_TEXT_F(MSG_SHAPING_B_FREQ));
    DWIN_Draw_Label(MBASE(INPUT_SHAPING_CASE_XZETA), GET_TEXT_F(MSG_SHAPING_A_ZETA));
    DWIN_Draw_Label(MBASE(INPUT_SHAPING_CASE_YZETA), GET_TEXT_F(MSG_SHAPING_B_ZETA));

    Draw_Back_First();

    Draw_Menu_Line(INPUT_SHAPING_CASE_XFREQ, ICON_MaxAccX);
    Draw_Menu_Line(INPUT_SHAPING_CASE_YFREQ, ICON_MaxAccY);
    Draw_Menu_Line(INPUT_SHAPING_CASE_XZETA, ICON_MaxSpeedX);
    Draw_Menu_Line(INPUT_SHAPING_CASE_YZETA, ICON_MaxSpeedY);
    Draw_InputShaping_Value(INPUT_SHAPING_CASE_XFREQ, lroundf(stepper.get_shaping_frequency(X_AXIS) * 100.0f), true);
    Draw_InputShaping_Value(INPUT_SHAPING_CASE_YFREQ, lroundf(stepper.get_shaping_frequency(Y_AXIS) * 100.0f), true);
    Draw_InputShaping_Value(INPUT_SHAPING_CASE_XZETA, lroundf(stepper.get_shaping_damping_ratio(X_AXIS) * 100.0f), false);
    Draw_InputShaping_Value(INPUT_SHAPING_CASE_YZETA, lroundf(stepper.get_shaping_damping_ratio(Y_AXIS) * 100.0f), false);

  }
#endif


// void Draw_LinearAdv_Menu()
// {
//   Clear_Main_Window();
//   HMI_flag.Refresh_bottom_flag = true; // Flag refresh bottom parameter

//   Draw_Title(F("Linear Advance"));
//   DWIN_Draw_Label(MBASE(1), F("K-Factor"));

//   Draw_Back_First();
//   Draw_Menu_Line(1, ICON_Motion);
//   DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 2, 3, (VALUERANGE_X - 10), MBASE(1) + 3, planner.extruder_advance_K[0] * 1000);
// }


// Skew Correction Items
#if ENABLED(DWIN_SKEW_MENU)
  void Draw_SkewItems_Menu()
  {
    Clear_Main_Window();
    Draw_Mid_Status_Area(true);
    HMI_flag.Refresh_bottom_flag = true; // Flag refresh bottom parameter

    Draw_Back_First();
    Draw_Title(F("Skew Correction"));

    DWIN_Draw_Label(MBASE(1), F("XY DIAGONAL AC"));
    Draw_Menu_Line(1, ICON_PrintSize);
    // DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, (VALUERANGE_X - 10), MBASE(1) + 3, xyskew_d_ac * 100);
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, (VALUERANGE_X - 10), MBASE(1) + 3, lroundf(xyskew_d_ac * 100.0f));

    DWIN_Draw_Label(MBASE(2), F("XY DIAGONAL BD"));
    Draw_Menu_Line(2, ICON_PrintSize);
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, (VALUERANGE_X - 10), MBASE(2) + 3, lroundf(xyskew_d_bd * 100.0f));

    DWIN_Draw_Label(MBASE(3), F("XY SIDE AD"));
    Draw_Menu_Line(3, ICON_PrintSize);
    DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, (VALUERANGE_X - 10), MBASE(3) + 3, lroundf(xyskew_s_ad * 100.0f));
    DWIN_Draw_Label(MBASE(4), F("Calculate & Set"));
    Draw_Menu_Line(4, ICON_Homing);
  }


  void HMI_SkewItems_Menu()
  {
    ENCODER_DiffState encoder_diffState = get_encoder_state();
    if (encoder_diffState == ENCODER_DIFF_NO)
      return;

    // Avoid flicker by updating only the previous menu
    if (encoder_diffState == ENCODER_DIFF_CW)
    {
      if (select_skew.inc(1 + 4))
        Move_Highlight(1, select_skew.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_CCW)
    {
      if (select_skew.dec())
        Move_Highlight(-1, select_skew.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_ENTER)
    {
      switch (select_skew.now)
      {
        case 0: // Back
          checkkey = MotionMenu;
          select_motion.now = MOTION_CASE_SKEW;
          Draw_Motion_Menu();
          break;
        case 1: // XY_DIAG_AC
          checkkey = skewxy_dac;
          DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 3, (VALUERANGE_X - 17), MBASE(1) + 3, xyskew_d_ac * 10000);
          EncoderRate.enabled = true;
          break;
        case 2: // XY_DIAG_BD
          checkkey = skewxy_dbd;
          DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 3, (VALUERANGE_X - 17), MBASE(2) + 3, xyskew_d_bd * 10000);
          EncoderRate.enabled = true;
          break;
        case 3: // XY_SIDE_AD
          checkkey = skewxy_sad;
          DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 3, (VALUERANGE_X - 17), MBASE(3) + 3, xyskew_s_ad * 10000);
          EncoderRate.enabled = true;
          break;

        case 4: // Calculate & Set
          // Perform skew correction calculation
          if(xyskew_d_ac != 0.0 && xyskew_d_bd != 0.0 && xyskew_s_ad != 0.0)
          {
            skew_factor = _SKEW_FACTOR(xyskew_d_ac, xyskew_d_bd, xyskew_s_ad);
            
            //skew factor must be between SKEW_FACTOR_MIN & SKEW_FACTOR_MAX to be valid
            if(skew_factor < SKEW_FACTOR_MIN || skew_factor > SKEW_FACTOR_MAX){
              skew_factor = 0.0;
              DWIN_Draw_Rectangle(1, All_Black, 0, 200, 240, 237);
              const char *str = "Invalid Skew Factor:";
              DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str) * MENU_CHR_W) / 2, 210, F(str));   // Centered Received String
              DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_Yellow, Color_Bg_Black, 2, 3, (DWIN_WIDTH - 10 * MENU_CHR_W) / 2, 230, planner.skew_factor.xy * 1000);

            }else{

              planner.skew_factor.xy = skew_factor;
              settings.save();

              DWIN_Draw_Rectangle(1, All_Black, 0, 200, 240, 237);
              const char *str = "Set Skew Factor Of:";
              DWIN_Draw_String(true, true, font8x16, Color_Blue, Color_Bg_Black, (DWIN_WIDTH - strlen(str) * MENU_CHR_W) / 2, 210, F(str));   // Centered Received String
              DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_Blue, Color_Bg_Black, 2, 3, (DWIN_WIDTH - 10 * MENU_CHR_W) / 2, 230, planner.skew_factor.xy * 1000);
            }

          }
          else
          {
          DWIN_Draw_Rectangle(1, All_Black, 0, 174, 240, 237);
            // Help Info
            // Info Icon
            DWIN_ICON_Show(ICON, 56, 115, 175);
            const char *str = "Warning!";
            const char *str2 = "XY Values";
            const char *str3 = "Cannot be Zero or Invalid!";
            // Draw Help Strings
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str) * MENU_CHR_W) / 2, 195, F(str));   // Centered Received String
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str2) * MENU_CHR_W) / 2, 215, F(str2)); // Centered Received String
            DWIN_Draw_String(true, true, font8x16, Color_Yellow, Color_Bg_Black, (DWIN_WIDTH - strlen(str3) * MENU_CHR_W) / 2, 235, F(str3)); // Centered Received String

          }
        break;  
      }
    }
    DWIN_UpdateLCD();
  }
#endif


#if ENABLED(DWIN_RENDER_THUMBNAIL)
void ThumbPopup_PauseOrStop()
{
  //Clear_Main_Window();
  Draw_ThumbPopup_Bkgd_60();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters

  if (HMI_flag.language < Language_Max)
  {
    if (select_print.now == 1)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_PausePrint, 14, 125);
    }
    else if (select_print.now == 2)
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_StopPrint, 14, 125);
    }
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 26, 194);
    DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Cancel, 132, 194);
  }
  else
  {
  }
  Draw_ThumbSelect_Highlight(true);

}
#endif



/* Motion */
void HMI_Motion()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_motion.inc(1 + MOTION_CASE_TOTAL))
      Move_Highlight(1, select_motion.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_motion.dec())
      Move_Highlight(-1, select_motion.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_motion.now)
    {
    case 0: // Back
      checkkey = Control;
      select_control.set(CONTROL_CASE_MOVE);
      index_control = MROWS;
      Draw_Control_Menu();
      break;
    case MOTION_CASE_RATE: // Max speed
      checkkey = MaxSpeed;
      select_speed.reset();
      Draw_Max_Speed_Menu();
      break;
    case MOTION_CASE_ACCEL: // Max acceleration
      checkkey = MaxAcceleration;
      select_acc.reset();
      Draw_Max_Accel_Menu();
      break;
#if HAS_CLASSIC_JERK
    case MOTION_CASE_JERK: // Max jerk
      checkkey = MaxJerk;
      select_jerk.reset();
      Draw_Max_Jerk_Menu();
      break;
#endif
    case MOTION_CASE_STEPS: // Steps per mm
      checkkey = Step;
      select_step.reset();
      Draw_Steps_Menu();
      break;
  #if ENABLED(DWIN_INPUT_SHAPING_MENU)    
    case MOTION_CASE_INPUT_SHAPING: // Input Shaping
      checkkey = InputShaping;
      select_input_shaping.reset();
      Draw_InputShaping_Menu();
      break;
  #endif    
    // case MOTION_CASE_LINADV: // Linear Advance
    //   checkkey = LinearAdv;
    //   select_linear_adv.reset();
    //   Draw_LinearAdv_Menu();
    //   break;
  #if ENABLED(DWIN_SKEW_MENU)
    case MOTION_CASE_SKEW: // Skew Correction
      checkkey = SkewCorrection;
      select_skew.reset();
      Draw_SkewItems_Menu();
      break;  
  #endif    

    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

/* Advanced Settings */
void HMI_AdvSet()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_advset.inc(1 + ADVSET_CASE_TOTAL))
    {
      if (select_advset.now > MROWS && select_advset.now > index_advset)
      {
        index_advset = select_advset.now;
        // Scroll up and draw a blank bottom line
        Scroll_Menu(DWIN_SCROLL_UP);
        // switch (index_advset)
        //{
        //   Redraw last menu items
        //   default: break;
        // }
      }
      else
      {
        Move_Highlight(1, select_advset.now + MROWS - index_advset);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_advset.dec())
    {
      if (select_advset.now < index_advset - MROWS)
      {
        index_advset--;
        Scroll_Menu(DWIN_SCROLL_DOWN);

        // switch (index_advset)
        //{
        //   Redraw first menu items
        //   default: break;
        // }
      }
      else
      {
        Move_Highlight(-1, select_advset.now + MROWS - index_advset);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_advset.now)
    {
    case 0: // Back
            /*  //rock_20210727
              checkkey = Control;
              select_control.set(CONTROL_CASE_ADVSET);
              index_control = CONTROL_CASE_ADVSET;
              Draw_Control_Menu();
              */
      break;

#if HAS_HOME_OFFSET
    case ADVSET_CASE_HOMEOFF: // Home Offsets
      checkkey = HomeOff;
      select_item.reset();
      HMI_ValueStruct.Home_OffX_scaled = motion.home_offset[X_AXIS] * 10;
      HMI_ValueStruct.Home_OffY_scaled = motion.home_offset[Y_AXIS] * 10;
      HMI_ValueStruct.Home_OffZ_scaled = motion.home_offset[Z_AXIS] * 10;
      Draw_HomeOff_Menu();
      break;
#endif

#if HAS_ONESTEP_LEVELING
    case ADVSET_CASE_PROBEOFF: // Probe Offsets
      checkkey = ProbeOff;
      select_item.reset();
      HMI_ValueStruct.Probe_OffX_scaled = probe.offset.x * 10;
      HMI_ValueStruct.Probe_OffY_scaled = probe.offset.y * 10;
      Draw_ProbeOff_Menu();
      break;
#endif

#if HAS_HOTEND
    case ADVSET_CASE_HEPID: // Nozzle PID Autotune
      thermalManager.setTargetHotend(ui.material_preset[0].hotend_temp, 0);
      thermalManager.PID_autotune(ui.material_preset[0].hotend_temp, H_E0, 10, true);
      break;
#endif

#if HAS_HEATED_BED
    case ADVSET_CASE_BEDPID: // Bed PID Autotune
      thermalManager.setTargetBed(ui.material_preset[0].bed_temp);
      thermalManager.PID_autotune(ui.material_preset[0].bed_temp, H_BED, 10, true);
      break;
#endif

#if ENABLED(POWER_LOSS_RECOVERY)
    case ADVSET_CASE_PWRLOSSR: // Power-loss recovery
      recovery.enable(!recovery.enabled);
      Draw_Chkb_Line(ADVSET_CASE_PWRLOSSR + MROWS - index_advset, recovery.enabled);
      break;
#endif
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

#if HAS_HOME_OFFSET

/* Home Offset */
void HMI_HomeOff()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_item.inc(1 + 3))
      Move_Highlight(1, select_item.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_item.dec())
      Move_Highlight(-1, select_item.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_item.now)
    {
    case 0: // Back
      checkkey = AdvSet;
      select_advset.set(ADVSET_CASE_HOMEOFF);
      // Draw_AdvSet_Menu(); //rock_20210724
      break;
    case 1: // Home Offset X
      checkkey = HomeOffX;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, 1, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Home_OffX_scaled);
      EncoderRate.enabled = true;
      break;
    case 2: // Home Offset Y
      checkkey = HomeOffY;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, 1, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Home_OffY_scaled);
      EncoderRate.enabled = true;
      break;
    case 3: // Home Offset Z
      checkkey = HomeOffZ;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, 1, VALUERANGE_X, MBASE(3), HMI_ValueStruct.Home_OffZ_scaled);
      EncoderRate.enabled = true;
      break;
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

typedef const float const_float_t;
void HMI_HomeOffN(const AxisEnum axis, float &posScaled, const_float_t lo, const_float_t hi)
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, posScaled))
    {
      checkkey = HomeOff;
      EncoderRate.enabled = false;
      motion.set_home_offset(axis, posScaled / 10);
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(select_item.now), posScaled);
      return;
    }
    LIMIT(posScaled, lo, hi);
    DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(select_item.now), posScaled);
  }
}

void HMI_HomeOffX() { HMI_HomeOffN(X_AXIS, HMI_ValueStruct.Home_OffX_scaled, -500, 500); }
void HMI_HomeOffY() { HMI_HomeOffN(Y_AXIS, HMI_ValueStruct.Home_OffY_scaled, -500, 500); }
void HMI_HomeOffZ() { HMI_HomeOffN(Z_AXIS, HMI_ValueStruct.Home_OffZ_scaled, -20, 20); }

#endif // Has home offset

#if HAS_ONESTEP_LEVELING
/*Probe Offset */
void HMI_ProbeOff()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_item.inc(1 + 2))
      Move_Highlight(1, select_item.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_item.dec())
      Move_Highlight(-1, select_item.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_item.now)
    {
    case 0: // Back
      checkkey = AdvSet;
      select_advset.set(ADVSET_CASE_PROBEOFF);
      // Draw adv set menu();
      break;
    case 1: // Probe Offset X
      checkkey = ProbeOffX;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, 1, VALUERANGE_X, MBASE(1), HMI_ValueStruct.Probe_OffX_scaled);
      EncoderRate.enabled = true;
      break;
    case 2: // Probe Offset X
      checkkey = ProbeOffY;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, 1, VALUERANGE_X, MBASE(2), HMI_ValueStruct.Probe_OffY_scaled);
      EncoderRate.enabled = true;
      break;
    }
  }
  DWIN_UpdateLCD();
}

void HMI_ProbeOffN(float &posScaled, float &offset_ref)
{
  ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
  if (encoder_diffState != ENCODER_DIFF_NO)
  {
    if (Apply_Encoder(encoder_diffState, posScaled))
    {
      checkkey = ProbeOff;
      EncoderRate.enabled = false;
      offset_ref = posScaled / 10;
      DWIN_Draw_Signed_Float(font8x16, Color_Bg_Black, 3, 1, VALUERANGE_X, MBASE(select_item.now), posScaled);
      return;
    }
    LIMIT(posScaled, -500, 500);
    DWIN_Draw_Signed_Float(font8x16, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(select_item.now), posScaled);
  }
}

void HMI_ProbeOffX() { HMI_ProbeOffN(HMI_ValueStruct.Probe_OffX_scaled, probe.offset.x); }
void HMI_ProbeOffY() { HMI_ProbeOffN(HMI_ValueStruct.Probe_OffY_scaled, probe.offset.y); }

#endif // Has onestep leveling

/* Info */
void HMI_Info()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
#if HAS_ONESTEP_LEVELING
    checkkey = Control;
    select_control.set(CONTROL_CASE_INFO);
    Draw_Control_Menu();
#else
    select_page.set(3);
    Goto_MainMenu();
#endif
    HMI_flag.Refresh_bottom_flag = false; // Flag does not refresh bottom parameters
  }
  DWIN_UpdateLCD();
}

/* Stats */
void HMI_Pstats()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
#if HAS_ONESTEP_LEVELING
    checkkey = Control;
    select_control.set(CONTROL_CASE_STATS);
    Draw_Control_Menu();
#else
    select_page.set(3);
    Goto_MainMenu();
#endif
    HMI_flag.Refresh_bottom_flag = false; // Flag does not refresh bottom parameters
  }
  DWIN_UpdateLCD();
}

#if ENABLED(BED_LEVEL_VISUALIZER)
  static void HMI_BedLevelVisualizer() {
    if (get_encoder_state() == ENCODER_DIFF_ENTER) {
      BedLevelVisualizer::cancel();
      checkkey = Level;
      select_cextr.set(LEVEL_CASE_BEDVIS);
      Draw_Level_Menu();
      DWIN_UpdateLCD();
      return;
    }
    BedLevelVisualizer::update();
  }
#endif

/* M117 Info */
void HMI_M117Info()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    // If enter go back to main menu
    Goto_MainMenu();
    HMI_flag.Refresh_bottom_flag = true; // Flag not to refresh bottom parameters --Flag not to refresh bottom parameters
  }
  DWIN_UpdateLCD(); // Update LCD
}


#if ENABLED(DWIN_RENDER_THUMBNAIL)
void HMI_ThumbPrint()
{

  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO || HMI_flag.pause_action || HMI_flag.Level_check_start_flag)
    return;
  // Hmi flag.pause action
  if (HMI_flag.done_confirm_flag)
  {
    if (encoder_diffState == ENCODER_DIFF_ENTER)
    {
      HMI_flag.done_confirm_flag = false;
      dwin_abort_flag = true; // Reset feedrate, return to Home
    }
    return;
  }
  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_print.inc(3))
    {
      switch (select_print.now)
      {
      case 0:
        ICON_Tune();
        break;
      case 1:
        ICON_Tune();
        if (TERN(M9001_DRAW_PROTOCOL, isPaused, marlin.printingIsPaused()))
        {
          ICON_Continue();
        }
        else
        {
          ICON_Pause();
        }
        break;
      case 2:
        if (TERN(M9001_DRAW_PROTOCOL, isPaused, marlin.printingIsPaused()))
        {

          ICON_Continue();
        }
        else
        {
          ICON_Pause();
        }
        ICON_Stop();
        break;
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_print.dec())
    {
      switch (select_print.now)
      {
      case 0:
        ICON_Tune();
        if (TERN(M9001_DRAW_PROTOCOL, isPaused, marlin.printingIsPaused()))
          ICON_Continue();
        else
          ICON_Pause();
        break;
      case 1:
        if (TERN(M9001_DRAW_PROTOCOL, isPaused, marlin.printingIsPaused()))
          ICON_Continue();
        else
          ICON_Pause();
        ICON_Stop();
        break;
      case 2:
        ICON_Stop();
        break;
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_print.now)
    {
    case 0: // Tune
      checkkey = ThumbTune;
      HMI_ValueStruct.show_mode = 0;
      select_tune.reset();
      HMI_flag.Refresh_bottom_flag = false; // Flag refresh bottom parameter
      index_tune = MROWS;
      thumb_index_tune = ThumbMROWS; // select_tune was reset: reset the scroll window too
      Draw_ThumbTune_Menu();
      break;
    case 1: // Press Pause
        if(isPaused){ //If already paused
          SERIAL_ECHOLNPGM("M9000 resume-job");
          isPaused = false;
          Goto_ThumbPrint(false);

        }else{
          checkkey = ThumbPrint_window;
          ThumbPopup_PauseOrStop();
        }
      break;
    case 2: // Stop
      HMI_flag.select_flag = true;
      checkkey = ThumbPrint_window;
      ThumbPopup_PauseOrStop();
      break;
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

void HMI_ThumbTune() {
  HMI_flag.Refresh_bottom_flag = true;
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  if (encoder_diffState == ENCODER_DIFF_CW) {
    if (select_tune.inc(1 + TUNE_CASE_TOTAL)) {
      if (select_tune.now > ThumbMROWS && select_tune.now > thumb_index_tune) {
        thumb_index_tune = select_tune.now;
        HMI_flag.Refresh_bottom_flag = true;
        Scroll_Menu_Thumb(DWIN_SCROLL_UP);
        
        DWIN_Draw_Rectangle(1, Color_Bg_Black, 0,268,240,330); // Clear the last line

        uint8_t new_row = ThumbMROWS;
        switch (thumb_index_tune) {
          case TUNE_CASE_FAN:  Thumb_Item_Tune_Fan(new_row); break;
          case TUNE_CASE_BED:  Thumb_Item_Tune_Bed(new_row); break;
          case TUNE_CASE_ZOFF: Thumb_Item_Tune_Zoffset(new_row); break;
        }
      } else {
        Move_Highlight_Thumb(1, select_tune.now + ThumbMROWS - thumb_index_tune);
      }
    }
  } else if (encoder_diffState == ENCODER_DIFF_CCW) {
    if (select_tune.dec()) {
      if (select_tune.now < thumb_index_tune - ThumbMROWS) {
        thumb_index_tune--;
        HMI_flag.Refresh_bottom_flag = true;
        Scroll_Menu_Thumb(DWIN_SCROLL_DOWN);
        
       

        if (thumb_index_tune == ThumbMROWS) {
          Thumb_Draw_Back_First();
        }else if(thumb_index_tune == 4) {
          Thumb_Item_Tune_Speed(0);
        } else if (thumb_index_tune == 5) {
          Thumb_Item_Tune_Temp(0);
        } else if (thumb_index_tune == 6) {
          Thumb_Item_Tune_Flow(0);
        }
      } else {
        Move_Highlight_Thumb(-1, select_tune.now + ThumbMROWS - thumb_index_tune);
      }
    }
  } else if (encoder_diffState == ENCODER_DIFF_ENTER) {
    switch (select_tune.now) {
    case 0: { // Back
      select_print.set(0);
      Goto_ThumbPrint(false);
    } break;
    case TUNE_CASE_SPEED: // Print speed
      HMI_flag.Refresh_bottom_flag = true;
      checkkey = ThumbPrintSpeed;
      HMI_ValueStruct.print_speed = motion.feedrate_percentage;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(TUNE_CASE_SPEED + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
      EncoderRate.enabled = true;
      break;
    #if HAS_HOTEND
    case TUNE_CASE_TEMP: // Nozzle temp
      HMI_flag.Refresh_bottom_flag = true;
      checkkey = ThumbETemp;
      HMI_ValueStruct.E_Temp = thermalManager.degTargetHotend(0);
      LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(TUNE_CASE_TEMP + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
      EncoderRate.enabled = true;
      break;

    case TUNE_CASE_FLOW: // Flow rate
      HMI_flag.Refresh_bottom_flag = true;
      checkkey = ThumbEFlow;
      HMI_ValueStruct.E_Flow = planner.flow_percentage[0];
      LIMIT(HMI_ValueStruct.E_Flow, FLOW_MINVAL, FLOW_MAXVAL);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(TUNE_CASE_FLOW + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
      EncoderRate.enabled = true;
      break;
    #endif
    #if HAS_HEATED_BED
    case TUNE_CASE_BED: // Bed temp
      HMI_flag.Refresh_bottom_flag = true;
      checkkey = ThumbBedTemp;
      HMI_ValueStruct.Bed_Temp = thermalManager.degTargetBed();
      LIMIT(HMI_ValueStruct.Bed_Temp, BED_MINTEMP, BED_MAX_TARGET);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(TUNE_CASE_BED + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
      EncoderRate.enabled = true;
      break;
    case TUNE_CASE_FAN: // Fan speed
      HMI_flag.Refresh_bottom_flag = true;
      checkkey = ThumbFanSpeed;
      HMI_ValueStruct.Fan_speed = fans[0].speed;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, THUMB_MBASE(TUNE_CASE_FAN + ThumbMROWS - thumb_index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
      EncoderRate.enabled = true;
      break;
    #endif
    #if HAS_ZOFFSET_ITEM
    case TUNE_CASE_ZOFF: // With offset
      #if ANY(HAS_BED_PROBE, BABYSTEPPING)
      HMI_flag.Refresh_bottom_flag = true;
      checkkey = ThumbHomeoffset;
      HMI_ValueStruct.offset_value = BABY_Z_VAR * 100;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 2, 2, VALUERANGE_X - 14, THUMB_MBASE(TUNE_CASE_ZOFF + ThumbMROWS - thumb_index_tune), HMI_ValueStruct.offset_value);
      EncoderRate.enabled = true;
      #elif HAS_WORKSPACE_OFFSET
      queue.inject_P(PSTR("G92 X0 Y0 Z0"));
      HMI_AudioFeedback();
      #endif
      break;
    #endif
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}  

#endif




void HMI_Tune()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_tune.inc(1 + TUNE_CASE_TOTAL))
    {
      if (select_tune.now > MROWS && select_tune.now > index_tune)
      {
        index_tune = select_tune.now;
        Scroll_Menu(DWIN_SCROLL_UP);
#if ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_Draw_Rectangle(1, All_Black, 50, 206, DWIN_WIDTH, 236);
#endif
        // Show new icons
        Draw_Menu_Icon(MROWS, ICON_Zoffset);

#if HAS_ZOFFSET_ITEM
        if (index_tune == TUNE_CASE_ZOFF)
          Item_Tune_Zoffset(MROWS);
#endif
      }
      else
      {
        Move_Highlight(1, select_tune.now + MROWS - index_tune);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_tune.dec())
    {
      if (select_tune.now < index_tune - MROWS)
      {
        index_tune--;
        Scroll_Menu(DWIN_SCROLL_DOWN);
        DWIN_Draw_Rectangle(1, Color_Bg_Black, 180, MBASE(0) - 8, 238, MBASE(0 + 1) - 12); // Clear the last line
        if (index_tune == MROWS)
          Draw_Back_First();
        else if (index_tune == 6)
          Item_Tune_Speed(0);
      }
      else
      {
        Move_Highlight(-1, select_tune.now + MROWS - index_tune);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_tune.now)
    {
    case 0:
    { // Back
      select_print.set(0);
      Goto_PrintProcess();
    }
    break;
    case TUNE_CASE_SPEED: // Print speed
      checkkey = PrintSpeed;
      HMI_ValueStruct.print_speed = motion.feedrate_percentage;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(TUNE_CASE_SPEED + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.print_speed);
      EncoderRate.enabled = true;
      break;
#if HAS_HOTEND
    case TUNE_CASE_TEMP: // Nozzle temp
      checkkey = ETemp;
      HMI_ValueStruct.E_Temp = thermalManager.degTargetHotend(0);
      LIMIT(HMI_ValueStruct.E_Temp, HEATER_0_MINTEMP, thermalManager.hotend_max_target(0));
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(TUNE_CASE_TEMP + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Temp);
      EncoderRate.enabled = true;
      break;

    case TUNE_CASE_FLOW: // Flow rate (was drawn but had no handler in the non-thumbnail Tune menu)
      checkkey = EFlow;
      HMI_ValueStruct.E_Flow = planner.flow_percentage[0];
      LIMIT(HMI_ValueStruct.E_Flow, FLOW_MINVAL, FLOW_MAXVAL);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(TUNE_CASE_FLOW + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.E_Flow);
      EncoderRate.enabled = true;
      break;

#endif
#if HAS_HEATED_BED
    case TUNE_CASE_BED: // Bed temp
      checkkey = BedTemp;
      HMI_ValueStruct.Bed_Temp = thermalManager.degTargetBed();
      LIMIT(HMI_ValueStruct.Bed_Temp, BED_MINTEMP, BED_MAX_TARGET);
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(TUNE_CASE_BED + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.Bed_Temp);
      EncoderRate.enabled = true;
      break;
#endif
#if HAS_FAN
    case TUNE_CASE_FAN: // Fan speed
      checkkey = FanSpeed;
      HMI_ValueStruct.Fan_speed = fans[0].speed;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(TUNE_CASE_FAN + MROWS - index_tune) + PRINT_SET_OFFSET, HMI_ValueStruct.Fan_speed);
      EncoderRate.enabled = true;
      break;
#endif
#if HAS_ZOFFSET_ITEM
    case TUNE_CASE_ZOFF: // With offset
#if ANY(HAS_BED_PROBE, BABYSTEPPING)
      checkkey = Homeoffset;
      HMI_ValueStruct.offset_value = BABY_Z_VAR * 100;
      DWIN_Draw_Signed_Float(font8x16, Select_Color, 2, 2, VALUERANGE_X - 14, MBASE(TUNE_CASE_ZOFF + MROWS - index_tune), HMI_ValueStruct.offset_value);
      EncoderRate.enabled = true;
#elif HAS_WORKSPACE_OFFSET
                         // Apply workspace offset, making the current position 0,0,0
      queue.inject_P(PSTR("G92 X0 Y0 Z0"));
      HMI_AudioFeedback();
#endif
      break;
#endif
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

#if HAS_PREHEAT

/* PLA Preheat */
void HMI_PLAPreheatSetting()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_PLA.inc(1 + PREHEAT_CASE_TOTAL))
      Move_Highlight(1, select_PLA.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_PLA.dec())
      Move_Highlight(-1, select_PLA.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_PLA.now)
    {
    case 0: // Back
      checkkey = TemperatureID;
      select_temp.set(TEMP_CASE_PLA);
      index_temp = MROWS;
      HMI_ValueStruct.show_mode = -1;
      Draw_Temperature_Menu();
      break;
#if HAS_HOTEND
    case PREHEAT_CASE_TEMP: // Nozzle temperature
      checkkey = ETemp;
      HMI_ValueStruct.E_Temp = ui.material_preset[0].hotend_temp;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_TEMP) + TEMP_SET_OFFSET, ui.material_preset[0].hotend_temp);
      EncoderRate.enabled = true;
      break;
#endif
#if HAS_HEATED_BED
    case PREHEAT_CASE_BED: // Bed temperature
      checkkey = BedTemp;
      HMI_ValueStruct.Bed_Temp = ui.material_preset[0].bed_temp;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_BED) + TEMP_SET_OFFSET, ui.material_preset[0].bed_temp);
      EncoderRate.enabled = true;
      break;
#endif
#if HAS_FAN
    case PREHEAT_CASE_FAN: // Fan speed
      checkkey = FanSpeed;
      HMI_ValueStruct.Fan_speed = ui.material_preset[0].fan_speed;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_FAN) + TEMP_SET_OFFSET, ui.material_preset[0].fan_speed);
      EncoderRate.enabled = true;
      break;
#endif
#if ENABLED(EEPROM_SETTINGS)
    case PREHEAT_CASE_SAVE:
    { // Save PLA configuration
      const bool success = settings.save();
      HMI_AudioFeedback(success);
    }
    break;
#endif
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}

/* TPU Preheat */
void HMI_TPUPreheatSetting()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_TPU.inc(1 + PREHEAT_CASE_TOTAL))
      Move_Highlight(1, select_TPU.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_TPU.dec())
      Move_Highlight(-1, select_TPU.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_TPU.now)
    {
    case 0: // Back
      checkkey = TemperatureID;
      select_temp.set(TEMP_CASE_TPU);
      index_temp = MROWS;
      HMI_ValueStruct.show_mode = -1;
      Draw_Temperature_Menu();
      break;
#if HAS_HOTEND
    case PREHEAT_CASE_TEMP: // Set nozzle temperature
      checkkey = ETemp;
      HMI_ValueStruct.E_Temp = ui.material_preset[1].hotend_temp;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_TEMP) + TEMP_SET_OFFSET, ui.material_preset[1].hotend_temp);
      EncoderRate.enabled = true;
      break;
#endif
#if HAS_HEATED_BED
    case PREHEAT_CASE_BED: // Set bed temperature
      checkkey = BedTemp;
      HMI_ValueStruct.Bed_Temp = ui.material_preset[1].bed_temp;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_BED) + TEMP_SET_OFFSET, ui.material_preset[1].bed_temp);
      EncoderRate.enabled = true;
      break;
#endif
#if HAS_FAN
    case PREHEAT_CASE_FAN: // Set fan speed
      checkkey = FanSpeed;
      HMI_ValueStruct.Fan_speed = ui.material_preset[1].fan_speed;
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_FAN) + TEMP_SET_OFFSET, ui.material_preset[1].fan_speed);
      EncoderRate.enabled = true;
      break;
#endif
#if ENABLED(EEPROM_SETTINGS)
    case PREHEAT_CASE_SAVE:
    { // Save ABS configuration
      const bool success = settings.save();
      HMI_AudioFeedback(success);
    }
    break;
#endif
    default:
      break;
    }
  }
  DWIN_UpdateLCD();
}


#if ENABLED(EXTRA_PREHEAT_LABELS)
  /* PETG Preheat */
  void HMI_PETGPreheatSetting()
  {
    ENCODER_DiffState encoder_diffState = get_encoder_state();
    if (encoder_diffState == ENCODER_DIFF_NO)
      return;

    // Avoid flicker by updating only the previous menu
    if (encoder_diffState == ENCODER_DIFF_CW)
    {
      if (select_PETG.inc(1 + PREHEAT_CASE_TOTAL))
        Move_Highlight(1, select_PETG.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_CCW)
    {
      if (select_PETG.dec())
        Move_Highlight(-1, select_PETG.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_ENTER)
    {
      switch (select_PETG.now)
      {
      case 0: // Back
        checkkey = TemperatureID;
        select_temp.set(TEMP_CASE_PETG);
        index_temp = _MAX(MROWS, select_temp.now);
        HMI_ValueStruct.show_mode = -1;
        Draw_Temperature_Menu();
        break;
  #if HAS_HOTEND
      case PREHEAT_CASE_TEMP: // Set nozzle temperature
        checkkey = ETemp;
        HMI_ValueStruct.E_Temp = ui.material_preset[2].hotend_temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_TEMP) + TEMP_SET_OFFSET, ui.material_preset[2].hotend_temp);
        EncoderRate.enabled = true;
        break;
  #endif
  #if HAS_HEATED_BED
      case PREHEAT_CASE_BED: // Set bed temperature
        checkkey = BedTemp;
        HMI_ValueStruct.Bed_Temp = ui.material_preset[2].bed_temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_BED) + TEMP_SET_OFFSET, ui.material_preset[2].bed_temp);
        EncoderRate.enabled = true;
        break;
  #endif
  #if HAS_FAN
      case PREHEAT_CASE_FAN: // Set fan speed
        checkkey = FanSpeed;
        HMI_ValueStruct.Fan_speed = ui.material_preset[2].fan_speed;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_FAN) + TEMP_SET_OFFSET, ui.material_preset[2].fan_speed);
        EncoderRate.enabled = true;
        break;
  #endif
  #if ENABLED(EEPROM_SETTINGS)
      case PREHEAT_CASE_SAVE:
      { // Save PETG configuration
        const bool success = settings.save();
        HMI_AudioFeedback(success);
      }
      break;
  #endif
      default:
        break;
      }
    }
    DWIN_UpdateLCD();
  }

  /* ABS Preheat */
  void HMI_ABSPreheatSetting()
  {
    ENCODER_DiffState encoder_diffState = get_encoder_state();
    if (encoder_diffState == ENCODER_DIFF_NO)
      return;

    // Avoid flicker by updating only the previous menu
    if (encoder_diffState == ENCODER_DIFF_CW)
    {
      if (select_ABS.inc(1 + PREHEAT_CASE_TOTAL))
        Move_Highlight(1, select_ABS.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_CCW)
    {
      if (select_ABS.dec())
        Move_Highlight(-1, select_ABS.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_ENTER)
    {
      switch (select_ABS.now)
      {
      case 0: // Back
        checkkey = TemperatureID;
        select_temp.set(TEMP_CASE_ABS);
        index_temp = _MAX(MROWS, select_temp.now);
        HMI_ValueStruct.show_mode = -1;
        Draw_Temperature_Menu();
        break;
  #if HAS_HOTEND
      case PREHEAT_CASE_TEMP: // Set nozzle temperature
        checkkey = ETemp;
        HMI_ValueStruct.E_Temp = ui.material_preset[3].hotend_temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_TEMP) + TEMP_SET_OFFSET, ui.material_preset[3].hotend_temp);
        EncoderRate.enabled = true;
        break;
  #endif
  #if HAS_HEATED_BED
      case PREHEAT_CASE_BED: // Set bed temperature
        checkkey = BedTemp;
        HMI_ValueStruct.Bed_Temp = ui.material_preset[3].bed_temp;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_BED) + TEMP_SET_OFFSET, ui.material_preset[3].bed_temp);
        EncoderRate.enabled = true;
        break;
  #endif
  #if HAS_FAN
      case PREHEAT_CASE_FAN: // Set fan speed
        checkkey = FanSpeed;
        HMI_ValueStruct.Fan_speed = ui.material_preset[3].fan_speed;
        DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, VALUERANGE_X, MBASE(PREHEAT_CASE_FAN) + TEMP_SET_OFFSET, ui.material_preset[3].fan_speed);
        EncoderRate.enabled = true;
        break;
  #endif
  #if ENABLED(EEPROM_SETTINGS)
      case PREHEAT_CASE_SAVE:
      { // Save ABS configuration
        const bool success = settings.save();
        HMI_AudioFeedback(success);
      }
      break;
  #endif
      default:
        break;
      }
    }
    DWIN_UpdateLCD();
  }
#endif
#endif

/* Max Speed */
void HMI_MaxSpeed()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_speed.inc(1 + 3 + ENABLED(HAS_HOTEND)))
      Move_Highlight(1, select_speed.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_speed.dec())
      Move_Highlight(-1, select_speed.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (WITHIN(select_speed.now, 1, 4))
    {
      checkkey = MaxSpeed_value;
      HMI_flag.feedspeed_axis = AxisEnum(select_speed.now - 1);
      HMI_ValueStruct.Max_Feedspeed = planner.settings.max_feedrate_mm_s[HMI_flag.feedspeed_axis];
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 4, VALUERANGE_X, MBASE(select_speed.now) + 3, HMI_ValueStruct.Max_Feedspeed);
      EncoderRate.enabled = true;
    }
    else
    {
      // Back
      checkkey = MotionMenu;
      select_motion.now = MOTION_CASE_RATE;
      Draw_Motion_Menu();
    }
  }
  DWIN_UpdateLCD();
}

/* Max Acceleration */
void HMI_MaxAcceleration()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_acc.inc(1 + 3 + ENABLED(HAS_HOTEND)))
      Move_Highlight(1, select_acc.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_acc.dec())
      Move_Highlight(-1, select_acc.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (WITHIN(select_acc.now, 1, 4))
    {
      checkkey = MaxAcceleration_value;
      HMI_flag.acc_axis = AxisEnum(select_acc.now - 1);
      HMI_ValueStruct.Max_Acceleration = planner.settings.max_acceleration_mm_per_s2[HMI_flag.acc_axis];
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 4, VALUERANGE_X, MBASE(select_acc.now) + 3, HMI_ValueStruct.Max_Acceleration);
      EncoderRate.enabled = true;
    }
    else
    {
      // Back
      checkkey = MotionMenu;
      select_motion.now = MOTION_CASE_ACCEL;
      Draw_Motion_Menu();
    }
  }
  DWIN_UpdateLCD();
}


#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  /* Input Shaping */
  void HMI_InputShaping()
  {
    ENCODER_DiffState encoder_diffState = get_encoder_state();
    if (encoder_diffState == ENCODER_DIFF_NO)
      return;

    // Avoid flicker by updating only the previous menu
    if (encoder_diffState == ENCODER_DIFF_CW)
    {
      if (select_input_shaping.inc(INPUT_SHAPING_CASE_YZETA + 1))
        Move_Highlight(1, select_input_shaping.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_CCW)
    {
      if (select_input_shaping.dec())
        Move_Highlight(-1, select_input_shaping.now);
    }
    else if (encoder_diffState == ENCODER_DIFF_ENTER)
    {
      switch (select_input_shaping.now)
      {
      case 0: // Back
        checkkey = MotionMenu;
        select_motion.now = MOTION_CASE_INPUT_SHAPING;
        Draw_Motion_Menu();
        break;
      case INPUT_SHAPING_CASE_XFREQ:
        checkkey = InputShaping_XFreq;
        HMI_ValueStruct.InputShaping_scaled = lroundf(stepper.get_shaping_frequency(X_AXIS) * 100.0f);
        Draw_InputShaping_Value(INPUT_SHAPING_CASE_XFREQ, HMI_ValueStruct.InputShaping_scaled, true, true);
        EncoderRate.enabled = true;
        break;
      case INPUT_SHAPING_CASE_YFREQ:
        checkkey = InputShaping_YFreq;
        HMI_ValueStruct.InputShaping_scaled = lroundf(stepper.get_shaping_frequency(Y_AXIS) * 100.0f);
        Draw_InputShaping_Value(INPUT_SHAPING_CASE_YFREQ, HMI_ValueStruct.InputShaping_scaled, true, true);
        EncoderRate.enabled = true;
        break;
      case INPUT_SHAPING_CASE_XZETA:
        checkkey = InputShaping_XZeta;
        HMI_ValueStruct.InputShaping_scaled = lroundf(stepper.get_shaping_damping_ratio(X_AXIS) * 100.0f);
        Draw_InputShaping_Value(INPUT_SHAPING_CASE_XZETA, HMI_ValueStruct.InputShaping_scaled, false, true);
        EncoderRate.enabled = true;
        break;
      case INPUT_SHAPING_CASE_YZETA:
        checkkey = InputShaping_YZeta;
        HMI_ValueStruct.InputShaping_scaled = lroundf(stepper.get_shaping_damping_ratio(Y_AXIS) * 100.0f);
        Draw_InputShaping_Value(INPUT_SHAPING_CASE_YZETA, HMI_ValueStruct.InputShaping_scaled, false, true);
        EncoderRate.enabled = true;
        break;
      }
    }
    DWIN_UpdateLCD();
  }
#endif


#if ENABLED(DWIN_SKEW_MENU)
    void HMI_SkewXY_DAC()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO) return;

      EncoderRate.enabled = false;   //base step = 1 (in scaled space)
      //Edit in hundredths (2 decimal places)
      xyskew_d_ac *= 100.0f;

      if (Apply_Encoder(encoder_diffState, xyskew_d_ac)) {
        LIMIT(xyskew_d_ac, 0.0f, 50000.0f);     //0.00–500.00 in hundredths
        xyskew_d_ac /= 100.0f;                  //return to real units
        checkkey = SkewCorrection;

        //fNum=2 => send integer ×100
        DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black,3, 2, (VALUERANGE_X - 10), MBASE(1) + 3, lroundf(xyskew_d_ac * 100.0f));
        return;
      }

      xyskew_d_ac /= 100.0f;
      LIMIT(xyskew_d_ac, 0.00f, 500.00f);

      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 2, (VALUERANGE_X - 10), MBASE(1) + 3, lroundf(xyskew_d_ac * 100.0f));
    }


    void HMI_SkewXY_DBD()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO) return;

      EncoderRate.enabled = false;   

      xyskew_d_bd *= 100.0f;

      if (Apply_Encoder(encoder_diffState, xyskew_d_bd)) {
        LIMIT(xyskew_d_bd, 0.0f, 50000.0f);     
        xyskew_d_bd /= 100.0f;                  

        checkkey = SkewCorrection;

        DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black,3, 2, (VALUERANGE_X - 10), MBASE(2) + 3, lroundf(xyskew_d_bd * 100.0f));
        return;
      }


      xyskew_d_bd /= 100.0f;
      LIMIT(xyskew_d_bd, 0.00f, 500.00f);

      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 2, (VALUERANGE_X - 10), MBASE(2) + 3, lroundf(xyskew_d_bd * 100.0f));
    }


    void HMI_SkewXY_SAD()
    {
      ENCODER_DiffState encoder_diffState = Encoder_ReceiveAnalyze();
      if (encoder_diffState == ENCODER_DIFF_NO) return;

      EncoderRate.enabled = false;       


      xyskew_s_ad *= 100.0f;

      if (Apply_Encoder(encoder_diffState, xyskew_s_ad)) {
        LIMIT(xyskew_s_ad, 0.0f, 50000.0f);     
        xyskew_s_ad /= 100.0f;                 

        checkkey = SkewCorrection;

        DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black,3, 2, (VALUERANGE_X - 10), MBASE(3) + 3, lroundf(xyskew_s_ad * 100.0f));
        return;
      }

      xyskew_s_ad /= 100.0f;
      LIMIT(xyskew_s_ad, 0.00f, 500.00f);

      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 2, (VALUERANGE_X - 10), MBASE(3) + 3, lroundf(xyskew_s_ad * 100.0f));
    }
#endif  

////
/* Linear Advance */
// void HMI_LinearAdv()
// {
//   ENCODER_DiffState encoder_diffState = get_encoder_state();
//   if (encoder_diffState == ENCODER_DIFF_NO)
//     return;

//   // Avoid flicker by updating only the previous menu
//   if (encoder_diffState == ENCODER_DIFF_CW)
//   {
//     if (select_linear_adv.inc(1  + ENABLED(HAS_HOTEND)))
//       Move_Highlight(1, select_linear_adv.now);
//   }
//   else if (encoder_diffState == ENCODER_DIFF_CCW)
//   {
//     if (select_linear_adv.dec())
//       Move_Highlight(-1, select_linear_adv.now);
//   }
// else if (encoder_diffState == ENCODER_DIFF_ENTER)
// {
//   switch (select_linear_adv.now)
//   {
//   case 0: // Back
//     checkkey = MotionMenu;
//     select_motion.now = MOTION_CASE_LINADV;
//     Draw_Motion_Menu();
//     break;
//   case LINEAR_ADV_KFACTOR:
//     checkkey = LinAdv_KFactor;
//     // SERIAL_ECHOLNPGM("showMenu Val: ", planner.extruder_advance_K[0]);
//     DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 2, 3, (VALUERANGE_X - 10), MBASE(1) + 3, (planner.extruder_advance_K[0] * 1000));
//     EncoderRate.enabled = true;
//     break;

//   }
// }
//   DWIN_UpdateLCD();
// }

////

#if HAS_CLASSIC_JERK
/* Max Jerk */
void HMI_MaxJerk()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_jerk.inc(1 + 3 + ENABLED(HAS_HOTEND)))
      Move_Highlight(1, select_jerk.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_jerk.dec())
      Move_Highlight(-1, select_jerk.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (WITHIN(select_jerk.now, 1, 4))
    {
      checkkey = MaxJerk_value;
      HMI_flag.jerk_axis = AxisEnum(select_jerk.now - 1);
      HMI_ValueStruct.Max_Jerk_scaled = planner.max_jerk[HMI_flag.jerk_axis] * MINUNITMULT;
      //   TO DO
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(select_jerk.now) + 3, HMI_ValueStruct.Max_Jerk_scaled);
      EncoderRate.enabled = true;
    }
    else
    {
      // Back
      checkkey = MotionMenu;
      select_motion.now = MOTION_CASE_JERK;
      Draw_Motion_Menu();
    }
  }
  DWIN_UpdateLCD();
}
#endif // Has classic jerk

/* Step */
void HMI_Step()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;

  // Avoid flicker by updating only the previous menu
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_step.inc(1 + 3 + ENABLED(HAS_HOTEND)))
      Move_Highlight(1, select_step.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_step.dec())
      Move_Highlight(-1, select_step.now);
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (WITHIN(select_step.now, 1, 4))
    {
      checkkey = Step_value;
      HMI_flag.step_axis = AxisEnum(select_step.now - 1);
      HMI_ValueStruct.Max_Step_scaled = planner.settings.axis_steps_per_mm[HMI_flag.step_axis] * MINUNITMULT;
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, UNITFDIGITS, VALUERANGE_X, MBASE(select_step.now) + 3, HMI_ValueStruct.Max_Step_scaled);
      EncoderRate.enabled = true;
    }
    else
    {
      // Back
      checkkey = MotionMenu;
      select_motion.now = MOTION_CASE_STEPS;
      Draw_Motion_Menu();
    }
  }
  DWIN_UpdateLCD();
}

void HMI_Boot_Set() // Boot settings
{
  // SERIAL_ECHOLNPGM(" ====> HMI_Boot_Set");
  // SERIAL_ECHOLNPGM(" ----> HMI_flag.boot_step: ", HMI_flag.boot_step);
  // SERIAL_ECHOLNPGM(" ----> language: ", Set_language);
  switch (HMI_flag.boot_step)
  {
  case Set_language:
    HMI_SetLanguage(); // Set language after power on
    break;
  case Set_high:
    // Popup_Window_Height(Nozz_Start);//Jump to the height page
    // checkkey = ONE_HIGH; //Enter high logic
    // #if ANY(USE_AUTOZ_TOOL,USE_AUTOZ_TOOL_2)
    // queue.inject_P(PSTR("M8015"));

    // checkkey=POPUP_CONFIRM;
    // // Popup_window_boot(High_faild_clear);
    // // #endif
    // Popup_window_boot(Boot_undone);
    break;
  case Set_levelling:
    // checkkey=POPUP_CONFIRM;
    //   Popup_window_boot(Boot_undone);
    break;
  default:
    break;
  }
}

#if ENABLED(ADVANCED_PAUSE_FEATURE)
  static bool pause_ui_active = false, pause_resume_selected = true;
  static bool pause_option_sensor_out = false;
  static PauseMessage pause_ui_message = PAUSE_MESSAGE_STATUS;
  static bool pause_keep_thumbnail = false;

  static bool pause_sensor_out() {
    #if HAS_FILAMENT_SENSOR
      // A switch can confirm reinsertion independently of the latched event.
      // Motion sensors need extrusion to establish filament presence instead.
      #if NONE(FILAMENT_MOTION_SENSOR, FILAMENT_SWITCH_AND_MOTION)
        if (runout.enabled && runout.filament_ran_out && !active_filament_is_out()) {
          runout.reset();
          TERN_(HOST_PROMPT_SUPPORT, hostui.filament_load_prompt());
        }
      #endif
      return runout.filament_ran_out;
    #else
      return false;
    #endif
  }

  static void Draw_Pause_Options() {
    pause_option_sensor_out = pause_sensor_out();
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 185, DWIN_WIDTH - 1, 218);
    DWIN_Draw_String(false, false, font6x12, pause_resume_selected ? Color_White : Color_Yellow,
                     Color_Bg_Black, 12, 195, F("Purge more"));
    DWIN_Draw_String(false, false, font6x12, pause_resume_selected ? Color_Yellow : Color_White,
                     Color_Bg_Black, 126, 195, pause_option_sensor_out ? F("Disable sensor") : F("Resume"));
  }

  void MarlinUI::pause_show_message(const PauseMessage message, const PauseMode mode, const uint8_t extruder) {
    UNUSED(extruder);
    #if M600_PURGE_MORE_RESUMABLE
      if (mode != PAUSE_MODE_SAME) pause_mode = mode;
    #else
      UNUSED(mode);
    #endif
    if (message == PAUSE_MESSAGE_STATUS) {
      if (!pause_ui_active) return;
      pause_ui_active = false;
      if (marlin.printJobOngoing() || marlin.printingIsPaused()) {
        #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if (pause_keep_thumbnail) {
            Show_JPN_print_title();
            Goto_ThumbPrint(false);
          }
          else
        #endif
          Goto_PrintProcess();
      }
      else Goto_MainMenu();
      return;
    }
    if (!pause_ui_active) pause_keep_thumbnail = TERN0(DWIN_RENDER_THUMBNAIL, hasThumbnail);
    pause_ui_active = true;
    pause_ui_message = message;
    checkkey = AdvancedPause;
    EncoderRate.enabled = false;
    HMI_flag.Refresh_bottom_flag = false;
    if (pause_keep_thumbnail) {
      Clear_Title_Bar();
      DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 123, DWIN_WIDTH - 1, STATUS_Y - 1);
    }
    else Clear_Main_Window();
    Draw_Title(pause_ui_message == PAUSE_MESSAGE_WAITING ? F("Print paused") : F("Filament change"));
    FSTR_P text = F("Please wait...");
    switch (message) {
      case PAUSE_MESSAGE_PARKING: text = F("Parking nozzle..."); break;
      case PAUSE_MESSAGE_HEATING: text = F("Heating nozzle..."); break;
      case PAUSE_MESSAGE_UNLOAD: text = F("Unloading filament..."); break;
      case PAUSE_MESSAGE_INSERT: text = F("Insert filament"); break;
      case PAUSE_MESSAGE_WAITING: text = F("Press knob to resume"); break;
      case PAUSE_MESSAGE_LOAD: text = F("Loading filament..."); break;
      case PAUSE_MESSAGE_PURGE: text = F("Purging filament..."); break;
      case PAUSE_MESSAGE_OPTION: text = F("Purge more or resume"); break;
      case PAUSE_MESSAGE_HEAT: text = F("Press knob to reheat"); break;
      case PAUSE_MESSAGE_RESUME: text = F("Resuming print..."); break;
      default: break;
    }
    DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 12, 145, text);
    if (message == PAUSE_MESSAGE_INSERT || message == PAUSE_MESSAGE_WAITING)
      DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 170, F("Press knob to continue"));
    if (message == PAUSE_MESSAGE_OPTION) {
      pause_resume_selected = true;
      Draw_Pause_Options();
    }
    Draw_Mid_Status_Area(true);
    DWIN_UpdateLCD();
  }

  static void HMI_AdvancedPause() {
    const ENCODER_DiffState state = get_encoder_state();
    // Wait-for-user clicks are consumed by the encoder and clear the core wait.
    #if M600_PURGE_MORE_RESUMABLE
      if (pause_ui_message != PAUSE_MESSAGE_OPTION || pause_menu_response != PAUSE_RESPONSE_WAIT_FOR) return;
      const bool out = pause_sensor_out();
      if (state == ENCODER_DIFF_CW || state == ENCODER_DIFF_CCW) pause_resume_selected = !pause_resume_selected;
      if (out != pause_option_sensor_out || state == ENCODER_DIFF_CW || state == ENCODER_DIFF_CCW) {
        Draw_Pause_Options();
        DWIN_UpdateLCD();
      }
      if (state == ENCODER_DIFF_ENTER) {
        #if HAS_FILAMENT_SENSOR
          if (pause_resume_selected && out) {
            runout.enabled = false;
            runout.reset();
          }
        #endif
        pause_menu_response = pause_resume_selected ? PAUSE_RESPONSE_RESUME_PRINT : PAUSE_RESPONSE_EXTRUDE_MORE;
      }
    #else
      UNUSED(state);
    #endif
  }
#endif

void dwinInitScreen() {
  delay(800);
  SERIAL_ECHOPGM("\nDWIN handshake ");
  if (DWIN_Handshake()) SERIAL_ECHOLNPGM("ok."); else SERIAL_ECHOLNPGM("error.");
  DWIN_UpdateLCD();
  Encoder_Configuration();
  HMI_Init();
}

void HMI_Init()
{
  // SERIAL_ECHOLNPGM(">>>> HMI_Init");
  // SERIAL_ECHOLNPGM(" ----HMI_flag.boot_step: ", HMI_flag.boot_step);
  // SERIAL_ECHOLNPGM(" ----HMI_flag.language: ", HMI_flag.language);
  // SERIAL_ECHOLNPGM(" ----HMI_flag.Need_boot_flag: ", HMI_flag.Need_boot_flag);
  TERN_(SDSUPPORT, HMI_SDCardInit());
  if ((HMI_flag.language < Chinese) || (HMI_flag.language >= Language_Max)) // The language is confusing when you power on, so set it to English first.
  {
    HMI_flag.language = English;
  }
  DWIN_ICON_Not_Filter_Show(Background_ICON, Background_reset, 0, 25);
  for (uint16_t t = Background_min; t <= Background_max - Background_min; t++)
  {

    DWIN_ICON_Not_Filter_Show(Background_ICON, Background_min + t, CREALITY_LOGO_X, CREALITY_LOGO_Y);
    delay(30);
  }
  Read_Boot_Step_Value(); // Read the value of the boot step
  Read_Auto_PID_Value();

  if (HMI_flag.Need_boot_flag)
  {
    // SERIAL_ECHOLNPGM(">>>> HMI_Boot_Set");
    HMI_Boot_Set(); // Boot settings
  }
  // PRINT_LOG("HMI_flag.boot_step:", HMI_flag.boot_step, "HMI_flag.language:", HMI_flag.language);
  // PRINT_LOG("HMI_ValueStruct.Auto_PID_Value[1]:", HMI_ValueStruct.Auto_PID_Value[1], "HMI_ValueStruct.Auto_PID_Value[2]:", HMI_ValueStruct.Auto_PID_Value[2]);
}

void MarlinUI::init_lcd() { HMI_Init(); }

#if ENABLED(M9001_DRAW_PROTOCOL)
  void DWIN_HostCanvas() {
    HostPrint::clear_status();
    OctoRefresh = false;
    HMI_flag.Refresh_bottom_flag = true;
    checkkey = HostCanvas;
    DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, 0, 239, 319);
    DWIN_UpdateLCD();
  }
  void HMI_HostCanvas() {
    // Leaving this display never pauses, resumes, or cancels printer movement.
    if (get_encoder_state() == ENCODER_DIFF_ENTER) LcdDrawIO::end_fullscreen();
  }
#endif

void DWIN_Update()
{
  #if ALL(DWIN_PRINT_DONE_SOUND, SDSUPPORT)
    // Observe media completion even while Tune or another native menu is open.
    static bool sd_done_seen = false;
    if (HMI_flag.print_finish && !sd_done_seen) PrintDoneSound::start();
    sd_done_seen = HMI_flag.print_finish;
  #endif
  TERN_(DWIN_PRINT_DONE_SOUND, PrintDoneSound::tick());
  #if ENABLED(M9001_DRAW_PROTOCOL)
    if (LcdDraw::active() || checkkey == HostCanvas) { DWIN_HandleScreen(); return; }
  #endif
  TERN_(SDSUPPORT, HMI_SDCardUpdate()); // SD card update
  #if HAS_MEDIA
  if (!HMI_flag.disallow_recovery_flag)
  {
    // SD card print
    if (TERN(POWER_LOSS_RECOVERY, recovery.info.sd_printing_flag, TERN0(SDSUPPORT, card.isPrinting())))
    {
      // Rock 20210814
      Remove_card_window_check();
    }
  }
  #endif // HAS_MEDIA
  #if !HAS_FILAMENT_SENSOR
    if (!HMI_flag.disallow_recovery_flag && (HMI_flag.cloud_printing_flag || TERN0(SDSUPPORT, card.isPrinting())))
      Check_Filament_Update();
  #endif

  EachMomentUpdate(); // Status update

  DWIN_HandleScreen(); // Rotary encoder update
}

#if !HAS_FILAMENT_SENSOR
// When Marlin's runout sensor is enabled it owns M600 and M412 state.
// The legacy LCD M25 path is only a fallback without that core feature.
void Check_Filament_Update(void)
{
  static uint32_t lMs = millis();
  static uint8_t lNoMatCnt = 0;
  if ((TERN0(SDSUPPORT, card.isPrinting()) || (!HMI_flag.filement_resume_flag)) && (!temp_cutting_line_flag))
  // if(TERN0(SDSUPPORT, card.isPrinting()) && (!temp_cutting_line_flag) || !HMI_flag.filement_resume_flag)//SD card printing or cloud printing
  {
    if (millis() - lMs > 500)
    {
      lMs = millis();
      // exist material
      if (!READ(CHECKFILAMENT_PIN))
      {
        lNoMatCnt = 0;
        return;
      }
      else
      {
        // no material
        lNoMatCnt++;
      }
      // READ(CHECKFILAMENT_PIN) == 0
      if (lNoMatCnt > 6)
      {
        lNoMatCnt = 0;
        if (HMI_flag.cloud_printing_flag)
        {
          // The material outage state is hung up, the material shortage state
          HMI_flag.filement_resume_flag = true;
          SERIAL_ECHOLN("M79 S2");
          // M25: Pause the SD print in progress.
          queue.inject_P(PSTR("M25"));
          // Cloud printing suspended
          print_job_timer.pause();
        }
        else
        {
// SD card printing paused
#if ENABLED(POWER_LOSS_RECOVERY)
          if (recovery.enabled)
            recovery.save(true, false);
#endif
          // M25: Pause the SD print in progress.
          queue.inject_P(PSTR("M25"));
        }
        checkkey = Popup_Window;
        HMI_flag.cutting_line_flag = true;
        temp_cutting_line_flag = true;
        Popup_Window_Home();
      }
    }
  }
}

#endif // !HAS_FILAMENT_SENSOR

// The card monitoring
#if HAS_MEDIA
void Remove_card_window_check(void)
{
  static bool lSDCardStatus = false;
  // sd card inserted
  if (!lSDCardStatus && card.isSDCardInserted())
  {
    lSDCardStatus = card.isSDCardInserted();
  }
  else if (lSDCardStatus && !card.isSDCardInserted())
  {
    // sd card removed
    lSDCardStatus = card.isSDCardInserted();
    // remove SD card when printing
    if (TERN0(SDSUPPORT, card.isPrinting()) && (!temp_remove_card_flag))
    {
      checkkey = Popup_Window;
      HMI_flag.remove_card_flag = true;
      temp_remove_card_flag = true;
      Popup_Window_Home();
#if ENABLED(POWER_LOSS_RECOVERY)
      if (recovery.enabled)
        recovery.save(true, false);
#endif

      // M25: Pause the SD print in progress.
      queue.inject_P(PSTR("M25"));
    }
  }
  else
  {
    // refresh sd card status
    lSDCardStatus = card.isSDCardInserted();
  }
}
#endif


#if ENABLED(DWIN_PLR_MENU)
  enum PLRMenuItem : uint8_t {
    PLR_BACK, PLR_ENABLE, PLR_HEAT_BED, PLR_HEAT_NOZZLE, PLR_BED_EXTRA,
    PLR_AUTO_TEMP, PLR_ZRAISE, PLR_PURGE, PLR_SAVE_STEP, PLR_SAVE
  };
  static select_t select_plr{0};
  static uint8_t index_plr = MROWS, plr_edit_item = 0;
  static int16_t plr_edit_value = 0;

  static int16_t PLR_Menu_Value(const uint8_t item) {
    switch (item) {
      case PLR_BED_EXTRA: return plrSettings.bed_extra;
      case PLR_AUTO_TEMP: return recovery.bed_temp_threshold;
      case PLR_ZRAISE: return plrSettings.zraise_tenths;
      case PLR_PURGE: return plrSettings.purge_tenths;
      case PLR_SAVE_STEP: return plrSettings.save_z_hundredths;
      default: return 0;
    }
  }

  static int16_t PLR_Value_Max(const uint8_t item) {
    switch (item) {
      case PLR_BED_EXTRA: return 20;
      case PLR_AUTO_TEMP: return BED_MAX_TARGET;
      case PLR_ZRAISE: return 200; // 20.0 mm
      case PLR_PURGE: return 500; // 50.0 mm
      case PLR_SAVE_STEP: return 100; // 1.00 mm
      default: return 0;
    }
  }

  static void Draw_PLR_Value(const uint8_t item, const uint8_t row, const bool editing=false) {
    const uint16_t bg = editing ? Select_Color : Color_Bg_Black;
    const int16_t value = editing ? plr_edit_value : PLR_Menu_Value(item);
    if (item == PLR_ENABLE || item == PLR_HEAT_BED || item == PLR_HEAT_NOZZLE) {
      const bool on = item == PLR_ENABLE ? recovery.enabled : item == PLR_HEAT_BED ? plrSettings.heat_bed : plrSettings.heat_nozzle;
      Draw_Chkb_Line(row, on);
    }
    else if (item == PLR_ZRAISE || item == PLR_PURGE || item == PLR_SAVE_STEP)
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, bg, 2,
        item == PLR_SAVE_STEP ? 2 : 1, VALUERANGE_X, MBASE(row) + 3, value);
    else if (item == PLR_BED_EXTRA || item == PLR_AUTO_TEMP)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, bg, 3, VALUERANGE_X, MBASE(row) + 3, value);
  }

  static void Draw_PLRSettings_Menu() {
    static const char * const labels[] = {
      "Back", "Enabled", "Heat bed on boot", "Heat nozzle on boot", "Bed extra C",
      "Auto C (0=off)", "Z lift mm", "Purge mm", "Save Z step mm", "Store settings"
    };
    Clear_Main_Window();
    Draw_Title(F("Power-loss recovery"));
    const uint8_t first = index_plr - MROWS;
    for (uint8_t item = first; item <= index_plr && item <= PLR_SAVE; ++item) {
      const uint8_t row = item - first;
      if (item == PLR_BACK)
        Draw_Back_First(select_plr.now == PLR_BACK);
      else {
        Draw_Menu_Line(row, item == PLR_SAVE ? ICON_WriteEEPROM : ICON_Motion, labels[item]);
        Draw_PLR_Value(item, row);
      }
    }
    if (select_plr.now) Draw_Menu_Cursor(select_plr.now - first);
  }

  static void Goto_PLRSettings() {
    checkkey = PowerLossSettings;
    select_plr.reset();
    index_plr = MROWS;
    EncoderRate.enabled = false;
    HMI_flag.Refresh_bottom_flag = false;
    Draw_PLRSettings_Menu();
  }

  static void HMI_PLRSettings() {
    const ENCODER_DiffState state = get_encoder_state();
    if (state == ENCODER_DIFF_NO) return;
    if (state == ENCODER_DIFF_CW || state == ENCODER_DIFF_CCW) {
      const bool changed = state == ENCODER_DIFF_CW ? select_plr.inc(PLR_SAVE + 1) : select_plr.dec();
      if (changed) {
        if (select_plr.now > index_plr || select_plr.now < index_plr - MROWS) {
          index_plr = select_plr.now > index_plr ? select_plr.now : select_plr.now + MROWS;
          Draw_PLRSettings_Menu();
        }
        else
          Move_Highlight(state == ENCODER_DIFF_CW ? 1 : -1, select_plr.now + MROWS - index_plr);
      }
    }
    else if (state == ENCODER_DIFF_ENTER) {
      const uint8_t item = select_plr.now;
      switch (item) {
        case PLR_BACK:
          checkkey = Control;
          select_control.set(CONTROL_CASE_PLR);
          index_control = _MAX(uint8_t(MROWS), uint8_t(CONTROL_CASE_PLR));
          Draw_Control_Menu();
          break;
        case PLR_ENABLE:
          recovery.enable(!recovery.enabled);
          Draw_PLR_Value(item, item + MROWS - index_plr);
          break;
        case PLR_HEAT_BED:
          plrSettings.heat_bed = !plrSettings.heat_bed;
          Draw_PLR_Value(item, item + MROWS - index_plr);
          break;
        case PLR_HEAT_NOZZLE:
          plrSettings.heat_nozzle = !plrSettings.heat_nozzle;
          Draw_PLR_Value(item, item + MROWS - index_plr);
          break;
        case PLR_SAVE:
          HMI_AudioFeedback(settings.save());
          break;
        default:
          plr_edit_item = item;
          plr_edit_value = PLR_Menu_Value(item);
          checkkey = PowerLossValue;
          EncoderRate.enabled = true;
          Draw_PLR_Value(item, item + MROWS - index_plr, true);
          break;
      }
    }
    DWIN_UpdateLCD();
  }

  static void HMI_PLRValue() {
    const ENCODER_DiffState state = Encoder_ReceiveAnalyze();
    if (state == ENCODER_DIFF_NO) return;
    // Acceleration is bounded before applying it to the scaled integer value.
    if (state == ENCODER_DIFF_CW || state == ENCODER_DIFF_CCW) {
      const int32_t step = constrain(EncoderRate.encoderMoveValue, 1, 100);
      const int32_t next = int32_t(plr_edit_value) + (state == ENCODER_DIFF_CW ? step : -step);
      plr_edit_value = constrain(next, plr_edit_item == PLR_SAVE_STEP ? 1 : 0, PLR_Value_Max(plr_edit_item));
    }
    else if (state == ENCODER_DIFF_ENTER) {
      switch (plr_edit_item) {
        case PLR_BED_EXTRA: plrSettings.bed_extra = plr_edit_value; break;
        case PLR_AUTO_TEMP: recovery.bed_temp_threshold = plr_edit_value; break;
        case PLR_ZRAISE: plrSettings.zraise_tenths = plr_edit_value; break;
        case PLR_PURGE: plrSettings.purge_tenths = plr_edit_value; break;
        case PLR_SAVE_STEP: plrSettings.save_z_hundredths = plr_edit_value; break;
      }
      EncoderRate.enabled = false;
      checkkey = PowerLossSettings;
    }
    Draw_PLR_Value(plr_edit_item, plr_edit_item + MROWS - index_plr, checkkey == PowerLossValue);
    DWIN_UpdateLCD();
  }
#endif

#if ENABLED(POWER_LOSS_RECOVERY)
  static void Draw_PLR_Selection(const bool resume) {
    HMI_flag.select_flag = resume;
    const uint16_t cancel_color = resume ? Color_Bg_Window : Select_Color,
                   resume_color = resume ? Select_Color : Color_Bg_Window;
    #if ENABLED(DWIN_CREALITY_480_LCD)
      DWIN_Draw_Rectangle(0, cancel_color, 25, 306, 126, 345);
      DWIN_Draw_Rectangle(0, cancel_color, 24, 305, 127, 346);
      DWIN_Draw_Rectangle(0, resume_color, 145, 306, 246, 345);
      DWIN_Draw_Rectangle(0, resume_color, 144, 305, 247, 346);
    #elif ENABLED(DWIN_CREALITY_320_LCD)
      DWIN_Draw_Rectangle(0, cancel_color, 25, 195, 108, 226);
      DWIN_Draw_Rectangle(0, cancel_color, 24, 194, 109, 227);
      DWIN_Draw_Rectangle(0, resume_color, 132, 195, 214, 226);
      DWIN_Draw_Rectangle(0, resume_color, 131, 194, 215, 227);
    #endif
  }

  static void Goto_PowerLossRecovery() {
    recovery.ui_flag_resume = false;
    checkkey = PowerLossResume;
    EncoderRate.enabled = false;
    HMI_flag.Refresh_bottom_flag = false;
    Popup_Window_Resume();
    Draw_PLR_Selection(true);

    // Resolve the saved absolute path, including files in nested folders.
    MediaFile *dir = nullptr;
    const char *name = card.diveToFile(true, dir, recovery.info.sd_filename);
    if (name) {
      card.selectFileByName(name);
      name = card.longest_filename();
    }
    else
      name = recovery.info.sd_filename;
    char label[MENU_CHAR_LIMIT + 1];
    strncpy(label, name, MENU_CHAR_LIMIT);
    label[MENU_CHAR_LIMIT] = '\0';
    const uint16_t x = (DWIN_WIDTH - strlen(label) * MENU_CHR_W) / 2;
    DWIN_Draw_String(false, true, font8x16, Popup_Text_Color, Color_Bg_Window, x,
      TERN(DWIN_CREALITY_480_LCD, 252, 152), label);
    DWIN_UpdateLCD();
  }

  static void HMI_PowerLossRecovery() {
    const ENCODER_DiffState state = get_encoder_state();
    if (state == ENCODER_DIFF_NO) return;
    if (state == ENCODER_DIFF_ENTER) {
      if (!HMI_flag.select_flag) {
        recovery.cancel();
        select_page.reset();
        Goto_MainMenu();
      }
      else if (card.isMounted() && recovery.valid()) {
        queue.inject(F("M1000"));
        DWIN_PowerLossResume();
      }
    }
    else
      Draw_PLR_Selection(state == ENCODER_DIFF_CW);
    DWIN_UpdateLCD();
  }

  void DWIN_PowerLossResume() {
    recovery.ui_flag_resume = false;
    hasThumbnail = false;
    dwin_abort_flag = false;
    HMI_flag.done_confirm_flag = HMI_flag.print_finish = false;
    HMI_flag.disallow_recovery_flag = false;
    select_print.reset();
    HMI_ValueStruct.show_mode = 0;
    if (checkkey != PrintProcess) Goto_PrintProcess();
  }
#endif

void EachMomentUpdate()
{
  TERN_(PREHEAT_ALERT, Preheat_alert());
  #if ENABLED(M9001_DRAW_PROTOCOL)
    HostPrint::update_title();
    HostPrint::update_finish();
    if (OctoRefresh && checkkey == ThumbPrint) HostPrint::refresh();
  #endif
    static bool heat_dir = false, heat_dir_bed = false, high_dir = false;
  static uint8_t heat_index = BG_NOZZLE_MIN, bed_heat_index = BG_BED_MIN;
  static millis_t next_var_update_ms = 0, next_rts_update_ms = 0, next_heat_flash_ms = 0, next_heat_bed_flash_ms = 0, next_high_ms = 0, next_move_file_name_ms = 0;
  const millis_t ms = millis();
  if (ELAPSED(ms, next_var_update_ms))
  {
    next_var_update_ms = ms + DWIN_VAR_UPDATE_INTERVAL;

    #if ENABLED(OCTOPRINT_PLUGIN)
      // Update LCD when using OctoPrint
      if (serial_connection_active && OctoRefresh && TERN1(ADVANCED_PAUSE_FEATURE, checkkey != AdvancedPause))
        DWIN_OctoUpdate();
    #endif

    if (!HMI_flag.Refresh_bottom_flag)
    {
      update_middle_variable();
      // update_variable(); //The bottom parameter is refreshed only when the flag bit is 0
    }
  }
  #if HAS_MEDIA
  if (checkkey == PrintProcess) // Dynamically display the file name being printed during printing
  {
    if (strlen(print_name) > 30)
    {
      if (ELAPSED(ms, next_move_file_name_ms))
      {
        next_move_file_name_ms = ms + DWIN_VAR_UPDATE_INTERVAL;
        memcpy(current_file_name, print_name + left_move_index, 30);
        // DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 0, FIEL_NAME_Y, current_file_name);
        DWIN_Draw_Rectangle(1, Color_Bg_Black, 0, FIEL_NAME_Y, DWIN_WIDTH - 1, FIEL_NAME_Y + 20);
        DWIN_Draw_String(false, false, font8x16, Color_White, Color_Bg_Black, 0, FIEL_NAME_Y, current_file_name);
        left_move_index++;
        if (left_move_index >= (print_len_name - 30))
          left_move_index = 0;
      }
    }
  }

  #endif // HAS_MEDIA
  if (thermalManager.degTargetHotend(0) > 0) // Nozzle heating animation processing
  {
    if (ELAPSED(ms, next_heat_flash_ms))
    {
      next_heat_flash_ms = ms + HEAT_ANIMATION_FLASH;
      if (!heat_dir)
      {
        heat_index++;
        if ((heat_index) == BG_NOZZLE_MAX)
          heat_dir = true;
      }
      else
      {
        heat_index--;
        if ((heat_index) == BG_NOZZLE_MIN)
          heat_dir = false;
      }
      if (!HMI_flag.Refresh_bottom_flag)
        DWIN_ICON_Show(Background_ICON, heat_index, ICON_NOZZ_X, ICON_NOZZ_Y);
    }
  }
  if (thermalManager.degTargetBed() > 0) // Heating bed heating animation processing
  {
    if (ELAPSED(ms, next_heat_bed_flash_ms))
    {
      next_heat_bed_flash_ms = ms + HEAT_ANIMATION_FLASH;
      if (!heat_dir_bed)
      {
        bed_heat_index++;
        if ((bed_heat_index) == BG_BED_MAX)
          heat_dir_bed = true;
      }
      else
      {
        bed_heat_index--;
        if ((bed_heat_index) == BG_BED_MIN)
          heat_dir_bed = false;
      }
      if (!HMI_flag.Refresh_bottom_flag)
        DWIN_ICON_Show(Background_ICON, bed_heat_index, ICON_BED_X, ICON_BED_Y);
    }
  }
  if ((HMI_flag.High_Status > Nozz_Start) && (HMI_flag.High_Status < Nozz_Finish)) // Dynamically displays the status during the height adjustment process, updated once every 1 second
  {
    if (ELAPSED(ms, next_high_ms) && (checkkey == ONE_HIGH))
    {
      next_high_ms = ms + DWIN_VAR_UPDATE_INTERVAL;
      if (!high_dir)
      {
        high_dir = true;
        switch (HMI_flag.High_Status)
        {
        case Nozz_Hot:
          DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HEAT_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y); // Nozzle not heated icon
          break;
        case Nozz_Clear:
          DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_CLEAR_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE); // Nozzle dirty icon
          break;
        case Nozz_Hight:
          DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HIGH_HOT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE + ICON_Y_SPACE); // Nozzle not aligned icon
          break;
        default:
          break;
        }
      }
      else
      {
        high_dir = false;
        switch (HMI_flag.High_Status)
        {
        case Nozz_Hot:
          DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HEAT, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y); // Nozzle heating unfinished icon
          break;
        case Nozz_Clear:
          DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_CLEAR, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE); // Nozzle cleaning icon
          break;
        case Nozz_Hight:
          DWIN_ICON_Not_Filter_Show(ICON, ICON_NOZZLE_HIGH, ICON_NOZZ_HOT_X, ICON_NOZZ_HOT_Y + ICON_Y_SPACE + ICON_Y_SPACE); // Nozzle to height icon
          break;
        default:
          break;
        }
      }
    }
  }
  if (PENDING(ms, next_rts_update_ms))
    return;
  next_rts_update_ms = ms + DWIN_SCROLL_UPDATE_INTERVAL;

  
  #if ENABLED(DWIN_RENDER_THUMBNAIL)
    if (checkkey == PrintProcess || checkkey == ThumbPrint)
  #else
    if (checkkey == PrintProcess)
  #endif
  {
    if(!OctoRefresh){ 
      // if print done
      if (HMI_flag.print_finish && !HMI_flag.done_confirm_flag)
      {
        HMI_flag.print_finish = false;
        HMI_flag.done_confirm_flag = true;
      
        // New display needs to be placed at the bottom and needs to be cleared
        DWIN_Draw_Rectangle(1, Color_Bg_Black, CLEAR_50_X, CLEAR_50_Y, DWIN_WIDTH - 1, STATUS_Y - 1);
        Clear_Title_Bar();                   // clear title
        HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
        TERN_(POWER_LOSS_RECOVERY, recovery.cancel());

        planner.finish_and_disable();

        // show percent bar and value
        // rock_20211122

        ui.set_progress_done();
        ui.reset_remaining_time();
        ui.total_time_reset();
        
        // Show remaining time
        Draw_Print_ProgressRemain();
        Draw_Print_ProgressBar();

        #if ENABLED(DWIN_RENDER_THUMBNAIL)
          Draw_Layer_Number();
        #endif
  #if ENABLED(DWIN_CREALITY_480_LCD)
        // show print done confirm
        if (HMI_flag.language < Language_Max) // Rock 20211120
        {
          DWIN_ICON_Show(HMI_flag.language, LANGUAGE_LEVEL_FINISH, TITLE_X, TITLE_Y);
          DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, 72, 302 - 19);
        }

  #elif ENABLED(DWIN_CREALITY_320_LCD)
        // show print done confirm
        if (HMI_flag.language < Language_Max) // Rock 20211120
        {
          DWIN_ICON_Show(HMI_flag.language, LANGUAGE_LEVEL_FINISH, TITLE_X, TITLE_Y);
          DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, OK_BUTTON_X, OK_BUTTON_Y);
        }
  #endif
      }
      else if (HMI_flag.pause_flag != marlin.printingIsPaused())
      {
        // print status update
        HMI_flag.pause_flag = marlin.printingIsPaused();
        if (!HMI_flag.filement_resume_flag)
        {
          if (HMI_flag.pause_flag)
          {
            // DWIN_ICON_Show(HMI_flag.language ,LANGUAGE_Pausing, TITLE_X, TITLE_Y);
            Show_JPN_pause_title(); // Rock 20211118
            ICON_Continue();
          }
          else
          {
            // DWIN_ICON_Show(HMI_flag.language ,LANGUAGE_Printing, TITLE_X, TITLE_Y);
            Show_JPN_print_title();
            ICON_Pause();
          }
        }
      }
    }
  }

  // pause after homing
  if (HMI_flag.pause_action && marlin.printingIsPaused() && !planner.has_blocks_queued())
  {
    if (!HMI_flag.cutting_line_flag)
    {

#if ENABLED(PAUSE_HEAT)
      TERN_(HAS_HOTEND, resume_hotend_temp = thermalManager.degTargetHotend(0));
      TERN_(HAS_HEATED_BED, resume_bed_temp = thermalManager.degTargetBed());
      // rock_20210724 Test department request pause still heating
      // thermalManager.disable_all_heaters();
#endif
      RUN_AND_WAIT_GCODE_CMD("G1 F1200 X0 Y0", true);
      // queue.inject_P(PSTR("G1 F1200 X0 Y0"));
      HMI_flag.pause_action = false;
    }
  }
  // Whether online printing is paused
  if (HMI_flag.online_pause_flag && marlin.printingIsPaused() && !planner.has_blocks_queued())
  {
    HMI_flag.online_pause_flag = false;
    queue.inject_P(PSTR("G1 F1200 X0 Y0"));
  }

  // cutting after homing
  if (HMI_flag.remove_card_flag && marlin.printingIsPaused() && !planner.has_blocks_queued())
  {
// HMI_flag.remove_card_flag = false;
#if ENABLED(PAUSE_HEAT)
    TERN_(HAS_HOTEND, resume_hotend_temp = thermalManager.degTargetHotend(0));
    TERN_(HAS_HEATED_BED, resume_bed_temp = thermalManager.degTargetBed());

// rock_20210724 The testing department asked for a pause and it is still heating.
// thermalManager.disable_all_heaters();
#endif
    queue.inject_P(PSTR("G1 F1200 X0 Y0"));
    // check filament resume
    if (checkkey == Popup_Window)
    {
      checkkey = Remove_card_window;
      Popup_window_Remove_card();
    }
  }

  // cutting after homing  || HMI_flag.cloud_printing_flag
  if (HMI_flag.cutting_line_flag && marlin.printingIsPaused() && (!planner.has_blocks_queued() || HMI_flag.filement_resume_flag))
  {
    // Prevent hmi flag.filement resume flag from being set to 1 and continue to wait for the planner to be empty.
    if (!planner.has_blocks_queued())
    {
      HMI_flag.cutting_line_flag = false;
#if ENABLED(PAUSE_HEAT)
      TERN_(HAS_HOTEND, resume_hotend_temp = thermalManager.degTargetHotend(0));
      TERN_(HAS_HEATED_BED, resume_bed_temp = thermalManager.degTargetBed());
#endif
      // rock_20211104 WIFI box will send back zero command
      queue.inject_P(PSTR("G1 F1200 X0 Y0"));
      // check filament resume
      if (checkkey == Popup_Window)
      {
        checkkey = Filament_window;
        Popup_window_Filament();
        // Disable receiving gcode instructions
        HMI_flag.disable_queued_cmd = true;
        // Rock 20210917
        HMI_flag.select_flag = true;
      }
    }
  }

  // Cloud Printing Status Update

  #if ENABLED(DWIN_RENDER_THUMBNAIL)
    if (HMI_flag.cloud_printing_flag && (checkkey == PrintProcess  || checkkey == ThumbPrint) && !HMI_flag.filement_resume_flag)
  #else
    if (HMI_flag.cloud_printing_flag && (checkkey == PrintProcess) && !HMI_flag.filement_resume_flag)
  #endif  
  {
    if(!OctoRefresh){
      static uint16_t last_Printtime = 0;
      static uint16_t last_card_percent = 0;
      static bool flag = 0;
      duration_t elapsed = print_job_timer.duration(); // print timer
      const uint16_t min = (elapsed.value % 3600) / 60;
      // Update progress bar
      ui.set_progress(Cloud_Progress_Bar * PROGRESS_SCALE);

      const uint16_t progress = ui.get_progress_permyriad();
      if (last_card_percent != progress) // Update app progress bar
      {
        last_card_percent = progress;
        Draw_Print_ProgressBar();
        Draw_Print_ProgressRemain();
        #if ENABLED(DWIN_RENDER_THUMBNAIL)
          Draw_Layer_Number();
        #endif
      }
      // Update printing time
      if (last_Printtime != min)
      { // 1 minute update
        // SERIAL_ECHOLNPGM(" elapsed.value=: ", elapsed.value);
        last_Printtime = min;
        Draw_Print_ProgressElapsed();
      }
      if (progress <= 1 && !flag)
      {
        flag = true;
      }
    }
  }

  #if ENABLED(DWIN_RENDER_THUMBNAIL)
    if (TERN0(SDSUPPORT, card.isPrinting()) && (checkkey == PrintProcess || checkkey == ThumbPrint))
  #else
    if (TERN0(SDSUPPORT, card.isPrinting()) && (checkkey == PrintProcess))
  #endif
  {
    if(!OctoRefresh){
      // print process
      const uint16_t progress = ui.get_progress_permyriad();
      // const uint16_t card_pct = card.permyriadDone();
      // Card percent=card.percent done();
      static uint16_t last_cardpercentValue = (100 * PROGRESS_SCALE) + 1;
      if (last_cardpercentValue != progress)
      {
        // print percent
        last_cardpercentValue = progress;
        if (progress)
        {
          // _card_percent = card_pct;
          Draw_Print_ProgressBar();
          #if ENABLED(DWIN_RENDER_THUMBNAIL)
            Draw_Layer_Number();
          #endif
        }
      }

      duration_t elapsed = print_job_timer.duration(); // print timer

      // Print time so far
      static uint16_t last_Printtime = 0;
      const uint16_t min = (elapsed.value % 3600) / 60;
      if (last_Printtime != min)
      { // 1 minute update
        last_Printtime = min;
        Draw_Print_ProgressElapsed();
      }

      // Estimate remaining time every 20 seconds
      static millis_t next_remain_time_update = 0;
      if (ELAPSED(ms, next_remain_time_update))
      {
        next_remain_time_update += DWIN_REMAIN_TIME_UPDATE_INTERVAL;
        Draw_Print_ProgressRemain();
      }
    }
  }
  else if (dwin_abort_flag && !HMI_flag.home_flag)
  {
    // Print Stop
    dwin_abort_flag = false;
    HMI_ValueStruct.print_speed = motion.feedrate_percentage = 100;
    dwin_zoffset = BABY_Z_VAR;
    select_page.set(0);
    Goto_MainMenu(); // Rock 20210831
  }
#if ENABLED(POWER_LOSS_RECOVERY)
  else if (DWIN_lcd_sd_status && recovery.ui_flag_resume)
    Goto_PowerLossRecovery();
#endif
  if (HMI_flag.Pressure_Height_end) // Complete high level with one click
  {
    // SERIAL_ECHOLNPGM("### Seems we come from M8015 to BedLevel ###");
    HMI_flag.Pressure_Height_end = false;
    HMI_flag.local_leveling_flag = true;
    checkkey = Leveling;
    //  Hmi leveling();
    Popup_Window_Leveling();
    // DWIN_UpdateLCD();
    // pressure test height to obtain the Z offset value
    // queue.inject_P(PSTR("G28\nG29"));
    queue.inject_P(PSTR("G29"));
    // queue.inject_P(PSTR("M8015"));
    // Popup_Window_Home();
  }
  // DWIN_UpdateLCD(); //Delete by Xiaoliang——20230207
  hal.watchdog_refresh();
}

#if HAS_MEDIA
void Show_G_Pic(void)
{
  static bool flag = false;
  uint8_t index_show_pic = select_show_pic.now;
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
#if ENABLED(USER_LEVEL_CHECK)
    if (select_show_pic.inc(3))
    {
      Draw_Show_G_Select_Highlight(false);
    }
#else
    if (select_show_pic.inc(3))
    {
      if (select_show_pic.now == 0)
        select_show_pic.now = 1;
      Draw_Show_G_Select_Highlight(false);
    }
#endif
    index_show_pic = select_show_pic.now;
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
#if ENABLED(USER_LEVEL_CHECK)
    if (select_show_pic.dec())
    {
      // If( 1==select show pic.now)select show pic.now=2;
    }
#else
    if (select_show_pic.dec())
    {
      if (select_show_pic.now == 0)
        select_show_pic.now = 1;
    }
#endif
    Draw_Show_G_Select_Highlight(true);
    index_show_pic = select_show_pic.now;
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    // The file to act on is the one Goto_FilePreview() stashed in my_short_fn.
    // Don't re-derive it from select_file.now: One Click Print reaches this
    // dialog without ever going through the file list, so that index is stale.
    index_show_pic = select_show_pic.now;
    switch (index_show_pic)
    {
    case 2:
      // Reset highlight for next entry
      if (card.isSDCardInserted()) // Have a card
      {
#if ENABLED(USER_LEVEL_CHECK) // Using the leveling calibration function
        if (HMI_flag.Level_check_flag && (!TERN0(SDSUPPORT, card.isPrinting())))
        {
          // Popup window home();
          HMI_flag.Level_check_start_flag = true; // Leveling calibration start mark position 1
          HMI_flag.Need_g29_flag = false;
          bool level_check_ok = G29_small();
          if (level_check_ok) {
            if (HMI_flag.Need_g29_flag) {
              HMI_flag.G29_level_not_normal = false;
              RUN_AND_WAIT_GCODE_CMD("G29", 1);
              HMI_flag.Need_g29_flag = false;
              level_check_ok = !HMI_flag.G29_level_not_normal;
            }
            else
              RUN_AND_WAIT_GCODE_CMD(G28_STR, 1);
          }
          if (!level_check_ok || !marlin.isRunning() || !motion.all_axes_trusted()) {
            HMI_flag.Level_check_start_flag = false;
            DWIN_CalibrationFailed();
            return; // Never queue the SD print after a probe failure.
          }
          HMI_flag.Level_check_start_flag = false; // Leveling calibration start flag cleared
        }
#endif
        select_print.reset();
        select_file.reset();
        // Start choice and print SD file
        HMI_flag.heat_flag = true;
        HMI_flag.done_confirm_flag = HMI_flag.print_finish = false;
        TERN_(DWIN_PRINT_DONE_SOUND, PrintDoneSound::cancel());
        HMI_ValueStruct.show_mode = 0;
        // Rock 20210819
        TERN_(POWER_LOSS_RECOVERY, recovery.info.sd_printing_flag = true);

        card.openAndPrintFile(my_short_fn);

        #if ENABLED(DWIN_RENDER_THUMBNAIL)
          if(hasThumbnail){
            Goto_ThumbPrint();
          }else{
            Goto_PrintProcess();
          }  
        #else
          Goto_PrintProcess();
        #endif


      }
      else
      {
        checkkey = SelectFile;
        Draw_Print_File_Menu();
      }
      break;
    case 1:
      checkkey = SelectFile;
      Draw_Print_File_Menu();
      break;
#if ENABLED(USER_LEVEL_CHECK) // Using the leveling calibration function
    case 0:
      if (!flag)
      {
        DWIN_ICON_Show(ICON, ICON_LEVEL_CALIBRATION_ON, ICON_ON_OFF_X, ICON_ON_OFF_Y);
        HMI_flag.Level_check_flag = true;
        flag = (!flag);
      }
      else
      {
        flag = (!flag);
        DWIN_ICON_Show(ICON, ICON_LEVEL_CALIBRATION_OFF, ICON_ON_OFF_X, ICON_ON_OFF_Y);
        HMI_flag.Level_check_flag = false;
      }

      break;
#endif
    default:

      break;
    }
  }
  DWIN_UpdateLCD();
}
#endif


void Draw_Select_language()
{
  uint8_t i;
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Title_Language, TITLE_X, TITLE_Y);
  Draw_Back_First();
  // index_select = 0;
  for (i = 0; i < 7; i++)
  {
#if ENABLED(DWIN_CREALITY_480_LCD)
    Draw_Language_Icon_AND_Word(i, 92 + i * 52);
    DWIN_Draw_Line(Line_Color, 16, 136 + i * 52 + i, BLUELINE_X, 136 + i * 52 + i);
#elif ENABLED(DWIN_CREALITY_320_LCD)
    Draw_Language_Icon_AND_Word(i, 66 + i * 36);
    DWIN_Draw_Line(Line_Color, 16, 93 + i * 36 + i, BLUELINE_X, 93 + i * 36 + i);
#endif
  }
}

void Draw_Poweron_Select_language()
{
  uint8_t i;
  Clear_Main_Window();
  HMI_flag.Refresh_bottom_flag = true; // Flag does not refresh bottom parameters
  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Title_Language, TITLE_X, TITLE_Y);
  // Draw menu cursor(0);
  Draw_laguage_Cursor(0);
  index_select = 0;
  DWIN_ICON_Show(ICON, ICON_Word_CN, FIRST_X, FIRST_Y);
  DWIN_ICON_Show(ICON, ICON_Word_CN + 1, FIRST_X, FIRST_Y + WORD_INTERVAL);
  DWIN_ICON_Show(ICON, ICON_Word_CN + 2, FIRST_X, FIRST_Y + 2 * WORD_INTERVAL);
  DWIN_ICON_Show(ICON, ICON_Word_CN + 3, FIRST_X, FIRST_Y + 3 * WORD_INTERVAL);
  DWIN_ICON_Show(ICON, ICON_Word_CN + 4, FIRST_X, FIRST_Y + 4 * WORD_INTERVAL);
  DWIN_ICON_Show(ICON, ICON_Word_CN + 5, FIRST_X, FIRST_Y + 5 * WORD_INTERVAL);
  DWIN_ICON_Show(ICON, ICON_Word_CN + 6, FIRST_X, FIRST_Y + 6 * WORD_INTERVAL);
  for (i = 0; i < 7; i++)
  {
#if ENABLED(DWIN_CREALITY_480_LCD)
#elif ENABLED(DWIN_CREALITY_320_LCD)
    // Draw_Language_Icon_AND_Word(i, FIRST_Y + i *WORD_INTERVAL);
    // DWIN_ICON_Show(ICON, ICON_Word_CN+i, FIRST_X, FIRST_Y+i*WORD_INTERVAL);
    DWIN_Draw_Line(Line_Color, LINE_START_X, LINE_START_Y + i * LINE_INTERVAL, LINE_END_X, LINE_END_Y + i * LINE_INTERVAL);
    delay(2);
#endif
  }
}

void HMI_Poweron_Select_language()
{

  reset_flag=true;

  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_language.inc(LANGUAGE_TOTAL))
    {
      if (select_language.now > (MROWS + 1) && select_language.now > index_language)
      {
        index_language = select_language.now;
        // Scroll up and draw a blank bottom line
        // Scroll_Menu_Full(DWIN_SCROLL_UP);
        Scroll_Menu_Language(DWIN_SCROLL_UP);
// Show new icons
// Draw_Menu_Icon(MROWS, ICON_FLAG_CN + index_language);
#if ENABLED(DWIN_CREALITY_480_LCD)
        DWIN_ICON_Show(ICON, ICON_Word_CN + index_language, 25, MBASE(MROWS) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_ICON_Show(ICON, ICON_Word_CN + 6, FIRST_X, FIRST_Y + 6 * WORD_INTERVAL);
        DWIN_ICON_Show(ICON, ICON_Word_CN + index_language, FIRST_X, WORD_INTERVAL * (MROWS + 1) + FIRST_Y);
#endif
      }
      else
      {
        Move_Highlight_Lguage(1, select_language.now + MROWS + 1 - index_language);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_language.dec())
    {
      if (select_language.now < index_language - (MROWS + 1))
      {
        index_language--;
        Scroll_Menu_Language(DWIN_SCROLL_DOWN);
#if ENABLED(DWIN_CREALITY_480_LCD)
        DWIN_ICON_Show(ICON, ICON_Word_CN + select_language.now - 1, 25, MBASE(0) + JPN_OFFSET);
#elif ENABLED(DWIN_CREALITY_320_LCD)
        DWIN_ICON_Show(ICON, ICON_Word_CN + select_language.now, FIRST_X, WORD_INTERVAL * (0) + FIRST_Y);
#endif
      }
      else
      {
        Move_Highlight_Lguage(-1, select_language.now + MROWS + 1 - index_language);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    switch (select_language.now)
    {
    case 0: // Back
      HMI_flag.language = Chinese;
      break;
    case 1: // Back
      HMI_flag.language = English;
      break;
    case 2: // Back
      HMI_flag.language = German;
      break;
    case 3: // Back
      HMI_flag.language = Russian;
      break;
    case 4: // Back
      HMI_flag.language = French;
      break;
    case 5: // Back
      HMI_flag.language = Turkish;
      break;
    case 6: // Back
      HMI_flag.language = Spanish;
      break;
    case 7: // Back
      HMI_flag.language = Italian;
      break;
    case 8: // Back
      HMI_flag.language = Portuguese;
      break;
    case 9: // Back
      HMI_flag.language = Japanese;
      break;
    case 10: // Back
      HMI_flag.language = Korean;
      break;
    default:
    {
      HMI_flag.language = English;
    }
    break;
    }
#if ENABLED(EEPROM_SETTINGS) && ENABLED(IIC_BL24CXX_EEPROM)
    // SERIAL_ECHOLNPGM("EEPROM set language id:", HMI_flag.language);
    BL24CXX::write(DWIN_LANGUAGE_EEPROM_ADDRESS, (uint8_t *)&HMI_flag.language, sizeof(HMI_flag.language));
#endif
    // Serial echolnpair("set language id:",set language id);
    checkkey = POPUP_CONFIRM;
    Popup_window_boot(Clear_nozz_bed);
  }
  // Dwin update lcd();
}

void DWIN_HandleScreen()
{
  // static millis_t timeout_ms = 0;
  // millis_t ms = millis();
  // if(ELAPSED(ms, timeout_ms))
  // {
  //   timeout_ms = ms + 1000;
  //   SERIAL_ECHOLNPGM("checkkey:", checkkey);
  // }
  // static uint8_t prev_checkkey = 0;
  // if(prev_checkkey != checkkey)
  // {
  //   SERIAL_ECHOLNPGM("prev_checkkey:", prev_checkkey, ", checkkey:", checkkey);
  //   prev_checkkey = checkkey;
  // }
  TERN_(M9001_DRAW_PROTOCOL, HostBrowser::leave_if_hidden());
  switch (checkkey)
  {
  #if ENABLED(M9001_DRAW_PROTOCOL)
    case HostCanvas:
      HMI_HostCanvas();
      break;
  #endif
  #if ENABLED(ADVANCED_PAUSE_FEATURE)
    case AdvancedPause:
      HMI_AdvancedPause();
      break;
  #endif
  case MainMenu:
    HMI_MainMenu();
    break;
  case SelectFile:
    HMI_SelectFile();
    break;
  case Prepare:
    HMI_Prepare();
    break;
  case Control:
    HMI_Control();
    break;
#if ENABLED(POWER_LOSS_RECOVERY)
  case PowerLossResume:
    HMI_PowerLossRecovery();
    break;
#endif
#if ENABLED(DWIN_PLR_MENU)
  case PowerLossSettings:
    HMI_PLRSettings();
    break;
  case PowerLossValue:
    HMI_PLRValue();
    break;
#endif
#if ENABLED(BED_LEVEL_VISUALIZER)
  case BedLevelView:
    HMI_BedLevelVisualizer();
    break;
#endif
  case Level:
    HMI_Level_Menu();
    break;  
  case Leveling:
#if ENABLED(SHOW_GRID_VALUES) // If you need to display the leveling grid value display
    HMI_Leveling();
#endif
    break;
#if ENABLED(SHOW_GRID_VALUES) // If you need to display the leveling grid value display
  case Level_Value_Edit:
    HMI_Leveling_Edit();
    break;
  case Change_Level_Value:
    HMI_Levling_Change();
    break;
#endif
  case PrintProcess:
    HMI_Printing();
    break;
  case Print_window:
    HMI_PauseOrStop();
    break;
  case AxisMove:
    HMI_AxisMove();
    break;
#if ENABLED(DWIN_RENDER_THUMBNAIL)
  case ThumbPrint:
    HMI_ThumbPrint();
    break;
  case ThumbTune:
    HMI_ThumbTune();
    break; 
   case ThumbPrintSpeed:
    HMI_PrintSpeed();
    break;
  case ThumbETemp:
    HMI_ETemp();
    break;
  case ThumbEFlow:
    HMI_EFlow();
    break;    
  case ThumbBedTemp:
    HMI_BedTemp();
    break;
  case ThumbFanSpeed:
    HMI_FanSpeed();
    break;
  case ThumbHomeoffset:
    HMI_Zoffset();
    break;
  case ThumbPrint_window:
    HMI_PauseOrStop();
    break;
  // case ThumbFinish:
  //   HMI_ThumbFinish();
  //   break;  
#endif  

#if ENABLED(HAS_CHECKFILAMENT)
  case Filament_window:
    HMI_Filament();
    break;
#endif
  case Remove_card_window:
    TERN_(SDSUPPORT, HMI_Remove_card());
    break;
  case TemperatureID:
    HMI_Temperature();
    break;
  case MotionMenu:
    HMI_Motion();
    break;
  case AdvSet:
    HMI_AdvSet();
    break;
#if HAS_HOME_OFFSET
  case HomeOff:
    HMI_HomeOff();
    break;
  case HomeOffX:
    HMI_HomeOffX();
    break;
  case HomeOffY:
    HMI_HomeOffY();
    break;
  case HomeOffZ:
    HMI_HomeOffZ();
    break;
#endif
#if HAS_ONESTEP_LEVELING
  case ProbeOff:
    HMI_ProbeOff();
    break;
  case ProbeOffX:
    HMI_ProbeOffX();
    break;
  case ProbeOffY:
    HMI_ProbeOffY();
    break;
#endif
  case Info:
    HMI_Info();
    break;
  case Pstats:
    HMI_Pstats();
    break;
  case Tune:
    HMI_Tune();
    break;
  case EFlow:
    HMI_EFlow();
    break;
#if HAS_PREHEAT
  case PLAPreheat:
    HMI_PLAPreheatSetting();
    break;
  case TPUPreheat:
    HMI_TPUPreheatSetting();
    break;
#if ENABLED(EXTRA_PREHEAT_LABELS)    
  case PETGPreheat:
    HMI_PETGPreheatSetting();
    break;
  case ABSPreheat:
    HMI_ABSPreheatSetting();
    break;
#endif    
#endif
  case MaxSpeed:
    HMI_MaxSpeed();
    break;
  case MaxAcceleration:
    HMI_MaxAcceleration();
    break;
#if HAS_CLASSIC_JERK
  case MaxJerk:
    HMI_MaxJerk();
    break;
#endif

#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  case InputShaping:
    HMI_InputShaping();
    break;
#endif    
    // case LinearAdv:
    //   HMI_LinearAdv();
    // break;

#if ENABLED(DWIN_SKEW_MENU)    
  case SkewCorrection:
    HMI_SkewItems_Menu();
    break;  
  case skewxy_dac:
    HMI_SkewXY_DAC();
    break;
  case skewxy_dbd:
    HMI_SkewXY_DBD();
    break;
  case skewxy_sad:
    HMI_SkewXY_SAD();
    break;   
#endif     
  case Step:
    HMI_Step();
    break;
  case Move_X:
    HMI_Move_X();
    break;
  case Move_Y:
    HMI_Move_Y();
    break;
  case Move_Z:
    HMI_Move_Z();
    break;
#if HAS_HOTEND
  case Extruder:
    HMI_Move_E();
    break;
  case ETemp:
    HMI_ETemp();
    break;
#endif
#if ANY(HAS_BED_PROBE, BABYSTEPPING)
  case Homeoffset:
    HMI_Zoffset();
    break;
#endif
#if HAS_HEATED_BED
  case BedTemp:
    HMI_BedTemp();
    break;
#endif
#if HAS_PREHEAT && HAS_FAN
  case FanSpeed:
    HMI_FanSpeed();
    break;
#endif
  case PrintSpeed:
    HMI_PrintSpeed();
    break;
  case MaxSpeed_value:
    HMI_MaxFeedspeedXYZE();
    break;
  case MaxAcceleration_value:
    HMI_MaxAccelerationXYZE();
    break;
#if HAS_CLASSIC_JERK
  case MaxJerk_value:
    HMI_MaxJerkXYZE();
    break;
#endif

#if ENABLED(DWIN_INPUT_SHAPING_MENU)
  case InputShaping_XFreq:
  case InputShaping_YFreq:
  case InputShaping_XZeta:
  case InputShaping_YZeta:
    HMI_InputShaping_Values();
    break;
#endif    
    // case LinAdv_KFactor:
    //   HMI_LinearAdv_KFactor();
    break;

#if ENABLED(DWIN_CUSTOM_EXTRUDE)    
  case CExtrude_Menu:
    HMI_CExtrude_Menu();
    break;
  case custom_extrude_temp:
    HMI_CustomExtrudeTemp();
    break;
  case custom_extrude_length:
    HMI_CustomExtrudeLength();
    break;
#endif

  case Display_Menu:
    HMI_Display_Menu();
    break;
#if ENABLED(DWIN_DIMM_MENU)    
  case Max_LCD_Bright:
    HMI_LCDBright();
    break;
  case Dimm_Bright:
    HMI_LCDDimm();
    break;
  case DimmTime:
    HMI_DimmTime();
    break;
#endif 

#if ENABLED(DWIN_ZHOME_MENU)   
  case ZHeight:
    HMI_ZHeight();
    break;
#endif    
  case Step_value:
    HMI_StepXYZE();
    break;
  case Show_gcode_pic:
    TERN_(SDSUPPORT, Show_G_Pic());
    break;
  case Selectlanguage:
    HMI_Select_language();
    break;
  case Poweron_select_language:
    HMI_Poweron_Select_language();
    break;
  case HM_SET_PID:
    HMI_Hm_Set_PID();
    break; // Manually set pid;
  case AUTO_SET_PID:
    HMI_Auto_set_PID();
    break; // Automatically set pid;
  case AUTO_SET_NOZZLE_PID:
    HMI_Auto_Bed_PID();
    break; // HMI_Auto_Nozzle_PID();break; //Automatically set the nozzle PID;
  case AUTO_SET_BED_PID:
    HMI_Auto_Bed_PID();
    break; // Automatically set the hot bed pid
  case HM_PID_Value:
    HMI_HM_PID_Value_Set();
    break;
  case AUTO_PID_Value:
    HMI_AUTO_PID_Value_Set();
    break;
  case PID_Temp_Err_Popup:
    HMI_PID_Temp_Error();
    break;
  case AUTO_IN_FEEDSTOCK:
    HMI_Auto_In_Feedstock();
    break; // Feeding completion confirmation interface
  case AUTO_OUT_FEEDSTOCK:
    HMI_Auto_IN_Out_Feedstock();
    break; // Complete the confirmation and return to the preparation interface.
  case POPUP_CONFIRM:
    HMI_Confirm();
    break;       // Interface with a single confirmation button
  case CalibrationError:
    HMI_CalibrationError();
    break;
  case M117Info: // M117 window fix for HMI
    HMI_M117Info();
    break;

  default:
    break;
  }
  // NOP();
  // {
  //   static uint8_t prev_checkkey = 0;
  //   if (prev_checkkey != checkkey)
  //   {
  //     SERIAL_ECHOLNPGM("DWIN_HandleScreen-prev_checkkey:", prev_checkkey, ", checkkey:", checkkey);
  //     prev_checkkey = checkkey;
  //   }
  // }
}

// Manually set PID; select_set_pid.reset();
void HMI_Hm_Set_PID(void)
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_hm_set_pid.inc(1 + HM_PID_CASE_TOTAL))
    {
      if (select_hm_set_pid.now > MROWS && select_hm_set_pid.now > index_pid)
      {
        index_pid = select_hm_set_pid.now;
        Scroll_Menu(DWIN_SCROLL_UP);
        switch (index_pid)
        {
        // Manual PID setting
        case HM_PID_CASE_BED_D:
          Draw_Menu_Icon(MROWS, ICON_HM_PID_Bed_D);
          if (HMI_flag.language < Language_Max)
          {
#if ENABLED(DWIN_CREALITY_480_LCD)
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bed_D, 60, MBASE(MROWS) + JPN_OFFSET);
            DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, 200, MBASE(5), HMI_ValueStruct.HM_PID_Value[6] * 100);
#elif ENABLED(DWIN_CREALITY_320_LCD)
            DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Bed_D, 60 - 5, MBASE(MROWS) + JPN_OFFSET);
            DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Color_Bg_Black, 3, 2, 172, MBASE(5), HMI_ValueStruct.HM_PID_Value[6] * 100);
#endif
          }
          break;
        default:
          break;
        }
      }
      else
      {
        Move_Highlight(1, select_hm_set_pid.now + MROWS - index_pid);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_hm_set_pid.dec())
    {
      if (select_hm_set_pid.now < index_pid - MROWS)
      {
        index_pid--;
        Scroll_Menu(DWIN_SCROLL_DOWN);
        switch (select_hm_set_pid.now)
        {
        case 0:
          Draw_Back_First();
          break;
        default:
          break;
        }
      }
      else
      {
        Move_Highlight(-1, select_hm_set_pid.now + MROWS - index_pid);
      }
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (WITHIN(select_hm_set_pid.now, HM_PID_CASE_NOZZ_P, HM_PID_CASE_TOTAL))
    {
      checkkey = HM_PID_Value;
      HMI_flag.HM_PID_ROW = select_hm_set_pid.now + MROWS - index_pid;
      HMI_ValueStruct.HM_PID_Temp_Value = HMI_ValueStruct.HM_PID_Value[select_hm_set_pid.now] * 100;
#if ENABLED(DWIN_CREALITY_480_LCD)
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 2, 200, MBASE(HMI_flag.HM_PID_ROW), HMI_ValueStruct.HM_PID_Temp_Value);
#elif ENABLED(DWIN_CREALITY_320_LCD)
      DWIN_Draw_FloatValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 2, 172, MBASE(HMI_flag.HM_PID_ROW), HMI_ValueStruct.HM_PID_Temp_Value);
#endif
      EncoderRate.enabled = true;
    }
    else
    {
      checkkey = TemperatureID;
      select_temp.set(TEMP_CASE_HM_PID);
      // index_temp = TEMP_CASE_HM_PID;
      Draw_Temperature_Menu();
      // Save the set PID parameters to EEPROM
      settings.save();
    }
  }
  DWIN_UpdateLCD();
}

static uint8_t Check_temp_low()
{
  HMI_flag.PID_ERROR_FLAG = false;
  if (thermalManager.wholeDegHotend(0) < 5 || thermalManager.wholeDegHotend(0) > 300)
  {
    HMI_flag.PID_ERROR_FLAG = 1;
    return HMI_flag.PID_ERROR_FLAG;
  }
  if (thermalManager.wholeDegBed() < 5 || thermalManager.wholeDegBed() > 110)
  {
    HMI_flag.PID_ERROR_FLAG = 2;
    return HMI_flag.PID_ERROR_FLAG;
  }
  return HMI_flag.PID_ERROR_FLAG;
}

// Manually set PID;
void HMI_Auto_set_PID(void)
{
  //  static millis_t timeout_ms = 0;
  // millis_t ms = millis();
  // if(ELAPSED(ms, timeout_ms))
  // {
  //   timeout_ms = ms + 1000;
  //   SERIAL_ECHOLNPGM("HMI_Auto_set_PID");
  // }
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_CW)
  {
    if (select_set_pid.inc(1 + 2))
    {
      Move_Highlight(1, select_set_pid.now);
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_CCW)
  {
    if (select_set_pid.dec())
    {
      Move_Highlight(-1, select_set_pid.now);
    }
  }
  else if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    if (select_set_pid.now)
    {
#ifdef PREVENT_COLD_EXTRUSION
      // Temperature overrun detected HMI_flag.PID_ERROR_FLAG
      if (Check_temp_low())
      {
        checkkey = PID_Temp_Err_Popup;
        Draw_PID_Error();
        // HMI_flag.ETempTooLow_flag = true;
        // Popup_Window_ETempTooLow();
        DWIN_UpdateLCD();
        return;
      }
#endif
      // SERIAL_ECHOLNPGM("HMI_Auto_set_PID:encoder_diffState:", encoder_diffState);
      checkkey = AUTO_PID_Value;
      if (select_set_pid.now == 2)
        thermalManager.set_fan_speed(0, 255); // Turn on the model fan at full speed
      HMI_ValueStruct.Auto_PID_Temp = HMI_ValueStruct.Auto_PID_Value[select_set_pid.now];
#if ENABLED(DWIN_CREALITY_480_LCD)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 210 + PID_VALUE_OFFSET, MBASE(select_set_pid.now), HMI_ValueStruct.Auto_PID_Temp);
#elif ENABLED(DWIN_CREALITY_320_LCD)
      DWIN_Draw_IntValue(true, true, 0, font8x16, Color_White, Select_Color, 3, 192 + PID_VALUE_OFFSET, MBASE(select_set_pid.now), HMI_ValueStruct.Auto_PID_Temp);
#endif
      // EncoderRate.enabled = true;//20230821 Temporarily cancel the rapid increase and decrease to solve the problem of hot bed value jump
    }
    else
    {
      checkkey = TemperatureID;
      select_temp.set(TEMP_CASE_Auto_PID);
      // index_temp = TEMP_CASE_Auto_PID;
      Draw_Temperature_Menu();
    }
  }
  DWIN_UpdateLCD();
}

void HMI_PID_Temp_Error()
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    // Temperature overrun detected HMI_flag.PID_ERROR_FLAG
    if (!Check_temp_low())
    {
      checkkey = AUTO_SET_PID;
      select_set_pid.set(2);
      select_set_pid.now = 2;
      Draw_Auto_PID_Set();
    }
  }
  DWIN_UpdateLCD();
}

// Automatically set the nozzle PID;
void HMI_Auto_Nozzle_PID(void)
{
  ENCODER_DiffState encoder_diffState = get_encoder_state();
  if (encoder_diffState == ENCODER_DIFF_NO)
    return;
  if (encoder_diffState == ENCODER_DIFF_ENTER)
  {
    checkkey = AUTO_SET_PID;
    select_set_pid.set(2);
    select_set_pid.now = 2;
    Draw_Auto_PID_Set();
  }
  DWIN_UpdateLCD();
}

static void Update_Curve_DC()
{
  static int16_t temp_tem_value[41] = {0};
  static millis_t next_curve_update_ms = 0;
  const millis_t ms_curve = millis();

  if (ELAPSED(ms_curve, next_curve_update_ms))
  {
    if (HMI_ValueStruct.Curve_index > CURVE_POINT_NUM)
    {
      HMI_ValueStruct.Curve_index = CURVE_POINT_NUM;
      for (uint8_t num = 1; num <= CURVE_POINT_NUM; num++)
      {
        temp_tem_value[num - 1] = temp_tem_value[num];
      }
    }
    switch (checkkey)
    {
    case AUTO_SET_NOZZLE_PID:
      temp_tem_value[HMI_ValueStruct.Curve_index++] = thermalManager.wholeDegHotend(0);
      Draw_Curve_Set(Curve_Line_Width, Curve_Step_Size_X, Curve_Nozzle_Size_Y, Curve_Color_Nozzle);
      break;
    case AUTO_SET_BED_PID:
      temp_tem_value[HMI_ValueStruct.Curve_index++] = thermalManager.wholeDegBed();
      Draw_Curve_Set(Curve_Line_Width, Curve_Step_Size_X, Curve_Bed_Size_Y, Curve_Color_Bed);
      break;
    }
    next_curve_update_ms = ms_curve + DACAI_VAR_UPDATE_INTERVAL;
    Draw_Curve_Data(HMI_ValueStruct.Curve_index, temp_tem_value);
  }
  if (PENDING(ms_curve, next_curve_update_ms))
    return;
}

// Set hot bed PID automatically
void HMI_Auto_Bed_PID(void)
{
  // static millis_t timeout_ms = 0;
  // millis_t ms = millis();
  // if(ELAPSED(ms, timeout_ms))
  // {
  //   timeout_ms = ms + 1000;
  //   SERIAL_ECHOLNPGM("HMI_Auto_Bed_PID");
  // }
  static char cmd[80] = {0}, sP[16], sI[16], sD[16];
  if ((checkkey == AUTO_SET_BED_PID) || (checkkey == AUTO_SET_NOZZLE_PID))
  {
    // refresh data
    Update_Curve_DC();
    if (HMI_flag.PID_autotune_end)
    {
      if (!end_flag)
      {
        end_flag = true;
        thermalManager.set_fan_speed(0, 0); // Turn off the model fan
        DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Auto_PID_END, WORD_AUTO_X, WORD_AUTO_Y);
      }
      if (Encoder_ReceiveAnalyze() == ENCODER_DIFF_ENTER)
      {
        // add M301 and M304 setup instructions
        switch (checkkey)
        {
        case AUTO_SET_NOZZLE_PID:
          dtostrf(auto_pid.p, 1, 4, sP);
          dtostrf(auto_pid.i, 1, 4, sI);
          dtostrf(auto_pid.d, 1, 4, sD);
          sprintf_P(cmd, PSTR("M301 P%s I%s D%s"), sP, sI, sD);
          // Set nozzle temperature data
          gcode.process_subcommands_now(cmd);
          break;
        case AUTO_SET_BED_PID:
          dtostrf(auto_pid.p, 1, 4, sP);
          dtostrf(auto_pid.i, 1, 4, sI);
          dtostrf(auto_pid.d, 1, 4, sD);
          sprintf_P(cmd, PSTR("M304 P%s I%s D%s"), sP, sI, sD);
          // Set hotbed temperature data
          gcode.process_subcommands_now(cmd);
          break;
        default:
          break;
        }
        memset(cmd, 0, sizeof(cmd));
        // settings save
        gcode.process_subcommands_now(F("M500"));
        Save_Auto_PID_Value();
        // save PID
        checkkey = AUTO_SET_PID;
        // SERIAL_ECHOLNPGM("HMI_Auto_Bed_PID");
        // SERIAL_ECHOLNPGM("11checkkey:", checkkey);
        select_set_pid.set(1);
        select_set_pid.now = 1;
        Draw_Auto_PID_Set();
        HMI_flag.PID_autotune_end = false;
        // Remember to save and exit when you're done debugging
        // settings.save();
        // SERIAL_ECHOLNPGM("22checkkey:", checkkey);
      }
    }
  }
  // DWIN_UpdateLCD(); //Xiaoliang delete——20230207
}

#if ENABLED(ONE_CLICK_PRINT)
  /**
   * Media was just inserted and card.selectNewestFile() picked a file.
   * Open the file preview dialog for it directly -- the user confirms (or
   * cancels) the print there, so no separate "Do you want to print?" prompt
   * is needed.
   *
   * Media can be inserted at any moment, so only take over the screen when
   * the UI is genuinely idle -- sitting on the main menu or the file list.
   * Anything else (an active print, including one driven over USB by
   * Octoprint, a wizard, bed leveling, a settings menu or the first-boot
   * language picker) must be left alone: the preview dialog clears the whole
   * screen and blocks for the duration of the thumbnail render.
   *
   * checkkey is still 0 (== MainMenu) on the very first mount at boot, so the
   * boot-with-card-inserted case keeps working.
   */
  void one_click_print() {

    // Came from a reset / first-boot language selection: don't start printing.
    if (reset_flag) {
      SERIAL_ECHOLNPGM("One click print: reset detected, not starting a print.");
      card.cdroot();  // selectNewestFile() moved workDir; restore it for SD browsing
      return;
    }

    #if ENABLED(POWER_LOSS_RECOVERY)
      if (recovery.ui_flag_resume || checkkey == PowerLossResume) {
        card.cdroot();
        return;
      }
    #endif

    const bool ui_idle = (checkkey == MainMenu || checkkey == SelectFile);
    if (!ui_idle || marlin.printingIsActive() || marlin.printingIsPaused()) {
      SERIAL_ECHOLNPGM("One click print: printer busy, skipping preview.");
      card.cdroot();  // selectNewestFile() moved workDir; restore it for SD browsing
      return;
    }

    Goto_FilePreview();
  }
#endif



#if ENABLED(OCTOPRINT_PLUGIN)
    // finishc job, clear controls and allow go back main window
  void Goto_ThumbFinish()
  {
    if (!HMI_flag.done_confirm_flag) {
      HMI_flag.done_confirm_flag = true;
      TERN_(DWIN_PRINT_DONE_SOUND, PrintDoneSound::start());
    }
    TERN_(M9001_DRAW_PROTOCOL, HostPrint::clear_status());
    OctoRefresh = false; // stop octoprint updates
    checkkey = M117Info;
    Clear_Below_Area();
    Draw_Mid_Status_Area(true);
    Clear_Title_Bar();
    
    ui.set_progress(10000); // set progress to 100%
    ui.set_current_layer(ui.get_total_layer_count()); // set current layer to total layers
    ui.set_remaining_time(0); // set remaining time to 0

    #if ENABLED(M9001_DRAW_PROTOCOL)
      // Preserve the thumbnail and its frame; clear the whole progress panel.
      DWIN_Draw_Rectangle(1, Color_Bg_Black, 120, 25, DWIN_WIDTH - 1, 122);
    #endif
    Draw_Print_ProgressBar(); // draw progress bar at 100%
    
    #if ENABLED(M9001_DRAW_PROTOCOL)
      HostPrint::finish_fields();
    #else
    #if ENABLED(OCTOPRINT_PLUGIN)
      DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 123, F("Print Time:")); // Label Print Time
      Draw_Print_Time();
    #else
      DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 123, F("Elapsed Time:")); // Label Print Time
      Draw_Print_ProgressElapsed();
    #endif
    // DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 126, 123, F(vprint_time));   // value Print Time
    DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 144, F("Time Left:"));  // Label Time Left
    Draw_Print_ProgressRemain();
    // DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 126, 144, F(vptime_left));   // value Time Left
    DWIN_Draw_String(false, false, font6x12, Color_Yellow, Color_Bg_Black, 12, 165, F("Layer:"));      // Label Print Time
    // DWIN_Draw_String(false, false, font6x12, Color_White, Color_Bg_Black, 80, 165, F(show_layers));    // Label Print Time
    Draw_Layer_Number(true);

    #endif

    // show print done confirm
    if (HMI_flag.language < Language_Max) // Rock 20211120
    {
      DWIN_ICON_Show(HMI_flag.language, LANGUAGE_LEVEL_FINISH, TITLE_X, TITLE_Y);
      DWIN_ICON_Not_Filter_Show(HMI_flag.language, LANGUAGE_Confirm, OK_BUTTON_X, 225);
    }

    
  }


  void DWIN_OctoUpdate() {
    
      #if ENABLED(M9001_DRAW_PROTOCOL)
        if (checkkey != ThumbPrint) return;
        static uint16_t last_progress = 0xFFFF;
        const uint16_t progress = ui.get_progress_permyriad();
        if (progress != last_progress) { last_progress = progress; Draw_Print_ProgressBar(); }
        octoUpdateScroll();
      #else
      //We use a static variable to keep the "step" account.
      static uint8_t updateStep = 0;
      
      switch (updateStep) {
        case 0:
         
          //Step 1: Update Layer in the LCD
          Draw_Layer_Number(true);
          break;

        case 1:{
          //Step 2: Update the progress in the LCD
          Draw_Print_ProgressBar();
          break;
        }

        case 2:  
          //Step 2: Update ETA in the LCD
          Draw_Print_ProgressRemain();
          break;

        case 3:
          //Step 3: Update the scroll
          octoUpdateScroll();
          break;

      }
      
      //Increase the counter and restart it upon reaching 3 (0 to 3)
      updateStep = (updateStep + 1) % 4;
      #endif
  }

  #if DISABLED(M9001_DRAW_PROTOCOL)
  void DWIN_RenderOctoLine(uint16_t y) {
    if (y >= 96) return;
    uint16_t pixel_count = 0; // Track drawn pixels for batched delay
    const uint16_t x_start = 12;
    const uint16_t y_start = 25;


    //SERIAL_ECHOLNPAIR("O9002: Rendering Line ", y);

    for (uint16_t x = 0; x < 96; x++) {
        uint16_t color = OctoImageLine[x];

        // Debug output
        // SERIAL_ECHOPAIR("Pixel at (", x);
        // SERIAL_ECHOPAIR(", ", y);
        // SERIAL_ECHOLNPAIR(") Color: ", color);

        // Draw the pixel
        if (color == 0) {
        continue;
        }
        DWIN_Draw_Rectangle(1, color, x_start + x, y_start + y, x_start + x, y_start + y);
        // Add screen processing delay after sending DRAW commands in batches
        pixel_count++;
        if (pixel_count >= 15) {
          delay(25);
          pixel_count = 0;
        }
    }

    SERIAL_ECHOLNPGM("M9001 ACK LINE ", y);
  }

#endif // M9001_DRAW_PROTOCOL
#endif // OCTOPRINT_PLUGIN

// Function to send string to LCD
void DWIN_Show_M117(char *str)
{
  #if ENABLED(M9001_DRAW_PROTOCOL)
    if (HostPrint::cancel_status(str)) return;
    if (HostPrint::show_status(str)) return;
  #endif
  #if ENABLED(OCTOPRINT_PLUGIN)
    OctoRefresh = false; // stop octoprint updates
  #endif
  
  checkkey = M117Info; // Implement Human Interface Control for M117
  Clear_Main_Window();
  Draw_Mid_Status_Area(true);                                         // Draw Status Area, the one with Nozzle and bed temp.
  HMI_flag.Refresh_bottom_flag = false;                               // Flag not to refresh bottom parameters, we want to refresh here
  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Info, TITLE_X, TITLE_Y); // Info Label
  DWIN_ICON_Show(HMI_flag.language, LANGUAGE_Back, 42, 26);           // Back Label

  // If str is longer than 30 chars, divide into N lines and display it
  if (strlen(str) > 30)
  {
    uint8_t line = strlen(str) / 30; // Number of full lines
    uint8_t rem = strlen(str) % 30;  // Remaining chars in last line
    char buffer[31];                 // Buffer for each line (30 chars + null terminator)
    for (uint8_t i = 0; i < line; i++)
    {
      strncpy(buffer, str + i * 30, 30);
      buffer[30] = '\0';                                                                                                                           // Null terminate
      DWIN_Draw_String(true, true, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(buffer) * MENU_CHR_W) / 2, 75 + i * 20, F(buffer)); // Centered line
    }

    if (rem > 0)
    {
      strncpy(buffer, str + line * 30, rem);
      buffer[rem] = '\0';                                                                                                                             // Null terminate
      DWIN_Draw_String(true, true, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(buffer) * MENU_CHR_W) / 2, 75 + line * 20, F(buffer)); // Centered last line
    }
  }
  else
  {

    DWIN_Draw_String(true, true, font8x16, Color_White, Color_Bg_Black, (DWIN_WIDTH - strlen(str) * MENU_CHR_W) / 2, 150, F(str)); // Centered Received String
  }
  Draw_Back_First();
}

void DWIN_CompletedHoming()
{
  HMI_flag.home_flag = false;
  dwin_zoffset = TERN0(HAS_BED_PROBE, probe.offset.z);
  // Print log("checkkey:",checkkey);
  if (checkkey == Last_Prepare)
  {
    if (HMI_flag.leveling_edit_home_flag)
    {
      HMI_flag.leveling_edit_home_flag = false;
      checkkey = Level_Value_Edit;
      Popup_Window_Leveling();
      Draw_Leveling_Highlight(1); // Default edit box
                                  //  checkkey = Leveling;
      Refresh_Leveling_Value();   // Flush leveling values ​​and colors to the screen
      select_level.reset();
      xy_int8_t mesh_Count = {0, 0};

      Draw_Dots_On_Screen(&mesh_Count, 1, Select_Block_Color);
      EncoderRate.enabled = true;
      DO_BLOCKING_MOVE_TO_Z(5, 5); // Raise to a height of 5mm each time before moving
    }
    else
    {
      // Print log("(hmi flag.leveling edit home flag:",hmi flag.leveling edit home flag);
      checkkey = Prepare;
      // select_prepare.now = PREPARE_CASE_HOME;
      index_prepare = MROWS;
      Draw_Prepare_Menu();
    }
  }

  else if (checkkey == Back_Main)
  {
    HMI_ValueStruct.print_speed = motion.feedrate_percentage = 100;
    planner.finish_and_disable();
    Goto_MainMenu();
  }
  DWIN_UpdateLCD();
}

void DWIN_CompletedHeight()
{
  HMI_flag.home_flag = false;
  checkkey = Prepare;
  dwin_zoffset = TERN0(HAS_BED_PROBE, probe.offset.z);
  Draw_Prepare_Menu();
  DWIN_UpdateLCD();
}

void DWIN_CompletedLeveling()
{
  if (checkkey == Leveling)
    Goto_MainMenu();
}

// GUI extension
void DWIN_Draw_Checkbox(uint16_t color, uint16_t bcolor, uint16_t x, uint16_t y, bool mode = false)
{
  DWIN_Draw_String(false, true, font8x16, Select_Color, bcolor, x + 4, y, F(mode ? "x" : " "));
  DWIN_Draw_Rectangle(0, color, x + 2, y + 2, x + 17, y + 17);
}

#endif // Dwin creality lcd
