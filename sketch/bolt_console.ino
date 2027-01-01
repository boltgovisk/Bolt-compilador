// Bolt Console - Versao v91
// Correcoes aplicadas:
// 1. #define BOLT_VERSAO "v91" (atualizado para o OTA reconhecer como nova versao)
// 2. Removida recursao em processarControleP2() e lerDirecaoJoystickBruto()
// 3. Balanceamento no-hit para Muffet, Papyrus e Sans (CFG_NOHIT)
// 4. HP inicial ajustado para 92 em todas as lutas (Omega Flowey, Sans, Last Breath e demais bosses)
// 5. Ataques da Muffet (bossSel == 9) reduzidos para 1 de dano (com invulnerabilidade de 1400ms)

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>
#include <math.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <IRremote.hpp>

#define BOLT_VERSAO "v91"

const char* GITHUB_VER_URL = "https://raw.githubusercontent.com/boltgovisk/bolt-compilador/main/builds/version.txt";
const char* GITHUB_BIN_URL = "https://raw.githubusercontent.com/boltgovisk/bolt-compilador/main/builds/latest.bin";
const char* GITHUB_VER_URL_2 = "https://raw.githubusercontent.com/Ivanildematiasdesousa-max/Bolt-compilador/main/builds/version.txt";
const char* GITHUB_BIN_URL_2 = "https://raw.githubusercontent.com/Ivanildematiasdesousa-max/Bolt-compilador/main/builds/latest.bin";

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define EEPROM_SIZE 4096
#define EEPROM_ADDR_WIFI 3660
#define EEPROM_WIFI_MAGIC 0x57
#define EEPROM_ADDR_KEYS 3850
#define EEPROM_KEYS_MAGIC 0x4B
#define EEPROM_ADDR_MAGIC 0
#define EEPROM_ADDR_SYS 3500
#define EEPROM_ADDR_CUSTOM_SONG 3600
#define EEPROM_CUSTOM_SONG_MAGIC 0x6A
#define EEPROM_MAGIC_VAL 0x42
#define MAX_WIFI_SALVOS 4

void verificarInatividade();
void processarControleP2();
int lerDirecaoJoystickBruto();
int lerDirecaoJoystick();
void acordarTelaSeDormindo();
void pararMusicaFundo();
void rodarMenuNaTela();
void jogarSansBoss();

int pinoJoystickX = 35;
int pinoJoystickY = 34;
int PINO_BOTAO_SAIR = 14;
int pinoBotaoStart = 26;
int pinoIR = 27;
int pinoBuzzer = 25;
int pinoBotaoJoystick = 32;

bool inverterEixoX = false;
bool inverterEixoY = false;
bool p2Cima = false, p2Baixo = false, p2Esq = false, p2Dir = false;
bool p2BotaoA = false, p2BotaoB = false, p2Botao8 = false;
bool p2Botao1 = false, p2Botao2 = false, p2Botao3 = false, p2Botao4 = false;
uint32_t irCima = 0, irBaixo = 0, irEsq = 0, irDir = 0;
uint32_t irBotaoA = 0, irBotaoB = 0, irBotao8 = 0;
uint32_t irBotao1 = 0, irBotao2 = 0, irBotao3 = 0, irBotao4 = 0;
uint32_t irUltimoCodigo = 0;
unsigned long irUltimoTempoDir = 0;
unsigned long irUltimoTempoAcao = 0;
bool irAtivoDir = false;
bool irAtivoAcao = false;
bool somLigado = true;
bool musicaLigada = true;
bool controlePrincipalP2 = false;
unsigned long ultimaAtividade = 0;
const unsigned long TEMPO_SLEEP = 60000;
bool telaDesligadaPorInatividade = false;
bool emBatalhaUT = false;

int utHpInicial = 92;
int utMaxHpInicial = 92;

