# Plano de Implementação

## Estrutura do projeto

```
homemesh/
├── gateway/                  # Firmware ESP32 (gateway)
│   └── src/
│       ├── main.cpp
│       ├── gateway.h
│       ├── gateway.cpp
│       ├── mqtt_bridge.h
│       └── mqtt_bridge.cpp
├── clients/                  # Firmware dos clientes
│   └── onoff/                #   Cliente on/off (ESP8266)
│       └── src/
│           ├── main.cpp
│           ├── client.h
│           ├── client.cpp
│           ├── relay.h
│           └── relay.cpp
├── shared/                   # Código compartilhado (libs do PlatformIO)
│   └── src/
│       ├── common_mesh/
│       │   ├── mesh_manager.h
│       │   └── mesh_manager.cpp
│       ├── common_web/
│       │   ├── web_server.h
│       │   └── web_server.cpp
│       ├── common_console/
│       │   ├── console.h
│       │   └── console.cpp
│       ├── common_schedule/
│       │   ├── scheduler.h
│       │   └── scheduler.cpp
│       └── common_util/
│           ├── config_manager.h
│           └── config_manager.cpp
├── test/                     # Testes unitários (native)
│   └── test_schedule.cpp
├── platformio.ini
├── SPEC.md
└── README.md
```

## Dependências (platformio.ini)

```ini
[common]
lib_deps =
    https://github.com/amarildolacerda/WiFiManager.git
    painlessmesh/painlessMesh@^1.5.4
    arduino-libraries/ArduinoJson@^6.21
    knolleary/PubSubClient@^2.8
    ottowinter/ESPAsyncWebServer-esphome@^3.1.0  ; ou AsyncTCP + ESPAsyncWebServer
    contavolt/ESP8266Telnet@^0.1

[env:gateway]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps = ${common.lib_deps}

[env:onoff]
platform = espressif8266
board = esp8266
framework = arduino
lib_deps = ${common.lib_deps}

[env:native_test]
platform = native
test_framework = unity
```

---

## Fase 1 — Fundação (código compartilhado)

### 1.1 ConfigManager (`shared/common_util`)
- Leitura/escrita de config em JSON no LittleFS
- Wrapper para WiFiManager (persistir credenciais e token API)
- Interface: `load()`, `save()`, `get(key)`, `set(key, value)`

### 1.2 MeshManager (`shared/common_mesh`)
- Wrapper em torno do painlessMesh
- Callbacks: `onReceive(deviceId, msg)`, `onNewConnection(deviceId)`, `onDropped(deviceId)`
- Métodos: `send(dest, msg)`, `broadcast(msg)`, `getNodeList()`
- Filtro de mensagens duplicadas (cache de últimos IDs)

### 1.3 WebServer (`shared/common_web`)
- Servidor HTTP assíncrono
- Rotas base implementadas como hooks:
  - `GET /api/info` → retorna JSON com device info
  - `GET /api/state` → hook para cada dispositivo implementar
  - `POST /api/state` → hook + validação X-API-Key
  - `GET /docs` → HTML estático inline
  - `GET /update` → página HTML para upload OTA
  - `POST /update` → handler OTA
- Middleware de autenticação para POST

### 1.4 Console (`shared/common_console`)
- Servidor Telnet
- Comandos base: `h`, `i`, `r`, `l`
- Hooks para comandos específicos de cada dispositivo

### 1.5 Scheduler (`shared/common_schedule`)
- Três tipos de tarefa: Agenda, Cíclico, Timer
- Persistência em LittleFS (Agenda e Cíclico)
- Callback `onTrigger(tipo, id)` para cada dispositivo
- Verificação a cada 1s no loop()

---

## Fase 2 — Cliente On/Off (ESP8266)

### 2.1 GPIO Relay (`clients/onoff/src/relay.h/.cpp`)
- Controla pino do relé (configurável via web/console)
- Estados: ON, OFF, TOGGLE
- Callback de estado para notificar web + mesh

### 2.2 main.cpp (cliente)
```cpp
setup():
  - ConfigManager.init()
  - WiFiManager.autoConnect()
  - MeshManager.init(nodeName, mesh SSID/pass)
  - WebServer.init()
  - Console.init()
  - Relay.init(pin)
  - Scheduler.init()
  - MeshManager.onReceive(meshCallback)
  - WebServer.onStateGet(relayStateHandler)
  - WebServer.onStatePost(relayCommandHandler)
  - Scheduler.onTrigger(scheduleHandler)

loop():
  - MeshManager.update()
  - Scheduler.update()
  - Console.update()
```

