// Viper Nova: juego de naves para Arduboy, por z-viper. Licencia MIT.
// Flechas: mover. A: disparar (mantener). B: usar el poder (mantener B: cambiarlo).
// Izquierda + derecha: pausa. En el titulo, ARRIBA activa o silencia el sonido.
#include <Arduboy2.h>
#include <ArduboyTones.h>
#include <EEPROM.h>

Arduboy2 a;
ArduboyTones snd(a.audio.enabled);

// ---------- dibujos: cada fila es un numero binario, 1 = pixel encendido ----------
const uint16_t PROGMEM eyeImg2[] = {   // el ojo parpadea
  0b000111000,
  0b011111110,
  0b111111111,
  0b110000001,
  0b111111111,
  0b011111110,
  0b000111000 };

const uint16_t PROGMEM mothImg2[] = {  // alas plegadas
  0b000000000,
  0b000110000,
  0b011111100,
  0b001111111,
  0b111111010,
  0b001111111,
  0b011111100,
  0b000110000,
  0b000000000 };

const uint16_t PROGMEM rockImg2[] = {  // la roca gira
  0b000111000,
  0b011111100,
  0b111011110,
  0b111111111,
  0b101111101,
  0b111101111,
  0b011111110,
  0b000111100 };

const uint16_t PROGMEM jellyImg2[] = {
  0b000111000,
  0b001111100,
  0b011111110,
  0b110111011,
  0b111111111,
  0b010101010,
  0b010101010 };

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
const uint16_t PROGMEM titleSong[] = {      // intro synthwave de z-viper by Liz (original)
  147,140, 0,40, 147,140, 0,40, 220,140, 0,40,     // bajo pulsante
  117,140, 0,40, 117,140, 0,40, 175,140, 0,40,
  131,140, 0,40, 131,140, 0,40, 196,140, 0,40,
  440,360, 0,60, 523,180, 494,180, 349,300,        // linea principal
  294,90, 349,90, 440,90, 587,90, 294,90, 349,90, 440,90, 587,90,  // brillo
  523,350,
  0,60, 147,120, 0,40, 147,120, 440,650,           // cierre
TONES_END };
const uint16_t PROGMEM levelSong[] = { 330,90, 415,90, 554,90, 659,200, TONES_END };
const uint16_t PROGMEM bossSong[]  = { 147,150, 0,50, 147,150, 0,50, 156,150, 139,300, TONES_END };
const uint16_t PROGMEM overSong[]  = { 392,180, 311,180, 262,180, 196,450, TONES_END };
const uint16_t PROGMEM winSong[]   = { 523,100, 659,100, 784,100, 659,100, 880,100, 1047,400, TONES_END };

const char n1[] PROGMEM = "NIEBLA", n2[] PROGMEM = "CUMBRES", n3[] PROGMEM = "ENJAMBRE", n4[] PROGMEM = "CAVERNA",
  n5[] PROGMEM = "MAREA", n6[] PROGMEM = "CHATARRA", n7[] PROGMEM = "TUNEL", n8[] PROGMEM = "NUCLEO",
  n9[] PROGMEM = "ARRECIFE", n10[] PROGMEM = "ABISMO", n11[] PROGMEM = "TORMENTA", n12[] PROGMEM = "CORONA";
const char *const levelNames[] PROGMEM = { n1, n2, n3, n4, n5, n6, n7, n8, n9, n10, n11, n12 };

// ---------- estado ----------
const uint8_t MAXS = 16, MAXF = 6, MAXE = 8, MAXX = 7;
const uint8_t FIELD_H = 55;            // abajo va la barra de estado
const uint8_t LEVELS = 12;
const int EE = EEPROM_STORAGE_SPACE_START + 100;

// ---------- enemigos extra ----------
const uint16_t PROGMEM dartImg[] = {   // dardo: rapido y recto
  0b000000111,
  0b000111100,
  0b111111111,
  0b000111100,
  0b000000111 };

const uint16_t PROGMEM jellyImg[] = {  // medusa: sube y baja
  0b001111100,
  0b011111110,
  0b110111011,
  0b111111111,
  0b010101010,
  0b100100100,
  0b010010010 };

const uint16_t PROGMEM heartImg[] = {  // corazon: una vida
  0b0110110,
  0b1111111,
  0b1111111,
  0b0111110,
  0b0011100,
  0b0001000 };

// ---------- niveles ----------
// terreno: 0 nada, 1 cerros, 2 estalactitas, 3 olas, 4 tunel
// enemigos (suma): 1 ojo, 2 polilla, 4 roca, 8 dardo, 16 medusa
struct Level { uint8_t terrain, foes, spawn, kills, boss, hp; };
const Level PROGMEM levels[LEVELS] = {
  { 0,  5, 38, 12, 0, 24 },   // 1 NIEBLA
  { 1,  3, 36, 14, 1, 32 },   // 2 CUMBRES
  { 0,  7, 30, 16, 2, 40 },   // 3 ENJAMBRE
  { 2, 21, 34, 16, 3, 48 },   // 4 CAVERNA
  { 3, 25, 30, 18, 4, 55 },   // 5 MAREA
  { 0, 14, 24, 20, 1, 65 },   // 6 CHATARRA
  { 4, 25, 32, 18, 3, 70 },   // 7 TUNEL
  { 0, 31, 22, 22, 5, 90 },   // 8 NUCLEO
  { 3, 27, 26, 22, 3, 100 },  // 9 ARRECIFE
  { 2, 31, 28, 22, 4, 110 },  // 10 ABISMO
  { 0, 31, 18, 26, 2, 120 },  // 11 TORMENTA
  { 4, 31, 26, 26, 5, 150 } };// 12 CORONA

struct Shot  { int16_t x, y; int8_t vy; uint8_t dmg, kind; bool on; };   // 0 bala, 1 laser, 2 misil
struct Fx    { int16_t x, y; uint16_t points; uint8_t t; };               // explosion y puntos flotantes
struct Foe   { int16_t x; int8_t y0; uint8_t type, t, hp; bool on; };
struct EShot { int16_t x, y; int8_t vx, vy; bool on; };
struct Star  { uint8_t x, y; };

Shot ps[MAXS];
Foe fo[MAXF];
EShot es[MAXE];
Fx fx[MAXX];
Star stars[14];

enum State { TITLE, INTRO, PLAY, PAUSE, OVER, WIN, CLEAR, LAUNCH, SIGN };
State st = SIGN;                        // al encender se escribe la firma

