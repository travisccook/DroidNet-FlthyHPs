/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///                                                                                                           ///
///                                     Flthy Holoprojectors v1.81                                             ///
///                                       by Ryan Sondgeroth                                                  ///
///                                         aka FlthyMcNsty                                                   ///
///                                           08-22-2018                                                      ///
///                                                                                                           ///
///      Combines the movement and display functions of each Holoprojector into a single easy                 ///
///     to control sketch.  It utilizes 7 LED NeoPixel boards inside each HP to produce a more                ///
///        life-like representation of a hologram projection. Servo control is handled by a                   ///
///      Adafruit 16 Channel I2C Breakout board, giving increased flexibility over the I2C bus,               ///
///     as well as the ability to operate the HP Servos with Neopixel LEDs from the same sketch.              ///
///       The regular arduino servo library doesn't get along with Adafruits Neopixel library,                ///
///                  Big Happy Dude's Slow Servo Library is much better any way, :-D                          ///
///                                                                                                           ///
///                        Rhyno45 is a Wanker, in case Ya'll didn't know!                                    ///
///                                                                                                           ///
///   Version History:                                                                                        ///
///     v1.1 - Added One Time HP Twitch Function                                                              ///
///                                                                                                           ///
///     v1.2 - Fixed Center Positioning Bug and others; streamlined Servo & LED functions;                    ///
///            optimized variable use & streamlined variable containers; increased servo position             ///
///            presets to 8 directions; added status light on Serial/I2C receive; added a                     ///
///            random color option; added support for the RGBW version of the Adafruit Jewels;                ///
///            added a new HP wag function; improved the flicker behavior and color to white                  ///
///            balance on the default LED function; added speed option to Dim Pulse function;                 ///
///            corrected unwanted behavior when attemping to clear LEDs while auto sequence is                ///
///            active; added test mode; added ability to assign independent default & short circuit           ///
///            colors for each HP;                                                                            ///
///                                                                                                           ///
///     v1.3 - Added ability to send sequence run time values via command string, cleaned up some             ///
///            duplicate/unnecessary code, added 3 additional options for the HP designator values            ///
///            in command code (X,Y,Z see below), assign specific command strings to auto LED                 ///
///            twitch                                                                                         ///
///                                                                                                           ///
///     v1.4 - Updated volatile variable handling to better deal with sequence runtime/halt                   ///
///            functionality as well as processing Serial and I2C commands.                                   ///
///                                                                                                           ///
///     v1.5 - Updated mapPulselength function to be more accurate.                                           ///
///                                                                                                           ///
///     v1.6 - 1. Added the ability to use random LED sequences in addition to the assigned default.          ///
///               sequence for each light when random LED twitch is enabled. User may select                  ///
///               between these two behaviors in the settings as well as switch between them on               ///
///               the fly using I2C/Serial commands.                                                          ///
///            2. Added more extensive DEBUG feed back in Serial Monitor.                                     ///  
///            3. Utilized compiler directives to optimize sketch for size.                                   ///
///            4. Utilized PROGMEM to reduce SRAM usage of global setting variables resulting in a            /// 
///               more stable loop.                                                                           /// 
///            5. Made some additional efficiency tweaks.                                                     ///
///            6. Fixed a bug in how timed Leia Sequence (S1) functions fixing runtime being                  ///
///               interupted.                                                                                 ///
///                                                                                                           ///
///      v1.7 - Bug fix identified by skelmir.  Thanks, for the input, my friend.                             ///
///                                                                                                           ///
///      v1.8 - Added the ability to set custom "Off Colors" per IOIIOOO's (Jason Cross) request              ///
///                                                                                                           ///
///                                      Special thanks to...                                                 ///
///   LostRebel and Knightshade for significant input on both the general functions of the system             ///
///          and this code!  It helped me make vast improvements in operation and effeciency.                 ///                                  
///                                                                                                           ///
///                                                                                                           ///
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///                                                                                                           ///
///     Commands and Structure                                                                                ///
///                                                                                                           ///.
///     DT##C or DT##CS or DT##R or DT##P                                                                     ///
///                                                                                                           ///
///     D - the HP designator                                                                                 ///
///          F - Front HP                                                                                     ///
///          R - Rear HP                                                                                      ///
///          T - Top HP                                                                                       ///
///          A - All 3 HPs                                                                                    ///
///          X - Front & Rear HPs                                                                             ///
///          Y - Front & Top HPs                                                                              ///
///          Z - Rear & Top HPs                                                                               ///
///          S - Sequences (See Below)                                                                        ///
///                                                                                                           ///
///     T - the Sequence Type is either 0-Led Fuctions and 1-Servo Functions                                  ///
///                                                                                                           ///
///    ## - the Sequence Value including leading zero if necessary, ie sequence 3 is 03                       ///
///                                                                                                           ///
///     C - (Optional), the Color integer value from list below:                                              ///
///        Basic Color Integer Values                                                                         ///
///           1 = Red                                                                                         ///
///           2 = Yellow                                                                                      ///
///           3 = Green                                                                                       ///
///           4 = Cyan (Aqua)                                                                                 ///
///           5 = Blue                                                                                        ///
///           6 = Magenta                                                                                     ///
///           7 = Orange                                                                                      ///
///           8 = Purple                                                                                      ///
///           9 = White                                                                                       ///
///           0 = Random                                                                                      ///
///                                                                                                           ///
///     S - (Optional), Speed setting integer for the Dim Pulse LED function below (0-9)                      ///
///                                                                                                           ///
///     R - (Optional), Random State for clearing LED displays                                                ///
///        Random State Integer Values                                                                        ///
///           1 = Use Default Sequences                                                                       ///
///           2 = Use Random Sequences                                                                        ///
///                                                                                                           ///
///     P - (Optional), the Position integer value from list below:                                           ///
///        Preset Position Integer Values                                                                     ///
///           0 = Down                                                                                        ///
///           1 = Center                                                                                      ///
///           2 = Up                                                                                          ///
///           3 = Left                                                                                        ///
///           4 = Upper Left                                                                                  ///
///           5 = Lower Left                                                                                  ///
///           6 = Right                                                                                       ///
///           7 = Upper Right                                                                                 ///
///           8 = Lower Right                                                                                 /// 
///                                                                                                           ///
///     D001    - Leia Sequence, Random shades of blue to mimic Leia Hologram                                 ///
///     D002C   - Color Projector Sequence, Like Leia above but using color command value                     ///
///     D003CS  - Dim Pulse Sequence, Color slowly pulses on and off                                          ///
///     D004C   - Cycle Sequence, using color command value                                                   ///
///     D005C   - Toggles Color, Simply sets LEDs tp solid color value.                                       ///
///     D006    - Rainbow Sequence                                                                            ///
///     D007C   - Short Circuit, Led flashes on and off with interval slowing over time                       ///
///     D096    - Clears LED, Disables Auto LED Sequence & "Off Color"                                        ///
///     D0971   - Clears LED, Enables Auto LED Sequence,Enables Default Sequences, Disables "Off Color"       ///
///     D0972   - Clears LED, Enables Auto LED Sequence,Enables Random Sequences, Disables "Off Color" .      /// 
///     D098    - Clears LED, Disables Auto LED Sequence, enables "Off Color"                                 ///
///     D0991   - Clears LED, Enables Auto LED Sequence,Enables Default Sequences, Enables "Off Color"        ///
///     D0992   - Clears LED, Enables Auto LED Sequence,Enables Random Sequences, Enables "Off Color"         ///
///                                                                                                           ///
///     D101P   - Sends HP to a Preset Position*                                                              ///
///     D102    - Enables RC Control on HP (Left/Right)*                                                      ///
///     D103    - Enables RC Control on HP (Up/Down)*                                                         ///
///     D104    - Sends HP to a Random Position                                                               ///
///     D105    - Wags HP Left/Right 5 times*                                                                 ///
///     D106    - Wags HP Up/Down 5 times*                                                                    ///
///     D198    - Disables Auto HP Twitch                                                                     ///
///     D199    - Enables Auto HP Twitch                                                                      ///
///                                                                                                           ///
///       S1    - Leia Mode (Front HP in Down Position, Leia LED Sequence, all other HPs disabled)*           ///
///       S4    - Clear all LEDs, Disable Auto HP Twitch, Disable Auto LED Sequence, Disables Off Color       ///
///       S5    - Clear all LEDs, Enable Auto HP Twitch, Enable Auto LED Sequence (w/ default seqs.),         ///
///               Disables Off Color                                                                          ///
///       S9    - Clear all LEDs, Enable Auto HP Twitch, Enable Auto LED Sequence (w/ random seqs.),          ///
///               Disables Off Color                                                                          ///
///       S7    - Clear all LEDs, Disable Auto HP Twitch, Disable Auto LED Sequence, Enables Off Color        ///
///       S8    - Clear all LEDs, Enable Auto HP Twitch, Enable Auto LED Sequence (w/ default seqs.),         ///
///               Enables Off Color                                                                           ///
///       S9    - Clear all LEDs, Enable Auto HP Twitch, Enable Auto LED Sequence (w/ random seqs.),          ///
///               Enables Off Color                                                                           ///
///                                                                                                           ///
///   * Function disabled or severely limited when Basic HP Positioning in enabled.                           /// 
///     I recomend using Preset Position Coordinates                                                          ///
///                                                                                                           ///
///    Runtime values can be added to any command string by appending a pipe (|) followed by a                ///
///     numeric value indicating the desired time in seconds you wish the sequence to run.                    /// 
///                                                                                                           ///
///       ie.  A007|25 would run the Rainbow Sequence on all 3 HPs for 25 seconds then clear each             ///
///            one, returning to the system's last known auto twitch mode.                                    ///
///                                                                                                           /// 
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////////
///                                                                                                  ///
///                                  Required Libraries                                              ///
///                                                                                                  ///
////////////////////////////////////////////////////////////////////////////////////////////////////////
#include <Wire.h>                        //
#include <Adafruit_NeoPixel.h>           // Source: https://github.com/adafruit/Adafruit_NeoPixel
#include <Adafruit_PWMServoDriver.h>     // Source: https://github.com/adafruit/Adafruit-PWM-Servo-Driver-Library
#include <Servos.h>                      // Source: https://drive.google.com/file/d/0B5B8A65frsBgZ3VpeGxpM1lzaFE/edit  Thanks BHD!
#include "functions.h"                   // Function declarations
#if defined(ARDUINO_ARCH_ESP32)
#include "board/pins_qtpys3.h"
#endif


#define VERSION 8
#define HPCOUNT 3
#define HPPOSITIONS 9

////////////////////////////////////////////////////////////////////////////////////////////////////////
///                                                                                                  ///
///                                  Start User Adjustable Settings                                  ///
///                                                                                                  ///
////////////////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////
///*****                       Enable Debug Mode                          *****///
///*****                                                                  *****/// 
///*****    Uncomment the following line to enable debugging mode where   *****///
///*****  additional sketch information is printed to the Serial Monitor. *****///
///*****  This is strictly for debugging and shouldn't be enabled during  *****///
///*****                    normal droid operation.                       *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
//#define DEBUG true

//////////////////////////////////////////////////////////////////////////////////
///*****                 Assign Arduino IC2 Address Below                 *****///
///*****                                                                  *****///
///*****  An I2C address of 25 has been standardized for other HP devices *****///
///*****       so we will use it to. It can be changed here if needed.    *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
#define I2CADDRESS 0x19  // 25 in Hexadecmal


//////////////////////////////////////////////////////////////////////////////////
///*****               Assign Servo Board IC2 Address Below               *****///
///*****                                                                  *****///
///*****           The I2C address of the servo breakout board can        *****/// 
///*****       be set below, and corresponds with the address selected    *****///
///*****          on the board using the following jumper settings:       *****///
///*****                                                                  *****///
///*****      Address= 0x40 (64) Offset = binary 00000 (no jumpers)       *****///
///*****      Address= 0x41 (65) Offset = binary 00001 (A0)               *****///
///*****      Address= 0x42 (66) Offset = binary 00010 (A1)               *****///
///*****      Address= 0x43 (67) Offset = binary 00011 (A0 & A1)          *****///
///*****      Address= 0x44 (68) Offset = binary 00100 A2)                *****///
///*****      Address= 0x45 (69) Offset = binary 00101 (A2 & A0)          *****/// 
///*****      Address= 0x46 (70) Offset = binary 00110 (A2 & A1)          *****/// 
///*****      Address= 0x47 (71) Offset = binary 00111 (A2, A1, & A0)     *****/// 
///*****                 ...So on and so forth                            *****/// 
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
#define SERVOI2CADDRESS 0x40  // 64 in Hexadecmal


//////////////////////////////////////////////////////////////////////////////////
///*****               Arduino Digital Pin Assignments for LEDs           *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
#if defined(ARDUINO_ARCH_ESP32)
const byte LEDpins[HPCOUNT]   = {QTPY_PIN_JEWEL_FRONT, QTPY_PIN_JEWEL_REAR, QTPY_PIN_JEWEL_TOP};   // {Front, Rear, Top}
#else
const byte LEDpins[HPCOUNT]   = {2,3,4};   // {Front, Rear, Top}
#endif

