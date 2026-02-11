//#######################################
//
//SLAVE
//
//######################################
#include <LiquidCrystal_I2C.h>
#include <ClickEncoder.h>
#include <TimerOne.h>
#include <FlexCAN_T4.h>

#define encoder_CLK   6
#define encoder_DT    5
#define encoder_SW    4

//CAN
FlexCAN_T4<CAN2, RX_SIZE_256, TX_SIZE_16> can2;

//encoder setup
ClickEncoder *encoder;

//lcd Variables
LiquidCrystal_I2C lcd(0x27, 20, 4);
unsigned long lastLCDUpdate = 0;
const unsigned long lcdUpdateInterval = 100;

//game elements
String item = "Rock";
//0 = rock
//1 = paper
//2 = scissors
int item_num = 0; 

//0 = draw
//1 = loss
//2 = win
int res = 0;

enum State {
  INSTRUCTIONS,
  SELECTION,
  COMMS,
  RESULT,
};


State state = INSTRUCTIONS;

void setup() {
  //LCD
  lcd.init();
  lcd.backlight();

  //CAN setup
  can2.begin();
  can2.setBaudRate(500000);

  //############encoder##############
  //pull up encoder pin
  pinMode(encoder_SW, INPUT_PULLUP);

  //encoder library setup garbagio
  encoder = new ClickEncoder(encoder_CLK, encoder_DT, encoder_SW, 4);
  encoder->setAccelerationEnabled(true);
  Timer1.initialize(1000); // 1ms polling
  Timer1.attachInterrupt(timerIsr);

  //#################################

  Serial.begin(9600);

  lcd.setCursor(0, 0);
  lcd.print("Loading...");
  delay(1500);
  lcd.clear();
}

void loop() {
  //########INSTRUCTION_STATE###########
  while (state == INSTRUCTIONS){
    if (millis() - lastLCDUpdate >= lcdUpdateInterval) {
        lastLCDUpdate = millis();
        lcd.setCursor(0, 0);
        lcd.print("Click the Button");
    }
    ClickEncoder::Button b = encoder->getButton();
    if (b == ClickEncoder::Clicked) {
      state = SELECTION;
      lcd.clear();
    }
  }

//########SELECTION_STATE###########
  while (state == SELECTION){
      item = "Rock";
      if (millis() - lastLCDUpdate >= lcdUpdateInterval) {
        lastLCDUpdate = millis();
        lcd.setCursor(0, 0);
        lcd.print("Rotate/Click to");
        lcd.setCursor(0, 1);
        lcd.print("Choose:" + item);
    }
    int16_t val = encoder->getValue();
    if (val != 0) {

      item_num += val;

      if (item_num < 0) item_num = 2;
      if (item_num > 2) item_num = 0;

      if (item_num == 0) item = "Rock"; lcd.clear();
      if (item_num == 1) item = "Paper"; lcd.clear();
      if (item_num == 2) item = "Scissors"; lcd.clear();
    }
    ClickEncoder::Button b = encoder->getButton();
    if (b == ClickEncoder::Clicked) {
      state = COMMS;
      lcd.clear();
    }
  }

//########COMM_STATE###########
  while (state == COMMS) {
    //LCD 
    lcd.setCursor(0, 0);
    lcd.print("Evaluating...");
    lcd.setCursor(0, 1);
    lcd.print(item + " " + item_num);

    //send CAN message
    CAN_message_t msg;
    msg.id = 0x100;      // CAN ID
    msg.len = 1;         // 1 byte
    msg.buf[0] = item_num; // send RPS selection (0,1,2)
    can1.write(msg);
    Serial.println("MSG sent!");
    
    //receive CAN results
    CAN_message_t wld; //WinLossDraw
    if (can1.read(wld)) {
      res = msg.buf[0];
    }

    //LCD
    delay(200);
    lcd.clear();
    state = RESULT;
  }


  //########RESULT_STATE###########
  while (state == RESULT) {
    lcd.setCursor(0, 0);
    if (res == 0); lcd.print("Draw!");
    if (res == 1); lcd.print("You Lost!");
    if (res == 2); lcd.print("You Won!");
    lcd.setCursor(0, 1);
    lcd.print("Press to Play");
    ClickEncoder::Button b = encoder->getButton();
    if (b == ClickEncoder::Clicked) {
      state = INSTRUCTIONS;
      lcd.clear();
    }
  }


  // :( plz no go below ths line ;(
}

// === Encoder Timer Interrupt ===
void timerIsr() {
    encoder->service();
}
