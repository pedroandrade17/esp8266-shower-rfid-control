# ESP8266 RFID Shower Control System

Sistema de controlo de acesso a duches baseado em RFID com gestão de quotas diárias e integração com Home Assistant.

## Hardware Necessário

- ESP8266 (NodeMCU ou similar)
- Leitor RFID MFRC522
- Tags RFID
- Relés controlados por MQTT (via Home Assistant)
- Sensor de temperatura (integrado no Home Assistant)

## Configuração

### Variáveis a Alterar

Antes de usar este código, precisa de alterar as seguintes variáveis no ficheiro `ESP8266_Main.ino`:

#### 1. Credenciais WiFi (linhas 15-16)
```cpp
const char *ssid = "YOUR_WIFI_SSID";         // Nome da sua rede WiFi
const char *password = "YOUR_WIFI_PASSWORD";  // Password da sua rede WiFi
```

#### 2. Servidor MQTT / Home Assistant (linhas 18-22)
```cpp
const char *mqttserver = "your-homeassistant.duckdns.org";  // Domínio ou IP do Home Assistant
const int mqttserverport = 8883;                             // Porta MQTT (8883 para TLS, 1883 para não-TLS)
const char *mqtt_user = "your_mqtt_user";                    // Username MQTT
const char *mqtt_pass = "your_mqtt_password";                // Password MQTT
```

#### 3. Servidor de Base de Dados (linha 24)
```cpp
const char *host = "XX.XX.XX.XX";  // IP do servidor da base de dados
```

#### 4. Tópicos MQTT (várias linhas)
Altere para corresponder à sua configuração do Home Assistant:
- `homeassistant/temperature/sonoff/state` - controlo do aquecedor
- `homeassistant/relay1/state` - relé do duche 1
- `homeassistant/relay2/state` - relé do duche 2
- `homeassistant/temperature/status` - leitura da temperatura


#### 5. Constantes de Tempo (linhas 42-47)
```cpp
const unsigned long TEMPERATURE_UPDATE_PERIOD = 30000;  // 30 segundos - intervalo de atualização da temperatura
const int targetTemperature = 30;                       // 30°C - temperatura alvo
const unsigned int relayON_delay = 10000;               // 10 segundos - tempo que o duche fica ligado
const unsigned int tempSonoffON_delay = 10000;          // 10 segundos - tempo de aquecimento
```

### Ficheiro secrets.h

Crie o ficheiro `secrets.h` com os certificados TLS:

```cpp
const char CA_CERT[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
[Certificado da Autoridade Certificadora]
-----END CERTIFICATE-----
)EOF";

const char CLIENT_CERT[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
[Certificado do Cliente]
-----END CERTIFICATE-----
)EOF";

const char CLIENT_PRIVATE_KEY[] PROGMEM = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
[Chave Privada do Cliente]
-----END RSA PRIVATE KEY-----
)EOF";
```

### API da Base de Dados

No ficheiro `database.ino`, ajuste os endpoints da API (se necessário):

```cpp
// Linha 11 - verificação de utilizador
http.begin(wifiClientUnsecure, "http://"+(String)host+":8080/verifyUser/"+(String)tagStr);

// Linha 58 - atualização da base de dados
http.begin(wifiClientUnsecure, "http://"+(String)host+":8080/updateArduino/");
```

## Estrutura da Base de Dados

A base de dados deve ter uma tabela com a seguinte estrutura:

| Campo | Tipo | Descrição |
|-------|------|-----------|
| Tag | varchar(10) | ID do tag RFID (Chave Primária) |
| Name | text | Nome do utilizador |
| ScansRemaining | int | Utilizações restantes hoje |
| LastScanDate | text | Data da última utilização (d-m-Y) |
| LastScanTime | text | Hora da última utilização (H:i) |
| MaxScans | int | Quota diária máxima |
| InUse | char | 'Y' ou 'N' - previne uso simultâneo |

## Ligações Hardware

```
ESP8266        MFRC522
---------      -------
D2    -------> SDA
D1    -------> RST
D5    -------> SCK
D6    -------> MISO
D7    -------> MOSI
3.3V  -------> 3.3V
GND   -------> GND
```

## Funcionamento

1. O utilizador aproxima o tag RFID
2. O sistema verifica se o utilizador existe na base de dados
3. Verifica se tem quotas disponíveis
4. Verifica a temperatura da água e aquece se necessário
5. Ativa o relé correspondente por X segundos
6. Atualiza a base de dados com a nova contagem

## Bibliotecas Necessárias

- ESP8266WiFi
- ESP8266HTTPClient
- PubSubClient
- MFRC522
- BearSSL (incluída no core ESP8266)

## Instalação

1. Clone este repositório
2. Instale as bibliotecas necessárias através do Arduino IDE
3. Edite as variáveis conforme descrito acima
4. Crie o ficheiro `secrets.h` com os seus certificados
5. Configure o Home Assistant com os tópicos MQTT corretos
6. Carregue o código para o ESP8266

