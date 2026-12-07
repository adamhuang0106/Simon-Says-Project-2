# Simon Says Arduino Game

This is my Simon Says memory game for COMP 120 Project 2.

The Arduino lights up a random pattern on two LEDs (green on the left, red on the right) and plays a sound for each one. You have to repeat the pattern with two buttons. Every time you get it right, the pattern gets one step longer. If you press the wrong button or take longer than 3 seconds, you lose.

## What you need

- Arduino Uno
- 1 green LED and 1 red LED
- 2 resistors (220 ohm) for the LEDs
- 2 push buttons
- Piezo buzzer
- Breadboard and wires

## Wiring
 
- Green LED -> pin 7 (with a resistor to GND)
- Left button -> pin 6 and GND
- Red LED -> pin 5 (with a resistor to GND)
- Right button -> pin 4 and GND
- Buzzer + -> pin 3, buzzer - -> GND
 
The buttons use INPUT_PULLUP, so you don't need resistors for them.
 <img width="1267" height="735" alt="image" src="https://github.com/user-attachments/assets/b5e77b4f-40a7-49a6-a6d0-8b345145e1dc" />
## How to run it
 
1. Open the .ino file in the Arduino IDE
2. Upload it to the Arduino
3. Open the Serial Monitor at 9600 baud
 
## How to play
 
- Press either button to start
- Watch the LEDs and listen to the sounds
- Press the buttons in the same order
- Keep going until you mess up
 
When the game ends, the Serial Monitor shows how many levels you got and your best score since the Arduino was turned on.

Example:
 
```
Level 2:
LED sequence: LR
You pressed: LL
Wrong! Game Over!
Levels completed: 1
Best this session: 1
```
 
## Notes
 
- The longest the pattern can get is 50
- You can change the speed and the timeout with the constants at the top of the code
- The best score is stored in a static variable, so it resets when the Arduino resets
