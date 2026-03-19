#include <Arduino.h>

void Controle_Function();
void PWM_Controle();
void Motor_set();

// ==========================================
// VARIÁVEIS DE AJUSTE DOS MOTORES
// ==========================================
// Ajuste de 0.0 a 1.0 para alinhar os motores. 
const float FATOR_MOTOR_A = 0.4; 
const float FATOR_MOTOR_B = 0.5; 

const int TAXA_ACELERACAO = 8;  // Valores entre 2 e 10
const int TAXA_DESACELERACAO = 4;  
const int DZONE = 40; 

// ==========================================
// MAPEAMENTO DE PINOS (Adaptado para UNO)
// ==========================================
const int VRx = A0; // Eixo X do Joystick
const int VRy = A1; // Eixo Y do Joystick

const int PWM_A = 9;  // Pinos com suporte a PWM no UNO (~): 3, 5, 6, 9, 10, 11
const int PWM_B = 10; 

const int PIN_IN1_A = 4;
const int PIN_IN2_A = 5;
const int PIN_IN1_B = 6;
const int PIN_IN2_B = 7;

const int TRIG = 8; 

const int EN1 = 2; // Microswitch 1
const int EN2 = 3; // Microswitch 2
const int LED_STATUS = 13; // LED built-in do Arduino UNO

// Variáveis Globais
int VR_X, VR_Y, COORD_X, COORD_Y, PWM_DUTY_A, PWM_DUTY_B;

// Variáveis de Direção FÍSICA atual
bool IN_A1 = 0, IN_A2 = 0, IN_B1 = 0, IN_B2 = 0;
bool SWITCH1, SWITCH2;

// Variáveis de Direção ALVO (para evitar o tranco na reversão)
bool ALVO_IN_A1 = 0, ALVO_IN_A2 = 0, ALVO_IN_B1 = 0, ALVO_IN_B2 = 0;

enum ESTADO {
  FREIO,
  DIREITA,
  ESQUERDA,
  AVANCAR,
  RECUAR,
  AVANCAR_DIREITA,
  AVANCAR_ESQUERDA,
  RECUAR_DIREITA,
  RECUAR_ESQUERDA
};

ESTADO ESTADO_ATUAL = FREIO;

// Centro do Joystick adaptado para ADC de 10-bits (0 a 1023)
// Ajuste estes valores conforme a leitura de repouso do seu módulo
const int centerX = 512; 
const int centerY = 300; 

void setup() {
  Serial.begin(9600);
  delay(10);
  Serial.println("Iniciando...");

  // INPUT
  pinMode(EN1, INPUT_PULLUP); 
  pinMode(EN2, INPUT_PULLUP); 
  
  pinMode(VRx, INPUT);  
  pinMode(VRy, INPUT);  

  // OUTPUT (Direção e PWM)
  pinMode(PWM_A, OUTPUT);
  pinMode(PWM_B, OUTPUT);
  pinMode(PIN_IN1_A, OUTPUT);
  pinMode(PIN_IN2_A, OUTPUT);
  pinMode(PIN_IN1_B, OUTPUT);
  pinMode(PIN_IN2_B, OUTPUT);

  pinMode(LED_STATUS, OUTPUT); 
  
  pinMode(TRIG, OUTPUT);
  digitalWrite(TRIG, LOW);
  
  PWM_DUTY_A = 0; 
  PWM_DUTY_B = 0; 

  Serial.println("Iniciado.");
}

void loop() {
  SWITCH1 = digitalRead(EN1);
  SWITCH2 = digitalRead(EN2);

  if(!SWITCH1){
    pinMode(TRIG, OUTPUT);
    digitalWrite(TRIG, LOW);
    
    Controle_Function();
    PWM_Controle();
  }
  else{
    IN_A1 = 0; IN_A2 = 0; IN_B1 = 0; IN_B2 = 0;
    ALVO_IN_A1 = 0; ALVO_IN_A2 = 0; ALVO_IN_B1 = 0; ALVO_IN_B2 = 0;
    
    PWM_DUTY_A = 0; 
    PWM_DUTY_B = 0; 
    
    pinMode(TRIG, INPUT);
    ESTADO_ATUAL = FREIO;
    digitalWrite(LED_STATUS, LOW);
  }

  Motor_set();
  
  delay(25); 
}

