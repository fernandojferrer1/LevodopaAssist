// ============================================================================
// Leds.ino - Indicación visual de estado (LED RGB de 3 pines)
// ============================================================================
// Agrupa los 4 estados de color que usa el dispositivo para indicar en qué
// proceso está. Reemplaza los digitalWrite() sueltos y repetidos por nombres
// que dicen qué significa cada color, sin cambiar ninguna escritura de pin.

void ledsSetup() {
  pinMode(ledRojo, OUTPUT);
  pinMode(ledVerde, OUTPUT);
  pinMode(ledAzul, OUTPUT);
}

void ledApagado() { // Blanco: dispositivo inactivo / esperando el botón
  digitalWrite(ledRojo, HIGH);
  digitalWrite(ledVerde, HIGH);
  digitalWrite(ledAzul, HIGH);
}

void ledEstabilizando() { // Rojo: esperando que se cargue el capacitor de acoplamiento AC
  digitalWrite(ledRojo, HIGH);
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledAzul, LOW);
}

void ledCalibrando() { // Verde: el paciente hace UNA contracción de referencia para fijar el umbral
                        // (durante el verde NO hay que quedarse quieto: ver calibrarUmbral)
  digitalWrite(ledRojo, LOW);
  digitalWrite(ledVerde, HIGH);
  digitalWrite(ledAzul, LOW);
}

void ledGrabando() { // Azul: midiendo / grabando contracciones
  digitalWrite(ledRojo, LOW);
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledAzul, HIGH);
}

void ledErrorElectrodo() { // Rojo parpadeante: la señal está saturada, revisar electrodos
  for (int i = 0; i < 10; i++) {
    ledEstabilizando(); // rojo
    delay(150);
    digitalWrite(ledRojo, LOW);
    delay(150);
  }
  ledApagado();
}
