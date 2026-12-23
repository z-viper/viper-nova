// Viper Nova: juego de naves para Arduboy, por z-viper. Licencia MIT.
// Flechas: mover. A: disparar (mantener). B: cohete (atraviesa).
// Izquierda + derecha: pausa. En el titulo, ARRIBA activa o silencia el sonido.
#include <Arduboy2.h>
#include <ArduboyTones.h>
#include <EEPROM.h>

Arduboy2 a;
ArduboyTones snd(a.audio.enabled);

// ---------- dibujos: cada fila es un numero binario, 1 = pixel encendido ----------
const uint16_t PROGMEM shipImg[] = {
  0b001100000000,
  0b001111000000,
  0b100111111000,
  0b111111001110,
  0b111111001111,
  0b100111111100,
  0b001111000000,
  0b001100000000 };

const uint16_t PROGMEM eyeImg[] = {   // ojo errante
  0b000111000,
  0b011111110,
  0b110011101,
  0b110011111,
  0b111111101,
  0b011111010,
  0b000111000 };

const uint16_t PROGMEM mothImg[] = {  // polilla
  0b110000011,
  0b111000111,
  0b011101110,
  0b001111100,
  0b111111000,
  0b001111100,
  0b011101110,
  0b111000111,
  0b110000011 };

const uint16_t PROGMEM rockImg[] = {  // roca (aguanta 3 disparos)
  0b001111000,
  0b011101110,
  0b111111011,
  0b101111111,
  0b111110111,
  0b111011110,
  0b011111100,
  0b000111000 };

// ---------- musica propia (frecuencia, milisegundos) ----------
const uint16_t PROGMEM titleSong[] = {
  294,120, 440,120, 370,120, 587,240, 0,60, 494,120, 587,120, 740,360, TONES_END };
const uint16_t PROGMEM levelSong[] = { 330,90, 415,90, 554,90, 659,200, TONES_END };
const uint16_t PROGMEM bossSong[]  = { 147,150, 0,50, 147,150, 0,50, 156,150, 139,300, TONES_END };
const uint16_t PROGMEM overSong[]  = { 392,180, 311,180, 262,180, 196,450, TONES_END };
const uint16_t PROGMEM winSong[]   = { 523,100, 659,100, 784,100, 659,100, 880,100, 1047,400, TONES_END };

// ---------- estado ----------
const uint8_t MAXS = 9, MAXF = 6, MAXE = 8;
const uint8_t FIELD_H = 55;            // abajo va la barra de estado
const uint8_t KILLS_PER_LEVEL = 15;
const int EE = EEPROM_STORAGE_SPACE_START + 100;

struct Shot  { int16_t x, y; int8_t vy; uint8_t dmg; bool on; };
struct Foe   { int16_t x; int8_t y0; uint8_t type, t, hp; bool on; };
struct EShot { int16_t x, y; int8_t vx, vy; bool on; };
struct Star  { uint8_t x, y; };

Shot ps[MAXS];
Foe fo[MAXF];
EShot es[MAXE];
Star stars[14];

enum State { TITLE, INTRO, PLAY, PAUSE, OVER, WIN };
State st = TITLE;

int16_t px, py, bx, by, itemX, itemY;
int8_t lives, rockets, bdir;
uint8_t level, kills, drops, inv, fireCd, spawnCd, bhp, bmax, bcd, timer, itemType, triple;
bool shield, bossOn, itemOn;
uint16_t score, hi, scroll_;

// ---------- utilidades ----------
void drawImg(int16_t x, int16_t y, const uint16_t *rows, uint8_t w, uint8_t h) {
  for (uint8_t r = 0; r < h; r++) {
    uint16_t bits = pgm_read_word(rows + r);
    for (uint8_t c = 0; c < w; c++)
      if (bits & (1 << (w - 1 - c))) a.drawPixel(x + c, y + r);
  }
}

bool hit(int16_t ax, int16_t ay, uint8_t aw, uint8_t ah, int16_t cx, int16_t cy, uint8_t cw, uint8_t ch) {
  return ax < cx + cw && cx < ax + aw && ay < cy + ch && cy < ay + ah;
}

