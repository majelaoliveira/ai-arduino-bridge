#!/usr/bin/env python3
"""
monitor.py — Lê respostas do Claude no Brave e envia comandos para Arduino via USB
Uso: python3 monitor.py
"""

import time
import serial
import serial.tools.list_ports
from playwright.sync_api import sync_playwright

# ─── CONFIGURAÇÃO ─────────────────────────────────────────────────────────────
SERIAL_PORT   = "/dev/ttyUSB0"
BAUD_RATE     = 9600
CMD_PREFIX    = "CMD:"          # linhas que começam com isso são comandos
POLL_INTERVAL = 0.5             # segundos entre verificações
# ──────────────────────────────────────────────────────────────────────────────


def conectar_serial(port: str, baud: int) -> serial.Serial:
    try:
        ser = serial.Serial(port, baud, timeout=1)
        time.sleep(2)  # aguarda Arduino resetar
        print(f"[SERIAL] Conectado em {port} @ {baud} baud")
        return ser
    except serial.SerialException as e:
        print(f"[ERRO] Não foi possível abrir {port}: {e}")
        print("Portas disponíveis:")
        for p in serial.tools.list_ports.comports():
            print(f"  {p.device} — {p.description}")
        raise


def extrair_comandos(texto: str) -> list[str]:
    """Extrai linhas que começam com CMD: do texto da resposta."""
    comandos = []
    for linha in texto.splitlines():
        linha = linha.strip()
        if linha.startswith(CMD_PREFIX):
            comandos.append(linha)
    return comandos


def enviar_comando(ser: serial.Serial, cmd: str):
    payload = cmd.encode("utf-8") + b"\n"
    ser.write(payload)
    ser.flush()
    print(f"[ENVIADO] {cmd}")


def obter_ultima_resposta(page) -> str:
    """Pega o texto da última resposta do Claude na página."""
    try:
        elementos = page.query_selector_all('.font-claude-response')
        if elementos:
            return elementos[-1].inner_text()
    except Exception:
        pass
    return ""


def aguardar_resposta_completa(page, timeout: float = 30.0) -> str:
    """
    Espera o Claude terminar de responder.
    Detecta quando o botão de 'parar geração' some da tela.
    """
    inicio = time.time()
    while time.time() - inicio < timeout:
        # O botão 'stop' existe enquanto Claude está gerando
        stop_btn = page.query_selector('[aria-label="Stop response"]')
        if stop_btn is None:
            # Claude terminou — pequena pausa para garantir render
            time.sleep(0.3)
            return obter_ultima_resposta(page)
        time.sleep(POLL_INTERVAL)
    print("[AVISO] Timeout aguardando resposta do Claude.")
    return obter_ultima_resposta(page)


def main():
    ser = conectar_serial(SERIAL_PORT, BAUD_RATE)
    ultimo_texto = ""

    with sync_playwright() as p:
        # Conecta ao Brave já aberto (deve ser iniciado com --remote-debugging-port=9222)
        print("[INFO] Conectando ao Brave em localhost:9222 ...")
        print("[INFO] Certifique-se de iniciar o Brave com:")
        print("       brave-browser --remote-debugging-port=9222")
        print()

        browser = p.chromium.connect_over_cdp("http://localhost:9222")
        context = browser.contexts[0]
        page    = context.pages[0]

        print(f"[INFO] Página ativa: {page.url}")
        print("[PRONTO] Monitorando respostas do Claude...\n")

        while True:
            try:
                texto_atual = obter_ultima_resposta(page)

                # Resposta nova e diferente da última
                if texto_atual and texto_atual != ultimo_texto:
                    # Verifica se Claude ainda está gerando
                    stop_btn = page.query_selector('[aria-label="Stop response"]')
                    if stop_btn:
                        time.sleep(POLL_INTERVAL)
                        continue

                    # Resposta completa — extrai comandos
                    cmds = extrair_comandos(texto_atual)
                    if cmds:
                        print(f"[DETECTADO] {len(cmds)} comando(s) na resposta:")
                        for cmd in cmds:
                            enviar_comando(ser, cmd)

                    ultimo_texto = texto_atual

                time.sleep(POLL_INTERVAL)

            except KeyboardInterrupt:
                print("\n[INFO] Encerrando monitor.")
                break
            except Exception as e:
                print(f"[ERRO] {e}")
                time.sleep(2)

    ser.close()
    print("[INFO] Conexão serial fechada.")


if __name__ == "__main__":
    main()