Level cur;                              // datos del nivel actual
int16_t px, py, bx, by, itemX, itemY;
int8_t lives, rockets, bdir;
uint8_t level, savedLevel = 1, kills, drops, inv, fireCd, spawnCd, bcd, bstep, timer, itemType, weapon, power, bombT, clearT;
uint8_t special, beamT, freezeT, holdB, ledLevel = 1;
uint16_t charge;
bool shield, bossOn, itemOn, heartDone;
uint16_t score, hi, scroll_, shown, bonus, bhp, bmax;
int8_t tilt;                             // inclinacion de la nave

// ---------- utilidades ----------
void drawImg(int16_t x, int16_t y, const uint16_t *rows, uint8_t w, uint8_t h) {
  for (uint8_t r = 0; r < h; r++) {
    uint16_t bits = pgm_read_word(rows + r);
    for (uint8_t c = 0; c < w; c++)
      if (bits & (1U << (w - 1 - c))) a.drawPixel(x + c, y + r);
  }
}

bool hit(int16_t ax, int16_t ay, uint8_t aw, uint8_t ah, int16_t cx, int16_t cy, uint8_t cw, uint8_t ch) {
  return ax < cx + cw && cx < ax + aw && ay < cy + ch && cy < ay + ah;
}

uint8_t tri(uint16_t v, uint8_t top) {  // onda triangular 0..top
  uint16_t m = v % (2 * top);
  return m > top ? 2 * top - m : m;
}

uint8_t floorH(uint8_t x) {
  uint16_t w = x + scroll_;
  if (cur.terrain == 1) return 1 + tri(w / 3, 7) + tri(w, 3);
  if (cur.terrain == 3) return 2 + tri(w / 2, 9);
  if (cur.terrain == 4) return 2 + tri(w / 4, 6);
  return 0;
}

uint8_t ceilH(uint8_t x) {
  uint16_t w = x + scroll_;
  if (cur.terrain == 2) return 1 + tri(w / 3, 6) + tri(w, 3);
  if (cur.terrain == 4) return 2 + tri((w + 40) / 4, 6);
  return 0;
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
  saveHi();
  memcpy_P(&cur, &levels[level - 1], sizeof(cur));
  if (level != savedLevel) {            // recuerda en que nivel vas, aunque apagues
    savedLevel = level;
    EEPROM.update(EE + 3, 'L');
    EEPROM.update(EE + 4, savedLevel);
  }
  memset(ps, 0, sizeof(ps));
  memset(fo, 0, sizeof(fo));
  memset(es, 0, sizeof(es));
  memset(fx, 0, sizeof(fx));
  bombT = 0; beamT = 0; freezeT = 0; holdB = 0;
  px = 4; py = 22;
  kills = 0; bossOn = false; itemOn = false; heartDone = false;
  inv = 45; fireCd = 6; spawnCd = 20;
  timer = 60; st = INTRO;
  snd.tones(levelSong);
}

void newGame(uint8_t from) {
  level = from; lives = 3; rockets = 3; score = 0; shown = 0; drops = 0; weapon = 0; power = 1; shield = false; special = 0; charge = 0;
  startLevel();
}

void hurt() {
  if (inv) return;
  inv = 60;
  if (shield) { shield = false; snd.tone(220, 120); return; }
  if (power > 1) power--;
  snd.tone(130, 250);
  if (--lives <= 0) { saveHi(); timer = 30; st = OVER; snd.tones(overSong); }
}

void addShot(int8_t dy, int8_t vy, uint8_t dmg, uint8_t kind) {
  for (uint8_t i = 0; i < MAXS; i++) if (!ps[i].on) {
    ps[i] = { (int16_t)(px + 12), (int16_t)(py + dy), vy, dmg, kind, true };
    return;
  }
}

void addFx(int16_t x, int16_t y, uint16_t points) {
  uint8_t pick = 0;
  for (uint8_t i = 0; i < MAXX; i++) { if (!fx[i].t) { pick = i; break; } if (fx[i].t < fx[pick].t) pick = i; }
  fx[pick] = { x, y, points, 22 };
}

// armas: 0 V (abanico), 1 L (laser que atraviesa), 2 H (misiles que persiguen). Nivel 1 a 3.
void fireWeapon() {
  if (weapon == 0) {
    fireCd = 6;
    addShot(4, 0, 1, 0);
    if (power > 1) { addShot(2, -1, 1, 0); addShot(6, 1, 1, 0); }
    if (power > 2) { addShot(1, -2, 1, 0); addShot(7, 2, 1, 0); }
    beep(880, 12);
  } else if (weapon == 1) {
    fireCd = 10 - power;
    addShot(3, 0, power, 1);
    beep(1320, 25);
  } else {
    fireCd = 7;
    addShot(4, 0, 1, 0);
    static uint8_t turn;
    if (++turn & 1) for (uint8_t i = 0; i < power; i++) addShot(i == 1 ? 8 : 0, i == 1 ? 2 : (i == 2 ? 0 : -2), 2, 2);
    beep(660, 18);
  }
}

void enemyShot(int16_t x, int16_t y, int8_t vx, int8_t vy) {
  for (uint8_t i = 0; i < MAXE; i++) if (!es[i].on) { es[i] = { x, y, vx, vy, true }; return; }
}

void addFoe(uint8_t type, int16_t x, int8_t y) {
  for (uint8_t i = 0; i < MAXF; i++) if (!fo[i].on) {
    fo[i] = { x, y, type, 0, (uint8_t)(type == 2 ? 3 : type == 4 ? 2 : 1), true };
    return;
  }
}

int16_t foeY(const Foe &f) {
  if (f.type == 0) return f.y0 + tri(f.t / 2, 14) - 7;   // el ojo ondula
  if (f.type == 4) return f.y0 + tri(f.t, 24) - 12;      // la medusa sube y baja
  return f.y0;
}

void damageFoe(Foe &f, uint8_t dmg) {
  if (f.hp > dmg) { f.hp -= dmg; beep(300, 20); return; }
  f.on = false;
  uint16_t points = (5 + 5 * f.type) * level;
  score += points;
  addFx(f.x + 4, foeY(f) + 3, points);
  if (kills < cur.kills) kills++;
  snd.tone(180, 30, 110, 50);
  if (++drops >= 4 && !itemOn) {
    drops = 0; itemOn = true; itemX = f.x; itemY = constrain(foeY(f), 12, 30);
    itemType = random(8);
  }
}

void bossDown() {
  bossOn = false; score += 100 * level;
  addFx(bx + 11, by + 11, 100 * level);
  addFx(bx + 2, by + 4, 0);
  addFx(bx + 18, by + 18, 0);
  memset(es, 0, sizeof(es));
  memset(ps, 0, sizeof(ps));
  bonus = 50 * level + 20 * lives + 30 * rockets;
  score += bonus;
  rockets = min(rockets + 1, 5);
  lives = min(lives + 1, 5);
  clearT = 120; st = CLEAR;
  snd.tones(winSong);
}

