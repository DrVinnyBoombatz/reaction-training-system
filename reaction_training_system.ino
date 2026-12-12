#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- Flash Memory Storage (Top 5 + Total Games) ---
class ScoreStorage {
  private:
    Preferences prefs;
    const char* namespaceName;
    unsigned long topScores[5];
    unsigned long gamesplayed;

  public:
    ScoreStorage(const char* namespacename)
      : namespaceName(namespacename), gamesplayed(0) {
      for (int i = 0; i < 5; i++) topScores[i] = 0;
    }

    unsigned long getgame() const { return gamesplayed; }
    unsigned long getTopScore(int index) const {
      if (index < 0 || index >= 5) return 0;
      return topScores[index];
    }

    void begin() {
      prefs.begin(namespaceName, false);
      gamesplayed = prefs.getULong("games", 0);

      for (int i = 0; i < 5; i++) {
        char key[6];
        snprintf(key, sizeof(key), "top%d", i);
        topScores[i] = prefs.getULong(key, 0);
      }

      // Carry over previous single "best" score into #1 if top0 is still empty
      if (topScores[0] == 0) {
        unsigned long oldBest = prefs.getULong("best", 0);
        if (oldBest > 0) {
          topScores[0] = oldBest;
          prefs.putULong("top0", oldBest);
        }
      }
      prefs.end();
    }

    // Saves game, inserts into Top 5 if fast enough; returns true if new #1 best
    bool recordgame(unsigned long avgtime) {
      prefs.begin(namespaceName, false);
      gamesplayed++;
      prefs.putULong("games", gamesplayed);

      int insertPos = -1;
      for (int i = 0; i < 5; i++) {
        if (topScores[i] == 0 || avgtime < topScores[i]) {
          insertPos = i;
          break;
        }
      }

      if (insertPos != -1) {
        for (int j = 4; j > insertPos; j--) {
          topScores[j] = topScores[j - 1];
        }
        topScores[insertPos] = avgtime;

        for (int i = 0; i < 5; i++) {
          char key[6];
          snprintf(key, sizeof(key), "top%d", i);
          prefs.putULong(key, topScores[i]);
        }
      }

      prefs.end();
      return (insertPos == 0);
    }
};

// Pin mapping: 0 = Green, 1 = Yellow, 2 = Blue, 3 = Red
const int BTN_GREEN  = 0;
const int BTN_YELLOW = 1;
const int BTN_BLUE   = 2;
const int BTN_RED    = 3;

const int BUTTON_PIN[4] = {19, 22, 17, 4};  // D19, D22, TX2 (17), D4
const int LED_NUMBER[4] = {21, 23, 18, 16}; // D21, D23, D18, RX2 (16)

// --- State Machine ---
enum GameState {
  STATE_SETUP,
  STATE_PLAYING,
  STATE_GAMEOVER,
  STATE_LEADERBOARD
};

GameState currentState = STATE_SETUP;

// --- Game Variables ---
unsigned long targetRounds = 5; // Default 5 rounds (1 Round = 5 presses)
bool gameActive = false;
bool lastGameNewBest = false;
unsigned long lastAvg = 0;

unsigned long time_on = 0;
unsigned long time_off = 0;
unsigned long time_for_reaction = 0;
unsigned long interval = 0;
unsigned long times_button_is_pressed = 0;
unsigned long total_reactiontime = 0;

unsigned long minInterval = 900;
unsigned long maxInterval = 3000;
int activeLED = 0;

ScoreStorage storage("reaction");

// --- Helper Functions ---
void waitForRelease(int btnIndex) {
  delay(40);
  while (digitalRead(BUTTON_PIN[btnIndex]) == LOW) {
    delay(10);
  }
  delay(40);
}

void setAllLEDs(bool state) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(LED_NUMBER[i], state ? HIGH : LOW);
  }
}

// --- OLED Screen Renderers ---
void showSetupScreen() {
  setAllLEDs(true);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("REACTION GAME v1.0");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print("Rounds: ");
  display.println(targetRounds);

  display.setTextSize(1);
  display.setCursor(0, 34);
  display.println("YEL:+1Rd  RED:-1Rd");
  display.setCursor(0, 44);
  display.println("GRN:Play");
  display.setCursor(0, 54);
  display.println("BLU: Leaderboard");
  display.display();
}

void showGetReadyScreen() {
  setAllLEDs(false);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(targetRounds);
  display.print(targetRounds == 1 ? " Round: 0/" : " Rounds: 0/");
  display.println(targetRounds * 5);

  display.setTextSize(2);
  display.setCursor(0, 22);
  display.println("GET READY");
  display.display();
}

void showRoundScreen(unsigned long pressCount, unsigned long reactionMs) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(targetRounds);
  display.print(targetRounds == 1 ? " Round: " : " Rounds: ");
  display.print(pressCount);
  display.print("/");
  display.println(targetRounds * 5);

  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print(reactionMs);
  display.println(" ms");
  display.display();
}

void showWrongButton() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 16);
  display.println("WRONG");
  display.println("BUTTON!");
  display.display();
}

void showGameOverScreen() {
  setAllLEDs(false);
  digitalWrite(LED_NUMBER[BTN_GREEN], HIGH);
  digitalWrite(LED_NUMBER[BTN_BLUE], HIGH);
  digitalWrite(LED_NUMBER[BTN_RED], HIGH);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  if (lastGameNewBest) {
    display.println("*** NEW #1 BEST! ***");
  } else {
    display.println("--- GAME OVER ---");
  }

  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print(lastAvg);
  display.println(" ms");

  display.setTextSize(1);
  display.setCursor(0, 38);
  display.println("GRN:Again  RED:Rounds");
  display.setCursor(0, 52);
  display.println("BLU: Leaderboard");
  display.display();
}

