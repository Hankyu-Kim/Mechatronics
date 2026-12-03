/*
 * File: TemplateFSM.c
 * Author: J. Edward Carryer
 * Modified: Gabriel H Elkaim
 *
 * Template file to set up a Flat State Machine to work with the Events and Services
 * Frameword (ES_Framework) on the Uno32 for the CMPE-118/L class. Note that this file
 * will need to be modified to fit your exact needs, and most of the names will have
 * to be changed to match your code.
 *
 * This is provided as an example and a good place to start.
 *
 *Generally you will just be modifying the statenames and the run function
 *However make sure you do a find and replace to convert every instance of
 *  "Template" to your current state machine's name
 * History
 * When           Who     What/Why
 * -------------- ---     --------
 * 09/13/13 15:17 ghe      added tattletail functionality and recursive calls
 * 01/15/12 11:12 jec      revisions for Gen2 framework
 * 11/07/11 11:26 jec      made the queue static
 * 10/30/11 17:59 jec      fixed references to CurrentEvent in RunTemplateSM()
 * 10/23/11 18:20 jec      began conversion from SMTemplate.c (02/20/07 rev)
 */


/*******************************************************************************
 * MODULE #INCLUDE                                                             *
 ******************************************************************************/

#include "ES_Configure.h"
#include "ES_Framework.h"

#include "TemplateFSM.h"
#include <BOARD.h>
//Uncomment these for the Roaches
//#include "roach.h"
//#include "RoachFrameworkEvents.h"
#include <stdio.h>
#include "sensor.h"


/*******************************************************************************
 * MODULE #DEFINES                                                             *
 ******************************************************************************/


/*******************************************************************************
 * PRIVATE FUNCTION PROTOTYPES                                                 *
 ******************************************************************************/
/* Prototypes for private functions for this machine. They should be functions
   relevant to the behavior of this state machine.*/


/*******************************************************************************
 * PRIVATE MODULE VARIABLES                                                            *
 ******************************************************************************/

/* You will need MyPriority and the state variable; you may need others as well.
 * The type of state variable should match that of enum in header file. */

typedef enum {
    InitPState,
    INIT_STOPPING,
    RUNNING,
    ALLIGNING,
    ALLIGNING2,
    ON_TAPE,
    TURNING,
    CORRECTING_LEFT,
    CORRECTING_RIGHT,
    DETOUR_DRIVE_BACK,
    DETOUR_RIGHT_TURN,
    DETOUR_DRIVE_FORWARD,
    DETOUR_LEFT_TURN,
    DETOUR_DRIVE_FORWARD2,
    DETOUR_LEFT_TURN2,
    DETOUR_DRIVE_FORWARD3,
    DETOUR_RIGHT_TURN2,
    SHOOT_START,
    SERVO_RESET,
    SHOOT_AGAIN,
    SHOOT_END,
    DETECTING,
    APPROACHING,
    BACKING_UP,
//    DETECTING2,
    AIMING_RIGHT,
    AIMING_LEFT,
    STOPPING,
    ROTATING,
} TemplateFSMState_t;

static const char *StateNames[] = {
    "InitPState",
    "INIT_STOPPING",
    "RUNNING",
    "ALLIGNING",
    "ALLIGNING2",
    "ON_TAPE",
    "TURNING",
    "CORRECTING_LEFT",
    "CORRECTING_RIGHT",
    "DETOUR_DRIVE_BACK",
    "DETOUR_RIGHT_TURN",
    "DETOUR_DRIVE_FORWARD",
    "DETOUR_LEFT_TURN",
    "DETOUR_DRIVE_FORWARD2",
    "DETOUR_LEFT_TURN2",
    "DETOUR_DRIVE_FORWARD3",
    "DETOUR_RIGHT_TURN2",
    "SHOOT_START",
    "SERVO_RESET",
    "SHOOT_AGAIN",
    "SHOOT_END",
    "DETECTING",
    "APPROACHING",
    "BACKING_UP",
//    "DETECTING2",
    "AIMING_RIGHT",
    "AIMING_LEFT",
    "STOPPING",
    "ROTATING"
};


