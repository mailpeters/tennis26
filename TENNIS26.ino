
#include <Servo.h>
#include <arduino-timer.h>


// ***************** motor setup

//
// UPPER MOTOR
//
#define UPPER_RPWM_PIN 5
#define UPPER_LPWM_PIN 6

//
// LOWER MOTOR
//
#define LOWER_RPWM_PIN 2
#define LOWER_LPWM_PIN 3

int upperTargetSpeed = 64;   // 0-255
int lowerTargetSpeed = 64;   // same for prototype

int rampDelay = 100;
int rampStep = 5;



//************ pause button setup

const int pauseButtonPin = 4; // Pin connected to the button
const int ledPin = 13;   // Built-in LED pin
int pauseButtonState = 0;  // variable for reading the pushbutton status


// ********************** launch servo setup
Servo launchServo;
int launchPin = 11;       // Pin connected to the servo signal
int launchInterval = 1000;
const int LAUNCHSTARTPOS = 0;
const int LAUNCHENDPOS = 90;


// ********************** step motor setup

#define STEP_PIN   2
#define DIR_PIN    3
#define ENABLE_PIN 4
#define LIMIT_PIN  8

const int STEPS_PER_REV = 200;
const int STEP_DELAY_US = 1200;

const int MAX_HPOSITION = 1300;
const int MIN_HPOSITION = 300;

// int positions[5] = {7,6,5,4,3};

const bool DIR_TOWARD_HOME = HIGH;
const bool DIR_AWAY_HOME   = LOW;

long currentHPosition = 0;
int nextHPosition = 0;


// ************************** vertical servo setup

auto timer = timer_create_default(); // Create timer instance
Servo myServo;
int servoPin = 9;       // Pin connected to the servo signal
int servoDelayTime = 25;     // Delay in milliseconds per step (increase to go slower)

// int nVPosition = 0;            // Variable to store current position
int nServoIncrement = 5;

const int MAXVPOSITION = 60;
const int MINVPOSITION = 20;

int nShotFrequency = 5000;

int nVPosition = MAXVPOSITION;
int nLastVPosition = MINVPOSITION;


void enableStepMotor() {
  digitalWrite(ENABLE_PIN, LOW);      // enable TB6600
  delay(20);
}

void disableStepMotor() {
  digitalWrite(ENABLE_PIN, HIGH);     // disable TB6600
  delay(20);
}

void singleStep() {
  digitalWrite(STEP_PIN, HIGH);
  delayMicroseconds(STEP_DELAY_US);

  digitalWrite(STEP_PIN, LOW);
  delayMicroseconds(STEP_DELAY_US);
}

void moveSteps(long steps, bool direction) {

  enableStepMotor();

  digitalWrite(DIR_PIN, direction);

  delay(50);     // allow direction to settle

  for (long i = 0; i < steps; i++) {

    // if (homeSwitchPressed()) {
    //   break;
    // }

    singleStep();

    if (direction == DIR_AWAY_HOME)
      currentHPosition++;
    else
      currentHPosition--;
  }

  disableStepMotor();       // IMPORTANT: prevents motor heating
}

bool homeSwitchPressed() {
  // change to HIGH if your switch logic is opposite
  return digitalRead(LIMIT_PIN) == LOW;
}

void homeHorizontalAxis() {

  Serial.println("Starting homing sequence");

  enableStepMotor();

  // move toward switch
  digitalWrite(DIR_PIN, DIR_TOWARD_HOME);

  delay(50);

  long safetyCounter = 0;
  const long MAX_HOME_STEPS = 10000;

  while (!homeSwitchPressed() && safetyCounter < MAX_HOME_STEPS) {

    singleStep();

    safetyCounter++;

    if (safetyCounter % 100 == 0) {
      Serial.print("Homing step: ");
      Serial.println(safetyCounter);
    }
  }

  disableStepMotor();

  if (safetyCounter >= MAX_HOME_STEPS) {
    Serial.println("ERROR: Limit switch never reached");
    return;
  }

  Serial.println("Limit switch reached");

  delay(500);

  Serial.println("Backing off switch");

  // move away from switch 50 steps
  // moveSteps(100, DIR_AWAY_HOME);
  moveSteps(1* STEPS_PER_REV, DIR_AWAY_HOME);

  currentHPosition = 0;

  Serial.println("HOME POSITION SET "+ String(currentHPosition));
}


