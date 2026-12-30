#include "main.h"
#include "subsystems.hpp"

using namespace pros;

// Khai báo dùng chung thiết bị từ main.cpp
extern MotorGroup cascade;
extern Motor DR2B;
extern MotorGroup toggle;
extern Optical toggle_sensor;
extern adi::Pneumatics claw;

const int DRIVE_SPEED = 127;
const int TURN_SPEED = 127;
const int SWING_SPEED = 100;

// =========================================================================
// 1. CÁC HẰNG SỐ PID (Tinh chỉnh lại bằng PID Tuner trên sân)
// =========================================================================

void default_constants() {
  chassis.pid_drive_constants_set(16.0, 0.0, 110.0);
  chassis.pid_heading_constants_set(5.5, 0.0, 15.0);
  chassis.pid_turn_constants_set(4.5, 0.05, 16.0, 15.0);
  chassis.pid_swing_constants_set(6.0, 0.0, 65.0);
  chassis.pid_odom_angular_constants_set(6.5, 0.0, 52.5);
  chassis.pid_odom_boomerang_constants_set(5.8, 0.0, 32.5);

  chassis.pid_turn_exit_condition_set(50_ms, 3_deg, 150_ms, 5_deg, 250_ms, 250_ms);
  chassis.pid_swing_exit_condition_set(90_ms, 3_deg, 250_ms, 7_deg, 500_ms, 500_ms);
  chassis.pid_drive_exit_condition_set(25_ms, 1_in,300_ms, 3_in, 250_ms, 250_ms);

  chassis.pid_turn_chain_constant_set(3_deg);
  chassis.pid_swing_chain_constant_set(5_deg);
  chassis.pid_drive_chain_constant_set(3_in);

  chassis.slew_turn_constants_set(1_deg, 100);
  chassis.slew_drive_constants_set(5_in, 60);
  chassis.slew_swing_constants_set(5_in, 55);

  chassis.odom_turn_bias_set(0.9);
  chassis.odom_look_ahead_set(7_in);
  chassis.odom_boomerang_distance_set(16_in);
  chassis.odom_boomerang_dlead_set(0.625);

  chassis.pid_angle_behavior_set(ez::shortest);
}

// =========================================================================
// 2. CÁC HÀM PHỤ TRỢ ĐƠN GIẢN
// =========================================================================

// =========================================================================
// 2. CÁC HÀM PHỤ TRỢ DÙNG ODOMETRY
// =========================================================================

// Tiến / lùi thẳng bằng Odometry (đơn vị: inch)
// Nếu dis > 0 thì đi tới, dis < 0 thì đi lùi
void fd(double dis, int speed) {
  bool use_slew = (fabs(dis) > 8.0);
  chassis.pid_drive_set(dis, speed, use_slew);
  chassis.pid_wait();
}
void fd_async(double dis, int speed) {
  bool use_slew = (fabs(dis) > 8.0);
  chassis.pid_drive_set(dis, speed, use_slew);
}

// Xoay tại chỗ đến góc tuyệt đối (đơn vị: độ)
void turn(double degree, int speed) {
  chassis.pid_turn_set(degree, speed);
  chassis.pid_wait();
}
void swing(ez::e_swing side, double degree, int speed, int opp_speed = 0) {
  chassis.pid_swing_set(side, degree, speed, opp_speed);
  chassis.pid_wait();
}

// Hoặc tách riêng trái / phải cho gọn hơn khi viết auton:
void swing_L(double degree, int speed, int opp_speed = 0) {
  chassis.pid_swing_set(ez::LEFT_SWING, degree, speed, opp_speed);
  chassis.pid_wait();
}

void swing_R(double degree, int speed, int opp_speed = 0) {
  chassis.pid_swing_set(ez::RIGHT_SWING, degree, speed, opp_speed);
  chassis.pid_wait();
}

// (Tùy chọn) Di chuyển thẳng đến một tọa độ (X, Y) trên sân
// is_fwd = true là đi tới, false là đi lùi

void move_cascade(int power, uint32_t time_ms) {
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  cascade.move(power);
  delay(time_ms);
  cascade.brake();
}

void move_dr2b(int power, uint32_t time_ms) {
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.move(power);
  delay(time_ms);
  DR2B.brake();
}

