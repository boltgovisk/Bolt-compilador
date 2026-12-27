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

#define BOLT_VERSAO "v45"
const char* GITHUB_VER_URL = "https://raw.githubusercontent.com/Ivanildematiasdesousa-max/Bolt-compilador/main/builds/version.txt";
const char* GITHUB_BIN_URL = "https://raw.githubusercontent.com/Ivanildematiasdesousa-max/Bolt-compilador/main/builds/latest.bin";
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
void utDesenharBoss(int bossId, int x, int y, int expr, int dx);
void jogarOmegaFlowey(int &musPasso, unsigned long &musProx);
void jogarSansOriginal(int &musPasso, unsigned long &musProx);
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
      utDesenharBoss(7, 57, 13, 1, (f % 20 < 10) ? -2 : 2);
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
// TABELAS DE MUSICAS UNDERTALE - 18 FAIXAS 100% COMPLETAS (PROGMEM)
// Cole este bloco no lugar das tabelas antigas e de utAtualizarMusica()
// Cada nota = {frequencia_Hz, duracao_ms} | {0, ms} = pausa/silencio
// =========================================================================

struct NotaUT {
  uint16_t freq;
  uint16_t dur;
};

// utOnceUponATime: 160 notas (1:14 completos)
const NotaUT utOnceUponATime[] PROGMEM = {
  {262,462}, {523,462}, {392,462}, {349,462}, {523,462}, {262,462}, {0,231}, {262,231},
  {349,462}, {523,462}, {494,462}, {392,462}, {330,462}, {392,462}, {0,462}, {262,462},
  {523,462}, {392,462}, {349,462}, {523,462}, {587,462}, {659,462}, {523,462}, {392,692},
  {349,231}, {330,462}, {294,462}, {262,923}, {0,462}, {262,462}, {523,462}, {392,462},
  {349,462}, {523,462}, {262,462}, {0,231}, {262,231}, {349,462}, {523,462}, {494,462},
  {392,462}, {330,462}, {392,462}, {0,462}, {262,462}, {523,462}, {392,462}, {349,462},
  {523,462}, {587,462}, {659,462}, {523,462}, {392,692}, {349,231}, {330,462}, {294,462},
  {262,923}, {0,462}, {330,231}, {349,231}, {392,462}, {523,462}, {494,462}, {440,462},
  {392,462}, {330,462}, {349,462}, {392,462}, {440,462}, {392,462}, {349,462}, {330,462},
  {294,692}, {0,231}, {330,231}, {349,231}, {392,462}, {523,462}, {587,462}, {659,462},
  {587,462}, {523,462}, {392,462}, {440,462}, {494,462}, {523,923}, {0,462}, {523,462},
  {1047,462}, {784,462}, {698,462}, {1047,462}, {523,462}, {0,231}, {523,231}, {698,462},
  {1047,462}, {988,462}, {784,462}, {659,462}, {784,462}, {0,462}, {523,462}, {1047,462},
  {784,462}, {698,462}, {1047,462}, {1175,462}, {1319,462}, {1047,462}, {784,692}, {698,231},
  {659,462}, {587,462}, {523,923}, {0,462}, {659,231}, {698,231}, {784,462}, {1047,462},
  {988,462}, {880,462}, {784,462}, {659,462}, {698,462}, {784,462}, {880,462}, {784,462},
  {698,462}, {659,462}, {587,692}, {0,231}, {523,231}, {587,231}, {659,462}, {784,462},
  {880,462}, {988,462}, {1047,923}, {784,462}, {659,462}, {587,462}, {523,1385}, {0,462},
  {262,462}, {523,462}, {392,462}, {349,462}, {523,462}, {262,462}, {0,231}, {262,231},
  {349,462}, {523,462}, {494,462}, {392,462}, {330,692}, {294,231}, {262,1385}, {0,462}
};
const uint16_t utOnceUponATimeLen = sizeof(utOnceUponATime) / sizeof(NotaUT);

// utMegalovania: 457 notas (1:22 completos)
const NotaUT utMegalovania[] PROGMEM = {
  {294,125}, {294,125}, {587,250}, {440,250}, {0,125}, {415,125}, {0,125}, {392,125},
  {0,125}, {349,250}, {294,125}, {349,125}, {392,125}, {262,125}, {262,125}, {587,250},
  {440,250}, {0,125}, {415,125}, {0,125}, {392,125}, {0,125}, {349,250}, {294,125},
  {349,125}, {392,125}, {247,125}, {247,125}, {587,250}, {440,250}, {0,125}, {415,125},
  {0,125}, {392,125}, {0,125}, {349,250}, {294,125}, {349,125}, {392,125}, {233,125},
  {233,125}, {587,250}, {440,250}, {0,125}, {415,125}, {0,125}, {392,125}, {0,125},
  {349,250}, {294,125}, {349,125}, {392,125}, {294,125}, {294,125}, {587,250}, {440,250},
  {0,125}, {415,125}, {0,125}, {392,125}, {0,125}, {349,250}, {294,125}, {349,125},
  {392,125}, {262,125}, {262,125}, {587,250}, {440,250}, {0,125}, {415,125}, {0,125},
  {392,125}, {0,125}, {349,250}, {294,125}, {349,125}, {392,125}, {247,125}, {247,125},
  {587,250}, {440,250}, {0,125}, {415,125}, {0,125}, {392,125}, {0,125}, {349,250},
  {294,125}, {349,125}, {392,125}, {233,125}, {233,125}, {587,250}, {440,250}, {0,125},
  {415,125}, {0,125}, {392,125}, {0,125}, {349,250}, {294,125}, {349,125}, {392,125},
  {349,125}, {349,125}, {349,125}, {0,125}, {349,250}, {349,250}, {294,250}, {294,500},
  {0,250}, {349,125}, {349,125}, {349,125}, {0,125}, {392,250}, {415,250}, {392,125},
  {349,125}, {294,125}, {349,125}, {392,250}, {0,250}, {349,125}, {349,125}, {349,125},
  {0,125}, {392,250}, {415,250}, {440,250}, {523,250}, {440,250}, {0,250}, {587,125},
  {587,125}, {587,125}, {440,125}, {587,250}, {523,500}, {0,250}, {440,125}, {440,125},
  {440,125}, {0,125}, {440,250}, {440,250}, {392,250}, {392,500}, {0,250}, {440,125},
  {440,125}, {440,125}, {0,125}, {440,250}, {392,250}, {440,250}, {587,250}, {440,125},
  {392,375}, {0,125}, {587,125}, {440,125}, {392,125}, {349,125}, {523,250}, {392,250},
  {349,250}, {330,250}, {349,125}, {392,125}, {440,125}, {523,125}, {466,250}, {440,250},
  {392,250}, {349,250}, {330,250}, {0,250}, {587,125}, {0,125}, {698,125}, {0,125},
  {784,250}, {880,250}, {784,125}, {698,125}, {587,250}, {698,250}, {0,250}, {523,125},
  {0,125}, {659,125}, {0,125}, {784,250}, {880,250}, {784,125}, {659,125}, {523,250},
  {659,250}, {0,250}, {466,125}, {0,125}, {587,125}, {0,125}, {698,250}, {784,250},
  {698,125}, {587,125}, {466,250}, {587,250}, {0,250}, {440,125}, {554,125}, {659,125},
  {880,125}, {784,250}, {698,250}, {659,250}, {554,250}, {440,250}, {0,250}, {587,125},
  {698,125}, {587,125}, {523,125}, {587,250}, {440,250}, {415,125}, {392,125}, {349,250},
  {294,125}, {349,125}, {392,125}, {523,125}, {659,125}, {523,125}, {440,125}, {523,250},
  {392,250}, {349,125}, {330,125}, {349,250}, {392,250}, {466,125}, {587,125}, {698,125},
  {880,125}, {784,250}, {698,250}, {659,250}, {587,250}, {523,250}, {440,250}, {587,125},
  {659,125}, {698,125}, {784,125}, {880,250}, {831,125}, {784,125}, {698,250}, {587,250},
  {0,250}, {698,125}, {784,125}, {880,125}, {1047,125}, {932,250}, {880,250}, {784,250},
  {698,250}, {659,250}, {587,250}, {523,125}, {587,125}, {659,125}, {784,125}, {698,250},
  {659,250}, {587,500}, {440,250}, {0,250}, {587,125}, {587,125}, {1175,250}, {880,250},
  {0,125}, {831,125}, {0,125}, {784,125}, {0,125}, {698,250}, {587,125}, {698,125},
  {784,125}, {523,125}, {523,125}, {1175,250}, {880,250}, {0,125}, {831,125}, {0,125},
  {784,125}, {0,125}, {698,250}, {587,125}, {698,125}, {784,125}, {494,125}, {494,125},
  {1175,250}, {880,250}, {0,125}, {831,125}, {0,125}, {784,125}, {0,125}, {698,250},
  {587,125}, {698,125}, {784,125}, {466,125}, {466,125}, {1175,250}, {880,250}, {0,125},
  {831,125}, {0,125}, {784,125}, {0,125}, {698,250}, {587,125}, {698,125}, {784,125},
  {698,125}, {698,125}, {698,125}, {0,125}, {698,250}, {698,250}, {587,250}, {587,500},
  {0,250}, {698,125}, {698,125}, {698,125}, {0,125}, {784,250}, {831,250}, {784,125},
  {698,125}, {587,125}, {698,125}, {784,250}, {0,250}, {698,125}, {698,125}, {698,125},
  {0,125}, {784,250}, {831,250}, {880,250}, {1047,250}, {880,250}, {0,250}, {1175,125},
  {1175,125}, {1175,125}, {880,125}, {1175,250}, {1047,500}, {0,250}, {587,250}, {698,250},
  {880,250}, {784,250}, {698,250}, {659,250}, {587,250}, {523,250}, {466,250}, {587,250},
  {698,250}, {659,250}, {587,250}, {523,250}, {440,500}, {587,125}, {659,125}, {698,125},
  {784,125}, {880,250}, {1047,250}, {932,250}, {880,250}, {784,250}, {698,250}, {659,250},
  {698,250}, {784,250}, {880,250}, {1175,750}, {0,250}, {294,125}, {294,125}, {587,250},
  {440,250}, {0,125}, {415,125}, {0,125}, {392,125}, {0,125}, {349,250}, {294,125},
  {349,125}, {392,125}, {262,125}, {262,125}, {587,250}, {440,250}, {0,125}, {415,125},
  {0,125}, {392,125}, {0,125}, {349,250}, {294,125}, {349,125}, {392,125}, {247,125},
  {247,125}, {587,250}, {440,250}, {0,125}, {415,125}, {0,125}, {392,125}, {0,125},
  {349,250}, {294,125}, {349,125}, {392,125}, {233,125}, {233,125}, {587,250}, {440,250},
  {0,125}, {415,125}, {0,125}, {392,125}, {0,125}, {349,250}, {294,125}, {349,125},
  {392,125}
};
const uint16_t utMegalovaniaLen = sizeof(utMegalovania) / sizeof(NotaUT);

// utNyehHehHeh: 158 notas (0:33 completos)
const NotaUT utNyehHehHeh[] PROGMEM = {
  {523,200}, {392,200}, {523,200}, {622,200}, {587,200}, {523,200}, {494,200}, {392,200},
  {523,200}, {392,200}, {523,200}, {622,200}, {698,400}, {587,200}, {0,200}, {622,200},
  {587,200}, {523,200}, {494,200}, {523,200}, {587,200}, {622,200}, {523,200}, {587,200},
  {494,200}, {392,200}, {494,200}, {523,600}, {0,200}, {392,200}, {523,200}, {622,200},
  {784,200}, {698,200}, {622,200}, {587,200}, {523,200}, {494,200}, {587,200}, {784,200},
  {698,200}, {622,200}, {587,200}, {523,200}, {0,200}, {415,200}, {523,200}, {622,200},
  {831,200}, {784,200}, {698,200}, {622,200}, {587,200}, {523,200}, {587,200}, {622,200},
  {698,200}, {784,600}, {0,200}, {523,200}, {392,200}, {523,200}, {622,200}, {587,200},
  {523,200}, {494,200}, {392,200}, {523,200}, {392,200}, {523,200}, {622,200}, {698,400},
  {587,200}, {0,200}, {622,200}, {587,200}, {523,200}, {494,200}, {523,200}, {587,200},
  {622,200}, {523,200}, {587,200}, {494,200}, {392,200}, {494,200}, {523,600}, {0,200},
  {784,100}, {698,100}, {622,100}, {587,100}, {523,200}, {392,200}, {415,200}, {392,200},
  {349,200}, {392,200}, {523,100}, {587,100}, {622,100}, {698,100}, {784,200}, {587,200},
  {622,200}, {587,200}, {523,600}, {0,200}, {392,200}, {523,200}, {622,200}, {784,200},
  {698,200}, {622,200}, {587,200}, {523,200}, {494,200}, {587,200}, {784,200}, {698,200},
  {622,200}, {587,200}, {523,200}, {0,200}, {415,200}, {523,200}, {622,200}, {831,200},
  {784,200}, {698,200}, {622,200}, {587,200}, {523,200}, {587,200}, {622,200}, {698,200},
  {784,600}, {0,200}, {784,100}, {698,100}, {622,100}, {587,100}, {523,200}, {392,200},
  {415,200}, {392,200}, {349,200}, {392,200}, {523,100}, {587,100}, {622,100}, {698,100},
  {784,200}, {587,200}, {622,200}, {587,200}, {523,600}, {0,200}
};
const uint16_t utNyehHehHehLen = sizeof(utNyehHehHeh) / sizeof(NotaUT);

