# Home Mesh

Sistema de automação residencial distribuído usando protocolo mesh sobre ESP8266/ESP32, integrado ao HomeAssistant.

## Estudo de caso
https://github.com/amarildolacerda/homeware.git

---

## Infraestrutura

```
┌─────────────────┐     WiFi      ┌──────────────┐     MQTT     ┌────────────────┐
│  Cliente ESP8266 │◄─── mesh ───►│ Gateway ESP32 │◄───────────►│  HomeAssistant │
│  (nó mesh)       │               │ (nó mesh)     │             │  + Alexa/Google│
└─────────────────┘               └──────────────┘             └────────────────┘
       │ ▲                              │ ▲
       │ │ mesh (offline)               │ │ WiFi
       ▼ │                              ▼ │
┌─────────────────┐               ┌──────────────┐
│  Cliente ESP8266 │               │  Broker MQTT │
│  (nó mesh)       │               │  (Mosquitto) │
└─────────────────┘               └──────────────┘
```

- **Clientes**: ESP8266 (nós mesh, podem ou não estar conectados ao roteador WiFi)
- **Gateway**: ESP32 (conectado ao WiFi + mesh)
- **HomeAssistant**: integração via MQTT

## Protocolo Mesh

### Camada de transporte
- **Primário**: painlessMesh (WiFi mesh)
- **Fallback**: ESP-NOW para nós sem conectividade WiFi
- O gateway roteia mensagens entre mesh e WiFi/MQTT

### Payload
- Formato: **JSON** compacto (sem espaços extras) para legibilidade/debug
- Alternativa futura: **MessagePack** para redução de tráfego
- Tamanho máximo: < 512 bytes por mensagem

### Segurança mesh
- Criptografia AES habilitada (painlessMesh suporta nativamente)
- Autenticação entre pares via chave predefinida

---

## Serviços do dispositivo

Todo nó (cliente e gateway) deve implementar:

| Serviço     | Descrição                          | Porta |
|-------------|------------------------------------|-------|
| WebServer   | Interface web                      | 80    |
| Console     | Terminal remoto (Telnet)           | 23    |
| WiFiManager | Setup inicial de rede              | -     |

### WebServer

#### Rotas

| Rota       | Método | Descrição                                           |
|------------|--------|-----------------------------------------------------|
| `/`        | GET    | Página web do dispositivo (SPA)                     |
| `/update`  | POST   | Atualização OTA (firmware)                          |
| `/api/state`   | GET    | Retorna estado atual do dispositivo                |
| `/api/state`   | POST   | Altera estado (ex: liga/desliga saída)             |
| `/api/config`  | GET    | Retorna configurações atuais                       |
| `/api/config`  | POST   | Altera configurações                               |
| `/api/restart` | POST   | Reinicia o dispositivo                             |
| `/api/info`    | GET    | Informações do dispositivo (MAC, IP, versão, uptime) |
| `/docs`   | GET    | Documentação interativa da API                      |

> **Segurança**: Rotas de escrita (`POST`) exigem token de autenticação no header `X-API-Key`. O token é configurado via WiFiManager ou console.

#### Estrutura da página web

```
┌─────────────────┬──────────────────────────────────┐
│ Sidebar         │ Toolbar                          │
│                 │  [Mem: 32%] [WiFi: -72dBm] [...] │
│  [Nome disp.]   ├──────────────────────────────────┤
│  ─────────────  │                                  │
│  🏠 Home        │  Main content                    │
│  ℹ️ Propriedades│  (conteúdo da opção selecionada) │
│  ⚙️ Configurações│                                  │
│  ─────────────  │                                  │
│  v0.0.1         │                                  │
│                 ├──────────────────────────────────┤
│                 │ Footer: online • 14:32 • uptime   │
└─────────────────┴──────────────────────────────────┘
```

- **Sidebar esquerda**: nome do dispositivo, navegação (home, propriedades, configurações), versão no rodapé
- **Toolbar**: estatísticas em tempo real (memória livre, WiFi RSSI, fila mesh, etc.)
- **Main**: área de conteúdo conforme navegação
- **Footer**: status online, hora atual, uptime

### Console (Telnet)

Comandos disponíveis:

| Comando | Descrição                                     |
|---------|-----------------------------------------------|
| `h`     | Help — lista comandos disponíveis             |
| `r`     | Restart — reinicia o dispositivo              |
| `s`     | State — exibe estado atual e configurações    |
| `i`     | Info — IP, MAC, versão, uptime, WiFi RSSI     |
| `c`     | Config — menu interativo de configuração      |
| `l`     | Log — nível de log (verbose/debug/info/error) |

