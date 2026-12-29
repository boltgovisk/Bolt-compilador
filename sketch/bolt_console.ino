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

#define BOLT_VERSAO "v89"
// Repositorio 1 (original) - testado primeiro
const char* GITHUB_VER_URL = "https://raw.githubusercontent.com/boltgovisk/bolt-compilador/main/builds/version.txt";
const char* GITHUB_BIN_URL = "https://raw.githubusercontent.com/boltgovisk/bolt-compilador/main/builds/latest.bin";
// Repositorio 2 (reserva / vo) - testado se o original falhar ou nao tiver versao mais nova
const char* GITHUB_VER_URL_2 = "https://raw.githubusercontent.com/Ivanildematiasdesousa-max/Bolt-compilador/main/builds/version.txt";
const char* GITHUB_BIN_URL_2 = "https://raw.githubusercontent.com/Ivanildematiasdesousa-max/Bolt-compilador/main/builds/latest.bin";
#include <IRremote.hpp>


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define EEPROM_SIZE 4096
#define EEPROM_ADDR_WIFI 3660
#define EEPROM_WIFI_MAGIC 0x57
#define EEPROM_ADDR_KEYS 3850
#define EEPROM_KEYS_MAGIC 0x4B
struct ChavesEEPROM {
  uint8_t magic;
  char apiKey[80];
  char ghToken[100];
};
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
#define EEPROM_ADDR_CUSTOM_SONG 3600
#define EEPROM_CUSTOM_SONG_MAGIC 0x6A

struct MusicaSalvaEEPROM {
  uint8_t magic;
  uint8_t salva;
  char nome[15];
  uint8_t nota[16];   // 0=pausa, 1=Do, 2=Re, 3=Mi, 4=Fa, 5=Sol, 6=La, 7=Si
  uint8_t oitava[16]; // 0=grave(3), 1=normal(4), 2=aguda(5), 3=super aguda(6)
};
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
bool somLigado = true;      // Efeitos sonoros (beeps, tiros, dano)
bool musicaLigada = true;   // Musicas de fundo (BGM e Undertale)
bool gravandoTela = false;
int ultFreqGrav = 0;
int ultDurGrav = 0;
WebServer recServer(80);
bool recServerAtivo = false;
String recIpStr = "";
bool recClienteConectado = false;

// (iniciarGravadorTela e pararGravadorTela movidas para antes de rodarMenuConfiguracoes)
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
bool skinCoracaoDesbloqueada = false;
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
uint8_t customSongNota[16] = {1, 3, 5, 1, 0, 5, 3, 0, 6, 1, 7, 6, 5, 0, 0, 0}; // 0=pausa, 1=Do..7=Si
uint8_t customSongOitava[16] = {1, 1, 1, 2, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1}; // 0..3 (oitavas 3..6)
char customSongNome[15] = "Minha Musica";
bool customSongSalva = false;
int customSongLen = 16;

// Frequencias base para Do, Re, Mi, Fa, Sol, La, Si em 4 oitavas (3=grave, 4=normal, 5=aguda, 6=super aguda)
static const uint16_t freqNotasSolfejo[4][7] = {
  {131, 147, 165, 175, 196, 220, 247}, // Oitava 3 (Grave)
  {262, 294, 330, 349, 392, 440, 494}, // Oitava 4 (Media)
  {523, 587, 659, 698, 784, 880, 988}, // Oitava 5 (Aguda)
  {1047, 1175, 1319, 1397, 1568, 1760, 1976} // Oitava 6 (Super Aguda)
};
static const char* nomesNotasSolfejo[8] = {"---", "Do", "Re", "Mi", "Fa", "Sol", "La", "Si"};

void atualizarCustomSongDeSolfejo() {
  for (int i = 0; i < 16; i++) {
    uint8_t n = customSongNota[i];
    uint8_t o = constrain(customSongOitava[i], (uint8_t)0, (uint8_t)3);
    customSong[i] = (n >= 1 && n <= 7) ? freqNotasSolfejo[o][n - 1] : 0;
  }
}

void salvarMusicaCustomEEPROM() {
  MusicaSalvaEEPROM m;
  m.magic = EEPROM_CUSTOM_SONG_MAGIC;
  m.salva = customSongSalva ? 1 : 0;
  strncpy(m.nome, customSongNome, 14);
  m.nome[14] = '\0';
  for (int i = 0; i < 16; i++) {
    m.nota[i] = customSongNota[i];
    m.oitava[i] = customSongOitava[i];
  }
  EEPROM.put(EEPROM_ADDR_CUSTOM_SONG, m);
  EEPROM.commit();
}

void carregarMusicaCustomEEPROM() {
  MusicaSalvaEEPROM m;
  EEPROM.get(EEPROM_ADDR_CUSTOM_SONG, m);
  if (m.magic == EEPROM_CUSTOM_SONG_MAGIC && m.salva == 1) {
    customSongSalva = true;
    strncpy(customSongNome, m.nome, 14);
    customSongNome[14] = '\0';
    for (int i = 0; i < 16; i++) {
      customSongNota[i] = (m.nota[i] <= 7) ? m.nota[i] : 0;
      customSongOitava[i] = (m.oitava[i] <= 3) ? m.oitava[i] : 1;
    }
    atualizarCustomSongDeSolfejo();
  }
}

// --- BIBLIOTECA DE 35 MUSICAS CHIPTUNE (PROGMEM) + BGM ESTILO MARIO ---
struct MusicaChiptune {
  const char* nome;
  uint8_t tempoMs;
  uint8_t notas[24];
};

const uint16_t jbFreqTab[26] PROGMEM = {
  0,NOTE_F3,NOTE_G3,NOTE_A3,NOTE_B3,NOTE_C4,NOTE_D4,NOTE_E4,NOTE_F4,NOTE_Fs4,NOTE_G4,NOTE_A4,NOTE_As4,NOTE_B4,NOTE_C5,NOTE_Cs5,NOTE_D5,NOTE_Ds5,NOTE_E5,NOTE_F5,NOTE_Fs5,NOTE_G5,NOTE_Gs,NOTE_A5,NOTE_B5,NOTE_C6
};

const MusicaChiptune jukeboxSongs[35] PROGMEM = {
  {"1. Reino 8-Bit",130,{18,18,0,18,0,14,18,0,21,0,0,0,10,0,0,0,14,0,10,0,7,0,11,13}},
  {"2. Fase Subterr.",125,{5,14,3,11,12,11,0,0,5,14,3,11,12,11,0,0,1,8,6,16,17,16,0,0}},
  {"3. Estrela Turbo",105,{14,14,14,0,16,14,0,14,13,13,13,0,14,13,0,13,11,11,11,0,13,11,10,0}},
  {"4. Castelo Sombrio",135,{6,8,10,6,8,11,22,10,6,8,10,8,6,5,6,0,11,10,8,7,6,5,6,0}},
  {"5. Nuvens Felizes",135,{10,14,18,21,18,14,16,0,11,16,19,23,19,16,18,0,14,16,18,21,19,18,16,14}},
  {"6. Corrida Retro",110,{7,10,13,18,16,13,10,11,7,10,13,18,20,18,16,13,14,18,21,18,16,13,11,10}},
  {"7. Galaxia Neon",120,{11,14,18,23,21,18,14,16,18,0,14,11,10,11,14,18,16,14,13,11,10,7,11,0}},
  {"8. Floresta Pixel",140,{14,16,18,14,18,19,21,0,21,23,21,19,18,14,16,0,14,10,14,18,16,13,14,0}},
  {"9. Deserto Quente",130,{7,8,22,11,22,8,7,0,7,8,22,13,11,22,8,7,11,22,8,7,6,7,8,7}},
  {"10. Montanha Gelo",145,{18,13,14,16,14,13,11,0,11,14,18,16,14,13,14,0,16,18,14,11,11,0,10,11}},
  {"11. Ninja Sombra",115,{11,13,14,18,19,18,14,13,11,0,7,11,13,14,18,0,19,18,14,13,11,10,11,0}},
  {"12. Batalha Boss",105,{7,7,10,7,11,10,9,7,6,6,8,6,10,8,7,6,5,7,10,13,11,10,9,7}},
  {"13. Vila Tranquila",155,{5,7,10,14,13,10,11,0,8,11,14,11,10,7,6,0,5,7,10,7,6,8,7,5}},
  {"14. Fundo do Mar",150,{6,8,11,16,14,11,10,0,8,11,14,19,18,14,11,0,10,13,16,14,11,10,8,6}},
  {"15. Mina de Ouro",125,{10,11,13,16,13,11,10,0,7,10,11,13,11,10,7,0,6,10,13,16,14,11,10,0}},
  {"16. Torre Magica",135,{14,10,18,14,19,14,16,13,14,10,18,21,19,16,18,0,11,14,18,23,21,18,16,14}},
  {"17. Nave Estelar",115,{14,18,21,25,21,18,14,0,16,19,23,21,19,16,13,0,14,10,18,14,21,18,25,0}},
  {"18. Vulcao Ativo",110,{6,6,8,10,22,10,8,6,5,5,17,16,14,11,10,8,6,8,11,16,14,11,8,6}},
  {"19. Ilha Pirata",125,{6,8,10,10,10,11,12,12,12,14,11,11,10,8,8,10,6,8,10,10,10,12,14,16}},
  {"20. Cidade Cyber",115,{7,13,18,21,20,18,13,10,14,10,14,18,16,13,10,9,7,10,13,18,21,20,16,18}},
  {"21. Caverna Eco",150,{3,7,11,0,14,13,11,0,1,5,8,0,11,10,8,0,2,6,10,0,13,11,10,0}},
  {"22. Pulo Maluco",110,{14,18,14,21,18,14,11,14,16,19,16,23,21,19,18,16,14,10,18,21,25,21,18,14}},
  {"23. Labirinto X",130,{13,16,20,16,13,11,10,0,11,14,18,14,11,10,9,0,10,13,16,20,18,16,14,13}},
  {"24. Arena Luta",108,{11,11,14,11,16,14,13,11,10,10,13,10,14,13,11,10,8,11,14,18,16,14,13,11}},
  {"25. Fuga Rapida",105,{18,16,14,13,11,14,18,0,21,19,18,16,14,18,21,0,23,21,19,18,16,14,13,11}},
  {"26. Vitoria Epica",130,{14,18,21,25,0,21,25,0,23,21,19,18,16,18,19,21,14,18,21,25,24,25,0,0}},
  {"27. Puzzle Calmo",160,{7,10,14,10,8,11,14,11,6,10,13,10,5,7,10,0,7,10,14,18,16,13,14,0}},
  {"28. Trem a Vapor",115,{10,10,13,16,10,10,14,18,10,10,13,16,11,13,14,16,21,18,16,13,14,11,10,0}},
  {"29. Circo 8-Bit",120,{14,13,14,10,11,13,14,0,16,15,16,11,13,14,16,0,18,16,14,13,11,10,14,0}},
  {"30. Chuva Pixel",155,{11,18,14,11,10,16,13,10,8,14,11,8,7,13,10,7,11,14,18,16,14,13,11,0}},
  {"31. Robo Danca",115,{5,14,10,14,11,14,10,0,8,19,14,19,16,19,14,0,10,21,16,13,14,10,14,0}},
  {"32. Dragao Fogo",112,{7,10,11,13,14,13,11,10,7,13,18,16,14,13,11,10,9,11,14,13,11,10,9,7}},
  {"33. Noite Estrel.",160,{14,10,7,10,11,8,6,8,10,7,5,7,8,6,4,6,5,7,10,14,18,21,25,0}},
  {"34. Turbo Kart",105,{10,14,18,21,23,21,18,14,8,11,14,19,21,19,16,13,14,16,18,21,25,21,18,14}},
  {"35. Hino do Bolt",120,{14,16,18,21,18,14,21,0,23,21,18,16,14,18,21,0,25,24,23,21,18,16,14,0}}
};

int bgmTrack = 0;
int bgmIdx = 0;
int bgmLoopsNaFaixa = 0;
unsigned long bgmProxNota = 0;
unsigned long sfxAte = 0;
bool emBatalhaUT = false;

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
  if (!musicaLigada || telaDesligadaPorInatividade || emBatalhaUT) return;
  unsigned long agora = millis();
  if (agora < sfxAte) return;
  if (agora >= bgmProxNota) {
    uint16_t nota = pgm_read_word(&jbFreqTab[pgm_read_byte(&jukeboxSongs[bgmTrack].notas[bgmIdx])]);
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
  {"Fuga Prisao", "3D Escape Room: Ache a saida!"},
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
void __attribute__((noinline)) telaLimpa();
void __attribute__((noinline)) txtAt(int x, int y, const char* s);
void __attribute__((noinline)) beep(int freq, int duracao);
void __attribute__((noinline)) drR(int x, int y, int w, int h);
void __attribute__((noinline)) flR(int x, int y, int w, int h);
void __attribute__((noinline)) lnH(int x, int y, int w);
void __attribute__((noinline)) lnV(int x, int y, int h);
void __attribute__((noinline)) drL(int x0, int y0, int x1, int y1);
void __attribute__((noinline)) drC(int x, int y, int r);
void __attribute__((noinline)) flC(int x, int y, int r);
void __attribute__((noinline)) pxW(int x, int y);
void __attribute__((noinline)) dispShow();
void __attribute__((noinline)) dispClr();
void __attribute__((noinline)) curAt(int x, int y);
void __attribute__((noinline)) prTxt(const char* s);
void __attribute__((noinline)) prInt(int v);
bool __attribute__((noinline)) btnA();
bool __attribute__((noinline)) btnB();
bool __attribute__((noinline)) btn8();
void __attribute__((noinline)) prS(const String& s);
void __attribute__((noinline)) prC(const char* s);
void __attribute__((noinline)) intAt(int x, int y, int v);
void __attribute__((noinline)) strAt(int x, int y, const char* s);
void __attribute__((noinline)) beep2(int f1, int d1, int f2, int d2);
void __attribute__((noinline)) showDelay(unsigned long ms);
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
void jogarSansLastBreath(int &musPasso, unsigned long &musProx, int faseInicial = 1);
void jogarSuperBolt50();
int utBossDesbloqueado = 0; // 0=Toriel liberada, desbloqueia o proximo ao vencer!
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
void abrirGeminiHub();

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
  if (!somLigado || telaDesligadaPorInatividade || freq <= 0) return;
  if (gravandoTela) { ultFreqGrav = freq; ultDurGrav = duracao; }
  sfxAte = millis() + duracao + 30;
  tone(pino, freq, duracao);
  delay(duracao);
  noTone(pino);
}

void __attribute__((noinline)) telaLimpa() {
  dispClr();
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
}
void __attribute__((noinline)) txtAt(int x, int y, const char* s) {
  curAt(x, y);
  display.print(s);
}
void __attribute__((noinline)) beep(int freq, int duracao) {
  tocarSom(pinoBuzzer, freq, duracao);
}
void __attribute__((noinline)) drR(int x, int y, int w, int h) { display.drawRect(x, y, w, h, SSD1306_WHITE); }
void __attribute__((noinline)) flR(int x, int y, int w, int h) { display.fillRect(x, y, w, h, SSD1306_WHITE); }
void __attribute__((noinline)) lnH(int x, int y, int w)        { display.drawFastHLine(x, y, w, SSD1306_WHITE); }
void __attribute__((noinline)) lnV(int x, int y, int h)        { display.drawFastVLine(x, y, h, SSD1306_WHITE); }
void __attribute__((noinline)) drL(int x0, int y0, int x1, int y1) { display.drawLine(x0, y0, x1, y1, SSD1306_WHITE); }
void __attribute__((noinline)) drC(int x, int y, int r)        { display.drawCircle(x, y, r, SSD1306_WHITE); }
void __attribute__((noinline)) flC(int x, int y, int r)        { display.fillCircle(x, y, r, SSD1306_WHITE); }
void __attribute__((noinline)) pxW(int x, int y)               { display.drawPixel(x, y, SSD1306_WHITE); }
void __attribute__((noinline)) dispShow() { display.display(); if (gravandoTela && recServerAtivo) recServer.handleClient(); }
void __attribute__((noinline)) dispClr()  { display.clearDisplay(); }
void __attribute__((noinline)) curAt(int x, int y) { display.setCursor(x, y); }
void __attribute__((noinline)) prTxt(const char* s) { display.print(s); }
void __attribute__((noinline)) prInt(int v) { display.print(v); }
bool __attribute__((noinline)) btnA() { return botaoAPressionado() || p2BotaoA; }
bool __attribute__((noinline)) btnB() { return botaoBPressionado() || p2BotaoB; }
bool __attribute__((noinline)) btn8() { return botao8Pressionado() || p2Botao8; }
void __attribute__((noinline)) prS(const String& s) { display.print(s); }
void __attribute__((noinline)) prC(const char* s) { display.print(s); }
void __attribute__((noinline)) intAt(int x, int y, int v) { curAt(x, y); display.print(v); }
void __attribute__((noinline)) strAt(int x, int y, const char* s) { curAt(x, y); display.print(s); }
void __attribute__((noinline)) beep2(int f1, int d1, int f2, int d2) { beep(f1, d1); beep(f2, d2); }
void __attribute__((noinline)) showDelay(unsigned long ms) { dispShow(); delay(ms); }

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
    verificarInatividade();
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

  verificarInatividade();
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
             (codigoSecretoUsado ? 16 : 0) | (controlePrincipalP2 ? 32 : 0) | (musicaLigada ? 64 : 0);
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
             (mira3DDesbloqueada ? 8 : 0) |
             (skinCoracaoDesbloqueada ? 16 : 0);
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
  skinSelecionada = constrain(d.skinSel, 0, 7);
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
  musicaLigada = (d.flags2 & 64) != 0;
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
  skinCoracaoDesbloqueada = (d.flags3 & 16) != 0;
  display.invertDisplay(temaInvertidoAtivo);
  carregarMusicaCustomEEPROM();
}

void formatarEEPROM() {
  acordarTelaSeDormindo();
  for (int i = 0; i < EEPROM_SIZE; i++) EEPROM.write(i, 0);
  EEPROM.commit();
  limiteMapasAtivo = 3; desafiosConcluidos = 0; boltCoins = 0;
  skinArrobaDesbloqueada = false; skinJogoDaVelhaDesbloqueada = false;
  skinEstrelaDesbloqueada = false; skinBloco3x3Desbloqueada = false;
  skinSetaDesbloqueada = false; skinXDesbloqueada = false; skinCoracaoDesbloqueada = false;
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

  telaLimpa();
  curAt(8, 6); display.print(titulo);
  curAt(10, 20);
  if (qtd > 0) {
    prTxt("+"); display.print(qtd); prTxt(" Coins  +"); display.print(xpGanho); prTxt(" XP");
  } else {
    prTxt("+"); display.print(xpGanho); prTxt(" XP (Treino)");
  }
  if (subiuNivel) {
    txtAt(18, 34, "LEVEL UP! LV "); display.print(playerLevel);
    beep2(880, 70, 1175, 90); beep(1568, 120);
  } else {
    txtAt(10, 34, "LV "); display.print(playerLevel);
    prTxt(" ("); display.print(playerXP); prTxt("/"); display.print(playerLevel * 50); prTxt(")");
  }
  txtAt(8, 52, "Reiniciando... [B]Menu");
  dispShow();

  unsigned long t0 = millis();
  while (millis() - t0 < 1400) {
    if (botaoBPressionado()) {
      sairParaMenu = true;
      beep(360, 50);
      while (botaoBPressionado()) delay(10);
      return;
    }
    delay(15);
  }
}

void desenharPlayerEmJogo(int x, int y) {
  if (skinSelecionada == 1) { txtAt(x, y, "@"); }
  else if (skinSelecionada == 2) { txtAt(x, y, "#"); }
  else if (skinSelecionada == 3) { txtAt(x, y, "*"); }
  else if (skinSelecionada == 4) { flR(x, y, 3, 3); }
  else if (skinSelecionada == 5) { txtAt(x, y, ">"); }
  else if (skinSelecionada == 6) { txtAt(x, y, "X"); }
  else if (skinSelecionada == 7) {
    // Coracao 5x5
    pxW(x + 1, y); pxW(x + 3, y);
    lnH(x, y + 1, 5);
    lnH(x, y + 2, 5);
    lnH(x + 1, y + 3, 3);
    pxW(x + 2, y + 4);
  }
  else { txtAt(x, y, "O"); }
}

void verificarInatividade() {
  if (lerDirecaoJoystickBruto() != -1 || botao8Pressionado() ||
      botaoAPressionado() || botaoBPressionado() ||
      p2Cima || p2Baixo || p2Esq || p2Dir || p2BotaoA) {
    acordarTelaSeDormindo();
    return;
  }
  if (millis() - ultimaAtividade > TEMPO_SLEEP && !telaDesligadaPorInatividade) {
    noTone(pinoBuzzer);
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
    verificarInatividade();
    int direcao = lerDirecaoJoystick();
    if (direcao == 2 && scrollLinha < maxScroll) { scrollLinha++; beep(500, 15); esperarVoltarAoCentro(); }
    if (direcao == 0 && scrollLinha > 0) { scrollLinha--; beep(550, 15); esperarVoltarAoCentro(); }
    if (direcao == 3 || botaoAPressionado() || botao8Pressionado() || botaoBPressionado()) {
      beep(400, 35);
      delay(180); esperarVoltarAoCentro(); return;
    }
    telaLimpa();
    txtAt(0, 0, "INFO: "); display.print(titulo);
    lnH(0, 9, 128);

    int linhaAtual = 0, cursorX = 0;
    for (int i = 0; texto[i] != '\0'; i++) {
      if (texto[i] == '\n') { linhaAtual++; cursorX = 0; continue; }
      if (cursorX >= 120) { linhaAtual++; cursorX = 0; }
      int linhaVisivel = linhaAtual - scrollLinha;
      if (linhaVisivel >= 0 && linhaVisivel < 5) {
        curAt(cursorX, 13 + (linhaVisivel * 10));
        display.write(texto[i]);
      }
      cursorX += 6;
    }
    showDelay(15);
  }
}

void jogarEditorDeMusica() {
  int notaAtualIdx = 0;
  const char* nomesOitava[4] = {"Grave", "Media", "Aguda", "Super"};
  while (true) {
    verificarInatividade();
    processarControleP2();
    if (btnB()) {
      while (btnB()) delay(10);
      // Pergunta se deseja salvar a musica
      int optSalvar = 0; // 0 = SIM, 1 = NAO
      while (true) {
        verificarInatividade();
        processarControleP2();
        int ds = lerDirecaoJoystick();
        if (ds == 3 || ds == 1 || p2Esq || p2Dir || btn8()) {
          optSalvar = 1 - optSalvar;
          beep(560, 20);
          esperarVoltarAoCentro();
          while (btn8()) delay(10);
        }
        if (btnB()) {
          while (btnB()) delay(10);
          return;
        }
        if (btnA()) {
          while (btnA()) delay(10);
          if (optSalvar == 0) {
            String nomeM = customSongSalva ? String(customSongNome) : String("");
            if (digitarTextoOLED("NOME DA MUSICA:", nomeM)) {
              nomeM.trim();
              if (nomeM.length() == 0) nomeM = "Minha Musica";
              strncpy(customSongNome, nomeM.c_str(), 14);
              customSongNome[14] = '\0';
              customSongSalva = true;
              atualizarCustomSongDeSolfejo();
              salvarMusicaCustomEEPROM();
              telaLimpa();
              txtAt(10, 20, "SALVA NA JUKEBOX!");
              curAt(10, 36); display.print(customSongNome);
              dispShow();
              beep2(988, 70, 1319, 120);
              delay(1100);
            }
          }
          return;
        }
        telaLimpa();
        txtAt(12, 8, "SALVAR MUSICA?");
        txtAt(8, 22, "Vai para a Jukebox!");
        strAt(16, 44, optSalvar == 0 ? "> [SIM]" : "  [SIM]");
        strAt(74, 44, optSalvar == 1 ? "> [NAO]" : "  [NAO]");
        showDelay(20);
      }
    }

    int dir = lerDirecaoJoystick();
    if (dir == 0 || p2Cima) {
      customSongNota[notaAtualIdx] = (customSongNota[notaAtualIdx] + 1) % 8;
      atualizarCustomSongDeSolfejo();
      if (customSong[notaAtualIdx] > 0) beep(customSong[notaAtualIdx], 90);
      else beep(180, 25);
      esperarVoltarAoCentro();
    }
    if (dir == 2 || p2Baixo) {
      customSongNota[notaAtualIdx] = (customSongNota[notaAtualIdx] + 7) % 8;
      atualizarCustomSongDeSolfejo();
      if (customSong[notaAtualIdx] > 0) beep(customSong[notaAtualIdx], 90);
      else beep(180, 25);
      esperarVoltarAoCentro();
    }
    if (dir == 1 || p2Dir) { notaAtualIdx = (notaAtualIdx + 1) % 16; beep(600, 18); esperarVoltarAoCentro(); }
    if (dir == 3 || p2Esq) { notaAtualIdx = (notaAtualIdx + 15) % 16; beep(520, 18); esperarVoltarAoCentro(); }

    if (btnA() || btn8()) {
      unsigned long tIniPress = millis();
      bool segurouOuvir = false;
      while (btnA() || btn8()) {
        processarControleP2();
        if (millis() - tIniPress >= 1300UL) {
          segurouOuvir = true;
          break;
        }
        delay(10);
      }

      if (segurouOuvir) {
        // Espera soltar o botao antes de comecar a tocar
        while (btnA() || btn8()) { processarControleP2(); delay(10); }

        // Monta a sequencia de texto: ex. "Do-0.2s-Re-0.1s-Mi"
        const unsigned long passoMs = 165UL;
        String seqTxt = "";
        int i = 0;
        while (i < 16) {
          if (customSongNota[i] > 0) {
            if (seqTxt.length() > 0) seqTxt += "-";
            seqTxt += nomesNotasSolfejo[customSongNota[i]];
            i++;
          } else {
            int pCnt = 0;
            while (i < 16 && customSongNota[i] == 0) { pCnt++; i++; }
            if (seqTxt.length() > 0 && i < 16) {
              float seg = (pCnt * passoMs) / 1000.0f;
              seqTxt += "-";
              seqTxt += String(seg, 1);
              seqTxt += "s";
            }
          }
        }
        if (seqTxt.length() == 0) seqTxt = "(sem notas)";

        // Toca a musica e mostra nota por nota na tela
        for (int n = 0; n < 16; n++) {
          verificarInatividade();
          processarControleP2();
          if (btnB() || telaDesligadaPorInatividade) {
            noTone(pinoBuzzer);
            while (btnB()) delay(10);
            break;
          }

          int freq = customSong[n];
          if (musicaLigada && freq > 0) tone(pinoBuzzer, freq, 140);
          else noTone(pinoBuzzer);

          telaLimpa();
          txtAt(0, 0, "TOCANDO NOTAS ");
          display.print(n + 1); prTxt("/16");
          lnH(0, 9, 128);

          // Nota atual em destaque
          display.setTextSize(2);
          curAt(4, 15);
          if (customSongNota[n] > 0) {
            display.print(nomesNotasSolfejo[customSongNota[n]]);
          } else {
            prTxt("...");
          }
          display.setTextSize(1);
          curAt(76, 19);
          if (customSongNota[n] > 0) {
            display.print(freq); prTxt("Hz");
          } else {
            prTxt("Pausa");
          }

          // Linha da sequencia completa: ex. Do-0.2s-Re-0.1s-Mi
          lnH(0, 35, 128);
          curAt(0, 40);
          if (seqTxt.length() > 21) {
            int offset = constrain((n * (int)(seqTxt.length() - 21)) / 15, 0, (int)(seqTxt.length() - 21));
            display.print(seqTxt.substring(offset, offset + 21));
          } else {
            display.print(seqTxt);
          }
          txtAt(0, 55, "[B] Parar");
          dispShow();

          unsigned long tNota = millis();
          while (millis() - tNota < passoMs) {
            processarControleP2();
            if (btnB()) break;
            delay(5);
          }
        }
        noTone(pinoBuzzer);
      } else {
        // Toque curto -> muda o Tom / Oitava (Grave -> Media -> Aguda -> Super)
        customSongOitava[notaAtualIdx] = (customSongOitava[notaAtualIdx] + 1) % 4;
        atualizarCustomSongDeSolfejo();
        if (customSong[notaAtualIdx] > 0) beep(customSong[notaAtualIdx], 90);
        else beep(420, 30);
      }
    }

    telaLimpa();
    txtAt(0, 0, "EDITOR DE MUSICA");
    lnH(0, 9, 128);
    txtAt(0, 13, "Passo: "); display.print(notaAtualIdx + 1); prTxt("/16");
    txtAt(0, 25, "Nota:  "); display.print(nomesNotasSolfejo[customSongNota[notaAtualIdx]]);
    if (customSong[notaAtualIdx] > 0) {
      prTxt(" ("); display.print(customSong[notaAtualIdx]); prTxt("Hz)");
    }
    txtAt(0, 37, "Tom:   "); display.print(nomesOitava[customSongOitava[notaAtualIdx]]);
    txtAt(0, 52, "C:Tom 1.3s:Ver B:Sair");
    showDelay(20);
  }
}

void menuJukebox() {
  const int visiveis = 4;
  int faixaSel = 0;
  int primeiroVisivel = 0;

  while (true) {
    verificarInatividade();
    int totalItens = customSongSalva ? 37 : 36; // 35 musicas + Editor + (1 musica salva)
    int dir = lerDirecaoJoystick();
    if (dir == 2) { faixaSel = (faixaSel + 1) % totalItens; beep(580, 20); esperarVoltarAoCentro(); }
    if (dir == 0) { faixaSel = (faixaSel - 1 + totalItens) % totalItens; beep(640, 20); esperarVoltarAoCentro(); }
    if (dir == 1) { faixaSel = min(totalItens - 1, faixaSel + 4); beep(700, 20); esperarVoltarAoCentro(); }
    if (dir == 3) { faixaSel = max(0, faixaSel - 4); beep(500, 20); esperarVoltarAoCentro(); }
    if (botaoBPressionado()) {
      beep(380, 40);
      while (botaoBPressionado()) delay(10);
      return;
    }

    if (faixaSel < primeiroVisivel) primeiroVisivel = faixaSel;
    if (faixaSel >= primeiroVisivel + visiveis) primeiroVisivel = faixaSel - visiveis + 1;

    if (botaoAPressionado() || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (faixaSel == 35) {
        jogarEditorDeMusica();
      } else if (faixaSel == 36 && customSongSalva) {
        telaLimpa();
        txtAt(0, 2, "SUA MUSICA:");
        lnH(0, 12, 128);
        curAt(4, 26); display.print(customSongNome);
        txtAt(16, 48, "[B] Parar musica");
        dispShow();
        for (int rep = 0; rep < 3; rep++) {
          bool parou = false;
          for (int n = 0; n < 16; n++) {
            verificarInatividade();
            if (botaoBPressionado() || telaDesligadaPorInatividade) { parou = true; break; }
            int freq = customSong[n];
            if (musicaLigada && freq > 0) tone(pinoBuzzer, freq, 140);
            else noTone(pinoBuzzer);
            unsigned long tNota = millis();
            while (millis() - tNota < 165) {
              if (botaoBPressionado()) { parou = true; break; }
              delay(5);
            }
            if (parou) break;
          }
          if (parou) { noTone(pinoBuzzer); while (botaoBPressionado()) delay(10); break; }
        }
        noTone(pinoBuzzer);
      } else {
        // Toca a musica selecionada da Jukebox (B para parar)
        const char* nomeM = (const char*)pgm_read_ptr(&jukeboxSongs[faixaSel].nome);
        uint8_t tempoM = pgm_read_byte(&jukeboxSongs[faixaSel].tempoMs);
        telaLimpa();
        txtAt(0, 2, "TOCANDO JUKEBOX:");
        lnH(0, 12, 128);
        curAt(4, 26); display.print(nomeM);
        txtAt(16, 48, "[B] Parar musica");
        dispShow();

        for (int rep = 0; rep < 2; rep++) {
          bool parou = false;
          for (int n = 0; n < 24; n++) {
            verificarInatividade();
            if (botaoBPressionado() || telaDesligadaPorInatividade) { parou = true; break; }
            uint16_t freq = pgm_read_word(&jbFreqTab[pgm_read_byte(&jukeboxSongs[faixaSel].notas[n])]);
            if (musicaLigada && freq > 0) tone(pinoBuzzer, freq, max(30, (int)tempoM - 20));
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

    telaLimpa();
    txtAt(0, 0, "JUKEBOX "); display.print(faixaSel + 1); prTxt("/"); display.print(totalItens);
    lnH(0, 10, 128);

    for (int k = 0; k < visiveis; k++) {
      int idxM = primeiroVisivel + k;
      if (idxM >= totalItens) break;
      strAt(2, 14 + k * 12, faixaSel == idxM ? ">" : " ");
      if (idxM == 35) {
        prTxt("Editor de Musica");
      } else if (idxM == 36 && customSongSalva) {
        display.print(customSongNome);
      } else {
        const char* nomeM = (const char*)pgm_read_ptr(&jukeboxSongs[idxM].nome);
        display.print(nomeM);
      }
    }
    showDelay(20);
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
    if (d == 2 || p2Baixo) { sel = (sel + 1) % 18; beep(580, 20); esperarVoltarAoCentro(); }
    if (d == 0 || p2Cima) { sel = (sel + 17) % 18; beep(640, 20); esperarVoltarAoCentro(); }
    if (btnB()) { noTone(pinoBuzzer); while (btnB()) delay(10); return; }
    if (sel < top) top = sel;
    if (sel >= top + 4) top = sel - 3;

    if (btnA() || botao8Pressionado()) {
      while (btnA() || botao8Pressionado()) delay(10);
      int passo = 0;
      unsigned long proxNota = millis();
      telaLimpa();
      txtAt(0, 2, "JUKEBOX UNDERTALE:");
      lnH(0, 12, 128);
      curAt(6, 28); display.print(faixas[sel].nome);
      txtAt(16, 50, "[B] Parar musica");
      dispShow();
      while (true) {
        processarControleP2();
        utAtualizarMusica(faixas[sel].bossId, faixas[sel].faseMus, passo, proxNota);
        if (btnB()) {
          noTone(pinoBuzzer);
          while (btnB()) delay(10);
          break;
        }
        delay(8);
      }
    }

    telaLimpa();
    txtAt(0, 0, "JUKEBOX UNDERTALE");
    lnH(0, 10, 128);
    for (int k = 0; k < 4; k++) {
      int idx = top + k;
      if (idx >= 18) break;
      strAt(2, 14 + k * 11, sel == idx ? ">" : " ");
      display.print(faixas[idx].nome);
    }
    txtAt(0, 56, "[A] Tocar  [B] Voltar");
    showDelay(15);
  }
}

void abrirLojaItens() {
  int itemSelecionado = 0;
  int primeiroVisivel = 0;
  const int totalItens = 18;
  const int visiveis = 4;

  while (true) {
    processarControleP2();
    int direcao = lerDirecaoJoystick();
    if (direcao == 2 || p2Baixo) { itemSelecionado = (itemSelecionado + 1) % totalItens; beep(560, 20); esperarVoltarAoCentro(); }
    if (direcao == 0 || p2Cima) { itemSelecionado = (itemSelecionado - 1 + totalItens) % totalItens; beep(620, 20); esperarVoltarAoCentro(); }
    if (btnB()) { beep(380, 40); delay(200); return; }

    if (itemSelecionado < primeiroVisivel) primeiroVisivel = itemSelecionado;
    if (itemSelecionado >= primeiroVisivel + visiveis) primeiroVisivel = itemSelecionado - visiveis + 1;

    int precoDoom = 25 + upgDoom * 25;
    int precoUT = 30 + upgUndertale * 30;
    int precoBW = 25 + upgBedWars * 25;

    telaLimpa();
    txtAt(0, 0, "LOJA | Coins: "); display.print(boltCoins);
    lnH(0, 10, 128);

    for (int k = 0; k < visiveis; k++) {
      int i = primeiroVisivel + k;
      if (i >= totalItens) break;
      strAt(2, 14 + k * 12, itemSelecionado == i ? ">" : " ");
      if (i == 0) { prTxt("Jukebox "); display.print(jukeboxDesbloqueada ? "[OK]" : "35c"); }
      else if (i == 1) { prTxt("Juk.UT  "); display.print(jukeboxUndertaleDesbloqueada ? "[ABRIR]" : "50c"); }
      else if (i == 2) { prTxt("UpgDOOM L"); display.print(upgDoom); prTxt(" "); display.print(precoDoom); prTxt("c"); }
      else if (i == 3) { prTxt("UpgUT   L"); display.print(upgUndertale); prTxt(" "); display.print(precoUT); prTxt("c"); }
      else if (i == 4) { prTxt("UpgBW   L"); display.print(upgBedWars); prTxt(" "); display.print(precoBW); prTxt("c"); }
      else if (i == 5) { prTxt("TelaInv "); display.print(temaInvertidoDesbloqueado ? (temaInvertidoAtivo ? "[ON]" : "[OFF]") : "45c"); }
      else if (i == 6) {
        prTxt("Mira 3D ");
        if (!mira3DDesbloqueada) prTxt("40c");
        else if (mira3DSelecionada == 0) prTxt("[+]");
        else if (mira3DSelecionada == 1) prTxt("[.]");
        else prTxt("[#]");
      }
      else if (i == 7) { prTxt("Skin @  "); display.print(skinArrobaDesbloqueada ? (skinSelecionada == 1 ? "[USO]" : "[OK]") : "10c"); }
      else if (i == 8) { prTxt("Skin #  "); display.print(skinJogoDaVelhaDesbloqueada ? (skinSelecionada == 2 ? "[USO]" : "[OK]") : "20c"); }
      else if (i == 9) { prTxt("Skin *  "); display.print(skinEstrelaDesbloqueada ? (skinSelecionada == 3 ? "[USO]" : "[OK]") : "30c"); }
      else if (i == 10) { prTxt("Skin 3x3 "); display.print(skinBloco3x3Desbloqueada ? (skinSelecionada == 4 ? "[USO]" : "[OK]") : "50c"); }
      else if (i == 11) { prTxt("Skin >  "); display.print(skinSetaDesbloqueada ? (skinSelecionada == 5 ? "[USO]" : "[OK]") : "40c"); }
      else if (i == 12) { prTxt("Skin X  "); display.print(skinXDesbloqueada ? (skinSelecionada == 6 ? "[USO]" : "[OK]") : "60c"); }
      else if (i == 13) { prTxt("Skin <3 "); display.print(skinCoracaoDesbloqueada ? (skinSelecionada == 7 ? "[USO]" : "[OK]") : "75c"); }
      else if (i == 14) { prTxt("InimigoEd "); display.print(itemInimigoEditorDesbloqueado ? "[OK]" : "15c"); }
      else if (i == 15) { prTxt("Som Retro "); display.print(somRetroExtraDesbloqueado ? "[OK]" : "90c"); }
      else if (i == 16) { prTxt("+3 Mapas  "); display.print(limiteMapasAtivo >= 12 ? "[MAX]" : "120c"); }
      else if (i == 17) { prTxt("Voltar"); }
    }
    dispShow();

    if (btnA() || botao8Pressionado()) {
      while (btnA() || botao8Pressionado()) delay(10);
      if (itemSelecionado == 0 && !jukeboxDesbloqueada && boltCoins >= 35) { boltCoins -= 35; jukeboxDesbloqueada = true; salvarDadosSistemaEEPROM(); beep(1000, 80); }
      else if (itemSelecionado == 1) {
        if (!jukeboxUndertaleDesbloqueada && boltCoins >= 50) { boltCoins -= 50; jukeboxUndertaleDesbloqueada = true; salvarDadosSistemaEEPROM(); beep(1100, 80); }
        else if (jukeboxUndertaleDesbloqueada) { abrirJukeboxUndertale(); }
      }
      else if (itemSelecionado == 2 && upgDoom < 50 && boltCoins >= precoDoom) { boltCoins -= precoDoom; upgDoom++; salvarDadosSistemaEEPROM(); beep(1150, 80); }
      else if (itemSelecionado == 3 && upgUndertale < 50 && boltCoins >= precoUT) { boltCoins -= precoUT; upgUndertale++; salvarDadosSistemaEEPROM(); beep(1150, 80); }
      else if (itemSelecionado == 4 && upgBedWars < 50 && boltCoins >= precoBW) { boltCoins -= precoBW; upgBedWars++; salvarDadosSistemaEEPROM(); beep(1150, 80); }
      else if (itemSelecionado == 5) {
        if (!temaInvertidoDesbloqueado && boltCoins >= 45) { boltCoins -= 45; temaInvertidoDesbloqueado = true; temaInvertidoAtivo = true; display.invertDisplay(true); salvarDadosSistemaEEPROM(); beep(1000, 80); }
        else if (temaInvertidoDesbloqueado) { temaInvertidoAtivo = !temaInvertidoAtivo; display.invertDisplay(temaInvertidoAtivo); salvarDadosSistemaEEPROM(); beep(760, 40); }
      }
      else if (itemSelecionado == 6) {
        if (!mira3DDesbloqueada && boltCoins >= 40) { boltCoins -= 40; mira3DDesbloqueada = true; mira3DSelecionada = 1; salvarDadosSistemaEEPROM(); beep(1000, 80); }
        else if (mira3DDesbloqueada) { mira3DSelecionada = (mira3DSelecionada + 1) % 3; salvarDadosSistemaEEPROM(); beep(760, 40); }
      }
      else if (itemSelecionado == 7) { if (!skinArrobaDesbloqueada && boltCoins >= 10) { boltCoins -= 10; skinArrobaDesbloqueada = true; skinSelecionada = 1; salvarDadosSistemaEEPROM(); beep(1000, 70); } else if (skinArrobaDesbloqueada) { skinSelecionada = (skinSelecionada == 1) ? 0 : 1; salvarDadosSistemaEEPROM(); beep(760, 40); } }
      else if (itemSelecionado == 8) { if (!skinJogoDaVelhaDesbloqueada && boltCoins >= 20) { boltCoins -= 20; skinJogoDaVelhaDesbloqueada = true; skinSelecionada = 2; salvarDadosSistemaEEPROM(); beep(1000, 70); } else if (skinJogoDaVelhaDesbloqueada) { skinSelecionada = (skinSelecionada == 2) ? 0 : 2; salvarDadosSistemaEEPROM(); beep(760, 40); } }
      else if (itemSelecionado == 9) { if (!skinEstrelaDesbloqueada && boltCoins >= 30) { boltCoins -= 30; skinEstrelaDesbloqueada = true; skinSelecionada = 3; salvarDadosSistemaEEPROM(); beep(1000, 70); } else if (skinEstrelaDesbloqueada) { skinSelecionada = (skinSelecionada == 3) ? 0 : 3; salvarDadosSistemaEEPROM(); beep(760, 40); } }
      else if (itemSelecionado == 10) { if (!skinBloco3x3Desbloqueada && boltCoins >= 50) { boltCoins -= 50; skinBloco3x3Desbloqueada = true; skinSelecionada = 4; salvarDadosSistemaEEPROM(); beep(1000, 70); } else if (skinBloco3x3Desbloqueada) { skinSelecionada = (skinSelecionada == 4) ? 0 : 4; salvarDadosSistemaEEPROM(); beep(760, 40); } }
      else if (itemSelecionado == 11) { if (!skinSetaDesbloqueada && boltCoins >= 40) { boltCoins -= 40; skinSetaDesbloqueada = true; skinSelecionada = 5; salvarDadosSistemaEEPROM(); beep(1000, 70); } else if (skinSetaDesbloqueada) { skinSelecionada = (skinSelecionada == 5) ? 0 : 5; salvarDadosSistemaEEPROM(); beep(760, 40); } }
      else if (itemSelecionado == 12) { if (!skinXDesbloqueada && boltCoins >= 60) { boltCoins -= 60; skinXDesbloqueada = true; skinSelecionada = 6; salvarDadosSistemaEEPROM(); beep(1000, 70); } else if (skinXDesbloqueada) { skinSelecionada = (skinSelecionada == 6) ? 0 : 6; salvarDadosSistemaEEPROM(); beep(760, 40); } }
      else if (itemSelecionado == 13) { if (!skinCoracaoDesbloqueada && boltCoins >= 75) { boltCoins -= 75; skinCoracaoDesbloqueada = true; skinSelecionada = 7; salvarDadosSistemaEEPROM(); beep(1000, 70); } else if (skinCoracaoDesbloqueada) { skinSelecionada = (skinSelecionada == 7) ? 0 : 7; salvarDadosSistemaEEPROM(); beep(760, 40); } }
      else if (itemSelecionado == 14 && !itemInimigoEditorDesbloqueado && boltCoins >= 15) { boltCoins -= 15; itemInimigoEditorDesbloqueado = true; salvarDadosSistemaEEPROM(); beep(1000, 70); }
      else if (itemSelecionado == 15 && !somRetroExtraDesbloqueado && boltCoins >= 90) { boltCoins -= 90; somRetroExtraDesbloqueado = true; salvarDadosSistemaEEPROM(); beep(1000, 70); }
      else if (itemSelecionado == 16 && limiteMapasAtivo < 12 && boltCoins >= 120) { boltCoins -= 120; limiteMapasAtivo = min(12, limiteMapasAtivo + 3); salvarDadosSistemaEEPROM(); beep(1000, 70); }
      else if (itemSelecionado == 17) { beep(380, 40); return; }
    }
    delay(10);
  }
}

void confirmarResetEEPROM() {
  int confirmacao = 0;
  while (true) {
    verificarInatividade();
    int direcao = lerDirecaoJoystick();
    if (direcao == 3 || direcao == 1 || p2Esq || p2Dir || botao8Pressionado()) {
      confirmacao = 1 - confirmacao; beep(550, 25); esperarVoltarAoCentro(); while (botao8Pressionado()) delay(10);
    }
    if (botaoBPressionado()) { beep(380, 40); while (botaoBPressionado()) delay(10); return; }
    if (btnA()) {
      while (botaoAPressionado()) delay(10);
      if (confirmacao == 1) { beep(220, 180); formatarEEPROM(); }
      else beep(500, 40);
      return;
    }
    telaLimpa();
    txtAt(8, 2, "RESETAR EEPROM?");
    txtAt(6, 22, "Apaga coins e mapas!");
    strAt(16, 44, confirmacao == 0 ? "> [NAO]" : "  [NAO]");
    strAt(74, 44, confirmacao == 1 ? "> [SIM]" : "  [SIM]");
    showDelay(20);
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
    verificarInatividade();
    int dir = lerDirecaoJoystick();
    if (dir == 1) { sel = (sel + 1) % totalOpts; beep(560, 15); esperarVoltarAoCentro(); }
    if (dir == 3) { sel = (sel - 1 + totalOpts) % totalOpts; beep(500, 15); esperarVoltarAoCentro(); }
    if (dir == 2) { sel = (sel + cols) % totalOpts; beep(540, 15); esperarVoltarAoCentro(); }
    if (dir == 0) { sel = (sel - cols + totalOpts) % totalOpts; beep(600, 15); esperarVoltarAoCentro(); }

    if (botaoBPressionado()) {
      beep(360, 40);
      while (botaoBPressionado()) delay(10);
      return false;
    }

    if (botao8Pressionado()) {
      while (botao8Pressionado()) delay(10);
      if (saida.length() > 0) {
        saida.remove(saida.length() - 1);
        beep(400, 25);
      }
    }

    if (btnA()) {
      while (btnA()) delay(10);
      if (sel == numChars) {
        if (saida.length() > 0) saida.remove(saida.length() - 1);
        beep(400, 25);
      } else if (sel == numChars + 1) {
        beep(920, 60);
        return true;
      } else if (saida.length() < 32) {
        saida += chars[sel];
        beep(780, 20);
      }
    }

    telaLimpa();
    curAt(0, 0); display.print(titulo);
    txtAt(0, 10, ">");
    if (saida.length() > 19) display.print(saida.substring(saida.length() - 19));
    else display.print(saida);
    prTxt("_");
    lnH(0, 19, 128);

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
          flR(x - 1, y - 1, (idx >= numChars ? 18 : 9), 9);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.setTextColor(SSD1306_WHITE);
        }
        curAt(x, y);
        if (idx == numChars) prTxt("DL");
        else if (idx == numChars + 1) prTxt("OK");
        else display.write(chars[idx]);
      }
    }
    display.setTextColor(SSD1306_WHITE);
    txtAt(0, 56, "A:Add 8:Apag B:Sair");
    showDelay(20);
  }
}

void verificarEAtualizarGitHub() {
  const char* nomesRepo[2] = { "ORIGINAL", "VO (RESERVA)" };
  const char* verUrls[2]   = { GITHUB_VER_URL, GITHUB_VER_URL_2 };
  const char* binUrls[2]   = { GITHUB_BIN_URL, GITHUB_BIN_URL_2 };

  int numAtual = String(BOLT_VERSAO).substring(1).toInt();
  bool algumOkSemNovidade = false;
  int codErro[2] = { 0, 0 };
  String verEncontrada[2] = { "", "" };

  for (int idx = 0; idx < 2; idx++) {
    telaLimpa();
    txtAt(0, 8, "CHECK GITHUB...");
    curAt(0, 22); display.print(idx + 1); prTxt("/2 "); display.print(nomesRepo[idx]);
    txtAt(0, 36, "Atual: "); display.print(F(BOLT_VERSAO));
    txtAt(0, 50, "Aguarde...");
    dispShow();

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(10000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    String verUrlNoCache = String(verUrls[idx]) + "?t=" + String(millis());
    if (!http.begin(client, verUrlNoCache)) {
      codErro[idx] = -100;
      if (idx == 0) {
        dispClr();
        txtAt(0, 18, "1/2 erro ao abrir");
        txtAt(0, 34, "Testa vo...");
        showDelay(900);
      }
      continue;
    }

    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
      http.end();
      client.stop();
      codErro[idx] = httpCode;
      if (idx == 0) {
        dispClr();
        txtAt(0, 18, "1/2 HTTP "); display.print(httpCode);
        txtAt(0, 34, "Testa vo...");
        showDelay(900);
      }
      continue;
    }

    String novaVer = http.getString();
    http.end();
    client.stop();
    novaVer.trim();
    verEncontrada[idx] = novaVer;

    int numNova = 0;
    if (novaVer.length() > 1 && (novaVer[0] == 'v' || novaVer[0] == 'V')) {
      numNova = novaVer.substring(1).toInt();
    } else if (novaVer.length() > 0 && novaVer[0] >= '0' && novaVer[0] <= '9') {
      numNova = novaVer.toInt();
    }

    if (novaVer.length() == 0 || novaVer == String(BOLT_VERSAO) || numNova <= numAtual) {
      algumOkSemNovidade = true;
      codErro[idx] = 0;
      if (idx == 0) {
        dispClr();
        txtAt(0, 12, "1/2 ORIG: "); display.print(novaVer.length() > 0 ? novaVer.substring(0, 9) : String("vazio"));
        txtAt(0, 28, "Sem nova versao.");
        txtAt(0, 44, "Testa vo...");
        showDelay(900);
      }
      continue;
    }

    // Nova versao encontrada neste repositorio! Baixar latest.bin
    dispClr();
    txtAt(0, 8, "NOVA VERSAO: "); display.print(novaVer.substring(0, 8));
    txtAt(0, 22, "De: "); display.print(nomesRepo[idx]);
    txtAt(0, 36, "BAIXANDO .BIN...");
    txtAt(0, 50, "NAO DESLIGUE!");
    dispShow();
    beep2(880, 60, 1320, 80);

    String binUrlNoCache = String(binUrls[idx]) + "?t=" + String(millis());
    if (!http.begin(client, binUrlNoCache)) {
      codErro[idx] = -101;
      dispClr();
      txtAt(0, 18, "Falha no link .bin");
      strAt(0, 34, idx == 0 ? "Testa vo..." : "OTA manual...");
      showDelay(1300);
      continue;
    }

    httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
      http.end();
      client.stop();
      codErro[idx] = httpCode;
      dispClr();
      txtAt(0, 18, "Erro .bin HTTP "); display.print(httpCode);
      strAt(0, 34, idx == 0 ? "Testa vo..." : "OTA manual...");
      showDelay(1400);
      continue;
    }

    int totalLen = http.getSize();
    uint32_t espacoOta = ESP.getFreeSketchSpace();
    if (Update.isRunning()) Update.end();
    Update.clearError();

    if (espacoOta == 0 || (totalLen > 0 && (uint32_t)totalLen > espacoOta)) {
      http.end();
      client.stop();
      codErro[idx] = -102;
      dispClr();
      txtAt(0, 6, "ERRO ESPACO OTA!");
      txtAt(0, 20, "Bin: "); display.print(totalLen > 0 ? totalLen / 1024 : 0); prTxt("KB");
      txtAt(0, 32, "Slot: "); display.print(espacoOta / 1024); prTxt("KB");
      strAt(0, 48, (espacoOta > 0 && idx == 0) ? "Testa vo..." : "OTA manual...");
      showDelay(2600);
      if (espacoOta == 0) return;
      continue;
    }

    bool canBegin = Update.begin(totalLen > 0 ? (size_t)totalLen : UPDATE_SIZE_UNKNOWN);
    if (!canBegin) {
      String errIni = String(Update.errorString());
      int errCod = (int)Update.getError();
      Update.clearError();
      http.end();
      client.stop();
      codErro[idx] = -103;
      dispClr();
      txtAt(0, 6, "ERRO INICIAR OTA #"); display.print(errCod);
      curAt(0, 20); display.print(errIni.substring(0, 21));
      txtAt(0, 32, "Slot: "); display.print(espacoOta / 1024); prTxt("KB");
      strAt(0, 48, idx == 0 ? "Testa vo..." : "OTA manual...");
      showDelay(2600);
      continue;
    }

    WiFiClient* stream = http.getStreamPtr();
    uint8_t buf[1024];
    size_t escrito = 0;
    int ultPct = -1;
    bool falhouEscrita = false;
    String erroEscrita = "";
    unsigned long semDados = millis();

    while (http.connected() && (totalLen <= 0 || (int)escrito < totalLen)) {
      size_t disp = stream->available();
      if (disp > 0) {
        int lido = stream->readBytes(buf, min(disp, sizeof(buf)));
        if (lido > 0) {
          size_t gravado = Update.write(buf, (size_t)lido);
          if (gravado != (size_t)lido) {
            falhouEscrita = true;
            erroEscrita = String(Update.errorString());
            break;
          }
          escrito += gravado;
          semDados = millis();
          if (totalLen > 0) {
            int pct = (int)((escrito * 100UL) / (size_t)totalLen);
            if (pct != ultPct && (pct % 5 == 0 || pct == 100)) {
              ultPct = pct;
              dispClr();
              txtAt(4, 8, "ATUALIZANDO "); display.print(novaVer.substring(0, 8));
              drR(8, 26, 112, 12);
              flR(10, 28, (pct * 108) / 100, 8);
              curAt(52, 44); display.print(pct); prTxt("%");
              dispShow();
            }
          }
        }
      } else {
        if (millis() - semDados > 15000) break;
        delay(5);
      }
    }
    http.end();
    client.stop();

    if (!falhouEscrita && escrito > 0 && (totalLen <= 0 || (int)escrito == totalLen) && Update.end(true)) {
      dispClr();
      txtAt(14, 14, "ATUALIZADO!");
      curAt(14, 28); display.print(nomesRepo[idx]);
      txtAt(14, 42, "REINICIANDO...");
      dispShow();
      beep2(1000, 100, 1400, 150);
      delay(700);
      ESP.restart();
    } else {
      String errFim = erroEscrita.length() > 0 ? erroEscrita : String(Update.errorString());
      int errCod = (int)Update.getError();
      if (Update.isRunning()) Update.end();
      Update.clearError();
      codErro[idx] = -104;
      dispClr();
      txtAt(0, 6, "ERRO OTA #"); display.print(errCod);
      curAt(0, 20); display.print(errFim.substring(0, 21));
      txtAt(0, 32, "Grav: "); display.print((unsigned long)(escrito / 1024)); prTxt("KB");
      strAt(0, 48, idx == 0 ? "Testa vo..." : "OTA manual...");
      showDelay(2800);
    }
  }

  // Se chegou aqui, nenhum dos 2 repositorios atualizou
  telaLimpa();
  if (algumOkSemNovidade) {
    txtAt(0, 4, "ATUALIZADO!");
    txtAt(0, 17, "Atual: "); display.print(F(BOLT_VERSAO));
    txtAt(0, 29, "Orig: ");
    if (verEncontrada[0].length() > 0) display.print(verEncontrada[0].substring(0, 12));
    else { prTxt("err "); display.print(codErro[0]); }
    txtAt(0, 40, "Vo:   ");
    if (verEncontrada[1].length() > 0) display.print(verEncontrada[1].substring(0, 12));
    else { prTxt("err "); display.print(codErro[1]); }
    txtAt(0, 53, "OTA manual...");
    dispShow();
    beep(1100, 70);
    delay(2000);
  } else {
    txtAt(0, 6, "GITHUB FALHOU (2/2)");
    txtAt(0, 22, "Orig err: "); display.print(codErro[0]);
    txtAt(0, 34, "Vo err:   "); display.print(codErro[1]);
    txtAt(0, 50, "OTA manual...");
    showDelay(2400);
  }
}

void carregarBancoWifi(BancoWifiEEPROM &banco) {
  EEPROM.get(EEPROM_ADDR_WIFI, banco);
  if (banco.magic != EEPROM_WIFI_MAGIC || banco.qtd > MAX_WIFI_SALVOS) {
    memset(&banco, 0, sizeof(banco));
    banco.magic = EEPROM_WIFI_MAGIC;
    banco.qtd = 0;
    return;
  }
  // Remove entradas corrompidas (lixo de EEPROM ou caracteres invalidos / so numeros longos)
  int validas = 0;
  for (int i = 0; i < banco.qtd; i++) {
    banco.redes[i].ssid[32] = '\0';
    banco.redes[i].senha[64] = '\0';
    int len = strlen(banco.redes[i].ssid);
    bool ok = (len > 0 && len <= 32);
    int qtdDig = 0;
    for (int k = 0; k < len && ok; k++) {
      unsigned char ch = (unsigned char)banco.redes[i].ssid[k];
      if (ch < 32 || ch > 126) ok = false;
      if (ch >= '0' && ch <= '9') qtdDig++;
    }
    // Se tiver mais de 10 caracteres e for apenas numeros/lixo, ignora
    if (len >= 10 && qtdDig == len) ok = false;
    if (ok) {
      if (validas != i) banco.redes[validas] = banco.redes[i];
      validas++;
    }
  }
  if (validas != banco.qtd) {
    banco.qtd = validas;
    EEPROM.put(EEPROM_ADDR_WIFI, banco);
    EEPROM.commit();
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
  telaLimpa();
  txtAt(10, 26, "BUSCANDO REDES...");
  dispShow();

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
        telaLimpa();
        txtAt(4, 10, "REDE SALVA ACHADA!");
        curAt(4, 24); display.print(ssidEscolhido);
        txtAt(4, 44, "Conectando... [B]Sair");
        dispShow();

        WiFi.begin(ssidEscolhido.c_str(), senhaEscolhida.c_str());
        unsigned long tIni = millis();
        while (millis() - tIni < 10000) {
          if (WiFi.status() == WL_CONNECTED) { conectou = true; break; }
          if (btnB()) {
            while (btnB()) delay(10);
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
      if (d2 == 2 || p2Baixo) { selRede = (selRede + 1) % totalOp; beep(560, 15); esperarVoltarAoCentro(); }
      if (d2 == 0 || p2Cima) { selRede = (selRede - 1 + totalOp) % totalOp; beep(620, 15); esperarVoltarAoCentro(); }
      if (btnB()) {
        beep(380, 40);
        while (btnB()) delay(10);
        WiFi.scanDelete();
        WiFi.mode(WIFI_OFF);
        return;
      }
      if (selRede < primVis) primVis = selRede;
      if (selRede >= primVis + 4) primVis = selRede - 3;

      telaLimpa();
      txtAt(0, 0, "REDES ("); display.print(n > 0 ? n : 0); prTxt(") [B]Volta");
      lnH(0, 9, 128);
      for (int k = 0; k < 4; k++) {
        int rIdx = primVis + k;
        if (rIdx >= totalOp) break;
        strAt(2, 13 + k * 12, selRede == rIdx ? ">" : " ");
        if (rIdx == totalOp - 1) {
          prTxt("Modo AP (Direto)");
        } else {
          String nm = WiFi.SSID(rIdx);
          if (nm.length() > 17) nm = nm.substring(0, 17);
          display.print(nm);
        }
      }
      dispShow();

      if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
        while (botaoAPressionado() || botao8Pressionado() || p2BotaoA) delay(10);
        beep(860, 45);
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
    telaLimpa();
    txtAt(10, 24, "LIGANDO MODO AP...");
    dispShow();
    WiFi.mode(WIFI_AP);
    WiFi.softAP("BoltConsole_OTA", "12345678");
    ip = WiFi.softAPIP();
  } else {
    if (!conectou) {
      telaLimpa();
      txtAt(4, 16, "CONECTANDO EM:");
      curAt(4, 28); display.print(ssidEscolhido);
      txtAt(4, 46, "[B] Cancelar");
      dispShow();

      WiFi.mode(WIFI_STA);
      WiFi.begin(ssidEscolhido.c_str(), senhaEscolhida.c_str());
      unsigned long tIni = millis();
      while (millis() - tIni < 12000) {
        if (WiFi.status() == WL_CONNECTED) { conectou = true; break; }
        if (btnB()) {
          while (btnB()) delay(10);
          break;
        }
        delay(100);
      }
      if (!conectou) {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        dispClr();
        txtAt(8, 22, "FALHA AO CONECTAR!");
        txtAt(8, 36, "Verifique a senha.");
        dispShow();
        beep(200, 250);
        delay(1400);
        return;
      }
      // Conectou com sucesso -> salva nome da rede e senha na EEPROM!
      salvarRedeWifiEEPROM(ssidEscolhido, senhaEscolhida);
    }
    ip = WiFi.localIP();
    beep2(1000, 80, 1320, 100);
    verificarEAtualizarGitHub();
  }

  WebServer server(80);
  bool atualizou = false;
  bool updateFalhou = false;
  int updateErroCod = 0;
  String updateErroMsg = "";
  size_t updateBytes = 0;

  server.on("/", HTTP_GET, [&]() {
    String h = "<!DOCTYPE html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
      "<title>Bolt OTA</title><style>body{font:16px sans-serif;background:#111;color:#fff;text-align:center;padding:20px}"
      "form{background:#222;padding:18px;border-radius:8px;display:inline-block}</style>"
      "<h3>Bolt OTA</h3><p>Ver:" + String(BOLT_VERSAO) +
      " | App:" + String((unsigned long)(ESP.getSketchSize()/1024)) + "K"
      " | Slot:" + String((unsigned long)(ESP.getFreeSketchSpace()/1024)) + "K</p>"
      "<form method=POST action=/update enctype=multipart/form-data>"
      "<input type=file name=update accept=.bin required><br><br>"
      "<input type=submit value=Atualizar></form>";
    server.send(200, "text/html", h);
  });

  server.on("/update", HTTP_POST, [&]() {
    int errCod = (updateErroCod != 0) ? updateErroCod : (int)Update.getError();
    bool ok = !updateFalhou && !Update.hasError() && updateBytes > 0;
    String resp;
    if (ok) {
      resp = "OK! Recebidos " + String((unsigned long)updateBytes) + " bytes. Reiniciando Bolt Console...";
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain; charset=utf-8", resp);
      atualizou = true;
    } else {
      String errStr = updateErroMsg.length() > 0 ? updateErroMsg : String(Update.errorString());
      uint32_t slotOta = ESP.getFreeSketchSpace();
      uint32_t tamAtual = ESP.getSketchSize();
      resp = "ERRO #" + String(errCod) + ": " + errStr + "\n";
      resp += "Rec:" + String((unsigned long)(updateBytes/1024)) + "K Slot:" + String((unsigned long)(slotOta/1024)) + "K App:" + String((unsigned long)(tamAtual/1024)) + "K Ver:" + String(BOLT_VERSAO);
      if (slotOta == 0) resp += "\nSem particao OTA (use min_spiffs via USB)";
      else if (errCod == UPDATE_ERROR_SPACE || updateBytes > slotOta) resp += "\n.bin maior que o slot OTA";
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain; charset=utf-8", resp);

      telaLimpa();
      txtAt(0, 4, "ERRO OTA #"); display.print(errCod);
      lnH(0, 14, 128);
      curAt(0, 19); display.print(errStr.substring(0, 21));
      if (errStr.length() > 21) {
        curAt(0, 30); display.print(errStr.substring(21, 42));
      }
      txtAt(0, 43, "Rec:"); display.print((unsigned long)(updateBytes / 1024));
      prTxt("K Slot:"); display.print((unsigned long)(slotOta / 1024)); prTxt("K");
      txtAt(0, 55, "[B] Sair  ou reenvie");
      dispShow();

      if (Update.isRunning()) Update.end();
      Update.clearError();
    }
  }, [&]() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      updateFalhou = false;
      updateErroCod = 0;
      updateErroMsg = "";
      updateBytes = 0;
      if (Update.isRunning()) Update.end();
      Update.clearError();

      telaLimpa();
      txtAt(8, 16, "RECEBENDO .BIN...");
      curAt(4, 30); display.print(upload.filename.substring(0, 20));
      txtAt(8, 46, "NAO DESLIGUE!");
      dispShow();

      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        updateFalhou = true;
        updateErroCod = (int)Update.getError();
        updateErroMsg = String(Update.errorString());
      }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (!updateFalhou) {
        size_t gravado = Update.write(upload.buf, upload.currentSize);
        if (gravado != upload.currentSize) {
          updateFalhou = true;
          updateErroCod = (int)Update.getError();
          updateErroMsg = String(Update.errorString());
        } else {
          updateBytes += gravado;
        }
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (!updateFalhou) {
        if (updateBytes == 0) {
          if (Update.isRunning()) Update.end();
          updateFalhou = true;
          updateErroCod = 0;
          updateErroMsg = "Arquivo vazio (0 bytes)";
        } else if (!Update.end(true)) {
          updateFalhou = true;
          updateErroCod = (int)Update.getError();
          updateErroMsg = String(Update.errorString());
        }
      } else {
        if (Update.isRunning()) Update.end();
      }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
      updateFalhou = true;
      updateErroCod = (int)Update.getError();
      updateErroMsg = "Upload interrompido/abortado";
      if (Update.isRunning()) Update.end();
    }
  });

  server.begin();

  telaLimpa();
  txtAt(0, 0, "WI-FI CONECTADO!");
  lnH(0, 9, 128);
  txtAt(0, 14, "Rede: "); display.print(usarModoAP ? "BoltConsole_OTA" : ssidEscolhido.c_str());
  if (usarModoAP) {
    txtAt(0, 25, "Senha: 12345678");
  } else {
    txtAt(0, 25, "Abra no navegador:");
  }
  txtAt(0, 37, "http://"); display.print(ip);
  txtAt(0, 54, "[B] Desconectar/Sair");
  dispShow();

  while (true) {
    server.handleClient();
    if (atualizou) {
      telaLimpa();
      txtAt(14, 20, "ATUALIZADO!");
      txtAt(10, 36, "REINICIANDO...");
      dispShow();
      beep2(1000, 100, 1400, 150);
      delay(600);
      ESP.restart();
    }
    if (botaoBPressionado()) {
      while (botaoBPressionado()) delay(10);
      beep(380, 50);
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

  telaLimpa();
  txtAt(10, 20, "CONTROLE ANTIGO");
  txtAt(28, 34, "APAGADO!");
  dispShow();
  beep(520, 70);
  delay(700);

  const char* nomesPasso[7] = {"CIMA", "BAIXO", "ESQUERDA", "DIREITA", "BOTAO A", "BOTAO B", "BOTAO 8"};
  uint32_t* destinos[7] = {&irCima, &irBaixo, &irEsq, &irDir, &irBotaoA, &irBotaoB, &irBotao8};

  for (int i = 0; i < 7; i++) {
    // Limpa qualquer sinal antigo no buffer
    while (IrReceiver.decode()) { IrReceiver.resume(); delay(10); }

    telaLimpa();
    txtAt(0, 0, "CONTROLE TV (P2)");
    lnH(0, 9, 128);
    txtAt(0, 16, "Aperte no controle:");
    display.setTextSize(2);
    curAt(4, 30); display.print(nomesPasso[i]);
    display.setTextSize(1);
    txtAt(0, 54, "[B] Cancelar");
    dispShow();

    while (true) {
      if (digitalRead(PINO_BOTAO_SAIR) == LOW) {
        beep(360, 50);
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
          beep(980, 60);
          telaLimpa();
          curAt(20, 26); display.print(nomesPasso[i]); prTxt(" OK!");
          showDelay(450);
          break;
        }
      }
      delay(15);
    }
  }

  salvarDadosSistemaEEPROM();
  telaLimpa();
  txtAt(10, 20, "CONTROLE SALVO!");
  txtAt(8, 36, "Pronto pro 2P!");
  dispShow();
  beep2(1100, 80, 1400, 120);
  delay(1100);
}

void iniciarGravadorTela() {
  if (recServerAtivo) return;
  // Tenta conectar usando a rede Wi-Fi salva (ou abre AP proprio se nao tiver)
  WiFi.mode(WIFI_STA);
  if (WiFi.status() != WL_CONNECTED) {
    BancoWifiEEPROM banco;
    carregarBancoWifi(banco);
    for (int i = 0; i < banco.qtd && WiFi.status() != WL_CONNECTED; i++) {
      telaLimpa();
      txtAt(6, 16, "LIGANDO GRAVADOR...");
      txtAt(6, 30, banco.redes[i].ssid);
      dispShow();
      WiFi.begin(banco.redes[i].ssid, banco.redes[i].senha);
      unsigned long t0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 5000UL) {
        delay(200);
      }
    }
  }
  if (WiFi.status() == WL_CONNECTED) {
    recIpStr = WiFi.localIP().toString();
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("Bolt-Console", "12345678");
    recIpStr = WiFi.softAPIP().toString();
  }

  recServer.on("/frame", HTTP_GET, []() {
    recClienteConectado = true;
    recServer.sendHeader("Access-Control-Allow-Origin", "*");
    recServer.sendHeader("Access-Control-Expose-Headers", "X-Bolt-Freq, X-Bolt-Dur");
    recServer.sendHeader("X-Bolt-Freq", String(ultFreqGrav));
    recServer.sendHeader("X-Bolt-Dur", String(ultDurGrav));
    ultFreqGrav = 0;
    ultDurGrav = 0;
    uint8_t* buf = display.getBuffer();
    recServer.setContentLength(1024);
    recServer.send(200, "application/octet-stream", "");
    recServer.client().write(buf, 1024);
  });

  recServer.on("/", HTTP_GET, []() {
    recServer.send(200, "text/plain", "Bolt Gravador ativo! Use o site boltgovisk.github.io/Bolt-gravador/");
  });

  recServer.begin();
  recServerAtivo = true;
  gravandoTela = true;

  recClienteConectado = false;
  while (!recClienteConectado) {
    recServer.handleClient();
    telaLimpa();
    txtAt(4, 4, "GRAVADOR LIGADO!");
    lnH(0, 14, 128);
    txtAt(4, 19, "Digite IP no site:");
    curAt(4, 30); display.print(recIpStr);
    txtAt(4, 43, "Aguardando conexao...");
    txtAt(4, 54, "[B] Cancelar");
    dispShow();
    if (btnB()) {
      while (btnB()) delay(10);
      pararGravadorTela();
      return;
    }
    delay(40);
  }
  telaLimpa();
  txtAt(12, 22, "CONECTADO!");
  txtAt(8, 36, "Pode gravar no site");
  dispShow();
  beep(1046, 100);
  delay(800);
}

void pararGravadorTela() {
  gravandoTela = false;
  if (recServerAtivo) {
    recServer.stop();
    recServerAtivo = false;
  }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  recIpStr = "";
  recClienteConectado = false;
}

void rodarMenuConfiguracoes() {
  int opcaoConfig = 0, primeiroVisivel = 0;
  const int totalOpcoes = 10, visiveis = 4;
  while (true) {
    verificarInatividade();
    int direcao = lerDirecaoJoystick();
    if (direcao == 2) { opcaoConfig = (opcaoConfig + 1) % totalOpcoes; beep(560, 20); esperarVoltarAoCentro(); }
    if (direcao == 0) { opcaoConfig = (opcaoConfig - 1 + totalOpcoes) % totalOpcoes; beep(620, 20); esperarVoltarAoCentro(); }
    if (botaoBPressionado()) { beep(380, 40); delay(200); return; }

    if (opcaoConfig < primeiroVisivel) primeiroVisivel = opcaoConfig;
    if (opcaoConfig >= primeiroVisivel + visiveis) primeiroVisivel = opcaoConfig - visiveis + 1;

    telaLimpa();
    txtAt(0, 1, "AJUSTES DO SISTEMA");
    for (int k = 0; k < visiveis; k++) {
      int i = primeiroVisivel + k;
      if (i >= totalOpcoes) break;
      strAt(4, 16 + (k * 12), opcaoConfig == i ? "> " : "  ");
      if (i == 0) { prTxt("Som: "); display.print(somLigado ? "ON" : "OFF"); }
      else if (i == 1) { prTxt("Musica: "); display.print(musicaLigada ? "ON" : "OFF"); }
      else if (i == 2) { prTxt("Inv. X: "); display.print(inverterEixoX ? "SIM" : "NAO"); }
      else if (i == 3) { prTxt("Norm. Y: "); display.print(inverterEixoY ? "SIM" : "NAO"); }
      else if (i == 4) prTxt("Atualizar Wi-Fi");
      else if (i == 5) prTxt("Controle IR (P2)");
      else if (i == 6) { prTxt("Principal: "); display.print(controlePrincipalP2 ? "P2 (TV)" : "P1"); }
      else if (i == 7) { prTxt("Gravar Tela: "); display.print(gravandoTela ? "ON" : "OFF"); }
      else if (i == 8) prTxt("Resetar EEPROM");
      else if (i == 9) prTxt("Voltar");
    }
    dispShow();

    if (btnA()) {
      delay(150); while (botaoAPressionado()) delay(10);
      if (opcaoConfig == 0) { somLigado = !somLigado; salvarDadosSistemaEEPROM(); if (somLigado) beep(880, 60); }
      else if (opcaoConfig == 1) { musicaLigada = !musicaLigada; if (!musicaLigada) noTone(pinoBuzzer); salvarDadosSistemaEEPROM(); beep(760, 40); }
      else if (opcaoConfig == 2) { inverterEixoX = !inverterEixoX; salvarDadosSistemaEEPROM(); beep(760, 40); }
      else if (opcaoConfig == 3) { inverterEixoY = !inverterEixoY; salvarDadosSistemaEEPROM(); beep(760, 40); }
      else if (opcaoConfig == 4) { beep(820, 40); modoAtualizarWiFi(); }
      else if (opcaoConfig == 5) { beep(820, 40); configurarControleIR(); }
      else if (opcaoConfig == 6) { controlePrincipalP2 = !controlePrincipalP2; beep(860, 40); salvarDadosSistemaEEPROM(); }
      else if (opcaoConfig == 7) {
        if (!gravandoTela) { beep(880, 40); iniciarGravadorTela(); }
        else { beep(420, 40); pararGravadorTela(); }
      }
      else if (opcaoConfig == 8) { beep(640, 40); confirmarResetEEPROM(); }
      else if (opcaoConfig == 9) { beep(380, 40); return; }
    }
    delay(10);
  }
}

void rodarMenuNaTela() {
  emBatalhaUT = false;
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
        telaLimpa();
        txtAt(16, 26, "SOM DESATIVADO!");
        showDelay(650);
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
        telaLimpa();
        if (!codigoSecretoUsado) {
          codigoSecretoUsado = true;
          boltCoins += 15;
          salvarDadosSistemaEEPROM();
          txtAt(10, 18, "CODIGO SECRETO!");
          txtAt(14, 36, "+15 BOLT COINS!");
        } else {
          txtAt(10, 26, "MUSICA SECRETA!");
        }
        showDelay(1400);
        continue;
      }

      if (direcao == 1) { categoriaSelecionada = (categoriaSelecionada + 1) % 8; beep(660, 25); esperarVoltarAoCentro(); }
      if (direcao == 3) { categoriaSelecionada = (categoriaSelecionada - 1 + 8) % 8; beep(540, 25); esperarVoltarAoCentro(); }
      if (direcao == 0) { esperarVoltarAoCentro(); }
      if (direcao == 2 && (categoriaSelecionada == 0 || categoriaSelecionada == 1)) {
        esperarVoltarAoCentro();
        beep(700, 25);
        int lim = (categoriaSelecionada == 0) ? 33 : (jukeboxDesbloqueada ? 20 : 19);
        int selR = 0;
        int scrollR = 0;
        while (true) {
          processarControleP2();
          if (btnB()) { beep(380, 35); delay(160); break; }
          int dd = lerDirecaoJoystick();
          if (dd == 0 || p2Cima) { selR = (selR + lim - 1) % lim; beep(620, 18); esperarVoltarAoCentro(); }
          if (dd == 2 || p2Baixo) { selR = (selR + 1) % lim; beep(560, 18); esperarVoltarAoCentro(); }
          if (selR < scrollR) scrollR = selR;
          if (selR >= scrollR + 5) scrollR = selR - 4;
          if (btnA() || btn8()) {
            while (btnA() || btn8()) delay(10);
            submenuSelecionado = selR;
            emSubmenu = true;
            beep(880, 45);
            // Sai do menu e inicia direto o jogo escolhido
            return;
          }
          telaLimpa();
          txtAt(0, 0, categoriaSelecionada == 0 ? "ACAO - ACESSO RAPIDO" : "LOGICA - ACESSO RAP.");
          lnH(0, 9, 128);
          for (int k = 0; k < 5; k++) {
            int idx = scrollR + k;
            if (idx >= lim) break;
            strAt(2, 12 + k * 9, (selR == idx) ? ">" : " ");
            if (categoriaSelecionada == 0) display.print(tutoriaisAcao[idx].nome);
            else display.print(tutoriaisRaciocinio[idx].nome);
          }
          txtAt(0, 56, "A:Jogar  B:Voltar");
          dispShow();
          delay(25);
        }
        continue;
      }
      if (direcao == 2) { esperarVoltarAoCentro(); }

      if (!telaDesligadaPorInatividade) {
        telaLimpa();
        txtAt(0, 2, "LV:"); display.print(playerLevel);
        prTxt(" | Coins:"); display.print(boltCoins);
        lnH(0, 12, 128);
        display.setTextSize(2); curAt(0, 24);
        const char* cats[8] = {"> ACAO", "> LOGICA", "> MAPAS", "> ARMAZ.", "> LOJA", "> AJUSTES", "> YOUTUBE", "> GEMINI"};
        display.print(cats[categoriaSelecionada]);
        display.setTextSize(1);
        if (millis() - tempoBoot <= 5000 && somLigado) {
          txtAt(14, 54, "[B] Mudo rapido");
        } else {
          int xpNec = playerLevel * 50;
          int barW = constrain((playerXP * 72) / max(1, xpNec), 0, 72);
          txtAt(0, 54, "XP");
          drR(16, 55, 74, 7);
          if (barW > 0) flR(17, 56, barW, 5);
          curAt(93, 54); display.print(playerXP); prTxt("/"); display.print(xpNec);
        }
        dispShow();
      }

      if (btnA() || (botao8Pressionado() && seqPos != 6)) {
        acordarTelaSeDormindo();
        beep(880, 50);
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        if (categoriaSelecionada == 4) abrirLojaItens();
        else if (categoriaSelecionada == 5) rodarMenuConfiguracoes();
        else if (categoriaSelecionada == 6) abrirMiniYouTube();
        else if (categoriaSelecionada == 7) abrirGeminiHub();
        else { emSubmenu = true; submenuSelecionado = 0; }
      }
    } else {
      int limiteMax = 32;
      if (categoriaSelecionada == 1) limiteMax = jukeboxDesbloqueada ? 19 : 18;
      else if (categoriaSelecionada == 2) limiteMax = limiteMapasAtivo - 1;
      else if (categoriaSelecionada == 3) limiteMax = limiteMapasAtivo - 1;

      if (direcao == 1) { submenuSelecionado = (submenuSelecionado + 1) % (limiteMax + 1); beep(720, 20); esperarVoltarAoCentro(); }
      if (direcao == 3) { submenuSelecionado = (submenuSelecionado - 1 + (limiteMax + 1)) % (limiteMax + 1); beep(600, 20); esperarVoltarAoCentro(); }
      if (botaoBPressionado()) { beep(380, 45); delay(200); emSubmenu = false; continue; }

      if (direcao == 2) {
        beep(820, 30);
        esperarVoltarAoCentro();
        if (categoriaSelecionada == 0) mostrarTutorialComScroll(tutoriaisAcao[submenuSelecionado].nome, tutoriaisAcao[submenuSelecionado].explicacao);
        else if (categoriaSelecionada == 1) mostrarTutorialComScroll(tutoriaisRaciocinio[submenuSelecionado].nome, tutoriaisRaciocinio[submenuSelecionado].explicacao);
        continue;
      }

      if (!telaDesligadaPorInatividade) {
        telaLimpa();
        txtAt(0, 2, "SELECIONE");
        txtAt(0, 24, ">> ");
        if (categoriaSelecionada == 0) display.print(tutoriaisAcao[submenuSelecionado].nome);
        else if (categoriaSelecionada == 1) display.print(tutoriaisRaciocinio[submenuSelecionado].nome);
        else { prTxt("Slot "); display.print(submenuSelecionado + 1); }
        txtAt(0, 52, "[A/8] Entrar | [B] Voltar");
        dispShow();
      }

      if (btnA() || botao8Pressionado()) {
        acordarTelaSeDormindo();
        beep2(980, 50, 1240, 60);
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
    if (botaoBPressionado()) { beep(400, 50); delay(200); return -1; }
    int direcao = lerDirecaoJoystick();
    if (direcao == 0 || direcao == 2 || p2Cima || p2Baixo || botao8Pressionado()) {
      opcao = 1 - opcao; beep(500, 30); esperarVoltarAoCentro(); while (botao8Pressionado()) delay(10);
    }
    if (btnA()) {
      beep(800, 80); while (botaoAPressionado()) delay(10); return opcao;
    }
    telaLimpa();
    curAt(10, 2); display.print(tituloJogo); lnH(0, 12, 128);
    txtAt(10, 24, "SELECIONE O MODO:");
    strAt(15, 38, opcao == 0 ? "> " : "  "); display.print(opt1);
    strAt(15, 50, opcao == 1 ? "> " : "  "); display.print(opt2);
    dispShow(); esperarFrameMillis(20);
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
    if (abs(xSnake[0] - comidX) < 5 && abs(ySnake[0] - comidY) < 5) { pontos++; if (tamanho < 50) tamanho++; comidX = random(10, 118); comidY = random(15, 55); beep(1000, 50); }
    for (int i = 1; i < tamanho; i++) if (xSnake[0] == xSnake[i] && ySnake[0] == ySnake[i]) { beep(150, 400); darCoins(max(1, pontos), "GAME OVER"); return; }
    telaLimpa();
    txtAt(0, 0, "Pts:"); display.print(pontos); lnH(0, 10, 128);
    flR(comidX, comidY, 3, 3);
    for (int i = 0; i < tamanho; i++) desenharPlayerEmJogo(xSnake[i], ySnake[i]);
    showDelay(100);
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
    if (bY <= 12 || bY >= 61) { vY = -vY; beep(500, 15); }
    if (bX <= 8 && bY >= p1Y && bY <= p1Y + 16) { vX = abs(vX); beep(800, 20); }
    if (bX >= 118 && bY >= p2Y && bY <= p2Y + 16) { vX = -abs(vX); beep(800, 20); }
    if (bX < 0) { pts2++; bX = 64; bY = 34; vX = 3; beep(220, 100); }
    if (bX > 128) { pts1++; bX = 64; bY = 34; vX = -3; beep(1100, 100); }
    if (pts1 >= 5) { darCoins(15, "P1 VENCEU!"); return; }
    if (pts2 >= 5) { darCoins(3, modo == 1 ? "P2 VENCEU!" : "CPU VENCEU!"); return; }
    telaLimpa();
    curAt(44, 0); display.print(pts1); prTxt(" x "); display.print(pts2);
    lnH(0, 10, 128);
    flR(4, p1Y, 3, 16);
    flR(121, p2Y, 3, 16);
    flR(bX, bY, 3, 3);
    dispShow(); esperarFrameMillis(25);
  }
}

void jogarFlappyBird() {
  float yPassaro = 32, velocidade = 0; const float gravidade = 0.5f, pulo = -4.5f;
  int xCano = 128, yCanoAltura = random(15, 35), larguraCano = 12, abertura = 25, pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(true, true) || botaoBPressionado()) { pararMusicaFundo(); return; }
    if (lerDirecaoJoystick() == 0 || btnA() || botao8Pressionado()) { velocidade = pulo; beep(800, 30); }
    velocidade += gravidade; yPassaro += velocidade; xCano -= 3;
    if (xCano < -larguraCano) { xCano = 128; yCanoAltura = random(15, 35); pontos++; beep(1200, 40); }
    if (yPassaro > 62 || yPassaro < 10 || (xCano < 26 && xCano + larguraCano > 16 && (yPassaro < yCanoAltura || yPassaro > yCanoAltura + abertura))) {
      beep(150, 400); darCoins(max(1, pontos * 2), "GAME OVER"); return;
    }
    telaLimpa();
    txtAt(0, 0, "Pts:"); display.print(pontos); lnH(0, 10, 128);
    desenharPlayerEmJogo(16, (int)yPassaro);
    flR(xCano, 12, larguraCano, yCanoAltura - 12);
    flR(xCano, yCanoAltura + abertura, larguraCano, 64 - (yCanoAltura + abertura));
    dispShow(); esperarFrameMillis(30);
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
    if (xBola <= 0 || xBola >= 126) { velX = -velX; beep(500, 20); }
    if (yBola <= 12) { velY = -velY; beep(500, 20); }
    if (yBola >= 56 && yBola <= 60 && xBola >= xRaquete && xBola <= xRaquete + 24) { velY = -velY; beep(800, 30); }
    if (yBola > 64) { beep(150, 400); darCoins(max(1, pontos), "GAME OVER"); return; }
    int bx = xBola / 13, by = (yBola - 15) / 5;
    if (by >= 0 && by < 4 && bx >= 0 && bx < 10 && blocos[by][bx]) {
      blocos[by][bx] = false; velY = -velY; pontos++; beep(1000, 40);
      if (pontos >= 40) { darCoins(40, "ZEROU BREAKOUT!"); return; }
    }
    telaLimpa();
    txtAt(0, 0, "BREAKOUT Pts:"); display.print(pontos); lnH(0, 10, 128);
    flR(xRaquete, 58, 24, 4); flR(xBola, yBola, 3, 3);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 10; j++) if (blocos[i][j]) flR(j * 13 + 1, i * 5 + 14, 11, 4);
    dispShow(); esperarFrameMillis(25);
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
    if ((direcao == 0 || btnA() || botao8Pressionado()) && yTiro < 0) { xTiro = xNave + 4; yTiro = 50; beep(880, 40); }
    if (yTiro >= 0) { yTiro -= 5; if (yTiro < 12) yTiro = -1; }
    alienX += dirAlien; if (alienX > 112 || alienX < 5) dirAlien = -dirAlien;
    if (random(0, 50) == 0 && yTiroAlien < 0) { xTiroAlien = alienX + 5; yTiroAlien = alienY + 6; }
    if (yTiro >= alienY && yTiro <= alienY + 6 && xTiro >= alienX && xTiro <= alienX + 10) { pontos++; yTiro = -1; alienX = random(10, 90); beep(1200, 80); }
    if (yTiroAlien >= 0) {
      yTiroAlien += 3;
      if (yTiroAlien >= 54 && xTiroAlien >= xNave && xTiroAlien <= xNave + 10) {
        vidas--; yTiroAlien = -1; beep(150, 400);
        if (vidas <= 0) { darCoins(max(1, pontos * 2), "GAME OVER"); return; }
      }
      if (yTiroAlien > 64) yTiroAlien = -1;
    }
    telaLimpa();
    txtAt(0, 0, "Pts:"); display.print(pontos); prTxt(" V:"); display.print(vidas); lnH(0, 10, 128);
    flR(xNave, 57, 9, 2);
    if (yTiro >= 0) lnV(xTiro, yTiro, 3);
    if (yTiroAlien >= 0) lnV(xTiroAlien, yTiroAlien, 3);
    flR(alienX, alienY, 10, 6); dispShow(); esperarFrameMillis(20);
  }
}

void jogarSemaforo() {
  telaLimpa();
  txtAt(15, 20, "APERTE [A] P/ INICIAR"); dispShow();
  while (!botaoAPressionado() && !botao8Pressionado()) { processarControleP2(); if (botaoBPressionado()) return; delay(10); }
  while (botaoAPressionado() || botao8Pressionado()) delay(10);
  dispClr(); txtAt(30, 25, "PREPARE-SE..."); dispShow();
  int tempoEspera = random(2000, 6000); unsigned long inicio = millis();
  while (millis() - inicio < (unsigned long)tempoEspera) {
    processarControleP2();
    if (btnA() || botao8Pressionado()) { beep(150, 400); darCoins(0, "QUEIMOU LARGADA!"); return; }
    delay(5);
  }
  beep(1200, 200); unsigned long tempoVerde = millis();
  dispClr(); txtAt(45, 30, "JA!"); dispShow();
  while (!botaoAPressionado() && !p2BotaoA && !botao8Pressionado()) { processarControleP2(); if (botaoBPressionado()) return; delay(5); }
  unsigned long tempoReacao = millis() - tempoVerde; beep(900, 100);
  dispClr(); txtAt(20, 20, "TEMPO: "); display.print(tempoReacao); prTxt(" ms"); showDelay(1500);
  darCoins(tempoReacao < 350 ? 10 : 4, "REFLEXO OK!");
}

void jogarDinoRun() {
  float dinoY = 44, velY = 0; const float gravidade = 0.6f, pulo = -5.5f; bool noChao = true; int cactoX = 128, pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    if ((lerDirecaoJoystick() == 0 || btnA() || botao8Pressionado()) && noChao) { velY = pulo; noChao = false; beep(700, 30); }
    velY += gravidade; dinoY += velY; if (dinoY >= 44) { dinoY = 44; velY = 0; noChao = true; }
    cactoX -= 4; if (cactoX < -8) { cactoX = 128; pontos++; beep(1000, 30); }
    if (cactoX < 24 && cactoX > 12 && dinoY >= 38) { beep(150, 400); darCoins(max(1, pontos * 2), "GAME OVER"); return; }
    telaLimpa();
    txtAt(0, 0, "Pts:"); display.print(pontos); lnH(0, 10, 128);
    desenharPlayerEmJogo(16, (int)dinoY); flR(cactoX, 46, 6, 8); dispShow(); esperarFrameMillis(20);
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
        beep(620, 20);
        for (int r = GH - 1; r >= 0; r--) {
          bool cheia = true;
          for (int c = 0; c < GW; c++) if (grid[r][c] == 0) cheia = false;
          if (cheia) {
            pontos += 10;
            beep(1200, 80);
            for (int rr = r; rr > 0; rr--)
              for (int c = 0; c < GW; c++) grid[rr][c] = grid[rr - 1][c];
            for (int c = 0; c < GW; c++) grid[0][c] = 0;
            r++;
          }
        }
        px = 4; py = 0;
        if (grid[py][px] != 0) { beep(150, 400); darCoins(max(1, pontos / 2), "GAME OVER"); return; }
      }
    }
    telaLimpa();
    txtAt(0, 0, "TETRIS");
    txtAt(0, 14, "Pts:"); display.print(pontos);
    drR(44, 2, GW * 5 + 2, GH * 5 + 2);
    for (int r = 0; r < GH; r++)
      for (int c = 0; c < GW; c++)
        if (grid[r][c]) flR(45 + c * 5, 3 + r * 5, 4, 4);
    flR(45 + px * 5, 3 + py * 5, 4, 4);
    dispShow(); esperarFrameMillis(20);
  }
}

void jogarGeometryDash() {
  float pY = 44, velY = 0; bool noChao = true; int obstaculoX = 128, pontos = 0;
  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }
    int direcao = lerDirecaoJoystick();
    if ((botaoAPressionado() || direcao == 0 || p2BotaoA || botao8Pressionado()) && noChao) { velY = -6.0f; noChao = false; beep(800, 20); }
    velY += 0.65f; pY += velY; if (pY >= 44) { pY = 44; velY = 0; noChao = true; }
    obstaculoX -= 5; if (obstaculoX < -8) { obstaculoX = 128; pontos++; beep(1100, 30); }
    if (obstaculoX < 24 && obstaculoX > 10 && pY >= 38) { beep(150, 400); darCoins(max(1, pontos * 2), "BATEU NO ESPINHO!"); return; }
    telaLimpa();
    txtAt(0, 0, "GEOMETRY DASH | Pts:"); display.print(pontos);
    lnH(0, 52, 128); desenharPlayerEmJogo(16, (int)pY);
    display.fillTriangle(obstaculoX, 52, obstaculoX + 4, 44, obstaculoX + 8, 52, SSD1306_WHITE); dispShow(); esperarFrameMillis(20);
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
      pontosMapa[pLin][pCol] = false; pontosComidos++; beep(1200, 15);
      if (pontosComidos >= 32) { darCoins(35, "ZEROU PAC-MAN!"); return; }
    }
    if (abs(pacX - fantasmaX) < 5 && abs(pacY - fantasmaY) < 5) { beep(150, 400); darCoins(max(1, pontosComidos), "FANTASMA PEGOU!"); return; }
    telaLimpa();
    txtAt(0, 0, "PAC-MAN | Pts:"); display.print(pontosComidos); lnH(0, 10, 128);
    drR(4, 14, 120, 48);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 8; j++) if (pontosMapa[i][j]) pxW(12 + (j * 14), 18 + (i * 10));
    flC(pacX, pacY, 3); flR(fantasmaX - 3, fantasmaY - 3, 6, 6); dispShow(); esperarFrameMillis(30);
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
    if (meteoroY > 60) { meteoroY = 14; meteoroX = random(8, 120); score++; beep(1100, 25); }
    if (meteoroY >= 52 && abs(meteoroX - playerX) < 6) { beep(160, 400); darCoins(max(1, score / 2), "GAME OVER"); return; }
    telaLimpa();
    txtAt(0, 0, "DODGE Pts:"); display.print(score); lnH(0, 10, 128);
    flR(meteoroX, meteoroY, 5, 5); desenharPlayerEmJogo(playerX, 54); dispShow(); esperarFrameMillis(30);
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
    if (abs(px - cx) < 6 && abs(py - cy) < 6) { pontos++; cx = random(10, 118); cy = random(16, 56); beep(1250, 35); }
    telaLimpa();
    txtAt(0, 0, "RUSH Pts:"); display.print(pontos); curAt(76, 0); display.print((fim - millis()) / 1000); prTxt("s");
    lnH(0, 10, 128); flC(cx, cy, 2); desenharPlayerEmJogo(px, py); dispShow(); esperarFrameMillis(25);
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
    if ((dir == 3 || p2Esq) && faixaPlayer > 0) { faixaPlayer--; beep(600, 15); esperarVoltarAoCentro(); }
    if ((dir == 1 || p2Dir) && faixaPlayer < 2) { faixaPlayer++; beep(600, 15); esperarVoltarAoCentro(); }
    bool turbo = (btnA() || botao8Pressionado());
    int passo = turbo ? vel + 2 : vel;
    for (int i = 0; i < 2; i++) {
      carroY[i] += passo;
      if (carroY[i] > 64) { carroY[i] = random(-25, 10); carroFaixa[i] = random(0, 3); score += turbo ? 2 : 1; if (score % 15 == 0 && vel < 6) vel++; beep(1000, 15); }
      if (carroFaixa[i] == faixaPlayer && carroY[i] >= 42 && carroY[i] <= 58) { beep(150, 400); darCoins(max(1, score / 2), "BATEU O CARRO!"); return; }
    }
    telaLimpa();
    txtAt(0, 0, "TURBO Pts:"); display.print(score);
    if (turbo) { txtAt(86, 0, "[NITRO]"); }
    lnH(0, 10, 128);
    lnV(28, 12, 52); lnV(100, 12, 52);
    int px = 36 + (faixaPlayer * 24);
    flR(px, 48, 8, 12);
    for (int i = 0; i < 2; i++) if (carroY[i] >= 10) drR(36 + (carroFaixa[i] * 24), carroY[i], 8, 12);
    dispShow(); esperarFrameMillis(30);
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
    telaLimpa();
    txtAt(26, 16, "BOSS "); display.print(bIdx + 1); prTxt("/4");
    display.setTextSize(2);
    curAt(8, 32); display.print(nomesBoss[bIdx]);
    dispShow();
    beep2(320 + bIdx * 100, 120, 520 + bIdx * 120, 160);
    delay(900);

    while (bossHP > 0) {
      atualizarMusicaFundo(false);
      processarControleP2();
      if (verificarPauseOuSair(false) || botaoBPressionado()) { pararMusicaFundo(); return; }

      int dir = lerDirecaoJoystick();
      if ((dir == 3 || p2Esq) && px > 4) px -= 4;
      if ((dir == 1 || p2Dir) && px < 116) px += 4;
      if ((dir == 0 || btnA() || botao8Pressionado()) && tiroY < 0) {
        tiroX = px + 4; tiroY = 50;
        beep(950, 18);
      }

      if (tiroY >= 0) {
        tiroY -= 5;
        if (tiroY <= 24 && tiroX >= bossX && tiroX <= bossX + bossW) {
          bossHP--; tiroY = -1;
          beep(1300, 25);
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
            beep(150, 260);
            if (vidas <= 0) { darCoins(5 + bIdx * 6, "DERROTADO!"); return; }
          }
          if (bTiroY[k] > 64 || bTiroX[k] < 0 || bTiroX[k] > 127) bTiroY[k] = -1;
        }
      }

      telaLimpa();
      curAt(0, 0); display.print(nomesBoss[bIdx]);
      txtAt(70, 0, "HP:"); display.print(bossHP);
      txtAt(108, 0, "V:"); display.print(vidas);
      lnH(0, 9, 128);

      // Visual diferente para cada boss
      if (bIdx == 0) {
        flR(bossX, 14, bossW, 9);
      } else if (bIdx == 1) {
        flR(bossX, 14, 10, 9);
        flR(bossX + bossW - 10, 14, 10, 9);
        lnH(bossX + 10, 18, bossW - 20);
      } else if (bIdx == 2) {
        drR(bossX, 13, bossW, 11);
        flR(bossX + 6, 16, bossW - 12, 5);
      } else {
        display.fillTriangle(bossX, 14, bossX + bossW, 14, bossX + bossW / 2, 25, SSD1306_WHITE);
      }

      flR(px, 54, 9, 5);
      if (tiroY >= 0) lnV(tiroX, tiroY, 4);
      for (int k = 0; k < 3; k++) if (bTiroY[k] >= 0) flC(bTiroX[k], bTiroY[k], 2);
      dispShow();
      esperarFrameMillis(24);
    }

    // Bonus entre bosses
    vidas = min(4, vidas + 1);
    beep2(1100, 120, 1400, 160);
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
      beep(540, 30);
      esperarVoltarAoCentro();
      while (botao8Pressionado()) delay(10);
    }
    if (btnA()) {
      beep(860, 70);
      while (btnA()) delay(10);
      break;
    }
    telaLimpa();
    txtAt(8, 2, "SF x MK - MODO");
    lnH(0, 12, 128);
    const char* modos[3] = {"1P VS CPU", "2P VS PLAYER", "1P VS 2P (GAUNTLET)"};
    for (int i = 0; i < 3; i++) {
      strAt(8, 22 + i * 13, modo == i ? "> " : "  ");
      display.print(modos[i]);
    }
    dispShow();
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
        beep(620, 25);
        esperarVoltarAoCentro();
      }
      if (botaoAPressionado() || botao8Pressionado()) {
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        beep(940, 60);
        etapaSel = 1;
        ultimoMovP2 = millis();
      }
    } else if (modo == 1) {
      // Modo 2P: SO o P2 (controle da TV / Serial) escolhe o personagem dele!
      if ((p2Esq || p2Dir) && millis() - ultimoMovP2 > 260) {
        p2Char = (p2Char + (p2Esq ? 3 : 1)) % 4;
        beep(620, 25);
        ultimoMovP2 = millis();
      }
      if ((p2BotaoA || p2Botao8) && millis() - ultimoMovP2 > 260) {
        beep(940, 60);
        while (p2BotaoA || p2Botao8) { processarControleP2(); delay(10); }
        break;
      }
    } else {
      // Modo 1P vs CPU / Gauntlet: P1 escolhe o rival
      int d = lerDirecaoJoystick();
      if (d == 3 || d == 1) {
        p2Char = (p2Char + (d == 3 ? 3 : 1)) % 4;
        beep(620, 25);
        esperarVoltarAoCentro();
      }
      if (botaoAPressionado() || botao8Pressionado()) {
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        beep(940, 60);
        break;
      }
    }

    telaLimpa();
    curAt(4, 2);
    if (etapaSel == 0) prTxt("ESCOLHA P1");
    else display.print(modo == 1 ? "ESCOLHA P2 (TV)" : "ESCOLHA RIVAL");
    lnH(0, 12, 128);
    display.setTextSize(2);
    curAt(12, 20);
    int curC = (etapaSel == 0) ? p1Char : p2Char;
    display.print(nomesChar[curC]);
    display.setTextSize(1);
    curAt(4, 40); display.print(descChar[curC]);
    txtAt(4, 52, "P1:"); display.print(nomesChar[p1Char]);
    prTxt(" vs "); display.print(nomesChar[p2Char]);
    dispShow();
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

  beep2(520, 80, 780, 100);

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    unsigned long agora = millis();

    if (botaoBPressionado()) {
      pararMusicaFundo();
      beep(320, 120);
      delay(200);
      return;
    }

    unsigned long decorrido = agora - inicioPartida;
    if (decorrido >= duracaoMs) {
      if (p1HP >= p2HP) { beep(1240, 200); darCoins(25, "TEMPO: P1 WINS!"); }
      else { beep(220, 300); darCoins(5, "TEMPO: RIVAL!"); }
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
    if (dir1 == 0 && p1Y >= 54) { p1Vy = -5.8f; beep(680, 25); }

    // Ataque normal no botao A (diferente por personagem)
    if (botaoAPressionado() && agora > p1Cd && !p1Def) {
      p1AtkTipo = (p1Char == 1) ? 2 : 1; // SCORP chute/lanca longa, outros soco/golpe
      p1AtkTimer = 7;
      p1Cd = agora + (p1Char == 3 ? 340 : 260);
      beep(p1Char == 3 ? 520 : 920, 40);
      float alcance = (p1Char == 1) ? 31.0f : (p1Char == 3 ? 25.0f : 27.0f);
      int danoNormal = (p1Char == 3) ? 10 : (p1Char == 1 ? 7 : 8);
      if (abs(p1X - p2X) <= alcance && abs(p1Y - p2Y) < 18) {
        aplicarDano(true, danoNormal, face1 * 8);
        beep(1400, 45);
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
        beep(p1Char == 0 ? 1150 : 1420, 70);
      } else if (p1Char == 1) {
        // SCORP: Corrente longa (puxa e da dano moderado)
        beep(820, 70);
        if (abs(p1X - p2X) <= 46.0f && abs(p1Y - p2Y) < 20) {
          aplicarDano(true, 8, -face1 * 12); // puxa o rival pra perto
          beep(1300, 50);
        }
      } else {
        // TITAN: Onda de choque no chao (alcance medio, empurra)
        beep(240, 100);
        if (abs(p1X - p2X) <= 38.0f && p2Y >= 48) {
          aplicarDano(true, 9, face1 * 16);
          beep(1100, 50);
        }
      }
    }

    // Atualiza projetil Hadouken do P1 (dano = 7 para nao ser apelao)
    if (p1ProjAtivo) {
      p1ProjX += p1ProjDir * 4.5f;
      if (abs(p1ProjX - p2X) < 8 && abs(p2Y - 54) < 16) {
        p1ProjAtivo = false;
        aplicarDano(true, 7, p1ProjDir * 6);
        beep(1480, 50);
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
        beep(820, 35);
        float alc2 = (p2Char == 1) ? 31.0f : 27.0f;
        int dano2 = (p2Char == 3) ? 10 : 7;
        if (abs(p1X - p2X) <= alc2 && abs(p1Y - p2Y) < 18) {
          aplicarDano(false, dano2, face2 * 8);
          beep(500, 50);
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
          beep(p2Char == 0 ? 1050 : 1320, 70);
        } else if (p2Char == 1) {
          beep(760, 70);
          if (abs(p1X - p2X) <= 46.0f && abs(p1Y - p2Y) < 20) {
            aplicarDano(false, 8, -face2 * 12);
            beep(520, 50);
          }
        } else {
          beep(240, 100);
          if (abs(p1X - p2X) <= 38.0f && p1Y >= 48) {
            aplicarDano(false, 9, face2 * 16);
            beep(460, 50);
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
        beep(700, 50);
      } else if (abs(dist) > 22 && p2AtkTimer == 0) {
        p2X += (dist > 0 ? -1.8f : 1.8f);
        p2Def = false;
      } else if (agora > p2Cd) {
        if (random(0, 10) < 2) { p2Def = true; p2Cd = agora + 350; }
        else {
          p2Def = false; p2AtkTipo = 1; p2AtkTimer = 7;
          p2Cd = agora + (modo == 2 ? 420 : 560);
          if (abs(dist) <= 28.0f) { aplicarDano(false, 6, face2 * 8); beep(460, 45); }
        }
      }
    }

    if (p2ProjAtivo) {
      p2ProjX += p2ProjDir * 4.2f;
      if (abs(p2ProjX - p1X) < 8 && abs(p1Y - 54) < 16) {
        p2ProjAtivo = false;
        aplicarDano(false, 6, p2ProjDir * 6);
        beep(380, 50);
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
        beep(1100, 140);
      } else {
        beep(1318, 220);
        darCoins(30, "K.O. / FATALITY!");
        return;
      }
    }
    if (p1HP <= 0) {
      beep(170, 350);
      darCoins(4, "DERROTADO!");
      return;
    }

    telaLimpa();
    lnH(0, 58, 128);

    // Barras de HP e tempo
    drR(1, 1, 52, 6);
    flR(2, 2, max(0, (p1HP * 50) / 65), 4);
    drR(75, 1, 52, 6);
    int w2 = max(0, (p2HP * 50) / 65);
    flR(76 + (50 - w2), 2, w2, 4);
    curAt(56, 1);
    if (segRestantes < 10) prTxt("0");
    display.print(segRestantes);

    // Indicador de cooldown do especial (8) do P1
    curAt(2, 9);
    if (agora >= p1EspCd) prTxt("[8]OK");
    else { prTxt("CD:"); display.print((p1EspCd - agora) / 1000 + 1); prTxt("s"); }

    auto desenharLutadorMK = [&](int x, int y, int dir, int atkTimer, int atkTipo, bool def, bool preenchido, int ch) {
      flC(x, y - 16, 3);
      if (preenchido) flR(x - 3, y - 12, 6, 9);
      else drR(x - 3, y - 12, 6, 9);

      if (def) {
        lnV(x + dir * 5, y - 15, 12);
        lnV(x - 2, y - 3, 7);
        lnV(x + 2, y - 3, 7);
        return;
      }

      if (atkTimer > 0 && atkTipo == 1) {
        int reach = (ch == 3) ? 16 : 19;
        drL(x + dir * 3, y - 10, x + dir * reach, y - 10);
        flR(x + dir * reach - 2, y - 12, 4, 4);
      } else if (atkTimer > 0 && atkTipo == 2) {
        drL(x + dir * 3, y - 9, x + dir * 24, y - 9);
      } else if (atkTimer > 0 && atkTipo == 3) {
        if (ch == 1) drL(x + dir * 4, y - 10, x + dir * 36, y - 10);
        else if (ch == 3) lnH(x - 24, 56, 48);
        else drL(x + dir * 3, y - 10, x + dir * 10, y - 10);
      }
      lnV(x - 2, y - 3, 7);
      lnV(x + 2, y - 3, 7);
    };

    desenharLutadorMK((int)p1X, (int)p1Y, face1, p1AtkTimer, p1AtkTipo, p1Def, false, p1Char);
    desenharLutadorMK((int)p2X, (int)p2Y, face2, p2AtkTimer, p2AtkTipo, p2Def, true, p2Char);

    // Desenha Hadouken / Bola de Gelo
    if (p1ProjAtivo) {
      drC((int)p1ProjX, 44, 4);
      flC((int)p1ProjX, 44, 2);
    }
    if (p2ProjAtivo) {
      drC((int)p2ProjX, 44, 4);
      flC((int)p2ProjX, 44, 2);
    }

    dispShow();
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
          beep(1250, 70);
          zonaX = random(28, 82);
        } else {
          erros++;
          beep(200, 120);
        }
      }

      telaLimpa();
      txtAt(16, 4, "CLIQUE [A] NA ZONA!");
      txtAt(14, 18, "Acertos:"); display.print(acertos); prTxt("/"); display.print(acertosNec);
      txtAt(78, 18, "Erros:"); display.print(erros); prTxt("/2");

      // Barra e zona alvo
      drR(10, 34, 108, 12);
      flR(zonaX, 35, zonaW, 10);
      // Indicador correndo
      display.fillRect(barX - 1, 31, 3, 18, SSD1306_BLACK);
      lnV(barX, 31, 18);
      dispShow();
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
    if (btnA()) {
      while (botaoAPressionado()) delay(10);
      for (int i = 0; i < 4; i++) {
        if (abs(curX - pX[i]) < 9 && abs(curY - pY[i]) < 9) {
          if (minigameFisgar(pTipo[i])) {
            peixesBolsa++;
            valorBolsa += (pTipo[i] == 0 ? 4 : (pTipo[i] == 1 ? 8 : 18));
            beep(1400, 90);
          } else {
            telaLimpa();
            txtAt(22, 28, "O PEIXE ESCAPOU!");
            showDelay(650);
          }
          pX[i] = random(14, 114); pY[i] = random(18, 52); pTipo[i] = random(0, 3);
          break;
        }
      }
    }
    telaLimpa();
    txtAt(0, 0, "PESCA:"); display.print(peixesBolsa); txtAt(62, 0, "Bolsa:"); display.print(valorBolsa);
    for (int i = 0; i < 4; i++) drC(pX[i], pY[i], 3);
    drR(curX - 4, curY - 4, 9, 9);
    dispShow(); esperarFrameMillis(25);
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
      beep2(480, 60, 760, 70);
      while (botao8Pressionado()) delay(10);
    }

    for (int i = 0; i < 3; i++) {
      alvos[i].yaw += alvos[i].vx;
      if (alvos[i].yaw < -52 || alvos[i].yaw > 52) alvos[i].vx = -alvos[i].vx;
    }

    if ((btnA()) && municao > 0) {
      while (btnA()) delay(10);
      municao--;
      recuoFrames = 5;
      flashFrames = 3;
      beep2(1100, 25, 260, 35);

      for (int i = 0; i < 3; i++) {
        float sx = 64.0f + (alvos[i].yaw - camYaw) * 2.0f;
        float sy = 32.0f + (alvos[i].pitch - camPitch) * 1.6f;
        int raio = constrain((int)(14.0f / alvos[i].dist), 4, 12);
        if (hypot(sx - 64.0f, sy - 32.0f) <= raio + 2) {
          int ganho = (alvos[i].dist > 2.0f) ? 10 : 5;
          pontos += ganho;
          beep(1450, 45);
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

    telaLimpa();

    // HUD topo
    txtAt(0, 0, "FPS:"); display.print(pontos);
    txtAt(52, 0, "BALA:"); display.print(municao);
    curAt(102, 0); display.print((fim - millis()) / 1000); prTxt("s");
    lnH(0, 9, 128);

    // Linha do horizonte e grade de perspectiva 3D
    int horizY = constrain(34 - (int)(camPitch * 0.9f), 14, 52);
    lnH(0, horizY, 128);
    for (int g = -3; g <= 3; g++) {
      int gxTop = 64 + g * 20 - (int)(camYaw * 0.8f);
      int gxBot = 64 + g * 46 - (int)(camYaw * 1.6f);
      drL(gxTop, horizY, gxBot, 63);
    }

    // Alvos em 3D (tamanho conforme distancia)
    for (int i = 0; i < 3; i++) {
      int sx = (int)(64.0f + (alvos[i].yaw - camYaw) * 2.0f);
      int sy = (int)(32.0f + (alvos[i].pitch - camPitch) * 1.6f);
      int r = constrain((int)(14.0f / alvos[i].dist), 4, 12);
      if (sx + r < 0 || sx - r > 127 || sy + r < 10 || sy - r > 63) continue;
      display.fillCircle(sx, sy, r, SSD1306_BLACK);
      drC(sx, sy, r);
      if (r >= 6) drC(sx, sy, r / 2);
      flC(sx, sy, 1);
    }

    // Mira central (crosshair)
    lnH(59, 32, 4);
    lnH(66, 32, 4);
    lnV(64, 27, 4);
    lnV(64, 34, 4);

    // Arma em primeira pessoa na base da tela com recuo e flash
    int gunOffX = (dir == 3 ? -3 : (dir == 1 ? 3 : 0));
    int gunY = 46 + recuoFrames * 2;
    int gx = 64 + gunOffX;
    // Cano e corpo da arma em perspectiva
    display.fillTriangle(gx - 10, 64, gx - 4, gunY, gx + 4, gunY, SSD1306_BLACK);
    display.fillTriangle(gx + 10, 64, gx + 4, gunY, gx - 10, 64, SSD1306_BLACK);
    drL(gx - 10, 64, gx - 4, gunY);
    drL(gx + 10, 64, gx + 4, gunY);
    lnH(gx - 4, gunY, 9);
    lnV(gx, gunY - 2, 3); // massa de mira

    if (flashFrames > 0) {
      drL(gx, gunY - 2, gx - 7, gunY - 9);
      drL(gx, gunY - 2, gx + 7, gunY - 9);
      drL(gx, gunY - 2, gx, gunY - 12);
    }

    if (municao == 0) {
      txtAt(32, 13, "[8] RECARREGAR");
    }

    dispShow();
    esperarFrameMillis(24);
  }
  darCoins(max(1, pontos / 3), "FIM FPS!");
}

// --- JOGOS DE RACIOCINIO ---

void desenharSwooshNike(int x, int y) {
  drL(x, y + 5, x + 3, y + 8);
  drL(x + 1, y + 5, x + 3, y + 7);
  drL(x + 3, y + 8, x + 11, y + 1);
  drL(x + 3, y + 7, x + 10, y + 1);
  drL(x + 3, y + 6, x + 9, y + 1);
}

void jogarJogoDaSenha() {
  int segredo[4];
  for (int i = 0; i < 4; i++) segredo[i] = random(0, 10);

  int palpite[4] = {0, 0, 0, 0};
  int feedback[4] = {0, 0, 0, 0};
  bool mostrouFeedback = false;
  int pos = 0;
  int tentativas = 8;

  beep2(NOTE_C5, 90, NOTE_E5, 90);

  while (tentativas > 0) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) {
      pararMusicaFundo();
      beep(NOTE_C4, 120);
      delay(200);
      return;
    }

    int dir = lerDirecaoJoystick();
    if (dir == 0) { palpite[pos] = (palpite[pos] + 1) % 10; beep(620, 25); esperarVoltarAoCentro(); }
    if (dir == 2) { palpite[pos] = (palpite[pos] + 9) % 10; beep(520, 25); esperarVoltarAoCentro(); }
    if (dir == 3) { pos = (pos + 3) % 4; beep(440, 20); esperarVoltarAoCentro(); }
    if (dir == 1) { pos = (pos + 1) % 4; beep(480, 20); esperarVoltarAoCentro(); }

    if (btnA() || botao8Pressionado()) {
      while (btnA() || botao8Pressionado()) delay(10);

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
        beep2(NOTE_C5, 110, NOTE_E5, 110);
        beep(NOTE_Gs, 220);
        darCoins(25, "SENHA QUEBRADA!");
        return;
      }

      tentativas--;
      if (certos > 0) {
        beep2(980, 90, 1240, 120);
      } else {
        beep(220, 180);
      }
    }

    telaLimpa();
    txtAt(0, 0, "SENHA | Tent:");
    display.print(tentativas);
    txtAt(92, 0, "[A] OK");
    lnH(0, 10, 128);

    for (int i = 0; i < 4; i++) {
      int boxX = 8 + i * 29;
      if (i == pos) drR(boxX, 14, 20, 24);
      display.setTextSize(2);
      curAt(boxX + 4, 18);
      display.print(palpite[i]);

      if (mostrouFeedback) {
        display.setTextSize(1);
        if (feedback[i] == 3) desenharSwooshNike(boxX + 4, 44);
        else if (feedback[i] == 2) { txtAt(boxX + 7, 46, "*"); }
        else if (feedback[i] == 1) { txtAt(boxX + 7, 46, "X"); }
      }
    }
    dispShow();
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
          if (p > 0) flR(x + c * scale, y + r * scale, scale, scale);
          else if ((r + c) % 2 == 0 || r == 5 || c == 0 || c == 5) flR(x + c * scale, y + r * scale, scale, scale);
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

  beep2(NOTE_G4, 80, NOTE_C5, 110);

  while (true) {
    atualizarMusicaFundo(true);
    processarControleP2();
    if (botaoBPressionado()) {
      pararMusicaFundo();
      beep(NOTE_C4, 120);
      delay(200);
      return;
    }

    if (turnoBrancas) {
      int dir = lerDirecaoJoystick();
      if (dir == 0) { curR = (curR + 7) % 8; beep(520, 15); esperarVoltarAoCentro(); }
      if (dir == 2) { curR = (curR + 1) % 8; beep(520, 15); esperarVoltarAoCentro(); }
      if (dir == 3) { curC = (curC + 7) % 8; beep(520, 15); esperarVoltarAoCentro(); }
      if (dir == 1) { curC = (curC + 1) % 8; beep(520, 15); esperarVoltarAoCentro(); }

      if (btnA() || botao8Pressionado()) {
        while (btnA() || botao8Pressionado()) delay(10);

        if (selR == -1) {
          if (board[curR][curC] > 0) {
            selR = curR; selC = curC;
            pecaSegurada = board[curR][curC];
            statusMsg = "SOLTAR ONDE?";
            beep(880, 45);
          } else {
            statusMsg = "SO BRANCAS";
            beep(260, 90);
          }
        } else {
          if (curR == selR && curC == selC) {
            selR = -1; selC = -1; pecaSegurada = 0;
            statusMsg = "SOLTOU";
            beep(420, 40);
          } else if (movimentoLegal(board, selR, selC, curR, curC)) {
            bool capturou = (board[curR][curC] != 0);
            board[curR][curC] = board[selR][selC];
            board[selR][selC] = 0;
            if (curR == 0 && board[curR][curC] == 1) board[curR][curC] = 5;

            selR = -1; selC = -1; pecaSegurada = 0;
            turnoBrancas = false;
            iaPensando = true;
            iaJogaEm = millis() + random(500, 2001);

            if (capturou) { beep2(1180, 70, 1420, 90); }
            else { beep(760, 60); }

            if (materialInsuficiente(board)) {
              darCoins(12, "EMPATE MATERIAL!");
              return;
            }
            if (emXeque(board, false)) {
              if (!temMovimentoLegal(board, false)) {
                beep2(NOTE_C5, 120, NOTE_E5, 120); beep(NOTE_Gs, 260);
                darCoins(40, "XEQUE-MATE!");
                return;
              }
              statusMsg = "XEQUE! IA...";
              beep(1320, 140);
            } else if (!temMovimentoLegal(board, false)) {
              darCoins(15, "AFOGAMENTO!");
              return;
            } else {
              statusMsg = "IA PENSANDO";
            }
          } else {
            statusMsg = "ILEGAL!";
            beep(200, 120);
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
      beep(capturou ? 460 : 580, capturou ? 90 : 60);

      if (materialInsuficiente(board)) {
        darCoins(12, "EMPATE MATERIAL!");
        return;
      }
      if (emXeque(board, true)) {
        if (!temMovimentoLegal(board, true)) {
          beep(180, 350);
          darCoins(5, "MATE PRETAS!");
          return;
        }
        statusMsg = "XEQUE EM VC";
        beep(320, 160);
      } else if (!temMovimentoLegal(board, true)) {
        darCoins(10, "EMPATE!");
        return;
      } else {
        statusMsg = "SUA VEZ";
      }
    }

    telaLimpa();

    const int cell = 8;
    for (int r = 0; r < 8; r++) {
      for (int c = 0; c < 8; c++) {
        int x = c * cell;
        int y = r * cell;
        bool escura = ((r + c) % 2 == 1);
        if (escura) drR(x, y, cell, cell);
        int8_t p = board[r][c];
        if (p != 0) desenharSpritePeca(x + 1, y + 1, p, 1, escura);
      }
    }

    if (selR != -1) drR(selC * cell, selR * cell, cell, cell);
    drR(curC * cell + 1, curR * cell + 1, cell - 2, cell - 2);

    txtAt(68, 1, "MAO:");
    drR(68, 10, 20, 20);
    int8_t pecaMostrar = (pecaSegurada != 0) ? pecaSegurada : board[curR][curC];
    if (pecaMostrar != 0) {
      desenharSpritePeca(72, 14, pecaMostrar, 2, false);
    }

    curAt(68, 33);
    if (pecaSegurada != 0) display.print(nomePeca(pecaSegurada));
    else prTxt("---");
    curAt(68, 44);
    display.print(statusMsg);
    txtAt(68, 55, "[B] Sair");

    dispShow();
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
    if (dir == 0) { sel = (sel + 3) % 4; beep(550, 20); esperarVoltarAoCentro(); }
    if (dir == 2) { sel = (sel + 1) % 4; beep(500, 20); esperarVoltarAoCentro(); }
    if (btnA() || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (sel == fioCerto) { beep(1200, 200); darCoins(15, "BOMBA DESARMADA!"); return; }
      beep(140, 500); darCoins(0, "BOOM!"); return;
    }
    telaLimpa();
    txtAt(0, 0, "CORTA FIOS");
    for (int i = 0; i < 4; i++) {
      strAt(12, 18 + i * 11, sel == i ? "> FIO " : "  FIO ");
      display.print(i + 1);
    }
    dispShow(); esperarFrameMillis(25);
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

    if (btnA() || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (mina[cy][cx]) { beep(140, 500); darCoins(max(1, seguros), "EXPLODIU!"); return; }
      if (!revelado[cy][cx]) { revelado[cy][cx] = true; seguros++; beep(950, 30); }
      if (seguros >= 18) { darCoins(25, "CAMPO LIMPO!"); return; }
    }

    telaLimpa();
    txtAt(0, 0, "MINAS | Seg:"); display.print(seguros);
    for (int r = 0; r < 5; r++) {
      for (int c = 0; c < 5; c++) {
        int x = 34 + c * 12, y = 13 + r * 10;
        if (revelado[r][c]) drR(x, y, 10, 8);
        else flR(x, y, 10, 8);
      }
    }
    drR(32 + cx * 12, 11 + cy * 10, 14, 12);
    dispShow(); esperarFrameMillis(25);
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
    if (btnA() || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (g[cy][cx] == 0) { g[cy][cx] = turno; turno = -turno; beep(750, 40); }
    }
    for (int i = 0; i < 3; i++) {
      int sL = g[i][0] + g[i][1] + g[i][2], sC = g[0][i] + g[1][i] + g[2][i];
      if (sL == 3 || sC == 3) { darCoins(15, "X VENCEU!"); return; }
      if (sL == -3 || sC == -3) { darCoins(5, "O VENCEU!"); return; }
    }
    int d1 = g[0][0] + g[1][1] + g[2][2], d2 = g[0][2] + g[1][1] + g[2][0];
    if (d1 == 3 || d2 == 3) { darCoins(15, "X VENCEU!"); return; }
    if (d1 == -3 || d2 == -3) { darCoins(5, "O VENCEU!"); return; }
    telaLimpa();
    txtAt(0, 0, "VELHA");
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) {
      curAt(38 + c * 20, 16 + r * 15);
      display.print(g[r][c] == 1 ? "X" : (g[r][c] == -1 ? "O" : "."));
    }
    drR(35 + cx * 20, 13 + cy * 15, 13, 13);
    dispShow(); esperarFrameMillis(25);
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
      if (btnA() || botao8Pressionado()) {
        while (botaoAPressionado() || botao8Pressionado()) delay(10);
        if (pal == resp) { pontos++; beep(1100, 80); }
        else { beep(200, 250); }
        break;
      }
      telaLimpa();
      txtAt(0, 0, "MATH "); display.print(q + 1); prTxt("/8 Pts:"); display.print(pontos);
      curAt(16, 20); display.print(a); prTxt(" + "); display.print(b); prTxt(" = ?");
      display.setTextSize(2); curAt(44, 38); display.print(pal);
      dispShow(); esperarFrameMillis(25);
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
    if (btnA() || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      tela[cy][cx] = 1 - tela[cy][cx];
    }
    telaLimpa();
    txtAt(0, 0, "PIXEL ART [B] Sair");
    for (int r = 0; r < 6; r++) for (int c = 0; c < 16; c++) if (tela[r][c]) flR(c * 8, 13 + r * 8, 6, 6);
    drR(cx * 8, 13 + cy * 8, 8, 8);
    dispShow(); esperarFrameMillis(25);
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
      beep(700, 25);
    }
    telaLimpa();
    txtAt(0, 0, "2048 Score:"); display.print(score);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      curAt(4 + c * 31, 14 + r * 12);
      if (g[r][c]) display.print(g[r][c]); else prTxt(".");
    }
    dispShow(); esperarFrameMillis(30);
  }
}

void jogarMemoria() {
  int seq[10], len = 1;
  for (int i = 0; i < 10; i++) seq[i] = random(0, 4);
  while (len <= 10) {
    for (int i = 0; i < len; i++) {
      dispClr(); display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
      curAt(48, 22);
      const char* setas[4] = {"^", ">", "v", "<"};
      display.print(setas[seq[i]]); dispShow();
      beep(500 + seq[i] * 180, 260); delay(160);
    }
    for (int i = 0; i < len; i++) {
      int entrada = -1;
      while (entrada == -1) {
        if (botaoBPressionado()) return;
        entrada = lerDirecaoJoystick(); esperarFrameMillis(15);
      }
      esperarVoltarAoCentro();
      if (entrada != seq[i]) { beep(160, 400); darCoins(len * 2, "ERROU SEQ!"); return; }
      beep(900, 120);
    }
    len++; delay(500);
  }
  darCoins(30, "MEMORIA TOP!");
}

void jogarReflexoDuplo() {
  telaLimpa();
  txtAt(10, 24, "AGUARDE O AGORA..."); dispShow();
  delay(random(1800, 4200));
  dispClr(); display.setTextSize(2); txtAt(32, 22, "AGORA!"); dispShow();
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
      mao += random(1, 11); beep(850, 60);
      if (mao > 21) { darCoins(0, "ESTOUROU!"); return; }
      if (mao == 21) { darCoins(25, "BLACKJACK!"); return; }
    }
    if (dir == 1) {
      int banca = random(16, 22);
      if (mao >= banca) darCoins(15, "VOCE GANHOU!");
      else darCoins(2, "BANCA GANHOU");
      return;
    }
    telaLimpa();
    txtAt(0, 0, "21 | Mao: "); display.print(mao);
    txtAt(0, 28, "[A/Cima] Comprar");
    txtAt(0, 42, "[Dir] Parar");
    dispShow(); esperarFrameMillis(25);
  }
}

// =========================================================================
// FUGA DA PRISAO 3D (Escape Room Multi-Salas em Primeira Pessoa!)
// 6 Salas: 1.Cela -> 2.Enfermaria -> 3.Refeitorio -> 4.Sala Guarda -> 5.Subsolo -> 6.Saida!
// Joy: Andar/Girar | A/8: Interagir | B: Sair
// =========================================================================
void jogarFugaPrisao() {
  // Mapa 20x16 com 6 salas bem definidas e interconectadas:
  // 0=vazio, 1=parede, 2=porta trancada(chave cela), 3=chave cela
  // 4=alavanca A, 5=alavanca B, 6=porta seguranca(2 alavancas)
  // 7=pista senha(427), 8=painel senha, 9=SAIDA
  // 10=cartao acesso(Enfermaria), 11=porta cartao(Guarda)
  // 12=nota dica(Refeitorio), 13=porta final(Subsolo->Saida)
  const int W = 20, H = 16;
  uint8_t mapa[H][W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,9,1},
    {1,0,3,0,2,0,1,1,0,1,0,1,1,0,1,0,1,1,0,1},
    {1,0,0,0,1,0,0,10,0,1,0,0,12,0,1,0,0,8,0,1},
    {1,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,4,0,1,0,1,1,1,11,1,1,1,0,1,1,1,13,1,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,1},
    {1,1,1,1,1,0,1,0,1,1,1,0,1,0,1,1,1,1,0,1},
    {1,0,0,0,1,0,1,0,0,0,1,0,1,0,1,0,0,0,0,1},
    {1,0,7,0,1,0,1,1,1,0,1,0,6,0,1,0,5,0,0,1},
    {1,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,0,1,1,1,0,1,1,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  };

  float px = 2.0f, py = 1.5f;   // Comeca na Sala 1: Cela
  float ang = 0.0f;
  bool temChave = false;
  bool temCartao = false;
  bool alavA = false, alavB = false;
  bool viuPista = false;
  bool saidaLiberada = false;
  int senhaCerta[3] = {4, 2, 7};
  String msg = "Sala 1: Ache a chave!";
  unsigned long msgAte = millis() + 3000UL;

  while (true) {
    atualizarMusicaFundo(false);
    processarControleP2();
    if (btnB()) { pararMusicaFundo(); delay(180); return; }

    int dir = lerDirecaoJoystick();
    float vel = 0.12f;
    if (dir == 3 || p2Esq) ang -= 0.09f;
    if (dir == 1 || p2Dir) ang += 0.09f;
    float nx = px, ny = py;
    if (dir == 0 || p2Cima) { nx += cosf(ang) * vel; ny += sinf(ang) * vel; }
    if (dir == 2 || p2Baixo) { nx -= cosf(ang) * vel; ny -= sinf(ang) * vel; }

    int tx = (int)nx, ty = (int)ny;
    if (tx >= 0 && tx < W && ty >= 0 && ty < H) {
      uint8_t cel = mapa[ty][tx];
      if (cel == 0 || cel == 3 || cel == 4 || cel == 5 || cel == 7 || cel == 8 || cel == 9 || cel == 10 || cel == 12) {
        px = nx; py = ny;
      }
    }

    // Identifica a sala atual pela posicao
    const char* nomeSala = "SUBSOLO";
    if (px < 5 && py < 5) nomeSala = "S1:CELA";
    else if (px < 10 && py < 5) nomeSala = "S2:ENFERM.";
    else if (px < 15 && py < 5) nomeSala = "S3:REFEIT.";
    else if (px >= 15 && py < 6) nomeSala = "S6:SAIDA";
    else if (px >= 6 && px <= 13 && py >= 6 && py <= 11) nomeSala = "S4:GUARDA";
    else if (py >= 9) nomeSala = "S5:SUBSOLO";

    // Celula diretamente a frente (interacao)
    int fx = (int)(px + cosf(ang) * 0.85f);
    int fy = (int)(py + sinf(ang) * 0.85f);
    uint8_t frente = (fx >= 0 && fx < W && fy >= 0 && fy < H) ? mapa[fy][fx] : 1;

    if (btnA() || botao8Pressionado() || p2BotaoA) {
      while (btnA() || botao8Pressionado() || p2BotaoA) { processarControleP2(); delay(10); }
      int mx = (int)px, my = (int)py;
      uint8_t aqui = mapa[my][mx];
      uint8_t alvo = (frente >= 2 && frente <= 13) ? frente : aqui;
      int ax = (frente >= 2 && frente <= 13) ? fx : mx;
      int ay = (frente >= 2 && frente <= 13) ? fy : my;

      if (alvo == 3) {
        temChave = true; mapa[ay][ax] = 0; beep(1046, 80);
        msg = "Pegou CHAVE da cela!"; msgAte = millis() + 2500UL;
      } else if (alvo == 2) {
        if (temChave) {
          mapa[ay][ax] = 0; beep(880, 120);
          msg = "Grade ABERTA! S2:ENF"; msgAte = millis() + 2500UL;
        } else {
          beep(180, 80); msg = "Trancada! Ache chave"; msgAte = millis() + 2000UL;
        }
      } else if (alvo == 10) {
        temCartao = true; mapa[ay][ax] = 0; beep(1100, 80);
        msg = "Pegou CARTAO GUARDA!"; msgAte = millis() + 2500UL;
      } else if (alvo == 11) {
        if (temCartao) {
          mapa[ay][ax] = 0; beep(920, 120);
          msg = "Sala GUARDA aberta!"; msgAte = millis() + 2500UL;
        } else {
          beep(180, 80); msg = "Precisa do CARTAO!"; msgAte = millis() + 2200UL;
        }
      } else if (alvo == 12) {
        viuPista = true; beep(1000, 70);
        msg = "Refeit.: Senha 4?7"; msgAte = millis() + 3000UL;
      } else if (alvo == 4) {
        alavA = true; mapa[ay][ax] = 0; beep(740, 80);
        msg = alavB ? "2/2 Alav.! Porta S4!" : "Alavanca A ativada!"; msgAte = millis() + 2500UL;
      } else if (alvo == 5) {
        alavB = true; mapa[ay][ax] = 0; beep(740, 80);
        msg = alavA ? "2/2 Alav.! Porta S4!" : "Alavanca B ativada!"; msgAte = millis() + 2500UL;
      } else if (alvo == 6 || alvo == 13) {
        if (alavA && alavB) {
          mapa[ay][ax] = 0; beep(988, 130);
          msg = "Porta seg. ABERTA!"; msgAte = millis() + 2500UL;
        } else {
          beep(180, 80); msg = "Ative Alav. A e B!"; msgAte = millis() + 2200UL;
        }
      } else if (alvo == 7) {
        viuPista = true; beep(1175, 90);
        msg = "Pista na parede: 427"; msgAte = millis() + 3500UL;
      } else if (alvo == 8 && !saidaLiberada) {
        int dig[3] = {0, 0, 0};
        int pos = 0;
        while (true) {
          processarControleP2();
          if (btnB()) { delay(150); break; }
          int dd = lerDirecaoJoystick();
          if (dd == 0 || p2Cima) { dig[pos] = (dig[pos] + 1) % 10; beep(620, 20); delay(140); }
          if (dd == 2 || p2Baixo) { dig[pos] = (dig[pos] + 9) % 10; beep(520, 20); delay(140); }
          if (dd == 1 || p2Dir) { pos = (pos + 1) % 3; beep(700, 20); delay(140); }
          if (dd == 3 || p2Esq) { pos = (pos + 2) % 3; beep(700, 20); delay(140); }
          if (btnA() || botao8Pressionado() || p2BotaoA) {
            while (btnA() || botao8Pressionado() || p2BotaoA) delay(10);
            if (dig[0] == senhaCerta[0] && dig[1] == senhaCerta[1] && dig[2] == senhaCerta[2]) {
              saidaLiberada = true; mapa[ay][ax] = 0; beep(1318, 160);
              msg = "SAIDA LIBERADA!"; msgAte = millis() + 3000UL;
            } else {
              beep(160, 120);
              msg = viuPista ? "Errado! Pista: 427" : "Senha incorreta!"; msgAte = millis() + 2500UL;
            }
            break;
          }
          telaLimpa();
          txtAt(18, 4, "PAINEL DA SAIDA");
          lnH(0, 14, 128);
          for (int k = 0; k < 3; k++) {
            int bx = 28 + k * 28;
            if (k == pos) drR(bx - 4, 22, 18, 22);
            display.setTextSize(2);
            curAt(bx, 26); display.print(dig[k]);
            display.setTextSize(1);
          }
          txtAt(6, 54, "Joy:Muda A:OK B:Volta");
          dispShow(); delay(25);
        }
      } else if (alvo == 9) {
        if (saidaLiberada) {
          pararMusicaFundo();
          beep(1046, 120); delay(100); beep(1318, 200);
          darCoins(60, "ESCAPOU DAS 6 SALAS!");
          return;
        } else {
          beep(180, 80); msg = "Use o painel (427)!"; msgAte = millis() + 2200UL;
        }
      }
    }

    // --- RENDERIZACAO 3D (Raycasting) ---
    telaLimpa();
    for (int col = 0; col < 128; col += 2) {
      float rayAng = ang - 0.55f + (col / 128.0f) * 1.10f;
      float rx = px, ry = py;
      float rdx = cosf(rayAng) * 0.09f, rdy = sinf(rayAng) * 0.09f;
      float dist = 0.09f;
      uint8_t hit = 0;
      for (int s = 0; s < 120; s++) {
        rx += rdx; ry += rdy; dist += 0.09f;
        int ix = (int)rx, iy = (int)ry;
        if (ix < 0 || ix >= W || iy < 0 || iy >= H) { hit = 1; break; }
        uint8_t c = mapa[iy][ix];
        if (c != 0) { hit = c; break; }
      }
      if (hit > 0) {
        float distCorr = dist * cosf(rayAng - ang);
        if (distCorr < 0.25f) distCorr = 0.25f;
        int alt = (int)(38.0f / distCorr);
        if (alt > 44) alt = 44;
        int y0 = 32 - alt / 2;
        if (hit == 1) {
          if (((int)(rx * 4 + ry * 4) % 2 == 0) || col % 4 == 0) lnV(col, y0, alt);
        } else if (hit == 2 || hit == 6 || hit == 11 || hit == 13) {
          if (col % 4 == 0) lnV(col, y0, alt);
          lnH(col, y0, 2); lnH(col, y0 + alt - 1, 2);
        } else {
          drR(col, y0 + alt / 4, 2, max(3, alt / 2));
        }
      }
    }

    // Mira central
    pxW(64, 32); pxW(63, 32); pxW(65, 32); pxW(64, 31); pxW(64, 33);

    // HUD superior: nome da sala + itens
    txtAt(0, 0, nomeSala);
    txtAt(58, 0, temChave ? "C" : "-");
    txtAt(66, 0, temCartao ? "K" : "-");
    txtAt(74, 0, alavA ? "A" : "-");
    txtAt(82, 0, alavB ? "B" : "-");

    // Mini-mapa no canto superior direito
    int mx0 = 104, my0 = 0;
    for (int r = 0; r < H; r++) {
      for (int c = 0; c < W; c++) {
        if (mapa[r][c] == 1) pxW(mx0 + c, my0 + r);
      }
    }
    pxW(mx0 + (int)px, my0 + (int)py);

    // HUD inferior: mensagem ou dica de interacao
    if (millis() < msgAte) {
      txtAt(0, 56, msg.c_str());
    } else if (frente == 3) txtAt(0, 56, "A: Pegar Chave");
    else if (frente == 2) txtAt(0, 56, temChave ? "A: Abrir Grade" : "Grade trancada");
    else if (frente == 10) txtAt(0, 56, "A: Pegar Cartao");
    else if (frente == 11) txtAt(0, 56, temCartao ? "A: Abrir Guarda" : "Precisa Cartao");
    else if (frente == 12) txtAt(0, 56, "A: Ler Nota");
    else if (frente == 4) txtAt(0, 56, "A: Alavanca A");
    else if (frente == 5) txtAt(0, 56, "A: Alavanca B");
    else if (frente == 6 || frente == 13) txtAt(0, 56, (alavA && alavB) ? "A: Abrir Porta" : "Falta alavanca");
    else if (frente == 7) txtAt(0, 56, "A: Ler Pista");
    else if (frente == 8) txtAt(0, 56, "A: Painel Senha");
    else if (frente == 9) txtAt(0, 56, saidaLiberada ? "A: ESCAPAR!" : "Saida trancada");
    else txtAt(0, 56, "Joy:Anda/Gira A:Usa");

    dispShow();
    esperarFrameMillis(28);
  }
}


// =========================================================================
// JOGO NOVO: SUPER BOLT 50 (Plataforma 2D tipo Mario c/ Puzzles - 50 Fases!)
// Cada fase concluida da 30 Bolt Coins!
// Joy: Mover | A/8/Cima: Pular / Acionar Botao | B: Sair
// =========================================================================
void jogarSuperBolt50() {
  int fase = 1;
  while (fase <= 50) {
    float px = 8, py = 46, vx = 0, vy = 0;
    bool noChao = false;
    bool temChave = false;
    bool botaoAtivado = false;

    int plat1Y = 44 - (fase % 3) * 4;
    int plat2Y = 36 - ((fase / 2) % 3) * 4;
    int plat3Y = 28 - (fase % 2) * 4;
    int chaveX = 32 + (fase * 13) % 42;
    int chaveY = plat2Y - 6;
    int botaoX = 76 + (fase * 7) % 24;
    int botaoY = plat1Y - 4;
    int portaX = 114, portaY = 42;
    int espinhoX = 48 + (fase * 11) % 36;
    bool precisaBotao = (fase % 2 == 0);

    while (true) {
      atualizarMusicaFundo(false);
      processarControleP2();
      if (btnB()) { pararMusicaFundo(); delay(180); return; }

      int d = lerDirecaoJoystick();
      vx = 0;
      if (d == 3 || p2Esq) vx = -2.2f;
      if (d == 1 || p2Dir) vx = 2.2f;
      if ((d == 0 || p2Cima || btnA() || botao8Pressionado()) && noChao) {
        vy = -5.2f; noChao = false; beep(580, 22);
      }

      vy += 0.38f;
      px += vx;
      py += vy;
      px = constrain(px, 2.0f, 122.0f);
      noChao = false;

      if (py >= 52) { py = 52; vy = 0; noChao = true; }
      if (vy >= 0 && px >= 18 && px <= 46 && py >= plat1Y - 4 && py <= plat1Y + 2) { py = plat1Y - 4; vy = 0; noChao = true; }
      if (vy >= 0 && px >= 36 && px <= 78 && py >= plat2Y - 4 && py <= plat2Y + 2) { py = plat2Y - 4; vy = 0; noChao = true; }
      if (vy >= 0 && px >= 68 && px <= 104 && py >= plat3Y - 4 && py <= plat3Y + 2) { py = plat3Y - 4; vy = 0; noChao = true; }

      if (!temChave && abs((int)px - chaveX) < 6 && abs((int)py - chaveY) < 8) {
        temChave = true; beep(1046, 60);
      }
      if (precisaBotao && !botaoAtivado && abs((int)px - botaoX) < 6 && abs((int)py - botaoY) < 8) {
        botaoAtivado = true; beep(880, 60);
      }
      if (abs((int)px - espinhoX) < 5 && py >= 49) {
        beep(180, 100);
        px = 8; py = 46; vy = 0;
      }
      bool podeSair = temChave && (!precisaBotao || botaoAtivado);
      if (podeSair && abs((int)px - portaX) < 7 && py >= portaY - 6) {
        beep(1046, 80); delay(60); beep(1318, 120);
        boltCoins += 30;
        salvarDadosSistemaEEPROM();
        telaLimpa();
        txtAt(18, 18, "FASE "); display.print(fase); prTxt("/50 OK!");
        txtAt(14, 34, "+30 BOLT COINS!");
        dispShow();
        delay(900);
        fase++;
        break;
      }

      telaLimpa();
      txtAt(0, 0, "F"); display.print(fase); prTxt("/50");
      txtAt(40, 0, temChave ? "CHV:OK" : "CHV:--");
      if (precisaBotao) txtAt(84, 0, botaoAtivado ? "BTN:OK" : "BTN:--");

      flR(0, 56, 128, 8);
      flR(18, plat1Y, 28, 3);
      flR(36, plat2Y, 42, 3);
      flR(68, plat3Y, 36, 3);
      drL(espinhoX - 3, 55, espinhoX, 49);
      drL(espinhoX, 49, espinhoX + 3, 55);
      if (!temChave) { drC(chaveX, chaveY, 2); lnH(chaveX + 2, chaveY, 3); }
      if (precisaBotao && !botaoAtivado) flR(botaoX - 3, botaoY, 6, 3);
      if (podeSair) flR(portaX - 4, portaY, 8, 14);
      else drR(portaX - 4, portaY, 8, 14);
      flR((int)px - 2, (int)py - 4, 5, 5);
      dispShow();
      esperarFrameMillis(28);
    }
  }
  darCoins(30, "50 FASES COMPLETAS!");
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
    if (btnA() || botao8Pressionado()) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      mapa[cy][cx] = (mapa[cy][cx] + 1) % 3;
      beep(780, 25);
    }
    telaLimpa();
    txtAt(0, 0, "MAPA "); display.print(slotMapa + 1);
    for (int r = 0; r < 6; r++) for (int c = 0; c < 16; c++) if (mapa[r][c] == 1) flR(c * 8, 14 + r * 8, 6, 6);
    drR(cx * 8, 14 + cy * 8, 8, 8);
    dispShow(); esperarFrameMillis(25);
  }
}

void gerenciarArmazenamento(int slot) {
  deletarMapaDaEEPROM(slot);
  telaLimpa();
  txtAt(16, 28, "SLOT "); display.print(slot + 1); prTxt(" LIMPO!");
  showDelay(1000);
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
    if (btnB()) { beep(380, 40); delay(180); return; }
    int d = lerDirecaoJoystick();
    if (d == 2 || d == 1 || p2Baixo || p2Dir) { modoBW = (modoBW + 1) % 4; beep(620, 25); esperarVoltarAoCentro(); esperarFrameMillis(150); }
    if (d == 0 || d == 3 || p2Cima || p2Esq) { modoBW = (modoBW + 3) % 4; beep(540, 25); esperarVoltarAoCentro(); esperarFrameMillis(150); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado() || p2BotaoA) { processarControleP2(); delay(10); }
      beep(920, 60);
      break;
    }
    telaLimpa();
    txtAt(16, 2, "BEDWARS 3D - MODO");
    lnH(0, 12, 128);
    for (int i = 0; i < 4; i++) {
      strAt(10, 18 + i * 11, modoBW == i ? "> " : "  ");
      display.print(nomesModo[i]);
    }
    dispShow();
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
    if (btnB()) {
      if (bPressStart == 0) bPressStart = agora;
      if (agora - bPressStart > 900) {
        beep(360, 50);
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
    if (dir == 0 || p2Cima)  { nx += cosf(pang) * vel; ny += sinf(pang) * vel; }
    if (dir == 2 || p2Baixo) { nx -= cosf(pang) * vel; ny -= sinf(pang) * vel; }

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
      beep(160, 140);
      if (suaCamaViva) {
        px = 11.5f; py = 20.2f; pang = -1.57f; hp = maxHp;
        msgHud = "CAIU NO VOID! RESPAWN"; msgAte = agora + 1300;
      } else {
        telaLimpa();
        txtAt(16, 22, "ELIMINADO NO VOID!");
        txtAt(20, 38, "Sua cama caiu!");
        showDelay(1800); return;
      }
    }

    // Raycast central para saber o que o jogador esta mirando (Loja, Cama ou Bloco)
    uint8_t alvoMira = 0;
    int alvoX = -1, alvoY = -1;
    float alvoDist = 99.0f;
    for (float d = 0.4f; d < 4.2f; d += 0.2f) {
      int tx = (int)(px + cosf(pang) * d);
      int ty = (int)(py + sinf(pang) * d);
      if (tx < 0 || tx >= 24 || ty < 0 || ty >= 24) break;
      uint8_t c = mapa[ty][tx];
      if (c >= 2 && c <= 5) {
        alvoMira = c; alvoX = tx; alvoY = ty; alvoDist = d;
        break;
      }
    }

    // BOTAO A: se mirando na Loja (3) abre a Loja; senao coloca Bloco!
    if ((btnA()) && agora - ultimoBloco > 320) {
      ultimoBloco = agora;
      if (alvoMira == 3 && alvoDist < 3.6f) {
        // Abrir Loja NPC!
        while (btnA()) { processarControleP2(); delay(10); }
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
          if (dl == 0 || p2Cima) { itemLoja = (itemLoja + 4) % 5; beep(620, 20); esperarVoltarAoCentro(); esperarFrameMillis(150); }
          if (dl == 2 || p2Baixo) { itemLoja = (itemLoja + 1) % 5; beep(560, 20); esperarVoltarAoCentro(); esperarFrameMillis(150); }
          if (btnB()) {
            while (btnB()) { processarControleP2(); delay(10); }
            break;
          }
          if (btnA() || btn8()) {
            while (btnA() || btn8()) { processarControleP2(); delay(10); }
            bool comprou = false;
            if (itemLoja == 0 && ferro >= 4) { ferro -= 4; blocos = min(64, blocos + 16); comprou = true; }
            else if (itemLoja == 1 && ferro >= 10 && nivelEspada < 1) { ferro -= 10; nivelEspada = 1; comprou = true; }
            else if (itemLoja == 2 && diamante >= 2 && nivelEspada < 2) { diamante -= 2; nivelEspada = 2; comprou = true; }
            else if (itemLoja == 3 && diamante >= 2 && nivelArmadura < 2) { diamante -= 2; nivelArmadura++; comprou = true; }
            else if (itemLoja == 4 && esmeralda >= 2 && nivelEspada < 3) { esmeralda -= 2; nivelEspada = 3; comprou = true; }
            beep(comprou ? 1046 : 220, 50);
          }
          telaLimpa();
          txtAt(0, 0, "SHEREX Fe:"); display.print(ferro);
          prTxt(" Di:"); display.print(diamante);
          prTxt(" Em:"); display.print(esmeralda);
          lnH(0, 9, 128);
          for (int i = 0; i < 5; i++) {
            strAt(0, 12 + i * 9, itemLoja == i ? ">" : " ");
            display.print(itensLoja[i]);
          }
          txtAt(0, 56, "[A] Comprar  [B] Sair");
          dispShow();
          esperarFrameMillis(25);
        }
      } else if (blocos > 0) {
        // Colocar bloco de ponte/parede na frente do jogador
        int bx = (int)(px + cosf(pang) * 1.35f);
        int by = (int)(py + sinf(pang) * 1.35f);
        if (bx >= 1 && bx < 23 && by >= 1 && by < 23) {
          if (mapa[by][bx] == 0) {
            mapa[by][bx] = 7; // cria bloco de ponte colocado sobre o void!
            blocos--;
            beep(520, 25);
            msgHud = "BLOCO PONTE COLOCADO!"; msgAte = agora + 700;
          } else if ((mapa[by][bx] == 1 || mapa[by][bx] == 7) && !(bx == (int)px && by == (int)py)) {
            mapa[by][bx] = 2; // coloca muro/protecao!
            blocos--;
            beep(460, 25);
            msgHud = "BLOCO COLOCADO!"; msgAte = agora + 700;
          }
        }
      } else {
        beep(200, 30);
        msgHud = "SEM BLOCOS! VA A LOJA"; msgAte = agora + 900;
      }
    }

    // BOTAO 8: Bater (atacar bots inimigos ou quebrar cama/bloco inimigo!)
    if ((btn8()) && agora - ultimoAtk > 350) {
      ultimoAtk = agora;
      beep(340, 30);
      int dano = (nivelEspada == 0) ? 4 : (nivelEspada == 1 ? 6 : (nivelEspada == 2 ? 8 : 11));
      bool acertouBot = false;

      for (int i = 0; i < numBots; i++) {
        if (!bots[i].vivo) continue;
        float dx = bots[i].x - px, dy = bots[i].y - py;
        float dist = hypot(dx, dy);
        float angB = atan2f(dy, dx) - pang;
        while (angB > 3.14159f) angB -= 6.28318f;
        while (angB < -3.14159f) angB += 6.28318f;
        if (dist < 2.6f && fabsf(angB) < 0.52f) {
          bots[i].hp -= dano;
          bots[i].x += (dx / max(0.2f, dist)) * 0.55f;
          bots[i].y += (dy / max(0.2f, dist)) * 0.55f;
          beep(680, 40);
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
          beep2(1046, 90, 1318, 90);
          msgHud = "CAMA INIMIGA QUEBRADA!"; msgAte = agora + 1500;
          if (camasInimigas <= 0) {
            darCoins(12, "VITORIA BEDWARS 3D!");
            telaLimpa();
            txtAt(16, 20, "VITORIA BEDWARS 3D!");
            txtAt(14, 38, "Todas camas caidas!");
            showDelay(2000); return;
          }
        } else if (alvoMira == 2 && alvoX >= 0) {
          mapa[alvoY][alvoX] = 1;
          blocos = min(64, blocos + 1);
          beep(400, 30);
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
        beep(150, 70);
        if (hp <= 0) {
          if (suaCamaViva) {
            px = 11.5f; py = 20.2f; pang = -1.57f; hp = maxHp;
            msgHud = "MORREU! RESPAWN NA CAMA"; msgAte = agora + 1300;
          } else {
            telaLimpa();
            txtAt(22, 26, "FIM DE JOGO!");
            showDelay(1600); return;
          }
        }
      }
    }

    // ===== RENDERIZACAO 3D RAYCASTER + CHAO/BORDAS + BLOCOS TEXTURIZADOS =====
    dispClr();
    // Horizonte pontilhado discreto
    for (int hx = 0; hx < 128; hx += 4) pxW(hx, 33);

    for (int col = 0; col < 32; col++) {
      float rayAng = (pang - 0.54f) + ((float)col / 31.0f) * 1.08f;
      float rx = cosf(rayAng), ry = sinf(rayAng);
      float cosCorr = cosf(rayAng - pang);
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
          hitFx = wx - floorf(wx);
          hitFy = wy - floorf(wy);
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
          float fracX = wx - floorf(wx);
          float fracY = wy - floorf(wy);
          if ((fx > 0 && mapa[fy][fx - 1] == 0 && fracX < 0.22f) ||
              (fx < 23 && mapa[fy][fx + 1] == 0 && fracX > 0.78f) ||
              (fy > 0 && mapa[fy - 1][fx] == 0 && fracY < 0.22f) ||
              (fy < 23 && mapa[fy + 1][fx] == 0 && fracY > 0.78f)) {
            ehBorda = true;
          }
        }

        if (ehBorda) {
          // Borda da ilha / ponte: linha branca forte bem visivel!
          lnH(x0, y, 4);
          lnH(x0, y + 1, 4);
        } else if (fc == 7) {
          // Bloco de ponte colocado pelo jogador: padrao xadrez/tijolo brilhante
          if (((fx + fy + (y / 2)) & 1) == 0) lnH(x0, y, 3);
          else pxW(x0 + 1, y);
        } else if (fc == 6) {
          // Gerador central
          lnH(x0, y, 3);
        } else {
          // Chao normal da ilha: pontilhado leve (contrasta com o void preto e com a borda branca)
          if (((col + (y / 2)) & 1) == 0) pxW(x0 + 1, y);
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
          flR(x0, y0, 4, bh);
          display.drawFastHLine(x0, y0 + 1, 4, SSD1306_BLACK);
        } else if (hit == 2) {
          // BLOCO COLOCADO: textura de tijolo/cubo bem clara e solida!
          display.fillRect(x0, y0, 4, h, SSD1306_BLACK); // limpa fundo
          lnH(x0, y0, 4);             // topo solido
          lnH(x0, y0 + h - 1, 4);     // base solida
          bool aresta = (hitFx < 0.14f || hitFx > 0.86f || hitFy < 0.14f || hitFy > 0.86f);
          if (aresta) {
            // Aresta vertical do cubo bem marcada
            lnV(x0, y0, h);
            lnV(x0 + 1, y0, h);
          } else {
            // Padrao de tijolos/grade dentro do bloco colocado
            for (int by = y0 + 2; by < y0 + h - 1; by += 4) {
              lnH(x0, by, 4);
              if ((((by - y0) / 4) & 1) == 0) pxW(x0 + 1, by + 2);
              else pxW(x0 + 3, by + 2);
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
      float angL = atan2f(dy, dx) - pang;
      while (angL > 3.14159f) angL -= 6.28318f;
      while (angL < -3.14159f) angL += 6.28318f;
      if (fabsf(angL) > 0.58f) continue;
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
            flR(sx + pxS * pSize, sy + pyS * pSize, pSize, pSize);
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
      float angB = atan2f(dy, dx) - pang;
      while (angB > 3.14159f) angB -= 6.28318f;
      while (angB < -3.14159f) angB += 6.28318f;
      if (fabsf(angB) > 0.56f) continue;
      int col = (int)(((angB + 0.54f) / 1.08f) * 31.0f);
      if (col < 0 || col >= 32 || d >= zBuf[col]) continue;
      int sh = (int)(36.0f / d);
      if (sh > 40) sh = 40;
      int sw = max(4, sh / 3);
      int sx = col * 4 - sw / 2;
      int sy = 34 - sh / 2;
      flR(sx, sy, sw, sh);
      if (sw >= 4) {
        display.drawPixel(sx + 1, sy + 2, SSD1306_BLACK);
        display.drawPixel(sx + sw - 2, sy + 2, SSD1306_BLACK);
      }
    }

    // Mini-mapa 17x17 no canto superior direito (mostra ilhas, pontes e void ao redor!)
    const int mmX = 110, mmY = 10;
    display.fillRect(mmX - 1, mmY - 1, 18, 18, SSD1306_BLACK);
    drR(mmX - 1, mmY - 1, 18, 18);
    for (int dy = -4; dy <= 4; dy++) {
      for (int dx = -4; dx <= 4; dx++) {
        int gx = (int)px + dx, gy = (int)py + dy;
        if (gx >= 0 && gx < 24 && gy >= 0 && gy < 24 && mapa[gy][gx] != 0) {
          int pxM = mmX + (dx + 4) * 2;
          int pyM = mmY + (dy + 4) * 2;
          if (mapa[gy][gx] == 2 || mapa[gy][gx] == 7) {
            flR(pxM, pyM, 2, 2); // bloco colocado
          } else {
            pxW(pxM, pyM);      // ilha normal
          }
        }
      }
    }
    // Jogador piscando no centro do mini-mapa
    if ((agora / 200) & 1) flR(mmX + 8, mmY + 8, 2, 2);

    // Checar se ha VOID bem na frente do jogador (aviso de borda!)
    int frX = (int)(px + cosf(pang) * 0.95f);
    int frY = (int)(py + sinf(pang) * 0.95f);
    bool pertoDoVoid = (frX < 0 || frX >= 24 || frY < 0 || frY >= 24 || mapa[frY][frX] == 0);

    // Mira personalizada + Espada na mao direita
    if (mira3DSelecionada == 1) {
      flR(63, 32, 3, 3);
    } else if (mira3DSelecionada == 2) {
      drR(61, 30, 7, 7);
      pxW(64, 33);
    } else {
      lnH(62, 33, 5);
      lnV(64, 31, 5);
    }
    drL(104, 54, 118, 40);

    // HUD superior
    display.fillRect(0, 0, 128, 9, SSD1306_BLACK);
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    txtAt(0, 0, "HP"); display.print(hp);
    prTxt(" Fe"); display.print(ferro);
    prTxt(" Bl"); display.print(blocos);
    prTxt(" C:"); display.print(camasInimigas);

    // HUD inferior (aviso de Loja, Cama ou Borda do Void)
    display.fillRect(0, 55, 128, 9, SSD1306_BLACK);
    curAt(0, 56);
    if (alvoMira == 3 && alvoDist < 3.6f) {
      prTxt("[A] LOJA SHEREX!");
    } else if (alvoMira == 5 && alvoDist < 2.5f) {
      prTxt("[8] QUEBRAR CAMA!");
    } else if (pertoDoVoid) {
      prTxt("! BORDA VOID [A]PONTE");
    } else if (agora < msgAte) {
      display.print(msgHud);
    } else {
      prTxt("A:Bloco 8:Bater B:Sair");
    }

    dispShow();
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
      beep(1100, 25);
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
        beep(1350, 40);
        ast[i].x = random(0, 2) ? 2 : 125;
        ast[i].y = random(14, 60);
        ast[i].r = random(4, 8);
      }
      if (hypot(px - ast[i].x, py - ast[i].y) < ast[i].r + 3) {
        vidas--;
        beep(160, 250);
        px = 64; py = 36;
        ast[i].x = 4; ast[i].y = 14;
        if (vidas <= 0) { darCoins(max(1, pontos / 3), "NAVE DESTRUIDA!"); return; }
      }
    }

    telaLimpa();
    txtAt(0, 0, "AST Pts:"); display.print(pontos);
    txtAt(96, 0, "V:"); display.print(vidas);
    lnH(0, 9, 128);

    for (int i = 0; i < 5; i++) drC((int)ast[i].x, (int)ast[i].y, ast[i].r);
    if (bx >= 0) flC((int)bx, (int)by, 1);
    flC((int)px, (int)py, 2);
    drL((int)px, (int)py, (int)px + faceX * 5, (int)py + faceY * 5);
    dispShow();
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
    if (dir == 0 && fy > 10) { fy -= 8; beep(680, 18); esperarVoltarAoCentro(); }
    if (dir == 2 && fy < 56) { fy += 8; beep(520, 18); esperarVoltarAoCentro(); }
    if (dir == 3 && fx > 6) { fx -= 8; beep(600, 15); esperarVoltarAoCentro(); }
    if (dir == 1 && fx < 120) { fx += 8; beep(600, 15); esperarVoltarAoCentro(); }

    for (int i = 0; i < 3; i++) {
      carroX[i] += carroV[i];
      if (carroX[i] > 134) carroX[i] = -14;
      if (carroX[i] < -14) carroX[i] = 134;
      if (abs(fy - carroY[i]) < 4 && abs(fx - (int)carroX[i]) < 10) {
        vidas--; beep(160, 260); fx = 64; fy = 56;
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
      vidas--; beep(180, 260); fx = 64; fy = 56;
      if (vidas <= 0) { darCoins(max(1, pontos * 3), "CAIU NO RIO!"); return; }
    }

    if (fy <= 10) {
      pontos++;
      beep(1200, 90);
      fx = 64; fy = 56;
    }

    telaLimpa();
    txtAt(0, 0, "FROGGER Pts:"); display.print(pontos);
    txtAt(98, 0, "V:"); display.print(vidas);
    lnH(0, 9, 128);
    lnH(0, 27, 128);
    lnH(0, 53, 128);

    for (int i = 0; i < 3; i++) flR((int)carroX[i] - 6, carroY[i] - 2, 12, 5);
    for (int i = 0; i < 2; i++) drR((int)troncoX[i], troncoY[i] - 2, 24, 5);
    desenharPlayerEmJogo(fx - 2, fy - 2);
    dispShow();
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
      beep(1050, 20);
    }

    if (bx >= 0) {
      bx += bvx; by += bvy;
      if (bx < 0 || bx > 128 || by < 10 || by > 64) bx = -1;
    }

    if (temMed && hypot(px - medX, py - medY) < 6) {
      hp = min(100, hp + 35);
      temMed = false;
      beep(1300, 60);
    }

    if (agora - lastStorm > 350) {
      lastStorm = agora;
      if (stormR > 12.0f) stormR -= 0.7f;
      if (hypot(px - 64.0f, py - 36.0f) > stormR) {
        hp -= 4;
        beep(220, 20);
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
      float ang = atan2f(alvoY - bots[i].y, alvoX - bots[i].x);
      bots[i].x += cosf(ang) * 0.75f;
      bots[i].y += sinf(ang) * 0.75f;

      if (bx >= 0 && hypot(bx - bots[i].x, by - bots[i].y) < 5) {
        bx = -1;
        bots[i].hp -= 25;
        beep(1400, 30);
        if (bots[i].hp <= 0) { bots[i].vivo = false; kills++; }
      }
      if (hypot(px - bots[i].x, py - bots[i].y) < 5) {
        hp -= 2;
      }
    }

    if (hp <= 0) { beep(150, 350); darCoins(max(2, kills * 4), "ELIMINADO!"); return; }
    if (vivos == 1) { beep(1200, 200); darCoins(35 + kills * 3, "VITORIA ROYALE!"); return; }

    telaLimpa();
    txtAt(0, 0, "HP:"); display.print(hp);
    txtAt(46, 0, "K:"); display.print(kills);
    txtAt(82, 0, "Vivos:"); display.print(vivos);
    lnH(0, 9, 128);

    drC(64, 36, (int)stormR);
    if (temMed) { lnH(medX - 2, medY, 5); lnV(medX, medY - 2, 5); }
    for (int i = 0; i < 7; i++) if (bots[i].vivo) flR((int)bots[i].x - 2, (int)bots[i].y - 2, 4, 4);
    if (bx >= 0) flC((int)bx, (int)by, 1);
    drC((int)px, (int)py, 2);
    dispShow();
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
      beep(900, 25);
    }

    if (tx >= 0) { tx += 6; if (tx > 128) tx = -1; }

    tesX -= 2;
    if (tesX < -6) { tesX = random(130, 170); tesY = random(16, 56); }
    if (abs(tesX - 18) < 8 && abs(tesY - sy) < 7) {
      pontos += 10;
      beep(1320, 50);
      tesX = random(130, 170); tesY = random(16, 56);
    }

    for (int i = 0; i < 3; i++) {
      minaX[i] -= 3;
      if (minaX[i] < -6) { minaX[i] = random(130, 170); minaY[i] = random(16, 58); }
      if (tx >= 0 && abs(tx - minaX[i]) < 7 && abs(ty - minaY[i]) < 6) {
        tx = -1; pontos += 5;
        beep(1150, 35);
        minaX[i] = random(130, 170); minaY[i] = random(16, 58);
      }
      if (abs(minaX[i] - 18) < 8 && abs(minaY[i] - sy) < 6) {
        vidas--; beep(150, 280);
        minaX[i] = random(130, 170); minaY[i] = random(16, 58);
        if (vidas <= 0) { darCoins(max(1, pontos / 3), "AFUNDOU!"); return; }
      }
    }

    telaLimpa();
    txtAt(0, 0, "SUB Pts:"); display.print(pontos);
    txtAt(98, 0, "V:"); display.print(vidas);
    lnH(0, 9, 128);

    display.fillRoundRect(12, sy - 3, 12, 6, 2, SSD1306_WHITE);
    lnV(18, sy - 6, 3);
    if (tx >= 0) lnH(tx, ty, 5);
    drR(tesX - 3, tesY - 2, 6, 5);
    for (int i = 0; i < 3; i++) flC(minaX[i], minaY[i], 3);
    dispShow();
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
          beep(520, 15);
          if (mapas[fase][py][px] == 2 && !temChave) {
            temChave = true;
            beep(1200, 90);
          }
          if (mapas[fase][py][px] == 3 && temChave) {
            beep(1400, 150);
            break; // proxima fase!
          }
        } else {
          beep(200, 25);
        }
        esperarVoltarAoCentro();
      }

      telaLimpa();
      txtAt(0, 0, "F"); display.print(fase + 1); prTxt("/10 ");
      display.print(temChave ? "[OK]" : "[K?]");
      curAt(100, 0); display.print((fim - millis()) / 1000); prTxt("s");
      lnH(0, 9, 128);

      for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 12; c++) {
          if (abs(c - px) > 2 || abs(r - py) > 2) continue;
          int sx = 16 + c * 8, sy = 11 + r * 7;
          if (mapas[fase][r][c] == 1) flR(sx, sy, 7, 6);
          else if (mapas[fase][r][c] == 2 && !temChave) { txtAt(sx + 1, sy, "K"); }
          else if (mapas[fase][r][c] == 3) { txtAt(sx + 1, sy, "E"); }
        }
      }
      flC(16 + px * 8 + 3, 11 + py * 7 + 3, 2);
      dispShow();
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
    if (dir == 0) { cy = (cy + 5) % 6; beep(520, 15); esperarVoltarAoCentro(); }
    if (dir == 2) { cy = (cy + 1) % 6; beep(520, 15); esperarVoltarAoCentro(); }
    if (dir == 3) { cx = (cx + 5) % 6; beep(520, 15); esperarVoltarAoCentro(); }
    if (dir == 1) { cx = (cx + 1) % 6; beep(520, 15); esperarVoltarAoCentro(); }

    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado() || p2BotaoA) delay(10);
      if (tiros[cy][cx] == 0) {
        balas--;
        if (navios[cy][cx] == 1) {
          tiros[cy][cx] = 2; acertos++;
          beep(1250, 80);
          if (acertos >= totalAlvos) { darCoins(30, "FROTA AFUNDADA!"); return; }
        } else {
          tiros[cy][cx] = 1;
          beep(260, 60);
        }
      }
    }

    telaLimpa();
    txtAt(0, 0, "NAVAL "); display.print(acertos); prTxt("/6");
    txtAt(76, 0, "Tiro:"); display.print(balas);
    lnH(0, 9, 128);

    for (int r = 0; r < 6; r++) {
      for (int c = 0; c < 6; c++) {
        int sx = 28 + c * 12, sy = 12 + r * 8;
        drR(sx, sy, 10, 7);
        if (tiros[r][c] == 1) pxW(sx + 5, sy + 3);
        else if (tiros[r][c] == 2) flR(sx + 2, sy + 2, 6, 3);
      }
    }
    drR(27 + cx * 12, 11 + cy * 8, 12, 9);
    dispShow();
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
      drL(mx12, my12, mx30, my30);
      drL(mx01, my01, (mx01 + mx23) / 2, (my01 + my23) / 2);
    } else if (tipo == 2) {
      // Madeira: listra vertical no meio
      int mx01 = (x0 + x1) / 2, my01 = (y0 + y1) / 2;
      int mx23 = (x2 + x3) / 2, my23 = (y2 + y3) / 2;
      drL(mx01, my01, mx23, my23);
    } else if (tipo == 3) {
      // Folha: X suave no centro
      int cx = (x0 + x1 + x2 + x3) / 4;
      int cy = (y0 + y1 + y2 + y3) / 4;
      pxW(cx, cy);
      pxW((cx + x0) / 2, (cy + y0) / 2);
      pxW((cx + x2) / 2, (cy + y2) / 2);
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

  beep2(NOTE_C5, 70, NOTE_E5, 90);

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
        beep(360, 80);
        while (botaoBPressionado()) delay(10);
        return;
      } else if (dur >= 350 && !bJaQuebrouNesteHold) {
        bJaQuebrouNesteHold = true;
        if (achouAlvo && hitY >= 1) {
          mundo[hitX][hitY][hitZ] = 0;
          if (blocosColocados > 0) blocosColocados--;
          msgAcao = "QUEBROU!";
          msgAte = agora + 700;
          beep2(300, 45, 200, 45);
        } else {
          msgAcao = "SEM ALVO";
          msgAte = agora + 500;
          beep(180, 35);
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
            beep(780, 30);
          } else {
            beep(240, 30);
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
    if (btnA()) {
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
      beep(680, 25);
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

    telaLimpa();

    // HUD
    curAt(0, 0);
    if (bDown && (agora - bPressStart) >= 800) {
      prTxt("SEGURE P/ SAIR...");
    } else if (agora < msgAte) {
      display.print(msgAcao);
    } else {
      prTxt("MC3D Y:"); display.print((int)py);
      prTxt(" B:"); display.print(blocosColocados);
    }
    txtAt(86, 0, "B:Col/Q");
    lnH(0, 9, 128);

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
            drL(vx[a], vy2[a], vx[b], vy2[b]);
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
            pxW(gx, gy);
          }
        }
      }
    }

    // Mira central (muda para quadrado se estiver mirando um bloco quebravel)
    if (achouAlvo && hitY >= 1) {
      drR(61, 32, 7, 7);
    } else {
      lnH(61, 35, 7);
      lnV(64, 32, 7);
    }

    dispShow();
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

    dispClr();
    display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
    txtAt(16, 10, "DOOM 3D");
    display.setTextSize(1);
    curAt(8, 34); display.print(nomesFase[fase]);
    txtAt(32, 48, "FASE "); display.print(fase + 1); prTxt(" / 6");
    dispShow();
    beep(220, 100);
    if (d[0].boss) { beep2(165, 160, 130, 220); }
    else { beep(330, 120); }
    delay(1100);

    unsigned long lastHit = 0;
    while (true) {
      atualizarMusicaFundo(false);
      processarControleP2();
      unsigned long agora = millis();
      if (btnB()) { pararMusicaFundo(); return; }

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

      if ((btn8()) && municao < maxMun) {
        municao = maxMun; beep(520, 60);
        while (btn8()) { processarControleP2(); delay(10); }
      }

      if ((btnA()) && municao > 0) {
        while (btnA()) { processarControleP2(); delay(10); }
        municao--; flash = 3;
        beep2(980, 25, 240, 35);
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
            beep(d[i].boss ? 880 : 1380, 40);
            if (d[i].hp <= 0) {
              d[i].vivo = false;
              if (d[i].boss) { beep2(110, 180, 80, 220); }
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
          beep(150, 90);
          if (hp <= 0) { darCoins(5 + fase * 8, "MORREU NO DOOM!"); return; }
        }
      }
      if (vivos == 0) break; // Passou de fase!

      if (flash > 0) flash--;

      // Renderizacao Wireframe
      telaLimpa();
      txtAt(0, 0, "F"); display.print(fase + 1);
      prTxt(" HP:"); display.print(hp);
      prTxt(" B:"); display.print(municao);
      prTxt(" E:"); display.print(vivos);
      lnH(0, 9, 128);

      // Barra de vida do Boss (se houver Boss vivo na fase)
      if (bossIdx != -1) {
        int bw = map(d[bossIdx].hp, 0, d[bossIdx].maxHp, 0, 96);
        drR(4, 11, 98, 4);
        if (bw > 0) flR(5, 12, bw, 2);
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
          drL(prevX, prevTop, sx, top);
          drL(prevX, prevBot, sx, bot);
          if (abs(top - prevTop) > 4 || r % 4 == 0) {
            lnV(sx, top, bot - top);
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
            drR(sx - sz / 2, topY, sz, sz);
            drL(sx - sz / 2, topY, sx + sz / 2, topY + sz);
            drL(sx + sz / 2, topY, sx - sz / 2, topY + sz);
            if (d[i].boss) {
              // Borda dupla + chifres para destacar o Boss!
              drR(sx - sz / 2 + 2, topY + 2, max(2, sz - 4), max(2, sz - 4));
              drL(sx - sz / 2, topY, sx - sz / 2 - 3, topY - 4);
              drL(sx + sz / 2, topY, sx + sz / 2 + 3, topY - 4);
            }
          }
        }
      }

      // MINI-MAPA 8x8 no canto superior direito (3px por celula = 24x24 + borda)
      const int mmX = 102, mmY = 11;
      display.fillRect(mmX - 1, mmY - 1, 26, 26, SSD1306_BLACK);
      drR(mmX - 1, mmY - 1, 26, 26);
      // Paredes internas como pontos sutis (1px) para nao confundir com inimigos/boss
      for (int my = 1; my < 7; my++) {
        for (int mx = 1; mx < 7; mx++) {
          if (mapas[fase][my][mx] == 1) {
            pxW(mmX + mx * 3 + 1, mmY + my * 3 + 1);
          }
        }
      }
      // Inimigos no mini-mapa: comuns piscam (2x2), BOSS pulsa em cruz/alvo 5x5 bem visivel!
      for (int i = 0; i < 4; i++) {
        if (!d[i].vivo) continue;
        int ex = mmX + (int)(d[i].x * 3.0f);
        int ey = mmY + (int)(d[i].y * 3.0f);
        if (d[i].boss) {
          drR(ex - 2, ey - 2, 5, 5);
          if ((agora / 150) & 1) {
            flR(ex - 1, ey - 1, 3, 3);
          } else {
            pxW(ex, ey);
          }
        } else if ((agora / 130) & 1) {
          flR(ex, ey, 2, 2);
        }
      }
      // Jogador + linha de direcao da mira no mini-mapa
      int jx = mmX + (int)(px * 3.0f);
      int jy = mmY + (int)(py * 3.0f);
      flR(jx - 1, jy - 1, 2, 2);
      drL(jx, jy, jx + (int)(cosf(ang) * 4.0f), jy + (int)(sinf(ang) * 4.0f));

      // Mira personalizada e arma wireframe
      if (mira3DSelecionada == 1) {
        flR(63, 35, 3, 3);
      } else if (mira3DSelecionada == 2) {
        drR(61, 33, 7, 7);
        pxW(64, 36);
      } else {
        lnH(61, 36, 7);
        lnV(64, 33, 7);
      }
      int gy = 50 + flash * 2;
      drL(56, 63, 61, gy);
      drL(72, 63, 67, gy);
      lnH(61, gy, 7);
      if (flash > 0) {
        drL(64, gy, 58, gy - 8);
        drL(64, gy, 70, gy - 8);
      }

      dispShow();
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
    if (obsX < -10) { obsX = 128; obsY = random(16, 44); pontos++; beep(1050, 20); }
    if (hy < 12 || hy > 58 || (obsX < 28 && obsX > 10 && abs((int)hy - obsY) < 9)) {
      beep(150, 320); darCoins(max(1, pontos * 2), "HELI CAIU!"); return;
    }
    telaLimpa();
    txtAt(0, 0, "HELI Pts:"); display.print(pontos);
    lnH(0, 10, 128);
    lnH(0, 62, 128);
    drR(14, (int)hy - 3, 10, 5);
    lnH(12, (int)hy - 5, 14);
    flR(obsX, obsY - 7, 8, 14);
    dispShow(); esperarFrameMillis(25);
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
      beep(1100, 20);
      for (int i = 0; i < 4; i++) {
        if (hypot(miraX - inX[i], miraY - inY[i]) < 9) {
          pontos += 5; inX[i] = random(10, 118); inY[i] = random(-15, 12);
          beep(1400, 30); break;
        }
      }
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
    }
    for (int i = 0; i < 4; i++) {
      inY[i] += 0.65f;
      if (inY[i] >= 56) {
        hpBase--; inX[i] = random(10, 118); inY[i] = 10;
        beep(180, 120);
        if (hpBase <= 0) { darCoins(max(1, pontos / 3), "BASE DESTRUIDA!"); return; }
      }
    }
    telaLimpa();
    txtAt(0, 0, "TORRE Pts:"); display.print(pontos);
    txtAt(90, 0, "HP:"); display.print(hpBase);
    lnH(0, 9, 128);
    lnH(0, 58, 128);
    for (int i = 0; i < 4; i++) if (inY[i] >= 10) flR((int)inX[i] - 2, (int)inY[i] - 2, 5, 5);
    drC(miraX, miraY, 5);
    dispShow(); esperarFrameMillis(25);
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
    if (lTimer == 10) beep(1300, 40);
    if (lTimer <= 10 && lTimer > 0) {
      if ((lTipo == 0 && abs(py - lPos) < 4) || (lTipo == 1 && abs(px - lPos) < 4)) {
        beep(150, 320); darCoins(max(1, pontos * 2), "QUEIMADO!"); return;
      }
    }
    if (lTimer <= 0) {
      pontos++;
      lTipo = random(0, 2);
      lPos = (lTipo == 0) ? random(16, 56) : random(12, 116);
      lTimer = max(18, 36 - pontos / 2);
    }
    telaLimpa();
    txtAt(0, 0, "LASER Pts:"); display.print(pontos);
    lnH(0, 9, 128);
    if (lTimer > 10) {
      if (lTipo == 0) { txtAt(2, lPos - 3, "!"); }
      else { txtAt(lPos - 2, 12, "!"); }
    } else {
      if (lTipo == 0) flR(0, lPos - 1, 128, 3);
      else flR(lPos - 1, 10, 3, 54);
    }
    desenharPlayerEmJogo(px - 2, py - 2);
    dispShow(); esperarFrameMillis(25);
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
      lado = 1 - lado; beep(760, 20);
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
    }
    for (int i = 0; i < 3; i++) {
      espY[i] += 3;
      if (espY[i] > 64) { espY[i] = -8; espLado[i] = random(0, 2); pontos++; beep(1000, 15); }
      if (espLado[i] == lado && espY[i] >= 44 && espY[i] <= 56) {
        beep(150, 320); darCoins(max(1, pontos), "NINJA KO!"); return;
      }
    }
    telaLimpa();
    txtAt(0, 0, "NINJA Pts:"); display.print(pontos);
    lnV(24, 10, 54);
    lnV(104, 10, 54);
    int px = (lado == 0) ? 26 : 96;
    flR(px, 48, 6, 6);
    for (int i = 0; i < 3; i++) {
      if (espY[i] < 10) continue;
      if (espLado[i] == 0) display.fillTriangle(25, espY[i], 33, espY[i] + 3, 25, espY[i] + 6, SSD1306_WHITE);
      else display.fillTriangle(103, espY[i], 95, espY[i] + 3, 103, espY[i] + 6, SSD1306_WHITE);
    }
    dispShow(); esperarFrameMillis(26);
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
      beep(920, 25);
    }
    if (bx >= 0) {
      bx += bvx; by += bvy;
      if (bx < 0 || bx > 128 || by < 10 || by > 64) bx = -1;
      else if (abs(bx - ex) < 7 && abs(by - ey) < 7) {
        bx = -1; pontos += 10; beep(1380, 60);
        ex = random(14, 114); ey = random(16, 56);
      }
    }
    if (++eTimer % 2 == 0) {
      if (ex < px) ex++; else if (ex > px) ex--;
      if (ey < py) ey++; else if (ey > py) ey--;
    }
    if (abs(px - ex) < 7 && abs(py - ey) < 7) {
      vidas--; beep(150, 260);
      ex = 110; ey = 16;
      if (vidas <= 0) { darCoins(max(1, pontos / 3), "TANK DESTRUIDO!"); return; }
    }
    telaLimpa();
    txtAt(0, 0, "TANK Pts:"); display.print(pontos);
    txtAt(98, 0, "V:"); display.print(vidas);
    lnH(0, 9, 128);
    drR(px - 3, py - 3, 7, 7);
    drL(px, py, px + fX * 6, py + fY * 6);
    flR(ex - 3, ey - 3, 7, 7);
    if (bx >= 0) flC(bx, by, 1);
    dispShow(); esperarFrameMillis(26);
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
    if (dir == 3) { sel = (sel + 2) % 3; beep(520, 15); esperarVoltarAoCentro(); }
    if (dir == 1) { sel = (sel + 1) % 3; beep(580, 15); esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      if (mao == 0 && tam[sel] > 0) {
        mao = pinos[sel][tam[sel] - 1];
        pinos[sel][--tam[sel]] = 0;
        beep(820, 30);
      } else if (mao != 0) {
        if (tam[sel] == 0 || pinos[sel][tam[sel] - 1] > mao) {
          pinos[sel][tam[sel]++] = mao;
          mao = 0; movs++;
          beep(1050, 35);
          if (tam[2] == 3) { darCoins(30, "HANOI RESOLVIDO!"); return; }
        } else {
          beep(200, 80);
        }
      }
    }
    telaLimpa();
    txtAt(0, 0, "HANOI Movs:"); display.print(movs);
    lnH(0, 56, 128);
    for (int p = 0; p < 3; p++) {
      int cx = 24 + p * 40;
      lnV(cx, 24, 32);
      if (p == sel) {
        txtAt(cx - 2, 12, "v");
        if (mao != 0) flR(cx - mao * 4, 20, mao * 8, 3);
      }
      for (int k = 0; k < tam[p]; k++) {
        int d = pinos[p][k];
        flR(cx - d * 4, 51 - k * 6, d * 8, 4);
      }
    }
    dispShow(); esperarFrameMillis(25);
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
      movs++; beep(780, 25);
      int acesas = 0;
      for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) acesas += g[r][c];
      if (acesas == 0) { darCoins(28, "LUZES APAGADAS!"); return; }
    }
    telaLimpa();
    txtAt(0, 0, "LIGHTS OUT M:"); display.print(movs);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      int sx = 34 + c * 15, sy = 14 + r * 12;
      if (g[r][c]) flR(sx, sy, 11, 9);
      else drR(sx, sy, 11, 9);
    }
    drR(32 + cx * 15, 12 + cy * 12, 15, 13);
    dispShow(); esperarFrameMillis(25);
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
        beep(760, 25);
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
    telaLimpa();
    txtAt(0, 0, "SUDOKU 4x4 [A]Num");
    lnH(34, 37, 60);
    lnV(63, 13, 48);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      curAt(39 + c * 15, 16 + r * 12);
      if (tab[r][c]) display.print(tab[r][c]); else prTxt(".");
    }
    drR(36 + cx * 15, 13 + cy * 12, 12, 11);
    dispShow(); esperarFrameMillis(25);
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
    if (dir == 1 || dir == 0) { letraIdx = (letraIdx + 1) % 26; beep(520, 15); esperarVoltarAoCentro(); }
    if (dir == 3 || dir == 2) { letraIdx = (letraIdx + 25) % 26; beep(480, 15); esperarVoltarAoCentro(); }
    if (botaoAPressionado() || botao8Pressionado() || p2BotaoA) {
      while (botaoAPressionado() || botao8Pressionado()) delay(10);
      char ch = 'A' + letraIdx;
      bool achou = false;
      for (int i = 0; i < len; i++) if (pal[i] == ch) { rev[i] = true; achou = true; }
      if (achou) {
        beep(1100, 60);
        bool venceu = true;
        for (int i = 0; i < len; i++) if (!rev[i] && pal[i] >= 'A' && pal[i] <= 'Z') venceu = false;
        if (venceu) { darCoins(22, "ACERTOU PALAVRA!"); return; }
      } else {
        erros++; beep(200, 100);
      }
    }
    telaLimpa();
    txtAt(0, 0, "FORCA Erros:"); display.print(erros); prTxt("/6");
    display.setTextSize(2); curAt(10, 18);
    for (int i = 0; i < len; i++) {
      if (rev[i] || pal[i] < 'A' || pal[i] > 'Z') display.print(pal[i]);
      else prTxt("_");
    }
    display.setTextSize(1); txtAt(10, 46, "Letra: < "); display.print((char)('A' + letraIdx)); prTxt(" > [A]");
    dispShow(); esperarFrameMillis(25);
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
      if (palpite == segredo) { beep(1300, 150); darCoins(25, "ACERTOU O NUM!"); return; }
      tent--;
      dica = (palpite < segredo) ? "MAIOR!" : "MENOR!";
      beep(palpite < segredo ? 700 : 400, 60);
    }
    telaLimpa();
    txtAt(0, 0, "ADIVINHA Tent:"); display.print(tent);
    curAt(18, 16); display.print(dica);
    display.setTextSize(2); curAt(44, 34); display.print(palpite);
    dispShow(); esperarFrameMillis(20);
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
  telaLimpa();
  curAt(0, 0);  display.print(l1);
  lnH(0, 10, 128);
  curAt(0, 15); display.print(l2);
  curAt(0, 27); display.print(l3);
  curAt(0, 39); display.print(l4);
  txtAt(0, 54, "[A] Continuar");
  dispShow();
  esperarFrameMillis(300);
  while (true) {
    processarControleP2();
    if (btnA() || btn8()) {
      beep(820, 40);
      while (btnA() || btn8()) { processarControleP2(); delay(10); }
      return;
    }
    if (btnB()) return;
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
    if (btnB()) { pararMusicaFundo(); return; }

    int d = lerDirecaoJoystick();
    if (d == 3 || p2Esq) cx = max(6, cx - 4);
    if (d == 1 || p2Dir) cx = min(121, cx + 4);
    if (d == 0 || p2Cima) cy = max(14, cy - 4);
    if (d == 2 || p2Baixo) cy = min(58, cy + 4);

    bool cortou = false;
    if (btnA() || btn8()) {
      cortou = true;
      slashTimer = 3;
      beep(1100, 18);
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
          beep(120, 220);
          darCoins(pontos, "CORTOU UMA BOMBA!");
          return;
        } else {
          pontos++;
          beep(1450, 30);
        }
      } else if (f[i].y > 68) {
        f[i].ativa = false;
        if (!f[i].bomba) {
          vidas--;
          beep(220, 70);
          if (vidas <= 0) {
            darCoins(pontos, "FIM DE FRUIT NINJA!");
            return;
          }
        }
      }
    }

    telaLimpa();
    txtAt(0, 0, "PTS:"); display.print(pontos);
    txtAt(82, 0, "VIDAS:"); display.print(vidas);
    lnH(0, 9, 128);

    for (int i = 0; i < 5; i++) {
      if (!f[i].ativa) continue;
      int fx = (int)f[i].x, fy = (int)f[i].y;
      if (f[i].bomba) {
        flC(fx, fy, 4);
        display.drawLine(fx - 2, fy - 2, fx + 2, fy + 2, SSD1306_BLACK);
        display.drawLine(fx + 2, fy - 2, fx - 2, fy + 2, SSD1306_BLACK);
        pxW(fx, fy - 6);
      } else {
        drC(fx, fy, 4);
        pxW(fx, fy - 5);
      }
    }

    // Cursor / Lamina
    drC(cx, cy, 4);
    if (slashTimer > 0) {
      drL(cx - 8, cy + 6, cx + 8, cy - 6);
    }
    dispShow();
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
    if (btnB()) { pararMusicaFundo(); return; }

    int d = lerDirecaoJoystick();
    if ((d == 3 || p2Esq) && pista > 0) { pista--; beep(520, 15); esperarVoltarAoCentro(); }
    if ((d == 1 || p2Dir) && pista < 2) { pista++; beep(620, 15); esperarVoltarAoCentro(); }
    if ((d == 0 || p2Cima || btnA() || botao8Pressionado()) && puloY == 0) {
      puloVy = 4.6f;
      beep(820, 25);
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
          beep(1320, 25);
        } else if (puloY < 8) {
          beep(150, 180);
          darCoins(moedas * 2 + pontos / 40, "BATEU NO TREM!");
          return;
        }
      }
      if (o[i].z > 1.15f) o[i].ativo = false;
    }

    telaLimpa();
    txtAt(0, 0, "DIST:"); display.print(pontos / 5);
    txtAt(76, 0, "MOEDAS:"); display.print(moedas);
    lnH(0, 10, 128);

    // Linhas de perspectiva das 3 pistas
    drL(52, 12, 8, 63);
    drL(60, 12, 46, 63);
    drL(68, 12, 82, 63);
    drL(76, 12, 120, 63);

    // Desenha obstaculos e moedas em perspectiva
    for (int i = 0; i < 5; i++) {
      if (!o[i].ativo) continue;
      float t = o[i].z;
      int y = 12 + (int)(t * 50.0f);
      int laneOffset = (o[i].pista - 1);
      int x = 64 + (int)(laneOffset * (8.0f + t * 28.0f));
      int sz = max(2, (int)(t * 14.0f));
      if (o[i].moeda) {
        drC(x, y - sz / 2, max(2, sz / 3));
      } else {
        flR(x - sz / 2, y - sz, sz, sz);
      }
    }

    // Jogador
    int px = 64 + (pista - 1) * 34;
    int py = 54 - (int)puloY;
    flR(px - 4, py - 8, 8, 8);
    display.drawPixel(px - 2, py - 6, SSD1306_BLACK);
    display.drawPixel(px + 2, py - 6, SSD1306_BLACK);
    dispShow();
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
    if (btnB()) { pararMusicaFundo(); return; }

    int d = lerDirecaoJoystick();
    bool voando = (d == 0 || p2Cima || btnA() || btn8());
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
          beep(1380, 25);
        } else {
          beep(140, 180);
          darCoins(moedas * 2 + dist / 35, "ATINGIDO PELO LASER!");
          return;
        }
      }
    }

    telaLimpa();
    txtAt(0, 0, "M:"); display.print(dist / 4);
    txtAt(74, 0, "MOEDAS:"); display.print(moedas);
    lnH(0, 10, 128);
    lnH(0, 62, 128);

    for (int i = 0; i < 5; i++) {
      if (!l[i].ativo) continue;
      if (l[i].moeda) {
        drC((int)l[i].x, (int)l[i].y + 3, 3);
      } else {
        flR((int)l[i].x, (int)l[i].y, 3, l[i].h);
        drC((int)l[i].x + 1, (int)l[i].y, 2);
        drC((int)l[i].x + 1, (int)l[i].y + l[i].h, 2);
      }
    }

    // Personagem com Jetpack
    int iy = (int)py;
    flR(18, iy, 6, 7);
    flR(15, iy + 2, 3, 5); // mochila
    if (voando) {
      drL(16, iy + 7, 15, iy + 11 + (agora % 3));
      drL(17, iy + 7, 18, iy + 10 + (agora % 3));
    }
    dispShow();
    esperarFrameMillis(26);
  }
}

// =========================================================================
// CATEGORIA YOUTUBE: MINI YOUTUBE (Animacoes + Som no Buzzer!)
// =========================================================================
// =========================================================================
// 50 ANIMACOES EXTRAS (GAMEPLAYS FALSAS DO BOLT CONSOLE) — USADAS NOS
// 50 NOVOS VIDEOS NORMAIS E NO FEED INFINITO DE SHORTS (SEM REPETIR!)
// =========================================================================
void desenharAnimacaoExtra50(int id, int f, int maxW, int maxH) {
  int cx = maxW / 2;
  int cy = maxH / 2;
  switch (id % 50) {
    case 0: { // Snake Gameplay
      int hx = 10 + ((f * 3) % (maxW - 20));
      int hy = 12 + (int)(sinf(f * 0.15f) * 14.0f) + 14;
      for (int i = 0; i < 6; i++) flR(max(2, hx - i * 4), hy, 3, 3);
      flC((maxW - 14), 22, 2);
      break;
    }
    case 1: { // Pong rally
      int by = 10 + abs(((f * 3) % ((maxH - 20) * 2)) - (maxH - 20));
      int bx = 12 + abs(((f * 4) % ((maxW - 24) * 2)) - (maxW - 24));
      flR(4, constrain(by - 5, 6, maxH - 16), 3, 10);
      flR(maxW - 7, constrain(by - 5, 6, maxH - 16), 3, 10);
      flR(bx, by, 3, 3);
      break;
    }
    case 2: { // Flappy Bird
      int py = 14 + abs(((f * 2) % 24) - 12);
      int ox = maxW - ((f * 3) % (maxW + 10));
      flR(ox, 0, 8, 16); flR(ox, 32, 8, maxH - 32);
      flC(20, py, 3);
      break;
    }
    case 3: { // Breakout
      for (int r = 0; r < 2; r++)
        for (int c = 0; c < 6; c++)
          if (((f / 6) + c + r) % 3 != 0) flR(6 + c * 14, 8 + r * 6, 12, 4);
      int bx = 10 + abs(((f * 3) % (maxW - 20)));
      flR(bx - 8, maxH - 8, 16, 3);
      flC(bx, 22 + abs(((f * 2) % 16) - 8), 2);
      break;
    }
    case 4: { // Space Invaders
      for (int i = 0; i < 5; i++) {
        int ix = 8 + i * 16 + (int)(sinf(f * 0.2f) * 5);
        flR(ix, 12, 8, 5);
      }
      int px = 12 + abs(((f * 2) % (maxW - 24)));
      flR(px, maxH - 10, 8, 4);
      lnV(px + 4, maxH - 10 - ((f * 5) % 28), 5);
      break;
    }
    case 5: { // Dino Run
      lnH(0, maxH - 8, maxW);
      int cxo = maxW - ((f * 4) % (maxW + 12));
      flR(cxo, maxH - 16, 5, 8);
      int dy = (cxo > 10 && cxo < 34) ? maxH - 28 : maxH - 16;
      flR(18, dy, 6, 8);
      break;
    }
    case 6: { // Tetris Caindo
      for (int i = 0; i < 6; i++) flR(20 + i * 8, maxH - 10, 7, 7);
      int ty = 6 + ((f * 2) % (maxH - 24));
      flR(cx - 8, ty, 16, 6); flR(cx - 4, ty - 6, 6, 6);
      break;
    }
    case 7: { // Geometry Dash
      lnH(0, maxH - 10, maxW);
      int tx = maxW - ((f * 4) % (maxW + 10));
      display.fillTriangle(tx, maxH - 10, tx + 5, maxH - 20, tx + 10, maxH - 10, SSD1306_WHITE);
      int py = (tx > 12 && tx < 34) ? maxH - 26 : maxH - 16;
      drR(18, py, 6, 6);
      break;
    }
    case 8: { // Doom 3D Corredor
      drR(cx - 28, 6, 56, maxH - 14);
      drR(cx - 12, 16, 24, maxH - 34);
      drL(cx - 28, 6, cx - 12, 16); drL(cx + 28, 6, cx + 12, 16);
      drL(cx - 28, maxH - 8, cx - 12, maxH - 18); drL(cx + 28, maxH - 8, cx + 12, maxH - 18);
      int r = 2 + (f % 8);
      flC(cx, cy, r / 2);
      break;
    }
    case 9: { // BedWars 3D
      lnH(0, cy + 8, maxW);
      flR(14, cy + 2, 14, 6); // cama
      int ax = 20 + ((f * 3) % (maxW - 36));
      flR(ax, cy - 6, 5, 8);
      drL(ax + 5, cy - 2, ax + 12, cy - 6);
      break;
    }
    case 10: { // Minicraft 3D
      for (int i = 0; i < 6; i++)
        drR(10 + i * 12, maxH - 16 - ((i % 2) * 6), 10, 10);
      drR(cx - 4 + (int)(sinf(f * 0.2f) * 16), 14, 8, 8);
      break;
    }
    case 11: { // Street Fighter Hadouken
      drC(18, maxH - 24, 3); lnV(18, maxH - 21, 10);
      drC(maxW - 20, maxH - 24, 3); lnV(maxW - 20, maxH - 21, 10);
      int hx = 24 + ((f * 4) % (maxW - 44));
      flC(hx, maxH - 18, 4); drC(hx - 4, maxH - 18, 3);
      break;
    }
    case 12: { // Subway Bolt
      drL(cx - 10, 8, 6, maxH - 6); drL(cx + 10, 8, maxW - 6, maxH - 6);
      int ry = 10 + ((f * 3) % (maxH - 16));
      flR(cx - 6, ry, 12, 8);
      flR(cx - 3 + (int)(sinf(f * 0.2f) * 18), maxH - 12, 6, 6);
      break;
    }
    case 13: { // Jetpack Bolt
      int jy = 14 + (int)(sinf(f * 0.25f) * 10);
      flR(16, jy, 6, 9); pxW(15, jy + 10 + (f % 4));
      int lx = maxW - ((f * 4) % maxW);
      flR(lx, 12, 3, 20);
      break;
    }
    case 14: { // Fruit Ninja
      int fy = maxH - abs(((f * 3) % 44) - 22) - 8;
      drC(cx, fy, 6);
      drL(cx - 14, fy + 8, cx + 14, fy - 8);
      break;
    }
    case 15: { // Tank Arena
      int tx = 14 + ((f * 2) % (maxW - 28));
      flR(tx, maxH - 18, 14, 8); lnH(tx + 10, maxH - 15, 8);
      flR(tx + 18 + ((f * 5) % 40), maxH - 16, 3, 3);
      break;
    }
    case 16: { // Ninja Jump
      lnV(10, 4, maxH - 8); lnV(maxW - 10, 4, maxH - 8);
      int nx = ((f / 8) % 2 == 0) ? 14 : (maxW - 18);
      int ny = maxH - ((f * 3) % (maxH - 14)) - 6;
      flR(nx, ny, 5, 5);
      break;
    }
    case 17: { // Helicoptero
      int hy = cy + (int)(sinf(f * 0.2f) * 10);
      flR(20, hy, 14, 6); lnH(16, hy - 3, 20);
      flR(maxW - ((f * 4) % maxW), 8, 8, 16);
      break;
    }
    case 18: { // Frogger
      for (int i = 0; i < 3; i++) flR(((f * (2 + i) + i * 30) % (maxW + 10)) - 10, 12 + i * 10, 14, 5);
      flC(cx, maxH - ((f * 2) % (maxH - 10)) - 4, 3);
      break;
    }
    case 19: { // Asteroides
      drC(cx, cy, 3);
      for (int i = 0; i < 4; i++) {
        float a = f * 0.1f + i * 1.57f;
        drC(cx + (int)(cosf(a) * 20), cy + (int)(sinf(a) * 12), 4);
      }
      break;
    }
    case 20: { // Submarino
      flR(16, cy, 18, 7); lnV(24, cy - 4, 4);
      int px = 38 + ((f * 4) % (maxW - 42));
      lnH(px, cy + 3, 6);
      break;
    }
    case 21: { // Pescaria
      lnH(0, 22, maxW);
      int hy = 22 + ((f * 2) % 24);
      lnV(cx, 6, hy - 6);
      drC(cx + (int)(sinf(f * 0.2f) * 16), hy, 3);
      break;
    }
    case 22: { // Battle Royale
      drR(12, 8, maxW - 24, maxH - 16);
      int shrink = (f / 2) % 10;
      drR(12 + shrink, 8 + shrink / 2, maxW - 24 - shrink * 2, maxH - 16 - shrink);
      flR(cx + (int)(cosf(f * 0.2f) * 10), cy + (int)(sinf(f * 0.2f) * 6), 3, 3);
      break;
    }
    case 23: { // Corrida Turbo
      drL(cx - 24, 6, 4, maxH - 4); drL(cx + 24, 6, maxW - 4, maxH - 4);
      for (int i = 0; i < 4; i++) lnV(cx, 8 + ((f * 4 + i * 12) % (maxH - 12)), 6);
      flR(cx - 6, maxH - 14, 12, 7);
      break;
    }
    case 24: { // Coin Rush
      for (int i = 0; i < 5; i++) drC(14 + i * 16, 12 + ((f * 2 + i * 9) % (maxH - 18)), 3);
      flR(cx + (int)(sinf(f * 0.2f) * 24), maxH - 10, 6, 6);
      break;
    }
    case 25: { // Defesa de Torre
      lnH(0, cy, maxW);
      flR(14, cy - 12, 8, 10);
      int ex = maxW - ((f * 2) % maxW);
      drC(ex, cy, 3);
      drL(18, cy - 7, ex, cy);
      break;
    }
    case 26: { // Esquiva Laser
      int ly = 10 + ((f * 2) % (maxH - 20));
      lnH(0, ly, maxW);
      flR(cx, (ly > cy) ? 14 : maxH - 16, 5, 5);
      break;
    }
    case 27: { // Boss Fight
      flC(cx, 16, 8);
      int bx = cx + (int)(sinf(f * 0.25f) * 22);
      flR(bx - 3, 28 + ((f * 2) % 18), 6, 6);
      break;
    }
    case 28: { // Campo Minado
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 6; c++)
          drR(12 + c * 12, 10 + r * 12, 10, 10);
      flC(17 + ((f / 6) % 6) * 12, 15 + ((f / 18) % 3) * 12, 2);
      break;
    }
    case 29: { // Jogo da Velha
      lnV(cx - 12, 10, 36); lnV(cx + 12, 10, 36);
      lnH(cx - 28, 22, 56); lnH(cx - 28, 34, 56);
      txtAt(cx - 22, 13, "X"); drC(cx, 28, 4); txtAt(cx + 16, 37, "X");
      break;
    }
    case 30: { // Xadrez Mini
      for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
          if ((r + c) % 2 == 0) flR(cx - 20 + c * 10, 8 + r * 10, 10, 10);
      break;
    }
    case 31: { // 2048
      drR(cx - 22, 8, 44, 38);
      for (int i = 0; i < 4; i++) flR(cx - 18 + ((i + f / 10) % 2) * 20, 12 + (i / 2) * 16, 16, 12);
      break;
    }
    case 32: { // Torre de Hanoi
      for (int i = 0; i < 3; i++) lnV(20 + i * 28, 18, 28);
      lnH(10, 46, 76);
      flR(12 + ((f / 8) % 3) * 28, 38, 16, 5);
      flR(14, 32, 12, 5);
      break;
    }
    case 33: { // Labirinto
      drR(8, 8, maxW - 16, maxH - 16);
      lnV(28, 8, 26); lnH(28, 24, 32);
      flC(16 + ((f * 2) % 44), 18 + (int)(sinf(f * 0.2f) * 8), 2);
      break;
    }
    case 34: { // Batalha Naval
      for (int r = 0; r < 4; r++) lnH(10, 10 + r * 10, 64);
      int tx = 14 + ((f / 4) % 5) * 12;
      drC(tx, 25, 4);
      break;
    }
    case 35: { // Sans Gaster Blaster
      drC(14, cy, 6);
      if ((f / 4) % 2 == 0) flR(22, cy - 5, maxW - 26, 10);
      else lnH(22, cy, maxW - 26);
      break;
    }
    case 36: { // Asgore Tridente
      lnH(0, 16 + ((f * 2) % 28), maxW);
      drL(cx - 12, 10, cx + 12, maxH - 10);
      break;
    }
    case 37: { // Undyne Lancas
      drC(cx, cy, 5);
      int lx = maxW - ((f * 4) % (maxW / 2));
      lnH(lx, cy, 8);
      break;
    }
    case 38: { // Papyrus Ossos
      for (int i = 0; i < 4; i++) {
        int bx = maxW - ((f * 3 + i * 24) % (maxW + 10));
        flR(bx, maxH - 18, 4, 14);
      }
      break;
    }
    case 39: { // Omega Flowey TV
      drR(cx - 22, 8, 44, 28);
      txtAt(cx - 14, 18, (f % 4 < 2) ? "X_X" : "O_O");
      flR(cx - 18, 40, 36, 6);
      break;
    }
    case 40: { // Asriel Estrelas
      for (int i = 0; i < 6; i++) {
        float a = f * 0.15f + i * 1.04f;
        flC(cx + (int)(cosf(a) * 24), cy + (int)(sinf(a) * 14), 2);
      }
      break;
    }
    case 41: { // Jukebox Vinyl
      drC(cx, cy, 16); drC(cx, cy, 5);
      drL(cx, cy, cx + (int)(cosf(f * 0.25f) * 14), cy + (int)(sinf(f * 0.25f) * 14));
      break;
    }
    case 42: { // Ondas de Radar
      drC(cx, cy, 20);
      drL(cx, cy, cx + (int)(cosf(f * 0.2f) * 20), cy + (int)(sinf(f * 0.2f) * 20));
      flC(cx + 8, cy - 6, 2);
      break;
    }
    case 43: { // Coracoes Pulando
      for (int i = 0; i < 3; i++) {
        int hx = 18 + i * 24;
        int hy = cy + (int)(sinf(f * 0.25f + i) * 10);
        flC(hx - 2, hy, 2); flC(hx + 2, hy, 2);
        display.fillTriangle(hx - 4, hy + 1, hx + 4, hy + 1, hx, hy + 6, SSD1306_WHITE);
      }
      break;
    }
    case 44: { // Engrenagem Girando
      drC(cx, cy, 12);
      for (int i = 0; i < 8; i++) {
        float a = f * 0.12f + i * 0.785f;
        flR(cx + (int)(cosf(a) * 14) - 2, cy + (int)(sinf(a) * 14) - 2, 4, 4);
      }
      break;
    }
    case 45: { // Chave/Relogio
      drC(cx, cy, 15);
      drL(cx, cy, cx + (int)(cosf(f * 0.15f) * 10), cy + (int)(sinf(f * 0.15f) * 10));
      drL(cx, cy, cx + (int)(cosf(f * 0.04f) * 7), cy + (int)(sinf(f * 0.04f) * 7));
      break;
    }
    case 46: { // Fogos Duplos
      int r = (f * 2) % 18;
      for (int i = 0; i < 8; i++) {
        float a = i * 0.785f;
        pxW(24 + (int)(cosf(a) * r), 22 + (int)(sinf(a) * r));
        pxW(maxW - 24 + (int)(cosf(a) * r), 28 + (int)(sinf(a) * r));
      }
      break;
    }
    case 47: { // DNA Girando
      for (int i = 0; i < 10; i++) {
        int x = 8 + i * 8;
        int y1 = cy + (int)(sinf(f * 0.2f + i * 0.6f) * 12);
        int y2 = cy - (int)(sinf(f * 0.2f + i * 0.6f) * 12);
        flC(x, y1, 2); drC(x, y2, 2);
      }
      break;
    }
    case 48: { // Tunel 3D
      for (int i = 0; i < 4; i++) {
        int s = ((f * 2 + i * 10) % 40) + 4;
        drR(cx - s, cy - s / 2, s * 2, s);
      }
      break;
    }
    default: { // 49: Explosao Final
      int r = 4 + ((f * 3) % 24);
      drC(cx, cy, r);
      drC(cx, cy, max(1, r - 6));
      break;
    }
  }
}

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
    if (btnB()) {
      noTone(pinoBuzzer);
      while (btnB()) delay(10);
      return;
    }

    telaLimpa();
    flR(0, 0, 128, 10);
    display.setTextColor(SSD1306_BLACK);
    txtAt(2, 1, "[>] "); display.print(titulo);
    display.setTextColor(SSD1306_WHITE);

    if (vidId == 0) {
      // 1. Stickman: Luta Epica
      lnH(0, 52, 128);
      int x1 = (f < 40) ? (14 + f / 2) : (f < 90 ? 34 : 26);
      int x2 = (f < 40) ? (110 - f / 2) : (f < 110 ? 90 : 90 + (f - 110));
      int y1 = (f >= 45 && f < 65) ? 28 : 38;
      drC(x1, y1, 3);
      lnV(x1, y1 + 3, 7);
      drL(x1, y1 + 10, x1 - 3, y1 + 14);
      drL(x1, y1 + 10, x1 + 3, y1 + 14);
      drL(x1, y1 + 5, x1 + 6, y1 + 4);
      if (x2 < 126) {
        drC(x2, 38, 3);
        lnV(x2, 41, 7);
        drL(x2, 48, x2 - 3, 52);
        drL(x2, 48, x2 + 3, 52);
        drL(x2, 43, x2 - 6, 42);
      }
      if (f >= 75 && f < 130) {
        int beamW = min(90, (f - 75) * 4);
        flR(x1 + 7, 40, beamW, 5);
        if (somLigado && f % 3 == 0) tone(pinoBuzzer, 320 + (f % 15) * 45, 35);
      } else if (somLigado && (f == 42 || f == 55 || f == 68)) {
        tone(pinoBuzzer, 180, 60);
      }
    } else if (vidId == 1) {
      // 2. Sans vs Frisk
      utAtualizarMusica(7, 0, musPasso, proxNota);
      utDesenharBoss(7, 57, 13, 1, (f % 20 < 10) ? -2 : 2);
      drR(26, 26, 76, 26);
      int hx = 64 + (int)(sinf(f * 0.2f) * 24.0f);
      int hy = 38 + (int)(cosf(f * 0.25f) * 7.0f);
      flR(hx, hy, 3, 3);
      int ox = 28 + ((f * 3) % 70);
      flR(ox, 42, 3, 9);
      if (f % 35 > 22) flR(27, 32, 74, 5);
    } else if (vidId == 2) {
      // 3. Foguete ate a Lua
      if (f < 36) {
        int cnt = 3 - (f / 12);
        display.setTextSize(2); curAt(58, 22); display.print(cnt); display.setTextSize(1);
        if (somLigado && f % 12 == 0) tone(pinoBuzzer, 660, 80);
      } else if (f < 105) {
        int ry = 52 - (f - 36);
        display.fillTriangle(64, ry - 10, 58, ry, 70, ry, SSD1306_WHITE);
        flR(60, ry, 8, 8);
        drL(62, ry + 8, 60, ry + 14 + (f % 3));
        drL(66, ry + 8, 68, ry + 14 + (f % 3));
        for (int s = 0; s < 8; s++) pxW((s * 19 + f) % 128, (s * 13 + f * 2) % 44 + 11);
        if (somLigado && f % 4 == 0) tone(pinoBuzzer, 160 + (f - 36) * 12, 35);
      } else {
        drC(64, 78, 34);
        lnV(64, 28, 16);
        flR(64, 28, 12, 7);
        txtAt(28, 16, "POUSO NA LUA!");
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
        lnH(rx, wy, 4);
        lnH(rx, wy + 4, 4);
        lnH(rx, wy + 8, 4);
      }
      flR(56, cy - 1, 16, 12);
      flR(70, cy + 1, 9, 8);
      pxW(71, cy); pxW(77, cy);
      display.drawPixel(73, cy + 4, SSD1306_BLACK); display.drawPixel(77, cy + 4, SSD1306_BLACK);
      for (int s = 0; s < 6; s++) pxW((128 - (f * 3 + s * 23) % 128), 14 + (s * 7));
    } else if (vidId == 4) {
      // 5. Corrida F1 Turbo
      lnH(0, 24, 128);
      lnH(0, 48, 128);
      for (int lx = -(f * 6) % 20; lx < 128; lx += 20) lnH(lx, 36, 10);
      flR((f * 2) % 120, 27, 14, 6);
      flR((f * 3) % 120, 40, 14, 6);
      if (somLigado && f % 3 == 0) tone(pinoBuzzer, 180 + (f % 25) * 20, 30);
    } else if (vidId == 5) {
      // 6. Chuva de Meteoros
      flR(6, 40, 14, 14);
      flR(26, 34, 16, 20);
      flR(50, 38, 18, 16);
      flR(76, 32, 16, 22);
      flR(100, 39, 20, 15);
      for (int m = 0; m < 3; m++) {
        int mx = (m * 42 + f * 2) % 120 + 4;
        int my = 12 + ((f * 3 + m * 17) % 24);
        flC(mx, my, 2);
        drL(mx, my, mx - 6, my - 6);
        if (my > 30) {
          drL(64, 38, mx, my);
          if (somLigado && f % 4 == 0) tone(pinoBuzzer, 950 - my * 15, 25);
        }
      }
    } else if (vidId == 6) {
      // 7. Pac-Man Perseguicao
      int px = (f * 2) % 140 - 10;
      int gx = px - 22;
      for (int d = 8; d < 124; d += 12) if (d > px + 6) flC(d, 33, 1);
      flC(px, 33, 7);
      if ((f / 3) % 2 == 0) display.fillTriangle(px, 33, px + 8, 27, px + 8, 39, SSD1306_BLACK);
      if (gx > -8) {
        flC(gx, 31, 6);
        flR(gx - 6, 31, 13, 7);
        display.drawPixel(gx - 2, 30, SSD1306_BLACK); display.drawPixel(gx + 2, 30, SSD1306_BLACK);
      }
      if (somLigado && f % 6 == 0) tone(pinoBuzzer, ((f / 6) % 2 == 0) ? 440 : 587, 35);
    } else if (vidId == 7) {
      // 8. Matrix: Chuva de Codigo
      for (int c = 0; c < 16; c++) {
        int cy = 12 + ((f * (2 + (c % 3)) + c * 17) % 44);
        curAt(c * 8, cy);
        display.print((char)('0' + ((f + c * 7) % 10)));
        if (cy > 20) { curAt(c * 8, cy - 8); display.print((char)('A' + ((f + c * 3) % 26))); }
      }
      if (somLigado && f % 5 == 0) tone(pinoBuzzer, 700 + ((f * 73) % 600), 18);
    } else if (vidId == 8) {
      // 9. Duelo Sabre de Luz
      lnH(0, 52, 128);
      int sway = (int)(sinf(f * 0.25f) * 10.0f);
      // Jedi 1
      drC(36, 34, 3); lnV(36, 37, 9);
      drL(36, 46, 32, 52); drL(36, 46, 40, 52);
      drL(40, 40, 62, 24 + sway);
      drL(40, 41, 62, 25 + sway);
      // Sith 2
      drC(92, 34, 3); lnV(92, 37, 9);
      drL(92, 46, 88, 52); drL(92, 46, 96, 52);
      drL(88, 40, 64, 24 + sway);
      if (abs(sway) < 3) {
        drC(63, 25 + sway, 4);
        if (somLigado) tone(pinoBuzzer, 1100, 25);
      } else if (somLigado && f % 4 == 0) tone(pinoBuzzer, 140 + abs(sway) * 12, 30);
    } else if (vidId == 9) {
      // 10. Dino vs Meteoro
      lnH(0, 52, 128);
      int dx = 20 + (f / 2) % 85;
      int dy = (f % 24 < 8) ? 32 : 40;
      flR(dx, dy, 8, 10);
      flR(dx + 5, dy - 4, 6, 5);
      int mx = 120 - (f % 50) * 2;
      int my = 12 + (f % 50);
      flC(mx, my, 4);
      drL(mx, my, mx + 10, my - 10);
      if (somLigado && f % 8 == 0) tone(pinoBuzzer, 300 + (my * 8), 25);
    } else if (vidId == 10) {
      // 11. Aquario de Peixes
      for (int p = 0; p < 4; p++) {
        int px = ((p % 2 == 0) ? (f * 2 + p * 30) : (128 - (f * 2 + p * 25) % 128)) % 128;
        int py = 18 + p * 9 + (int)(sinf(f * 0.15f + p) * 2.0f);
        drC(px, py, 3);
        drL(px - 3, py, px - 7, py - 3);
        drL(px - 3, py, px - 7, py + 3);
      }
      // Bolhas
      for (int b = 0; b < 5; b++) drC(20 + b * 22, 54 - ((f + b * 11) % 40), 1);
      if (somLigado && f % 14 == 0) tone(pinoBuzzer, 800 + (f % 5) * 120, 20);
    } else if (vidId == 11) {
      // 12. Futebol: Golaco!
      lnH(0, 52, 128);
      drR(102, 26, 22, 26); // Trave
      int bx = (f < 25) ? 24 : min(114, 24 + (f - 25) * 3);
      int by = (f < 25) ? 48 : (int)(48 - sinf(min(3.14f, (f - 25) * 0.1f)) * 24.0f);
      flC(bx, by, 3);
      drC(18, 38, 3); lnV(18, 41, 11);
      if (bx >= 102) {
        txtAt(38, 16, "GOOOOOL!!!");
        if (somLigado && f % 5 == 0) tone(pinoBuzzer, 988 + (f % 3) * 150, 35);
      } else if (somLigado && f == 25) tone(pinoBuzzer, 260, 50);
    } else if (vidId == 12) {
      // 13. Invasao OVNI
      int ux = 64 + (int)(sinf(f * 0.12f) * 38.0f);
      drC(ux, 20, 6);
      flR(ux - 12, 20, 25, 4);
      if ((f / 10) % 2 == 0) {
        display.drawTriangle(ux, 24, ux - 14, 54, ux + 14, 54, SSD1306_WHITE);
        flC(ux, 52 - (f % 24), 2); // abducao
        if (somLigado && f % 3 == 0) tone(pinoBuzzer, 500 + (f % 10) * 60, 25);
      }
      lnH(0, 54, 128);
    } else if (vidId == 13) {
      // 14. Vulcao em Erupcao
      display.fillTriangle(64, 24, 34, 54, 94, 54, SSD1306_WHITE);
      display.fillRect(58, 24, 12, 4, SSD1306_BLACK);
      for (int p = 0; p < 8; p++) {
        int t = (f + p * 7) % 24;
        int px = 64 + ((p % 2 == 0) ? 1 : -1) * (t * (1 + p % 3) / 2);
        int py = 24 - t + (t * t) / 14;
        if (py > 10 && py < 55) flC(px, py, 2);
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
      drR(rx, 16, 16, 12);
      flR(rx + 3, 20, 3, 3); flR(rx + 10, 20, 3, 3);
      drR(rx - 2, 29, 20, 14);
      drL(rx - 2, 32, rx - 10, step ? 24 : 40);
      drL(rx + 18, 32, rx + 26, step ? 40 : 24);
      drL(rx + 3, 43, rx + (step ? 0 : 5), 54);
      drL(rx + 13, 43, rx + (step ? 16 : 11), 54);
    } else if (vidId == 15) {
      // 16. Ninja das Shurikens
      lnH(0, 52, 128);
      flC(20, 38, 3); lnV(20, 41, 11);
      int sx = 28 + (f * 5) % 92;
      int sy = 36 + (int)(sinf(f * 0.3f) * 6.0f);
      drL(sx - 4, sy, sx + 4, sy);
      drL(sx, sy - 4, sx, sy + 4);
      drR(114, 30, 8, 22);
      if (somLigado && f % 6 == 0) tone(pinoBuzzer, 1200 - (sx * 4), 18);
    } else if (vidId == 16) {
      // 17. Trem Bala Expresso
      lnH(0, 48, 128);
      for (int p = 0; p < 6; p++) lnV((128 - (f * 6 + p * 24) % 128), 14, 34);
      flR(18, 34, 82, 13);
      display.fillTriangle(100, 34, 100, 47, 116, 47, SSD1306_WHITE);
      for (int w = 24; w < 94; w += 12) display.fillRect(w, 37, 7, 4, SSD1306_BLACK);
      if (somLigado && f % 8 == 0) tone(pinoBuzzer, 220, 25);
    } else if (vidId == 17) {
      // 18. Batalha Espacial 3D
      for (int s = 0; s < 14; s++) {
        int dist = (f * 3 + s * 11) % 60;
        float a = s * 0.45f;
        pxW(64 + (int)(cosf(a) * dist), 33 + (int)(sinf(a) * dist * 0.5f));
      }
      int tx = 64 + (int)(sinf(f * 0.1f) * 28.0f);
      drC(tx, 28, 7);
      if (f % 10 < 4) {
        drL(10, 54, tx, 28);
        drL(118, 54, tx, 28);
        if (somLigado) tone(pinoBuzzer, 900 - (f % 4) * 150, 20);
      }
    } else if (vidId == 18) {
      // 19. Pinguim no Gelo
      lnH(0, 50, 128);
      int px = (f * 2) % 130 - 6;
      int py = 42 - abs((int)(sinf(f * 0.25f) * 10.0f));
      flC(px, py, 5);
      flC(px, py - 6, 3);
      drL(px + 3, py - 6, px + 6, py - 5);
      if (somLigado && f % 10 == 0) tone(pinoBuzzer, 660 + (py % 5) * 40, 25);
    } else {
      // 20. Fogos de Artificio
      int ciclo = f % 30;
      int fx = 24 + ((f / 30) * 37) % 80;
      int fy = 18 + ((f / 30) * 19) % 20;
      if (ciclo < 12) {
        pxW(fx, 54 - ciclo * 3);
        if (somLigado && ciclo % 3 == 0) tone(pinoBuzzer, 400 + ciclo * 40, 18);
      } else {
        int r = (ciclo - 12) * 2;
        for (int k = 0; k < 8; k++) {
          float a = k * 0.785f;
          pxW(fx + (int)(cosf(a) * r), fy + (int)(sinf(a) * r));
        }
        if (somLigado && ciclo == 12) tone(pinoBuzzer, 160, 70);
      }
    }
    if (vidId >= 20) {
      telaLimpa();
      desenharAnimacaoExtra50(vidId - 20, f, 128, 52);
    }

    lnH(0, 56, 128);
    int progW = (f * 124) / TOTAL_FRAMES;
    flR(2, 59, progW, 3);
    showDelay(42);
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

  // Baralho embaralhado com 62 animacoes DIFERENTES (12 Shorts + 50 Gameplays)!
  // Nenhuma animacao se repete ate passar por TODAS as 62!
  const int TOTAL_SHORTS = 62;
  uint8_t deck[62];
  int deckPos = TOTAL_SHORTS;
  auto embaralharDeck = [&]() {
    for (int i = 0; i < TOTAL_SHORTS; i++) deck[i] = i;
    for (int i = TOTAL_SHORTS - 1; i > 0; i--) {
      int j = random(0, i + 1);
      uint8_t tmp = deck[i]; deck[i] = deck[j]; deck[j] = tmp;
    }
    deckPos = 0;
  };
  embaralharDeck();
  int animAtual = deck[deckPos++];
  unsigned long seed = millis() ^ 0x5A3C19UL;

  const char* prefixos[12] = {"POV:", "OMG!", "TESTE", "MEGA", "TOP", "WOW!", "MODO", "TURBO", "RARO", "EPIC", "ULTRA", "LIVE"};
  const char* temas12[12]  = {"Parkour", "Quica", "Espiral", "Dodge", "Chuva", "Foguete", "Batida", "Meme", "Cubo3D", "Portal", "Drift", "Slime"};

  while (true) {
    processarControleP2();
    if (btnB()) {
      noTone(pinoBuzzer);
      while (btnB()) delay(10);
      return;
    }

    int d = lerDirecaoJoystick();
    if (d == 2 || p2Baixo) {
      shortNum++; frame = 0; curtiu = false;
      if (deckPos >= TOTAL_SHORTS) embaralharDeck();
      animAtual = deck[deckPos++];
      seed = (seed * 1103515245UL + 12345UL) ^ micros();
      likesBase = 500 + (seed % 95000UL);
      beep(760, 20);
      esperarVoltarAoCentro();
    } else if ((d == 0 || p2Cima) && shortNum > 1) {
      shortNum--; frame = 0; curtiu = false;
      if (deckPos >= TOTAL_SHORTS) embaralharDeck();
      animAtual = deck[deckPos++];
      seed = (seed * 1103515245UL + 12345UL) ^ micros();
      likesBase = 500 + (seed % 95000UL);
      beep(520, 20);
      esperarVoltarAoCentro();
    }

    if (btnA() || botao8Pressionado()) {
      curtiu = !curtiu;
      beep(curtiu ? 1320 : 420, 35);
      while (btnA() || botao8Pressionado()) delay(10);
    }

    telaLimpa();
    lnV(96, 0, 64);
    txtAt(99, 2, "SHRT");
    txtAt(99, 12, "#"); display.print(shortNum);
    strAt(99, 26, curtiu ? "<3*" : "<3 ");
    curAt(99, 36); display.print((likesBase + (curtiu ? 1 : 0)) / 1000); prTxt("K");
    txtAt(99, 50, "^v");

    if (animAtual >= 12) {
      // Uma das 50 gameplays/animacoes totalmente diferentes!
      desenharAnimacaoExtra50(animAtual - 12, frame, 94, 52);
    } else {
      int f = frame;
      if (animAtual == 0) { lnH(0, 46, 94); int ox = 94 - (f * 3) % 96; flR(ox, 38, 6, 8); int py = (ox > 16 && ox < 40) ? 26 : 36; drC(24, py, 3); lnV(24, py + 3, 7); }
      else if (animAtual == 1) { int bx = 10 + abs(((f * 3) % 148) - 74); int by = 8 + abs(((f * 2) % 72) - 36); drR(6, 4, 82, 44); flC(bx, by, 4); }
      else if (animAtual == 2) { for (int i = 0; i < 16; i++) { float a = (f * 0.12f) + i * 0.45f; int r = 2 + i * 2; pxW(48 + (int)(cosf(a) * r), 26 + (int)(sinf(a) * r * 0.65f)); } }
      else if (animAtual == 3) { drR(14, 8, 66, 36); int hx = 47 + (int)(sinf(f * 0.15f) * 20.0f); int hy = 26 + (int)(cosf(f * 0.2f) * 10.0f); flR(hx, hy, 3, 3); flR(16 + (f * 3) % 60, 32, 3, 10); }
      else if (animAtual == 4) { for (int c = 0; c < 11; c++) { int y = (f * 2 + c * 13) % 48; lnV(4 + c * 8, y, 6); } }
      else if (animAtual == 5) { int ry = 48 - (f * 2) % 48; display.fillTriangle(48, ry - 8, 43, ry, 53, ry, SSD1306_WHITE); pxW(48, ry + 3); }
      else if (animAtual == 6) { for (int b = 0; b < 9; b++) { int h = 6 + abs((int)(sinf(f * 0.2f + b * 0.8f) * 34.0f)); flR(6 + b * 9, 48 - h, 6, h); } }
      else if (animAtual == 7) { drC(48, 26, 18); flC(41, 22, 2); if ((frame / 8) % 2 == 0) flC(55, 22, 2); else lnH(52, 22, 6); drL(40, 33, 56, 33); }
      else if (animAtual == 8) { int w = 6 + abs((int)(sinf(f * 0.1f) * 16.0f)); drR(48 - w, 12, w * 2, 28); drR(48 - w / 2, 16, w, 20); }
      else if (animAtual == 9) { for (int r = (f % 8); r < 24; r += 6) drC(48, 26, r); }
      else if (animAtual == 10) { lnH(0, 44, 94); int cx = (f * 3) % 82; flR(cx, 36, 14, 6); drC(cx - 3, 42, 2); }
      else { int sy = 44 - abs((int)(sinf(f * 0.2f) * 20.0f)); flC(48, sy, 7); display.drawPixel(46, sy - 2, SSD1306_BLACK); display.drawPixel(50, sy - 2, SSD1306_BLACK); }
    }

    if (somLigado && frame % 5 == 0) {
      int nota = 240 + ((int)((seed + (frame / 5) * 97) % 10) * 65);
      tone(pinoBuzzer, nota, 30);
    }

    display.fillRect(0, 53, 95, 11, SSD1306_BLACK);
    curAt(1, 55);
    display.print(prefixos[animAtual % 12]);
    prTxt(" ");
    if (animAtual < 12) display.print(temas12[animAtual]);
    else { prTxt("Bolt #"); display.print(animAtual - 11); }

    dispShow();
    frame++;
    delay(45);
  }
}


// =========================================================================
// CATEGORIA: GEMINI (Chat + Status do Bolt-compilador no GitHub Actions!)
// Chaves salvas somente na memoria de sessao (ou configure na EEPROM depois)
// =========================================================================
String geminiApiKey = "";
String githubToken = "";

void carregarChavesEEPROM() {
  ChavesEEPROM c;
  EEPROM.get(EEPROM_ADDR_KEYS, c);
  if (c.magic == EEPROM_KEYS_MAGIC) {
    c.apiKey[79] = '\0';
    c.ghToken[99] = '\0';
    geminiApiKey = String(c.apiKey);
    githubToken = String(c.ghToken);
  }
}

void salvarChavesEEPROM(const String& api, const String& tok) {
  ChavesEEPROM c;
  memset(&c, 0, sizeof(c));
  c.magic = EEPROM_KEYS_MAGIC;
  strncpy(c.apiKey, api.c_str(), 79);
  strncpy(c.ghToken, tok.c_str(), 99);
  EEPROM.put(EEPROM_ADDR_KEYS, c);
  EEPROM.commit();
  geminiApiKey = api;
  githubToken = tok;
}

void geminiAbrirPortalConfig() {
  // Abre um Wi-Fi proprio do console para voce colar as chaves pelo celular/PC!
  WiFi.mode(WIFI_AP);
  WiFi.softAP("BoltConsole_Keys", "12345678");
  WebServer srv(80);
  bool salvo = false;

  srv.on("/", HTTP_GET, [&]() {
    String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>Bolt Keys</title><style>body{font:16px sans-serif;background:#111;color:#fff;padding:16px}"
      "input{width:100%;padding:10px;margin:8px 0;box-sizing:border-box}button{padding:12px 20px;font-size:16px}</style></head><body>"
      "<h3>Configurar Chaves (EEPROM)</h3>"
      "<form method='POST' action='/save'>"
      "<label>Gemini API Key:</label><input name='api' value='" + geminiApiKey + "' placeholder='Cole sua chave AIza/AQ...'>"
      "<label>GitHub Token (opcional):</label><input name='tok' value='" + githubToken + "' placeholder='ghp_... ou github_pat_...'>"
      "<button type='submit'>Salvar na EEPROM</button></form></body></html>";
    srv.send(200, "text/html", html);
  });

  srv.on("/save", HTTP_POST, [&]() {
    String novaApi = srv.arg("api"); novaApi.trim();
    String novoTok = srv.arg("tok"); novoTok.trim();
    if (novaApi.length() == 0) novaApi = geminiApiKey;
    if (novoTok.length() == 0) novoTok = githubToken;
    salvarChavesEEPROM(novaApi, novoTok);
    salvo = true;
    srv.send(200, "text/html", "<html><body style='background:#111;color:#0f0;font:18px sans-serif;text-align:center;padding:30px'><h3>Salvo na EEPROM!</h3><p>Pode fechar esta pagina.</p></body></html>");
  });

  srv.begin();
  while (!salvo) {
    srv.handleClient();
    processarControleP2();
    if (btnB()) { while (btnB()) delay(10); break; }
    telaLimpa();
    txtAt(6, 2, "CONFIG CHAVES WIFI");
    lnH(0, 12, 128);
    txtAt(0, 18, "Rede:BoltConsole_Keys");
    txtAt(0, 29, "Senha: 12345678");
    txtAt(0, 40, "Abra: 192.168.4.1");
    txtAt(0, 54, "B: Cancelar");
    dispShow();
    delay(20);
  }
  srv.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  if (salvo) {
    beep2(880, 70, 1318, 90);
    geminiMostrarTexto("EEPROM OK", "Chaves salvas no ESP32 com sucesso!");
  }
}

void geminiMostrarTexto(const String& titulo, const String& texto) {
  int linIni = 0;
  const int charsPorLinha = 21;
  int totalLinhas = max(1, (int)((texto.length() + charsPorLinha - 1) / charsPorLinha));
  while (true) {
    processarControleP2();
    if (btnB() || btnA()) { while (btnB() || btnA()) delay(10); return; }
    int d = lerDirecaoJoystick();
    if ((d == 2 || p2Baixo) && linIni + 4 < totalLinhas) { linIni++; delay(130); }
    if ((d == 0 || p2Cima) && linIni > 0) { linIni--; delay(130); }

    telaLimpa();
    txtAt(0, 0, titulo.c_str());
    lnH(0, 9, 128);
    for (int i = 0; i < 4; i++) {
      int ln = linIni + i;
      if (ln >= totalLinhas) break;
      int p0 = ln * charsPorLinha;
      curAt(0, 12 + i * 10);
      display.print(texto.substring(p0, min((int)texto.length(), p0 + charsPorLinha)));
    }
    txtAt(0, 56, "Joy:Rolar  A/B:Voltar");
    dispShow();
    delay(25);
  }
}

void geminiConectarWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  BancoWifiEEPROM banco;
  carregarBancoWifi(banco);
  if (banco.qtd <= 0) return;
  WiFi.mode(WIFI_STA);
  for (int i = 0; i < banco.qtd && WiFi.status() != WL_CONNECTED; i++) {
    telaLimpa();
    txtAt(0, 18, "Conectando WiFi...");
    curAt(0, 34); display.print(banco.redes[i].ssid);
    dispShow();
    WiFi.begin(banco.redes[i].ssid, banco.redes[i].senha);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 5000UL) delay(150);
  }
}

void geminiChecarCompilador() {
  geminiConectarWifi();
  if (WiFi.status() != WL_CONNECTED) {
    geminiMostrarTexto("COMPILADOR", "Sem WiFi conectado! Conecte em Ajustes.");
    return;
  }
  telaLimpa();
  txtAt(0, 22, "Checando GitHub...");
  txtAt(0, 36, "Bolt-compilador");
  dispShow();

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  if (http.begin(client, "https://api.github.com/repos/boltgovisk/Bolt-compilador/actions/runs?per_page=1")) {
    http.addHeader("User-Agent", "BoltConsole-ESP32");
    if (githubToken.length() > 0) http.addHeader("Authorization", "Bearer " + githubToken);
    int code = http.GET();
    if (code == 200) {
      String body = http.getString();
      String status = "OK";
      if (body.indexOf("\"conclusion\":\"failure\"") >= 0) status = "ERRO na compilacao! Abra GitHub Actions para ver a linha.";
      else if (body.indexOf("\"conclusion\":\"success\"") >= 0) status = "SUCESSO! Nova versao pronta para atualizar via WiFi.";
      else if (body.indexOf("\"status\":\"in_progress\"") >= 0) status = "Compilando agora... aguarde ~2 minutos.";
      else status = "Status: concluido (" + String(BOLT_VERSAO) + ")";
      geminiMostrarTexto("BOLT-COMPILADOR", status);
    } else {
      geminiMostrarTexto("ERRO GITHUB", "HTTP " + String(code) + " - Verifique token/rede.");
    }
    http.end();
  }
  client.stop();
}

void geminiEnviarPrompt(const String& prompt) {
  if (geminiApiKey.length() < 10) {
    geminiMostrarTexto("SEM API KEY", "Configure sua Gemini API Key no menu (item 3).");
    return;
  }
  geminiConectarWifi();
  if (WiFi.status() != WL_CONNECTED) {
    geminiMostrarTexto("GEMINI", "Sem WiFi conectado! Conecte em Ajustes.");
    return;
  }
  telaLimpa();
  txtAt(0, 20, "GEMINI PENSANDO...");
  dispShow();

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(15000);
  String url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=" + geminiApiKey;
  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/json");
    String safeP = prompt;
    safeP.replace("\\", "\\\\");
    safeP.replace("\"", "\\\"");
    String payload = "{\"contents\":[{\"parts\":[{\"text\":\"" + safeP + " (responda curto em portugues, max 120 chars)\"}]}]}";
    int code = http.POST(payload);
    if (code == 200) {
      String resp = http.getString();
      int idx = resp.indexOf("\"text\":");
      if (idx >= 0) {
        int q1 = resp.indexOf('\"', idx + 7);
        int q2 = resp.indexOf('\"', q1 + 1);
        String ans = (q1 >= 0 && q2 > q1) ? resp.substring(q1 + 1, q2) : "Resposta recebida!";
        ans.replace("\\n", " ");
        geminiMostrarTexto("GEMINI", ans);
      } else {
        geminiMostrarTexto("GEMINI", "Resposta recebida (sem texto).");
      }
    } else {
      geminiMostrarTexto("ERRO GEMINI", "HTTP " + String(code) + " - Verifique API Key.");
    }
    http.end();
  }
  client.stop();
}


String geminiDigitarPromptOLED() {
  const char* tecl = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ?.,!-+";
  int numChars = (int)strlen(tecl);
  int totalOpts = numChars + 2; // + DL e OK (igual ao teclado do Wi-Fi!)
  const int cols = 9;
  int idx = 0;
  String texto = "";

  while (true) {
    processarControleP2();
    int d = lerDirecaoJoystick();
    if (d == 1 || p2Dir) { idx = (idx + 1) % totalOpts; beep(620, 15); delay(110); }
    if (d == 3 || p2Esq) { idx = (idx - 1 + totalOpts) % totalOpts; beep(560, 15); delay(110); }
    if (d == 2 || p2Baixo) { idx = (idx + cols) % totalOpts; beep(520, 15); delay(120); }
    if (d == 0 || p2Cima) { idx = (idx - cols + totalOpts) % totalOpts; beep(660, 15); delay(120); }

    if (btnA() || btn8()) {
      unsigned long t0 = millis();
      while (btnA() || btn8()) { delay(10); }
      if (millis() - t0 >= 600) {
        // Segurar A/8 por 0.6s tambem envia o prompt!
        beep2(880, 40, 1318, 60);
        return texto;
      } else if (idx == numChars) {
        // DL: apaga o ultimo caractere!
        if (texto.length() > 0) texto.remove(texto.length() - 1);
        beep(400, 25);
      } else if (idx == numChars + 1) {
        // OK: envia o prompt!
        beep2(880, 40, 1318, 60);
        return texto;
      } else if (texto.length() < 90) {
        texto += tecl[idx];
        beep(780, 18);
      }
    }
    if (btnB()) {
      while (btnB()) delay(10);
      return "";
    }

    telaLimpa();
    txtAt(0, 0, "DIGITE SEU PROMPT:");
    lnH(0, 9, 128);
    String vis = (texto.length() > 21) ? texto.substring(texto.length() - 21) : texto;
    curAt(0, 12);
    display.print(vis);
    prTxt("_");
    lnH(0, 22, 128);

    int rowSel = idx / cols;
    int firstRow = max(0, rowSel - 1);
    for (int row = 0; row < 2; row++) {
      int curRow = firstRow + row;
      for (int col = 0; col < cols; col++) {
        int ci = curRow * cols + col;
        if (ci >= totalOpts) break;
        int x = 2 + col * 14;
        int y = 26 + row * 12;
        if (ci == idx) {
          flR(x - 1, y - 1, (ci >= numChars ? 14 : 10), 10);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.setTextColor(SSD1306_WHITE);
        }
        curAt(x + (ci >= numChars ? 0 : 1), y);
        if (ci == numChars) prTxt("DL");
        else if (ci == numChars + 1) prTxt("OK");
        else display.write(tecl[ci]);
      }
    }
    display.setTextColor(SSD1306_WHITE);
    txtAt(0, 56, "A:Sel DL:Del OK:Env");
    dispShow();
    delay(20);
  }
}


void geminiDispararWorkflow(const String& pedido) {
  if (githubToken.length() < 10) {
    geminiMostrarTexto("SEM GH TOKEN", "Configure seu GitHub Token em > GEMINI -> 4. Config GH Token.");
    return;
  }
  geminiConectarWifi();
  if (WiFi.status() != WL_CONNECTED) {
    geminiMostrarTexto("GITHUB", "Sem WiFi conectado! Conecte em Ajustes.");
    return;
  }
  telaLimpa();
  txtAt(0, 18, "Enviando pedido");
  txtAt(0, 32, "pro Bolt-compilador..");
  dispShow();

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(15000);
  String url = "https://api.github.com/repos/boltgovisk/Bolt-compilador/actions/workflows/gemini-update.yml/dispatches";
  if (http.begin(client, url)) {
    http.addHeader("User-Agent", "BoltConsole-ESP32");
    http.addHeader("Accept", "application/vnd.github+json");
    http.addHeader("Authorization", "Bearer " + githubToken);
    http.addHeader("Content-Type", "application/json");
    String safeP = pedido;
    safeP.replace("\\", "\\\\");
    safeP.replace("\"", "\\\"");
    String payload = "{\"ref\":\"main\",\"inputs\":{\"prompt\":\"" + safeP + "\"}}";
    int code = http.POST(payload);
    http.end();
    if (code == 204 || code == 200) {
      beep2(880, 50, 1318, 70);
      geminiMostrarTexto("ENVIADO!", "Pedido enviado! Aguarde ~2 min e cheque em 2. Status Compilador.");
    } else {
      geminiMostrarTexto("ERRO GITHUB", "HTTP " + String(code) + " - Confira token (Actions R/W) e arquivo gemini-update.yml.");
    }
  }
  client.stop();
}

void abrirGeminiHub() {
  const char* itens[5] = {
    "1. Conversar Gemini",
    "2. Pedir Atualizacao",
    "3. Status Compilador",
    "4. Config API Key",
    "5. Config GH Token"
  };
  int sel = 0;
  while (true) {
    processarControleP2();
    if (btnB()) {
      while (btnB()) delay(10);
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
      return;
    }
    int d = lerDirecaoJoystick();
    if (d == 0 || p2Cima) { sel = (sel + 4) % 5; beep(640, 20); esperarVoltarAoCentro(); }
    if (d == 2 || p2Baixo) { sel = (sel + 1) % 5; beep(560, 20); esperarVoltarAoCentro(); }
    if (btnA() || btn8()) {
      while (btnA() || btn8()) delay(10);
      beep(880, 40);
      if (sel == 0) {
        String perg = geminiDigitarPromptOLED();
        if (perg.length() > 0) geminiEnviarPrompt(perg);
      } else if (sel == 1) {
        String pedido = geminiDigitarPromptOLED();
        if (pedido.length() > 0) geminiDispararWorkflow(pedido);
      } else if (sel == 2) {
        geminiChecarCompilador();
      } else if (sel == 3 || sel == 4) {
        geminiAbrirPortalConfig();
      }
    }
    telaLimpa();
    txtAt(18, 0, "GEMINI & GITHUB");
    lnH(0, 9, 128);
    for (int i = 0; i < 5; i++) {
      strAt(2, 12 + i * 8, (sel == i) ? ">" : " ");
      display.print(itens[i]);
    }
    txtAt(0, 56, "A:Abrir  B:Voltar");
    dispShow();
    delay(25);
  }
}

void abrirMiniYouTube() {
  const int TOTAL_VIDEOS = 70;
  const char* videos[70] = {
    "Stickman: Luta Epica", "Sans vs Frisk (Anim)", "Foguete ate a Lua", "Gatinho Nyan Cat",
    "Corrida F1 Turbo", "Chuva de Meteoros", "Pac-Man Perseguicao", "Matrix: Chuva Codigo",
    "Duelo Sabre de Luz", "Dino vs Meteoro", "Aquario de Peixes", "Futebol: Golaco!",
    "Invasao OVNI Disco", "Vulcao em Erupcao", "Robo Dancando Funk", "Ninja das Shurikens",
    "Trem Bala Expresso", "Batalha Espacial 3D", "Pinguim no Gelo", "Fogos de Artificio",
    "GP: Snake Recorde", "GP: Pong Rally Pro", "GP: Flappy Bird 99", "GP: Breakout Turbo",
    "GP: Space Invaders", "GP: Dino Run Speed", "GP: Tetris Line 4x", "GP: Geometry Dash",
    "GP: Doom 3D Rush", "GP: BedWars 3D", "GP: Minicraft 3D", "GP: Hadouken SF!",
    "GP: Subway Bolt", "GP: Jetpack Bolt", "GP: Fruit Ninja", "GP: Tank Arena",
    "GP: Ninja Jump", "GP: Helicoptero", "GP: Frogger Pro", "GP: Asteroides",
    "GP: Submarino", "GP: Pescaria Epica", "GP: Battle Royale", "GP: Corrida Turbo",
    "GP: Coin Rush", "GP: Defesa Torre", "GP: Esquiva Laser", "GP: Boss Fight",
    "GP: Campo Minado", "GP: Jogo da Velha", "GP: Xadrez Mini", "GP: 2048 Combo",
    "GP: Torre Hanoi", "GP: Labirinto", "GP: Batalha Naval", "GP: Sans Blaster",
    "GP: Asgore Tridente", "GP: Undyne Lancas", "GP: Papyrus Ossos", "GP: Omega Flowey",
    "GP: Asriel Estrelas", "Anim: Jukebox Vinyl", "Anim: Radar Esp.", "Anim: Coracoes",
    "Anim: Engrenagem", "Anim: Relogio", "Anim: Fogos Duplos", "Anim: DNA Girando",
    "Anim: Tunel 3D", "Anim: Explosao"
  };
  int aba = 0; // 0 = VIDEOS, 1 = SHORTS
  int sel = 0, top = 0;

  while (true) {
    processarControleP2();
    int d = lerDirecaoJoystick();
    if (d == 1 || p2Dir) { aba = 1; beep(700, 20); esperarVoltarAoCentro(); }
    if (d == 3 || p2Esq) { aba = 0; beep(600, 20); esperarVoltarAoCentro(); }

    if (aba == 0) {
      if (d == 2 || p2Baixo) { sel = (sel + 1) % TOTAL_VIDEOS; beep(580, 18); esperarVoltarAoCentro(); }
      if (d == 0 || p2Cima) { sel = (sel + TOTAL_VIDEOS - 1) % TOTAL_VIDEOS; beep(640, 18); esperarVoltarAoCentro(); }
      if (sel < top) top = sel;
      if (sel >= top + 4) top = sel - 3;
    }

    if (btnB()) {
      beep(380, 40);
      while (btnB()) delay(10);
      return;
    }

    if (btnA() || botao8Pressionado()) {
      while (btnA() || botao8Pressionado()) delay(10);
      beep(920, 40);
      if (aba == 1) {
        abrirYouTubeShorts();
      } else {
        reproduzirMiniVideo(sel, videos[sel]);
        // Avanca selecao automaticamente para facilitar maratonar!
        sel = (sel + 1) % TOTAL_VIDEOS;
      }
    }

    telaLimpa();
    // Cabecalho com abas [VIDEOS] e [SHORTS]
    flR(0, 0, 128, 10);
    display.setTextColor(SSD1306_BLACK);
    strAt(2, 1, aba == 0 ? "[VIDEOS]  SHORTS " : " VIDEOS  [SHORTS]");
    display.setTextColor(SSD1306_WHITE);

    if (aba == 0) {
      for (int k = 0; k < 4; k++) {
        int idx = top + k;
        if (idx >= TOTAL_VIDEOS) break;
        strAt(2, 14 + k * 10, sel == idx ? ">" : " ");
        display.print(videos[idx]);
      }
      txtAt(0, 56, "[A]Ver  <Esq/Dir>Aba");
    } else {
      txtAt(18, 18, "YOUTUBE SHORTS");
      txtAt(10, 30, "Feed INFINITO de");
      txtAt(10, 40, "animacoes + som!");
      txtAt(0, 56, "[A]Abrir Shorts [B]Sair");
    }
    showDelay(20);
  }
}


// =========================================================================
// TABELAS DE MUSICAS UNDERTALE - 18 FAIXAS 100% COMPLETAS (PROGMEM)
// Cole este bloco no lugar das tabelas antigas e de utAtualizarMusica()
// Cada nota = {frequencia_Hz, duracao_ms} | {0, ms} = pausa/silencio
// =========================================================================

struct NotaUT { uint16_t freq; uint16_t durMs; };

void utAtualizarMusica(int bossId, int faseMus, int &passo, unsigned long &proxNota) {
  if (!musicaLigada || telaDesligadaPorInatividade) return;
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

  // Last Breath (3 fases com musicas distintas!)
  static const NotaUT mLB1[] PROGMEM = {
    // Fase 1: "Not a Slacker Anymore" — tema calmo/melancolico + virada
    {294,140},{0,40},{294,140},{0,40},{587,220},{0,40},{440,260},{0,70},
    {415,150},{0,30},{392,180},{0,30},{349,220},{0,30},{294,150},{349,150},{392,220},{0,60},
    {262,140},{0,40},{262,140},{0,40},{587,220},{0,40},{440,260},{0,70},
    {415,150},{0,30},{392,180},{0,30},{349,220},{0,30},{294,150},{349,150},{392,240},{0,120},
    {247,140},{0,40},{247,140},{0,40},{587,220},{0,40},{440,260},{0,70},
    {415,150},{0,30},{392,180},{0,30},{349,260},{0,40},{440,220},{392,220},{349,300},{0,100}
  };
  static const NotaUT mLB2[] PROGMEM = {
    // Fase 2: "The Slaughter Continues" — rapido, agressivo e tenso!
    {294,95},{294,95},{587,120},{440,140},{415,100},{392,110},{349,120},{294,95},{349,95},{392,120},
    {262,95},{262,95},{587,120},{440,140},{415,100},{392,110},{349,120},{294,95},{349,95},{392,120},
    {349,95},{392,95},{440,110},{523,120},{466,100},{440,110},{392,120},{349,100},{330,110},{294,130},
    {587,95},{554,95},{523,95},{494,95},{466,95},{440,120},{415,110},{392,110},{349,110},{440,180},{0,60}
  };
  static const NotaUT mLB3[] PROGMEM = {
    // Fase 3: "An Enigmatic Encounter" — Gaster sombrio, grave e epico!
    {147,190},{0,30},{220,170},{0,30},{233,180},{0,30},{220,210},{0,50},
    {147,190},{0,30},{294,170},{0,30},{277,180},{0,30},{233,210},{0,50},
    {165,160},{196,160},{220,180},{262,180},{233,180},{220,180},{196,180},{175,240},{0,60},
    {147,120},{220,120},{294,120},{349,160},{330,140},{294,160},{277,200},{220,240},{0,80},
    {110,220},{147,200},{165,200},{175,220},{196,220},{220,260},{0,90}
  };

  static const NotaUT mSpiderDance[] PROGMEM = {
    // Muffet — "Spider Dance" (rapido, animado e saltitante!)
    {349,95},{415,95},{523,110},{622,95},{523,95},{415,95},{349,110},{0,30},
    {349,95},{415,95},{523,110},{622,95},{698,130},{622,95},{523,110},{0,30},
    {330,95},{392,95},{494,110},{587,95},{494,95},{392,95},{330,110},{0,30},
    {349,95},{415,95},{523,95},{587,95},{622,120},{523,110},{415,120},{0,40},
    {698,100},{622,95},{587,95},{523,110},{466,95},{415,95},{392,110},{349,140},{0,40}
  };

  if (bossId == 7) { tab = mSans; tam = 111; }
  else if (bossId == 9) { // Muffet -> Spider Dance!
    tab = mSpiderDance; tam = (int)(sizeof(mSpiderDance) / sizeof(mSpiderDance[0]));
  }
  else if (bossId == 10) { // Last Breath (3 fases distintas!)
    if (faseMus <= 1) { tab = mLB1; tam = (int)(sizeof(mLB1) / sizeof(mLB1[0])); }
    else if (faseMus == 2) { tab = mLB2; tam = (int)(sizeof(mLB2) / sizeof(mLB2[0])); }
    else { tab = mLB3; tam = (int)(sizeof(mLB3) / sizeof(mLB3[0])); }
  }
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

// =========================================================================
// DESENHO DOS 8 BOSSES DE UNDERTALE (14x12 px centralizado em x+dx, y)
// bossId: 0=Toriel, 1=Papyrus, 2=Undyne, 3=Mettaton, 4=Asgore, 5=OmegaFlowey, 6=Asriel, 7=Sans
// expr: 0=normal, 1=ataque/bravo, 2=dano/cansado, 3=feliz/sorriso, 4=glitch/pesadelo
// =========================================================================
// Skin de Coracao nitida (5x5 px) nas 4 direcoes — mantem o formato de coracao!
void utDesenharCoracao(int x, int y, int dirGrav = 0) {
  if (dirGrav == 2) {
    // Apontando para a DIREITA (2 lobulos na esquerda com vao no meio)
    pxW(x - 2, y - 1); pxW(x - 2, y + 1);
    lnV(x - 1, y - 2, 5);
    lnV(x, y - 1, 3);
    pxW(x + 1, y);
  } else if (dirGrav == 3) {
    // Apontando para a ESQUERDA
    pxW(x + 2, y - 1); pxW(x + 2, y + 1);
    lnV(x + 1, y - 2, 5);
    lnV(x, y - 1, 3);
    pxW(x - 1, y);
  } else if (dirGrav == 1) {
    // Apontando para CIMA
    pxW(x - 1, y + 2); pxW(x + 1, y + 2);
    lnH(x - 2, y + 1, 5);
    lnH(x - 1, y, 3);
    pxW(x, y - 1);
  } else {
    // Normal (baixo)
    pxW(x - 1, y - 2); pxW(x + 1, y - 2);
    lnH(x - 2, y - 1, 5);
    lnH(x - 1, y, 3);
    pxW(x, y + 1);
  }
}

void utDesenharBoss(int bossId, int x, int y, int expr, int dx) {
  int cx = x + dx + 7;
  int cy = y + 6;
  if (bossId == 0) { // Toriel
    display.drawRoundRect(cx - 5, cy - 5, 10, 10, 3, SSD1306_WHITE);
    flR(cx - 7, cy - 3, 2, 6);
    flR(cx + 5, cy - 3, 2, 6);
    pxW(cx - 2, cy - 1);
    pxW(cx + 2, cy - 1);
    if (expr == 3) lnH(cx - 2, cy + 2, 5);
    else lnH(cx - 1, cy + 2, 3);
  } else if (bossId == 1) { // Papyrus
    drR(cx - 4, cy - 6, 8, 7);
    drR(cx - 3, cy + 1, 6, 4);
    flR(cx - 3, cy - 4, 2, 2);
    flR(cx + 1, cy - 4, 2, 2);
    lnH(cx - 2, cy + 2, 5);
  } else if (bossId == 2) { // Undyne
    drC(cx, cy, 5);
    drL(cx - 6, cy - 2, cx - 4, cy);
    drL(cx + 6, cy - 2, cx + 4, cy);
    flR(cx - 3, cy - 2, 3, 2); // tapa-olho
    pxW(cx + 2, cy - 1);
    lnH(cx - 2, cy + 2, 5);
  } else if (bossId == 3) { // Mettaton EX
    drR(cx - 5, cy - 5, 10, 10);
    drL(cx - 5, cy - 5, cx, cy); // franja
    pxW(cx + 2, cy - 1);
    lnH(cx - 2, cy + 3, 5);
  } else if (bossId == 4) { // Asgore
    display.drawRoundRect(cx - 6, cy - 4, 12, 9, 2, SSD1306_WHITE);
    display.drawTriangle(cx - 4, cy - 4, cx - 2, cy - 7, cx, cy - 4, SSD1306_WHITE); // coroa
    display.drawTriangle(cx, cy - 4, cx + 2, cy - 7, cx + 4, cy - 4, SSD1306_WHITE);
    pxW(cx - 2, cy - 1);
    pxW(cx + 2, cy - 1);
    lnH(cx - 3, cy + 2, 7);
  } else if (bossId == 5) { // Omega Flowey (TV)
    drR(cx - 7, cy - 5, 14, 10);
    drL(cx - 3, cy - 5, cx - 5, cy - 7);
    drL(cx + 3, cy - 5, cx + 5, cy - 7);
    if (expr == 4) {
      drL(cx - 5, cy - 3, cx + 5, cy + 3);
      drL(cx + 5, cy - 3, cx - 5, cy + 3);
    } else {
      flC(cx - 3, cy - 1, 1);
      flC(cx + 3, cy - 1, 1);
      lnH(cx - 4, cy + 2, 9);
    }
  } else if (bossId == 6) { // Asriel
    display.drawRoundRect(cx - 5, cy - 5, 10, 10, 3, SSD1306_WHITE);
    drL(cx - 5, cy - 5, cx - 7, cy - 7); // chifres
    drL(cx + 5, cy - 5, cx + 7, cy - 7);
    flR(cx - 3, cy - 2, 2, 3);
    flR(cx + 1, cy - 2, 2, 3);
    lnH(cx - 2, cy + 2, 5);
  } else if (bossId == 9) { // Muffet (Aranha!)
    // Corpo e cabeca da aranha
    flC(cx, cy - 1, 4);
    flC(cx - 5, cy - 3, 2); // coque esquerdo
    flC(cx + 5, cy - 3, 2); // coque direito
    // 6 pernas de aranha (3 de cada lado)
    drL(cx - 4, cy - 1, cx - 8, cy - 4);
    drL(cx - 4, cy + 1, cx - 9, cy + 1);
    drL(cx - 3, cy + 3, cx - 7, cy + 6);
    drL(cx + 4, cy - 1, cx + 8, cy - 4);
    drL(cx + 4, cy + 1, cx + 9, cy + 1);
    drL(cx + 3, cy + 3, cx + 7, cy + 6);
    // Olhinhos em preto no rosto
    display.drawPixel(cx - 2, cy - 2, SSD1306_BLACK);
    display.drawPixel(cx + 2, cy - 2, SSD1306_BLACK);
    display.drawPixel(cx - 1, cy - 4, SSD1306_BLACK);
    display.drawPixel(cx + 1, cy - 4, SSD1306_BLACK);
    display.drawFastHLine(cx - 1, cy + 1, 3, SSD1306_BLACK);
  } else { // Sans (7)
    display.drawRoundRect(cx - 6, cy - 5, 12, 9, 3, SSD1306_WHITE);
    flC(cx - 3, cy - 1, 1);
    if (expr == 1) drC(cx + 3, cy - 1, 2); // olho brilhando
    else if (expr == 2) lnH(cx + 1, cy - 1, 4); // cansado/dormindo
    else flC(cx + 3, cy - 1, 1);
    lnH(cx - 4, cy + 2, 9);
    pxW(cx - 2, cy + 3);
    pxW(cx, cy + 3);
    pxW(cx + 2, cy + 3);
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
  int bossHp = 9950, bossMaxHp = 9950;
  int almasAjudaram = 0;
  bool finale = false;
  int faseMus = 0;

  // Intro dramatica
  for (int k = 0; k < 10; k++) {
    dispClr();
    utDesenharBoss(5, 57, 6, (k % 2 == 0) ? 4 : 3, 0);
    display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    txtAt(16, 26, "OMEGA FLOWEY:");
    txtAt(6, 38, "HAHAHA! SEU PESADELO!");
    dispShow();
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
    if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

    // --- ENTRAR NA FASE DE UMA DAS 6 ALMAS HUMANAS ---
    if (!finale && almasAjudaram < 6 && agora >= proxAlma) {
      // Estatica de TV na transicao!
      for (int k = 0; k < 8; k++) {
        dispClr();
        utDesenharBoss(5, 57, 6, 4, (k % 2 == 0) ? -2 : 2);
        curAt(10, 30); display.print(nomesAlmas[almasAjudaram]);
        dispShow();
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
        if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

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
          beep(1175, 90);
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
              beep(1320, 25);
            } else if (ag >= invulAte) {
              hp = max(1, hp - 3); // Nas fases das almas dificilmente morre direto
              p[i].ativo = false; invulAte = ag + 2500UL;
              beep(160, 45);
            }
          }
        }

        telaLimpa();
        curAt(0, 0); display.print(nomesAlmas[almasAjudaram]);
        drR(8, 12, 112, 50);

        if (!pediuAjuda) {
          flR(actX, actY, 26, 11);
          display.setTextColor(SSD1306_BLACK);
          txtAt(actX + 4, actY + 2, "ACT");
          display.setTextColor(SSD1306_WHITE);
        } else {
          txtAt(22, 16, "ALMA TE CURANDO!");
        }

        for (int i = 0; i < 14; i++) {
          if (!p[i].ativo) continue;
          if (p[i].tipo == 2) drC((int)p[i].x, (int)p[i].y, 3);
          else flR((int)p[i].x - 1, (int)p[i].y - 1, 3, 3);
        }
        flR((int)asx - 1, (int)asy - 1, 3, 3);
        dispShow();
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
          dispClr();
          utDesenharBoss(5, 57, 4, (k % 3 == 0) ? 4 : 2, (k % 2 == 0) ? -2 : 2);
          curAt(4, 22);
          if (k < 6) prTxt("LOAD SAVE... FALHOU!");
          else prTxt("6 ALMAS SE REVOLTARAM!");
          txtAt(16, 36, "DEFESA CAIU PRA 0!");
          // 6 Almas girando ao redor
          for (int a = 0; a < 6; a++) {
            float ang = a * 1.047f + k * 0.35f;
            drC(64 + (int)(cosf(ang) * 28), 48 + (int)(sinf(ang) * 10), 2);
          }
          dispShow();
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
      beep(finale ? 1100 : 260, 75);
      if (bossHp <= 0) {
        noTone(pinoBuzzer);
        for (int k = 0; k < 12; k++) {
          dispClr();
          utDesenharBoss(5, 57, 6, 4, (k % 2 == 0) ? -3 : 3);
          txtAt(16, 30, "OMEGA FLOWEY CAIU!");
          dispShow();
          if (somLigado) tone(pinoBuzzer, 900 - k * 60, 50);
          delay(100);
        }
        darCoins(150, "OMEGA FLOWEY DERROTADO!");
        return;
      }
    }

    // --- ATAQUES ORIGINAIS DO OMEGA FLOWEY ---
    if (agora >= proxTrocaAtk) {
      proxTrocaAtk = agora + (finale ? 2300UL : 2600UL);
      atkTipo = (atkTipo + 1) % 5; // 0=Pellets X, 1=Finger Guns, 2=Bombas, 3=Cipos, 4=Laser Boca
      if (atkTipo == 4) { laserAviso = true; laserAtivo = false; laserTimer = agora + 680UL; beep(780, 40); }
      if (atkTipo == 3) { cipoAviso = true; cipoAtivo = false; cipoY = (int)sy; cipoTimer = agora + 540UL; beep(560, 40); }
    }

    if (laserAviso && agora >= laserTimer) { laserAviso = false; laserAtivo = true; laserTimer = agora + 950UL; beep(140, 240); }
    if (laserAtivo && agora >= laserTimer) laserAtivo = false;

    if (cipoAviso && agora >= cipoTimer) { cipoAviso = false; cipoAtivo = true; cipoTimer = agora + 560UL; beep(460, 80); }
    if (cipoAtivo && agora >= cipoTimer) cipoAtivo = false;

    if (agora - ultAtaque > (finale ? 240UL : 260UL)) {
      ultAtaque = agora;
      int burst = (atkTipo == 0 || atkTipo == 1) ? 2 : 1;
      for (int b = 0; b < burst; b++) {
        for (int i = 0; i < 14; i++) {
          if (!p[i].ativo) {
            p[i].ativo = true;
            if (finale && b == 0 && random(0, 6) == 0) {
              // No Finale, as Almas mandam coracoes de cura!
              p[i].tipo = 2; p[i].x = random(10, 118); p[i].y = 18; p[i].vx = 0; p[i].vy = 1.8f;
            } else if (atkTipo == 0) {
              // X-Pellets saindo dos dois cantos em espiral
              p[i].tipo = 0;
              bool esq = (b == 0);
              p[i].x = esq ? 8 : 120; p[i].y = 18 + random(0, 12);
              p[i].vx = esq ? 2.8f : -2.8f; p[i].vy = 1.8f + random(0, 8) * 0.1f;
            } else if (atkTipo == 1) {
              // Finger Guns mirados em rajada na alma
              p[i].tipo = 3;
              p[i].x = (b == 0) ? 16 : 112; p[i].y = 18;
              float dx = sx - p[i].x, dy = sy - p[i].y;
              float len = max(1.0f, sqrtf(dx * dx + dy * dy));
              p[i].vx = (dx / len) * 3.4f; p[i].vy = (dy / len) * 3.4f;
            } else {
              // Bombas e espinhos caindo rapido do topo
              p[i].tipo = 1;
              p[i].x = random(10, 118); p[i].y = 16;
              p[i].vx = random(-8, 9) * 0.12f; p[i].vy = 2.8f;
            }
            break;
          }
        }
      }
    }

    // Colisao Laser gigante da boca
    if (laserAtivo && sx > 44 && sx < 84 && agora >= invulAte) {
      hp -= 9; laserAtivo = false; invulAte = agora + 2500UL; beep(130, 80);
    }
    // Colisao Cipo
    if (cipoAtivo && abs((int)sy - cipoY) < 6 && agora >= invulAte) {
      hp -= 7; cipoAtivo = false; invulAte = agora + 2500UL; beep(150, 70);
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
          beep(1320, 30);
        } else if (agora >= invulAte) {
          hp -= (p[i].tipo == 1) ? 7 : 6;
          p[i].ativo = false;
          invulAte = agora + 2500UL;
          beep(150, 55);
        }
      }
    }

    if (hp <= 0) {
      noTone(pinoBuzzer);
      dispClr();
      utDesenharBoss(5, 57, 6, 3, 0);
      txtAt(16, 28, "HAHAHA! GAME OVER!");
      showDelay(1000);
      darCoins(20 + almasAjudaram * 10, "FLOWEY VENCEU!");
      return;
    }

    // --- DESENHA TELA OMEGA FLOWEY ---
    telaLimpa();
    int exprF = finale ? 2 : (laserAtivo ? 1 : (((agora / 700) % 3 == 0) ? 3 : 0));
    utDesenharBoss(5, 57, 2, exprF, 0);

    // HUD: HP + Almas ou barra de vida no Finale
    txtAt(0, 0, "HP:"); display.print(hp);
    if (!finale) {
      txtAt(86, 0, "ALM:"); display.print(almasAjudaram); prTxt("/6");
    } else {
      drR(82, 1, 44, 6);
      flR(83, 2, max(0, (bossHp * 42) / bossMaxHp), 4);
    }

    // Laser da boca
    if (laserAviso) {
      lnV(46, 15, 48);
      lnV(82, 15, 48);
      txtAt(61, 24, "!");
    } else if (laserAtivo) {
      flR(46, 15, 36, 48);
    }

    // Cipo (Vine)
    if (cipoAviso) {
      lnH(0, cipoY, 128);
      txtAt(4, cipoY - 4, "!");
    } else if (cipoAtivo) {
      flR(0, cipoY - 3, 128, 6);
    }

    // Botao [FIGHT] na tela
    if (fightBtnAtivo) {
      flR(fightBtnX, fightBtnY, 34, 11);
      display.setTextColor(SSD1306_BLACK);
      txtAt(fightBtnX + 2, fightBtnY + 2, "FIGHT");
      display.setTextColor(SSD1306_WHITE);
    }

    // Projeteis
    for (int i = 0; i < 14; i++) {
      if (!p[i].ativo) continue;
      if (p[i].tipo == 2) drC((int)p[i].x, (int)p[i].y, 3);
      else if (p[i].tipo == 1) flC((int)p[i].x, (int)p[i].y, 3);
      else flR((int)p[i].x - 1, (int)p[i].y - 1, 3, 3);
    }

    // Alma
    if (agora >= invulAte || ((agora / 70) & 1)) {
      utDesenharCoracao((int)sx, (int)sy, 0);
    }
    dispShow();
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
  dispClr();
  utDesenharBoss(7, 57, 6, 1, 0);
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  txtAt(4, 24, "Sans: voce vai passar");
  txtAt(16, 36, "por um MAU TEMPO!");
  dispShow();
  beep(220, 150);
  delay(1100);

  while (true) {
    // --- ATAQUE ESPECIAL DO SANS (Antes do "tudo ou nada"!) ---
    if (ataquesFeitos >= 12) {
      auto piscarTelaSans = []() {
        for (int p = 0; p < 2; p++) {
          dispClr(); flR(0, 0, 128, 64); dispShow(); beep(180, 35); delay(45);
          dispClr(); dispShow(); delay(45);
        }
      };

      // A) Caixa quadrada + SLAM rapido da gravidade + aviso em barra 0.5s antes dos ossos! (Alma AZUL)
      piscarTelaSans();
      {
        const int qx = 40, qy = 14, qs = 46;
        float sx = qx + qs / 2.0f, sy = qy + qs / 2.0f;
        for (int rod = 0; rod < 6; rod++) {
          int grav = random(0, 4); // 0=baixo, 1=cima, 2=dir, 3=esq
          unsigned long tAviso = millis();
          while (millis() - tAviso < 500UL) {
            processarControleP2(); utAtualizarMusica(7, 0, musPasso, musProx);
            int d = lerDirecaoJoystick();
            // SLAM rapido pro lado que o Sans jogou a alma!
            if (grav == 0) {
              if (d == 3 || p2Esq) sx -= 2.2f; if (d == 1 || p2Dir) sx += 2.2f;
              sy += 5.5f;
            } else if (grav == 1) {
              if (d == 3 || p2Esq) sx -= 2.2f; if (d == 1 || p2Dir) sx += 2.2f;
              sy -= 5.5f;
            } else if (grav == 2) {
              if (d == 0 || p2Cima) sy -= 2.2f; if (d == 2 || p2Baixo) sy += 2.2f;
              sx += 5.5f;
            } else {
              if (d == 0 || p2Cima) sy -= 2.2f; if (d == 2 || p2Baixo) sy += 2.2f;
              sx -= 5.5f;
            }
            sx = constrain(sx, (float)(qx + 4), (float)(qx + qs - 5));
            sy = constrain(sy, (float)(qy + 4), (float)(qy + qs - 5));
            telaLimpa();
            drR(qx, qy, qs, qs);
            // Barra de aviso de onde o osso vai aparecer!
            if (grav == 0) drR(qx + 1, qy + qs - 11, qs - 2, 10);
            else if (grav == 1) drR(qx + 1, qy + 1, qs - 2, 10);
            else if (grav == 2) drR(qx + qs - 11, qy + 1, 10, qs - 2);
            else drR(qx + 1, qy + 1, 10, qs - 2);
            utDesenharCoracao((int)sx, (int)sy, grav);
            strAt(66, 56, "ALMA:AZUL");
            dispShow(); delay(20);
          }
          // Osso aparece apos 0.5s!
          unsigned long tOsso = millis();
          beep(320, 40);
          while (millis() - tOsso < 260UL) {
            processarControleP2(); utAtualizarMusica(7, 0, musPasso, musProx);
            int d = lerDirecaoJoystick();
            if (d == 3 || p2Esq) sx -= 2.4f; if (d == 1 || p2Dir) sx += 2.4f;
            if (d == 0 || p2Cima) sy -= 2.4f; if (d == 2 || p2Baixo) sy += 2.4f;
            sx = constrain(sx, (float)(qx + 4), (float)(qx + qs - 5));
            sy = constrain(sy, (float)(qy + 4), (float)(qy + qs - 5));
            telaLimpa();
            drR(qx, qy, qs, qs);
            if (grav == 0) flR(qx + 1, qy + qs - 11, qs - 2, 10);
            else if (grav == 1) flR(qx + 1, qy + 1, qs - 2, 10);
            else if (grav == 2) flR(qx + qs - 11, qy + 1, 10, qs - 2);
            else flR(qx + 1, qy + 1, 10, qs - 2);
            utDesenharCoracao((int)sx, (int)sy, grav);
            strAt(66, 56, "ALMA:AZUL");
            dispShow(); delay(20);
          }
        }
      }

      // B) Alma AZUL girada pra DIREITA + caixa retangulo + zig-zag SUAVE (seno) por 7s + aviso final!
      piscarTelaSans();
      {
        const int rx = 10, ry = 18, rw = 108, rh = 34;
        float sx = rx + 24.0f, sy = ry + rh / 2.0f;
        unsigned long tFim7s = millis() + 7000UL;
        float faseOnda = 0.0f;
        int offX = 0;
        while (millis() < tFim7s) {
          processarControleP2(); utAtualizarMusica(7, 0, musPasso, musProx);
          int d = lerDirecaoJoystick();
          if (d == 3 || p2Esq) sx -= 2.4f;
          if (d == 1 || p2Dir) sx += 2.4f;
          if (d == 0 || p2Cima) sy -= 2.2f;
          if (d == 2 || p2Baixo) sy += 2.2f;
          sx = constrain(sx, (float)(rx + 4), (float)(rx + rw - 6));
          sy = constrain(sy, (float)(ry + 4), (float)(ry + rh - 5));
          offX += 2;
          (void)faseOnda;
          telaLimpa();
          drR(rx, ry, rw, rh);
          // Ossos da direita em zig-zag suave (altura FIXA por osso enquanto anda!)
          for (int k = 0; k < 7; k++) {
            int ox = rx + rw - ((offX + k * 16) % rw);
            int centroVao = ry + 17 + (int)(sinf(k * 0.90f) * 8.0f);
            int altCima = max(2, centroVao - 7 - (ry + 1));
            int yBaixo = centroVao + 7;
            int altBaixo = max(2, (ry + rh - 1) - yBaixo);
            flR(ox, ry + 1, 2, altCima);
            flR(ox, yBaixo, 2, altBaixo);
          }
          utDesenharCoracao((int)sx, (int)sy, 2); // parte de baixo apontando para a DIREITA!
          strAt(66, 56, "ALMA:AZUL");
          dispShow(); delay(24);
        }
        // Final da onda: barra de aviso 0.5s + osso na direita
        unsigned long tAv = millis();
        while (millis() - tAv < 500UL) {
          telaLimpa(); drR(rx, ry, rw, rh);
          drR(rx + rw - 14, ry + 1, 13, rh - 2);
          utDesenharCoracao((int)sx, (int)sy, 2);
          dispShow(); delay(25);
        }
        telaLimpa(); drR(rx, ry, rw, rh);
        flR(rx + rw - 14, ry + 1, 13, rh - 2);
        utDesenharCoracao((int)sx, (int)sy, 2);
        dispShow(); beep(280, 60); delay(260);
      }

      // C) Pisca a tela + ataques em L na caixa quadrada (so um canto seguro!) com fisica de ALMA AZUL
      piscarTelaSans();
      {
        const int qx = 40, qy = 14, qs = 46;
        float sx = qx + qs / 2.0f, sy = qy + qs / 2.0f;
        for (int k = 0; k < 4; k++) {
          int cantoSeguro = random(0, 4); // 0=TL, 1=TR, 2=BL, 3=BR
          // Joga o jogador RAPIDO em um canto que VAI SER ATACADO (oposto ao seguro!)
          int cantoAtaque = 3 - cantoSeguro;
          int gravV = (cantoAtaque >= 2) ? 0 : 1; // 0=baixo, 1=cima
          int gravH = (cantoAtaque == 1 || cantoAtaque == 3) ? 2 : 3; // 2=dir, 3=esq
          unsigned long tAvL = millis();
          while (millis() - tAvL < 650UL) {
            processarControleP2(); utAtualizarMusica(7, 0, musPasso, musProx);
            unsigned long el = millis() - tAvL;
            if (el < 160UL) {
              // Slam inicial rapido pro canto atacado
              if (gravV == 0) sy += 5.5f; else sy -= 5.5f;
              if (gravH == 2) sx += 5.5f; else sx -= 5.5f;
            } else {
              // Depois do slam, controle 100% livre para fugir pro canto seguro!
              int d = lerDirecaoJoystick();
              if (d == 3 || p2Esq) sx -= 2.8f; if (d == 1 || p2Dir) sx += 2.8f;
              if (d == 0 || p2Cima) sy -= 2.8f; if (d == 2 || p2Baixo) sy += 2.8f;
            }
            sx = constrain(sx, (float)(qx + 4), (float)(qx + qs - 5));
            sy = constrain(sy, (float)(qy + 4), (float)(qy + qs - 5));
            telaLimpa(); drR(qx, qy, qs, qs);
            if (cantoSeguro != 0) drR(qx + 1, qy + 1, qs / 2 - 2, qs / 2 - 2);
            if (cantoSeguro != 1) drR(qx + qs / 2, qy + 1, qs / 2 - 1, qs / 2 - 2);
            if (cantoSeguro != 2) drR(qx + 1, qy + qs / 2, qs / 2 - 2, qs / 2 - 1);
            if (cantoSeguro != 3) drR(qx + qs / 2, qy + qs / 2, qs / 2 - 1, qs / 2 - 1);
            utDesenharCoracao((int)sx, (int)sy, gravV);
            strAt(66, 56, "ALMA:AZUL");
            dispShow(); delay(22);
          }
          telaLimpa(); drR(qx, qy, qs, qs);
          if (cantoSeguro != 0) flR(qx + 1, qy + 1, qs / 2 - 2, qs / 2 - 2);
          if (cantoSeguro != 1) flR(qx + qs / 2, qy + 1, qs / 2 - 1, qs / 2 - 2);
          if (cantoSeguro != 2) flR(qx + 1, qy + qs / 2, qs / 2 - 2, qs / 2 - 1);
          if (cantoSeguro != 3) flR(qx + qs / 2, qy + qs / 2, qs / 2 - 1, qs / 2 - 1);
          utDesenharCoracao((int)sx, (int)sy, gravV);
          dispShow(); beep(240, 55); delay(280);
        }
      }

      // D) Muda para ALMA VERMELHA + 4 Gaster Blasters girando mais devagar e suave ao redor do quadrado!
      piscarTelaSans();
      {
        const int qx = 40, qy = 14, qs = 46;
        int cx = qx + qs / 2, cy = qy + qs / 2;
        float sx = cx + 8.0f, sy = cy;
        for (int b = 0; b < 72; b++) {
          processarControleP2(); utAtualizarMusica(7, 0, musPasso, musProx);
          int d = lerDirecaoJoystick();
          if (d == 3 || p2Esq) sx -= 2.2f; if (d == 1 || p2Dir) sx += 2.2f;
          if (d == 0 || p2Cima) sy -= 2.2f; if (d == 2 || p2Baixo) sy += 2.2f;
          sx = constrain(sx, (float)(qx + 4), (float)(qx + qs - 5));
          sy = constrain(sy, (float)(qy + 4), (float)(qy + qs - 5));
          float angBase = b * 0.14f; // bem mais suave e devagar!
          telaLimpa(); drR(qx, qy, qs, qs);
          for (int g = 0; g < 4; g++) {
            float ang = angBase + g * 1.5708f; // 4 blasters espacados 90 graus
            int gx = cx + (int)(cosf(ang) * 33.0f);
            int gy = cy + (int)(sinf(ang) * 24.0f);
            drC(gx, gy, 4);
            if ((b / 3) % 2 == 0) {
              drL(gx, gy, cx + (int)(cosf(ang + 3.1415f) * 26.0f), cy + (int)(sinf(ang + 3.1415f) * 19.0f));
            }
          }
          utDesenharCoracao((int)sx, (int)sy, 0);
          strAt(66, 56, "ALMA:VERM.");
          dispShow();
          if (b % 6 == 0) beep(920, 22);
          delay(42);
        }
      }

      // E) Fala do "tudo ou nada" -> escolhe NADA -> dorme!
      dispClr();
      utDesenharBoss(7, 57, 6, 2, 0);
      txtAt(4, 24, "Sans: agora e tudo");
      txtAt(24, 36, "ou nada...");
      showDelay(1500);
      dispClr();
      utDesenharBoss(7, 57, 6, 2, 0);
      txtAt(4, 24, "Sans: eu escolho...");
      txtAt(10, 36, "NADA! (espere)");
      showDelay(1600);

      // Espera o Sans pegar no sono, depois o jogador empurra a caixa pra esquerda ate [FIGHT]!
      float boxX = 36;
      float sx = boxX + 28, sy = 36;
      unsigned long inicioEspera = millis();
      bool dormiu = false;

      while (true) {
        processarControleP2();
        if (btnB()) { noTone(pinoBuzzer); delay(180); return; }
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
        if (dormiu && boxX <= 12 && (btnA() || botao8Pressionado())) {
          while (btnA() || botao8Pressionado()) delay(10);
          // 1o Corte: Sans ACORDA e desvia!
          beep(950, 90);
          for (int f = 0; f < 10; f++) {
            dispClr();
            utDesenharBoss(7, 57, 6, 0, (f < 5) ? f * 3 : (10 - f) * 3);
            txtAt(48, 28, "MISS!");
            txtAt(6, 44, "heh, achou que eu...");
            showDelay(85);
          }
          // 2o Corte AUTOMATICO acerta o Sans! (9999999!)
          beep(140, 260);
          for (int f = 0; f < 12; f++) {
            dispClr();
            utDesenharBoss(7, 57, 6, 2, (f % 2 == 0) ? -3 : 3);
            drL(48, 4, 80, 20);
            txtAt(34, 30, "9999999!");
            txtAt(16, 46, "...eu vou pro Grillby");
            showDelay(110);
          }
          noTone(pinoBuzzer);
          // Gaster aparece, salva o Sans e inicia o Last Breath FASE 3!
          dispClr();
          utDesenharBoss(7, 57, 4, 2, 0);
          txtAt(8, 28, "??? ... GASTER!");
          txtAt(4, 42, "Ele salvou o Sans!");
          dispShow();
          beep(160, 260); delay(1100);
          musPasso = 0; musProx = 0;
          jogarSansLastBreath(musPasso, musProx, 3);
          return;
        }

        telaLimpa();
        utDesenharBoss(7, 57, 2, 2, 0);
        if (dormiu) {
          txtAt(74, 2 + ((ag / 300) % 2), "Zzz");
        }
        drR((int)boxX, 18, 56, 36);
        utDesenharCoracao((int)sx, (int)sy, 0);

        // Botao FIGHT no canto inferior esquerdo
        drR(2, 55, 34, 9);
        txtAt(4, 56, "FIGHT");
        if (dormiu && boxX <= 12) {
          txtAt(42, 56, "[A] ATACAR!");
        } else if (dormiu) {
          txtAt(42, 56, "<-Empurre!");
        } else {
          txtAt(42, 56, "Espere...");
        }
        dispShow();
        esperarFrameMillis(28);
      }
    }

    // --- MENU DO JOGADOR (FIGHT / ACT / ITEM / MERCY) ---
    bool ofertaSpare = (ataquesFeitos == 6 && !fase2);
    int menuSel = 0;
    while (true) {
      processarControleP2();
      utAtualizarMusica(7, 0, musPasso, musProx);
      if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      if (d == 1 || p2Dir) { menuSel = (menuSel + 1) % 4; beep(620, 15); esperarVoltarAoCentro(); }
      if (d == 3 || p2Esq) { menuSel = (menuSel + 3) % 4; beep(540, 15); esperarVoltarAoCentro(); }

      if (btnA() || btn8()) {
        while (btnA() || btn8()) {
          processarControleP2(); utAtualizarMusica(7, 0, musPasso, musProx); delay(10);
        }
        beep(880, 30);
        break;
      }

      telaLimpa();
      utDesenharBoss(7, 57, 2, (ataquesFeitos >= 6) ? 2 : 0, 0);
      txtAt(0, 0, "HP:"); display.print(hp);
      strAt(82, 0, fase2 ? "FASE 2" : "FASE 1");

      drR(2, 16, 124, 24);
      curAt(6, 19);
      if (ofertaSpare) prTxt("Sans: estou cansado...");
      else display.print(msgSans);
      curAt(6, 30);
      if (ofertaSpare) prTxt("Quer me POUPAR? (MRC)");
      else { prTxt("Ataques: "); display.print(ataquesFeitos); prTxt("/12"); }

      const char* botoes[4] = {"FIG", "ACT", "ITM", "MRC"};
      for (int i = 0; i < 4; i++) {
        int bx = 2 + i * 31;
        if (menuSel == i) {
          flR(bx, 46, 29, 14);
          display.setTextColor(SSD1306_BLACK);
        } else {
          drR(bx, 46, 29, 14);
          display.setTextColor(SSD1306_WHITE);
        }
        curAt(bx + 5, 49); display.print(botoes[i]);
      }
      display.setTextColor(SSD1306_WHITE);
      showDelay(20);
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
      beep(950, 80);
      for (int f = 0; f < 8; f++) {
        dispClr();
        utDesenharBoss(7, 57, 4, (ataquesFeitos >= 6) ? 2 : 0, (f < 4) ? f * 4 : (8 - f) * 4);
        txtAt(48, 30, "MISS!");
        showDelay(45);
      }
      if (ataquesFeitos >= 12) continue; // Vai direto pro Sans dormindo!
    } else if (menuSel == 1) { // ACT
      msgSans = "ATK 1 DEF 1 - Mais facil";
    } else if (menuSel == 2) { // ITEM
      if (itensRestantes > 0) {
        itensRestantes--;
        hp = min(maxHp, hp + 45);
        beep(1175, 90);
        msgSans = "Comeu Torta! +45 HP";
      } else {
        beep(180, 80);
        msgSans = "Sem itens!";
        telaLimpa();
        utDesenharBoss(7, 57, 2, (ataquesFeitos >= 6) ? 2 : 0, 0);
        drR(2, 16, 124, 28);
        txtAt(6, 26, "Sem itens!");
        dispShow();
        delay(650);
        continue; // Nao perde a vez! Volta pro menu
      }
    } else { // MERCY
      if (ofertaSpare) {
        // ARMADILHA ORIGINAL: GET DUNKED ON!
        noTone(pinoBuzzer);
        dispClr();
        utDesenharBoss(7, 57, 4, 1, 0);
        txtAt(18, 28, "GET DUNKED ON!!!");
        txtAt(6, 42, "nunca confie no Sans!");
        dispShow();
        beep(140, 300);
        delay(1500);
        darCoins(25, "GET DUNKED ON!");
        return;
      } else {
        msgSans = "Sans nao quer conversar.";
      }
    }
    if (menuSel != 0) {
      telaLimpa();
      utDesenharBoss(7, 57, 2, (ataquesFeitos >= 6) ? 2 : 0, 0);
      drR(2, 16, 124, 28);
      curAt(6, 24); display.print(msgSans);
      txtAt(0, 56, "HP "); display.print(hp);
      dispShow();
      unsigned long tMsg = millis();
      while (millis() - tMsg < 1300UL) {
        processarControleP2();
        utAtualizarMusica(7, 0, musPasso, musProx);
        if (btnA() || btn8()) { while (btnA() || btn8()) delay(10); break; }
        delay(10);
      }
    }

    // --- TURNO DO SANS (FASE 1 vs FASE 2 com Blackout + Gaster Blasters!) ---
    const int bx = 24, by = 18, bw = 80, bh = 38;
    float sx = bx + bw / 2.0f, sy = by + bh - 6, svy = 0;
    bool azul = (ataquesFeitos % 2 == 0);

    struct ProjS { float x, y, vx, vy; uint8_t tipo; bool ativo; }; // 0=chao, 1=teto, 2=AZUL(parado), 3=corredor
    ProjS p[12];
    for (int i = 0; i < 12; i++) p[i].ativo = false;

    bool blasterAviso = false, blasterAtivo = false;
    int blasterY = 34;
    unsigned long blasterTimer = millis() + (fase2 ? 650UL : 950UL);
    unsigned long fimTurno = millis() + (ataquesFeitos == 11 ? 7500UL : (fase2 ? 5600UL : 4800UL));
    unsigned long ultSpawn = 0, invulAte = 0;
    unsigned long proxBlackout = fase2 ? (millis() + 1450UL) : (millis() + 99999UL);
    int padraoSans = ataquesFeitos % 4; // 0=salto ritmado, 1=corredor, 2=ossos azuis, 3=caos blaster

    while (millis() < fimTurno) {
      processarControleP2();
      utAtualizarMusica(7, 0, musPasso, musProx);
      unsigned long ag = millis();
      if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

      // FASE 2: Piscada preta instantanea trocando o ataque (igual ao original!)
      if (fase2 && ag >= proxBlackout) {
        proxBlackout = ag + 1450UL;
        dispClr(); dispShow();
        beep(110, 40);
        delay(90);
        azul = !azul;
        padraoSans = (padraoSans + 1) % 4;
        for (int i = 0; i < 12; i++) p[i].ativo = false;
      }

      int d = lerDirecaoJoystick();
      bool mexeuS = (d >= 0 || p2Esq || p2Dir || p2Cima || p2Baixo);
      if (azul) {
        if (d == 3 || p2Esq) sx -= 2.5f;
        if (d == 1 || p2Dir) sx += 2.5f;
        if ((d == 0 || p2Cima || btnA()) && sy >= by + bh - 6) {
          svy = -4.5f; beep(520, 15);
        }
        svy += 0.36f; sy += svy;
        if (sy > by + bh - 5) { sy = by + bh - 5; svy = 0; }
        if (sy < by + 3) { sy = by + 3; svy = 0; }
      } else {
        if (d == 3 || p2Esq) sx -= 2.6f;
        if (d == 1 || p2Dir) sx += 2.6f;
        if (d == 0 || p2Cima) sy -= 2.6f;
        if (d == 2 || p2Baixo) sy += 2.6f;
      }
      sx = constrain(sx, (float)(bx + 3), (float)(bx + bw - 5));
      sy = constrain(sy, (float)(by + 3), (float)(by + bh - 5));

      // Gaster Blaster rapido (Fase 2 mira mais rapido e causa mais dano!)
      if (!blasterAviso && !blasterAtivo && ag >= blasterTimer) {
        blasterAviso = true; blasterY = (int)sy; blasterTimer = ag + (fase2 ? 420UL : 580UL);
        beep(920, 35);
      } else if (blasterAviso && ag >= blasterTimer) {
        blasterAviso = false; blasterAtivo = true; blasterTimer = ag + 380UL;
        beep(170, 160);
      } else if (blasterAtivo && ag >= blasterTimer) {
        blasterAtivo = false; blasterTimer = ag + (fase2 ? 780UL : 1150UL);
      }

      if (ag - ultSpawn > (fase2 ? 290UL : 360UL)) {
        ultSpawn = ag;
        for (int i = 0; i < 12; i++) {
          if (!p[i].ativo) {
            p[i].ativo = true;
            bool daDir = (random(0, 2) == 0);
            p[i].x = daDir ? (bx + bw - 3) : (bx + 2);
            p[i].vx = daDir ? (fase2 ? -3.1f : -2.6f) : (fase2 ? 3.1f : 2.6f);
            p[i].vy = 0;

            if (padraoSans == 2 && random(0, 2) == 0) {
              // OSSO AZUL (fica parado para atravessar!)
              p[i].tipo = 2;
              p[i].y = by + 2;
            } else if (padraoSans == 1 && !azul) {
              // CORREDOR: par de ossos chao + teto com abertura no meio
              p[i].tipo = 3;
              p[i].y = by + 13 + random(0, 11); // centro da abertura
            } else if (!azul && random(0, 2) == 0) {
              p[i].tipo = 1; // teto
              p[i].y = by + 1 + random(10, 18);
            } else {
              p[i].tipo = 0; // chao
              p[i].y = by + bh - random(10, 18);
            }
            break;
          }
        }
      }

      // Gaster Blaster (Karma/KR: invulnerabilidade bem curta!)
      if (blasterAtivo && abs((int)sy - blasterY) < 6 && ag >= invulAte) {
        hp -= (fase2 ? 10 : 8); blasterAtivo = false; invulAte = ag + 2500UL; beep(140, 40);
      }

      for (int i = 0; i < 12; i++) {
        if (!p[i].ativo) continue;
        p[i].x += p[i].vx;
        if (p[i].x < bx || p[i].x > bx + bw - 2) { p[i].ativo = false; continue; }
        bool hitOsso = false;
        if (p[i].tipo == 0) hitOsso = (sy + 3 > p[i].y);
        else if (p[i].tipo == 1) hitOsso = (sy - 1 < p[i].y);
        else if (p[i].tipo == 2) hitOsso = mexeuS; // Osso azul so acerta se mexer!
        else if (p[i].tipo == 3) hitOsso = (abs(sy - p[i].y) > 7); // Corredor: fora da brecha!
        if (abs(p[i].x - sx) < 4 && hitOsso && ag >= invulAte) {
          hp -= (fase2 ? 7 : 6); p[i].ativo = false; invulAte = ag + 2500UL; beep(160, 30);
        }
      }

      if (hp <= 0) {
        noTone(pinoBuzzer);
        darCoins(20 + ataquesFeitos * 8, "SANS TE DERROTOU!");
        return;
      }

      telaLimpa();
      utDesenharBoss(7, 57, 2, 1, 0);
      drR(bx, by, bw, bh);

      if (blasterAviso) {
        lnH(bx + 1, blasterY, bw - 2);
        drC(bx - 6, blasterY, 4); // Cabeca do Gaster Blaster
      } else if (blasterAtivo) {
        flR(bx + 1, blasterY - 4, bw - 2, 9);
        flC(bx - 6, blasterY, 4);
      }

      for (int i = 0; i < 12; i++) {
        if (!p[i].ativo) continue;
        if (p[i].tipo == 0) {
          flR((int)p[i].x, (int)p[i].y, 3, (by + bh - 1) - (int)p[i].y);
        } else if (p[i].tipo == 1) {
          flR((int)p[i].x, by + 1, 3, (int)p[i].y - (by + 1));
        } else if (p[i].tipo == 2) {
          // Osso AZUL (desenhado vazado/listrado: fique parado!)
          drR((int)p[i].x, by + 2, 3, bh - 4);
        } else if (p[i].tipo == 3) {
          // Corredor: osso no teto + osso no chao com brecha no meio
          int gapTop = max(by + 2, (int)p[i].y - 7);
          int gapBot = min(by + bh - 2, (int)p[i].y + 7);
          flR((int)p[i].x, by + 1, 3, gapTop - (by + 1));
          flR((int)p[i].x, gapBot, 3, (by + bh - 1) - gapBot);
        }
      }
      if (ag >= invulAte || ((ag / 60) & 1)) utDesenharCoracao((int)sx, (int)sy, 0);
      txtAt(0, 56, "HP");
      drR(14, 57, 24, 6);
      int wHpS = max(0, (hp * 22) / maxHp);
      if (wHpS > 0) flR(15, 58, wHpS, 4);
      curAt(40, 56); display.print(hp);
      strAt(66, 56, azul ? "ALMA:AZUL" : "ALMA:VERM.");
      dispShow();
      esperarFrameMillis(26);
    }
  }
}

// =========================================================================
// JOGO 31 (ACAO): UNDERTALE BOSSES (8 BOSSES COMPLETOS E EQUILIBRADOS!)
// =========================================================================
// =========================================================================
// BATALHA EXCLUSIVA: SANS LAST BREATH (Fases 1, 2 e 3 + Gaster!)
// =========================================================================
void jogarSansLastBreath(int &musPasso, unsigned long &musProx, int faseInicial) {
  int hp = 92, maxHp = 92;
  int itensRestantes = 6;
  int fase = (faseInicial >= 1 && faseInicial <= 3) ? faseInicial : 1; // 1, 2 ou 3
  int hitsNaFase = 0;     // 4 turnos de ataque por fase (total 12)
  String msgLB = "voce achou que acabou?";

  // Intro dramatica Last Breath
  for (int k = 0; k < 10; k++) {
    dispClr();
    utDesenharBoss(7, 57, 6, 1, (k % 2 == 0) ? -1 : 1);
    txtAt(10, 24, "SANS: LAST BREATH");
    txtAt(10, 38, (fase == 3) ? "FASE 3 - GASTER!!" : (fase == 2 ? "FASE 2 - COMECOU!" : "FASE 1 - COMECOU!"));
    dispShow();
    if (somLigado) tone(pinoBuzzer, 220 + k * 35, 35);
    delay(90);
  }

  while (true) {
    // --- MENU DO JOGADOR ---
    int menuSel = 0;
    while (true) {
      processarControleP2();
      utAtualizarMusica(10, fase, musPasso, musProx);
      if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      if (d == 1 || p2Dir) { menuSel = (menuSel + 1) % 4; beep(620, 15); esperarVoltarAoCentro(); }
      if (d == 3 || p2Esq) { menuSel = (menuSel + 3) % 4; beep(540, 15); esperarVoltarAoCentro(); }

      if (btnA() || btn8()) {
        while (btnA() || btn8()) { processarControleP2(); utAtualizarMusica(10, fase, musPasso, musProx); delay(10); }
        beep(880, 30);
        break;
      }

      telaLimpa();
      utDesenharBoss(7, 57, 2, (fase >= 2) ? 1 : 0, 0);
      if (fase >= 2) drL(53, 3, 62, 10); // Rachadura no cranio na Fase 2/3!
      if (fase == 3) {
        // Maos / presenca do Gaster ao lado do Sans
        drC(40, 6, 3); pxW(40, 6);
        drC(74, 6, 3); pxW(74, 6);
      }
      txtAt(0, 0, "HP:"); display.print(hp);
      strAt(76, 0, fase == 1 ? "LB:F1" : (fase == 2 ? "LB:F2" : "LB:F3"));

      drR(2, 16, 124, 24);
      curAt(6, 19); display.print(msgLB);
      curAt(6, 30); prTxt("Fase "); display.print(fase); prTxt("/3  Turno "); display.print(hitsNaFase); prTxt("/4");

      const char* botoes[4] = {"FIG", "ACT", "ITM", "MRC"};
      for (int i = 0; i < 4; i++) {
        int bx = 2 + i * 31;
        if (menuSel == i) { flR(bx, 46, 29, 14); display.setTextColor(SSD1306_BLACK); }
        else { drR(bx, 46, 29, 14); display.setTextColor(SSD1306_WHITE); }
        curAt(bx + 5, 49); display.print(botoes[i]);
      }
      display.setTextColor(SSD1306_WHITE);
      showDelay(20);
    }

    if (menuSel == 0) { // FIGHT
      hitsNaFase++;
      beep(920, 70);
      if (hitsNaFase >= 4) {
        if (fase == 1) {
          // TRANSICAO PARA FASE 2: Corte + cranio rachado!
          for (int f = 0; f < 14; f++) {
            dispClr();
            utDesenharBoss(7, 57, 6, 2, (f % 2 == 0) ? -3 : 3);
            if (f > 4) drL(48, 3, 66, 14);
            txtAt(28, 28, "CRACK... 999?");
            txtAt(10, 42, "FASE 2: EU CONTINUO!");
            showDelay(85);
          }
          fase = 2; hitsNaFase = 0; musPasso = 0; musProx = 0;
          msgLB = "ainda nao acabou...";
          continue;
        } else if (fase == 2) {
          // TRANSICAO PARA FASE 3: Gaster assume!
          for (int f = 0; f < 16; f++) {
            dispClr();
            utDesenharBoss(7, 57, 6, 1, (f % 2 == 0) ? -3 : 3);
            drL(48, 3, 66, 14);
            drC(38, 8, 4); drC(76, 8, 4);
            txtAt(8, 28, "GASTER INTERVEIO!");
            txtAt(6, 42, "FASE 3: ULTIMO SUSPIRO");
            if (somLigado) tone(pinoBuzzer, 140 + (f % 4) * 55, 40);
            showDelay(95);
          }
          fase = 3; hitsNaFase = 0; musPasso = 0; musProx = 0;
          hp = min(maxHp, hp + 20);
          msgLB = "O FIM COMECA AGORA.";
          continue;
        } else {
          // VITORIA LAST BREATH!
          noTone(pinoBuzzer);
          for (int f = 0; f < 14; f++) {
            dispClr();
            utDesenharBoss(7, 57, 6, 2, (f % 2 == 0) ? -4 : 4);
            txtAt(24, 28, "LAST BREATH");
            txtAt(30, 42, "DERROTADO!");
            if (somLigado) tone(pinoBuzzer, 880 - f * 50, 50);
            showDelay(100);
          }
          if (utBossDesbloqueado < 9) utBossDesbloqueado = 9;
          darCoins(1000, "SANS + LAST BREATH!");
          return;
        }
      } else {
        for (int f = 0; f < 6; f++) {
          dispClr();
          utDesenharBoss(7, 57, 4, (fase >= 2) ? 1 : 0, (f < 3) ? f * 4 : (6 - f) * 4);
          txtAt(48, 30, "MISS!");
          showDelay(40);
        }
        msgLB = (fase == 3) ? "GASTER DESVIOU!" : "Sans desviou rapido!";
      }
    } else if (menuSel == 1) {
      msgLB = (fase == 3) ? "ATK ?? DEF ?? - Gaster" : "Lembra-se de voce.";
    } else if (menuSel == 2) {
      if (itensRestantes > 0) {
        itensRestantes--; hp = min(maxHp, hp + 45); beep(1175, 90); msgLB = "Item! +45 HP";
      } else {
        beep(180, 80);
        msgLB = "Sem itens!";
        telaLimpa();
        utDesenharBoss(7, 57, 2, (fase >= 2) ? 1 : 0, 0);
        drR(2, 16, 124, 28);
        txtAt(6, 26, "Sem itens!");
        dispShow();
        delay(650);
        continue; // Nao perde a vez! Volta pro menu
      }
    } else {
      msgLB = "Sem piedade aqui.";
    }

    // --- TURNO DE ATAQUE LAST BREATH ---
    const int bx = 22, by = 18, bw = 84, bh = 38;
    float sx = bx + bw / 2.0f, sy = by + bh - 6, svy = 0;
    bool azul = (hitsNaFase % 2 == 0);

    struct ProjLB { float x, y, vx; uint8_t tipo; bool ativo; }; // 0=chao, 1=teto, 2=azul(parado), 3=corredor
    ProjLB p[12];
    for (int i = 0; i < 12; i++) p[i].ativo = false;

    bool bhAviso = false, bhAtivo = false; int blasterY = 34;
    bool bvAviso = false, bvAtivo = false; int blasterX = 64;
    unsigned long timerBH = millis() + (fase == 3 ? 520UL : (fase == 2 ? 680UL : 900UL));
    unsigned long timerBV = millis() + (fase == 3 ? 1100UL : 99999UL);
    unsigned long fimTurno = millis() + (fase == 3 ? 6200UL : (fase == 2 ? 5400UL : 4800UL));
    unsigned long ultSpawn = 0, invulAte = 0;
    unsigned long proxBlack = (fase >= 2) ? (millis() + (fase == 3 ? 1200UL : 1550UL)) : (millis() + 99999UL);

    while (millis() < fimTurno) {
      processarControleP2();
      utAtualizarMusica(10, fase, musPasso, musProx);
      unsigned long ag = millis();
      if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

      if (fase >= 2 && ag >= proxBlack) {
        proxBlack = ag + (fase == 3 ? 1250UL : 1600UL);
        dispClr(); dispShow(); beep(100, 35); delay(80);
        azul = !azul;
        for (int i = 0; i < 12; i++) p[i].ativo = false;
      }

      int d = lerDirecaoJoystick();
      bool mexeu = (d >= 0 || p2Esq || p2Dir || p2Cima || p2Baixo);
      if (azul) {
        if (d == 3 || p2Esq) sx -= 2.6f;
        if (d == 1 || p2Dir) sx += 2.6f;
        if ((d == 0 || p2Cima || btnA()) && sy >= by + bh - 6) { svy = -4.6f; beep(520, 14); }
        svy += 0.37f; sy += svy;
        if (sy > by + bh - 5) { sy = by + bh - 5; svy = 0; }
        if (sy < by + 3) { sy = by + 3; svy = 0; }
      } else {
        if (d == 3 || p2Esq) sx -= 2.7f;
        if (d == 1 || p2Dir) sx += 2.7f;
        if (d == 0 || p2Cima) sy -= 2.7f;
        if (d == 2 || p2Baixo) sy += 2.7f;
      }
      sx = constrain(sx, (float)(bx + 3), (float)(bx + bw - 5));
      sy = constrain(sy, (float)(by + 3), (float)(by + bh - 5));

      // Gaster Blaster Horizontal
      if (!bhAviso && !bhAtivo && ag >= timerBH) {
        bhAviso = true; blasterY = (int)sy; timerBH = ag + (fase == 3 ? 360UL : (fase == 2 ? 430UL : 540UL)); beep(940, 30);
      } else if (bhAviso && ag >= timerBH) {
        bhAviso = false; bhAtivo = true; timerBH = ag + 340UL; beep(170, 140);
      } else if (bhAtivo && ag >= timerBH) {
        bhAtivo = false; timerBH = ag + (fase == 3 ? 680UL : (fase == 2 ? 820UL : 1080UL));
      }

      // Gaster Blaster Vertical (EXCLUSIVO FASE 3 - Gaster!)
      if (fase == 3) {
        if (!bvAviso && !bvAtivo && ag >= timerBV) {
          bvAviso = true; blasterX = (int)sx; timerBV = ag + 420UL; beep(1040, 30);
        } else if (bvAviso && ag >= timerBV) {
          bvAviso = false; bvAtivo = true; timerBV = ag + 340UL; beep(150, 140);
        } else if (bvAtivo && ag >= timerBV) {
          bvAtivo = false; timerBV = ag + 900UL;
        }
      }

      unsigned long gapLB = (fase == 3 ? 230UL : (fase == 2 ? 270UL : 330UL));
      if (ag - ultSpawn > gapLB) {
        ultSpawn = ag;
        for (int i = 0; i < 12; i++) {
          if (!p[i].ativo) {
            p[i].ativo = true;
            bool daDir = (random(0, 2) == 0);
            p[i].x = daDir ? (bx + bw - 3) : (bx + 2);
            float spd = (fase == 3 ? 3.5f : (fase == 2 ? 3.1f : 2.7f));
            p[i].vx = daDir ? -spd : spd;
            int r = random(0, 10);
            if (r < 2) { p[i].tipo = 2; p[i].y = by + 2; } // azul
            else if (r < 5 && !azul) { p[i].tipo = 3; p[i].y = by + 13 + random(0, 11); } // corredor
            else if (r < 7 && !azul) { p[i].tipo = 1; p[i].y = by + 1 + random(10, 18); } // teto
            else { p[i].tipo = 0; p[i].y = by + bh - random(10, 18); } // chao
            break;
          }
        }
      }

      if (bhAtivo && abs((int)sy - blasterY) < 6 && ag >= invulAte) {
        hp -= (fase == 3 ? 11 : 9); bhAtivo = false; invulAte = ag + 2500UL; beep(140, 40);
      }
      if (bvAtivo && abs((int)sx - blasterX) < 6 && ag >= invulAte) {
        hp -= 11; bvAtivo = false; invulAte = ag + 2500UL; beep(140, 40);
      }

      for (int i = 0; i < 12; i++) {
        if (!p[i].ativo) continue;
        p[i].x += p[i].vx;
        if (p[i].x < bx || p[i].x > bx + bw - 2) { p[i].ativo = false; continue; }
        bool hitO = false;
        if (p[i].tipo == 0) hitO = (sy + 3 > p[i].y);
        else if (p[i].tipo == 1) hitO = (sy - 1 < p[i].y);
        else if (p[i].tipo == 2) hitO = mexeu;
        else if (p[i].tipo == 3) hitO = (abs(sy - p[i].y) > 7);
        if (abs(p[i].x - sx) < 4 && hitO && ag >= invulAte) {
          hp -= (fase == 3 ? 8 : 6); p[i].ativo = false; invulAte = ag + 2500UL; beep(160, 30);
        }
      }

      if (hp <= 0) {
        noTone(pinoBuzzer);
        darCoins(40 + fase * 30, "LAST BREATH TE VENCEU!");
        return;
      }

      telaLimpa();
      utDesenharBoss(7, 57, 2, 1, 0);
      if (fase >= 2) drL(53, 3, 62, 10);
      drR(bx, by, bw, bh);

      if (bhAviso) { lnH(bx + 1, blasterY, bw - 2); drC(bx - 6, blasterY, 4); }
      else if (bhAtivo) { flR(bx + 1, blasterY - 4, bw - 2, 9); flC(bx - 6, blasterY, 4); }
      if (bvAviso) { lnV(blasterX, by + 1, bh - 2); }
      else if (bvAtivo) { flR(blasterX - 4, by + 1, 9, bh - 2); }

      for (int i = 0; i < 12; i++) {
        if (!p[i].ativo) continue;
        if (p[i].tipo == 0) flR((int)p[i].x, (int)p[i].y, 3, (by + bh - 1) - (int)p[i].y);
        else if (p[i].tipo == 1) flR((int)p[i].x, by + 1, 3, (int)p[i].y - (by + 1));
        else if (p[i].tipo == 2) drR((int)p[i].x, by + 2, 3, bh - 4);
        else if (p[i].tipo == 3) {
          int gapTop = max(by + 2, (int)p[i].y - 7);
          int gapBot = min(by + bh - 2, (int)p[i].y + 7);
          flR((int)p[i].x, by + 1, 3, gapTop - (by + 1));
          flR((int)p[i].x, gapBot, 3, (by + bh - 1) - gapBot);
        }
      }
      if (ag >= invulAte || ((ag / 60) & 1)) utDesenharCoracao((int)sx, (int)sy, 0);
      txtAt(0, 56, "HP");
      drR(14, 57, 24, 6);
      int wHpLB = max(0, (hp * 22) / maxHp);
      if (wHpLB > 0) flR(15, 58, wHpLB, 4);
      curAt(40, 56); display.print(hp);
      strAt(66, 56, azul ? "ALMA:AZUL" : "ALMA:VERM.");
      dispShow();
      esperarFrameMillis(26);
    }
  }
}

void jogarSansBoss() {
  pararMusicaFundo();
  emBatalhaUT = true;

  const char* nomesBoss[10] = {
    "1. Toriel",
    "2. Papyrus",
    "3. Undyne",
    "4. Muffet",
    "5. Mettaton EX",
    "6. Asgore",
    "7. Omega Flowey",
    "8. Asriel",
    "9. Sans",
    "10. Last Breath"
  };
  const int bossIdMenu[10] = {0, 1, 2, 9, 3, 4, 5, 6, 7, 8};
  const char* frasesAct[10] = {
    "Conversou c/ Toriel!",
    "Elogiou o espaguete!",
    "Desafiou a Undyne!",
    "Pose! +2500 Audiencia!",
    "Falou com Asgore...",
    "",
    "SALVOU um amigo!",
    "",
    "",
    "Pagou o chazinho!"
  };
  // HPs oficiais de cada boss (indice = bossSel)
  const int bossMaxHpTab[10] = {440, 680, 1500, 1600, 3500, 9950, 9999, 1, 1, 1250};
  const int actNecesTab[10]  = {5,   4,   5,    4,    99,   6,    6,    99, 99, 4};

  // 1. Menu de selecao de Boss (com Once Upon a Time de fundo!)
  int menuIdx = 0;
  int topScroll = 0;
  int menuMusPasso = 0;
  unsigned long menuMusProx = millis();
  while (true) {
    processarControleP2();
    utAtualizarMusica(8, 0, menuMusPasso, menuMusProx);
    if (btnB()) { noTone(pinoBuzzer); delay(180); return; }
    int d = lerDirecaoJoystick();
    if (d == 0 || p2Cima) { menuIdx = (menuIdx + 9) % 10; beep(620, 20); esperarVoltarAoCentro(); delay(120); }
    if (d == 2 || p2Baixo) { menuIdx = (menuIdx + 1) % 10; beep(560, 20); esperarVoltarAoCentro(); delay(120); }
    if (menuIdx < topScroll) topScroll = menuIdx;
    if (menuIdx >= topScroll + 5) topScroll = menuIdx - 4;

    if (btnA() || btn8()) {
      while (btnA() || btn8()) { processarControleP2(); delay(10); }
      if (menuIdx > utBossDesbloqueado) {
        beep(180, 120);
        telaLimpa();
        txtAt(14, 22, "BOSS BLOQUEADO!");
        txtAt(6, 36, "Venca o anterior!");
        dispShow();
        delay(1000);
        continue;
      }
      beep(920, 50);
      break;
    }

    telaLimpa();
    txtAt(8, 0, "UNDERTALE - BOSSES");
    lnH(0, 9, 128);
    for (int i = 0; i < 5; i++) {
      int idx = topScroll + i;
      if (idx >= 10) break;
      strAt(2, 12 + i * 9, menuIdx == idx ? ">" : " ");
      if (idx > utBossDesbloqueado) prTxt("[X] ");
      display.print(nomesBoss[idx]);
    }
    txtAt(0, 56, "[A] Lutar  [B] Voltar");
    showDelay(20);
  }
  int bossSel = bossIdMenu[menuIdx];

  int musPasso = 0;
  unsigned long musProx = millis();

  // Bosses com lutas 100% exclusivas!
  if (bossSel == 5) { jogarOmegaFlowey(musPasso, musProx); return; }
  if (bossSel == 7) { jogarSansOriginal(musPasso, musProx); return; }
  if (bossSel == 8) { jogarSansLastBreath(musPasso, musProx); return; }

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
    // Animacao: Asgore chega, vai ate cima do botao MERCY e lanca o tridente para quebra-lo!
    for (int f = 0; f < 18; f++) {
      dispClr();
      int ax = 57 + (f * 50) / 17; // Desliza em direcao ao botao MERCY (lado direito)
      utDesenharBoss(4, ax, 4, 1, 0);
      // Botoes inferiores
      drR(2, 46, 29, 14); txtAt(7, 49, "FIG");
      drR(33, 46, 29, 14); txtAt(38, 49, "ACT");
      drR(64, 46, 29, 14); txtAt(69, 49, "ITM");
      drR(95, 46, 29, 14); txtAt(100, 49, "MRC");
      dispShow();
      delay(45);
    }
    // Lanca o tridente pra baixo em cima do botao MERCY!
    for (int ty = 14; ty <= 48; ty += 5) {
      dispClr();
      utDesenharBoss(4, 107, 4, 1, 0);
      drR(2, 46, 29, 14); txtAt(7, 49, "FIG");
      drR(33, 46, 29, 14); txtAt(38, 49, "ACT");
      drR(64, 46, 29, 14); txtAt(69, 49, "ITM");
      drR(95, 46, 29, 14); txtAt(100, 49, "MRC");
      // Tridente descendo
      lnV(109, ty - 8, 12);
      lnH(105, ty - 8, 9);
      dispShow();
      beep(380 - ty * 4, 25);
      delay(35);
    }
    // Impacto: MERCY quebra em pedacos!
    for (int f = 0; f < 10; f++) {
      dispClr();
      utDesenharBoss(4, 107, 4, 1, (f % 2 == 0) ? -2 : 2);
      drR(2, 46, 29, 14); txtAt(7, 49, "FIG");
      drR(33, 46, 29, 14); txtAt(38, 49, "ACT");
      drR(64, 46, 29, 14); txtAt(69, 49, "ITM");
      // Pedacos voando do botao MERCY
      flR(95 - f * 2, 46 - f, 4, 3);
      flR(112 + f, 48 + f, 4, 3);
      flR(105, 46 - f * 2, 3, 3);
      txtAt(10, 26, "MERCY DESTRUIDO!");
      dispShow();
      if (somLigado) tone(pinoBuzzer, 140 + (f % 2) * 60, 40);
      delay(70);
    }
    delay(400);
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
      if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      if (d == 1 || p2Dir) { menuSel = (menuSel + 1) % 4; beep(620, 15); esperarVoltarAoCentro(); }
      if (d == 3 || p2Esq) { menuSel = (menuSel + 3) % 4; beep(540, 15); esperarVoltarAoCentro(); }

      if (btnA() || btn8()) {
        while (btnA() || btn8()) {
          processarControleP2(); utAtualizarMusica(bossSel, faseMus, musPasso, musProx); delay(10);
        }
        if (menuSel == 3 && bossSel == 4) {
          beep(140, 120); msgTopo = "MERCY QUEBRADO!"; continue;
        }
        beep(880, 30);
        break;
      }

      telaLimpa();
      utDesenharBoss(bossSel, 57, 2, podePoupar ? 3 : 0, 0);

      txtAt(0, 0, "HP:"); display.print(hp);
      if (bossSel == 3) {
        txtAt(74, 0, "AUD:"); display.print(actFeitos * 2500);
      } else if (bossSel == 6) {
        txtAt(78, 0, "SLV:"); display.print(actFeitos); prTxt("/6");
      } else {
        txtAt(78, 0, "B:"); display.print(bossHp);
      }

      drR(2, 16, 124, 24);
      curAt(6, 19);
      if (msgTopo.length() > 0) display.print(msgTopo);
      else if (podePoupar) prTxt("* Pode ser POUPADO!");
      else display.print(nomesBoss[menuIdx]);

      curAt(6, 30);
      if (bossSel == 6) prTxt("Use ACT p/ SALVAR!");
      else if (bossSel == 2) prTxt("Alma Verde: Escudo!");
      else if (bossSel == 1) prTxt("Alma Azul: Pule ossos");
      else if (bossSel == 3) prTxt("Alma Amarela: Atire!");
      else if (bossSel == 9) prTxt("Alma Rosa: 3 Teias!");
      else if (bossSel == 4) prTxt("Laranja=Mover Azul=Par");
      else prTxt("Escolha sua acao:");

      const char* botoes[4] = {"FIG", "ACT", "ITM", (bossSel == 4) ? "XXX" : "MRC"};
      for (int i = 0; i < 4; i++) {
        int bx = 2 + i * 31;
        if (menuSel == i) {
          flR(bx, 46, 29, 14);
          display.setTextColor(SSD1306_BLACK);
        } else {
          drR(bx, 46, 29, 14);
          display.setTextColor(SSD1306_WHITE);
        }
        curAt(bx + 5, 49); display.print(botoes[i]);
      }
      display.setTextColor(SSD1306_WHITE);
      showDelay(20);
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
        if (btnA() || btn8()) {
          while (btnA() || btn8()) { processarControleP2(); delay(10); }
          break;
        }
        dispClr();
        utDesenharBoss(bossSel, 57, 2, 0, 0);
        drR(4, 24, 120, 22);
        lnV(64, 24, 22);
        flR(barX - 2, 26, 4, 18);
        txtAt(18, 52, "APERTE [A] NO MEIO!");
        showDelay(22);
      }

      int distCentro = abs(barX - 64);
      int dano = (bossSel == 6) ? 0 : max(12, 34 - distCentro / 2); // Asriel nao morre com ataque!
      beep((bossSel == 6) ? 850 : 280, 90);
      for (int f = 0; f < 8; f++) {
        dispClr();
        utDesenharBoss(bossSel, 57, 4, (bossSel == 6) ? 0 : 2, (f % 2 == 0) ? -3 : 3);
        curAt(44, 30);
        if (bossSel == 6) prTxt("MISS!");
        else { prTxt("-"); display.print(dano); }
        showDelay(45);
      }
      bossHp -= dano;
      if (bossHp <= 0) {
        noTone(pinoBuzzer);
        beep(1046, 200);
        if (menuIdx + 1 > utBossDesbloqueado && menuIdx + 1 < 10) utBossDesbloqueado = menuIdx + 1;
        darCoins(70 + bossSel * 15, "VOCE VENCEU O BOSS!");
        return;
      }
    } else if (menuSel == 1) { // ACT
      actFeitos++;
      msgTopo = frasesAct[bossSel];
      if (bossSel == 6) { hp = min(maxHp, hp + 8); beep(988, 90); }
    } else if (menuSel == 2) { // ITEM
      if (itensRestantes > 0) {
        itensRestantes--; hp = maxHp; beep(1175, 90); msgTopo = "Curado! HP MAX!";
      } else {
        beep(180, 80);
        msgTopo = "Sem itens!";
        telaLimpa();
        utDesenharBoss(bossSel, 57, 2, podePoupar ? 3 : 0, 0);
        drR(2, 16, 124, 28);
        txtAt(6, 26, "Sem itens!");
        dispShow();
        delay(650);
        continue; // Nao perde a vez! Volta pro menu
      }
    } else { // MERCY
      if (podePoupar) {
        noTone(pinoBuzzer);
        beep(1046, 200);
        if (menuIdx + 1 > utBossDesbloqueado && menuIdx + 1 < 10) utBossDesbloqueado = menuIdx + 1;
        darCoins(80 + bossSel * 15, "BOSS POUPADO!");
        return;
      } else {
        msgTopo = "Ainda nao quer paz!";
      }
    }
    if (menuSel != 0) {
      telaLimpa();
      utDesenharBoss(bossSel, 57, 2, podePoupar ? 3 : 0, 0);
      drR(2, 16, 124, 28);
      curAt(6, 24); display.print(msgTopo);
      txtAt(0, 56, "HP "); display.print(hp);
      dispShow();
      unsigned long tMsg = millis();
      while (millis() - tMsg < 1300UL) {
        processarControleP2();
        utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
        if (btnA() || btn8()) { while (btnA() || btn8()) delay(10); break; }
        delay(10);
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

    unsigned long fimTurno = millis() + 4600UL + (unsigned long)(bossSel * 200UL);
    unsigned long ultSpawn = 0, invulAte = 0;
    bool almaAzul = (bossSel == 1);
    bool almaVerde = (bossSel == 2 && turno % 3 != 0);
    bool almaAmarela = (bossSel == 3);
    bool almaRosa = (bossSel == 9);
    int linhaRosa = 1; // 0=cima, 1=meio, 2=baixo
    int teiaY[3] = {by + 8, by + 19, by + 30};
    // Asgore: sequencia de piscada dos olhos (1=ESQUERDO AZUL pare, 2=DIREITO LARANJA mova!)
    uint8_t asgSeq[4] = {0, 0, 0, 0};
    int asgSeqLen = 0;
    int asgSeqIdx = 0;
    unsigned long asgSeqHora = millis() + 99999UL;
    int asgSweepAtivo = 0; // 0=nenhum, 1=AZUL tela toda, 2=LARANJA tela toda
    if (bossSel == 4) {
      asgSeqLen = min(4, 2 + (turno / 2));
      // Mostra a sequencia piscando os olhos do Asgore!
      for (int s = 0; s < asgSeqLen; s++) {
        asgSeq[s] = (random(0, 2) == 0) ? 1 : 2;
        dispClr();
        utDesenharBoss(4, 57, 4, 1, 0);
        // Mostra APENAS o olho brilhando no Asgore (sem texto de cor!)
        if (asgSeq[s] == 1) {
          flC(51, 8, 3); // olho esquerdo brilhando (azul)
          beep(520, 120);
        } else {
          drC(63, 8, 3); flC(63, 8, 1); // olho direito brilhando (laranja)
          beep(880, 120);
        }
        dispShow();
        delay(520);
        dispClr();
        utDesenharBoss(4, 57, 4, 0, 0);
        dispShow();
        delay(160);
      }
      asgSeqHora = millis() + 600UL;
      fimTurno = asgSeqHora + (unsigned long)asgSeqLen * 850UL + 500UL;
    }

    while (millis() < fimTurno) {
      processarControleP2();
      utAtualizarMusica(bossSel, faseMus, musPasso, musProx);
      unsigned long agora = millis();
      if (btnB()) { noTone(pinoBuzzer); delay(180); return; }

      int d = lerDirecaoJoystick();
      bool mexeu = (d >= 0 || p2Esq || p2Dir || p2Cima || p2Baixo);
      if (almaVerde) {
        sx = bx + bw / 2.0f; sy = by + bh / 2.0f;
        if (d >= 0) shieldDir = d;
        if (p2Cima) shieldDir = 0; if (p2Dir) shieldDir = 1; if (p2Baixo) shieldDir = 2; if (p2Esq) shieldDir = 3;
      } else if (almaAzul) {
        if (d == 3 || p2Esq) sx -= 2.3f;
        if (d == 1 || p2Dir) sx += 2.3f;
        if ((d == 0 || p2Cima || btnA()) && sy >= by + bh - 6) {
          svy = -4.2f; beep(520, 15);
        }
        svy += 0.34f; sy += svy;
        if (sy > by + bh - 5) { sy = by + bh - 5; svy = 0; }
        if (sy < by + 3) { sy = by + 3; svy = 0; }
      } else if (almaRosa) {
        if (d == 3 || p2Esq) sx -= 2.5f;
        if (d == 1 || p2Dir) sx += 2.5f;
        if (d == 0 || p2Cima) { linhaRosa = max(0, linhaRosa - 1); beep(680, 15); esperarVoltarAoCentro(); }
        if (d == 2 || p2Baixo) { linhaRosa = min(2, linhaRosa + 1); beep(560, 15); esperarVoltarAoCentro(); }
        sy = (float)teiaY[linhaRosa];
      } else {
        if (d == 3 || p2Esq) sx -= 2.3f;
        if (d == 1 || p2Dir) sx += 2.3f;
        if (d == 0 || p2Cima) sy -= 2.3f;
        if (d == 2 || p2Baixo) sy += 2.3f;
        if (almaAmarela && tiroY < 0 && (btnA() || btn8())) {
          tiroX = sx; tiroY = sy - 4; beep(1200, 15);
        }
      }
      sx = constrain(sx, (float)(bx + 3), (float)(bx + bw - 5));
      sy = constrain(sy, (float)(by + 3), (float)(by + bh - 5));
      if (almaAmarela && tiroY < 0 && (btnA() || btn8())) {
        tiroX = sx; tiroY = sy - 4; beep(1200, 15);
      }
      if (tiroY >= 0) {
        tiroY -= 5.5f;
        // Acertou o Mettaton EX la em cima!
        if (almaAmarela && tiroY <= 14 && tiroX >= 52 && tiroX <= 76) {
          bossHp = max(0, bossHp - 25);
          tiroY = -1;
          beep(1500, 35);
          if (bossHp <= 0) {
            if (menuIdx + 1 > utBossDesbloqueado && menuIdx + 1 < 10) utBossDesbloqueado = menuIdx + 1;
            darCoins(70 + bossSel * 15, "VOCE VENCEU O BOSS!");
            return;
          }
        } else if (tiroY < 2) {
          tiroY = -1;
        }
      }

      // Asgore: golpes de tridente tela toda seguindo a sequencia dos olhos!
      if (bossSel == 4 && asgSeqIdx < asgSeqLen && agora >= asgSeqHora) {
        asgSweepAtivo = asgSeq[asgSeqIdx];
        beep(asgSweepAtivo == 1 ? 520 : 880, 140);
        if (((asgSweepAtivo == 1 && mexeu) || (asgSweepAtivo == 2 && !mexeu)) && agora >= invulAte) {
          hp -= 7; asgSweepAtivo = 0; invulAte = agora + 2500UL; beep(150, 90);
        }
        asgSeqIdx++;
        asgSeqHora = agora + 850UL;
      } else if (asgSweepAtivo > 0 && agora > (asgSeqHora - 580UL)) {
        asgSweepAtivo = 0;
      }

      unsigned long spawnGap = (unsigned long)max(210, 420 - bossSel * 32);
      if ((bossSel != 4) && (agora - ultSpawn > spawnGap)) {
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
            } else if (almaRosa) {
              int atkM = turno % 3;
              bool daDir = (random(0, 2) == 0);
              int ln = random(0, 3);
              if (atkM == 0) {
                // Ataque 1: Aranhas correndo nas 3 teias
                p[i].tipo = 4;
                p[i].x = daDir ? (bx + bw - 3) : (bx + 2);
                p[i].y = (float)teiaY[ln];
                p[i].vx = daDir ? -2.4f : 2.4f;
                p[i].vy = 0;
              } else if (atkM == 1) {
                // Ataque 2: Donuts quicando nas paredes da caixa!
                p[i].tipo = 5;
                p[i].x = daDir ? (bx + bw - 4) : (bx + 3);
                p[i].y = (float)teiaY[ln];
                p[i].vx = daDir ? -2.1f : 2.1f;
                p[i].vy = (random(0, 2) == 0) ? -1.4f : 1.4f;
              } else {
                // Ataque 3: Croissants bumerangue (vao e voltam!)
                p[i].tipo = 6;
                p[i].x = daDir ? (bx + bw - 3) : (bx + 2);
                p[i].y = (float)teiaY[ln];
                p[i].vx = daDir ? -2.8f : 2.8f;
                p[i].vy = 0;
              }
            } else {
              p[i].x = bx + random(4, bw - 6); p[i].y = by + 2;
              p[i].vx = random(-14, 15) * 0.1f; p[i].vy = 1.9f + (bossSel * 0.18f);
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
        if (tiroY >= 0 && abs(p[i].x - tiroX) < 7 && abs(p[i].y - tiroY) < 7) {
          p[i].ativo = false; tiroY = -1; beep(1400, 15); continue;
        }
        if (almaVerde && abs(p[i].x - sx) < 9 && abs(p[i].y - sy) < 9) {
          bool blq = (shieldDir == 0 && p[i].vy > 0) || (shieldDir == 2 && p[i].vy < 0) ||
                     (shieldDir == 1 && p[i].vx < 0) || (shieldDir == 3 && p[i].vx > 0);
          if (blq) { p[i].ativo = false; beep(1300, 20); continue; }
        }
        if (almaRosa && p[i].tipo == 5) {
          // Donut quicando no teto e chao
          if (p[i].y <= by + 3 || p[i].y >= by + bh - 4) p[i].vy = -p[i].vy;
        } else if (almaRosa && p[i].tipo == 6) {
          // Croissant bumerangue: desacelera e volta!
          if (p[i].x < bx + 18) p[i].vx += 0.18f;
          else if (p[i].x > bx + bw - 18) p[i].vx -= 0.18f;
        }
        bool bateu = (p[i].tipo == 2) ? (abs(p[i].x - sx) < 4 && sy + 3 > p[i].y) : (abs(p[i].x - sx) < 4 && abs(p[i].y - sy) < 4);
        if (bateu && agora >= invulAte) {
          p[i].ativo = false; hp -= (3 + bossSel / 2); invulAte = agora + 2500UL; beep(160, 60);
        }
      }

      if (hp <= 0) {
        if (bossSel == 6) {
          // Asriel: Mas ela se recusou! (infinito igual ao original!)
          hp = maxHp;
          dispClr();
          txtAt(16, 26, "MAS ELA SE RECUSOU.");
          dispShow();
          beep(880, 180);
          delay(900);
        } else {
          noTone(pinoBuzzer);
          darCoins(10 + turno * 2, "DETERMINACAO QUEBROU!");
          return;
        }
      }

      telaLimpa();
      utDesenharBoss(bossSel, 57, 2, 1, 0);
      if (asgSweepAtivo > 0) {
        // Ataque ocupa a TELA TODA (azul = listras horizontais, laranja = solido)
        if (asgSweepAtivo == 1) {
          for (int ry = 18; ry < 56; ry += 4) lnH(0, ry, 128);
          // sem texto de cor
        } else {
          flR(0, 18, 128, 38);
          // sem texto de cor
        }
      }
      drR(bx, by, bw, bh);
      if (almaRosa) { lnH(bx + 1, teiaY[0], bw - 2); lnH(bx + 1, teiaY[1], bw - 2); lnH(bx + 1, teiaY[2], bw - 2); }

      for (int i = 0; i < 10; i++) {
        if (!p[i].ativo) continue;
        if (p[i].tipo == 2) flR((int)p[i].x, (int)p[i].y, 3, (by + bh - 1) - (int)p[i].y);
        else if (p[i].tipo == 4) {
          // Aranha nas teias
          int px_ = (int)p[i].x, py_ = (int)p[i].y;
          flR(px_ - 1, py_ - 1, 3, 3);
          pxW(px_ - 2, py_ - 2); pxW(px_ + 2, py_ - 2);
          pxW(px_ - 2, py_ + 2); pxW(px_ + 2, py_ + 2);
        } else if (p[i].tipo == 5) {
          // Donut (circulo vazado)
          drC((int)p[i].x, (int)p[i].y, 3);
        } else if (p[i].tipo == 6) {
          // Croissant bumerangue (arco/meia-lua)
          int px_ = (int)p[i].x, py_ = (int)p[i].y;
          drL(px_ - 2, py_ - 2, px_, py_);
          drL(px_, py_, px_ - 2, py_ + 2);
          drL(px_ - 1, py_ - 2, px_ + 1, py_);
          drL(px_ + 1, py_, px_ - 1, py_ + 2);
        } else flR((int)p[i].x - 1, (int)p[i].y - 1, 3, 3);
      }
      if (tiroY >= 0) lnV((int)tiroX, (int)tiroY, 4);
      if (almaVerde) {
        int isx = (int)sx, isy = (int)sy;
        if (shieldDir == 0) lnH(isx - 5, isy - 7, 11);
        else if (shieldDir == 2) lnH(isx - 5, isy + 7, 11);
        else if (shieldDir == 1) lnV(isx + 7, isy - 5, 11);
        else lnV(isx - 7, isy - 5, 11);
      }
      if (agora >= invulAte || ((agora / 80) & 1)) utDesenharCoracao((int)sx, (int)sy, 0);
      txtAt(0, 56, "HP");
      drR(14, 57, 24, 6);
      int wHpB = max(0, (hp * 22) / maxHp);
      if (wHpB > 0) flR(15, 58, wHpB, 4);
      curAt(40, 56); display.print(hp);
      strAt(62, 56, almaRosa ? "ALMA:ROSA" : (almaVerde ? "ALMA:VERDE" : (almaAzul ? "ALMA:AZUL" : (almaAmarela ? "ALMA:AMAR." : "ALMA:VERM."))));
      dispShow();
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
  carregarChavesEEPROM();

  Wire.begin();
  Wire.setClock(400000);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  dispClr();
  display.setTextSize(2); display.setTextColor(SSD1306_WHITE);
  txtAt(10, 15, "BOLT");
  txtAt(10, 35, "CONSOLE");
  dispShow();

  // Boot: faz scan rapido; se nenhuma rede salva estiver disponivel, pula a atualizacao na hora
  {
    BancoWifiEEPROM banco;
    carregarBancoWifi(banco);
    if (banco.qtd > 0) {
      WiFi.mode(WIFI_STA);
      WiFi.disconnect();
      int nRedes = WiFi.scanNetworks(false, false);
      bool temRedeSalva = false;
      for (int r = 0; r < nRedes && !temRedeSalva; r++) {
        String ssidEnc = WiFi.SSID(r);
        for (int i = 0; i < banco.qtd; i++) {
          if (strlen(banco.redes[i].ssid) > 0 && ssidEnc == String(banco.redes[i].ssid)) {
            temRedeSalva = true;
            break;
          }
        }
      }
      if (!temRedeSalva) {
        // Nenhuma rede salva no alcance: pula atualizacao imediatamente
        display.setTextSize(1);
        flR(0, 54, 128, 10);
        display.setTextColor(SSD1306_BLACK);
        txtAt(4, 55, "Sem WiFi - Pulando");
        display.setTextColor(SSD1306_WHITE);
        dispShow();
        WiFi.scanDelete();
        WiFi.mode(WIFI_OFF);
        delay(350);
      } else {
        WiFi.scanDelete();
        for (int i = 0; i < banco.qtd && WiFi.status() != WL_CONNECTED; i++) {
          display.setTextSize(1);
          flR(0, 54, 128, 10);
          display.setTextColor(SSD1306_BLACK);
          txtAt(4, 55, "WiFi: ");
          display.print(banco.redes[i].ssid);
          display.setTextColor(SSD1306_WHITE);
          dispShow();
          WiFi.begin(banco.redes[i].ssid, banco.redes[i].senha);
          unsigned long t0 = millis();
          while (WiFi.status() != WL_CONNECTED && millis() - t0 < 4000UL) {
            delay(150);
          }
        }
        if (WiFi.status() == WL_CONNECTED) {
          // Procura atualizacao; se houver, baixa e atualiza com barra de progresso
          verificarEAtualizarGitHub();
          WiFi.disconnect(true);
        }
        WiFi.mode(WIFI_OFF);
      }
    } else {
      delay(400);
    }
  }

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
        case 32: jogarJetpackBolt(); break;
        default: jogarSuperBolt50(); break;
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