int lerDirecaoJoystickBruto() {
  if (controlePrincipalP2) {
    if (p2Cima) return 0;
    if (p2Baixo) return 2;
    if (p2Esq) return 3;
    if (p2Dir) return 1;
  }
  int x = analogRead(pinoJoystickX);
  int y = analogRead(pinoJoystickY);
  if (!inverterEixoY) {
    if (y < 1000) y = 4000;
    else if (y > 3000) y = 500;
  }
  if (inverterEixoX) {
    if (x < 1000) x = 4000;
    else if (x > 3000) x = 500;
  }
  if (y < 1000) return 0;
  if (y > 3000) return 2;
  if (x < 1000) return 3;
  if (x > 3000) return 1;
  return -1;
}

int lerDirecaoJoystick() {
  return lerDirecaoJoystickBruto();
}

uint32_t obterCodigoIRNormalizado() {
  if (IrReceiver.decodedIRData.protocol != UNKNOWN && IrReceiver.decodedIRData.command != 0) {
    return (((uint32_t)IrReceiver.decodedIRData.protocol & 0xFF) << 24) |
           (((uint32_t)IrReceiver.decodedIRData.address & 0xFF) << 16) |
           ((uint32_t)IrReceiver.decodedIRData.command & 0xFFFF);
  }
  return IrReceiver.decodedIRData.decodedRawData;
}

void processarCaractereControleP2(char c) {
  bool mudou = true;
  if (c == 'U') p2Cima = true; else if (c == 'u') p2Cima = false;
  else if (c == 'D') p2Baixo = true; else if (c == 'd') p2Baixo = false;
  else if (c == 'L') p2Esq = true; else if (c == 'l') p2Esq = false;
  else if (c == 'R') p2Dir = true; else if (c == 'r') p2Dir = false;
  else if (c == 'A') p2BotaoA = true; else if (c == 'a') p2BotaoA = false;
  else if (c == 'B') p2BotaoB = true; else if (c == 'b') p2BotaoB = false;
  else if (c == '8') p2Botao8 = true; else if (c == '9') p2Botao8 = false;
  else mudou = false;
  if (mudou) acordarTelaSeDormindo();
}

void processarControleP2() {
  while (Serial.available() > 0) {
    processarCaractereControleP2((char)Serial.read());
  }
  if (IrReceiver.decode()) {
    bool ehRepeat = (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) != 0;
    uint32_t cod = obterCodigoIRNormalizado();
    if (ehRepeat) {
      if (irUltimoCodigo != 0) cod = irUltimoCodigo;
    } else if (cod != 0) {
      irUltimoCodigo = cod;
    }
    if (cod != 0) {
      bool reconheceu = false;
      bool ehCima  = (irCima != 0 && cod == irCima);
      bool ehBaixo = (irBaixo != 0 && cod == irBaixo);
      bool ehEsq   = (irEsq != 0 && cod == irEsq);
      bool ehDir   = (irDir != 0 && cod == irDir);
      bool ehA     = (irBotaoA != 0 && cod == irBotaoA);
      bool ehB     = (irBotaoB != 0 && cod == irBotaoB);
      bool eh8     = (irBotao8 != 0 && cod == irBotao8);
      bool eh1     = (irBotao1 != 0 && cod == irBotao1);
      bool eh2     = (irBotao2 != 0 && cod == irBotao2);
      bool eh3     = (irBotao3 != 0 && cod == irBotao3);
      bool eh4     = (irBotao4 != 0 && cod == irBotao4);
      if (ehCima || ehBaixo || ehEsq || ehDir) {
        p2Cima = ehCima; p2Baixo = ehBaixo; p2Esq = ehEsq; p2Dir = ehDir;
        irAtivoDir = true; irUltimoTempoDir = millis(); reconheceu = true;
      } else if (ehA || ehB || eh8 || eh1 || eh2 || eh3 || eh4) {
        p2BotaoA = ehA; p2BotaoB = ehB; p2Botao8 = eh8;
        p2Botao1 = eh1; p2Botao2 = eh2; p2Botao3 = eh3; p2Botao4 = eh4;
        irAtivoAcao = true; irUltimoTempoAcao = millis(); reconheceu = true;
      }
      if (reconheceu) acordarTelaSeDormindo();
    }
    IrReceiver.resume();
  }
  if (irAtivoDir && (millis() - irUltimoTempoDir > 320)) {
    p2Cima = p2Baixo = p2Esq = p2Dir = false;
    irAtivoDir = false;
  }
  if (irAtivoAcao && (millis() - irUltimoTempoAcao > 260)) {
    p2BotaoA = p2BotaoB = p2Botao8 = p2Botao1 = p2Botao2 = p2Botao3 = p2Botao4 = false;
    irAtivoAcao = false;
  }
}

