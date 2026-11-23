#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <DHT_U.h>
#include <Adafruit_Sensor.h>

// Wi-Fi
const char *ssid = "CONECTA+";
const char *password = "senai512";

// MQTT
const char *mqtt_server = "192.168.0.116";
const int mqtt_port = 1883;

// Tópicos MQTT
const char *mqtt_topic = "/grupo05/led";
const char *mqtt_temp = "/grupo05/temperatura";
const char *mqtt_umidade = "/grupo05/umidade";

// LED
const int LED_PIN = 22;

// DHT22
const int DHT_PIN = 17;
#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

// Objetos
WiFiClient espClient;
PubSubClient client(espClient);

// Controle de leitura
unsigned long ultimaLeitura = 0;
const unsigned long intervalo = 600;

// Conectar ao Wi-Fi
void setup_wifi()
{
  Serial.println();
  Serial.print("Conectando ao Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Wi-Fi conectado!");
  Serial.print("IP do ESP32: ");
  Serial.println(WiFi.localIP());
}

// Receber mensagem MQTT
void callback(char *topic, byte *payload, unsigned int length)
{
  Serial.print("Mensagem recebida no tópico: ");
  Serial.println(topic);
  String mensagem = "";
  for (unsigned int i = 0; i < length; i++)
  {
    mensagem += (char)payload[i];
  }
  Serial.print("Mensagem: ");
  Serial.println(mensagem);
  mensagem.trim();

  if (String(topic) == mqtt_topic)
  {
    if (mensagem == "true")
    {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("LED LIGADO");
    }
    else if (mensagem == "false")
    {
      digitalWrite(LED_PIN, LOW);
      Serial.println("LED DESLIGADO");
    }
    else
    {
      Serial.println("Comando desconhecido!");
    }
  }
}

// Publicar dados do DHT22
void publicarDHT()
{
  float temperatura = dht.readTemperature();
  float umidade = dht.readHumidity();

  if (isnan(temperatura) || isnan(umidade))
  {
    Serial.println("Erro ao ler o DHT22!");
    return;
  }

  String temp = String(temperatura, 1);
  String umid = String(umidade, 1);
  bool enviouTemp = client.publish(
    mqtt_temp,
    temp.c_str()
  );
  bool enviouUmid = client.publish(
    mqtt_umidade,
    umid.c_str()
  );

  Serial.println("------------------------");
  Serial.print("Temperatura: ");
  Serial.print(temp);
  Serial.println(" °C");
  Serial.print("Umidade: ");
  Serial.print(umid);
  Serial.println(" %");
  Serial.print("Temperatura enviada: ");
  Serial.println(enviouTemp ? "SIM" : "NAO");
  Serial.print("Umidade enviada: ");
  Serial.println(enviouUmid ? "SIM" : "NAO");
}

// Conectar ao MQTT
void reconnect()
{
  while (!client.connected())
  {
    Serial.print("Conectando ao MQTT...");
    String clientId = "ESP32-LED-DHT22-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str()))
    {
      Serial.println(" conectado!");
      if (client.subscribe(mqtt_topic))
      {
        Serial.print("Inscrito no tópico: ");
        Serial.println(mqtt_topic);
      }
      else
      {
        Serial.println("Falha ao assinar o tópico!");
      }
    }
    else
    {
      Serial.print("Falhou. Código: ");
      Serial.println(client.state());
      Serial.println("Tentando novamente em 5 segundos...");
      delay(5000);
    }
  }
}

// SETUP
void setup()
{
  Serial.begin(115200);
  // Configura o LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  // Inicializa o DHT22
  dht.begin();
  // Conecta ao Wi-Fi
  setup_wifi();
  // Configura MQTT
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  randomSeed(micros());
}

// LOOP
void loop()
{
  // Verifica conexão Wi-Fi
  if (WiFi.status() != WL_CONNECTED)
  {
    setup_wifi();
  }
  // Verifica conexão MQTT
  if (!client.connected())
  {
    reconnect();
  }
  // Mantém a comunicação MQTT
  client.loop();

  // Realiza leitura a cada 1 segundo
  if (millis() - ultimaLeitura >= intervalo)
  {
    ultimaLeitura = millis();
    publicarDHT();
  }
}
