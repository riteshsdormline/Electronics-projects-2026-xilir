const int trigPin1 = 2;
const int echoPin1 = 3;
const int trigPin2 = 4;
const int echoPin2 = 5;
const int trigPin3 = 6;
const int echoPin3 = 7;
const int trigPin4 = 8;
const int echoPin4 = 9;
const int trigPin5 = 10;
const int echoPin5 = 11;

void setup() {
  // put your setup code here, to run once:


  Serial.begin(9600);
pinMode(A0, OUTPUT);
digitalWrite(A0, LOW);
pinMode(A1, OUTPUT);
digitalWrite(A1, LOW);
pinMode(A2, OUTPUT);
digitalWrite(A2, LOW);
pinMode(A3, OUTPUT);
digitalWrite(A3, LOW);
pinMode(A4, OUTPUT);
digitalWrite(A4, LOW);
}

void loop() {
  // put your main code here, to run repeatedly:
// establish variables for duration of the ping,
  // and the distance result in inches and centimeters:
  long duration1, inches1, cm1;

  // The sensor is triggered by a HIGH pulse of 10 or more microseconds.
  // Give a short LOW pulse beforehand to ensure a clean HIGH pulse:
  pinMode(trigPin1, OUTPUT);
  digitalWrite(trigPin1, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin1, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin1, LOW);

  // Read the signal from the sensor: a HIGH pulse whose
  // duration is the time (in microseconds) from the sending
  // of the ping to the reception of its echo off of an object.
  pinMode(echoPin1, INPUT);
  duration1 = pulseIn(echoPin1, HIGH);

  // convert the time into a distance
  inches1 = microsecondsToInches(duration1);
  cm1 = microsecondsToCentimeters(duration1);



  Serial.print("cm1 =");
  Serial.print(cm1);
  Serial.println(" in");
   Serial.print("  cm1 =");
  Serial.print(cm1);
  Serial.println(" cm");


  if(cm1<=50 || cm1>3000)
  {

    Serial.println("one trigger");
    digitalWrite(A0, HIGH);
    delay(1000);
    digitalWrite(A0, LOW);

  }
  long duration2, inches2, cm2;

  // The sensor is triggered by a HIGH pulse of 10 or more microseconds.
  // Give a short LOW pulse beforehand to ensure a clean HIGH pulse:
  pinMode(trigPin2, OUTPUT);
  digitalWrite(trigPin2, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin2, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin2, LOW);

  // Read the signal from the sensor: a HIGH pulse whose
  // duration is the time (in microseconds) from the sending
  // of the ping to the reception of its echo off of an object.
  pinMode(echoPin2, INPUT);
  duration2 = pulseIn(echoPin2, HIGH);

  // convert the time into a distance
  inches2 = microsecondsToInches(duration2);
  cm2 = microsecondsToCentimeters(duration2);



  Serial.print("cm2 =");
  Serial.print(cm2);
  Serial.println(" in");
   Serial.print("  cm2 =");
  Serial.print(cm2);
  Serial.println(" cm");


  if(cm2>=100)
  {

    Serial.println("two trigger");
    digitalWrite(A1, HIGH);
    delay(1000);
    digitalWrite(A1, LOW);
  }
long duration3, inches3, cm3;

  // The sensor is triggered by a HIGH pulse of 10 or more microseconds.
  // Give a short LOW pulse beforehand to ensure a clean HIGH pulse:
  pinMode(trigPin3, OUTPUT);
  digitalWrite(trigPin3, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin3, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin3, LOW);

  // Read the signal from the sensor: a HIGH pulse whose
  // duration is the time (in microseconds) from the sending
  // of the ping to the reception of its echo off of an object.
  pinMode(echoPin3, INPUT);
  duration3 = pulseIn(echoPin3, HIGH);

  // convert the time into a distance
  inches3 = microsecondsToInches(duration3);
  cm3 = microsecondsToCentimeters(duration3);



  Serial.print("cm3 =");
  Serial.print(cm3);
  Serial.println(" in");
   Serial.print("  cm3 =");
  Serial.print(cm3);
  Serial.println(" cm");


  if(cm3<=50 || cm3>3000)
  {

    Serial.println("three trigger");
   digitalWrite(A2, HIGH);
    delay(1000);
    digitalWrite(A2, LOW);
  }
  long duration4, inches4, cm4;

  // The sensor is triggered by a HIGH pulse of 10 or more microseconds.
  // Give a short LOW pulse beforehand to ensure a clean HIGH pulse:
  pinMode(trigPin4, OUTPUT);
  digitalWrite(trigPin4, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin4, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin4, LOW);

  // Read the signal from the sensor: a HIGH pulse whose
  // duration is the time (in microseconds) from the sending
  // of the ping to the reception of its echo off of an object.
  pinMode(echoPin4, INPUT);
  duration4 = pulseIn(echoPin4, HIGH);

  // convert the time into a distance
  inches4 = microsecondsToInches(duration4);
  cm4 = microsecondsToCentimeters(duration4);



  Serial.print("cm4 =");
  Serial.print(cm4);
  Serial.println(" in");
   Serial.print("  cm4 =");
  Serial.print(cm4);
  Serial.println(" cm");


  if(cm4<=50 || cm4>3000)
  {

    Serial.println("four trigger");
   digitalWrite(A3, HIGH);
    delay(1000);
    digitalWrite(A3, LOW);
  }
   long duration5, inches5, cm5;

  // The sensor is triggered by a HIGH pulse of 10 or more microseconds.
  // Give a short LOW pulse beforehand to ensure a clean HIGH pulse:
  pinMode(trigPin5, OUTPUT);
  digitalWrite(trigPin5, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin5, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin5, LOW);

  // Read the signal from the sensor: a HIGH pulse whose
  // duration is the time (in microseconds) from the sending
  // of the ping to the reception of its echo off of an object.
  pinMode(echoPin5, INPUT);
  duration5 = pulseIn(echoPin5, HIGH);

  // convert the time into a distance
  inches5 = microsecondsToInches(duration5);
  cm5 = microsecondsToCentimeters(duration5);



  Serial.print("cm5 =");
  Serial.print(cm5);
  Serial.println(" in");
   Serial.print("  cm5 =");
  Serial.print(cm5);
  Serial.println(" cm");


  if(cm5<=50 || cm5>3000)
  {

    Serial.println("five trigger");
   digitalWrite(A4, HIGH);
    delay(1000);
    digitalWrite(A4, LOW);
  }
  delay(1000);
}


long microsecondsToInches(long microseconds)
{
  // According to Parallax's datasheet for the PING))), there are
  // 73.746 microseconds per inch (i.e. sound travels at 1130 feet per
  // second).  This gives the distance travelled by the ping, outbound
  // and return, so we divide by 2 to get the distance of the obstacle.

  return microseconds / 74 / 2;
}

long microsecondsToCentimeters(long microseconds)
{
  // The speed of sound is 340 m/s or 29 microseconds per centimeter.
  // The ping travels out and back, so to find the distance of the
  // object we take half of the distance travelled.
  return microseconds / 29 / 2;
}
