int spd_pin = 3;
int dir_pin = 4;
bool motor_dir = true;
int motor_spd = 64;
long motor_move_start = -1;
long motor_move_dur = 0;
int speeds[6] = { 80, 64, 40, 0, 0, 0 };

void motorSetup() {
  Serial.begin(9600);

  pinMode(spd_pin, OUTPUT);
  pinMode(dir_pin, OUTPUT);
  newMove();
}

void motorLoop() {
  if (millis() - motor_move_start > motor_move_dur) {
    newMove();
  }
}

void newMove() {
  // randomly generate a direction
  motor_dir = random(2);
  
  // speed: quantized
  int spd = random(6);
  motor_spd = speeds[spd];

  // duration: longer for slower speeds
  spd++;
  int dur = (1000) + random(2000 * (spd == 0 ? 5 : spd));
  motor_move_dur = dur;

  motor_move_start = millis();
  //Serial.println((String) "Moving:\t" + motor_spd + "\t" + motor_dir + "\t" + motor_move_dur);
  digitalWrite(dir_pin, motor_dir);
  analogWrite(spd_pin, motor_spd);
}
