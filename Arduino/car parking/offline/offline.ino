// include the library code:
#include <LiquidCrystal.h>
int x=0;
#include <Servo.h>
int c=0, y=0, z=0;
Servo myservo;  // create servo object to control a servo
// twelve servo objects can be created on most boards

int pos = 0;    // variable to store the servo position

// initialize the library with the numbers of the interface pins
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

void setup() {
  // set up the LCD's number of columns and rows:
  lcd.begin(16, 2);
  // Print a message to the LCD.
  lcd.setCursor(0, 0);
  lcd.print("PARKING");
   lcd.setCursor(0, 1);
  lcd.print("PROJECT");
  delay(3000);
  lcd.clear();


   pinMode(A1, INPUT); //ir
   pinMode(A2, INPUT); //ir
   pinMode(A3, INPUT); //ir
      pinMode(2, INPUT); //ir
    pinMode(A4, INPUT); // in ir
   pinMode(A5, INPUT); // out ir
 myservo.attach(3);
  myservo.write(0);
}

void loop() {
  // set the cursor to column 0, line 1
  // (note: line 1 is the second row, since counting begins with 0):
  lcd.setCursor(0, 0);
  lcd.print("P1:");
  if(digitalRead(A1)==0)
  {
  lcd.print("N");
  }
  else
  {
  lcd.print("Y");
  }
  lcd.setCursor(6, 0);
  lcd.print("P2:");
  if(digitalRead(A2)==0)
  {
  lcd.print("N");
  }
  else
  {
  lcd.print("Y");
  }
  lcd.setCursor(12, 0);
  lcd.print("P3:");
  if(digitalRead(A3)==0)
  {
  lcd.print("N");
  }
  else
  {
  lcd.print("Y");
  }
  lcd.setCursor(0, 1);
  lcd.print("P4:");
  if(digitalRead(A0)==0)
  {
  lcd.print("N");
  }
  else
  {
  lcd.print("Y");
  }


 if(digitalRead(A1)==0 && digitalRead(A2)==0 && digitalRead(A3)==0 && digitalRead(A0)==0)
 {
  x=1;
 }
 else
 {
  x=0;
 }
  if(digitalRead(A4)==0 && x==0 && c<4 && y==0)
  {
    y=1;
    c++;
  myservo.write(90);
  delay(2000);
    myservo.write(0);

  }
  if(digitalRead(A4)==1 && y==1)
  {
    y=0;
  }
   if(digitalRead(A5)==0 && c>0 && z==0)
  {
z=1;
c--;
  myservo.write(90);
  delay(2000);
    myservo.write(0);
  }
  if(digitalRead(A5)==1 && z==1)
  {
    z=0;
  }
   lcd.setCursor(9, 1);
  lcd.print("C:");
  lcd.print(c);
  // print the number of seconds since reset:

}