// utBonetrousle: 210 notas (0:42 completos)
const NotaUT utBonetrousle[] PROGMEM = {
  {392,200}, {0,200}, {523,200}, {0,200}, {622,200}, {587,200}, {523,200}, {494,200},
  {523,200}, {587,200}, {622,200}, {587,200}, {523,200}, {392,200}, {523,200}, {0,200},
  {622,200}, {698,200}, {784,200}, {698,200}, {622,200}, {587,200}, {523,200}, {0,200},
  {415,200}, {523,200}, {622,200}, {831,200}, {784,200}, {698,200}, {622,200}, {587,200},
  {523,200}, {494,200}, {523,200}, {587,200}, {392,600}, {0,200}, {523,100}, {587,100},
  {622,200}, {784,200}, {698,200}, {622,200}, {587,200}, {523,200}, {494,200}, {523,200},
  {622,200}, {587,200}, {494,200}, {523,400}, {392,200}, {0,200}, {784,200}, {831,200},
  {784,200}, {698,200}, {622,200}, {587,200}, {523,200}, {494,200}, {523,100}, {494,100},
  {523,100}, {587,100}, {622,200}, {587,200}, {523,600}, {0,200}, {784,100}, {740,100},
  {784,100}, {831,100}, {784,200}, {622,200}, {698,100}, {659,100}, {698,100}, {784,100},
  {698,200}, {587,200}, {622,100}, {587,100}, {622,100}, {698,100}, {622,200}, {523,200},
  {494,200}, {587,200}, {784,200}, {988,200}, {1047,600}, {0,200}, {1047,200}, {784,200},
  {622,200}, {784,200}, {831,200}, {784,200}, {698,200}, {622,200}, {587,200}, {698,200},
  {784,200}, {988,200}, {1047,400}, {784,200}, {0,200}, {523,200}, {587,200}, {622,200},
  {587,200}, {523,200}, {392,200}, {523,200}, {0,200}, {622,200}, {698,200}, {784,200},
  {698,200}, {622,200}, {587,200}, {523,200}, {0,200}, {415,200}, {523,200}, {622,200},
  {831,200}, {784,200}, {698,200}, {622,200}, {587,200}, {523,200}, {494,200}, {523,200},
  {587,200}, {392,600}, {0,200}, {523,100}, {587,100}, {622,200}, {784,200}, {698,200},
  {622,200}, {587,200}, {523,200}, {494,200}, {523,200}, {622,200}, {587,200}, {494,200},
  {523,400}, {392,200}, {0,200}, {784,200}, {831,200}, {784,200}, {698,200}, {622,200},
  {587,200}, {523,200}, {494,200}, {523,100}, {494,100}, {523,100}, {587,100}, {622,200},
  {587,200}, {523,600}, {0,200}, {784,100}, {740,100}, {784,100}, {831,100}, {784,200},
  {622,200}, {698,100}, {659,100}, {698,100}, {784,100}, {698,200}, {587,200}, {622,100},
  {587,100}, {622,100}, {698,100}, {622,200}, {523,200}, {494,200}, {587,200}, {784,200},
  {988,200}, {1047,600}, {0,200}, {1047,200}, {784,200}, {622,200}, {784,200}, {831,200},
  {784,200}, {698,200}, {622,200}, {587,200}, {698,200}, {784,200}, {988,200}, {1047,400},
  {784,200}, {0,200}
};
const uint16_t utBonetrousleLen = sizeof(utBonetrousle) / sizeof(NotaUT);

// utHopesAndDreams: 288 notas (1:07 completos)
const NotaUT utHopesAndDreams[] PROGMEM = {
  {466,351}, {932,351}, {698,351}, {622,351}, {932,351}, {466,351}, {0,175}, {466,175},
  {622,351}, {932,351}, {880,351}, {698,351}, {587,351}, {698,351}, {0,351}, {466,351},
  {932,351}, {698,351}, {622,351}, {932,351}, {1047,351}, {1175,351}, {932,351}, {698,526},
  {622,175}, {587,351}, {523,351}, {466,702}, {0,351}, {466,175}, {698,175}, {622,175},
  {587,175}, {622,175}, {698,175}, {587,351}, {466,175}, {698,175}, {622,175}, {587,175},
  {523,175}, {587,175}, {466,351}, {392,175}, {466,175}, {523,175}, {587,175}, {622,175},
  {587,175}, {523,175}, {466,175}, {523,351}, {587,351}, {698,526}, {0,175}, {784,175},
  {698,175}, {622,175}, {587,175}, {622,175}, {698,175}, {784,351}, {880,175}, {784,175},
  {698,175}, {622,175}, {587,351}, {466,351}, {523,175}, {587,175}, {622,175}, {698,175},
  {784,175}, {698,175}, {622,175}, {587,175}, {523,351}, {587,351}, {466,526}, {0,175},
  {466,175}, {698,175}, {622,175}, {587,175}, {622,175}, {698,175}, {587,351}, {466,175},
  {698,175}, {622,175}, {587,175}, {523,175}, {587,175}, {466,351}, {392,175}, {466,175},
  {523,175}, {587,175}, {622,175}, {587,175}, {523,175}, {466,175}, {523,351}, {587,351},
  {698,526}, {0,175}, {784,175}, {698,175}, {622,175}, {587,175}, {622,175}, {698,175},
  {784,351}, {880,175}, {784,175}, {698,175}, {622,175}, {587,351}, {466,351}, {523,175},
  {587,175}, {622,175}, {698,175}, {784,175}, {698,175}, {622,175}, {587,175}, {523,351},
  {587,351}, {466,526}, {0,175}, {587,175}, {698,175}, {784,175}, {932,175}, {880,175},
  {784,175}, {698,351}, {622,175}, {698,175}, {784,175}, {880,175}, {932,351}, {698,351},
  {784,175}, {880,175}, {932,175}, {1047,175}, {1175,351}, {1047,175}, {932,175}, {880,351},
  {784,351}, {698,526}, {0,175}, {587,175}, {698,175}, {784,175}, {932,175}, {880,175},
  {784,175}, {698,351}, {622,175}, {698,175}, {784,175}, {880,175}, {932,351}, {698,351},
  {784,175}, {880,175}, {932,175}, {1047,175}, {1175,351}, {1047,175}, {932,175}, {880,351},
  {784,351}, {698,526}, {0,175}, {932,88}, {880,88}, {784,88}, {698,88}, {784,175},
  {880,175}, {932,175}, {1047,175}, {1175,351}, {1047,88}, {932,88}, {880,88}, {784,88},
  {698,175}, {784,175}, {880,351}, {698,351}, {622,88}, {698,88}, {784,88}, {880,88},
  {932,175}, {1047,175}, {1175,175}, {1245,175}, {1397,351}, {1245,175}, {1175,175}, {1047,175},
  {932,175}, {880,351}, {932,526}, {0,175}, {932,175}, {880,175}, {784,175}, {698,175},
  {784,175}, {880,175}, {932,351}, {1047,175}, {932,175}, {880,175}, {784,175}, {698,351},
  {587,351}, {622,175}, {698,175}, {784,175}, {880,175}, {932,175}, {880,175}, {784,175},
  {698,175}, {784,351}, {880,351}, {932,702}, {0,351}, {466,175}, {698,175}, {622,175},
  {587,175}, {622,175}, {698,175}, {587,351}, {466,175}, {698,175}, {622,175}, {587,175},
  {523,175}, {587,175}, {466,351}, {392,175}, {466,175}, {523,175}, {587,175}, {622,175},
  {587,175}, {523,175}, {466,175}, {523,351}, {587,351}, {698,526}, {0,175}, {932,175},
  {880,175}, {784,175}, {698,175}, {784,175}, {880,175}, {932,351}, {1047,175}, {932,175},
  {880,175}, {784,175}, {698,351}, {587,351}, {622,175}, {698,175}, {784,175}, {880,175},
  {932,175}, {880,175}, {784,175}, {698,175}, {784,351}, {880,351}, {932,702}, {0,351}
};
const uint16_t utHopesAndDreamsLen = sizeof(utHopesAndDreams) / sizeof(NotaUT);

// utSaveTheWorld: 185 notas (0:51 completos)
const NotaUT utSaveTheWorld[] PROGMEM = {
  {698,351}, {932,351}, {880,175}, {784,175}, {698,351}, {622,175}, {698,175}, {784,351},
  {698,526}, {0,175}, {587,175}, {622,175}, {698,351}, {784,351}, {880,351}, {932,526},
  {880,175}, {784,351}, {698,351}, {622,175}, {587,175}, {523,175}, {587,175}, {622,351},
  {698,351}, {784,351}, {880,351}, {932,526}, {0,175}, {1047,175}, {932,175}, {880,175},
  {784,175}, {698,351}, {587,351}, {622,175}, {698,175}, {784,351}, {698,526}, {0,175},
  {698,351}, {932,351}, {880,175}, {784,175}, {698,351}, {622,175}, {698,175}, {784,351},
  {698,526}, {0,175}, {587,175}, {622,175}, {698,351}, {784,351}, {880,351}, {932,526},
  {880,175}, {784,351}, {698,351}, {932,175}, {698,175}, {932,175}, {1047,175}, {1175,351},
  {1047,175}, {932,175}, {880,351}, {784,351}, {698,526}, {0,175}, {784,175}, {880,175},
  {932,351}, {1047,351}, {1175,351}, {1047,351}, {932,702}, {0,351}, {1175,175}, {1047,175},
  {932,175}, {880,175}, {784,351}, {932,351}, {1047,175}, {932,175}, {880,175}, {784,175},
  {698,526}, {0,175}, {622,175}, {698,175}, {784,175}, {880,175}, {932,175}, {1047,175},
  {1175,351}, {1245,351}, {1175,175}, {1047,175}, {932,702}, {0,351}, {698,351}, {932,351},
  {880,175}, {784,175}, {698,351}, {622,175}, {698,175}, {784,351}, {698,526}, {0,175},
  {587,175}, {622,175}, {698,351}, {784,351}, {880,351}, {932,526}, {880,175}, {784,351},
  {698,351}, {622,175}, {587,175}, {523,175}, {587,175}, {622,351}, {698,351}, {784,351},
  {880,351}, {932,526}, {0,175}, {1047,175}, {932,175}, {880,175}, {784,175}, {698,351},
  {587,351}, {622,175}, {698,175}, {784,351}, {698,526}, {0,175}, {932,175}, {698,175},
  {932,175}, {1047,175}, {1175,351}, {1047,175}, {932,175}, {880,351}, {784,351}, {698,526},
  {0,175}, {784,175}, {880,175}, {932,351}, {1047,351}, {1175,351}, {1047,351}, {932,702},
  {0,351}, {1175,175}, {1047,175}, {932,175}, {880,175}, {784,351}, {932,351}, {1047,175},
  {932,175}, {880,175}, {784,175}, {698,526}, {0,175}, {622,175}, {698,175}, {784,175},
  {880,175}, {932,175}, {1047,175}, {1175,351}, {1245,351}, {1175,175}, {1047,175}, {932,702},
  {0,351}
};
const uint16_t utSaveTheWorldLen = sizeof(utSaveTheWorld) / sizeof(NotaUT);

// utHisTheme: 152 notas (1:02 completos)
const NotaUT utHisTheme[] PROGMEM = {
  {466,333}, {698,333}, {622,333}, {466,333}, {587,333}, {587,333}, {622,333}, {466,333},
  {622,333}, {466,333}, {587,333}, {587,333}, {622,333}, {698,333}, {784,333}, {698,333},
  {466,333}, {698,333}, {622,333}, {466,333}, {587,333}, {587,333}, {622,333}, {466,333},
  {622,333}, {698,333}, {784,333}, {698,333}, {622,333}, {587,667}, {0,333}, {466,333},
  {698,333}, {622,333}, {466,333}, {587,333}, {587,333}, {622,333}, {466,333}, {622,333},
  {466,333}, {587,333}, {587,333}, {622,333}, {698,333}, {784,333}, {698,333}, {932,333},
  {698,333}, {622,333}, {466,333}, {587,333}, {698,333}, {784,333}, {698,333}, {622,333},
  {587,333}, {523,333}, {587,333}, {622,667}, {587,667}, {523,333}, {587,333}, {622,333},
  {698,333}, {784,667}, {698,667}, {622,667}, {587,667}, {466,1333}, {0,667}, {932,333},
  {1397,333}, {1245,333}, {932,333}, {1175,333}, {1175,333}, {1245,333}, {932,333}, {1245,333},
  {932,333}, {1175,333}, {1175,333}, {1245,333}, {1397,333}, {1568,333}, {1397,333}, {932,333},
  {1397,333}, {1245,333}, {932,333}, {1175,333}, {1175,333}, {1245,333}, {932,333}, {1245,333},
  {1397,333}, {1568,333}, {1397,333}, {1245,667}, {1175,1000}, {0,333}, {932,333}, {698,333},
  {622,333}, {466,333}, {587,333}, {698,333}, {784,333}, {698,333}, {622,333}, {587,333},
  {523,333}, {587,333}, {622,667}, {587,667}, {523,333}, {587,333}, {622,333}, {698,333},
  {784,667}, {698,667}, {622,667}, {587,667}, {466,1333}, {0,667}, {466,333}, {698,333},
  {622,333}, {466,333}, {587,333}, {587,333}, {622,333}, {466,333}, {622,333}, {466,333},
  {587,333}, {587,333}, {622,333}, {698,333}, {784,333}, {698,333}, {466,333}, {698,333},
  {622,333}, {466,333}, {587,667}, {622,667}, {587,667}, {523,667}, {466,2000}, {0,667}
};
const uint16_t utHisThemeLen = sizeof(utHisTheme) / sizeof(NotaUT);

// utMetalCrusher: 181 notas (0:40 completos)
const NotaUT utMetalCrusher[] PROGMEM = {
  {262,259}, {311,259}, {392,259}, {523,259}, {494,129}, {523,129}, {494,129}, {392,129},
  {311,259}, {0,259}, {262,259}, {311,259}, {392,259}, {466,259}, {440,129}, {466,129},
  {440,129}, {392,129}, {349,259}, {0,259}, {415,259}, {392,259}, {349,259}, {311,259},
  {294,259}, {311,259}, {349,259}, {392,259}, {523,259}, {392,259}, {311,259}, {294,259},
  {262,517}, {0,259}, {392,259}, {523,129}, {0,129}, {523,129}, {622,129}, {784,259},
  {698,259}, {622,129}, {587,129}, {523,129}, {494,129}, {523,259}, {392,259}, {415,129},
  {0,129}, {415,129}, {523,129}, {622,259}, {587,259}, {523,129}, {494,129}, {440,129},
  {494,129}, {392,517}, {0,259}, {392,259}, {523,129}, {392,129}, {311,129}, {392,129},
  {523,129}, {622,129}, {784,259}, {698,129}, {587,129}, {494,129}, {587,129}, {784,259},
  {698,259}, {622,259}, {587,259}, {523,259}, {494,259}, {523,776}, {0,259}, {262,259},
  {311,259}, {392,259}, {523,259}, {494,129}, {523,129}, {494,129}, {392,129}, {311,259},
  {0,259}, {262,259}, {311,259}, {392,259}, {466,259}, {440,129}, {466,129}, {440,129},
  {392,129}, {349,259}, {0,259}, {415,259}, {392,259}, {349,259}, {311,259}, {294,259},
  {311,259}, {349,259}, {392,259}, {523,259}, {392,259}, {311,259}, {294,259}, {262,517},
  {0,259}, {392,259}, {523,129}, {0,129}, {523,129}, {622,129}, {784,259}, {698,259},
  {622,129}, {587,129}, {523,129}, {494,129}, {523,259}, {392,259}, {415,129}, {0,129},
  {415,129}, {523,129}, {622,259}, {587,259}, {523,129}, {494,129}, {440,129}, {494,129},
  {392,517}, {0,259}, {392,259}, {523,259}, {622,259}, {784,259}, {1047,259}, {988,129},
  {1047,129}, {988,129}, {784,129}, {622,259}, {0,259}, {831,259}, {784,259}, {698,259},
  {622,259}, {587,259}, {698,259}, {784,517}, {1047,259}, {784,259}, {622,259}, {587,259},
  {523,776}, {0,259}, {523,129}, {392,129}, {311,129}, {392,129}, {523,129}, {622,129},
  {784,259}, {698,129}, {587,129}, {494,129}, {587,129}, {784,259}, {698,259}, {622,259},
  {587,259}, {523,259}, {494,259}, {523,776}, {0,259}
};
const uint16_t utMetalCrusherLen = sizeof(utMetalCrusher) / sizeof(NotaUT);

