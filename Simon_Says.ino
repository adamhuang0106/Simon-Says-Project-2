/*
  Simon Says - Arduino Memory Game
  COMP 120 - Project 2

  The game shows a random sequence on two LEDs (Left / Right). The player
  repeats it with two buttons. Each correct round adds one more step.
  A wrong button, or no press within 3 seconds, ends the game.

  Wiring:
    Left LED (green)  -> pin 7 (through a resistor to GND)
    Left button       -> pin 6 and GND (internal pull-up)
    Right LED (red)   -> pin 5 (through a resistor to GND)
    Right button      -> pin 4 and GND (internal pull-up)
    Piezo (+)         -> pin 3, Piezo (-) -> GND

  VIDEO NOTES: ctrl F "talk"
*/

// ------------------------------------------------------------------
// Pins
// ------------------------------------------------------------------
const int LEFT_LED_PIN     = 7;   // green
const int LEFT_BUTTON_PIN  = 6;
const int RIGHT_LED_PIN    = 5;   // red
const int RIGHT_BUTTON_PIN = 4;
const int BUZZER_PIN       = 3;

// ------------------------------------------------------------------
// Sides and round results
// ------------------------------------------------------------------
const int SIDE_LEFT  = 0;
const int SIDE_RIGHT = 1;
const int SIDE_NONE  = -1;

const int ROUND_PASSED  = 0;
const int ROUND_WRONG   = 1;
const int ROUND_TIMEOUT = 2;

// ------------------------------------------------------------------
// Game settings
// ------------------------------------------------------------------
// >>> TALK #10: max length is 50, and all the timings are constants here so they're easy to change
const int MAX_LENGTH = 50;
const int LIGHT_ON_MS = 250;
const int LIGHT_OFF_MS = 250;
const unsigned long TIMEOUT_MS = 3000;
const int PAUSE_MS = 800;
const int DEBOUNCE_MS = 30;
const int NOTE_GAP_MS = 50;

// ------------------------------------------------------------------
// Notes (Hz)
// ------------------------------------------------------------------
const int NOTE_C4 = 262;
const int NOTE_E4 = 330;
const int NOTE_G4 = 392;
const int NOTE_C5 = 523;
const int NOTE_E5 = 659;
const int NOTE_G5 = 784;
const int NOTE_C6 = 1047;
const int ERROR_TONE = 150;

// ------------------------------------------------------------------
// Function prototypes
// ------------------------------------------------------------------
void waitForStart();
int playGame();
int extendSequence(int sequence[], int length);
void showSequence(int sequence[], int length);
int getPlayerResponse(int sequence[], int length);
void reportLoss(int result);
int updateBestScore(int score);
void printSummary(int score, int best);

int readButton();
int waitForPress(unsigned long timeoutMs);
void holdUntilRelease(int side);
void flashSide(int side);

int ledPinFor(int side);
int buttonPinFor(int side);
int toneFor(int side);
char sideToChar(int side);

void playNote(int frequency, int durationMs);
void playIntroTune();
void playSuccessSound();
void playErrorSound();
void playGameOverTune();

// ==================================================================
// Entry points
// ==================================================================