static TemplateFSMState_t CurrentState = InitPState; // <- change enum name to match ENUM
static uint8_t MyPriority;
static uint8_t LastBumped;
static unsigned int Velocity = 700;
static unsigned int TurningVelocity = 700;
static uint8_t Target = 1; // 1 = deadbot, 0 = tower
static uint8_t Flag = 1;


/*******************************************************************************
 * PUBLIC FUNCTIONS                                                            *
 ******************************************************************************/

/**
 * @Function InitTemplateFSM(uint8_t Priority)
 * @param Priority - internal variable to track which event queue to use
 * @return TRUE or FALSE
 * @brief This will get called by the framework at the beginning of the code
 *        execution. It will post an ES_INIT event to the appropriate event
 *        queue, which will be handled inside RunTemplateFSM function. Remember
 *        to rename this to something appropriate.
 *        Returns TRUE if successful, FALSE otherwise
 * @author J. Edward Carryer, 2011.10.23 19:25 */
uint8_t InitTemplateFSM(uint8_t Priority)
{
    ES_Timer_InitTimer(ALLIGN_TIMER, 10);
    ES_Timer_StopTimer(ALLIGN_TIMER);
    ES_Timer_InitTimer(TURN_TIMER, 10);
    ES_Timer_StopTimer(TURN_TIMER);
    ES_Timer_InitTimer(CORRECTING_TIMER, 10);
    ES_Timer_StopTimer(CORRECTING_TIMER);
    ES_Timer_InitTimer(SHOOTING_TIMER, 10);
    ES_Timer_StopTimer(SHOOTING_TIMER);
    ES_Timer_InitTimer(BACKING_UP_TIMER, 10);
    ES_Timer_StopTimer(BACKING_UP_TIMER);
    ES_Timer_InitTimer(AIMING_TIMER, 10);
    ES_Timer_StopTimer(AIMING_TIMER);

    MyPriority = Priority;
    // put us into the Initial PseudoState
    CurrentState = InitPState;
    // post the initial transition event
    if (ES_PostToService(MyPriority, INIT_EVENT) == TRUE) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/**
 * @Function PostTemplateFSM(ES_Event ThisEvent)
 * @param ThisEvent - the event (type and param) to be posted to queue
 * @return TRUE or FALSE
 * @brief This function is a wrapper to the queue posting function, and its name
 *        will be used inside ES_Configure to point to which queue events should
 *        be posted to. Remember to rename to something appropriate.
 *        Returns TRUE if successful, FALSE otherwise
 * @author J. Edward Carryer, 2011.10.23 19:25 */
uint8_t PostTemplateFSM(ES_Event ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}

/**
 * @Function RunTemplateFSM(ES_Event ThisEvent)
 * @param ThisEvent - the event (type and param) to be responded.
 * @return Event - return event (type and param), in general should be ES_NO_EVENT
 * @brief This function is where you implement the whole of the flat state machine,
 *        as this is called any time a new event is passed to the event queue. This
 *        function will be called recursively to implement the correct order for a
 *        state transition to be: exit current state -> enter next state using the
 *        ES_EXIT and ES_ENTRY events.
 * @note Remember to rename to something appropriate.
 *       Returns ES_NO_EVENT if the event have been "consumed."
 * @author J. Edward Carryer, 2011.10.23 19:25 */
ES_Event RunTemplateFSM(ES_Event ThisEvent)
{
    uint8_t makeTransition = FALSE; // use to flag transition
    TemplateFSMState_t nextState; // <- need to change enum type here

//    ES_Tattle(); // trace call stack
    
switch (CurrentState) {

    case InitPState:
        if (ThisEvent.EventType == ES_INIT) {
            nextState = INIT_STOPPING;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;
        
    case INIT_STOPPING:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(STOP, 0);
            ES_Timer_InitTimer(AIMING_TIMER, 1000); // hold for a while
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == AIMING_TIMER) {
            nextState = DETECTING;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(AIMING_TIMER);
        }
    break;
            
    case RUNNING:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(FORWARD_DRIVE, Velocity);
        }

        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {
            uint8_t front_left = (ThisEvent.EventParam >> 7) & 1;
            uint8_t front = (ThisEvent.EventParam >> 6) & 1; 
            uint8_t front_right = (ThisEvent.EventParam >> 5) & 1; 
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            uint8_t right = (ThisEvent.EventParam >> 3) & 1; 
            uint8_t back   = (ThisEvent.EventParam >> 2) & 1;

            if (center == 1) {
                nextState = ALLIGNING;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
            else if (center == 1 && back == 1) {
                nextState = ON_TAPE;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        
        else if (ThisEvent.EventType == CHECK_BUMPER) {
            nextState = DETOUR_DRIVE_BACK;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;


    case ALLIGNING:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
        }

        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {
            uint8_t front_left = (ThisEvent.EventParam >> 7) & 1;
            uint8_t front = (ThisEvent.EventParam >> 6) & 1; 
            uint8_t front_right = (ThisEvent.EventParam >> 5) & 1; 
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            uint8_t right = (ThisEvent.EventParam >> 3) & 1; 
            uint8_t back   = (ThisEvent.EventParam >> 2) & 1;
            if (front_right == 1) { 
                nextState = ALLIGNING2;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        break;
        
    case ALLIGNING2:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
        }

        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {
            uint8_t front_left = (ThisEvent.EventParam >> 7) & 1;
            uint8_t front = (ThisEvent.EventParam >> 6) & 1; 
            uint8_t front_right = (ThisEvent.EventParam >> 5) & 1; 
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            uint8_t right = (ThisEvent.EventParam >> 3) & 1; 
            uint8_t back   = (ThisEvent.EventParam >> 2) & 1;
            if (front == 1) { 
                nextState = ON_TAPE;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        break;
        
    case ON_TAPE:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(FORWARD_DRIVE, Velocity);
        }

        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {

            uint8_t front_left = (ThisEvent.EventParam >> 7) & 1;
            uint8_t front = (ThisEvent.EventParam >> 6) & 1; 
            uint8_t front_right = (ThisEvent.EventParam >> 5) & 1; 
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            uint8_t right = (ThisEvent.EventParam >> 3) & 1; 
            uint8_t back   = (ThisEvent.EventParam >> 2) & 1;
            uint8_t side   = (ThisEvent.EventParam >> 1) & 1;
            uint8_t other_side   = (ThisEvent.EventParam) & 1;

            // Detect right corner
            if (front_left == 0 && front == 0 && front_right == 0 && center == 1 && right == 1 && back == 1) {
                nextState = TURNING;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;            
            }
            
            else if (front_left == 0 && front == 0 && front_right == 0 && center == 0 && right == 0 && back == 0) {
                nextState = RUNNING; // correcting to left
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }

            else if (front_left == 0 && front_right == 1) {
                nextState = CORRECTING_RIGHT; // correcting to right
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }

            else if (front_left == 1 && front_right == 0) {
                nextState = CORRECTING_LEFT; // correcting to left
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
            
            else if (side == 0) { // banner is white, so opposite
                nextState = SHOOT_START;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
            
            else if (front_left == 1 && front == 1 && front_right == 0 && center == 1 && right == 0) { // wrong way
                nextState = ROTATING;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        
        else if (ThisEvent.EventType == CHECK_BUMPER) {
            nextState = DETOUR_DRIVE_BACK;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;
        
    case TURNING:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
        }

        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {
            uint8_t front_left = (ThisEvent.EventParam >> 7) & 1;
            uint8_t front = (ThisEvent.EventParam >> 6) & 1; 
            uint8_t front_right = (ThisEvent.EventParam >> 5) & 1; 
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            uint8_t right = (ThisEvent.EventParam >> 3) & 1; 
            uint8_t back   = (ThisEvent.EventParam >> 2) & 1;
            if (front == 1) {
                nextState = ON_TAPE;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        break;
        
    case CORRECTING_RIGHT:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, 650);
            ES_Timer_InitTimer(CORRECTING_TIMER, 100);
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == CORRECTING_TIMER) {
            nextState = ON_TAPE;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        
        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(CORRECTING_TIMER);
        }
    break;
        
    case CORRECTING_LEFT:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_LEFT, 650);
            ES_Timer_InitTimer(CORRECTING_TIMER, 100);
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == CORRECTING_TIMER) {
            nextState = ON_TAPE;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(CORRECTING_TIMER);
        }
    break;
    
    case DETOUR_DRIVE_BACK:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(REAR_DRIVE, TurningVelocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 1400);
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = DETOUR_RIGHT_TURN;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
        
    case DETOUR_RIGHT_TURN:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 1350); // should be 90 degree
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = DETOUR_DRIVE_FORWARD;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
    
    
    case DETOUR_DRIVE_FORWARD:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(FORWARD_DRIVE, Velocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 2550); // should be 90 degree
        }
        
        else if (ThisEvent.EventType == CHECK_BUMPER) {
            nextState = DETOUR_DRIVE_BACK;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        
        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            if (center == 1) {
                nextState = ALLIGNING;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = DETOUR_LEFT_TURN;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
    
    case DETOUR_LEFT_TURN:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_LEFT, TurningVelocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 1100); // should be 90 degree
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = DETOUR_DRIVE_FORWARD2;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
    
    case DETOUR_DRIVE_FORWARD2:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(FORWARD_DRIVE, Velocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 4000); // should be 90 degree
        }
        
        else if (ThisEvent.EventType == CHECK_BUMPER) {
            nextState = DETOUR_DRIVE_BACK;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        
        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            if (center == 1) {
                nextState = ALLIGNING;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = DETOUR_LEFT_TURN2;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
    
    case DETOUR_LEFT_TURN2:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_LEFT, TurningVelocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 1200); // should be 90 degree
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = DETOUR_DRIVE_FORWARD3;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
    
    case DETOUR_DRIVE_FORWARD3:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(FORWARD_DRIVE, Velocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 2100); // should be 90 degree
        }
        
        else if (ThisEvent.EventType == CHECK_BUMPER) {
            nextState = DETOUR_DRIVE_BACK;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        
        else if (ThisEvent.EventType == CHECK_IR_PATTERN) {
            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
            if (center == 1) {
                nextState = ALLIGNING;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        
        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = DETOUR_RIGHT_TURN2;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
    
    case DETOUR_RIGHT_TURN2:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
            ES_Timer_InitTimer(DETOUR_TIMER, 100); // should be 90 degree
        }        

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == DETOUR_TIMER) {
            nextState = RUNNING;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(DETOUR_TIMER);
        }
    break;
    
    case SHOOT_START:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(STOP, 0); // stop driving
            Servo_Reset();
            Flywheel_Start();
            ES_Timer_InitTimer(SHOOTING_TIMER, 2000); // wait enough time
        }        

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == SHOOTING_TIMER) {
            Feed_Ball();
            Flywheel_Stop();
            nextState = SERVO_RESET;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(SHOOTING_TIMER);
        }
    break;
    
    case SERVO_RESET:
        if (ThisEvent.EventType == ES_ENTRY) {
            ES_Timer_InitTimer(SHOOTING_TIMER, 2000); // wait enough time
        }        

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == SHOOTING_TIMER) {
            Servo_Reset();
            nextState = SHOOT_AGAIN;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(SHOOTING_TIMER);
        }
    break;
    
    case SHOOT_AGAIN:
        if (ThisEvent.EventType == ES_ENTRY) {
            Flywheel_Start();
            ES_Timer_InitTimer(SHOOTING_TIMER, 2000); // wait enough time
        }        

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == SHOOTING_TIMER) {
            Feed_Ball();
            Flywheel_Stop();
            nextState = SHOOT_END;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(SHOOTING_TIMER);
        }
    break;
    
    case SHOOT_END:
        if (ThisEvent.EventType == ES_ENTRY) {
            ES_Timer_InitTimer(SHOOTING_TIMER, 3000); // wait enough time
        }        

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == SHOOTING_TIMER) {
            Servo_Reset();
            nextState = STOPPING;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(SHOOTING_TIMER);
        }
    break;
    
    case DETECTING: // 360 turn
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
        }

        else if (ThisEvent.EventType == CHECK_BEACON_DETECTOR) {
            if (ThisEvent.EventParam == 1) { // detected
                nextState = APPROACHING;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        break;
        
    case APPROACHING: // to the deadbot
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(FORWARD_DRIVE, Velocity);
        }
        
//        else if (ThisEvent.EventType == CHECK_IR_PATTERN && Flag == 1) {
//            uint8_t center = (ThisEvent.EventParam >> 4) & 1; 
//            if (center == 1) { 
//                nextState = DETECTING;
//                makeTransition = TRUE;
//                ThisEvent.EventType = ES_NO_EVENT;
//                Flag = 0;
//            }
//        }
        
        if (ThisEvent.EventType == CHECK_BUMPER && ThisEvent.EventParam == 1) { // right
            LastBumped = 1;
            nextState = BACKING_UP;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        else if (ThisEvent.EventType == CHECK_BUMPER && ThisEvent.EventParam == 2) { // left
            LastBumped = 2;
            nextState = BACKING_UP;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;
        
    case BACKING_UP:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(REAR_DRIVE, TurningVelocity);
            ES_Timer_InitTimer(BACKING_UP_TIMER, 700);
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == BACKING_UP_TIMER) {
            if (LastBumped == 1) {
                nextState = AIMING_RIGHT;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
            else if (LastBumped == 2) {
                nextState = AIMING_LEFT;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(BACKING_UP_TIMER);
        }
    break;
    
//    case DETECTING2: // 360 turn
//        if (ThisEvent.EventType == ES_ENTRY) {
//            Motor_Control(TURN_LEFT, Velocity);
//        }
//
//        else if (ThisEvent.EventType == CHECK_BEACON_DETECTOR) {
//            if (ThisEvent.EventParam == 1) { // detected
//                nextState = AIMING;
//                makeTransition = TRUE;
//                ThisEvent.EventType = ES_NO_EVENT;
//            }
//        }
//        break;
        
    case AIMING_LEFT: // AIMING FROM LEFT
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
            ES_Timer_InitTimer(AIMING_TIMER, 1350); // should be 90 degree
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == AIMING_TIMER) {
            nextState = SHOOT_START;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(AIMING_TIMER);
        }
    break;
    
    case AIMING_RIGHT: // AIMING FROM RIGHT
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_RIGHT, TurningVelocity);
            ES_Timer_InitTimer(AIMING_TIMER, 1550); // should be 90 degree
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == AIMING_TIMER) {
            nextState = SHOOT_START;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(AIMING_TIMER);
        }
    break;
    
    case STOPPING: // to the deadbot
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(STOP, 0);
            ES_Timer_InitTimer(AIMING_TIMER, 1000); // hold for a while
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == AIMING_TIMER) {
            nextState = ON_TAPE;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(AIMING_TIMER);
        }
    break;
    
    case ROTATING:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motor_Control(TURN_LEFT, TurningVelocity);
            ES_Timer_InitTimer(ROTATING_TIMER, 2200); // should be 180 degree
        }

        else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == ROTATING_TIMER) {
            nextState = RUNNING;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }

        else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(ROTATING_TIMER);
        }
    break;
        
    default: // all unhandled states fall into here
        break;
    } // end switch on Current State
    if (makeTransition == TRUE) { // making a state transition, send EXIT and ENTRY
        // recursively call the current state with an exit event
        RunTemplateFSM(EXIT_EVENT);
        CurrentState = nextState;
        RunTemplateFSM(ENTRY_EVENT);
    }
//   ES_Tail(); // trace call stack end
    return ThisEvent;
}


/*******************************************************************************
 * PRIVATE FUNCTIONS                                                           *
 ******************************************************************************/
