const int pinoLDR  = 5;
const int pinoAzul = 22;
const int pinoVerd = 20;
const int pinoVerm = 19;

int limiarEscuro = 1600;
int limiarClaro  = 1400;
bool poucaLuzValorMaior = true;
bool anodoComum = false;

bool estadoEscuro = false;

void escreverCanal(int pino, int brilho) {
  int valorPWM = constrain(brilho, 0, 255);
  if (anodoComum) {
    valorPWM = 255 - valorPWM;
  }
  analogWrite(pino, valorPWM);
}

void acenderBrancoMaximo() {
  escreverCanal(pinoVerm, 255);
  escreverCanal(pinoVerd, 255);
  escreverCanal(pinoAzul, 255);
}

void desligarRGB() {
  escreverCanal(pinoVerm, 0);
  escreverCanal(pinoVerd, 0);
  escreverCanal(pinoAzul, 0);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(pinoLDR, INPUT);
  pinMode(pinoVerm, OUTPUT);
  pinMode(pinoVerd, OUTPUT);
  pinMode(pinoAzul, OUTPUT);

  desligarRGB();
}

void loop() {
  int leituraLDR = analogRead(pinoLDR);

  if (poucaLuzValorMaior) {
    if (leituraLDR >= limiarEscuro) {
      estadoEscuro = true;
    } else if (leituraLDR <= limiarClaro) {
      estadoEscuro = false;
    }
  } else {
    if (leituraLDR <= limiarEscuro) {
      estadoEscuro = true;
    } else if (leituraLDR >= limiarClaro) {
      estadoEscuro = false;
    }
  }

  if (estadoEscuro) {
    acenderBrancoMaximo();
  } else {
    desligarRGB();
  }

  Serial.print("LDR: ");
  Serial.print(leituraLDR);
  Serial.print(" | Pouca luz: ");
  Serial.println(estadoEscuro ? "SIM (Branco MAX)" : "NAO (OFF)");

  delay(200);
}