// void spin_toggle_until_blue(uint32_t timeout) {
//   toggle.set_brake_mode(E_MOTOR_BRAKE_BRAKE);
//   uint32_t start = millis();
//   while (millis() - start < timeout) {
//     double hue = toggle_sensor.get_hue();
//     int proximity = toggle_sensor.get_proximity();
//     if (proximity > 100 && hue > 190 && hue < 250) break;
//     toggle.move(127);
//     delay(10);
//   }
//   toggle.brake();
// }

void spin_toggle_until_blue(uint32_t timeout = 800) {
  toggle.set_brake_mode(E_MOTOR_BRAKE_BRAKE);
  uint32_t start = millis();
  int confirm_count = 0; // Đếm số lần đọc đúng liên tiếp để chống nhiễu ánh sáng

  while (millis() - start < timeout) {
    double hue = toggle_sensor.get_hue();
    int proximity = toggle_sensor.get_proximity();

    // Nới nhẹ ngưỡng proximity (>= 60) và dải màu xanh dương (180 - 260) để bắt nhạy hơn
    bool is_blue = (proximity >= 60) && (hue > 180 && hue < 260);

    if (is_blue) {
      confirm_count++;
      // Xác nhận đúng 2 lần liên tiếp (20ms) thì dừng ngay lập tức -> tránh dừng nhầm do lóa sáng
      if (confirm_count >= 2) break;
    } else {
      confirm_count = 0;
    }

    // Chạy nhanh 127 lúc đầu; nếu thấy vật thể ở gần nhưng chưa đúng màu thì giảm xuống 80 để không quay lố
    int speed = (proximity >= 60) ? 80 : 127;
    toggle.move(speed);
    delay(10);
  }

  toggle.brake();
}

// void spin_toggle_until_red(uint32_t timeout) {
//   toggle.set_brake_mode(E_MOTOR_BRAKE_BRAKE);
//   uint32_t start = millis();
//   while (millis() - start < timeout) {
//     double hue = toggle_sensor.get_hue();
//     int proximity = toggle_sensor.get_proximity();
//     if (proximity > 100 && (hue < 20 || hue > 340)) break;
//     toggle.move(127);
//     delay(10);
//   }
//   toggle.brake();
// }

// Tối ưu xoay toggle tìm màu đỏ (có lọc nhiễu + tự hạ tốc độ khi gần + không block quá lâu)
void spin_toggle_until_red(uint32_t timeout = 800) {
  toggle.set_brake_mode(E_MOTOR_BRAKE_BRAKE);
  uint32_t start = millis();
  int confirm_count = 0; // Đếm số lần đọc đúng liên tiếp để chống nhiễu ánh sáng

  while (millis() - start < timeout) {
    double hue = toggle_sensor.get_hue();
    int proximity = toggle_sensor.get_proximity();

    // Nới nhẹ ngưỡng proximity (>= 60) và dải màu đỏ (nhỏ hơn 25 hoặc lớn hơn 335) để bắt nhạy hơn
    bool is_red = (proximity >= 60) && (hue < 25 || hue > 335);

    if (is_red) {
      confirm_count++;
      // Xác nhận đúng 2 lần liên tiếp (20ms) thì dừng ngay -> tránh dừng nhầm do lóa sáng
      if (confirm_count >= 2) break;
    } else {
      confirm_count = 0;
    }

    // Chạy nhanh 127 lúc đầu; khi thấy vật thể ở gần nhưng chưa đúng màu thì giảm xuống 80 để không quay lố
    int speed = (proximity >= 60) ? 80 : 127;
    toggle.move(speed);
    delay(10);
  }

  toggle.brake();
}

// Bản chạy song song bằng pros::Task (dùng kèm fd_async để không phải đứng chờ)
void spin_toggle_red_async(uint32_t timeout = 800) {
  pros::Task([timeout]() {
    spin_toggle_until_red(timeout);
  });
}

// =========================================================================
// 3. CÁC BÀI AUTON (Chuyển từ LemLib sang EZ-Template Odom)
// =========================================================================

