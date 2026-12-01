
#include "sensor.h"

int bumper_threshold = 1000;
int beacon_threshold = 500;

// ==========================================
// Initialization
// ==========================================

void Motor_Init(void)
{
    PWM_SetFrequency(2000);
    PWM_AddPins(LEFT_PWM | RIGHT_PWM);

    IO_PortsSetPortOutputs(
        MOTOR_PORT,
        IN1 | IN2 | IN3 | IN4
    );

    Motor_Control(STOP, 0);
}

void Bumper_Sensor_Init(void)
{
    AD_Init();
    AD_AddPins(LEFT_BUMPER | RIGHT_BUMPER);
}

void IR_Tape_Sensor_Init(void)
{
    IO_PortsSetPortInputs(
        FRONT_IR_PORT,
        FRONT_LEFT_IR | FRONT_IR | FRONT_RIGHT_IR | CENTER_IR | OTHER_SIDE_IR
    );

    IO_PortsSetPortInputs(
        BACK_IR_PORT,
        RIGHT_IR | CENTER_IR | SIDE_IR
    );
}

void Flywheel_Motor_Init(void)
{
    PWM_SetFrequency(2000);
    PWM_AddPins(FLYWHEEL1_PIN | FLYWHEEL2_PIN);
}

void Servo_Init(void)
{
    RC_Init();
    RC_AddPins(SERVO_PIN);
    RC_SetPulseTime(SERVO_PIN, 1000); // starting position
}

void Beacon_Detector_Init(void)
{
    AD_Init();
    AD_AddPins(BEACON_DETECTOR_PIN);
}

// ==========================================
// Motor Control
// ==========================================

#define LEFT_MOTOR_SCALE  (7.53f / 8.0f)
#define DIFFERENTIAL_SCALE 0.8f

void Motor_Control(MotorState state, unsigned int motor_speed)
{
    unsigned int left_speed = motor_speed;
    unsigned int right_speed = motor_speed;

    switch (state)
    {
        case FORWARD_DRIVE:
            IO_PortsWritePort(MOTOR_PORT, IN1 | IN3);
            break;

        case REAR_DRIVE:
            IO_PortsWritePort(MOTOR_PORT, IN2 | IN4);
            break;

        case TURN_LEFT:
            IO_PortsWritePort(MOTOR_PORT, IN2 | IN3);
            break;

        case TURN_RIGHT:
            IO_PortsWritePort(MOTOR_PORT, IN1 | IN4);
            break;

//        case DIFFERENTIAL_LEFT_DRIVE:
//            left_speed = motor_speed * DIFFERENTIAL_SCALE;
//            IO_PortsWritePort(MOTOR_PORT, IN1 | IN3);
//            break;
//
//        case DIFFERENTIAL_RIGHT_DRIVE:
//            right_speed = motor_speed * DIFFERENTIAL_SCALE;
//            IO_PortsWritePort(MOTOR_PORT, IN1 | IN3);
//            break;

        case STOP:
            IO_PortsClearPortBits(MOTOR_PORT, IN1 | IN2 | IN3 | IN4);
            left_speed = 0;
            right_speed = 0;
            break;
    }

    // Left motor calibration
    left_speed = left_speed * LEFT_MOTOR_SCALE;

    // Apply PWM duty cycles
    PWM_SetDutyCycle(LEFT_PWM, left_speed);
    PWM_SetDutyCycle(RIGHT_PWM, right_speed);
}

// ==========================================
// Bumper Sensor
// ==========================================

uint8_t Read_Bumper()
{
    int left = AD_ReadADPin(LEFT_BUMPER);
    if (left > bumper_threshold) {
        return 2;
    }
    
    int right = AD_ReadADPin(RIGHT_BUMPER);
    if (right > bumper_threshold) {
        return 1;
    }
    
    

    return 0;
}

// ==========================================
// IR Tape Sensor
// ==========================================

bool Read_IR_Tape_Sensor(IrTapeSensorEnum ir_enum)
{
    unsigned int read_port;
    unsigned int read_pin;

    switch (ir_enum)
    {
        case IR_FRONT_LEFT:
            read_port = FRONT_IR_PORT;
            read_pin = FRONT_LEFT_IR;
            break;
            
        case IR_FRONT:
            read_port = FRONT_IR_PORT;
            read_pin = FRONT_IR;
            break;
            
        case IR_FRONT_RIGHT:
            read_port = FRONT_IR_PORT;
            read_pin = FRONT_RIGHT_IR;
            break;

        case IR_CENTER:
            read_port = FRONT_IR_PORT;
            read_pin = CENTER_IR;
            break;

        case IR_RIGHT:
            read_port = BACK_IR_PORT;
            read_pin = RIGHT_IR;
            break;

        case IR_BACK:
            read_port = BACK_IR_PORT;
            read_pin = BACK_IR;
            break;

        case IR_SIDE:
            read_port = BACK_IR_PORT;
            read_pin = SIDE_IR;
            break;

        case IR_OTHER_SIDE:
            read_port = FRONT_IR_PORT;
            read_pin = OTHER_SIDE_IR;
            break;

        default:
            return false;
    }

    unsigned int data = IO_PortsReadPort(read_port);

    return ((data & read_pin) != 0);
}

void Flywheel_Start()
{
    PWM_SetDutyCycle(FLYWHEEL1_PIN, 350);
    PWM_SetDutyCycle(FLYWHEEL2_PIN, 350);
}

void Feed_Ball()
{
    RC_SetPulseTime(SERVO_PIN, 1850); // feed ball
}

void Servo_Reset()
{
    RC_SetPulseTime(SERVO_PIN, 1000); // Servo motor come back to starting position
}

void Flywheel_Stop()
{
    PWM_SetDutyCycle(FLYWHEEL1_PIN, 0);
    PWM_SetDutyCycle(FLYWHEEL2_PIN, 0);
//    RC_SetPulseTime(SERVO_PIN, 1000);
}

bool Read_Beacon_Detector()
{
    int value = AD_ReadADPin(BEACON_DETECTOR_PIN);
    
//    printf("value : %d", value);
    
    return (value < beacon_threshold); // low(detected) = 1, high(not detected) = 0 
}