// utDeathByGlamour: 244 notas (0:50 completos)
const NotaUT utDeathByGlamour[] PROGMEM = {
  {370,203}, {440,203}, {554,203}, {659,203}, {622,203}, {554,203}, {494,203}, {440,203},
  {415,203}, {494,203}, {622,203}, {740,203}, {659,203}, {622,203}, {554,203}, {0,203},
  {370,203}, {440,203}, {554,203}, {659,203}, {622,203}, {554,203}, {494,203}, {440,203},
  {415,203}, {494,203}, {622,203}, {740,203}, {659,203}, {622,203}, {554,203}, {0,203},
  {740,203}, {659,101}, {740,101}, {831,203}, {740,203}, {659,203}, {554,203}, {440,203},
  {0,203}, {494,203}, {554,203}, {587,203}, {554,203}, {494,203}, {440,203}, {415,203},
  {370,203}, {740,101}, {0,101}, {659,101}, {0,101}, {622,203}, {554,203}, {494,203},
  {554,203}, {370,405}, {554,203}, {659,203}, {740,304}, {831,101}, {880,203}, {831,203},
  {740,203}, {659,203}, {622,203}, {659,203}, {740,203}, {831,203}, {554,405}, {0,203},
  {554,203}, {587,203}, {659,203}, {740,203}, {880,203}, {831,203}, {740,203}, {659,203},
  {622,203}, {659,203}, {740,203}, {831,405}, {740,608}, {0,203}, {740,101}, {740,101},
  {880,203}, {831,101}, {740,101}, {659,203}, {554,101}, {659,101}, {740,203}, {659,203},
  {554,203}, {494,101}, {554,101}, {587,203}, {554,101}, {494,101}, {440,203}, {415,203},
  {494,203}, {554,203}, {740,608}, {0,203}, {370,203}, {440,203}, {554,203}, {740,203},
  {659,101}, {740,101}, {659,101}, {554,101}, {440,203}, {0,203}, {370,203}, {440,203},
  {554,203}, {659,203}, {587,101}, {659,101}, {587,101}, {554,101}, {494,203}, {0,203},
  {587,203}, {554,203}, {494,203}, {440,203}, {415,203}, {440,203}, {494,203}, {554,203},
  {740,203}, {554,203}, {440,203}, {415,203}, {370,405}, {0,405}, {554,203}, {659,203},
  {740,304}, {831,101}, {880,203}, {831,203}, {740,203}, {659,203}, {622,203}, {659,203},
  {740,203}, {831,203}, {554,405}, {0,203}, {554,203}, {587,203}, {659,203}, {740,203},
  {880,203}, {831,203}, {740,203}, {659,203}, {622,203}, {659,203}, {740,203}, {831,405},
  {740,608}, {0,203}, {740,203}, {831,203}, {880,203}, {1109,203}, {988,203}, {880,203},
  {831,203}, {740,203}, {659,203}, {740,203}, {831,203}, {988,203}, {880,405}, {740,405},
  {587,203}, {740,203}, {880,203}, {1109,203}, {988,203}, {831,203}, {659,203}, {831,203},
  {740,608}, {554,203}, {740,608}, {0,203}, {740,203}, {659,101}, {740,101}, {831,203},
  {740,203}, {659,203}, {554,203}, {440,203}, {0,203}, {494,203}, {554,203}, {587,203},
  {554,203}, {494,203}, {440,203}, {415,203}, {370,203}, {740,101}, {0,101}, {659,101},
  {0,101}, {622,203}, {554,203}, {494,203}, {554,203}, {370,405}, {740,101}, {740,101},
  {880,203}, {831,101}, {740,101}, {659,203}, {554,101}, {659,101}, {740,203}, {659,203},
  {554,203}, {494,101}, {554,101}, {587,203}, {554,101}, {494,101}, {440,203}, {415,203},
  {494,203}, {554,203}, {740,608}, {0,203}
};
const uint16_t utDeathByGlamourLen = sizeof(utDeathByGlamour) / sizeof(NotaUT);

// utPowerOfNEO: 168 notas (0:37 completos)
const NotaUT utPowerOfNEO[] PROGMEM = {
  {311,214}, {370,214}, {466,214}, {554,214}, {494,214}, {466,214}, {370,214}, {0,214},
  {311,214}, {370,214}, {466,214}, {622,214}, {554,214}, {494,214}, {466,214}, {0,214},
  {494,214}, {554,214}, {622,214}, {740,214}, {659,214}, {622,214}, {554,214}, {494,214},
  {466,214}, {494,214}, {554,214}, {466,214}, {622,643}, {0,214}, {311,214}, {370,214},
  {466,214}, {554,214}, {494,214}, {466,214}, {370,214}, {0,214}, {311,214}, {370,214},
  {466,214}, {622,214}, {554,214}, {494,214}, {466,214}, {0,214}, {494,214}, {554,214},
  {622,214}, {740,214}, {659,214}, {622,214}, {554,214}, {494,214}, {466,214}, {494,214},
  {554,214}, {466,214}, {622,643}, {0,214}, {622,214}, {740,214}, {932,214}, {1109,214},
  {988,214}, {932,214}, {740,214}, {0,214}, {622,214}, {740,214}, {932,214}, {1245,214},
  {1109,214}, {988,214}, {932,214}, {0,214}, {988,107}, {932,107}, {831,107}, {740,107},
  {831,214}, {932,214}, {988,214}, {1109,214}, {1245,643}, {0,214}, {622,214}, {740,214},
  {932,214}, {1109,214}, {988,214}, {932,214}, {740,214}, {0,214}, {622,214}, {740,214},
  {932,214}, {1245,214}, {1109,214}, {988,214}, {932,214}, {0,214}, {988,107}, {932,107},
  {831,107}, {740,107}, {831,214}, {932,214}, {988,214}, {1109,214}, {1245,643}, {0,214},
  {311,214}, {370,214}, {466,214}, {554,214}, {494,214}, {466,214}, {370,214}, {0,214},
  {311,214}, {370,214}, {466,214}, {622,214}, {554,214}, {494,214}, {466,214}, {0,214},
  {494,214}, {554,214}, {622,214}, {740,214}, {659,214}, {622,214}, {554,214}, {494,214},
  {466,214}, {494,214}, {554,214}, {466,214}, {622,643}, {0,214}, {622,214}, {740,214},
  {932,214}, {1109,214}, {988,214}, {932,214}, {740,214}, {0,214}, {622,214}, {740,214},
  {932,214}, {1245,214}, {1109,214}, {988,214}, {932,214}, {0,214}, {988,107}, {932,107},
  {831,107}, {740,107}, {831,214}, {932,214}, {988,214}, {1109,214}, {1245,643}, {0,214}
};
const uint16_t utPowerOfNEOLen = sizeof(utPowerOfNEO) / sizeof(NotaUT);

// utSpearOfJustice: 252 notas (1:02 completos)
const NotaUT utSpearOfJustice[] PROGMEM = {
  {494,229}, {370,115}, {494,115}, {587,229}, {554,229}, {494,229}, {440,229}, {370,229},
  {0,229}, {494,229}, {370,115}, {494,115}, {659,229}, {587,229}, {554,229}, {440,229},
  {370,229}, {0,229}, {392,229}, {440,229}, {494,229}, {554,229}, {587,229}, {659,229},
  {740,458}, {659,229}, {587,229}, {554,229}, {494,229}, {440,229}, {370,229}, {494,458},
  {494,229}, {370,115}, {494,115}, {587,229}, {554,229}, {494,229}, {440,229}, {370,229},
  {0,229}, {494,229}, {370,115}, {494,115}, {659,229}, {587,229}, {554,229}, {440,229},
  {370,229}, {0,229}, {392,229}, {440,229}, {494,229}, {554,229}, {587,229}, {659,229},
  {740,458}, {659,229}, {587,229}, {554,229}, {494,229}, {440,229}, {370,229}, {494,458},
  {587,229}, {659,229}, {740,229}, {784,229}, {740,229}, {659,229}, {587,229}, {554,229},
  {494,229}, {554,229}, {587,229}, {659,229}, {554,458}, {440,229}, {0,229}, {392,229},
  {494,229}, {587,229}, {784,229}, {740,229}, {659,229}, {587,229}, {554,229}, {587,229},
  {554,229}, {494,229}, {466,229}, {494,687}, {0,229}, {740,115}, {659,115}, {587,115},
  {554,115}, {494,229}, {587,229}, {659,115}, {587,115}, {554,115}, {494,115}, {440,229},
  {554,229}, {587,229}, {659,229}, {740,229}, {784,229}, {880,458}, {740,458}, {988,687},
  {880,229}, {740,458}, {0,458}, {988,229}, {740,229}, {587,229}, {740,229}, {784,229},
  {740,229}, {659,229}, {587,229}, {554,229}, {659,229}, {880,229}, {784,229}, {740,458},
  {587,458}, {659,229}, {740,229}, {784,229}, {880,229}, {988,229}, {880,229}, {784,229},
  {740,229}, {659,229}, {740,229}, {932,458}, {988,687}, {0,229}, {494,229}, {370,115},
  {494,115}, {587,229}, {554,229}, {494,229}, {440,229}, {370,229}, {0,229}, {494,229},
  {370,115}, {494,115}, {659,229}, {587,229}, {554,229}, {440,229}, {370,229}, {0,229},
  {392,229}, {440,229}, {494,229}, {554,229}, {587,229}, {659,229}, {740,458}, {659,229},
  {587,229}, {554,229}, {494,229}, {440,229}, {370,229}, {494,458}, {587,229}, {659,229},
  {740,229}, {784,229}, {740,229}, {659,229}, {587,229}, {554,229}, {494,229}, {554,229},
  {587,229}, {659,229}, {554,458}, {440,229}, {0,229}, {392,229}, {494,229}, {587,229},
  {784,229}, {740,229}, {659,229}, {587,229}, {554,229}, {587,229}, {554,229}, {494,229},
  {466,229}, {494,687}, {0,229}, {740,115}, {659,115}, {587,115}, {554,115}, {494,229},
  {587,229}, {659,115}, {587,115}, {554,115}, {494,115}, {440,229}, {554,229}, {587,229},
  {659,229}, {740,229}, {784,229}, {880,458}, {740,458}, {988,687}, {880,229}, {740,458},
  {0,458}, {988,229}, {740,229}, {587,229}, {740,229}, {784,229}, {740,229}, {659,229},
  {587,229}, {554,229}, {659,229}, {880,229}, {784,229}, {740,458}, {587,458}, {659,229},
  {740,229}, {784,229}, {880,229}, {988,229}, {880,229}, {784,229}, {740,229}, {659,229},
  {740,229}, {932,458}, {988,687}, {0,229}
};
const uint16_t utSpearOfJusticeLen = sizeof(utSpearOfJustice) / sizeof(NotaUT);

// utTrueHero: 252 notas (1:06 completos)
const NotaUT utTrueHero[] PROGMEM = {
  {392,200}, {466,200}, {587,200}, {698,200}, {622,200}, {587,200}, {523,200}, {466,200},
  {440,200}, {523,200}, {622,200}, {784,200}, {740,400}, {587,400}, {392,200}, {466,200},
  {587,200}, {698,200}, {622,200}, {587,200}, {523,200}, {466,200}, {440,200}, {523,200},
  {622,200}, {784,200}, {740,400}, {587,400}, {392,200}, {587,200}, {523,200}, {466,200},
  {440,200}, {466,200}, {523,200}, {587,200}, {622,400}, {587,200}, {523,200}, {466,400},
  {440,200}, {0,200}, {392,200}, {466,200}, {587,200}, {784,200}, {698,200}, {622,200},
  {587,200}, {523,200}, {466,200}, {523,200}, {587,200}, {440,200}, {392,600}, {0,200},
  {784,400}, {698,200}, {622,200}, {587,400}, {523,200}, {466,200}, {523,200}, {587,200},
  {622,400}, {587,600}, {0,200}, {622,200}, {698,200}, {784,400}, {880,200}, {784,200},
  {698,200}, {622,200}, {587,400}, {740,400}, {784,600}, {0,200}, {392,200}, {587,200},
  {523,200}, {466,200}, {440,200}, {466,200}, {523,200}, {587,200}, {622,400}, {587,200},
  {523,200}, {466,400}, {440,200}, {0,200}, {392,200}, {466,200}, {587,200}, {784,200},
  {698,200}, {622,200}, {587,200}, {523,200}, {466,200}, {523,200}, {587,200}, {440,200},
  {392,600}, {0,200}, {784,400}, {698,200}, {622,200}, {587,400}, {523,200}, {466,200},
  {523,200}, {587,200}, {622,400}, {587,600}, {0,200}, {622,200}, {698,200}, {784,400},
  {880,200}, {784,200}, {698,200}, {622,200}, {587,400}, {740,400}, {784,600}, {0,200},
  {587,400}, {622,400}, {698,400}, {932,400}, {880,400}, {784,400}, {698,600}, {0,200},
  {622,400}, {698,400}, {784,400}, {1047,400}, {932,400}, {880,400}, {784,600}, {0,200},
  {880,200}, {932,200}, {1047,400}, {932,200}, {880,200}, {784,400}, {740,400}, {784,400},
  {880,600}, {0,200}, {932,200}, {880,200}, {784,200}, {698,200}, {622,200}, {587,200},
  {523,200}, {466,200}, {523,200}, {587,200}, {622,200}, {698,200}, {784,400}, {587,400},
  {622,200}, {587,200}, {523,200}, {466,200}, {440,200}, {466,200}, {523,200}, {370,200},
  {392,800}, {0,400}, {784,200}, {1175,200}, {1047,200}, {932,200}, {880,200}, {932,200},
  {1047,200}, {1175,200}, {1245,400}, {1175,200}, {1047,200}, {932,400}, {880,200}, {0,200},
  {784,200}, {932,200}, {1175,200}, {1568,200}, {1397,200}, {1245,200}, {1175,200}, {1047,200},
  {932,200}, {1047,200}, {1175,200}, {880,200}, {784,600}, {0,200}, {784,400}, {698,200},
  {622,200}, {587,400}, {523,200}, {466,200}, {523,200}, {587,200}, {622,400}, {587,600},
  {0,200}, {622,200}, {698,200}, {784,400}, {880,200}, {784,200}, {698,200}, {622,200},
  {587,400}, {740,400}, {784,600}, {0,200}, {932,200}, {880,200}, {784,200}, {698,200},
  {622,200}, {587,200}, {523,200}, {466,200}, {523,200}, {587,200}, {622,200}, {698,200},
  {784,400}, {587,400}, {622,200}, {587,200}, {523,200}, {466,200}, {440,200}, {466,200},
  {523,200}, {370,200}, {392,800}, {0,400}
};
const uint16_t utTrueHeroLen = sizeof(utTrueHero) / sizeof(NotaUT);

// utBergentruckung: 40 notas (0:25 completos)
const NotaUT utBergentruckung[] PROGMEM = {
  {370,545}, {415,545}, {440,818}, {415,273}, {370,545}, {330,545}, {370,1091}, {440,545},
  {494,545}, {554,818}, {494,273}, {440,545}, {415,545}, {370,1091}, {587,545}, {554,545},
  {494,545}, {440,545}, {415,818}, {370,273}, {330,1091}, {370,545}, {415,545}, {440,545},
  {494,545}, {554,1091}, {0,273}, {740,545}, {659,545}, {622,545}, {554,545}, {494,818},
  {440,273}, {415,818}, {370,273}, {370,545}, {440,545}, {554,1091}, {740,1091}, {0,545}
};
const uint16_t utBergentruckungLen = sizeof(utBergentruckung) / sizeof(NotaUT);