//////////////////////////////////////////////////////////////////////////////////////////
///*****                         Servo Board Pin Assignments                      *****///
///*****                                                                          *****///
///*****                    HPpins[HPCOUNT][2] = {{Front 1, Front 2},             *****/// 
///*****                                          {Rear 1, Rear 2},               *****/// 
///*****                                          {Top 1, Top 2}};                *****///
///*****                                                                          *****///
//////////////////////////////////////////////////////////////////////////////////////////    
const byte HPpins[HPCOUNT][2] = {{0,1},           // Front HP Pins
                                 {2,3},           // Rear HP Pins
                                 {4,5}};          // Top HP Pins


//////////////////////////////////////////////////////////////////////////////////
///*****       Arduino Digital Pin Assignment for Output Enable (OE)      *****///
///*****                                                                  *****///
///*****  Output Enable (OE) is used to disable/enable servos between     *****///
///*****          movements to minimize unnecessary hum/noise.            *****///
///*****                                                                  *****///
///*****    The only reasons you would want to disable this is if...      *****///
///*****    1. You wish to use an additional microcontroller to send      *****/// 
///*****       servo control commands via the Adafruit library.           *****///
///*****    2. You want to use additional servos on the same servo        *****///
///*****        breakout board as your HP servos.                         *****///
///*****                                                                  *****///
///*****       Neither scenario is recommended because the increased      *****///
///*****   complexity far outweighs the costs savings of not purchasing   *****///
///*****                   an additional servo board.                     *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
#if defined(ARDUINO_ARCH_ESP32)
#define OUTPUT_ENABLED_PIN QTPY_PIN_OE
#else
#define OUTPUT_ENABLED_PIN 10       
#endif
#define OUTPUT_ENABLED_ON true   
   

//////////////////////////////////////////////////////////////////////////////////
///*****                        Enable RC Mode                            *****///
///*****                                                                  *****///
///*****    If you plan on using the RC functions to control your HPs,    *****/// 
///*****  uncomment the following line.  Otherwise, leaving it commented  *****///
///*****               out frees up some system resources.                *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
#define ENABLERC true

#ifdef ENABLERC    //Do Not Edit This Line!
//////////////////////////////////////////////////////////////////////////////////
///*****                                                                  *****///
///*****            Arduino Digital Pin Assignment for RC Input           *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
#if defined(ARDUINO_ARCH_ESP32)
#define RCPIN QTPY_PIN_RC
#else
#define RCPIN 9
#endif

//////////////////////////////////////////////////////////////////////////////////
///*****             Pulse Width Range of RC Stick/Controller             *****///
///*****               assigned to control HP movement.                   *****///
//////////////////////////////////////////////////////////////////////////////////
const unsigned int RCRange[2] = {1250, 1750};     // {Min, Max}

#endif    //Do Not Edit This Line!
    

//////////////////////////////////////////////////////////////////////////////////
///*****                    Adafruit Jewel Board Version                  *****///
///*****                                                                  *****///
///*****       The Adafruit Jewels now come in RGB and RGBW versions,     *****///
///*****        uncomment the following if you have the RGBW version.     *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
//#define NEO_JEWEL_RGBW

//////////////////////////////////////////////////////////////////////////////////
///*****                          LED Brightness                          *****///
///*****                                                                  *****///
///*****                 Adjust LED Brightness Level (0-255)              *****///
//////////////////////////////////////////////////////////////////////////////////
#define BRIGHT 100  // Set LED Brightness Level (0-255)

//////////////////////////////////////////////////////////////////////////////////
///*****         Enable/Disable LED Auto Twitch and Random Sequences      *****///
///*****                                                                  *****///
///*****                           Auto Disable = 0                       *****///
///*****                 Auto Enabled w/ Default Sequence = 1             *****///
///*****                 Auto Enabled w/ Random Sequences = 2             *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
byte enableTwitchLED[HPCOUNT]  = {1,2,2};              // Leds:   Front, Rear, Top


//////////////////////////////////////////////////////////////////////////////////
///*****                    Default LED Auto Twitch Commands              *****///
///*****                                                                  *****///
///*****  List the command you wish to perform during the random twitch   *****/// 
///*****                              for each HP.                        *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
const byte defaultLEDTwitchCommand[3][3] = {{1,1,0},    // FRONT HP: Sequence, Color, Speed      
                                           {1,5,0},    // REAR HP: Sequence, Color, Speed 
                                           {1,5,0}};   // TOP HP: Sequence, Color, Speed   

//////////////////////////////////////////////////////////////////////////////////
///*****                   Enable/Disable Servo Auto Twitch               *****///
///*****                                                                  *****///
///*****                   Enabled = true, Disabled = false               *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
boolean enableTwitchHP[HPCOUNT]   = {true,true,true};  // Leds:   Front, Rear, Top 



///////////////////////////////////////////////////////////////////////////////////
///*****               LED & Servo Auto Twitch Interval Ranges             *****///
///*****                                                                   *****///
///*****      Use these values to select the range (min, max) in           *****///
///*****     seconds to randomly select the next auto twitch interval.     *****///
///*****      This helps give the illusion these displays & movements      *****///
///*****                     are totally autonomous.                       *****///
///*****                                                                   *****///
///////////////////////////////////////////////////////////////////////////////////  
    
const unsigned int LEDTwitchInterval[HPCOUNT][2] = {{45,180},            // (45secs-3mins) Enter min and max seconds Front HP Led Twitches  
                                                    {45,180},            // (45secs-3mins) Enter min and max seconds Rear HP Led Twitches 
                                                    {45,180}};           // (45secs-3mins) Enter min and max seconds Top HP Led Twitches    
    
const unsigned int HPTwitchInterval[HPCOUNT][2] = {{45,120},             // (45s-2mins) Enter min and max seconds Front HP Servo Twitches  
                                                   {60,180},             // (1min-3mins) Enter min and max seconds Rear HP Servo Twitches
                                                   {60,180}};            // (1min-3mins) Enter min and max seconds Top HP Servo Twitches  

///////////////////////////////////////////////////////////////////////////////////
///*****                  LED Auto Twitch Run Time Ranges                  *****///
///*****                                                                   *****///
///*****    Use these values to select the range (min, max) in seconds     *****///
///*****   to randomly select how long the sequence runs each time the     *****///
///*****                      LED twitch is executed.                      *****///
///*****                                                                   *****///
///////////////////////////////////////////////////////////////////////////////////  
const unsigned int LEDTwitchRunInterval[HPCOUNT][2] = {{5,25},   // (5-25s) Front LED Runtime
                                                       {5,25},   // (5-25s) Rear LED Runtime
                                                       {5,25}};  // (5-25s) Top LED Runtime  

//////////////////////////////////////////////////////////////////////////////////
///*****                           Servo Speed                            *****///
///*****                                                                  *****///
///*****      Tweak these value to adjust the range of movement speeds    *****///
///*****     for your HP servos. Values in ms, Lower values results in    *****///
///*****      faster movement.   By using a range, the servos will not    *****///
///*****     always move at the same speed giving the subtle illusion     *****/// 
///*****           that each movement is purposeful and unique.           *****///
///*****                   They say its the little things.                *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////       
const unsigned int SERVO_SPEED[2] = {150, 400};



//////////////////////////////////////////////////////////////////////////////////
///*****                     Basic HP Servo Positioning                   *****///
///*****                                                                  *****///
///*****    The HP kits ship with this mode enabled, so they are some     *****/// 
///*****    what plug and play, but it is highly suggested you use the    *****/// 
///*****             Preset HP Servo Positioning covered below.           *****///
///*****                                                                  *****///
///*****   Uncomment the following if you wish to use this basic mode.    *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
//#define ENABLEBASICHP true                                   


#ifdef ENABLEBASICHP  //Do Not Edit This Line!
//////////////////////////////////////////////////////////////////////////////////
///*****                  Basic HP Servo Position Values                  *****///
///*****                                                                  *****///
///*****   If you find yourself needing to edit these values, you are     *****/// 
///*****  honesty way better off using the Preset HP Servo Positioning    *****/// 
///*****                           covered below.                         *****///
///*****                                                                  *****///  
//////////////////////////////////////////////////////////////////////////////////  
 const PROGMEM uint16_t HPposBasic[2][3] = {{1500,1300,1700},        // HP Servo 1 Values for Basic Mode (Center, Min, Max)
                                            {1500,1300,1700}};       // HP Servo 2 Values for Basic Mode (Center, Min, Max)

#else  //Do Not Edit This Line!                                       
  //////////////////////////////////////////////////////////////////////////////////
  ///*****                Preset HP Servo Position Coordinates              *****///
  ///*****                                                                  *****///
  ///*****   Since each Builder's droid is assembled differently, we found  *****///
  ///*****   using position coordinates generated randomly on the fly was   *****///
  ///*****   problematic due to the occasional servo movement attempting    *****///
  ///*****   to travel beyond the outer cowl path.  Therefore we use a set  *****///
  ///*****   of 9 position pairs for each HP, set to ensure they lie with   *****///
  ///*****    in a freely accessible position. These coordinates consist    *****///
  ///*****     of the servo position of each servo using its pulse width    *****///
  ///*****    value in microseconds. I suggest using a servo tester with    *****///
  ///*****    a digital display to find these position pairs while the HPs  *****///
  ///*****                      are mounted in the dome.                    *****///
  ///*****                                                                  *****///
  ///*****     The first coordinate pair in each row references the DOWN    *****/// 
  ///*****    position of the HP, the second pair is the CENTER position,   *****/// 
  ///*****    and the 3rd pair the UP position.  LEFT, UPPER LEFT & LOWER   *****///
  ///*****      LEFT are plotted using the fourth, fifth and sixth pairs    *****///
  ///*****      while RIGHT, UPPER RIGHT & LOWER RIGHT are plotted using    *****/// 
  ///*****               the seventh, eight and ninth pairs.                *****/// 
  ///*****                                                                  *****///
  ///*****     Random twitch movement is then chosen to randomly travel     *****/// 
  ///*****     between these 9 safe points minimizing the chance of the     *****/// 
  ///*****            movement being impeded causing excessive and          *****/// 
  ///*****                     unpleasant servo noise                       *****/// 
  ///*****                                                                  *****///
  ///*****          If you would rather do it the simple way, set           *****///
  ///*****   enableBasicHP to true and it will use the Center, Min and Max  *****///
  ///*****    values set in the HPposBasic array. These are based on the    *****///
  ///*****      assumed default center value of a normal servo so it is     *****///
  ///*****    important that your servo linkage is installed in a manner    *****///
  ///*****       where the center servo position corresponds with the       *****///
  ///*****       orientation you want your HP to be in when centered.       *****///
  ///*****                                                                  *****///
  ///*****          RC mode requires position coordinates to work well,     *****///
  ///*****           so Basic Positioning must be disabled by setting       *****///
  ///*****                        enableBasicHP to false.                   *****///
  ///*****                                                                  *****///
  ///*****     IT IS IMPORTANT TO NOTE...if you disassemble your HPs and    *****///
  ///*****     servo linkage after setting the following values, you will   *****///
  ///*****    most likely need to recheck and reset them as the chances of  *****///
  ///*****       reinstalling them exactly the same way is approximately    *****///
  ///*****                             3,720 to 1.                          *****///
  ///*****                                                                  *****///
  ///*****   To get the most out of this sytem, it is recomended that you   *****///
  
  ///*****    disable basic positioning and use the 9 custom locations for  *****///
  ///*****                         for each of your HPs                     *****///
  ///*****                                                                  *****///
  //////////////////////////////////////////////////////////////////////////////////     
  const PROGMEM uint16_t HPpos[HPCOUNT][HPPOSITIONS][2] = {{{1655,1460},   // Front HP Down
                                                            {1445,1092},   // Front HP Center
                                                            {1218,800},   // Front HP Up
                                                            {1788,1006},   // Front HP Left
                                                            {1378,800},   // Front HP Upper Left                                                          
                                                            {1844,1454},   // Front HP Lower Left
                                                            {1154,1289},   // Front HP Right 
                                                            {903,933},   // Front HP Upper Right
                                                            {1864,1332}},  // Front HP Lower Right
                                                           {{2155,1565},   // Rear HP Down
                                                            {1696,1483},   // Rear HP Center
                                                            {1080,1200},   // Rear HP Up
                                                            {1913,1187},   // Rear HP Left
                                                            {1329,1127},   // Rear HP Upper Left
                                                            {2139,1278},   // Rear HP Lower Left
                                                            {1648,1655},   // Rear HP Right
                                                            {1117,1418},   // Rear HP Upper Right
                                                            {2043,1742}},  // Rear HP Lower Right
                                                           {{1850,1689},   // Top HP Down
                                                            {1600,1170},   // Top HP Center
                                                            {1200,800},   // Top HP Up
                                                            {1817,1084},   // Top HP Left
                                                            {1480,885},   // Top HP Upper Left
                                                            {2089,1460},   // Top HP Lower Left
                                                            {1439,1259},   // Top HP Right
                                                            {1165,864},   // Top HP Upper Right
                                                            {1580,1693}}}; // Top HP Lower right
                    
