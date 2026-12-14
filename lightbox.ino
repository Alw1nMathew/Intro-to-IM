//final project arduino
//button p5 sends "B" when pressed, p5 switches to the next scene
//p5 leds p5 sends "r,g,b,level,flash,scene" about 30 times a second
//the strip shows the scene color, a level meter growing out from the middle and a flash on every kick

#include <Adafruit_NeoPixel.h>

const int LED_PIN = 6;
const int BUTTON_PIN = 2;
const int NUM_LEDS = 68;     //how many leds are on my strip
const int BRIGHTNESS = 30;   //0 to 255, kept low so the usb cable can power all 68 leds
                             

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

//what p5 sent last
int r = 0;
int g = 0;
int b = 0;
int level = 0;   //0 to 255 how loud the music is
int flash = 0;   //0 to 255 jumps up on every kick then fades
int scene = 0;   //0 tunnel 1 acid 2 warehouse

//the message builds up here one letter at a time until the newline
char message[40];
int messageLength = 0;
unsigned long lastMessage = 0;  //when the last full message came in

//button
int buttonState = HIGH;     
int lastReading = HIGH;
unsigned long lastChange = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show();  //start with everything off
}

void loop() {
  checkButton();
  readSerial();

  //no messages for a second = p5 isnt connected yet
  if (millis() - lastMessage > 1000 && Serial.available() == 0) {
    idle();
  }
}

//send "B" once per press
//the button bounces so it has to stay the same for 30ms to count
void checkButton() {
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastReading) {
    lastChange = millis();
    lastReading = reading;
  }
  if (millis() - lastChange > 30 && reading != buttonState) {
    buttonState = reading;
    if (buttonState == LOW) {
      Serial.println("B");
    }
  }
}

//read letters as they come i, and when the newline arrives read the numbers out of the message
void readSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      message[messageLength] = '\0';
      int nr, ng, nb, nlevel, nflash, nscene;
      //only use it if all 6 numbers are there, so a broken message doesnt glitch the leds
      if (sscanf(message, "%d,%d,%d,%d,%d,%d", &nr, &ng, &nb, &nlevel, &nflash, &nscene) == 6) {
        r = nr;
        g = ng;
        b = nb;
        level = nlevel;
        flash = nflash;
        scene = nscene;
        lastMessage = millis();
        //the strip only updates right after a message, because while strip.show() is running
        //the arduino cant listen to serial, and right after a message is when p5 is quiet
        drawLeds();
      }
      messageLength = 0;
    } else if (messageLength < 39) {
      message[messageLength] = c;
      messageLength++;
    }
  }
}

void drawLeds() {
  float middle = (NUM_LEDS - 1) / 2.0;
  float meter = level / 255.0 * (NUM_LEDS / 2.0);  //how many leds out from the middle are lit
  float f = flash / 255.0;

  for (int i = 0; i < NUM_LEDS; i++) {
    float distance = abs(i - middle);

    //inside the meter = full color, outside = a dim glow so the box never goes fully dark
    float bright = 0.12;
    if (distance < meter) {
      bright = 1.0;
    }
    float pr = r * bright;
    float pg = g * bright;
    float pb = b * bright;

    if (scene == 2) {
      //warehouse: white strobe on the kick
      pr = pr + (204 - pr) * f;
      pg = pg + (204 - pg) * f;
      pb = pb + (204 - pb) * f;
    } else {
      //tunnel and acid: the whole strip lights up in the scene color on the kick
      pr = max(pr, r * f);
      pg = max(pg, g * f);
      pb = max(pb, b * f);
    }

    strip.setPixelColor(i, strip.Color(constrain(pr, 0, 255), constrain(pg, 0, 255), constrain(pb, 0, 255)));
  }
  strip.show();
}

//slow purple breathing while waiting for p5
void idle() {
  float breath = (sin(millis() / 800.0) + 1) / 2;  //goes 0 to 1 and back
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, strip.Color(10 + 50 * breath, 0, 20 + 80 * breath));
  }
  strip.show();
  delay(20);
}
