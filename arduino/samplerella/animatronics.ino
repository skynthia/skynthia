int spd_pin = 3;
int dir_pin = 4;
bool motor_dir = true;
int motor_spd = 255;
int motor_spd_destination = 200;
long motor_move_start = -1;
long speed_decrease_timer = -1;
long motor_move_dur = 0;
bool full_speed = true;
// 50% chance that we don't move at all
int speeds[3] = { 255, 140, 200 };

void motorSetup() {
  Serial.begin(9600);

  pinMode(spd_pin, OUTPUT);
  pinMode(dir_pin, OUTPUT);
  newMove();
}

void motorLoop() {
  if (full_speed && millis() - motor_move_start >= 250) {
    full_speed = false;
    motor_move_start = millis();
  }
  else if (millis() - speed_decrease_timer > 20 && motor_spd > motor_spd_destination) {
    speed_decrease_timer = millis();
    motor_spd--;
    analogWrite(spd_pin, motor_spd);
  }
  else if (millis() - motor_move_start > motor_move_dur) {
    newMove();
  }
}

void newMove() {
  if (motor_spd_destination == 0) {
    // 
    motor_dir = !motor_dir;
    
    // speed: quantized
    int spd = random(3);
    motor_spd_destination = speeds[spd];
    // always start at 255, then decrease to target speed
    motor_spd = 255;
    full_speed = true;

    int dur = 250 + random(1000);
    motor_move_dur = dur;

    motor_move_start = millis();
    speed_decrease_timer = millis();
    //Serial.println((String) "Moving:\t" + motor_spd_destination + "\t" + motor_dir + "\t" + motor_move_dur);
    digitalWrite(dir_pin, motor_dir);
    analogWrite(spd_pin, motor_spd);
  }
  else {
    motor_spd = 0;
    motor_spd_destination = 0;
    motor_move_dur = 2000 + random(8000);
    //Serial.println((String) "Stopping for " + motor_move_dur + " ms");
    analogWrite(spd_pin, motor_spd);
  }
}