uint8_t tri(uint16_t v, uint8_t top) {  // onda triangular 0..top
  uint16_t m = v % (2 * top);
  return m > top ? 2 * top - m : m;
}

uint8_t ground(uint8_t x) {             // cerros del nivel 2
  if (level != 2) return 0;
  uint16_t w = x + scroll_;
  return 1 + tri(w / 3, 7) + tri(w, 3);
}

void beep(uint16_t f, uint16_t ms) { if (!snd.playing()) snd.tone(f, ms); }

void saveHi() {
  if (score <= hi) return;
  hi = score;
  EEPROM.update(EE, 'A');
  EEPROM.put(EE + 1, hi);
}

// ---------- partida ----------
void startLevel() {
  memset(ps, 0, sizeof(ps));
  memset(fo, 0, sizeof(fo));
  memset(es, 0, sizeof(es));
  px = 4; py = 22;
  kills = 0; bossOn = false; itemOn = false;
  inv = 45; fireCd = 6; spawnCd = 20;
  timer = 60; st = INTRO;
  snd.tones(levelSong);
}

void newGame() {
  level = 1; lives = 3; rockets = 3; score = 0; drops = 0; triple = 0; shield = false;
  startLevel();
}

void hurt() {
  if (inv) return;
  inv = 60;
  if (shield) { shield = false; snd.tone(220, 120); return; }
  triple = 0;
  snd.tone(130, 250);
  if (--lives <= 0) { saveHi(); timer = 30; st = OVER; snd.tones(overSong); }
}

void addShot(int8_t vy, uint8_t dmg) {
  for (uint8_t i = 0; i < MAXS; i++) if (!ps[i].on) {
    ps[i] = { (int16_t)(px + 12), (int16_t)(py + (dmg > 1 ? 3 : 4)), vy, dmg, true };
    return;
  }
}

void enemyShot(int16_t x, int16_t y, int8_t vx, int8_t vy) {
  for (uint8_t i = 0; i < MAXE; i++) if (!es[i].on) { es[i] = { x, y, vx, vy, true }; return; }
}

void addFoe(uint8_t type, int16_t x, int8_t y) {
  for (uint8_t i = 0; i < MAXF; i++) if (!fo[i].on) {
    fo[i] = { x, y, type, 0, (uint8_t)(type == 2 ? 3 : 1), true };
    return;
  }
}

int16_t foeY(const Foe &f) {
  if (f.type == 0) return f.y0 + tri(f.t / 2, 14) - 7;   // el ojo ondula
  return f.y0;
}

void damageFoe(Foe &f, uint8_t dmg) {
  if (f.hp > dmg) { f.hp -= dmg; beep(300, 20); return; }
  f.on = false; score += 5 * level;
  if (kills < KILLS_PER_LEVEL) kills++;
  snd.tone(180, 30, 110, 50);
  if (++drops >= 6 && !itemOn) {
    drops = 0; itemOn = true; itemX = f.x; itemY = constrain(foeY(f), 0, 34);
    itemType = random(4);
  }
}

void bossDown() {
  bossOn = false; score += 100 * level;
  memset(es, 0, sizeof(es));
  rockets = min(rockets + 2, 5);
  if (level == 3) { saveHi(); timer = 30; st = WIN; snd.tones(winSong); }
  else { level++; startLevel(); }
}

void updateItem() {
  if (!itemOn) return;
  if (a.everyXFrames(2)) itemX--;
  if (itemX < -9) itemOn = false;
  if (!hit(px, py, 12, 8, itemX, itemY, 9, 9)) return;
  itemOn = false;
  snd.tone(660, 60, 990, 90);
  if (itemType == 0) shield = true;
  else if (itemType == 1) triple = 250;
  else if (itemType == 2) rockets = min(rockets + 2, 5);
  else lives = min(lives + 1, 5);
}

