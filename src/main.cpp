#include <Arduino.h>
#include "internet.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <PubSubClient.h> //conecta no MQTT

const char *mqtt_server = "broker.hivemq.com";        // link de conexão do servidor
const int mqtt_port = 1883;                           // porta padrão de conexão
const char *mqtt_client_id = "senai134_esp_ju"; // id único, não pode ser igual!!!
const char *mqtt_topic_sub = "2025_grupo7/projeto_Grupo7/pub";   // canal de vizualição
const char *mqtt_topic_pub = "2025_grupo7/projeto_Grupo7/sub";   // canal de publicação

#define pinLed 2

unsigned long tempoInicial = 0;
unsigned long tempoAtual = 0;

bool modoPiscar = false;

WiFiClient espClient;           // leva as infos
PubSubClient client(espClient); // todo e qualquer dispositivo que se conecta nesse servidor

// PROTOTIPO DAS FUNÇÕES
void conectaMqtt();
void retornoMqtt(char *, byte *, unsigned int); // não precisa do nome, somente o tipo que elas teram.

void setup()
{

  Serial.begin(115200);
  Serial.setTimeout(10000);

  conectaWiFi();

  pinMode(pinLed, OUTPUT);

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(retornoMqtt); // Callback --> qual função fará o retorno? (colocamos dentro dos parênteses)
}

// parte da conexão Mqtt
void loop()
{

  checkWiFi();

  client.loop(); // atualiza o status da conexão/cliente

  if (!client.connected())
  {
    conectaMqtt(); // executa a função de executar
  }
  // ----------------------------- LEITURA DA SERIAL ---------------------------------------
  if (Serial.available() > 0)
  {
    String textoDigitado = Serial.readStringUntil('\n');
    textoDigitado.trim();

    // ----------------------------- NÃO ENVIA TEXTO VAZIO ---------------------------------------
    if (textoDigitado.length() == 0)
    {
      Serial.println("Mensagem Vazia");
      return; // para a execução do loop e reinicia o loop
    }

    // ----------------------------- ESTRUTURA DO JSON ---------------------------------------
    // dados que serão enviados
    JsonDocument doc;
    doc["disp"] = "Esp32_led_2";
    doc["msg"] = textoDigitado;
    doc["time"] = millis();

    String stringJson;
    serializeJson(doc, stringJson);

    // ----------------------------- PUBLICA NO MQTT ---------------------------------------
    // publicando
    client.publish(mqtt_topic_sub, stringJson.c_str());
    Serial.print("Enviado: ");
    Serial.println(stringJson);
  }

  if(modoPiscar){
    tempoAtual = millis();
    if(tempoAtual - tempoInicial >= 500){
      digitalWrite(pinLed, !digitalRead(pinLed));
      tempoInicial = tempoAtual;
    }
  }
}

// parte da conexão Mqtt
// faz a conexão com id e já se inscreve
void conectaMqtt()
{
  while (!client.connected()) // enquanto for diferente de conectado
  {
    Serial.println("Conectando ao Mqtt....");
    if (client.connect(mqtt_client_id))
    {
      Serial.println("Conectado!!");
      client.subscribe(mqtt_topic_sub);
    }
    else
    {
      Serial.print("Falha : ");
      Serial.print(client.state());
      Serial.print("Tentando novamente em 5s");
      delay(5000);
    }
  }
}

// ----------------------------- PARTE DE RECEBER ---------------------------------------
// ----------------------------- RETORNA O RECEBIDO---------------------------------------
// payload, conteúdo contido na mensagem

void retornoMqtt(char *topic, byte *payload, unsigned int length)
{

  Serial.print("Mensagem recebida em: ");
  Serial.print(topic);
  Serial.print(":");

  String mensagemRecebida = "";

  for (int i = 0; i < length; i++)
  {
    mensagemRecebida += (char)payload[i]; // como payload está em byte, o for percorre caracter a caracter para remontar a mensagem em String
  }

  Serial.print("JSON recebido");
  Serial.println(mensagemRecebida);

  // ----------------------------- INTERPRETA O JSON RECEBIDO ---------------------------------------

  JsonDocument doc;
  DeserializationError erro = deserializeJson(doc, mensagemRecebida); // deserealizando o Json, caso de um erro, será notificado apenas o erro no if

  if (erro)
  {
    Serial.println("Erro ao decodificar JSON:");
    Serial.println(erro.c_str());
    return;
  }

  // ----------------------------- ACESSA OS CAMPOS DO JSON ---------------------------------------

  const char *disp = doc["disp"];
  const char *msg = doc["msg"];
  unsigned long time = doc["time"];

  Serial.println("Dados Recebidos");
  Serial.printf("Dispositivo: %s\n", disp);
  Serial.printf("Mensagem: %s\n", msg);
  Serial.printf("Tempo: %i\n", time);
  Serial.println("----------------------");

  if (String(msg) == "acenderA")
  {
    digitalWrite(pinLed, HIGH);
  }

  if (String(msg) == "apagarA")
  {
    digitalWrite(pinLed, LOW);
  }

  if(String(msg) == "piscar"){
    modoPiscar = true;
  }

}