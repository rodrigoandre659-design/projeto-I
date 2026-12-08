const int pinoBuzzer = 8;

void setup() {
  pinMode(pinoBuzzer, OUTPUT);
}

void loop() {
  digitalWrite(pinoBuzzer, HIGH); // Liga o som
  delay(500);                     // Espera 0,5 segundos
  digitalWrite(pinoBuzzer, LOW);  // Desliga o som
  delay(500);
}