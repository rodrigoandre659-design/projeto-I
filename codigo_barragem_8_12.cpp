const int pinoR = 2;
const int pinoB = 3;
const int pinoG = 4;
const int pinoLDR = 5;

#include <ESP32Servo.h>

const int red = 2;      
const int yellow = 3;
const int green = 4;
const int pinoServo = 14;

const int trig = 23;
const int echo = 22;
const int buzzer = 21;

const int motor1 = 20; 

//falta adicionar os pinos do rgb e do ldr
const int rgbRed = ;
const int rgbBlue = ;
const int rgbGreen = ;
const int pinoLDR = ;

Servo servo;

int fase = 0;
unsigned long tempoFase = 0;

const int limiarEscuro = 3000;
unsigned long ultimaLeituraLDR = 0;

void luzBranca(bool ligar) {
  if (ligar) {
    digitalWrite(rgbRed, HIGH);
    digitalWrite(rgbBlue, HIGH);
    digitalWrite(rgbGreen, HIGH);
  } 
  else {
    digitalWrite(rgbRed, LOW);
    digitalWrite(rgbBlue, LOW);
    digitalWrite(rgbGreen, LOW);
  }
}

float distancia() {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  float duracao = pulseIn(echo, HIGH);
  if (duracao == 0) return -1;
  return duracao / 58.0;
}

void setEstadoDefault() {
  digitalWrite(red, LOW);
  digitalWrite(yellow, LOW);
  digitalWrite(green, HIGH);
}

// Variáveis para a rampa do motor
int velocidadeAtual = 0;
int velocidadeAlvo = 255;
unsigned long ultimoPassoMotor = 0;

// Função que atualiza a rampa de aceleração/travagem sem bloquear
void atualizarMotor() {
  unsigned long agora = millis();
  if (agora - ultimoPassoMotor >= 10) { // Ajusta a velocidade a cada 10 ms
    ultimoPassoMotor = agora;

    if (velocidadeAtual < velocidadeAlvo) {
      velocidadeAtual += 5; // Sobe 5 por passo (~0,5s até ao máximo)
      if (velocidadeAtual > velocidadeAlvo) velocidadeAtual = velocidadeAlvo;
      ledcWrite(motor1, velocidadeAtual);
    } 
    else if (velocidadeAtual > velocidadeAlvo) {
      velocidadeAtual -= 5; // Desce 5 por passo (~0,5s até parar)
      if (velocidadeAtual < velocidadeAlvo) velocidadeAtual = velocidadeAlvo;
      ledcWrite(motor1, velocidadeAtual);
    }
  }
}

void semaforo(float leituraUltra) {
  unsigned long agora = millis();

  if (fase == 0) {
    velocidadeAlvo = 255; // Define que o motor deve acelerar até 255

    // semaforo amarelo
    if (leituraUltra > 0 && leituraUltra < 5.0) {
      tone(buzzer, 2000);
      digitalWrite(green, LOW);
      digitalWrite(yellow, HIGH);
      velocidadeAlvo = 0; // Define que o motor deve travar até 0
      fase = 1;
      tempoFase = agora;
    }
  } 
  // semaforo vermelho
  else if (fase == 1) {
    if (agora - tempoFase >= 1000) {
      digitalWrite(yellow, LOW);
      digitalWrite(red, HIGH);
      servo.write(90);
      fase = 2;
      tempoFase = agora;
    }
  } 
  // voltamos para o semaforo verde
  else if (fase == 2) {
    if (leituraUltra > 0 && leituraUltra < 20.0) {
      tempoFase = agora;
    }
    if (agora - tempoFase >= 3000) {
      noTone(buzzer);
      servo.write(0);
      setEstadoDefault();
      velocidadeAlvo = 255; // Volta a acelerar suavemente
      fase = 0;
    }
  }
}

void setup() {
  pinMode(red, OUTPUT);
  pinMode(yellow, OUTPUT);
  pinMode(green, OUTPUT);
  pinMode(trig, OUTPUT);
  pinMode(echo, INPUT);
  pinMode(buzzer, OUTPUT);

  // Configura o PWM do motor diretamente no periférico LEDC (5000 Hz, 8 bits)
  ledcAttach(motor1, 5000, 8);

  servo.setPeriodHertz(50);
  servo.attach(pinoServo, 500, 2400);

  //iluminacao
  Serial.begin(115200);

  pinMode(rgbRed, OUTPUT);
  pinMode(rgbBlue, OUTPUT);
  pinMode(rgbGreen, OUTPUT);

  luzBranca(false);

  setEstadoDefault();
}

void loop() {
  static unsigned long ultimaMedicao = 0;
  unsigned long agora = millis();

  if (agora - ultimaLeituraLDR >= 100) {
    ultimaLeituraLDR = agora;

    int valorLuz = analogRead(pinoLDR);
    Serial.print("Leitura LDR: ");
    Serial.println(valorLuz);

    // Baixa luminosidade = valor ALTO no LDR -> acende o RGB
    if (valorLuz > limiarEscuro) {
    luzBranca(true);
    } 
    else {
      luzBranca(false);
    }
  }

  // atualiza a velocidade do motor em rampa e sem bloquear
  atualizarMotor();

  if (millis() - ultimaMedicao >= 60) {
    ultimaMedicao = millis();
    semaforo(distancia());
  }
}