#endif  //Do Not Edit This Line! 

///////////////////////////////////////////////////////////////////////////////////
///*****                      Default Color Settings                       *****///
///*****      `                                                            *****///
///*****     Select Default Colors for certain LED sequences using the     *****///
///*****                       integer values below:                       *****///
///*****                                                                   *****///
///*****             Basic Color Integer Values                            *****///
///*****               1 = Red                                             *****///
///*****               2 = Yellow                                          *****///
///*****               3 = Green                                           *****///
///*****               4 = Cyan (Aqua)                                     *****///
///*****               5 = Blue                                            *****///
///*****               6 = Magenta                                         *****///
///*****               7 = Orange                                          *****///
///*****               8 = Purple                                          *****///
///*****               9 = White                                           *****///
///*****               0 = Random                                          *****///
///*****                                                                   *****///
///////////////////////////////////////////////////////////////////////////////////        
const uint8_t defaultColor[HPCOUNT] = {5,5,5};      // {Front, Rear , Top} 5 = Blue, Color integer value for the hue of default sequence. 
                                                    // This is to appease MKelly and MKarp's whiney little asses, lol
const uint8_t shortColor[HPCOUNT] = {7,7,7};        // {Front, Rear , Top} 7 = Orange, Color integer value for the hue of ShortCircuit Message. 



///////////////////////////////////////////////////////////////////////////////////
///*****                    Optional Default "Off" Color                   *****///
///////////////////////////////////////////////////////////////////////////////////
///*****      `                                                            *****///
///*****     The default state of the LEDs is unlit, ie Black.  If you     *****///
///*****     would rather have the off state be a static color, set the    *****///
///*****     color integer from the list above for the corresponding HP    *****///
///*****     below.  Use the value -1 for off.  You will see this color .  *****///
///*****     after initial twitch.                                         *****///
///*****                                                                   *****///
///////////////////////////////////////////////////////////////////////////////////
const int offcolor[HPCOUNT] = {4,9,5};      // {Front, Rear , Top}   Off (Default) = -1

//////////////////////////////////////////////////////////////////////////////////
///*****               Dim Pulse Speed Range and Default Speed            *****///
///*****                                                                  *****///
//////////////////////////////////////////////////////////////////////////////////
#define DIMPULSESPEED 5                         // Deafault speed if no value is given
const uint8_t dimPulseSpeedRange[2] = {5, 75};      // Range used to map to value options 0-9, Lower is faster.


////////////////////////////////////////////////////////////////////////////////////////////////////////
///                                                                                                  ///
///                                  End User Adjustable Settings                                    ///
///                                                                                                  ///
////////////////////////////////////////////////////////////////////////////////////////////////////////


//////////////////////////////////////////////////////////////////////
///*****  Sequence/Function Varaiables, Containers & Counters *****///
//////////////////////////////////////////////////////////////////////

// General counters and timers shared across more than one animation
unsigned long tCounter[HPCOUNT] = {0, 0, 0};
unsigned int  interval[HPCOUNT] = {100, 100, 100};


// Short Circuit Animation
#define SCMAXLOOPS 20
byte         SCloop[HPCOUNT] = {0, 0, 0};   // Loop counter for short circuit animation.
boolean      SCflag[HPCOUNT] = {false, false, false};
unsigned int SCinterval[HPCOUNT] = {10, 10, 10};

// Cycle Animation
byte Frame[HPCOUNT] = {0, 0, 0};

// Wag Animation
int WagCount[HPCOUNT] = {-1,-1,-1};  // Use of negative value to determine first loop 
unsigned long WagTimer[HPCOUNT] = {0,0,0};

int RCinputCh1;

unsigned long twitchLEDTime[HPCOUNT] = {3800, 3900, 4000}; //LEDS Start up ~4 seconds after boot  Use Unique values for each
unsigned long twitchHPTime[HPCOUNT]  = {4000, 4000, 4000}; //HPs Start 4 seconds after boot
unsigned long twitchLEDRunTime[HPCOUNT];

unsigned long LEDHaltTime[HPCOUNT];
unsigned long HPHaltTime[HPCOUNT];   

const byte startEnableTwitchLED[HPCOUNT] = {enableTwitchLED[0],enableTwitchLED[1],enableTwitchLED[2]};

unsigned long ledtimer = 0;      

// Output enabled timers and flag
unsigned long OETime = 0;  // The time at which output was enabled
boolean       OEFlag = false;

//////////////////////////////////////////////////////////////////////
///*****        Command Varaiables, Containers & Flags        *****///
//////////////////////////////////////////////////////////////////////

// DroidNet contract: the line buffer, grown from the stock 10. The longest contract v1.3 line
// is 102 characters (a scored A with every key, the every-N accent's an= and ap= included):
//   !H*A:i=colorcycle,c=3b82f6,b=255,s=128,at=123456,am=2,an=16,ap=15,m=200,ae=colorcycle,ac=ffffff,ad=250
// This buffer TRUNCATES SILENTLY (toCharArray below): a line too long for it is not an error,
// it loses its tail and the board plays a mangled cue. So it is 128, with room to spare.
// reserve() in setup() and the flood guard in serialEvent() follow this define. A line longer
// than the UART's RX ring is fine: serialEvent() takes the bytes as they arrive.
#if defined(DN_PROMINI)
#define INPUTBUFFERLEN 32    // Pro Mini: no contract lines (src/contract/contract_stub.h); native commands are short
#else
#define INPUTBUFFERLEN 128
#endif
#define MAXCOMMANDLENGTH 12
char inputBuffer[INPUTBUFFERLEN];  
String inputString = "";                       // a string to hold incoming data
volatile boolean stringComplete = false;       // whether the serial string is complete
char dnI2cBuffer[MAXCOMMANDLENGTH + 1];        // DroidNet: the I2C intake's own line (filled in the TWI interrupt)
volatile boolean dnI2cComplete = false;        // DroidNet: an I2C command is waiting in dnI2cBuffer
String dnI2cLine = "";                         // DroidNet: loop()'s copy of it

int halt = -1;
int pipeIndex = -1;

byte typeState;         // Hold variable that identifies if it is a LED, HP, or Sequence command
byte functionState;      // Holds variable that identifies the function within the type above
int optionState = -1;  // Holds variable that identifies the option value for those commands that use it. (color, position, etc)
int optionState2 = -1;

typedef struct LEDCmdStruct 
{
   byte LEDFunction = -1;
   byte LEDOption1 = -1;
   byte LEDOption2 = -1;
   int LEDHalt = -1;
} LEDCmd;

LEDCmd LED_command[HPCOUNT];

typedef struct HPCmdStruct 
{
   byte HPFunction = -1;
   byte HPOption1 = -1;
   int  HPHalt = -1;
} HPCmd;

HPCmd HP_command[HPCOUNT];

boolean offcoloroverride[HPCOUNT] = {false,false,false};


//////////////////////////////////////////////////////////////////////
///*****                  Color Values & Labels               *****///
//////////////////////////////////////////////////////////////////////
   
#define C_OFF      0x000000
#define C_RED      0xFF0000
#define C_ORANGE   0xFF8000
#define C_YELLOW   0xFFFF00
#define C_GREEN    0x00FF00
#define C_CYAN     0x00FFFF
#define C_BLUE     0x0000FF
#define C_MAGENTA  0xFF00FF
#define C_PURPLE   0x800080
#define C_WHITE    0xFFFFFF

//
// The colors in the table are repeated several time to give them a
// frequency of being shown. Same is true for the OFF state.
// This is done to give the HPLeds a more realistic light show.
// 
#if defined(DN_PROMINI)   // Pro Mini: the 400-byte table lives in flash, not in its 2 KB of SRAM
const uint32_t basicColors[10][10] PROGMEM = {{     C_RED,  C_YELLOW,   C_GREEN,   C_CYAN,   C_BLUE, C_MAGENTA, C_PURPLE, C_WHITE, C_OFF, C_OFF},    // Random
                                      {     C_RED,     C_RED,     C_RED,  C_WHITE, 0xFFA0A0,  0xFD5555, 0xFFD3D3,   C_OFF, C_OFF, C_OFF},    // Red
                                      {  C_YELLOW,  C_YELLOW,  C_YELLOW,  C_WHITE, 0xFDFD43,  0xFFFF82, 0xFFFFBA,   C_OFF, C_OFF, C_OFF},    // Yellow
                                      {   C_GREEN,   C_GREEN,   C_GREEN,  C_WHITE, 0x57FC57,  0x80FC80, 0xBDFFB1,   C_OFF, C_OFF, C_OFF},    // Green
                                      {    C_CYAN,    C_CYAN,    C_CYAN,  C_WHITE, 0x38FFFF,  0x71FDFD, 0xA4FDFD,   C_OFF, C_OFF, C_OFF},    // Cyan
                                      {    C_BLUE,    C_BLUE,    C_BLUE,  C_WHITE, 0xACACFF,  0x7676FF, 0x5A5AFF,   C_OFF, C_OFF, C_OFF},    // Blue
                                      { C_MAGENTA, C_MAGENTA, C_MAGENTA,  C_WHITE, 0xFB3BFB,  0xFD75FD, 0xFD9EFD,   C_OFF, C_OFF, C_OFF},    // Megenta
                                      {  C_ORANGE,  C_ORANGE,  C_ORANGE,  C_WHITE, 0xFB9B3A,  0xFFBE7D, 0xFCD2A7,   C_OFF, C_OFF, C_OFF},    // Orange
                                      {  C_PURPLE,  C_PURPLE,  C_PURPLE,  C_WHITE, 0xA131A1,  0x9B449B, 0xBD5FBD,   C_OFF, C_OFF, C_OFF},    // Purple
                                      {   C_WHITE,   C_WHITE,   C_WHITE,  C_WHITE, 0xB7B6B6,  0x858484, 0xA09F9F,   C_OFF, C_OFF, C_OFF}};
#define BASIC_COLOR(c, i) ((uint32_t)pgm_read_dword(&basicColors[c][i]))
#else
const uint32_t basicColors[10][10] = {{     C_RED,  C_YELLOW,   C_GREEN,   C_CYAN,   C_BLUE, C_MAGENTA, C_PURPLE, C_WHITE, C_OFF, C_OFF},    // Random
                                      {     C_RED,     C_RED,     C_RED,  C_WHITE, 0xFFA0A0,  0xFD5555, 0xFFD3D3,   C_OFF, C_OFF, C_OFF},    // Red
                                      {  C_YELLOW,  C_YELLOW,  C_YELLOW,  C_WHITE, 0xFDFD43,  0xFFFF82, 0xFFFFBA,   C_OFF, C_OFF, C_OFF},    // Yellow
                                      {   C_GREEN,   C_GREEN,   C_GREEN,  C_WHITE, 0x57FC57,  0x80FC80, 0xBDFFB1,   C_OFF, C_OFF, C_OFF},    // Green
                                      {    C_CYAN,    C_CYAN,    C_CYAN,  C_WHITE, 0x38FFFF,  0x71FDFD, 0xA4FDFD,   C_OFF, C_OFF, C_OFF},    // Cyan
                                      {    C_BLUE,    C_BLUE,    C_BLUE,  C_WHITE, 0xACACFF,  0x7676FF, 0x5A5AFF,   C_OFF, C_OFF, C_OFF},    // Blue
                                      { C_MAGENTA, C_MAGENTA, C_MAGENTA,  C_WHITE, 0xFB3BFB,  0xFD75FD, 0xFD9EFD,   C_OFF, C_OFF, C_OFF},    // Megenta
                                      {  C_ORANGE,  C_ORANGE,  C_ORANGE,  C_WHITE, 0xFB9B3A,  0xFFBE7D, 0xFCD2A7,   C_OFF, C_OFF, C_OFF},    // Orange
                                      {  C_PURPLE,  C_PURPLE,  C_PURPLE,  C_WHITE, 0xA131A1,  0x9B449B, 0xBD5FBD,   C_OFF, C_OFF, C_OFF},    // Purple
                                      {   C_WHITE,   C_WHITE,   C_WHITE,  C_WHITE, 0xB7B6B6,  0x858484, 0xA09F9F,   C_OFF, C_OFF, C_OFF}};
#define BASIC_COLOR(c, i) (basicColors[c][i])
#endif   // White



//////////////////////////////////////////////////////////////////////
///*****               Initialize NeoPixel Strips             *****///
///*****               code suggested by LostRebel            *****///
//////////////////////////////////////////////////////////////////////
#define NEO_JEWEL_LEDS 7