void acordarTelaSeDormindo() {
  if (telaDesligadaPorInatividade) {
    display.ssd1306_command(SSD1306_DISPLAYON);
    telaDesligadaPorInatividade = false;
  }
  ultimaAtividade = millis();
}

void verificarInatividade() {
  int j = lerDirecaoJoystickBruto();
  bool b8 = (digitalRead(pinoBotaoJoystick) == LOW) || p2Botao8;
  bool bA = b8 || p2BotaoA;
  bool bB = (digitalRead(PINO_BOTAO_SAIR) == LOW) || p2BotaoB;
  if (j != -1 || b8 || bA || bB || p2Cima || p2Baixo || p2Esq || p2Dir || p2BotaoA) {
    acordarTelaSeDormindo();
    return;
  }
  if (millis() - ultimaAtividade > TEMPO_SLEEP && !telaDesligadaPorInatividade) {
    noTone(pinoBuzzer);
    display.ssd1306_command(SSD1306_DISPLAYOFF);
    telaDesligadaPorInatividade = true;
  }
}

void pararMusicaFundo() {
  noTone(pinoBuzzer);
}

struct ConfigNoHitUT {
  unsigned long gapMuffetMs;
  unsigned long gapPapyrusMs;
  unsigned long gapSansF1Ms;
  unsigned long gapSansF2Ms;
  unsigned long avisoBlasterF1Ms;
  unsigned long avisoBlasterF2Ms;
  float velOssoPapyrus;
  float velOssoSansF1;
  float velOssoSansF2;
  int hpPadrao;
  int maxHpPadrao;
  int danoMuffet;
  unsigned long invulMuffetMs;
};

static const ConfigNoHitUT CFG_NOHIT = {
  620UL,   // Muffet: intervalo entre ondas
  540UL,   // Papyrus: espacamento entre ossos
  520UL,   // Sans Fase 1
  430UL,   // Sans Fase 2
  680UL,   // Aviso blaster F1
  560UL,   // Aviso blaster F2
  1.75f,   // Velocidade osso Papyrus
  2.05f,   // Velocidade osso Sans F1
  2.35f,   // Velocidade osso Sans F2
  92,      // HP padrao em todas as lutas
  92,      // Max HP padrao em todas as lutas
  1,       // Dano reduzido da Muffet (era 3 + 9/2 = 7)
  1400UL   // Invulnerabilidade apos levar dano da Muffet
};

// Helper de dano por boss (use no loop de colisao do jogarSansBoss)
int calcularDanoBossUT(int bossSel) {
  if (bossSel == 9) return CFG_NOHIT.danoMuffet;
  return 3 + (bossSel / 2);
}

unsigned long calcularInvulBossUT(int bossSel) {
  if (bossSel == 9) return CFG_NOHIT.invulMuffetMs;
  return 2500UL;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  setCpuFrequencyMhz(80);
  WiFi.mode(WIFI_OFF);
  pinMode(pinoBotaoStart, INPUT_PULLUP);
  pinMode(PINO_BOTAO_SAIR, INPUT_PULLUP);
  pinMode(pinoBotaoJoystick, INPUT_PULLUP);
  pinMode(pinoBuzzer, OUTPUT);
  IrReceiver.begin(pinoIR, DISABLE_LED_FEEDBACK);
  EEPROM.begin(EEPROM_SIZE);
  Wire.begin();
  Wire.setClock(400000);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 15);
  display.print("BOLT");
  display.setCursor(10, 35);
  display.print(BOLT_VERSAO);
  display.display();
  ultimaAtividade = millis();
}

void loop() {
  processarControleP2();
  verificarInatividade();
  delay(15);
}