void setup() {

  Serial.begin(9600);


  // ********************  setup launch servo]
  launchServo.attach(launchPin);

  // ********************  setup button and led indicator]
  pinMode(pauseButtonPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);


  // ********************* step motor horizontal setup
  Serial.begin(115200);

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ENABLE_PIN, OUTPUT);

  pinMode(LIMIT_PIN, INPUT_PULLUP);

  disableStepMotor();

  delay(1000);


  // ************************ servo vertical setup
  myServo.attach(servoPin);
  // myServo.write(MINVPOSITION);

  // pinMode(pauseButtonPin, INPUT);
  // pinMode(ledPin, OUTPUT);
  // pinMode(LED_BUILTIN, OUTPUT);


  // *********** large motors

  pinMode(UPPER_RPWM_PIN, OUTPUT);
  pinMode(UPPER_LPWM_PIN, OUTPUT);

  pinMode(LOWER_RPWM_PIN, OUTPUT);
  pinMode(LOWER_LPWM_PIN, OUTPUT);

  delay(1000);
  
  Serial.println("ready stop motors in setup");
  stopMotors();
  Serial.println("stop motors done in setup");

  Serial.println("self test");
  selfTest();

  timer.every(nShotFrequency, next_shot); // Call function every nShotFrequency

  Serial.println("start app");

}


int selfTest()
{

  // larger motor startup
  rampup();


  // // horizontal self test
  // homeHorizontalAxis();
  
  // Serial.println("horizontal CENTER");
  // moveSteps(4* STEPS_PER_REV, DIR_AWAY_HOME);
  // Serial.println("horizontal CENTER POSITION "+ String(currentHPosition));
  // delay(2000);


  // // vertical self test
  // myServo.write(MINVPOSITION);
  // Serial.println("Set vertical to minimum position ");
  // delay(2000);


  // // launch motors self test
  // launchServo.write(LAUNCHSTARTPOS);
  // Serial.println("Set launch to start position (loaded) ");

  
  return 1;

}




// ==========================
// MOTOR CONTROL
// ==========================
void setMotorSpeeds(char whichmotor, int Speed) {

  if( whichmotor == 'U') 
  {
    analogWrite(UPPER_RPWM_PIN, Speed);
    analogWrite(UPPER_LPWM_PIN, 0);
  }
  else
  {
    analogWrite(LOWER_RPWM_PIN, 0);
    analogWrite(LOWER_LPWM_PIN, Speed);
  }
}

void stopMotors() {

  analogWrite(UPPER_RPWM_PIN, 0);
  analogWrite(UPPER_LPWM_PIN, 0);

  analogWrite(LOWER_RPWM_PIN, 0);
  analogWrite(LOWER_LPWM_PIN, 0);
}


// ==========================
// RAMP UP
// ==========================
void rampup() {

  Serial.println();
  Serial.println("Starting UPPER and LOWER motors ramp UP");

  int maxSpeed = upperTargetSpeed;

  // upper first
  
  for (int speed = 0; speed <= maxSpeed; speed += rampStep) {

    int upperSpeed = min(speed, upperTargetSpeed);
    
    setMotorSpeeds('U', upperSpeed);

    Serial.print("Ramp UP | UPPER PWM = ");
    Serial.print(upperSpeed);

    Serial.print(" | Approx % = ");
    Serial.print(map(speed, 0, 255, 0, 100));
    Serial.println("%");

    delay(rampDelay);
  }


  // lower motor
  maxSpeed =  lowerTargetSpeed;

  for (int speed = 0; speed <= maxSpeed; speed += rampStep) {

    int lowerSpeed = min(speed, lowerTargetSpeed);

    setMotorSpeeds('L', lowerSpeed);

    Serial.print(" ramp down | LOWER PWM = ");
    Serial.print(lowerSpeed);

    Serial.print(" | Approx % = ");
    Serial.print(map(speed, 0, 255, 0, 100));
    Serial.println("%");

    delay(rampDelay);
  }


  Serial.println("Ramp UP complete");
  delay(5000);
}


// // ==========================
// // RAMP DOWN
// // ==========================
// void rampdown() {

//   Serial.println();
//   Serial.println("Starting UPPER and LOWER motors ramp DOWN");

//   int maxSpeed = max(upperTargetSpeed, lowerTargetSpeed);

//   for (int speed = maxSpeed; speed > 0; speed -= rampStep) {

//     int upperSpeed = min(speed, upperTargetSpeed);
//     int lowerSpeed = min(speed, lowerTargetSpeed);

//     setMotorSpeeds('U', upperSpeed);
//     setMotorSpeeds('L', lowerSpeed);

//     Serial.print("Ramp DOWN | UPPER PWM = ");
//     Serial.print(upperSpeed);