### 2.3 Comportamento mesh
- Ao mudar estado do relé → **broadcast** via mesh:
  ```json
  {"cmd":"state","val":"on","src":"cliente_001"}
  ```
- Ao receber comando mesh → altera relé:
  ```json
  {"cmd":"state","val":"off","dst":"cliente_001"}
  ```
- Ao receber `ping` → responde com estado

### 2.4 WebServer (cliente)
- `GET /api/state` → `{"on": true, "scheduler": [...]}`
- `POST /api/state` → `{"on": true}` + token → alterna relé

---

## Fase 3 — Gateway (ESP32)

### 3.1 MQTT Bridge (`gateway/src/mqtt_bridge.h/.cpp`)
- Conecta ao broker MQTT configurado
- Escuta `homemesh/+/command` e encaminha via mesh
- Escuta mensagens mesh e publica em `homemesh/<device_id>/state`
- Publica discovery config no HomeAssistant:
  ```
  homeassistant/switch/<device_id>/config
  ```
- LWT para cada dispositivo

### 3.2 main.cpp (gateway)
```cpp
setup():
  - ConfigManager.init()
  - WiFiManager.autoConnect()
  - MeshManager.init(gateway, mesh SSID/pass)
  - WebServer.init()
  - Console.init()
  - MqttBridge.init(broker, port, user, pass)
  - MeshManager.onReceive(meshToMqtt)
  - MqttBridge.onCommand(mqttToMesh)
  - WebServer.onStateGet(gatewayStatusHandler)

loop():
  - MeshManager.update()
  - MqttBridge.loop()
  - Console.update()
```

### 3.3 Funções específicas
- **mesh → MQTT**: recebe msg mesh, publica no tópico do dispositivo
- **MQTT → mesh**: recebe comando do HA, envia via mesh para o dispositivo destino
- **Discovery**: ao conectar, publica config MQTT Discovery de switch/sensor para cada nó na mesh
- **Health check**: periodicamente verifica nós online e atualiza availability

### 3.4 WebServer (gateway)
- `GET /api/state` → `{"nodes": [...], "mqtt": "connected", "mesh_size": 5}`
- `GET /api/nodes` → lista nós na mesh com status

---

## Fase 4 — Integração e Testes

### 4.1 Integração
- Gateway descobre automaticamente novos nós na mesh e publica discovery no HA
- Cliente on/off reporta estado via mesh → gateway → MQTT → HA
- HA envia comando → MQTT → gateway → mesh → cliente

### 4.2 Testes unitários (native)
- `test_scheduler.cpp`: testa agenda, cíclico, timer
- `test_config.cpp`: testa persistência e leitura/escrita
- `test_mesh_payload.cpp`: serialização/deserialização JSON

### 4.3 CI (GitHub Actions)
```yaml
on: [push, pull_request]
jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: actions/cache@v4
        with:
          path: ~/.platformio
          key: ${{ runner.os }}-pio
      - uses: n-vr/setup-platformio-action@v1
      - run: pio test -e native_test
      - run: pio run -e onoff
      - run: pio run -e gateway
```

---

## Ordem sugerida de implementação

| Etapa | O que                          | Depende de     | Esforço |
|-------|--------------------------------|----------------|---------|
| 1     | ConfigManager + LittleFS       | —              | 1 dia   |
| 2     | MeshManager + painlessMesh     | —              | 1 dia   |
| 3     | WebServer (base, /api/info)    | ConfigManager  | 1 dia   |
| 4     | Console (telnet)               | —              | 0.5 dia |
| 5     | Scheduler                      | ConfigManager  | 1 dia   |
| 6     | Relay + Cliente On/Off (completo) | 1 a 5       | 1 dia   |
| 7     | Gateway mesh + MQTT bridge     | 1 a 5          | 1.5 dia |
| 8     | OTA (web + mesh)               | WebServer      | 0.5 dia |
| 9     | MQTT Discovery                 | Gateway        | 0.5 dia |
| 10    | Testes + CI                    | —              | 1 dia   |

**Total estimado**: ~8-9 dias para primeira versão funcional.

---

## Observações técnicas

### Memória ESP8266
- ~80KB RAM livre, ~1MB flash para código
- Usar `FlashString` (PROGMEM) para páginas HTML
- Evitar `String` — preferir `char[]` ou `std::string`
- JSON com `ArduinoJson` em modo estático (`StaticJsonDocument`)

### Async vs Sync
- WebServer e Telnet: **assíncrono** (não bloqueiam loop)
- MQTT no gateway: usar `PubSubClient` com `loop()` chamado frequentemente

### Versionamento
- Todas as fases commitadas no branch `dev`
- Ao final de cada fase, testar em hardware real antes de prosseguir
