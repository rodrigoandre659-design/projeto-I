//este foi o codigo que ficou desde a noitada de 11/12

#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>

// ===================== CONFIGURAÇÃO WI-FI (TANQUE / BARRAGEM) =====================
const char* ssid = "PL1G1";
const char* password = "12345678";
const char* urlStatus = "http://192.168.4.1/status";

const unsigned long WIFI_POLL_MS = 600;
const unsigned long WIFI_RECONNECT_MS = 4000;
const unsigned long HTTP_TIMEOUT_MS = 300;

// ===================== PINOS (ESP32-C6) =====================
const int red       = 2;   // LED Vermelho semáforo
const int yellow    = 3;   // LED Amarelo semáforo
const int green     = 4;   // LED Verde semáforo
const int motor1    = 5;   // PWM do motor DC (base do TIP120 via resistência + GND comum)
const int pinoServo = 6;   // Servo da cancela
const int buzzer    = 21;  // Buzzer (alerta de nível de água baixo)

// ===================== PARÂMETROS DO MOTOR E SERVO =====================
const int PWM_FREQ_HZ        = 5000;
const int PWM_RES_BITS       = 8;
const int VELOCIDADE_MAXIMA  = 40;
const int PASSO_RAMPA_MOTOR  = 5;
const unsigned long INTERVALO_RAMPA_MS = 10;

const int ANGULO_CANCELA_ABERTA  = 0;
const int ANGULO_CANCELA_FECHADA = 90;

const unsigned long INTERVALO_BIP_MS = 250;

Servo servo;

// ===================== ESTADO DO SISTEMA =====================
// 0 = Verde (marcha) | 1 = Amarelo (1s, cancela fecha) | 2 = Vermelho (parado)
int fase = 0;
unsigned long tempoFase = 0;

unsigned long ultimoPedidoWifi = 0;
unsigned long ultimaTentativaWifi = 0;
bool ordemPararTanque = false;
bool nivelAguaBaixo  = false;

bool estadoBuzzer = false;
unsigned long ultimoBipMs = 0;

int velocidadeAtual = 0;
int velocidadeAlvo  = VELOCIDADE_MAXIMA;
unsigned long ultimoPassoMotor = 0;
unsigned long ultimoDebugMs = 0;

// ===================== FUNÇÕES DE ATUADORES =====================
void moverCancela(int angulo) {
  servo.write(constrain(angulo, 0, 180));
}

void setEstadoVerde() {
  digitalWrite(red, LOW);
  digitalWrite(yellow, LOW);
  digitalWrite(green, HIGH);
  moverCancela(ANGULO_CANCELA_ABERTA);
}

void setEstadoAmarelo() {
  digitalWrite(green, LOW);
  digitalWrite(yellow, HIGH);
  digitalWrite(red, LOW);
  moverCancela(ANGULO_CANCELA_FECHADA);
}

void setEstadoVermelho() {
  digitalWrite(yellow, LOW);
  digitalWrite(red, HIGH);
}

void atualizarBuzzerNivelBaixo(unsigned long agora) {
  if (!nivelAguaBaixo) {
    estadoBuzzer = false;
    digitalWrite(buzzer, LOW);
    return;
  }

  if (agora - ultimoBipMs >= INTERVALO_BIP_MS) {
    ultimoBipMs = agora;
    estadoBuzzer = !estadoBuzzer;
    digitalWrite(buzzer, estadoBuzzer ? HIGH : LOW);
  }
}

void atualizarMotor(unsigned long agora) {
  if (agora - ultimoPassoMotor < INTERVALO_RAMPA_MS) return;
  ultimoPassoMotor = agora;

  if (velocidadeAtual < velocidadeAlvo) {
    velocidadeAtual += PASSO_RAMPA_MOTOR;
    if (velocidadeAtual > velocidadeAlvo) velocidadeAtual = velocidadeAlvo;
    ledcWrite(motor1, velocidadeAtual);
  } else if (velocidadeAtual > velocidadeAlvo) {
    velocidadeAtual -= PASSO_RAMPA_MOTOR;
    if (velocidadeAtual < velocidadeAlvo) velocidadeAtual = velocidadeAlvo;
    ledcWrite(motor1, velocidadeAtual);
  }
}

void atualizarWifi(unsigned long agora) {
  if (WiFi.status() != WL_CONNECTED) {
    ordemPararTanque = false;
    nivelAguaBaixo = false;
    if (agora - ultimaTentativaWifi >= WIFI_RECONNECT_MS) {
      ultimaTentativaWifi = agora;
      WiFi.reconnect();
    }
    return;
  }

  if (agora - ultimoPedidoWifi < WIFI_POLL_MS) return;
  ultimoPedidoWifi = agora;

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (http.begin(urlStatus)) {
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
      String resposta = http.getString();
      resposta.trim();

      if (resposta == "STOP" || resposta == "LOW") {
        ordemPararTanque = true;
        nivelAguaBaixo = true;
      } else if (resposta == "RUN" || resposta == "OK") {
        ordemPararTanque = false;
        nivelAguaBaixo = false;
      }
    }
    http.end();
  }
}

void atualizarSemaforo(unsigned long agora) {
  switch (fase) {
    case 0:
      velocidadeAlvo = VELOCIDADE_MAXIMA;
      if (ordemPararTanque) {
        setEstadoAmarelo();
        velocidadeAlvo = 0;
        fase = 1;
        tempoFase = agora;
      }
      break;

    case 1:
      velocidadeAlvo = 0;
      if (agora - tempoFase >= 1000UL) {
        setEstadoVermelho();
        fase = 2;
        tempoFase = agora;
      }
      break;

    case 2:
      velocidadeAlvo = 0;
      if (ordemPararTanque) {
        tempoFase = agora;
      }
      if (agora - tempoFase >= 3000UL) {
        setEstadoVerde();
        velocidadeAlvo = VELOCIDADE_MAXIMA;
        fase = 0;
      }
      break;
  }
}

// ===================== SETUP & LOOP =====================
void setup() {
  Serial.begin(115200);

  pinMode(red, OUTPUT);
  pinMode(yellow, OUTPUT);
  pinMode(green, OUTPUT);
  pinMode(buzzer, OUTPUT);

  digitalWrite(buzzer, LOW);

  ledcAttach(motor1, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcWrite(motor1, 0);

  servo.setPeriodHertz(50);
  servo.attach(pinoServo, 500, 2400);

  setEstadoVerde();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  Serial.println("Comboio pronto.");
}

void loop() {
  unsigned long agora = millis();

  atualizarWifi(agora);
  atualizarBuzzerNivelBaixo(agora);
  atualizarMotor(agora);
  atualizarSemaforo(agora);

  if (agora - ultimoDebugMs >= 400UL) {
    ultimoDebugMs = agora;
    Serial.printf("WiFi:%d | LOW:%d | STOP:%d | Fase:%d | Alvo:%d | Atual:%d\n",
                  WiFi.status() == WL_CONNECTED, nivelAguaBaixo, ordemPararTanque,
                  fase, velocidadeAlvo, velocidadeAtual);
  }
}