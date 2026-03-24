/*
  ESP32 Flappy Bird Game
  Con WiFi WPA2 Enterprise (eduroam, redes corporativas, etc.)
*/

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "esp_wpa2.h"  // ← Librería para WPA2 Enterprise

// ── Pines ──────────────────────────────────────────────────────────────────────
#define TFT_CS   15
#define TFT_RST   4
#define TFT_DC    2
#define BTN_PIN   5

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// ── WiFi WPA2 Enterprise ───────────────────────────────────────────────────────
const char* ssid      = "gencat_ENS_EDU";              
const char* username  = "W43007257";   
const char* password  = "zhz0ot1par";      
const char* serverUrl = "http://192.168.3.29/guardar_score.php"; 

// ── Configuración del juego ────────────────────────────────────────────────────
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 160
#define BIRD_X         25
#define BIRD_SIZE       8
#define PIPE_WIDTH     20
#define PIPE_GAP       45
#define GRAVITY         1
#define JUMP_FORCE     -6
#define PIPE_SPEED      2

// ── Variables del juego ────────────────────────────────────────────────────────
int  birdY         = SCREEN_HEIGHT / 2;
int  birdVelocity  = 0;
int  pipeX         = SCREEN_WIDTH;
int  pipeGapY      = 60;
int  score         = 0;
bool gameOver      = false;
bool buttonPressed = false;
bool gameStarted   = false;
bool scoreSent     = false;

// ══════════════════════════════════════════════════════════════════════════════
// CONEXIÓN WiFi WPA2 Enterprise
// ══════════════════════════════════════════════════════════════════════════════

void connectWiFi() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(5, 10);
  tft.println("WiFi Enterprise");
  tft.setCursor(5, 25);
  tft.println(ssid);
  tft.setCursor(5, 40);
  tft.println("Conectando...");

  Serial.println("\n╔════════════════════════════════════╗");
  Serial.println("║  CONEXIÓN WPA2 ENTERPRISE          ║");
  Serial.println("╚════════════════════════════════════╝");
  Serial.print("SSID: ");
  Serial.println(ssid);
  Serial.print("Usuario: ");
  Serial.println(username);
  
  // Desconectar cualquier conexión previa
  WiFi.disconnect(true);
  delay(1000);
  
  // Configurar modo Station
  WiFi.mode(WIFI_STA);
  
  // ═══ CONFIGURACIÓN WPA2 ENTERPRISE ═══
  esp_wifi_sta_wpa2_ent_set_identity((uint8_t *)username, strlen(username));
  esp_wifi_sta_wpa2_ent_set_username((uint8_t *)username, strlen(username));
  esp_wifi_sta_wpa2_ent_set_password((uint8_t *)password, strlen(password));
  esp_wifi_sta_wpa2_ent_enable();
  
  // Iniciar conexión
  WiFi.begin(ssid);
  
  Serial.println("Conectando");
  
  int attempts = 0;
  int maxAttempts = 60; // 30 segundos
  
  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(500);
    Serial.print(".");
    
    // Actualizar pantalla cada 5 intentos
    if (attempts % 5 == 0) {
      tft.print(".");
    }
    
    attempts++;
    
    // Mostrar estado cada 10 intentos
    if (attempts % 10 == 0) {
      Serial.print(" (");
      Serial.print(WiFi.status());
      Serial.print(") ");
    }
  }
  
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("✓ CONECTADO!");
    Serial.print("IP ESP32: ");
    Serial.println(WiFi.localIP());
    Serial.print("Gateway: ");
    Serial.println(WiFi.gatewayIP());
    Serial.print("DNS: ");
    Serial.println(WiFi.dnsIP());
    Serial.print("RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextColor(ST77XX_GREEN);
    tft.setTextSize(1);
    tft.setCursor(5, 20);
    tft.println("WiFi OK!");
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(5, 40);
    tft.println("IP:");
    tft.setCursor(5, 55);
    tft.println(WiFi.localIP().toString());
    tft.setCursor(5, 75);
    tft.println("Gateway:");
    tft.setCursor(5, 90);
    tft.println(WiFi.gatewayIP().toString());
    
  } else {
    Serial.println("✗ ERROR DE CONEXIÓN");
    Serial.print("Estado final: ");
    Serial.println(WiFi.status());
    Serial.println("\nCódigos de error:");
    Serial.println("0 = IDLE");
    Serial.println("1 = SSID no disponible");
    Serial.println("4 = Fallo de autenticación");
    Serial.println("6 = Desconectado");
    
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextColor(ST77XX_RED);
    tft.setTextSize(1);
    tft.setCursor(5, 40);
    tft.println("Error WiFi");
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(5, 60);
    tft.print("Codigo: ");
    tft.println(WiFi.status());
    tft.setCursor(5, 80);
    tft.println("Verifica usuario");
    tft.setCursor(5, 95);
    tft.println("y contrasena");
  }
  
  delay(3000);
}