void damageBoss(uint8_t dmg) {
  if (bhp > dmg) { bhp -= dmg; return; }
  bossDown();
}

void dropBomb() {
  rockets--; bombT = 24;
  memset(es, 0, sizeof(es));
  snd.tone(90, 120, 60, 250);
  for (uint8_t i = 0; i < MAXF; i++) if (fo[i].on) damageFoe(fo[i], 5);
  if (bossOn) damageBoss(10);
}

void useSpecial() {
  if (!rockets || bombT || beamT || freezeT) return;
  if (special == 0) dropBomb();
  else if (special == 1) { rockets--; beamT = 45; snd.tone(220, 80, 440, 300); }
  else { rockets--; freezeT = 90; snd.tone(1000, 80, 500, 160); }
}

// B corto: usar el poder. B mantenido: cambiar de poder.
void updateSpecial() {
  if (a.pressed(B_BUTTON)) {
    if (holdB < 255) holdB++;
    if (holdB == 18) { special = (special + 1) % 3; snd.tone(700, 40, 950, 60); }
  } else {
    if (holdB && holdB < 18) useSpecial();
    holdB = 0;
  }
  if (rockets < 5 && ++charge >= 450) { charge = 0; rockets++; snd.tone(520, 50, 780, 60); }  // recarga cada 15 s
  if (freezeT) freezeT--;
  if (!beamT) return;
  beamT--;
  if (beamT % 5) return;
  for (uint8_t i = 0; i < MAXF; i++)
    if (fo[i].on && fo[i].x > px && hit(px, py - 2, 128, 12, fo[i].x, foeY(fo[i]), 9, 8)) damageFoe(fo[i], 2);
  for (uint8_t i = 0; i < MAXE; i++)
    if (es[i].on && es[i].x > px && es[i].y > py - 4 && es[i].y < py + 12) es[i].on = false;
  if (bossOn && st == PLAY && hit(px + 12, py - 2, 128, 12, bx, by, 22, 22)) damageBoss(3);
}

void updateItem() {
  if (!heartDone && !itemOn && kills >= cur.kills / 2) {   // un corazon seguro en cada nivel
    heartDone = true; itemOn = true; itemType = 5; itemX = 127; itemY = random(10, 34);
  }
  if (!itemOn) return;
  if (a.everyXFrames(2)) itemX--;
  if (itemX < -9) itemOn = false;
  if (!hit(px, py, 12, 8, itemX, itemY, 9, 11)) return;
  itemOn = false;
  snd.tone(660, 60, 990, 90);
  if (itemType == 0) shield = true;
  else if (itemType <= 3) {               // V, L, H: la misma arma sube de nivel
    if (weapon == itemType - 1) power = min(power + 1, 3);
    else weapon = itemType - 1;
  }
  else if (itemType == 5) lives = min(lives + 1, 5);
  else {                                  // B bomba, R rayo, F freno: cambia el poder y suma una carga
    special = itemType == 4 ? 0 : itemType - 5;
    rockets = min(rockets + 1, 5);
  }
  score += 10; addFx(px + 6, py, 10);
}

// jefes: 0 ojo, 1 cristal, 2 colmena, 3 pulpo, 4 muralla, 5 nucleo (combina ataques)
void bossAttack(uint8_t kind) {
  if (kind == 0) {                        // dispara apuntando
    bcd = 28;
    enemyShot(bx, by + 10, -3, constrain((py - by - 6) / 14, -2, 2));
  } else if (kind == 1) {                 // abanico de tres
    bcd = 34;
    for (int8_t v = -1; v <= 1; v++) enemyShot(bx, by + 10, -2, v);
  } else if (kind == 2) {                 // suelta polillas y dispara
    bcd = 36;
    addFoe(1, bx, by + 6);
    enemyShot(bx, by + 10, -3, 0);
  } else if (kind == 3) {                 // dos tentaculos
    bcd = 24;
    enemyShot(bx, by + 2, -3, 0);
    enemyShot(bx, by + 19, -3, 0);
  } else {                                // muralla con un hueco
    bcd = 46;
    uint8_t gap = random(4);
    for (uint8_t i = 0; i < 4; i++) if (i != gap) enemyShot(bx, 6 + i * 13, -2, 0);
  }
}

void updateBoss() {
  if (bx > 100) { bx--; return; }
  if (cur.boss == 3) {                    // el pulpo te sigue
    if (a.everyXFrames(2)) by += (py - 7 > by) - (py - 7 < by);
  } else {
    if (a.everyXFrames(cur.boss == 2 || cur.boss == 5 ? 1 : 2)) by += bdir;
    if (by <= 1) bdir = 1;
    if (by >= (cur.terrain ? 22 : FIELD_H - 22)) bdir = -1;
  }
  if (--bcd) return;
  bossAttack(cur.boss == 5 ? bstep++ % 5 : cur.boss);
  beep(110, 40);
}