void auto_alliance_1_blue() {
  // cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  // DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  // toggle_sensor.set_led_pwm(100);
  // toggle_sensor.set_integration_time(20);
  // delay(50);
  // spin_toggle_until_blue(1500);
  // fd_async(13,127);
  // move_cascade(127, 200);
  // move_dr2b(-127, 50);
  // //nâng casscade và đi tiến
  // chassis.pid_wait();
  // turn (90,127);
  // //xoay ra goal
  // fd(12,70);
  // //đi tới goal
  // move_cascade(-127, 150);
  // delay(80);
  // claw.set_value(true);
  // //ăn pin đầu
  // delay(100);
  // fd(-14,127);
  // turn(45,127);
  // fd_async(15.6,127);
  // move_cascade(-127, 100);
  // chassis.pid_wait();
  // fd(6.4,50);
  // claw.set_value(false);
  // delay(100);
  // fd_async(6,127);
  // move_cascade(127, 250);
  // chassis.pid_wait();
  // //lấy pin & cup 1
  
  // turn(180,127);
  // fd(22, 70);
  // move_cascade(-127, 80);

  // claw.set_value(true);
  // delay(50);
  // //ăn pin & cup 1
  // fd(-16.5,127);
  // turn(135,127);
  // fd_async(18,127);
  // move_cascade(-127, 300);
  // chassis.pid_wait();
  // fd(7,40);
  // claw.set_value(false);
  // //lấy pin & cup 2
  // delay(80);
  // fd_async(5,127);
  // move_cascade(127, 500);
  // chassis.pid_wait();
  // //ăn pin & cup 2
  // turn (273,127);
  // fd(18,127);
  // move_cascade(-127,100);
  // claw.set_value(true);
  // delay(100);
  // //ăn pin & cup 2
  // fd(-20,127);

  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle_sensor.set_led_pwm(100);
  toggle_sensor.set_integration_time(20);
  delay(50);
  spin_toggle_until_blue(1500);
  fd_async(12,127);
  move_cascade(127, 200);
  move_dr2b(-127, 100);
  //nâng casscade và đi tiến
  chassis.pid_wait();
  turn (90,127);
  //xoay ra goal
  fd(13,70);
  //đi tới goal
  move_cascade(-127, 150);
  delay(80);
  claw.set_value(true);
  //ăn pin đầu
  delay(100);
  fd(-13.8,127);
  turn(45,127);
  fd_async(16,127);
  move_cascade(-127, 100);
  chassis.pid_wait();
  fd(6.5,50);
  claw.set_value(false);
  delay(100);
  fd_async(6,127);
  move_cascade(127, 300);
  chassis.pid_wait();
  //lấy pin & cup 1
  
  turn(180,127);
  fd(23, 70);
  move_cascade(-127, 200);

  claw.set_value(true);
  delay(50);
  //ăn pin & cup 1
  fd(-14,127);
  turn(135,127);
  fd_async(17,127);
  move_cascade(-127, 300);
  chassis.pid_wait();
  fd(7,40);
  claw.set_value(false);
  //lấy pin & cup 2
  delay(80);
  fd_async(5,127);
  move_cascade(127, 600);
  chassis.pid_wait();
  //ăn pin & cup 2
  turn (280,127);
  fd(17,127);
  move_cascade(-127,100);
  claw.set_value(true);
  delay(100);
  //ăn pin & cup 2
  fd_async(-20,127);
  move_cascade(-127,300);
  chassis.pid_wait();
  turn(180,127);

}

void auto_alliance_2_blue() {
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle_sensor.set_led_pwm(100);
  toggle_sensor.set_integration_time(20);
  delay(50);
  spin_toggle_until_blue(1500);
  //
  move_cascade(127, 200);
  move_dr2b(-127, 50);
  swing_R(-55,127);
  //nâng casscade và đi tiến

  //xoay ra goal
  fd(12,50);
  //đi tới goal
  move_cascade(-127, 200);
  delay(80);
  claw.set_value(true);
  // //ăn pin 
  fd(-10,127);
  turn (-92,127);
  fd_async(5.2,127);
  move_cascade(-127, 200);
  chassis.pid_wait();
  swing_R(-175, 127);
  claw.set_value(false);
  // //an pin & cup o goc
  swing_R(-50, 127);
  move_cascade(127,300);
  fd(10,127);
  move_cascade(-127,150);
  claw.set_value(true);
  delay(100);
  fd(-15,127);
  turn(90,127);
  fd_async(20,127);
  move_cascade(-127,200);
  chassis.pid_wait();
  //xong
}
void auto_alliance_3_blue() {
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle_sensor.set_led_pwm(100);
  toggle_sensor.set_integration_time(20);
  delay(50);
  spin_toggle_until_blue(1500);
  fd_async(12,127);
  move_cascade(127, 200);
  move_dr2b(-127, 100);
  //nâng casscade và đi tiến
  chassis.pid_wait();
  turn (-90,127);
  //xoay ra goal
  fd(13,70);
  //đi tới goal
  move_cascade(-127, 150);
  delay(80);
  claw.set_value(true);
  //ăn pin đầu
  delay(100);
  fd(-13.8,127);
  turn(-45,127);
  fd_async(16,127);
  move_cascade(-127, 100);
  chassis.pid_wait();
  fd(6.5,50);
  claw.set_value(false);
  delay(100);
  fd_async(6,127);
  move_cascade(127, 300);
  chassis.pid_wait();
  //lấy pin & cup 1
  
  turn(-180,127);
  fd(23, 70);
  move_cascade(-127, 200);

  claw.set_value(true);
  delay(50);
  //ăn pin & cup 1
  fd(-14,127);
  turn(-135,127);
  fd_async(17,127);
  move_cascade(-127, 300);
  chassis.pid_wait();
  fd(7,40);
  claw.set_value(false);
  //lấy pin & cup 2
  delay(80);
  fd_async(5,127);
  move_cascade(127, 600);
  chassis.pid_wait();
  //ăn pin & cup 2
  turn (-280,127);
  fd(17,127);
  move_cascade(-127,100);
  claw.set_value(true);
  delay(100);
  //ăn pin & cup 2
  fd_async(-20,127);
  move_cascade(-127,300);
  chassis.pid_wait();
  turn(-90,127);

}

