#include <SPI.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <Adafruit_NeoPixel.h>

#define HARDWARE_TYPE MD_MAX72XX::PAROLA_HW
#define MAX_DEVICES 8
#define LIGHT_BITS 16
#define MAX_ZONES 4

// Connections for SPI, LEDs and matrices
const uint8_t LED_CS = 12;
const uint8_t LIGHT_CS = 10;
const uint8_t MAX7219_CS = 15;


// Connections for buttons inputs
// Player 1
static const uint8_t button1Pin = 2;
// Player 2
static const uint8_t button2Pin = 3;
// Player 3
static const uint8_t button3Pin = 4;
// Player 4
static const uint8_t button4Pin = 5;
// Player 5
static const uint8_t button5Pin = 6;
// Player 6
static const uint8_t button6Pin = 7;
// Player 7
static const uint8_t button7Pin = 8;
// Player 8
static const uint8_t button8Pin = 9;
// Reset
static const uint8_t buttonRPin = 19;
// 10 points
static const uint8_t button10pointPin = 18;
// 5 points
static const uint8_t button5pointPin = 17;
// -5 points
static const uint8_t button_5pointPin = 16;

// debounce timings
// B10: +10 points button
// B5: +5 points button
// B_5: -5 points button
// BR: Reset button
unsigned long lastB10DebounceTime = 0;
unsigned long lastB5DebounceTime = 0;
unsigned long lastB_5DebounceTime = 0;
unsigned long lastBRDebounceTime = 0;
static const unsigned long debounceDelay = 50;

// tracking of button states for debounce
int b10State = LOW;
int lastB10State = LOW;
int b5State = LOW;
int lastB5State = LOW;
int b_5State = LOW;
int lastB_5State = LOW;
int bRState = LOW;
int lastBRState = LOW;

// have the houses been picked?
bool house_set = false;
// index of chosen house in *houses
uint8_t house_1 = 0;
uint8_t house_2 = 0;
// name the houses
const char *houses[] = {"Pears  ", "Percival  ", "Winkworth  ", "Wollaston  "};


// has a player button been pressed?
bool answered = false;

// which player has pressed the button?
uint8_t live_player = 0;

// score record - house 1 and house 2
int points_1 = 0;
int points_2 = 0;
// need to convert int to char[] for display
char s1[8];
char s2[8];

//define hardware for matrix and initialise
MD_Parola disp = MD_Parola(HARDWARE_TYPE, MAX7219_CS, MAX_DEVICES);

//define hardware for LED strips and initialise
Adafruit_NeoPixel strip(LIGHT_BITS, LIGHT_CS, NEO_GRB + NEO_KHZ800);

