# LILYGO T-SIM7000G/7070G MQTT Client for IoT (Telcel MX)

Este proyecto proporciona una implementación robusta para conectar la placa **LILYGO T-SIM7000G/7070G (ESP32)** a un broker MQTT (**HiveMQ**) utilizando la red de datos de **Telcel**. Ideal para aplicaciones de telemetría remota donde no hay acceso a WiFi.

## 🛠 Requerimientos de Hardware

* **Placa:** LILYGO T-SIM7000G o T-SIM7070G.
* **Antenas:** Conectar la antena LTE (flexible) al conector **MAIN** y la antena GPS (cuadrada) al conector **GPS**.
* **Alimentación:** Batería LiPo de 3.7V (Conector JST 2.0mm). El consumo pico durante la conexión LTE puede superar los 1.5A, lo que suele causar reinicios si solo se usa el cable USB.
* **SIM Card:** Nano SIM con plan de datos activo (Telcel recomendado). **Sin código PIN activado.**



## 💻 Requerimientos de Software

1.  **Arduino IDE** (Versión 1.8.19 o superior / IDE 2.0).
2.  **Soporte ESP32:** Instalar `esp32` por Espressif Systems en el Gestor de Tarjetas.
3.  **Librerías Necesarias:**
    * `TinyGSM`: Manejo de comandos AT y stack TCP/IP.
    * `PubSubClient`: Protocolo MQTT.
    * `CRC32`: Opcional, para integridad de datos.

## ⚙️ Configuración del Entorno de Desarrollo

En el menú **Herramientas** de Arduino IDE:
* **Board:** "ESP32 Dev Module"
* **Upload Speed:** 115200
* **Flash Mode:** QIO
* **Partition Scheme:** Default 4MB with spiffs

## 📡 Consideraciones de Red (APN)

El código está preconfigurado para **Telcel México**:
* **APN:** `internet.itelcel.com`
* **Usuario/Password:** (Vacíos por defecto para prepago/amigo).

## 🚀 Instalación y Uso

1.  Clona este repositorio.
2.  Abre el archivo `.ino` en Arduino IDE.
3.  Modifica las variables del Broker MQTT si utilizas una instancia privada de HiveMQ Cloud.
4.  Carga el código y abre el Monitor Serie a **115200 baudios**.