void auto_alliance_1_red() {
  //chạy đc bên đỏ
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle_sensor.set_led_pwm(100);
  toggle_sensor.set_integration_time(20);
  delay(50);
  spin_toggle_until_red(1500);
  fd_async(12,127);
  move_cascade(127, 200);
  move_dr2b(-127, 100);
  //nâng casscade và đi tiến
  chassis.pid_wait();
  turn (90,127);
  //xoay ra goal
  fd(13,70);
  //đi tới goal
  move_cascade(-127, 150);
  delay(80);
  claw.set_value(true);
  //ăn pin đầu
  delay(100);
  fd(-13.8,127);
  turn(45,127);
  fd_async(16,127);
  move_cascade(-127, 100);
  chassis.pid_wait();
  fd(6.5,50);
  claw.set_value(false);
  delay(100);
  fd_async(6,127);
  move_cascade(127, 300);
  chassis.pid_wait();
  //lấy pin & cup 1
  
  turn(180,127);
  fd(23, 70);
  move_cascade(-127, 200);

  claw.set_value(true);
  delay(50);
  //ăn pin & cup 1
  fd(-14,127);
  turn(135,127);
  fd_async(17,127);
  move_cascade(-127, 300);
  chassis.pid_wait();
  fd(7,40);
  claw.set_value(false);
  //lấy pin & cup 2
  delay(80);
  fd_async(5,127);
  move_cascade(127, 600);
  chassis.pid_wait();
  //ăn pin & cup 2
  turn (280,127);
  fd(17,127);
  move_cascade(-127,100);
  claw.set_value(true);
  delay(100);
  //ăn pin & cup 2
  fd_async(-20,127);
  move_cascade(-127,300);
  chassis.pid_wait();
  turn(180,127);

}

void auto_alliance_2_red() {
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle_sensor.set_led_pwm(100);
  toggle_sensor.set_integration_time(20);
  delay(50);
  spin_toggle_until_red(1500);
  //
  move_cascade(127, 200);
  move_dr2b(-127, 50);
  swing_R(-55,127);
  //nâng casscade và đi tiến

  //xoay ra goal
  fd(12,50);
  //đi tới goal
  move_cascade(-127, 200);
  delay(80);
  claw.set_value(true);
  // //ăn pin 
  fd(-10,127);
  turn (-92,127);
  fd_async(5.2,127);
  move_cascade(-127, 200);
  chassis.pid_wait();
  swing_R(-175, 127);
  claw.set_value(false);
  // //an pin & cup o goc
  swing_R(-50, 127);
  move_cascade(127,300);
  fd(10,127);
  move_cascade(-127,150);
  claw.set_value(true);
  delay(100);
  fd(-15,127);
  turn(90,127);
  fd_async(20,127);
  move_cascade(-127,200);
  chassis.pid_wait();
  //xong
}