// utAsgore: 247 notas (1:21 completos)
const NotaUT utAsgore[] PROGMEM = {
  {370,261}, {415,261}, {440,261}, {554,261}, {494,261}, {440,261}, {415,261}, {330,261},
  {370,261}, {415,261}, {440,261}, {494,261}, {554,522}, {370,261}, {0,261}, {587,261},
  {554,261}, {494,261}, {440,261}, {415,261}, {440,261}, {494,261}, {554,261}, {659,261},
  {622,261}, {554,261}, {494,261}, {440,522}, {415,261}, {370,261}, {370,261}, {415,261},
  {440,261}, {554,261}, {494,261}, {440,261}, {415,261}, {330,261}, {370,261}, {415,261},
  {440,261}, {494,261}, {554,522}, {370,261}, {0,261}, {587,261}, {554,261}, {494,261},
  {440,261}, {415,261}, {440,261}, {494,261}, {554,261}, {659,261}, {622,261}, {554,261},
  {494,261}, {440,522}, {415,261}, {370,261}, {554,261}, {740,261}, {831,261}, {880,522},
  {831,261}, {740,522}, {554,261}, {587,522}, {554,261}, {494,261}, {554,261}, {587,261},
  {740,522}, {659,261}, {554,783}, {554,261}, {740,261}, {831,261}, {880,522}, {988,261},
  {1109,522}, {988,261}, {880,522}, {831,261}, {740,783}, {0,261}, {554,261}, {740,261},
  {831,261}, {880,522}, {831,261}, {740,522}, {554,261}, {587,522}, {554,261}, {494,261},
  {554,261}, {587,261}, {740,522}, {659,261}, {554,783}, {554,261}, {740,261}, {831,261},
  {880,522}, {988,261}, {1109,522}, {988,261}, {880,522}, {831,261}, {740,783}, {0,261},
  {440,261}, {415,261}, {370,261}, {330,261}, {370,522}, {440,522}, {494,261}, {440,261},
  {415,261}, {370,261}, {415,522}, {554,522}, {587,261}, {554,261}, {494,261}, {440,261},
  {415,261}, {440,261}, {494,261}, {554,261}, {740,522}, {659,261}, {622,261}, {554,522},
  {494,261}, {440,261}, {415,522}, {370,522}, {740,261}, {659,261}, {587,261}, {554,261},
  {494,522}, {587,522}, {659,261}, {587,261}, {554,261}, {494,261}, {440,522}, {554,522},
  {587,261}, {659,261}, {740,261}, {831,261}, {880,522}, {831,261}, {740,261}, {659,522},
  {622,522}, {554,783}, {0,261}, {740,261}, {831,261}, {880,261}, {1109,261}, {988,261},
  {880,261}, {831,261}, {659,261}, {740,261}, {831,261}, {880,261}, {988,261}, {1109,522},
  {740,261}, {0,261}, {1175,261}, {1109,261}, {988,261}, {880,261}, {831,261}, {880,261},
  {988,261}, {1109,261}, {1319,261}, {1245,261}, {1109,261}, {988,261}, {880,522}, {831,261},
  {740,261}, {554,261}, {740,261}, {831,261}, {880,522}, {831,261}, {740,522}, {554,261},
  {587,522}, {554,261}, {494,261}, {554,261}, {587,261}, {740,522}, {659,261}, {554,783},
  {554,261}, {740,261}, {831,261}, {880,522}, {988,261}, {1109,522}, {988,261}, {880,522},
  {831,261}, {740,783}, {0,261}, {440,261}, {415,261}, {370,261}, {330,261}, {370,522},
  {440,522}, {494,261}, {440,261}, {415,261}, {370,261}, {415,522}, {554,522}, {587,261},
  {554,261}, {494,261}, {440,261}, {415,261}, {440,261}, {494,261}, {554,261}, {740,522},
  {659,261}, {622,261}, {554,522}, {494,261}, {440,261}, {415,522}, {370,522}
};
const uint16_t utAsgoreLen = sizeof(utAsgore) / sizeof(NotaUT);

// utBestNightmare: 261 notas (0:40 completos)
const NotaUT utBestNightmare[] PROGMEM = {
  {587,158}, {523,158}, {587,158}, {698,158}, {659,158}, {587,158}, {554,316}, {587,158},
  {523,158}, {587,158}, {831,158}, {784,158}, {698,158}, {659,316}, {294,158}, {311,158},
  {330,158}, {349,158}, {587,158}, {554,158}, {523,158}, {494,158}, {294,158}, {349,158},
  {415,158}, {440,158}, {466,158}, {440,158}, {415,158}, {349,158}, {587,158}, {0,158},
  {622,158}, {0,158}, {659,158}, {698,158}, {659,158}, {622,158}, {587,158}, {440,158},
  {415,158}, {392,158}, {349,158}, {330,158}, {294,316}, {880,79}, {831,79}, {784,79},
  {740,79}, {698,158}, {587,158}, {831,79}, {784,79}, {740,79}, {698,79}, {659,158},
  {554,158}, {587,158}, {1175,158}, {1109,158}, {1047,158}, {988,158}, {932,158}, {880,158},
  {831,158}, {784,158}, {698,158}, {659,158}, {622,158}, {587,316}, {0,316}, {587,158},
  {698,158}, {880,158}, {1175,158}, {1109,158}, {880,158}, {784,158}, {659,158}, {466,158},
  {587,158}, {698,158}, {932,158}, {880,158}, {698,158}, {659,158}, {554,158}, {587,158},
  {831,158}, {880,158}, {1175,158}, {1245,158}, {1175,158}, {1047,158}, {880,158}, {831,158},
  {784,158}, {698,158}, {659,158}, {587,316}, {0,316}, {294,158}, {311,158}, {330,158},
  {349,158}, {587,158}, {554,158}, {523,158}, {494,158}, {294,158}, {349,158}, {415,158},
  {440,158}, {466,158}, {440,158}, {415,158}, {349,158}, {587,158}, {0,158}, {622,158},
  {0,158}, {659,158}, {698,158}, {659,158}, {622,158}, {587,158}, {440,158}, {415,158},
  {392,158}, {349,158}, {330,158}, {294,316}, {1175,79}, {0,79}, {1109,79}, {0,79},
  {1047,79}, {0,79}, {988,79}, {0,79}, {932,79}, {0,79}, {880,79}, {0,79},
  {831,79}, {0,79}, {784,79}, {0,79}, {698,158}, {659,158}, {622,158}, {587,474},
  {0,316}, {880,79}, {831,79}, {784,79}, {740,79}, {698,158}, {587,158}, {831,79},
  {784,79}, {740,79}, {698,79}, {659,158}, {554,158}, {587,158}, {1175,158}, {1109,158},
  {1047,158}, {988,158}, {932,158}, {880,158}, {831,158}, {784,158}, {698,158}, {659,158},
  {622,158}, {587,316}, {0,316}, {587,158}, {698,158}, {880,158}, {1175,158}, {1109,158},
  {880,158}, {784,158}, {659,158}, {466,158}, {587,158}, {698,158}, {932,158}, {880,158},
  {698,158}, {659,158}, {554,158}, {587,158}, {831,158}, {880,158}, {1175,158}, {1245,158},
  {1175,158}, {1047,158}, {880,158}, {831,158}, {784,158}, {698,158}, {659,158}, {587,316},
  {0,316}, {294,158}, {311,158}, {330,158}, {349,158}, {587,158}, {554,158}, {523,158},
  {494,158}, {294,158}, {349,158}, {415,158}, {440,158}, {466,158}, {440,158}, {415,158},
  {349,158}, {587,158}, {0,158}, {622,158}, {0,158}, {659,158}, {698,158}, {659,158},
  {622,158}, {587,158}, {440,158}, {415,158}, {392,158}, {349,158}, {330,158}, {294,316},
  {1175,79}, {0,79}, {1109,79}, {0,79}, {1047,79}, {0,79}, {988,79}, {0,79},
  {932,79}, {0,79}, {880,79}, {0,79}, {831,79}, {0,79}, {784,79}, {0,79},
  {698,158}, {659,158}, {622,158}, {587,474}, {0,316}
};
const uint16_t utBestNightmareLen = sizeof(utBestNightmare) / sizeof(NotaUT);

// utFinale: 206 notas (0:52 completos)
const NotaUT utFinale[] PROGMEM = {
  {294,158}, {440,158}, {587,158}, {698,158}, {587,158}, {440,158}, {587,158}, {698,158},
  {262,158}, {392,158}, {523,158}, {659,158}, {523,158}, {392,158}, {523,158}, {659,158},
  {233,158}, {349,158}, {466,158}, {587,158}, {466,158}, {349,158}, {466,158}, {587,158},
  {220,158}, {330,158}, {440,158}, {554,158}, {659,316}, {880,316}, {587,316}, {440,158},
  {587,158}, {698,316}, {659,158}, {587,158}, {523,316}, {392,158}, {523,158}, {659,316},
  {587,158}, {523,158}, {466,316}, {349,158}, {466,158}, {587,316}, {523,158}, {466,158},
  {440,316}, {554,316}, {659,474}, {0,158}, {587,316}, {440,158}, {587,158}, {698,316},
  {659,158}, {587,158}, {523,316}, {392,158}, {523,158}, {659,316}, {587,158}, {523,158},
  {466,316}, {349,158}, {466,158}, {587,316}, {523,158}, {466,158}, {440,316}, {554,316},
  {659,474}, {0,158}, {698,316}, {784,316}, {880,474}, {784,158}, {698,316}, {659,316},
  {587,632}, {784,316}, {880,316}, {932,474}, {880,158}, {784,316}, {698,316}, {659,632},
  {587,316}, {440,158}, {587,158}, {698,316}, {659,158}, {587,158}, {523,316}, {392,158},
  {523,158}, {659,316}, {587,158}, {523,158}, {466,316}, {349,158}, {466,158}, {587,316},
  {523,158}, {466,158}, {440,316}, {554,316}, {659,474}, {0,158}, {587,158}, {659,158},
  {698,158}, {784,158}, {880,316}, {698,316}, {784,158}, {880,158}, {932,316}, {880,316},
  {784,316}, {698,158}, {784,158}, {880,316}, {1109,316}, {1319,316}, {1175,632}, {880,316},
  {1175,316}, {0,316}, {698,316}, {784,316}, {880,474}, {784,158}, {698,316}, {659,316},
  {587,632}, {784,316}, {880,316}, {932,474}, {880,158}, {784,316}, {698,316}, {659,632},
  {587,158}, {659,158}, {698,158}, {784,158}, {880,316}, {698,316}, {784,158}, {880,158},
  {932,316}, {880,316}, {784,316}, {698,158}, {784,158}, {880,316}, {1109,316}, {1319,316},
  {1175,632}, {880,316}, {1175,316}, {0,316}, {587,316}, {440,158}, {587,158}, {698,316},
  {659,158}, {587,158}, {523,316}, {392,158}, {523,158}, {659,316}, {587,158}, {523,158},
  {466,316}, {349,158}, {466,158}, {587,316}, {523,158}, {466,158}, {440,316}, {554,316},
  {659,474}, {0,158}, {587,158}, {659,158}, {698,158}, {784,158}, {880,316}, {698,316},
  {784,158}, {880,158}, {932,316}, {880,316}, {784,316}, {698,158}, {784,158}, {880,316},
  {1109,316}, {1319,316}, {1175,632}, {880,316}, {1175,316}, {0,316}
};
const uint16_t utFinaleLen = sizeof(utFinale) / sizeof(NotaUT);

// utHeartache: 166 notas (1:06 completos)
const NotaUT utHeartache[] PROGMEM = {
  {392,250}, {523,250}, {587,250}, {622,500}, {587,250}, {523,500}, {392,250}, {415,500},
  {392,250}, {349,250}, {392,250}, {415,250}, {523,500}, {494,250}, {392,1000}, {0,500},
  {392,250}, {523,250}, {587,250}, {622,500}, {698,250}, {784,500}, {698,250}, {622,500},
  {587,250}, {523,250}, {587,250}, {622,250}, {587,500}, {494,250}, {523,1000}, {0,500},
  {622,500}, {698,250}, {784,500}, {831,250}, {784,500}, {698,250}, {622,500}, {587,250},
  {523,500}, {587,250}, {622,500}, {698,250}, {587,1000}, {392,500}, {415,500}, {466,250},
  {523,500}, {587,250}, {622,500}, {587,250}, {523,500}, {494,250}, {523,1000}, {0,500},
  {523,250}, {622,250}, {784,250}, {1047,500}, {932,250}, {831,500}, {784,250}, {698,500},
  {622,250}, {587,250}, {698,250}, {831,250}, {784,500}, {698,250}, {622,750}, {587,750},
  {523,250}, {587,250}, {622,250}, {698,500}, {784,250}, {831,500}, {784,250}, {698,500},
  {587,250}, {523,1250}, {0,250}, {392,250}, {523,250}, {587,250}, {622,500}, {587,250},
  {523,500}, {392,250}, {415,500}, {392,250}, {349,250}, {392,250}, {415,250}, {523,500},
  {494,250}, {392,1000}, {0,500}, {392,250}, {523,250}, {587,250}, {622,500}, {698,250},
  {784,500}, {698,250}, {622,500}, {587,250}, {523,250}, {587,250}, {622,250}, {587,500},
  {494,250}, {523,1000}, {0,500}, {622,500}, {698,250}, {784,500}, {831,250}, {784,500},
  {698,250}, {622,500}, {587,250}, {523,500}, {587,250}, {622,500}, {698,250}, {587,1000},
  {392,500}, {415,500}, {466,250}, {523,500}, {587,250}, {622,500}, {587,250}, {523,500},
  {494,250}, {523,1000}, {0,500}, {523,250}, {622,250}, {784,250}, {1047,500}, {932,250},
  {831,500}, {784,250}, {698,500}, {622,250}, {587,250}, {698,250}, {831,250}, {784,500},
  {698,250}, {622,750}, {587,750}, {523,250}, {587,250}, {622,250}, {698,500}, {784,250},
  {831,500}, {784,250}, {698,500}, {587,250}, {523,1250}, {0,250}
};
const uint16_t utHeartacheLen = sizeof(utHeartache) / sizeof(NotaUT);

