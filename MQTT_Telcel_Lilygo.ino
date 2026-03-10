/**
 * PROYECTO: Telemetría IoT vía Red Celular (LTE-M / NB-IoT)
 * INSTITUCIÓN: Universidad Autónoma del Estado de Hidalgo (UAEH)
 * PROFESOR: MGTI. Saul Isai Soto Ortiz
 * * OBJETIVO DIDÁCTICO: 
 * Comprender cómo un sistema embebido interactúa con la infraestructura de telefonía 
 * móvil para enviar datos a la nube (Broker MQTT) usando el protocolo TCP/IP sobre 
 * una red de datos celular.
 */

// 1. SELECCIÓN DEL "DRIVER" (Hardware Abstraction Layer)
// Aquí definimos qué chip de radio estamos usando. TinyGSM lo usa para saber 
// qué comandos AT (Attention) enviar.
#define TINY_GSM_MODEM_SIM7000 
// #define TINY_GSM_MODEM_SIM7070

#include <TinyGsmClient.h>
#include <PubSubClient.h>

/**
 * EXPLICACIÓN TECNOLÓGICA:
 * El SIM7000G usa principalmente tecnologías LPWA (Low Power Wide Area):
 * - LTE-M (Cat-M1): Diseñada para IoT con movilidad y mayor ancho de banda.
 * - NB-IoT (Cat-NB1): Para sensores estáticos con consumo de energía ultra bajo.
 * - GPRS (2G): Es el "respaldo". Si no hay 4G/LTE, el módem baja a 2G (GPRS).
 * GPRS significa 'General Packet Radio Service' y fue la primera tecnología en 
 * permitir que los celulares enviaran "paquetes de datos" en lugar de solo voz.
 */

// --- CONFIGURACIÓN DE ACCESO A LA RED ---
// El APN (Access Point Name) es la "puerta de enlace" que nos asigna Telcel 
// para saltar de la red de radio celular hacia la red de Internet pública.
const char apn[]      = "internet.itelcel.com"; 
const char gprsUser[] = ""; 
const char gprsPass[] = "";

// --- ENTIDADES DE RED (MQTT) ---
const char* broker = "broker.hivemq.com";
const char* topicPublish = "itics/mgti/soto/sensor";
const int   port = 1883;

// --- MAPEO DE HARDWARE (Pines físicos) ---
#define UART_BAUD   115200
#define PIN_TX      27    // ESP32 envía (TX) -> SIM7000 recibe (RX)
#define PIN_RX      26    // ESP32 recibe (RX) -> SIM7000 envía (TX)
#define PWR_PIN     4     // Pin para el "encendido electrónico"
#define LED_INDICATOR 12

// Instanciamos el puerto serial que usaremos para hablar con el módem
HardwareSerial ModemSerial(1);

// Jerarquía de Objetos:
// 1. El módem físico (Comandos AT)
TinyGsm modem(ModemSerial);
// 2. El cliente de red (Crea el túnel TCP/IP sobre la red celular)
TinyGsmClient client(modem);
// 3. El protocolo de aplicación (MQTT viaja dentro del túnel TCP/IP)
PubSubClient  mqtt(client);

/**
 * @brief Proceso de 'Handshake' de Energía
 * Los módulos celulares no prenden solos al conectar la luz por seguridad.
 * Necesitan un "pulso" en el pin de encendido, similar a dejar presionado 
 * el botón de un smartphone.
 */
void encenderModem() {
  Serial.println("INICIO: Despertando el módulo celular...");
  pinMode(PWR_PIN, OUTPUT);
  digitalWrite(PWR_PIN, LOW);
  delay(100);
  digitalWrite(PWR_PIN, HIGH); // Generamos el flanco de subida
  delay(1000);                 // Mantenemos el "dedo presionado" 1 segundo
  digitalWrite(PWR_PIN, LOW);
  delay(2000);                 // Esperamos a que el sistema operativo del módem arranque
}

void setup() {
  Serial.begin(115200);
  
  encenderModem();

  // Iniciamos la comunicación entre el ESP32 y el SIM7000
  ModemSerial.begin(UART_BAUD, SERIAL_8N1, PIN_RX, PIN_TX);
  delay(3000);

  Serial.println("PASO 1: Verificando comunicación AT...");
  if (!modem.restart()) {
    Serial.println("CRÍTICO: El módem no responde. ¿Tiene batería conectada?");
    while(true);
  }

  /**
   * PASO 2: Registro en la Red de Celdas.
   * El módem busca la "Radio Base" (antena) más cercana de Telcel.
   */
  Serial.print("PASO 2: Buscando señal de torre celular...");
  if (!modem.waitForNetwork()) {
    Serial.println(" ERROR: Sin cobertura o SIM inválida.");
    return;
  }
  Serial.println(" OK (Conectado a la antena)");

  /**
   * PASO 3: Activación del Contexto PDP (GPRS/LTE-M).
   * Aquí el módem le pide a Telcel una dirección IP. Es cuando aparece 
   * el símbolo de "4G" o "H+" en un celular normal.
   */
  Serial.print("PASO 3: Activando sesión de datos (IP) con APN...");
  if (!modem.gprsConnect(apn, gprsUser, gprsPass)) {
    Serial.println(" ERROR: Telcel rechazó la conexión de datos.");
    return;
  }
  Serial.print(" EXITOSO. IP Asignada: ");
  Serial.println(modem.getLocalIP());

  // Conectamos la capa de aplicación (MQTT) al servidor
  mqtt.setServer(broker, port);
}

void loop() {
  // Verificamos que el "túnel" MQTT siga abierto
  if (!mqtt.connected()) {
    reconectarMQTT();
  }
  
  mqtt.loop(); // Mantiene la comunicación viva (Keep-alive)

  // Ejemplo didáctico: Enviar un dato cada 20 segundos
  static unsigned long ultimaMarca = 0;
  if (millis() - ultimaMarca > 20000) {
    ultimaMarca = millis();
    
    // Imaginemos un sensor de temperatura en el aula
    float tempLaboratorio = random(200, 250) / 10.0; 
    
    // Formateamos el mensaje (Payload)
    String mensaje = "Temp: " + String(tempLaboratorio) + " C";
    
    /**
     * TRANSMISIÓN:
     * El ESP32 envía este texto al SIM7000.
     * El SIM7000 lo fragmenta en paquetes TCP/IP.
     * La radiofrecuencia (LTE-M) lo envía a la antena de Telcel.
     * Telcel lo enruta por fibra óptica hasta los servidores de HiveMQ.
     */
    Serial.println(">>> Enviando datos a la nube...");
    if (mqtt.publish(topicPublish, mensaje.c_str())) {
      Serial.println("MENSAJE RECIBIDO POR EL BROKER");
    } else {
      Serial.println("Error de transmisión");
    }
  }
}

void reconectarMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Intentando acceso al Broker MQTT...");
    // ID único para que el broker no nos confunda con otro alumno
    String clienteID = "UAEH-Soto-Alumno-" + String(random(100, 999));
    
    if (mqtt.connect(clienteID.c_str())) {
      Serial.println(" CONECTADO.");
    } else {
      Serial.print(" FAILED (Code: ");
      Serial.print(mqtt.state());
      Serial.println("). Reintento en 5 seg...");
      delay(5000);
    }
  }
}