#ifdef NEO_JEWEL_RGBW
 #define HP_NEO_TYPE (NEO_GRBW + NEO_KHZ800)
#else
 #define HP_NEO_TYPE (NEO_GRB + NEO_KHZ800)
#endif

#if defined(ARDUINO_ARCH_ESP32)
#include "droidnet/command_guard.h"
#include <esp32-hal-periman.h>      // which peripheral owns a pin (jewelLinesLow)
#endif
#include "droidnet/dn_strip.h"   // DroidNet: Adafruit_NeoPixel whose show() passes the contract's S9 onset gate (stock looks are never held back)
#if defined(ARDUINO_ARCH_ESP32)
// NeoPixel 1.16 creates its ESP32 show mutex only in the (n, pin, type) constructor, and show() silently
// does nothing without it. Construct every strip that way, so the jewels never depend on statusPixel.
DnStrip neoStrips[HPCOUNT] = {
  DnStrip(NEO_JEWEL_LEDS, QTPY_PIN_JEWEL_FRONT, HP_NEO_TYPE),
  DnStrip(NEO_JEWEL_LEDS, QTPY_PIN_JEWEL_REAR,  HP_NEO_TYPE),
  DnStrip(NEO_JEWEL_LEDS, QTPY_PIN_JEWEL_TOP,   HP_NEO_TYPE)
};
Adafruit_NeoPixel statusPixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);   // onboard status LED
bool statusLit = false;
#else
DnStrip neoStrips[HPCOUNT];
#endif

//////////////////////////////////////////////////////////////////////
///*****   DroidNet Driveable-Animation Contract (LED-ONLY)    *****///
///*****   Additive '!' parser branch. Never writes HP_command *****///
///*****   / never moves a servo. See src/contract/*.          *****///
//////////////////////////////////////////////////////////////////////
static inline bool dnServoTwitchOverdue(byte hp) { return millis() > twitchHPTime[hp]; }   // DroidNet: a read-only view of the servo twitch timer for the contract layer, whose source may not name the servo path at all (test/host/run.sh stage 3)
#if defined(DN_PROMINI)
#include "contract/contract_stub.h"   // Pro Mini: no contract layer (2 KB of SRAM); each hook does what stock did
#else
#include "contract/ContractFlthy.h"
#endif
///*****   DroidNet holo aim: a holo follows a joystick (<unit>107XXXYYYS, <unit>108).   *****///
///*****   A native SERVO command, never part of the contract layer. Needs the nine      *****///
///*****   calibrated positions, so there is none with Basic Positioning.                *****///
#include "aim/holo_aim.h"
#define AIM_INVERT_X false   // true: the holo goes right when the stick goes left
#define AIM_INVERT_Y false   // true: the holo goes down when the stick goes up
AimState dnAim[HPCOUNT];
///*****   DroidNet saved calibration: the nine positions of each holo, and its aim invert    *****///
///*****   switches, are kept in EEPROM (ESP32: NVS) and set by H<unit> commands, so a holo   *****///
///*****   is calibrated without a reflash (src/cal/holo_cal.h). Until something is saved,    *****///
///*****   the HPpos table and the two defines above are what the board uses. Not on the Pro  *****///
///*****   Mini (no RAM for the table) and not with Basic Positioning (no table).             *****///
#if !defined(DN_PROMINI) && !defined(ENABLEBASICHP)
#define DN_CAL 1
#include "cal/holo_cal.h"
#if !defined(ARDUINO_ARCH_ESP32)
#include <EEPROM.h>
#define DN_CAL_EEPROM 0                  // the table's first EEPROM address (CAL_BLOB_LEN bytes); nothing else uses EEPROM
#endif
CalData dnCal;                           // the table in use: the saved one, or the built-in one
CalHold dnCalHold[HPCOUNT];              // a holo the Flthy tab is jogging
bool    dnCalSaveOk = true;              // false when the last save did not read back
uint8_t dnCalAsked = 0;                  // bit hp: that holo owes an H<u>Q answer
uint8_t dnCalRoute[HPCOUNT];             // ...to this WCB (0: the one the ask came through)
uint8_t dnCalFrom[HPCOUNT];              // ...which, on the mesh, was this one
#define DN_POS(h,n,sv) (dnCal.pos[h][n][sv])
#define DN_INVERT_X(h)   ((dnCal.flags[h] & CAL_INVERT_X) != 0)
#define DN_INVERT_Y(h)   ((dnCal.flags[h] & CAL_INVERT_Y) != 0)
#else
#define DN_POS(h,n,sv) pgm_read_word(&(HPpos[h][n][sv]))
#define DN_INVERT_X(h)   AIM_INVERT_X
#define DN_INVERT_Y(h)   AIM_INVERT_Y
#endif
// DroidNet: true while a jog holds any holo. Output enable is one pin for all the servos.
static inline bool calHoldsPower() {
  #ifdef DN_CAL
    for(byte i=0; i<HPCOUNT; i++) if(dnCalHold[i].active) return true;
  #endif
  return false;
}
#if defined(ARDUINO_ARCH_ESP32)
#include "mesh/mesh_intake.h"            // WCB mesh -> line queue -> inputString (ESP32 only)
#include "mesh/mesh_ota.h"               // firmware updates over the mesh (WCB relay OTA)
#endif

//////////////////////////////////////////////////////////////////////
///*****   DroidNet native brightness: H<unit>B<level>        *****///
///*****   Pure parser only; the handler is the marked 'H'    *****///
///*****   branch in loop(). RAM only, never moves a servo.   *****///
//////////////////////////////////////////////////////////////////////
#include "droidnet/native_ext.h"

//////////////////////////////////////////////////////////////////////
///*****   DroidNet WDP device announce (src/wdp/wdp_fork.h)  *****///
///*****   Tells the WCB on Serial what this board is, every  *****///
///*****   25-30 s. Other Serial writes call wdpFinish().     *****///
//////////////////////////////////////////////////////////////////////
#include "wdp/wdp_fork.h"


//////////////////////////////////////////////////////////////////////
///*****                 Initialize Servo Board               *****///
//////////////////////////////////////////////////////////////////////
Servos servos(SERVOI2CADDRESS);

#define STATUSLEDMSECS 200                 // Amount of time to flash the led pin
#define STATUSLEDPIN 13                    // The builtin LED on the Arduino mini is on pin 13


#if defined(ARDUINO_ARCH_ESP32)
// DroidNet: hold the jewels' data lines low between frames. NeoPixel 1.16 has one RMT channel for every strip and lets
// go of a pin when another strip shows, and a floating data line can pick up noise as colours. Called every loop pass:
// a pin that nothing owns is driven low until its next show() takes it back.
static void jewelLinesLow() {
  for (byte i=0; i<HPCOUNT; i++) {
    if (perimanGetPinBusType(LEDpins[i]) != ESP32_BUS_TYPE_INIT) continue;
    digitalWrite(LEDpins[i], LOW);
    pinMode(LEDpins[i], OUTPUT);
    digitalWrite(LEDpins[i], LOW);
  }
}
#endif

////////////////////////////////////////////////////////////
/// Setup and initialization                             ///
////////////////////////////////////////////////////////////

void setup() { 
  Serial.begin(9600);                      // Starts Serial with a baudrate of 9600
  inputString.reserve(INPUTBUFFERLEN);     // DroidNet contract: reserve full buffer (fork spec §5.1)
  dnI2cLine.reserve(MAXCOMMANDLENGTH);     // DroidNet: no allocation when an I2C command is taken

#if defined(ARDUINO_ARCH_ESP32)
  Wire.setPins(QTPY_PIN_I2C_SDA, QTPY_PIN_I2C_SCL);  // before any begin: the servo driver begins the bus again
  Wire.begin();                            // I2C master only: commands come from the WCB mesh
#else
  Wire.begin(I2CADDRESS);                  // Connects to I2C Bus and establishes address.
  Wire.onReceive(i2cEvent);                // Register event so when we receive something we jump to i2cEvent();
#endif

#if defined(ARDUINO_ARCH_ESP32)
  randomSeed(esp_random());                // GPIO3 is a boot-strapping pin on the S3
#else
  randomSeed(analogRead(3));               // Seeds psuedo-random number generator to make random more randomy.
#endif

  Serial.print(F("\nFlthyHPs, Sketch Version 1.")); 
  Serial.println(VERSION);
  #ifdef DEBUG
    Serial.println(F("Debugging Enabled")); 
  #else
    Serial.println(F("Debugging Disabled"));
  #endif
  #ifdef ENABLEBASICHP
    Serial.print(F("Basic")); 
  #else
    Serial.print(F("Pre-Set"));
  #endif
  Serial.println(F(" HP Positioning Enabled"));
  #ifndef ENABLEBASICHP
    #ifdef ENABLERC
      Serial.println(F("RC Control Enabled")); 
    #else
      Serial.println(F("RC Control Disabled"));
    #endif
  #endif
  #ifdef DN_CAL
  calLoad();                               // DroidNet saved calibration: the saved table, or the built-in one
  #endif
#if !defined(ARDUINO_ARCH_ESP32)          // ESP32: WCB_Client announces the board over the mesh (setIdentity); Serial is USB debug
  wdpForkSetup();                          // DroidNet: WDP device announce; after the banner, seeded from A3 + micros()
#endif
  #ifdef DEBUG
  Serial.println(F("Entering Setup..."));
  #endif
#if defined(ARDUINO_ARCH_ESP32)
  warmBegin();                             // the owner's twitch settings, if this is a restart and not a power-up
  meshBegin();                             // join the WCB mesh: the only command source on this board
  meshOtaBegin();                          // a freshly updated image must hear the mesh within 30 s
#endif
  
  //////////////////////////////////////////////////////
  ///                Status LED Setup                ///
  //////////////////////////////////////////////////////
#if defined(ARDUINO_ARCH_ESP32)
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, HIGH);
  statusPixel.begin();
  statusPixel.show();
#else
  pinMode(STATUSLEDPIN, OUTPUT);
#endif
  
  //////////////////////////////////////////////////////
  ///                  RC Input Setup                ///
  //////////////////////////////////////////////////////
  #ifdef ENABLERC
#if defined(ARDUINO_ARCH_ESP32)
    pinMode(RCPIN, INPUT_PULLDOWN);   // ESP32: in the socket nothing drives it unless a receiver is jumpered; read no pulse, not noise
#else
    pinMode(RCPIN, INPUT);
#endif
  #endif
  
  //////////////////////////////////////////////////////
  ///                     OE Setup                   ///
  //////////////////////////////////////////////////////
#if defined(ARDUINO_ARCH_ESP32)
  if(OUTPUT_ENABLED_ON) {pinMode(OUTPUT_ENABLED_PIN, OUTPUT); digitalWrite(OUTPUT_ENABLED_PIN, HIGH);}   // servos off until the first move
#else
  if(OUTPUT_ENABLED_ON) {pinMode(OUTPUT_ENABLED_PIN, OUTPUT);}
#endif

  //////////////////////////////////////////////////////
  ///                 HP Servo Setup                 ///
  //////////////////////////////////////////////////////
  for (int i=0; i<HPCOUNT; i++)
#if defined(ARDUINO_ARCH_ESP32)
    if (!warmKeepStill(i))           // DroidNet: a holo told to keep still stays still through a restart
#endif
    positionHP(i,1,300);             // Centers Each HP

  //////////////////////////////////////////////////////
  ///                  HP LED Setup                  ///
  //////////////////////////////////////////////////////    
  for (int i=0; i<HPCOUNT; i++)
  {
    neoStrips[i].updateType(HP_NEO_TYPE);
    neoStrips[i].updateLength(NEO_JEWEL_LEDS);
    neoStrips[i].setPin(LEDpins[i]);
    neoStrips[i].begin(); 
    neoStrips[i].setBrightness(BRIGHT);
    neoStrips[i].show();
    twitchLEDRunTime[i] = (1000L*random(LEDTwitchRunInterval[i][0],LEDTwitchRunInterval[i][1]));  // Randomly sets initial LED Twitch Run Time value
  }
  #ifdef DEBUG
  Serial.println(F("Setup Complete!\n"));
  Serial.println(F("Starting Main Loop..."));
  Serial.println(F("Command Strings can now be entered in serial monitor...\n"));
  #endif
  
}

//////////////////////////////////////////////////////////////////////
///                        Main Loop                               ///
//////////////////////////////////////////////////////////////////////

