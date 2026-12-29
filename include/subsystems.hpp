#pragma once

#include "EZ-Template/api.hpp"
#include "api.h"
using namespace pros;

extern Drive chassis;

inline MotorGroup cascade({1, -10}, MotorGearset::blue);
inline Motor DR2B(-2, MotorGearset::red);
inline MotorGroup toggle({-13,16}, MotorGearset::green);
inline Distance claw_sensor(3);
inline Optical toggle_sensor(4);
inline adi::Pneumatics claw('F', false);
inline adi::Pneumatics toggle_piston('G', false);
inline adi::Pneumatics move_cuppin('H', false);
// Your motors, sensors, etc. should go here.  Below are examples

// inline pros::Motor intake(1);
// inline pros::adi::DigitalIn limit_switch('A');