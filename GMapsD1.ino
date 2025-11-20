const char* Version = "GMaps Nav V.Dynamic";

#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiClient.h>

// Includi la selezione del display
#include "GxEPD2_display_selection_new_style.h"

// Configurazione WiFi
#include "DatiPersonali.h"

ESP8266WebServer server(8080);

String fullNotification = "";
String currentSymbol = "→";
unsigned long lastUpdate = 0;
bool newDataAvailable = false;
int requestCount = 0;
bool wifiConnected = false;

void handleNotification() {
  requestCount++;
  
  if (server.hasArg("plain")) {
    String notification = server.arg("plain");
    
    Serial.print("📍 Ricevuto #");
    Serial.print(requestCount);
    Serial.print(": ");
    Serial.println(notification);
    
    // Salva TUTTA la notifica così com'è
    fullNotification = notification;
    currentSymbol = getSymbolForInstruction(notification);
    newDataAvailable = true;
    
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "No data");
  }
}

String getSymbolForInstruction(String instruction) {
  String lower = instruction;
  lower.toLowerCase();
  
  if (lower.indexOf("left") >= 0 || lower.indexOf("sinistra") >= 0) {
    return "←";
  }
  else if (lower.indexOf("right") >= 0 || lower.indexOf("destra") >= 0) {
    return "→";
  }
  else if (lower.indexOf("straight") >= 0 || lower.indexOf("dritto") >= 0 || lower.indexOf("continue") >= 0) {
    return "↑";
  }
  else if (lower.indexOf("arrived") >= 0 || lower.indexOf("arrivato") >= 0 || lower.indexOf("destination") >= 0) {
    return "✓";
  }
  else if (lower.indexOf("exit") >= 0 || lower.indexOf("uscita") >= 0) {
    return "↗";
  }
  else {
    return "•";
  }
}

// Funzione MIGLIORATA per dividere il testo
void splitTextIntoLines(String text, String lines[], int &lineCount) {
  lineCount = 0;
  const int MAX_LINE_LENGTH = 24; // Ridotto per maggiore spazio tra righe
  
  text.trim();
  
  while (text.length() > 0 && lineCount < 4) { // Max 4 righe per più spazio
    if (text.length() <= MAX_LINE_LENGTH) {
      lines[lineCount++] = text;
      break;
    }
    
    // Cerca l'ultimo spazio entro la lunghezza massima
    int breakPoint = -1;
    for (int i = MAX_LINE_LENGTH; i >= 0; i--) {
      if (i < text.length() && text.charAt(i) == ' ') {
        breakPoint = i;
        break;
      }
    }
    
    // Se non trova spazi, cerca il primo spazio dopo
    if (breakPoint == -1) {
      for (int i = MAX_LINE_LENGTH; i < text.length(); i++) {
        if (text.charAt(i) == ' ') {
          breakPoint = i;
          break;
        }
      }
    }
    
    // Se ancora non trova, forza l'interruzione
    if (breakPoint == -1) {
      breakPoint = MAX_LINE_LENGTH;
    }
    
    String line = text.substring(0, breakPoint);
    line.trim();
    lines[lineCount++] = line;
    
    // Prendi il resto del testo
    if (breakPoint < text.length()) {
      text = text.substring(breakPoint + 1);
      text.trim();
    } else {
      break;
    }
  }
}

void displayNoWifiScreen() {
  display.fillScreen(GxEPD_WHITE);
  display.firstPage();
  do {
    // Messaggio "Ciao" grande
    display.setFont(&FreeSansBold18pt7b);
    display.setCursor(display.width()/2 - 30, 50);
    display.print("Ciao");
    
    // Messaggio di errore WiFi
    display.setFont(&FreeSans9pt7b);
    display.setCursor(10, 90);
    display.print("WiFi non connesso");
    
    // Istruzioni
    display.setFont(&FreeMono9pt7b);
    display.setCursor(10, 115);
    display.print("Controlla:");
    display.setCursor(10, 130);
    display.print("- Rete WiFi");
    display.setCursor(10, 145);
    display.print("- Password");
    display.setCursor(10, 160);
    display.print("- Hotspot attivo");
    
    // Footer
    display.setCursor(10, display.height() - 5);
    display.print("Riavvia per riprovare");
    
  } while (display.nextPage());
  
  display.powerOff();
}

void setup() {
  delay(1000);
  Serial.begin(115200);
  
  // Connessione WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connessione WiFi");
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(1000);
    Serial.print(".");
    attempts++;
  }
  
  Serial.println();
  
  // Inizializzazione display
  display.init();
  display.setRotation(0);
  display.setTextColor(GxEPD_BLACK);
  display.setFullWindow();
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("✅ Connesso!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    // Setup server web
    server.on("/notification", HTTP_POST, handleNotification);
    server.begin();
    
    // Display info connessione con IP corrente
    displayNetworkInfo();
    
    Serial.println("🚗 Navigatore pronto - IP Dinamico");
  } else {
    wifiConnected = false;
    Serial.println("❌ WiFi non connesso!");
    
    // Mostra schermata "Ciao" per errore WiFi
    displayNoWifiScreen();
    
    Serial.println("📱 Display: Schermata 'Ciao' - WiFi non disponibile");
  }
}