void drawBoss() {
  int16_t cx = bx + 11, cy = by + 11;
  uint8_t o = tri(a.frameCount / 3, 4);
  switch (cur.boss) {
    case 0:                               // gran ojo
      a.fillCircle(cx, cy, 10);
      a.fillCircle(cx - 3, cy, 5, BLACK);
      a.fillCircle(cx - 4, cy + constrain((py - by - 6) / 12, -2, 2), 2);
      break;
    case 1:                               // cristal
      a.fillTriangle(bx, cy, cx, by, cx, by + 21);
      a.fillTriangle(bx + 21, cy, cx, by, cx, by + 21);
      a.fillTriangle(bx + 6, cy, cx, by + 6, cx, by + 16, BLACK);
      break;
    case 2:                               // colmena
      a.fillRoundRect(bx, by, 22, 22, 6);
      for (uint8_t i = 0; i < 3; i++) a.fillCircle(bx + 6 + (i & 1) * 9, by + 5 + i * 6, 2, BLACK);
      a.drawFastHLine(bx - 4 - o, by + 4, 4 + o);
      a.drawFastHLine(bx - 4 - o, by + 17, 4 + o);
      break;
    case 3:                               // pulpo
      a.fillCircle(cx, by + 8, 8);
      a.fillRect(cx - 5, by + 6, 3, 3, BLACK);
      for (uint8_t i = 0; i < 4; i++)
        a.drawLine(cx - 6 + i * 4, by + 14, cx - 8 + i * 4 + o, by + 21);
      break;
    case 4:                               // muralla
      a.drawRect(bx, by, 22, 22);
      for (uint8_t i = 0; i < 4; i++) a.fillRect(bx + 3, by + 2 + i * 5, 16, 3);
      a.drawFastVLine(bx + 8 + o, by, 22, BLACK);
      break;
    default:                              // nucleo
      a.drawCircle(cx, cy, 11);
      a.drawCircle(cx, cy, 7);
      a.fillCircle(cx, cy, 2 + o / 2);
      a.drawLine(bx + o, by, bx + 21 - o, by + 21);
      a.drawLine(bx + 21 - o, by, bx + o, by + 21);
  }
  for (uint8_t i = 0; i < 3; i++) {       // satelites que orbitan
    uint8_t p = a.frameCount + i * 21;
    int8_t ox = (int8_t)tri(p, 32) - 16, oy = (int8_t)tri(p + 16, 32) - 16;
    a.fillRect(cx + ox - 1, cy + oy - 1, 3, 3);
    a.drawPixel(cx + ox, cy + oy, BLACK);
  }
  if (bhp < bmax / 2)                     // danado: echa chispas
    for (uint8_t i = 0; i < 4; i++) a.drawPixel(bx + random(22), by + random(22));
  a.drawRect(82, 0, 46, 4);
  a.fillRect(84, 1, (uint16_t)bhp * 42 / bmax, 2);        // vida del jefe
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
  int8_t aim = a.pressed(UP_BUTTON) ? -6 : a.pressed(DOWN_BUTTON) ? 6 : 0;
  tilt += (aim > tilt) * 2 - (aim < tilt) * 2;          // entra y sale del giro de a poco

  if (fireCd) fireCd--;
  if (a.pressed(A_BUTTON) && !fireCd) fireWeapon();
  updateSpecial();
  if (st != PLAY) return;
  if (bombT) bombT--;
  if (inv) inv--;

  // aparicion de enemigos y del jefe
  if (!bossOn && kills >= cur.kills) {
    bossOn = true; bx = 128; by = 12; bdir = 1; bcd = 40; bstep = 0;
    bmax = bhp = (uint16_t)cur.hp * 5 / 2;
    snd.tones(bossSong);
  }
  if (!bossOn && !freezeT && !spawnCd--) {
    uint8_t type;
    do { type = random(5); } while (!(cur.foes & (1 << type)));
    addFoe(type, 128, cur.terrain ? random(14, 30) : random(8, 40));
    spawnCd = cur.spawn;
  }

  // disparos propios
  for (uint8_t i = 0; i < MAXS; i++) if (ps[i].on) {
    Shot &s = ps[i];
    s.x += s.kind == 1 ? 7 : s.kind == 2 ? 3 : 5;
    if (s.kind == 2 && a.everyXFrames(3)) {          // el misil busca un objetivo
      int16_t ty = s.y;
      if (bossOn) ty = by + 11;
      for (uint8_t j = 0; j < MAXF; j++) if (fo[j].on && fo[j].x > s.x) { ty = foeY(fo[j]) + 3; break; }
      s.vy = constrain(ty - s.y, -2, 2);
    }
    s.y += s.vy;
    if (s.x > 128 || s.y < 0 || s.y >= FIELD_H) { s.on = false; continue; }
    uint8_t len = s.kind == 1 ? 6 + 4 * power : 4;
    for (uint8_t j = 0; j < MAXF && s.on; j++)
      if (fo[j].on && hit(s.x, s.y, len, 3, fo[j].x, foeY(fo[j]), 9, 8)) {
        damageFoe(fo[j], s.dmg);
        if (s.kind != 1) s.on = false;
      }
    if (s.on && bossOn && hit(s.x, s.y, len, 3, bx, by, 22, 22)) {
      s.on = false;
      beep(240, 15);
      damageBoss(s.dmg);
      if (st != PLAY) return;
    }
  }

  // enemigos
  for (uint8_t i = 0; i < MAXF; i++) if (fo[i].on) {
    Foe &f = fo[i];
    if (!freezeT) {
    f.t++;
    f.x -= (f.type == 3) ? 3 : (f.type == 1) ? 2 : 1;
    if (f.type == 1 && (f.t & 3) == 0) f.y0 += (py > f.y0) - (py < f.y0);  // la polilla te persigue
    if (f.x < -9) { f.on = false; continue; }
    if (f.type == 0 && level > 1 && f.t == 40) enemyShot(f.x, foeY(f) + 3, -3, 0);
    }
    if (hit(px + 1, py + 1, 10, 6, f.x + 1, foeY(f) + 1, 7, f.type == 3 ? 3 : 5)) { f.on = false; hurt(); }
  }

  if (bossOn) {
    if (!freezeT) updateBoss();
    if (hit(px, py + 1, 12, 6, bx + 2, by + 2, 18, 18)) hurt();
  }

  for (uint8_t i = 0; i < MAXE; i++) if (es[i].on) {
    EShot &e = es[i];
    if (!freezeT) { e.x += e.vx; e.y += e.vy; }
    if (e.x < -3 || e.y < 0 || e.y >= FIELD_H) e.on = false;
    else if (hit(px + 1, py + 1, 10, 6, e.x, e.y, 3, 3)) { e.on = false; hurt(); }
  }

  updateItem();
  uint8_t low = floorH(px + 6), high = ceilH(px + 6);
  if (py + 7 > FIELD_H - low) { hurt(); py = max(0, py - 6); }
  if (py + 1 < high)          { hurt(); py = min(FIELD_H - 8, py + 6); }
}

// ---------- dibujo ----------
void drawStars(bool move) {
  for (uint8_t i = 0; i < 14; i++) {
    if (move && a.everyXFrames(i & 1 ? 2 : 4)) stars[i].x = stars[i].x ? stars[i].x - 1 : 127;
    a.drawPixel(stars[i].x, stars[i].y);
  }
}

void drawFx() {
  for (uint8_t i = 0; i < MAXX; i++) if (fx[i].t) {
    Fx &e = fx[i];
    uint8_t age = 22 - e.t;
    if (age < 9) {                        // chispas en ocho direcciones
      uint8_t r = 2 + age, d = r * 2 / 3;
      a.drawPixel(e.x + r, e.y); a.drawPixel(e.x - r, e.y); a.drawPixel(e.x, e.y + r); a.drawPixel(e.x, e.y - r);
      a.drawPixel(e.x + d, e.y + d); a.drawPixel(e.x - d, e.y + d); a.drawPixel(e.x + d, e.y - d); a.drawPixel(e.x - d, e.y - d);
      if (age < 4) a.fillCircle(e.x, e.y, 5 - age);
      else a.drawCircle(e.x, e.y, age);
      a.drawPixel(e.x + age, e.y - r / 2); a.drawPixel(e.x - r / 2, e.y + age);
    }
    if (e.points) { a.setCursor(e.x - 8, e.y - 4 - age / 2); a.print(e.points); }
    e.t--;
  }
}

