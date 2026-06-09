#include <Servo.h> // Incluimos la librería oficial
#include <SoftwareSerial.h>

char modo;

// variables para los pines RX TX

const byte BTH_RX = 13;
const byte BTH_TX = 12;

SoftwareSerial BTSerial(BTH_RX, BTH_TX);

Servo miServo; 
const int pinServo = A2; // Pin donde conectamos el cable naranja
int distanciaglobal = 0;

int cupido = 0;
int a = 0;
int b = 0;
const int pinBateria = A0;

// Definición de pines para el Puente H L298N
// Para mover el auto necesitamos controlar el SENTIDO de giro y la VELOCIDAD.

// Motor Izquierdo (M1 y M2 del chasis conectados en paralelo)
const int IN1 = 4; // Controla el sentido de giro del motor izquierdo
const int IN2 = 5; // Controla el sentido de giro del motor izquierdo
const int ENA = 6; // Controla la velocidad. ¡Debe ser un pin con soporte PWM! (~ en la placa)

// Motor Derecho (M3 y M4)
const int IN3 = 8;
const int IN4 = A1;
const int ENB = 11;

// Definimos una velocidad fija para el auto.
// El valor debe estar entre 0 (detenido) y 255 (máxima potencia).
int VELOCIDAD_FIJA = 80;
const int VELOCIDAD_GIRO = 120;

// --- VARIABLES PARA EL MANEJO DEL TIEMPO ---

unsigned long tiempoAnterior = 0; // Guarda el momento del último parpadeo
unsigned long tiempoAnterior2 = 0;
unsigned long tiempoActual2 = 0;

// Pines del Sensor Ultrasónico
const int TRIG = 2; // Pin que envía el pulso (Disparador)
const int ECHO = 3; // Pin que recibe el eco (Receptor)

// Variables para el cálculo
long duracion;
int distancia;

// --- SECCIÓN DE FUNCIONES ---
void retroceder() {
  
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  
  analogWrite(ENA, VELOCIDAD_FIJA); // Le damos potencia al motor izquierdo
  analogWrite(ENB, VELOCIDAD_FIJA); // Le damos potencia al motor derecho
}

void avanzar() {
  
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  
  analogWrite(ENA, VELOCIDAD_FIJA);
  analogWrite(ENB, VELOCIDAD_FIJA);
}

void izquierda() {
  
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  
  analogWrite(ENA, VELOCIDAD_GIRO);
  analogWrite(ENB, VELOCIDAD_GIRO);
}

void derecha() {
  
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
 
  analogWrite(ENA, VELOCIDAD_GIRO);
  analogWrite(ENB, VELOCIDAD_GIRO);
}

void frenar() {
  
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
 }

void intervalo(int tiempo) {
  // Guardamos el tiempo actual
  unsigned long tiempoActual = millis();

  if (tiempoActual - tiempoAnterior >= tiempo) {
    tiempoAnterior = tiempoActual; // Guardamos este momento como el nuevo "último cambio"
  distanciaglobal=calculoDistancia();
    } 
}
 
int calculoDistancia(){
   // Para activar el sensor, enviamos un pulso de 10 microsegundos.
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  // pulseIn() mide cuánto tiempo (en µs) el pin ECHO está en HIGH.
  // ATENCIÓN: Esta función es BLOQUEANTE, el Arduino se queda esperando aquí.
  duracion = pulseIn(ECHO, HIGH);

  // Es la constante que resume la velocidad del sonido en microsegundos y el trayecto de ida y vuelta.
  distancia = duracion / 58;  
  
  return distancia;
}

float monitorearBateria() {
  
  int lectura = analogRead(pinBateria);
  

  // 1. Convertir la lectura (0-1023) al voltaje real en el pin (0-5V)
  float voltajePin = (lectura * 5.0) / 1023.0;

  // 2. Reconstruir el voltaje real de la batería usando la inversa del divisor
  // Formula: Vbat = Vpin * ((R1 + R2) / R2)
  // Con 10k y 4.7k, el factor es (14.7 / 4.7) = 3.127
  float voltajeBateria = voltajePin * 3.127;

  // 3. Mapear el voltaje a porcentaje (0-100)
  // Rango Li-ion: 9.0V (agotada) a 12.6V (llena)
  int porcentaje = map(voltajeBateria * 100, 900, 1260, 0, 100);

  // 4. Limitar valores para no mostrar porcentajes negativos o mayores a 100
  porcentaje = constrain(porcentaje, 0, 100);

  
  Serial.print("porcentaje: ");
  Serial.println(porcentaje);

  Serial.print("voltajeBateria: ");
  Serial.println(voltajeBateria);  
}