void updateBoss() {
  if (bx > 100) { bx--; return; }
  if (a.everyXFrames(level == 3 ? 1 : 2)) by += bdir;
  if (by <= 1) bdir = 1;
  if (by >= (level == 2 ? 20 : FIELD_H - 22)) bdir = -1;
  if (--bcd) return;
  if (level == 1) {                       // dispara apuntando
    bcd = 28;
    enemyShot(bx, by + 10, -3, constrain((py - by - 6) / 14, -2, 2));
  } else if (level == 2) {                // abanico de tres
    bcd = 34;
    for (int8_t v = -1; v <= 1; v++) enemyShot(bx, by + 10, -2, v);
  } else {                                // suelta polillas y dispara
    bcd = 30;
    addFoe(1, bx, by + 6);
    enemyShot(bx, by + 10, -3, 0);
  }
  beep(110, 40);
}

void drawBoss() {
  int16_t cx = bx + 11, cy = by + 11;
  if (level == 1) {                       // gran ojo
    a.fillCircle(cx, cy, 10);
    a.fillCircle(cx - 3, cy, 5, BLACK);
    a.fillCircle(cx - 4, cy + constrain((py - by - 6) / 12, -2, 2), 2);
  } else if (level == 2) {                // cristal
    a.fillTriangle(bx, cy, cx, by, cx, by + 21);
    a.fillTriangle(bx + 21, cy, cx, by, cx, by + 21);
    a.fillTriangle(bx + 6, cy, cx, by + 6, cx, by + 16, BLACK);
  } else {                                // colmena
    a.fillRoundRect(bx, by, 22, 22, 6);
    for (uint8_t i = 0; i < 3; i++) a.fillCircle(bx + 6 + (i & 1) * 9, by + 5 + i * 6, 2, BLACK);
    uint8_t o = tri(a.frameCount / 3, 4);
    a.drawFastHLine(bx - 4 - o, by + 4, 4 + o);
    a.drawFastHLine(bx - 4 - o, by + 17, 4 + o);
  }
  a.drawFastHLine(84, 0, (uint16_t)bhp * 42 / bmax);     // vida del jefe
}

void play() {
  if (a.pressed(LEFT_BUTTON | RIGHT_BUTTON) && (a.justPressed(LEFT_BUTTON) || a.justPressed(RIGHT_BUTTON))) {
    st = PAUSE; return;
  }
  scroll_++;

  if (a.pressed(LEFT_BUTTON)  && px > 0)  px -= 2;
  if (a.pressed(RIGHT_BUTTON) && px < 70) px += 2;
  if (a.pressed(UP_BUTTON)    && py > 0)  py -= 2;
  if (a.pressed(DOWN_BUTTON)  && py < FIELD_H - 8) py += 2;

  if (fireCd) fireCd--;
  if (a.pressed(A_BUTTON) && !fireCd) {
    fireCd = 6;
    addShot(0, 1);
    if (triple) { addShot(-1, 1); addShot(1, 1); }
    beep(880, 12);
  }
  if (a.justPressed(B_BUTTON) && rockets > 0) { rockets--; addShot(0, 6); snd.tone(200, 40, 400, 60); }
  if (inv) inv--;
  if (triple && a.everyXFrames(2)) triple--;

  // aparicion de enemigos y del jefe
  if (!bossOn && kills >= KILLS_PER_LEVEL) {
    bossOn = true; bx = 128; by = 10; bdir = 1; bcd = 40;
    bmax = bhp = 20 + 10 * level;
    snd.tones(bossSong);
  }
  if (!bossOn && !spawnCd--) {
    uint8_t type = random(level == 1 ? 2 : 3);   // en el nivel 1 no hay polillas rapidas ni rocas
    if (level == 1 && type == 1) type = 2;
    addFoe(type, 128, random(8, level == 2 ? 30 : 40));
    spawnCd = 44 - level * 6;
  }

  // disparos propios
  for (uint8_t i = 0; i < MAXS; i++) if (ps[i].on) {
    Shot &s = ps[i];
    bool rocket = s.dmg > 1;
    s.x += rocket ? 3 : 5;
    s.y += s.vy;
    if (s.x > 128 || s.y < 0 || s.y >= FIELD_H) { s.on = false; continue; }
    for (uint8_t j = 0; j < MAXF && s.on; j++)
      if (fo[j].on && hit(s.x, s.y, 5, 3, fo[j].x, foeY(fo[j]), 9, 8)) {
        damageFoe(fo[j], s.dmg);
        if (!rocket) s.on = false;
      }
    if (s.on && bossOn && hit(s.x, s.y, 4, 2, bx, by, 22, 22)) {
      s.on = false;
      beep(240, 15);
      if (bhp > s.dmg) bhp -= s.dmg;
      else { bossDown(); return; }
    }
  }

  // enemigos
  for (uint8_t i = 0; i < MAXF; i++) if (fo[i].on) {
    Foe &f = fo[i];
    f.t++;
    f.x -= (f.type == 1) ? 2 : 1;
    if (f.type == 1 && (f.t & 3) == 0) f.y0 += (py > f.y0) - (py < f.y0);  // la polilla te persigue
    if (f.x < -9) { f.on = false; continue; }
    if (f.type == 0 && level > 1 && f.t == 40) enemyShot(f.x, foeY(f) + 3, -3, 0);
    if (hit(px + 1, py + 1, 10, 6, f.x + 1, foeY(f) + 1, 7, 6)) { f.on = false; hurt(); }
  }

  if (bossOn) {
    updateBoss();
    if (hit(px, py + 1, 12, 6, bx + 2, by + 2, 18, 18)) hurt();
  }

  for (uint8_t i = 0; i < MAXE; i++) if (es[i].on) {
    EShot &e = es[i];
    e.x += e.vx; e.y += e.vy;
    if (e.x < -3 || e.y < 0 || e.y >= FIELD_H) e.on = false;
    else if (hit(px + 1, py + 1, 10, 6, e.x, e.y, 3, 3)) { e.on = false; hurt(); }
  }

  updateItem();
  if (py + 7 > FIELD_H - ground(px + 6)) { hurt(); py -= 6; if (py < 0) py = 0; }
}