void loop(){
  int commandLength;
#if defined(ARDUINO_ARCH_ESP32)
  bool otaBusy = meshOtaService();                    // may block for seconds while BEGIN erases the slot
  static bool otaWasBusy = false;
  if (otaWasBusy && !otaBusy) {                       // a transfer ended without a reboot (abort, timeout, bad image)
    meshDiscardBacklog();
    stringComplete = false;
    inputString = "";
  }
  otaWasBusy = otaBusy;
  if (meshService(inputString, !stringComplete && !otaBusy)) {   // every pass: also drives wcb.update()
    stringComplete = true;
    statusLEDOn();
  }
  if (otaBusy) {                                      // a transfer is live: servos off, nothing runs
    if (OUTPUT_ENABLED_ON) digitalWrite(OUTPUT_ENABLED_PIN, HIGH);
    return;
  }
#endif
    
  Servos::move(millis());  // this performs the actual moves
  
  statusLEDCheck();        // see if the status led should be turned off
  #ifdef DN_CAL
  calService();            // DroidNet saved calibration: one waiting H<u>Q answer a pass
  #endif
 
  boolean dnFromI2C = false;                 // DroidNet: an I2C command goes first; a finished serial line waits one pass
  if(dnI2cComplete) {
    noInterrupts();
    dnI2cLine = dnI2cBuffer;
    dnI2cComplete = false;
    interrupts();
    dnFromI2C = true;
  }
  if(stringComplete || dnFromI2C) {
    String &dnLine = dnFromI2C ? dnI2cLine : inputString;   // DroidNet: the line this pass handles
    dnLine.trim();    // Trim any white space off off inputString, including \r and \n as they are unecessary now.

    #ifdef DEBUG
    Serial.print(F("Received Command: "));
    Serial.println(dnLine);
    #endif
    
    pipeIndex = dnLine.indexOf('|');
    const bool dnPiped = (pipeIndex >= 1);   // DroidNet native brightness: the split below resets pipeIndex, so record that it fired
    halt = -1;
    if(pipeIndex >= 1) { 
        halt = dnLine.substring(pipeIndex+1).toInt();
        dnLine = dnLine.substring(0, pipeIndex);
        pipeIndex = -1;
    } 

    commandLength = dnLine.length();
    dnLine.toCharArray(inputBuffer, INPUTBUFFERLEN);
    dnLine="";       // If a complete Command string has been flagged, write the string to array to process.
    if( inputBuffer[0]=='!' )       // DroidNet Driveable-Animation Contract (LED-only). Handled
    {                               // BEFORE the fixed-offset F/R/T parser so '!' never misparses
      contractHandle(&inputBuffer[1]);   // bytes after '!' => <class><unit><verb>[:params]
    }
    #ifdef DN_CAL
    // DroidNet saved calibration: H<unit> and one of the verbs J E W I D Q (src/cal/holo_cal.h). A SERVO
    // command, so it sits outside the LED-only brightness branch below, whose verb is B.
    else if( inputBuffer[0]=='H' && commandLength >= 3 && calIsVerb(inputBuffer[2]) )
    {
      calCommand(inputBuffer, commandLength, dnPiped);
    }
    #endif
    // DroidNet native brightness BEGIN -- H<unit>B<level>, RAM only (src/droidnet/native_ext.h).
    // LED-only: nothing between these markers may name the HP servo path (test/host/run.sh stage 3).
    else if( inputBuffer[0]=='H' )   // new leading character; stock v1.81 has no 'H' branch and ignores it
    {
      uint8_t dnMask = 0;
      uint8_t dnLevel = 0;
      if( nativeExtParse(inputBuffer, dnPiped, dnMask, dnLevel) )   // malformed, 0, >255 or piped: ignored
      {
        for( uint8_t hp = 0; hp < HPCOUNT; hp++ )
        {
          if( dnMask & (1 << hp) )
          {
            neoStrips[hp].setBrightness(dnLevel);   // rescales the RAM buffer at once (Adafruit NeoPixel 1.15.x)
            contractOwnerBrightness(hp, dnLevel);   // the owner's level is the contract's ceiling from now on (v1.3 S6)
            neoStrips[hp].show();                   // shows held frames now (a finished Short Circuit, a contract idle hold)
          }
        }
      }
    }
    // DroidNet native brightness END
    else if( inputBuffer[0]=='F' ||      // Front HP
        inputBuffer[0]=='R' ||      // Rear HP
        inputBuffer[0]=='T' ||      // Top HP
        inputBuffer[0]=='X' ||      // Front & Rear HPs
        inputBuffer[0]=='Y' ||      // Front & Top HPs
        inputBuffer[0]=='Z' ||      // Rear & Top HPs
        inputBuffer[0]=='A' )       // All three HP
    {  
      // DroidNet: a line too short to carry a type or a function has none. Stock kept the LAST command's
      // values, so a bare "X" or "A" (both are contract verbs: one wire fault in "!**X" leaves one alone
      // on a line) replayed the last stock servo command. 255 is no type and no function.
      typeState = 255; functionState = 255;
      if(commandLength >= 2)
        typeState = inputBuffer[1]-'0';
      if(commandLength >= 4)
        functionState = (inputBuffer[2]-'0')*10+(inputBuffer[3]-'0');

      if(commandLength >= 5)
      {
        optionState = inputBuffer[4]-'0';
      }
      else if(typeState == 1)
        optionState = 1;         // Set Center as the fallback position
      
      if(commandLength >= 6) {optionState2 = inputBuffer[5]-'0';}

#if defined(ARDUINO_ARCH_ESP32)
      if(!dnCommandValid(typeState, functionState, optionState, optionState2))   // DroidNet: no such position, colour or servo function
      {
        wdpFinish(); Serial.println(F("[cmd] ignored: no such position, color or function"));
        typeState = 255;                                                         // no type: nothing below acts on it
      }
#endif

      if(typeState == 0)   // DroidNet contract L6: a stock LED command ends a show on each unit it addresses, then runs
      {
        const char dnU = inputBuffer[0];
        if(dnU=='F' || dnU=='X' || dnU=='Y' || dnU=='A') contractNativeTakeover(0);
        if(dnU=='R' || dnU=='X' || dnU=='Z' || dnU=='A') contractNativeTakeover(1);
        if(dnU=='T' || dnU=='Y' || dnU=='Z' || dnU=='A') contractNativeTakeover(2);
      }
      if(typeState == 1 && (functionState == 98 || functionState == 99))   // DroidNet: "servo twitch off / on" is the owner's word in a show too
      {
        const char dnU = inputBuffer[0];
        if(dnU=='F' || dnU=='X' || dnU=='Y' || dnU=='A') contractOwnerServoTwitch(0, functionState == 99);
        if(dnU=='R' || dnU=='X' || dnU=='Z' || dnU=='A') contractOwnerServoTwitch(1, functionState == 99);
        if(dnU=='T' || dnU=='Y' || dnU=='Z' || dnU=='A') contractOwnerServoTwitch(2, functionState == 99);
      }
      if(typeState == 1 && (functionState == 7 || functionState == 8))   // DroidNet holo aim: handled here and never by processCommands,
      {                                                                  // so a line that is not a whole aim command does nothing at all
        const char dnU = inputBuffer[0];
        const int8_t dnHp = dnU=='F' ? 0 : dnU=='R' ? 1 : dnU=='T' ? 2 : -1;   // one holo a line: X, Y, Z and A are ignored
        if(dnHp >= 0 && !dnPiped) aimCommand(dnHp, functionState == 7, inputBuffer, commandLength);
      }
      else
      {
      if(inputBuffer[0]=='F' || inputBuffer[0]=='X' || inputBuffer[0]=='Y' || inputBuffer[0]=='A')
        processCommands(0,typeState);
      if(inputBuffer[0]=='R' || inputBuffer[0]=='X' || inputBuffer[0]=='Z' || inputBuffer[0]=='A')
        processCommands(1,typeState);
      if(inputBuffer[0]=='T' || inputBuffer[0]=='Y' || inputBuffer[0]=='Z' || inputBuffer[0]=='A')
        processCommands(2,typeState);
      }
    }
    else if (inputBuffer[0]=='S')                      // Major Sequences (Both LEDS and HP Servos)
    {
      if(commandLength >= 2)
      {
        functionState = (inputBuffer[1]-'0');
        if(functionState == 1 || (functionState >= 4 && functionState <= 9))   // DroidNet contract L6: a stock sequence
          for(uint8_t dnHp = 0; dnHp < HPCOUNT; dnHp++) contractNativeTakeover(dnHp);   // addresses all three units

        switch (functionState)
        { 
               case 1: for (int i=0; i<HPCOUNT; i++) {
                          varResets(i);                                                 // Resets the Variables for LEDs on all 3 HPs
                          flushCommandArray(i, 0);                                      // Flushes LED Command Arrays
                        }                                              
                       positionHP(0,0,SERVO_SPEED[0]);                                  // Moves Front HP to Down Position 
                       HP_command[0].HPFunction = 0;                                    // Then Set Front HP to Do Nothing                                      
                       LED_command[1].LEDFunction = 0;                                  // Set Rear HP LED to Do Nothing
                       HP_command[1].HPFunction = 0;                                    // Set Rear HP to Do Nothing
                       LED_command[2].LEDFunction = 0;                                  // Set Top HP LED to Do Nothing
                       HP_command[2].HPFunction = 0;                                    // Set Top HP to Do Nothing
                       LED_command[0].LEDFunction = 1;                                  // Set Leia LED Sequence to run each loop.
                       if(halt >= 1) {
                                  for (int i=0; i<HPCOUNT; i++) {     
                                      LED_command[i].LEDHalt = halt;                    // Set LED Halt timeout if passed via command.
                                      LEDHaltTime[i] = millis();                        // and note start time
                                      HP_command[i].HPHalt = halt;                      // Set HP Halt timeout if passed via command.
                                      HPHaltTime[i] = millis();                         // and note start time
                                   }
                              }                     
                       break;

               case 4: for (int i=0; i<HPCOUNT; i++) {
                                enableTwitchHP[i]=false;                                 // Disables Auto HP Twith on all HPs 
                                offcoloroverride[i] = true;                               // Overrides any set "Off Color" so LEDs are truely Off
                                flushCommandArray(i, 0);                                 // Flushes LED Command Array for all HPs
                                flushCommandArray(i, 1);                                 // Flushes HP Command Array for all HPs
                                ledOFF(i);                                               // Turns Off LEDs on all HPs
                                enableTwitchLED[i]=0;                                    // Disables Auto LED Twith on all HPs
                       }
                       break;
               case 5: for (int i=0; i<HPCOUNT; i++) {
                                enableTwitchHP[i]=true;                                  // Enables Auto HP Twith on all HPs 
                                offcoloroverride[i] = true;                               // Overrides any set "Off Color" so LEDs are truely Off
                                flushCommandArray(i, 0);                                 // Flushes LED Command Array for all HPs
                                flushCommandArray(i, 1);                                 // Flushes HP Command Array for all HPs
                                ledOFF(i);                                               // Turns Off LEDs on all HPs
                                enableTwitchLED[i]=1;                                    // Enables Auto LED Twith on all HPs using assigned default sequences
                       }
                       break;
               case 6: for (int i=0; i<HPCOUNT; i++) {
                                enableTwitchHP[i]=true;                                  // Enables Auto HP Twith on all HPs 
                                offcoloroverride[i] = true;                               // Overrides any set "Off Color" so LEDs are truely Off
                                flushCommandArray(i, 0);                                 // Flushes LED Command Array for all HPs
                                flushCommandArray(i, 1);                                 // Flushes HP Command Array for all HPs
                                ledOFF(i);                                               // Turns Off LEDs on all HPs
                                enableTwitchLED[i]=2;                                    // Enables Auto LED Twith on all HPs using random sequences
                       }
                       break;
               case 7: for (int i=0; i<HPCOUNT; i++) {
                                enableTwitchHP[i]=false;                                 // Disables Auto HP Twith on all HPs 
                                offcoloroverride[i] = false;                              // Removes Any Override to "Off Color" if set
                                flushCommandArray(i, 0);                                 // Flushes LED Command Array for all HPs
                                flushCommandArray(i, 1);                                 // Flushes HP Command Array for all HPs
                                ledOFF(i);                                               // Turns Off LEDs on all HPs
                                enableTwitchLED[i]=0;                                    // Disables Auto LED Twith on all HPs
                       }
                       break;
               case 8: for (int i=0; i<HPCOUNT; i++) {
                                enableTwitchHP[i]=true;                                  // Enables Auto HP Twith on all HPs 
                                offcoloroverride[i] = false;                              // Removes Any Override to "Off Color" if set
                                flushCommandArray(i, 0);                                 // Flushes LED Command Array for all HPs
                                flushCommandArray(i, 1);                                 // Flushes HP Command Array for all HPs
                                ledOFF(i);                                               // Turns Off LEDs on all HPs
                                enableTwitchLED[i]=1;                                    // Enables Auto LED Twith on all HPs using assigned default sequences
                       }
                       break;
                case 9: for (int i=0; i<HPCOUNT; i++) {
                                enableTwitchHP[i]=true;                                  // Enables Auto HP Twith on all HPs
                                offcoloroverride[i] = false;                              // Removes Any Override to "Off Color" if set 
                                flushCommandArray(i, 0);                                 // Flushes LED Command Array for all HPs
                                flushCommandArray(i, 1);                                 // Flushes HP Command Array for all HPs
                                ledOFF(i);                                               // Turns Off LEDs on all HPs
                                enableTwitchLED[i]=2;                                    // Enables Auto LED Twith on all HPs using random sequences
                       }
                       break;
                default: break;
        }
      }
    }

    ///***  Clear States and Reset for next command.  ***///
    if(!dnFromI2C) { stringComplete = false; }   // DroidNet: the three shadowed locals that were here did nothing (one allocated)
    optionState = -1;  
    optionState2 = -1; 
  }

  contractBeatTick();   // DroidNet contract: tick beat-clock + switch Phase-2 sections on-beat (LED-only)
#if !defined(ARDUINO_ARCH_ESP32)
  wdpForkTick();        // DroidNet: WDP device announce to the WCB, a few bytes a pass, never blocks
#endif

  for(int i=0; i<HPCOUNT; i++) {

    if(LED_command[i].LEDHalt) {
       if(millis()-LEDHaltTime[i]>=(LED_command[i].LEDHalt*1000L)) {
          flushCommandArray(i, 0);
          ledOFF(i);                                 // Clears Any Remaining Lit LEDs
          resetLEDtwitch(i); 
       }
    }
    switch (LED_command[i].LEDFunction) {
      case 0: break;       // Do Nothing
      case 1: colorProjectorLED(i,5); break;       // Leia Sequence (Blue)
      case 2: colorProjectorLED(i,LED_command[i].LEDOption1); break; 
      case 3: dimPulse(i, LED_command[i].LEDOption1, LED_command[i].LEDOption2); break;
      case 4: cycle(i,LED_command[i].LEDOption1); break;    
      case 5: ledColor(i,LED_command[i].LEDOption1); break;
      case 6: rainbow(i); break;
      case 7: ShortCircuit(i,LED_command[i].LEDOption1); break;
      case 96: enableTwitchLED[i]=0; resetLEDtwitch(i); offcoloroverride[i] = true; flushCommandArray(i,0); break;   // Clear Function, Disable Random LED Twitch, enable off color override, and random sequences (if enabled)
      case 97: if(LED_command[i].LEDOption1 == 1 || LED_command[i].LEDOption1 ==2) { enableTwitchLED[i]=LED_command[i].LEDOption1; }
               else { enableTwitchLED[i]=startEnableTwitchLED[i]; }
               resetLEDtwitch(i); offcoloroverride[i] = true; flushCommandArray(i,0); break;   // Clear Function, Enable Random LED Twitch using random LED sequences, enable off color override. 
      case 98: enableTwitchLED[i]=0; resetLEDtwitch(i); offcoloroverride[i] = false; flushCommandArray(i,0); break;   // Clear Function, Disable Random LED Twitch, random sequences (if enabled) and disable off color override,
      case 99: if(LED_command[i].LEDOption1 == 1 || LED_command[i].LEDOption1 ==2) { enableTwitchLED[i]=LED_command[i].LEDOption1; }
               else { enableTwitchLED[i]=startEnableTwitchLED[i]; }
               resetLEDtwitch(i); offcoloroverride[i] = false; flushCommandArray(i,0); break;   // Clear Function, Enable Random LED Twitch, using random LED sequences, disable off color override,
      case 100: ledColor(i,LED_command[i].LEDOption1); break;
      // DroidNet contract render slots: 100 + effectId (CE_OFF..CE_VU => 101..118).
      // 109 (CE_NATIVE) is never selected: a native:<n> look is either on the fork's
      // allow-list, and then its own stock code is written here, or the line is dropped
      // (contract_core.h: nativeAllowedFlthy). The contiguous 101..118 range is kept anyway.
      // A single dispatch renders the per-unit look + verb-P overlay + beat envelope.
      case 101: case 102: case 103: case 104:
      case 105: case 106: case 107: case 108:
      case 109: case 110: case 111: case 112:
      case 113: case 114: case 115:
      case 116: case 117: case 118:                    // contract v1.4 (core CA2): logic, projector, vu
                contractRenderHP(i); break;
      default: break;
     }


    if(HP_command[i].HPHalt) {
       if(millis()-HPHaltTime[i]>=(HP_command[i].HPHalt*1000L)) {
          flushCommandArray(i, 1);
          WagCount[i] = -1; 
       }
     }
     if(dnAim[i].expired(millis()) && HP_command[i].HPFunction == 7) {   // DroidNet holo aim: no aim line for AIM_DEADMAN_MS,
        flushCommandArray(i, 1);                                           // so the holo stays where it is and twitches again
     }
     #ifdef DN_CAL
     if(dnCalHold[i].expired(millis())) {                                  // DroidNet saved calibration: no jog line for CAL_HOLD_MS
        dnCalHold[i].done();
        if(HP_command[i].HPFunction == 7 && !dnAim[i].active) flushCommandArray(i, 1);
     }
     #endif
     switch (HP_command[i].HPFunction) {
      case 0: break; // Do Nothing
      case 1: positionHP(i,HP_command[i].HPOption1,SERVO_SPEED[0]); flushCommandArray(i,1); break;  
      case 2: RCHP(i,1); break;
      case 3: RCHP(i,2); break;
      case 4: twitchHP(i,0); flushCommandArray(i,1); break;
      case 5: wagHP(i,1); break;  // Wags HP Left/Right   
      case 6: wagHP(i,2); break;  // Wags HP Up/Down  
      case 7: break;              // DroidNet holo aim: aimCommand() moved the servos when the line arrived
      case 98: enableTwitchHP[i]=false; flushCommandArray(i,1); break;   // Clear Function, Disable Servo Random Twitch
      case 99: enableTwitchHP[i]=true; flushCommandArray(i,1); break;   // Clear Function, Enable Servo Random Twitch
      default: break;
     } 
  }     
  
  for (int i=0; i<HPCOUNT; i++)
    if (!contractLedTwitchHeld(i) && millis() > twitchLEDTime[i] && enableTwitchLED[i]>=1 && LED_command[i].LEDFunction>99) {   // DroidNet: never twitch over a contract look or a show that has begun (asked FIRST: it re-arms the timer when a hold ends)
      twitchLEDTime[i] = (1000L*random(LEDTwitchInterval[i][0],LEDTwitchInterval[i][1]))+millis();
      twitchLEDRunTime[i] = random(LEDTwitchRunInterval[i][0],LEDTwitchRunInterval[i][1]);
      flushCommandArray(i, 0);
      LEDHaltTime[i] = millis();
      varResets(i);
      if(enableTwitchLED[i]==2) {      
          LED_command[i].LEDFunction = random(2,7);
          LED_command[i].LEDOption1 = random(1,9);
          LED_command[i].LEDOption2 = random(1,9);
          LED_command[i].LEDHalt = twitchLEDRunTime[i];         
        }
      else {
         LED_command[i].LEDFunction = defaultLEDTwitchCommand[i][0];
         LED_command[i].LEDOption1 = defaultLEDTwitchCommand[i][1];
         LED_command[i].LEDOption2 = defaultLEDTwitchCommand[i][2];
         LED_command[i].LEDHalt = twitchLEDRunTime[i];
      }
      #ifdef DEBUG
        Serial.print(F("Received Random Command: "));
        if(i==0) {Serial.print(F("F00"));}
        else if(i==1) {Serial.print(F("R00"));}
        else if(i==2) {Serial.print(F("T00"));}
        Serial.print(LED_command[i].LEDFunction);
        Serial.print(LED_command[i].LEDOption1);
        Serial.print(LED_command[i].LEDOption2);
        Serial.print(F("|"));
        Serial.println(LED_command[i].LEDHalt);
      #endif    
    }


  for (int i=0; i<HPCOUNT; i++) {
    if (!contractServoTwitchHeld(i) && millis() > twitchHPTime[i] && enableTwitchHP[i] && HP_command[i].HPFunction>99) {   // DroidNet: LED-only interlock, no servo twitch while the contract holds the unit (asked FIRST: it re-arms the timer when a hold ends)
      twitchHP(i,1);
      resetHPtwitch(i);
    } 
  }

  // If OutputEnabled and the time since last move is greater that the speed allowance,
  // then turn off the servos to keep them from humming.
  // DroidNet: not while the Flthy tab holds a holo, or it sags between two jog lines.
  if(OEFlag && (millis() - OETime) >= SERVO_SPEED[1] && !calHoldsPower()) {            
              digitalWrite(OUTPUT_ENABLED_PIN, HIGH);       
              OEFlag = false;                               
  }

#ifdef DN_LOOP_PROBE   // DroidNet bench build only (pio run -e FlthyHPs_probe): the loop-pass time, once a second, on Serial
  {                    // "#lp n=<passes in the last second> max_us=<the longest pass>"; the mean pass is 1000000 / n us
    static unsigned long dnLpLast = 0, dnLpMark = 0, dnLpMax = 0; static unsigned int dnLpN = 0;
    unsigned long dnLpNow = micros();
    if (dnLpLast && (dnLpNow - dnLpLast) > dnLpMax) dnLpMax = dnLpNow - dnLpLast;
    dnLpLast = dnLpNow; dnLpN++;
    if (millis() - dnLpMark >= 1000) {
      wdpFinish(); Serial.print(F("#lp n=")); Serial.print(dnLpN); Serial.print(F(" max_us=")); Serial.println(dnLpMax);
      dnLpMark = millis(); dnLpN = 0; dnLpMax = 0;
    }
  }
#endif
#if defined(ARDUINO_ARCH_ESP32)
  jewelLinesLow();
#endif
     
} // Close of Main Loop