void loop() {
  if (wifiConnected) {
    server.handleClient();
    
    // Aggiorna il display se ci sono nuove indicazioni
    if (newDataAvailable && fullNotification != "") {
      updateFullDisplay();
      newDataAvailable = false;
      lastUpdate = millis();
    }
  }
  
  delay(100);
}

void displayNetworkInfo() {
  display.fillScreen(GxEPD_WHITE);
  display.firstPage();
  do {
    // Titolo
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(0, 15);
    display.print("TASKER CONFIG");
    
    // Linea
    display.drawLine(0, 25, display.width(), 25, GxEPD_BLACK);
    
    // URL diviso in modo sicuro
    display.setFont(&FreeMono9pt7b);
    display.setCursor(0, 45);
    display.print("URL:");
    display.setCursor(0, 60);
    display.print("http://");
    display.print(WiFi.localIP());
    display.setCursor(0, 95);
    display.print(":8080/notification");
    
  } while (display.nextPage());
  
  display.powerOff();
  
  delay(15000);
  displayWelcomeScreen();
}

void displayWelcomeScreen() {
  display.fillScreen(GxEPD_WHITE);
  display.firstPage();
  do {
    // Titolo principale - allineato a sinistra
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(10, 25);  // 10 pixel dal bordo sinistro
    display.print("NAVIGATORE MAPS");
    
    // Linea separatrice
    display.drawLine(10, 35, display.width()-10, 35, GxEPD_BLACK);
    
    // Simbolo centrale
    display.setFont(&FreeSansBold18pt7b);
    display.setCursor(display.width()/2 - 10, 70);
    display.print("→");
    
    // IP corrente - allineato a sinistra
    display.setFont(&FreeMono9pt7b);
    display.setCursor(10, 100);  // 10 pixel dal bordo sinistro
    display.print("IP: ");
    display.print(WiFi.localIP());
    
    // Stato - allineato a sinistra
    display.setFont(&FreeSans9pt7b);
    display.setCursor(10, 120);  // 10 pixel dal bordo sinistro
    display.print("Pronto per navigazione");
    
    // Istruzione - allineato a sinistra
    display.setFont(&FreeMono9pt7b);
    display.setCursor(10, 140);  // 10 pixel dal bordo sinistro
    display.print("Avvia Google Maps");
    display.setCursor(10, 155);  // 10 pixel dal bordo sinistro
    display.print("sullo smartphone");
    
    // Footer con versione - allineato a sinistra
    display.setCursor(10, display.height() - 5);  // 10 pixel dal bordo sinistro
    display.print(Version);
    
  } while (display.nextPage());
  
  display.powerOff();
}

void updateFullDisplay() {
  Serial.print("🔄 Visualizzo TUTTO: '");
  Serial.print(fullNotification);
  Serial.print("' Simbolo: '");
  Serial.print(currentSymbol);
  Serial.println("'");
  
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    
    // Header con numero richiesta
    display.setFont(&FreeMono9pt7b);
    display.setCursor(10, 15);
    display.print("Richiesta #");
    display.print(requestCount);
    
    // Simbolo grande al centro in alto
    display.setFont(&FreeSansBold18pt7b);
    display.setCursor(display.width()/2 - 10, 45);
    display.print(currentSymbol);
    
    // Linea separatrice
    display.drawLine(10, 55, display.width()-10, 55, GxEPD_BLACK);
    
    // Testo COMPLETO della notifica
    display.setFont(&FreeSans9pt7b);
    
    // Dividi il testo in righe
    String lines[4];
    int lineCount = 0;
    splitTextIntoLines(fullNotification, lines, lineCount);
    
    // DEBUG: Stampa le righe nel seriale
    Serial.print("📝 Righe generate: ");
    Serial.println(lineCount);
    for (int i = 0; i < lineCount; i++) {
      Serial.print("  Riga ");
      Serial.print(i);
      Serial.print(": '");
      Serial.print(lines[i]);
      Serial.println("'");
    }
    
    // Calcola posizione Y iniziale in base al numero di righe
    int startY;
    if (lineCount == 1) {
      startY = 80;
    } else if (lineCount == 2) {
      startY = 75;
    } else if (lineCount == 3) {
      startY = 70;
    } else {
      startY = 65;
    }
    
    // Mostra tutte le righe con MAGGIORE SPAZIATURA
    for (int i = 0; i < lineCount; i++) {
      int yPos = startY + (i * 28); // AUMENTATO da 22 a 28 pixel tra le righe
      display.setCursor(10, yPos);
      display.print(lines[i]);
    }
    
    // Footer con IP corrente
    display.setFont(&FreeMono9pt7b);
    display.setCursor(10, display.height() - 5);
    display.print("IP:");
    display.print(WiFi.localIP());
    display.print(":#");
    display.print(requestCount);
    
  } while (display.nextPage());
  
  display.hibernate();
  
  Serial.println("✅ Display aggiornato");
}