// ---------- dibujo ----------
void drawStars(bool move) {
  for (uint8_t i = 0; i < 14; i++) {
    if (move && a.everyXFrames(i & 1 ? 2 : 4)) stars[i].x = stars[i].x ? stars[i].x - 1 : 127;
    a.drawPixel(stars[i].x, stars[i].y);
  }
}

void drawGame() {
  drawStars(st == PLAY);
  if (level == 2) for (uint8_t x = 0; x < 128; x++) {
    uint8_t h = ground(x);
    a.drawFastVLine(x, FIELD_H - h, h);
  }
  if (!inv || (inv & 4)) drawImg(px, py, shipImg, 12, 8);
  if (shield) a.drawCircle(px + 6, py + 4, 8);
  for (uint8_t i = 0; i < MAXS; i++) if (ps[i].on) {
    if (ps[i].dmg > 1) { a.fillRect(ps[i].x, ps[i].y, 5, 3); a.drawPixel(ps[i].x - 2, ps[i].y + 1); }
    else a.drawFastHLine(ps[i].x, ps[i].y, 3);
  }
  for (uint8_t i = 0; i < MAXF; i++) if (fo[i].on) {
    Foe &f = fo[i];
    if (f.type == 0)      drawImg(f.x, foeY(f), eyeImg, 9, 7);
    else if (f.type == 1) drawImg(f.x, foeY(f), mothImg, 9, 9);
    else                  drawImg(f.x, foeY(f), rockImg, 9, 8);
  }
  for (uint8_t i = 0; i < MAXE; i++) if (es[i].on) a.fillRect(es[i].x, es[i].y, 2, 2);
  if (bossOn) drawBoss();
  if (itemOn) {
    const char letters[] = "ETCV";        // Escudo, Triple, Cohetes, Vida
    a.fillRect(itemX, itemY, 9, 11, BLACK);
    a.drawRoundRect(itemX, itemY, 9, 11, 2);
    a.drawChar(itemX + 2, itemY + 2, letters[itemType], WHITE, BLACK, 1);
  }
  a.fillRect(0, FIELD_H, 128, 9, BLACK);
  a.drawFastHLine(0, FIELD_H, 128);
  a.setCursor(0, 57);   a.print(score);
  a.setCursor(56, 57);  a.print(F("V")); a.print(lives);
  a.setCursor(80, 57);  a.print(F("C")); a.print(rockets);
  a.setCursor(104, 57); a.print(F("N")); a.print(level);
}

