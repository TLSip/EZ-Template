#include "main.h"
#include "pros/misc.h"
#include "liblvgl/lvgl.h"

// 0-2: Red 1-3 | 3-5: Blue 1-3 | 6: Skills | 7: Test
int selected_auton = 0;
bool is_running_auton = false;
bool is_test_mode = false;

struct AutonInfo {
  const char *name;
  const char *note;
};

// List of 8 autonomous routines (edit notes as needed)
const AutonInfo autons[8] = {
    {"Alliance 1 Red",  "AWP / LEFT.\n3pin ,2pin&cup in middle"},
    {"Alliance 2 Red",  "AWP / RIGHT.\n3pin, pin&cup in wall."},
    {"Alliance 3 Red",  "AWP / RIGHT.\n3pin ,2pin&cup in middle."},
    {"Alliance 1 Blue", "AWP / LEFT.\n3pin ,2pin&cup in middle"},
    {"Alliance 2 Blue", "AWP / RIGHT.\n3pin, pin&cup in wall."},
    {"Alliance 3 Blue", "AWP / RIGHT.\n3pin ,2pin&cup in middle."},
    {"Skills",          "Full 60s.\nRun all 88point."},
    {"Test",            "Odom TEST Mode:\nShow X, Y, Angle only.\nNormal driving enabled."}
};

// Global LVGL objects
lv_obj_t *selector_screen;
lv_obj_t *live_screen;
lv_obj_t *note_title;
lv_obj_t *note_label;
lv_obj_t *live_title;
lv_obj_t *live_x_label;
lv_obj_t *live_y_label;
lv_obj_t *live_a_label;

// Update note panel when an auton button is clicked
void update_note(int id) {
  lv_label_set_text(note_title, autons[id].name);
  lv_label_set_text(note_label, autons[id].note);
}

// Switch to live telemetry screen (X, Y, Angle)
void show_live_screen(const char *title_text) {
  lv_label_set_text(live_title, title_text);
  lv_scr_load(live_screen);
}

// Return to 3-tab selector screen
static void back_btn_cb(lv_event_t *e) {
  is_test_mode = false;
  lv_scr_load(selector_screen);
}

// Handle auton button clicks
static void auton_btn_cb(lv_event_t *e) {
  selected_auton = (int)(intptr_t)lv_event_get_user_data(e);
  master.rumble(".");

  if (selected_auton == 7) {
    // Clicking TEST opens live X, Y, Angle screen while keeping normal driving
    is_test_mode = true;
    show_live_screen("TEST MODE (NORMAL DRIVE)");
  } else {
    is_test_mode = false;
    update_note(selected_auton);
  }
}

// Helper to create styled buttons
lv_obj_t *make_btn(lv_obj_t *parent, const char *txt, int x, int y, int w, int h, uint32_t hex, int id) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_pos(btn, x, y);
  lv_obj_set_size(btn, w, h);
  lv_obj_set_style_bg_color(btn, lv_color_hex(hex), LV_PART_MAIN);
  lv_obj_set_style_radius(btn, 8, LV_PART_MAIN);
  lv_obj_add_event_cb(btn, auton_btn_cb, LV_EVENT_CLICKED, (void *)(intptr_t)id);

  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, txt);
  lv_obj_set_style_text_color(lbl, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_center(lbl);
  return btn;
}