void auto_alliance_3_red() {
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle_sensor.set_led_pwm(100);
  toggle_sensor.set_integration_time(20);
  delay(50);
  spin_toggle_until_red(1500);
  fd_async(12,127);
  move_cascade(127, 200);
  move_dr2b(-127, 100);
  //nâng casscade và đi tiến
  chassis.pid_wait();
  turn (-90,127);
  //xoay ra goal
  fd(13,70);
  //đi tới goal
  move_cascade(-127, 150);
  delay(80);
  claw.set_value(true);
  //ăn pin đầu
  delay(100);
  fd(-13.8,127);
  turn(-45,127);
  fd_async(16,127);
  move_cascade(-127, 100);
  chassis.pid_wait();
  fd(6.5,50);
  claw.set_value(false);
  delay(100);
  fd_async(6,127);
  move_cascade(127, 300);
  chassis.pid_wait();
  //lấy pin & cup 1
  
  turn(-180,127);
  fd(23, 70);
  move_cascade(-127, 200);

  claw.set_value(true);
  delay(50);
  //ăn pin & cup 1
  fd(-14,127);
  turn(-135,127);
  fd_async(17,127);
  move_cascade(-127, 300);
  chassis.pid_wait();
  fd(7,40);
  claw.set_value(false);
  //lấy pin & cup 2
  delay(80);
  fd_async(5,127);
  move_cascade(127, 600);
  chassis.pid_wait();
  //ăn pin & cup 2
  turn (-280,127);
  fd(17,127);
  move_cascade(-127,100);
  claw.set_value(true);
  delay(100);
  //ăn pin & cup 2
  fd_async(-20,127);
  move_cascade(-127,300);
  chassis.pid_wait();
  turn(-90,127);

}
void auto_skills(){
  cascade.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  DR2B.set_brake_mode(E_MOTOR_BRAKE_HOLD);
  toggle_sensor.set_led_pwm(100);
  toggle_sensor.set_integration_time(20);
  delay(50);
  spin_toggle_until_red(1500);
  fd_async(12,127);
  move_cascade(127, 200);
  move_dr2b(-127, 100);
  //nâng casscade và đi tiến
  chassis.pid_wait();
  turn (90,127);
  //xoay ra goal
  fd(13,70);
  //đi tới goal
  move_cascade(-127, 150);
  delay(80);
  claw.set_value(true);
  //ăn pin đầu
  delay(100);
  fd(-13.8,127);
  turn(45,127);
  fd_async(16,127);
  move_cascade(-127, 100);
  chassis.pid_wait();
  fd(6.5,50);
  claw.set_value(false);
  delay(100);
  fd_async(6,127);
  move_cascade(127, 300);
  chassis.pid_wait();
  //lấy pin & cup 1
  
  turn(180,127);
  fd(23, 70);
  move_cascade(-127, 200);

  claw.set_value(true);
  delay(50);
  //ăn pin & cup 1
  fd(-14,127);
  turn(135,127);
  fd_async(17,127);
  move_cascade(-127, 300);
  chassis.pid_wait();
  fd(7,40);
  claw.set_value(false);
  //lấy pin & cup 2
  delay(80);
  fd_async(5,127);
  move_cascade(127, 600);
  chassis.pid_wait();
  //ăn pin & cup 2
  turn (270,127);
  fd(25,70);
  move_cascade(-127,100);
  claw.set_value(true);
  delay(100);
  //ăn pin & cup 2
  fd_async(-30,127);
  move_cascade(-127,400);
  chassis.pid_wait();
  fd(3,127);
  turn(180,127);
  fd(8,127);
  fd(5,50);
  claw.set_value(false);
  //lấy load 1
  fd_async(-11, 127);
  chassis.pid_wait();
  turn(-90,127);
  move_dr2b(127,800);
  fd_async(25,60);
  move_cascade(127,200);
  chassis.pid_wait();
  move_cascade(-127,100);
  claw.set_value(true);
  //ăn load 1
  delay(100);
  fd_async(-30, 80);
  move_cascade(-127,200);
  delay(50);
  move_dr2b(-127,550);
  chassis.pid_wait();
  fd(3,127);
  turn(180,127);
  fd(8,127);
  fd(5,50);
  claw.set_value(false);
  //lấy load 2
  fd_async(-11, 127);
  chassis.pid_wait();
  turn(-90,127);
  move_dr2b(127,800);
  fd_async(25,60);
  move_cascade(127,500);
  chassis.pid_wait();
  delay(200);
  move_cascade(-127,200);
  claw.set_value(true);
  delay(100);
  //ăn load 2
  delay(100);
  fd_async(-30, 80);
  move_cascade(-127,200);
  delay(50);
  move_dr2b(-127,550);
  chassis.pid_wait();
  fd(3,127);
  turn(180,127);
  fd(8,127);
  fd(5,50);
  claw.set_value(false);
  //lấy load 3
  fd_async(-11, 127);
  chassis.pid_wait();
  turn(-90,127);
  move_dr2b(127,800);
  fd_async(25,60);
  move_cascade(127,850);
  chassis.pid_wait();
  fd_async(10,30);
  delay(500);
  move_cascade(-127,200);
  claw.set_value(true);
  delay(100);
  //ăn load 3
  delay(100);
  fd_async(-30, 80);
  move_cascade(-127,800);
  delay(100);
  move_dr2b(-127,550);
  chassis.pid_wait();
  fd(3,127);
  turn(180,127);
  fd(8,127);
  fd(5,50);
  claw.set_value(false);
  //lấy load 4
  fd(-8,127);
  turn(-45,127);
  fd_async(50,127);
  move_cascade(127,100);
  chassis.pid_wait();
  fd_async(20, 80);
  move_cascade(127,400);
  chassis.pid_wait();
  move_cascade(-127,200);
  claw.set_value(true);
  delay(100);
  fd_async(-10,127);
  move_cascade(-127,300);
  chassis.pid_wait();
  // swing_L(90,110,90);

}
void test(){

}

