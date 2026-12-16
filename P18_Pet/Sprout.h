#pragma once
#include "Mono.h"

// “芽团”是一粒长出双叶的小种子。按键、动画与状态变化分别计时。
class Sprout {
  Mono screen;
  const uint8_t pins[4] = {32, 33, 25, 26};
  static constexpr uint8_t SPEAKER = 27;
  bool raw[4] = {}, held[4] = {}, muted = false;
  uint32_t changed[4] = {}, frameAt = 0, tickAt = 0, sceneAt = 0, hintAt = 0;
  enum Scene { Idle, Eating, Playing, Sleeping, Cheering } scene = Idle;
  int food = 76, joy = 70, energy = 82;
  const char *hint = "";

  bool pressed(int key, uint32_t now) {
    bool active = digitalRead(pins[key]) == LOW;
    if (active != raw[key]) {
      raw[key] = active;
      changed[key] = now;
    }
    if (active == held[key] || now - changed[key] < 24) return false;
    held[key] = active;
    return active;
  }

  void note(int hz) {
    if (!muted) tone(SPEAKER, hz, 95);
  }

  void enter(Scene next, uint32_t now, const char *message = "") {
    scene = next;
    sceneAt = hintAt = now;
    hint = message;
  }

  void change(int &stat, int step) {
    stat = constrain(stat + step, 0, 100);
  }

  // 星星在屏幕两侧之间往返，1.86 秒一个周期。
  int starX(uint32_t age) {
    return 122 - abs(116 - int((age / 8) % 232));
  }

  void act(int key, uint32_t now) {
    if (key == 3) {
      muted = !muted;
      if (muted) noTone(SPEAKER);
      else note(880);
      hint = muted ? "SOUND OFF" : "SOUND ON";
      hintAt = now;
      return;
    }
    if (key == 2) {
      enter(scene == Sleeping ? Idle : Sleeping, now);
      note(scene == Sleeping ? 330 : 660);
      return;
    }
    if (scene == Sleeping || scene == Eating || scene == Cheering) return;
    if (scene == Playing) {
      if (key != 1) return;
      bool hit = abs(starX(now - sceneAt) - 64) <= 12;
      change(energy, -7);
      change(food, -4);
      if (hit) change(joy, 22);
      enter(hit ? Cheering : Idle, now, hit ? "GREAT! JOY +22" : "MISSED - TRY AGAIN");
      note(hit ? 1175 : 247);
      return;
    }
    if (key == 0) {
      if (food >= 100) return enter(Idle, now, "ALREADY FULL");
      change(food, 18);
      enter(Eating, now, "CRUNCH!");
      note(784);
    } else if (key == 1) {
      if (food < 10) return enter(Idle, now, "1 FEED ME");
      if (energy < 10) return enter(Idle, now, "3 NEED SLEEP");
      enter(Playing, now);
      note(523);
    }
  }

  void meter(int x, const char *label, int value) {
    screen.text(x, 1, label);
    screen.box(x + 8, 1, 31, 7);
    screen.box(x + 9, 2, 29, 5, false);
    screen.box(x + 10, 3, (value * 27 + 50) / 100, 3);
  }

  void sparkle(int x, int y, int n) {
    screen.box(x - n, y, n * 2 + 1, 1);
    screen.box(x, y - n, 1, n * 2 + 1);
    screen.box(x - 1, y - 1, 3, 3);
  }