////////////////////////////////////////////////////////////
// This needs an explanation                             /// 
////////////////////////////////////////////////////////////
int mapPulselength(double microseconds) {
  // The Adafruit PWM Driver library overshoots the frequency by a factor of 1/0.9 
  // therefore we must multiply the frequency value of 60 by 0.9 to correct for this
  // resulting in a more actuate map
  double pulselength = 4.521;  // (1000000/(60.00*0.9))/4096
  int pulse;
  pulse = microseconds/pulselength;
  return pulse;
}


//////////////////////////////////////////////////////////////////////////////////////////
///*****                       OE Servo Enable Function                           *****///
//////////////////////////////////////////////////////////////////////////////////////////

void enableServos() {
  if(OUTPUT_ENABLED_ON) {                        // If OE control of the Servo Break Out Board is enabled
    digitalWrite(OUTPUT_ENABLED_PIN, LOW);       // Set OE Pin to low to enable Servo Movement 
    OEFlag = true;                               // Set OE Flag so loop knows servos are enabled
    OETime = millis();                           // Set OE Time to current millis so we can eventually run disableServos after movement is complete 
  }
}



//////////////////////////////////////////////////////////////////////////////////////////
///*****                     HP Twitch/Movement Functions                         *****///
//////////////////////////////////////////////////////////////////////////////////////////

void resetHPtwitch(byte hp) {
  twitchHPTime[hp] = (1000*random(HPTwitchInterval[hp][0],HPTwitchInterval[hp][1])) + millis();  
}

void positionHP(byte hp, byte pos, int speed) {
#if defined(ARDUINO_ARCH_ESP32)
  if(pos >= HPPOSITIONS) return;             // DroidNet: never index past the calibrated table
#endif
  int pos1;
  int pos2;
  #ifdef ENABLEBASICHP
  if(pos == 1) {
    pos1 = mapPulselength(pgm_read_word(&(HPposBasic[0][0])));
    pos2 = mapPulselength(pgm_read_word(&(HPposBasic[1][0])));
    enableServos();
    servos.moveTo(HPpins[hp][0],speed,pos1);
    servos.moveTo(HPpins[hp][1],speed,pos2);
    #ifdef DEBUG
      if(hp==0) {Serial.print(F("Front"));}
      else if(hp==1) {Serial.print(F("Rear"));}
      else if(hp==2) {Serial.print(F("Top"));}
      Serial.println(F(" HP moved to the Center position."));
    #endif
  }
  else {
    #ifdef DEBUG
      Serial.print(F("Only "));
      if(hp==0) {Serial.print(F("Front"));}
      else if(hp==1) {Serial.print(F("Rear"));}
      else if(hp==2) {Serial.print(F("Top"));}
      Serial.println(F(" HP centering is possible when Basic Positioning is enabled"));
    #endif
  }
  #endif
  
  #ifndef ENABLEBASICHP
    pos1 = mapPulselength(DN_POS(hp,pos,0));   // DroidNet saved calibration: the table in use (DN_POS)
    pos2 = mapPulselength(DN_POS(hp,pos,1));
    enableServos();
    servos.moveTo(HPpins[hp][0],speed,pos1);
    servos.moveTo(HPpins[hp][1],speed,pos2);
    #ifdef DEBUG
      if(hp==0) {Serial.print(F("Front"));}
      else if(hp==1) {Serial.print(F("Rear"));}
      else if(hp==2) {Serial.print(F("Top"));}
      Serial.print(F(" HP moved to the "));
      switch(pos) {
        case 0: Serial.print(F("Down"));break; 
        case 1: Serial.print(F("Center"));break; 
        case 2: Serial.print(F("Up"));break; 
        case 3: Serial.print(F("Left"));break; 
        case 4: Serial.print(F("Upper Left"));break; 
        case 5: Serial.print(F("Lower Left"));break; 
        case 6: Serial.print(F("Right"));break; 
        case 7: Serial.print(F("Upper Right"));break; 
        case 8: Serial.print(F("Lower Right"));break;
        default:break;
      }
      Serial.println(F(" position."));
   #endif  
  #endif
}