// ///
// // Drive Example
// ///
// void drive_example() {
//   // The first parameter is target inches
//   // The second parameter is max speed the robot will drive at
//   // The third parameter is a boolean (true or false) for enabling/disabling a slew at the start of drive motions
//   // for slew, only enable it when the drive distance is greater than the slew distance + a few inches

//   chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();

//   chassis.pid_drive_set(-12_in, DRIVE_SPEED);
//   chassis.pid_wait();

//   chassis.pid_drive_set(-12_in, DRIVE_SPEED);
//   chassis.pid_wait();
// }

// ///
// // Turn Example
// ///
// void turn_example() {
//   // The first parameter is the target in degrees
//   // The second parameter is max speed the robot will drive at

//   chassis.pid_turn_set(90_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_turn_set(45_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_turn_set(0_deg, TURN_SPEED);
//   chassis.pid_wait();
// }

// ///
// // Combining Turn + Drive
// ///
// void drive_and_turn() {
//   chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();

//   chassis.pid_turn_set(45_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_turn_set(-45_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_turn_set(0_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_drive_set(-24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();
// }

// ///
// // Wait Until and Changing Max Speed
// ///
// void wait_until_change_speed() {
//   // pid_wait_until will wait until the robot gets to a desired position

//   // When the robot gets to 6 inches slowly, the robot will travel the remaining distance at full speed
//   chassis.pid_drive_set(24_in, 30, true);
//   chassis.pid_wait_until(6_in);
//   chassis.pid_speed_max_set(DRIVE_SPEED);  // After driving 6 inches at 30 speed, the robot will go the remaining distance at DRIVE_SPEED
//   chassis.pid_wait();

//   chassis.pid_turn_set(45_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_turn_set(-45_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_turn_set(0_deg, TURN_SPEED);
//   chassis.pid_wait();

//   // When the robot gets to -6 inches slowly, the robot will travel the remaining distance at full speed
//   chassis.pid_drive_set(-24_in, 30, true);
//   chassis.pid_wait_until(-6_in);
//   chassis.pid_speed_max_set(DRIVE_SPEED);  // After driving 6 inches at 30 speed, the robot will go the remaining distance at DRIVE_SPEED
//   chassis.pid_wait();
// }

// ///
// // Swing Example
// ///
// void swing_example() {
//   // The first parameter is ez::LEFT_SWING or ez::RIGHT_SWING
//   // The second parameter is the target in degrees
//   // The third parameter is the speed of the moving side of the drive
//   // The fourth parameter is the speed of the still side of the drive, this allows for wider arcs

//   chassis.pid_swing_set(ez::LEFT_SWING, 45_deg, SWING_SPEED, 45);
//   chassis.pid_wait();

//   chassis.pid_swing_set(ez::RIGHT_SWING, 0_deg, SWING_SPEED, 45);
//   chassis.pid_wait();

//   chassis.pid_swing_set(ez::RIGHT_SWING, 45_deg, SWING_SPEED, 45);
//   chassis.pid_wait();