// utFallenDown: 151 notas (0:54 completos)
const NotaUT utFallenDown[] PROGMEM = {
  {370,273}, {277,273}, {370,273}, {277,273}, {370,273}, {277,273}, {370,273}, {277,273},
  {247,273}, {294,273}, {370,273}, {294,273}, {440,273}, {415,273}, {370,273}, {330,273},
  {294,273}, {277,273}, {247,818}, {0,273}, {294,273}, {330,273}, {370,545}, {330,273},
  {294,545}, {277,273}, {247,545}, {220,273}, {294,818}, {330,273}, {370,273}, {392,273},
  {370,545}, {330,273}, {294,545}, {277,273}, {247,818}, {370,273}, {277,273}, {370,273},
  {277,273}, {370,273}, {277,273}, {370,273}, {277,273}, {247,273}, {294,273}, {370,273},
  {294,273}, {440,273}, {415,273}, {370,273}, {330,273}, {294,273}, {277,273}, {247,818},
  {0,273}, {294,273}, {330,273}, {370,545}, {330,273}, {294,545}, {277,273}, {247,545},
  {220,273}, {294,818}, {330,273}, {370,273}, {392,273}, {370,545}, {330,273}, {294,545},
  {277,273}, {247,818}, {740,273}, {554,273}, {740,273}, {554,273}, {740,273}, {554,273},
  {494,273}, {587,273}, {740,273}, {659,273}, {587,273}, {554,273}, {494,545}, {440,273},
  {392,545}, {370,273}, {330,545}, {277,273}, {294,1091}, {0,545}, {370,273}, {277,273},
  {370,273}, {277,273}, {370,273}, {277,273}, {370,273}, {277,273}, {247,273}, {294,273},
  {370,273}, {294,273}, {440,273}, {415,273}, {370,273}, {330,273}, {294,273}, {277,273},
  {247,818}, {0,273}, {294,273}, {330,273}, {370,545}, {330,273}, {294,545}, {277,273},
  {247,545}, {220,273}, {294,818}, {330,273}, {370,273}, {392,273}, {370,545}, {330,273},
  {294,545}, {277,273}, {247,818}, {740,273}, {554,273}, {740,273}, {554,273}, {740,273},
  {554,273}, {494,273}, {587,273}, {740,273}, {659,273}, {587,273}, {554,273}, {494,545},
  {440,273}, {392,545}, {370,273}, {330,545}, {277,273}, {294,1091}, {0,545}
};
const uint16_t utFallenDownLen = sizeof(utFallenDown) / sizeof(NotaUT);

void utAtualizarMusica(int bossId, int faseMus, int &passo, unsigned long &proxNota) {
  if (!somLigado) {
    noTone(pinoBuzzer);
    return;
  }
  unsigned long agora = millis();
  if (agora < sfxAte || agora < proxNota) return;

  const NotaUT* tabela = utOnceUponATime;
  uint16_t len = utOnceUponATimeLen;

  if (bossId == 8) {
    tabela = utOnceUponATime; len = utOnceUponATimeLen;
  } else if (bossId == 7) {
    tabela = utMegalovania; len = utMegalovaniaLen;
  } else if (bossId == 1) {
    if (faseMus == 0) { tabela = utNyehHehHeh; len = utNyehHehHehLen; }
    else { tabela = utBonetrousle; len = utBonetrousleLen; }
  } else if (bossId == 6) {
    if (faseMus == 0) { tabela = utHopesAndDreams; len = utHopesAndDreamsLen; }
    else if (faseMus == 1) { tabela = utSaveTheWorld; len = utSaveTheWorldLen; }
    else { tabela = utHisTheme; len = utHisThemeLen; }
  } else if (bossId == 3) {
    if (faseMus == 0) { tabela = utMetalCrusher; len = utMetalCrusherLen; }
    else if (faseMus == 1) { tabela = utDeathByGlamour; len = utDeathByGlamourLen; }
    else { tabela = utPowerOfNEO; len = utPowerOfNEOLen; }
  } else if (bossId == 2) {
    if (faseMus == 0) { tabela = utSpearOfJustice; len = utSpearOfJusticeLen; }
    else { tabela = utTrueHero; len = utTrueHeroLen; }
  } else if (bossId == 4) {
    if (faseMus == 0) { tabela = utBergentruckung; len = utBergentruckungLen; }
    else { tabela = utAsgore; len = utAsgoreLen; }
  } else if (bossId == 5) {
    if (faseMus == 0) { tabela = utBestNightmare; len = utBestNightmareLen; }
    else { tabela = utFinale; len = utFinaleLen; }
  } else if (bossId == 0) {
    if (faseMus == 0) { tabela = utHeartache; len = utHeartacheLen; }
    else { tabela = utFallenDown; len = utFallenDownLen; }
  }

  if (passo < 0 || passo >= len) passo = 0;
  uint16_t freq = pgm_read_word(&tabela[passo].freq);
  uint16_t dur  = pgm_read_word(&tabela[passo].dur);

  if (freq > 0) {
    tone(pinoBuzzer, freq, (dur > 20) ? (dur - 12) : dur);
  } else {
    noTone(pinoBuzzer);
  }

  passo = (passo + 1) % len;
  proxNota = agora + dur;
}


// =========================================================================
// DESENHO DOS 8 BOSSES DE UNDERTALE (14x12 px centralizado em x+dx, y)
// bossId: 0=Toriel, 1=Papyrus, 2=Undyne, 3=Mettaton, 4=Asgore, 5=OmegaFlowey, 6=Asriel, 7=Sans
// expr: 0=normal, 1=ataque/bravo, 2=dano/cansado, 3=feliz/sorriso, 4=glitch/pesadelo
// =========================================================================
void utDesenharBoss(int bossId, int x, int y, int expr, int dx) {
  int cx = x + dx + 7;
  int cy = y + 6;
  if (bossId == 0) { // Toriel
    display.drawRoundRect(cx - 5, cy - 5, 10, 10, 3, SSD1306_WHITE);
    display.fillRect(cx - 7, cy - 3, 2, 6, SSD1306_WHITE);
    display.fillRect(cx + 5, cy - 3, 2, 6, SSD1306_WHITE);
    display.drawPixel(cx - 2, cy - 1, SSD1306_WHITE);
    display.drawPixel(cx + 2, cy - 1, SSD1306_WHITE);
    if (expr == 3) display.drawFastHLine(cx - 2, cy + 2, 5, SSD1306_WHITE);
    else display.drawFastHLine(cx - 1, cy + 2, 3, SSD1306_WHITE);
  } else if (bossId == 1) { // Papyrus
    display.drawRect(cx - 4, cy - 6, 8, 7, SSD1306_WHITE);
    display.drawRect(cx - 3, cy + 1, 6, 4, SSD1306_WHITE);
    display.fillRect(cx - 3, cy - 4, 2, 2, SSD1306_WHITE);
    display.fillRect(cx + 1, cy - 4, 2, 2, SSD1306_WHITE);
    display.drawFastHLine(cx - 2, cy + 2, 5, SSD1306_WHITE);
  } else if (bossId == 2) { // Undyne
    display.drawCircle(cx, cy, 5, SSD1306_WHITE);
    display.drawLine(cx - 6, cy - 2, cx - 4, cy, SSD1306_WHITE);
    display.drawLine(cx + 6, cy - 2, cx + 4, cy, SSD1306_WHITE);
    display.fillRect(cx - 3, cy - 2, 3, 2, SSD1306_WHITE); // tapa-olho
    display.drawPixel(cx + 2, cy - 1, SSD1306_WHITE);
    display.drawFastHLine(cx - 2, cy + 2, 5, SSD1306_WHITE);
  } else if (bossId == 3) { // Mettaton EX
    display.drawRect(cx - 5, cy - 5, 10, 10, SSD1306_WHITE);
    display.drawLine(cx - 5, cy - 5, cx, cy, SSD1306_WHITE); // franja
    display.drawPixel(cx + 2, cy - 1, SSD1306_WHITE);
    display.drawFastHLine(cx - 2, cy + 3, 5, SSD1306_WHITE);
  } else if (bossId == 4) { // Asgore
    display.drawRoundRect(cx - 6, cy - 4, 12, 9, 2, SSD1306_WHITE);
    display.drawTriangle(cx - 4, cy - 4, cx - 2, cy - 7, cx, cy - 4, SSD1306_WHITE); // coroa
    display.drawTriangle(cx, cy - 4, cx + 2, cy - 7, cx + 4, cy - 4, SSD1306_WHITE);
    display.drawPixel(cx - 2, cy - 1, SSD1306_WHITE);
    display.drawPixel(cx + 2, cy - 1, SSD1306_WHITE);
    display.drawFastHLine(cx - 3, cy + 2, 7, SSD1306_WHITE);
  } else if (bossId == 5) { // Omega Flowey (TV)
    display.drawRect(cx - 7, cy - 5, 14, 10, SSD1306_WHITE);
    display.drawLine(cx - 3, cy - 5, cx - 5, cy - 7, SSD1306_WHITE);
    display.drawLine(cx + 3, cy - 5, cx + 5, cy - 7, SSD1306_WHITE);
    if (expr == 4) {
      display.drawLine(cx - 5, cy - 3, cx + 5, cy + 3, SSD1306_WHITE);
      display.drawLine(cx + 5, cy - 3, cx - 5, cy + 3, SSD1306_WHITE);
    } else {
      display.fillCircle(cx - 3, cy - 1, 1, SSD1306_WHITE);
      display.fillCircle(cx + 3, cy - 1, 1, SSD1306_WHITE);
      display.drawFastHLine(cx - 4, cy + 2, 9, SSD1306_WHITE);
    }
  } else if (bossId == 6) { // Asriel
    display.drawRoundRect(cx - 5, cy - 5, 10, 10, 3, SSD1306_WHITE);
    display.drawLine(cx - 5, cy - 5, cx - 7, cy - 7, SSD1306_WHITE); // chifres
    display.drawLine(cx + 5, cy - 5, cx + 7, cy - 7, SSD1306_WHITE);
    display.fillRect(cx - 3, cy - 2, 2, 3, SSD1306_WHITE);
    display.fillRect(cx + 1, cy - 2, 2, 3, SSD1306_WHITE);
    display.drawFastHLine(cx - 2, cy + 2, 5, SSD1306_WHITE);
  } else { // Sans (7)
    display.drawRoundRect(cx - 6, cy - 5, 12, 9, 3, SSD1306_WHITE);
    display.fillCircle(cx - 3, cy - 1, 1, SSD1306_WHITE);
    if (expr == 1) display.drawCircle(cx + 3, cy - 1, 2, SSD1306_WHITE); // olho brilhando
    else if (expr == 2) display.drawFastHLine(cx + 1, cy - 1, 4, SSD1306_WHITE); // cansado/dormindo
    else display.fillCircle(cx + 3, cy - 1, 1, SSD1306_WHITE);
    display.drawFastHLine(cx - 4, cy + 2, 9, SSD1306_WHITE);
    display.drawPixel(cx - 2, cy + 3, SSD1306_WHITE);
    display.drawPixel(cx, cy + 3, SSD1306_WHITE);
    display.drawPixel(cx + 2, cy + 3, SSD1306_WHITE);
  }
}

