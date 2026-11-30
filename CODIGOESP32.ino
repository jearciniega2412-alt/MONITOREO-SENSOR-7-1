#include <HardwareSerial.h>
#include <WiFi.h>
#include <PubSubClient.h>

//Configuración de Red
const char* ssid = "INFINITUM6EB1_EXT2.4G";          
const char* password = "VqnYGck9ht"; 
const char* mqtt_server = "192.168.1.220";

WiFiClient espClient;
PubSubClient client(espClient);

//Pines RS485
#define DE 23
#define RE 22
HardwareSerial mod(2); 
//Comandos Modbus
const byte Humedad[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x01, 0x84, 0x0A};
const byte Temp[]    = {0x01, 0x03, 0x00, 0x01, 0x00, 0x01, 0xD5, 0xCA};
const byte EC[]      = {0x01, 0x03, 0x00, 0x02, 0x00, 0x01, 0x25, 0xCA};
const byte PH[]      = {0x01, 0x03, 0x00, 0x03, 0x00, 0x01, 0x74, 0x0A};
const byte Nitro[]   = {0x01, 0x03, 0x00, 0x04, 0x00, 0x01, 0xC5, 0xCB};
const byte Fos[]     = {0x01, 0x03, 0x00, 0x05, 0x00, 0x01, 0x94, 0x0B};
const byte Pota[]    = {0x01, 0x03, 0x00, 0x06, 0x00, 0x01, 0x64, 0x0B};

byte values[11];
const uint32_t TIMEOUT = 500UL;

// --- Funciones de Conexión ---
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando a ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado. IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Intentando conexión MQTT...");
    if (client.connect("ESP32_Sensor7_1")) {
      Serial.println("Conectado al Broker!");
    } else {
      Serial.print("Fallo, rc=");
      Serial.print(client.state());
      Serial.println(" reintentando en 5s");
      delay(5000);
    }
  }
}

// Función de Lectura Modbus
float obtenerLectura(const byte* comando, bool dividir) {
  uint8_t byteCount = 0;
  memset(values, 0, sizeof(values));

  digitalWrite(DE, HIGH);
  digitalWrite(RE, HIGH);
  delay(10);
  mod.write(comando, 8);
  mod.flush();
  digitalWrite(DE, LOW);
  digitalWrite(RE, LOW);

  uint32_t startTime = millis();
  while (millis() - startTime <= TIMEOUT) {
    if (mod.available() && byteCount < sizeof(values)) {
      values[byteCount++] = mod.read();
    }
  }

  if (byteCount >= 5) {
    int16_t valorCrudo = (values[3] << 8) | values[4];
    if (dividir) return valorCrudo / 10.0;
    else return (float)valorCrudo;
  }
  return -1.0; 
}

void setup() {
  Serial.begin(115200);
  mod.begin(4800, SERIAL_8N1, 16, 17);
  pinMode(RE, OUTPUT);
  pinMode(DE, OUTPUT);
  
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  
  Serial.println("Iniciando Nodo Sensor 7 en 1");
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Realizar lecturas
  float h = obtenerLectura(Humedad, true);
  float t = obtenerLectura(Temp, true);
  float e = obtenerLectura(EC, false);
  float p = obtenerLectura(PH, true);
  float n = obtenerLectura(Nitro, false);
  float f = obtenerLectura(Fos, false);
  float k = obtenerLectura(Pota, false);

  // Imprimir en monitor serie local
  Serial.printf("Temp: %.1f, Hum: %.1f, EC: %.0f, pH: %.1f, N: %.0f, P: %.0f, K: %.0f\n", t, h, e, p, n, f, k);

  // Construir el mensaje JSON 
  char payload[200];
  snprintf(payload, sizeof(payload), 
           "{\"hum\":%.1f, \"temp\":%.1f, \"ec\":%.0f, \"ph\":%.1f, \"n\":%.0f, \"p\":%.0f, \"k\":%.0f}", 
           h, t, e, p, n, f, k);

  // Enviar por MQTT
  client.publish("sensor/7_1/datos", payload);

  delay(900000); 
}