//   chassis.pid_swing_set(ez::LEFT_SWING, 0_deg, SWING_SPEED, 45);
//   chassis.pid_wait();
// }

// ///
// // Motion Chaining
// ///
// void motion_chaining() {
//   // Motion chaining is where motions all try to blend together instead of individual movements.
//   // This works by exiting while the robot is still moving a little bit.
//   // To use this, replace pid_wait with pid_wait_quick_chain.
//   chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();

//   chassis.pid_turn_set(45_deg, TURN_SPEED);
//   chassis.pid_wait_quick_chain();

//   chassis.pid_turn_set(-45_deg, TURN_SPEED);
//   chassis.pid_wait_quick_chain();

//   chassis.pid_turn_set(0_deg, TURN_SPEED);
//   chassis.pid_wait();

//   // Your final motion should still be a normal pid_wait
//   chassis.pid_drive_set(-24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();
// }

// ///
// // Auto that tests everything
// ///
// void combining_movements() {
//   chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();

//   chassis.pid_turn_set(45_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_swing_set(ez::RIGHT_SWING, -45_deg, SWING_SPEED, 45);
//   chassis.pid_wait();

//   chassis.pid_turn_set(0_deg, TURN_SPEED);
//   chassis.pid_wait();

//   chassis.pid_drive_set(-24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();
// }

// ///
// // Interference example
// ///
// void tug(int attempts) {
//   for (int i = 0; i < attempts - 1; i++) {
//     // Attempt to drive backward
//     printf("i - %i", i);
//     chassis.pid_drive_set(-12_in, 127);
//     chassis.pid_wait();

//     // If failsafed...
//     if (chassis.interfered) {
//       chassis.drive_sensor_reset();
//       chassis.pid_drive_set(-2_in, 20);
//       pros::delay(1000);
//     }
//     // If the robot successfully drove back, return
//     else {
//       return;
//     }
//   }
// }

// // If there is no interference, the robot will drive forward and turn 90 degrees.
// // If interfered, the robot will drive forward and then attempt to drive backward.
// void interfered_example() {
//   chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();

//   if (chassis.interfered) {
//     tug(3);
//     return;
//   }

//   chassis.pid_turn_set(90_deg, TURN_SPEED);
//   chassis.pid_wait();
// }

// ///
// // Odom Drive PID
// ///
// void odom_drive_example() {
//   // This works the same as pid_drive_set, but it uses odom instead!
//   // You can replace pid_drive_set with pid_odom_set and your robot will
//   // have better error correction.

//   chassis.pid_odom_set(24_in, DRIVE_SPEED, true);
//   chassis.pid_wait();

//   chassis.pid_odom_set(-12_in, DRIVE_SPEED);
//   chassis.pid_wait();

//   chassis.pid_odom_set(-12_in, DRIVE_SPEED);
//   chassis.pid_wait();
// }

// ///
// // Odom Pure Pursuit
// ///
// void odom_pure_pursuit_example() {
//   // Drive to 0, 30 and pass through 6, 10 and 0, 20 on the way, with slew
//   chassis.pid_odom_set({{{6_in, 10_in}, fwd, DRIVE_SPEED},
//                         {{0_in, 20_in}, fwd, DRIVE_SPEED},
//                         {{0_in, 30_in}, fwd, DRIVE_SPEED}},
//                        true);
//   chassis.pid_wait();

//   // Drive to 0, 0 backwards
//   chassis.pid_odom_set({{0_in, 0_in}, rev, DRIVE_SPEED},
//                        true);
//   chassis.pid_wait();
// }

// ///
// // Odom Pure Pursuit Wait Until
// ///
// void odom_pure_pursuit_wait_until_example() {
//   chassis.pid_odom_set({{{0_in, 24_in}, fwd, DRIVE_SPEED},
//                         {{12_in, 24_in}, fwd, DRIVE_SPEED},
//                         {{24_in, 24_in}, fwd, DRIVE_SPEED}},
//                        true);
//   chassis.pid_wait_until_index(1);  // Waits until the robot passes 12, 24
//   // Intake.move(127);  // Set your intake to start moving once it passes through the second point in the index
//   chassis.pid_wait();
//   // Intake.move(0);  // Turn the intake off
// }

// ///
// // Odom Boomerang
// ///
// void odom_boomerang_example() {
//   chassis.pid_odom_set({{0_in, 24_in, 45_deg}, fwd, DRIVE_SPEED},
//                        true);
//   chassis.pid_wait();

