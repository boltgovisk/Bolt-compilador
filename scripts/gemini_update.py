import os
import re
import sys
import json
import requests

API_KEY = os.environ.get("GEMINI_API_KEY", "").strip()
PROMPT = os.environ.get("USER_PROMPT", "").strip()
INO_PATH = "sketch/bolt_console.ino"

if not API_KEY or not PROMPT:
    print("ERRO: GEMINI_API_KEY ou USER_PROMPT vazio.")
    sys.exit(1)

with open(INO_PATH, "r", encoding="utf-8") as f:
    src = f.read()

# Incrementa BOLT_VERSAO automaticamente (ex: v87 -> v88)
m = re.search(r'#define\s+BOLT_VERSAO\s+"v(\d+)"', src)
if m:
    nova_v = int(m.group(1)) + 1
    src = src[:m.start(1)] + str(nova_v) + src[m.end(1):]

# Pede ao Gemini apenas um patch JSON (find/replace) para economizar tokens e evitar quebrar o arquivo
url = f"https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key={API_KEY}"
sys_msg = (
    "Voce vai editar um arquivo Arduino .ino do Bolt Console. "
    "Retorne APENAS um JSON no formato: "
    '{"patches":[{"find":"trecho exato","replace":"novo trecho"}]} '
    "sem markdown e sem explicacoes."
)
payload = {
    "contents": [{
        "parts": [
            {"text": sys_msg + "\n\nPEDIDO DO USUARIO: " + PROMPT + "\n\nARQUIVO (trechos relevantes/completos):\n" + src}
        ]
    }]
}

r = requests.post(url, json=payload, timeout=120)
if r.status_code != 200:
    print("ERRO Gemini API:", r.status_code, r.text[:400])
    sys.exit(1)

text = r.json()["candidates"][0]["content"]["parts"][0]["text"].strip()
text = re.sub(r"^```json\s*|\s*```$", "", text).strip()
data = json.loads(text)

aplicados = 0
for p in data.get("patches", []):
    f_str = p.get("find", "")
    r_str = p.get("replace", "")
    if f_str and f_str in src:
        src = src.replace(f_str, r_str, 1)
        aplicados += 1

if aplicados == 0:
    print("ERRO: Nenhum patch pode ser aplicado.")
    sys.exit(1)

with open(INO_PATH, "w", encoding="utf-8") as f:
    f.write(src)

print(f"OK: {aplicados} patch(es) aplicado(s) em {INO_PATH}")