void twitchHP(byte hp, byte randtwitch) {
  int speed = random(SERVO_SPEED[0],SERVO_SPEED[1]);
  #ifdef DEBUG
    if(randtwitch==1) {    
      Serial.print(F("Random "));
      if(hp==0) {Serial.print(F("Front"));}
      else if(hp==1) {Serial.print(F("Rear"));}
      else if(hp==2) {Serial.print(F("Top"));}
      Serial.println(F(" HP twitch triggered...."));    
    }
  #endif
  enableServos();   
  #ifdef ENABLEBASICHP
    servos.moveTo(HPpins[hp][0],speed,mapPulselength(random(pgm_read_word(&(HPposBasic[0][1])),pgm_read_word(&(HPposBasic[0][2])))));
    servos.moveTo(HPpins[hp][1],speed,mapPulselength(random(pgm_read_word(&(HPposBasic[1][1])),pgm_read_word(&(HPposBasic[1][2])))));
    #ifdef DEBUG
      if(hp==0) {Serial.print(F("Front"));}
      else if(hp==1) {Serial.print(F("Rear"));}
      else if(hp==2) {Serial.print(F("Top"));}
      Serial.println(F(" HP moved to random basic position."));
    #endif
  #else
    positionHP(hp,random(0,9),speed);
  #endif
}

void RCHP(byte hp, byte type) {     
  #ifdef ENABLERC
  unsigned int servo1;
  unsigned int servo2;
    #ifndef ENABLEBASICHP
#if defined(ARDUINO_ARCH_ESP32)
      RCinputCh1 = pulseIn(RCPIN, HIGH, 50000UL); // ESP32: 50 ms, not the 1 s default, so a missing receiver can't starve wcb.update()
      if(RCinputCh1 < 800 || RCinputCh1 > 2200) RCinputCh1 = 0;      // not a servo pulse
      else RCinputCh1 = constrain(RCinputCh1, (int)RCRange[0], (int)RCRange[1]);   // never past the calibrated ends
#else
      RCinputCh1 = pulseIn(RCPIN, HIGH); // each channel
#endif
      //Serial.println(RCinputCh1);
      if(RCinputCh1>0) {
        enableServos();
        if(type==1) {                                                                                // RC Controls Left-Right Movement
          servo1 = map(RCinputCh1, RCRange[0], RCRange[1], DN_POS(hp,3,0), DN_POS(hp,6,0));
          servo2 = map(RCinputCh1, RCRange[0], RCRange[1], DN_POS(hp,3,1), DN_POS(hp,6,1));
        }
        else if(type==2) {                                                                           // RC Controls Up-Down Movement
          servo1 = map(RCinputCh1, RCRange[0], RCRange[1], DN_POS(hp,0,0), DN_POS(hp,2,0));
          servo2 = map(RCinputCh1, RCRange[0], RCRange[1], DN_POS(hp,0,1), DN_POS(hp,2,1));
        }
        servos.moveTo(HPpins[hp][0],0,mapPulselength(servo1));servos.moveTo(HPpins[hp][1],0,mapPulselength(servo2));
      }
      else { wdpFinish(); Serial.println(F("No RC Input Detected!")); }   // DroidNet: a WDP announce in flight goes out whole first
    #else
      #ifdef DEBUG
        if(hp==0) {Serial.print(F("Front HP: "));}
        else if(hp==1) {Serial.print(F("Rear HP: "));}
        else if(hp==2) {Serial.print(F("Top HP: "));}
        Serial.println(F("RC mode is not possible when Basic Positioning is enabled."));
      #endif
    #endif
  #else
    #ifdef DEBUG
        if(hp==0) {Serial.print(F("Front HP: "));}
        else if(hp==1) {Serial.print(F("Rear HP: "));}
        else if(hp==2) {Serial.print(F("Top HP: "));}
        Serial.println(F("RC Mode is currently disabled."));
        flushCommandArray(hp,1);
    #endif
  #endif      
}

// DroidNet holo aim. `aim` true: the line is "<unit>107XXXYYYS" and the holo goes where the stick
// points, between its nine calibrated positions. `aim` false ("<unit>108"): aim is done.
// While a holo is aimed its servo function is 7, which keeps the auto twitch off it, and every aim
// line keeps the servos powered. Aim ends on "108", or by itself AIM_DEADMAN_MS after the last line
// (loop()); either way the holo stays where it is and the twitch timer starts afresh.
void aimCommand(byte hp, bool aim, const char* line, byte len) {
  #ifndef ENABLEBASICHP
    if(!aim) {
      const bool aimed = dnAim[hp].active && HP_command[hp].HPFunction == 7;
      dnAim[hp].done();
      if(aimed) flushCommandArray(hp, 1);      // another servo command took the holo meanwhile: leave that one alone
      return;
    }
    uint8_t x, y, seq;
    if(!aimParse(line, len, x, y, seq) || !dnAim[hp].accept(seq, millis())) return;
    #ifdef DN_CAL
    dnCalHold[hp].done();                      // an aim line takes a holo the Flthy tab was jogging
    #endif
    HP_command[hp].HPFunction = 7;
    HP_command[hp].HPOption1 = -1;
    HP_command[hp].HPHalt = 0;                 // no halt timer: the deadman ends it
    WagCount[hp] = -1;
    enableServos();
    for(byte s=0; s<2; s++) {
      uint16_t p[9];
      for(byte i=0; i<9; i++) p[i] = DN_POS(hp,i,s);
      servos.moveTo(HPpins[hp][s], AIM_GLIDE_MS, mapPulselength(aimPulse(p, x, y, DN_INVERT_X(hp), DN_INVERT_Y(hp))));
    }
  #else
    (void)hp; (void)aim; (void)line; (void)len;
  #endif
}

#ifdef DN_CAL
// DroidNet saved calibration (src/cal/holo_cal.h). The table the firmware was built with:
static void calBuiltIn(CalData& d) {
  for(byte hp=0; hp<HPCOUNT; hp++) {
    for(byte p=0; p<HPPOSITIONS; p++)
      for(byte s=0; s<2; s++) d.pos[hp][p][s] = pgm_read_word(&(HPpos[hp][p][s]));
    d.flags[hp] = (AIM_INVERT_X ? CAL_INVERT_X : 0) | (AIM_INVERT_Y ? CAL_INVERT_Y : 0);
  }
}
static bool calRead(uint8_t* blob) {
#if defined(ARDUINO_ARCH_ESP32)
  Preferences prefs;
  prefs.begin("flthycal", false);
  const size_t n = prefs.getBytes("t", blob, CAL_BLOB_LEN);
  prefs.end();
  return n == CAL_BLOB_LEN;
#else
  for(byte i=0; i<CAL_BLOB_LEN; i++) blob[i] = EEPROM.read(DN_CAL_EEPROM + i);
  return true;
#endif
}
static void calWrite(const uint8_t* blob) {
#if defined(ARDUINO_ARCH_ESP32)
  Preferences prefs;
  prefs.begin("flthycal", false);
  prefs.putBytes("t", blob, CAL_BLOB_LEN);
  prefs.end();
#else
  for(byte i=0; i<CAL_BLOB_LEN; i++) EEPROM.update(DN_CAL_EEPROM + i, blob[i]);   // only the bytes that changed: 3.3 ms each
#endif
}
// A blank, half-written or out-of-range store leaves the built-in table in use.
void calLoad() {
  calBuiltIn(dnCal);
  uint8_t blob[CAL_BLOB_LEN];
  if(calRead(blob)) calDecode(blob, dnCal);
}
static void calSave() {
  uint8_t blob[CAL_BLOB_LEN], back[CAL_BLOB_LEN];
  calEncode(dnCal, blob);
  calWrite(blob);
  dnCalSaveOk = calRead(back) && memcmp(blob, back, CAL_BLOB_LEN) == 0;
}
// One H<unit> calibration line. A jog moves the holo and holds it off its twitch the way holo aim
// does (servo function 7), until H<u>E or CAL_HOLD_MS after the last jog line. A save changes the
// table and writes it; it moves nothing.
void calCommand(const char* line, byte len, bool piped) {
  CalCmd c;
  if(!calParse(line, len, piped, c)) return;
  const byte hp = c.hp;
  switch(c.verb) {
    case CAL_JOG:
      dnAim[hp].done();
      dnCalHold[hp].jog(millis());
      HP_command[hp].HPFunction = 7;
      HP_command[hp].HPOption1 = -1;
      HP_command[hp].HPHalt = 0;
      WagCount[hp] = -1;
      enableServos();
      for(byte s=0; s<2; s++) servos.moveTo(HPpins[hp][s], CAL_JOG_MS, mapPulselength(c.pulse[s]));
      break;
    case CAL_END:
      if(dnCalHold[hp].active) {
        dnCalHold[hp].done();
        if(HP_command[hp].HPFunction == 7 && !dnAim[hp].active) flushCommandArray(hp, 1);
      }
      break;
    case CAL_WRITE: case CAL_INVERT: case CAL_DEFAULTS: {
      CalData builtIn;
      calBuiltIn(builtIn);
      if(calApply(c, dnCal, builtIn)) calSave();
      break;
    }
    case CAL_QUERY:
      dnCalAsked |= (uint8_t)(1u << hp);
      dnCalRoute[hp] = c.route;
#if defined(ARDUINO_ARCH_ESP32)
      dnCalFrom[hp] = meshLineSender();
#else
      dnCalFrom[hp] = 0;
#endif
      break;
    default: break;
  }
}
// One waiting answer a pass, routed so the WCB hands it to the Booster's USB port and never
// broadcasts it: ";S0<answer>" to the WCB that gets it. Wired builds write the line to Serial
// (with ";W<n>," in front for another WCB), whole, and never inside a WDP announce. The ESP32
// build sends it over the mesh to that WCB.
void calService() {
  if(!dnCalAsked) return;
#if !defined(ARDUINO_ARCH_ESP32)
  if(wdpInFlight()) return;
#endif
  byte hp = 0;
  while(!(dnCalAsked & (1u << hp))) hp++;
  dnCalAsked &= (uint8_t)~(1u << hp);
  CalData builtIn;
  calBuiltIn(builtIn);
  char buf[10 + CAL_REPLY_MAX];
  byte i = 0;
  const byte route = dnCalRoute[hp];
#if !defined(ARDUINO_ARCH_ESP32)
  if(route) {
    buf[i++] = ';'; buf[i++] = 'W';
    if(route >= 10) buf[i++] = (char)('0' + route / 10);
    buf[i++] = (char)('0' + route % 10);
    buf[i++] = ',';
  }
#endif
  buf[i++] = ';'; buf[i++] = 'S'; buf[i++] = '0';
  const byte n = calReply(buf + i, CAL_REPLY_MAX, hp, dnCal, calIsBuiltIn(hp, dnCal, builtIn), dnCalSaveOk);
  if(!n) return;
#if defined(ARDUINO_ARCH_ESP32)
  const byte target = route ? route : dnCalFrom[hp];
  if(target) wcb.send(target, buf);
  Serial.printf("[cal] W%u: %s\n", (unsigned)target, buf);
#else
  buf[i + n] = '\r';
  if(!wdpInFlight()) Serial.write((const uint8_t*)buf, (size_t)(i + n + 1));
#endif
}
#endif

void wagHP(byte hp, byte type){
  #ifndef ENABLEBASICHP
   int speed = 250;
    if(WagCount[hp] < 0) {WagCount[hp] = 0;WagTimer[hp]=millis();}                  
    if(millis()-WagTimer[hp]>=400) {
      WagCount[hp]++;
      WagTimer[hp]=millis();          
      if (WagCount[hp] % 2) {
        if(type==1) {positionHP(hp, 3, speed);}    //  On Odd Count, Wag HP Left
        if(type==2) {positionHP(hp, 0, speed);}    //  On Odd Count, Wag HP Down
      }
      else {
        if(type==1) {positionHP(hp, 6, speed);}    //  On Even Count, Wag HP Right  
        if(type==2) {positionHP(hp, 2, speed);}    //  On Even Count, Wag HP Up 
      } 
    }
  #else
      #ifdef DEBUG
        if(hp==0) {Serial.print(F("Front HP: "));}
        else if(hp==1) {Serial.print(F("Rear HP: "));}
        else if(hp==2) {Serial.print(F("Top HP: "));}
        Serial.println(F("Wag mode is not possible when Basic Positioning is enabled."));
        flushCommandArray(hp,1);
      #endif
  #endif
}
    