int atualizarRampaPWM(int valorAtual, int valorAlvo) {
    if (valorAtual < valorAlvo) { 
        valorAtual += TAXA_ACELERACAO;
        if (valorAtual > valorAlvo) valorAtual = valorAlvo; 

    } else if (valorAtual > valorAlvo) {
        valorAtual -= TAXA_DESACELERACAO;
        if (valorAtual < valorAlvo) valorAtual = valorAlvo; 
    }
    return valorAtual;
}

void Controle_Function(){

  VR_X = analogRead(VRx);
  VR_Y = analogRead(VRy);

  // Mapeamento ajustado para limite máximo do UNO (1023 em vez de 4095)
  if (VR_X < centerX){
    COORD_X = map(VR_X, 0, centerX, -100, 0);
  } else {
    COORD_X = map(VR_X, centerX, 1023, 0, 100);
  }
  
  if (VR_Y < centerY){
    COORD_Y = map(VR_Y, 0, centerY, -100, 0);
  } else {
    COORD_Y = map(VR_Y, centerY, 1023, 0, 100);
  }

  // ==========================================
  // LÓGICA DE DEFINIÇÃO DO ESTADO
  // ==========================================
  if (COORD_X >= -DZONE && COORD_X <= DZONE && COORD_Y >= -DZONE && COORD_Y <= DZONE) {
    ESTADO_ATUAL = FREIO;
    ALVO_IN_A1 = 0; ALVO_IN_A2 = 0; ALVO_IN_B1 = 0; ALVO_IN_B2 = 0;
    digitalWrite(LED_STATUS, LOW);
  } 
  else if (COORD_Y >= -DZONE && COORD_Y <= DZONE) {
    if (COORD_X < -DZONE){
      ESTADO_ATUAL = ESQUERDA;
      ALVO_IN_A1 = 0; ALVO_IN_A2 = 1; ALVO_IN_B1 = 0; ALVO_IN_B2 = 1;
      digitalWrite(LED_STATUS, LOW);
    } 
    else if (COORD_X > DZONE ){
      ESTADO_ATUAL = DIREITA;
      ALVO_IN_A1 = 1; ALVO_IN_A2 = 0; ALVO_IN_B1 = 1; ALVO_IN_B2 = 0;
      digitalWrite(LED_STATUS, LOW);    
    } 
  }
  else {
    if (COORD_Y > DZONE){
      if (COORD_X < -DZONE){
        ESTADO_ATUAL = AVANCAR_ESQUERDA;
        ALVO_IN_A1 = 1; ALVO_IN_A2 = 0; ALVO_IN_B1 = 0; ALVO_IN_B2 = 1;
        digitalWrite(LED_STATUS, LOW);
      }
      else if (COORD_X > DZONE){
        ESTADO_ATUAL = AVANCAR_DIREITA;
        ALVO_IN_A1 = 1; ALVO_IN_A2 = 0; ALVO_IN_B1 = 0; ALVO_IN_B2 = 1;
        digitalWrite(LED_STATUS, LOW);
      }
      else{
        ESTADO_ATUAL = AVANCAR;
        ALVO_IN_A1 = 1; ALVO_IN_A2 = 0; ALVO_IN_B1 = 0; ALVO_IN_B2 = 1;
        digitalWrite(LED_STATUS, HIGH);
      }
    }
    else if (COORD_Y < -DZONE){
      if (COORD_X < -DZONE){
        ESTADO_ATUAL = RECUAR_ESQUERDA;
        ALVO_IN_A1 = 0; ALVO_IN_A2 = 1; ALVO_IN_B1 = 1; ALVO_IN_B2 = 0;
        digitalWrite(LED_STATUS, LOW);
      }
      else if (COORD_X > DZONE){
        ESTADO_ATUAL = RECUAR_DIREITA;
        ALVO_IN_A1 = 0; ALVO_IN_A2 = 1; ALVO_IN_B1 = 1; ALVO_IN_B2 = 0;
        digitalWrite(LED_STATUS, LOW);
      }
      else {
        ESTADO_ATUAL = RECUAR;
        ALVO_IN_A1 = 0; ALVO_IN_A2 = 1; ALVO_IN_B1 = 1; ALVO_IN_B2 = 0;
        digitalWrite(LED_STATUS, LOW);
      }
    }
  }

  // ==========================================
  // PRINT DOS VALORES E DO ESTADO NO MONITOR SERIAL
  // ==========================================
  Serial.print("X(Bruto): ");
  Serial.print(VR_X);
  Serial.print(" | X(Map): ");
  Serial.print(COORD_X);
  Serial.print(" \t|| Y(Bruto): ");
  Serial.print(VR_Y);
  Serial.print(" | Y(Map): ");
  Serial.print(COORD_Y);
  
  Serial.print(" \t|| ESTADO: ");
  switch (ESTADO_ATUAL) {
    case FREIO: Serial.println("FREIO"); break;
    case DIREITA: Serial.println("DIREITA"); break;
    case ESQUERDA: Serial.println("ESQUERDA"); break;
    case AVANCAR: Serial.println("AVANCAR"); break;
    case RECUAR: Serial.println("RECUAR"); break;
    case AVANCAR_DIREITA: Serial.println("AVANCAR_DIREITA"); break;
    case AVANCAR_ESQUERDA: Serial.println("AVANCAR_ESQUERDA"); break;
    case RECUAR_DIREITA: Serial.println("RECUAR_DIREITA"); break;
    case RECUAR_ESQUERDA: Serial.println("RECUAR_ESQUERDA"); break;
  }
}

