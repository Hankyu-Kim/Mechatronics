#include <BOARD.h>
#include <xc.h>
#include <stdio.h>
#include <AD.h>
//#include "ES_Configure.h"
//#include "ES_Framework.h"
#include <sensor.h>
#include <RC_Servo.h>

// ==========================================
// Main
// ==========================================

int main(void)
{
    // ======================================
    // Initialization
    // ======================================

    BOARD_Init();
    printf("BOARD INITIALIZED\r\n");
    PWM_Init();

    Motor_Init();
    Bumper_Sensor_Init();
    IR_Tape_Sensor_Init();
    
    // flywheel
    Flywheel_Motor_Init();
    
    // servo
    Servo_Init();
    
    // beacon detector
    Beacon_Detector_Init();
    
    // ======================================
    // Test
    // ======================================

    while (1)
    {
//        // Motor Test
//        Motor_Control(FRONT_DRIVE, 750);
//
//        // Bumper Test
//        printf("Bumper Left : %d\r\n",
//               Read_Bumper(BUMPER_LEFT));
//
//        printf("Bumper Right: %d\r\n",
//               Read_Bumper(BUMPER_RIGHT));
//
//        // IR Tape Sensor Test (PORTV)
//        printf("IR Front  : %d\r\n",
//               Read_IR_Tape_Sensor(IR_FRONT));
//
//        printf("IR Left   : %d\r\n",
//               Read_IR_Tape_Sensor(IR_LEFT));
//
//        printf("IR Center : %d\r\n",
//               Read_IR_Tape_Sensor(IR_CENTER));
//
//        printf("IR Right  : %d\r\n",
//               Read_IR_Tape_Sensor(IR_RIGHT));
//
//        // IR Tape Sensor Test (PORTW)
//        printf("IR Back   : %d\r\n",
//               Read_IR_Tape_Sensor(IR_BACK));
//
//        printf("IR Side 1 : %d\r\n",
//               Read_IR_Tape_Sensor(IR_SIDE_ONE));
//
//        printf("IR Side 2 : %d\r\n",
//               Read_IR_Tape_Sensor(IR_SIDE_TWO));
//
//        printf("IR Side 3 : %d\r\n",
//               Read_IR_Tape_Sensor(IR_SIDE_THREE));
        
//        // Servo test
//        RC_SetPulseTime(RC_PORTZ08, 1000); // starting position
//        for (volatile int i = 0; i < 900000; i++); // wait for second
//        RC_SetPulseTime(RC_PORTZ08, 1850); // feed ball
//        for (volatile int i = 0; i < 900000; i++); // wait for second
//        
//        // Fly wheel test
//        IO_PortsSetPortOutputs(PORTX, PIN7 | PIN8);
//        IO_PortsWritePort(PORTX, PIN7 | PIN8);
//        for (volatile int i = 0; i < 1200000; i++);
//        IO_PortsClearPortBits(PORTX, PIN7 | PIN8);
//        for (volatile int i = 0; i < 1200000; i++);

//        int beacon_threshold = 1000;
        
        int value = AD_ReadADPin(BEACON_DETECTOR_PIN);
        printf("value : %d \r\n", value);

//        return (value > beacon_threshold);
    }

    return 0;
}