// ══════════════════════════════════════════════════════════════════════════════
// ENVIAR SCORE
// ══════════════════════════════════════════════════════════════════════════════

void sendScoreToServer(int finalScore) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi desconectado");
    return;
  }

  HTTPClient http;
  String url = String(serverUrl) + "?score=" + String(finalScore);

  Serial.println("\n╔════════════════════════════════════╗");
  Serial.println("║       ENVIANDO SCORE               ║");
  Serial.println("╚════════════════════════════════════╝");
  Serial.print("Score: ");
  Serial.println(finalScore);
  Serial.print("URL: ");
  Serial.println(url);

  http.begin(url);
  http.setTimeout(10000);
  int httpCode = http.GET();

  Serial.print("HTTP Code: ");
  Serial.println(httpCode);

  if (httpCode > 0) {
    String payload = http.getString();
    Serial.println("Respuesta:");
    Serial.println(payload);
    
    if (payload.indexOf("\"success\":true") > 0) {
      Serial.println("✓ Score guardado!");
    }
  } else {
    Serial.println("✗ Error HTTP");
  }

  http.end();
}

// ══════════════════════════════════════════════════════════════════════════════
// SETUP
// ══════════════════════════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);

  connectWiFi();
  showStart();
}

// ══════════════════════════════════════════════════════════════════════════════
// LOOP
// ══════════════════════════════════════════════════════════════════════════════

void loop() {
  bool btnDown = (digitalRead(BTN_PIN) == LOW);

  if (!gameStarted) {
    if (btnDown) {
      gameStarted   = true;
      buttonPressed = true;
      resetGame();
      tft.fillScreen(ST77XX_CYAN);
    }
    return;
  }

  if (!gameOver) {
    if (btnDown && !buttonPressed) {
      birdVelocity  = JUMP_FORCE;
      buttonPressed = true;
    }
    if (!btnDown) buttonPressed = false;

    birdVelocity += GRAVITY;
    birdY        += birdVelocity;

    if (birdY < 0) { birdY = 0; birdVelocity = 0; }

    if (birdY > SCREEN_HEIGHT - BIRD_SIZE) {
      birdY    = SCREEN_HEIGHT - BIRD_SIZE;
      gameOver = true;
    }

    pipeX -= PIPE_SPEED;

    if (pipeX < -PIPE_WIDTH) {
      pipeX    = SCREEN_WIDTH;
      pipeGapY = random(20, SCREEN_HEIGHT - PIPE_GAP - 20);
      score++;
    }

    if (pipeX < BIRD_X + BIRD_SIZE && pipeX + PIPE_WIDTH > BIRD_X) {
      if (birdY < pipeGapY || birdY + BIRD_SIZE > pipeGapY + PIPE_GAP) {
        gameOver = true;
      }
    }

    if (gameOver && !scoreSent) {
      scoreSent = true;
      sendScoreToServer(score);
    }

    drawGame();
    delay(40);

  } else {
    showGameOver();

    if (btnDown && !buttonPressed) {
      buttonPressed = true;
      delay(300);
      resetGame();
      tft.fillScreen(ST77XX_CYAN);
      gameOver = false;
    }
    if (!btnDown) buttonPressed = false;
  }
}