void drawHud() {
  if (shown < score) shown += (score - shown + 7) / 8;
  a.fillRect(0, FIELD_H, 128, 9, BLACK);
  a.drawFastHLine(0, FIELD_H, 128);
  a.setCursor(0, 57);   a.print(shown);
  drawImg(39, 57, heartImg, 7, 6); a.setCursor(48, 57); a.print(lives);
  a.setCursor(60, 57);  a.print((char)pgm_read_byte(PSTR("BRF") + special)); a.print(rockets);
  if (rockets < 5) a.drawFastHLine(60, 56, charge / 40);
  a.setCursor(82, 57);  a.print((char)pgm_read_byte(PSTR("VLH") + weapon)); a.print(power);
  a.setCursor(110, 57); a.print(F("N")); a.print(level);
}

// nivel superado: la nave sale disparada y se cuenta el bono
void stageClear() {
  uint8_t age = 120 - clearT;
  for (uint8_t i = 0; i < 14; i++) {
    stars[i].x = (stars[i].x + 126 - age / 16) % 128;
    a.drawFastHLine(stars[i].x, stars[i].y, 1 + age / 12);
  }
  if (age > 40 && px < 140) px += 1 + (age - 40) / 10;
  if (px < 128) { drawShip(px, py); a.drawFastHLine(px - 16 - (age & 3), py + 4, 10); }
  drawFx();
  if (age > 24) {
    a.setCursor(40, 6); a.print(F("NIVEL ")); a.print(level);
    a.setTextSize(2); a.setCursor(16, 18); a.print(F("SUPERADO")); a.setTextSize(1);
    a.setCursor(34, 40); a.print(F("BONO ")); a.print(age < 74 ? (uint16_t)(age - 24) * bonus / 50 : bonus);
  }
  drawHud();
  if (!--clearT) {
    if (level == LEVELS) { saveHi(); timer = 30; st = WIN; }
    else { level++; startLevel(); }
  }
}

// nave: el fuselaje no cambia; al subir se ve el ala de abajo y al bajar la de arriba
const uint16_t PROGMEM shipImg[] = {
  0b0000000000000000,
  0b0110000000000000,
  0b0111000000000000,
  0b0011110111100000,
  0b1111111111001100,
  0b1111111111111111,
  0b1111111111100000,
  0b0001111110000000,
  0b0001111000000000,
  0b0001100000000000,
  0b0000000000000000 };
const uint16_t PROGMEM shipUpImg[] = {
  0b0000000000000000,
  0b0000000000000000,
  0b0110000000000000,
  0b0011110111100000,
  0b1111111111001100,
  0b1111111111111111,
  0b1111111111100000,
  0b0001111111100000,
  0b0011000110000000,
  0b0011111110000000,
  0b0011110000000000 };
const uint16_t PROGMEM shipDownImg[] = {
  0b0011110000000000,
  0b0011111110000000,
  0b0011000110000000,
  0b0011110111100000,
  0b1111111111001100,
  0b1111111111111111,
  0b1111111111100000,
  0b0001110000000000,
  0b0000000000000000,
  0b0000000000000000,
  0b0000000000000000 };

void drawShip(int16_t x, int16_t y) {
  const uint16_t *pose = tilt <= -3 ? shipUpImg : tilt >= 3 ? shipDownImg : shipImg;
  drawImg(x - 3, y - 1, pose, 16, 11);
  uint8_t f = a.frameCount % 3;         // llama del propulsor
  a.drawFastHLine(x - 6 - f, y + 3, 2 + f);
  a.drawFastHLine(x - 6 - f, y + 5, 2 + f);
  a.drawFastHLine(x - 7 + f, y + 4, 4);
}

// fondo en capas: planeta con anillo lejano y siluetas punteadas
void drawBackdrop() {
  int16_t x = 150 - (int16_t)((scroll_ / 8) % 210);
  uint8_t y = 16 + (level & 1) * 12;
  a.drawCircle(x, y, 9);
  a.drawLine(x - 15, y + 5, x + 15, y - 5);
  for (int8_t dy = -6; dy <= 6; dy += 3) a.drawPixel(x + 4, y + dy);
  if (!(cur.terrain == 2 || cur.terrain == 4))
    for (uint8_t i = 0; i < 128; i += 3) {
      uint8_t h = 3 + tri((i + scroll_ / 4) / 2, 8) + tri(i + scroll_ / 4, 4);
      a.drawPixel(i, FIELD_H - h);
      if (!(i % 9)) a.drawPixel(i + 1, FIELD_H - h / 2);
    }
}

