/*
 * arduino_firmware.ino
 * Recebe comandos do monitor.py via Serial USB e controla motores
 *
 * Protocolo esperado:
 *   CMD:FRENTE=200;TEMPO=2000
 *   CMD:TRAS=200;TEMPO=1000
 *   CMD:ESQUERDA=150;TEMPO=500
 *   CMD:DIREITA=150;TEMPO=500
 *   CMD:PARAR
 *
 * Pinagem (Ponte H L298N):
 *   ENA → pino 5 (PWM motor esquerdo)
 *   IN1 → pino 6
 *   IN2 → pino 7
 *   ENB → pino 10 (PWM motor direito)
 *   IN3 → pino 8
 *   IN4 → pino 9
 */

// ─── PINOS ────────────────────────────────────────────────────────────────────
const int ENA = 5;
const int IN1 = 6;
const int IN2 = 7;
const int IN3 = 8;
const int IN4 = 9;
const int ENB = 10;
// ──────────────────────────────────────────────────────────────────────────────

String inputBuffer = "";

void setup() {
  Serial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  pararMotores();
  Serial.println("ROBO:PRONTO");
}

void loop() {
  // Lê Serial byte a byte, monta linha completa
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      inputBuffer.trim();
      if (inputBuffer.length() > 0) {
        processarComando(inputBuffer);
      }
      inputBuffer = "";
    } else {
      inputBuffer += c;
    }
  }
}

// ─── PARSER DE COMANDOS ───────────────────────────────────────────────────────

void processarComando(String cmd) {
  Serial.print("RECEBIDO: ");
  Serial.println(cmd);

  if (!cmd.startsWith("CMD:")) return;

  String corpo = cmd.substring(4); // remove "CMD:"

  // Extrai ação principal (antes do primeiro '=')
  int eq = corpo.indexOf('=');
  String acao = (eq > 0) ? corpo.substring(0, eq) : corpo;
  acao.toUpperCase();

  // Extrai parâmetros
  int velocidade = extrairParam(corpo, "FRENTE=");
  if (velocidade == -1) velocidade = extrairParam(corpo, "TRAS=");
  if (velocidade == -1) velocidade = extrairParam(corpo, "ESQUERDA=");
  if (velocidade == -1) velocidade = extrairParam(corpo, "DIREITA=");
  if (velocidade == -1) velocidade = 200; // padrão

  int tempo = extrairParam(corpo, "TEMPO=");
  if (tempo == -1) tempo = 0; // 0 = executa indefinidamente até próximo comando

  // Executa
  if (acao == "FRENTE")         moverFrente(velocidade, tempo);
  else if (acao == "TRAS")      moverTras(velocidade, tempo);
  else if (acao == "ESQUERDA")  virarEsquerda(velocidade, tempo);
  else if (acao == "DIREITA")   virarDireita(velocidade, tempo);
  else if (acao == "PARAR")     pararMotores();
  else {
    Serial.print("DESCONHECIDO: ");
    Serial.println(acao);
  }
}

int extrairParam(String corpo, String chave) {
  int idx = corpo.indexOf(chave);
  if (idx == -1) return -1;
  int inicio = idx + chave.length();
  int fim = corpo.indexOf(';', inicio);
  String val = (fim > 0) ? corpo.substring(inicio, fim) : corpo.substring(inicio);
  return val.toInt();
}

// ─── CONTROLE DE MOTORES ──────────────────────────────────────────────────────

void moverFrente(int vel, int tempo) {
  Serial.println("ACAO:FRENTE");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, vel);
  analogWrite(ENB, vel);
  if (tempo > 0) { delay(tempo); pararMotores(); }
}

void moverTras(int vel, int tempo) {
  Serial.println("ACAO:TRAS");
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  analogWrite(ENA, vel);
  analogWrite(ENB, vel);
  if (tempo > 0) { delay(tempo); pararMotores(); }
}

void virarEsquerda(int vel, int tempo) {
  Serial.println("ACAO:ESQUERDA");
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, vel);
  analogWrite(ENB, vel);
  if (tempo > 0) { delay(tempo); pararMotores(); }
}

void virarDireita(int vel, int tempo) {
  Serial.println("ACAO:DIREITA");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  analogWrite(ENA, vel);
  analogWrite(ENB, vel);
  if (tempo > 0) { delay(tempo); pararMotores(); }
}

void pararMotores() {
  Serial.println("ACAO:PARAR");
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}
