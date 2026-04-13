# Protocolo de Comandos — Claude → Arduino

## Como usar

Escreva naturalmente para o Claude. Quando quiser controlar o robô,
o Claude responderá com linhas `CMD:` que o monitor.py captura automaticamente.

---

## Formato dos comandos

```
CMD:ACAO=VELOCIDADE;TEMPO=MILISSEGUNDOS
```

| Comando             | Efeito                              |
|---------------------|-------------------------------------|
| `CMD:FRENTE=200;TEMPO=2000`  | Anda pra frente 2 segundos     |
| `CMD:TRAS=150;TEMPO=1000`    | Anda pra trás 1 segundo        |
| `CMD:ESQUERDA=150;TEMPO=500` | Vira à esquerda por 500ms      |
| `CMD:DIREITA=150;TEMPO=500`  | Vira à direita por 500ms       |
| `CMD:PARAR`                  | Para imediatamente             |

**Velocidade:** 0 a 255  
**Tempo:** em milissegundos (0 = contínuo até próximo comando)

---

## Setup (faça uma vez)

### 1. Instalar dependências Python

```bash
pip install playwright pyserial
playwright install chromium
```

### 2. Iniciar o Brave com debug habilitado

```bash
brave-browser --remote-debugging-port=9222 https://claude.ai
```

> ⚠️ Sempre inicie o Brave assim — o monitor.py precisa dessa porta para ler a página.

### 3. Dar permissão à porta serial

```bash
sudo usermod -a -G dialout $USER
# faça logout e login novamente, ou:
sudo chmod 666 /dev/ttyUSB0
```

### 4. Gravar o firmware no Arduino

Abra `arduino_firmware.ino` na Arduino IDE e grave normalmente.

### 5. Rodar o monitor

```bash
python3 monitor.py
```

---

## Fluxo completo

```
Brave aberto em claude.ai
        ↓
monitor.py rodando no terminal
        ↓
Você digita no Claude: "anda 2 segundos pra frente"
        ↓
Claude responde: CMD:FRENTE=200;TEMPO=2000
        ↓
monitor.py detecta e envia pela serial
        ↓
Arduino executa
```

---

## Como pedir comandos ao Claude

Exemplos do que você pode digitar:

- *"anda pra frente por 3 segundos em velocidade máxima"*
- *"vira à direita rapidamente"*  
- *"faz um quadrado: frente, direita, frente, direita..."*
- *"para o robô"*

O Claude entende linguagem natural e gera os `CMD:` corretos.

---

## Troubleshooting

**monitor.py não conecta ao Brave:**  
→ Confirme que iniciou com `--remote-debugging-port=9222`

**Porta serial negada:**  
→ `sudo chmod 666 /dev/ttyUSB0`

**Arduino não responde:**  
→ Verifique se a baud rate está em 9600 nos dois lados

**CMD: não detectado:**  
→ Certifique-se que o Claude está respondendo com `CMD:` maiúsculo no início da linha
