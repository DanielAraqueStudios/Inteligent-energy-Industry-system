#include <DHT.h>
#include <ESP32Servo.h>

// =====================================
// CONFIGURACIÓN DE HARDWARE
// =====================================

// ------- DHT11 -------
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ------- PANEL SOLAR -------
#define PIN_PANEL 34
float R1 = 10000.0;
float R2 = 5600.0;
float divider_gain = (R1 + R2) / R2;

// ------- LDR -------
#define PIN_LDR 35
float ldr_filtrado = 0;
float alpha_ldr = 0.15;

// ------- LEDS -------
#define LED1 12
#define LED2 14
#define LED3 27

unsigned long led_off_time[3] = {0, 0, 0};

const unsigned long LED_TIME[3] = {
  10000,   // LED1
  15000,   // LED2
  5000     // LED3
};

// ------- CONSUMO POR LED -------
const float VOLTAJE_LED = 3.3;
const float CORRIENTE_LED = 0.02;
const float POTENCIA_LED = VOLTAJE_LED * CORRIENTE_LED;

unsigned long t_on_led[3] = {0, 0, 0};
unsigned long acumulado_led[3] = {0, 0, 0};
bool estado_led[3] = {false, false, false};

// ------- ULTRASONIDO -------
#define TRIG 5
#define ECHO 18

// ------- SERVO -------
#define SERVO_PIN 19
Servo servo;

bool puerta_abierta = false;
unsigned long tiempo_cerrar_puerta = 0;
const unsigned long TIEMPO_PUERTA = 5000;

// =====================================
// VENTILADOR CON MOSFET IRFZ44N + DAC
// =====================================
#define PIN_VENTILADOR 25   // GPIO25 → DAC1

int velocidad_ventilador = 0;  
bool ventilador_encendido = false;

void setVentilador(int valorDAC) {
  valorDAC = constrain(valorDAC, 0, 255);
  dacWrite(PIN_VENTILADOR, valorDAC);

  velocidad_ventilador = valorDAC;
  ventilador_encendido = (valorDAC > 0);
}

// =====================================
// FUNCIONES
// =====================================

float leer_panel() {
  int adc_value = analogRead(PIN_PANEL);
  float voltage_adc = adc_value * (3.3 / 4095.0);
  float voltage_real = voltage_adc * divider_gain;
  return voltage_real;
}

int leer_ldr() {
  int lectura = analogRead(PIN_LDR);
  if (ldr_filtrado == 0) ldr_filtrado = lectura;
  ldr_filtrado = alpha_ldr * lectura + (1 - alpha_ldr) * ldr_filtrado;
  return (int)ldr_filtrado;
}

float leer_distancia() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long duracion = pulseIn(ECHO, HIGH, 30000);
  float distancia = (duracion * 0.0343) / 2;
  return distancia;
}

void mover_servo_grados(int grados) {
  if (grados <= 0) servo.write(0);
  else if (grados >= 90) servo.write(90);
  else servo.write(grados);
}

void encender_led_con_timer(int led, int index) {
  digitalWrite(led, HIGH);
  led_off_time[index] = millis() + LED_TIME[index];

  if (!estado_led[index]) {
    estado_led[index] = true;
    t_on_led[index] = millis();
  }
}

void apagar_led(int index, int pin) {
  digitalWrite(pin, LOW);

  if (estado_led[index]) {
    acumulado_led[index] += millis() - t_on_led[index];
    estado_led[index] = false;
  }

  led_off_time[index] = 0;
}

void imprimir_consumo() {
  Serial.println("\n===== CONSUMO DE ENERGÍA =====");

  for (int i = 0; i < 3; i++) {
    unsigned long tiempo_ms = acumulado_led[i];

    if (estado_led[i]) tiempo_ms += millis() - t_on_led[i];

    float minutos = tiempo_ms / 60000.0;
    float horas = tiempo_ms / 3600000.0;

    float vmin = VOLTAJE_LED * minutos;
    float wh = POTENCIA_LED * horas;

    Serial.printf("\nLED%d:\n", i + 1);
    Serial.printf("  Tiempo encendido: %.4f min\n", minutos);
    Serial.printf("  Voltaje-minuto:   %.4f V·min\n", vmin);
    Serial.printf("  Consumo Wh:       %.6f Wh\n", wh);
  }

  Serial.println("==============================\n");
}