// =========================================================================
// BATALHA EXCLUSIVA: OMEGA FLOWEY (Tempo Real + Ataques Originais + 6 Almas!)
// =========================================================================
void jogarOmegaFlowey(int &musPasso, unsigned long &musProx) {
  const char* nomesAlmas[6] = {
    "ALMA 1: PACIENCIA",
    "ALMA 2: BRAVURA",
    "ALMA 3: INTEGRIDADE",
    "ALMA 4: PERSEVERANCA",
    "ALMA 5: BONDADE",
    "ALMA 6: JUSTICA"
  };

  int hp = 50, maxHp = 50;
  int bossHp = 1000, bossMaxHp = 1000;
  int almasAjudaram = 0;
  bool finale = false;
  int faseMus = 0;

  // Intro dramatica
  for (int k = 0; k < 10; k++) {
    display.clearDisplay();
    utDesenharBoss(5, 57, 6, (k % 2 == 0) ? 4 : 3, 0);
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    display.setCursor(16, 26); display.print(F("OMEGA FLOWEY:"));
    display.setCursor(6, 38); display.print(F("HAHAHA! SEU PESADELO!"));
    display.display();
    if (somLigado) tone(pinoBuzzer, 180 + (k % 3) * 90, 40);
    delay(110);
  }

  float sx = 64, sy = 44;
  unsigned long invulAte = 0;
  unsigned long proxAlma = millis() + 6500UL;
  unsigned long ultAtaque = millis();
  unsigned long ultFightBtn = millis() + 3500UL;
  bool fightBtnAtivo = false;
  int fightBtnX = 52, fightBtnY = 48;
  unsigned long fightBtnAte = 0;

  // Laser gigante da boca
  bool laserAviso = false, laserAtivo = false;
  unsigned long laserTimer = 0;

  // Cipo (Vine)
  bool cipoAviso = false, cipoAtivo = false;
  int cipoY = 36;
  unsigned long cipoTimer = 0;

  struct ProjOF { float x, y, vx, vy; uint8_t tipo; bool ativo; }; // 0=pellet, 1=bomba, 2=cura, 3=bala rapida
  ProjOF p[14];
  for (int i = 0; i < 14; i++) p[i].ativo = false;

  int atkTipo = 0;
  unsigned long proxTrocaAtk = millis() + 3200UL;

  while (true) {
    processarControleP2();
    utAtualizarMusica(5, faseMus, musPasso, musProx);
    unsigned long agora = millis();
    if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

    // --- ENTRAR NA FASE DE UMA DAS 6 ALMAS HUMANAS ---
    if (!finale && almasAjudaram < 6 && agora >= proxAlma) {
      // Estatica de TV na transicao!
      for (int k = 0; k < 8; k++) {
        display.clearDisplay();
        utDesenharBoss(5, 57, 6, 4, (k % 2 == 0) ? -2 : 2);
        display.setCursor(10, 30); display.print(nomesAlmas[almasAjudaram]);
        display.display();
        if (somLigado) tone(pinoBuzzer, 120 + random(0, 400), 30);
        delay(80);
      }

      // Mini-fase da Alma: desvie dos ataques dela e toque no botao [ACT] para pedir ajuda!
      float asx = 64, asy = 48;
      int actX = random(20, 90), actY = 34;
      bool pediuAjuda = false;
      unsigned long fimAlma = millis() + 5500UL;
      unsigned long spawnAlma = 0;
      for (int i = 0; i < 14; i++) p[i].ativo = false;

      while (millis() < fimAlma) {
        processarControleP2();
        utAtualizarMusica(5, 0, musPasso, musProx);
        unsigned long ag = millis();
        if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

        int d = lerDirecaoJoystick();
        if (d == 3 || p2Esq) asx -= 2.4f;
        if (d == 1 || p2Dir) asx += 2.4f;
        if (d == 0 || p2Cima) asy -= 2.4f;
        if (d == 2 || p2Baixo) asy += 2.4f;
        asx = constrain(asx, 12.0f, 116.0f);
        asy = constrain(asy, 16.0f, 58.0f);

        // Tocar no botao [ACT] (ou apertar A perto dele) chama a Alma!
        if (!pediuAjuda && abs((int)asx - (actX + 12)) < 14 && abs((int)asy - (actY + 5)) < 10) {
          pediuAjuda = true;
          tocarSom(pinoBuzzer, 1175, 90);
          fimAlma = ag + 2200UL; // 2.2s de itens verdes de cura!
          for (int i = 0; i < 14; i++) p[i].ativo = false;
        }

        if (ag - spawnAlma > (pediuAjuda ? 240UL : 360UL)) {
          spawnAlma = ag;
          for (int i = 0; i < 14; i++) {
            if (!p[i].ativo) {
              p[i].ativo = true;
              p[i].tipo = pediuAjuda ? 2 : 0; // 2 = cura verde!
              if (almasAjudaram == 0) { // Paciencia: facas girando dos lados
                p[i].x = (i % 2 == 0) ? 10 : 118; p[i].y = random(18, 56);
                p[i].vx = (i % 2 == 0) ? 2.2f : -2.2f; p[i].vy = 0;
              } else if (almasAjudaram == 1) { // Bravura: luvas em circulo
                float ang = (ag % 360) * 0.0174f;
                p[i].x = 64 + cosf(ang) * 44; p[i].y = 38 + sinf(ang) * 20;
                p[i].vx = -cosf(ang) * 1.6f; p[i].vy = -sinf(ang) * 1.2f;
              } else { // Integridade/Perseveranca/Bondade/Justica
                p[i].x = random(14, 114); p[i].y = 14;
                p[i].vx = random(-10, 11) * 0.1f; p[i].vy = 1.9f;
              }
              break;
            }
          }
        }

        for (int i = 0; i < 14; i++) {
          if (!p[i].ativo) continue;
          p[i].x += p[i].vx; p[i].y += p[i].vy;
          if (p[i].x < 6 || p[i].x > 122 || p[i].y < 12 || p[i].y > 62) { p[i].ativo = false; continue; }
          if (abs(p[i].x - asx) < 4 && abs(p[i].y - asy) < 4) {
            p[i].ativo = false;
            if (p[i].tipo == 2) {
              hp = min(maxHp, hp + 6);
              tocarSom(pinoBuzzer, 1320, 25);
            } else if (ag >= invulAte) {
              hp = max(1, hp - 3); // Nas fases das almas dificilmente morre direto
              invulAte = ag + 550UL;
              tocarSom(pinoBuzzer, 160, 45);
            }
          }
        }

        display.clearDisplay();
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0); display.print(nomesAlmas[almasAjudaram]);
        display.drawRect(8, 12, 112, 50, SSD1306_WHITE);

        if (!pediuAjuda) {
          display.fillRect(actX, actY, 26, 11, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
          display.setCursor(actX + 4, actY + 2); display.print(F("ACT"));
          display.setTextColor(SSD1306_WHITE);
        } else {
          display.setCursor(22, 16); display.print(F("ALMA TE CURANDO!"));
        }

        for (int i = 0; i < 14; i++) {
          if (!p[i].ativo) continue;
          if (p[i].tipo == 2) display.drawCircle((int)p[i].x, (int)p[i].y, 3, SSD1306_WHITE);
          else display.fillRect((int)p[i].x - 1, (int)p[i].y - 1, 3, 3, SSD1306_WHITE);
        }
        display.fillRect((int)asx - 1, (int)asy - 1, 3, 3, SSD1306_WHITE);
        display.display();
        esperarFrameMillis(28);
      }

      almasAjudaram++;
      proxAlma = millis() + 6500UL;
      for (int i = 0; i < 14; i++) p[i].ativo = false;

      // SE TODAS AS 6 ALMAS AJUDARAM -> REVOLTA E FINALE!
      if (almasAjudaram >= 6 && !finale) {
        finale = true;
        faseMus = 1; // FINALE!
        musPasso = 0;
        for (int k = 0; k < 16; k++) {
          display.clearDisplay();
          utDesenharBoss(5, 57, 4, (k % 3 == 0) ? 4 : 2, (k % 2 == 0) ? -2 : 2);
          display.setCursor(4, 22);
          if (k < 6) display.print(F("LOAD SAVE... FALHOU!"));
          else display.print(F("6 ALMAS SE REVOLTARAM!"));
          display.setCursor(16, 36); display.print(F("DEFESA CAIU PRA 0!"));
          // 6 Almas girando ao redor
          for (int a = 0; a < 6; a++) {
            float ang = a * 1.047f + k * 0.35f;
            display.drawCircle(64 + (int)(cosf(ang) * 28), 48 + (int)(sinf(ang) * 10), 2, SSD1306_WHITE);
          }
          display.display();
          if (somLigado) tone(pinoBuzzer, 240 + k * 65, 50);
          delay(110);
        }
        hp = maxHp;
      }
      continue;
    }

    // --- MOVIMENTO DA ALMA ---
    int d = lerDirecaoJoystick();
    if (d == 3 || p2Esq) sx -= 2.4f;
    if (d == 1 || p2Dir) sx += 2.4f;
    if (d == 0 || p2Cima) sy -= 2.4f;
    if (d == 2 || p2Baixo) sy += 2.4f;
    sx = constrain(sx, 6.0f, 121.0f);
    sy = constrain(sy, 18.0f, 60.0f);

    // --- BOTAO [FIGHT] APARECE NA TELA EM TEMPO REAL ---
    if (!fightBtnAtivo && agora >= ultFightBtn) {
      fightBtnAtivo = true;
      fightBtnX = random(14, 86);
      fightBtnY = random(38, 50);
      fightBtnAte = agora + (finale ? 4500UL : 2600UL);
    }
    if (fightBtnAtivo && agora > fightBtnAte) {
      fightBtnAtivo = false;
      ultFightBtn = agora + (finale ? 900UL : 3200UL);
    }
    // Tocar no [FIGHT] ataca o Omega Flowey!
    if (fightBtnAtivo && abs((int)sx - (fightBtnX + 16)) < 16 && abs((int)sy - (fightBtnY + 5)) < 9) {
      fightBtnAtivo = false;
      ultFightBtn = agora + (finale ? 800UL : 3200UL);
      int dano = finale ? random(65, 95) : random(4, 9);
      bossHp -= dano;
      tocarSom(pinoBuzzer, finale ? 1100 : 260, 75);
      if (bossHp <= 0) {
        noTone(pinoBuzzer);
        for (int k = 0; k < 12; k++) {
          display.clearDisplay();
          utDesenharBoss(5, 57, 6, 4, (k % 2 == 0) ? -3 : 3);
          display.setCursor(16, 30); display.print(F("OMEGA FLOWEY CAIU!"));
          display.display();
          if (somLigado) tone(pinoBuzzer, 900 - k * 60, 50);
          delay(100);
        }
        darCoins(150, "OMEGA FLOWEY DERROTADO!");
        return;
      }
    }

    // --- ATAQUES ORIGINAIS DO OMEGA FLOWEY ---
    if (agora >= proxTrocaAtk) {
      proxTrocaAtk = agora + 3200UL;
      atkTipo = (atkTipo + 1) % 5; // 0=Pellets X, 1=Finger Guns, 2=Bombas, 3=Cipos, 4=Laser Boca
      if (atkTipo == 4) { laserAviso = true; laserAtivo = false; laserTimer = agora + 900UL; }
      if (atkTipo == 3) { cipoAviso = true; cipoAtivo = false; cipoY = (int)sy; cipoTimer = agora + 750UL; }
    }

    if (laserAviso && agora >= laserTimer) { laserAviso = false; laserAtivo = true; laserTimer = agora + 1000UL; tocarSom(pinoBuzzer, 160, 200); }
    if (laserAtivo && agora >= laserTimer) laserAtivo = false;

    if (cipoAviso && agora >= cipoTimer) { cipoAviso = false; cipoAtivo = true; cipoTimer = agora + 500UL; tocarSom(pinoBuzzer, 480, 70); }
    if (cipoAtivo && agora >= cipoTimer) cipoAtivo = false;

    if (agora - ultAtaque > (finale ? 340UL : 420UL)) {
      ultAtaque = agora;
      for (int i = 0; i < 14; i++) {
        if (!p[i].ativo) {
          p[i].ativo = true;
          if (finale && random(0, 5) == 0) {
            // No Finale, as Almas mandam coracoes de cura!
            p[i].tipo = 2; p[i].x = random(10, 118); p[i].y = 18; p[i].vx = 0; p[i].vy = 1.6f;
          } else if (atkTipo == 0) {
            // X-Pellets saindo dos cantos
            p[i].tipo = 0;
            bool esq = (random(0, 2) == 0);
            p[i].x = esq ? 8 : 120; p[i].y = 18;
            p[i].vx = esq ? 2.1f : -2.1f; p[i].vy = 1.6f;
          } else if (atkTipo == 1) {
            // Finger Guns mirados na alma
            p[i].tipo = 3;
            p[i].x = (random(0, 2) == 0) ? 18 : 110; p[i].y = 18;
            float dx = sx - p[i].x, dy = sy - p[i].y;
            float len = max(1.0f, sqrtf(dx * dx + dy * dy));
            p[i].vx = (dx / len) * 2.6f; p[i].vy = (dy / len) * 2.6f;
          } else {
            // Bombas caindo do topo
            p[i].tipo = 1;
            p[i].x = random(10, 118); p[i].y = 16; p[i].vx = 0; p[i].vy = 2.1f;
          }
          break;
        }
      }
    }

    // Colisao Laser gigante da boca
    if (laserAtivo && sx > 44 && sx < 84 && agora >= invulAte) {
      hp -= 6; invulAte = agora + 550UL; tocarSom(pinoBuzzer, 130, 80);
    }
    // Colisao Cipo
    if (cipoAtivo && abs((int)sy - cipoY) < 6 && agora >= invulAte) {
      hp -= 5; invulAte = agora + 550UL; tocarSom(pinoBuzzer, 150, 70);
    }

    // Atualiza projeteis
    for (int i = 0; i < 14; i++) {
      if (!p[i].ativo) continue;
      p[i].x += p[i].vx; p[i].y += p[i].vy;
      if (p[i].x < 2 || p[i].x > 126 || p[i].y < 14 || p[i].y > 63) { p[i].ativo = false; continue; }
      if (abs(p[i].x - sx) < 4 && abs(p[i].y - sy) < 4) {
        p[i].ativo = false;
        if (p[i].tipo == 2) {
          hp = min(maxHp, hp + 8);
          tocarSom(pinoBuzzer, 1320, 30);
        } else if (agora >= invulAte) {
          hp -= (p[i].tipo == 1) ? 5 : 4;
          invulAte = agora + 550UL;
          tocarSom(pinoBuzzer, 150, 55);
        }
      }
    }

    if (hp <= 0) {
      noTone(pinoBuzzer);
      display.clearDisplay();
      utDesenharBoss(5, 57, 6, 3, 0);
      display.setCursor(16, 28); display.print(F("HAHAHA! GAME OVER!"));
      display.display();
      delay(1000);
      darCoins(20 + almasAjudaram * 10, "FLOWEY VENCEU!");
      return;
    }

    // --- DESENHA TELA OMEGA FLOWEY ---
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    int exprF = finale ? 2 : (laserAtivo ? 1 : (((agora / 700) % 3 == 0) ? 3 : 0));
    utDesenharBoss(5, 57, 2, exprF, 0);

    // HUD: HP + Almas ou barra de vida no Finale
    display.setCursor(0, 0); display.print(F("HP:")); display.print(hp);
    if (!finale) {
      display.setCursor(86, 0); display.print(F("ALM:")); display.print(almasAjudaram); display.print(F("/6"));
    } else {
      display.drawRect(82, 1, 44, 6, SSD1306_WHITE);
      display.fillRect(83, 2, max(0, (bossHp * 42) / bossMaxHp), 4, SSD1306_WHITE);
    }

    // Laser da boca
    if (laserAviso) {
      display.drawFastVLine(46, 15, 48, SSD1306_WHITE);
      display.drawFastVLine(82, 15, 48, SSD1306_WHITE);
      display.setCursor(61, 24); display.print(F("!"));
    } else if (laserAtivo) {
      display.fillRect(46, 15, 36, 48, SSD1306_WHITE);
    }

    // Cipo (Vine)
    if (cipoAviso) {
      display.drawFastHLine(0, cipoY, 128, SSD1306_WHITE);
      display.setCursor(4, cipoY - 4); display.print(F("!"));
    } else if (cipoAtivo) {
      display.fillRect(0, cipoY - 3, 128, 6, SSD1306_WHITE);
    }

    // Botao [FIGHT] na tela
    if (fightBtnAtivo) {
      display.fillRect(fightBtnX, fightBtnY, 34, 11, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      display.setCursor(fightBtnX + 2, fightBtnY + 2); display.print(F("FIGHT"));
      display.setTextColor(SSD1306_WHITE);
    }

    // Projeteis
    for (int i = 0; i < 14; i++) {
      if (!p[i].ativo) continue;
      if (p[i].tipo == 2) display.drawCircle((int)p[i].x, (int)p[i].y, 3, SSD1306_WHITE);
      else if (p[i].tipo == 1) display.fillCircle((int)p[i].x, (int)p[i].y, 3, SSD1306_WHITE);
      else display.fillRect((int)p[i].x - 1, (int)p[i].y - 1, 3, 3, SSD1306_WHITE);
    }

    // Alma
    if (agora >= invulAte || ((agora / 70) & 1)) {
      display.fillRect((int)sx - 1, (int)sy - 1, 3, 3, SSD1306_WHITE);
    }
    display.display();
    esperarFrameMillis(28);
  }
}

// =========================================================================
// BATALHA EXCLUSIVA: SANS (Fase 1 + Armadilha Spare + Fase 2 + Sans Dormindo!)
// =========================================================================
void jogarSansOriginal(int &musPasso, unsigned long &musProx) {
  int hp = 92, maxHp = 92; // LV 19 = 92 HP igual ao original!
  int itensRestantes = 5;
  int ataquesFeitos = 0; // 0..5 = Fase 1, 6 = Armadilha Spare, 7..11 = Fase 2, 12 = Dormindo!
  bool fase2 = false;
  String msgSans = "esta um belo dia la fora...";

  // --- ATAQUE INICIAL DO SANS (Antes mesmo do seu primeiro turno!) ---
  display.clearDisplay();
  utDesenharBoss(7, 57, 6, 1, 0);
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(4, 24); display.print(F("Sans: voce vai passar"));
  display.setCursor(16, 36); display.print(F("por um MAU TEMPO!"));
  display.display();
  tocarSom(pinoBuzzer, 220, 150);
  delay(1100);

  while (true) {
    // --- PARTE FINAL: SANS DORMINDO! (Depois do Ataque Especial!) ---
    if (ataquesFeitos >= 12) {
      display.clearDisplay();
      utDesenharBoss(7, 57, 6, 2, 0);
      display.setCursor(4, 24); display.print(F("Sans: meu ataque esp."));
      display.setCursor(16, 36); display.print(F("e... NADA! (espere)"));
      display.display();
      delay(1500);

      // Espera o Sans pegar no sono, depois o jogador empurra a caixa pra esquerda ate [FIGHT]!
      float boxX = 36;
      float sx = boxX + 28, sy = 36;
      unsigned long inicioEspera = millis();
      bool dormiu = false;

      while (true) {
        processarControleP2();
        if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }
        unsigned long ag = millis();
        if (ag - inicioEspera > 2600UL) dormiu = true;

        int d = lerDirecaoJoystick();
        if (d == 3 || p2Esq) {
          sx -= 2.0f;
          if (dormiu && sx < boxX + 4 && boxX > 4) boxX -= 1.2f; // Empurra a caixa ate o FIGHT!
        }
        if (d == 1 || p2Dir) sx += 2.0f;
        if (d == 0 || p2Cima) sy -= 2.0f;
        if (d == 2 || p2Baixo) sy += 2.0f;
        sx = constrain(sx, boxX + 3.0f, boxX + 53.0f);
        sy = constrain(sy, 22.0f, 52.0f);

        // Chegou no botao FIGHT enquanto Sans dorme!
        if (dormiu && boxX <= 12 && (botaoAPressionado() || p2BotaoA || botao8Pressionado())) {
          while (botaoAPressionado() || p2BotaoA || botao8Pressionado()) delay(10);
          // 1o Corte: Sans ACORDA e desvia!
          tocarSom(pinoBuzzer, 950, 90);
          for (int f = 0; f < 10; f++) {
            display.clearDisplay();
            utDesenharBoss(7, 57, 6, 0, (f < 5) ? f * 3 : (10 - f) * 3);
            display.setCursor(48, 28); display.print(F("MISS!"));
            display.setCursor(6, 44); display.print(F("heh, achou que eu..."));
            display.display();
            delay(85);
          }
          // 2o Corte AUTOMATICO acerta o Sans! (9999999!)
          tocarSom(pinoBuzzer, 140, 260);
          for (int f = 0; f < 12; f++) {
            display.clearDisplay();
            utDesenharBoss(7, 57, 6, 2, (f % 2 == 0) ? -3 : 3);
            display.drawLine(48, 4, 80, 20, SSD1306_WHITE);
            display.setCursor(34, 30); display.print(F("9999999!"));
            display.setCursor(16, 46); display.print(F("...eu vou pro Grillby"));
            display.display();
            delay(110);
          }
          noTone(pinoBuzzer);
          darCoins(200, "VOCE DERROTOU O SANS!");
          return;
        }

        display.clearDisplay();
        display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
        utDesenharBoss(7, 57, 2, 2, 0);
        if (dormiu) {
          display.setCursor(74, 2 + ((ag / 300) % 2)); display.print(F("Zzz"));
        }
        display.drawRect((int)boxX, 18, 56, 36, SSD1306_WHITE);
        display.fillRect((int)sx - 1, (int)sy - 1, 3, 3, SSD1306_WHITE);

        // Botao FIGHT no canto inferior esquerdo
        display.drawRect(2, 55, 34, 9, SSD1306_WHITE);
        display.setCursor(4, 56); display.print(F("FIGHT"));
        if (dormiu && boxX <= 12) {
          display.setCursor(42, 56); display.print(F("[A] ATACAR!"));
        } else if (dormiu) {
          display.setCursor(42, 56); display.print(F("<-Empurre!"));
        } else {
          display.setCursor(42, 56); display.print(F("Espere..."));
        }
        display.display();
        esperarFrameMillis(28);
      }
    }

    // --- MENU DO JOGADOR (FIGHT / ACT / ITEM / MERCY) ---
    bool ofertaSpare = (ataquesFeitos == 6 && !fase2);
    int menuSel = 0;
    while (true) {
      processarControleP2();
      utAtualizarMusica(7, 0, musPasso, musProx);
      if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      if (d == 1 || p2Dir) { menuSel = (menuSel + 1) % 4; tocarSom(pinoBuzzer, 620, 15); esperarVoltarAoCentro(); }
      if (d == 3 || p2Esq) { menuSel = (menuSel + 3) % 4; tocarSom(pinoBuzzer, 540, 15); esperarVoltarAoCentro(); }

      if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
        while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
          processarControleP2(); utAtualizarMusica(7, 0, musPasso, musProx); delay(10);
        }
        tocarSom(pinoBuzzer, 880, 30);
        break;
      }

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      utDesenharBoss(7, 57, 2, (ataquesFeitos >= 6) ? 2 : 0, 0);
      display.setCursor(0, 0); display.print(F("HP:")); display.print(hp);
      display.setCursor(82, 0); display.print(fase2 ? F("FASE 2") : F("FASE 1"));

      display.drawRect(2, 16, 124, 24, SSD1306_WHITE);
      display.setCursor(6, 19);
      if (ofertaSpare) display.print(F("Sans: estou cansado..."));
      else display.print(msgSans);
      display.setCursor(6, 30);
      if (ofertaSpare) display.print(F("Quer me POUPAR? (MRC)"));
      else { display.print(F("Ataques: ")); display.print(ataquesFeitos); display.print(F("/12")); }

      const char* botoes[4] = {"FIG", "ACT", "ITM", "MRC"};
      for (int i = 0; i < 4; i++) {
        int bx = 2 + i * 31;
        if (menuSel == i) {
          display.fillRect(bx, 46, 29, 14, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.drawRect(bx, 46, 29, 14, SSD1306_WHITE);
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(bx + 5, 49); display.print(botoes[i]);
      }
      display.setTextColor(SSD1306_WHITE);
      display.display();
      delay(20);
    }

    // --- RESOLVER ACAO ---
    if (menuSel == 0) { // FIGHT -> Sans desvia (MISS!) e avanca a luta!
      ataquesFeitos++;
      if (ofertaSpare) {
        fase2 = true;
        msgSans = "ok... FASE 2 COMECA!";
      } else if (ataquesFeitos == 11) {
        msgSans = "Prepare-se: ATAQUE ESP!";
      } else {
        msgSans = "Sans desviou de novo!";
      }
      tocarSom(pinoBuzzer, 950, 80);
      for (int f = 0; f < 8; f++) {
        display.clearDisplay();
        utDesenharBoss(7, 57, 4, (ataquesFeitos >= 6) ? 2 : 0, (f < 4) ? f * 4 : (8 - f) * 4);
        display.setCursor(48, 30); display.print(F("MISS!"));
        display.display();
        delay(45);
      }
      if (ataquesFeitos >= 12) continue; // Vai direto pro Sans dormindo!
    } else if (menuSel == 1) { // ACT
      msgSans = "ATK 1 DEF 1 - Mais facil";
    } else if (menuSel == 2) { // ITEM
      if (itensRestantes > 0) {
        itensRestantes--;
        hp = min(maxHp, hp + 45);
        tocarSom(pinoBuzzer, 1175, 90);
        msgSans = "Comeu Torta! +45 HP";
      } else {
        msgSans = "Acabaram os itens!";
      }
    } else { // MERCY
      if (ofertaSpare) {
        // ARMADILHA ORIGINAL: GET DUNKED ON!
        noTone(pinoBuzzer);
        display.clearDisplay();
        utDesenharBoss(7, 57, 4, 1, 0);
        display.setCursor(18, 28); display.print(F("GET DUNKED ON!!!"));
        display.setCursor(6, 42); display.print(F("nunca confie no Sans!"));
        display.display();
        tocarSom(pinoBuzzer, 140, 300);
        delay(1500);
        darCoins(25, "GET DUNKED ON!");
        return;
      } else {
        msgSans = "Sans nao quer conversar.";
      }
    }

    // --- TURNO DO SANS (FASE 1 vs FASE 2 com Blackout + Gaster Blasters!) ---
    const int bx = 24, by = 18, bw = 80, bh = 38;
    float sx = bx + bw / 2.0f, sy = by + bh - 6, svy = 0;
    bool azul = (ataquesFeitos % 2 == 0);

    struct ProjS { float x, y, vx, vy; uint8_t tipo; bool ativo; }; // 0=osso chao, 1=osso teto
    ProjS p[10];
    for (int i = 0; i < 10; i++) p[i].ativo = false;

    bool blasterAviso = false, blasterAtivo = false;
    int blasterY = 34;
    unsigned long blasterTimer = millis() + (fase2 ? 900UL : 1400UL);
    unsigned long fimTurno = millis() + (ataquesFeitos == 11 ? 6500UL : (fase2 ? 5000UL : 4200UL));
    unsigned long ultSpawn = 0, invulAte = 0;
    unsigned long proxBlackout = fase2 ? (millis() + 1800UL) : (millis() + 99999UL);

    while (millis() < fimTurno) {
      processarControleP2();
      utAtualizarMusica(7, 0, musPasso, musProx);
      unsigned long ag = millis();
      if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

      // FASE 2: Piscada preta instantanea trocando o ataque (igual ao original!)
      if (fase2 && ag >= proxBlackout) {
        proxBlackout = ag + 1900UL;
        display.clearDisplay(); display.display();
        tocarSom(pinoBuzzer, 110, 40);
        delay(120);
        azul = !azul;
        for (int i = 0; i < 10; i++) p[i].ativo = false;
      }

      int d = lerDirecaoJoystick();
      if (azul) {
        if (d == 3 || p2Esq) sx -= 2.4f;
        if (d == 1 || p2Dir) sx += 2.4f;
        if ((d == 0 || p2Cima || botaoAPressionado() || p2BotaoA) && sy >= by + bh - 6) {
          svy = -4.3f; tocarSom(pinoBuzzer, 520, 15);
        }
        svy += 0.35f; sy += svy;
        if (sy > by + bh - 5) { sy = by + bh - 5; svy = 0; }
        if (sy < by + 3) { sy = by + 3; svy = 0; }
      } else {
        if (d == 3 || p2Esq) sx -= 2.5f;
        if (d == 1 || p2Dir) sx += 2.5f;
        if (d == 0 || p2Cima) sy -= 2.5f;
        if (d == 2 || p2Baixo) sy += 2.5f;
      }
      sx = constrain(sx, (float)(bx + 3), (float)(bx + bw - 5));
      sy = constrain(sy, (float)(by + 3), (float)(by + bh - 5));

      // Gaster Blaster
      if (!blasterAviso && !blasterAtivo && ag >= blasterTimer) {
        blasterAviso = true; blasterY = (int)sy; blasterTimer = ag + (fase2 ? 550UL : 750UL);
        tocarSom(pinoBuzzer, 880, 40);
      } else if (blasterAviso && ag >= blasterTimer) {
        blasterAviso = false; blasterAtivo = true; blasterTimer = ag + 420UL;
        tocarSom(pinoBuzzer, 180, 160);
      } else if (blasterAtivo && ag >= blasterTimer) {
        blasterAtivo = false; blasterTimer = ag + (fase2 ? 1100UL : 1600UL);
      }

      if (ag - ultSpawn > (fase2 ? 380UL : 480UL)) {
        ultSpawn = ag;
        for (int i = 0; i < 10; i++) {
          if (!p[i].ativo) {
            p[i].ativo = true; p[i].tipo = 0;
            bool daDir = (random(0, 2) == 0);
            p[i].x = daDir ? (bx + bw - 3) : (bx + 2);
            p[i].y = by + bh - random(9, 16);
            p[i].vx = daDir ? (fase2 ? -2.6f : -2.1f) : (fase2 ? 2.6f : 2.1f);
            p[i].vy = 0;
            break;
          }
        }
      }

      if (blasterAtivo && abs((int)sy - blasterY) < 6 && ag >= invulAte) {
        hp -= 6; invulAte = ag + 220UL; tocarSom(pinoBuzzer, 150, 40);
      }

      for (int i = 0; i < 10; i++) {
        if (!p[i].ativo) continue;
        p[i].x += p[i].vx;
        if (p[i].x < bx || p[i].x > bx + bw - 2) { p[i].ativo = false; continue; }
        if (abs(p[i].x - sx) < 4 && sy + 3 > p[i].y && ag >= invulAte) {
          hp -= 4; invulAte = ag + 200UL; tocarSom(pinoBuzzer, 160, 35);
        }
      }

      if (hp <= 0) {
        noTone(pinoBuzzer);
        darCoins(20 + ataquesFeitos * 8, "SANS TE DERROTOU!");
        return;
      }

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      utDesenharBoss(7, 57, 2, 1, 0);
      display.setCursor(0, 0); display.print(F("HP:")); display.print(hp);
      display.drawRect(bx, by, bw, bh, SSD1306_WHITE);

      if (blasterAviso) {
        display.drawFastHLine(bx + 1, blasterY, bw - 2, SSD1306_WHITE);
        display.drawCircle(bx - 6, blasterY, 4, SSD1306_WHITE); // Cabeca do Gaster Blaster
      } else if (blasterAtivo) {
        display.fillRect(bx + 1, blasterY - 4, bw - 2, 9, SSD1306_WHITE);
        display.fillCircle(bx - 6, blasterY, 4, SSD1306_WHITE);
      }

      for (int i = 0; i < 10; i++) {
        if (!p[i].ativo) continue;
        display.fillRect((int)p[i].x, (int)p[i].y, 3, (by + bh - 1) - (int)p[i].y, SSD1306_WHITE);
      }
      if (ag >= invulAte || ((ag / 60) & 1)) display.fillRect((int)sx - 1, (int)sy - 1, 3, 3, SSD1306_WHITE);
      display.display();
      esperarFrameMillis(26);
    }
  }
}