void centered(int16_t y, const __FlashStringHelper *s) {
  a.setCursor((128 - (int16_t)strlen_P((PGM_P)s) * 6 * a.getTextSize()) / 2, y);
  a.print(s);
}

// Titulo: letras propias, firma z-viper y marca by Liz convertidas a pixeles.
const uint16_t PROGMEM glV[] = { 0b1100000011, 0b1100000011, 0b1100000011, 0b1100000011, 0b1100000011, 0b1100000011, 0b1110000111, 0b0110000110, 0b0110000110, 0b0011001100, 0b0011001100, 0b0001111000, 0b0000110000 };
const uint16_t PROGMEM glI[] = { 0b11, 0b11, 0b11, 0b00, 0b11, 0b11, 0b11, 0b11, 0b11, 0b11, 0b11, 0b11, 0b11 };
const uint16_t PROGMEM glP[] = { 0b1111111100, 0b1111111110, 0b1100000111, 0b1100000011, 0b1100000011, 0b1100000111, 0b1111111110, 0b1111111100, 0b1100000000, 0b1100000000, 0b1100000000, 0b1100000000, 0b1100000000 };
const uint16_t PROGMEM glE[] = { 0b0111111111, 0b1111111111, 0b1100000000, 0b1100000000, 0b1100000000, 0b0000000000, 0b1111111100, 0b1111111100, 0b1100000000, 0b1100000000, 0b1100000000, 0b1111111111, 0b0111111111 };
const uint16_t PROGMEM glR[] = { 0b1111111100, 0b1111111110, 0b1100000111, 0b1100000011, 0b1100000111, 0b1111111110, 0b1111111100, 0b0000000000, 0b1100111000, 0b1100011100, 0b1100001110, 0b1100000111, 0b1100000011 };
const uint16_t PROGMEM glN[] = { 0b1100000011, 0b1110000011, 0b1111000011, 0b1111000011, 0b1101100011, 0b1101100011, 0b1100110011, 0b1100011011, 0b1100011011, 0b1100001111, 0b1100001111, 0b1100000111, 0b1100000011 };
const uint16_t PROGMEM glO[] = { 0b0011111100, 0b0111111110, 0b1110000111, 0b1100000011, 0b1100000011, 0b1100000011, 0b0000000000, 0b1100000011, 0b1100000011, 0b1100000011, 0b1110000111, 0b0111111110, 0b0011111100 };
const uint16_t PROGMEM glA[] = { 0b0000110000, 0b0001111000, 0b0001111000, 0b0011001100, 0b0011001100, 0b0110000110, 0b0110000110, 0b1100000011, 0b1100000011, 0b0000000000, 0b1100000011, 0b1100000011, 0b1100000011 };