// =====================================
// PROCESAR COMANDOS
// =====================================
void procesar_comando(String cmd) {
  cmd.toLowerCase();

  if (cmd == "led1 on") { encender_led_con_timer(LED1, 0); Serial.println("led1 encendido 10s"); }
  else if (cmd == "led2 on") { encender_led_con_timer(LED2, 1); Serial.println("led2 encendido 15s"); }
  else if (cmd == "led3 on") { encender_led_con_timer(LED3, 2); Serial.println("led3 encendido 5s"); }

  else if (cmd == "led1 off") apagar_led(0, LED1);
  else if (cmd == "led2 off") apagar_led(1, LED2);
  else if (cmd == "led3 off") apagar_led(2, LED3);

  // ----------------------------
  // CONTROL MANUAL DEL VENTILADOR
  // ----------------------------
  else if (cmd.startsWith("fan ")) {
    int vel = cmd.substring(4).toInt();
    setVentilador(vel);
    Serial.printf("Ventilador ajustado a %d/255\n", vel);
  }

  else if (cmd == "status") {
    Serial.println("⟹ Timers activos:");
    Serial.printf("LED1 queda: %ld ms\n", max(0L, (long)led_off_time[0] - (long)millis()));
    Serial.printf("LED2 queda: %ld ms\n", max(0L, (long)led_off_time[1] - (long)millis()));
    Serial.printf("LED3 queda: %ld ms\n", max(0L, (long)led_off_time[2] - (long)millis()));

    Serial.printf("\nVentilador: %s  Velocidad DAC: %d\n",
                  ventilador_encendido ? "ENCENDIDO" : "APAGADO",
                  velocidad_ventilador);

    imprimir_consumo();
  }

  else if (cmd == "sensores") {
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    float vpanel = leer_panel();
    int ldr = leer_ldr();
    float dist = leer_distancia();

    Serial.println("=== SENSORES ===");
    Serial.printf("Temperatura: %.2f °C\n", temp);
    Serial.printf("Humedad: %.2f %%\n", hum);
    Serial.printf("Panel: %.2f V\n", vpanel);
    Serial.printf("LDR: %d\n", ldr);
    Serial.printf("Distancia: %.2f cm\n", dist);
  }

  else {
    Serial.println("Comando no válido");
  }
}

// =====================================
// SETUP
// =====================================
void setup() {
  Serial.begin(115200);
  delay(500);

  dht.begin();

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  servo.attach(SERVO_PIN);
  mover_servo_grados(0);

  setVentilador(0);  // inicia apagado

  Serial.println("\n=== SISTEMA INICIADO ===\n");
}

// =====================================
// LOOP PRINCIPAL
// =====================================
void loop() {

  float temp = dht.readTemperature();

  // -----------------------------------------
  // CONTROL AUTOMÁTICO DEL VENTILADOR
  // -----------------------------------------
  if (temp > 30.0 && !ventilador_encendido) {
    Serial.println("Temperatura alta → Activando ventilador");
    setVentilador(255);
  }

  if (temp <= 30.0 && ventilador_encendido && velocidad_ventilador == 255) {
    Serial.println("Temperatura normal → Apagando ventilador");
    setVentilador(0);
  }

  // -----------------------------------------
  // DETECCIÓN ULTRASONIDO
  // -----------------------------------------
  float dist = leer_distancia();

  if (dist < 5 && !puerta_abierta) {
    Serial.printf("Objeto detectado a %.1f cm → Puerta Abierta\n", dist);
    mover_servo_grados(90);
    puerta_abierta = true;

    tiempo_cerrar_puerta = millis() + TIEMPO_PUERTA;

    encender_led_con_timer(LED1, 0);
  }

  if (puerta_abierta && millis() >= tiempo_cerrar_puerta) {
    mover_servo_grados(0);
    puerta_abierta = false;
    Serial.println("Puerta cerrada automáticamente");
  }

  // -----------------------------------------
  // TEMPORIZADORES LEDS
  // -----------------------------------------
  if (led_off_time[0] && millis() >= led_off_time[0]) apagar_led(0, LED1);
  if (led_off_time[1] && millis() >= led_off_time[1]) apagar_led(1, LED2);
  if (led_off_time[2] && millis() >= led_off_time[2]) apagar_led(2, LED3);

  // -----------------------------------------
  // COMANDOS SERIAL
  // -----------------------------------------
  if (Serial.available()) {
    String comando = Serial.readStringUntil('\n');
    comando.trim();
    procesar_comando(comando);
  }

  delay(50);
}