### WiFiManager
- Usar **WiFiManager** fork: https://github.com/amarildolacerda/WiFiManager.git
- Suporte a portal cativo para setup via smartphone
- Persiste credenciais na EEPROM/LittleFS
- Fallback para modo AP se WiFi falhar

---

## Agendamentos (independem do gateway)

Todos os agendamentos devem persistir em **RTC Memory** + **LittleFS** para sobreviver a reboot.

### Tipos

| Tipo     | Descrição                                                         | Persistência |
|----------|-------------------------------------------------------------------|--------------|
| Agenda   | Ação em horário específico (ex: ligar às 06:00)                  | LittleFS     |
| Cíclico  | Alterna on/off a cada X minutos (acionadores) ou re-leitura (sensores) | LittleFS     |
| Timer    | Reverte de on para off após X minutos; re-armado se reafirmar on | Volátil      |

---

## Comunicação

### Cliente ↔ Cliente / Cliente ↔ Gateway (mesh)
- Mensagens roteadas via mesh independente de conexão WiFi
- Formato do payload:
  ```json
  {"src":"<device_id>", "cmd":"<comando>", "val":"<valor>", "ts":<timestamp>}
  ```
- Comandos: `state`, `config`, `schedule`, `ping`, `ota`

### Gateway → HomeAssistant (MQTT)
- Tópicos hierárquicos:

| Tópico                                           | Direção     | Descrição                        |
|--------------------------------------------------|-------------|----------------------------------|
| `homemesh/<device_id>/state`                     | → HA        | Estado do dispositivo            |
| `homemesh/<device_id>/command`                   | ← HA        | Comando para dispositivo         |
| `homemesh/<device_id>/config`                    | → HA        | Config automática MQTT Discovery |
| `homemesh/<device_id>/availability`              | → HA        | Online/offline (LWT)             |
| `homemesh/gw/status`                             | → HA        | Status do gateway                |

- **MQTT Discovery**: deve publicar `config` no tópico `homeassistant/<component>/<device_id>/config` para auto-descoberta no HomeAssistant
- **LWT** (Last Will Testament) configurado para sinalizar offline

### HomeAssistant → Alexa / Google Home
- Feito via integração nativa do HomeAssistant (Nabu Casa ou Matter)
- O HomeMesh não precisa lidar diretamente com esses serviços

---

## Git e Fluxo de Desenvolvimento

### Branches
| Branch  | Finalidade               |
|---------|--------------------------|
| `main`  | Produção (versões estáveis) |
| `dev`   | Desenvolvimento          |

### Versionamento
- Tags: `v0.0.x` — incrementada ao merge `dev → main` ou quando solicitado
- A versão é **comum a todos os módulos** (mesma tag para firmware do cliente e gateway)

### Estrutura de diretórios (proposta)
```
homemesh/
├── client/                # Firmware do cliente ESP8266
├── gateway/               # Firmware do gateway ESP32
├── shared/                # Código compartilhado
│   └── src/
│       ├── common_mesh/   # Comunicação mesh
│       ├── common_web/    # WebServer
│       ├── common_schedule/# Agendamentos
│       └── common_util/   # Utilitários gerais
├── test/                  # Testes unitários (host/native)
├── docs/                  # Documentação adicional
├── platformio.ini         # Build system (PlatformIO)
├── SPEC.md                # Este arquivo
├── DEV.md                 # Instruções de desenvolvimento
└── README.md              # Visão geral
```

> **Cuidado com acoplamento**: código compartilhado deve ser separado por domínio para não carregar funcionalidades desnecessárias em cada módulo (ESP8266 tem ~80KB de RAM livre).

### Testes
- **Testes unitários**: compilação Native no PlatformIO, executados em host
- **Testes de integração**: simulação via `pytest` + `pyserial` para comunicação serial/mesh
- **CI**: GitHub Actions — compilar + rodar testes em cada PR para `dev`

### Build System
- **PlatformIO** com `platformio.ini` gerenciando:
  - Ambientes separados: `env:client`, `env:gateway`, `env:native_test`
  - Dependências compartilhadas (`lib_deps`)
  - Scripts de pós-compilação (ex: cálculo de checksum)

---

## Observações finais
- A integração com assistentes de voz (Alexa/Google Home) é feita **pelo HomeAssistant**, não diretamente pelo firmware
- Manter documentação sempre atualizada: `README.md` (visão geral), `SPEC.md` (especificação), `DEV.md` (desenvolvimento)
- Novas unidades de código devem ser separadas por responsabilidade — evitar monolito