const uint8_t PROGMEM zviperBmp[] = { 0x10,0x18,0x08,0x8C,0xCC,0x6C,0x6C,0x3C,0x1C,0x0C,0x04,0xC0,0xC0,0xC0,0x40,0x40,0x00,0x78,0xF0,0x00,0x00,0x00,0x80,0xC0,0x70,0x18,0x0C,0x80,0xF0,0x3A,0x03,0x00,0xC0,0xF8,0x30,0x18,0x08,0x08,0x08,0xF8,0x70,0x00,0xC0,0xF0,0x90,0xD8,0xD8,0x78,0x30,0x00,0x00,0x00,0xF8,0x78,0x18,0x18,0x08,0x08,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x04,0x06,0x07,0x05,0x04,0x04,0x04,0x84,0x84,0x86,0x82,0x80,0x80,0xC0,0xC0,0xC0,0xC0,0xC0,0x43,0x46,0x46,0x43,0x61,0x60,0x60,0x60,0x60,0x63,0x27,0x24,0xE6,0x7E,0x2F,0x24,0x24,0x24,0x36,0x36,0x33,0x31,0x30,0x30,0x33,0x37,0x34,0x34,0x34,0x36,0x36,0x33,0x31,0x37,0x13,0x10,0x10,0x10,0x10,0x10,0x30,0x30,0x30,0xB0,0xB0,0xE0,0x00,0x00,0x00,0x03,0x03,0x03,0x01,0x01,0x01,0x01,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const uint8_t PROGMEM lizBmp[] = { 0x00,0xC0,0x3F,0x00,0x00,0x00,0x00,0x80,0x30,0x30,0x00,0x80,0x80,0x80,0x00,0x04,0x0B,0x88,0x44,0x24,0x24,0x02,0x01,0x00,0x00,0x01,0x04,0x86,0x49,0x30,0x00,0x03,0x04,0x08,0x08,0x08,0x08,0x08,0x04,0x04,0x02,0x01,0x00,0x00,0x00 };

void drawName(int16_t y) {
  drawImg(16, y, glV, 10, 13);
  drawImg(27, y, glI, 2, 13);
  drawImg(30, y, glP, 10, 13);
  drawImg(41, y, glE, 10, 13);
  drawImg(52, y, glR, 10, 13);
  drawImg(68, y, glN, 10, 13);
  drawImg(79, y, glO, 10, 13);
  drawImg(90, y, glV, 10, 13);
  drawImg(101, y, glA, 10, 13);
}

void title() {
  drawStars(true);
  drawName(0);
  a.drawBitmap(58, 14, zviperBmp, 66, 18, WHITE);
  a.setCursor(97, 36); a.print(F("by"));
  a.drawBitmap(112, 29, lizBmp, 15, 20, WHITE);
  centered(43, F("A: JUGAR"));
  centered(50, a.audio.enabled() ? F("SONIDO SI (^)") : F("SONIDO NO (^)"));
  a.setCursor(0, 57); a.print(F("RECORD ")); a.print(hi);
  if (a.justPressed(UP_BUTTON)) {
    if (a.audio.enabled()) { snd.noTone(); a.audio.off(); }
    else { a.audio.on(); snd.tone(880, 80); }
    a.audio.saveOnOff();
  }
  if (a.justPressed(A_BUTTON)) newGame();
}

void endScreen(const __FlashStringHelper *msg) {
  drawStars(true);
  a.setTextSize(2); centered(8, msg); a.setTextSize(1);
  a.setCursor(34, 32); a.print(F("PUNTOS ")); a.print(score);
  a.setCursor(34, 42); a.print(F("RECORD ")); a.print(hi);
  if (timer) timer--;
  else {
    centered(55, F("A: VOLVER"));
    if (a.justPressed(A_BUTTON)) st = TITLE;
  }
}

void setup() {
  a.begin();
  a.initRandomSeed();
  a.setFrameRate(30);
  if (EEPROM.read(EE) == 'A') EEPROM.get(EE + 1, hi);
  for (uint8_t i = 0; i < 14; i++) stars[i] = { (uint8_t)random(128), (uint8_t)random(FIELD_H) };
  snd.tones(titleSong);
}

void loop() {
  if (!a.nextFrame()) return;
  a.pollButtons();
  a.clear();
  switch (st) {
    case TITLE: title(); break;
    case INTRO:
      drawStars(true);
      a.setTextSize(2);
      centered(14, level == 1 ? F("NIEBLA") : level == 2 ? F("CUMBRES") : F("ENJAMBRE"));
      a.setTextSize(1);
      a.setCursor(46, 40); a.print(F("NIVEL ")); a.print(level);
      if (!--timer) st = PLAY;
      break;
    case PLAY:
      play();
      if (st == PLAY || st == PAUSE) drawGame();
      break;
    case PAUSE:
      drawGame();
      a.fillRect(40, 20, 48, 13, BLACK);
      a.drawRect(40, 20, 48, 13);
      centered(23, F("PAUSA"));
      if (a.justPressed(A_BUTTON)) st = PLAY;
      break;
    case OVER: endScreen(F("FIN")); break;
    case WIN:  endScreen(F("VICTORIA")); break;
  }
  a.display();
}