//////////////////////////////////////////////////////////////////////////////////////////
///*****                            HP LED Functions                              *****///
//////////////////////////////////////////////////////////////////////////////////////////

void ledOFF(byte hp) {
  for(int i=0; i<NEO_JEWEL_LEDS; i++) {neoStrips[hp].setPixelColor(i,C_OFF);} 
  neoStrips[hp].show();
}

      
void ledColor(byte hp, int c) {
  for(int i=0; i<NEO_JEWEL_LEDS; i++) {neoStrips[hp].setPixelColor(i,BASIC_COLOR(c, 0));} 
  neoStrips[hp].show();
}

void resetLEDtwitch(int hp) {
  ledOFF(hp);
  twitchLEDTime[hp] = (1000L*random(LEDTwitchInterval[hp][0],LEDTwitchInterval[hp][1]))+millis(); 
}

//////////////////////////////////////////////////////////
///*****        Color Projector Function          *****///
//////////////////////////////////////////////////////////
void colorProjectorLED(byte hp, int c) {
  if ((millis() - tCounter[hp]) > interval[hp]) {
    for(int i=0; i<NEO_JEWEL_LEDS; i++) { neoStrips[hp].setPixelColor(i,BASIC_COLOR(c, random(0,10))); }
    neoStrips[hp].show();
    tCounter[hp]=millis();
    interval[hp]=random(50,150);
  }
}
        
/////////////////////////////////////////////////////////
///*****           Dim Pulse Function            *****///
/////////////////////////////////////////////////////////
        
void dimPulse(byte hp, int c, int setting) {
  int inter = map(setting, 0, 9, dimPulseSpeedRange[1], dimPulseSpeedRange[0]);
  long elapsed;
  int frames;
  if ((millis() - tCounter[hp]) > interval[hp]) {
    elapsed = millis() - tCounter[hp];
    frames = elapsed/inter;
    if(frames >= 64) {tCounter[hp] = millis();}     
    if (frames > 32) {frames = 32-(frames - 32);}
    if(elapsed>=inter) {
      for(int i=0; i<NEO_JEWEL_LEDS; i++)
        neoStrips[hp].setPixelColor(i, dimColorVal(c,(frames*8)));
        neoStrips[hp].show();
    }
  }
}

void ShortCircuit(byte hp, int c) {
  if(SCloop[hp] <= SCMAXLOOPS) {
    if ((millis() - tCounter[hp]) > SCinterval[hp]) {
      if(SCflag[hp] == false) {
        for(int i=0; i<NEO_JEWEL_LEDS; i++)
          neoStrips[hp].setPixelColor(i,C_OFF);
        SCflag[hp] = true;
        SCinterval[hp] = 10+(SCloop[hp]*random(15,25));
      } 
      else {
        for(int i=0; i<NEO_JEWEL_LEDS; i++)
          neoStrips[hp].setPixelColor(i,BASIC_COLOR(c, random(0,10)));
        neoStrips[hp].show();
        SCflag[hp] = false;
        SCloop[hp]++; 
      }
      tCounter[hp] = millis();
      neoStrips[hp].show();
    }  
  }   
}

            
/////////////////////////////////////////////////////////
///*****             Cycle Function              *****///
/////////////////////////////////////////////////////////

void cycle(byte hp, int c) { 
  const unsigned int inter = 75;
  if ((millis() - tCounter[hp]) > inter) {
    tCounter[hp]=millis();
    neoStrips[hp].setPixelColor(0, C_OFF);     // Center LED is always off
    if (Frame[hp] >= NEO_JEWEL_LEDS) {Frame[hp]=0;}
    for (int i = 1; i<NEO_JEWEL_LEDS; i++) { 
      if (i == Frame[hp]) {neoStrips[hp].setPixelColor(i, BASIC_COLOR(c, 0));}
      else {neoStrips[hp].setPixelColor(i, C_OFF);}                      
    }
    neoStrips[hp].show(); 
    Frame[hp]++;
  }
}




///////////////////////////////////////////////////////
///*****           Rainbow Functions           *****///
///////////////////////////////////////////////////////
      
void rainbow(byte hp) {
  const unsigned int inter = 10;
  long elapsed;
  unsigned int frames;  
  elapsed = millis() - tCounter[hp];
  frames = elapsed/inter;
  if(frames > 256*5) {
    tCounter[hp]=millis();
  }
  else {        
    for(int i=0; i<NEO_JEWEL_LEDS; i++) {
      neoStrips[hp].setPixelColor(i, Wheel(((i * 256 / NEO_JEWEL_LEDS) + frames) & 255));
    }
    if(elapsed>=inter) {neoStrips[hp].show();}
  }              
}


/////////////////////////////////////////////////////////
///*****             Wheel Function              *****///
/////////////////////////////////////////////////////////
/// Input a value 0 to 255 to get a color value. The  ///   
/// colours are a transition r - g - b - back to r.   ///
/////////////////////////////////////////////////////////
      
uint32_t Wheel(byte WheelPos) {
  if(WheelPos < 85) {
    return Color(WheelPos * 3, 255 - WheelPos * 3, 0);
  }
  else if(WheelPos < 170) {
    WheelPos -= 85;
    return Color(255 - WheelPos * 3, 0, WheelPos * 3);
  }
  else {
    WheelPos -= 170;
    return Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
} 
      
/////////////////////////////////////////////////////////
///*****          Dim Color Function 1           *****///
/////////////////////////////////////////////////////////
/// Input a value 0 to 255 to get a color value at a  ///   
/// specific brightness.                              ///
/// Takes and int color value and returns an          ///
/// uint32_tcolor value.                              ///
/// Used for soft fade in/outs.                       ///
/////////////////////////////////////////////////////////  
      
uint32_t dimColorVal(int c, int brightness) {
#if defined(ARDUINO_ARCH_ESP32)
  if (brightness == 0) brightness = 1;   // once a dim-pulse cycle: an AVR's x/0 carries on (full colour), an ESP32's reboots it
#endif
  switch (c) {                                                
  case 1: return Color(255/brightness, 0, 0); break;
  case 2: return Color(255/brightness, 255/brightness, 0);break;
  case 3: return Color(0, 255/brightness, 0); break;
  case 4: return Color(0, 255/brightness, 255/brightness);break;
  case 5: return Color(0, 0, 255/brightness); break;
  case 6: return Color(255/brightness, 0, 255/brightness); break;
  case 7: return Color(255/brightness, 180/brightness, 0); break;
  case 8: return Color(255/brightness, 255/brightness, 255/brightness); break;
  case 9: return C_OFF; break;
  default: return C_OFF; break;                                          
  }   
}  

/////////////////////////////////////////////////////////
///*****    RGB to Hex Color Value Converter      *****///
/////////////////////////////////////////////////////////
///    Converts and returns a color's 3 seperat RGB   /// 
///       value as an uint32_t value.                 ///   
/////////////////////////////////////////////////////////        

uint32_t Color(byte r, byte g, byte b)
{
  uint32_t c;
  c = r;
  c <<= 8;
  c |= g;
  c <<= 8;
  c |= b;
  return c;
} 


/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////                                                                                               /////
/////                                    Constructs Command Arrays                                  /////
/////                                                                                               /////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////// 
void processCommands(byte hp, byte type) {
  flushCommandArray(hp, typeState);          // Flushes Command Array
  if (type == 0) {
    LED_command[hp].LEDFunction = functionState;
    if(optionState >= 0) {
      if(optionState==0)
        LED_command[hp].LEDOption1=random(0,9);
      else
        LED_command[hp].LEDOption1 = optionState;
    }
    else {
      if(functionState==7)
          LED_command[hp].LEDOption1 = shortColor[hp];
        else
          LED_command[hp].LEDOption1 = defaultColor[hp];
    }
    if(optionState2 >= 0 && functionState == 3)
      LED_command[hp].LEDOption2 = optionState2;
    else if (optionState2 < 0 && functionState == 3)
      LED_command[hp].LEDOption2 = DIMPULSESPEED;
    if(halt) { LED_command[hp].LEDHalt = halt; }
    LEDHaltTime[hp] = millis();
    varResets(hp);
  }
  else if (type == 1) {
    HP_command[hp].HPFunction = functionState;
    HP_command[hp].HPOption1 = optionState;
    if(halt) { HP_command[hp].HPHalt = halt; }
    HPHaltTime[hp] = millis();
    WagCount[hp] = -1;
  }

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////                                                                                               /////
/////                   Consolidates Flushing Command Arrays into Single Function                   /////
/////                                                                                               /////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////// 
void flushCommandArray(byte hp, byte type) {
  int color;
  if(type==0) { 
    if(offcolor[hp] >= 0 && !offcoloroverride[hp]) { LED_command[hp].LEDFunction = 100; color = offcolor[hp]; }
    else { LED_command[hp].LEDFunction = -1; color = -1; }
    LED_command[hp].LEDOption1 = color;
    LED_command[hp].LEDOption2 = -1;
    LED_command[hp].LEDHalt = -1;
  }
  else if(type==1) {
   HP_command[hp].HPFunction = -1;
   HP_command[hp].HPOption1 = -1;
   HP_command[hp].HPHalt = -1;
   if(enableTwitchHP[hp]) { resetHPtwitch(hp); }  // Resets HP Twitch time so random twich doesn't immediately occur following external position command.  
  } 
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////                                                                                               /////
/////                          Consolidates Variable Reset in Single Function                       /////
/////                                                                                               /////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////            
             
void varResets(byte hp) {
  Frame[hp]=0;
  SCflag[hp] = false;
  SCloop[hp] = 0;
  SCinterval[hp] = 10;
  ledOFF(hp);                                    // Clears Any Remaining Lit LEDs 
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////                                                                                               /////
/////                            Onboard LED Communication Status Trigger                           /////
/////                                                                                               /////
///// statusLEDOn - Turn on the LED                                                                 /////
///// statusLEDCheck - Check if enough time has passed and we should turn off the LED               /////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////// 
void statusLEDOn() {
#if defined(ARDUINO_ARCH_ESP32)
  statusPixel.setPixelColor(0, statusPixel.Color(0, 24, 0));
  statusPixel.show();
  statusLit = true;
#else
  digitalWrite(STATUSLEDPIN, HIGH);
#endif
  ledtimer = millis();
}

void statusLEDCheck() {
#if defined(ARDUINO_ARCH_ESP32)
  if(statusLit && millis() - ledtimer >= STATUSLEDMSECS) {   // clear once, not every loop pass
    statusPixel.setPixelColor(0, 0);
    statusPixel.show();
    statusLit = false;
  }
#else
  if(millis() - ledtimer >= STATUSLEDMSECS)
    digitalWrite(13, LOW);
#endif
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////                                                                                               /////
/////                             Serial & I2C Communication Functions                              /////
/////                                                                                               /////
/////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////  
    
      
/////////////////////////////////////////////////////////
///*****          Serial Event Function          *****///
/////////////////////////////////////////////////////////
/// This routine is run between loop() runs, so using ///
/// delay inside loop can delay response.  Multiple   ///
/// bytes of data may be available.                   ///
/////////////////////////////////////////////////////////
      
#if !defined(ARDUINO_ARCH_ESP32)   // ESP32: commands come only from the WCB mesh (src/mesh/)
void serialEvent() {
  while (!stringComplete && Serial.available()) {      // DroidNet: stop at the terminator; the next line waits in the UART's RX ring for the next pass
    char inChar = (char)Serial.read();                 // Receive each byte as a character        
    if (inChar == '\r' || inChar == '\n') {            // if the incoming character is a carriage return (\r) or newline (\n), it denotes end of command
      if (inputString.length() > 0) stringComplete = true;   // DroidNet: a blank line (the \n of \r\n) is not a command
    } 
    else if ((int)inputString.length() < INPUTBUFFERLEN) {   // DroidNet: flood guard — trailing bytes drop, never wrap (fork spec §5.1)
      inputString += inChar;                           // Add each Character to inputString
    }
    statusLEDOn();
  }
}
/////////////////////////////////////////////////////////
///*****            I2C Event Function           *****///
/////////////////////////////////////////////////////////
///  This routine is run when an onRecieve event is   ///
///     triggered.  Multiple bytes of data may be     ///
///                    available.                     ///
/////////////////////////////////////////////////////////            
      
void i2cEvent(int howMany)
{  
  // DroidNet: this runs inside the TWI interrupt. It used to clear and fill inputString, the
  // String serialEvent() is building, so an I2C command wiped a serial line in flight. It now
  // fills its own buffer and loop() takes it from there.
  byte i=0;
  while(Wire.available())  {                            // loop through all incoming bytes
    char inChar = (char)Wire.read();                    // Receive each byte as a character
    if(i<MAXCOMMANDLENGTH) {
       dnI2cBuffer[i++] = inChar;
    }
  }
  dnI2cBuffer[i] = '\0';
  dnI2cComplete = true;                                 // Once done, set a flag so the main loop can do something about it. 
  statusLEDOn();
}
#endif