void showLeaderboardScreen() {
  setAllLEDs(true);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("TOP 5");

  String gamesStr = "Games:" + String(storage.getgame());
  int xPos = SCREEN_WIDTH - (gamesStr.length() * 6);
  if (xPos < 36) xPos = 36;
  display.setCursor(xPos, 0);
  display.print(gamesStr);

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  for (int i = 0; i < 5; i++) {
    display.setCursor(0, 14 + (i * 10));
    display.print(i + 1);
    display.print(". ");
    unsigned long score = storage.getTopScore(i);
    if (score == 0) {
      display.print("---ms");
    } else {
      display.print(score);
      display.print("ms");
    }
  }
  display.display();
}

void startNewGame() {
  times_button_is_pressed = 0;
  total_reactiontime = 0;
  minInterval = 900;
  maxInterval = 3000;
  gameActive = false;

  currentState = STATE_PLAYING;
  showGetReadyScreen();

  interval = random(minInterval, maxInterval);
  time_off = millis();
}

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  // Remap I2C to open right-side pins: SDA = D5, SCL = D15
  Wire.begin(5, 15);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed!");
    for (;;);
  }

  for (int i = 0; i < 4; i++) {
    pinMode(BUTTON_PIN[i], INPUT_PULLUP);
    pinMode(LED_NUMBER[i], OUTPUT);
    digitalWrite(LED_NUMBER[i], LOW);
  }

  storage.begin();
  showSetupScreen();
}

void loop() {
  // 1. ROUND-SELECT MENU
  if (currentState == STATE_SETUP) {
    if (digitalRead(BUTTON_PIN[BTN_YELLOW]) == LOW) {
      if (targetRounds < 20) targetRounds++;
      showSetupScreen();
      waitForRelease(BTN_YELLOW);
    } else if (digitalRead(BUTTON_PIN[BTN_RED]) == LOW) {
      if (targetRounds > 1) targetRounds--;
      showSetupScreen();
      waitForRelease(BTN_RED);
    } else if (digitalRead(BUTTON_PIN[BTN_GREEN]) == LOW) {
      waitForRelease(BTN_GREEN);
      startNewGame();
    } else if (digitalRead(BUTTON_PIN[BTN_BLUE]) == LOW) {
      waitForRelease(BTN_BLUE);
      currentState = STATE_LEADERBOARD;
      showLeaderboardScreen();
    }
    return;
  }

  // 2. ACTIVE GAMEPLAY
  if (currentState == STATE_PLAYING) {
    if (!gameActive) {
      if (millis() - time_off >= interval) {
        activeLED = random(0, 4);
        digitalWrite(LED_NUMBER[activeLED], HIGH);
        time_on = millis();
        gameActive = true;
      }
      return;
    }

    for (int k = 0; k < 4; k++) {
      if (digitalRead(BUTTON_PIN[k]) == LOW) {
        if (k == activeLED) {
          digitalWrite(LED_NUMBER[activeLED], LOW);
          time_off = millis();
          time_for_reaction = time_off - time_on;
          times_button_is_pressed++;
          total_reactiontime += time_for_reaction;

          // Snappier adaptive speed
          if (time_for_reaction < 500) {
            minInterval = (minInterval > 450) ? (minInterval - 200) : 250;
            maxInterval = (maxInterval > 1500) ? (maxInterval - 600) : 900;
          } else if (time_for_reaction > 750) {
            minInterval += 250;
            maxInterval += 500;
            if (minInterval > 2000) minInterval = 2000;
            if (maxInterval > 4500) maxInterval = 4500;
          }

          gameActive = false;
          interval = random(minInterval, maxInterval);

          if (times_button_is_pressed >= targetRounds * 5) {
            lastAvg = total_reactiontime / times_button_is_pressed;
            lastGameNewBest = storage.recordgame(lastAvg);
            currentState = STATE_GAMEOVER;
            showGameOverScreen();
          } else {
            showRoundScreen(times_button_is_pressed, time_for_reaction);
          }

          waitForRelease(k);
          break;
        } else {
          showWrongButton();
          waitForRelease(k);
        }
      }
    }
    return;
  }

  // 3. GAME OVER MENU
  if (currentState == STATE_GAMEOVER) {
    if (digitalRead(BUTTON_PIN[BTN_GREEN]) == LOW) {
      waitForRelease(BTN_GREEN);
      startNewGame();
    } else if (digitalRead(BUTTON_PIN[BTN_RED]) == LOW) {
      waitForRelease(BTN_RED);
      currentState = STATE_SETUP;
      showSetupScreen();
    } else if (digitalRead(BUTTON_PIN[BTN_BLUE]) == LOW) {
      waitForRelease(BTN_BLUE);
      currentState = STATE_LEADERBOARD;
      showLeaderboardScreen();
    }
    return;
  }

  // 4. LEADERBOARD SCREEN (press any button to return to menu)
  if (currentState == STATE_LEADERBOARD) {
    for (int k = 0; k < 4; k++) {
      if (digitalRead(BUTTON_PIN[k]) == LOW) {
        waitForRelease(k);
        currentState = STATE_SETUP;
        showSetupScreen();
        break;
      }
    }
    return;
  }
}
