
#ifndef SENSOR_H
#define SENSOR_H

#include <stdbool.h>
#include "pwm.h"
#include "IO_Ports.h"
#include "AD.h"
#include "RC_Servo.h"

// PWM Pins
#define LEFT_PWM    PWM_PORTY10
#define RIGHT_PWM   PWM_PORTY12

// Motor Pins
#define MOTOR_PORT  PORTX

#define IN1 PIN3
#define IN2 PIN4
#define IN3 PIN5
#define IN4 PIN6

// Bumper Analog Pins
#define LEFT_BUMPER  AD_PORTW5
#define RIGHT_BUMPER AD_PORTW6

// IR Tape Sensor Ports
#define FRONT_IR_PORT PORTV
#define BACK_IR_PORT  PORTW

// PORTV
#define FRONT_LEFT_IR  PIN5
#define FRONT_IR   PIN6
#define FRONT_RIGHT_IR PIN7
#define CENTER_IR   PIN8
#define OTHER_SIDE_IR PIN3

// PORTW
#define RIGHT_IR       PIN3
#define BACK_IR   PIN4
#define SIDE_IR   PIN7

// FLYWHEEL
#define FLYWHEEL1_PIN PWM_PORTX11 // left
#define FLYWHEEL2_PIN PWM_PORTY04 // right

// Servo Pin
#define SERVO_PIN RC_PORTZ08

// Beacon Detector Pin
#define BEACON_DETECTOR_PIN AD_PORTW8

// Motor States
typedef enum {
    STOP,
    FORWARD_DRIVE,
    REAR_DRIVE,
    TURN_LEFT,
    TURN_RIGHT,
    DIFFERENTIAL_LEFT_DRIVE,
    DIFFERENTIAL_RIGHT_DRIVE
} MotorState;

// Bumper States
typedef enum {
    BUMPER_LEFT,
    BUMPER_RIGHT
} BumperEnum;

// IR Tape Sensor States
typedef enum {
    IR_FRONT_LEFT,
    IR_FRONT,
    IR_FRONT_RIGHT,
    IR_CENTER,
    IR_RIGHT,
    IR_BACK,
    IR_SIDE,
    IR_OTHER_SIDE
} IrTapeSensorEnum;

// Initialization
void Motor_Init(void);
void Bumper_Sensor_Init(void);
void IR_Tape_Sensor_Init(void);
void Servo_Init(void);

// Motor Control
void Motor_Control(MotorState state, unsigned int motor_speed);

// Sensor Reading
uint8_t Read_Bumper();
bool Read_IR_Tape_Sensor(IrTapeSensorEnum ir_enum);

// Servo Control
void FeedBall();
void Servo_Reset();

// Flywheel Motor Control
void Flywheel_Start();
void Flywheel_Stop();

#endif
