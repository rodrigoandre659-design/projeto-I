#include <ESP32Servo.h>

const int red = 2;
const int yellow = 3;
const int green = 4;
const int pinoServo = 14;

const int trig=23;
const int echo=22;
const int buzzer=21;

const int motor1=5;
const int motor2=0;

Servo servo;

int fase = 0;
unsigned long tempoFase = 0;

float distancia(){
  digitalWrite(trig,LOW);
  delayMicroseconds(2);
  digitalWrite(trig,HIGH);
  delayMicroseconds(10);
  digitalWrite(trig,LOW);
  float duracao=pulseIn(echo, HIGH);
  if(duracao==0) return -1;
  return duracao/58;  
}

void setEstadoDefault() {
  digitalWrite(red, LOW);
  digitalWrite(yellow, LOW);
  digitalWrite(green, HIGH);
}

void semaforo(float leituraUltra) {
  unsigned long agora = millis();

  if (fase == 0) {
    analogWrite(motor1,255);
    if (leituraUltra > 0 && leituraUltra < 5.0) {
      digitalWrite(green, LOW);
      digitalWrite(yellow, HIGH);
      for(int i=255;i>=0;i--){
        analogWrite(motor1,i);
      }
      fase = 1;
      tempoFase = agora;
    }
  } 
  else if (fase == 1) {
    if (agora - tempoFase >= 1000) {
      digitalWrite(yellow, LOW);
      digitalWrite(red, HIGH);
      servo.write(90);
      fase = 2;
      tempoFase = agora;
    }
  } else if (fase == 2) {
    //este if serve para verificar se o objeto ainda lá está
    if (leituraUltra > 0 && leituraUltra < 20.0) {
      tempoFase = agora;
    }
    if (agora - tempoFase >= 3000) {
      servo.write(-90);
      servo.detach();
      setEstadoDefault();
      fase = 0;
      for(int i=0;i<255;i++){
        analogWrite(motor1,i);
      }
    }
  }
}

void setup() {
  pinMode(red, OUTPUT);
  pinMode(yellow, OUTPUT);
  pinMode(green, OUTPUT);
  pinMode(trig,OUTPUT);
  pinMode(echo, INPUT);
  pinMode(buzzer,OUTPUT);
  pinMode(motor1,OUTPUT);

  servo.setPeriodHertz(50);
  servo.attach(pinoServo, 500, 2400);

  setEstadoDefault();
}

void loop() {
  static unsigned long ultimaMedicao = 0;

  if (millis() - ultimaMedicao >= 60) {
    ultimaMedicao = millis();
    semaforo(distancia());
  }
}