  void character(uint32_t now, uint32_t age) {
    bool asleep = scene == Sleeping;
    bool happy = scene == Cheering;
    int phase = (now / (asleep ? 300 : 125)) % 8;
    const int motion[] = {0, 0, 1, 2, 2, 2, 1, 0};
    int bob = motion[phase];
    int cx = 64, cy = asleep ? 40 - bob : 38 - bob;
    if (happy) cy -= 2 * motion[(age / 55) % 8];
    if (scene == Playing) cy = 41;
    int eyes = cy - 1;

    // 两只脚、圆润的种皮和倾斜摆动的小叶。
    for (int side : {-1, 1}) {
      int foot = cx + side * 8;
      screen.disc(foot, happy ? cy + 10 : 48, 3);
      screen.disc(cx + side * 5, cy, 11);
      screen.disc(cx + side * 13, cy + bob, 4);
    }
    screen.disc(cx, cy - 1, 12);
    screen.box(cx - 1, cy - 17, 3, 6);
    int leaf = cx + bob - 1;
    screen.disc(leaf - 4, cy - 17, 3);
    screen.box(leaf - 7, cy - 20, 3, 2);
    screen.disc(leaf + 4, cy - 18, 3);
    screen.box(leaf + 5, cy - 21, 3, 2);
    screen.pixel(leaf - 4, cy - 17, false);
    screen.pixel(leaf + 4, cy - 18, false);

    bool blink = now % 3300 < 135;
    for (int side : {-1, 1}) {
      int x = cx + side * 6;
      if (asleep || blink || happy) {
        screen.box(x - 2, eyes, 5, 1, false);
        screen.pixel(x - 2, eyes + (happy ? 1 : -1), false);
        screen.pixel(x + 2, eyes + (happy ? 1 : -1), false);
      } else {
        screen.box(x - 1, eyes - 2, 3, 5, false);
        screen.pixel(x, eyes - 1);
      }
      screen.box(cx + side * 10 - 1, cy + 2, 3, 1, false);
    }
    if (scene == Eating && (age / 150) % 2 == 0) {
      screen.disc(cx, cy + 4, 3, false);
    } else {
      screen.box(cx - 1, cy + 5, 3, 1, false);
      int dy = (food < 10 || energy < 10) && !asleep ? 1 : -1;
      for (int side : {-1, 1}) screen.pixel(cx + side * 2, cy + 5 + dy, false);
    }
  }

  void draw(uint32_t now) {
    uint32_t age = now - sceneAt;
    screen.clear();
    meter(1, "F", food);
    meter(44, "J", joy);
    meter(87, "E", energy);
    for (int x = 3; x < 128; x += 7) screen.box(x, 52, 3, 1);
    character(now, age);

    const char *status = muted ? "1 EAT 2 PLAY 3 NAP M" : "1 EAT 2 PLAY 3 NAP";
    if (scene == Playing) {
      screen.box(52, 19, 25, 1);
      screen.box(52, 11, 1, 8);
      screen.box(76, 11, 1, 8);
      sparkle(starX(age), 14, 3);
      status = "2 CATCH IN THE BOX";
    } else if (scene == Sleeping) {
      screen.text(87, 26, "Z");
      screen.text(98, 16 - (age / 320) % 4, "Z", 2);
      status = "3 WAKE UP";
    } else if (scene == Eating) {
      int x = 14 + int((age > 900 ? 900 : age) / 18);
      screen.disc(x, 41, 4);
      screen.disc(x, 41, 3, false);
      screen.box(x, 34, 2, 4);
    } else if (scene == Cheering) {
      for (int i = 0; i < 4; ++i)
        sparkle(15 + i * 32, 14 + (age / 34 + i * 11) % 33, 2 + i % 2);
    } else {
      sparkle(27, 29, 2);
      sparkle(101, 37, 3);
      if (food < 10) status = "1 HUNGRY";
      else if (energy < 10) status = "3 SLEEPY";
      else if (joy < 20) status = "2 LET US PLAY";
    }
    if (*hint && now - hintAt < 1400) status = hint;
    else hint = "";
    screen.text((128 - int(strlen(status)) * 6) / 2, 56, status);
    screen.flush();
  }

public:
  void begin() {
    for (uint8_t pin : pins) pinMode(pin, INPUT_PULLUP);
    pinMode(SPEAKER, OUTPUT);
    digitalWrite(SPEAKER, LOW);
    if (!screen.begin(0x3C)) Serial.println("Check SSD1306, 0x3C, SDA=21 SCL=22");
    Serial.println("1 feed / 2 play or catch / 3 sleep or wake / 4 sound");
  }

  void update() {
    uint32_t now = millis();
    for (int i = 0; i < 4; ++i)
      if (pressed(i, now)) act(i, now);
    uint32_t age = now - sceneAt;
    if (scene == Playing && age >= 9000) enter(Idle, now, "TIME UP");
    if ((scene == Cheering || scene == Eating) && age >= 1300) enter(Idle, now);
    if (now - tickAt >= 10000) {
      tickAt = now;
      change(food, -1);
      if (scene == Sleeping) change(energy, 8);
      else {
        change(energy, -1);
        change(joy, food < 10 ? -4 : -1);
      }
      Serial.printf("Food %d, joy %d, energy %d\n", food, joy, energy);
    }
    if (now - frameAt >= 55) {
      frameAt = now;
      draw(now);
    }
  }
};