//   chassis.pid_odom_set({{0_in, 0_in, 0_deg}, rev, DRIVE_SPEED},
//                        true);
//   chassis.pid_wait();
// }

// ///
// // Odom Boomerang Injected Pure Pursuit
// ///
// void odom_boomerang_injected_pure_pursuit_example() {
//   chassis.pid_odom_set({{{0_in, 24_in, 45_deg}, fwd, DRIVE_SPEED},
//                         {{12_in, 24_in}, fwd, DRIVE_SPEED},
//                         {{24_in, 24_in}, fwd, DRIVE_SPEED}},
//                        true);
//   chassis.pid_wait();

//   chassis.pid_odom_set({{0_in, 0_in, 0_deg}, rev, DRIVE_SPEED},
//                        true);
//   chassis.pid_wait();
// }

// ///
// // Calculate the offsets of your tracking wheels
// ///
// void measure_offsets() {
//   // Number of times to test
//   int iterations = 10;

//   // Our final offsets
//   double l_offset = 0.0, r_offset = 0.0, b_offset = 0.0, f_offset = 0.0;

//   // Reset all trackers if they exist
//   if (chassis.odom_tracker_left != nullptr) chassis.odom_tracker_left->reset();
//   if (chassis.odom_tracker_right != nullptr) chassis.odom_tracker_right->reset();
//   if (chassis.odom_tracker_back != nullptr) chassis.odom_tracker_back->reset();
//   if (chassis.odom_tracker_front != nullptr) chassis.odom_tracker_front->reset();
  
//   for (int i = 0; i < iterations; i++) {
//     // Reset pid targets and get ready for running an auton
//     chassis.pid_targets_reset();
//     chassis.drive_imu_reset();
//     chassis.drive_sensor_reset();
//     chassis.drive_brake_set(MOTOR_BRAKE_HOLD);
//     chassis.odom_xyt_set(0_in, 0_in, 0_deg);
//     double imu_start = chassis.odom_theta_get();
//     double target = i % 2 == 0 ? 90 : 270;  // Switch the turn target every run from 270 to 90

//     // Turn to target at half power
//     chassis.pid_turn_set(target, 63, ez::raw);
//     chassis.pid_wait();
//     pros::delay(250);

//     // Calculate delta in angle
//     double t_delta = util::to_rad(fabs(util::wrap_angle(chassis.odom_theta_get() - imu_start)));

//     // Calculate delta in sensor values that exist
//     double l_delta = chassis.odom_tracker_left != nullptr ? chassis.odom_tracker_left->get() : 0.0;
//     double r_delta = chassis.odom_tracker_right != nullptr ? chassis.odom_tracker_right->get() : 0.0;
//     double b_delta = chassis.odom_tracker_back != nullptr ? chassis.odom_tracker_back->get() : 0.0;
//     double f_delta = chassis.odom_tracker_front != nullptr ? chassis.odom_tracker_front->get() : 0.0;

//     // Calculate the radius that the robot traveled
//     l_offset += l_delta / t_delta;
//     r_offset += r_delta / t_delta;
//     b_offset += b_delta / t_delta;
//     f_offset += f_delta / t_delta;
//   }

//   // Average all offsets
//   l_offset /= iterations;
//   r_offset /= iterations;
//   b_offset /= iterations;
//   f_offset /= iterations;

//   // Set new offsets to trackers that exist
//   if (chassis.odom_tracker_left != nullptr) chassis.odom_tracker_left->distance_to_center_set(l_offset);
//   if (chassis.odom_tracker_right != nullptr) chassis.odom_tracker_right->distance_to_center_set(r_offset);
//   if (chassis.odom_tracker_back != nullptr) chassis.odom_tracker_back->distance_to_center_set(b_offset);
//   if (chassis.odom_tracker_front != nullptr) chassis.odom_tracker_front->distance_to_center_set(f_offset);
// }
// void auton_test(){
//   chassis.pid_odom_set({{{0_in, 15_in, 70_deg}, fwd, DRIVE_SPEED},
//                             {{-3_in, 8_in, 90_deg}, fwd, DRIVE_SPEED},
//                         {{15_in, 15_in, 90_deg}, fwd, DRIVE_SPEED}},
//                        true);
//   chassis.pid_wait();
// }



// . . .
// Make your own autonomous functions here!
// . . .