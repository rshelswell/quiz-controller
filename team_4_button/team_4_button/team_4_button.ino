// team_4_button.ino
// Arduino Uno/Nano controller for 4 button quiz game
// Two teams of two players
// Button press locks out other players and
// illuminates indicator for player and team
// Team 1: Players 1 & 2
// Team 2: Players 3 & 4

// 74HC595 Connections for LED control
// first 4 bits for player indicators,
// bits 5 & 6 for team indicator.

// ST_CP pin 12
static const uint8_t ledLatchPin = 10;
// SH_CP pin 11
static const uint8_t ledClockPin = 11;
// DS pin 14
static const  uint8_t ledDataPin = 12;


// Connections for buttons inputs

// Player 1
static const uint8_t button1Pin = 4;
// Player 2
static const uint8_t button2Pin = 5;
// Player 3
static const uint8_t button3Pin = 6;
// Player 4
static const uint8_t button4Pin = 7;
// Reset
static const uint8_t buttonRPin = 8;

// has a button been pressed?
bool answered = false;

// which player has pressed the button?
uint8_t live_player = 0;

void setup() {
  // Setup output pins (74HC595)
  pinMode(ledLatchPin, OUTPUT);
  pinMode(ledClockPin, OUTPUT);
  pinMode(ledDataPin, OUTPUT);

  digitalWrite(ledLatchPin, HIGH);

  //Setup input pins (buttons)
  pinMode(button1Pin, INPUT);
  pinMode(button2Pin, INPUT);
  pinMode(button3Pin, INPUT);
  pinMode(button4Pin, INPUT);
  pinMode(buttonRPin, INPUT);
}

void loop() {
  if (!answered) {
    check_button_press();
    if (answered) {
      light_up_button();
    }
  } else {
    check_reset_press();
  }
}

void check_button_press() {
  // check each button in turn for HIGH value, indicating a button press.
  // update answered to true, and live_player to relevant value.

  if (digitalRead(button1Pin) == HIGH) {
    // Player 1 has pressed
    answered = true;
    live_player = 1;
    return;
  }
  if (digitalRead(button2Pin) == HIGH) {
    // Player 2 has pressed
    answered = true;
    live_player = 2;
    return;
  }
  if (digitalRead(button3Pin) == HIGH) {
    // Player 3 has pressed
    answered = true;
    live_player = 3;
    return;
  }
  if (digitalRead(button4Pin) == HIGH) {
    // Player 4 has pressed
    answered = true;
    live_player = 4;
    return;
  }
}

void check_reset_press() {
  // check reset button for HIGH value, indicating button press.
  // update answered to false, and update light state of buttons.
  if (digitalRead(buttonRPin) == HIGH) {
    // Reset button is pressed
    answered = false;
    light_up_button();
  }
}

void light_up_button() {
  // Update button lighting state
  // if a player has answered, illuminate that light.
  // Illuminate corresponding team light.
  // if in reset state (answered == false) then turn off lights.

  digitalWrite(ledLatchPin, LOW);
  if (answered) {
    uint8_t team_bit = (live_player < 2 ) ? 4 : 5;
    shiftOut(ledDataPin, ledClockPin, MSBFIRST, (1<<(live_player-1)+(1<<team_bit)));
  } else {
    shiftOut(ledDataPin, ledClockPin, MSBFIRST, 0);
  }
  digitalWrite(ledLatchPin, HIGH);
}