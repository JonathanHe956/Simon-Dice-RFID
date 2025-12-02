#include <SPI.h>
#include <MFRC522.h>

// --- CONFIGURACIÓN RFID ---
#define RST_PIN   9
#define SS_PIN    10
MFRC522 mfrc522(SS_PIN, RST_PIN);

// --- CONFIGURACIÓN SIMON DICE ---
#define BUZZER    7
#define ENTRADA_A  A0
#define ENTRADA_B  A1
#define ENTRADA_C  A2
#define ENTRADA_D  A3
#define SALIDA_A   2
#define SALIDA_B   3
#define SALIDA_C   4
#define SALIDA_D   5

// --- LÓGICA DEL JUEGO ---
int nivelActual = 1;
int velocidad = 500;
const int NIVEL_MAX = 100;
int secuencia[NIVEL_MAX];
String uidSesion = ""; 

// --- MÁQUINA DE ESTADOS ---
enum GameState {
  STATE_WAITING_CARD,
  STATE_WAITING_AUTH_RESPONSE,
  STATE_GAME_STARTING,
  STATE_GAME_PLAYING,
  STATE_WAITING_SCORE_RESPONSE
};
GameState currentState = STATE_WAITING_CARD;

// --- TIMEOUT PARA RESPUESTAS ---
unsigned long timeSentRequest;
const unsigned long TIMEOUT_MS = 5000; // 5 segundos de espera para una respuesta

void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();
  
  pinMode(ENTRADA_A, INPUT_PULLUP);
  pinMode(ENTRADA_B, INPUT_PULLUP);
  pinMode(ENTRADA_C, INPUT_PULLUP);
  pinMode(ENTRADA_D, INPUT_PULLUP);
  pinMode(SALIDA_A, OUTPUT);
  pinMode(SALIDA_B, OUTPUT);
  pinMode(SALIDA_C, OUTPUT);
  pinMode(SALIDA_D, OUTPUT);

  allLedsOff();
  
  randomSeed(analogRead(A5));
  Serial.println("SISTEMA LISTO. ACERCA TARJETA PARA AUTORIZACION.");
}

void loop() {
  // --- MÁQUINA DE ESTADOS PRINCIPAL ---
  switch (currentState) {
    case STATE_WAITING_CARD:
      handleWaitingForCard();
      break;
    case STATE_WAITING_AUTH_RESPONSE:
      handleAuthResponse();
      break;
    case STATE_GAME_STARTING:
      startGame();
      break;
    case STATE_GAME_PLAYING:
      jugarSimon();
      break;
    case STATE_WAITING_SCORE_RESPONSE:
      handleScoreResponse();
      break;
  }
}

// --- MANEJO DE ESTADOS ---

void handleWaitingForCard() {
  if ( ! mfrc522.PICC_IsNewCardPresent() || ! mfrc522.PICC_ReadCardSerial()) {
    return; // No hay tarjeta, no hacemos nada
  }

  // 1. Leer UID de la tarjeta en formato Hexadecimal (CORREGIDO)
  uidSesion = "";

  // Bucle para recorrer los bytes del UID
  for (byte i = 0; i < mfrc522.uid.size; i++) {
      // CORRECCIÓN: Agregar cero a la izquierda si el byte es menor a 0x10
      if (mfrc522.uid.uidByte[i] < 0x10) {
          uidSesion += "0";
      }
      uidSesion += String(mfrc522.uid.uidByte[i], HEX);
  }

  // Procesamiento y cierre de conexión (fuera del bucle)
  uidSesion.toUpperCase();
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();

  // 2. Enviar solicitud de autorización a Python
  Serial.print("###AUTH_REQ:");
  Serial.print(uidSesion);
  Serial.println("###");
  
  Serial.println(">> Tarjeta leida: " + uidSesion + ". Esperando autorizacion...");
  
  // 3. Cambiar de estado y registrar el tiempo
  currentState = STATE_WAITING_AUTH_RESPONSE;
  timeSentRequest = millis();
}

void handleAuthResponse() {
  // Comprobar si hay respuesta del Serial
  if (Serial.available() > 0) {
    String response = Serial.readStringUntil('\n');
    response.trim();

    if (response.indexOf("###AUTH_RESP:AUTHORIZED###") != -1) {
      Serial.println("<< AUTORIZADO. Iniciando juego...");
      showSuccess();
      currentState = STATE_GAME_STARTING;
    } else {
      Serial.println("<< NO AUTORIZADO. Tarjeta rechazada.");
      showError();
      currentState = STATE_WAITING_CARD; // Volver a esperar
    }
  }

  // Comprobar si ha pasado demasiado tiempo (timeout)
  if (millis() - timeSentRequest > TIMEOUT_MS) {
    Serial.println("!! TIMEOUT: No se recibio respuesta del servidor.");
    showError();
    currentState = STATE_WAITING_CARD;
  }
}

void handleScoreResponse() {
  if (Serial.available() > 0) {
    String response = Serial.readStringUntil('\n');
    response.trim();

    if (response.indexOf("###SCORE_SAVED:OK###") != -1) {
      Serial.println("<< Puntaje guardado correctamente.");
      showSuccess();
    } else {
      Serial.println("<< Error al guardar puntaje.");
      showError();
    }
    currentState = STATE_WAITING_CARD; // Volver al inicio
  }

  if (millis() - timeSentRequest > TIMEOUT_MS) {
    Serial.println("!! TIMEOUT: No se recibio confirmacion de guardado.");
    showError();
    currentState = STATE_WAITING_CARD;
  }
}

