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

#define BOLT_VERSAO "v41"
const char* GITHUB_VER_URL = "https://raw.githubusercontent.com/boltgovisk/bolt-compilador/main/builds/version.txt";
const char* GITHUB_BIN_URL = "https://raw.githubusercontent.com/boltgovisk/bolt-compilador/main/builds/latest.bin";
#include <IRremote.hpp>


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define EEPROM_SIZE 4096
#define EEPROM_ADDR_WIFI 3660
#define EEPROM_WIFI_MAGIC 0x57
#define MAX_WIFI_SALVOS 4

struct RedeWifiSalva {
  char ssid[33];
  char senha[65];
};

struct BancoWifiEEPROM {
  uint8_t magic;
  uint8_t qtd;
  RedeWifiSalva redes[MAX_WIFI_SALVOS];
};
#define EEPROM_ADDR_MAGIC 0
#define EEPROM_ADDR_SYS 3500
#define EEPROM_MAGIC_VAL 0x42

#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  493
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_G5  784
#define NOTE_Gs  831
#define NOTE_A5  880
#define NOTE_B5  988
#define NOTE_C6  1047
#define NOTE_F3  175
#define NOTE_G3  196
#define NOTE_A3  220
#define NOTE_B3  247
#define NOTE_As4 466
#define NOTE_Fs4 370
#define NOTE_Cs5 554
#define NOTE_Ds5 622
#define NOTE_Fs5 740

int pinoJoystickX = 35;
int pinoJoystickY = 34;
int PINO_BOTAO_SAIR = 14;     // Botao B
int pinoBotaoStart = 26;      // Botao A / Start
int pinoIR = 27;              // Receptor IR (Controle da TV - P2)
int pinoBuzzer = 25;
int pinoBotaoJoystick = 32;   // Botao 8

bool inverterEixoX = false;
bool inverterEixoY = false;
bool p2Cima = false, p2Baixo = false, p2Esq = false, p2Dir = false, p2BotaoA = false, p2BotaoB = false, p2Botao8 = false;
bool p2Botao1 = false, p2Botao2 = false, p2Botao3 = false, p2Botao4 = false;
uint32_t irCima = 0, irBaixo = 0, irEsq = 0, irDir = 0, irBotaoA = 0, irBotaoB = 0, irBotao8 = 0;
uint32_t irBotao1 = 0, irBotao2 = 0, irBotao3 = 0, irBotao4 = 0;
uint32_t irUltimoCodigo = 0;
unsigned long irUltimoTempoDir = 0;
unsigned long irUltimoTempoAcao = 0;
bool irAtivoDir = false;
bool irAtivoAcao = false;
bool somLigado = true;
unsigned long ultimaAtividade = 0;
const unsigned long TEMPO_SLEEP = 60000;
bool telaDesligadaPorInatividade = false;

int categoriaSelecionada = 0;
int submenuSelecionado = 0;
bool emSubmenu = false;

int limiteMapasAtivo = 3;
int desafiosConcluidos = 0;
int boltCoins = 0;

bool skinArrobaDesbloqueada = false;
bool skinJogoDaVelhaDesbloqueada = false;
bool skinEstrelaDesbloqueada = false;
bool skinBloco3x3Desbloqueada = false;
bool skinSetaDesbloqueada = false;
bool skinXDesbloqueada = false;
int skinSelecionada = 0;

bool itemInimigoEditorDesbloqueado = false;
bool jukeboxDesbloqueada = false;
bool jukeboxUndertaleDesbloqueada = false;
bool temaInvertidoDesbloqueado = false;
bool temaInvertidoAtivo = false;
bool mira3DDesbloqueada = false;
uint8_t mira3DSelecionada = 0; // 0=Cruz, 1=Ponto, 2=Quadrado
uint8_t upgDoom = 0;
uint8_t upgUndertale = 0;
uint8_t upgBedWars = 0;
int playerXP = 0;
int playerLevel = 1;
bool somRetroExtraDesbloqueado = false;
bool codigoSecretoUsado = false;
bool controlePrincipalP2 = false;
unsigned long tempoBoot = 0;
bool sairParaMenu = true;

int customSong[16] = {NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5, 0, NOTE_G4, NOTE_E4, 0, NOTE_A4, NOTE_C5, NOTE_B4, NOTE_A4, NOTE_G4, 0, 0, 0};
int customSongLen = 14;

// --- BIBLIOTECA DE 35 MUSICAS CHIPTUNE (PROGMEM) + BGM ESTILO MARIO ---
struct MusicaChiptune {
  const char* nome;
  uint8_t tempoMs;
  uint16_t notas[24];
};

const MusicaChiptune jukeboxSongs[35] PROGMEM = {
  {"1. Reino 8-Bit",     130, {NOTE_E5,NOTE_E5,0,NOTE_E5,0,NOTE_C5,NOTE_E5,0,NOTE_G5,0,0,0,NOTE_G4,0,0,0,NOTE_C5,0,NOTE_G4,0,NOTE_E4,0,NOTE_A4,NOTE_B4}},
  {"2. Fase Subterr.",   125, {NOTE_C4,NOTE_C5,NOTE_A3,NOTE_A4,NOTE_As4,NOTE_A4,0,0,NOTE_C4,NOTE_C5,NOTE_A3,NOTE_A4,NOTE_As4,NOTE_A4,0,0,NOTE_F3,NOTE_F4,NOTE_D4,NOTE_D5,NOTE_Ds5,NOTE_D5,0,0}},
  {"3. Estrela Turbo",   105, {NOTE_C5,NOTE_C5,NOTE_C5,0,NOTE_D5,NOTE_C5,0,NOTE_C5,NOTE_B4,NOTE_B4,NOTE_B4,0,NOTE_C5,NOTE_B4,0,NOTE_B4,NOTE_A4,NOTE_A4,NOTE_A4,0,NOTE_B4,NOTE_A4,NOTE_G4,0}},
  {"4. Castelo Sombrio", 135, {NOTE_D4,NOTE_F4,NOTE_G4,NOTE_D4,NOTE_F4,NOTE_A4,NOTE_Gs,NOTE_G4,NOTE_D4,NOTE_F4,NOTE_G4,NOTE_F4,NOTE_D4,NOTE_C4,NOTE_D4,0,NOTE_A4,NOTE_G4,NOTE_F4,NOTE_E4,NOTE_D4,NOTE_C4,NOTE_D4,0}},
  {"5. Nuvens Felizes",  135, {NOTE_G4,NOTE_C5,NOTE_E5,NOTE_G5,NOTE_E5,NOTE_C5,NOTE_D5,0,NOTE_A4,NOTE_D5,NOTE_F5,NOTE_A5,NOTE_F5,NOTE_D5,NOTE_E5,0,NOTE_C5,NOTE_D5,NOTE_E5,NOTE_G5,NOTE_F5,NOTE_E5,NOTE_D5,NOTE_C5}},
  {"6. Corrida Retro",   110, {NOTE_E4,NOTE_G4,NOTE_B4,NOTE_E5,NOTE_D5,NOTE_B4,NOTE_G4,NOTE_A4,NOTE_E4,NOTE_G4,NOTE_B4,NOTE_E5,NOTE_Fs5,NOTE_E5,NOTE_D5,NOTE_B4,NOTE_C5,NOTE_E5,NOTE_G5,NOTE_E5,NOTE_D5,NOTE_B4,NOTE_A4,NOTE_G4}},
  {"7. Galaxia Neon",    120, {NOTE_A4,NOTE_C5,NOTE_E5,NOTE_A5,NOTE_G5,NOTE_E5,NOTE_C5,NOTE_D5,NOTE_E5,0,NOTE_C5,NOTE_A4,NOTE_G4,NOTE_A4,NOTE_C5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_E4,NOTE_A4,0}},
  {"8. Floresta Pixel",  140, {NOTE_C5,NOTE_D5,NOTE_E5,NOTE_C5,NOTE_E5,NOTE_F5,NOTE_G5,0,NOTE_G5,NOTE_A5,NOTE_G5,NOTE_F5,NOTE_E5,NOTE_C5,NOTE_D5,0,NOTE_C5,NOTE_G4,NOTE_C5,NOTE_E5,NOTE_D5,NOTE_B4,NOTE_C5,0}},
  {"9. Deserto Quente",  130, {NOTE_E4,NOTE_F4,NOTE_Gs,NOTE_A4,NOTE_Gs,NOTE_F4,NOTE_E4,0,NOTE_E4,NOTE_F4,NOTE_Gs,NOTE_B4,NOTE_A4,NOTE_Gs,NOTE_F4,NOTE_E4,NOTE_A4,NOTE_Gs,NOTE_F4,NOTE_E4,NOTE_D4,NOTE_E4,NOTE_F4,NOTE_E4}},
  {"10. Montanha Gelo",  145, {NOTE_E5,NOTE_B4,NOTE_C5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4,0,NOTE_A4,NOTE_C5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_C5,0,NOTE_D5,NOTE_E5,NOTE_C5,NOTE_A4,NOTE_A4,0,NOTE_G4,NOTE_A4}},
  {"11. Ninja Sombra",   115, {NOTE_A4,NOTE_B4,NOTE_C5,NOTE_E5,NOTE_F5,NOTE_E5,NOTE_C5,NOTE_B4,NOTE_A4,0,NOTE_E4,NOTE_A4,NOTE_B4,NOTE_C5,NOTE_E5,0,NOTE_F5,NOTE_E5,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_A4,0}},
  {"12. Batalha Boss",   105, {NOTE_E4,NOTE_E4,NOTE_G4,NOTE_E4,NOTE_A4,NOTE_G4,NOTE_Fs4,NOTE_E4,NOTE_D4,NOTE_D4,NOTE_F4,NOTE_D4,NOTE_G4,NOTE_F4,NOTE_E4,NOTE_D4,NOTE_C4,NOTE_E4,NOTE_G4,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_Fs4,NOTE_E4}},
  {"13. Vila Tranquila", 155, {NOTE_C4,NOTE_E4,NOTE_G4,NOTE_C5,NOTE_B4,NOTE_G4,NOTE_A4,0,NOTE_F4,NOTE_A4,NOTE_C5,NOTE_A4,NOTE_G4,NOTE_E4,NOTE_D4,0,NOTE_C4,NOTE_E4,NOTE_G4,NOTE_E4,NOTE_D4,NOTE_F4,NOTE_E4,NOTE_C4}},
  {"14. Fundo do Mar",   150, {NOTE_D4,NOTE_F4,NOTE_A4,NOTE_D5,NOTE_C5,NOTE_A4,NOTE_G4,0,NOTE_F4,NOTE_A4,NOTE_C5,NOTE_F5,NOTE_E5,NOTE_C5,NOTE_A4,0,NOTE_G4,NOTE_B4,NOTE_D5,NOTE_C5,NOTE_A4,NOTE_G4,NOTE_F4,NOTE_D4}},
  {"15. Mina de Ouro",   125, {NOTE_G4,NOTE_A4,NOTE_B4,NOTE_D5,NOTE_B4,NOTE_A4,NOTE_G4,0,NOTE_E4,NOTE_G4,NOTE_A4,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_E4,0,NOTE_D4,NOTE_G4,NOTE_B4,NOTE_D5,NOTE_C5,NOTE_A4,NOTE_G4,0}},
  {"16. Torre Magica",   135, {NOTE_C5,NOTE_G4,NOTE_E5,NOTE_C5,NOTE_F5,NOTE_C5,NOTE_D5,NOTE_B4,NOTE_C5,NOTE_G4,NOTE_E5,NOTE_G5,NOTE_F5,NOTE_D5,NOTE_E5,0,NOTE_A4,NOTE_C5,NOTE_E5,NOTE_A5,NOTE_G5,NOTE_E5,NOTE_D5,NOTE_C5}},
  {"17. Nave Estelar",   115, {NOTE_C5,NOTE_E5,NOTE_G5,NOTE_C6,NOTE_G5,NOTE_E5,NOTE_C5,0,NOTE_D5,NOTE_F5,NOTE_A5,NOTE_G5,NOTE_F5,NOTE_D5,NOTE_B4,0,NOTE_C5,NOTE_G4,NOTE_E5,NOTE_C5,NOTE_G5,NOTE_E5,NOTE_C6,0}},
  {"18. Vulcao Ativo",   110, {NOTE_D4,NOTE_D4,NOTE_F4,NOTE_G4,NOTE_Gs,NOTE_G4,NOTE_F4,NOTE_D4,NOTE_C4,NOTE_C4,NOTE_Ds5,NOTE_D5,NOTE_C5,NOTE_A4,NOTE_G4,NOTE_F4,NOTE_D4,NOTE_F4,NOTE_A4,NOTE_D5,NOTE_C5,NOTE_A4,NOTE_F4,NOTE_D4}},
  {"19. Ilha Pirata",    125, {NOTE_D4,NOTE_F4,NOTE_G4,NOTE_G4,NOTE_G4,NOTE_A4,NOTE_As4,NOTE_As4,NOTE_As4,NOTE_C5,NOTE_A4,NOTE_A4,NOTE_G4,NOTE_F4,NOTE_F4,NOTE_G4,NOTE_D4,NOTE_F4,NOTE_G4,NOTE_G4,NOTE_G4,NOTE_As4,NOTE_C5,NOTE_D5}},
  {"20. Cidade Cyber",   115, {NOTE_E4,NOTE_B4,NOTE_E5,NOTE_G5,NOTE_Fs5,NOTE_E5,NOTE_B4,NOTE_G4,NOTE_C5,NOTE_G4,NOTE_C5,NOTE_E5,NOTE_D5,NOTE_B4,NOTE_G4,NOTE_Fs4,NOTE_E4,NOTE_G4,NOTE_B4,NOTE_E5,NOTE_G5,NOTE_Fs5,NOTE_D5,NOTE_E5}},
  {"21. Caverna Eco",    150, {NOTE_A3,NOTE_E4,NOTE_A4,0,NOTE_C5,NOTE_B4,NOTE_A4,0,NOTE_F3,NOTE_C4,NOTE_F4,0,NOTE_A4,NOTE_G4,NOTE_F4,0,NOTE_G3,NOTE_D4,NOTE_G4,0,NOTE_B4,NOTE_A4,NOTE_G4,0}},
  {"22. Pulo Maluco",    110, {NOTE_C5,NOTE_E5,NOTE_C5,NOTE_G5,NOTE_E5,NOTE_C5,NOTE_A4,NOTE_C5,NOTE_D5,NOTE_F5,NOTE_D5,NOTE_A5,NOTE_G5,NOTE_F5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_G4,NOTE_E5,NOTE_G5,NOTE_C6,NOTE_G5,NOTE_E5,NOTE_C5}},
  {"23. Labirinto X",    130, {NOTE_B4,NOTE_D5,NOTE_Fs5,NOTE_D5,NOTE_B4,NOTE_A4,NOTE_G4,0,NOTE_A4,NOTE_C5,NOTE_E5,NOTE_C5,NOTE_A4,NOTE_G4,NOTE_Fs4,0,NOTE_G4,NOTE_B4,NOTE_D5,NOTE_Fs5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4}},
  {"24. Arena Luta",     108, {NOTE_A4,NOTE_A4,NOTE_C5,NOTE_A4,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_G4,NOTE_B4,NOTE_G4,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_F4,NOTE_A4,NOTE_C5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4}},
  {"25. Fuga Rapida",    105, {NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_C5,NOTE_E5,0,NOTE_G5,NOTE_F5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_E5,NOTE_G5,0,NOTE_A5,NOTE_G5,NOTE_F5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4}},
  {"26. Vitoria Epica",  130, {NOTE_C5,NOTE_E5,NOTE_G5,NOTE_C6,0,NOTE_G5,NOTE_C6,0,NOTE_A5,NOTE_G5,NOTE_F5,NOTE_E5,NOTE_D5,NOTE_E5,NOTE_F5,NOTE_G5,NOTE_C5,NOTE_E5,NOTE_G5,NOTE_C6,NOTE_B5,NOTE_C6,0,0}},
  {"27. Puzzle Calmo",   160, {NOTE_E4,NOTE_G4,NOTE_C5,NOTE_G4,NOTE_F4,NOTE_A4,NOTE_C5,NOTE_A4,NOTE_D4,NOTE_G4,NOTE_B4,NOTE_G4,NOTE_C4,NOTE_E4,NOTE_G4,0,NOTE_E4,NOTE_G4,NOTE_C5,NOTE_E5,NOTE_D5,NOTE_B4,NOTE_C5,0}},
  {"28. Trem a Vapor",   115, {NOTE_G4,NOTE_G4,NOTE_B4,NOTE_D5,NOTE_G4,NOTE_G4,NOTE_C5,NOTE_E5,NOTE_G4,NOTE_G4,NOTE_B4,NOTE_D5,NOTE_A4,NOTE_B4,NOTE_C5,NOTE_D5,NOTE_G5,NOTE_E5,NOTE_D5,NOTE_B4,NOTE_C5,NOTE_A4,NOTE_G4,0}},
  {"29. Circo 8-Bit",    120, {NOTE_C5,NOTE_B4,NOTE_C5,NOTE_G4,NOTE_A4,NOTE_B4,NOTE_C5,0,NOTE_D5,NOTE_Cs5,NOTE_D5,NOTE_A4,NOTE_B4,NOTE_C5,NOTE_D5,0,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_C5,0}},
  {"30. Chuva Pixel",    155, {NOTE_A4,NOTE_E5,NOTE_C5,NOTE_A4,NOTE_G4,NOTE_D5,NOTE_B4,NOTE_G4,NOTE_F4,NOTE_C5,NOTE_A4,NOTE_F4,NOTE_E4,NOTE_B4,NOTE_G4,NOTE_E4,NOTE_A4,NOTE_C5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4,0}},
  {"31. Robo Danca",     115, {NOTE_C4,NOTE_C5,NOTE_G4,NOTE_C5,NOTE_A4,NOTE_C5,NOTE_G4,0,NOTE_F4,NOTE_F5,NOTE_C5,NOTE_F5,NOTE_D5,NOTE_F5,NOTE_C5,0,NOTE_G4,NOTE_G5,NOTE_D5,NOTE_B4,NOTE_C5,NOTE_G4,NOTE_C5,0}},
  {"32. Dragao Fogo",    112, {NOTE_E4,NOTE_G4,NOTE_A4,NOTE_B4,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_E4,NOTE_B4,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_Fs4,NOTE_A4,NOTE_C5,NOTE_B4,NOTE_A4,NOTE_G4,NOTE_Fs4,NOTE_E4}},
  {"33. Noite Estrel.",  160, {NOTE_C5,NOTE_G4,NOTE_E4,NOTE_G4,NOTE_A4,NOTE_F4,NOTE_D4,NOTE_F4,NOTE_G4,NOTE_E4,NOTE_C4,NOTE_E4,NOTE_F4,NOTE_D4,NOTE_B3,NOTE_D4,NOTE_C4,NOTE_E4,NOTE_G4,NOTE_C5,NOTE_E5,NOTE_G5,NOTE_C6,0}},
  {"34. Turbo Kart",     105, {NOTE_G4,NOTE_C5,NOTE_E5,NOTE_G5,NOTE_A5,NOTE_G5,NOTE_E5,NOTE_C5,NOTE_F4,NOTE_A4,NOTE_C5,NOTE_F5,NOTE_G5,NOTE_F5,NOTE_D5,NOTE_B4,NOTE_C5,NOTE_D5,NOTE_E5,NOTE_G5,NOTE_C6,NOTE_G5,NOTE_E5,NOTE_C5}},
  {"35. Hino do Bolt",   120, {NOTE_C5,NOTE_D5,NOTE_E5,NOTE_G5,NOTE_E5,NOTE_C5,NOTE_G5,0,NOTE_A5,NOTE_G5,NOTE_E5,NOTE_D5,NOTE_C5,NOTE_E5,NOTE_G5,0,NOTE_C6,NOTE_B5,NOTE_A5,NOTE_G5,NOTE_E5,NOTE_D5,NOTE_C5,0}}
};

int bgmTrack = 0;
int bgmIdx = 0;
int bgmLoopsNaFaixa = 0;
unsigned long bgmProxNota = 0;
unsigned long sfxAte = 0;

void pararMusicaFundo() {
  noTone(pinoBuzzer);
}

void escolherNovaMusicaFundo(bool modoLogica) {
  static const uint8_t poolAcao[8]   = {0, 2, 5, 6, 11, 16, 21, 33};
  static const uint8_t poolLogica[8] = {4, 7, 9, 12, 13, 15, 26, 32};
  bgmTrack = modoLogica ? poolLogica[random(0, 8)] : poolAcao[random(0, 8)];
  bgmIdx = 0;
  bgmLoopsNaFaixa = 0;
}

void atualizarMusicaFundo(bool modoLogica = false) {
  if (!somLigado) return;
  unsigned long agora = millis();
  if (agora < sfxAte) return;
  if (agora >= bgmProxNota) {
    uint16_t nota = pgm_read_word(&jukeboxSongs[bgmTrack].notas[bgmIdx]);
    uint8_t dur = pgm_read_byte(&jukeboxSongs[bgmTrack].tempoMs);
    if (nota > 0) tone(pinoBuzzer, nota, max(30, (int)dur - 22));
    else noTone(pinoBuzzer);
    bgmIdx++;
    if (bgmIdx >= 24) {
      bgmIdx = 0;
      bgmLoopsNaFaixa++;
      if (bgmLoopsNaFaixa >= 2) {
        escolherNovaMusicaFundo(modoLogica);
      }
    }
    bgmProxNota = agora + dur;
  }
}

void tocarMusicaSecreta() {
  const int notasSec[8] = {NOTE_G5, NOTE_Fs5, NOTE_Ds5, NOTE_A4, NOTE_Gs, NOTE_E5, NOTE_Gs, NOTE_C6};
  for (int i = 0; i < 8; i++) {
    if (somLigado) {
      tone(pinoBuzzer, notasSec[i], 110);
      delay(125);
    }
  }
  noTone(pinoBuzzer);
}

struct TutorialJogo {
  const char* nome;
  const char* explicacao;
};

TutorialJogo tutoriaisAcao[] = {
  {"Snake", "REGRA: Coma as comidas para crescer.\nCONTROLES:\n- Joystick: Mover\n- Botao B: Sair"},
  {"Pong", "REGRA: Rebata a bola ou jogue 2P!\nMODOS: Solo ou 2 Players"},
  {"Flappy Bird", "REGRA: Desvie dos canos.\nCONTROLES:\n- A / Cima / 8: Pular"},
  {"Breakout", "REGRA: Quebre todos os blocos.\nCONTROLES:\n- Esq/Dir: Mover raquete"},
  {"Invasao Espacial", "REGRA: Destrua os aliens!\nCONTROLES:\n- Esq/Dir: Mover"},
  {"Semaforo", "REGRA: Teste seu reflexo.\nCONTROLES:\n- Botao A: Reagir no JA!"},
  {"Dino Run", "REGRA: Pule os cactos.\nCONTROLES:\n- A / Cima: Pular"},
  {"Tetris", "REGRA: Encaixe os blocos.\nCONTROLES:\n- Esq/Dir: Mover\n- Baixo: Descer"},
  {"GeoDash", "REGRA: Pule os espinhos!\nCONTROLES:\n- A / Cima: Pular"},
  {"Pac-Man", "REGRA: Coma os pontos e fuja!\nCONTROLES:\n- Joystick: Mover"},
  {"Space Dodge", "REGRA: Desvie dos meteoros.\nCONTROLES:\n- Esq/Dir: Mover"},
  {"Coin Rush", "REGRA: Pegue moedas em 20s.\nCONTROLES:\n- Joystick: Mover"},
  {"Corrida Turbo", "REGRA: Desvie dos carros!\nCONTROLES:\n- Esq/Dir: Faixa"},
  {"Boss Fight", "REGRA: Derrote o Chefao!\nCONTROLES:\n- Esq/Dir: Mover"},
  {"Street Fighter", "REGRA: Nocauteie o rival!\nCONTROLES:\n- A: Golpe | 8: Especial"},
  {"Pescaria", "REGRA: Pesque no mar e venda!\nCONTROLES:\n- A: Fisgar | B: Vender"},
  {"Shooter FPS", "REGRA: Mire em 1a pessoa nos alvos!\nCONTROLES:\n- Joy: Mirar | A: Atirar | 8: Recarregar"},
  {"BedWars 3D", "REGRA: BedWars em 3D! Proteja sua cama!\nCONTROLES:\n- Joy: Camera/Mover\n- A: Bloco (ou Loja na mira)\n- 8: Bater/Quebrar Cama\n- B: Pular | Seg. B: Sair"},
  {"Asteroides", "REGRA: Destrua os asteroides no espaco!\nCONTROLES:\n- Joy: Mover/Girar | A/8: Atirar"},
  {"Frogger", "REGRA: Atravesse a rua e o rio!\nCONTROLES:\n- Joystick: Pular"},
  {"Battle Royale", "REGRA: Seja o ultimo vivo! Fuja da tempestade!\nCONTROLES:\n- Joy: Mover | A/8: Atirar"},
  {"Submarino", "REGRA: Pegue tesouros e destrua minas!\nCONTROLES:\n- Joy: Nadar | A/8: Torpedo"},
  {"Minicraft 3D", "REGRA: Mundo 3D com texturas!\nCONTROLES:\n- Joy: Camera | A: Andar\n- 8: Pular | B: Colocar\n- Seg. B (0.4s): Quebrar\n- Seg. B (1.3s): Sair"},
  {"DOOM 3D", "REGRA: FPS 3D com 6 fases, 3 Bosses e Minimapa!\nCONTROLES:\n- Joy: Mover/Girar | A: Atirar\n- 8: Recarregar | B: Sair"},
  {"Helicoptero", "REGRA: Voe pela caverna sem bater!\nCONTROLES:\n- A/Cima/8: Subir"},
  {"Defesa Torre", "REGRA: Proteja sua base das ondas!\nCONTROLES:\n- Joy: Mirar | A/8: Atirar"},
  {"Esquiva Laser", "REGRA: Desvie dos lasers na arena!\nCONTROLES:\n- Joystick: Mover"},
  {"Ninja Jump", "REGRA: Pule entre paredes e desvie!\nCONTROLES:\n- A/8/Esq/Dir: Trocar parede"},
  {"Tank Arena", "REGRA: Destrua os tanques inimigos!\nCONTROLES:\n- Joy: Mover | A/8: Atirar"},
  {"Undertale Boss", "REGRA: 8 Bosses! FIGHT, ACT, ITEM e MERCY!\nBOSSES: Toriel, Papyrus, Undyne,\nMettaton, Asgore, Flowey, Asriel, Sans\nCONTROLES: Joy Mover | A/8 Acao | B Sair"},
  {"Fruit Ninja", "REGRA: Corte as frutas e desvie das bombas!\nCONTROLES:\n- Joy: Mover lamina | A/8: Cortar | B: Sair"},
  {"Subway Bolt", "REGRA: Corra nas 3 pistas, desvie e pegue moedas!\nCONTROLES:\n- Esq/Dir: Trocar pista | Cima/A: Pular | B: Sair"},
  {"Jetpack Bolt", "REGRA: Voe com jetpack, desvie de lasers e pegue moedas!\nCONTROLES:\n- Segure Cima/A/8: Voar | B: Sair"}
};

TutorialJogo tutoriaisRaciocinio[] = {
  {"Jogo da Senha", "REGRA: Descubra 4 digitos."},
  {"Corta Fios", "REGRA: Corte o fio certo."},
  {"Campo Minado", "REGRA: Revele casas sem explodir."},
  {"Jogo da Velha", "REGRA: Alinhe 3 simbolos!"},
  {"Matematica", "REGRA: Resolva as contas rapido."},
  {"Desenhar", "REGRA: Pixel art livre."},
  {"2048", "REGRA: Junte blocos iguais!"},
  {"Memoria", "REGRA: Repita a sequencia."},
  {"Reflexo Duplo", "REGRA: Aperte Start no AGORA!"},
  {"Blackjack 21", "REGRA: Chegue perto de 21!"},
  {"Xadrez", "REGRA: De xeque-mate no Rei!"},
  {"Fuga Prisao", "REGRA: Fuja dos guardas!"},
  {"Labirinto", "REGRA: Ache a chave e va para a saida!"},
  {"Batalha Naval", "REGRA: Afunde todos os navios inimigos!"},
  {"Torre Hanoi", "REGRA: Mova os 3 discos para o pino 3!"},
  {"Lights Out", "REGRA: Apague todas as luzes 4x4!"},
  {"Sudoku Mini", "REGRA: Complete o Sudoku 4x4 (1 a 4)!"},
  {"Forca", "REGRA: Descubra a palavra secreta!"},
  {"Adivinha Num", "REGRA: Acerte o numero de 1 a 100!"},
  {"Jukebox", "REGRA: Ouca musicas e crie trilhas!"}
};

// Prototipos
void tocarSom(int pino, int freq, int duracao);
void acordarTelaSeDormindo();
int lerDirecaoJoystickBruto();
bool botaoAPressionado();
bool botaoBPressionado();
bool botao8Pressionado();
int lerDirecaoJoystick();
void esperarVoltarAoCentro();
void processarControleP2();
void salvarDadosSistemaEEPROM();
void carregarDadosSistemaEEPROM();
void formatarEEPROM();
void salvarMapaNaEEPROM(int slot, int mapa[6][48]);
void carregarMapaDaEEPROM(int slot, int mapa[6][48]);
void deletarMapaDaEEPROM(int slot);
bool slotEstaOcupado(int slot);
void darCoins(int qtd, const char* titulo);
void desenharPlayerEmJogo(int x, int y);
void verificarInatividade();
void mostrarTutorialComScroll(const char* titulo, const char* texto);
void jogarEditorDeMusica();
void menuJukebox();
void utAtualizarMusica(int bossId, int faseMus, int &passo, unsigned long &proxNota);
void utDesenharBoss(int bossId, int x, int y, bool brilho, int dx);
void abrirJukeboxUndertale();
void abrirLojaItens();
void confirmarResetEEPROM();
void modoAtualizarWiFi();
void configurarControleIR();
uint32_t obterCodigoIRNormalizado();
void esperarFrameMillis(unsigned long ms);
void rodarMenuConfiguracoes();
void rodarMenuNaTela();
bool verificarPauseOuSair(bool permitirPausar = true, bool usarBaixo = false);
int selecionarModoJogo(const char* tituloJogo, const char* opt1, const char* opt2);

void jogarSnake();
void jogarPong();
void jogarFlappyBird();
void jogarBreakout();
void jogarInvasaoEspacial();
void jogarSemaforo();
void jogarDinoRun();
void jogarTetris();
void jogarGeometryDash();
void jogarPacMan();
void jogarSpaceDodge();
void jogarCoinRush();
void jogarCorridaTurbo();
void jogarBossFight();
void jogarStreetFighter();
void jogarPescaria();
void jogarShooter();
void jogarBedWars3D();
void jogarAsteroides();
void jogarFrogger();
void jogarBattleRoyale();
void jogarSubmarino();
void jogarMinicraft3D();
void jogarDoom3D();
void jogarHelicoptero();
void jogarDefesaTorre();
void jogarEsquivaLaser();
void jogarNinjaJump();
void jogarTankArena();
void jogarSansBoss();
void jogarFruitNinja();
void jogarSubwayBolt();
void jogarJetpackBolt();
void abrirMiniYouTube();

void jogarJogoDaSenha();
void jogarCortaFios();
void jogarCampoMinado();
void jogarJogoDaVelha();
void jogarMatematica();
void jogarDesenhar();
void jogar2048();
void jogarMemoria();
void jogarReflexoDuplo();
void jogarBlackjack();
void jogarXadrez();
void jogarFugaPrisao();
void jogarLabirinto();
void jogarBatalhaNaval();
void jogarTorreHanoi();
void jogarLightsOut();
void jogarSudokuMini();
void jogarForca();
void jogarAdivinhaNum();
void rodarEditorOuJogarMapa(int slotMapa);
void gerenciarArmazenamento(int slot);

// --- SISTEMA E AUDIO ---

void tocarSom(int pino, int freq, int duracao) {
  if (!somLigado || freq <= 0) return;
  sfxAte = millis() + duracao + 30;
  tone(pino, freq, duracao);
  delay(duracao);
  noTone(pino);
}

void acordarTelaSeDormindo() {
  if (telaDesligadaPorInatividade) {
    display.ssd1306_command(SSD1306_DISPLAYON);
    telaDesligadaPorInatividade = false;
  }
  ultimaAtividade = millis();
}

int lerDirecaoJoystickBruto() {
  if (controlePrincipalP2) {
    processarControleP2();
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

bool botaoAPressionado() {
  if (controlePrincipalP2) {
    processarControleP2();
    if (p2BotaoA || p2Botao8) return true;
  }
  // Botao A fisico (pino 26) desativado -> usa clique do joystick (pino 32)
  return digitalRead(pinoBotaoJoystick) == LOW;
}

bool botaoBPressionado() {
  if (controlePrincipalP2) {
    processarControleP2();
    if (p2BotaoB) return true;
  }
  return digitalRead(PINO_BOTAO_SAIR) == LOW;
}

bool botao8Pressionado() {
  if (controlePrincipalP2) {
    processarControleP2();
    if (p2Botao8) return true;
  }
  return digitalRead(pinoBotaoJoystick) == LOW;
}

int lerDirecaoJoystick() {
  int dir = lerDirecaoJoystickBruto();
  if (dir != -1 || botao8Pressionado() || botaoAPressionado() || botaoBPressionado()) {
    acordarTelaSeDormindo();
  }
  return dir;
}

void esperarVoltarAoCentro() {
  while (lerDirecaoJoystickBruto() != -1) delay(10);
}

void esperarFrameMillis(unsigned long ms) {
  unsigned long inicio = millis();
  while (millis() - inicio < ms) {
    processarControleP2();
    atualizarMusicaFundo(true);
    yield();
  }
}

uint32_t obterCodigoIRNormalizado() {
  if (IrReceiver.decodedIRData.protocol != UNKNOWN && IrReceiver.decodedIRData.command != 0) {
    // Usa protocolo + endereco + comando (evita bug do toggle-bit ao esmagar botoes!)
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
  // 1. Controle via Serial USB
  while (Serial.available() > 0) {
    processarCaractereControleP2((char)Serial.read());
  }

  // 3. Controle Remoto da TV (Receptor IR) - suporta segurar e esmagar botoes
  if (IrReceiver.decode()) {
    bool ehRepeat = (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) != 0;
    uint32_t cod = obterCodigoIRNormalizado();

    if (ehRepeat) {
      // Segurando o botao: mantem o ultimo botao ativo e renova o tempo
      if (irUltimoCodigo != 0) {
        cod = irUltimoCodigo;
      }
    } else if (cod != 0) {
      irUltimoCodigo = cod;
    }

    if (cod != 0) {
      bool reconheceu = false;
      // Limpa os outros apenas se mudou de botao (permite segurar sem piscar)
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

      // Direcionais e acoes (A, B, 8, 1..4) com tempos independentes para permitir combos no IR
      if (ehCima || ehBaixo || ehEsq || ehDir) {
        p2Cima = ehCima;
        p2Baixo = ehBaixo;
        p2Esq = ehEsq;
        p2Dir = ehDir;
        irAtivoDir = true;
        irUltimoTempoDir = millis();
        reconheceu = true;
      } else if (ehA || ehB || eh8 || eh1 || eh2 || eh3 || eh4) {
        p2BotaoA = ehA;
        p2BotaoB = ehB;
        p2Botao8 = eh8;
        p2Botao1 = eh1;
        p2Botao2 = eh2;
        p2Botao3 = eh3;
        p2Botao4 = eh4;
        irAtivoAcao = true;
        irUltimoTempoAcao = millis();
        reconheceu = true;
      }

      if (reconheceu) {
        acordarTelaSeDormindo();
      }
    }
    IrReceiver.resume();
  }

  // Solta os direcionais do P2 apos 320ms sem sinal
  if (irAtivoDir && (millis() - irUltimoTempoDir > 320)) {
    p2Cima = p2Baixo = p2Esq = p2Dir = false;
    irAtivoDir = false;
  }

  // Solta os botoes de acao (A, B, 8) do P2 apos 260ms sem sinal
  if (irAtivoAcao && (millis() - irUltimoTempoAcao > 260)) {
    p2BotaoA = p2BotaoB = p2Botao8 = p2Botao1 = p2Botao2 = p2Botao3 = p2Botao4 = false;
    irAtivoAcao = false;
  }
}

struct DadosSistema {
  int coins;
  int limiteMapas;
  int desafios;
  int skinSel;
  uint8_t flags1;
  uint8_t flags2;
  uint32_t irCima;
  uint32_t irBaixo;
  uint32_t irEsq;
  uint32_t irDir;
  uint32_t irBotaoA;
  uint32_t irBotaoB;
  uint32_t irBotao8;
  uint32_t irBotao1;
  uint32_t irBotao2;
  uint32_t irBotao3;
  uint32_t irBotao4;
  int xp;
  int level;
  uint8_t upgDoom;
  uint8_t upgUndertale;
  uint8_t upgBedWars;
  uint8_t mira3D;
  uint8_t flags3;
};

void salvarDadosSistemaEEPROM() {
  DadosSistema d;
  d.coins = boltCoins;
  d.limiteMapas = limiteMapasAtivo;
  d.desafios = desafiosConcluidos;
  d.skinSel = skinSelecionada;
  d.flags1 = (skinArrobaDesbloqueada ? 1 : 0) |
             (skinJogoDaVelhaDesbloqueada ? 2 : 0) |
             (skinEstrelaDesbloqueada ? 4 : 0) |
             (skinBloco3x3Desbloqueada ? 8 : 0) |
             (skinSetaDesbloqueada ? 16 : 0) |
             (skinXDesbloqueada ? 32 : 0) |
             (itemInimigoEditorDesbloqueado ? 64 : 0) |
             (jukeboxDesbloqueada ? 128 : 0);
  d.flags2 = (somRetroExtraDesbloqueado ? 1 : 0) |
             (inverterEixoX ? 2 : 0) |
             (inverterEixoY ? 4 : 0) |
             (somLigado ? 8 : 0) |
             (codigoSecretoUsado ? 16 : 0) | (controlePrincipalP2 ? 32 : 0);
  d.irCima = irCima;
  d.irBaixo = irBaixo;
  d.irEsq = irEsq;
  d.irDir = irDir;
  d.irBotaoA = irBotaoA;
  d.irBotaoB = irBotaoB;
  d.irBotao8 = irBotao8;
  d.irBotao1 = irBotao1;
  d.irBotao2 = irBotao2;
  d.irBotao3 = irBotao3;
  d.irBotao4 = irBotao4;
  d.xp = playerXP;
  d.level = playerLevel;
  d.upgDoom = upgDoom;
  d.upgUndertale = upgUndertale;
  d.upgBedWars = upgBedWars;
  d.mira3D = mira3DSelecionada;
  d.flags3 = (jukeboxUndertaleDesbloqueada ? 1 : 0) |
             (temaInvertidoDesbloqueado ? 2 : 0) |
             (temaInvertidoAtivo ? 4 : 0) |
             (mira3DDesbloqueada ? 8 : 0);
  EEPROM.write(EEPROM_ADDR_MAGIC, EEPROM_MAGIC_VAL);
  EEPROM.put(EEPROM_ADDR_SYS, d);
  EEPROM.commit();
}

void carregarDadosSistemaEEPROM() {
  if (EEPROM.read(EEPROM_ADDR_MAGIC) != EEPROM_MAGIC_VAL) {
    salvarDadosSistemaEEPROM();
    return;
  }
  DadosSistema d;
  EEPROM.get(EEPROM_ADDR_SYS, d);
  boltCoins = max(0, d.coins);
  limiteMapasAtivo = constrain(d.limiteMapas, 3, 12);
  desafiosConcluidos = max(0, d.desafios);
  skinSelecionada = constrain(d.skinSel, 0, 6);
  skinArrobaDesbloqueada = (d.flags1 & 1) != 0;
  skinJogoDaVelhaDesbloqueada = (d.flags1 & 2) != 0;
  skinEstrelaDesbloqueada = (d.flags1 & 4) != 0;
  skinBloco3x3Desbloqueada = (d.flags1 & 8) != 0;
  skinSetaDesbloqueada = (d.flags1 & 16) != 0;
  skinXDesbloqueada = (d.flags1 & 32) != 0;
  itemInimigoEditorDesbloqueado = (d.flags1 & 64) != 0;
  jukeboxDesbloqueada = (d.flags1 & 128) != 0;
  somRetroExtraDesbloqueado = (d.flags2 & 1) != 0;
  inverterEixoX = (d.flags2 & 2) != 0;
  inverterEixoY = (d.flags2 & 4) != 0;
  somLigado = (d.flags2 & 8) != 0;
  codigoSecretoUsado = (d.flags2 & 16) != 0;
  controlePrincipalP2 = (d.flags2 & 32) != 0;
  irCima = d.irCima;
  irBaixo = d.irBaixo;
  irEsq = d.irEsq;
  irDir = d.irDir;
  irBotaoA = d.irBotaoA;
  irBotaoB = d.irBotaoB;
  irBotao8 = d.irBotao8;
  irBotao1 = d.irBotao1;
  irBotao2 = d.irBotao2;
  irBotao3 = d.irBotao3;
  irBotao4 = d.irBotao4;
  playerXP = (d.xp >= 0 && d.xp < 100000) ? d.xp : 0;
  playerLevel = (d.level >= 1 && d.level < 999) ? d.level : 1;
  upgDoom = (d.upgDoom <= 50) ? d.upgDoom : 0;
  upgUndertale = (d.upgUndertale <= 50) ? d.upgUndertale : 0;
  upgBedWars = (d.upgBedWars <= 50) ? d.upgBedWars : 0;
  mira3DSelecionada = (d.mira3D <= 2) ? d.mira3D : 0;
  jukeboxUndertaleDesbloqueada = (d.flags3 & 1) != 0;
  temaInvertidoDesbloqueado = (d.flags3 & 2) != 0;
  temaInvertidoAtivo = (d.flags3 & 4) != 0;
  mira3DDesbloqueada = (d.flags3 & 8) != 0;
  display.invertDisplay(temaInvertidoAtivo);
}

void formatarEEPROM() {
  acordarTelaSeDormindo();
  for (int i = 0; i < EEPROM_SIZE; i++) EEPROM.write(i, 0);
  EEPROM.commit();
  limiteMapasAtivo = 3; desafiosConcluidos = 0; boltCoins = 0;
  skinArrobaDesbloqueada = false; skinJogoDaVelhaDesbloqueada = false;
  skinEstrelaDesbloqueada = false; skinBloco3x3Desbloqueada = false;
  skinSetaDesbloqueada = false; skinXDesbloqueada = false;
  itemInimigoEditorDesbloqueado = false; jukeboxDesbloqueada = false;
  somRetroExtraDesbloqueado = false; codigoSecretoUsado = false; skinSelecionada = 0; irCima = irBaixo = irEsq = irDir = irBotaoA = irBotaoB = irBotao8 = 0;
  salvarDadosSistemaEEPROM();
}

void salvarMapaNaEEPROM(int slot, int mapa[6][48]) {
  int enderecoStatus = 10 + (slot * 289);
  int enderecoBase = enderecoStatus + 1;
  EEPROM.write(enderecoStatus, 1);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 48; j++)
      EEPROM.write(enderecoBase + (i * 48) + j, mapa[i][j]);
  EEPROM.commit();
}

void carregarMapaDaEEPROM(int slot, int mapa[6][48]) {
  int enderecoBase = 10 + (slot * 289) + 1;
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 48; j++)
      mapa[i][j] = EEPROM.read(enderecoBase + (i * 48) + j);
}

void deletarMapaDaEEPROM(int slot) {
  int enderecoStatus = 10 + (slot * 289);
  int enderecoBase = enderecoStatus + 1;
  EEPROM.write(enderecoStatus, 0);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 48; j++)
      EEPROM.write(enderecoBase + (i * 48) + j, 0);
  EEPROM.commit();
}

bool slotEstaOcupado(int slot) {
  return (EEPROM.read(10 + (slot * 289)) == 1);
}

void darCoins(int qtd, const char* titulo) {
  pararMusicaFundo();
  sairParaMenu = false; // Por padrao, reinicia o jogo ao acabar!
  int xpGanho = (qtd > 0) ? max(10, qtd * 2) : 5;
  bool subiuNivel = false;
  if (qtd > 0) boltCoins += qtd;
  playerXP += xpGanho;
  while (playerXP >= playerLevel * 50) {
    playerXP -= playerLevel * 50;
    playerLevel++;
    subiuNivel = true;
  }
  salvarDadosSistemaEEPROM();

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(8, 6); display.print(titulo);
  display.setCursor(10, 20);
  if (qtd > 0) {
    display.print(F("+")); display.print(qtd); display.print(F(" Coins  +")); display.print(xpGanho); display.print(F(" XP"));
  } else {
    display.print(F("+")); display.print(xpGanho); display.print(F(" XP (Treino)"));
  }
  if (subiuNivel) {
    display.setCursor(18, 34); display.print(F("LEVEL UP! LV ")); display.print(playerLevel);
    tocarSom(pinoBuzzer, 880, 70); tocarSom(pinoBuzzer, 1175, 90); tocarSom(pinoBuzzer, 1568, 120);
  } else {
    display.setCursor(10, 34); display.print(F("LV ")); display.print(playerLevel);
    display.print(F(" (")); display.print(playerXP); display.print(F("/")); display.print(playerLevel * 50); display.print(F(")"));
  }
  display.setCursor(8, 52); display.print(F("Reiniciando... [B]Menu"));
  display.display();

  unsigned long t0 = millis();
  while (millis() - t0 < 1400) {
    if (botaoBPressionado()) {
      sairParaMenu = true;
      tocarSom(pinoBuzzer, 360, 50);
      while (botaoBPressionado()) delay(10);
      return;
    }
    delay(15);
  }
}

void desenharPlayerEmJogo(int x, int y) {
  if (skinSelecionada == 1) { display.setCursor(x, y); display.print(F("@")); }
  else if (skinSelecionada == 2) { display.setCursor(x, y); display.print(F("#")); }
  else if (skinSelecionada == 3) { display.setCursor(x, y); display.print(F("*")); }
  else if (skinSelecionada == 4) { display.fillRect(x, y, 3, 3, SSD1306_WHITE); }
  else if (skinSelecionada == 5) { display.setCursor(x, y); display.print(F(">")); }
  else if (skinSelecionada == 6) { display.setCursor(x, y); display.print(F("X")); }
  else { display.setCursor(x, y); display.print(F("O")); }
}

void verificarInatividade() {
  if (lerDirecaoJoystickBruto() != -1 || botao8Pressionado() ||
      botaoAPressionado() || botaoBPressionado() ||
      p2Cima || p2Baixo || p2Esq || p2Dir || p2BotaoA) {
    acordarTelaSeDormindo();
    return;
  }
  if (millis() - ultimaAtividade > TEMPO_SLEEP && !telaDesligadaPorInatividade) {
    display.ssd1306_command(SSD1306_DISPLAYOFF);
    telaDesligadaPorInatividade = true;
  }
}

void mostrarTutorialComScroll(const char* titulo, const char* texto) {
  int scrollLinha = 0, totalLinhas = 1, col = 0;
  for (int i = 0; texto[i] != '\0'; i++) {
    if (texto[i] == '\n' || col >= 20) { totalLinhas++; col = 0; if (texto[i] != '\n') col = 1; }
    else col++;
  }
  int maxScroll = max(0, totalLinhas - 5);

  while (true) {
    int direcao = lerDirecaoJoystick();
    if (direcao == 2 && scrollLinha < maxScroll) { scrollLinha++; tocarSom(pinoBuzzer, 500, 15); esperarVoltarAoCentro(); }
    if (direcao == 0 && scrollLinha > 0) { scrollLinha--; tocarSom(pinoBuzzer, 550, 15); esperarVoltarAoCentro(); }
    if (direcao == 3 || botaoAPressionado() || botao8Pressionado() || botaoBPressionado()) {
      tocarSom(pinoBuzzer, 400, 35);
      delay(180); esperarVoltarAoCentro(); return;
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("INFO: ")); display.print(titulo);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    int linhaAtual = 0, cursorX = 0;
    for (int i = 0; texto[i] != '\0'; i++) {
      if (texto[i] == '\n') { linhaAtual++; cursorX = 0; continue; }
      if (cursorX >= 120) { linhaAtual++; cursorX = 0; }
      int linhaVisivel = linhaAtual - scrollLinha;
      if (linhaVisivel >= 0 && linhaVisivel < 5) {
        display.setCursor(cursorX, 13 + (linhaVisivel * 10));
        display.write(texto[i]);
      }
      cursorX += 6;
    }
    display.display(); delay(15);
  }
}

void jogarEditorDeMusica() {
  int notaAtualIdx = 0;
  while (true) {
    if (botaoBPressionado()) { tocarSom(pinoBuzzer, 380, 40); delay(200); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0) { customSong[notaAtualIdx] += 20; tocarSom(pinoBuzzer, customSong[notaAtualIdx], 80); esperarVoltarAoCentro(); }
    if (dir == 2) { customSong[notaAtualIdx] = max(0, customSong[notaAtualIdx] - 20); tocarSom(pinoBuzzer, customSong[notaAtualIdx], 80); esperarVoltarAoCentro(); }
    if (dir == 1) { notaAtualIdx = (notaAtualIdx + 1) % 16; tocarSom(pinoBuzzer, 600, 20); esperarVoltarAoCentro(); }
    if (dir == 3) { notaAtualIdx = (notaAtualIdx - 1 + 16) % 16; tocarSom(pinoBuzzer, 520, 20); esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado()) {
      for (int i = 0; i < customSongLen; i++) if (customSong[i] > 0) tocarSom(pinoBuzzer, customSong[i], 120);
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("EDITOR DE MUSICA"));
    display.setCursor(0, 22); display.print(F("Nota ")); display.print(notaAtualIdx + 1);
    display.print(F("/16: ")); display.print(customSong[notaAtualIdx]); display.print(F("Hz"));
    display.setCursor(0, 46); display.print(F("[A/8] Tocar | [B] Sair"));
    display.display(); delay(20);
  }
}

void menuJukebox() {
  const int totalItens = 36; // 35 musicas + 1 Editor de Musica
  const int visiveis = 4;
  int faixaSel = 0;
  int primeiroVisivel = 0;

  while (true) {
    int dir = lerDirecaoJoystick();
    if (dir == 2) { faixaSel = (faixaSel + 1) % totalItens; tocarSom(pinoBuzzer, 580, 20); esperarVoltarAoCentro(); }
    if (dir == 0) { faixaSel = (faixaSel - 1 + totalItens) % totalItens; tocarSom(pinoBuzzer, 640, 20); esperarVoltarAoCentro(); }
    if (dir == 1) { faixaSel = min(totalItens - 1, faixaSel + 4); tocarSom(pinoBuzzer, 700, 20); esperarVoltarAoCentro(); }
    if (dir == 3) { faixaSel = max(0, faixaSel - 4); tocarSom(pinoBuzzer, 500, 20); esperarVoltarAoCentro(); }
    if (botaoBPressionado()) {
      tocarSom(pinoBuzzer, 380, 40);
      while (botaoBPressionado()) delay(10);
      return;
    }

    if (faixaSel < primeiroVisivel) primeiroVisivel = faixaSel;
    if (faixaSel >= primeiroVisivel + visiveis) primeiroVisivel = faixaSel - visiveis + 1;

    if (botaoAPressionado() || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (faixaSel == 35) {
        jogarEditorDeMusica();
      } else {
        // Toca a musica selecionada da Jukebox (B para parar)
        const char* nomeM = (const char*)pgm_read_ptr(&jukeboxSongs[faixaSel].nome);
        uint8_t tempoM = pgm_read_byte(&jukeboxSongs[faixaSel].tempoMs);
        display.clearDisplay();
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 2); display.print(F("TOCANDO JUKEBOX:"));
        display.drawFastHLine(0, 12, 128, SSD1306_WHITE);
        display.setCursor(4, 26); display.print(nomeM);
        display.setCursor(16, 48); display.print(F("[B] Parar musica"));
        display.display();

        for (int rep = 0; rep < 2; rep++) {
          bool parou = false;
          for (int n = 0; n < 24; n++) {
            if (botaoBPressionado()) { parou = true; break; }
            uint16_t freq = pgm_read_word(&jukeboxSongs[faixaSel].notas[n]);
            if (somLigado && freq > 0) tone(pinoBuzzer, freq, max(30, (int)tempoM - 20));
            else noTone(pinoBuzzer);
            unsigned long tNota = millis();
            while (millis() - tNota < tempoM) {
              if (botaoBPressionado()) { parou = true; break; }
              delay(5);
            }
            if (parou) break;
          }
          if (parou) {
            noTone(pinoBuzzer);
            while (botaoBPressionado()) delay(10);
            break;
          }
        }
        noTone(pinoBuzzer);
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("JUKEBOX ")); display.print(faixaSel + 1); display.print(F("/36"));
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (int k = 0; k < visiveis; k++) {
      int idxM = primeiroVisivel + k;
      if (idxM >= totalItens) break;
      display.setCursor(2, 14 + k * 12);
      display.print(faixaSel == idxM ? F(">") : F(" "));
      if (idxM == 35) {
        display.print(F("Editor de Musica"));
      } else {
        const char* nomeM = (const char*)pgm_read_ptr(&jukeboxSongs[idxM].nome);
        display.print(nomeM);
      }
    }
    display.display();
    delay(20);
  }
}

void abrirJukeboxUndertale() {
  struct FaixaUT { const char* nome; uint8_t bossId; uint8_t faseMus; };
  static const FaixaUT faixas[18] = {
    {"Once Upon Time", 8, 0},
    {"Megalovania", 7, 0},
    {"Bonetrousle", 1, 1},
    {"Nyeh Heh Heh!", 1, 0},
    {"Hopes & Dreams", 6, 0},
    {"SAVE the World", 6, 1},
    {"His Theme", 6, 2},
    {"Death Glamour", 3, 1},
    {"Metal Crusher", 3, 0},
    {"Power of NEO", 3, 2},
    {"Spear Justice", 2, 0},
    {"True Hero", 2, 1},
    {"Bergentruckung", 4, 0},
    {"ASGORE", 4, 1},
    {"Best Nightmare", 5, 0},
    {"Finale", 5, 1},
    {"Heartache", 0, 0},
    {"Fallen Down", 0, 1}
  };
  int sel = 0, top = 0;
  while (true) {
    processarControleP2();
    int d = lerDirecaoJoystick();
    if (d == 2 || p2Baixo) { sel = (sel + 1) % 18; tocarSom(pinoBuzzer, 580, 20); esperarVoltarAoCentro(); }
    if (d == 0 || p2Cima) { sel = (sel + 17) % 18; tocarSom(pinoBuzzer, 640, 20); esperarVoltarAoCentro(); }
    if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); while (botaoBPressionado() || p2BotaoB) delay(10); return; }
    if (sel < top) top = sel;
    if (sel >= top + 4) top = sel - 3;

    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || p2BotaoA || botao8Pressionado()) delay(10);
      int passo = 0;
      unsigned long proxNota = millis();
      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 2); display.print(F("JUKEBOX UNDERTALE:"));
      display.drawFastHLine(0, 12, 128, SSD1306_WHITE);
      display.setCursor(6, 28); display.print(faixas[sel].nome);
      display.setCursor(16, 50); display.print(F("[B] Parar musica"));
      display.display();
      while (true) {
        processarControleP2();
        utAtualizarMusica(faixas[sel].bossId, faixas[sel].faseMus, passo, proxNota);
        if (botaoBPressionado() || p2BotaoB) {
          noTone(pinoBuzzer);
          while (botaoBPressionado() || p2BotaoB) delay(10);
          break;
        }
        delay(8);
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("JUKEBOX UNDERTALE"));
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    for (int k = 0; k < 4; k++) {
      int idx = top + k;
      if (idx >= 18) break;
      display.setCursor(2, 14 + k * 11);
      display.print(sel == idx ? F(">") : F(" "));
      display.print(faixas[idx].nome);
    }
    display.setCursor(0, 56); display.print(F("[A] Tocar  [B] Voltar"));
    display.display();
    delay(15);
  }
}

void abrirLojaItens() {
  int itemSelecionado = 0;
  int primeiroVisivel = 0;
  const int totalItens = 17;
  const int visiveis = 4;

  while (true) {
    processarControleP2();
    int direcao = lerDirecaoJoystick();
    if (direcao == 2 || p2Baixo) { itemSelecionado = (itemSelecionado + 1) % totalItens; tocarSom(pinoBuzzer, 560, 20); esperarVoltarAoCentro(); }
    if (direcao == 0 || p2Cima) { itemSelecionado = (itemSelecionado - 1 + totalItens) % totalItens; tocarSom(pinoBuzzer, 620, 20); esperarVoltarAoCentro(); }
    if (botaoBPressionado() || p2BotaoB) { tocarSom(pinoBuzzer, 380, 40); delay(200); return; }

    if (itemSelecionado < primeiroVisivel) primeiroVisivel = itemSelecionado;
    if (itemSelecionado >= primeiroVisivel + visiveis) primeiroVisivel = itemSelecionado - visiveis + 1;

    int precoDoom = 25 + upgDoom * 25;
    int precoUT = 30 + upgUndertale * 30;
    int precoBW = 25 + upgBedWars * 25;

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.print(F("LOJA | Coins: ")); display.print(boltCoins);
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (int k = 0; k < visiveis; k++) {
      int i = primeiroVisivel + k;
      if (i >= totalItens) break;
      display.setCursor(2, 14 + k * 12);
      display.print(itemSelecionado == i ? F(">") : F(" "));
      if (i == 0) { display.print(F("Jukebox ")); display.print(jukeboxDesbloqueada ? F("[OK]") : F("35c")); }
      else if (i == 1) { display.print(F("Juk.UT  ")); display.print(jukeboxUndertaleDesbloqueada ? F("[ABRIR]") : F("50c")); }
      else if (i == 2) { display.print(F("UpgDOOM L")); display.print(upgDoom); display.print(F(" ")); display.print(precoDoom); display.print(F("c")); }
      else if (i == 3) { display.print(F("UpgUT   L")); display.print(upgUndertale); display.print(F(" ")); display.print(precoUT); display.print(F("c")); }
      else if (i == 4) { display.print(F("UpgBW   L")); display.print(upgBedWars); display.print(F(" ")); display.print(precoBW); display.print(F("c")); }
      else if (i == 5) { display.print(F("TelaInv ")); display.print(temaInvertidoDesbloqueado ? (temaInvertidoAtivo ? F("[ON]") : F("[OFF]")) : F("45c")); }
      else if (i == 6) {
        display.print(F("Mira 3D "));
        if (!mira3DDesbloqueada) display.print(F("40c"));
        else if (mira3DSelecionada == 0) display.print(F("[+]"));
        else if (mira3DSelecionada == 1) display.print(F("[.]"));
        else display.print(F("[#]"));
      }
      else if (i == 7) { display.print(F("Skin @  ")); display.print(skinArrobaDesbloqueada ? (skinSelecionada == 1 ? F("[USO]") : F("[OK]")) : F("10c")); }
      else if (i == 8) { display.print(F("Skin #  ")); display.print(skinJogoDaVelhaDesbloqueada ? (skinSelecionada == 2 ? F("[USO]") : F("[OK]")) : F("20c")); }
      else if (i == 9) { display.print(F("Skin *  ")); display.print(skinEstrelaDesbloqueada ? (skinSelecionada == 3 ? F("[USO]") : F("[OK]")) : F("30c")); }
      else if (i == 10) { display.print(F("Skin 3x3 ")); display.print(skinBloco3x3Desbloqueada ? (skinSelecionada == 4 ? F("[USO]") : F("[OK]")) : F("50c")); }
      else if (i == 11) { display.print(F("Skin >  ")); display.print(skinSetaDesbloqueada ? (skinSelecionada == 5 ? F("[USO]") : F("[OK]")) : F("40c")); }
      else if (i == 12) { display.print(F("Skin X  ")); display.print(skinXDesbloqueada ? (skinSelecionada == 6 ? F("[USO]") : F("[OK]")) : F("60c")); }
      else if (i == 13) { display.print(F("InimigoEd ")); display.print(itemInimigoEditorDesbloqueado ? F("[OK]") : F("15c")); }
      else if (i == 14) { display.print(F("Som Retro ")); display.print(somRetroExtraDesbloqueado ? F("[OK]") : F("90c")); }
      else if (i == 15) { display.print(F("+3 Mapas  ")); display.print(limiteMapasAtivo >= 12 ? F("[MAX]") : F("120c")); }
      else if (i == 16) { display.print(F("Voltar")); }
    }
    display.display();

    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || p2BotaoA || botao8Pressionado()) delay(10);
      if (itemSelecionado == 0 && !jukeboxDesbloqueada && boltCoins >= 35) { boltCoins -= 35; jukeboxDesbloqueada = true; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 80); }
      else if (itemSelecionado == 1) {
        if (!jukeboxUndertaleDesbloqueada && boltCoins >= 50) { boltCoins -= 50; jukeboxUndertaleDesbloqueada = true; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1100, 80); }
        else if (jukeboxUndertaleDesbloqueada) { abrirJukeboxUndertale(); }
      }
      else if (itemSelecionado == 2 && upgDoom < 50 && boltCoins >= precoDoom) { boltCoins -= precoDoom; upgDoom++; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1150, 80); }
      else if (itemSelecionado == 3 && upgUndertale < 50 && boltCoins >= precoUT) { boltCoins -= precoUT; upgUndertale++; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1150, 80); }
      else if (itemSelecionado == 4 && upgBedWars < 50 && boltCoins >= precoBW) { boltCoins -= precoBW; upgBedWars++; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1150, 80); }
      else if (itemSelecionado == 5) {
        if (!temaInvertidoDesbloqueado && boltCoins >= 45) { boltCoins -= 45; temaInvertidoDesbloqueado = true; temaInvertidoAtivo = true; display.invertDisplay(true); salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 80); }
        else if (temaInvertidoDesbloqueado) { temaInvertidoAtivo = !temaInvertidoAtivo; display.invertDisplay(temaInvertidoAtivo); salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); }
      }
      else if (itemSelecionado == 6) {
        if (!mira3DDesbloqueada && boltCoins >= 40) { boltCoins -= 40; mira3DDesbloqueada = true; mira3DSelecionada = 1; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 80); }
        else if (mira3DDesbloqueada) { mira3DSelecionada = (mira3DSelecionada + 1) % 3; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); }
      }
      else if (itemSelecionado == 7) { if (!skinArrobaDesbloqueada && boltCoins >= 10) { boltCoins -= 10; skinArrobaDesbloqueada = true; skinSelecionada = 1; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); } else if (skinArrobaDesbloqueada) { skinSelecionada = (skinSelecionada == 1) ? 0 : 1; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); } }
      else if (itemSelecionado == 8) { if (!skinJogoDaVelhaDesbloqueada && boltCoins >= 20) { boltCoins -= 20; skinJogoDaVelhaDesbloqueada = true; skinSelecionada = 2; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); } else if (skinJogoDaVelhaDesbloqueada) { skinSelecionada = (skinSelecionada == 2) ? 0 : 2; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); } }
      else if (itemSelecionado == 9) { if (!skinEstrelaDesbloqueada && boltCoins >= 30) { boltCoins -= 30; skinEstrelaDesbloqueada = true; skinSelecionada = 3; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); } else if (skinEstrelaDesbloqueada) { skinSelecionada = (skinSelecionada == 3) ? 0 : 3; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); } }
      else if (itemSelecionado == 10) { if (!skinBloco3x3Desbloqueada && boltCoins >= 50) { boltCoins -= 50; skinBloco3x3Desbloqueada = true; skinSelecionada = 4; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); } else if (skinBloco3x3Desbloqueada) { skinSelecionada = (skinSelecionada == 4) ? 0 : 4; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); } }
      else if (itemSelecionado == 11) { if (!skinSetaDesbloqueada && boltCoins >= 40) { boltCoins -= 40; skinSetaDesbloqueada = true; skinSelecionada = 5; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); } else if (skinSetaDesbloqueada) { skinSelecionada = (skinSelecionada == 5) ? 0 : 5; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); } }
      else if (itemSelecionado == 12) { if (!skinXDesbloqueada && boltCoins >= 60) { boltCoins -= 60; skinXDesbloqueada = true; skinSelecionada = 6; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); } else if (skinXDesbloqueada) { skinSelecionada = (skinSelecionada == 6) ? 0 : 6; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); } }
      else if (itemSelecionado == 13 && !itemInimigoEditorDesbloqueado && boltCoins >= 15) { boltCoins -= 15; itemInimigoEditorDesbloqueado = true; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); }
      else if (itemSelecionado == 14 && !somRetroExtraDesbloqueado && boltCoins >= 90) { boltCoins -= 90; somRetroExtraDesbloqueado = true; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); }
      else if (itemSelecionado == 15 && limiteMapasAtivo < 12 && boltCoins >= 120) { boltCoins -= 120; limiteMapasAtivo = min(12, limiteMapasAtivo + 3); salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 1000, 70); }
      else if (itemSelecionado == 16) { tocarSom(pinoBuzzer, 380, 40); return; }
    }
    delay(10);
  }
}

void confirmarResetEEPROM() {
  int confirmacao = 0;
  while (true) {
    int direcao = lerDirecaoJoystick();
    if (direcao == 3 || direcao == 1 || p2Esq || p2Dir || botao8Pressionado()) {
      confirmacao = 1 - confirmacao; tocarSom(pinoBuzzer, 550, 25); esperarVoltarAoCentro(); while (botao8Pressionado()) delay(10);
    }
    if (botaoBPressionado()) { tocarSom(pinoBuzzer, 380, 40); while (botaoBPressionado()) delay(10); return; }
    if (botaoAPressionado() || p2BotaoA) {
      while (botaoAPressionado()) delay(10);
      if (confirmacao == 1) { tocarSom(pinoBuzzer, 220, 180); formatarEEPROM(); }
      else tocarSom(pinoBuzzer, 500, 40);
      return;
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(8, 2); display.print(F("RESETAR EEPROM?"));
    display.setCursor(6, 22); display.print(F("Apaga coins e mapas!"));
    display.setCursor(16, 44); display.print(confirmacao == 0 ? F("> [NAO]") : F("  [NAO]"));
    display.setCursor(74, 44); display.print(confirmacao == 1 ? F("> [SIM]") : F("  [SIM]"));
    display.display(); delay(20);
  }
}

// Teclado virtual na tela OLED para digitar senha do Wi-Fi
bool digitarTextoOLED(const char* titulo, String &saida) {
  const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789@#_-.*! ";
  const int numChars = strlen(chars);
  // 2 opcoes extras no final: numChars = [DEL], numChars+1 = [OK]
  const int totalOpts = numChars + 2;
  const int cols = 10;
  int sel = 0;

  while (true) {
    int dir = lerDirecaoJoystick();
    if (dir == 1) { sel = (sel + 1) % totalOpts; tocarSom(pinoBuzzer, 560, 15); esperarVoltarAoCentro(); }
    if (dir == 3) { sel = (sel - 1 + totalOpts) % totalOpts; tocarSom(pinoBuzzer, 500, 15); esperarVoltarAoCentro(); }
    if (dir == 2) { sel = (sel + cols) % totalOpts; tocarSom(pinoBuzzer, 540, 15); esperarVoltarAoCentro(); }
    if (dir == 0) { sel = (sel - cols + totalOpts) % totalOpts; tocarSom(pinoBuzzer, 600, 15); esperarVoltarAoCentro(); }

    if (botaoBPressionado()) {
      tocarSom(pinoBuzzer, 360, 40);
      while (botaoBPressionado()) delay(10);
      return false;
    }

    if (botao8Pressionado()) {
      while (botao8Pressionado()) delay(10);
      if (saida.length() > 0) {
        saida.remove(saida.length() - 1);
        tocarSom(pinoBuzzer, 400, 25);
      }
    }

    if (botaoAPressionado() || p2BotaoA) {
      while (botaoAPressionado() || p2BotaoA) delay(10);
      if (sel == numChars) {
        if (saida.length() > 0) saida.remove(saida.length() - 1);
        tocarSom(pinoBuzzer, 400, 25);
      } else if (sel == numChars + 1) {
        tocarSom(pinoBuzzer, 920, 60);
        return true;
      } else if (saida.length() < 32) {
        saida += chars[sel];
        tocarSom(pinoBuzzer, 780, 20);
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(titulo);
    display.setCursor(0, 10);
    display.print(F(">"));
    if (saida.length() > 19) display.print(saida.substring(saida.length() - 19));
    else display.print(saida);
    display.print(F("_"));
    display.drawFastHLine(0, 19, 128, SSD1306_WHITE);

    int rowSel = sel / cols;
    int firstRow = max(0, rowSel - 1);
    for (int r = 0; r < 3; r++) {
      int curRow = firstRow + r;
      for (int c = 0; c < cols; c++) {
        int idx = curRow * cols + c;
        if (idx >= totalOpts) break;
        int x = 2 + c * 12;
        int y = 23 + r * 11;
        if (idx == sel) {
          display.fillRect(x - 1, y - 1, (idx >= numChars ? 18 : 9), 9, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(x, y);
        if (idx == numChars) display.print(F("DL"));
        else if (idx == numChars + 1) display.print(F("OK"));
        else display.write(chars[idx]);
      }
    }
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 56); display.print(F("A:Add 8:Apag B:Sair"));
    display.display();
    delay(20);
  }
}

void verificarEAtualizarGitHub() {
  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(4, 14); display.print(F("VERIFICANDO GITHUB..."));
  display.setCursor(4, 28); display.print(F("Atual: ")); display.print(F(BOLT_VERSAO));
  display.setCursor(4, 46); display.print(F("Aguarde..."));
  display.display();

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  String verUrlNoCache = String(GITHUB_VER_URL) + "?t=" + String(millis());
  if (!http.begin(client, verUrlNoCache)) {
    display.clearDisplay();
    display.setCursor(4, 22); display.print(F("Erro ao abrir GitHub"));
    display.setCursor(4, 36); display.print(F("Abrindo OTA manual..."));
    display.display();
    delay(1200);
    return;
  }

  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    http.end();
    display.clearDisplay();
    display.setCursor(4, 18); display.print(F("GitHub HTTP ")); display.print(httpCode);
    display.setCursor(4, 34); display.print(F("Abrindo OTA manual..."));
    display.display();
    delay(1300);
    return;
  }

  String novaVer = http.getString();
  http.end();
  novaVer.trim();

  int numAtual = String(BOLT_VERSAO).substring(1).toInt();
  int numNova = (novaVer.length() > 1 && (novaVer[0] == 'v' || novaVer[0] == 'V')) ? novaVer.substring(1).toInt() : 0;
  if (novaVer.length() == 0 || novaVer == String(BOLT_VERSAO) || (numNova > 0 && numNova <= numAtual)) {
    display.clearDisplay();
    display.setCursor(6, 16); display.print(F("JA ESTA ATUALIZADO!"));
    display.setCursor(6, 30); display.print(F("Versao: ")); display.print(F(BOLT_VERSAO));
    display.setCursor(6, 46); display.print(F("Abrindo OTA manual..."));
    display.display();
    tocarSom(pinoBuzzer, 1100, 70);
    delay(1500);
    return;
  }

  // Nova versao encontrada! Baixar latest.bin automaticamente
  display.clearDisplay();
  display.setCursor(4, 10); display.print(F("NOVA VERSAO: ")); display.print(novaVer);
  display.setCursor(4, 24); display.print(F("BAIXANDO DO GITHUB..."));
  display.setCursor(4, 40); display.print(F("NAO DESLIGUE!"));
  display.display();
  tocarSom(pinoBuzzer, 880, 60); tocarSom(pinoBuzzer, 1320, 80);

  if (!http.begin(client, GITHUB_BIN_URL)) {
    display.clearDisplay();
    display.setCursor(4, 24); display.print(F("Falha no link .bin"));
    display.display(); delay(1400);
    return;
  }

  httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    http.end();
    display.clearDisplay();
    display.setCursor(4, 20); display.print(F("Erro .bin HTTP ")); display.print(httpCode);
    display.display(); delay(1500);
    return;
  }

  int totalLen = http.getSize();
  bool canBegin = Update.begin(totalLen > 0 ? totalLen : UPDATE_SIZE_UNKNOWN);
  if (!canBegin) {
    http.end();
    display.clearDisplay();
    display.setCursor(4, 24); display.print(F("Sem espaco p/ OTA!"));
    display.display(); delay(1500);
    return;
  }

  WiFiClient* stream = http.getStreamPtr();
  uint8_t buf[1024];
  size_t escrito = 0;
  int ultPct = -1;
  unsigned long semDados = millis();

  while (http.connected() && (totalLen <= 0 || (int)escrito < totalLen)) {
    size_t disp = stream->available();
    if (disp > 0) {
      int lido = stream->readBytes(buf, min(disp, sizeof(buf)));
      if (lido > 0) {
        Update.write(buf, lido);
        escrito += lido;
        semDados = millis();
        if (totalLen > 0) {
          int pct = (int)((escrito * 100UL) / (size_t)totalLen);
          if (pct != ultPct && (pct % 5 == 0 || pct == 100)) {
            ultPct = pct;
            display.clearDisplay();
            display.setCursor(4, 8);  display.print(F("ATUALIZANDO ")); display.print(novaVer);
            display.drawRect(8, 26, 112, 12, SSD1306_WHITE);
            display.fillRect(10, 28, (pct * 108) / 100, 8, SSD1306_WHITE);
            display.setCursor(52, 44); display.print(pct); display.print(F("%"));
            display.display();
          }
        }
      }
    } else {
      if (millis() - semDados > 10000) break;
      delay(5);
    }
  }
  http.end();

  if (Update.end(true)) {
    display.clearDisplay();
    display.setCursor(14, 18); display.print(F("ATUALIZADO!"));
    display.setCursor(14, 34); display.print(F("REINICIANDO..."));
    display.display();
    tocarSom(pinoBuzzer, 1000, 100); tocarSom(pinoBuzzer, 1400, 150);
    delay(700);
    ESP.restart();
  } else {
    display.clearDisplay();
    display.setCursor(4, 22); display.print(F("ERRO AO GRAVAR OTA!"));
    display.setCursor(4, 36); display.print(F("Abrindo OTA manual..."));
    display.display();
    delay(1500);
  }
}

void carregarBancoWifi(BancoWifiEEPROM &banco) {
  EEPROM.get(EEPROM_ADDR_WIFI, banco);
  if (banco.magic != EEPROM_WIFI_MAGIC || banco.qtd > MAX_WIFI_SALVOS) {
    memset(&banco, 0, sizeof(banco));
    banco.magic = EEPROM_WIFI_MAGIC;
    banco.qtd = 0;
  }
}

void salvarRedeWifiEEPROM(const String &ssid, const String &senha) {
  if (ssid.length() == 0) return;
  BancoWifiEEPROM banco;
  carregarBancoWifi(banco);

  // Se ja existe, atualiza a senha
  for (int i = 0; i < banco.qtd; i++) {
    if (ssid.equals(banco.redes[i].ssid)) {
      strncpy(banco.redes[i].senha, senha.c_str(), 64);
      banco.redes[i].senha[64] = '\0';
      EEPROM.put(EEPROM_ADDR_WIFI, banco);
      EEPROM.commit();
      return;
    }
  }

  // Se esta cheio, desloca para manter as mais recentes
  int idx = banco.qtd;
  if (idx >= MAX_WIFI_SALVOS) {
    for (int i = 0; i < MAX_WIFI_SALVOS - 1; i++) banco.redes[i] = banco.redes[i + 1];
    idx = MAX_WIFI_SALVOS - 1;
  } else {
    banco.qtd++;
  }
  strncpy(banco.redes[idx].ssid, ssid.c_str(), 32);
  banco.redes[idx].ssid[32] = '\0';
  strncpy(banco.redes[idx].senha, senha.c_str(), 64);
  banco.redes[idx].senha[64] = '\0';
  EEPROM.put(EEPROM_ADDR_WIFI, banco);
  EEPROM.commit();
}

bool buscarSenhaSalvaEEPROM(const String &ssid, String &senhaOut) {
  BancoWifiEEPROM banco;
  carregarBancoWifi(banco);
  for (int i = 0; i < banco.qtd; i++) {
    if (ssid.equals(banco.redes[i].ssid)) {
      senhaOut = String(banco.redes[i].senha);
      return true;
    }
  }
  return false;
}

void modoAtualizarWiFi() {
  pararMusicaFundo();

  String ssidEscolhido = "";
  String senhaEscolhida = "";
  bool usarModoAP = false;
  bool conectou = false;
  IPAddress ip;

  // 1. Escaneia redes disponiveis imediatamente
  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 26); display.print(F("BUSCANDO REDES..."));
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  int n = WiFi.scanNetworks();

  // 2. Verifica se alguma rede encontrada ja esta salva na EEPROM
  if (n > 0) {
    for (int i = 0; i < n; i++) {
      String s = WiFi.SSID(i);
      String p = "";
      if (buscarSenhaSalvaEEPROM(s, p)) {
        ssidEscolhido = s;
        senhaEscolhida = p;
        display.clearDisplay();
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(4, 10); display.print(F("REDE SALVA ACHADA!"));
        display.setCursor(4, 24); display.print(ssidEscolhido);
        display.setCursor(4, 44); display.print(F("Conectando... [B]Sair"));
        display.display();

        WiFi.begin(ssidEscolhido.c_str(), senhaEscolhida.c_str());
        unsigned long tIni = millis();
        while (millis() - tIni < 10000) {
          if (WiFi.status() == WL_CONNECTED) { conectou = true; break; }
          if (botaoBPressionado() || p2BotaoB) {
            while (botaoBPressionado() || p2BotaoB) delay(10);
            break;
          }
          delay(100);
        }
        if (conectou) break;
        WiFi.disconnect(true);
      }
    }
  }

  // 3. Se nao conectou automaticamente em nenhuma rede salva, mostra as redes disponiveis
  if (!conectou) {
    int totalOp = (n > 0 ? n : 0) + 1; // redes encontradas + Modo AP (Direto) no final
    int selRede = 0, primVis = 0;
    bool escolheu = false;

    while (true) {
      processarControleP2();
      int d2 = lerDirecaoJoystick();
      if (d2 == 2 || p2Baixo) { selRede = (selRede + 1) % totalOp; tocarSom(pinoBuzzer, 560, 15); esperarVoltarAoCentro(); }
      if (d2 == 0 || p2Cima) { selRede = (selRede - 1 + totalOp) % totalOp; tocarSom(pinoBuzzer, 620, 15); esperarVoltarAoCentro(); }
      if (botaoBPressionado() || p2BotaoB) {
        tocarSom(pinoBuzzer, 380, 40);
        while (botaoBPressionado() || p2BotaoB) delay(10);
        WiFi.scanDelete();
        WiFi.mode(WIFI_OFF);
        return;
      }
      if (selRede < primVis) primVis = selRede;
      if (selRede >= primVis + 4) primVis = selRede - 3;

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0); display.print(F("REDES (")); display.print(n > 0 ? n : 0); display.print(F(") [B]Volta"));
      display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
      for (int k = 0; k < 4; k++) {
        int rIdx = primVis + k;
        if (rIdx >= totalOp) break;
        display.setCursor(2, 13 + k * 12);
        display.print(selRede == rIdx ? F(">") : F(" "));
        if (rIdx == totalOp - 1) {
          display.print(F("Modo AP (Direto)"));
        } else {
          String nm = WiFi.SSID(rIdx);
          if (nm.length() > 17) nm = nm.substring(0, 17);
          display.print(nm);
        }
      }
      display.display();

      if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
        while (botaoAPressionado() || botao8Pressionado() || p2BotaoA) delay(10);
        tocarSom(pinoBuzzer, 860, 45);
        if (selRede == totalOp - 1) {
          usarModoAP = true;
          escolheu = true;
        } else {
          ssidEscolhido = WiFi.SSID(selRede);
          senhaEscolhida = "";
          if (digitarTextoOLED("SENHA DO WI-FI:", senhaEscolhida)) {
            escolheu = true;
          }
        }
        break;
      }
      delay(20);
    }
    WiFi.scanDelete();
    if (!escolheu) {
      WiFi.mode(WIFI_OFF);
      return;
    }
  } else {
    WiFi.scanDelete();
  }

  // 4. Conecta (se ainda nao estiver conectado) e salva na EEPROM ao conectar
  if (usarModoAP) {
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 24); display.print(F("LIGANDO MODO AP..."));
    display.display();
    WiFi.mode(WIFI_AP);
    WiFi.softAP("BoltConsole_OTA", "12345678");
    ip = WiFi.softAPIP();
  } else {
    if (!conectou) {
      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(4, 16); display.print(F("CONECTANDO EM:"));
      display.setCursor(4, 28); display.print(ssidEscolhido);
      display.setCursor(4, 46); display.print(F("[B] Cancelar"));
      display.display();

      WiFi.mode(WIFI_STA);
      WiFi.begin(ssidEscolhido.c_str(), senhaEscolhida.c_str());
      unsigned long tIni = millis();
      while (millis() - tIni < 12000) {
        if (WiFi.status() == WL_CONNECTED) { conectou = true; break; }
        if (botaoBPressionado() || p2BotaoB) {
          while (botaoBPressionado() || p2BotaoB) delay(10);
          break;
        }
        delay(100);
      }
      if (!conectou) {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        display.clearDisplay();
        display.setCursor(8, 22); display.print(F("FALHA AO CONECTAR!"));
        display.setCursor(8, 36); display.print(F("Verifique a senha."));
        display.display();
        tocarSom(pinoBuzzer, 200, 250);
        delay(1400);
        return;
      }
      // Conectou com sucesso -> salva nome da rede e senha na EEPROM!
      salvarRedeWifiEEPROM(ssidEscolhido, senhaEscolhida);
    }
    ip = WiFi.localIP();
    tocarSom(pinoBuzzer, 1000, 80);
    tocarSom(pinoBuzzer, 1320, 100);
    verificarEAtualizarGitHub();
  }

  WebServer server(80);
  bool atualizou = false;

  const char* htmlPagina =
    "<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Bolt Console OTA</title>"
    "<style>body{font-family:sans-serif;background:#111;color:#fff;text-align:center;padding:30px}"
    "form{background:#222;padding:20px;border-radius:10px;display:inline-block}"
    "input[type=submit]{background:#0a84ff;color:#fff;border:none;padding:10px 20px;border-radius:6px;font-size:16px;margin-top:12px;cursor:pointer}</style>"
    "</head><body><h2>Bolt Console - Atualizar Wi-Fi</h2>"
    "<form method='POST' action='/update' enctype='multipart/form-data'>"
    "<p>Selecione o arquivo <b>.bin</b> exportado do Arduino IDE:</p>"
    "<input type='file' name='update' accept='.bin' required><br>"
    "<input type='submit' value='Atualizar Console'></form></body></html>";

  server.on("/", HTTP_GET, [&]() {
    server.send(200, "text/html", htmlPagina);
  });

  server.on("/update", HTTP_POST, [&]() {
    bool ok = !Update.hasError();
    server.send(200, "text/plain", ok ? "OK! Reiniciando Bolt Console..." : "ERRO na atualizacao!");
    if (ok) atualizou = true;
  }, [&]() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(8, 22); display.print(F("RECEBENDO .BIN..."));
      display.setCursor(8, 38); display.print(F("NAO DESLIGUE!"));
      display.display();
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      Update.write(upload.buf, upload.currentSize);
    } else if (upload.status == UPLOAD_FILE_END) {
      Update.end(true);
    }
  });

  server.begin();

  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);  display.print(F("WI-FI CONECTADO!"));
  display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
  display.setCursor(0, 14); display.print(F("Rede: ")); display.print(usarModoAP ? "BoltConsole_OTA" : ssidEscolhido.c_str());
  if (usarModoAP) {
    display.setCursor(0, 25); display.print(F("Senha: 12345678"));
  } else {
    display.setCursor(0, 25); display.print(F("Abra no navegador:"));
  }
  display.setCursor(0, 37); display.print(F("http://")); display.print(ip);
  display.setCursor(0, 54); display.print(F("[B] Desconectar/Sair"));
  display.display();

  while (true) {
    server.handleClient();
    if (atualizou) {
      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(14, 20); display.print(F("ATUALIZADO!"));
      display.setCursor(10, 36); display.print(F("REINICIANDO..."));
      display.display();
      tocarSom(pinoBuzzer, 1000, 100);
      tocarSom(pinoBuzzer, 1400, 150);
      delay(600);
      ESP.restart();
    }
    if (botaoBPressionado()) {
      while (botaoBPressionado()) delay(10);
      tocarSom(pinoBuzzer, 380, 50);
      break;
    }
    delay(5);
  }

  server.stop();
  if (usarModoAP) WiFi.softAPdisconnect(true);
  else WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void configurarControleIR() {
  pararMusicaFundo();

  // Esquece completamente o controle P2 antigo (RAM + EEPROM) logo ao entrar
  irCima = irBaixo = irEsq = irDir = irBotaoA = irBotaoB = irBotao8 = 0;
  irBotao1 = irBotao2 = irBotao3 = irBotao4 = 0;
  irUltimoCodigo = 0;
  irAtivoDir = false;
  irAtivoAcao = false;
  p2Cima = p2Baixo = p2Esq = p2Dir = p2BotaoA = p2BotaoB = p2Botao8 = false;
  p2Botao1 = p2Botao2 = p2Botao3 = p2Botao4 = false;
  salvarDadosSistemaEEPROM();

  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20); display.print(F("CONTROLE ANTIGO"));
  display.setCursor(28, 34); display.print(F("APAGADO!"));
  display.display();
  tocarSom(pinoBuzzer, 520, 70);
  delay(700);

  const char* nomesPasso[11] = {"CIMA", "BAIXO", "ESQUERDA", "DIREITA", "BOTAO A", "BOTAO B", "BOTAO 8", "TECLA 1", "TECLA 2", "TECLA 3", "TECLA 4"};
  uint32_t* destinos[11] = {&irCima, &irBaixo, &irEsq, &irDir, &irBotaoA, &irBotaoB, &irBotao8, &irBotao1, &irBotao2, &irBotao3, &irBotao4};

  for (int i = 0; i < 11; i++) {
    // Limpa qualquer sinal antigo no buffer
    while (IrReceiver.decode()) { IrReceiver.resume(); delay(10); }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("CONTROLE TV (P2)"));
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    display.setCursor(0, 16); display.print(F("Aperte no controle:"));
    display.setTextSize(2);
    display.setCursor(4, 30); display.print(nomesPasso[i]);
    display.setTextSize(1);
    display.setCursor(0, 54); display.print(F("[B] Cancelar"));
    display.display();

    while (true) {
      if (digitalRead(PINO_BOTAO_SAIR) == LOW) {
        tocarSom(pinoBuzzer, 360, 50);
        while (digitalRead(PINO_BOTAO_SAIR) == LOW) delay(10);
        if (i >= 7) { salvarDadosSistemaEEPROM(); }
        return;
      }
      if (IrReceiver.decode()) {
        uint32_t cod = obterCodigoIRNormalizado();
        bool ehRepeat = (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) != 0;
        IrReceiver.resume();
        if (!ehRepeat && cod != 0) {
          *destinos[i] = cod;
          tocarSom(pinoBuzzer, 980, 60);
          display.clearDisplay();
          display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
          display.setCursor(20, 26); display.print(nomesPasso[i]); display.print(F(" OK!"));
          display.display();
          delay(450);
          break;
        }
      }
      delay(15);
    }
  }

  salvarDadosSistemaEEPROM();
  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20); display.print(F("CONTROLE SALVO!"));
  display.setCursor(8, 36); display.print(F("Pronto pro 2P!"));
  display.display();
  tocarSom(pinoBuzzer, 1100, 80);
  tocarSom(pinoBuzzer, 1400, 120);
  delay(1100);
}

void rodarMenuConfiguracoes() {
  int opcaoConfig = 0, primeiroVisivel = 0;
  const int totalOpcoes = 8, visiveis = 4;
  while (true) {
    int direcao = lerDirecaoJoystick();
    if (direcao == 2) { opcaoConfig = (opcaoConfig + 1) % totalOpcoes; tocarSom(pinoBuzzer, 560, 20); esperarVoltarAoCentro(); }
    if (direcao == 0) { opcaoConfig = (opcaoConfig - 1 + totalOpcoes) % totalOpcoes; tocarSom(pinoBuzzer, 620, 20); esperarVoltarAoCentro(); }
    if (botaoBPressionado()) { tocarSom(pinoBuzzer, 380, 40); delay(200); return; }

    if (opcaoConfig < primeiroVisivel) primeiroVisivel = opcaoConfig;
    if (opcaoConfig >= primeiroVisivel + visiveis) primeiroVisivel = opcaoConfig - visiveis + 1;

    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 1); display.print(F("AJUSTES DO SISTEMA"));
    for (int k = 0; k < visiveis; k++) {
      int i = primeiroVisivel + k;
      if (i >= totalOpcoes) break;
      display.setCursor(4, 16 + (k * 12));
      display.print(opcaoConfig == i ? F("> ") : F("  "));
      if (i == 0) { display.print(F("Som: ")); display.print(somLigado ? F("ON") : F("OFF")); }
      else if (i == 1) { display.print(F("Inv. X: ")); display.print(inverterEixoX ? F("SIM") : F("NAO")); }
      else if (i == 2) { display.print(F("Norm. Y: ")); display.print(inverterEixoY ? F("SIM") : F("NAO")); }
      else if (i == 3) display.print(F("Atualizar Wi-Fi"));
      else if (i == 4) display.print(F("Controle IR (P2)"));
      else if (i == 5) { display.print(F("Principal: ")); display.print(controlePrincipalP2 ? F("P2 (TV)") : F("P1")); }
      else if (i == 6) display.print(F("Resetar EEPROM"));
      else if (i == 7) display.print(F("Voltar"));
    }
    display.display();

    if (botaoAPressionado() || p2BotaoA) {
      delay(150); while (botaoAPressionado()) delay(10);
      if (opcaoConfig == 0) { somLigado = !somLigado; salvarDadosSistemaEEPROM(); if (somLigado) tocarSom(pinoBuzzer, 880, 60); }
      else if (opcaoConfig == 1) { inverterEixoX = !inverterEixoX; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); }
      else if (opcaoConfig == 2) { inverterEixoY = !inverterEixoY; salvarDadosSistemaEEPROM(); tocarSom(pinoBuzzer, 760, 40); }
      else if (opcaoConfig == 3) { tocarSom(pinoBuzzer, 820, 40); modoAtualizarWiFi(); }
      else if (opcaoConfig == 4) { tocarSom(pinoBuzzer, 820, 40); configurarControleIR(); }
      else if (opcaoConfig == 5) { controlePrincipalP2 = !controlePrincipalP2; tocarSom(pinoBuzzer, 860, 40); salvarDadosSistemaEEPROM(); }
      else if (opcaoConfig == 6) { tocarSom(pinoBuzzer, 640, 40); confirmarResetEEPROM(); }
      else if (opcaoConfig == 7) { tocarSom(pinoBuzzer, 380, 40); return; }
    }
    delay(10);
  }
}

void rodarMenuNaTela() {
  pararMusicaFundo();
  emSubmenu = false;
  categoriaSelecionada = 0;
  submenuSelecionado = 0;

  // Sequencia secreta: Cima(0), Cima(0), Baixo(2), Baixo(2), Esq(3), Dir(1), Botao 8
  const int seqSecreta[7] = {0, 0, 2, 2, 3, 1, 8};
  int seqPos = 0;

  while (true) {
    verificarInatividade();
    processarControleP2();

    int direcao = lerDirecaoJoystick();
    if (!emSubmenu) {
      // Atalho rapido nos primeiros 5s apos ligar: apertar B desativa o som
      if (millis() - tempoBoot <= 5000 && botaoBPressionado()) {
        while (botaoBPressionado()) delay(10);
        somLigado = false;
        noTone(pinoBuzzer);
        salvarDadosSistemaEEPROM();
        display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(16, 26); display.print(F("SOM DESATIVADO!"));
        display.display();
        delay(650);
        continue;
      }

      // Verifica entrada da sequencia secreta
      if (direcao != -1) {
        if (direcao == seqSecreta[seqPos]) seqPos++;
        else seqPos = (direcao == seqSecreta[0]) ? 1 : 0;
      }
      if (seqPos == 6 && botao8Pressionado()) {
        while (botao8Pressionado()) delay(10);
        seqPos = 0;
        tocarMusicaSecreta();
        display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        if (!codigoSecretoUsado) {
          codigoSecretoUsado = true;
          boltCoins += 15;
          salvarDadosSistemaEEPROM();
          display.setCursor(10, 18); display.print(F("CODIGO SECRETO!"));
          display.setCursor(14, 36); display.print(F("+15 BOLT COINS!"));
        } else {
          display.setCursor(10, 26); display.print(F("MUSICA SECRETA!"));
        }
        display.display();
        delay(1400);
        continue;
      }

      if (direcao == 1) { categoriaSelecionada = (categoriaSelecionada + 1) % 7; tocarSom(pinoBuzzer, 660, 25); esperarVoltarAoCentro(); }
      if (direcao == 3) { categoriaSelecionada = (categoriaSelecionada - 1 + 7) % 7; tocarSom(pinoBuzzer, 540, 25); esperarVoltarAoCentro(); }
      if (direcao == 0 || direcao == 2) { esperarVoltarAoCentro(); }

      if (!telaDesligadaPorInatividade) {
        display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 2); display.print(F("LV:")); display.print(playerLevel);
        display.print(F(" | Coins:")); display.print(boltCoins);
        display.drawFastHLine(0, 12, 128, SSD1306_WHITE);
        display.setTextSize(2); display.setCursor(0, 24);
        const char* cats[7] = {"> ACAO", "> LOGICA", "> MAPAS", "> ARMAZ.", "> LOJA", "> AJUSTES", "> YOUTUBE"};
        display.print(cats[categoriaSelecionada]);
        display.setTextSize(1);
        if (millis() - tempoBoot <= 5000 && somLigado) {
          display.setCursor(14, 54); display.print(F("[B] Mudo rapido"));
        } else {
          int xpNec = playerLevel * 50;
          int barW = constrain((playerXP * 72) / max(1, xpNec), 0, 72);
          display.setCursor(0, 54); display.print(F("XP"));
          display.drawRect(16, 55, 74, 7, SSD1306_WHITE);
          if (barW > 0) display.fillRect(17, 56, barW, 5, SSD1306_WHITE);
          display.setCursor(93, 54); display.print(playerXP); display.print(F("/")); display.print(xpNec);
        }
        display.display();
      }

      if (botaoAPressionado() || p2BotaoA || (botao8Pressionado() && seqPos != 6)) {
        acordarTelaSeDormindo();
        tocarSom(pinoBuzzer, 880, 50);
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        if (categoriaSelecionada == 4) abrirLojaItens();
        else if (categoriaSelecionada == 5) rodarMenuConfiguracoes();
        else if (categoriaSelecionada == 6) abrirMiniYouTube();
        else { emSubmenu = true; submenuSelecionado = 0; }
      }
    } else {
      int limiteMax = 32;
      if (categoriaSelecionada == 1) limiteMax = jukeboxDesbloqueada ? 19 : 18;
      else if (categoriaSelecionada == 2) limiteMax = limiteMapasAtivo - 1;
      else if (categoriaSelecionada == 3) limiteMax = limiteMapasAtivo - 1;

      if (direcao == 1) { submenuSelecionado = (submenuSelecionado + 1) % (limiteMax + 1); tocarSom(pinoBuzzer, 720, 20); esperarVoltarAoCentro(); }
      if (direcao == 3) { submenuSelecionado = (submenuSelecionado - 1 + (limiteMax + 1)) % (limiteMax + 1); tocarSom(pinoBuzzer, 600, 20); esperarVoltarAoCentro(); }
      if (botaoBPressionado()) { tocarSom(pinoBuzzer, 380, 45); delay(200); emSubmenu = false; continue; }

      if (direcao == 2) {
        tocarSom(pinoBuzzer, 820, 30);
        esperarVoltarAoCentro();
        if (categoriaSelecionada == 0) mostrarTutorialComScroll(tutoriaisAcao[submenuSelecionado].nome, tutoriaisAcao[submenuSelecionado].explicacao);
        else if (categoriaSelecionada == 1) mostrarTutorialComScroll(tutoriaisRaciocinio[submenuSelecionado].nome, tutoriaisRaciocinio[submenuSelecionado].explicacao);
        continue;
      }

      if (!telaDesligadaPorInatividade) {
        display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 2); display.print(F("SELECIONE"));
        display.setCursor(0, 24); display.print(F(">> "));
        if (categoriaSelecionada == 0) display.print(tutoriaisAcao[submenuSelecionado].nome);
        else if (categoriaSelecionada == 1) display.print(tutoriaisRaciocinio[submenuSelecionado].nome);
        else { display.print(F("Slot ")); display.print(submenuSelecionado + 1); }
        display.setCursor(0, 52); display.print(F("[A/8] Entrar | [B] Voltar"));
        display.display();
      }

      if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
        acordarTelaSeDormindo();
        tocarSom(pinoBuzzer, 980, 50);
        tocarSom(pinoBuzzer, 1240, 60);
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        return;
      }
    }
    delay(10);
  }
}

bool verificarPauseOuSair(bool permitirPausar, bool usarBaixo) {
  (void)permitirPausar;
  if (usarBaixo && lerDirecaoJoystickBruto() == 2) {
    pararMusicaFundo();
    delay(200);
    while (!botaoBPressionado() && !botaoAPressionado()) esperarFrameMillis(20);
    return botaoBPressionado();
  }
  return false;
}

int selecionarModoJogo(const char* tituloJogo, const char* opt1, const char* opt2) {
  int opcao = 0;
  while (true) {
    processarControleP2();
    if (botaoBPressionado()) { tocarSom(pinoBuzzer, 400, 50); delay(200); return -1; }
    int direcao = lerDirecaoJoystick();
    if (direcao == 0 || direcao == 2 || p2Cima || p2Baixo || botao8Pressionado()) {
      opcao = 1 - opcao; tocarSom(pinoBuzzer, 500, 30); esperarVoltarAoCentro(); while (botao8Pressionado()) delay(10);
    }
    if (botaoAPressionado() || p2BotaoA) {
      tocarSom(pinoBuzzer, 800, 80); while (botaoAPressionado()) delay(10); return opcao;
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 2); display.print(tituloJogo); display.drawFastHLine(0, 12, 128, SSD1306_WHITE);
    display.setCursor(10, 24); display.print(F("SELECIONE O MODO:"));
    display.setCursor(15, 38); display.print(opcao == 0 ? F("> ") : F("  ")); display.print(opt1);
    display.setCursor(15, 50); display.print(opcao == 1 ? F("> ") : F("  ")); display.print(opt2);
    display.display(); esperarFrameMillis(20);
  }
}

// --- JOGOS DE ACAO ---

void jogarSnake() {
  int xSnake[50], ySnake[50], tamanho = 3;
  xSnake[0] = 60; ySnake[0] = 30; xSnake[1] = 56; ySnake[1] = 30; xSnake[2] = 52; ySnake[2] = 30;
  int dirX = 4, dirY = 0, comidX = random(10, 118), comidY = random(15, 55), pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int direcao = lerDirecaoJoystick();
    if (direcao == 0 && dirY == 0) { dirX = 0; dirY = -4; }
    if (direcao == 2 && dirY == 0) { dirX = 0; dirY = 4; }
    if (direcao == 3 && dirX == 0) { dirX = -4; dirY = 0; }
    if (direcao == 1 && dirX == 0) { dirX = 4; dirY = 0; }
    for (int i = tamanho - 1; i > 0; i--) { xSnake[i] = xSnake[i - 1]; ySnake[i] = ySnake[i - 1]; }
    xSnake[0] += dirX; ySnake[0] += dirY;
    if (xSnake[0] < 0) xSnake[0] = 124; if (xSnake[0] > 124) xSnake[0] = 0;
    if (ySnake[0] < 12) ySnake[0] = 60; if (ySnake[0] > 60) ySnake[0] = 12;
    if (abs(xSnake[0] - comidX) < 5 && abs(ySnake[0] - comidY) < 5) { pontos++; if (tamanho < 50) tamanho++; comidX = random(10, 118); comidY = random(15, 55); tocarSom(pinoBuzzer, 1000, 50); }
    for (int i = 1; i < tamanho; i++) if (xSnake[0] == xSnake[i] && ySnake[0] == ySnake[i]) { tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, pontos), "GAME OVER"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("Pts:")); display.print(pontos); display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.fillRect(comidX, comidY, 3, 3, SSD1306_WHITE);
    for (int i = 0; i < tamanho; i++) desenharPlayerEmJogo(xSnake[i], ySnake[i]);
    display.display(); delay(100);
  }
}

void jogarPong() {
  int modo = selecionarModoJogo("PONG", "1P vs CPU", "2P Controle TV");
  if (modo == -1) return;
  int p1Y = 26, p2Y = 26, bX = 64, bY = 34, vX = 3, vY = 2, pts1 = 0, pts2 = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0 && p1Y > 12) p1Y -= 3;
    if (dir == 2 && p1Y < 48) p1Y += 3;
    if (modo == 1) {
      if (p2Cima && p2Y > 12) p2Y -= 3;
      if (p2Baixo && p2Y < 48) p2Y += 3;
    } else {
      if (bY < p2Y + 8 && p2Y > 12) p2Y -= 2;
      else if (bY > p2Y + 8 && p2Y < 48) p2Y += 2;
    }
    bX += vX; bY += vY;
    if (bY <= 12 || bY >= 61) { vY = -vY; tocarSom(pinoBuzzer, 500, 15); }
    if (bX <= 8 && bY >= p1Y && bY <= p1Y + 16) { vX = abs(vX); tocarSom(pinoBuzzer, 800, 20); }
    if (bX >= 118 && bY >= p2Y && bY <= p2Y + 16) { vX = -abs(vX); tocarSom(pinoBuzzer, 800, 20); }
    if (bX < 0) { pts2++; bX = 64; bY = 34; vX = 3; tocarSom(pinoBuzzer, 220, 100); }
    if (bX > 128) { pts1++; bX = 64; bY = 34; vX = -3; tocarSom(pinoBuzzer, 1100, 100); }
    if (pts1 >= 5) { darCoins(15, "P1 VENCEU!"); return; }
    if (pts2 >= 5) { darCoins(3, modo == 1 ? "P2 VENCEU!" : "CPU VENCEU!"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(44, 0); display.print(pts1); display.print(F(" x ")); display.print(pts2);
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.fillRect(4, p1Y, 3, 16, SSD1306_WHITE);
    display.fillRect(121, p2Y, 3, 16, SSD1306_WHITE);
    display.fillRect(bX, bY, 3, 3, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarFlappyBird() {
  float yPassaro = 32, velocidade = 0; const float gravidade = 0.5, pulo = -4.5;
  int xCano = 128, yCanoAltura = random(15, 35), larguraCano = 12, abertura = 25, pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(true, true) || botaoBPressionado()) { pararMusicaFundo(); return; }
    if (lerDirecaoJoystick() == 0 || botaoAPressionado() || p2BotaoA || botao8Pressionado()) { velocidade = pulo; tocarSom(pinoBuzzer, 800, 30); }
    velocidade += gravidade; yPassaro += velocidade; xCano -= 3;
    if (xCano < -larguraCano) { xCano = 128; yCanoAltura = random(15, 35); pontos++; tocarSom(pinoBuzzer, 1200, 40); }
    if (yPassaro > 62 || yPassaro < 10 || (xCano < 26 && xCano + larguraCano > 16 && (yPassaro < yCanoAltura || yPassaro > yCanoAltura + abertura))) {
      tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, pontos * 2), "GAME OVER"); return;
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("Pts:")); display.print(pontos); display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    desenharPlayerEmJogo(16, (int)yPassaro);
    display.fillRect(xCano, 12, larguraCano, yCanoAltura - 12, SSD1306_WHITE);
    display.fillRect(xCano, yCanoAltura + abertura, larguraCano, 64 - (yCanoAltura + abertura), SSD1306_WHITE);
    display.display(); esperarFrameMillis(30);
  }
}

void jogarBreakout() {
  int xRaquete = 50, xBola = 64, yBola = 40, velX = 2, velY = -2, pontos = 0; bool blocos[4][10];
  for (int i = 0; i < 4; i++) for (int j = 0; j < 10; j++) blocos[i][j] = true;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int direcao = lerDirecaoJoystick();
    if (direcao == 3 && xRaquete > 0) xRaquete -= 4; if (direcao == 1 && xRaquete < 104) xRaquete += 4;
    xBola += velX; yBola += velY;
    if (xBola <= 0 || xBola >= 126) { velX = -velX; tocarSom(pinoBuzzer, 500, 20); }
    if (yBola <= 12) { velY = -velY; tocarSom(pinoBuzzer, 500, 20); }
    if (yBola >= 56 && yBola <= 60 && xBola >= xRaquete && xBola <= xRaquete + 24) { velY = -velY; tocarSom(pinoBuzzer, 800, 30); }
    if (yBola > 64) { tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, pontos), "GAME OVER"); return; }
    int bx = xBola / 13, by = (yBola - 15) / 5;
    if (by >= 0 && by < 4 && bx >= 0 && bx < 10 && blocos[by][bx]) {
      blocos[by][bx] = false; velY = -velY; pontos++; tocarSom(pinoBuzzer, 1000, 40);
      if (pontos >= 40) { darCoins(40, "ZEROU BREAKOUT!"); return; }
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("BREAKOUT Pts:")); display.print(pontos); display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.fillRect(xRaquete, 58, 24, 4, SSD1306_WHITE); display.fillRect(xBola, yBola, 3, 3, SSD1306_WHITE);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 10; j++) if (blocos[i][j]) display.fillRect(j * 13 + 1, i * 5 + 14, 11, 4, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarInvasaoEspacial() {
  int xNave = 60, vidas = 3, pontos = 0, xTiro = -1, yTiro = -1, alienX = 30, alienY = 20, dirAlien = 1, xTiroAlien = -1, yTiroAlien = -1;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int direcao = lerDirecaoJoystick();
    if (direcao == 3 && xNave > 0) xNave -= 3; if (direcao == 1 && xNave < 120) xNave += 3;
    if ((direcao == 0 || botaoAPressionado() || p2BotaoA || botao8Pressionado()) && yTiro < 0) { xTiro = xNave + 4; yTiro = 50; tocarSom(pinoBuzzer, 880, 40); }
    if (yTiro >= 0) { yTiro -= 5; if (yTiro < 12) yTiro = -1; }
    alienX += dirAlien; if (alienX > 112 || alienX < 5) dirAlien = -dirAlien;
    if (random(0, 50) == 0 && yTiroAlien < 0) { xTiroAlien = alienX + 5; yTiroAlien = alienY + 6; }
    if (yTiro >= alienY && yTiro <= alienY + 6 && xTiro >= alienX && xTiro <= alienX + 10) { pontos++; yTiro = -1; alienX = random(10, 90); tocarSom(pinoBuzzer, 1200, 80); }
    if (yTiroAlien >= 0) {
      yTiroAlien += 3;
      if (yTiroAlien >= 54 && xTiroAlien >= xNave && xTiroAlien <= xNave + 10) {
        vidas--; yTiroAlien = -1; tocarSom(pinoBuzzer, 150, 400);
        if (vidas <= 0) { darCoins(max(1, pontos * 2), "GAME OVER"); return; }
      }
      if (yTiroAlien > 64) yTiroAlien = -1;
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("Pts:")); display.print(pontos); display.print(F(" V:")); display.print(vidas); display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.fillRect(xNave, 57, 9, 2, SSD1306_WHITE);
    if (yTiro >= 0) display.drawFastVLine(xTiro, yTiro, 3, SSD1306_WHITE);
    if (yTiroAlien >= 0) display.drawFastVLine(xTiroAlien, yTiroAlien, 3, SSD1306_WHITE);
    display.fillRect(alienX, alienY, 10, 6, SSD1306_WHITE); display.display(); esperarFrameMillis(20);
  }
}

void jogarSemaforo() {
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(15, 20); display.print(F("APERTE [A] P/ INICIAR")); display.display();
  while (!botaoAPressionado() && !botao8Pressionado()) { processarControleP2(); if (botaoBPressionado()) return; delay(10); }
  while (botaoAPressionado() || botao8Pressionado()) delay(10);
  display.clearDisplay(); display.setCursor(30, 25); display.print(F("PREPARE-SE...")); display.display();
  int tempoEspera = random(2000, 6000); unsigned long inicio = millis();
  while (millis() - inicio < (unsigned long)tempoEspera) {
    processarControleP2();
    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) { tocarSom(pinoBuzzer, 150, 400); darCoins(0, "QUEIMOU LARGADA!"); return; }
    delay(5);
  }
  tocarSom(pinoBuzzer, 1200, 200); unsigned long tempoVerde = millis();
  display.clearDisplay(); display.setCursor(45, 30); display.print(F("JA!")); display.display();
  while (!botaoAPressionado() && !p2BotaoA && !botao8Pressionado()) { processarControleP2(); if (botaoBPressionado()) return; delay(5); }
  unsigned long tempoReacao = millis() - tempoVerde; tocarSom(pinoBuzzer, 900, 100);
  display.clearDisplay(); display.setCursor(20, 20); display.print(F("TEMPO: ")); display.print(tempoReacao); display.print(F(" ms")); display.display(); delay(1500);
  darCoins(tempoReacao < 350 ? 10 : 4, "REFLEXO OK!");
}

void jogarDinoRun() {
  float dinoY = 44, velY = 0; const float gravidade = 0.6, pulo = -5.5; bool noChao = true; int cactoX = 128, pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    if ((lerDirecaoJoystick() == 0 || botaoAPressionado() || p2BotaoA || botao8Pressionado()) && noChao) { velY = pulo; noChao = false; tocarSom(pinoBuzzer, 700, 30); }
    velY += gravidade; dinoY += velY; if (dinoY >= 44) { dinoY = 44; velY = 0; noChao = true; }
    cactoX -= 4; if (cactoX < -8) { cactoX = 128; pontos++; tocarSom(pinoBuzzer, 1000, 30); }
    if (cactoX < 24 && cactoX > 12 && dinoY >= 38) { tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, pontos * 2), "GAME OVER"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("Pts:")); display.print(pontos); display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    desenharPlayerEmJogo(16, (int)dinoY); display.fillRect(cactoX, 46, 6, 8, SSD1306_WHITE); display.display(); esperarFrameMillis(20);
  }
}

void jogarTetris() {
  const int GW = 10, GH = 12;
  uint8_t grid[12][10] = {{0}};
  int px = 4, py = 0, pontos = 0;
  unsigned long lastDrop = millis();
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { darCoins(max(1, pontos), "TETRIS"); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 3 && px > 0 && grid[py][px - 1] == 0) { px--; esperarVoltarAoCentro(); }
    if (dir == 1 && px < GW - 1 && grid[py][px + 1] == 0) { px++; esperarVoltarAoCentro(); }
    unsigned long intervalo = (dir == 2) ? 60 : 320;
    if (millis() - lastDrop > intervalo) {
      lastDrop = millis();
      if (py + 1 < GH && grid[py + 1][px] == 0) {
        py++;
      } else {
        grid[py][px] = 1;
        tocarSom(pinoBuzzer, 620, 20);
        for (int r = GH - 1; r >= 0; r--) {
          bool cheia = true;
          for (int c = 0; c < GW; c++) if (grid[r][c] == 0) cheia = false;
          if (cheia) {
            pontos += 10;
            tocarSom(pinoBuzzer, 1200, 80);
            for (int rr = r; rr > 0; rr--)
              for (int c = 0; c < GW; c++) grid[rr][c] = grid[rr - 1][c];
            for (int c = 0; c < GW; c++) grid[0][c] = 0;
            r++;
          }
        }
        px = 4; py = 0;
        if (grid[py][px] != 0) { tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, pontos / 2), "GAME OVER"); return; }
      }
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("TETRIS"));
    display.setCursor(0, 14); display.print(F("Pts:")); display.print(pontos);
    display.drawRect(44, 2, GW * 5 + 2, GH * 5 + 2, SSD1306_WHITE);
    for (int r = 0; r < GH; r++)
      for (int c = 0; c < GW; c++)
        if (grid[r][c]) display.fillRect(45 + c * 5, 3 + r * 5, 4, 4, SSD1306_WHITE);
    display.fillRect(45 + px * 5, 3 + py * 5, 4, 4, SSD1306_WHITE);
    display.display(); esperarFrameMillis(20);
  }
}

void jogarGeometryDash() {
  float pY = 44, velY = 0; bool noChao = true; int obstaculoX = 128, pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int direcao = lerDirecaoJoystick();
    if ((botaoAPressionado() || direcao == 0 || p2BotaoA || botao8Pressionado()) && noChao) { velY = -6.0; noChao = false; tocarSom(pinoBuzzer, 800, 20); }
    velY += 0.65; pY += velY; if (pY >= 44) { pY = 44; velY = 0; noChao = true; }
    obstaculoX -= 5; if (obstaculoX < -8) { obstaculoX = 128; pontos++; tocarSom(pinoBuzzer, 1100, 30); }
    if (obstaculoX < 24 && obstaculoX > 10 && pY >= 38) { tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, pontos * 2), "BATEU NO ESPINHO!"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("GEOMETRY DASH | Pts:")); display.print(pontos);
    display.drawFastHLine(0, 52, 128, SSD1306_WHITE); desenharPlayerEmJogo(16, (int)pY);
    display.fillTriangle(obstaculoX, 52, obstaculoX + 4, 44, obstaculoX + 8, 52, SSD1306_WHITE); display.display(); esperarFrameMillis(20);
  }
}

void jogarPacMan() {
  int pacX = 16, pacY = 32, fantasmaX = 100, fantasmaY = 32, pontosComidos = 0; bool pontosMapa[4][8];
  for (int i = 0; i < 4; i++) for (int j = 0; j < 8; j++) pontosMapa[i][j] = true;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int direcao = lerDirecaoJoystick();
    if ((direcao == 0 || p2Cima) && pacY > 16) pacY -= 2;
    if ((direcao == 2 || p2Baixo) && pacY < 56) pacY += 2;
    if ((direcao == 3 || p2Esq) && pacX > 8) pacX -= 2;
    if ((direcao == 1 || p2Dir) && pacX < 120) pacX += 2;
    if (fantasmaX < pacX) fantasmaX++; else if (fantasmaX > pacX) fantasmaX--;
    if (fantasmaY < pacY) fantasmaY++; else if (fantasmaY > pacY) fantasmaY--;
    int pCol = (pacX - 8) / 14, pLin = (pacY - 16) / 10;
    if (pLin >= 0 && pLin < 4 && pCol >= 0 && pCol < 8 && pontosMapa[pLin][pCol]) {
      pontosMapa[pLin][pCol] = false; pontosComidos++; tocarSom(pinoBuzzer, 1200, 15);
      if (pontosComidos >= 32) { darCoins(35, "ZEROU PAC-MAN!"); return; }
    }
    if (abs(pacX - fantasmaX) < 5 && abs(pacY - fantasmaY) < 5) { tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, pontosComidos), "FANTASMA PEGOU!"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("PAC-MAN | Pts:")); display.print(pontosComidos); display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.drawRect(4, 14, 120, 48, SSD1306_WHITE);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 8; j++) if (pontosMapa[i][j]) display.drawPixel(12 + (j * 14), 18 + (i * 10), SSD1306_WHITE);
    display.fillCircle(pacX, pacY, 3, SSD1306_WHITE); display.fillRect(fantasmaX - 3, fantasmaY - 3, 6, 6, SSD1306_WHITE); display.display(); esperarFrameMillis(30);
  }
}

void jogarSpaceDodge() {
  int playerX = 60, score = 0, meteoroX = random(8, 120), meteoroY = 14;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if ((dir == 3 || p2Esq) && playerX > 4) playerX -= 4;
    if ((dir == 1 || p2Dir) && playerX < 120) playerX += 4;
    meteoroY += 3;
    if (meteoroY > 60) { meteoroY = 14; meteoroX = random(8, 120); score++; tocarSom(pinoBuzzer, 1100, 25); }
    if (meteoroY >= 52 && abs(meteoroX - playerX) < 6) { tocarSom(pinoBuzzer, 160, 400); darCoins(max(1, score / 2), "GAME OVER"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("DODGE Pts:")); display.print(score); display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.fillRect(meteoroX, meteoroY, 5, 5, SSD1306_WHITE); desenharPlayerEmJogo(playerX, 54); display.display(); esperarFrameMillis(30);
  }
}

void jogarCoinRush() {
  int px = 64, py = 34, cx = random(10, 118), cy = random(16, 56), pontos = 0; unsigned long fim = millis() + 20000;
  while (millis() < fim) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if ((dir == 0 || p2Cima) && py > 14) py -= 3; if ((dir == 2 || p2Baixo) && py < 58) py += 3;
    if ((dir == 3 || p2Esq) && px > 4) px -= 3; if ((dir == 1 || p2Dir) && px < 120) px += 3;
    if (abs(px - cx) < 6 && abs(py - cy) < 6) { pontos++; cx = random(10, 118); cy = random(16, 56); tocarSom(pinoBuzzer, 1250, 35); }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("RUSH Pts:")); display.print(pontos); display.setCursor(76, 0); display.print((fim - millis()) / 1000); display.print(F("s"));
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE); display.fillCircle(cx, cy, 2, SSD1306_WHITE); desenharPlayerEmJogo(px, py); display.display(); esperarFrameMillis(25);
  }
  darCoins(pontos * 2, "TEMPO ESGOTADO!");
}

void jogarCorridaTurbo() {
  int faixaPlayer = 1, score = 0;
  int carroFaixa[2] = {0, 2}, carroY[2] = {12, -20};
  int vel = 3;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if ((dir == 3 || p2Esq) && faixaPlayer > 0) { faixaPlayer--; tocarSom(pinoBuzzer, 600, 15); esperarVoltarAoCentro(); }
    if ((dir == 1 || p2Dir) && faixaPlayer < 2) { faixaPlayer++; tocarSom(pinoBuzzer, 600, 15); esperarVoltarAoCentro(); }
    bool turbo = (botaoAPressionado() || p2BotaoA || botao8Pressionado());
    int passo = turbo ? vel + 2 : vel;
    for (int i = 0; i < 2; i++) {
      carroY[i] += passo;
      if (carroY[i] > 64) { carroY[i] = random(-25, 10); carroFaixa[i] = random(0, 3); score += turbo ? 2 : 1; if (score % 15 == 0 && vel < 6) vel++; tocarSom(pinoBuzzer, 1000, 15); }
      if (carroFaixa[i] == faixaPlayer && carroY[i] >= 42 && carroY[i] <= 58) { tocarSom(pinoBuzzer, 150, 400); darCoins(max(1, score / 2), "BATEU O CARRO!"); return; }
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("TURBO Pts:")); display.print(score);
    if (turbo) { display.setCursor(86, 0); display.print(F("[NITRO]")); }
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.drawFastVLine(28, 12, 52, SSD1306_WHITE); display.drawFastVLine(100, 12, 52, SSD1306_WHITE);
    int px = 36 + (faixaPlayer * 24);
    display.fillRect(px, 48, 8, 12, SSD1306_WHITE);
    for (int i = 0; i < 2; i++) if (carroY[i] >= 10) display.drawRect(36 + (carroFaixa[i] * 24), carroY[i], 8, 12, SSD1306_WHITE);
    display.display(); esperarFrameMillis(30);
  }
}

void jogarBossFight() {
  const char* nomesBoss[4] = {"DESTRUIDOR", "GEMEOS", "COLOSSO", "OVERLORD"};
  const int hpBosses[4] = {18, 22, 28, 34};
  const int velBosses[4] = {2, 3, 2, 4};

  int px = 60, vidas = 4;
  int tiroX = -1, tiroY = -1;
  int bTiroX[3] = {-1, -1, -1}, bTiroY[3] = {-1, -1, -1}, bTiroDx[3] = {0, 0, 0};

  for (int bIdx = 0; bIdx < 4; bIdx++) {
    int bossX = 46, bossDir = velBosses[bIdx], bossHP = hpBosses[bIdx];
    int bossW = (bIdx == 2) ? 36 : 26;
    tiroY = -1;
    for (int k = 0; k < 3; k++) bTiroY[k] = -1;

    // Tela de apresentacao do boss
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(26, 16); display.print(F("BOSS ")); display.print(bIdx + 1); display.print(F("/4"));
    display.setTextSize(2);
    display.setCursor(8, 32); display.print(nomesBoss[bIdx]);
    display.display();
    tocarSom(pinoBuzzer, 320 + bIdx * 100, 120);
    tocarSom(pinoBuzzer, 520 + bIdx * 120, 160);
    delay(900);

    while (bossHP > 0) {
      atualizarMusicaFundo(false);
      processarControleP2();
      if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }

      int dir = lerDirecaoJoystick();
      if ((dir == 3 || p2Esq) && px > 4) px -= 4;
      if ((dir == 1 || p2Dir) && px < 116) px += 4;
      if ((dir == 0 || botaoAPressionado() || p2BotaoA || botao8Pressionado()) && tiroY < 0) {
        tiroX = px + 4; tiroY = 50;
        tocarSom(pinoBuzzer, 950, 18);
      }

      if (tiroY >= 0) {
        tiroY -= 5;
        if (tiroY <= 24 && tiroX >= bossX && tiroX <= bossX + bossW) {
          bossHP--; tiroY = -1;
          tocarSom(pinoBuzzer, 1300, 25);
        } else if (tiroY < 10) tiroY = -1;
      }

      bossX += bossDir;
      if (bossX <= 4 || bossX >= 124 - bossW) bossDir = -bossDir;

      // Padroes de ataque diferentes por boss
      if (bIdx == 0) {
        // Boss 1: tiro simples
        if (bTiroY[0] < 0 && random(0, 18) == 0) { bTiroX[0] = bossX + bossW / 2; bTiroY[0] = 24; bTiroDx[0] = 0; }
      } else if (bIdx == 1) {
        // Boss 2 (Gemeos): tiro duplo
        if (bTiroY[0] < 0 && bTiroY[1] < 0 && random(0, 16) == 0) {
          bTiroX[0] = bossX + 4; bTiroY[0] = 24; bTiroDx[0] = 0;
          bTiroX[1] = bossX + bossW - 4; bTiroY[1] = 24; bTiroDx[1] = 0;
        }
      } else if (bIdx == 2) {
        // Boss 3 (Colosso): leque de 3 tiros
        if (bTiroY[0] < 0 && bTiroY[1] < 0 && bTiroY[2] < 0 && random(0, 20) == 0) {
          for (int k = 0; k < 3; k++) { bTiroX[k] = bossX + bossW / 2; bTiroY[k] = 24; bTiroDx[k] = (k - 1) * 2; }
        }
      } else {
        // Boss 4 (Overlord): rajada rapida em leque
        if (bTiroY[0] < 0 && bTiroY[1] < 0 && bTiroY[2] < 0 && random(0, 12) == 0) {
          for (int k = 0; k < 3; k++) { bTiroX[k] = bossX + bossW / 2; bTiroY[k] = 24; bTiroDx[k] = (k - 1) * 2; }
        }
      }

      for (int k = 0; k < 3; k++) {
        if (bTiroY[k] >= 0) {
          bTiroY[k] += (bIdx == 3 ? 5 : 4);
          bTiroX[k] += bTiroDx[k];
          if (bTiroY[k] >= 52 && abs(bTiroX[k] - (px + 4)) < 7) {
            vidas--; bTiroY[k] = -1;
            tocarSom(pinoBuzzer, 150, 260);
            if (vidas <= 0) { darCoins(5 + bIdx * 6, "DERROTADO!"); return; }
          }
          if (bTiroY[k] > 64 || bTiroX[k] < 0 || bTiroX[k] > 127) bTiroY[k] = -1;
        }
      }

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0); display.print(nomesBoss[bIdx]);
      display.setCursor(70, 0); display.print(F("HP:")); display.print(bossHP);
      display.setCursor(108, 0); display.print(F("V:")); display.print(vidas);
      display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

      // Visual diferente para cada boss
      if (bIdx == 0) {
        display.fillRect(bossX, 14, bossW, 9, SSD1306_WHITE);
      } else if (bIdx == 1) {
        display.fillRect(bossX, 14, 10, 9, SSD1306_WHITE);
        display.fillRect(bossX + bossW - 10, 14, 10, 9, SSD1306_WHITE);
        display.drawFastHLine(bossX + 10, 18, bossW - 20, SSD1306_WHITE);
      } else if (bIdx == 2) {
        display.drawRect(bossX, 13, bossW, 11, SSD1306_WHITE);
        display.fillRect(bossX + 6, 16, bossW - 12, 5, SSD1306_WHITE);
      } else {
        display.fillTriangle(bossX, 14, bossX + bossW, 14, bossX + bossW / 2, 25, SSD1306_WHITE);
      }

      display.fillRect(px, 54, 9, 5, SSD1306_WHITE);
      if (tiroY >= 0) display.drawFastVLine(tiroX, tiroY, 4, SSD1306_WHITE);
      for (int k = 0; k < 3; k++) if (bTiroY[k] >= 0) display.fillCircle(bTiroX[k], bTiroY[k], 2, SSD1306_WHITE);
      display.display();
      esperarFrameMillis(24);
    }

    // Bonus entre bosses
    vidas = min(4, vidas + 1);
    tocarSom(pinoBuzzer, 1100, 120);
    tocarSom(pinoBuzzer, 1400, 160);
  }
  darCoins(55, "TODOS BOSSES KO!");
}
void jogarStreetFighter() {
  int modo = 0;
  while (true) {
    processarControleP2();
    if (botaoBPressionado()) { delay(200); return; }
    int d = lerDirecaoJoystick();
    if (d == 0 || d == 2 || p2Cima || p2Baixo || botao8Pressionado()) {
      modo = (modo + 1) % 3;
      tocarSom(pinoBuzzer, 540, 30);
      esperarVoltarAoCentro();
      while (botao8Pressionado()) delay(10);
    }
    if (botaoAPressionado() || p2BotaoA) {
      tocarSom(pinoBuzzer, 860, 70);
      while (botaoAPressionado() || p2BotaoA) delay(10);
      break;
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(8, 2); display.print(F("SF x MK - MODO"));
    display.drawFastHLine(0, 12, 128, SSD1306_WHITE);
    const char* modos[3] = {"1P VS CPU", "2P VS PLAYER", "1P VS 2P (GAUNTLET)"};
    for (int i = 0; i < 3; i++) {
      display.setCursor(8, 22 + i * 13);
      display.print(modo == i ? F("> ") : F("  "));
      display.print(modos[i]);
    }
    display.display();
    esperarFrameMillis(25);
  }

  // STRIKER: Hadouken (8) | SCORP: Corrente (8) | FROST: Hadouken Gelo (8) | TITAN: Terremoto (8)
  const char* nomesChar[4] = {"STRIKER", "SCORP", "FROST", "TITAN"};
  const char* descChar[4] = {"8:Hadouken (2.5s)", "8:Corrente longa", "8:Bola Gelo (2.5s)", "8:Onda de Choque"};
  int p1Char = 0, p2Char = 1, etapaSel = 0;
  unsigned long ultimoMovP2 = 0;
  while (true) {
    processarControleP2();
    if (botaoBPressionado() || (modo == 1 && p2BotaoB)) {
      while (botaoBPressionado()) delay(10);
      delay(150);
      return;
    }

    if (etapaSel == 0) {
      // Vez do P1 escolher (so o controle do P1 funciona)
      int d = lerDirecaoJoystick();
      if (d == 3 || d == 1) {
        p1Char = (p1Char + (d == 3 ? 3 : 1)) % 4;
        tocarSom(pinoBuzzer, 620, 25);
        esperarVoltarAoCentro();
      }
      if (botaoAPressionado() || botao8Pressionado()) {
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        tocarSom(pinoBuzzer, 940, 60);
        etapaSel = 1;
        ultimoMovP2 = millis();
      }
    } else if (modo == 1) {
      // Modo 2P: SO o P2 (controle da TV / Serial) escolhe o personagem dele!
      if ((p2Esq || p2Dir) && millis() - ultimoMovP2 > 260) {
        p2Char = (p2Char + (p2Esq ? 3 : 1)) % 4;
        tocarSom(pinoBuzzer, 620, 25);
        ultimoMovP2 = millis();
      }
      if ((p2BotaoA || p2Botao8) && millis() - ultimoMovP2 > 260) {
        tocarSom(pinoBuzzer, 940, 60);
        while (p2BotaoA || p2Botao8) { processarControleP2(); delay(10); }
        break;
      }
    } else {
      // Modo 1P vs CPU / Gauntlet: P1 escolhe o rival
      int d = lerDirecaoJoystick();
      if (d == 3 || d == 1) {
        p2Char = (p2Char + (d == 3 ? 3 : 1)) % 4;
        tocarSom(pinoBuzzer, 620, 25);
        esperarVoltarAoCentro();
      }
      if (botaoAPressionado() || botao8Pressionado()) {
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        tocarSom(pinoBuzzer, 940, 60);
        break;
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(4, 2);
    if (etapaSel == 0) display.print(F("ESCOLHA P1"));
    else display.print(modo == 1 ? F("ESCOLHA P2 (TV)") : F("ESCOLHA RIVAL"));
    display.drawFastHLine(0, 12, 128, SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(12, 20);
    int curC = (etapaSel == 0) ? p1Char : p2Char;
    display.print(nomesChar[curC]);
    display.setTextSize(1);
    display.setCursor(4, 40); display.print(descChar[curC]);
    display.setCursor(4, 52);
    display.print(F("P1:")); display.print(nomesChar[p1Char]);
    display.print(F(" vs ")); display.print(nomesChar[p2Char]);
    display.display();
    esperarFrameMillis(25);
  }

  unsigned long inicioPartida = millis();
  const unsigned long duracaoMs = 45000;

  float p1X = 20, p1Y = 54, p1Vy = 0;
  float p2X = 108, p2Y = 54, p2Vy = 0;
  int p1HP = 65, p2HP = 65;
  int p1AtkTimer = 0, p1AtkTipo = 0;
  int p2AtkTimer = 0, p2AtkTipo = 0;
  bool p1Def = false, p2Def = false;
  unsigned long p1Cd = 0, p2Cd = 0;
  unsigned long p1EspCd = 0, p2EspCd = 0; // Cooldown de 2.5s (2500ms) para Hadouken / Especial
  int rivaisRestantes = (modo == 2) ? 2 : 1;

  // Projeteis (Hadouken do STRIKER e Bola de Gelo do FROST)
  bool p1ProjAtivo = false; float p1ProjX = 0; int p1ProjDir = 1;
  bool p2ProjAtivo = false; float p2ProjX = 0; int p2ProjDir = -1;

  auto aplicarDano = [&](bool alvoP2, int dano, int empurrao) {
    if (alvoP2) {
      int real = p2Def ? max(1, dano / 3) : dano;
      p2HP -= real;
      p2X = constrain(p2X + empurrao, 8.0f, 120.0f);
    } else {
      int real = p1Def ? max(1, dano / 3) : dano;
      p1HP -= real;
      p1X = constrain(p1X + empurrao, 8.0f, 120.0f);
    }
  };

  tocarSom(pinoBuzzer, 520, 80);
  tocarSom(pinoBuzzer, 780, 100);

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    unsigned long agora = millis();

    if (botaoBPressionado()) {
      pararMusicaFundo();
      tocarSom(pinoBuzzer, 320, 120);
      delay(200);
      return;
    }

    unsigned long decorrido = agora - inicioPartida;
    if (decorrido >= duracaoMs) {
      if (p1HP >= p2HP) { tocarSom(pinoBuzzer, 1240, 200); darCoins(25, "TEMPO: P1 WINS!"); }
      else { tocarSom(pinoBuzzer, 220, 300); darCoins(5, "TEMPO: RIVAL!"); }
      return;
    }
    int segRestantes = (duracaoMs - decorrido) / 1000 + 1;

    int face1 = (p1X <= p2X) ? 1 : -1;
    int face2 = -face1;

    int dir1 = lerDirecaoJoystick();
    p1Def = (dir1 == 2);
    float vel1 = (p1Char == 0) ? 2.6f : (p1Char == 1 ? 3.0f : (p1Char == 2 ? 2.5f : 2.0f));
    if (!p1Def && p1AtkTimer == 0) {
      if (dir1 == 3 && p1X > 8) p1X -= vel1;
      if (dir1 == 1 && p1X < 120) p1X += vel1;
    }
    if (dir1 == 0 && p1Y >= 54) { p1Vy = -5.8f; tocarSom(pinoBuzzer, 680, 25); }

    // Ataque normal no botao A (diferente por personagem)
    if (botaoAPressionado() && agora > p1Cd && !p1Def) {
      p1AtkTipo = (p1Char == 1) ? 2 : 1; // SCORP chute/lanca longa, outros soco/golpe
      p1AtkTimer = 7;
      p1Cd = agora + (p1Char == 3 ? 340 : 260);
      tocarSom(pinoBuzzer, p1Char == 3 ? 520 : 920, 40);
      float alcance = (p1Char == 1) ? 31.0f : (p1Char == 3 ? 25.0f : 27.0f);
      int danoNormal = (p1Char == 3) ? 10 : (p1Char == 1 ? 7 : 8);
      if (abs(p1X - p2X) <= alcance && abs(p1Y - p2Y) < 18) {
        aplicarDano(true, danoNormal, face1 * 8);
        tocarSom(pinoBuzzer, 1400, 45);
      }
    }

    // Especial no botao 8: Cooldown de 2.5s (2500ms)!
    if (botao8Pressionado() && agora >= p1EspCd && !p1Def) {
      p1EspCd = agora + 2500;
      p1AtkTipo = 3;
      p1AtkTimer = 9;
      if (p1Char == 0 || p1Char == 2) {
        // STRIKER (Hadouken) e FROST (Bola de Gelo): soltam projetil para onde estao virados!
        p1ProjAtivo = true;
        p1ProjX = p1X + face1 * 8;
        p1ProjDir = face1;
        tocarSom(pinoBuzzer, p1Char == 0 ? 1150 : 1420, 70);
      } else if (p1Char == 1) {
        // SCORP: Corrente longa (puxa e da dano moderado)
        tocarSom(pinoBuzzer, 820, 70);
        if (abs(p1X - p2X) <= 46.0f && abs(p1Y - p2Y) < 20) {
          aplicarDano(true, 8, -face1 * 12); // puxa o rival pra perto
          tocarSom(pinoBuzzer, 1300, 50);
        }
      } else {
        // TITAN: Onda de choque no chao (alcance medio, empurra)
        tocarSom(pinoBuzzer, 240, 100);
        if (abs(p1X - p2X) <= 38.0f && p2Y >= 48) {
          aplicarDano(true, 9, face1 * 16);
          tocarSom(pinoBuzzer, 1100, 50);
        }
      }
    }

    // Atualiza projetil Hadouken do P1 (dano = 7 para nao ser apelao)
    if (p1ProjAtivo) {
      p1ProjX += p1ProjDir * 4.5f;
      if (abs(p1ProjX - p2X) < 8 && abs(p2Y - 54) < 16) {
        p1ProjAtivo = false;
        aplicarDano(true, 7, p1ProjDir * 6);
        tocarSom(pinoBuzzer, 1480, 50);
      } else if (p1ProjX < 0 || p1ProjX > 128) {
        p1ProjAtivo = false;
      }
    }

    // P2 ou IA
    if (modo == 1) {
      p2Def = p2Baixo;
      if (!p2Def && p2AtkTimer == 0) {
        if (p2Esq && p2X > 8) p2X -= 2.6f;
        if (p2Dir && p2X < 120) p2X += 2.6f;
      }
      if (p2Cima && p2Y >= 54) p2Vy = -5.8f;
      if (p2BotaoA && agora > p2Cd && !p2Def) {
        p2AtkTipo = (p2Char == 1) ? 2 : 1; p2AtkTimer = 7; p2Cd = agora + 280;
        tocarSom(pinoBuzzer, 820, 35);
        float alc2 = (p2Char == 1) ? 31.0f : 27.0f;
        int dano2 = (p2Char == 3) ? 10 : 7;
        if (abs(p1X - p2X) <= alc2 && abs(p1Y - p2Y) < 18) {
          aplicarDano(false, dano2, face2 * 8);
          tocarSom(pinoBuzzer, 500, 50);
        }
      }
      // Especial / Hadouken do P2 no Botao 8 (cooldown 2.5s)
      if (p2Botao8 && agora >= p2EspCd && !p2Def) {
        p2EspCd = agora + 2500;
        p2AtkTipo = 3; p2AtkTimer = 9;
        if (p2Char == 0 || p2Char == 2) {
          p2ProjAtivo = true;
          p2ProjX = p2X + face2 * 8;
          p2ProjDir = face2;
          tocarSom(pinoBuzzer, p2Char == 0 ? 1050 : 1320, 70);
        } else if (p2Char == 1) {
          tocarSom(pinoBuzzer, 760, 70);
          if (abs(p1X - p2X) <= 46.0f && abs(p1Y - p2Y) < 20) {
            aplicarDano(false, 8, -face2 * 12);
            tocarSom(pinoBuzzer, 520, 50);
          }
        } else {
          tocarSom(pinoBuzzer, 240, 100);
          if (abs(p1X - p2X) <= 38.0f && p1Y >= 48) {
            aplicarDano(false, 9, face2 * 16);
            tocarSom(pinoBuzzer, 460, 50);
          }
        }
      }
    } else {
      float dist = p2X - p1X;
      if ((p2Char == 0 || p2Char == 2) && abs(dist) > 40 && agora >= p2EspCd && !p2ProjAtivo) {
        p2EspCd = agora + 2800;
        p2ProjAtivo = true;
        p2ProjX = p2X + face2 * 8;
        p2ProjDir = face2;
        p2AtkTipo = 3; p2AtkTimer = 8;
        tocarSom(pinoBuzzer, 700, 50);
      } else if (abs(dist) > 22 && p2AtkTimer == 0) {
        p2X += (dist > 0 ? -1.8f : 1.8f);
        p2Def = false;
      } else if (agora > p2Cd) {
        if (random(0, 10) < 2) { p2Def = true; p2Cd = agora + 350; }
        else {
          p2Def = false; p2AtkTipo = 1; p2AtkTimer = 7;
          p2Cd = agora + (modo == 2 ? 420 : 560);
          if (abs(dist) <= 28.0f) { aplicarDano(false, 6, face2 * 8); tocarSom(pinoBuzzer, 460, 45); }
        }
      }
    }

    if (p2ProjAtivo) {
      p2ProjX += p2ProjDir * 4.2f;
      if (abs(p2ProjX - p1X) < 8 && abs(p1Y - 54) < 16) {
        p2ProjAtivo = false;
        aplicarDano(false, 6, p2ProjDir * 6);
        tocarSom(pinoBuzzer, 380, 50);
      } else if (p2ProjX < 0 || p2ProjX > 128) {
        p2ProjAtivo = false;
      }
    }

    float minSep = 15.0f;
    if (abs(p1X - p2X) < minSep) {
      float ajuste = (minSep - abs(p1X - p2X)) * 0.5f;
      if (p1X < p2X) { p1X = max(8.0f, p1X - ajuste); p2X = min(120.0f, p2X + ajuste); }
      else { p1X = min(120.0f, p1X + ajuste); p2X = max(8.0f, p2X - ajuste); }
    }

    p1Vy += 0.58f; p1Y += p1Vy; if (p1Y >= 54) { p1Y = 54; p1Vy = 0; }
    p2Vy += 0.58f; p2Y += p2Vy; if (p2Y >= 54) { p2Y = 54; p2Vy = 0; }
    if (p1AtkTimer > 0) p1AtkTimer--;
    if (p2AtkTimer > 0) p2AtkTimer--;

    if (p2HP <= 0) {
      rivaisRestantes--;
      if (rivaisRestantes > 0) {
        p2HP = 60; p2X = 112; p2Char = (p2Char + 1) % 4;
        tocarSom(pinoBuzzer, 1100, 140);
      } else {
        tocarSom(pinoBuzzer, 1318, 220);
        darCoins(30, "K.O. / FATALITY!");
        return;
      }
    }
    if (p1HP <= 0) {
      tocarSom(pinoBuzzer, 170, 350);
      darCoins(4, "DERROTADO!");
      return;
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.drawFastHLine(0, 58, 128, SSD1306_WHITE);

    // Barras de HP e tempo
    display.drawRect(1, 1, 52, 6, SSD1306_WHITE);
    display.fillRect(2, 2, max(0, (p1HP * 50) / 65), 4, SSD1306_WHITE);
    display.drawRect(75, 1, 52, 6, SSD1306_WHITE);
    int w2 = max(0, (p2HP * 50) / 65);
    display.fillRect(76 + (50 - w2), 2, w2, 4, SSD1306_WHITE);
    display.setCursor(56, 1);
    if (segRestantes < 10) display.print(F("0"));
    display.print(segRestantes);

    // Indicador de cooldown do especial (8) do P1
    display.setCursor(2, 9);
    if (agora >= p1EspCd) display.print(F("[8]OK"));
    else { display.print(F("CD:")); display.print((p1EspCd - agora) / 1000 + 1); display.print(F("s")); }

    auto desenharLutadorMK = [&](int x, int y, int dir, int atkTimer, int atkTipo, bool def, bool preenchido, int ch) {
      display.fillCircle(x, y - 16, 3, SSD1306_WHITE);
      if (preenchido) display.fillRect(x - 3, y - 12, 6, 9, SSD1306_WHITE);
      else display.drawRect(x - 3, y - 12, 6, 9, SSD1306_WHITE);

      if (def) {
        display.drawFastVLine(x + dir * 5, y - 15, 12, SSD1306_WHITE);
        display.drawFastVLine(x - 2, y - 3, 7, SSD1306_WHITE);
        display.drawFastVLine(x + 2, y - 3, 7, SSD1306_WHITE);
        return;
      }

      if (atkTimer > 0 && atkTipo == 1) {
        int reach = (ch == 3) ? 16 : 19;
        display.drawLine(x + dir * 3, y - 10, x + dir * reach, y - 10, SSD1306_WHITE);
        display.fillRect(x + dir * reach - 2, y - 12, 4, 4, SSD1306_WHITE);
      } else if (atkTimer > 0 && atkTipo == 2) {
        display.drawLine(x + dir * 3, y - 9, x + dir * 24, y - 9, SSD1306_WHITE);
      } else if (atkTimer > 0 && atkTipo == 3) {
        if (ch == 1) display.drawLine(x + dir * 4, y - 10, x + dir * 36, y - 10, SSD1306_WHITE);
        else if (ch == 3) display.drawFastHLine(x - 24, 56, 48, SSD1306_WHITE);
        else display.drawLine(x + dir * 3, y - 10, x + dir * 10, y - 10, SSD1306_WHITE);
      }
      display.drawFastVLine(x - 2, y - 3, 7, SSD1306_WHITE);
      display.drawFastVLine(x + 2, y - 3, 7, SSD1306_WHITE);
    };

    desenharLutadorMK((int)p1X, (int)p1Y, face1, p1AtkTimer, p1AtkTipo, p1Def, false, p1Char);
    desenharLutadorMK((int)p2X, (int)p2Y, face2, p2AtkTimer, p2AtkTipo, p2Def, true, p2Char);

    // Desenha Hadouken / Bola de Gelo
    if (p1ProjAtivo) {
      display.drawCircle((int)p1ProjX, 44, 4, SSD1306_WHITE);
      display.fillCircle((int)p1ProjX, 44, 2, SSD1306_WHITE);
    }
    if (p2ProjAtivo) {
      display.drawCircle((int)p2ProjX, 44, 4, SSD1306_WHITE);
      display.fillCircle((int)p2ProjX, 44, 2, SSD1306_WHITE);
    }

    display.display();
    esperarFrameMillis(24);
  }
}
void jogarPescaria() {
  int curX = 64, curY = 34, peixesBolsa = 0, valorBolsa = 0;
  int pX[4], pY[4], pTipo[4];
  for (int i = 0; i < 4; i++) { pX[i] = random(14, 114); pY[i] = random(18, 52); pTipo[i] = random(0, 3); }

  auto minigameFisgar = [&](int tipo) -> bool {
    int acertosNec = (tipo == 2) ? 2 : 1;
    int acertos = 0, erros = 0;
    int barX = 16, barDir = 4 + tipo; // peixes raros sao mais rapidos
    int zonaX = 54, zonaW = (tipo == 2) ? 18 : 24;

    while (acertos < acertosNec && erros < 2) {
      atualizarMusicaFundo(true);
      if (botaoBPressionado()) return false;

      barX += barDir;
      if (barX <= 12 || barX >= 114) barDir = -barDir;

      if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
        while (botaoAPressionado() || botao8Pressionado() || p2BotaoA) delay(10);
        if (barX >= zonaX && barX <= zonaX + zonaW) {
          acertos++;
          tocarSom(pinoBuzzer, 1250, 70);
          zonaX = random(28, 82);
        } else {
          erros++;
          tocarSom(pinoBuzzer, 200, 120);
        }
      }

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(16, 4); display.print(F("CLIQUE [A] NA ZONA!"));
      display.setCursor(14, 18); display.print(F("Acertos:")); display.print(acertos); display.print(F("/")); display.print(acertosNec);
      display.setCursor(78, 18); display.print(F("Erros:")); display.print(erros); display.print(F("/2"));

      // Barra e zona alvo
      display.drawRect(10, 34, 108, 12, SSD1306_WHITE);
      display.fillRect(zonaX, 35, zonaW, 10, SSD1306_WHITE);
      // Indicador correndo
      display.fillRect(barX - 1, 31, 3, 18, SSD1306_BLACK);
      display.drawFastVLine(barX, 31, 18, SSD1306_WHITE);
      display.display();
      esperarFrameMillis(22);
    }
    return (acertos >= acertosNec);
  };

  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    int dir = lerDirecaoJoystick();
    if ((dir == 0 || p2Cima) && curY > 14) curY -= 3; if ((dir == 2 || p2Baixo) && curY < 54) curY += 3;
    if ((dir == 3 || p2Esq) && curX > 6) curX -= 3; if ((dir == 1 || p2Dir) && curX < 122) curX += 3;
    if (botaoBPressionado()) {
      while (botaoBPressionado()) delay(10);
      if (valorBolsa > 0) { darCoins(valorBolsa, "PEIXES VENDIDOS!"); peixesBolsa = 0; valorBolsa = 0; continue; }
      pararMusicaFundo();
      return;
    }
    if (botaoAPressionado() || p2BotaoA) {
      while (botaoAPressionado()) delay(10);
      for (int i = 0; i < 4; i++) {
        if (abs(curX - pX[i]) < 9 && abs(curY - pY[i]) < 9) {
          if (minigameFisgar(pTipo[i])) {
            peixesBolsa++;
            valorBolsa += (pTipo[i] == 0 ? 4 : (pTipo[i] == 1 ? 8 : 18));
            tocarSom(pinoBuzzer, 1400, 90);
          } else {
            display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
            display.setCursor(22, 28); display.print(F("O PEIXE ESCAPOU!"));
            display.display(); delay(650);
          }
          pX[i] = random(14, 114); pY[i] = random(18, 52); pTipo[i] = random(0, 3);
          break;
        }
      }
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("PESCA:")); display.print(peixesBolsa); display.setCursor(62, 0); display.print(F("Bolsa:")); display.print(valorBolsa);
    for (int i = 0; i < 4; i++) display.drawCircle(pX[i], pY[i], 3, SSD1306_WHITE);
    display.drawRect(curX - 4, curY - 4, 9, 9, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}
// --- SHOOTER EM PRIMEIRA PESSOA (FPS) ---
void jogarShooter() {
  float camYaw = 0.0f;    // -60 a +60 graus (horizontal)
  float camPitch = 0.0f;  // -20 a +20 (vertical)
  int pontos = 0, municao = 8;
  int recuoFrames = 0;
  int flashFrames = 0;
  unsigned long fim = millis() + 30000;

  struct AlvoFPS {
    float yaw;     // posicao horizontal no mundo (-55 a +55)
    float pitch;   // altura (-14 a +12)
    float dist;    // distancia (1.0 perto a 3.0 longe)
    float vx;
  };
  AlvoFPS alvos[3];
  for (int i = 0; i < 3; i++) {
    alvos[i].yaw = random(-45, 46);
    alvos[i].pitch = random(-10, 11);
    alvos[i].dist = random(12, 28) / 10.0f;
    alvos[i].vx = (random(0, 2) ? 1 : -1) * (random(6, 14) / 10.0f);
  }

  while (millis() < fim) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }

    int dir = lerDirecaoJoystick();
    if ((dir == 3 || p2Esq) && camYaw > -55) camYaw -= 3.2f;
    if ((dir == 1 || p2Dir) && camYaw < 55) camYaw += 3.2f;
    if ((dir == 0 || p2Cima) && camPitch > -18) camPitch -= 2.2f;
    if ((dir == 2 || p2Baixo) && camPitch < 18) camPitch += 2.2f;

    if (botao8Pressionado() && municao < 8) {
      municao = 8;
      tocarSom(pinoBuzzer, 480, 60);
      tocarSom(pinoBuzzer, 760, 70);
      while (botao8Pressionado()) delay(10);
    }

    for (int i = 0; i < 3; i++) {
      alvos[i].yaw += alvos[i].vx;
      if (alvos[i].yaw < -52 || alvos[i].yaw > 52) alvos[i].vx = -alvos[i].vx;
    }

    if ((botaoAPressionado() || p2BotaoA) && municao > 0) {
      while (botaoAPressionado() || p2BotaoA) delay(10);
      municao--;
      recuoFrames = 5;
      flashFrames = 3;
      tocarSom(pinoBuzzer, 1100, 25);
      tocarSom(pinoBuzzer, 260, 35);

      for (int i = 0; i < 3; i++) {
        float sx = 64.0f + (alvos[i].yaw - camYaw) * 2.0f;
        float sy = 32.0f + (alvos[i].pitch - camPitch) * 1.6f;
        int raio = constrain((int)(14.0f / alvos[i].dist), 4, 12);
        if (hypot(sx - 64.0f, sy - 32.0f) <= raio + 2) {
          int ganho = (alvos[i].dist > 2.0f) ? 10 : 5;
          pontos += ganho;
          tocarSom(pinoBuzzer, 1450, 45);
          alvos[i].yaw = random(-48, 49);
          alvos[i].pitch = random(-10, 11);
          alvos[i].dist = random(11, 29) / 10.0f;
          alvos[i].vx = (random(0, 2) ? 1 : -1) * (random(7, 16) / 10.0f);
          break;
        }
      }
    }

    if (recuoFrames > 0) recuoFrames--;
    if (flashFrames > 0) flashFrames--;

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // HUD topo
    display.setCursor(0, 0); display.print(F("FPS:")); display.print(pontos);
    display.setCursor(52, 0); display.print(F("BALA:")); display.print(municao);
    display.setCursor(102, 0); display.print((fim - millis()) / 1000); display.print(F("s"));
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    // Linha do horizonte e grade de perspectiva 3D
    int horizY = constrain(34 - (int)(camPitch * 0.9f), 14, 52);
    display.drawFastHLine(0, horizY, 128, SSD1306_WHITE);
    for (int g = -3; g <= 3; g++) {
      int gxTop = 64 + g * 20 - (int)(camYaw * 0.8f);
      int gxBot = 64 + g * 46 - (int)(camYaw * 1.6f);
      display.drawLine(gxTop, horizY, gxBot, 63, SSD1306_WHITE);
    }

    // Alvos em 3D (tamanho conforme distancia)
    for (int i = 0; i < 3; i++) {
      int sx = (int)(64.0f + (alvos[i].yaw - camYaw) * 2.0f);
      int sy = (int)(32.0f + (alvos[i].pitch - camPitch) * 1.6f);
      int r = constrain((int)(14.0f / alvos[i].dist), 4, 12);
      if (sx + r < 0 || sx - r > 127 || sy + r < 10 || sy - r > 63) continue;
      display.fillCircle(sx, sy, r, SSD1306_BLACK);
      display.drawCircle(sx, sy, r, SSD1306_WHITE);
      if (r >= 6) display.drawCircle(sx, sy, r / 2, SSD1306_WHITE);
      display.fillCircle(sx, sy, 1, SSD1306_WHITE);
    }

    // Mira central (crosshair)
    display.drawFastHLine(59, 32, 4, SSD1306_WHITE);
    display.drawFastHLine(66, 32, 4, SSD1306_WHITE);
    display.drawFastVLine(64, 27, 4, SSD1306_WHITE);
    display.drawFastVLine(64, 34, 4, SSD1306_WHITE);

    // Arma em primeira pessoa na base da tela com recuo e flash
    int gunOffX = (dir == 3 ? -3 : (dir == 1 ? 3 : 0));
    int gunY = 46 + recuoFrames * 2;
    int gx = 64 + gunOffX;
    // Cano e corpo da arma em perspectiva
    display.fillTriangle(gx - 10, 64, gx - 4, gunY, gx + 4, gunY, SSD1306_BLACK);
    display.fillTriangle(gx + 10, 64, gx + 4, gunY, gx - 10, 64, SSD1306_BLACK);
    display.drawLine(gx - 10, 64, gx - 4, gunY, SSD1306_WHITE);
    display.drawLine(gx + 10, 64, gx + 4, gunY, SSD1306_WHITE);
    display.drawFastHLine(gx - 4, gunY, 9, SSD1306_WHITE);
    display.drawFastVLine(gx, gunY - 2, 3, SSD1306_WHITE); // massa de mira

    if (flashFrames > 0) {
      display.drawLine(gx, gunY - 2, gx - 7, gunY - 9, SSD1306_WHITE);
      display.drawLine(gx, gunY - 2, gx + 7, gunY - 9, SSD1306_WHITE);
      display.drawLine(gx, gunY - 2, gx, gunY - 12, SSD1306_WHITE);
    }

    if (municao == 0) {
      display.setCursor(32, 13);
      display.print(F("[8] RECARREGAR"));
    }

    display.display();
    esperarFrameMillis(24);
  }
  darCoins(max(1, pontos / 3), "FIM FPS!");
}

// --- JOGOS DE RACIOCINIO ---

void desenharSwooshNike(int x, int y) {
  display.drawLine(x, y + 5, x + 3, y + 8, SSD1306_WHITE);
  display.drawLine(x + 1, y + 5, x + 3, y + 7, SSD1306_WHITE);
  display.drawLine(x + 3, y + 8, x + 11, y + 1, SSD1306_WHITE);
  display.drawLine(x + 3, y + 7, x + 10, y + 1, SSD1306_WHITE);
  display.drawLine(x + 3, y + 6, x + 9, y + 1, SSD1306_WHITE);
}

void jogarJogoDaSenha() {
  int segredo[4];
  for (int i = 0; i < 4; i++) segredo[i] = random(0, 10);

  int palpite[4] = {0, 0, 0, 0};
  int feedback[4] = {0, 0, 0, 0};
  bool mostrouFeedback = false;
  int pos = 0;
  int tentativas = 8;

  tocarSom(pinoBuzzer, NOTE_C5, 90);
  tocarSom(pinoBuzzer, NOTE_E5, 90);

  while (tentativas > 0) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) {
      pararMusicaFundo();
      tocarSom(pinoBuzzer, NOTE_C4, 120);
      delay(200);
      return;
    }

    int dir = lerDirecaoJoystick();
    if (dir == 0) { palpite[pos] = (palpite[pos] + 1) % 10; tocarSom(pinoBuzzer, 620, 25); esperarVoltarAoCentro(); }
    if (dir == 2) { palpite[pos] = (palpite[pos] + 9) % 10; tocarSom(pinoBuzzer, 520, 25); esperarVoltarAoCentro(); }
    if (dir == 3) { pos = (pos + 3) % 4; tocarSom(pinoBuzzer, 440, 20); esperarVoltarAoCentro(); }
    if (dir == 1) { pos = (pos + 1) % 4; tocarSom(pinoBuzzer, 480, 20); esperarVoltarAoCentro(); }

    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || p2BotaoA || botao8Pressionado()) delay(10);

      bool usadoSeg[4] = {false, false, false, false};
      int certos = 0;

      for (int i = 0; i < 4; i++) {
        if (palpite[i] == segredo[i]) {
          feedback[i] = 3;
          usadoSeg[i] = true;
          certos++;
        } else {
          feedback[i] = 0;
        }
      }

      for (int i = 0; i < 4; i++) {
        if (feedback[i] == 3) continue;
        bool achou = false;
        for (int j = 0; j < 4; j++) {
          if (!usadoSeg[j] && palpite[i] == segredo[j]) {
            usadoSeg[j] = true;
            achou = true;
            break;
          }
        }
        feedback[i] = achou ? 2 : 1;
      }

      mostrouFeedback = true;

      if (certos == 4) {
        tocarSom(pinoBuzzer, NOTE_C5, 110);
        tocarSom(pinoBuzzer, NOTE_E5, 110);
        tocarSom(pinoBuzzer, NOTE_Gs, 220);
        darCoins(25, "SENHA QUEBRADA!");
        return;
      }

      tentativas--;
      if (certos > 0) {
        tocarSom(pinoBuzzer, 980, 90);
        tocarSom(pinoBuzzer, 1240, 120);
      } else {
        tocarSom(pinoBuzzer, 220, 180);
      }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.print(F("SENHA | Tent:"));
    display.print(tentativas);
    display.setCursor(92, 0);
    display.print(F("[A] OK"));
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (int i = 0; i < 4; i++) {
      int boxX = 8 + i * 29;
      if (i == pos) display.drawRect(boxX, 14, 20, 24, SSD1306_WHITE);
      display.setTextSize(2);
      display.setCursor(boxX + 4, 18);
      display.print(palpite[i]);

      if (mostrouFeedback) {
        display.setTextSize(1);
        if (feedback[i] == 3) desenharSwooshNike(boxX + 4, 44);
        else if (feedback[i] == 2) { display.setCursor(boxX + 7, 46); display.print(F("*")); }
        else if (feedback[i] == 1) { display.setCursor(boxX + 7, 46); display.print(F("X")); }
      }
    }
    display.display();
    esperarFrameMillis(25);
  }
  darCoins(2, "SEM TENTATIVAS!");
}

namespace XadrezInterno {
  const char* nomePeca(int8_t p) {
    switch (abs(p)) {
      case 1: return "PEAO";
      case 2: return "CAVALO";
      case 3: return "BISPO";
      case 4: return "TORRE";
      case 5: return "DAMA";
      case 6: return "REI";
      default: return "---";
    }
  }

  void desenharSpritePeca(int x, int y, int8_t p, int scale, bool bgEscura) {
    (void)bgEscura;
    static const uint8_t sprites[6][6] = {
      {0b000000, 0b001100, 0b001100, 0b001100, 0b011110, 0b011110},
      {0b001110, 0b011110, 0b011100, 0b001100, 0b011110, 0b111111},
      {0b001100, 0b011110, 0b001100, 0b001100, 0b011110, 0b111111},
      {0b101101, 0b111111, 0b011110, 0b011110, 0b011110, 0b111111},
      {0b101010, 0b111111, 0b011110, 0b011110, 0b011110, 0b111111},
      {0b001100, 0b011110, 0b001100, 0b011110, 0b011110, 0b111111}
    };
    int idx = abs(p) - 1;
    if (idx < 0 || idx > 5) return;
    for (int r = 0; r < 6; r++) {
      for (int c = 0; c < 6; c++) {
        bool bit = (sprites[idx][r] >> (5 - c)) & 1;
        if (bit) {
          if (p > 0) display.fillRect(x + c * scale, y + r * scale, scale, scale, SSD1306_WHITE);
          else if ((r + c) % 2 == 0 || r == 5 || c == 0 || c == 5) display.fillRect(x + c * scale, y + r * scale, scale, scale, SSD1306_WHITE);
        }
      }
    }
  }

  bool caminhoLivre(const int8_t b[8][8], int r1, int c1, int r2, int c2) {
    int sr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
    int sc = (c2 > c1) ? 1 : (c2 < c1 ? -1 : 0);
    int r = r1 + sr, c = c1 + sc;
    while (r != r2 || c != c2) {
      if (b[r][c] != 0) return false;
      r += sr; c += sc;
    }
    return true;
  }

  bool movimentoValidoBruto(const int8_t b[8][8], int r1, int c1, int r2, int c2) {
    if (r1 == r2 && c1 == c2) return false;
    int8_t p = b[r1][c1];
    int8_t dest = b[r2][c2];
    if (p == 0) return false;
    if (dest != 0 && ((p > 0 && dest > 0) || (p < 0 && dest < 0))) return false;

    int dr = r2 - r1;
    int dc = c2 - c1;
    int adr = abs(dr), adc = abs(dc);
    int tipo = abs(p);

    if (tipo == 1) {
      int dir = (p > 0) ? -1 : 1;
      int startRow = (p > 0) ? 6 : 1;
      if (dc == 0 && dest == 0) {
        if (dr == dir) return true;
        if (r1 == startRow && dr == 2 * dir && b[r1 + dir][c1] == 0) return true;
      }
      if (adc == 1 && dr == dir && dest != 0) return true;
      return false;
    }
    if (tipo == 2) return (adr == 2 && adc == 1) || (adr == 1 && adc == 2);
    if (tipo == 3) return (adr == adc) && caminhoLivre(b, r1, c1, r2, c2);
    if (tipo == 4) return (dr == 0 || dc == 0) && caminhoLivre(b, r1, c1, r2, c2);
    if (tipo == 5) return ((adr == adc) || (dr == 0 || dc == 0)) && caminhoLivre(b, r1, c1, r2, c2);
    if (tipo == 6) return (adr <= 1 && adc <= 1);
    return false;
  }

  void acharRei(const int8_t b[8][8], bool brancas, int &rr, int &rc) {
    int8_t alvo = brancas ? 6 : -6;
    rr = -1; rc = -1;
    for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
      if (b[r][c] == alvo) { rr = r; rc = c; return; }
    }
  }

  bool casaAtacada(const int8_t b[8][8], int r, int c, bool porBrancas) {
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) {
      int8_t p = b[i][j];
      if (porBrancas && p > 0 && movimentoValidoBruto(b, i, j, r, c)) return true;
      if (!porBrancas && p < 0 && movimentoValidoBruto(b, i, j, r, c)) return true;
    }
    return false;
  }

  bool emXeque(const int8_t b[8][8], bool brancas) {
    int rr, rc;
    acharRei(b, brancas, rr, rc);
    if (rr < 0) return true;
    return casaAtacada(b, rr, rc, !brancas);
  }

  bool movimentoLegal(const int8_t b[8][8], int r1, int c1, int r2, int c2) {
    if (!movimentoValidoBruto(b, r1, c1, r2, c2)) return false;
    bool brancas = b[r1][c1] > 0;
    int8_t copia[8][8];
    memcpy(copia, b, sizeof(copia));
    copia[r2][c2] = copia[r1][c1];
    copia[r1][c1] = 0;
    return !emXeque(copia, brancas);
  }

  bool temMovimentoLegal(const int8_t b[8][8], bool brancas) {
    for (int r1 = 0; r1 < 8; r1++) for (int c1 = 0; c1 < 8; c1++) {
      int8_t p = b[r1][c1];
      if ((brancas && p <= 0) || (!brancas && p >= 0)) continue;
      for (int r2 = 0; r2 < 8; r2++) for (int c2 = 0; c2 < 8; c2++) {
        if (movimentoLegal(b, r1, c1, r2, c2)) return true;
      }
    }
    return false;
  }

  bool materialInsuficiente(const int8_t b[8][8]) {
    int menoresB = 0, menoresP = 0;
    int bispoCorB = -1, bispoCorP = -1;
    int qtdBispoB = 0, qtdBispoP = 0;
    for (int r = 0; r < 8; r++) {
      for (int c = 0; c < 8; c++) {
        int8_t p = b[r][c];
        int tipo = abs(p);
        if (tipo == 0 || tipo == 6) continue;
        // Peao, Torre ou Dama permitem mate
        if (tipo == 1 || tipo == 4 || tipo == 5) return false;
        if (p > 0) {
          menoresB++;
          if (tipo == 3) { qtdBispoB++; bispoCorB = (r + c) % 2; }
        } else {
          menoresP++;
          if (tipo == 3) { qtdBispoP++; bispoCorP = (r + c) % 2; }
        }
      }
    }
    // Rei vs Rei
    if (menoresB == 0 && menoresP == 0) return true;
    // Rei + (Bispo ou Cavalo) vs Rei
    if ((menoresB == 1 && menoresP == 0) || (menoresB == 0 && menoresP == 1)) return true;
    // Rei + Bispo vs Rei + Bispo na mesma cor de casa
    if (menoresB == 1 && menoresP == 1 && qtdBispoB == 1 && qtdBispoP == 1 && bispoCorB == bispoCorP) return true;
    return false;
  }

  int valorPeca(int8_t p) {
    switch (abs(p)) {
      case 1: return 10;
      case 2: return 30;
      case 3: return 32;
      case 4: return 50;
      case 5: return 90;
      case 6: return 900;
      default: return 0;
    }
  }
}

void jogarXadrez() {
  using namespace XadrezInterno;

  int8_t board[8][8] = {
    {-4, -2, -3, -5, -6, -3, -2, -4},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 1,  1,  1,  1,  1,  1,  1,  1},
    { 4,  2,  3,  5,  6,  3,  2,  4}
  };

  int curR = 6, curC = 4;
  int selR = -1, selC = -1;
  int8_t pecaSegurada = 0;
  bool turnoBrancas = true;
  bool iaPensando = false;
  unsigned long iaJogaEm = 0;
  const char* statusMsg = "SUA VEZ";

  tocarSom(pinoBuzzer, NOTE_G4, 80);
  tocarSom(pinoBuzzer, NOTE_C5, 110);

  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) {
      pararMusicaFundo();
      tocarSom(pinoBuzzer, NOTE_C4, 120);
      delay(200);
      return;
    }

    if (turnoBrancas) {
      int dir = lerDirecaoJoystick();
      if (dir == 0) { curR = (curR + 7) % 8; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
      if (dir == 2) { curR = (curR + 1) % 8; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
      if (dir == 3) { curC = (curC + 7) % 8; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
      if (dir == 1) { curC = (curC + 1) % 8; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }

      if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
        while (botaoAPressionado() || p2BotaoA || botao8Pressionado()) delay(10);

        if (selR == -1) {
          if (board[curR][curC] > 0) {
            selR = curR; selC = curC;
            pecaSegurada = board[curR][curC];
            statusMsg = "SOLTAR ONDE?";
            tocarSom(pinoBuzzer, 880, 45);
          } else {
            statusMsg = "SO BRANCAS";
            tocarSom(pinoBuzzer, 260, 90);
          }
        } else {
          if (curR == selR && curC == selC) {
            selR = -1; selC = -1; pecaSegurada = 0;
            statusMsg = "SOLTOU";
            tocarSom(pinoBuzzer, 420, 40);
          } else if (movimentoLegal(board, selR, selC, curR, curC)) {
            bool capturou = (board[curR][curC] != 0);
            board[curR][curC] = board[selR][selC];
            board[selR][selC] = 0;
            if (curR == 0 && board[curR][curC] == 1) board[curR][curC] = 5;

            selR = -1; selC = -1; pecaSegurada = 0;
            turnoBrancas = false;
            iaPensando = true;
            iaJogaEm = millis() + random(500, 2001);

            if (capturou) { tocarSom(pinoBuzzer, 1180, 70); tocarSom(pinoBuzzer, 1420, 90); }
            else { tocarSom(pinoBuzzer, 760, 60); }

            if (materialInsuficiente(board)) {
              darCoins(12, "EMPATE MATERIAL!");
              return;
            }
            if (emXeque(board, false)) {
              if (!temMovimentoLegal(board, false)) {
                tocarSom(pinoBuzzer, NOTE_C5, 120); tocarSom(pinoBuzzer, NOTE_E5, 120); tocarSom(pinoBuzzer, NOTE_Gs, 260);
                darCoins(40, "XEQUE-MATE!");
                return;
              }
              statusMsg = "XEQUE! IA...";
              tocarSom(pinoBuzzer, 1320, 140);
            } else if (!temMovimentoLegal(board, false)) {
              darCoins(15, "AFOGAMENTO!");
              return;
            } else {
              statusMsg = "IA PENSANDO";
            }
          } else {
            statusMsg = "ILEGAL!";
            tocarSom(pinoBuzzer, 200, 120);
          }
        }
      }
    } else if (iaPensando && millis() >= iaJogaEm) {
      iaPensando = false;
      int bestScore = -99999;
      int br1 = -1, bc1 = -1, br2 = -1, bc2 = -1;
      for (int r1 = 0; r1 < 8; r1++) for (int c1 = 0; c1 < 8; c1++) {
        if (board[r1][c1] >= 0) continue;
        for (int r2 = 0; r2 < 8; r2++) for (int c2 = 0; c2 < 8; c2++) {
          if (!movimentoLegal(board, r1, c1, r2, c2)) continue;
          int score = valorPeca(board[r2][c2]) * 10 + (r2 * 2) + random(-6, 7);
          if (score > bestScore) { bestScore = score; br1 = r1; bc1 = c1; br2 = r2; bc2 = c2; }
        }
      }

      if (br1 == -1) {
        darCoins(40, emXeque(board, false) ? "XEQUE-MATE!" : "EMPATE!");
        return;
      }

      bool capturou = (board[br2][bc2] > 0);
      board[br2][bc2] = board[br1][bc1];
      board[br1][bc1] = 0;
      if (br2 == 7 && board[br2][bc2] == -1) board[br2][bc2] = -5;

      turnoBrancas = true;
      tocarSom(pinoBuzzer, capturou ? 460 : 580, capturou ? 90 : 60);

      if (materialInsuficiente(board)) {
        darCoins(12, "EMPATE MATERIAL!");
        return;
      }
      if (emXeque(board, true)) {
        if (!temMovimentoLegal(board, true)) {
          tocarSom(pinoBuzzer, 180, 350);
          darCoins(5, "MATE PRETAS!");
          return;
        }
        statusMsg = "XEQUE EM VC";
        tocarSom(pinoBuzzer, 320, 160);
      } else if (!temMovimentoLegal(board, true)) {
        darCoins(10, "EMPATE!");
        return;
      } else {
        statusMsg = "SUA VEZ";
      }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    const int cell = 8;
    for (int r = 0; r < 8; r++) {
      for (int c = 0; c < 8; c++) {
        int x = c * cell;
        int y = r * cell;
        bool escura = ((r + c) % 2 == 1);
        if (escura) display.drawRect(x, y, cell, cell, SSD1306_WHITE);
        int8_t p = board[r][c];
        if (p != 0) desenharSpritePeca(x + 1, y + 1, p, 1, escura);
      }
    }

    if (selR != -1) display.drawRect(selC * cell, selR * cell, cell, cell, SSD1306_WHITE);
    display.drawRect(curC * cell + 1, curR * cell + 1, cell - 2, cell - 2, SSD1306_WHITE);

    display.setCursor(68, 1);
    display.print(F("MAO:"));
    display.drawRect(68, 10, 20, 20, SSD1306_WHITE);
    int8_t pecaMostrar = (pecaSegurada != 0) ? pecaSegurada : board[curR][curC];
    if (pecaMostrar != 0) {
      desenharSpritePeca(72, 14, pecaMostrar, 2, false);
    }

    display.setCursor(68, 33);
    if (pecaSegurada != 0) display.print(nomePeca(pecaSegurada));
    else display.print(F("---"));
    display.setCursor(68, 44);
    display.print(statusMsg);
    display.setCursor(68, 55);
    display.print(F("[B] Sair"));

    display.display();
    esperarFrameMillis(25);
  }
}

void jogarCortaFios() {
  int fioCerto = random(0, 4), sel = 0;
  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0) { sel = (sel + 3) % 4; tocarSom(pinoBuzzer, 550, 20); esperarVoltarAoCentro(); }
    if (dir == 2) { sel = (sel + 1) % 4; tocarSom(pinoBuzzer, 500, 20); esperarVoltarAoCentro(); }
    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (sel == fioCerto) { tocarSom(pinoBuzzer, 1200, 200); darCoins(15, "BOMBA DESARMADA!"); return; }
      tocarSom(pinoBuzzer, 140, 500); darCoins(0, "BOOM!"); return;
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("CORTA FIOS"));
    for (int i = 0; i < 4; i++) {
      display.setCursor(12, 18 + i * 11);
      display.print(sel == i ? F("> FIO ") : F("  FIO "));
      display.print(i + 1);
    }
    display.display(); esperarFrameMillis(25);
  }
}

void jogarCampoMinado() {
  bool mina[5][5] = {{false}};
  bool revelado[5][5] = {{false}};
  for (int m = 0; m < 5; m++) mina[random(0, 5)][random(0, 5)] = true;
  int cx = 0, cy = 0, seguros = 0;

  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0) { cy = (cy + 4) % 5; esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 5; esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 4) % 5; esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 5; esperarVoltarAoCentro(); }

    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (mina[cy][cx]) { tocarSom(pinoBuzzer, 140, 500); darCoins(max(1, seguros), "EXPLODIU!"); return; }
      if (!revelado[cy][cx]) { revelado[cy][cx] = true; seguros++; tocarSom(pinoBuzzer, 950, 30); }
      if (seguros >= 18) { darCoins(25, "CAMPO LIMPO!"); return; }
    }

    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("MINAS | Seg:")); display.print(seguros);
    for (int r = 0; r < 5; r++) {
      for (int c = 0; c < 5; c++) {
        int x = 34 + c * 12, y = 13 + r * 10;
        if (revelado[r][c]) display.drawRect(x, y, 10, 8, SSD1306_WHITE);
        else display.fillRect(x, y, 10, 8, SSD1306_WHITE);
      }
    }
    display.drawRect(32 + cx * 12, 11 + cy * 10, 14, 12, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarJogoDaVelha() {
  int g[3][3] = {{0}}, cx = 0, cy = 0, turno = 1;
  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0) { cy = (cy + 2) % 3; esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 3; esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 2) % 3; esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 3; esperarVoltarAoCentro(); }
    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (g[cy][cx] == 0) { g[cy][cx] = turno; turno = -turno; tocarSom(pinoBuzzer, 750, 40); }
    }
    for (int i = 0; i < 3; i++) {
      int sL = g[i][0] + g[i][1] + g[i][2], sC = g[0][i] + g[1][i] + g[2][i];
      if (sL == 3 || sC == 3) { darCoins(15, "X VENCEU!"); return; }
      if (sL == -3 || sC == -3) { darCoins(5, "O VENCEU!"); return; }
    }
    int d1 = g[0][0] + g[1][1] + g[2][2], d2 = g[0][2] + g[1][1] + g[2][0];
    if (d1 == 3 || d2 == 3) { darCoins(15, "X VENCEU!"); return; }
    if (d1 == -3 || d2 == -3) { darCoins(5, "O VENCEU!"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("VELHA"));
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) {
      display.setCursor(38 + c * 20, 16 + r * 15);
      display.print(g[r][c] == 1 ? F("X") : (g[r][c] == -1 ? F("O") : F(".")));
    }
    display.drawRect(35 + cx * 20, 13 + cy * 15, 13, 13, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarMatematica() {
  int pontos = 0;
  for (int q = 0; q < 8; q++) {
    int a = random(2, 15), b = random(2, 15), resp = a + b, pal = resp - 2;
    while (true) {
      atualizarMusicaFundo(true);
      processarControleP2();
      if (botaoBPressionado()) { darCoins(pontos * 3, "MATEMATICA"); return; }
      int dir = lerDirecaoJoystick();
      if (dir == 0) { pal++; esperarVoltarAoCentro(); }
      if (dir == 2) { pal--; esperarVoltarAoCentro(); }
      if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        if (pal == resp) { pontos++; tocarSom(pinoBuzzer, 1100, 80); }
        else { tocarSom(pinoBuzzer, 200, 250); }
        break;
      }
      display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0); display.print(F("MATH ")); display.print(q + 1); display.print(F("/8 Pts:")); display.print(pontos);
      display.setCursor(16, 20); display.print(a); display.print(F(" + ")); display.print(b); display.print(F(" = ?"));
      display.setTextSize(2); display.setCursor(44, 38); display.print(pal);
      display.display(); esperarFrameMillis(25);
    }
  }
  darCoins(pontos * 4, "FIM MATH!");
}

void jogarDesenhar() {
  int tela[6][16] = {{0}}, cx = 0, cy = 0;
  while (true) {
    processarControleP2();
    if (botaoBPressionado()) return;
    int dir = lerDirecaoJoystick();
    if (dir == 0) { cy = (cy + 5) % 6; esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 6; esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 15) % 16; esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 16; esperarVoltarAoCentro(); }
    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      tela[cy][cx] = 1 - tela[cy][cx];
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("PIXEL ART [B] Sair"));
    for (int r = 0; r < 6; r++) for (int c = 0; c < 16; c++) if (tela[r][c]) display.fillRect(c * 8, 13 + r * 8, 6, 6, SSD1306_WHITE);
    display.drawRect(cx * 8, 13 + cy * 8, 8, 8, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogar2048() {
  int g[4][4] = {{0}};
  g[random(0, 4)][random(0, 4)] = 2; g[random(0, 4)][random(0, 4)] = 2;
  int score = 0;
  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { darCoins(max(1, score / 10), "2048"); return; }
    int dir = lerDirecaoJoystick();
    if (dir != -1) {
      esperarVoltarAoCentro();
      if (dir == 3 || dir == 1) {
        for (int r = 0; r < 4; r++) {
          int linha[4] = {0}, idx = (dir == 3) ? 0 : 3, passo = (dir == 3) ? 1 : -1;
          for (int k = 0; k < 4; k++) { int c = (dir == 3) ? k : 3 - k; if (g[r][c]) { linha[idx] = g[r][c]; idx += passo; } }
          for (int c = 0; c < 4; c++) g[r][c] = linha[c];
        }
      }
      int er = random(0, 4), ec = random(0, 4);
      if (g[er][ec] == 0) g[er][ec] = 2;
      score += 4;
      tocarSom(pinoBuzzer, 700, 25);
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("2048 Score:")); display.print(score);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      display.setCursor(4 + c * 31, 14 + r * 12);
      if (g[r][c]) display.print(g[r][c]); else display.print(F("."));
    }
    display.display(); esperarFrameMillis(30);
  }
}

void jogarMemoria() {
  int seq[10], len = 1;
  for (int i = 0; i < 10; i++) seq[i] = random(0, 4);
  while (len <= 10) {
    for (int i = 0; i < len; i++) {
      display.clearDisplay(); display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
      display.setCursor(48, 22);
      const char* setas[4] = {"^", ">", "v", "<"};
      display.print(setas[seq[i]]); display.display();
      tocarSom(pinoBuzzer, 500 + seq[i] * 180, 260); delay(160);
    }
    for (int i = 0; i < len; i++) {
      int entrada = -1;
      while (entrada == -1) {
        if (botaoBPressionado()) return;
        entrada = lerDirecaoJoystick(); esperarFrameMillis(15);
      }
      esperarVoltarAoCentro();
      if (entrada != seq[i]) { tocarSom(pinoBuzzer, 160, 400); darCoins(len * 2, "ERROU SEQ!"); return; }
      tocarSom(pinoBuzzer, 900, 120);
    }
    len++; delay(500);
  }
  darCoins(30, "MEMORIA TOP!");
}

void jogarReflexoDuplo() {
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 24); display.print(F("AGUARDE O AGORA...")); display.display();
  delay(random(1800, 4200));
  display.clearDisplay(); display.setTextSize(2); display.setCursor(32, 22); display.print(F("AGORA!")); display.display();
  unsigned long t0 = millis();
  while (!botaoAPressionado() && !botao8Pressionado()) { if (botaoBPressionado()) return; delay(5); }
  unsigned long ms = millis() - t0;
  darCoins(ms < 400 ? 15 : 6, "REFLEXO 2X!");
}

void jogarBlackjack() {
  int mao = random(2, 12) + random(2, 12);
  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0 || botaoAPressionado() || botao8Pressionado()) {
      esperarVoltarAoCentro(); while (botaoAPressionado() || botao8Pressionado()) delay(10);
      mao += random(1, 11); tocarSom(pinoBuzzer, 850, 60);
      if (mao > 21) { darCoins(0, "ESTOUROU!"); return; }
      if (mao == 21) { darCoins(25, "BLACKJACK!"); return; }
    }
    if (dir == 1) {
      int banca = random(16, 22);
      if (mao >= banca) darCoins(15, "VOCE GANHOU!");
      else darCoins(2, "BANCA GANHOU");
      return;
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("21 | Mao: ")); display.print(mao);
    display.setCursor(0, 28); display.print(F("[A/Cima] Comprar"));
    display.setCursor(0, 42); display.print(F("[Dir] Parar"));
    display.display(); esperarFrameMillis(25);
  }
}

void jogarFugaPrisao() {
  int px = 10, py = 32, gx = 100, gy = 32, passos = 0;
  while (passos < 60) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0 && py > 14) py -= 3; if (dir == 2 && py < 58) py += 3;
    if (dir == 3 && px > 4) px -= 3; if (dir == 1 && px < 122) px += 3;
    if (gx < px) gx += 2; else if (gx > px) gx -= 2;
    if (gy < py) gy += 2; else if (gy > py) gy -= 2;
    passos++;
    if (abs(px - gx) < 5 && abs(py - gy) < 5) { darCoins(max(1, passos / 5), "CAPTURADO!"); return; }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("FUGA ")); display.print(passos); display.print(F("/60"));
    desenharPlayerEmJogo(px, py);
    display.fillRect(gx - 3, gy - 3, 6, 6, SSD1306_WHITE);
    display.display(); esperarFrameMillis(35);
  }
  darCoins(25, "FUGIU!");
}

void rodarEditorOuJogarMapa(int slotMapa) {
  int mapa[6][48]; carregarMapaDaEEPROM(slotMapa, mapa);
  int cx = 0, cy = 0;
  while (true) {
    processarControleP2();
    if (botaoBPressionado()) { salvarMapaNaEEPROM(slotMapa, mapa); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0) { cy = (cy + 5) % 6; esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 6; esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 15) % 16; esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 16; esperarVoltarAoCentro(); }
    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      mapa[cy][cx] = (mapa[cy][cx] + 1) % 3;
      tocarSom(pinoBuzzer, 780, 25);
    }
    display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("MAPA ")); display.print(slotMapa + 1);
    for (int r = 0; r < 6; r++) for (int c = 0; c < 16; c++) if (mapa[r][c] == 1) display.fillRect(c * 8, 14 + r * 8, 6, 6, SSD1306_WHITE);
    display.drawRect(cx * 8, 14 + cy * 8, 8, 8, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void gerenciarArmazenamento(int slot) {
  deletarMapaDaEEPROM(slot);
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(16, 28); display.print(F("SLOT ")); display.print(slot + 1); display.print(F(" LIMPO!"));
  display.display(); delay(1000);
}

// --- BEDWARS 2D (MAPA 500x500, 4 ILHAS DIAMANTE, 1 ESMERALDA, NPC LOJA, MODOS) ---
struct BlocoBW {
  uint16_t x, y;
};
const int MAX_BLOCOS_BW = 600;
BlocoBW blocosBW[MAX_BLOCOS_BW];
int qtdBlocosBW = 0;

// =========================================================================
// JOGO 18 (ACAO): BEDWARS 3D (Primeira Pessoa)
// Joy: Camera/Mover | A: Colocar Bloco / Abrir Loja na Mira | 8: Bater | B: Sair
// =========================================================================
struct Bw3dBot {
  float x, y;
  int8_t time;
  int8_t hp;
  bool vivo;
  unsigned long respawnAte;
  unsigned long ultimoAtk;
};

void jogarBedWars3D() {
  // 1. Selecionar modo: SOLO, DUOS, SQUADS, 1v1
  int modoBW = 0;
  const char* nomesModo[4] = {"SOLO (4x1)", "DUOS (4x2)", "SQUADS (4x4)", "1v1 (2x1)"};
  while (true) {
    processarControleP2();
    if (botaoBPressionado() || p2BotaoB) { tocarSom(pinoBuzzer, 380, 40); delay(180); return; }
    int d = lerDirecaoJoystick();
    if (d == 2 || d == 1 || p2Baixo || p2Dir) { modoBW = (modoBW + 1) % 4; tocarSom(pinoBuzzer, 620, 25); esperarVoltarAoCentro(); esperarFrameMillis(150); }
    if (d == 0 || d == 3 || p2Cima || p2Esq) { modoBW = (modoBW + 3) % 4; tocarSom(pinoBuzzer, 540, 25); esperarVoltarAoCentro(); esperarFrameMillis(150); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado() || p2BotaoA) { processarControleP2(); delay(10); }
      tocarSom(pinoBuzzer, 920, 60);
      break;
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(16, 2); display.print(F("BEDWARS 3D - MODO"));
    display.drawFastHLine(0, 12, 128, SSD1306_WHITE);
    for (int i = 0; i < 4; i++) {
      display.setCursor(10, 18 + i * 11);
      display.print(modoBW == i ? F("> ") : F("  "));
      display.print(nomesModo[i]);
    }
    display.display();
    esperarFrameMillis(25);
  }

  // Mapa 24x24:
  // 0 = vazio (void), 1 = ilha/bloco chao, 2 = parede/bloco colocado, 3 = Loja NPC, 4 = Cama P1, 5 = Cama Inimiga, 6 = Gerador Centro
  static uint8_t mapa[24][24];
  memset(mapa, 0, sizeof(mapa));

  // Ilha Time 0 (Jogador - Sul: x=9..14, y=18..22)
  for (int y = 18; y <= 22; y++) for (int x = 9; x <= 14; x++) mapa[y][x] = 1;
  mapa[21][11] = 4; // Sua Cama
  mapa[19][13] = 3; // Sua Loja NPC

  // Ilha Time 1 (Inimigo Norte: x=9..14, y=1..5)
  for (int y = 1; y <= 5; y++) for (int x = 9; x <= 14; x++) mapa[y][x] = 1;
  mapa[2][11] = 5;  // Cama Inimiga 1
  mapa[4][13] = 3;  // Loja Inimiga

  // Ilha Central (Esmeralda: x=9..14, y=9..14)
  for (int y = 9; y <= 14; y++) for (int x = 9; x <= 14; x++) mapa[y][x] = 1;
  mapa[11][11] = 6; // Gerador Esmeralda

  // Ilhas Extras (Oeste e Leste) se nao for 1v1
  bool tem4Times = (modoBW != 3);
  if (tem4Times) {
    for (int y = 9; y <= 14; y++) for (int x = 1; x <= 5; x++) mapa[y][x] = 1;
    mapa[11][2] = 5; mapa[10][4] = 3;
    for (int y = 9; y <= 14; y++) for (int x = 18; x <= 22; x++) mapa[y][x] = 1;
    mapa[11][21] = 5; mapa[10][19] = 3;
  }

  // Pontes iniciais finas (1 bloco) ligando as ilhas ao centro para facilitar acao 3D
  for (int y = 6; y <= 8; y++) mapa[y][11] = 1;
  for (int y = 15; y <= 17; y++) mapa[y][11] = 1;
  if (tem4Times) {
    for (int x = 6; x <= 8; x++) mapa[11][x] = 1;
    for (int x = 15; x <= 17; x++) mapa[11][x] = 1;
  }

  // Estado do Jogador
  float px = 11.5f, py = 20.2f, pang = -1.57f;
  int hp = 20, maxHp = 20;
  int ferro = 16 + upgBedWars * 8, diamante = 0, esmeralda = 0, blocos = 16;
  int nivelEspada = 0; // 0=Madeira(4), 1=Pedra(6), 2=Ferro(8), 3=Diamante(11)
  int nivelArmadura = 0; // 0=Couro, 1=Ferro(-2 dano), 2=Diamante(-4 dano)
  bool suaCamaViva = true;
  int camasInimigas = tem4Times ? 3 : 1;

  // Bots Inimigos (ate 4 bots ativos)
  int numBots = (modoBW == 3) ? 1 : (modoBW == 0 ? 3 : 4);
  Bw3dBot bots[4];
  float spawnBX[4] = {11.5f, 3.5f, 20.5f, 12.5f};
  float spawnBY[4] = {3.5f, 11.5f, 11.5f, 4.5f};
  for (int i = 0; i < numBots; i++) {
    bots[i] = {spawnBX[i], spawnBY[i], (int8_t)(i + 1), 20, true, 0, 0};
  }

  unsigned long ultimoGen = millis(), ultimoAtk = 0, ultimoBloco = 0, ultimoDano = 0;
  unsigned long bPressStart = 0, msgAte = 0;
  const char* msgHud = "";
  float zBuf[32];

  while (true) {
    processarControleP2();
    atualizarMusicaFundo(true);
    unsigned long agora = millis();

    // Segurar B por 0.9s sai para o menu
    if (botaoBPressionado() || p2BotaoB) {
      if (bPressStart == 0) bPressStart = agora;
      if (agora - bPressStart > 900) {
        tocarSom(pinoBuzzer, 360, 50);
        return;
      }
    } else {
      bPressStart = 0;
    }

    // Geradores de recursos (Ferro na sua ilha, Esmeralda no centro)
    if (agora - ultimoGen > 1500) {
      ultimoGen = agora;
      if (py >= 18.0f && px >= 9.0f && px <= 15.0f) ferro = min(99, ferro + 2);
      if (px >= 9.0f && px <= 15.0f && py >= 9.0f && py <= 15.0f) {
        esmeralda = min(20, esmeralda + 1);
        diamante = min(20, diamante + 1);
      }
    }

    // Joystick move a camera (Esq/Dir gira camera, Cima/Baixo anda pra frente/tras)
    int dir = lerDirecaoJoystick();
    if (dir == 3 || p2Esq) pang -= 0.11f;
    if (dir == 1 || p2Dir) pang += 0.11f;

    float nx = px, ny = py;
    float vel = 0.14f;
    if (dir == 0 || p2Cima)  { nx += cos(pang) * vel; ny += sin(pang) * vel; }
    if (dir == 2 || p2Baixo) { nx -= cos(pang) * vel; ny -= sin(pang) * vel; }

    int mx = (int)nx, my = (int)ny;
    if (mx >= 0 && mx < 24 && my >= 0 && my < 24) {
      uint8_t celX = mapa[(int)py][mx];
      uint8_t celY = mapa[my][(int)px];
      // Nao atravessa blocos altos (2), loja (3) ou camas (4,5); anda em chao (1), gerador (6), ponte colocada (7) ou void (0)
      if (celX == 1 || celX == 6 || celX == 7 || celX == 0) px = nx;
      if (celY == 1 || celY == 6 || celY == 7 || celY == 0) py = ny;
    }

    // Queda no Void (celula == 0)
    if (px < 0 || px >= 24 || py < 0 || py >= 24 || mapa[(int)py][(int)px] == 0) {
      tocarSom(pinoBuzzer, 160, 140);
      if (suaCamaViva) {
        px = 11.5f; py = 20.2f; pang = -1.57f; hp = maxHp;
        msgHud = "CAIU NO VOID! RESPAWN"; msgAte = agora + 1300;
      } else {
        display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(16, 22); display.print(F("ELIMINADO NO VOID!"));
        display.setCursor(20, 38); display.print(F("Sua cama caiu!"));
        display.display(); delay(1800); return;
      }
    }

    // Raycast central para saber o que o jogador esta mirando (Loja, Cama ou Bloco)
    uint8_t alvoMira = 0;
    int alvoX = -1, alvoY = -1;
    float alvoDist = 99.0f;
    for (float d = 0.4f; d < 4.2f; d += 0.2f) {
      int tx = (int)(px + cos(pang) * d);
      int ty = (int)(py + sin(pang) * d);
      if (tx < 0 || tx >= 24 || ty < 0 || ty >= 24) break;
      uint8_t c = mapa[ty][tx];
      if (c >= 2 && c <= 5) {
        alvoMira = c; alvoX = tx; alvoY = ty; alvoDist = d;
        break;
      }
    }

    // BOTAO A: se mirando na Loja (3) abre a Loja; senao coloca Bloco!
    if ((botaoAPressionado() || p2BotaoA) && agora - ultimoBloco > 320) {
      ultimoBloco = agora;
      if (alvoMira == 3 && alvoDist < 3.6f) {
        // Abrir Loja NPC!
        while (botaoAPressionado() || p2BotaoA) { processarControleP2(); delay(10); }
        int itemLoja = 0;
        const char* itensLoja[5] = {
          "16 Blocos (4 Fe)",
          "Esp. Pedra (10 Fe)",
          "Esp. Ferro (2 Di)",
          "Armadura (2 Di)",
          "Esp. Diam (2 Em)"
        };
        while (true) {
          processarControleP2();
          int dl = lerDirecaoJoystick();
          if (dl == 0 || p2Cima) { itemLoja = (itemLoja + 4) % 5; tocarSom(pinoBuzzer, 620, 20); esperarVoltarAoCentro(); esperarFrameMillis(150); }
          if (dl == 2 || p2Baixo) { itemLoja = (itemLoja + 1) % 5; tocarSom(pinoBuzzer, 560, 20); esperarVoltarAoCentro(); esperarFrameMillis(150); }
          if (botaoBPressionado() || p2BotaoB) {
            while (botaoBPressionado() || p2BotaoB) { processarControleP2(); delay(10); }
            break;
          }
          if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
            while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) { processarControleP2(); delay(10); }
            bool comprou = false;
            if (itemLoja == 0 && ferro >= 4) { ferro -= 4; blocos = min(64, blocos + 16); comprou = true; }
            else if (itemLoja == 1 && ferro >= 10 && nivelEspada < 1) { ferro -= 10; nivelEspada = 1; comprou = true; }
            else if (itemLoja == 2 && diamante >= 2 && nivelEspada < 2) { diamante -= 2; nivelEspada = 2; comprou = true; }
            else if (itemLoja == 3 && diamante >= 2 && nivelArmadura < 2) { diamante -= 2; nivelArmadura++; comprou = true; }
            else if (itemLoja == 4 && esmeralda >= 2 && nivelEspada < 3) { esmeralda -= 2; nivelEspada = 3; comprou = true; }
            tocarSom(pinoBuzzer, comprou ? 1046 : 220, 50);
          }
          display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
          display.setCursor(0, 0);
          display.print(F("SHEREX Fe:")); display.print(ferro);
          display.print(F(" Di:")); display.print(diamante);
          display.print(F(" Em:")); display.print(esmeralda);
          display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
          for (int i = 0; i < 5; i++) {
            display.setCursor(0, 12 + i * 9);
            display.print(itemLoja == i ? F(">") : F(" "));
            display.print(itensLoja[i]);
          }
          display.setCursor(0, 56); display.print(F("[A] Comprar  [B] Sair"));
          display.display();
          esperarFrameMillis(25);
        }
      } else if (blocos > 0) {
        // Colocar bloco de ponte/parede na frente do jogador
        int bx = (int)(px + cos(pang) * 1.35f);
        int by = (int)(py + sin(pang) * 1.35f);
        if (bx >= 1 && bx < 23 && by >= 1 && by < 23) {
          if (mapa[by][bx] == 0) {
            mapa[by][bx] = 7; // cria bloco de ponte colocado sobre o void!
            blocos--;
            tocarSom(pinoBuzzer, 520, 25);
            msgHud = "BLOCO PONTE COLOCADO!"; msgAte = agora + 700;
          } else if ((mapa[by][bx] == 1 || mapa[by][bx] == 7) && !(bx == (int)px && by == (int)py)) {
            mapa[by][bx] = 2; // coloca muro/protecao!
            blocos--;
            tocarSom(pinoBuzzer, 460, 25);
            msgHud = "BLOCO COLOCADO!"; msgAte = agora + 700;
          }
        }
      } else {
        tocarSom(pinoBuzzer, 200, 30);
        msgHud = "SEM BLOCOS! VA A LOJA"; msgAte = agora + 900;
      }
    }

    // BOTAO 8: Bater (atacar bots inimigos ou quebrar cama/bloco inimigo!)
    if ((botao8Pressionado() || p2Botao8) && agora - ultimoAtk > 350) {
      ultimoAtk = agora;
      tocarSom(pinoBuzzer, 340, 30);
      int dano = (nivelEspada == 0) ? 4 : (nivelEspada == 1 ? 6 : (nivelEspada == 2 ? 8 : 11));
      bool acertouBot = false;

      for (int i = 0; i < numBots; i++) {
        if (!bots[i].vivo) continue;
        float dx = bots[i].x - px, dy = bots[i].y - py;
        float dist = hypot(dx, dy);
        float angB = atan2(dy, dx) - pang;
        while (angB > 3.14159f) angB -= 6.28318f;
        while (angB < -3.14159f) angB += 6.28318f;
        if (dist < 2.6f && fabs(angB) < 0.52f) {
          bots[i].hp -= dano;
          bots[i].x += (dx / max(0.2f, dist)) * 0.55f;
          bots[i].y += (dy / max(0.2f, dist)) * 0.55f;
          tocarSom(pinoBuzzer, 680, 40);
          acertouBot = true;
          if (bots[i].hp <= 0) {
            bots[i].vivo = false;
            bots[i].respawnAte = agora + 6000;
            ferro = min(99, ferro + 6);
            msgHud = "BOT ELIMINADO! +6Fe"; msgAte = agora + 1100;
          }
          break;
        }
      }

      if (!acertouBot && alvoDist < 2.5f) {
        if (alvoMira == 5 && alvoX >= 0) {
          mapa[alvoY][alvoX] = 1;
          camasInimigas--;
          tocarSom(pinoBuzzer, 1046, 90);
          tocarSom(pinoBuzzer, 1318, 90);
          msgHud = "CAMA INIMIGA QUEBRADA!"; msgAte = agora + 1500;
          if (camasInimigas <= 0) {
            darCoins(12, "VITORIA BEDWARS 3D!");
            display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
            display.setCursor(16, 20); display.print(F("VITORIA BEDWARS 3D!"));
            display.setCursor(14, 38); display.print(F("Todas camas caidas!"));
            display.display(); delay(2000); return;
          }
        } else if (alvoMira == 2 && alvoX >= 0) {
          mapa[alvoY][alvoX] = 1;
          blocos = min(64, blocos + 1);
          tocarSom(pinoBuzzer, 400, 30);
        }
      }
    }

    // Atualizar IA dos Bots
    for (int i = 0; i < numBots; i++) {
      if (!bots[i].vivo) {
        if (camasInimigas > 0 && agora > bots[i].respawnAte) {
          bots[i].x = spawnBX[i]; bots[i].y = spawnBY[i];
          bots[i].hp = 20; bots[i].vivo = true;
        }
        continue;
      }
      float dx = px - bots[i].x, dy = py - bots[i].y;
      float dist = hypot(dx, dy);
      if (dist < 10.0f && dist > 0.75f) {
        float bx = bots[i].x + (dx / dist) * 0.048f;
        float by = bots[i].y + (dy / dist) * 0.048f;
        if (bx >= 1 && bx < 23 && by >= 1 && by < 23) {
          uint8_t bcx = mapa[(int)bots[i].y][(int)bx];
          uint8_t bcy = mapa[(int)by][(int)bots[i].x];
          if (bcx == 1 || bcx == 6 || bcx == 7) bots[i].x = bx;
          if (bcy == 1 || bcy == 6 || bcy == 7) bots[i].y = by;
        }
      }
      if (dist < 1.15f && agora - bots[i].ultimoAtk > 950) {
        bots[i].ultimoAtk = agora;
        int danoRec = max(1, 5 - nivelArmadura * 2);
        hp -= danoRec;
        tocarSom(pinoBuzzer, 150, 70);
        if (hp <= 0) {
          if (suaCamaViva) {
            px = 11.5f; py = 20.2f; pang = -1.57f; hp = maxHp;
            msgHud = "MORREU! RESPAWN NA CAMA"; msgAte = agora + 1300;
          } else {
            display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
            display.setCursor(22, 26); display.print(F("FIM DE JOGO!"));
            display.display(); delay(1600); return;
          }
        }
      }
    }

    // ===== RENDERIZACAO 3D RAYCASTER + CHAO/BORDAS + BLOCOS TEXTURIZADOS =====
    display.clearDisplay();
    // Horizonte pontilhado discreto
    for (int hx = 0; hx < 128; hx += 4) display.drawPixel(hx, 33, SSD1306_WHITE);

    for (int col = 0; col < 32; col++) {
      float rayAng = (pang - 0.54f) + ((float)col / 31.0f) * 1.08f;
      float rx = cos(rayAng), ry = sin(rayAng);
      float cosCorr = cos(rayAng - pang);
      if (cosCorr < 0.2f) cosCorr = 0.2f;
      int x0 = col * 4;

      // 1) Raycast de objetos altos (blocos colocados, loja, camas)
      float dist = 0.15f;
      uint8_t hit = 0;
      float hitFx = 0.0f, hitFy = 0.0f;
      while (dist < 12.0f) {
        float wx = px + rx * dist;
        float wy = py + ry * dist;
        int tx = (int)wx;
        int ty = (int)wy;
        if (tx < 0 || tx >= 24 || ty < 0 || ty >= 24) break;
        uint8_t c = mapa[ty][tx];
        if (c == 2 || c == 4 || c == 5) {
          hit = c;
          hitFx = wx - floor(wx);
          hitFy = wy - floor(wy);
          break;
        }
        dist += 0.15f;
      }
      float perpDist = dist * cosCorr;
      if (perpDist < 0.25f) perpDist = 0.25f;
      zBuf[col] = perpDist;

      // 2) Floor-casting (y = 35..53, passo 2px): mostra chao da ilha, BORDA luminosa do void e ponte colocada!
      for (int y = 35; y <= 53; y += 2) {
        float rowDist = (19.0f / (float)(y - 33)) / cosCorr;
        if (rowDist > 10.5f || (hit != 0 && rowDist >= dist)) continue;
        float wx = px + rx * rowDist;
        float wy = py + ry * rowDist;
        int fx = (int)wx, fy = (int)wy;
        if (fx < 0 || fx >= 24 || fy < 0 || fy >= 24) continue;
        uint8_t fc = mapa[fy][fx];
        if (fc == 0) continue; // Void = preto total!

        // Checa se esta na borda de uma ilha (vizinho eh void)
        bool ehBorda = false;
        if (fx == 0 || fx == 23 || fy == 0 || fy == 23 ||
            mapa[fy][fx - 1] == 0 || mapa[fy][fx + 1] == 0 ||
            mapa[fy - 1][fx] == 0 || mapa[fy + 1][fx] == 0) {
          float fracX = wx - floor(wx);
          float fracY = wy - floor(wy);
          if ((fx > 0 && mapa[fy][fx - 1] == 0 && fracX < 0.22f) ||
              (fx < 23 && mapa[fy][fx + 1] == 0 && fracX > 0.78f) ||
              (fy > 0 && mapa[fy - 1][fx] == 0 && fracY < 0.22f) ||
              (fy < 23 && mapa[fy + 1][fx] == 0 && fracY > 0.78f)) {
            ehBorda = true;
          }
        }

        if (ehBorda) {
          // Borda da ilha / ponte: linha branca forte bem visivel!
          display.drawFastHLine(x0, y, 4, SSD1306_WHITE);
          display.drawFastHLine(x0, y + 1, 4, SSD1306_WHITE);
        } else if (fc == 7) {
          // Bloco de ponte colocado pelo jogador: padrao xadrez/tijolo brilhante
          if (((fx + fy + (y / 2)) & 1) == 0) display.drawFastHLine(x0, y, 3, SSD1306_WHITE);
          else display.drawPixel(x0 + 1, y, SSD1306_WHITE);
        } else if (fc == 6) {
          // Gerador central
          display.drawFastHLine(x0, y, 3, SSD1306_WHITE);
        } else {
          // Chao normal da ilha: pontilhado leve (contrasta com o void preto e com a borda branca)
          if (((col + (y / 2)) & 1) == 0) display.drawPixel(x0 + 1, y, SSD1306_WHITE);
        }
      }

      // 3) Desenhar parede / bloco colocado / loja / cama
      if (hit != 0) {
        int h = (int)(40.0f / perpDist);
        if (hit == 4 || hit == 5) h = h / 2;
        if (h > 44) h = 44;
        int y0 = (hit == 4 || hit == 5) ? 35 : (33 - h / 2);
        if (y0 < 10) y0 = 10;

        if (hit == 4 || hit == 5) {
          // Cama (bloco baixo preenchido com contorno)
          int bh = min(16, max(4, h));
          display.fillRect(x0, y0, 4, bh, SSD1306_WHITE);
          display.drawFastHLine(x0, y0 + 1, 4, SSD1306_BLACK);
        } else if (hit == 2) {
          // BLOCO COLOCADO: textura de tijolo/cubo bem clara e solida!
          display.fillRect(x0, y0, 4, h, SSD1306_BLACK); // limpa fundo
          display.drawFastHLine(x0, y0, 4, SSD1306_WHITE);             // topo solido
          display.drawFastHLine(x0, y0 + h - 1, 4, SSD1306_WHITE);     // base solida
          bool aresta = (hitFx < 0.14f || hitFx > 0.86f || hitFy < 0.14f || hitFy > 0.86f);
          if (aresta) {
            // Aresta vertical do cubo bem marcada
            display.drawFastVLine(x0, y0, h, SSD1306_WHITE);
            display.drawFastVLine(x0 + 1, y0, h, SSD1306_WHITE);
          } else {
            // Padrao de tijolos/grade dentro do bloco colocado
            for (int by = y0 + 2; by < y0 + h - 1; by += 4) {
              display.drawFastHLine(x0, by, 4, SSD1306_WHITE);
              if ((((by - y0) / 4) & 1) == 0) display.drawPixel(x0 + 1, by + 2, SSD1306_WHITE);
              else display.drawPixel(x0 + 3, by + 2, SSD1306_WHITE);
            }
          }
        }
      }
    }

    // Renderizar Lojas NPC como Pixel Art 8x8 do Shrek ("Sherex")
    static const uint8_t spriteSherex[8] = {
      0b10000001, // orelhas de ogro
      0b01111110, // testa
      0b01011010, // olhos
      0b01111110, // nariz
      0b01000010, // sorriso
      0b00111100, // queixo
      0b01100110, // colete
      0b01111110  // corpo
    };
    const float lojaX[4] = {13.5f, 13.5f, 4.5f, 19.5f};
    const float lojaY[4] = {19.5f, 4.5f, 10.5f, 10.5f};
    int numLojas = tem4Times ? 4 : 2;
    for (int l = 0; l < numLojas; l++) {
      float dx = lojaX[l] - px, dy = lojaY[l] - py;
      float d = hypot(dx, dy);
      if (d > 11.5f || d < 0.35f) continue;
      float angL = atan2(dy, dx) - pang;
      while (angL > 3.14159f) angL -= 6.28318f;
      while (angL < -3.14159f) angL += 6.28318f;
      if (fabs(angL) > 0.58f) continue;
      int col = (int)(((angL + 0.54f) / 1.08f) * 31.0f);
      if (col < 0 || col >= 32 || d >= zBuf[col]) continue;
      int tam = (int)(36.0f / d);
      if (tam > 40) tam = 40;
      if (tam < 8) tam = 8;
      int sx = col * 4 - tam / 2;
      int sy = 33 - tam / 2;
      int pSize = max(1, tam / 8);
      for (int pyS = 0; pyS < 8; pyS++) {
        uint8_t row = spriteSherex[pyS];
        for (int pxS = 0; pxS < 8; pxS++) {
          if (row & (0x80 >> pxS)) {
            display.fillRect(sx + pxS * pSize, sy + pyS * pSize, pSize, pSize, SSD1306_WHITE);
          }
        }
      }
    }

    // Renderizar Bots Inimigos 3D
    for (int i = 0; i < numBots; i++) {
      if (!bots[i].vivo) continue;
      float dx = bots[i].x - px, dy = bots[i].y - py;
      float d = hypot(dx, dy);
      if (d > 11.0f || d < 0.35f) continue;
      float angB = atan2(dy, dx) - pang;
      while (angB > 3.14159f) angB -= 6.28318f;
      while (angB < -3.14159f) angB += 6.28318f;
      if (fabs(angB) > 0.56f) continue;
      int col = (int)(((angB + 0.54f) / 1.08f) * 31.0f);
      if (col < 0 || col >= 32 || d >= zBuf[col]) continue;
      int sh = (int)(36.0f / d);
      if (sh > 40) sh = 40;
      int sw = max(4, sh / 3);
      int sx = col * 4 - sw / 2;
      int sy = 34 - sh / 2;
      display.fillRect(sx, sy, sw, sh, SSD1306_WHITE);
      if (sw >= 4) {
        display.drawPixel(sx + 1, sy + 2, SSD1306_BLACK);
        display.drawPixel(sx + sw - 2, sy + 2, SSD1306_BLACK);
      }
    }

    // Mini-mapa 17x17 no canto superior direito (mostra ilhas, pontes e void ao redor!)
    const int mmX = 110, mmY = 10;
    display.fillRect(mmX - 1, mmY - 1, 18, 18, SSD1306_BLACK);
    display.drawRect(mmX - 1, mmY - 1, 18, 18, SSD1306_WHITE);
    for (int dy = -4; dy <= 4; dy++) {
      for (int dx = -4; dx <= 4; dx++) {
        int gx = (int)px + dx, gy = (int)py + dy;
        if (gx >= 0 && gx < 24 && gy >= 0 && gy < 24 && mapa[gy][gx] != 0) {
          int pxM = mmX + (dx + 4) * 2;
          int pyM = mmY + (dy + 4) * 2;
          if (mapa[gy][gx] == 2 || mapa[gy][gx] == 7) {
            display.fillRect(pxM, pyM, 2, 2, SSD1306_WHITE); // bloco colocado
          } else {
            display.drawPixel(pxM, pyM, SSD1306_WHITE);      // ilha normal
          }
        }
      }
    }
    // Jogador piscando no centro do mini-mapa
    if ((agora / 200) & 1) display.fillRect(mmX + 8, mmY + 8, 2, 2, SSD1306_WHITE);

    // Checar se ha VOID bem na frente do jogador (aviso de borda!)
    int frX = (int)(px + cos(pang) * 0.95f);
    int frY = (int)(py + sin(pang) * 0.95f);
    bool pertoDoVoid = (frX < 0 || frX >= 24 || frY < 0 || frY >= 24 || mapa[frY][frX] == 0);

    // Mira personalizada + Espada na mao direita
    if (mira3DSelecionada == 1) {
      display.fillRect(63, 32, 3, 3, SSD1306_WHITE);
    } else if (mira3DSelecionada == 2) {
      display.drawRect(61, 30, 7, 7, SSD1306_WHITE);
      display.drawPixel(64, 33, SSD1306_WHITE);
    } else {
      display.drawFastHLine(62, 33, 5, SSD1306_WHITE);
      display.drawFastVLine(64, 31, 5, SSD1306_WHITE);
    }
    display.drawLine(104, 54, 118, 40, SSD1306_WHITE);

    // HUD superior
    display.fillRect(0, 0, 128, 9, SSD1306_BLACK);
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.print(F("HP")); display.print(hp);
    display.print(F(" Fe")); display.print(ferro);
    display.print(F(" Bl")); display.print(blocos);
    display.print(F(" C:")); display.print(camasInimigas);

    // HUD inferior (aviso de Loja, Cama ou Borda do Void)
    display.fillRect(0, 55, 128, 9, SSD1306_BLACK);
    display.setCursor(0, 56);
    if (alvoMira == 3 && alvoDist < 3.6f) {
      display.print(F("[A] LOJA SHEREX!"));
    } else if (alvoMira == 5 && alvoDist < 2.5f) {
      display.print(F("[8] QUEBRAR CAMA!"));
    } else if (pertoDoVoid) {
      display.print(F("! BORDA VOID [A]PONTE"));
    } else if (agora < msgAte) {
      display.print(msgHud);
    } else {
      display.print(F("A:Bloco 8:Bater B:Sair"));
    }

    display.display();
    esperarFrameMillis(28);
  }
}

// --- NOVOS JOGOS DE ACAO ---

void jogarAsteroides() {
  float px = 64, py = 36;
  int faceX = 0, faceY = -1;
  int pontos = 0, vidas = 3;
  float bx = -1, by = -1, bvx = 0, bvy = 0;

  struct Ast { float x, y, vx, vy; int r; };
  Ast ast[5];
  for (int i = 0; i < 5; i++) {
    ast[i].x = random(0, 2) ? random(4, 24) : random(104, 124);
    ast[i].y = random(14, 60);
    ast[i].vx = (random(0, 2) ? 1 : -1) * (random(6, 15) / 10.0f);
    ast[i].vy = (random(0, 2) ? 1 : -1) * (random(6, 15) / 10.0f);
    ast[i].r = random(4, 8);
  }

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }

    int dir = lerDirecaoJoystick();
    if (dir == 0 && py > 14) { py -= 2.5f; faceX = 0; faceY = -1; }
    if (dir == 2 && py < 60) { py += 2.5f; faceX = 0; faceY = 1; }
    if (dir == 3 && px > 4) { px -= 2.5f; faceX = -1; faceY = 0; }
    if (dir == 1 && px < 124) { px += 2.5f; faceX = 1; faceY = 0; }

    if ((botaoAPressionado() || botao8Pressionado() || p2BotaoA) && bx < 0) {
      bx = px; by = py;
      bvx = faceX * 5.0f; bvy = faceY * 5.0f;
      tocarSom(pinoBuzzer, 1100, 25);
    }

    if (bx >= 0) {
      bx += bvx; by += bvy;
      if (bx < 0 || bx > 128 || by < 10 || by > 64) bx = -1;
    }

    for (int i = 0; i < 5; i++) {
      ast[i].x += ast[i].vx; ast[i].y += ast[i].vy;
      if (ast[i].x < 0) ast[i].x = 127;
      if (ast[i].x > 127) ast[i].x = 0;
      if (ast[i].y < 12) ast[i].y = 63;
      if (ast[i].y > 63) ast[i].y = 12;

      if (bx >= 0 && hypot(bx - ast[i].x, by - ast[i].y) < ast[i].r + 2) {
        bx = -1;
        pontos += 5;
        tocarSom(pinoBuzzer, 1350, 40);
        ast[i].x = random(0, 2) ? 2 : 125;
        ast[i].y = random(14, 60);
        ast[i].r = random(4, 8);
      }
      if (hypot(px - ast[i].x, py - ast[i].y) < ast[i].r + 3) {
        vidas--;
        tocarSom(pinoBuzzer, 160, 250);
        px = 64; py = 36;
        ast[i].x = 4; ast[i].y = 14;
        if (vidas <= 0) { darCoins(max(1, pontos / 3), "NAVE DESTRUIDA!"); return; }
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("AST Pts:")); display.print(pontos);
    display.setCursor(96, 0); display.print(F("V:")); display.print(vidas);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    for (int i = 0; i < 5; i++) display.drawCircle((int)ast[i].x, (int)ast[i].y, ast[i].r, SSD1306_WHITE);
    if (bx >= 0) display.fillCircle((int)bx, (int)by, 1, SSD1306_WHITE);
    display.fillCircle((int)px, (int)py, 2, SSD1306_WHITE);
    display.drawLine((int)px, (int)py, (int)px + faceX * 5, (int)py + faceY * 5, SSD1306_WHITE);
    display.display();
    esperarFrameMillis(25);
  }
}

void jogarFrogger() {
  int fx = 64, fy = 56, pontos = 0, vidas = 3;
  float carroX[3] = {10, 70, 30};
  float carroV[3] = {2.2f, -2.8f, 3.2f};
  int carroY[3] = {46, 38, 30};
  float troncoX[2] = {20, 80};
  float troncoV[2] = {1.8f, -2.0f};
  int troncoY[2] = {22, 14};

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }

    int dir = lerDirecaoJoystick();
    if (dir == 0 && fy > 10) { fy -= 8; tocarSom(pinoBuzzer, 680, 18); esperarVoltarAoCentro(); }
    if (dir == 2 && fy < 56) { fy += 8; tocarSom(pinoBuzzer, 520, 18); esperarVoltarAoCentro(); }
    if (dir == 3 && fx > 6) { fx -= 8; tocarSom(pinoBuzzer, 600, 15); esperarVoltarAoCentro(); }
    if (dir == 1 && fx < 120) { fx += 8; tocarSom(pinoBuzzer, 600, 15); esperarVoltarAoCentro(); }

    for (int i = 0; i < 3; i++) {
      carroX[i] += carroV[i];
      if (carroX[i] > 134) carroX[i] = -14;
      if (carroX[i] < -14) carroX[i] = 134;
      if (abs(fy - carroY[i]) < 4 && abs(fx - (int)carroX[i]) < 10) {
        vidas--; tocarSom(pinoBuzzer, 160, 260); fx = 64; fy = 56;
        if (vidas <= 0) { darCoins(max(1, pontos * 3), "ATROPELADO!"); return; }
      }
    }

    bool noRio = (fy == 22 || fy == 14);
    bool emTronco = false;
    for (int i = 0; i < 2; i++) {
      troncoX[i] += troncoV[i];
      if (troncoX[i] > 140) troncoX[i] = -24;
      if (troncoX[i] < -24) troncoX[i] = 140;
      if (fy == troncoY[i] && fx >= (int)troncoX[i] - 2 && fx <= (int)troncoX[i] + 24) {
        emTronco = true;
        fx = constrain(fx + (int)troncoV[i], 4, 122);
      }
    }
    if (noRio && !emTronco) {
      vidas--; tocarSom(pinoBuzzer, 180, 260); fx = 64; fy = 56;
      if (vidas <= 0) { darCoins(max(1, pontos * 3), "CAIU NO RIO!"); return; }
    }

    if (fy <= 10) {
      pontos++;
      tocarSom(pinoBuzzer, 1200, 90);
      fx = 64; fy = 56;
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("FROGGER Pts:")); display.print(pontos);
    display.setCursor(98, 0); display.print(F("V:")); display.print(vidas);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    display.drawFastHLine(0, 27, 128, SSD1306_WHITE);
    display.drawFastHLine(0, 53, 128, SSD1306_WHITE);

    for (int i = 0; i < 3; i++) display.fillRect((int)carroX[i] - 6, carroY[i] - 2, 12, 5, SSD1306_WHITE);
    for (int i = 0; i < 2; i++) display.drawRect((int)troncoX[i], troncoY[i] - 2, 24, 5, SSD1306_WHITE);
    desenharPlayerEmJogo(fx - 2, fy - 2);
    display.display();
    esperarFrameMillis(28);
  }
}

void jogarBattleRoyale() {
  float px = 64, py = 36;
  int hp = 100, kills = 0;
  int faceX = 1, faceY = 0;
  float stormR = 72.0f;
  unsigned long lastStorm = millis(), lastShot = 0;

  struct BotBR { float x, y; int hp; bool vivo; };
  BotBR bots[7];
  for (int i = 0; i < 7; i++) {
    bots[i].x = random(10, 118);
    bots[i].y = random(14, 60);
    bots[i].hp = 45;
    bots[i].vivo = true;
  }

  float bx = -1, by = -1, bvx = 0, bvy = 0;
  int medX = random(24, 104), medY = random(20, 54);
  bool temMed = true;

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    unsigned long agora = millis();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }

    int dir = lerDirecaoJoystick();
    if (dir == 0 && py > 12) { py -= 2.0f; faceX = 0; faceY = -1; }
    if (dir == 2 && py < 61) { py += 2.0f; faceX = 0; faceY = 1; }
    if (dir == 3 && px > 3) { px -= 2.0f; faceX = -1; faceY = 0; }
    if (dir == 1 && px < 124) { px += 2.0f; faceX = 1; faceY = 0; }

    if ((botaoAPressionado() || botao8Pressionado() || p2BotaoA) && bx < 0 && agora - lastShot > 220) {
      lastShot = agora;
      bx = px; by = py; bvx = faceX * 4.5f; bvy = faceY * 4.5f;
      tocarSom(pinoBuzzer, 1050, 20);
    }

    if (bx >= 0) {
      bx += bvx; by += bvy;
      if (bx < 0 || bx > 128 || by < 10 || by > 64) bx = -1;
    }

    if (temMed && hypot(px - medX, py - medY) < 6) {
      hp = min(100, hp + 35);
      temMed = false;
      tocarSom(pinoBuzzer, 1300, 60);
    }

    if (agora - lastStorm > 350) {
      lastStorm = agora;
      if (stormR > 12.0f) stormR -= 0.7f;
      if (hypot(px - 64.0f, py - 36.0f) > stormR) {
        hp -= 4;
        tocarSom(pinoBuzzer, 220, 20);
      }
      for (int i = 0; i < 7; i++) {
        if (!bots[i].vivo) continue;
        if (hypot(bots[i].x - 64.0f, bots[i].y - 36.0f) > stormR) bots[i].hp -= 4;
        if (bots[i].hp <= 0) bots[i].vivo = false;
      }
    }

    int vivos = 1;
    for (int i = 0; i < 7; i++) {
      if (!bots[i].vivo) continue;
      vivos++;
      float alvoX = (hypot(bots[i].x - 64.0f, bots[i].y - 36.0f) > stormR - 4) ? 64.0f : px;
      float alvoY = (hypot(bots[i].x - 64.0f, bots[i].y - 36.0f) > stormR - 4) ? 36.0f : py;
      float ang = atan2(alvoY - bots[i].y, alvoX - bots[i].x);
      bots[i].x += cos(ang) * 0.75f;
      bots[i].y += sin(ang) * 0.75f;

      if (bx >= 0 && hypot(bx - bots[i].x, by - bots[i].y) < 5) {
        bx = -1;
        bots[i].hp -= 25;
        tocarSom(pinoBuzzer, 1400, 30);
        if (bots[i].hp <= 0) { bots[i].vivo = false; kills++; }
      }
      if (hypot(px - bots[i].x, py - bots[i].y) < 5) {
        hp -= 2;
      }
    }

    if (hp <= 0) { tocarSom(pinoBuzzer, 150, 350); darCoins(max(2, kills * 4), "ELIMINADO!"); return; }
    if (vivos == 1) { tocarSom(pinoBuzzer, 1200, 200); darCoins(35 + kills * 3, "VITORIA ROYALE!"); return; }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("HP:")); display.print(hp);
    display.setCursor(46, 0); display.print(F("K:")); display.print(kills);
    display.setCursor(82, 0); display.print(F("Vivos:")); display.print(vivos);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    display.drawCircle(64, 36, (int)stormR, SSD1306_WHITE);
    if (temMed) { display.drawFastHLine(medX - 2, medY, 5, SSD1306_WHITE); display.drawFastVLine(medX, medY - 2, 5, SSD1306_WHITE); }
    for (int i = 0; i < 7; i++) if (bots[i].vivo) display.fillRect((int)bots[i].x - 2, (int)bots[i].y - 2, 4, 4, SSD1306_WHITE);
    if (bx >= 0) display.fillCircle((int)bx, (int)by, 1, SSD1306_WHITE);
    display.drawCircle((int)px, (int)py, 2, SSD1306_WHITE);
    display.display();
    esperarFrameMillis(26);
  }
}

void jogarSubmarino() {
  int sy = 36, pontos = 0, vidas = 3;
  int tx = -1, ty = -1;
  int minaX[3] = {128, 170, 210}, minaY[3] = {20, 40, 52};
  int tesX = 140, tesY = random(16, 56);

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }

    int dir = lerDirecaoJoystick();
    if (dir == 0 && sy > 14) sy -= 3;
    if (dir == 2 && sy < 58) sy += 3;
    if ((botaoAPressionado() || botao8Pressionado() || p2BotaoA) && tx < 0) {
      tx = 24; ty = sy;
      tocarSom(pinoBuzzer, 900, 25);
    }

    if (tx >= 0) { tx += 6; if (tx > 128) tx = -1; }

    tesX -= 2;
    if (tesX < -6) { tesX = random(130, 170); tesY = random(16, 56); }
    if (abs(tesX - 18) < 8 && abs(tesY - sy) < 7) {
      pontos += 10;
      tocarSom(pinoBuzzer, 1320, 50);
      tesX = random(130, 170); tesY = random(16, 56);
    }

    for (int i = 0; i < 3; i++) {
      minaX[i] -= 3;
      if (minaX[i] < -6) { minaX[i] = random(130, 170); minaY[i] = random(16, 58); }
      if (tx >= 0 && abs(tx - minaX[i]) < 7 && abs(ty - minaY[i]) < 6) {
        tx = -1; pontos += 5;
        tocarSom(pinoBuzzer, 1150, 35);
        minaX[i] = random(130, 170); minaY[i] = random(16, 58);
      }
      if (abs(minaX[i] - 18) < 8 && abs(minaY[i] - sy) < 6) {
        vidas--; tocarSom(pinoBuzzer, 150, 280);
        minaX[i] = random(130, 170); minaY[i] = random(16, 58);
        if (vidas <= 0) { darCoins(max(1, pontos / 3), "AFUNDOU!"); return; }
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("SUB Pts:")); display.print(pontos);
    display.setCursor(98, 0); display.print(F("V:")); display.print(vidas);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    display.fillRoundRect(12, sy - 3, 12, 6, 2, SSD1306_WHITE);
    display.drawFastVLine(18, sy - 6, 3, SSD1306_WHITE);
    if (tx >= 0) display.drawFastHLine(tx, ty, 5, SSD1306_WHITE);
    display.drawRect(tesX - 3, tesY - 2, 6, 5, SSD1306_WHITE);
    for (int i = 0; i < 3; i++) display.fillCircle(minaX[i], minaY[i], 3, SSD1306_WHITE);
    display.display();
    esperarFrameMillis(25);
  }
}

// --- NOVOS JOGOS DE LOGICA ---

void jogarLabirinto() {
  const uint8_t mapas[10][7][12] = {
    { // Fase 1
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,0,0,1,0,0,0,0,0,2,1},{1,0,1,0,1,0,1,1,1,0,1,1},
      {1,0,1,0,0,0,0,0,1,0,0,1},{1,0,1,1,1,1,1,0,1,1,0,1},{1,0,0,0,0,0,1,0,0,0,3,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 2
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,1,0,0,0,1,0,0,0,0,1},{1,0,1,0,1,0,1,0,1,1,0,1},
      {1,0,0,0,1,0,0,0,1,2,0,1},{1,1,1,0,1,1,1,0,1,1,0,1},{1,3,0,0,0,0,0,0,0,0,0,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 3
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,0,0,0,1,0,0,0,0,3,1},{1,1,1,1,0,1,0,1,1,1,1,1},
      {1,2,0,0,0,0,0,0,0,0,0,1},{1,0,1,1,1,1,1,1,1,1,0,1},{1,0,0,0,0,0,0,0,0,0,0,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 4
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,0,1,2,0,0,0,1,0,0,1},{1,1,0,1,1,1,1,0,1,0,1,1},
      {1,0,0,0,0,0,1,0,0,0,0,1},{1,0,1,1,1,0,1,1,1,1,0,1},{1,0,0,0,1,0,0,0,0,1,3,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 5
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,0,0,1,0,0,0,1,0,2,1},{1,0,1,0,0,0,1,0,0,0,1,1},
      {1,0,1,1,1,0,1,1,1,0,0,1},{1,0,0,0,1,0,0,0,1,1,0,1},{1,1,1,0,0,0,1,0,0,0,3,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 6
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,1,0,0,0,0,1,0,0,3,1},{1,0,1,0,1,1,0,1,0,1,1,1},
      {1,0,0,0,1,2,0,0,0,0,0,1},{1,1,1,0,1,1,1,1,1,1,0,1},{1,0,0,0,0,0,0,0,0,0,0,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 7
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,0,0,0,0,1,0,0,0,2,1},{1,0,1,1,1,0,1,0,1,1,0,1},
      {1,0,1,3,1,0,0,0,1,0,0,1},{1,0,1,0,1,1,1,0,1,0,1,1},{1,0,0,0,0,0,0,0,0,0,0,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 8
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,1,0,0,0,0,0,0,0,0,1},{1,0,1,0,1,1,1,1,1,1,0,1},
      {1,0,0,0,1,2,0,0,0,1,0,1},{1,1,1,0,1,1,1,1,0,1,0,1},{1,3,0,0,0,0,0,0,0,0,0,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 9
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,0,1,0,0,0,1,0,0,2,1},{1,1,0,1,0,1,0,1,0,1,0,1},
      {1,0,0,0,0,1,0,0,0,1,0,1},{1,0,1,1,1,1,1,1,0,1,0,1},{1,0,0,0,0,0,0,0,0,1,3,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    },
    { // Fase 10
      {1,1,1,1,1,1,1,1,1,1,1,1},{1,0,0,0,1,2,1,0,0,0,0,1},{1,0,1,0,1,0,1,0,1,1,0,1},
      {1,0,1,0,0,0,0,0,1,3,0,1},{1,0,1,1,1,0,1,1,1,1,0,1},{1,0,0,0,0,0,0,0,0,0,0,1},{1,1,1,1,1,1,1,1,1,1,1,1}
    }
  };

  for (int fase = 0; fase < 10; fase++) {
    int px = 1, py = 1;
    bool temChave = false;
    unsigned long fim = millis() + 45000;

    while (millis() < fim) {
      atualizarMusicaFundo(true);
      processarControleP2();
      if (botaoBPressionado()) { pararMusicaFundo(); return; }

      int dir = lerDirecaoJoystick();
      int nx = px, ny = py;
      if (dir == 0) ny--;
      if (dir == 2) ny++;
      if (dir == 3) nx--;
      if (dir == 1) nx++;
      if (dir != -1) {
        if (mapas[fase][ny][nx] != 1) {
          px = nx; py = ny;
          tocarSom(pinoBuzzer, 520, 15);
          if (mapas[fase][py][px] == 2 && !temChave) {
            temChave = true;
            tocarSom(pinoBuzzer, 1200, 90);
          }
          if (mapas[fase][py][px] == 3 && temChave) {
            tocarSom(pinoBuzzer, 1400, 150);
            break; // proxima fase!
          }
        } else {
          tocarSom(pinoBuzzer, 200, 25);
        }
        esperarVoltarAoCentro();
      }

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0); display.print(F("F")); display.print(fase + 1); display.print(F("/10 "));
      display.print(temChave ? F("[OK]") : F("[K?]"));
      display.setCursor(100, 0); display.print((fim - millis()) / 1000); display.print(F("s"));
      display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

      for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 12; c++) {
          if (abs(c - px) > 2 || abs(r - py) > 2) continue;
          int sx = 16 + c * 8, sy = 11 + r * 7;
          if (mapas[fase][r][c] == 1) display.fillRect(sx, sy, 7, 6, SSD1306_WHITE);
          else if (mapas[fase][r][c] == 2 && !temChave) { display.setCursor(sx + 1, sy); display.print(F("K")); }
          else if (mapas[fase][r][c] == 3) { display.setCursor(sx + 1, sy); display.print(F("E")); }
        }
      }
      display.fillCircle(16 + px * 8 + 3, 11 + py * 7 + 3, 2, SSD1306_WHITE);
      display.display();
      esperarFrameMillis(25);
    }

    if (millis() >= fim) {
      darCoins(max(2, fase * 4), "TEMPO ESGOTADO!");
      return;
    }
  }
  darCoins(60, "ZEROU 10 FASES!");
}
void jogarBatalhaNaval() {
  uint8_t navios[6][6] = {{0}};
  uint8_t tiros[6][6] = {{0}};
  int totalAlvos = 0;
  while (totalAlvos < 6) {
    int r = random(0, 6), c = random(0, 6);
    if (navios[r][c] == 0) { navios[r][c] = 1; totalAlvos++; }
  }
  int cx = 0, cy = 0, acertos = 0, balas = 18;

  while (balas > 0) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }

    int dir = lerDirecaoJoystick();
    if (dir == 0) { cy = (cy + 5) % 6; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 6; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 5) % 6; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 6; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }

    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado() || p2BotaoA) delay(10);
      if (tiros[cy][cx] == 0) {
        balas--;
        if (navios[cy][cx] == 1) {
          tiros[cy][cx] = 2; acertos++;
          tocarSom(pinoBuzzer, 1250, 80);
          if (acertos >= totalAlvos) { darCoins(30, "FROTA AFUNDADA!"); return; }
        } else {
          tiros[cy][cx] = 1;
          tocarSom(pinoBuzzer, 260, 60);
        }
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("NAVAL ")); display.print(acertos); display.print(F("/6"));
    display.setCursor(76, 0); display.print(F("Tiro:")); display.print(balas);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    for (int r = 0; r < 6; r++) {
      for (int c = 0; c < 6; c++) {
        int sx = 28 + c * 12, sy = 12 + r * 8;
        display.drawRect(sx, sy, 10, 7, SSD1306_WHITE);
        if (tiros[r][c] == 1) display.drawPixel(sx + 5, sy + 3, SSD1306_WHITE);
        else if (tiros[r][c] == 2) display.fillRect(sx + 2, sy + 2, 6, 3, SSD1306_WHITE);
      }
    }
    display.drawRect(27 + cx * 12, 11 + cy * 8, 12, 9, SSD1306_WHITE);
    display.display();
    esperarFrameMillis(25);
  }
  darCoins(max(2, acertos * 3), "SEM MUNICAO!");
}


// --- MINICRAFT 3D REAL (ENGINE VOXEL 3D COM TEXTURA, PULO EM BLOCOS E QUEBRAR) ---
void jogarMinicraft3D() {
  const int WX = 12, WY = 6, WZ = 12;
  // Tipos: 0=ar, 1=pedra/bloco (textura tijolo/X), 2=madeira (listras), 3=folha (pontilhado)
  uint8_t mundo[12][6][12];
  memset(mundo, 0, sizeof(mundo));

  // Chao base (y = 0)
  for (int x = 0; x < WX; x++) {
    for (int z = 0; z < WZ; z++) {
      mundo[x][0][z] = 1;
    }
  }
  // Escada / morro para testar pular em cima dos blocos
  mundo[7][1][6] = 1;
  mundo[7][1][7] = 1; mundo[8][1][7] = 1; mundo[7][1][8] = 1;
  mundo[7][2][7] = 1;
  // Arvore (madeira=2, folhas=3)
  mundo[3][1][8] = 2; mundo[3][2][8] = 2; mundo[3][3][8] = 2;
  mundo[2][3][8] = 3; mundo[4][3][8] = 3; mundo[3][3][7] = 3; mundo[3][3][9] = 3; mundo[3][4][8] = 3;
  // Arco de pedra
  mundo[5][1][10] = 1; mundo[5][2][10] = 1;
  mundo[7][1][10] = 1; mundo[7][2][10] = 1;
  mundo[6][2][10] = 1;

  float px = 6.0f, py = 1.0f, pz = 3.5f;
  float vy = 0.0f;
  bool noChao = true;
  float yaw = 0.0f;
  float pitch = -0.08f;
  int blocosColocados = 0;

  auto ehSolido = [&](int x, int y, int z) -> bool {
    if (x < 0 || x >= WX || y < 0 || y >= WY || z < 0 || z >= WZ) return false;
    return mundo[x][y][z] != 0;
  };

  auto projetar3D = [&](float wx, float wy, float wz, float eyeX, float eyeY, float eyeZ,
                        float syaw, float cyaw, float spitch, float cpitch,
                        int &sx, int &sy) -> bool {
    float dx = wx - eyeX;
    float dy = wy - eyeY;
    float dz = wz - eyeZ;
    float rx = dx * cyaw - dz * syaw;
    float rz = dx * syaw + dz * cyaw;
    float ry = dy * cpitch - rz * spitch;
    float fz = dy * spitch + rz * cpitch;
    if (fz <= 0.25f) return false;
    float fov = 56.0f;
    sx = 64 + (int)((rx / fz) * fov);
    sy = 35 - (int)((ry / fz) * fov);
    return true;
  };

  // Desenha textura na face (4 vertices v0..v3 em ordem) conforme o tipo do bloco
  auto desenharTexturaFace = [&](int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3, uint8_t tipo) {
    if (tipo == 1) {
      // Pedra / Tijolo: linha horizontal no meio + detalhe em cruz
      int mx01 = (x0 + x1) / 2, my01 = (y0 + y1) / 2;
      int mx23 = (x2 + x3) / 2, my23 = (y2 + y3) / 2;
      int mx12 = (x1 + x2) / 2, my12 = (y1 + y2) / 2;
      int mx30 = (x3 + x0) / 2, my30 = (y3 + y0) / 2;
      display.drawLine(mx12, my12, mx30, my30, SSD1306_WHITE);
      display.drawLine(mx01, my01, (mx01 + mx23) / 2, (my01 + my23) / 2, SSD1306_WHITE);
    } else if (tipo == 2) {
      // Madeira: listra vertical no meio
      int mx01 = (x0 + x1) / 2, my01 = (y0 + y1) / 2;
      int mx23 = (x2 + x3) / 2, my23 = (y2 + y3) / 2;
      display.drawLine(mx01, my01, mx23, my23, SSD1306_WHITE);
    } else if (tipo == 3) {
      // Folha: X suave no centro
      int cx = (x0 + x1 + x2 + x3) / 4;
      int cy = (y0 + y1 + y2 + y3) / 4;
      display.drawPixel(cx, cy, SSD1306_WHITE);
      display.drawPixel((cx + x0) / 2, (cy + y0) / 2, SSD1306_WHITE);
      display.drawPixel((cx + x2) / 2, (cy + y2) / 2, SSD1306_WHITE);
    }
  };

  const uint8_t arestas[12][2] = {
    {0,1},{1,2},{2,3},{3,0},
    {4,5},{5,6},{6,7},{7,4},
    {0,4},{1,5},{2,6},{3,7}
  };

  unsigned long bPressStart = 0;
  bool bEstavaPressionado = false;
  bool bJaQuebrouNesteHold = false;
  const char* msgAcao = "";
  unsigned long msgAte = 0;

  tocarSom(pinoBuzzer, NOTE_C5, 70);
  tocarSom(pinoBuzzer, NOTE_E5, 90);

  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    unsigned long agora = millis();

    // Raycast atual para saber qual bloco esta na mira (para colocar ou quebrar)
    float eyeX = px, eyeY = py + 1.45f, eyeZ = pz;
    float dirX = sinf(yaw) * cosf(pitch);
    float dirY = sinf(pitch);
    float dirZ = cosf(yaw) * cosf(pitch);

    int hitX = -1, hitY = -1, hitZ = -1;
    int prevX = -1, prevY = -1, prevZ = -1;
    bool achouAlvo = false;
    for (float t = 0.35f; t <= 4.5f; t += 0.14f) {
      int gx = (int)floorf(eyeX + dirX * t);
      int gy = (int)floorf(eyeY + dirY * t);
      int gz = (int)floorf(eyeZ + dirZ * t);
      if (ehSolido(gx, gy, gz)) {
        hitX = gx; hitY = gy; hitZ = gz;
        achouAlvo = true;
        break;
      }
      prevX = gx; prevY = gy; prevZ = gz;
    }

    // Botao B:
    // - Toque curto (< 350ms): coloca bloco
    // - Segurar (350ms a 1200ms): quebra o bloco mirado!
    // - Segurar (>= 1300ms): sai do jogo
    bool bDown = (botaoBPressionado());
    if (bDown && !bEstavaPressionado) {
      bEstavaPressionado = true;
      bJaQuebrouNesteHold = false;
      bPressStart = agora;
    } else if (bDown && bEstavaPressionado) {
      unsigned long dur = agora - bPressStart;
      if (dur >= 1300) {
        pararMusicaFundo();
        tocarSom(pinoBuzzer, 360, 80);
        while (botaoBPressionado()) delay(10);
        return;
      } else if (dur >= 350 && !bJaQuebrouNesteHold) {
        bJaQuebrouNesteHold = true;
        if (achouAlvo && hitY >= 1) {
          mundo[hitX][hitY][hitZ] = 0;
          if (blocosColocados > 0) blocosColocados--;
          msgAcao = "QUEBROU!";
          msgAte = agora + 700;
          tocarSom(pinoBuzzer, 300, 45);
          tocarSom(pinoBuzzer, 200, 45);
        } else {
          msgAcao = "SEM ALVO";
          msgAte = agora + 500;
          tocarSom(pinoBuzzer, 180, 35);
        }
      }
    } else if (!bDown && bEstavaPressionado) {
      bEstavaPressionado = false;
      if (!bJaQuebrouNesteHold) {
        // Toque curto -> colocar bloco
        if (!achouAlvo) {
          prevX = (int)floorf(eyeX + dirX * 2.4f);
          prevY = (int)floorf(eyeY + dirY * 2.4f);
          prevZ = (int)floorf(eyeZ + dirZ * 2.4f);
        }
        if (prevX >= 0 && prevX < WX && prevY >= 1 && prevY < WY && prevZ >= 0 && prevZ < WZ) {
          int pGX = (int)floorf(px), pGY = (int)floorf(py), pGZ = (int)floorf(pz);
          bool emCimaDoPlayer = (prevX == pGX && prevZ == pGZ && (prevY == pGY || prevY == pGY + 1));
          if (!emCimaDoPlayer && mundo[prevX][prevY][prevZ] == 0) {
            mundo[prevX][prevY][prevZ] = 1;
            blocosColocados++;
            msgAcao = "+BLOCO";
            msgAte = agora + 500;
            tocarSom(pinoBuzzer, 780, 30);
          } else {
            tocarSom(pinoBuzzer, 240, 30);
          }
        }
      }
    }

    // Joystick move a camera (yaw e pitch)
    int dir = lerDirecaoJoystick();
    if (dir == 3 || p2Esq) yaw -= 0.09f;
    if (dir == 1 || p2Dir) yaw += 0.09f;
    if (dir == 0 || p2Cima) pitch = min(1.05f, pitch + 0.07f);
    if (dir == 2 || p2Baixo) pitch = max(-1.05f, pitch - 0.07f);

    // Botao A: anda para frente na direcao da camera (com colisao por eixo para deslizar e subir facil)
    if (botaoAPressionado() || p2BotaoA) {
      float stepX = sinf(yaw) * 0.16f;
      float stepZ = cosf(yaw) * 0.16f;
      int gyPes = (int)floorf(py + 0.08f);
      int gyCab = (int)floorf(py + 1.35f);

      float nx = px + stepX;
      if (nx >= 0.35f && nx <= WX - 0.35f) {
        int gx = (int)floorf(nx);
        int gz = (int)floorf(pz);
        if (!ehSolido(gx, gyPes, gz) && !ehSolido(gx, gyCab, gz)) {
          px = nx;
        }
      }
      float nz = pz + stepZ;
      if (nz >= 0.35f && nz <= WZ - 0.35f) {
        int gx = (int)floorf(px);
        int gz = (int)floorf(nz);
        if (!ehSolido(gx, gyPes, gz) && !ehSolido(gx, gyCab, gz)) {
          pz = nz;
        }
      }
    }

    // Botao 8: pula alto o suficiente para subir em cima de blocos (altura max ~1.4 blocos)
    if (botao8Pressionado() && noChao) {
      vy = 0.30f;
      noChao = false;
      tocarSom(pinoBuzzer, 680, 25);
    }

    // Gravidade e colisao vertical (permite pousar em cima de qualquer bloco)
    vy -= 0.032f;
    float ny = py + vy;
    int cx = (int)floorf(px);
    int cz = (int)floorf(pz);
    if (vy <= 0.0f) {
      int abaixo = (int)floorf(ny);
      if (abaixo < 0 || ehSolido(cx, abaixo, cz)) {
        py = (float)(abaixo + 1);
        vy = 0.0f;
        noChao = true;
      } else {
        py = ny;
        noChao = false;
      }
    } else {
      int acima = (int)floorf(ny + 1.55f);
      if (acima >= WY || ehSolido(cx, acima, cz)) {
        vy = 0.0f;
      } else {
        py = ny;
      }
    }

    // Renderizacao 3D
    eyeX = px; eyeY = py + 1.45f; eyeZ = pz;
    float syaw = sinf(yaw), cyaw = cosf(yaw);
    float spitch = sinf(pitch), cpitch = cosf(pitch);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // HUD
    display.setCursor(0, 0);
    if (bDown && (agora - bPressStart) >= 800) {
      display.print(F("SEGURE P/ SAIR..."));
    } else if (agora < msgAte) {
      display.print(msgAcao);
    } else {
      display.print(F("MC3D Y:")); display.print((int)py);
      display.print(F(" B:")); display.print(blocosColocados);
    }
    display.setCursor(86, 0);
    display.print(F("B:Col/Q"));
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    int minX = max(0, (int)px - 6), maxX = min(WX - 1, (int)px + 6);
    int minZ = max(0, (int)pz - 6), maxZ = min(WZ - 1, (int)pz + 6);

    for (int x = minX; x <= maxX; x++) {
      for (int z = minZ; z <= maxZ; z++) {
        for (int y = 1; y < WY; y++) {
          uint8_t tipo = mundo[x][y][z];
          if (tipo == 0) continue;
          float bdx = (x + 0.5f) - eyeX;
          float bdz = (z + 0.5f) - eyeZ;
          float dist2 = bdx * bdx + bdz * bdz;
          if (dist2 > 49.0f) continue;

          int vx[8], vy2[8];
          bool ok = true;
          const float ox[8] = {0,1,1,0,0,1,1,0};
          const float oy[8] = {0,0,0,0,1,1,1,1};
          const float oz[8] = {0,0,1,1,0,0,1,1};
          for (int k = 0; k < 8; k++) {
            if (!projetar3D(x + ox[k], y + oy[k], z + oz[k], eyeX, eyeY, eyeZ, syaw, cyaw, spitch, cpitch, vx[k], vy2[k])) {
              ok = false; break;
            }
          }
          if (!ok) continue;

          // Arestas do cubo
          for (int e = 0; e < 12; e++) {
            int a = arestas[e][0], b = arestas[e][1];
            if ((vx[a] < 0 && vx[b] < 0) || (vx[a] > 127 && vx[b] > 127)) continue;
            if ((vy2[a] < 10 && vy2[b] < 10) || (vy2[a] > 63 && vy2[b] > 63)) continue;
            display.drawLine(vx[a], vy2[a], vx[b], vy2[b], SSD1306_WHITE);
          }

          // Textura nas faces visiveis quando o bloco esta perto (dist2 <= 25)
          if (dist2 <= 25.0f) {
            if (eyeZ < z && !ehSolido(x, y, z - 1))
              desenharTexturaFace(vx[0], vy2[0], vx[1], vy2[1], vx[5], vy2[5], vx[4], vy2[4], tipo);
            if (eyeZ > z + 1 && !ehSolido(x, y, z + 1))
              desenharTexturaFace(vx[3], vy2[3], vx[2], vy2[2], vx[6], vy2[6], vx[7], vy2[7], tipo);
            if (eyeX < x && !ehSolido(x - 1, y, z))
              desenharTexturaFace(vx[0], vy2[0], vx[3], vy2[3], vx[7], vy2[7], vx[4], vy2[4], tipo);
            if (eyeX > x + 1 && !ehSolido(x + 1, y, z))
              desenharTexturaFace(vx[1], vy2[1], vx[2], vy2[2], vx[6], vy2[6], vx[5], vy2[5], tipo);
            if (eyeY > y + 1 && !ehSolido(x, y + 1, z))
              desenharTexturaFace(vx[4], vy2[4], vx[5], vy2[5], vx[6], vy2[6], vx[7], vy2[7], tipo);
          }
        }
        // Pontos de referencia do chao
        int gx, gy;
        if (projetar3D((float)x, 1.0f, (float)z, eyeX, eyeY, eyeZ, syaw, cyaw, spitch, cpitch, gx, gy)) {
          if (gx >= 0 && gx < 128 && gy >= 10 && gy < 64) {
            display.drawPixel(gx, gy, SSD1306_WHITE);
          }
        }
      }
    }

    // Mira central (muda para quadrado se estiver mirando um bloco quebravel)
    if (achouAlvo && hitY >= 1) {
      display.drawRect(61, 32, 7, 7, SSD1306_WHITE);
    } else {
      display.drawFastHLine(61, 35, 7, SSD1306_WHITE);
      display.drawFastVLine(64, 32, 7, SSD1306_WHITE);
    }

    display.display();
    esperarFrameMillis(25);
  }
}

// --- DOOM 3D WIREFRAME (1a PESSOA COM LINHAS SEM PREENCHIMENTO, 2 FASES) ---
void jogarDoom3D() {
  const uint8_t mapas[6][8][8] = {
    { // Fase 1: Base Lunar
      {1,1,1,1,1,1,1,1},
      {1,0,0,0,0,0,0,1},
      {1,0,1,1,0,1,0,1},
      {1,0,0,0,0,1,0,1},
      {1,0,1,0,0,0,0,1},
      {1,0,1,0,1,1,0,1},
      {1,0,0,0,0,0,0,1},
      {1,1,1,1,1,1,1,1}
    },
    { // Fase 2: BOSS 1 - CYBERDEMON (Arena com pilares)
      {1,1,1,1,1,1,1,1},
      {1,0,0,0,0,0,0,1},
      {1,0,1,0,0,1,0,1},
      {1,0,0,0,0,0,0,1},
      {1,0,0,0,0,0,0,1},
      {1,0,1,0,0,1,0,1},
      {1,0,0,0,0,0,0,1},
      {1,1,1,1,1,1,1,1}
    },
    { // Fase 3: Labirinto Infernal
      {1,1,1,1,1,1,1,1},
      {1,0,0,1,0,0,0,1},
      {1,0,0,0,0,1,0,1},
      {1,1,0,1,0,1,0,1},
      {1,0,0,1,0,0,0,1},
      {1,0,1,1,1,0,0,1},
      {1,0,0,0,0,0,0,1},
      {1,1,1,1,1,1,1,1}
    },
    { // Fase 4: BOSS 2 - CACODEMON LORD (Arena em cruz)
      {1,1,1,1,1,1,1,1},
      {1,0,0,0,0,0,0,1},
      {1,0,1,0,0,1,0,1},
      {1,0,0,0,0,0,0,1},
      {1,0,0,1,1,0,0,1},
      {1,0,0,0,0,0,0,1},
      {1,0,0,0,0,0,0,1},
      {1,1,1,1,1,1,1,1}
    },
    { // Fase 5: Fortaleza de Sangue
      {1,1,1,1,1,1,1,1},
      {1,0,0,0,1,0,0,1},
      {1,0,1,0,1,0,1,1},
      {1,0,1,0,0,0,0,1},
      {1,0,0,0,1,1,0,1},
      {1,1,0,1,1,0,0,1},
      {1,0,0,0,0,0,0,1},
      {1,1,1,1,1,1,1,1}
    },
    { // Fase 6: BOSS 3 - ICON OF SIN (Arena Final)
      {1,1,1,1,1,1,1,1},
      {1,0,0,0,0,0,0,1},
      {1,0,0,1,1,0,0,1},
      {1,0,0,0,0,0,0,1},
      {1,0,0,0,0,0,0,1},
      {1,0,1,0,0,1,0,1},
      {1,0,0,0,0,0,0,1},
      {1,1,1,1,1,1,1,1}
    }
  };

  const char* nomesFase[6] = {
    "FASE 1: BASE",
    "BOSS 1: CYBERDEMON",
    "FASE 3: LABIRINTO",
    "BOSS 2: CACODEMON",
    "FASE 5: FORTALEZA",
    "BOSS 3: ICON OF SIN"
  };

  int hp = 100;
  for (int fase = 0; fase < 6; fase++) {
    if (fase > 0) hp = min(100, hp + 25); // Cura parcial entre fases
    float px = 1.5f, py = 1.5f, ang = 0.0f;
    int maxMun = 8 + upgDoom * 2;
    int municao = maxMun, flash = 0;

    struct Demon { float x, y; int hp; int maxHp; bool vivo; bool boss; float vel; int dano; };
    Demon d[4];
    for (int i = 0; i < 4; i++) d[i] = {0, 0, 0, 1, false, false, 0.03f, 12};

    if (fase == 0) {
      d[0] = {5.5f, 1.5f, 2, 2, true, false, 0.030f, 10};
      d[1] = {4.5f, 4.5f, 2, 2, true, false, 0.030f, 10};
      d[2] = {6.5f, 6.5f, 3, 3, true, false, 0.032f, 12};
    } else if (fase == 1) {
      // BOSS 1: Cyberdemon
      d[0] = {5.5f, 5.5f, 14, 14, true, true, 0.036f, 18};
      d[1] = {6.5f, 1.5f, 3, 3, true, false, 0.032f, 10};
      d[2] = {1.5f, 6.5f, 3, 3, true, false, 0.032f, 10};
    } else if (fase == 2) {
      d[0] = {2.5f, 4.5f, 3, 3, true, false, 0.034f, 12};
      d[1] = {5.5f, 2.5f, 3, 3, true, false, 0.034f, 12};
      d[2] = {6.5f, 6.5f, 4, 4, true, false, 0.036f, 14};
      d[3] = {1.5f, 6.5f, 3, 3, true, false, 0.034f, 12};
    } else if (fase == 3) {
      // BOSS 2: Cacodemon Lord (mais rapido)
      d[0] = {5.5f, 5.5f, 18, 18, true, true, 0.044f, 20};
      d[1] = {6.5f, 1.5f, 3, 3, true, false, 0.036f, 12};
      d[2] = {1.5f, 5.5f, 4, 4, true, false, 0.036f, 12};
    } else if (fase == 4) {
      d[0] = {3.5f, 1.5f, 4, 4, true, false, 0.038f, 14};
      d[1] = {6.5f, 3.5f, 4, 4, true, false, 0.038f, 14};
      d[2] = {2.5f, 6.5f, 4, 4, true, false, 0.040f, 14};
      d[3] = {6.5f, 6.5f, 5, 5, true, false, 0.040f, 15};
    } else {
      // BOSS 3: Icon of Sin (Chefão Final)
      d[0] = {5.5f, 4.5f, 24, 24, true, true, 0.042f, 24};
      d[1] = {6.5f, 1.5f, 4, 4, true, false, 0.038f, 14};
      d[2] = {1.5f, 6.5f, 4, 4, true, false, 0.038f, 14};
      d[3] = {6.5f, 6.5f, 4, 4, true, false, 0.038f, 14};
    }

    display.clearDisplay();
    display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
    display.setCursor(16, 10); display.print(F("DOOM 3D"));
    display.setTextSize(1);
    display.setCursor(8, 34); display.print(nomesFase[fase]);
    display.setCursor(32, 48); display.print(F("FASE ")); display.print(fase + 1); display.print(F(" / 6"));
    display.display();
    tocarSom(pinoBuzzer, 220, 100);
    if (d[0].boss) { tocarSom(pinoBuzzer, 165, 160); tocarSom(pinoBuzzer, 130, 220); }
    else { tocarSom(pinoBuzzer, 330, 120); }
    delay(1100);

    unsigned long lastHit = 0;
    while (true) {
      atualizarMusicaFundo(false);
      processarControleP2();
      unsigned long agora = millis();
      if (botaoBPressionado() || p2BotaoB) { pararMusicaFundo(); return; }

      int dir = lerDirecaoJoystick();
      if (dir == 3 || p2Esq) ang -= 0.11f;
      if (dir == 1 || p2Dir) ang += 0.11f;
      if (dir == 0 || p2Cima) {
        float nx = px + cosf(ang) * 0.16f;
        float ny = py + sinf(ang) * 0.16f;
        if (mapas[fase][(int)ny][(int)nx] == 0) { px = nx; py = ny; }
      }
      if (dir == 2 || p2Baixo) {
        float nx = px - cosf(ang) * 0.14f;
        float ny = py - sinf(ang) * 0.14f;
        if (mapas[fase][(int)ny][(int)nx] == 0) { px = nx; py = ny; }
      }

      if ((botao8Pressionado() || p2Botao8) && municao < maxMun) {
        municao = maxMun; tocarSom(pinoBuzzer, 520, 60);
        while (botao8Pressionado() || p2Botao8) { processarControleP2(); delay(10); }
      }

      if ((botaoAPressionado() || p2BotaoA) && municao > 0) {
        while (botaoAPressionado() || p2BotaoA) { processarControleP2(); delay(10); }
        municao--; flash = 3;
        tocarSom(pinoBuzzer, 980, 25); tocarSom(pinoBuzzer, 240, 35);
        // Checa se acertou algum inimigo na mira central
        for (int i = 0; i < 4; i++) {
          if (!d[i].vivo) continue;
          float dx = d[i].x - px, dy = d[i].y - py;
          float dist = hypot(dx, dy);
          float diff = atan2f(dy, dx) - ang;
          while (diff > 3.14159f) diff -= 6.28318f;
          while (diff < -3.14159f) diff += 6.28318f;
          float hitAng = d[i].boss ? 0.30f : 0.22f;
          if (fabsf(diff) < hitAng && dist < 6.0f) {
            d[i].hp--;
            tocarSom(pinoBuzzer, d[i].boss ? 880 : 1380, 40);
            if (d[i].hp <= 0) {
              d[i].vivo = false;
              if (d[i].boss) { tocarSom(pinoBuzzer, 110, 180); tocarSom(pinoBuzzer, 80, 220); }
            }
            break;
          }
        }
      }

      // Movimento dos inimigos e checagem de vitoria da fase
      int vivos = 0;
      int bossIdx = -1;
      for (int i = 0; i < 4; i++) {
        if (!d[i].vivo) continue;
        vivos++;
        if (d[i].boss) bossIdx = i;
        float dx = px - d[i].x, dy = py - d[i].y;
        float dist = hypot(dx, dy);
        float alcance = d[i].boss ? 6.8f : 4.8f;
        if (dist > 0.72f && dist < alcance) {
          float nx = d[i].x + (dx / dist) * d[i].vel;
          float ny = d[i].y + (dy / dist) * d[i].vel;
          if (mapas[fase][(int)d[i].y][(int)nx] == 0) d[i].x = nx;
          if (mapas[fase][(int)ny][(int)d[i].x] == 0) d[i].y = ny;
        } else if (dist <= 0.78f && agora - lastHit > 700) {
          lastHit = agora;
          hp -= d[i].dano;
          tocarSom(pinoBuzzer, 150, 90);
          if (hp <= 0) { darCoins(5 + fase * 8, "MORREU NO DOOM!"); return; }
        }
      }
      if (vivos == 0) break; // Passou de fase!

      if (flash > 0) flash--;

      // Renderizacao Wireframe
      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0); display.print(F("F")); display.print(fase + 1);
      display.print(F(" HP:")); display.print(hp);
      display.print(F(" B:")); display.print(municao);
      display.print(F(" E:")); display.print(vivos);
      display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

      // Barra de vida do Boss (se houver Boss vivo na fase)
      if (bossIdx != -1) {
        int bw = map(d[bossIdx].hp, 0, d[bossIdx].maxHp, 0, 96);
        display.drawRect(4, 11, 98, 4, SSD1306_WHITE);
        if (bw > 0) display.fillRect(5, 12, bw, 2, SSD1306_WHITE);
      }

      const int RAYS = 32;
      int prevTop = -1, prevBot = -1, prevX = 0;
      float zBuf[32];
      for (int r = 0; r < RAYS; r++) {
        float rayAng = ang - 0.55f + (r / (float)(RAYS - 1)) * 1.1f;
        float rx = cosf(rayAng), ry = sinf(rayAng);
        float dist = 0.1f;
        while (dist < 7.0f) {
          int mx = (int)(px + rx * dist);
          int my = (int)(py + ry * dist);
          if (mx < 0 || mx >= 8 || my < 0 || my >= 8 || mapas[fase][my][mx] == 1) break;
          dist += 0.12f;
        }
        float corrDist = dist * cosf(rayAng - ang);
        if (corrDist < 0.2f) corrDist = 0.2f;
        zBuf[r] = corrDist;

        int h = constrain((int)(36.0f / corrDist), 4, 52);
        int top = max(10, 36 - h / 2);
        int bot = min(63, 36 + h / 2);
        int sx = r * 4;

        if (prevTop != -1) {
          display.drawLine(prevX, prevTop, sx, top, SSD1306_WHITE);
          display.drawLine(prevX, prevBot, sx, bot, SSD1306_WHITE);
          if (abs(top - prevTop) > 4 || r % 4 == 0) {
            display.drawFastVLine(sx, top, bot - top, SSD1306_WHITE);
          }
        }
        prevTop = top; prevBot = bot; prevX = sx;
      }

      // Desenha inimigos e Bosses em 3D
      for (int i = 0; i < 4; i++) {
        if (!d[i].vivo) continue;
        float dx = d[i].x - px, dy = d[i].y - py;
        float dist = hypot(dx, dy);
        float diff = atan2f(dy, dx) - ang;
        while (diff > 3.14159f) diff -= 6.28318f;
        while (diff < -3.14159f) diff += 6.28318f;
        if (fabsf(diff) < 0.6f && dist > 0.3f) {
          int sx = 64 + (int)((diff / 0.55f) * 64.0f);
          int rIdx = constrain(sx / 4, 0, 31);
          if (dist < zBuf[rIdx] + (d[i].boss ? 0.65f : 0.35f)) {
            int sz = d[i].boss ? constrain((int)(34.0f / dist), 10, 36) : constrain((int)(22.0f / dist), 4, 22);
            int topY = 36 - sz / 2;
            display.drawRect(sx - sz / 2, topY, sz, sz, SSD1306_WHITE);
            display.drawLine(sx - sz / 2, topY, sx + sz / 2, topY + sz, SSD1306_WHITE);
            display.drawLine(sx + sz / 2, topY, sx - sz / 2, topY + sz, SSD1306_WHITE);
            if (d[i].boss) {
              // Borda dupla + chifres para destacar o Boss!
              display.drawRect(sx - sz / 2 + 2, topY + 2, max(2, sz - 4), max(2, sz - 4), SSD1306_WHITE);
              display.drawLine(sx - sz / 2, topY, sx - sz / 2 - 3, topY - 4, SSD1306_WHITE);
              display.drawLine(sx + sz / 2, topY, sx + sz / 2 + 3, topY - 4, SSD1306_WHITE);
            }
          }
        }
      }

      // MINI-MAPA 8x8 no canto superior direito (3px por celula = 24x24 + borda)
      const int mmX = 102, mmY = 11;
      display.fillRect(mmX - 1, mmY - 1, 26, 26, SSD1306_BLACK);
      display.drawRect(mmX - 1, mmY - 1, 26, 26, SSD1306_WHITE);
      // Paredes internas como pontos sutis (1px) para nao confundir com inimigos/boss
      for (int my = 1; my < 7; my++) {
        for (int mx = 1; mx < 7; mx++) {
          if (mapas[fase][my][mx] == 1) {
            display.drawPixel(mmX + mx * 3 + 1, mmY + my * 3 + 1, SSD1306_WHITE);
          }
        }
      }
      // Inimigos no mini-mapa: comuns piscam (2x2), BOSS pulsa em cruz/alvo 5x5 bem visivel!
      for (int i = 0; i < 4; i++) {
        if (!d[i].vivo) continue;
        int ex = mmX + (int)(d[i].x * 3.0f);
        int ey = mmY + (int)(d[i].y * 3.0f);
        if (d[i].boss) {
          display.drawRect(ex - 2, ey - 2, 5, 5, SSD1306_WHITE);
          if ((agora / 150) & 1) {
            display.fillRect(ex - 1, ey - 1, 3, 3, SSD1306_WHITE);
          } else {
            display.drawPixel(ex, ey, SSD1306_WHITE);
          }
        } else if ((agora / 130) & 1) {
          display.fillRect(ex, ey, 2, 2, SSD1306_WHITE);
        }
      }
      // Jogador + linha de direcao da mira no mini-mapa
      int jx = mmX + (int)(px * 3.0f);
      int jy = mmY + (int)(py * 3.0f);
      display.fillRect(jx - 1, jy - 1, 2, 2, SSD1306_WHITE);
      display.drawLine(jx, jy, jx + (int)(cosf(ang) * 4.0f), jy + (int)(sinf(ang) * 4.0f), SSD1306_WHITE);

      // Mira personalizada e arma wireframe
      if (mira3DSelecionada == 1) {
        display.fillRect(63, 35, 3, 3, SSD1306_WHITE);
      } else if (mira3DSelecionada == 2) {
        display.drawRect(61, 33, 7, 7, SSD1306_WHITE);
        display.drawPixel(64, 36, SSD1306_WHITE);
      } else {
        display.drawFastHLine(61, 36, 7, SSD1306_WHITE);
        display.drawFastVLine(64, 33, 7, SSD1306_WHITE);
      }
      int gy = 50 + flash * 2;
      display.drawLine(56, 63, 61, gy, SSD1306_WHITE);
      display.drawLine(72, 63, 67, gy, SSD1306_WHITE);
      display.drawFastHLine(61, gy, 7, SSD1306_WHITE);
      if (flash > 0) {
        display.drawLine(64, gy, 58, gy - 8, SSD1306_WHITE);
        display.drawLine(64, gy, 70, gy - 8, SSD1306_WHITE);
      }

      display.display();
      esperarFrameMillis(25);
    }
  }
  darCoins(80, "DOOM ZERADO!");
}

// --- +5 JOGOS DE ACAO ---

void jogarHelicoptero() {
  float hy = 32, vy = 0;
  int obsX = 128, obsY = random(18, 42), pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    bool sobe = (lerDirecaoJoystick() == 0 || botaoAPressionado() || botao8Pressionado() || p2BotaoA);
    vy += sobe ? -0.45f : 0.35f;
    vy = constrain(vy, -3.5f, 3.5f);
    hy += vy;
    obsX -= 4;
    if (obsX < -10) { obsX = 128; obsY = random(16, 44); pontos++; tocarSom(pinoBuzzer, 1050, 20); }
    if (hy < 12 || hy > 58 || (obsX < 28 && obsX > 10 && abs((int)hy - obsY) < 9)) {
      tocarSom(pinoBuzzer, 150, 320); darCoins(max(1, pontos * 2), "HELI CAIU!"); return;
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("HELI Pts:")); display.print(pontos);
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.drawFastHLine(0, 62, 128, SSD1306_WHITE);
    display.drawRect(14, (int)hy - 3, 10, 5, SSD1306_WHITE);
    display.drawFastHLine(12, (int)hy - 5, 14, SSD1306_WHITE);
    display.fillRect(obsX, obsY - 7, 8, 14, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarDefesaTorre() {
  int miraX = 64, miraY = 34, hpBase = 10, pontos = 0;
  float inX[4], inY[4];
  for (int i = 0; i < 4; i++) { inX[i] = random(10, 118); inY[i] = random(-30, 10); }
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0 && miraY > 12) miraY -= 4; if (dir == 2 && miraY < 56) miraY += 4;
    if (dir == 3 && miraX > 6) miraX -= 4; if (dir == 1 && miraX < 122) miraX += 4;
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      tocarSom(pinoBuzzer, 1100, 20);
      for (int i = 0; i < 4; i++) {
        if (hypot(miraX - inX[i], miraY - inY[i]) < 9) {
          pontos += 5; inX[i] = random(10, 118); inY[i] = random(-15, 12);
          tocarSom(pinoBuzzer, 1400, 30); break;
        }
      }
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
    }
    for (int i = 0; i < 4; i++) {
      inY[i] += 0.65f;
      if (inY[i] >= 56) {
        hpBase--; inX[i] = random(10, 118); inY[i] = 10;
        tocarSom(pinoBuzzer, 180, 120);
        if (hpBase <= 0) { darCoins(max(1, pontos / 3), "BASE DESTRUIDA!"); return; }
      }
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("TORRE Pts:")); display.print(pontos);
    display.setCursor(90, 0); display.print(F("HP:")); display.print(hpBase);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    display.drawFastHLine(0, 58, 128, SSD1306_WHITE);
    for (int i = 0; i < 4; i++) if (inY[i] >= 10) display.fillRect((int)inX[i] - 2, (int)inY[i] - 2, 5, 5, SSD1306_WHITE);
    display.drawCircle(miraX, miraY, 5, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarEsquivaLaser() {
  int px = 64, py = 36, pontos = 0;
  int lTipo = 0, lPos = 36, lTimer = 35; // 0=horiz, 1=vert
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0 && py > 14) py -= 3; if (dir == 2 && py < 58) py += 3;
    if (dir == 3 && px > 6) px -= 3; if (dir == 1 && px < 122) px += 3;
    lTimer--;
    if (lTimer == 10) tocarSom(pinoBuzzer, 1300, 40);
    if (lTimer <= 10 && lTimer > 0) {
      if ((lTipo == 0 && abs(py - lPos) < 4) || (lTipo == 1 && abs(px - lPos) < 4)) {
        tocarSom(pinoBuzzer, 150, 320); darCoins(max(1, pontos * 2), "QUEIMADO!"); return;
      }
    }
    if (lTimer <= 0) {
      pontos++;
      lTipo = random(0, 2);
      lPos = (lTipo == 0) ? random(16, 56) : random(12, 116);
      lTimer = max(18, 36 - pontos / 2);
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("LASER Pts:")); display.print(pontos);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    if (lTimer > 10) {
      if (lTipo == 0) { display.setCursor(2, lPos - 3); display.print(F("!")); }
      else { display.setCursor(lPos - 2, 12); display.print(F("!")); }
    } else {
      if (lTipo == 0) display.fillRect(0, lPos - 1, 128, 3, SSD1306_WHITE);
      else display.fillRect(lPos - 1, 10, 3, 54, SSD1306_WHITE);
    }
    desenharPlayerEmJogo(px - 2, py - 2);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarNinjaJump() {
  int lado = 0; // 0=esq (x=28), 1=dir (x=96)
  int espLado[3] = {1, 0, 1}, espY[3] = {10, -14, -38};
  int pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 3) lado = 0;
    else if (dir == 1) lado = 1;
    else if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      lado = 1 - lado; tocarSom(pinoBuzzer, 760, 20);
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
    }
    for (int i = 0; i < 3; i++) {
      espY[i] += 3;
      if (espY[i] > 64) { espY[i] = -8; espLado[i] = random(0, 2); pontos++; tocarSom(pinoBuzzer, 1000, 15); }
      if (espLado[i] == lado && espY[i] >= 44 && espY[i] <= 56) {
        tocarSom(pinoBuzzer, 150, 320); darCoins(max(1, pontos), "NINJA KO!"); return;
      }
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("NINJA Pts:")); display.print(pontos);
    display.drawFastVLine(24, 10, 54, SSD1306_WHITE);
    display.drawFastVLine(104, 10, 54, SSD1306_WHITE);
    int px = (lado == 0) ? 26 : 96;
    display.fillRect(px, 48, 6, 6, SSD1306_WHITE);
    for (int i = 0; i < 3; i++) {
      if (espY[i] < 10) continue;
      if (espLado[i] == 0) display.fillTriangle(25, espY[i], 33, espY[i] + 3, 25, espY[i] + 6, SSD1306_WHITE);
      else display.fillTriangle(103, espY[i], 95, espY[i] + 3, 103, espY[i] + 6, SSD1306_WHITE);
    }
    display.display(); esperarFrameMillis(26);
  }
}

void jogarTankArena() {
  int px = 20, py = 36, fX = 1, fY = 0, vidas = 3, pontos = 0;
  int bx = -1, by = -1, bvx = 0, bvy = 0;
  int ex = 104, ey = 36, eTimer = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0 && py > 14) { py -= 2; fX = 0; fY = -1; }
    if (dir == 2 && py < 58) { py += 2; fX = 0; fY = 1; }
    if (dir == 3 && px > 6) { px -= 2; fX = -1; fY = 0; }
    if (dir == 1 && px < 120) { px += 2; fX = 1; fY = 0; }
    if ((botaoAPressionado() || botao8Pressionado() || p2BotaoA) && bx < 0) {
      bx = px; by = py; bvx = fX * 5; bvy = fY * 5;
      tocarSom(pinoBuzzer, 920, 25);
    }
    if (bx >= 0) {
      bx += bvx; by += bvy;
      if (bx < 0 || bx > 128 || by < 10 || by > 64) bx = -1;
      else if (abs(bx - ex) < 7 && abs(by - ey) < 7) {
        bx = -1; pontos += 10; tocarSom(pinoBuzzer, 1380, 60);
        ex = random(14, 114); ey = random(16, 56);
      }
    }
    if (++eTimer % 2 == 0) {
      if (ex < px) ex++; else if (ex > px) ex--;
      if (ey < py) ey++; else if (ey > py) ey--;
    }
    if (abs(px - ex) < 7 && abs(py - ey) < 7) {
      vidas--; tocarSom(pinoBuzzer, 150, 260);
      ex = 110; ey = 16;
      if (vidas <= 0) { darCoins(max(1, pontos / 3), "TANK DESTRUIDO!"); return; }
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("TANK Pts:")); display.print(pontos);
    display.setCursor(98, 0); display.print(F("V:")); display.print(vidas);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    display.drawRect(px - 3, py - 3, 7, 7, SSD1306_WHITE);
    display.drawLine(px, py, px + fX * 6, py + fY * 6, SSD1306_WHITE);
    display.fillRect(ex - 3, ey - 3, 7, 7, SSD1306_WHITE);
    if (bx >= 0) display.fillCircle(bx, by, 1, SSD1306_WHITE);
    display.display(); esperarFrameMillis(26);
  }
}

// --- +5 JOGOS DE LOGICA ---

void jogarTorreHanoi() {
  int pinos[3][3] = {{3, 2, 1}, {0, 0, 0}, {0, 0, 0}};
  int tam[3] = {3, 0, 0};
  int sel = 0, mao = 0, movs = 0;
  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 3) { sel = (sel + 2) % 3; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
    if (dir == 1) { sel = (sel + 1) % 3; tocarSom(pinoBuzzer, 580, 15); esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (mao == 0 && tam[sel] > 0) {
        mao = pinos[sel][tam[sel] - 1];
        pinos[sel][--tam[sel]] = 0;
        tocarSom(pinoBuzzer, 820, 30);
      } else if (mao != 0) {
        if (tam[sel] == 0 || pinos[sel][tam[sel] - 1] > mao) {
          pinos[sel][tam[sel]++] = mao;
          mao = 0; movs++;
          tocarSom(pinoBuzzer, 1050, 35);
          if (tam[2] == 3) { darCoins(30, "HANOI RESOLVIDO!"); return; }
        } else {
          tocarSom(pinoBuzzer, 200, 80);
        }
      }
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("HANOI Movs:")); display.print(movs);
    display.drawFastHLine(0, 56, 128, SSD1306_WHITE);
    for (int p = 0; p < 3; p++) {
      int cx = 24 + p * 40;
      display.drawFastVLine(cx, 24, 32, SSD1306_WHITE);
      if (p == sel) {
        display.setCursor(cx - 2, 12); display.print(F("v"));
        if (mao != 0) display.fillRect(cx - mao * 4, 20, mao * 8, 3, SSD1306_WHITE);
      }
      for (int k = 0; k < tam[p]; k++) {
        int d = pinos[p][k];
        display.fillRect(cx - d * 4, 51 - k * 6, d * 8, 4, SSD1306_WHITE);
      }
    }
    display.display(); esperarFrameMillis(25);
  }
}

void jogarLightsOut() {
  uint8_t g[4][4] = {{0}};
  auto toggle = [&](int r, int c) {
    if (r >= 0 && r < 4 && c >= 0 && c < 4) g[r][c] ^= 1;
  };
  for (int k = 0; k < 6; k++) {
    int r = random(0, 4), c = random(0, 4);
    toggle(r, c); toggle(r - 1, c); toggle(r + 1, c); toggle(r, c - 1); toggle(r, c + 1);
  }
  int cx = 0, cy = 0, movs = 0;
  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0) { cy = (cy + 3) % 4; esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 4; esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 3) % 4; esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 4; esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      toggle(cy, cx); toggle(cy - 1, cx); toggle(cy + 1, cx); toggle(cy, cx - 1); toggle(cy, cx + 1);
      movs++; tocarSom(pinoBuzzer, 780, 25);
      int acesas = 0;
      for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) acesas += g[r][c];
      if (acesas == 0) { darCoins(28, "LUZES APAGADAS!"); return; }
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("LIGHTS OUT M:")); display.print(movs);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      int sx = 34 + c * 15, sy = 14 + r * 12;
      if (g[r][c]) display.fillRect(sx, sy, 11, 9, SSD1306_WHITE);
      else display.drawRect(sx, sy, 11, 9, SSD1306_WHITE);
    }
    display.drawRect(32 + cx * 15, 12 + cy * 12, 15, 13, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarSudokuMini() {
  uint8_t fixo[4][4] = {{1,0,0,4},{0,0,1,0},{0,1,0,0},{4,0,0,2}};
  uint8_t tab[4][4]  = {{1,0,0,4},{0,0,1,0},{0,1,0,0},{4,0,0,2}};
  int cx = 1, cy = 0;
  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0) { cy = (cy + 3) % 4; esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 4; esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 3) % 4; esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 4; esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (fixo[cy][cx] == 0) {
        tab[cy][cx] = (tab[cy][cx] % 4) + 1;
        tocarSom(pinoBuzzer, 760, 25);
        // Checa se completou corretamente
        bool ok = true;
        for (int i = 0; i < 4; i++) {
          int mL = 0, mC = 0;
          for (int j = 0; j < 4; j++) {
            if (tab[i][j] == 0) ok = false;
            mL |= (1 << tab[i][j]); mC |= (1 << tab[j][i]);
          }
          if (mL != 0b11110 || mC != 0b11110) ok = false;
        }
        if (ok) { darCoins(30, "SUDOKU COMPLETO!"); return; }
      }
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("SUDOKU 4x4 [A]Num"));
    display.drawFastHLine(34, 37, 60, SSD1306_WHITE);
    display.drawFastVLine(63, 13, 48, SSD1306_WHITE);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      display.setCursor(39 + c * 15, 16 + r * 12);
      if (tab[r][c]) display.print(tab[r][c]); else display.print(F("."));
    }
    display.drawRect(36 + cx * 15, 13 + cy * 12, 12, 11, SSD1306_WHITE);
    display.display(); esperarFrameMillis(25);
  }
}

void jogarForca() {
  const char* palavras[6] = {"BOLT", "ESP32", "JOGO", "ROBO", "NAVE", "CAIXA"};
  const char* pal = palavras[random(0, 6)];
  int len = strlen(pal);
  bool rev[8] = {false};
  int erros = 0, letraIdx = 0;
  while (erros < 6) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 1 || dir == 0) { letraIdx = (letraIdx + 1) % 26; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
    if (dir == 3 || dir == 2) { letraIdx = (letraIdx + 25) % 26; tocarSom(pinoBuzzer, 480, 15); esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      char ch = 'A' + letraIdx;
      bool achou = false;
      for (int i = 0; i < len; i++) if (pal[i] == ch) { rev[i] = true; achou = true; }
      if (achou) {
        tocarSom(pinoBuzzer, 1100, 60);
        bool venceu = true;
        for (int i = 0; i < len; i++) if (!rev[i] && pal[i] >= 'A' && pal[i] <= 'Z') venceu = false;
        if (venceu) { darCoins(22, "ACERTOU PALAVRA!"); return; }
      } else {
        erros++; tocarSom(pinoBuzzer, 200, 100);
      }
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("FORCA Erros:")); display.print(erros); display.print(F("/6"));
    display.setTextSize(2); display.setCursor(10, 18);
    for (int i = 0; i < len; i++) {
      if (rev[i] || pal[i] < 'A' || pal[i] > 'Z') display.print(pal[i]);
      else display.print(F("_"));
    }
    display.setTextSize(1); display.setCursor(10, 46);
    display.print(F("Letra: < ")); display.print((char)('A' + letraIdx)); display.print(F(" > [A]"));
    display.display(); esperarFrameMillis(25);
  }
  darCoins(2, "ENFORCADO!");
}

void jogarAdivinhaNum() {
  int segredo = random(1, 101), palpite = 50, tent = 7;
  const char* dica = "CHUTE 1 a 100";
  while (tent > 0) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) { pararMusicaFundo(); return; }
    int dir = lerDirecaoJoystick();
    if (dir == 0 && palpite < 100) { palpite++; esperarFrameMillis(45); }
    if (dir == 2 && palpite > 1) { palpite--; esperarFrameMillis(45); }
    if (dir == 1 && palpite <= 90) { palpite += 10; esperarVoltarAoCentro(); }
    if (dir == 3 && palpite >= 11) { palpite -= 10; esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (palpite == segredo) { tocarSom(pinoBuzzer, 1300, 150); darCoins(25, "ACERTOU O NUM!"); return; }
      tent--;
      dica = (palpite < segredo) ? "MAIOR!" : "MENOR!";
      tocarSom(pinoBuzzer, palpite < segredo ? 700 : 400, 60);
    }
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("ADIVINHA Tent:")); display.print(tent);
    display.setCursor(18, 16); display.print(dica);
    display.setTextSize(2); display.setCursor(44, 34); display.print(palpite);
    display.display(); esperarFrameMillis(20);
  }
  darCoins(2, "ACABOU TENT!");
}


// =========================================================================
// JOGO 30 (ACAO): ZUMBIS NO INTERIOR 3D FPS (Temporadas 1 a 5 - Contos de Stick)
// Otimizado para OLED 128x64 com botoes extras do Controle da TV (IR 1, 2, 3, 4)
// =========================================================================
struct ZniInimigo {
  float x, y;
  uint8_t tipo; // 0=Antigo, 1=Corredor, 2=Vigia
  int8_t hp;
  unsigned long stunAte;
  bool vivo;
};

void zniMostrarCartao(const char* l1, const char* l2, const char* l3, const char* l4) {
  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);  display.print(l1);
  display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
  display.setCursor(0, 15); display.print(l2);
  display.setCursor(0, 27); display.print(l3);
  display.setCursor(0, 39); display.print(l4);
  display.setCursor(0, 54); display.print(F("[A] Continuar"));
  display.display();
  esperarFrameMillis(300);
  while (true) {
    processarControleP2();
    if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
      tocarSom(pinoBuzzer, 820, 40);
      while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) { processarControleP2(); delay(10); }
      return;
    }
    if (botaoBPressionado() || p2BotaoB) return;
    esperarFrameMillis(20);
  }
}

// =========================================================================
// JOGO 30 (ACAO): FRUIT NINJA (Corte frutas e desvie das bombas!)
// =========================================================================
void jogarFruitNinja() {
  int cx = 64, cy = 32;
  int pontos = 0, vidas = 3;
  struct Fruta { float x, y, vx, vy; bool ativa, bomba; };
  Fruta f[5];
  for (int i = 0; i < 5; i++) f[i].ativa = false;
  unsigned long ultSpawn = 0;
  int slashTimer = 0;

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    unsigned long agora = millis();
    if (botaoBPressionado() || p2BotaoB) { pararMusicaFundo(); return; }

    int d = lerDirecaoJoystick();
    if (d == 3 || p2Esq) cx = max(6, cx - 4);
    if (d == 1 || p2Dir) cx = min(121, cx + 4);
    if (d == 0 || p2Cima) cy = max(14, cy - 4);
    if (d == 2 || p2Baixo) cy = min(58, cy + 4);

    bool cortou = false;
    if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
      cortou = true;
      slashTimer = 3;
      tocarSom(pinoBuzzer, 1100, 18);
    }
    if (slashTimer > 0) slashTimer--;

    if (agora - ultSpawn > (unsigned long)max(420, 950 - pontos * 12)) {
      ultSpawn = agora;
      for (int i = 0; i < 5; i++) {
        if (!f[i].ativa) {
          f[i].ativa = true;
          f[i].x = random(16, 112);
          f[i].y = 63;
          f[i].vx = (f[i].x < 64) ? random(6, 18) * 0.1f : -random(6, 18) * 0.1f;
          f[i].vy = -random(36, 48) * 0.1f;
          f[i].bomba = (random(0, 5) == 0);
          break;
        }
      }
    }

    for (int i = 0; i < 5; i++) {
      if (!f[i].ativa) continue;
      f[i].x += f[i].vx;
      f[i].y += f[i].vy;
      f[i].vy += 0.14f;

      if (cortou && abs((int)f[i].x - cx) < 11 && abs((int)f[i].y - cy) < 11) {
        f[i].ativa = false;
        if (f[i].bomba) {
          tocarSom(pinoBuzzer, 120, 220);
          darCoins(pontos, "CORTOU UMA BOMBA!");
          return;
        } else {
          pontos++;
          tocarSom(pinoBuzzer, 1450, 30);
        }
      } else if (f[i].y > 68) {
        f[i].ativa = false;
        if (!f[i].bomba) {
          vidas--;
          tocarSom(pinoBuzzer, 220, 70);
          if (vidas <= 0) {
            darCoins(pontos, "FIM DE FRUIT NINJA!");
            return;
          }
        }
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("PTS:")); display.print(pontos);
    display.setCursor(82, 0); display.print(F("VIDAS:")); display.print(vidas);
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    for (int i = 0; i < 5; i++) {
      if (!f[i].ativa) continue;
      int fx = (int)f[i].x, fy = (int)f[i].y;
      if (f[i].bomba) {
        display.fillCircle(fx, fy, 4, SSD1306_WHITE);
        display.drawLine(fx - 2, fy - 2, fx + 2, fy + 2, SSD1306_BLACK);
        display.drawLine(fx + 2, fy - 2, fx - 2, fy + 2, SSD1306_BLACK);
        display.drawPixel(fx, fy - 6, SSD1306_WHITE);
      } else {
        display.drawCircle(fx, fy, 4, SSD1306_WHITE);
        display.drawPixel(fx, fy - 5, SSD1306_WHITE);
      }
    }

    // Cursor / Lamina
    display.drawCircle(cx, cy, 4, SSD1306_WHITE);
    if (slashTimer > 0) {
      display.drawLine(cx - 8, cy + 6, cx + 8, cy - 6, SSD1306_WHITE);
    }
    display.display();
    esperarFrameMillis(28);
  }
}

// =========================================================================
// JOGO 31 (ACAO): SUBWAY BOLT (Corrida 3 pistas + Pulo + Moedas)
// =========================================================================
void jogarSubwayBolt() {
  int pista = 1; // 0=Esq, 1=Meio, 2=Dir
  float puloY = 0, puloVy = 0;
  int pontos = 0, moedas = 0;
  struct Obs { int pista; float z; bool ativo, moeda; };
  Obs o[5];
  for (int i = 0; i < 5; i++) o[i].ativo = false;
  unsigned long ultSpawn = 0;
  float vel = 0.045f;

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    unsigned long agora = millis();
    if (botaoBPressionado() || p2BotaoB) { pararMusicaFundo(); return; }

    int d = lerDirecaoJoystick();
    if ((d == 3 || p2Esq) && pista > 0) { pista--; tocarSom(pinoBuzzer, 520, 15); esperarVoltarAoCentro(); }
    if ((d == 1 || p2Dir) && pista < 2) { pista++; tocarSom(pinoBuzzer, 620, 15); esperarVoltarAoCentro(); }
    if ((d == 0 || p2Cima || botaoAPressionado() || p2BotaoA || botao8Pressionado()) && puloY == 0) {
      puloVy = 4.6f;
      tocarSom(pinoBuzzer, 820, 25);
    }

    if (puloY > 0 || puloVy > 0) {
      puloY += puloVy;
      puloVy -= 0.45f;
      if (puloY <= 0) { puloY = 0; puloVy = 0; }
    }

    vel = min(0.095f, 0.045f + pontos * 0.00012f);
    pontos++;

    if (agora - ultSpawn > (unsigned long)max(360, 750 - pontos / 4)) {
      ultSpawn = agora;
      for (int i = 0; i < 5; i++) {
        if (!o[i].ativo) {
          o[i].ativo = true;
          o[i].pista = random(0, 3);
          o[i].z = 0.05f; // horizonte
          o[i].moeda = (random(0, 3) == 0);
          break;
        }
      }
    }

    for (int i = 0; i < 5; i++) {
      if (!o[i].ativo) continue;
      o[i].z += vel;
      if (o[i].z >= 0.88f && o[i].z <= 1.05f && o[i].pista == pista) {
        if (o[i].moeda) {
          moedas++;
          o[i].ativo = false;
          tocarSom(pinoBuzzer, 1320, 25);
        } else if (puloY < 8) {
          tocarSom(pinoBuzzer, 150, 180);
          darCoins(moedas * 2 + pontos / 40, "BATEU NO TREM!");
          return;
        }
      }
      if (o[i].z > 1.15f) o[i].ativo = false;
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("DIST:")); display.print(pontos / 5);
    display.setCursor(76, 0); display.print(F("MOEDAS:")); display.print(moedas);
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Linhas de perspectiva das 3 pistas
    display.drawLine(52, 12, 8, 63, SSD1306_WHITE);
    display.drawLine(60, 12, 46, 63, SSD1306_WHITE);
    display.drawLine(68, 12, 82, 63, SSD1306_WHITE);
    display.drawLine(76, 12, 120, 63, SSD1306_WHITE);

    // Desenha obstaculos e moedas em perspectiva
    for (int i = 0; i < 5; i++) {
      if (!o[i].ativo) continue;
      float t = o[i].z;
      int y = 12 + (int)(t * 50.0f);
      int laneOffset = (o[i].pista - 1);
      int x = 64 + (int)(laneOffset * (8.0f + t * 28.0f));
      int sz = max(2, (int)(t * 14.0f));
      if (o[i].moeda) {
        display.drawCircle(x, y - sz / 2, max(2, sz / 3), SSD1306_WHITE);
      } else {
        display.fillRect(x - sz / 2, y - sz, sz, sz, SSD1306_WHITE);
      }
    }

    // Jogador
    int px = 64 + (pista - 1) * 34;
    int py = 54 - (int)puloY;
    display.fillRect(px - 4, py - 8, 8, 8, SSD1306_WHITE);
    display.drawPixel(px - 2, py - 6, SSD1306_BLACK);
    display.drawPixel(px + 2, py - 6, SSD1306_BLACK);
    display.display();
    esperarFrameMillis(28);
  }
}

// =========================================================================
// JOGO 32 (ACAO): JETPACK BOLT (Voe com Jetpack + Lasers + Moedas)
// =========================================================================
void jogarJetpackBolt() {
  float py = 46, vy = 0;
  int dist = 0, moedas = 0;
  struct Laser { float x, y; int h; bool ativo, moeda; };
  Laser l[5];
  for (int i = 0; i < 5; i++) l[i].ativo = false;
  unsigned long ultSpawn = 0;

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    unsigned long agora = millis();
    if (botaoBPressionado() || p2BotaoB) { pararMusicaFundo(); return; }

    int d = lerDirecaoJoystick();
    bool voando = (d == 0 || p2Cima || botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8);
    if (voando) vy -= 0.42f;
    else vy += 0.32f;
    vy = constrain(vy, -3.2f, 3.2f);
    py += vy;
    if (py < 13) { py = 13; vy = 0; }
    if (py > 55) { py = 55; vy = 0; }

    dist++;
    float vel = min(3.8f, 2.0f + dist * 0.0015f);

    if (agora - ultSpawn > (unsigned long)max(450, 900 - dist / 4)) {
      ultSpawn = agora;
      for (int i = 0; i < 5; i++) {
        if (!l[i].ativo) {
          l[i].ativo = true;
          l[i].x = 128;
          l[i].moeda = (random(0, 3) == 0);
          l[i].h = l[i].moeda ? 6 : random(14, 24);
          l[i].y = random(14, 58 - l[i].h);
          break;
        }
      }
    }

    for (int i = 0; i < 5; i++) {
      if (!l[i].ativo) continue;
      l[i].x -= vel;
      if (l[i].x < -6) { l[i].ativo = false; continue; }
      if (l[i].x < 26 && l[i].x + 4 > 16 && py + 6 > l[i].y && py < l[i].y + l[i].h) {
        if (l[i].moeda) {
          moedas++;
          l[i].ativo = false;
          tocarSom(pinoBuzzer, 1380, 25);
        } else {
          tocarSom(pinoBuzzer, 140, 180);
          darCoins(moedas * 2 + dist / 35, "ATINGIDO PELO LASER!");
          return;
        }
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0); display.print(F("M:")); display.print(dist / 4);
    display.setCursor(74, 0); display.print(F("MOEDAS:")); display.print(moedas);
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    display.drawFastHLine(0, 62, 128, SSD1306_WHITE);

    for (int i = 0; i < 5; i++) {
      if (!l[i].ativo) continue;
      if (l[i].moeda) {
        display.drawCircle((int)l[i].x, (int)l[i].y + 3, 3, SSD1306_WHITE);
      } else {
        display.fillRect((int)l[i].x, (int)l[i].y, 3, l[i].h, SSD1306_WHITE);
        display.drawCircle((int)l[i].x + 1, (int)l[i].y, 2, SSD1306_WHITE);
        display.drawCircle((int)l[i].x + 1, (int)l[i].y + l[i].h, 2, SSD1306_WHITE);
      }
    }

    // Personagem com Jetpack
    int iy = (int)py;
    display.fillRect(18, iy, 6, 7, SSD1306_WHITE);
    display.fillRect(15, iy + 2, 3, 5, SSD1306_WHITE); // mochila
    if (voando) {
      display.drawLine(16, iy + 7, 15, iy + 11 + (agora % 3), SSD1306_WHITE);
      display.drawLine(17, iy + 7, 18, iy + 10 + (agora % 3), SSD1306_WHITE);
    }
    display.display();
    esperarFrameMillis(26);
  }
}

// =========================================================================
// CATEGORIA YOUTUBE: MINI YOUTUBE (Animacoes + Som no Buzzer!)
// =========================================================================
void reproduzirMiniVideo(int vidId, const char* titulo) {
  pararMusicaFundo();
  const int TOTAL_FRAMES = 150;
  int musPasso = 0;
  unsigned long proxNota = millis();

  static const uint16_t nyanNotas[16] = {
    622,659,740,988, 622,659,740,988, 1109,1245,1109,932, 988,740,622,659
  };
  static const uint16_t funkNotas[8] = {
    220, 220, 330, 262, 220, 392, 330, 294
  };

  for (int f = 0; f < TOTAL_FRAMES; f++) {
    processarControleP2();
    if (botaoBPressionado() || p2BotaoB) {
      noTone(pinoBuzzer);
      while (botaoBPressionado() || p2BotaoB) delay(10);
      return;
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(2, 1); display.print(F("[>] ")); display.print(titulo);
    display.setTextColor(SSD1306_WHITE);

    if (vidId == 0) {
      // 1. Stickman: Luta Epica
      display.drawFastHLine(0, 52, 128, SSD1306_WHITE);
      int x1 = (f < 40) ? (14 + f / 2) : (f < 90 ? 34 : 26);
      int x2 = (f < 40) ? (110 - f / 2) : (f < 110 ? 90 : 90 + (f - 110));
      int y1 = (f >= 45 && f < 65) ? 28 : 38;
      display.drawCircle(x1, y1, 3, SSD1306_WHITE);
      display.drawFastVLine(x1, y1 + 3, 7, SSD1306_WHITE);
      display.drawLine(x1, y1 + 10, x1 - 3, y1 + 14, SSD1306_WHITE);
      display.drawLine(x1, y1 + 10, x1 + 3, y1 + 14, SSD1306_WHITE);
      display.drawLine(x1, y1 + 5, x1 + 6, y1 + 4, SSD1306_WHITE);
      if (x2 < 126) {
        display.drawCircle(x2, 38, 3, SSD1306_WHITE);
        display.drawFastVLine(x2, 41, 7, SSD1306_WHITE);
        display.drawLine(x2, 48, x2 - 3, 52, SSD1306_WHITE);
        display.drawLine(x2, 48, x2 + 3, 52, SSD1306_WHITE);
        display.drawLine(x2, 43, x2 - 6, 42, SSD1306_WHITE);
      }
      if (f >= 75 && f < 130) {
        int beamW = min(90, (f - 75) * 4);
        display.fillRect(x1 + 7, 40, beamW, 5, SSD1306_WHITE);
        if (somLigado && f % 3 == 0) tone(pinoBuzzer, 320 + (f % 15) * 45, 35);
      } else if (somLigado && (f == 42 || f == 55 || f == 68)) {
        tone(pinoBuzzer, 180, 60);
      }
    } else if (vidId == 1) {
      // 2. Sans vs Frisk
      utAtualizarMusica(7, 0, musPasso, proxNota);
      utDesenharBoss(7, 57, 13, true, (f % 20 < 10) ? -2 : 2);
      display.drawRect(26, 26, 76, 26, SSD1306_WHITE);
      int hx = 64 + (int)(sinf(f * 0.2f) * 24.0f);
      int hy = 38 + (int)(cosf(f * 0.25f) * 7.0f);
      display.fillRect(hx, hy, 3, 3, SSD1306_WHITE);
      int ox = 28 + ((f * 3) % 70);
      display.fillRect(ox, 42, 3, 9, SSD1306_WHITE);
      if (f % 35 > 22) display.fillRect(27, 32, 74, 5, SSD1306_WHITE);
    } else if (vidId == 2) {
      // 3. Foguete ate a Lua
      if (f < 36) {
        int cnt = 3 - (f / 12);
        display.setTextSize(2); display.setCursor(58, 22); display.print(cnt); display.setTextSize(1);
        if (somLigado && f % 12 == 0) tone(pinoBuzzer, 660, 80);
      } else if (f < 105) {
        int ry = 52 - (f - 36);
        display.fillTriangle(64, ry - 10, 58, ry, 70, ry, SSD1306_WHITE);
        display.fillRect(60, ry, 8, 8, SSD1306_WHITE);
        display.drawLine(62, ry + 8, 60, ry + 14 + (f % 3), SSD1306_WHITE);
        display.drawLine(66, ry + 8, 68, ry + 14 + (f % 3), SSD1306_WHITE);
        for (int s = 0; s < 8; s++) display.drawPixel((s * 19 + f) % 128, (s * 13 + f * 2) % 44 + 11, SSD1306_WHITE);
        if (somLigado && f % 4 == 0) tone(pinoBuzzer, 160 + (f - 36) * 12, 35);
      } else {
        display.drawCircle(64, 78, 34, SSD1306_WHITE);
        display.drawFastVLine(64, 28, 16, SSD1306_WHITE);
        display.fillRect(64, 28, 12, 7, SSD1306_WHITE);
        display.setCursor(28, 16); display.print(F("POUSO NA LUA!"));
        if (somLigado && f == 105) tone(pinoBuzzer, 1046, 180);
      }
    } else if (vidId == 3) {
      // 4. Gatinho Nyan Cat
      if (somLigado && millis() >= proxNota) {
        tone(pinoBuzzer, nyanNotas[musPasso % 16], 90);
        musPasso = (musPasso + 1) % 16;
        proxNota = millis() + 110;
      }
      int cy = 28 + ((f / 4) % 2) * 3;
      for (int rx = 0; rx < 56; rx += 4) {
        int wy = cy + ((rx / 4 + f / 3) % 2) * 2;
        display.drawFastHLine(rx, wy, 4, SSD1306_WHITE);
        display.drawFastHLine(rx, wy + 4, 4, SSD1306_WHITE);
        display.drawFastHLine(rx, wy + 8, 4, SSD1306_WHITE);
      }
      display.fillRect(56, cy - 1, 16, 12, SSD1306_WHITE);
      display.fillRect(70, cy + 1, 9, 8, SSD1306_WHITE);
      display.drawPixel(71, cy, SSD1306_WHITE); display.drawPixel(77, cy, SSD1306_WHITE);
      display.drawPixel(73, cy + 4, SSD1306_BLACK); display.drawPixel(77, cy + 4, SSD1306_BLACK);
      for (int s = 0; s < 6; s++) display.drawPixel((128 - (f * 3 + s * 23) % 128), 14 + (s * 7), SSD1306_WHITE);
    } else if (vidId == 4) {
      // 5. Corrida F1 Turbo
      display.drawFastHLine(0, 24, 128, SSD1306_WHITE);
      display.drawFastHLine(0, 48, 128, SSD1306_WHITE);
      for (int lx = -(f * 6) % 20; lx < 128; lx += 20) display.drawFastHLine(lx, 36, 10, SSD1306_WHITE);
      display.fillRect((f * 2) % 120, 27, 14, 6, SSD1306_WHITE);
      display.fillRect((f * 3) % 120, 40, 14, 6, SSD1306_WHITE);
      if (somLigado && f % 3 == 0) tone(pinoBuzzer, 180 + (f % 25) * 20, 30);
    } else if (vidId == 5) {
      // 6. Chuva de Meteoros
      display.fillRect(6, 40, 14, 14, SSD1306_WHITE);
      display.fillRect(26, 34, 16, 20, SSD1306_WHITE);
      display.fillRect(50, 38, 18, 16, SSD1306_WHITE);
      display.fillRect(76, 32, 16, 22, SSD1306_WHITE);
      display.fillRect(100, 39, 20, 15, SSD1306_WHITE);
      for (int m = 0; m < 3; m++) {
        int mx = (m * 42 + f * 2) % 120 + 4;
        int my = 12 + ((f * 3 + m * 17) % 24);
        display.fillCircle(mx, my, 2, SSD1306_WHITE);
        display.drawLine(mx, my, mx - 6, my - 6, SSD1306_WHITE);
        if (my > 30) {
          display.drawLine(64, 38, mx, my, SSD1306_WHITE);
          if (somLigado && f % 4 == 0) tone(pinoBuzzer, 950 - my * 15, 25);
        }
      }
    } else if (vidId == 6) {
      // 7. Pac-Man Perseguicao
      int px = (f * 2) % 140 - 10;
      int gx = px - 22;
      for (int d = 8; d < 124; d += 12) if (d > px + 6) display.fillCircle(d, 33, 1, SSD1306_WHITE);
      display.fillCircle(px, 33, 7, SSD1306_WHITE);
      if ((f / 3) % 2 == 0) display.fillTriangle(px, 33, px + 8, 27, px + 8, 39, SSD1306_BLACK);
      if (gx > -8) {
        display.fillCircle(gx, 31, 6, SSD1306_WHITE);
        display.fillRect(gx - 6, 31, 13, 7, SSD1306_WHITE);
        display.drawPixel(gx - 2, 30, SSD1306_BLACK); display.drawPixel(gx + 2, 30, SSD1306_BLACK);
      }
      if (somLigado && f % 6 == 0) tone(pinoBuzzer, ((f / 6) % 2 == 0) ? 440 : 587, 35);
    } else if (vidId == 7) {
      // 8. Matrix: Chuva de Codigo
      for (int c = 0; c < 16; c++) {
        int cy = 12 + ((f * (2 + (c % 3)) + c * 17) % 44);
        display.setCursor(c * 8, cy);
        display.print((char)('0' + ((f + c * 7) % 10)));
        if (cy > 20) { display.setCursor(c * 8, cy - 8); display.print((char)('A' + ((f + c * 3) % 26))); }
      }
      if (somLigado && f % 5 == 0) tone(pinoBuzzer, 700 + ((f * 73) % 600), 18);
    } else if (vidId == 8) {
      // 9. Duelo Sabre de Luz
      display.drawFastHLine(0, 52, 128, SSD1306_WHITE);
      int sway = (int)(sinf(f * 0.25f) * 10.0f);
      // Jedi 1
      display.drawCircle(36, 34, 3, SSD1306_WHITE); display.drawFastVLine(36, 37, 9, SSD1306_WHITE);
      display.drawLine(36, 46, 32, 52, SSD1306_WHITE); display.drawLine(36, 46, 40, 52, SSD1306_WHITE);
      display.drawLine(40, 40, 62, 24 + sway, SSD1306_WHITE);
      display.drawLine(40, 41, 62, 25 + sway, SSD1306_WHITE);
      // Sith 2
      display.drawCircle(92, 34, 3, SSD1306_WHITE); display.drawFastVLine(92, 37, 9, SSD1306_WHITE);
      display.drawLine(92, 46, 88, 52, SSD1306_WHITE); display.drawLine(92, 46, 96, 52, SSD1306_WHITE);
      display.drawLine(88, 40, 64, 24 + sway, SSD1306_WHITE);
      if (abs(sway) < 3) {
        display.drawCircle(63, 25 + sway, 4, SSD1306_WHITE);
        if (somLigado) tone(pinoBuzzer, 1100, 25);
      } else if (somLigado && f % 4 == 0) tone(pinoBuzzer, 140 + abs(sway) * 12, 30);
    } else if (vidId == 9) {
      // 10. Dino vs Meteoro
      display.drawFastHLine(0, 52, 128, SSD1306_WHITE);
      int dx = 20 + (f / 2) % 85;
      int dy = (f % 24 < 8) ? 32 : 40;
      display.fillRect(dx, dy, 8, 10, SSD1306_WHITE);
      display.fillRect(dx + 5, dy - 4, 6, 5, SSD1306_WHITE);
      int mx = 120 - (f % 50) * 2;
      int my = 12 + (f % 50);
      display.fillCircle(mx, my, 4, SSD1306_WHITE);
      display.drawLine(mx, my, mx + 10, my - 10, SSD1306_WHITE);
      if (somLigado && f % 8 == 0) tone(pinoBuzzer, 300 + (my * 8), 25);
    } else if (vidId == 10) {
      // 11. Aquario de Peixes
      for (int p = 0; p < 4; p++) {
        int px = ((p % 2 == 0) ? (f * 2 + p * 30) : (128 - (f * 2 + p * 25) % 128)) % 128;
        int py = 18 + p * 9 + (int)(sinf(f * 0.15f + p) * 2.0f);
        display.drawCircle(px, py, 3, SSD1306_WHITE);
        display.drawLine(px - 3, py, px - 7, py - 3, SSD1306_WHITE);
        display.drawLine(px - 3, py, px - 7, py + 3, SSD1306_WHITE);
      }
      // Bolhas
      for (int b = 0; b < 5; b++) display.drawCircle(20 + b * 22, 54 - ((f + b * 11) % 40), 1, SSD1306_WHITE);
      if (somLigado && f % 14 == 0) tone(pinoBuzzer, 800 + (f % 5) * 120, 20);
    } else if (vidId == 11) {
      // 12. Futebol: Golaco!
      display.drawFastHLine(0, 52, 128, SSD1306_WHITE);
      display.drawRect(102, 26, 22, 26, SSD1306_WHITE); // Trave
      int bx = (f < 25) ? 24 : min(114, 24 + (f - 25) * 3);
      int by = (f < 25) ? 48 : (int)(48 - sinf(min(3.14f, (f - 25) * 0.1f)) * 24.0f);
      display.fillCircle(bx, by, 3, SSD1306_WHITE);
      display.drawCircle(18, 38, 3, SSD1306_WHITE); display.drawFastVLine(18, 41, 11, SSD1306_WHITE);
      if (bx >= 102) {
        display.setCursor(38, 16); display.print(F("GOOOOOL!!!"));
        if (somLigado && f % 5 == 0) tone(pinoBuzzer, 988 + (f % 3) * 150, 35);
      } else if (somLigado && f == 25) tone(pinoBuzzer, 260, 50);
    } else if (vidId == 12) {
      // 13. Invasao OVNI
      int ux = 64 + (int)(sinf(f * 0.12f) * 38.0f);
      display.drawCircle(ux, 20, 6, SSD1306_WHITE);
      display.fillRect(ux - 12, 20, 25, 4, SSD1306_WHITE);
      if ((f / 10) % 2 == 0) {
        display.drawTriangle(ux, 24, ux - 14, 54, ux + 14, 54, SSD1306_WHITE);
        display.fillCircle(ux, 52 - (f % 24), 2, SSD1306_WHITE); // abducao
        if (somLigado && f % 3 == 0) tone(pinoBuzzer, 500 + (f % 10) * 60, 25);
      }
      display.drawFastHLine(0, 54, 128, SSD1306_WHITE);
    } else if (vidId == 13) {
      // 14. Vulcao em Erupcao
      display.fillTriangle(64, 24, 34, 54, 94, 54, SSD1306_WHITE);
      display.fillRect(58, 24, 12, 4, SSD1306_BLACK);
      for (int p = 0; p < 8; p++) {
        int t = (f + p * 7) % 24;
        int px = 64 + ((p % 2 == 0) ? 1 : -1) * (t * (1 + p % 3) / 2);
        int py = 24 - t + (t * t) / 14;
        if (py > 10 && py < 55) display.fillCircle(px, py, 2, SSD1306_WHITE);
      }
      if (somLigado && f % 4 == 0) tone(pinoBuzzer, 110 + (f % 7) * 25, 35);
    } else if (vidId == 14) {
      // 15. Robo Dancando Funk
      if (somLigado && millis() >= proxNota) {
        tone(pinoBuzzer, funkNotas[musPasso % 8], 80);
        musPasso = (musPasso + 1) % 8;
        proxNota = millis() + 140;
      }
      int step = (f / 5) % 2;
      int rx = 56 + (step ? 4 : -4);
      display.drawRect(rx, 16, 16, 12, SSD1306_WHITE);
      display.fillRect(rx + 3, 20, 3, 3, SSD1306_WHITE); display.fillRect(rx + 10, 20, 3, 3, SSD1306_WHITE);
      display.drawRect(rx - 2, 29, 20, 14, SSD1306_WHITE);
      display.drawLine(rx - 2, 32, rx - 10, step ? 24 : 40, SSD1306_WHITE);
      display.drawLine(rx + 18, 32, rx + 26, step ? 40 : 24, SSD1306_WHITE);
      display.drawLine(rx + 3, 43, rx + (step ? 0 : 5), 54, SSD1306_WHITE);
      display.drawLine(rx + 13, 43, rx + (step ? 16 : 11), 54, SSD1306_WHITE);
    } else if (vidId == 15) {
      // 16. Ninja das Shurikens
      display.drawFastHLine(0, 52, 128, SSD1306_WHITE);
      display.fillCircle(20, 38, 3, SSD1306_WHITE); display.drawFastVLine(20, 41, 11, SSD1306_WHITE);
      int sx = 28 + (f * 5) % 92;
      int sy = 36 + (int)(sinf(f * 0.3f) * 6.0f);
      display.drawLine(sx - 4, sy, sx + 4, sy, SSD1306_WHITE);
      display.drawLine(sx, sy - 4, sx, sy + 4, SSD1306_WHITE);
      display.drawRect(114, 30, 8, 22, SSD1306_WHITE);
      if (somLigado && f % 6 == 0) tone(pinoBuzzer, 1200 - (sx * 4), 18);
    } else if (vidId == 16) {
      // 17. Trem Bala Expresso
      display.drawFastHLine(0, 48, 128, SSD1306_WHITE);
      for (int p = 0; p < 6; p++) display.drawFastVLine((128 - (f * 6 + p * 24) % 128), 14, 34, SSD1306_WHITE);
      display.fillRect(18, 34, 82, 13, SSD1306_WHITE);
      display.fillTriangle(100, 34, 100, 47, 116, 47, SSD1306_WHITE);
      for (int w = 24; w < 94; w += 12) display.fillRect(w, 37, 7, 4, SSD1306_BLACK);
      if (somLigado && f % 8 == 0) tone(pinoBuzzer, 220, 25);
    } else if (vidId == 17) {
      // 18. Batalha Espacial 3D
      for (int s = 0; s < 14; s++) {
        int dist = (f * 3 + s * 11) % 60;
        float a = s * 0.45f;
        display.drawPixel(64 + (int)(cosf(a) * dist), 33 + (int)(sinf(a) * dist * 0.5f), SSD1306_WHITE);
      }
      int tx = 64 + (int)(sinf(f * 0.1f) * 28.0f);
      display.drawCircle(tx, 28, 7, SSD1306_WHITE);
      if (f % 10 < 4) {
        display.drawLine(10, 54, tx, 28, SSD1306_WHITE);
        display.drawLine(118, 54, tx, 28, SSD1306_WHITE);
        if (somLigado) tone(pinoBuzzer, 900 - (f % 4) * 150, 20);
      }
    } else if (vidId == 18) {
      // 19. Pinguim no Gelo
      display.drawFastHLine(0, 50, 128, SSD1306_WHITE);
      int px = (f * 2) % 130 - 6;
      int py = 42 - abs((int)(sinf(f * 0.25f) * 10.0f));
      display.fillCircle(px, py, 5, SSD1306_WHITE);
      display.fillCircle(px, py - 6, 3, SSD1306_WHITE);
      display.drawLine(px + 3, py - 6, px + 6, py - 5, SSD1306_WHITE);
      if (somLigado && f % 10 == 0) tone(pinoBuzzer, 660 + (py % 5) * 40, 25);
    } else {
      // 20. Fogos de Artificio
      int ciclo = f % 30;
      int fx = 24 + ((f / 30) * 37) % 80;
      int fy = 18 + ((f / 30) * 19) % 20;
      if (ciclo < 12) {
        display.drawPixel(fx, 54 - ciclo * 3, SSD1306_WHITE);
        if (somLigado && ciclo % 3 == 0) tone(pinoBuzzer, 400 + ciclo * 40, 18);
      } else {
        int r = (ciclo - 12) * 2;
        for (int k = 0; k < 8; k++) {
          float a = k * 0.785f;
          display.drawPixel(fx + (int)(cosf(a) * r), fy + (int)(sinf(a) * r), SSD1306_WHITE);
        }
        if (somLigado && ciclo == 12) tone(pinoBuzzer, 160, 70);
      }
    }

    display.drawFastHLine(0, 56, 128, SSD1306_WHITE);
    int progW = (f * 124) / TOTAL_FRAMES;
    display.fillRect(2, 59, progW, 3, SSD1306_WHITE);
    display.display();
    delay(42);
  }
  noTone(pinoBuzzer);
}

// =========================================================================
// YOUTUBE SHORTS INFINITO (Cima/Baixo troca Short, A da Like, B sai!)
// =========================================================================
void abrirYouTubeShorts() {
  pararMusicaFundo();
  unsigned long shortNum = 1;
  int frame = 0;
  bool curtiu = false;
  unsigned long likesBase = 1240;

  const char* prefixos[8] = {"POV:", "OMG!", "TESTE", "MEGA", "TOP", "WOW!", "MODO", "TURBO"};
  const char* temas[12] = {
    "Parkour", "Satisfat", "Espiral", "Dodge", "Neon", "Foguete",
    "Batida", "Meme", "Cubo 3D", "Portal", "Drift", "Slime"
  };

  while (true) {
    processarControleP2();
    if (botaoBPressionado() || p2BotaoB) {
      noTone(pinoBuzzer);
      while (botaoBPressionado() || p2BotaoB) delay(10);
      return;
    }

    int d = lerDirecaoJoystick();
    if (d == 2 || p2Baixo) {
      shortNum++;
      frame = 0; curtiu = false;
      likesBase = 500 + ((shortNum * 7919UL) % 95000UL);
      tocarSom(pinoBuzzer, 760, 20);
      esperarVoltarAoCentro();
    } else if ((d == 0 || p2Cima) && shortNum > 1) {
      shortNum--;
      frame = 0; curtiu = false;
      likesBase = 500 + ((shortNum * 7919UL) % 95000UL);
      tocarSom(pinoBuzzer, 520, 20);
      esperarVoltarAoCentro();
    }

    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      curtiu = !curtiu;
      tocarSom(pinoBuzzer, curtiu ? 1320 : 420, 35);
      while (botaoAPressionado() || p2BotaoA || botao8Pressionado()) delay(10);
    }

    // Semente procedural unica para cada Short (infinito!)
    unsigned long seed = shortNum * 2654435761UL;
    int estilo = (int)(seed % 12);
    int vel = 1 + (int)((seed >> 4) % 3);
    int f = frame * vel;

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);

    // Moldura vertical de Short no centro + barra lateral estilo YouTube Shorts
    display.drawFastVLine(96, 0, 64, SSD1306_WHITE);
    display.setCursor(99, 2); display.print(F("SHRT"));
    display.setCursor(99, 12); display.print(F("#")); display.print(shortNum);
    display.setCursor(99, 26); display.print(curtiu ? F("<3*") : F("<3 "));
    display.setCursor(99, 36); display.print((likesBase + (curtiu ? 1 : 0)) / 1000); display.print(F("K"));
    display.setCursor(99, 50); display.print(F("^v"));

    // Area da animacao (0..94, 0..52)
    if (estilo == 0) {
      // Parkour infinito
      display.drawFastHLine(0, 46, 94, SSD1306_WHITE);
      int ox = 94 - (f * 3) % 96;
      display.fillRect(ox, 38, 6, 8, SSD1306_WHITE);
      int py = (ox > 16 && ox < 40) ? 26 : 36;
      display.drawCircle(24, py, 3, SSD1306_WHITE); display.drawFastVLine(24, py + 3, 7, SSD1306_WHITE);
    } else if (estilo == 1) {
      // Bola Quicando Satisfatoria
      int bx = 10 + abs(((f * 3) % 148) - 74);
      int by = 8 + abs(((f * 2) % 72) - 36);
      display.drawRect(6, 4, 82, 44, SSD1306_WHITE);
      display.fillCircle(bx, by, 4, SSD1306_WHITE);
    } else if (estilo == 2) {
      // Espiral Hipnotica
      for (int i = 0; i < 16; i++) {
        float a = (f * 0.12f) + i * 0.45f;
        int r = 2 + i * 2;
        display.drawPixel(48 + (int)(cosf(a) * r), 26 + (int)(sinf(a) * r * 0.65f), SSD1306_WHITE);
      }
    } else if (estilo == 3) {
      // Mini Dodge
      display.drawRect(14, 8, 66, 36, SSD1306_WHITE);
      int hx = 47 + (int)(sinf(f * 0.15f) * 20.0f);
      int hy = 26 + (int)(cosf(f * 0.2f) * 10.0f);
      display.fillRect(hx, hy, 3, 3, SSD1306_WHITE);
      display.fillRect(16 + (f * 3) % 60, 32, 3, 10, SSD1306_WHITE);
    } else if (estilo == 4) {
      // Chuva Neon
      for (int c = 0; c < 11; c++) {
        int y = (f * 2 + c * 13) % 48;
        display.drawFastVLine(4 + c * 8, y, 6, SSD1306_WHITE);
      }
    } else if (estilo == 5) {
      // Foguetinho Loop
      int ry = 48 - (f * 2) % 48;
      display.fillTriangle(48, ry - 8, 43, ry, 53, ry, SSD1306_WHITE);
      display.drawPixel(48, ry + 3, SSD1306_WHITE);
    } else if (estilo == 6) {
      // Equalizador Musical
      for (int b = 0; b < 9; b++) {
        int h = 6 + abs((int)(sinf(f * 0.2f + b * 0.8f) * 34.0f));
        display.fillRect(6 + b * 9, 48 - h, 6, h, SSD1306_WHITE);
      }
    } else if (estilo == 7) {
      // Carinha Meme Piscando
      display.drawCircle(48, 26, 18, SSD1306_WHITE);
      display.fillCircle(41, 22, 2, SSD1306_WHITE);
      if ((frame / 8) % 2 == 0) display.fillCircle(55, 22, 2, SSD1306_WHITE);
      else display.drawFastHLine(52, 22, 6, SSD1306_WHITE);
      display.drawLine(40, 33, 56, 33, SSD1306_WHITE);
    } else if (estilo == 8) {
      // Cubo 3D Girando
      int w = 6 + abs((int)(sinf(f * 0.1f) * 16.0f));
      display.drawRect(48 - w, 12, w * 2, 28, SSD1306_WHITE);
      display.drawRect(48 - w / 2, 16, w, 20, SSD1306_WHITE);
    } else if (estilo == 9) {
      // Portal Dimensional
      for (int r = (f % 8); r < 24; r += 6) display.drawCircle(48, 26, r, SSD1306_WHITE);
    } else if (estilo == 10) {
      // Mini Carro Drift
      display.drawFastHLine(0, 44, 94, SSD1306_WHITE);
      int cx = (f * 3) % 82;
      display.fillRect(cx, 36, 14, 6, SSD1306_WHITE);
      display.drawCircle(cx - 3, 42, 2, SSD1306_WHITE);
    } else {
      // Slime Pulando
      int sy = 44 - abs((int)(sinf(f * 0.2f) * 20.0f));
      display.fillCircle(48, sy, 7, SSD1306_WHITE);
      display.drawPixel(46, sy - 2, SSD1306_BLACK); display.drawPixel(50, sy - 2, SSD1306_BLACK);
    }

    // Som procedural leve por batida
    if (somLigado && frame % 5 == 0) {
      int nota = 260 + ((int)((seed + (frame / 5) * 97) % 8) * 75);
      tone(pinoBuzzer, nota, 32);
    }

    // Legenda no rodape do Short
    display.fillRect(0, 53, 95, 11, SSD1306_BLACK);
    display.setCursor(1, 55);
    display.print(prefixos[(seed >> 8) % 8]); display.print(F(" ")); display.print(temas[estilo]);

    display.display();
    frame++;
    delay(45);
  }
}

void abrirMiniYouTube() {
  const int TOTAL_VIDEOS = 20;
  const char* videos[20] = {
    "Stickman: Luta Epica",
    "Sans vs Frisk (Anim)",
    "Foguete ate a Lua",
    "Gatinho Nyan Cat",
    "Corrida F1 Turbo",
    "Chuva de Meteoros",
    "Pac-Man Perseguicao",
    "Matrix: Chuva Codigo",
    "Duelo Sabre de Luz",
    "Dino vs Meteoro",
    "Aquario de Peixes",
    "Futebol: Golaco!",
    "Invasao OVNI Disco",
    "Vulcao em Erupcao",
    "Robo Dancando Funk",
    "Ninja das Shurikens",
    "Trem Bala Expresso",
    "Batalha Espacial 3D",
    "Pinguim no Gelo",
    "Fogos de Artificio"
  };
  int aba = 0; // 0 = VIDEOS, 1 = SHORTS
  int sel = 0, top = 0;

  while (true) {
    processarControleP2();
    int d = lerDirecaoJoystick();
    if (d == 1 || p2Dir) { aba = 1; tocarSom(pinoBuzzer, 700, 20); esperarVoltarAoCentro(); }
    if (d == 3 || p2Esq) { aba = 0; tocarSom(pinoBuzzer, 600, 20); esperarVoltarAoCentro(); }

    if (aba == 0) {
      if (d == 2 || p2Baixo) { sel = (sel + 1) % TOTAL_VIDEOS; tocarSom(pinoBuzzer, 580, 18); esperarVoltarAoCentro(); }
      if (d == 0 || p2Cima) { sel = (sel + TOTAL_VIDEOS - 1) % TOTAL_VIDEOS; tocarSom(pinoBuzzer, 640, 18); esperarVoltarAoCentro(); }
      if (sel < top) top = sel;
      if (sel >= top + 4) top = sel - 3;
    }

    if (botaoBPressionado() || p2BotaoB) {
      tocarSom(pinoBuzzer, 380, 40);
      while (botaoBPressionado() || p2BotaoB) delay(10);
      return;
    }

    if (botaoAPressionado() || p2BotaoA || botao8Pressionado()) {
      while (botaoAPressionado() || p2BotaoA || botao8Pressionado()) delay(10);
      tocarSom(pinoBuzzer, 920, 40);
      if (aba == 1) {
        abrirYouTubeShorts();
      } else {
        reproduzirMiniVideo(sel, videos[sel]);
        // Avanca selecao automaticamente para facilitar maratonar!
        sel = (sel + 1) % TOTAL_VIDEOS;
      }
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    // Cabecalho com abas [VIDEOS] e [SHORTS]
    display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(2, 1);
    display.print(aba == 0 ? F("[VIDEOS]  SHORTS ") : F(" VIDEOS  [SHORTS]"));
    display.setTextColor(SSD1306_WHITE);

    if (aba == 0) {
      for (int k = 0; k < 4; k++) {
        int idx = top + k;
        if (idx >= TOTAL_VIDEOS) break;
        display.setCursor(2, 14 + k * 10);
        display.print(sel == idx ? F(">") : F(" "));
        display.print(videos[idx]);
      }
      display.setCursor(0, 56); display.print(F("[A]Ver  <Esq/Dir>Aba"));
    } else {
      display.setCursor(18, 18); display.print(F("YOUTUBE SHORTS"));
      display.setCursor(10, 30); display.print(F("Feed INFINITO de"));
      display.setCursor(10, 40); display.print(F("animacoes + som!"));
      display.setCursor(0, 56); display.print(F("[A]Abrir Shorts [B]Sair"));
    }
    display.display();
    delay(20);
  }
}

// =========================================================================
// JOGO 31 (ACAO): UNDERTALE BOSSES (8 Bosses + FIGHT / ACT / ITEM / MERCY)
// Bosses: Toriel, Papyrus, Undyne, Mettaton, Asgore, Omega Flowey, Asriel, Sans
// =========================================================================
struct NotaUT { uint16_t freq; uint16_t durMs; };

void utAtualizarMusica(int bossId, int faseMus, int &passo, unsigned long &proxNota) {
  if (!somLigado) return;
  unsigned long agora = millis();
  if (agora < sfxAte || agora < proxNota) return;

  static const NotaUT mFallenDown[14] PROGMEM = {
    {740,545}, {554,273}, {740,545}, {554,273}, {740,545}, {554,273}, {740,545}, {554,273},
    {740,545}, {659,273}, {587,545}, {554,273}, {494,818}, {440,818}
  };

  static const NotaUT mHeartache[13] PROGMEM = {
    {415,227}, {554,227}, {622,227}, {659,227}, {740,455}, {659,227}, {622,227}, {554,455},
    {494,455}, {415,909}, {440,455}, {494,455}, {554,909}
  };

  static const NotaUT mNyeh[57] PROGMEM = {
    {262,200}, {294,200}, {311,200}, {262,200}, {294,200}, {311,200}, {392,400}, {370,400},
    {392,400}, {370,200}, {392,200}, {415,200}, {392,200}, {349,200}, {311,200}, {294,400},
    {262,200}, {294,200}, {311,200}, {262,200}, {294,200}, {311,200}, {415,400}, {392,400},
    {415,400}, {392,200}, {415,200}, {466,200}, {415,200}, {392,200}, {349,200}, {392,400},
    {523,200}, {392,200}, {415,200}, {466,200}, {415,200}, {392,200}, {349,200}, {311,200},
    {294,200}, {311,200}, {349,200}, {392,200}, {311,400}, {262,400}, {415,200}, {392,200},
    {349,200}, {311,200}, {294,200}, {311,200}, {349,200}, {294,200}, {392,400}, {247,400},
    {262,800}
  };

  static const NotaUT mBonetrousle[61] PROGMEM = {
    {262,200}, {392,200}, {523,200}, {622,200}, {932,300}, {880,100}, {784,200}, {880,100},
    {932,100}, {784,200}, {622,200}, {523,200}, {494,100}, {523,100}, {587,100}, {622,100},
    {523,200}, {392,200}, {311,200}, {247,100}, {220,100}, {247,100}, {262,200}, {311,200},
    {262,400}, {523,200}, {622,200}, {831,300}, {784,100}, {740,200}, {784,200}, {523,200},
    {392,200}, {311,200}, {262,200}, {294,100}, {311,100}, {349,100}, {392,100}, {311,200},
    {262,200}, {392,100}, {370,100}, {392,100}, {523,400}, {698,400}, {784,200}, {831,200},
    {932,400}, {784,400}, {1047,400}, {932,200}, {831,200}, {784,400}, {698,400}, {622,400},
    {587,200}, {523,200}, {587,400}, {494,400}, {523,600}
  };

  static const NotaUT mSpear[14] PROGMEM = {
    {392,682}, {587,341}, {523,682}, {494,341}, {523,682}, {587,341}, {440,1023}, {392,682},
    {587,341}, {698,682}, {659,341}, {523,682}, {587,341}, {440,1023}
  };

  static const NotaUT mTrueHero[14] PROGMEM = {
    {349,400}, {523,400}, {466,400}, {349,400}, {415,600}, {415,200}, {466,400}, {523,400},
    {554,400}, {622,400}, {523,400}, {415,400}, {466,800}, {392,800}
  };

  static const NotaUT mMetalCrusher[55] PROGMEM = {
    {415,259}, {415,259}, {494,259}, {415,259}, {622,517}, {587,259}, {554,259}, {494,259},
    {466,259}, {494,259}, {415,259}, {370,517}, {415,259}, {415,259}, {494,259}, {415,259},
    {622,517}, {659,259}, {740,259}, {831,517}, {740,259}, {659,259}, {622,1034}, {659,776},
    {622,259}, {554,517}, {494,517}, {440,776}, {415,259}, {370,517}, {311,517}, {415,517},
    {466,259}, {494,259}, {554,517}, {622,517}, {494,1034}, {622,259}, {831,259}, {740,259},
    {659,259}, {622,517}, {494,517}, {554,259}, {622,259}, {659,259}, {554,259}, {622,1034},
    {740,259}, {659,259}, {622,259}, {554,259}, {494,517}, {466,517}, {415,1034}
  };

  static const NotaUT mGlamour[59] PROGMEM = {
    {494,203}, {659,203}, {740,203}, {784,203}, {740,101}, {784,101}, {740,203}, {659,203},
    {587,203}, {494,405}, {440,203}, {494,203}, {587,203}, {659,405}, {494,203}, {659,203},
    {740,203}, {784,203}, {880,203}, {784,203}, {740,203}, {659,203}, {784,405}, {740,405},
    {659,405}, {587,405}, {523,405}, {494,405}, {466,405}, {494,405}, {659,203}, {740,203},
    {784,203}, {880,203}, {988,405}, {740,405}, {622,608}, {659,203}, {740,405}, {494,405},
    {831,608}, {740,203}, {659,405}, {622,405}, {554,405}, {622,203}, {659,203}, {740,405},
    {622,405}, {494,811}, {831,405}, {740,203}, {659,203}, {622,405}, {554,405}, {494,405},
    {554,203}, {622,203}, {494,1216}
  };

  static const NotaUT mNeo[14] PROGMEM = {
    {554,207}, {831,207}, {740,207}, {554,207}, {659,207}, {659,103}, {740,103}, {554,414},
    {554,207}, {880,207}, {831,207}, {740,207}, {659,207}, {554,621}
  };

  static const NotaUT mBergen[14] PROGMEM = {
    {277,531}, {415,531}, {370,531}, {277,531}, {330,796}, {330,265}, {370,531}, {415,531},
    {440,531}, {415,531}, {370,531}, {330,531}, {311,1062}, {247,1062}
  };

  static const NotaUT mAsgore[15] PROGMEM = {
    {659,783}, {622,261}, {554,522}, {415,522}, {440,522}, {494,261}, {554,261}, {494,522},
    {415,522}, {659,783}, {622,261}, {554,522}, {622,522}, {659,1043}, {831,1043}
  };

  static const NotaUT mNightmare[14] PROGMEM = {
    {440,158}, {466,158}, {659,158}, {466,158}, {440,158}, {622,158}, {440,158}, {415,158},
    {440,158}, {698,158}, {659,158}, {622,158}, {587,316}, {466,316}
  };

  static const NotaUT mFinale[14] PROGMEM = {
    {698,474}, {659,158}, {698,316}, {784,316}, {831,474}, {784,158}, {698,316}, {622,316},
    {554,316}, {622,158}, {698,158}, {784,316}, {523,316}, {698,632}
  };

  static const NotaUT mHopes[59] PROGMEM = {
    {466,350}, {698,350}, {622,350}, {466,350}, {587,525}, {587,175}, {622,350}, {698,350},
    {466,350}, {698,350}, {622,350}, {466,350}, {784,525}, {698,175}, {622,350}, {587,350},
    {392,175}, {440,175}, {466,350}, {523,350}, {587,350}, {622,350}, {587,350}, {523,350},
    {466,350}, {440,175}, {466,175}, {523,350}, {587,350}, {622,350}, {698,700}, {932,525},
    {880,175}, {784,350}, {698,350}, {622,350}, {587,350}, {523,350}, {587,350}, {622,525},
    {698,175}, {784,350}, {932,350}, {880,350}, {784,350}, {698,700}, {784,525}, {698,175},
    {622,350}, {587,350}, {523,350}, {466,350}, {523,350}, {587,350}, {622,350}, {587,350},
    {523,350}, {440,350}, {466,1050}
  };

  static const NotaUT mSaveWorld[73] PROGMEM = {
    {622,500}, {494,167}, {370,333}, {415,333}, {466,500}, {494,167}, {554,333}, {622,333},
    {659,500}, {622,167}, {554,333}, {494,333}, {466,500}, {494,167}, {370,667}, {622,500},
    {494,167}, {370,333}, {415,333}, {466,500}, {494,167}, {554,333}, {622,333}, {831,500},
    {740,167}, {659,333}, {622,333}, {554,500}, {622,167}, {494,667}, {415,167}, {466,167},
    {494,333}, {554,333}, {622,333}, {659,333}, {622,333}, {554,333}, {494,333}, {466,167},
    {494,167}, {554,333}, {622,333}, {659,333}, {740,667}, {988,500}, {932,167}, {831,333},
    {740,333}, {659,333}, {622,333}, {554,333}, {622,333}, {659,500}, {740,167}, {831,333},
    {988,333}, {932,333}, {831,333}, {740,667}, {831,500}, {740,167}, {659,333}, {622,333},
    {554,333}, {494,333}, {554,333}, {622,333}, {659,333}, {622,333}, {554,333}, {466,333},
    {494,1000}
  };

  static const NotaUT mHisTheme[43] PROGMEM = {
    {494,333}, {740,333}, {659,333}, {494,333}, {622,333}, {622,333}, {659,667}, {494,333},
    {740,333}, {659,333}, {494,333}, {622,333}, {494,1000}, {494,333}, {740,333}, {659,333},
    {494,333}, {622,333}, {622,333}, {659,667}, {494,333}, {831,333}, {740,333}, {659,333},
    {622,333}, {494,1000}, {659,667}, {622,333}, {659,333}, {740,667}, {494,667}, {831,1000},
    {740,333}, {659,667}, {622,667}, {659,667}, {622,333}, {659,333}, {740,667}, {831,667},
    {740,1333}, {622,667}, {494,2000}
  };

  static const NotaUT mOnceUpon[14] PROGMEM = {
    {349,458}, {698,458}, {523,458}, {349,458}, {466,687}, {466,229}, {523,458}, {349,458},
    {349,458}, {523,458}, {466,458}, {440,458}, {392,916}, {349,916}
  };

  static const NotaUT mSans[111] PROGMEM = {
    {294,125}, {294,125}, {587,250}, {440,375}, {415,250}, {392,250}, {349,250}, {294,125},
    {349,125}, {392,125}, {262,125}, {262,125}, {587,250}, {440,375}, {415,250}, {392,250},
    {349,250}, {294,125}, {349,125}, {392,125}, {247,125}, {247,125}, {587,250}, {440,375},
    {415,250}, {392,250}, {349,250}, {294,125}, {349,125}, {392,125}, {233,125}, {233,125},
    {587,250}, {440,375}, {415,250}, {392,250}, {349,250}, {294,125}, {349,125}, {392,125},
    {349,250}, {349,125}, {349,250}, {349,250}, {349,250}, {294,250}, {294,500}, {349,250},
    {349,125}, {349,250}, {392,250}, {415,250}, {392,125}, {349,125}, {294,125}, {349,125},
    {392,125}, {349,250}, {349,125}, {349,250}, {392,250}, {415,250}, {440,250}, {523,250},
    {440,500}, {587,250}, {587,125}, {587,250}, {440,125}, {587,125}, {523,750}, {440,250},
    {440,125}, {440,250}, {440,250}, {440,250}, {392,250}, {392,500}, {440,250}, {440,125},
    {440,250}, {440,250}, {392,250}, {440,250}, {523,250}, {440,250}, {392,250}, {587,250},
    {440,250}, {392,250}, {349,250}, {523,250}, {392,250}, {349,250}, {330,250}, {294,125},
    {294,125}, {294,125}, {294,125}, {349,250}, {262,250}, {349,250}, {294,125}, {349,125},
    {392,125}, {415,250}, {392,125}, {349,125}, {294,125}, {349,125}, {392,125}
  };

  const NotaUT* tab = mHeartache;
  int tam = 13;

  if (bossId == 7) { tab = mSans; tam = 111; }
  else if (bossId == 8) { tab = mOnceUpon; tam = 14; }
  else if (bossId == 0) {
    if (faseMus == 1) { tab = mFallenDown; tam = 14; }
    else { tab = mHeartache; tam = 13; }
  } else if (bossId == 1) {
    if (faseMus == 0) { tab = mNyeh; tam = 57; }
    else { tab = mBonetrousle; tam = 61; }
  } else if (bossId == 2) {
    if (faseMus == 1) { tab = mTrueHero; tam = 14; }
    else { tab = mSpear; tam = 14; }
  } else if (bossId == 3) {
    if (faseMus == 0) { tab = mMetalCrusher; tam = 55; }
    else if (faseMus == 1) { tab = mGlamour; tam = 59; }
    else { tab = mNeo; tam = 14; }
  } else if (bossId == 4) {
    if (faseMus == 0) { tab = mBergen; tam = 14; }
    else { tab = mAsgore; tam = 15; }
  } else if (bossId == 5) {
    if (faseMus == 1) { tab = mFinale; tam = 14; }
    else { tab = mNightmare; tam = 14; }
  } else if (bossId == 6) {
    if (faseMus == 0) { tab = mHopes; tam = 59; }
    else if (faseMus == 1) { tab = mSaveWorld; tam = 73; }
    else { tab = mHisTheme; tam = 43; }
  }

  int idx = passo % tam;
  uint16_t freq = pgm_read_word(&tab[idx].freq);
  uint16_t dur  = pgm_read_word(&tab[idx].durMs);
  passo = (idx + 1) % tam;

  if (freq > 0) tone(pinoBuzzer, freq, (dur > 25) ? (dur - 18) : dur);
  else noTone(pinoBuzzer);
  proxNota = agora + dur;
}

void utDesenharBoss(int bossId, int x, int y, bool brilho, int dx) {
  int cx = x + dx;
  if (bossId == 0) { // Toriel (orelhas caidas + chifrinhos)
    display.fillRoundRect(cx + 1, y + 1, 12, 10, 3, SSD1306_WHITE);
    display.fillRect(cx - 2, y + 3, 3, 7, SSD1306_WHITE);
    display.fillRect(cx + 13, y + 3, 3, 7, SSD1306_WHITE);
    display.drawPixel(cx + 3, y, SSD1306_WHITE); display.drawPixel(cx + 10, y, SSD1306_WHITE);
    display.fillRect(cx + 4, y + 4, 2, 2, SSD1306_BLACK);
    display.fillRect(cx + 8, y + 4, 2, 2, SSD1306_BLACK);
    display.drawFastHLine(cx + 5, y + 8, 4, SSD1306_BLACK);
  } else if (bossId == 1) { // Papyrus (cranio comprido + cachecol)
    display.fillRoundRect(cx + 2, y, 10, 9, 2, SSD1306_WHITE);
    display.fillRect(cx + 4, y + 7, 6, 4, SSD1306_WHITE);
    display.fillRect(cx + 3, y + 2, 3, 3, SSD1306_BLACK);
    display.fillRect(cx + 8, y + 2, 3, 3, SSD1306_BLACK);
    display.drawFastHLine(cx + 4, y + 8, 6, SSD1306_BLACK);
    display.drawFastHLine(cx + 1, y + 11, 12, SSD1306_WHITE);
  } else if (bossId == 2) { // Undyne (tapa-olho + barbatanas)
    display.fillRoundRect(cx + 1, y + 1, 12, 10, 3, SSD1306_WHITE);
    display.drawLine(cx - 2, y + 2, cx + 1, y + 5, SSD1306_WHITE);
    display.drawLine(cx + 15, y + 2, cx + 12, y + 5, SSD1306_WHITE);
    display.fillRect(cx + 3, y + 3, 3, 3, SSD1306_BLACK); // tapa-olho
    display.drawLine(cx + 2, y + 2, cx + 12, y + 6, SSD1306_BLACK);
    display.drawPixel(cx + 9, y + 4, SSD1306_BLACK);
    display.drawFastHLine(cx + 4, y + 8, 6, SSD1306_BLACK);
  } else if (bossId == 3) { // Mettaton (robo tela quadrada + antena)
    display.drawRect(cx, y + 1, 14, 10, SSD1306_WHITE);
    display.drawFastVLine(cx + 7, y - 1, 2, SSD1306_WHITE);
    for (int i = 0; i < 4; i++) display.drawPixel(cx + 3 + i * 2, y + 4 + ((i + (brilho ? 1 : 0)) % 2), SSD1306_WHITE);
    display.drawFastHLine(cx + 3, y + 8, 8, SSD1306_WHITE);
  } else if (bossId == 4) { // Asgore (coroa + chifres + barba)
    display.drawFastHLine(cx + 2, y, 10, SSD1306_WHITE);
    display.drawPixel(cx + 3, y - 1, SSD1306_WHITE); display.drawPixel(cx + 7, y - 1, SSD1306_WHITE); display.drawPixel(cx + 11, y - 1, SSD1306_WHITE);
    display.fillRect(cx + 1, y + 2, 12, 9, SSD1306_WHITE);
    display.drawLine(cx - 2, y + 1, cx + 1, y + 3, SSD1306_WHITE);
    display.drawLine(cx + 15, y + 1, cx + 12, y + 3, SSD1306_WHITE);
    display.fillRect(cx + 3, y + 4, 2, 2, SSD1306_BLACK);
    display.fillRect(cx + 9, y + 4, 2, 2, SSD1306_BLACK);
    display.drawFastHLine(cx + 4, y + 8, 6, SSD1306_BLACK);
  } else if (bossId == 5) { // Omega Flowey (TV gigante + tubos)
    display.drawRect(cx - 3, y, 20, 11, SSD1306_WHITE);
    display.fillRect(cx - 1, y + 2, 16, 7, SSD1306_WHITE);
    display.fillRect(cx + 2, y + 3, 3, 3, SSD1306_BLACK);
    display.fillRect(cx + 9, y + 3, 3, 3, SSD1306_BLACK);
    display.drawFastHLine(cx + 1, y + 7, 12, SSD1306_BLACK);
    if (brilho) { display.drawPixel(cx + 3, y + 4, SSD1306_WHITE); display.drawPixel(cx + 10, y + 4, SSD1306_WHITE); }
  } else if (bossId == 6) { // Asriel Dreemurr (chifres + listras pretas nos olhos)
    display.fillRoundRect(cx + 1, y + 1, 12, 10, 3, SSD1306_WHITE);
    display.drawLine(cx - 1, y, cx + 2, y + 2, SSD1306_WHITE);
    display.drawLine(cx + 14, y, cx + 11, y + 2, SSD1306_WHITE);
    display.fillRect(cx + 3, y + 3, 2, 5, SSD1306_BLACK);
    display.fillRect(cx + 9, y + 3, 2, 5, SSD1306_BLACK);
    display.drawFastHLine(cx + 5, y + 9, 4, SSD1306_BLACK);
  } else { // Sans (esqueleto + olho piscando)
    display.fillRoundRect(cx, y, 14, 10, 3, SSD1306_WHITE);
    display.fillRect(cx + 2, y + 8, 10, 4, SSD1306_WHITE);
    display.fillRect(cx + 2, y + 3, 3, 3, SSD1306_BLACK);
    display.fillRect(cx + 9, y + 3, 3, 3, SSD1306_BLACK);
    if (brilho && ((millis() / 120) & 1)) display.drawPixel(cx + 10, y + 4, SSD1306_WHITE);
    display.drawPixel(cx + 6, y + 6, SSD1306_BLACK); display.drawPixel(cx + 7, y + 6, SSD1306_BLACK);
    display.drawFastHLine(cx + 3, y + 9, 8, SSD1306_BLACK);
    display.drawPixel(cx + 5, y + 10, SSD1306_BLACK); display.drawPixel(cx + 8, y + 10, SSD1306_BLACK);
  }
}

void jogarSansBoss() {
  pararMusicaFundo();

  const char* nomesBoss[8] = {
    "1. Toriel",
    "2. Papyrus",
    "3. Undyne",
    "4. Mettaton",
    "5. Asgore",
    "6. Omega Flowey",
    "7. Asriel",
    "8. Sans"
  };
  const char* frasesAct[8] = {
    "Conversou c/ Toriel!",
    "Elogiou o espaguete!",
    "Desafiou a Undyne!",
    "Fez pose dramatica!",
    "Falou com Asgore...",
    "Pediu ajuda as Almas!",
    "Chamou seu amigo...",
    "Sans: heh. boa sorte."
  };
  const int bossMaxHpTab[8] = {60, 75, 95, 100, 130, 160, 150, 6}; // Sans = 6 ataques para cansar
  const int actNecesTab[8]  = {3,  3,  4,   4,   5,   6,   5,  99}; // Sans nao pode ser poupado facil!

  // 1. Menu de selecao de Boss (com scroll + Once Upon a Time de fundo!)
  int bossSel = 7; // Comeca no Sans, mas pode subir pra todos os outros!
  int topScroll = 3;
  int menuMusPasso = 0;
  unsigned long menuMusProx = millis();
  while (true) {
    processarControleP2();
    utAtualizarMusica(8, 0, menuMusPasso, menuMusProx);
    if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }
    int d = lerDirecaoJoystick();
    if (d == 0 || p2Cima) {
      bossSel = (bossSel + 7) % 8;
      tocarSom(pinoBuzzer, 620, 20);
      esperarVoltarAoCentro(); delay(140);
    }
    if (d == 2 || p2Baixo) {
      bossSel = (bossSel + 1) % 8;
      tocarSom(pinoBuzzer, 560, 20);
      esperarVoltarAoCentro(); delay(140);
    }
    if (bossSel < topScroll) topScroll = bossSel;
    if (bossSel >= topScroll + 5) topScroll = bossSel - 4;

    if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
      while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) { processarControleP2(); delay(10); }
      tocarSom(pinoBuzzer, 920, 50);
      break;
    }

    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(8, 0); display.print(F("UNDERTALE - BOSSES"));
    display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    for (int i = 0; i < 5; i++) {
      int idx = topScroll + i;
      if (idx >= 8) break;
      display.setCursor(2, 12 + i * 9);
      display.print(bossSel == idx ? F(">") : F(" "));
      display.print(nomesBoss[idx]);
    }
    display.setCursor(0, 56); display.print(F("[A] Lutar  [B] Voltar"));
    display.display();
    delay(25);
  }

  int musPasso = 0;
  unsigned long musProx = millis();
  int hp = 92, maxHp = 92;
  int comidas = 3 + upgUndertale;
  int bossHp = bossMaxHpTab[bossSel];
  int bossMaxHp = bossMaxHpTab[bossSel];
  int actFeitos = 0;
  int actNeces = actNecesTab[bossSel];
  int turno = 0;
  int faseMus = 0;
  bool podePoupar = false;
  const char* msgCaixa = nomesBoss[bossSel];

  // Caixa de batalha: x=24..104 (w=80), y=20..51 (h=31)
  const int BX = 24, BY = 20, BW = 80, BH = 31;

  while (true) {
    // Define a fase musical correta de cada boss (intro, fase 2, genocida, pacifista)
    if (bossSel == 0) faseMus = podePoupar ? 1 : 0;                          // Toriel: Heartache -> Fallen Down
    else if (bossSel == 1) faseMus = (turno >= 1) ? 1 : 0;                   // Papyrus: Nyeh Heh Heh! -> Bonetrousle
    else if (bossSel == 2) faseMus = (bossHp <= bossMaxHp / 2) ? 1 : 0;      // Undyne: Spear of Justice -> True Hero
    else if (bossSel == 3) {                                                  // Mettaton: Metal Crusher -> Glamour -> NEO
      if (bossHp <= bossMaxHp / 2 && actFeitos == 0) faseMus = 2;
      else if (turno >= 1) faseMus = 1;
      else faseMus = 0;
    } else if (bossSel == 4) faseMus = (turno >= 1) ? 1 : 0;                 // Asgore: Bergentruckung -> ASGORE
    else if (bossSel == 5) faseMus = (actFeitos >= 3 || bossHp <= bossMaxHp / 2) ? 1 : 0; // Flowey: Nightmare -> Finale
    else if (bossSel == 6) {                                                  // Asriel: Hopes & Dreams -> SAVE -> His Theme
      if (podePoupar) faseMus = 2;
      else if (turno >= 2 || actFeitos >= 2) faseMus = 1;
      else faseMus = 0;
    } else faseMus = 0;                                                       // Sans: Megalovania

    // =====================================================
    // TURNO 1: MENU DO JOGADOR (FIGHT / ACT / ITEM / MERCY)
    // =====================================================
    int opMenu = 0; // 0=FIGHT, 1=ACT, 2=ITEM, 3=MERCY
    while (true) {
      processarControleP2();
      utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
      if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      if (d == 1 || p2Dir) { opMenu = (opMenu + 1) % 4; esperarVoltarAoCentro(); delay(130); }
      if (d == 3 || p2Esq) { opMenu = (opMenu + 3) % 4; esperarVoltarAoCentro(); delay(130); }
      if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
        while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
          processarControleP2(); utAtualizarMusica(bossSel, faseMus, musPasso, musProx); delay(10);
        }
        break;
      }

      display.clearDisplay();
      utDesenharBoss(bossSel, 57, 2, podePoupar || turno >= 3, 0);

      // Barra de HP do Boss no canto direito superior (exceto Sans)
      if (bossSel != 7) {
        int bBar = map(bossHp, 0, bossMaxHp, 0, 32);
        display.drawRect(92, 4, 34, 5, SSD1306_WHITE);
        if (bBar > 0) display.fillRect(93, 5, bBar, 3, SSD1306_WHITE);
      }

      display.drawRect(BX, BY, BW, BH, SSD1306_WHITE);
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(BX + 3, BY + 4);
      display.print(msgCaixa);
      display.setCursor(BX + 3, BY + 15);
      if (podePoupar) {
        display.print(F("* PODE POUPAR!"));
      } else {
        display.print(F("HP:")); display.print(hp);
        display.print(F(" IT:")); display.print(comidas);
      }

      // 4 Botoes classicos na linha inferior: FIGHT | ACT | ITEM | MERCY
      const char* btns[4] = {"FGT", "ACT", "ITM", "MRC"};
      for (int i = 0; i < 4; i++) {
        int bx = 2 + i * 32;
        if (opMenu == i) {
          display.fillRect(bx, 54, 29, 10, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.drawRect(bx, 54, 29, 10, SSD1306_WHITE);
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(bx + 5, 55);
        display.print(btns[i]);
      }
      display.setTextColor(SSD1306_WHITE);
      display.display();
      delay(20);
    }

    // Executa a acao escolhida
    if (opMenu == 0) {
      // FIGHT: barra de timing
      int barX = BX + 4, dirB = 3;
      while (true) {
        processarControleP2();
        utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
        if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }
        barX += dirB;
        if (barX >= BX + BW - 5 || barX <= BX + 3) dirB = -dirB;
        if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
          while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
            processarControleP2(); utAtualizarMusica(bossSel, faseMus, musPasso, musProx); delay(10);
          }
          break;
        }
        display.clearDisplay();
        utDesenharBoss(bossSel, 57, 2, false, 0);
        display.drawRect(BX, BY, BW, BH, SSD1306_WHITE);
        display.drawFastVLine(BX + BW / 2, BY + 4, BH - 8, SSD1306_WHITE);
        display.drawRect(BX + BW / 2 - 6, BY + 6, 12, BH - 12, SSD1306_WHITE);
        display.fillRect(barX, BY + 3, 3, BH - 6, SSD1306_WHITE);
        display.setCursor(18, 56); display.print(F("[A] ACERTE O CENTRO!"));
        display.display();
        delay(18);
      }

      int distCentro = abs(barX - (BX + BW / 2));
      int dano = (distCentro <= 6) ? 28 : (distCentro <= 16 ? 18 : 10);

      if (bossSel == 7) { // Sans desvia ate o golpe 6
        bossHp--;
        if (bossHp <= 0) {
          noTone(pinoBuzzer);
          tocarSom(pinoBuzzer, 1200, 80); tocarSom(pinoBuzzer, 220, 220);
          display.clearDisplay();
          utDesenharBoss(7, 57, 4, false, 0);
          display.drawLine(50, 2, 76, 16, SSD1306_WHITE);
          display.setCursor(30, 24); display.print(F("9999999!!"));
          display.setCursor(16, 38); display.print(F("SANS DERROTADO!"));
          display.display(); delay(2000);
          darCoins(70, "VENCEU O SANS!");
          return;
        } else {
          for (int f = 0; f < 12; f++) {
            utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
            display.clearDisplay();
            utDesenharBoss(7, 57, 2, true, (f < 6) ? (f * 2) : ((12 - f) * 2));
            display.setCursor(52, 28); display.print(F("MISS"));
            display.display(); delay(35);
          }
          msgCaixa = "Sans desviou!";
        }
      } else {
        bossHp -= dano;
        tocarSom(pinoBuzzer, 980, 50);
        if (bossHp <= 0) {
          noTone(pinoBuzzer);
          display.clearDisplay();
          display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
          display.setCursor(22, 20); display.print(F("VITORIA! (GENO)"));
          display.setCursor(14, 36); display.print(nomesBoss[bossSel]); display.print(F(" caiu!"));
          display.display(); delay(1800);
          darCoins(30 + bossSel * 6, "BOSS DERROTADO!");
          return;
        }
        msgCaixa = (distCentro <= 6) ? "CRITICO! -28" : "ACERTOU!";
      }
    } else if (opMenu == 1) {
      // ACT: aproxima da rota Pacifista (MERCY)
      actFeitos++;
      tocarSom(pinoBuzzer, 740, 45);
      msgCaixa = frasesAct[bossSel];
      if (actFeitos >= actNeces) podePoupar = true;
      // Omega Flowey: pedir ajuda as almas tambem cura +15 HP!
      if (bossSel == 5) hp = min(maxHp, hp + 15);
    } else if (opMenu == 2) {
      // ITEM: curar
      if (comidas > 0) {
        comidas--;
        hp = min(maxHp, hp + 35);
        tocarSom(pinoBuzzer, 880, 60);
        msgCaixa = "Curou +35 HP!";
      } else {
        tocarSom(pinoBuzzer, 180, 60);
        msgCaixa = "Sem itens!";
      }
    } else {
      // MERCY: poupar o boss!
      if (podePoupar) {
        noTone(pinoBuzzer);
        tocarSom(pinoBuzzer, 784, 80); tocarSom(pinoBuzzer, 1046, 120);
        display.clearDisplay();
        utDesenharBoss(bossSel, 57, 4, false, 0);
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(16, 24); display.print(F("VOCE VENCEU!"));
        display.setCursor(10, 38); display.print(F("ROTA PACIFISTA (MERCY)"));
        display.display(); delay(2000);
        darCoins(35 + bossSel * 6, "POUPOU O BOSS!");
        return;
      } else if (bossSel == 7) {
        // Easter egg do Sans: poupar o Sans!
        noTone(pinoBuzzer);
        tocarSom(pinoBuzzer, 140, 200);
        display.clearDisplay();
        utDesenharBoss(7, 57, 4, true, 0);
        display.setCursor(14, 26); display.print(F("GET DUNKED ON!!"));
        display.setCursor(10, 40); display.print(F("Sans nao aceita..."));
        display.display(); delay(1800);
        hp -= 35;
        if (hp <= 0) { darCoins(10, "DUNKED ON!"); return; }
        msgCaixa = "Use FIGHT no Sans!";
      } else {
        tocarSom(pinoBuzzer, 260, 50);
        msgCaixa = "Use ACT primeiro!";
      }
    }

    // =====================================================
    // TURNO 2: ATAQUE DO BOSS (BULLET HELL TEMATICO)
    // =====================================================
    turno++;
    float sx = BX + BW / 2.0f, sy = BY + BH / 2.0f, vy = 0.0f;
    // Papyrus e Sans usam Alma Azul (gravidade)
    bool almaAzul = (bossSel == 1) || (bossSel == 7 && (turno % 2 == 1));

    struct Proj { float x, y, vx, vy, w, h; bool ativo; };
    Proj projs[7];
    for (int i = 0; i < 7; i++) projs[i].ativo = false;

    bool blasterAtivo = false, blasterHoriz = true;
    int blasterPos = 0;
    unsigned long blasterInicio = 0;

    unsigned long turnoInicio = millis();
    unsigned long ultimoSpawn = 0;
    unsigned long ultimoBlaster = millis() + 800;
    unsigned long ultimoDano = 0;
    unsigned long duracaoTurno = 5200 + min(turno, 5) * 400;

    while (millis() - turnoInicio < duracaoTurno) {
      processarControleP2();
      utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
      unsigned long agora = millis();
      if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

      int dir = lerDirecaoJoystick();
      bool esq = (dir == 3 || p2Esq), direita = (dir == 1 || p2Dir);
      bool cima = (dir == 0 || p2Cima), baixo = (dir == 2 || p2Baixo);

      if (esq) sx -= 2.1f;
      if (direita) sx += 2.1f;

      if (almaAzul) {
        if ((cima || botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) && sy >= BY + BH - 6) vy = -3.8f;
        vy += 0.34f; sy += vy;
        if (sy > BY + BH - 5) { sy = BY + BH - 5; vy = 0; }
      } else {
        if (cima) sy -= 2.0f;
        if (baixo) sy += 2.0f;
      }

      if (sx < BX + 2) sx = BX + 2;
      if (sx > BX + BW - 6) sx = BX + BW - 6;
      if (sy < BY + 2) sy = BY + 2;
      if (sy > BY + BH - 6) sy = BY + BH - 6;

      // Spawn de projeteis tematicos de cada boss
      unsigned long intSpawn = (bossSel == 5 || bossSel == 7) ? 420UL : 580UL;
      if (agora - ultimoSpawn > intSpawn) {
        ultimoSpawn = agora;
        for (int i = 0; i < 7; i++) {
          if (projs[i].ativo) continue;
          projs[i].ativo = true;
          if (bossSel == 0 || bossSel == 4) {
            // Toriel / Asgore: bolas de fogo caindo de cima em diagonal
            projs[i].x = BX + random(4, BW - 6); projs[i].y = BY + 1;
            projs[i].vx = (random(-10, 11)) * 0.08f; projs[i].vy = 1.3f + (bossSel == 4 ? 0.5f : 0.0f);
            projs[i].w = 3; projs[i].h = 3;
          } else if (bossSel == 1 || bossSel == 7) {
            // Papyrus / Sans: ossos horizontais
            bool daDir = (random(0, 2) == 0);
            projs[i].x = daDir ? (BX + BW - 2) : (BX + 1);
            projs[i].vx = daDir ? -1.9f : 1.9f; projs[i].vy = 0;
            projs[i].w = 3;
            projs[i].h = almaAzul ? random(7, 13) : random(8, 15);
            projs[i].y = almaAzul ? (BY + BH - projs[i].h - 1) : ((random(0, 2) == 0) ? (BY + 1) : (BY + BH - projs[i].h - 1));
          } else if (bossSel == 2) {
            // Undyne: lancas rapidas mirando na alma
            bool horiz = (random(0, 2) == 0);
            if (horiz) {
              bool daDir = (random(0, 2) == 0);
              projs[i].x = daDir ? (BX + BW - 3) : (BX + 1); projs[i].y = sy;
              projs[i].vx = daDir ? -2.4f : 2.4f; projs[i].vy = 0;
              projs[i].w = 6; projs[i].h = 2;
            } else {
              projs[i].x = sx; projs[i].y = BY + 1;
              projs[i].vx = 0; projs[i].vy = 2.2f;
              projs[i].w = 2; projs[i].h = 6;
            }
          } else if (bossSel == 3 || bossSel == 6) {
            // Mettaton / Asriel: estrelas e bombas diagonais
            projs[i].x = BX + random(4, BW - 6); projs[i].y = BY + 1;
            projs[i].vx = (random(0, 2) == 0 ? -1.1f : 1.1f); projs[i].vy = 1.5f;
            projs[i].w = 4; projs[i].h = 4;
          } else {
            // Omega Flowey: caos de todos os lados!
            int lado = random(0, 3);
            if (lado == 0) { projs[i].x = BX + random(2, BW - 4); projs[i].y = BY + 1; projs[i].vx = 0; projs[i].vy = 2.1f; }
            else if (lado == 1) { projs[i].x = BX + 1; projs[i].y = BY + random(2, BH - 4); projs[i].vx = 2.2f; projs[i].vy = 0; }
            else { projs[i].x = BX + BW - 3; projs[i].y = BY + random(2, BH - 4); projs[i].vx = -2.2f; projs[i].vy = 0; }
            projs[i].w = 3; projs[i].h = 3;
          }
          break;
        }
      }

      // Raios / Blasters para Mettaton, Omega Flowey, Asriel e Sans
      bool usaBlaster = (bossSel == 3 || bossSel == 5 || bossSel == 6 || bossSel == 7);
      if (usaBlaster && !blasterAtivo && agora - ultimoBlaster > 1800) {
        blasterAtivo = true;
        blasterInicio = agora;
        blasterHoriz = (random(0, 2) == 0);
        blasterPos = blasterHoriz ? (int)sy : (int)sx;
      }

      // Atualiza projeteis e colisao
      bool tomouDano = false;
      for (int i = 0; i < 7; i++) {
        if (!projs[i].ativo) continue;
        projs[i].x += projs[i].vx; projs[i].y += projs[i].vy;
        if (projs[i].x < BX - 6 || projs[i].x > BX + BW + 6 || projs[i].y < BY - 6 || projs[i].y > BY + BH + 6) {
          projs[i].ativo = false; continue;
        }
        if (sx + 3 > projs[i].x && sx < projs[i].x + projs[i].w &&
            sy + 3 > projs[i].y && sy < projs[i].y + projs[i].h) {
          tomouDano = true;
        }
      }

      bool raioAtivo = false;
      if (blasterAtivo) {
        unsigned long dtB = agora - blasterInicio;
        if (dtB >= 650 && dtB < 1050) {
          raioAtivo = true;
          if (blasterHoriz && fabs(sy - blasterPos) < 5) tomouDano = true;
          if (!blasterHoriz && fabs(sx - blasterPos) < 5) tomouDano = true;
        } else if (dtB >= 1050) {
          blasterAtivo = false; ultimoBlaster = agora;
        }
      }

      if (tomouDano && agora - ultimoDano > 280) {
        ultimoDano = agora;
        hp -= (bossSel >= 5 ? 8 : 6);
        tocarSom(pinoBuzzer, 140, 35);
        if (hp <= 0) {
          noTone(pinoBuzzer);
          display.clearDisplay();
          utDesenharBoss(bossSel, 57, 6, true, 0);
          display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
          display.setCursor(18, 28); display.print(F("VOCE FOI DERROTADO"));
          display.setCursor(22, 42); display.print(F("Fique determinado!"));
          display.display(); delay(1800);
          darCoins(turno * 3, "FIM DE LUTA!");
          return;
        }
      }

      // Renderiza frame de ataque
      display.clearDisplay();
      utDesenharBoss(bossSel, 57, 2, true, 0);
      display.drawRect(BX, BY, BW, BH, SSD1306_WHITE);

      for (int i = 0; i < 7; i++) {
        if (!projs[i].ativo) continue;
        display.fillRect((int)projs[i].x, (int)projs[i].y, (int)projs[i].w, (int)projs[i].h, SSD1306_WHITE);
      }

      if (blasterAtivo) {
        if (raioAtivo) {
          if (blasterHoriz) display.fillRect(BX + 1, blasterPos - 2, BW - 2, 6, SSD1306_WHITE);
          else display.fillRect(blasterPos - 2, BY + 1, 6, BH - 2, SSD1306_WHITE);
        } else if ((agora / 90) & 1) {
          if (blasterHoriz) display.drawFastHLine(BX + 1, blasterPos + 1, BW - 2, SSD1306_WHITE);
          else display.drawFastVLine(blasterPos + 1, BY + 1, BH - 2, SSD1306_WHITE);
        }
      }

      // Alma (coracao 4x4)
      int ix = (int)sx, iy = (int)sy;
      display.drawPixel(ix, iy, SSD1306_WHITE);
      display.drawPixel(ix + 2, iy, SSD1306_WHITE);
      display.fillRect(ix, iy + 1, 3, 2, SSD1306_WHITE);
      display.drawPixel(ix + 1, iy + 3, SSD1306_WHITE);

      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 56);
      display.print(F("HP ")); display.print(hp);
      display.setCursor(52, 56);
      display.print(almaAzul ? F("ALMA:AZUL") : F("ALMA:LIVRE"));
      display.display();
      delay(24);
    }
  }
}

void setup() {
  setCpuFrequencyMhz(80);
  WiFi.mode(WIFI_OFF);
  Serial.begin(9600);
  pinMode(pinoBotaoStart, INPUT_PULLUP);
  pinMode(PINO_BOTAO_SAIR, INPUT_PULLUP);
  IrReceiver.begin(pinoIR, DISABLE_LED_FEEDBACK);
  pinMode(pinoBotaoJoystick, INPUT_PULLUP);
  pinMode(pinoBuzzer, OUTPUT);

  EEPROM.begin(EEPROM_SIZE);
  carregarDadosSistemaEEPROM();

  Wire.begin();
  Wire.setClock(400000);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 15); display.print(F("BOLT"));
  display.setCursor(10, 35); display.print(F("CONSOLE"));
  display.display();
  delay(1000);
  ultimaAtividade = millis();
  tempoBoot = millis();
}

void loop() {
  rodarMenuNaTela();

  do {
    sairParaMenu = true;
    escolherNovaMusicaFundo(categoriaSelecionada == 1);

    if (categoriaSelecionada == 0) {
      switch (submenuSelecionado) {
        case 0: jogarSnake(); break;
        case 1: jogarPong(); break;
        case 2: jogarFlappyBird(); break;
        case 3: jogarBreakout(); break;
        case 4: jogarInvasaoEspacial(); break;
        case 5: jogarSemaforo(); break;
        case 6: jogarDinoRun(); break;
        case 7: jogarTetris(); break;
        case 8: jogarGeometryDash(); break;
        case 9: jogarPacMan(); break;
        case 10: jogarSpaceDodge(); break;
        case 11: jogarCoinRush(); break;
        case 12: jogarCorridaTurbo(); break;
        case 13: jogarBossFight(); break;
        case 14: jogarStreetFighter(); break;
        case 15: jogarPescaria(); break;
        case 16: jogarShooter(); break;
        case 17: jogarBedWars3D(); break;
        case 18: jogarAsteroides(); break;
        case 19: jogarFrogger(); break;
        case 20: jogarBattleRoyale(); break;
        case 21: jogarSubmarino(); break;
        case 22: jogarMinicraft3D(); break;
        case 23: jogarDoom3D(); break;
        case 24: jogarHelicoptero(); break;
        case 25: jogarDefesaTorre(); break;
        case 26: jogarEsquivaLaser(); break;
        case 27: jogarNinjaJump(); break;
        case 28: jogarTankArena(); break;
        case 29: jogarSansBoss(); break;
        case 30: jogarFruitNinja(); break;
        case 31: jogarSubwayBolt(); break;
        default: jogarJetpackBolt(); break;
      }
    } else if (categoriaSelecionada == 1) {
      switch (submenuSelecionado) {
        case 0: jogarJogoDaSenha(); break;
        case 1: jogarCortaFios(); break;
        case 2: jogarCampoMinado(); break;
        case 3: jogarJogoDaVelha(); break;
        case 4: jogarMatematica(); break;
        case 5: jogarDesenhar(); break;
        case 6: jogar2048(); break;
        case 7: jogarMemoria(); break;
        case 8: jogarReflexoDuplo(); break;
        case 9: jogarBlackjack(); break;
        case 10: jogarXadrez(); break;
        case 11: jogarFugaPrisao(); break;
        case 12: jogarLabirinto(); break;
        case 13: jogarBatalhaNaval(); break;
        case 14: jogarTorreHanoi(); break;
        case 15: jogarLightsOut(); break;
        case 16: jogarSudokuMini(); break;
        case 17: jogarForca(); break;
        case 18: jogarAdivinhaNum(); break;
        default: if (jukeboxDesbloqueada) menuJukebox(); break;
      }
    } else if (categoriaSelecionada == 2) {
      rodarEditorOuJogarMapa(submenuSelecionado);
    } else if (categoriaSelecionada == 3) {
      gerenciarArmazenamento(submenuSelecionado);
    }

    pararMusicaFundo();
    display.ssd1306_command(SSD1306_NORMALDISPLAY);
  } while (!sairParaMenu);

  acordarTelaSeDormindo();
}