void setup() {
  //Set up pins
  pinMode(LED_CS, OUTPUT);
  pinMode(MAX7219_CS, OUTPUT);
  pinMode(button1Pin, INPUT);
  pinMode(button2Pin, INPUT);
  pinMode(button3Pin, INPUT);
  pinMode(button4Pin, INPUT);
  pinMode(button5Pin, INPUT);
  pinMode(button6Pin, INPUT);
  pinMode(button7Pin, INPUT);
  pinMode(button8Pin, INPUT);
  pinMode(buttonRPin, INPUT);
  pinMode(button10pointPin, INPUT);
  pinMode(button5pointPin, INPUT);
  pinMode(button_5pointPin, INPUT);

  //use hardware SPI
  SPI.begin();
  
  //initialise matrix display with maximum of 4 zones
  disp.begin(4);
  //set matrix and scroll parameters
  disp.setScrollSpacing(4);
  disp.setIntensity(10);
  disp.displayClear();
  disp.setCharSpacing(1);

  //Initial zoning for matrix
  //set Zone 0 as bottom right row
  disp.setZone(0,0,1);
  //set Zone 1 as bottom left row
  disp.setZone(1,2,3);
  //set Zone 2 as top row
  disp.setZone(2,4,7);
  // show house choice instruction on top row of matrix display
  disp.displayZoneText(2,"Select houses to play. Press +10 to choose, then reset to select.", PA_CENTER, 80, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
  // show house 1 current choice on zone 0, bottom right
  disp.displayZoneText(0, houses[house_1], PA_CENTER, 80, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
  // show house 2 current choice on zone 1, bottom left
  disp.displayZoneText(1, houses[house_2], PA_CENTER, 80, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);

  //initialise LED strip
  strip.begin();
  strip.show();
}

void loop() {
  // check if matrix animation has finished in any zone
  // reset that zone if it has
  byte stat = getStatus();
  if(stat & 0b00000001) {
    disp.displayReset(0);
  }
  if(stat & 0b00000010) {
    disp.displayReset(1);
  }
  if(stat & 0b00000100) {
    disp.displayReset(2);
  }
  if(stat & 0b00001000) {
    disp.displayReset(3);
  }

  if (!house_set) {
    // have not yet selected the houses to play
    // cycle through house 1 choices
    check_B10_press();
    // cycle through house 2 choices
    check_B_5_press();
    // confirm choices
    check_reset_press();
  } else {
    // in game
    if (!answered) {
      // wait for a player to answer
      check_button_press();
      if (answered) {
        // player has answered - light up and lock out
        light_up_button();
      }
    } else {
      // player has answered
      // live player team will be assigned points
      // +10 points
      check_B10_press();
      // +5 points
      check_B5_press();
      // -5 points
      check_B_5_press();
      // release button lock - new starter question or give opponents a chance
      check_reset_press();
    }  
  }
}

void check_button_press() {
  // check each button in turn for HIGH value, indicating a button press.
  // update answered to true, and live_player to relevant value.

  if (digitalRead(button1Pin) == HIGH) {
    // Player 1 has pressed
    answered = true;
    live_player = 1;
  } else if (digitalRead(button2Pin) == HIGH) {
    // Player 2 has pressed
    answered = true;
    live_player = 2;
  } else if (digitalRead(button3Pin) == HIGH) {
    // Player 3 has pressed
    answered = true;
    live_player = 3;
  } else if (digitalRead(button4Pin) == HIGH) {
    // Player 4 has pressed
    answered = true;
    live_player = 4;
  } else if (digitalRead(button5Pin) == HIGH) {
    // Player 5 has pressed
    answered = true;
    live_player = 5;
  } else if (digitalRead(button6Pin) == HIGH) {
    // Player 6 has pressed
    answered = true;
    live_player = 6;
  } else if (digitalRead(button7Pin) == HIGH) {
    // Player 7 has pressed
    answered = true;
    live_player = 7;
  } else if (digitalRead(button8Pin) == HIGH) {
    // Player 8 has pressed
    answered = true;
    live_player = 8;
  }
  return;
}

void check_reset_press(){
  // check reset button for HIGH value, indicating button press.
  // update answered to false, and update light state of buttons.

  int reading = digitalRead(buttonRPin);
  if(reading == HIGH && lastBRState == LOW && millis() - lastBRDebounceTime > debounceDelay)
  {
    lastBRDebounceTime = millis();
    // Reset button is pressed
    if (!house_set) {
      // houses finalised - start the game.
      house_set = true;
      // modify matrix display set up
      disp.setZone(2,4,5); // new zone 2 top right
      disp.setZone(3,6,7); // new zone 3 top left
      disp.displayClear();
      // display houses playing in top row of matrix
      disp.displayZoneText(3, houses[house_1], PA_CENTER, 150, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      disp.displayZoneText(2, houses[house_2], PA_CENTER, 150, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      // update points
      show_points();
    } else {
      // resetting after player button press in game - new starter question or give opponents a chance
      answered = false;
      live_player = 0;
      light_up_button();
      strip.clear();
      strip.show();
    }
  }
  lastBRState = reading;
}

void check_B10_press() {
  // check +10 point button for HIGH value, indicating button press.

  int reading = digitalRead(button10pointPin);
  if(reading == HIGH && lastB10State == LOW && millis() - lastB10DebounceTime > debounceDelay)
  {
    lastB10DebounceTime = millis();
    // +10 button is pressed
    if (answered) {
      // add 10 points to current team
      set_points(10);
    } else if (!house_set) {
      // cycle through houses for house 1
      house_1++;
      house_1%=4;
      // update display with currently selected house
      disp.displayClear(1);
      disp.displayZoneText(1, houses[house_1], PA_CENTER, 80, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    }
  }
  lastB10State = reading;
}

void check_B5_press() {
  // check +5 point button for HIGH value, indicating button press.
  int reading = digitalRead(button5pointPin);
  if(reading == HIGH && lastB5State == LOW && millis() - lastB5DebounceTime > debounceDelay)
  {
    lastB5DebounceTime = millis();
    // +5 button is pressed
    if (answered) {
      // add 5 points to current team
      set_points(5);
    }
  }
  lastB5State = reading;
}

void check_B_5_press() {
  // check -5 point button for HIGH value, indicating button press.

  int reading = digitalRead(button_5pointPin);
  if(reading == HIGH && lastB_5State == LOW && millis() - lastB_5DebounceTime > debounceDelay)
  {
    lastB_5DebounceTime = millis();
    // -5 button is pressed
    if (answered) {
      // subtract 5 points from current team
      set_points(-5);
    } else if (!house_set) {
      // cycle through houses for house 2
      house_2++;
      house_2%=4;
      // update display with currently selected house
      disp.displayClear(0);
      disp.displayZoneText(0, houses[house_2], PA_CENTER, 80, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    }
  }
  lastB_5State = reading;
}

void light_up_button() {
  // Update button lighting state
  // if a player has answered, illuminate that light.
  // if in reset state (answered == false) then turn off lights.
  // Create a 16-bit value for two 74HC595 chips
  // Bit positions: [15..8] second chip, [7..0] first chip
  uint16_t data = 0;
  if (answered) {
    // Turn on bit x (first chip) and bit x+8 (second chip)
    data |= (1 << live_player-1);
    data |= (1 << live_player+7);
  }
  // Send data via SPI

  // LED on base unit and buttons
  digitalWrite(LED_CS, LOW);
  SPI.transfer16(data);  // Sends MSB first by default
  digitalWrite(LED_CS, HIGH);

  // Strip light - this might not be necessary?
  digitalWrite(LIGHT_CS, LOW);
  SPI.transfer16(data);
  digitalWrite(LIGHT_CS, HIGH);
  
  // Strip light - as neopixel ring in simulation - might not be necessary (2)? 
  uint8_t team = live_player < 5 ? 0 : 8;
  strip.fill(strip.Color(255, 255 , 122), team, 8);
  strip.show();
}

void set_points(int delta_points) {
  if (live_player < 5) {
    // team 1 score change
    points_1 += delta_points;
  } else {
    // team 2 score change
    points_2 += delta_points;
  }
  show_points();
}

void show_points() {
  // convert points to char[] representation
  itoa(points_1, s1, 10);
  itoa(points_2, s2, 10);

  // default to static points on display
  textEffect_t team_1_scroll = PA_PRINT;
  textEffect_t team_2_scroll = PA_PRINT;

  // scroll score if >= 200 or < -100 for each team
  if (points_1 >=200 || points_1 <= -100) {
    team_1_scroll = PA_SCROLL_LEFT;
  } 
  if (points_2 >=200 || points_2 <= -100) {
    team_2_scroll = PA_SCROLL_LEFT;
  } 

  if (answered) {
    // update live_players' team score only
    if (live_player < 5) {
      disp.displayZoneText(0, s1, PA_RIGHT, 80, team_1_scroll, team_1_scroll);
      disp.displayClear(0);
      disp.displayClear(0);
    } else {
      disp.displayZoneText(1, s2, PA_LEFT, 80, team_2_scroll, team_2_scroll);
      disp.displayClear(1);
      disp.displayClear(1);

    }
  } else {
    // update all scores (initial setup only)
    disp.displayZoneText(0, "0", PA_RIGHT, 0, team_1_scroll, team_1_scroll);
    disp.displayZoneText(1, "0", PA_LEFT, 0, team_2_scroll, team_2_scroll);
    disp.displayReset();
  }
}

byte getStatus() {
  // check animation (scroll) status for each zone
  // return status as byte: 1 = complete, 0 = incomplete in each bit
  static byte status = 0;
  disp.displayAnimate();
  for (int z = 0; z < MAX_ZONES; z++) {
    disp.getZoneStatus(z) ? bitSet(status, z) : bitClear(status, z);
  }
  return status;
}
