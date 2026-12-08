const int pinoR = 2;
const int pinoB = 3;
const int pinoG = 4;
const int pinoLDR = 5;

const int limiarEscuro = 3000;

unsigned long ultimaLeituraLDR = 0;

void luzBranca(bool ligar) {
  int estado = ligar ? HIGH : LOW;
  digitalWrite(pinoR, estado);
  digitalWrite(pinoB, estado);
  digitalWrite(pinoG, estado);
}

void setup() {
  Serial.begin(115200);

  pinMode(pinoR, OUTPUT);
  pinMode(pinoB, OUTPUT);
  pinMode(pinoG, OUTPUT);

  luzBranca(false);
}

void loop() {
  unsigned long agora = millis();

  if (agora - ultimaLeituraLDR >= 100) {
    ultimaLeituraLDR = agora;

    int valorLuz = analogRead(pinoLDR);
    Serial.print("Leitura LDR: ");
    Serial.println(valorLuz);

    // Baixa luminosidade = valor ALTO no LDR -> acende o RGB
    if (valorLuz > limiarEscuro) {
      digitalWrite(pinoR, HIGH);
    digitalWrite(pinoB, HIGH);
    digitalWrite(pinoG, HIGH);
    } else {
      luzBranca(false);
    }
  }
}