// --- LÓGICA DEL JUEGO SIMON ---

void startGame() {
  nivelActual = 1;
  velocidad = 500;
  generaSecuencia(); 
  delay(1000);
  currentState = STATE_GAME_PLAYING;
}

void jugarSimon() {
  muestraSecuencia();
  if (leeSecuencia()) {
    // Secuencia correcta, pasar al siguiente nivel
    secuenciaCorrecta();
  } else {
    // Secuencia incorrecta, juego terminado
    secuenciaError();
  }
  delay(1000); 
}

void muestraSecuencia() {
  allLedsOff();
  delay(500);
  for (int i = 0; i < nivelActual; i++) {
    int currentLed = secuencia[i];
    digitalWrite(currentLed, HIGH);
    tone(BUZZER, 200 + (currentLed * 50), velocidad / 2); // Tono varía con el LED
    delay(velocidad);
    digitalWrite(currentLed, LOW);
    noTone(BUZZER);
    delay(200);
  }
}

bool leeSecuencia() {
  for (int i = 0; i < nivelActual; i++) {
    int botonPresionado = 0;
    unsigned long startWait = millis();
    
    // Espera a que el usuario presione un botón (con timeout)
    while(botonPresionado == 0 && (millis() - startWait < 3000)) {
      if (digitalRead(ENTRADA_D) == LOW) { botonPresionado = SALIDA_D; }
      else if (digitalRead(ENTRADA_C) == LOW) { botonPresionado = SALIDA_C; }
      else if (digitalRead(ENTRADA_B) == LOW) { botonPresionado = SALIDA_B; }
      else if (digitalRead(ENTRADA_A) == LOW) { botonPresionado = SALIDA_A; }
    }

    if (botonPresionado == 0) return false; // Timeout, el usuario no presionó nada

    procesarBoton(botonPresionado);
    
    if (botonPresionado != secuencia[i]) {
      return false; // Error en la secuencia
    }
  }
  return true; // Secuencia completada correctamente
}

void procesarBoton(int pinLed) {
    digitalWrite(pinLed, HIGH);
    tone(BUZZER, 200 + (pinLed * 50), 300); 
    delay(300); 
    digitalWrite(pinLed, LOW);
    noTone(BUZZER);
    // Esperamos a que suelte el botón para evitar dobles lecturas
    while(digitalRead(ENTRADA_A) == LOW || digitalRead(ENTRADA_B) == LOW || 
          digitalRead(ENTRADA_C) == LOW || digitalRead(ENTRADA_D) == LOW) {
      delay(10);
    }
    delay(50); 
}

void generaSecuencia() {
  randomSeed(millis()); 
  for (int i = 0; i < NIVEL_MAX; i++) {
    int randomNum = random(2, 6); // Genera un número entre 2 y 5
    secuencia[i] = randomNum;
  }
}

void secuenciaError() {
  int puntajeFinal = nivelActual - 1;
  
  Serial.print("###DATA:");
  Serial.print(uidSesion);
  Serial.print(",");
  Serial.print(puntajeFinal);
  Serial.println("###");
  
  Serial.println(">> Juego terminado. Puntaje: " + String(puntajeFinal) + ". Enviando a servidor...");
  
  showError();
  
  currentState = STATE_WAITING_SCORE_RESPONSE;
  timeSentRequest = millis();
}

void secuenciaCorrecta() {
  if (nivelActual < NIVEL_MAX) nivelActual++;
  velocidad -= 20;
  if (velocidad < 150) velocidad = 150;
  
  // Pequeña animación de éxito para el nivel
  digitalWrite(SALIDA_A, HIGH); delay(50); digitalWrite(SALIDA_A, LOW);
  digitalWrite(SALIDA_B, HIGH); delay(50); digitalWrite(SALIDA_B, LOW);
  digitalWrite(SALIDA_C, HIGH); delay(50); digitalWrite(SALIDA_C, LOW);
  digitalWrite(SALIDA_D, HIGH); delay(50); digitalWrite(SALIDA_D, LOW);
}

// --- FUNCIONES DE UTILIDAD Y FEEDBACK ---

void allLedsOff() {
  digitalWrite(SALIDA_A, LOW);
  digitalWrite(SALIDA_B, LOW);
  digitalWrite(SALIDA_C, LOW);
  digitalWrite(SALIDA_D, LOW);
}

void showSuccess() {
  // Verde: A y C
  digitalWrite(SALIDA_A, HIGH);
  digitalWrite(SALIDA_C, HIGH);
  tone(BUZZER, 1200, 150);
  delay(150);
  tone(BUZZER, 1600, 200);
  delay(200);
  allLedsOff();
  noTone(BUZZER);
  delay(500);
}

void showError() {
  // Rojo: B y D
  digitalWrite(SALIDA_B, HIGH);
  digitalWrite(SALIDA_D, HIGH);
  tone(BUZZER, 300, 500);
  delay(500);
  allLedsOff();
  noTone(BUZZER);
  delay(500);
}