//     Serial.print(" | LOWER PWM = ");
//     Serial.print(lowerSpeed);

//     Serial.print(" | Approx % = ");
//     Serial.print(map(speed, 0, 255, 0, 100));
//     Serial.println("%");

//     delay(rampDelay);
//   }

//   stopMotors();

//   Serial.println("Ramp DOWN complete");
// }




int checkForPause()
{

  pauseButtonState = digitalRead(pauseButtonPin);

  // check if the pushbutton is pressed. If it is, the pauseButtonState is HIGH:
  if (pauseButtonState == HIGH) {
    // turn LED on:
    digitalWrite(ledPin, HIGH);
     Serial.println("Button Pressed");
     return 1;

  } else {
    // turn LED off:
    digitalWrite(ledPin, LOW);
    return 0;
  }

}



bool next_shot(void *) {

  // run_horizontal();
  // run_vertical();

  LoadBall();

  delay(500);

  LaunchBall();

  return true;
}


bool run_horizontal() {

  nextHPosition = random(MIN_HPOSITION,MAX_HPOSITION);

  if (nextHPosition > currentHPosition) {
    Serial.print("Move LEFT "+String(nextHPosition - currentHPosition));
    moveSteps(nextHPosition - currentHPosition, DIR_AWAY_HOME);
    
  }
  else
  {
    Serial.print("Move RIGHT "+String(currentHPosition-nextHPosition));
    moveSteps(currentHPosition-nextHPosition, DIR_TOWARD_HOME);

  }

    Serial.println(" To "+String(currentHPosition));

   delay(5000);

  return true;
}



bool run_vertical() {
  
  

  nVPosition = random(40)+20;  // Move to random position (limited) 

  if (nVPosition==nLastVPosition)
  {
  }
  else if (nVPosition > nLastVPosition) { 
      Serial.println(String(nLastVPosition)+" UP to " +String(nVPosition));

      // Move slowly from 0 to 180 degrees
      for (int pos= nLastVPosition; pos <= min( nVPosition, MAXVPOSITION); pos += nServoIncrement) {
        myServo.write(pos);
        delay(servoDelayTime);
      }
      
    }
  else
  {
      Serial.println(String(nLastVPosition)+" DOWN to " +String(nVPosition));

      // Move slowly from 180 to 0 degrees
      for (int pos= nLastVPosition; pos >= max(nVPosition,MINVPOSITION); pos -= nServoIncrement) {
        myServo.write(pos);
        delay(servoDelayTime);
      }
    
  }

  // delay(5000);
  nLastVPosition = nVPosition;

  return true;

}



void LaunchBall()
{

      // Serial.println(" launch to " +String(LAUNCHENDPOS));
      // Serial.println(String(pos));
      
      // Move slowly from 180 to 0 degrees
      for (int pos = LAUNCHSTARTPOS; pos <= LAUNCHENDPOS; pos += nServoIncrement) {
        launchServo.write(pos);
        delay(servoDelayTime);
      }
    
}

void LoadBall()
{
 
      // Serial.println(String(" reset to " +String(LAUNCHSTARTPOS)));
    
      for (int pos = LAUNCHENDPOS; pos >= LAUNCHSTARTPOS; pos -= nServoIncrement) {
        launchServo.write(pos);
        delay(servoDelayTime);
      }
    
}




void loop() {

  timer.tick(); // Keep updating the timer instance

  delay(1000);

  checkForPause();

  // Serial.println("Move right 1 rev");

  // moveSteps(STEPS_PER_REV, DIR_AWAY_HOME);

  // delay(2000);

  // Serial.println("Move left 1 rev");

  // moveSteps(STEPS_PER_REV, DIR_TOWARD_HOME);

  // delay(2000);

  // nextHPosition = random(MIN_HPOSITION,MAX_HPOSITION);

  // if (nextHPosition > currentHPosition) {
  //   Serial.print("Move LEFT "+String(nextHPosition - currentHPosition));
  //   moveSteps(nextHPosition - currentHPosition, DIR_AWAY_HOME);
    
  // }
  // else
  // {
  //   Serial.print("Move RIGHT "+String(currentHPosition-nextHPosition));
  //   moveSteps(currentHPosition-nextHPosition, DIR_TOWARD_HOME);

  // }

  //   Serial.println(" To "+String(currentHPosition));

  //  delay(5000);

  // Serial.println("Move right ");

  // moveSteps(10* STEPS_PER_REV, DIR_AWAY_HOME);

  // delay(2000);

}