void PWM_Controle(){

  int MIN_VEL = 20;
  int MAX_VEL = 100;

  //int max_bit = 255/6; 
  //int min_bit = 255/8; 
  int max_bit = 255/3;   // ~85
  int min_bit = 255/5;   // ~51
  
  int target_pwm_A = 0;
  int target_pwm_B = 0;

  switch(ESTADO_ATUAL){
    case FREIO:
      break;
    case AVANCAR:
      target_pwm_A = map(COORD_Y, MIN_VEL, MAX_VEL, min_bit, max_bit);
      target_pwm_B = target_pwm_A;
      break;
    case RECUAR:
      target_pwm_A = map(COORD_Y, -MIN_VEL, -MAX_VEL, min_bit, max_bit);
      target_pwm_B = target_pwm_A;
      break;
    case DIREITA:
      target_pwm_A = map(COORD_X, MIN_VEL, MAX_VEL, min_bit, max_bit);
      target_pwm_B = target_pwm_A;
      break;
    case ESQUERDA:
      target_pwm_A = map(COORD_X, -MIN_VEL, -MAX_VEL, min_bit, max_bit);
      target_pwm_B = target_pwm_A;
      break;
    case AVANCAR_DIREITA:
      target_pwm_A = min_bit;
      target_pwm_B = max_bit;
      break;
    case AVANCAR_ESQUERDA:
      target_pwm_A = max_bit;
      target_pwm_B = min_bit;
      break;
    case RECUAR_DIREITA:
      target_pwm_A = min_bit;
      target_pwm_B = max_bit;
      break;
    case RECUAR_ESQUERDA:
      target_pwm_A = max_bit;
      target_pwm_B = min_bit;
      break;
    default:
      target_pwm_A = 0;
      target_pwm_B = 0;
      break;
  }

  // LÓGICA ANTI-TRANCO
  if (IN_A1 != ALVO_IN_A1 || IN_A2 != ALVO_IN_A2) {
      target_pwm_A = 0; 
      if (PWM_DUTY_A == 0) { 
          IN_A1 = ALVO_IN_A1;
          IN_A2 = ALVO_IN_A2;
      }
  }

  if (IN_B1 != ALVO_IN_B1 || IN_B2 != ALVO_IN_B2) {
      target_pwm_B = 0; 
      if (PWM_DUTY_B == 0) { 
          IN_B1 = ALVO_IN_B1;
          IN_B2 = ALVO_IN_B2;
      }
  }

  PWM_DUTY_A = atualizarRampaPWM(PWM_DUTY_A, target_pwm_A);
  PWM_DUTY_B = atualizarRampaPWM(PWM_DUTY_B, target_pwm_B);
}

void Motor_set(){ 
  analogWrite(PWM_A, (int)(PWM_DUTY_A * FATOR_MOTOR_A));
  analogWrite(PWM_B, (int)(PWM_DUTY_B * FATOR_MOTOR_B));

  if (ESTADO_ATUAL == FREIO && PWM_DUTY_A == 0 && PWM_DUTY_B == 0) {
    digitalWrite(PIN_IN1_A, LOW);
    digitalWrite(PIN_IN2_A, LOW);
    digitalWrite(PIN_IN1_B, LOW);
    digitalWrite(PIN_IN2_B, LOW);
  } else {
    digitalWrite(PIN_IN1_A, IN_A1);
    digitalWrite(PIN_IN2_A, IN_A2);
    
    digitalWrite(PIN_IN1_B, IN_B1);
    digitalWrite(PIN_IN2_B, IN_B2);
  }
}