void drawGame() {
  drawStars(st == PLAY);
  drawBackdrop();
  if (cur.terrain) for (uint8_t x = 0; x < 128; x++) {
    uint8_t low = floorH(x), high = ceilH(x);
    if (low) a.drawFastVLine(x, FIELD_H - low, low);
    if (high) a.drawFastVLine(x, 0, high);
  }
  if (!inv || (inv & 4)) drawShip(px, py);
  if (shield) {                           // escudo: puntos que giran y pulso
    static const int8_t ring[16][2] PROGMEM = { {10,0},{9,4},{7,7},{4,9},{0,10},{-4,9},{-7,7},{-9,4},{-10,0},{-9,-4},{-7,-7},{-4,-9},{0,-10},{4,-9},{7,-7},{9,-4} };
    for (uint8_t i = 0; i < 16; i++) if ((i + a.frameCount / 2) % 4 < 2)
      a.drawPixel(px + 6 + (int8_t)pgm_read_byte(&ring[i][0]), py + 4 + (int8_t)pgm_read_byte(&ring[i][1]));
    a.drawCircle(px + 6, py + 4, 7 + ((a.frameCount / 8) & 1));
  }
  for (uint8_t i = 0; i < MAXS; i++) if (ps[i].on) {
    Shot &s = ps[i];
    if (s.kind == 1) {                    // laser
      a.fillRect(s.x, s.y, 6 + 4 * power, power > 2 ? 3 : 2);
      a.drawPixel(s.x + 7 + 4 * power, s.y + (a.frameCount & 1));
    } else if (s.kind == 2) {             // misil con estela
      a.fillRect(s.x, s.y, 3, 2);
      a.drawPixel(s.x - 2 - (a.frameCount & 1), s.y - s.vy);
    } else a.drawFastHLine(s.x, s.y, 3);
  }
  for (uint8_t i = 0; i < MAXF; i++) if (fo[i].on) {
    Foe &f = fo[i];
    int16_t y = foeY(f);
    bool alt = f.t & 8;
    if (f.type == 0)      drawImg(f.x, y, (f.t % 64) > 56 ? eyeImg2 : eyeImg, 9, 7);
    else if (f.type == 1) drawImg(f.x, y, (f.t & 4) ? mothImg2 : mothImg, 9, 9);
    else if (f.type == 2) drawImg(f.x, y, alt ? rockImg2 : rockImg, 9, 8);
    else if (f.type == 3) { drawImg(f.x, y, dartImg, 9, 5); a.drawFastHLine(f.x + 10, y + 2, 2 + (f.t & 3)); }
    else                  drawImg(f.x, y, alt ? jellyImg2 : jellyImg, 9, 7);
  }
  for (uint8_t i = 0; i < MAXE; i++) if (es[i].on) a.fillRect(es[i].x, es[i].y, 2, 2);
  if (bossOn) drawBoss();
  if (itemOn) {
    a.fillRect(itemX, itemY, 9, 11, BLACK);
    a.drawRoundRect(itemX, itemY, 9, 11, 2);
    if (itemType == 5) drawImg(itemX + 1, itemY + 3, heartImg, 7, 6);   // vida
    else a.drawChar(itemX + 2, itemY + 2, pgm_read_byte(PSTR("EVLHB1RF") + itemType), WHITE, BLACK, 1);   // escudo, armas, bomba
  }
  if (beamT) {
    uint8_t w = 2 + (a.frameCount & 1) * 2 + (beamT > 8 ? 2 : 0);
    a.fillRect(px + 13, py + 4 - w / 2, 115 - px, w);
    a.drawCircle(px + 14, py + 4, 3 + (a.frameCount % 3));
    for (uint8_t x = px + 18; x < 128; x += 9) a.drawPixel(x + (a.frameCount % 7), py + ((x + a.frameCount) & 1 ? -1 : 9));
  }
  if (freezeT && (freezeT > 24 || (freezeT & 4))) {       // marco punteado mientras el tiempo esta frenado
    for (uint8_t x = 0; x < 128; x += 4) { a.drawPixel(x, 0); a.drawPixel(x + 2, FIELD_H - 1); }
    for (uint8_t y = 0; y < FIELD_H; y += 4) { a.drawPixel(0, y); a.drawPixel(127, y); }
  }
  drawFx();
  if (bombT) {                            // onda de la bomba
    uint8_t r = (24 - bombT) * 5;
    a.drawCircle(px + 6, py + 4, r);
    if (r > 8) a.drawCircle(px + 6, py + 4, r - 8);
  }
  drawHud();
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

const uint8_t PROGMEM zviperBmp[] = { 0x00,0x00,0x00,0x80,0xC0,0xE0,0xE0,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xC0,0xC0,0xE0,0xC0,0x00,0x80,0xC0,0xE0,0xE0,0xC0,0xC0,0xE0,0xE0,0x03,0x03,0x00,0x80,0xC0,0xE0,0xF0,0xE0,0xC0,0x60,0x60,0xE0,0xE0,0x00,0x80,0x80,0xC0,0xE0,0xE0,0xE0,0x60,0x00,0x80,0xC0,0xC0,0xE0,0xF0,0xE0,0x00,0x00,0x00,0x00,0x00,0x01,0x81,0xC7,0xC7,0xC7,0xF6,0xFF,0x0F,0x01,0x03,0x03,0x03,0x03,0x03,0x03,0x01,0x04,0x1F,0x1F,0x0E,0x03,0x01,0x00,0x00,0x01,0x00,0x0F,0x0F,0x0F,0x06,0xC7,0xE3,0xF1,0xFE,0x1F,0x0F,0x1D,0x0C,0x0E,0x0F,0x07,0x03,0x03,0x07,0x0F,0x0B,0x0D,0x0C,0x06,0x06,0x03,0x01,0x00,0x0E,0x1F,0x1F,0x0C,0x0C,0x06,0x03,0x3C,0x36,0x3B,0x1D,0x0E,0x07,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0F,0x1F,0x0F,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const uint8_t PROGMEM lizBmp[] = { 0x00,0xC0,0x3F,0x00,0x00,0x00,0x00,0x80,0x30,0x30,0x00,0x80,0x80,0x80,0x00,0x04,0x0B,0x88,0x44,0x24,0x24,0x02,0x01,0x00,0x00,0x01,0x04,0x86,0x49,0x30,0x00,0x03,0x04,0x08,0x08,0x08,0x08,0x08,0x04,0x04,0x02,0x01,0x00,0x00,0x00 };

void drawName(int16_t y, int16_t open) {
  drawImg(16 - open, y, glV, 10, 13);
  drawImg(27 - open, y, glI, 2, 13);
  drawImg(30 - open, y, glP, 10, 13);
  drawImg(41 - open, y, glE, 10, 13);
  drawImg(52 - open, y, glR, 10, 13);
  drawImg(68 + open, y, glN, 10, 13);
  drawImg(79 + open, y, glO, 10, 13);
  drawImg(90 + open, y, glV, 10, 13);
  drawImg(101 + open, y, glA, 10, 13);
}

// nave en tres cuartos, con luz y sombra, y llama animada
const uint8_t PROGMEM ship3dBmp[] = { 0x00,0x00,0x00,0x00,0x30,0xE8,0x50,0xA0,0x40,0x86,0x0A,0x12,0x76,0x82,0x04,0x54,0x08,0x10,0x50,0x20,0x40,0x40,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xC0,0x40,0x40,0x43,0x46,0x3D,0x4A,0xED,0xFA,0xF4,0xF0,0xF9,0xFB,0xFA,0xFA,0xFF,0xFD,0xFD,0xBF,0xBE,0xBF,0xBC,0xBC,0xBC,0xBC,0xBC,0xB8,0xAC,0xB2,0xA6,0xD6,0xD2,0xD3,0xD6,0x56,0x64,0x78,0x58,0x60,0x60,0x60,0xE0,0xC0,0xC0,0xC0,0x80,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x07,0x04,0x04,0x04,0x04,0x08,0x07,0x00,0x03,0x05,0x89,0x51,0xB5,0x69,0x75,0xBD,0xEB,0x55,0xAD,0x5D,0xB5,0xDD,0x6D,0x55,0x2D,0x35,0x1D,0x15,0x0D,0x0D,0x05,0x15,0x19,0x19,0x15,0x13,0x15,0x0A,0x0A,0x0E,0x06,0x06,0x06,0x06,0x02,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0x06,0x06,0x06,0x07,0x06,0x05,0x06,0x06,0x07,0x03,0x01,0x01,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };

void drawBigShip(int16_t x, int16_t y) {
  a.drawBitmap(x, y, ship3dBmp, 54, 28, WHITE);
  uint8_t f = (a.frameCount % 4) * 2;
  a.drawFastHLine(x - 6 - f, y + 15, 7 + f);
  a.drawFastHLine(x - 9 + f / 2, y + 17, 11);
  a.drawFastHLine(x - 5 - f, y + 19, 6 + f);
  a.drawPixel(x + 33, y + 9 + (a.frameCount / 8 & 1));            // destello en la cabina
  if (a.frameCount & 8) a.drawPixel(x + 9, y + 3);                // luz de la deriva
}

uint8_t launchT, launchFrom;

void startLaunch(uint8_t from) {
  launchFrom = from; launchT = 0; st = LAUNCH;
  static const uint16_t PROGMEM rise[] = { 220,90, 294,90, 392,90, 523,90, 698,90, 0,60, 110,60, 220,60, 440,60, 880,60, 1760,250, TONES_END };
  snd.tones(rise);
}

// 1) los titulos se abren  2) la nave toma impulso  3) sale a toda velocidad
void launchScreen() {
  uint8_t t = ++launchT;
  uint8_t speed = t < 24 ? 1 : t < 40 ? 3 : 9;
  for (uint8_t i = 0; i < 14; i++) {
    stars[i].x = (stars[i].x + 128 - speed) % 128;
    a.drawFastHLine(stars[i].x, stars[i].y, speed * 2 - 1);
  }
  if (t < 30) {
    int16_t open = t * t / 6;
    drawName(-(t / 4), open);
    a.drawBitmap(60 + open, 14, zviperBmp, 62, 22, WHITE);
    a.drawBitmap(112 + open, 29 + t, lizBmp, 15, 20, WHITE);
  }
  int16_t x = 2, y = 13;
  if (t < 24) y = 13 + t / 4;
  else if (t < 40) {                      // impulso: retrocede y vibra
    x = 2 - (t - 24) / 4 + random(-1, 2); y = 19 + random(-1, 2);
    a.drawCircle(x + 2, y + 17, (t * 2) % 14);
  } else {                                // despegue
    uint8_t k = t - 40;
    x = -2 + k * k / 2; y = 19;
    for (uint8_t i = 0; i < 7; i++) {
      int16_t len = 20 + k * 5;
      a.drawFastHLine(x - len - random(12), y + 3 + i * 4, len);
    }
    if (k < 10) a.drawCircle(20, 31, k * 9);
    if (k == 12 || k == 14) a.fillRect(0, 0, 128, 64);   // destello
  }
  if (x < 140 && t != 52 && t != 54) drawBigShip(x, y);
  if (t >= 62) newGame(launchFrom);
}

void title() {
  drawStars(true);
  drawName(0, 0);
  drawBigShip(2, 13 + tri(a.frameCount / 8, 1));
  a.drawBitmap(60, 14, zviperBmp, 62, 22, WHITE);
  a.setCursor(97, 36); a.print(F("by"));
  a.drawBitmap(112, 29, lizBmp, 15, 20, WHITE);
  if (savedLevel > 1) { a.setCursor(16, 43); a.print(F("A:NUEVO B:NIV ")); a.print(savedLevel); }
  else centered(43, F("A: JUGAR"));
  centered(50, a.audio.enabled() ? F("SONIDO SI (^)") : F("SONIDO NO (^)"));
  a.setCursor(0, 57); a.print(F("RECORD ")); a.print(hi);
  a.setCursor(92, 57); a.print(F("LUZ ")); a.print(ledLevel);
  if (a.justPressed(DOWN_BUTTON)) { ledLevel = (ledLevel + 1) % 4; EEPROM.update(EE + 5, ledLevel); }
  if (a.justPressed(UP_BUTTON)) {
    if (a.audio.enabled()) { snd.noTone(); a.audio.off(); }
    else { a.audio.on(); snd.tone(880, 80); }
    a.audio.saveOnOff();
  }
  if (a.justPressed(A_BUTTON)) startLaunch(1);
  else if (a.justPressed(B_BUTTON) && savedLevel > 1) startLaunch(savedLevel);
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

// z-viper en Rage Italic, a pantalla completa
const uint8_t PROGMEM rageBigBmp[] = { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0x0F,0x1F,0x0E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xC0,0xE0,0x70,0xF8,0xFC,0xFE,0xFE,0x3C,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xC0,0xE0,0x70,0xF0,0xF8,0xF8,0xF8,0x30,0x00,0x00,0x80,0xC0,0xE0,0xF0,0x78,0x78,0x3C,0xBC,0xF8,0xE0,0xE0,0x70,0x78,0xF8,0xFC,0xFC,0xF8,0x00,0x00,0x00,0x00,0x00,0x80,0x80,0xC0,0xE0,0xF0,0xF8,0xFC,0xFE,0xFE,0xFC,0xC0,0xE0,0x70,0x30,0x38,0x1C,0x9C,0xFC,0xFC,0xFC,0x78,0x00,0x00,0x80,0xC0,0xC0,0xE0,0xE0,0xF0,0x78,0xBC,0xDC,0xEC,0x7C,0x7E,0x3C,0x1C,0x00,0x00,0x80,0x40,0xC0,0xE0,0xF0,0x70,0x38,0x3C,0xDE,0xFE,0xFE,0xFE,0x70,0x00,0x00,0x00,0x00,0x00,0x80,0x00,0x00,0x00,0x00,0x00,0x07,0x03,0x21,0x38,0x3F,0x3F,0x1F,0x1F,0x1C,0x1C,0x0C,0xFE,0xFE,0xFF,0x3F,0x06,0x00,0x06,0x07,0x07,0x07,0x0F,0x07,0x07,0x07,0x0F,0x0F,0x0F,0x07,0x03,0x01,0x01,0x00,0xFC,0xFF,0xFF,0xFF,0xF3,0x38,0x1C,0x0E,0x07,0x03,0x01,0x00,0x00,0x00,0x00,0x03,0x01,0x00,0x00,0x78,0xFF,0xFF,0xFF,0xF3,0x78,0x78,0x3C,0x1E,0x0E,0x07,0x03,0x03,0x81,0xE0,0xFC,0xFF,0xFF,0xFF,0xF7,0xF3,0xF9,0xF0,0xF0,0xF8,0x7C,0x7E,0x7F,0x3F,0x3F,0x1F,0x0E,0x07,0x07,0x03,0x1F,0x7F,0xFF,0xEF,0xE7,0xE3,0xE3,0xE1,0x70,0x78,0x78,0x3C,0x1E,0x0E,0x0F,0x04,0x02,0x01,0x00,0x00,0x30,0xFE,0xFF,0xFF,0xE7,0xE3,0xE0,0xF0,0x70,0x38,0x1C,0x1E,0x0F,0x07,0x00,0x00,0x00,0x00,0x00,0x80,0xC0,0xC0,0xE0,0xE0,0x70,0xF0,0xF0,0xF0,0xFC,0x7F,0xFF,0xF7,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xC0,0xF0,0x38,0xCE,0xFF,0xFF,0xFF,0x1F,0x03,0x00,0x00,0x01,0x01,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0xF0,0x78,0x1E,0x87,0x83,0xC1,0xE1,0xF0,0x7C,0x3E,0x0F,0x07,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3C,0xFF,0xFF,0xFC,0x7F,0x3F,0x0F,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x07,0x0F,0x0F,0x0F,0x07,0x03,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };

uint8_t signT;

void sparkle(int16_t x, int16_t y, uint8_t age) {   // destello en cruz que crece y se apaga
  uint8_t r = tri(age, 4);
  a.drawFastHLine(x - r, y, r * 2 + 1);
  a.drawFastVLine(x, y - r, r * 2 + 1);
}

// 1) la firma se escribe entre estrellas  2) la recorre un brillo  3) barrido en persianas
void signScreen() {
  const uint8_t done = 81;
  if (signT < 255) signT++;
  drawStars(true);
  uint8_t n = signT >= 66 ? 126 : (uint16_t)signT * 126 / 66;   // columnas ya escritas
  a.drawBitmap(1, 0, rageBigBmp, 126, 44, WHITE);
  if (n < 126) {
    a.fillRect(1 + n, 0, 126 - n, 44, BLACK);
    uint8_t ty = 22;                      // altura del lapiz: primer pixel escrito de la columna
    for (uint8_t p = 0; p < 6; p++) {
      uint8_t bits = pgm_read_byte(rageBigBmp + p * 126 + (n ? n - 1 : 0));
      if (bits) { ty = p * 8; while (!(bits & 1)) { bits >>= 1; ty++; } break; }
    }
    sparkle(1 + n, ty, signT);
    for (uint8_t i = 0; i < 4; i++) a.drawPixel(1 + n + random(-5, 6), ty + random(-5, 6));
  }
  if (signT > 66) { a.setCursor(92, 52); a.print(F("by")); }
  if (signT > 72) a.drawBitmap(109, 43, lizBmp, 15, 20, WHITE);
  if (signT > done && signT < done + 32) {             // brillo diagonal que recorre las letras
    int16_t pos = (signT - done) * 6 - 20;
    for (uint8_t k = 0; k < 2; k++) {
      int16_t x = pos + k * 5;
      a.drawLine(x + 20, 0, x - 12, 63, BLACK);
      a.drawLine(x + 21, 0, x - 11, 63, BLACK);
    }
    a.drawLine(pos + 23, 0, pos - 9, 63, WHITE);
    sparkle(pos + 12, 16, signT);
  }
  if (signT > done + 12) {                             // chispas que quedan titilando
    sparkle(124, 6, signT);
    sparkle(78, 49, signT + 3);
    sparkle(70, 58, signT + 6);
  }
  if (signT > done + 32) {                             // al terminar la animacion: el GitHub
    a.setCursor(0, 47); a.print(F("github.com"));
    a.setCursor(0, 56); a.print(F("/z-viper"));
  }
  if (signT > done + 80) {                             // barrido: persianas desde ambos lados
    uint8_t k = signT - done - 80;
    for (uint8_t row = 0; row < 8; row++) {
      int16_t w = (int16_t)k * 9 - row * 4;
      if (w <= 0) continue;
      if (w > 128) w = 128;
      bool right = row & 1;
      a.fillRect(right ? 128 - w : 0, row * 8, w, 8, BLACK);
      if (w < 128) a.drawFastVLine(right ? 127 - w : w, row * 8, 8);
    }
  }
  if (a.justPressed(A_BUTTON) || signT > done + 100) st = TITLE;
}

void led(uint8_t r, uint8_t g, uint8_t b) { a.setRGBled((r * ledLevel + 2) / 3, (g * ledLevel + 2) / 3, (b * ledLevel + 2) / 3); }

void rainbow(uint8_t step) {              // recorre los colores suavemente
  uint8_t h = step % 48, k = h % 16;
  if (h < 16) led(15 - k, k, 0);
  else if (h < 32) led(0, 15 - k, k);
  else led(k, 0, 15 - k);
}

void updateLed() {
  uint8_t breath = 2 + tri(a.frameCount / 2, 12);   // sube y baja lentamente
  if (st == PAUSE) led(2, 2, 2);
  else if (st == OVER) led(breath, 0, 0);
  else if (st != PLAY) rainbow(a.frameCount / 3);
  else if (inv > 45) led(20, 0, 0);                 // golpe: rojo
  else if (beamT) led(0, breath, breath);           // rayo: celeste
  else if (freezeT) led(0, 0, breath);              // freno: azul
  else if (bombT) led(bombT, bombT / 3, 0);         // bomba: naranja que se apaga
  else if (shield) led(0, breath / 2, breath);      // escudo: azul verdoso
  else if (bossOn) led(breath, 0, breath / 4);      // jefe: rojo que respira
  else if (weapon == 0) led(0, 6, 0);               // arma V: verde
  else if (weapon == 1) led(6, 0, 6);               // arma L: morado
  else led(8, 4, 0);                                // arma H: ambar
}

void setup() {
  a.beginDoFirst();                     // arranque sin el logo de Arduboy
  a.waitNoButtons();
  a.initRandomSeed();
  a.setFrameRate(30);
  if (EEPROM.read(EE) == 'A') EEPROM.get(EE + 1, hi);
  if (EEPROM.read(EE + 3) == 'L') savedLevel = constrain(EEPROM.read(EE + 4), 1, LEVELS);
  if (EEPROM.read(EE + 5) < 4) ledLevel = EEPROM.read(EE + 5);
  for (uint8_t i = 0; i < 14; i++) stars[i] = { (uint8_t)random(128), (uint8_t)random(FIELD_H) };
  snd.tones(titleSong);
}

void loop() {
  if (!a.nextFrame()) return;
  a.pollButtons();
  // si la pantalla se apago sola por un fallo electrico, se vuelve a encender
  if (a.everyXFrames(60)) {
    a.sendLCDCommand(0x8D); a.sendLCDCommand(0x14);   // bomba de carga
    a.sendLCDCommand(0x20); a.sendLCDCommand(0x00);   // modo de direccionamiento
    a.sendLCDCommand(0xAF);                           // pantalla encendida
  }
  static bool memError;
  if (st > SIGN) { memError = true; st = TITLE; }    // estado imposible: memoria danada
  a.clear();
  if (memError) { a.setCursor(0, 49); a.print(F("ERR")); }
  switch (st) {
    case TITLE: title(); break;
    case INTRO:
      drawStars(true);
      a.setTextSize(2);
      centered(14, (const __FlashStringHelper *)pgm_read_ptr(&levelNames[level - 1]));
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
    case CLEAR: stageClear(); break;
    case LAUNCH: launchScreen(); break;
    case SIGN: signScreen(); break;
    case OVER: endScreen(F("FIN")); break;
    case WIN:  endScreen(F("VICTORIA")); break;
  }
  updateLed();
  a.display();
}