// setup(): runs once, starts Serial and sets the pin modes
void setup() {
  // >>> TALK #2: this starts the Serial Monitor (shows level, pattern, presses, score)
  Serial.begin(9600);
  pinMode(LEFT_LED_PIN, OUTPUT);
  pinMode(RIGHT_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  // >>> TALK #1: buttons use INPUT_PULLUP, so pressed = LOW and no extra resistors needed
  pinMode(LEFT_BUTTON_PIN, INPUT_PULLUP);   // pressed = LOW
  pinMode(RIGHT_BUTTON_PIN, INPUT_PULLUP);
}

// -----

// loop(): runs one complete game, then starts over
// >>> TALK #3: loop = wait for start, play the game, update best score, print summary, repeat
void loop() {
  waitForStart();
  int score = playGame();
  int best = updateBestScore(score);
  playGameOverTune();
  printSummary(score, best);
}

// ==================================================================
// Game flow
// ==================================================================

// -----

// waitForStart(): waits for a button press and release, then seeds the random generator
void waitForStart() {
  Serial.println();
  Serial.println("Press either button to start a new game.");

  while (readButton() == SIDE_NONE) {
    // wait for a press
  }
  while (readButton() != SIDE_NONE) {
    // wait for release
  }
  delay(DEBOUNCE_MS);
  // >>> TALK #5: seed random with micros() when you press start, so every game is different
  randomSeed(micros());   // different sequence every game
}

// -----

// playGame(): plays levels until the player loses, and returns the levels completed
int playGame() {
  // >>> TALK #4: the pattern is stored in an int array (0 = left, 1 = right)
  int sequence[MAX_LENGTH];   // the array that stores the lights
  int length = 0;

  Serial.println("Game starting...");
  playIntroTune();

  while (length < MAX_LENGTH) {
    length = extendSequence(sequence, length);

    Serial.println();
    Serial.print("Level ");
    Serial.print(length);
    Serial.println(":");

    delay(PAUSE_MS);
    showSequence(sequence, length);

    int result = getPlayerResponse(sequence, length);
    if (result != ROUND_PASSED) {
      reportLoss(result);
      return length - 1;
    }

    Serial.print("Correct! Move to Level ");
    Serial.print(length + 1);
    Serial.println("!");
    playSuccessSound();
  }
  return length;
}

// -----

// extendSequence(): adds one random step (Left or Right) and returns the new length
int extendSequence(int sequence[], int length) {
  // >>> TALK #4 (cont.): each level adds one random step with random(2)
  sequence[length] = random(2);   // 0 = left, 1 = right
  return length + 1;
}

// -----

// showSequence(): flashes the sequence on the LEDs and prints it
// >>> TALK #6: showSequence loops through the array and flashes each LED
void showSequence(int sequence[], int length) {
  Serial.print("LED sequence: ");
  for (int i = 0; i < length; i++) {
    Serial.print(sideToChar(sequence[i]));
    flashSide(sequence[i]);
    delay(LIGHT_OFF_MS);
  }
  Serial.println();
}

// -----

// getPlayerResponse(): reads the player's presses and compares them to the sequence
// >>> TALK #7: checks each press against the array, returns passed, wrong, or timeout
int getPlayerResponse(int sequence[], int length) {
  Serial.print("You pressed: ");

  for (int i = 0; i < length; i++) {
    int pressed = waitForPress(TIMEOUT_MS);

    if (pressed == SIDE_NONE) {
      Serial.println();
      return ROUND_TIMEOUT;
    }

    Serial.print(sideToChar(pressed));

    if (pressed != sequence[i]) {
      Serial.println();
      return ROUND_WRONG;
    }
  }

  Serial.println();
  return ROUND_PASSED;
}

// -----

// reportLoss(): prints why the game ended and plays the error sound
void reportLoss(int result) {
  if (result == ROUND_TIMEOUT) {
    Serial.println("Too slow! No button pressed within 3 seconds. Game Over!");
  } else {
    Serial.println("Wrong! Game Over!");
  }
  playErrorSound();
}

// -----

// updateBestScore(): remembers the best score between games using a static variable
int updateBestScore(int score) {
  // >>> TALK #9: static variable keeps the best score between games (resets when the Arduino resets)
  static int best = 0;   // keeps its value between calls
  if (score > best) {
    best = score;
  }
  return best;
}

// -----

// printSummary(): prints the score and best score
void printSummary(int score, int best) {
  Serial.print("Levels completed: ");
  Serial.println(score);
  Serial.print("Best this session: ");
  Serial.println(best);
}

// ==================================================================
// Buttons and LEDs
// ==================================================================

// -----

// readButton(): returns which button is pressed right now (or SIDE_NONE)
int readButton() {
  if (digitalRead(LEFT_BUTTON_PIN) == LOW) {
    return SIDE_LEFT;
  }
  if (digitalRead(RIGHT_BUTTON_PIN) == LOW) {
    return SIDE_RIGHT;
  }
  return SIDE_NONE;
}

// -----

// waitForPress(): waits up to the timeout for a press, returns the side or SIDE_NONE
// >>> TALK #8: uses millis() to check the buttons for up to 3 seconds, then gives up
int waitForPress(unsigned long timeoutMs) {
  unsigned long startTime = millis();

  while (millis() - startTime < timeoutMs) {
    int side = readButton();
    if (side != SIDE_NONE) {
      delay(DEBOUNCE_MS);
      holdUntilRelease(side);
      return side;
    }
  }
  return SIDE_NONE;   // time ran out
}

// -----

// holdUntilRelease(): keeps the LED and tone on while the button is held
void holdUntilRelease(int side) {
  digitalWrite(ledPinFor(side), HIGH);
  tone(BUZZER_PIN, toneFor(side));

  while (digitalRead(buttonPinFor(side)) == LOW) {
    // wait for release
  }

  noTone(BUZZER_PIN);
  digitalWrite(ledPinFor(side), LOW);
  delay(DEBOUNCE_MS);
}

// -----

// flashSide(): turns one LED and its tone on for 250 ms, then off
void flashSide(int side) {
  digitalWrite(ledPinFor(side), HIGH);
  tone(BUZZER_PIN, toneFor(side), LIGHT_ON_MS);
  delay(LIGHT_ON_MS);
  digitalWrite(ledPinFor(side), LOW);
}

// ==================================================================
// Side helpers
// ==================================================================

// -----

// ledPinFor(): returns the LED pin for a side
int ledPinFor(int side) {
  if (side == SIDE_LEFT) {
    return LEFT_LED_PIN;
  }
  return RIGHT_LED_PIN;
}

// -----

// buttonPinFor(): returns the button pin for a side
int buttonPinFor(int side) {
  if (side == SIDE_LEFT) {
    return LEFT_BUTTON_PIN;
  }
  return RIGHT_BUTTON_PIN;
}

// -----

// toneFor(): returns the tone frequency for a side
int toneFor(int side) {
  if (side == SIDE_LEFT) {
    return NOTE_C5;
  }
  return NOTE_G5;
}

// -----

// sideToChar(): converts a side to 'L' or 'R' for printing
char sideToChar(int side) {
  if (side == SIDE_LEFT) {
    return 'L';
  }
  return 'R';
}

// ==================================================================
// Sounds
// ==================================================================

// -----

// playNote(): plays one note for a set time, plus a small gap
void playNote(int frequency, int durationMs) {
  tone(BUZZER_PIN, frequency, durationMs);
  delay(durationMs + NOTE_GAP_MS);
  noTone(BUZZER_PIN);
}

// -----

// playIntroTune(): rising notes at the start of the game
void playIntroTune() {
  playNote(NOTE_C5, 150);
  playNote(NOTE_E5, 150);
  playNote(NOTE_G5, 150);
  playNote(NOTE_C6, 300);
}

// -----

// playSuccessSound(): two quick high notes after a correct round
void playSuccessSound() {
  playNote(NOTE_E5, 100);
  playNote(NOTE_G5, 150);
}

// -----

// playErrorSound(): one long low buzz when the player loses
void playErrorSound() {
  playNote(ERROR_TONE, 600);
}

// -----

// playGameOverTune(): falling notes that signal the end of the game
void playGameOverTune() {
  playNote(NOTE_G4, 300);
  playNote(NOTE_E4, 300);
  playNote(NOTE_C4, 600);
}