// =========================================================================
// JOGO 31 (ACAO): UNDERTALE BOSSES (8 BOSSES COMPLETOS E EQUILIBRADOS!)
// =========================================================================
void jogarSansBoss() {
  pararMusicaFundo();

  const char* nomesBoss[8] = {
    "1. Toriel",
    "2. Papyrus",
    "3. Undyne",
    "4. Mettaton EX",
    "5. Asgore",
    "6. Omega Flowey",
    "7. Asriel",
    "8. Sans"
  };
  const char* frasesAct[8] = {
    "Conversou c/ Toriel!",
    "Elogiou o espaguete!",
    "Desafiou a Undyne!",
    "Pose! +2500 Audiencia!",
    "Falou com Asgore...",
    "",
    "SALVOU um amigo!",
    ""
  };
  // HPs bem maiores para nenhum boss morrer em 2 ataques!
  const int bossMaxHpTab[8] = {260, 340, 440, 460, 620, 1000, 9999, 1};
  const int actNecesTab[8]  = {5,   4,   5,   4,   99,  6,    6,    99};

  // 1. Menu de selecao de Boss (com Once Upon a Time de fundo!)
  int bossSel = 5;
  int topScroll = 2;
  int menuMusPasso = 0;
  unsigned long menuMusProx = millis();
  while (true) {
    processarControleP2();
    utAtualizarMusica(8, 0, menuMusPasso, menuMusProx);
    if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }
    int d = lerDirecaoJoystick();
    if (d == 0 || p2Cima) { bossSel = (bossSel + 7) % 8; tocarSom(pinoBuzzer, 620, 20); esperarVoltarAoCentro(); delay(120); }
    if (d == 2 || p2Baixo) { bossSel = (bossSel + 1) % 8; tocarSom(pinoBuzzer, 560, 20); esperarVoltarAoCentro(); delay(120); }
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
    delay(20);
  }

  int musPasso = 0;
  unsigned long musProx = millis();

  // Bosses com lutas 100% exclusivas!
  if (bossSel == 5) { jogarOmegaFlowey(musPasso, musProx); return; }
  if (bossSel == 7) { jogarSansOriginal(musPasso, musProx); return; }

  // 2. Batalha para os outros 6 Bosses (Toriel, Papyrus, Undyne, Mettaton EX, Asgore, Asriel)
  int hp = 20, maxHp = 20;
  int bossMaxHp = bossMaxHpTab[bossSel];
  int bossHp = bossMaxHp;
  int itensRestantes = 4;
  int actFeitos = 0;
  int turno = 0;
  int faseMus = 0, faseMusAnt = -1;
  String msgTopo = "";

  if (bossSel == 4) {
    display.clearDisplay();
    utDesenharBoss(4, 57, 6, 1, 0);
    display.setCursor(10, 26); display.print(F("ASGORE QUEBROU O"));
    display.setCursor(24, 38); display.print(F("BOTAO MERCY!"));
    display.display();
    tocarSom(pinoBuzzer, 160, 250);
    delay(1100);
  }

  while (true) {
    if (bossSel == 0) faseMus = (actFeitos >= 5) ? 1 : 0;
    else if (bossSel == 1) faseMus = (turno >= 1) ? 1 : 0;
    else if (bossSel == 2) faseMus = (bossHp <= bossMaxHp / 2) ? 1 : 0;
    else if (bossSel == 3) {
      if (bossHp <= bossMaxHp / 2 && actFeitos == 0) faseMus = 2;
      else if (turno >= 1) faseMus = 1;
      else faseMus = 0;
    } else if (bossSel == 4) faseMus = (turno >= 1) ? 1 : 0;
    else if (bossSel == 6) {
      if (actFeitos >= 6) faseMus = 2;
      else if (turno >= 3 || actFeitos >= 3) faseMus = 1;
      else faseMus = 0;
    }

    if (faseMus != faseMusAnt) { faseMusAnt = faseMus; musPasso = 0; }
    bool podePoupar = (actFeitos >= actNecesTab[bossSel]);

    // --- MENU DO JOGADOR ---
    int menuSel = 0;
    while (true) {
      processarControleP2();
      utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
      if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      if (d == 1 || p2Dir) { menuSel = (menuSel + 1) % 4; tocarSom(pinoBuzzer, 620, 15); esperarVoltarAoCentro(); }
      if (d == 3 || p2Esq) { menuSel = (menuSel + 3) % 4; tocarSom(pinoBuzzer, 540, 15); esperarVoltarAoCentro(); }

      if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
        while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
          processarControleP2(); utAtualizarMusica(bossSel, faseMus, musPasso, musProx); delay(10);
        }
        if (menuSel == 3 && bossSel == 4) {
          tocarSom(pinoBuzzer, 140, 120); msgTopo = "MERCY QUEBRADO!"; continue;
        }
        tocarSom(pinoBuzzer, 880, 30);
        break;
      }

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      utDesenharBoss(bossSel, 57, 2, podePoupar ? 3 : 0, 0);

      display.setCursor(0, 0); display.print(F("HP:")); display.print(hp);
      if (bossSel == 3) {
        display.setCursor(74, 0); display.print(F("AUD:")); display.print(actFeitos * 2500);
      } else if (bossSel == 6) {
        display.setCursor(78, 0); display.print(F("SLV:")); display.print(actFeitos); display.print(F("/6"));
      } else {
        display.setCursor(78, 0); display.print(F("B:")); display.print(bossHp);
      }

      display.drawRect(2, 16, 124, 24, SSD1306_WHITE);
      display.setCursor(6, 19);
      if (msgTopo.length() > 0) display.print(msgTopo);
      else if (podePoupar) display.print(F("* Pode ser POUPADO!"));
      else display.print(nomesBoss[bossSel]);

      display.setCursor(6, 30);
      if (bossSel == 6) display.print(F("Use ACT p/ SALVAR!"));
      else if (bossSel == 2) display.print(F("Alma Verde: Escudo!"));
      else if (bossSel == 1) display.print(F("Alma Azul: Pule ossos"));
      else if (bossSel == 3) display.print(F("Alma Amarela: Atire!"));
      else if (bossSel == 4) display.print(F("Laranja=Mover Azul=Par"));
      else display.print(F("Escolha sua acao:"));

      const char* botoes[4] = {"FIG", "ACT", "ITM", (bossSel == 4) ? "XXX" : "MRC"};
      for (int i = 0; i < 4; i++) {
        int bx = 2 + i * 31;
        if (menuSel == i) {
          display.fillRect(bx, 46, 29, 14, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.drawRect(bx, 46, 29, 14, SSD1306_WHITE);
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(bx + 5, 49); display.print(botoes[i]);
      }
      display.setTextColor(SSD1306_WHITE);
      display.display();
      delay(20);
    }

    msgTopo = "";

    // --- RESOLVER ACAO ---
    if (menuSel == 0) { // FIGHT
      int barX = 8, dirBar = 5;
      while (true) {
        processarControleP2();
        utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
        barX += dirBar;
        if (barX >= 118 || barX <= 8) dirBar = -dirBar;
        if (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) {
          while (botaoAPressionado() || p2BotaoA || botao8Pressionado() || p2Botao8) { processarControleP2(); delay(10); }
          break;
        }
        display.clearDisplay();
        utDesenharBoss(bossSel, 57, 2, 0, 0);
        display.drawRect(4, 24, 120, 22, SSD1306_WHITE);
        display.drawFastVLine(64, 24, 22, SSD1306_WHITE);
        display.fillRect(barX - 2, 26, 4, 18, SSD1306_WHITE);
        display.setCursor(18, 52); display.print(F("APERTE [A] NO MEIO!"));
        display.display();
        delay(22);
      }

      int distCentro = abs(barX - 64);
      int dano = (bossSel == 6) ? 0 : max(12, 34 - distCentro / 2); // Asriel nao morre com ataque!
      tocarSom(pinoBuzzer, (bossSel == 6) ? 850 : 280, 90);
      for (int f = 0; f < 8; f++) {
        display.clearDisplay();
        utDesenharBoss(bossSel, 57, 4, (bossSel == 6) ? 0 : 2, (f % 2 == 0) ? -3 : 3);
        display.setCursor(44, 30);
        if (bossSel == 6) display.print(F("MISS!"));
        else { display.print(F("-")); display.print(dano); }
        display.display();
        delay(45);
      }
      bossHp -= dano;
      if (bossHp <= 0) {
        noTone(pinoBuzzer);
        tocarSom(pinoBuzzer, 1046, 200);
        darCoins(70 + bossSel * 15, "VOCE VENCEU O BOSS!");
        return;
      }
    } else if (menuSel == 1) { // ACT
      actFeitos++;
      msgTopo = frasesAct[bossSel];
      if (bossSel == 6) { hp = min(maxHp, hp + 8); tocarSom(pinoBuzzer, 988, 90); }
    } else if (menuSel == 2) { // ITEM
      if (itensRestantes > 0) {
        itensRestantes--; hp = maxHp; tocarSom(pinoBuzzer, 1175, 90); msgTopo = "Curado! HP MAX!";
      } else {
        tocarSom(pinoBuzzer, 180, 80); msgTopo = "Sem itens!";
      }
    } else { // MERCY
      if (podePoupar) {
        noTone(pinoBuzzer);
        tocarSom(pinoBuzzer, 1046, 200);
        darCoins(80 + bossSel * 15, "BOSS POUPADO!");
        return;
      } else {
        msgTopo = "Ainda nao quer paz!";
      }
    }

    // --- TURNO DO BOSS ---
    turno++;
    const int bx = 26, by = 18, bw = 76, bh = 38;
    float sx = bx + bw / 2.0f;
    float sy = (bossSel == 1) ? (by + bh - 6) : (by + bh / 2.0f);
    float svy = 0;
    int shieldDir = 0;
    float tiroX = -1, tiroY = -1;

    struct Proj { float x, y, vx, vy; uint8_t tipo; bool ativo; }; // 0=normal, 2=osso, 3=lanca, 4=estrela
    Proj p[10];
    for (int i = 0; i < 10; i++) p[i].ativo = false;

    unsigned long fimTurno = millis() + 4500UL;
    unsigned long ultSpawn = 0, invulAte = 0;
    bool almaAzul = (bossSel == 1);
    bool almaVerde = (bossSel == 2 && turno % 3 != 0);
    bool almaAmarela = (bossSel == 3);
    // Asgore: ataque de cor (0=nenhum, 1=AZUL fique parado, 2=LARANJA mova-se!)
    int asgoreSweep = (bossSel == 4 && turno % 2 == 0) ? ((random(0, 2) == 0) ? 1 : 2) : 0;
    unsigned long asgoreSweepHora = millis() + 1800UL;
    bool asgoreSweepFeito = false;

    while (millis() < fimTurno) {
      processarControleP2();
      utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
      unsigned long agora = millis();
      if (botaoBPressionado() || p2BotaoB) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      bool mexeu = (d >= 0 || p2Esq || p2Dir || p2Cima || p2Baixo);
      if (almaVerde) {
        sx = bx + bw / 2.0f; sy = by + bh / 2.0f;
        if (d >= 0) shieldDir = d;
        if (p2Cima) shieldDir = 0; if (p2Dir) shieldDir = 1; if (p2Baixo) shieldDir = 2; if (p2Esq) shieldDir = 3;
      } else if (almaAzul) {
        if (d == 3 || p2Esq) sx -= 2.3f;
        if (d == 1 || p2Dir) sx += 2.3f;
        if ((d == 0 || p2Cima || botaoAPressionado() || p2BotaoA) && sy >= by + bh - 6) {
          svy = -4.2f; tocarSom(pinoBuzzer, 520, 15);
        }
        svy += 0.34f; sy += svy;
        if (sy > by + bh - 5) { sy = by + bh - 5; svy = 0; }
        if (sy < by + 3) { sy = by + 3; svy = 0; }
      } else {
        if (d == 3 || p2Esq) sx -= 2.3f;
        if (d == 1 || p2Dir) sx += 2.3f;
        if (d == 0 || p2Cima) sy -= 2.3f;
        if (d == 2 || p2Baixo) sy += 2.3f;
        if (almaAmarela && tiroY < 0 && (botaoAPressionado() || p2BotaoA || botao8Pressionado())) {
          tiroX = sx; tiroY = sy - 3; tocarSom(pinoBuzzer, 1200, 15);
        }
      }
      sx = constrain(sx, (float)(bx + 3), (float)(bx + bw - 5));
      sy = constrain(sy, (float)(by + 3), (float)(by + bh - 5));
      if (tiroY >= 0) { tiroY -= 4.5f; if (tiroY < by) tiroY = -1; }

      // Asgore: golpe de tridente Azul (parado) / Laranja (movendo)
      if (asgoreSweep > 0 && !asgoreSweepFeito && agora >= asgoreSweepHora) {
        asgoreSweepFeito = true;
        tocarSom(pinoBuzzer, 260, 120);
        if ((asgoreSweep == 1 && mexeu) || (asgoreSweep == 2 && !mexeu)) {
          hp -= 4; invulAte = agora + 600UL; tocarSom(pinoBuzzer, 150, 80);
        }
      }

      if (agora - ultSpawn > 480UL) {
        ultSpawn = agora;
        for (int i = 0; i < 10; i++) {
          if (!p[i].ativo) {
            p[i].ativo = true; p[i].tipo = 0;
            if (almaVerde) {
              int lado = random(0, 4); p[i].tipo = 3;
              if (lado == 0) { p[i].x = sx; p[i].y = by + 2; p[i].vx = 0; p[i].vy = 1.6f; }
              else if (lado == 1) { p[i].x = bx + bw - 3; p[i].y = sy; p[i].vx = -1.8f; p[i].vy = 0; }
              else if (lado == 2) { p[i].x = sx; p[i].y = by + bh - 3; p[i].vx = 0; p[i].vy = -1.6f; }
              else { p[i].x = bx + 2; p[i].y = sy; p[i].vx = 1.8f; p[i].vy = 0; }
            } else if (almaAzul) {
              p[i].tipo = 2; bool daDir = (random(0, 2) == 0);
              p[i].x = daDir ? (bx + bw - 3) : (bx + 2);
              p[i].y = by + bh - random(8, 15);
              p[i].vx = daDir ? -2.1f : 2.1f; p[i].vy = 0;
            } else {
              p[i].x = bx + random(4, bw - 6); p[i].y = by + 2;
              p[i].vx = random(-10, 11) * 0.1f; p[i].vy = 1.6f + (bossSel * 0.08f);
            }
            break;
          }
        }
      }

      for (int i = 0; i < 10; i++) {
        if (!p[i].ativo) continue;
        if (bossSel == 0 && hp <= 6 && abs(p[i].x - sx) < 14 && abs(p[i].y - sy) < 14) {
          p[i].vx += (p[i].x < sx) ? -0.35f : 0.35f; // Toriel desvia fogo!
        }
        p[i].x += p[i].vx; p[i].y += p[i].vy;
        if (p[i].x < bx || p[i].x > bx + bw - 2 || p[i].y < by || p[i].y > by + bh - 2) { p[i].ativo = false; continue; }
        if (tiroY >= 0 && abs(p[i].x - tiroX) < 5 && abs(p[i].y - tiroY) < 5) {
          p[i].ativo = false; tiroY = -1; tocarSom(pinoBuzzer, 1400, 15); continue;
        }
        if (almaVerde && abs(p[i].x - sx) < 9 && abs(p[i].y - sy) < 9) {
          bool blq = (shieldDir == 0 && p[i].vy > 0) || (shieldDir == 2 && p[i].vy < 0) ||
                     (shieldDir == 1 && p[i].vx < 0) || (shieldDir == 3 && p[i].vx > 0);
          if (blq) { p[i].ativo = false; tocarSom(pinoBuzzer, 1300, 20); continue; }
        }
        bool bateu = (p[i].tipo == 2) ? (abs(p[i].x - sx) < 4 && sy + 3 > p[i].y) : (abs(p[i].x - sx) < 4 && abs(p[i].y - sy) < 4);
        if (bateu && agora >= invulAte) {
          p[i].ativo = false; hp -= 3; invulAte = agora + 650UL; tocarSom(pinoBuzzer, 160, 60);
        }
      }

      if (hp <= 0) {
        if (bossSel == 6) {
          // Asriel: Mas ela se recusou! (infinito igual ao original!)
          hp = maxHp;
          display.clearDisplay();
          display.setCursor(16, 26); display.print(F("MAS ELA SE RECUSOU."));
          display.display();
          tocarSom(pinoBuzzer, 880, 180);
          delay(900);
        } else {
          noTone(pinoBuzzer);
          darCoins(10 + turno * 2, "DETERMINACAO QUEBROU!");
          return;
        }
      }

      display.clearDisplay();
      display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
      utDesenharBoss(bossSel, 57, 2, 1, 0);
      display.setCursor(0, 0); display.print(F("HP:")); display.print(hp);
      if (asgoreSweep > 0 && !asgoreSweepFeito) {
        display.setCursor(76, 0);
        display.print(asgoreSweep == 1 ? F("AZUL:PARE") : F("LAR:MOVA!"));
      }
      display.drawRect(bx, by, bw, bh, SSD1306_WHITE);

      for (int i = 0; i < 10; i++) {
        if (!p[i].ativo) continue;
        if (p[i].tipo == 2) display.fillRect((int)p[i].x, (int)p[i].y, 3, (by + bh - 1) - (int)p[i].y, SSD1306_WHITE);
        else display.fillRect((int)p[i].x - 1, (int)p[i].y - 1, 3, 3, SSD1306_WHITE);
      }
      if (tiroY >= 0) display.drawFastVLine((int)tiroX, (int)tiroY, 4, SSD1306_WHITE);
      if (almaVerde) {
        int isx = (int)sx, isy = (int)sy;
        if (shieldDir == 0) display.drawFastHLine(isx - 5, isy - 7, 11, SSD1306_WHITE);
        else if (shieldDir == 2) display.drawFastHLine(isx - 5, isy + 7, 11, SSD1306_WHITE);
        else if (shieldDir == 1) display.drawFastVLine(isx + 7, isy - 5, 11, SSD1306_WHITE);
        else display.drawFastVLine(isx - 7, isy - 5, 11, SSD1306_WHITE);
      }
      if (agora >= invulAte || ((agora / 80) & 1)) display.fillRect((int)sx - 1, (int)sy - 1, 3, 3, SSD1306_WHITE);
      display.display();
      esperarFrameMillis(28);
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
