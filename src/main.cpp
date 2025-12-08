#include <Arduino.h>
#include "internet.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>

// =======================================================================
//  PINOS DO LED RGB
// =======================================================================
const int pinLedVer = 22;
const int pinLedAzul = 14;
const int pinLedVerde = 21;

// BOTÃO
const int pinBotao = 4;
bool estadoBotaoAnterior = HIGH;

// CONTROLE DA ROLETA
bool rodando = false;
unsigned long ultimaTroca = 0;

unsigned long intervaloTroca = 150;
const unsigned long intervaloMinimo = 40;

// COR ATUAL PARA ENVIAR VIA MQTT
String corAtual = "";

// =======================================================================
//  FUNÇÕES DE CORES
// =======================================================================
void vermelho() {
  analogWrite(pinLedVer, 255);
  analogWrite(pinLedAzul, 0);
  analogWrite(pinLedVerde, 0);
  corAtual = "vermelho";
}

void azul() {
  analogWrite(pinLedVer, 0);
  analogWrite(pinLedAzul, 255);
  analogWrite(pinLedVerde, 0);
  corAtual = "azul";
}

void verde() {
  analogWrite(pinLedVer, 0);
  analogWrite(pinLedAzul, 0);
  analogWrite(pinLedVerde, 255);
  corAtual = "verde";
}

// =======================================================================
//  COR ALEATÓRIA
// =======================================================================
void sorteiaCor() {
  int cor = random(0, 3); 
  switch (cor) {
    case 0:
      vermelho();
      Serial.println("Cor: VERMELHO");
      break;
    case 1:
      verde();
      Serial.println("Cor: VERDE");
      break;
    case 2:
      azul();
      Serial.println("Cor: AZUL");
      break;
  }
}

// =======================================================================
//  VARIÁVEIS MQTT
// =======================================================================
const char *mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char *mqtt_client_id = "grupo_esp_receptor_2025"; 

const char *mqtt_topic_sub = "2025_grupo7/projeto_Grupo7/pub";
const char *mqtt_topic_pub = "2025_grupo7/projeto_Grupo7/sub";

WiFiClient espClient;
PubSubClient client(espClient);

// PROTÓTIPOS
void conectaMqtt();
void retornoMqtt(char *, byte *, unsigned int);

// =======================================================================
//  ENVIA MENSAGEM MQTT
// =======================================================================
void enviaCorMQTT() {
  JsonDocument doc;

  doc["disp"] = "ESP_1";
  doc["msg"] = corAtual;
  doc["time"] = millis();

  String saida;
  serializeJson(doc, saida);

  client.publish(mqtt_topic_pub, saida.c_str());

  Serial.print("cor esp1: ");
  Serial.println(saida);
}

// =======================================================================
//  SETUP
// =======================================================================
void setup() {
  Serial.begin(115200);

  pinMode(pinLedVer, OUTPUT);
  pinMode(pinLedAzul, OUTPUT);
  pinMode(pinLedVerde, OUTPUT);

  pinMode(pinBotao, INPUT_PULLUP);

  randomSeed(analogRead(0));

  conectaWiFi();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(retornoMqtt);
}

// =======================================================================
//  LOOP PRINCIPAL
// =======================================================================
void loop() {

  checkWiFi();
  client.loop();

  if (!client.connected()) {
    conectaMqtt();
  }

  bool estadoAtual = digitalRead(pinBotao);

  // --------------------------------------------
  // BOTÃO PRESSIONADO
  // --------------------------------------------
  if (estadoBotaoAnterior == HIGH && estadoAtual == LOW) {
    
    rodando = !rodando;
    Serial.println("clique btn");

    if (rodando) {
      intervaloTroca = 150;
    } 
    else {
      enviaCorMQTT();    
    }
  }

  estadoBotaoAnterior = estadoAtual;

  // --------------------------------------------
  // ALEATÓRIO RODANDO
  // --------------------------------------------
  if (rodando) {
    unsigned long agora = millis();
    if (agora - ultimaTroca >= intervaloTroca) {
      ultimaTroca = agora;

      sorteiaCor();

      if (intervaloTroca > intervaloMinimo) {
        intervaloTroca -= 5;
      }
    }
  }
}

// =======================================================================
//  MQTT - CONEXÃO
// =======================================================================
void conectaMqtt() {
  while (!client.connected()) {
    Serial.println("Conectando ao Mqtt....");

    if (client.connect(mqtt_client_id)) {
      Serial.println("Conectado!!");
      client.subscribe(mqtt_topic_sub);
    } else {
      Serial.print("Falha : ");
      Serial.println(client.state());
      Serial.println("Tentando novamente em 5s");
      delay(5000);
    }
  }
}

// =======================================================================
//  CALLBACK MQTT
// =======================================================================
void retornoMqtt(char *topic, byte *payload, unsigned int length) {

  Serial.print("Mensagem recebida em: ");
  Serial.print(topic);
  Serial.print(": ");

  String mensagemRecebida = "";

  for (int i = 0; i < length; i++) {
    mensagemRecebida += (char)payload[i];
  }

  Serial.print("JSON recebido: ");
  Serial.println(mensagemRecebida);

  JsonDocument doc;
  DeserializationError erro = deserializeJson(doc, mensagemRecebida);

  if (erro) {
    Serial.println("Erro ao decodificar JSON:");
    Serial.println(erro.c_str());
    return;
  }

  Serial.println("Dados Recebidos");
  Serial.printf("Dispositivo: %s\n", doc["disp"]);
  Serial.printf("Mensagem: %s\n", doc["msg"]);
  Serial.printf("Tempo: %i\n", (int)doc["time"]);
  Serial.println("----------------------");
}

void coresGeradas(){
  
}