// ══════════════════════════════════════════════════════════════════════════════
// FUNCIONES DE PANTALLA
// ══════════════════════════════════════════════════════════════════════════════

void showStart() {
  tft.fillScreen(ST77XX_CYAN);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 50);
  tft.println("FLAPPY");
  tft.setCursor(15, 72);
  tft.println("BIRD!");

  tft.setTextSize(1);
  if (WiFi.status() == WL_CONNECTED) {
    tft.setTextColor(ST77XX_GREEN);
    tft.setCursor(5, 100);
    tft.println("WiFi: OK");
  } else {
    tft.setTextColor(ST77XX_RED);
    tft.setCursor(5, 100);
    tft.println("WiFi: Error");
  }

  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(8, 130);
  tft.println("Pulsa para jugar");
}

void drawGame() {
  tft.fillScreen(ST77XX_CYAN);

  tft.fillRect(pipeX, 0, PIPE_WIDTH, pipeGapY, ST77XX_GREEN);
  tft.drawRect(pipeX, 0, PIPE_WIDTH, pipeGapY, ST77XX_BLACK);
  tft.fillRect(pipeX - 2, pipeGapY - 8, PIPE_WIDTH + 4, 8, 0x0400);

  int pipeBot = pipeGapY + PIPE_GAP;
  tft.fillRect(pipeX, pipeBot, PIPE_WIDTH, SCREEN_HEIGHT - pipeBot, ST77XX_GREEN);
  tft.drawRect(pipeX, pipeBot, PIPE_WIDTH, SCREEN_HEIGHT - pipeBot, ST77XX_BLACK);
  tft.fillRect(pipeX - 2, pipeBot, PIPE_WIDTH + 4, 8, 0x0400);

  tft.fillCircle(BIRD_X + BIRD_SIZE/2, birdY + BIRD_SIZE/2, BIRD_SIZE/2, ST77XX_YELLOW);
  tft.fillCircle(BIRD_X + BIRD_SIZE/2 + 2, birdY + BIRD_SIZE/2 - 2, 1, ST77XX_BLACK);
  tft.fillTriangle(
    BIRD_X + BIRD_SIZE,     birdY + BIRD_SIZE/2,
    BIRD_X + BIRD_SIZE + 4, birdY + BIRD_SIZE/2 - 2,
    BIRD_X + BIRD_SIZE + 4, birdY + BIRD_SIZE/2 + 2,
    ST77XX_ORANGE
  );

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(5, 4);
  tft.print("Score: ");
  tft.print(score);

  if (WiFi.status() == WL_CONNECTED) {
    tft.fillCircle(123, 5, 3, ST77XX_GREEN);
  } else {
    tft.fillCircle(123, 5, 3, ST77XX_RED);
  }
}

void showGameOver() {
  tft.fillScreen(ST77XX_RED);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(20, 30);
  tft.println("GAME");
  tft.setCursor(20, 54);
  tft.println("OVER");

  tft.setTextSize(1);
  tft.setCursor(25, 90);
  tft.print("Puntos: ");
  tft.println(score);

  tft.setCursor(10, 110);
  if (WiFi.status() == WL_CONNECTED) {
    tft.setTextColor(ST77XX_GREEN);
    tft.println("Score enviado!");
  } else {
    tft.setTextColor(ST77XX_YELLOW);
    tft.println("Sin WiFi");
  }

  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(10, 140);
  tft.println("Pulsa para repetir");
}

void resetGame() {
  birdY         = SCREEN_HEIGHT / 2;
  birdVelocity  = 0;
  pipeX         = SCREEN_WIDTH;
  pipeGapY      = random(20, SCREEN_HEIGHT - PIPE_GAP - 20);
  score         = 0;
  gameOver      = false;
  buttonPressed = false;
  scoreSent     = false;
}