// Initialize both LVGL screens
void build_custom_ui() {
  // === SCREEN 1: 3-TAB AUTON SELECTOR + NOTES PANEL ===
  selector_screen = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(selector_screen, lv_color_hex(0x121212), LV_PART_MAIN);

  // Left Tabview (285x240)
  lv_obj_t *tv = lv_tabview_create(selector_screen, LV_DIR_TOP, 36);
  lv_obj_set_size(tv, 285, 240);
  lv_obj_set_pos(tv, 0, 0);
  lv_obj_set_style_bg_color(tv, lv_color_hex(0x1E1E1E), LV_PART_MAIN);

  lv_obj_t *tab_red  = lv_tabview_add_tab(tv, "RED");
  lv_obj_t *tab_blue = lv_tabview_add_tab(tv, "BLUE");
  lv_obj_t *tab_misc = lv_tabview_add_tab(tv, "SKILL/TEST");

  // Tab 1: Red Alliance
  make_btn(tab_red, "Alliance 1 Red", 10, 5,   235, 50, 0xD32F2F, 0);
  make_btn(tab_red, "Alliance 2 Red", 10, 62,  235, 50, 0xC62828, 1);
  make_btn(tab_red, "Alliance 3 Red", 10, 119, 235, 50, 0xB71C1C, 2);

  // Tab 2: Blue Alliance
  make_btn(tab_blue, "Alliance 1 Blue", 10, 5,   235, 50, 0x1976D2, 3);
  make_btn(tab_blue, "Alliance 2 Blue", 10, 62,  235, 50, 0x1565C0, 4);
  make_btn(tab_blue, "Alliance 3 Blue", 10, 119, 235, 50, 0x0D47A1, 5);

  // Tab 3: Skills & Test
  make_btn(tab_misc, "Skills",    10, 20, 235, 60, 0x388E3C, 6);
  make_btn(tab_misc, "Test Odom", 10, 95, 235, 60, 0x7B1FA2, 7);

  // Right Notes Panel (175x220)
  lv_obj_t *note_box = lv_obj_create(selector_screen);
  lv_obj_set_size(note_box, 175, 220);
  lv_obj_set_pos(note_box, 295, 10);
  lv_obj_set_style_bg_color(note_box, lv_color_hex(0x1E1E1E), LV_PART_MAIN);
  lv_obj_set_style_border_color(note_box, lv_color_hex(0x444444), LV_PART_MAIN);
  lv_obj_set_style_radius(note_box, 8, LV_PART_MAIN);

  note_title = lv_label_create(note_box);
  lv_obj_set_style_text_color(note_title, lv_color_hex(0xFFD700), LV_PART_MAIN);
  lv_obj_align(note_title, LV_ALIGN_TOP_LEFT, 0, 0);

  note_label = lv_label_create(note_box);
  lv_obj_set_width(note_label, 145);
  lv_label_set_long_mode(note_label, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_color(note_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_align(note_label, LV_ALIGN_TOP_LEFT, 0, 28);

  // === SCREEN 2: LIVE TELEMETRY (X, Y, ANGLE) ===
  live_screen = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(live_screen, lv_color_hex(0x0D0D0D), LV_PART_MAIN);

  live_title = lv_label_create(live_screen);
  lv_obj_set_style_text_color(live_title, lv_color_hex(0xFFD700), LV_PART_MAIN);
  lv_obj_align(live_title, LV_ALIGN_TOP_MID, 0, 15);

  live_x_label = lv_label_create(live_screen);
  lv_obj_set_style_text_color(live_x_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_set_pos(live_x_label, 40, 60);

  live_y_label = lv_label_create(live_screen);
  lv_obj_set_style_text_color(live_y_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_set_pos(live_y_label, 40, 105);

  live_a_label = lv_label_create(live_screen);
  lv_obj_set_style_text_color(live_a_label, lv_color_hex(0x00E5FF), LV_PART_MAIN);
  lv_obj_set_pos(live_a_label, 40, 150);

  // Back button (for Test mode)
  lv_obj_t *back_btn = lv_btn_create(live_screen);
  lv_obj_set_size(back_btn, 100, 40);
  lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -15, -15);
  lv_obj_add_event_cb(back_btn, back_btn_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *back_lbl = lv_label_create(back_btn);
  lv_label_set_text(back_lbl, "BACK");
  lv_obj_center(back_lbl);

  // Default to auton 0
  update_note(0);
  lv_scr_load(selector_screen);
}

// Background task to update X, Y, Angle during auton or test mode
void lvgl_telemetry_task() {
  while (true) {
    if (is_running_auton || is_test_mode) {
      std::string sx = "X     : " + util::to_string_with_precision(chassis.odom_x_get()) + " in";
      std::string sy = "Y     : " + util::to_string_with_precision(chassis.odom_y_get()) + " in";
      std::string sa = "Angle : " + util::to_string_with_precision(chassis.odom_theta_get()) + " deg";

      lv_label_set_text(live_x_label, sx.c_str());
      lv_label_set_text(live_y_label, sy.c_str());
      lv_label_set_text(live_a_label, sa.c_str());
    }
    pros::delay(50);
  }
}
pros::Task telemetryTask(lvgl_telemetry_task);
/////
// For installation, upgrading, documentations, and tutorials, check out our website!
// https://ez-robotics.github.io/EZ-Template/
/////

// Chassis constructor
ez::Drive chassis(
    // These are your drive motors, the first motor is used for sensing!
    {-18, -17},  // Left Chassis Ports (negative port will reverse it!)
    {20,19},  // Right Chassis Ports (negative port will reverse it!)

    14,      // IMU Port
    2.75,   // Wheel Diameter (Remember, 4" wheels without screw holes are actually 4.125!)
    450.0);  // Wheel RPM = cartridge * (motor gear / wheel gear)

// Uncomment the trackers you're using here!
// - `8` and `9` are smart ports (making these negative will reverse the sensor)
//  - you should get positive values on the encoders going FORWARD and RIGHT
// - `2.75` is the wheel diameter
// - `4.0` is the distance from the center of the wheel to the center of the robot
 ez::tracking_wheel horiz_tracker(-11, 2, -0.45);  // This tracking wheel is perpendicular to the drive wheels
 ez::tracking_wheel vert_tracker(12, 2, -3.45);   // This tracking wheel is parallel to the drive wheels

/**
 * Runs initialization code. This occurs as soon as the program is started.
 *
 * All other competition modes are blocked by initialize; it is recommended
 * to keep execution time for this mode under a few seconds.
 */
void initialize() {
  // Print our branding over your terminal :D
  ez::ez_template_print();

  pros::delay(500);  // Stop the user from doing anything while legacy ports configure

  // Look at your horizontal tracking wheel and decide if it's in front of the midline of your robot or behind it
  //  - change `back` to `front` if the tracking wheel is in front of the midline
  //  - ignore this if you aren't using a horizontal tracker
   chassis.odom_tracker_back_set(&horiz_tracker);
  // Look at your vertical tracking wheel and decide if it's to the left or right of the center of the robot
  //  - change `left` to `right` if the tracking wheel is to the right of the centerline
  //  - ignore this if you aren't using a vertical tracker
   chassis.odom_tracker_left_set(&vert_tracker);

  // Configure your chassis controls
  chassis.opcontrol_curve_buttons_toggle(true);   // Enables modifying the controller curve with buttons on the joysticks
  chassis.opcontrol_drive_activebrake_set(0.0);   // Sets the active brake kP. We recommend ~2.  0 will disable.
  chassis.opcontrol_curve_default_set(0.0, 0.0);  // Defaults for curve. If using tank, only the first parameter is used. (Comment this line out if you have an SD card!)

  // Set the drive to your own constants from autons.cpp!
  default_constants();

  // These are already defaulted to these buttons, but you can change the left/right curve buttons here!
  // chassis.opcontrol_curve_buttons_left_set(pros::E_CONTROLLER_DIGITAL_LEFT, pros::E_CONTROLLER_DIGITAL_RIGHT);  // If using tank, only the left side is used.
  // chassis.opcontrol_curve_buttons_right_set(pros::E_CONTROLLER_DIGITAL_Y, pros::E_CONTROLLER_DIGITAL_A);

  // Autonomous Selector using LLEMU
  ez::as::auton_selector.autons_add({
      // {"Drive\n\nDrive forward and come back", drive_example},
      // {"Turn\n\nTurn 3 times.", turn_example},
      // {"Drive and Turn\n\nDrive forward, turn, come back", drive_and_turn},
      // {"Drive and Turn\n\nSlow down during drive", wait_until_change_speed},
      // {"Swing Turn\n\nSwing in an 'S' curve", swing_example},
      // {"Motion Chaining\n\nDrive forward, turn, and come back, but blend everything together :D", motion_chaining},
      // {"Combine all 3 movements", combining_movements},
      // {"Interference\n\nAfter driving forward, robot performs differently if interfered or not", interfered_example},
      // {"Simple Odom\n\nThis is the same as the drive example, but it uses odom instead!", odom_drive_example},
      // {"Pure Pursuit\n\nGo to (0, 30) and pass through (6, 10) on the way.  Come back to (0, 0)", odom_pure_pursuit_example},
      // {"Pure Pursuit Wait Until\n\nGo to (24, 24) but start running an intake once the robot passes (12, 24)", odom_pure_pursuit_wait_until_example},
      // {"Boomerang\n\nGo to (0, 24, 45) then come back to (0, 0, 0)", odom_boomerang_example},
      // {"Boomerang Pure Pursuit\n\nGo to (0, 24, 45) on the way to (24, 24) then come back to (0, 0, 0)", odom_boomerang_injected_pure_pursuit_example},
      // {"Measure Offsets\n\nThis will turn the robot a bunch of times and calculate your offsets for your tracking wheels.", measure_offsets},
  });

  // Initialize chassis and auton selector
  chassis.initialize();
  //ez::as::initialize();
  build_custom_ui();
  master.rumble(chassis.drive_imu_calibrated() ? "." : "---");
}

/**
 * Runs while the robot is in the disabled state of Field Management System or
 * the VEX Competition Switch, following either autonomous or opcontrol. When
 * the robot is enabled, this task will exit.
 */
void disabled() {
  // . . .
}

/**
 * Runs after initialize(), and before autonomous when connected to the Field
 * Management System or the VEX Competition Switch. This is intended for
 * competition-specific initialization routines, such as an autonomous selector
 * on the LCD.
 *
 * This task will exit when the robot is enabled and autonomous or opcontrol
 * starts.
 */
void competition_initialize() {
  // . . .
}


/**
 * Runs the user autonomous code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the autonomous
 * mode. Alternatively, this function may be called in initialize or opcontrol
 * for non-competition testing purposes.
 *
 * If the robot is disabled or communications is lost, the autonomous task
 * will be stopped. Re-enabling the robot will restart the task, not re-start it
 * from where it left off.
 */
void autonomous() {

  chassis.pid_targets_reset();                // Resets PID targets to 0
  chassis.drive_imu_reset();                  // Reset gyro position to 0
  chassis.drive_sensor_reset();               // Reset drive sensors to 0
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);    // Set the current position, you can start at a specific position with this
  chassis.drive_brake_set(MOTOR_BRAKE_HOLD);  // Set motors to hold.  This helps autonomous consistency

  /*
  Odometry and Pure Pursuit are not magic

  It is possible to get perfectly consistent results without tracking wheels,
  but it is also possible to have extremely inconsistent results without tracking wheels.
  When you don't use tracking wheels, you need to:
   - avoid wheel slip
   - avoid wheelies
   - avoid throwing momentum around (super harsh turns, like in the example below)
  You can do cool curved motions, but you have to give your robot the best chance
  to be consistent
  */

  is_running_auton = true;
  show_live_screen(autons[selected_auton].name);

  switch (selected_auton) {
    case 0: auto_alliance_1_red();  break;
    case 1: auto_alliance_2_red();  break;
    case 2: auto_alliance_3_red();  break;
    case 3: auto_alliance_1_blue(); break;
    case 4: auto_alliance_2_blue(); break;
    case 5: auto_alliance_3_blue(); break;
    case 6: auto_skills();          break;
    case 7: /* Test mode: khong khoa lai, cho test odom */ break;
    default: break;
  }

  is_running_auton = false;
}
/**
 * Simplifies printing tracker values to the brain screen
 */
void screen_print_tracker(ez::tracking_wheel *tracker, std::string name, int line) {
  std::string tracker_value = "", tracker_width = "";
  // Check if the tracker exists
  if (tracker != nullptr) {
    tracker_value = name + " tracker: " + util::to_string_with_precision(tracker->get());             // Make text for the tracker value
    tracker_width = "  width: " + util::to_string_with_precision(tracker->distance_to_center_get());  // Make text for the distance to center
  }
  ez::screen_print(tracker_value + tracker_width, line);  // Print final tracker text
}

/**
 * Ez screen task
 * Adding new pages here will let you view them during user control or autonomous
 * and will help you debug problems you're having
 */
void ez_screen_task() {
  while (true) {
    // Only run this when not connected to a competition switch
    if (!pros::competition::is_connected()) {
      // Blank page for odom debugging
      if (chassis.odom_enabled() && !chassis.pid_tuner_enabled()) {
        // If we're on the first blank page...
        if (ez::as::page_blank_is_on(0)) {
          // Display X, Y, and Theta
          ez::screen_print("x: " + util::to_string_with_precision(chassis.odom_x_get()) +
                               "\ny: " + util::to_string_with_precision(chassis.odom_y_get()) +
                               "\na: " + util::to_string_with_precision(chassis.odom_theta_get()),
                           1);  // Don't override the top Page line

          // Display all trackers that are being used
          screen_print_tracker(chassis.odom_tracker_left, "l", 4);
          screen_print_tracker(chassis.odom_tracker_right, "r", 5);
          screen_print_tracker(chassis.odom_tracker_back, "b", 6);
          screen_print_tracker(chassis.odom_tracker_front, "f", 7);
        }
      }
    }

    // Remove all blank pages when connected to a comp switch
    else {
      if (ez::as::page_blank_amount() > 0)
        ez::as::page_blank_remove_all();
    }

    pros::delay(ez::util::DELAY_TIME);
  }
}
pros::Task ezScreenTask(ez_screen_task);

/**
 * Gives you some extras to run in your opcontrol:
 * - run your autonomous routine in opcontrol by pressing DOWN and B
 *   - to prevent this from accidentally happening at a competition, this
 *     is only enabled when you're not connected to competition control.
 * - gives you a GUI to change your PID values live by pressing X
 */
void ez_template_extras() {
  // Only run this when not connected to a competition switch
  if (!pros::competition::is_connected()) {
    // PID Tuner
    // - after you find values that you're happy with, you'll have to set them in auton.cpp

    // Enable / Disable PID Tuner
    //  When enabled:
    //  * use A and Y to increment / decrement the constants
    //  * use the arrow keys to navigate the constants
    if (master.get_digital_new_press(DIGITAL_Y))
      chassis.pid_tuner_toggle();

    // Trigger the selected autonomous routine
    if (master.get_digital(DIGITAL_LEFT) && master.get_digital(DIGITAL_A)) {
      pros::motor_brake_mode_e_t preference = chassis.drive_brake_get();
      autonomous();
      chassis.drive_brake_set(preference);
    }

    // Allow PID Tuner to iterate
    chassis.pid_tuner_iterate();
  }

  // Disable PID Tuner when connected to a comp switch
  else {
    if (chassis.pid_tuner_enabled())
      chassis.pid_tuner_disable();
  }
}


/**
 * Runs the operator control code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the operator
 * control mode.
 *
 * If no competition control is connected, this function will run immediately
 * following initialize().
 *
 * If the robot is disabled or communications is lost, the
 * operator control task will be stopped. Re-enabling the robot will restart the
 * task, not resume it from where it left off.
 */
void opcontrol() {
  
  // This is preference to what you like to drive on

  chassis.drive_brake_set(MOTOR_BRAKE_COAST);
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle.set_brake_mode(E_MOTOR_BRAKE_HOLD);

  
  cascade.tare_position();
  DR2B.tare_position();

  bool claw_state = false;
  bool toggle_piston_state = false;
  bool toggle_state = false;
  bool move_cuppin_state = false;

  while (true) {
    ez_template_extras(); // Cho phép bấm B+DOWN test auton và X chỉnh PID
    chassis.opcontrol_arcade_standard(ez::SPLIT);



    // --- 1. CASCADE (L1 / L2) ---
    if (master.get_digital(DIGITAL_L1)) {
      cascade.move(127);
    } else if (master.get_digital(DIGITAL_L2)) {
      cascade.move(-127);
    } else {
      cascade.brake();
    }

    // --- 2. DR2B (R1 / R2) ---
    if (master.get_digital(DIGITAL_R1)) {
      DR2B.move(127);
    } else if (master.get_digital(DIGITAL_R2)) {
      DR2B.move(-60);
    } else {
      DR2B.brake();
    }

    // --- 3. CLAW (Y) ---
    if (master.get_digital_new_press(DIGITAL_B)) {
      claw_state = !claw_state;
      claw.set_value(claw_state);
    }

    if (master.get_digital_new_press(DIGITAL_X)) {
      move_cuppin_state = !move_cuppin_state;
      move_cuppin.set_value(move_cuppin_state);
    }

    // --- 4. BLOCK (DOWN) ---
    if (master.get_digital_new_press(DIGITAL_UP)) {
      toggle_piston_state = !toggle_piston_state;
      toggle_piston.set_value(toggle_piston_state);
    }

    // --- 5. TOGGLE (RIGHT - tự dừng khi thấy màu đỏ) ---
    if (master.get_digital_new_press(DIGITAL_DOWN)) {
      toggle_state = !toggle_state;
    }

    double hue = toggle_sensor.get_hue();
    int proximity = toggle_sensor.get_proximity();
    bool is_red = (proximity > 100) && (hue < 20 || hue > 340);
    // bool is_blue = (proximity > 100) && (hue > 190 && hue < 250);

    if (toggle_state && !is_red) {
      toggle.move(78);
    } else {
      toggle.brake();
    }

    pros::delay(ez::util::DELAY_TIME);  // This is used for timer calculations!  Keep this ez::util::DELAY_TIME
  }
}