void automatico (){
  switch (cupido) {
      case 0:
       Serial.println("Hola Mundo");
       intervalo(100);
       if(distanciaglobal <= 30 && distanciaglobal > 0){
        frenar();
        cupido = 1;
        tiempoAnterior2=millis();
       } 
        else{
         avanzar();
        }
      break;
      
      case 1:  // girar el servo derecha
       miServo.write(180);
     
       if (millis()- tiempoAnterior2 >= 1000) {
        cupido = 2;
       } 
  
      break;
      
      case 2:  // Mide distancia
       a = calculoDistancia();
       cupido = 3;
       tiempoAnterior2=millis();
      break;
      
      case 3: // girar el servo Izquierda
       miServo.write(0);
       
       if (millis() - tiempoAnterior2 >= 1000) {
        cupido = 4;
       }
       
       
      break;
      
      case 4: // Mide Distancia
       b = calculoDistancia();
       cupido = 5;
      break;
      
      case 5: // comparar ambos datos y decidir para donde doblar
      
        if ( a > b ){
          cupido = 6;
          tiempoAnterior2=millis();
          }else {
            cupido = 7;
            tiempoAnterior2=millis();
            }
      break;

      case 6: // Gira Derecha 
      derecha();
       
       if (millis() - tiempoAnterior2 >= 460) {
        frenar();
        cupido = 8;
        tiempoAnterior2 = millis();
       }
      break;

      case 7: // Gira Izquierda
      izquierda();
       
      if (millis() - tiempoAnterior2 >= 460) {
        frenar();
        cupido = 8;
        tiempoAnterior2 = millis();
      } 
      break;

     case 8: // pone el servo a 90
     
      miServo.write(90);

      if (millis() - tiempoAnterior2 >= 800){
      cupido = 0;  
        }
      
      break;
       
      default:
      Serial.println("Llama al ACA");
      break;
     }
}

void manual(){
  
  char lectura='k';
  Serial.println(lectura);

  if (BTSerial.available()) {
   lectura = BTSerial.read();
    Serial.write(lectura);
  }
  
  if (isDigit(lectura) == true) {
   VELOCIDAD_FIJA = map(lectura,0,9,60,255);
  }
    switch (lectura) {
      case 'F':
      Serial.println("avanzar F");
        avanzar();
        break;

      case 'R':
          izquierda();
          break;

        case 'L':
          derecha();
          break;
        
      case 'S':
        frenar();
        break;

        case 'B':
        retroceder();
        break;   

        default:
        frenar();
        break;
  }
}

void setup() {
  // Inicializa la comunicación serial:
  Serial.begin(9600);
  BTSerial.begin(9600);  // Velocidad por defecto del HC-05 en modo datos
  Serial.println("Listo. Escribe algo en el monitor serial o en el celular...");

  // Todos los pines que envían señales al modulo deben ser declarados como SALIDAS.
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG, OUTPUT); // El TRIG sale del Arduino hacia el sensor
  pinMode(ECHO, INPUT);  // El ECHO entra al Arduino desde el sensor

  // Nos aseguramos de que el TRIG empiece apagado
  digitalWrite(TRIG, LOW);

  // Asociamos el objeto al pin físico
  miServo.attach(pinServo);
  
  // Al arrancar, lo ponemos en el centro (90 grados)
  miServo.write(90);
}


void loop() {// Si llega algo del Bluetooth, lo mandamos al monitor serial
  if (BTSerial.available()) {
   modo = BTSerial.read();
    Serial.write(modo);
  }

        switch (modo){
           case 'a':
           automatico();
           break;

           case 'm':
           manual();
           break;

           default:
           break;
        }
         
} // Cierra Void Loop

   //  if(getType(int(lectura)) == "int") 
