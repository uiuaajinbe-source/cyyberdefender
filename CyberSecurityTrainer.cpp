#include "raylib.h"
#include <string>
#include <vector>
#include <random>
#include <sstream>
#include <algorithm>
#include <fstream>
#include <cmath>

 
static const int   SCREEN_W = 1000;
static const int   SCREEN_H = 700;
static const int   MAX_ROUNDS = 10;
static const float BASE_TIME = 12.0f;
static const int   START_MONEY = 1000;
static const int   START_HINTS = 3;
static const int   TUTORIAL_HINTS = 5;
static const int   MAX_INTEGRITY = 100;
static const int   EVENT_CHANCE = 35;
static const float BLITZ_TIME = 60.0f;
static const int   MAX_PARTICLES = 500;
static const float CARD_ANIM_DURATION = 0.4f;
static const float CURSOR_LERP = 0.25f;
static const int   MATRIX_DROPS = 80;
static const float HP_LERP_SPEED = 0.1f;
static const int   MAX_FLOATING_TEXTS = 20;

static Wave GenerateBeepWave(float frequency, float duration, float volume = 0.3f) {
    int sampleRate = 44100;
    int samples = (int)(sampleRate * duration);
    Wave wave = { 0 };
    wave.frameCount = samples;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = MemAlloc(samples * 2);
    short* samples16 = (short*)wave.data;
    for (int i = 0; i < samples; i++) {
        float t = (float)i / (float)sampleRate;
        float envelope = 1.0f - (t / duration);
        float value = sinf(2.0f * 3.14159f * frequency * t) * volume * envelope;
        samples16[i] = (short)(value * 32767.0f);
    }
    return wave;
}


struct Particle {
    float x = 0, y = 0, vx = 0, vy = 0, life = 0, maxLife = 0, size = 0;
    Color color = WHITE;
};

struct MatrixDrop {
    float x = 0, y = 0, speed = 0;
    char symbol = '0';
    float alpha = 0;
};

struct Achievement {
    std::string id = "";
    std::string name = "";
    std::string description = "";
    bool unlocked = false;
};

// НОВОЕ: структура для всплывающего текста
struct FloatingText {
    float x = 0, y = 0;
    std::string text = "";
    float life = 0, maxLife = 0;
    Color color = WHITE;
    int size = 24;
    float vy = -60.0f;  // скорость движения вверх
};


enum Theme { THEME_DARK = 0, THEME_SUNSET, THEME_OCEAN, THEME_MATRIX, THEME_HALLOWEEN, THEME_GOLD, THEME_NEON };

struct ThemePalette {
    std::string name;
    Color bg, panel, panel2, accent, good, bad, warn, text, dim, hp;
};

static const std::vector<ThemePalette> THEMES = {
    { "DARK",      {  16,  18,  27, 255 }, {  28,  32,  46, 255 }, {  38,  44,  62, 255 },
      {   0, 220, 255, 255 }, {  60, 220, 130, 255 }, { 240,  70,  90, 255 },
      { 255, 190,  60, 255 }, { 235, 240, 250, 255 }, { 140, 150, 170, 255 },
      { 255,  80,  80, 255 } },
    { "SUNSET",    {  40,  20,  30, 255 }, {  60,  30,  40, 255 }, {  80,  40,  50, 255 },
      { 255, 140,   0, 255 }, { 255, 200, 100, 255 }, { 255,  80,  80, 255 },
      { 255, 220, 100, 255 }, { 255, 240, 230, 255 }, { 200, 180, 170, 255 },
      { 255, 100, 100, 255 } },
    { "OCEAN",     {  10,  30,  50, 255 }, {  20,  50,  70, 255 }, {  30,  70,  90, 255 },
      { 100, 200, 255, 255 }, { 100, 255, 200, 255 }, { 255, 100, 100, 255 },
      { 255, 200, 100, 255 }, { 230, 245, 255, 255 }, { 150, 180, 200, 255 },
      { 255, 120, 120, 255 } },
    { "MATRIX",    {   0,  10,   0, 255 }, {   0,  20,   0, 255 }, {   0,  30,   0, 255 },
      {   0, 255,   0, 255 }, {   0, 255, 100, 255 }, { 255,   0,   0, 255 },
      { 255, 255,   0, 255 }, { 200, 255, 200, 255 }, { 100, 180, 100, 255 },
      { 255,   0,   0, 255 } },
    { "HALLOWEEN", {  20,  10,  10, 255 }, {  40,  20,  20, 255 }, {  60,  30,  30, 255 },
      { 255, 140,   0, 255 }, { 200, 255, 100, 255 }, { 255,   0,   0, 255 },
      { 255, 200,   0, 255 }, { 255, 240, 220, 255 }, { 180, 160, 140, 255 },
      { 255,  50,   0, 255 } },
    { "GOLD",      {  20,  15,   0, 255 }, {  40,  30,   0, 255 }, {  60,  45,   0, 255 },
      { 255, 215,   0, 255 }, { 255, 255, 150, 255 }, { 200,   0,   0, 255 },
      { 255, 180,   0, 255 }, { 255, 245, 200, 255 }, { 180, 160, 100, 255 },
      { 255, 100,   0, 255 } },
    { "NEON",      {  10,   5,  25, 255 }, {  20,  10,  40, 255 }, {  35,  15,  60, 255 },
      { 255,  50, 200, 255 }, {  50, 255, 180, 255 }, { 255,  50, 100, 255 },
      { 255, 255, 100, 255 }, { 240, 230, 255, 255 }, { 180, 160, 220, 255 },
      { 255, 100, 150, 255 } }
};

static ThemePalette currentPalette = THEMES[THEME_DARK];


enum ChallengeType { CH_EMAIL = 0, CH_CALL = 1, CH_LINK = 2 };
enum GameState { ST_MENU = 0, ST_TUTORIAL, ST_PLAY, ST_FEEDBACK, ST_GAMEOVER, ST_BLITZ, ST_BLITZ_RESULT, ST_SHOP, ST_ACHIEVEMENTS };

struct Challenge {
    ChallengeType type = CH_EMAIL;
    std::string   from = "";
    std::string   body = "";
    bool          malicious = false;
    std::string   hint = "";
    std::string   explain = "";
};

struct RandomEvent {
    std::string name = "";
    std::string effect = "";
    int         value = 0;
    std::string msg = "";
};

struct Rank { int threshold; const char* name; };
static const std::vector<Rank> RANKS = {
    {    0, "ROOKIE"   }, {  100, "AMATEUR"  }, {  300, "EXPERT"   },
    {  600, "MASTER"   }, { 1000, "LEGEND"   }
};

struct Upgrade {
    std::string name;
    std::string description;
    int cost;
    bool owned;
};


static void DrawTextCentered(const std::string& s, int centerX, int y, int size, Color col) {
    int w = MeasureText(s.c_str(), size);
    DrawText(s.c_str(), centerX - w / 2, y, size, col);
}

static void DrawTextRight(const std::string& s, int rightX, int y, int size, Color col) {
    int w = MeasureText(s.c_str(), size);
    DrawText(s.c_str(), rightX - w, y, size, col);
}

static int DrawWrappedText(const std::string& text, int x, int y, int maxWidth, int size, Color col) {
    std::vector<std::string> paragraphs;
    std::string tmp;
    for (char c : text) {
        if (c == '\n') { paragraphs.push_back(tmp); tmp.clear(); }
        else tmp += c;
    }
    paragraphs.push_back(tmp);
    int curY = y;
    for (const std::string& p : paragraphs) {
        std::istringstream iss(p);
        std::string word, line;
        while (iss >> word) {
            std::string test = line.empty() ? word : line + " " + word;
            if (!line.empty() && MeasureText(test.c_str(), size) > maxWidth) {
                DrawText(line.c_str(), x, curY, size, col);
                curY += size + 6;
                line = word;
            }
            else { line = test; }
        }
        DrawText(line.c_str(), x, curY, size, col);
        curY += size + 6;
    }
    return curY;
}

static void DrawPanel(Rectangle r, Color fill, Color border) {
    DrawRectangleRounded(r, 0.08f, 8, fill);
    DrawRectangleLinesEx(r, 2.0f, border);
}

static bool DrawButton(Rectangle r, const std::string& label, Color accent, bool enabled, const std::string& keyTag) {
    Vector2 m = GetMousePosition();
    bool hover = enabled && CheckCollisionPointRec(m, r);
    Color fill = enabled ? (hover ? currentPalette.panel2 : currentPalette.panel) : Color{ 24, 26, 34, 255 };
    Color line = enabled ? (hover ? accent : Color{ 70, 78, 98, 255 }) : Color{ 45, 48, 58, 255 };
    Color text = enabled ? (hover ? accent : currentPalette.text) : Color{ 80, 85, 95, 255 };
    DrawRectangleRounded(r, 0.18f, 8, fill);
    DrawRectangleLinesEx(r, hover ? 3.0f : 2.0f, line);
    int size = 20;
    int tw = MeasureText(label.c_str(), size);
    DrawText(label.c_str(), (int)(r.x + r.width / 2) - tw / 2, (int)(r.y + r.height / 2) - size / 2 - 6, size, text);
    if (!keyTag.empty())
        DrawTextCentered(keyTag, (int)(r.x + r.width / 2), (int)(r.y + r.height) - 20, 12, currentPalette.dim);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}


struct SaveData {
    int bestMoney = 0;
    std::string bestRank = "ROOKIE";
    bool expertUnlocked = false;
    bool tutorialCompleted = false;
    int currentTheme = THEME_DARK;
    int perfectGames = 0;
    bool konamiUnlocked = false;
    int blitzHighScore = 0;
    std::vector<bool> upgradesOwned;
    std::vector<bool> achievementsUnlocked;
};

static SaveData LoadSave() {
    SaveData data;
    data.upgradesOwned.resize(9, false);
    data.achievementsUnlocked.resize(10, false);
    std::ifstream f("save.dat");
    if (f.is_open()) {
        f >> data.bestMoney >> data.bestRank >> data.expertUnlocked
            >> data.tutorialCompleted >> data.currentTheme >> data.perfectGames
            >> data.konamiUnlocked >> data.blitzHighScore;
        for (int i = 0; i < 9; i++) {
            int owned; f >> owned;
            if (i < (int)data.upgradesOwned.size()) data.upgradesOwned[i] = (owned == 1);
        }
        for (int i = 0; i < 10; i++) {
            int unlocked;
            if (f >> unlocked) {
                if (i < (int)data.achievementsUnlocked.size()) data.achievementsUnlocked[i] = (unlocked == 1);
            }
        }
        f.close();
    }
    if (data.currentTheme < 0 || data.currentTheme >= (int)THEMES.size()) {
        data.currentTheme = THEME_DARK;
    }
    return data;
}

static void SaveGame(const SaveData& data) {
    std::ofstream f("save.dat");
    if (f.is_open()) {
        f << data.bestMoney << "\n" << data.bestRank << "\n"
            << data.expertUnlocked << "\n" << data.tutorialCompleted << "\n"
            << data.currentTheme << "\n" << data.perfectGames << "\n"
            << data.konamiUnlocked << "\n" << data.blitzHighScore << "\n";
        for (int i = 0; i < 9; i++) f << (data.upgradesOwned[i] ? 1 : 0) << "\n";
        for (int i = 0; i < 10; i++) f << (data.achievementsUnlocked[i] ? 1 : 0) << "\n";
        f.close();
    }
}

static void ApplyTheme(int themeIndex) {
    if (themeIndex >= 0 && themeIndex < (int)THEMES.size()) currentPalette = THEMES[themeIndex];
}


//  PLAYER

class Player {
public:
    int money = START_MONEY, integrity = MAX_INTEGRITY, xp = 0, level = 1;
    int hints = START_HINTS, combo = 0, bestCombo = 0, multiplier = 1;
    int correct = 0, wrong = 0, streak = 0;
    bool shieldActive = false;
    int fastestResponse = 999;
    int consecutiveCorrect = 0, maxConsecutiveCorrect = 0;
    bool detectedPhishing = false, detectedCall = false, detectedLink = false, detectedLegit = false;
    int totalCorrectInRun = 0;

    int emailCorrect = 0, emailTotal = 0;
    int callCorrect = 0, callTotal = 0;
    int linkCorrect = 0, linkTotal = 0;

    float totalTimePlayed = 0.0f;

    std::string RankName() const {
        std::string name = RANKS[0].name;
        for (const Rank& r : RANKS) if (xp >= r.threshold) name = r.name;
        return name;
    }
    int NextRankThreshold() const {
        for (const Rank& r : RANKS) if (xp < r.threshold) return r.threshold;
        return RANKS.back().threshold;
    }
    int PrevRankThreshold() const {
        int prev = 0;
        for (const Rank& r : RANKS) { if (xp < r.threshold) return prev; prev = r.threshold; }
        return prev;
    }
    void AddXP(int amount) { xp += amount; if (xp < 0) xp = 0; level = 1 + xp / 100; }
    void Reset() { *this = Player(); }
};


//  GAME

class Game {
public:
    Game() {
        LoadData();
        rng.seed(std::random_device{}());
        saveData = LoadSave();
        ApplyTheme(saveData.currentTheme);

        InitAudioDevice();
        SetMasterVolume(1.0f);

        soundCorrect = LoadSound("correct.wav");
        soundWrong = LoadSound("wrong.wav");
        soundNotify = LoadSound("notify.wav");
        soundClick = LoadSound("click.wav");
        soundAchievement = LoadSound("achievement.wav");

        soundLoadStatus = "";

        if (soundCorrect.stream.buffer == NULL) {
            Wave w = GenerateBeepWave(880.0f, 0.15f, 0.4f);
            soundCorrect = LoadSoundFromWave(w);
            UnloadWave(w);
            soundLoadStatus = "correct: GENERATED (880 Hz)";
        }
        else {
            soundLoadStatus = "correct: OK (file)";
        }

        if (soundWrong.stream.buffer == NULL) {
            Wave w = GenerateBeepWave(220.0f, 0.3f, 0.4f);
            soundWrong = LoadSoundFromWave(w);
            UnloadWave(w);
            soundLoadStatus += " | wrong: GENERATED (220 Hz)";
        }
        else {
            soundLoadStatus += " | wrong: OK (file)";
        }

        if (soundNotify.stream.buffer == NULL) {
            Wave w = GenerateBeepWave(660.0f, 0.1f, 0.3f);
            soundNotify = LoadSoundFromWave(w);
            UnloadWave(w);
        }
        if (soundClick.stream.buffer == NULL) {
            Wave w = GenerateBeepWave(1000.0f, 0.05f, 0.2f);
            soundClick = LoadSoundFromWave(w);
            UnloadWave(w);
        }
        if (soundAchievement.stream.buffer == NULL) {
            Wave w = GenerateBeepWave(523.0f, 0.4f, 0.3f);
            soundAchievement = LoadSoundFromWave(w);
            UnloadWave(w);
        }

        soundsLoaded = true;
        Reset();
        HideCursor();
        InitMatrixRain();
        InitAchievements();

        upgrades = {
            { "ANTIVIRUS", "Auto-blocks trojans", 500, saveData.upgradesOwned[0] },
            { "FIREWALL", "Saves 25 HP on mistake", 800, saveData.upgradesOwned[1] },
            { "SPAM FILTER", "Shows hint for phishing", 600, saveData.upgradesOwned[2] },
            { "TIME EXTENSION", "+3 seconds per round", 400, saveData.upgradesOwned[3] },
            { "DOUBLE XP", "x2 XP on correct answers", 1000, saveData.upgradesOwned[4] },
            { "EXTRA HINT", "+1 hint per game", 300, saveData.upgradesOwned[5] },
            { "SHIELD", "Blocks first mistake", 700, saveData.upgradesOwned[6] },
            { "MONEY MAGNET", "+20% money earned", 900, saveData.upgradesOwned[7] },
            { "RADAR", "Shows threat type early", 1200, saveData.upgradesOwned[8] }
        };
    }

    ~Game() {
        if (soundsLoaded) {
            if (soundCorrect.stream.buffer != NULL)     UnloadSound(soundCorrect);
            if (soundWrong.stream.buffer != NULL)       UnloadSound(soundWrong);
            if (soundNotify.stream.buffer != NULL)      UnloadSound(soundNotify);
            if (soundClick.stream.buffer != NULL)       UnloadSound(soundClick);
            if (soundAchievement.stream.buffer != NULL) UnloadSound(soundAchievement);
            CloseAudioDevice();
        }
        ShowCursor();
    }

    void PlaySoundSafe(Sound& sound, const std::string& soundName = "") {
        if (soundsLoaded && sound.stream.buffer != NULL) {
            PlaySound(sound);
            soundIndicatorTimer = 0.8f;
            lastSoundPlayed = soundName;
        }
    }

    void InitAchievements() {
        achievements = {
            { "FIRST_BLOOD", "First Blood", "Make your first correct decision", false },
            { "SHARPSHOOTER", "Sharpshooter", "Answer correctly in under 3 seconds", false },
            { "COMBO_MASTER", "Combo Master", "Reach a combo of x5", false },
            { "SURVIVOR", "Survivor", "Complete all 10 rounds", false },
            { "MILLIONAIRE", "Millionaire", "Accumulate $5000 in one run", false },
            { "PERFECT_ROUND", "Perfect Round", "Get 10 correct answers in a row", false },
            { "THREAT_EXPERT", "Threat Expert", "Detect all 4 threat types at least once", false },
            { "BLITZ_MASTER", "Blitz Master", "Score 15+ in Blitz mode", false },
            { "SHOPAHOLIC", "Shopaholic", "Purchase all 9 upgrades", false },
            { "KONAMI_HACKER", "Konami Hacker", "Enter the Konami Code", false }
        };
        for (int i = 0; i < (int)achievements.size() && i < (int)saveData.achievementsUnlocked.size(); i++) {
            achievements[i].unlocked = saveData.achievementsUnlocked[i];
        }
    }

    void UnlockAchievement(const std::string& id) {
        for (auto& a : achievements) {
            if (a.id == id && !a.unlocked) {
                a.unlocked = true;
                newAchievementText = "ACHIEVEMENT UNLOCKED: " + a.name;
                achievementTimer = 4.0f;
                PlaySoundSafe(soundAchievement, "achievement");
                for (int i = 0; i < (int)achievements.size(); i++) {
                    if (i < (int)saveData.achievementsUnlocked.size()) {
                        saveData.achievementsUnlocked[i] = achievements[i].unlocked;
                    }
                }
                SaveGame(saveData);
                break;
            }
        }
    }

    void CheckAchievements() {
        if (player.correct >= 1) UnlockAchievement("FIRST_BLOOD");
        if (player.fastestResponse < 3 && player.correct > 0) UnlockAchievement("SHARPSHOOTER");
        if (player.combo >= 5) UnlockAchievement("COMBO_MASTER");
        if (round >= MAX_ROUNDS && !bankrupt) UnlockAchievement("SURVIVOR");
        if (player.money >= 5000) UnlockAchievement("MILLIONAIRE");
        if (player.maxConsecutiveCorrect >= 10) UnlockAchievement("PERFECT_ROUND");
        if (player.detectedPhishing && player.detectedCall && player.detectedLink && player.detectedLegit) {
            UnlockAchievement("THREAT_EXPERT");
        }
        if (saveData.blitzHighScore >= 15) UnlockAchievement("BLITZ_MASTER");
        bool allUpgrades = true;
        for (int i = 0; i < 9; i++) {
            if (!saveData.upgradesOwned[i]) { allUpgrades = false; break; }
        }
        if (allUpgrades) UnlockAchievement("SHOPAHOLIC");
        if (saveData.konamiUnlocked) UnlockAchievement("KONAMI_HACKER");
    }

    void InitMatrixRain() {
        matrixDrops.clear();
        for (int i = 0; i < MATRIX_DROPS; i++) {
            MatrixDrop drop;
            drop.x = (float)(rand() % SCREEN_W);
            drop.y = (float)(rand() % SCREEN_H);
            drop.speed = 1.0f + (float)(rand() % 30) / 10.0f;
            drop.symbol = (rand() % 2 == 0) ? '0' : '1';
            drop.alpha = 0.1f + (float)(rand() % 20) / 100.0f;
            matrixDrops.push_back(drop);
        }
    }

    void UpdateMatrixRain() {
        for (auto& drop : matrixDrops) {
            drop.y += drop.speed;
            if (rand() % 100 < 5) drop.symbol = (rand() % 2 == 0) ? '0' : '1';
            if (drop.y > SCREEN_H) {
                drop.y = -20.0f;
                drop.x = (float)(rand() % SCREEN_W);
                drop.speed = 1.0f + (float)(rand() % 30) / 10.0f;
            }
        }
    }

    void DrawMatrixRain() {
        for (const auto& drop : matrixDrops) {
            Color col = currentPalette.accent;
            col.a = (unsigned char)(col.a * drop.alpha);
            std::string s(1, drop.symbol);
            DrawText(s.c_str(), (int)drop.x, (int)drop.y, 16, col);
        }
    }

    void Reset() {
        player.Reset();
        state = ST_MENU; round = 0; lastIndex = -1;
        timeLeft = BASE_TIME; timeLimit = BASE_TIME; pendingTime = 0;
        hintShown = false; banner = ""; bannerTimer = 0.0f; glitchTimer = 0.0f;
        feedbackLines.clear(); feedbackGood = false; feedbackTitle.clear();
        bankrupt = false; isExpertMode = false; tutorialSlide = 0; konamiIndex = 0;
        blitzTimeLeft = BLITZ_TIME; blitzScore = 0;
        particles.clear();
        floatingTexts.clear();  // НОВОЕ: очистка всплывающих текстов
        cardAnimProgress = 1.0f;
        cardAnimActive = false;
        buttonsAnimProgress = 1.0f;
        cursorClickAnim = 0.0f;
        cursorPos = { SCREEN_W / 2.0f, SCREEN_H / 2.0f };
        cursorTarget = { SCREEN_W / 2.0f, SCREEN_H / 2.0f };
        newAchievementText = "";
        achievementTimer = 0.0f;
        menuSelection = 0;
        menuAnimTimer = 0.0f;
        menuPulse = 0.0f;
        menuButtonPressed = false;
        soundIndicatorTimer = 0.0f;
        lastSoundPlayed = "";
        shakeIntensity = 0.0f;
        shakeDuration = 0.0f;
        shakeOffsetX = 0.0f;
        shakeOffsetY = 0.0f;
        displayedHP = (float)MAX_INTEGRITY;
        targetHP = (float)MAX_INTEGRITY;
        hpDamageFlash = 0.0f;
        if (saveData.upgradesOwned[6]) player.shieldActive = true;
        if (saveData.upgradesOwned[5]) player.hints++;
    }

    void SpawnParticles(float x, float y, Color color, int count, float speed = 5.0f) {
        for (int i = 0; i < count && (int)particles.size() < MAX_PARTICLES; i++) {
            Particle p;
            p.x = x; p.y = y;
            float angle = (float)rand() / RAND_MAX * 2.0f * 3.14159f;
            float vel = speed * (0.5f + (float)rand() / RAND_MAX * 0.5f);
            p.vx = cosf(angle) * vel;
            p.vy = sinf(angle) * vel - 2.0f;
            p.life = 1.0f;
            p.maxLife = 0.8f + (float)rand() / RAND_MAX * 0.6f;
            p.size = 3.0f + (float)rand() / RAND_MAX * 4.0f;
            p.color = color;
            particles.push_back(p);
        }
    }

    void UpdateParticles() {
        for (int i = (int)particles.size() - 1; i >= 0; i--) {
            Particle& p = particles[i];
            p.x += p.vx; p.y += p.vy;
            p.vy += 0.15f; p.vx *= 0.98f;
            p.life -= 1.0f / (p.maxLife * 60.0f);
            if (p.life <= 0.0f) particles.erase(particles.begin() + i);
        }
    }

    void RenderParticles() {
        for (const Particle& p : particles) {
            if (p.life <= 0.0f) continue;
            Color c = p.color;
            c.a = (unsigned char)(c.a * p.life);
            float s = p.size * p.life;
            DrawRectangle((int)(p.x - s / 2), (int)(p.y - s / 2), (int)s, (int)s, c);
        }
    }

    // НОВОЕ: создание всплывающего текста
    void SpawnFloatingText(float x, float y, const std::string& text, Color color, int size = 28, float duration = 1.5f) {
        if ((int)floatingTexts.size() >= MAX_FLOATING_TEXTS) {
            floatingTexts.erase(floatingTexts.begin());
        }
        FloatingText ft;
        ft.x = x;
        ft.y = y;
        ft.text = text;
        ft.life = duration;
        ft.maxLife = duration;
        ft.color = color;
        ft.size = size;
        ft.vy = -60.0f;  // движение вверх
        floatingTexts.push_back(ft);
    }

    // НОВОЕ: обновление всплывающих текстов
    void UpdateFloatingTexts(float dt) {
        for (int i = (int)floatingTexts.size() - 1; i >= 0; i--) {
            FloatingText& ft = floatingTexts[i];
            ft.y += ft.vy * dt;
            ft.life -= dt;
            if (ft.life <= 0.0f) floatingTexts.erase(floatingTexts.begin() + i);
        }
    }

    // НОВОЕ: отрисовка всплывающих текстов
    void RenderFloatingTexts() {
        for (const FloatingText& ft : floatingTexts) {
            if (ft.life <= 0.0f) continue;
            Color c = ft.color;
            float alphaRatio = ft.life / ft.maxLife;
            c.a = (unsigned char)(255 * alphaRatio);
            // Тень для читаемости
            Color shadow = { 0, 0, 0, (unsigned char)(150 * alphaRatio) };
            DrawTextCentered(ft.text, (int)ft.x + 2, (int)ft.y + 2, ft.size, shadow);
            DrawTextCentered(ft.text, (int)ft.x, (int)ft.y, ft.size, c);
        }
    }

    void StartCardAnimation() {
        cardAnimProgress = 0.0f;
        cardAnimActive = true;
        buttonsAnimProgress = 0.0f;
    }

    void UpdateCardAnimation(float dt) {
        if (cardAnimActive) {
            cardAnimProgress += dt / CARD_ANIM_DURATION;
            if (cardAnimProgress >= 1.0f) {
                cardAnimProgress = 1.0f;
                cardAnimActive = false;
            }
        }
        if (cardAnimProgress > 0.5f) {
            buttonsAnimProgress += dt / (CARD_ANIM_DURATION * 0.5f);
            if (buttonsAnimProgress > 1.0f) buttonsAnimProgress = 1.0f;
        }
    }

    float EaseOutCubic(float t) {
        float t1 = t - 1.0f;
        return t1 * t1 * t1 + 1.0f;
    }

    void UpdateCursor(float dt) {
        cursorTarget = GetMousePosition();
        cursorPos.x += (cursorTarget.x - cursorPos.x) * CURSOR_LERP;
        cursorPos.y += (cursorTarget.y - cursorPos.y) * CURSOR_LERP;
        if (cursorClickAnim > 0.0f) {
            cursorClickAnim -= dt * 4.0f;
            if (cursorClickAnim < 0.0f) cursorClickAnim = 0.0f;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
            IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            cursorClickAnim = 1.0f;
        }
        float dx = cursorTarget.x - cursorPos.x;
        float dy = cursorTarget.y - cursorPos.y;
        float moveSpeed = sqrtf(dx * dx + dy * dy);
        if (moveSpeed > 2.0f && (int)particles.size() < MAX_PARTICLES - 5) {
            Particle p;
            p.x = cursorPos.x; p.y = cursorPos.y;
            p.vx = (float)(rand() % 20 - 10) / 20.0f;
            p.vy = (float)(rand() % 20 - 10) / 20.0f;
            p.life = 1.0f;
            p.maxLife = 0.3f;
            p.size = 2.0f;
            p.color = currentPalette.accent;
            particles.push_back(p);
        }
    }

    void DrawShield(float x, float y, float size, Color color) {
        Vector2 points[7];
        points[0] = { x, y - size };
        points[1] = { x + size * 0.9f, y - size * 0.5f };
        points[2] = { x + size * 0.9f, y + size * 0.2f };
        points[3] = { x, y + size };
        points[4] = { x - size * 0.9f, y + size * 0.2f };
        points[5] = { x - size * 0.9f, y - size * 0.5f };
        points[6] = { x, y - size };
        for (int i = 0; i < 6; i++) {
            DrawLine((int)points[i].x, (int)points[i].y,
                (int)points[i + 1].x, (int)points[i + 1].y, color);
        }
        float innerSize = size * 0.6f;
        Vector2 inner[7];
        inner[0] = { x, y - innerSize };
        inner[1] = { x + innerSize * 0.9f, y - innerSize * 0.5f };
        inner[2] = { x + innerSize * 0.9f, y + innerSize * 0.2f };
        inner[3] = { x, y + innerSize };
        inner[4] = { x - innerSize * 0.9f, y + innerSize * 0.2f };
        inner[5] = { x - innerSize * 0.9f, y - innerSize * 0.5f };
        inner[6] = { x, y - innerSize };
        for (int i = 0; i < 6; i++) {
            DrawLine((int)inner[i].x, (int)inner[i].y,
                (int)inner[i + 1].x, (int)inner[i + 1].y, color);
        }
    }

    void DrawCustomCursor() {
        float x = cursorPos.x;
        float y = cursorPos.y;
        float scale = 1.0f + cursorClickAnim * 0.3f;
        Color cursorColor = currentPalette.accent;
        Vector2 m = GetMousePosition();
        bool overButton = false;
        if (state == ST_PLAY || state == ST_BLITZ) {
            float by = 458.0f, bh = 66.0f, bw = 280.0f;
            if (m.y >= by && m.y <= by + bh) {
                if ((m.x >= 40 && m.x <= 40 + bw) ||
                    (m.x >= 360 && m.x <= 360 + bw) ||
                    (m.x >= 680 && m.x <= 680 + bw)) {
                    overButton = true;
                }
            }
        }
        if (overButton) cursorColor = currentPalette.good;
        for (int i = 3; i >= 1; i--) {
            Color glow = cursorColor;
            glow.a = (unsigned char)(40 / i);
            DrawCircle((int)x, (int)y, (int)(18.0f * scale * i), glow);
        }
        DrawShield(x, y, 14.0f * scale, cursorColor);
        DrawLine((int)(x - 6 * scale), (int)y, (int)(x + 6 * scale), (int)y, WHITE);
        DrawLine((int)x, (int)(y - 6 * scale), (int)x, (int)(y + 6 * scale), WHITE);
        DrawCircle((int)x, (int)y, 2, WHITE);
    }

    void UpdateShake(float dt) {
        if (shakeDuration > 0.0f) {
            shakeDuration -= dt;
            shakeIntensity *= 0.85f;
            shakeOffsetX = ((float)rand() / RAND_MAX - 0.5f) * 2.0f * shakeIntensity;
            shakeOffsetY = ((float)rand() / RAND_MAX - 0.5f) * 2.0f * shakeIntensity;
        }
        else {
            shakeIntensity = 0.0f;
            shakeOffsetX = 0.0f;
            shakeOffsetY = 0.0f;
        }
        camera.offset = { (float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f };
        camera.target = { (float)SCREEN_W / 2.0f - shakeOffsetX, (float)SCREEN_H / 2.0f - shakeOffsetY };
        camera.rotation = 0.0f;
        camera.zoom = 1.0f;
    }

    void TriggerShake(float intensity, float duration) {
        shakeIntensity = intensity;
        shakeDuration = duration;
    }

    void UpdateHPAnimation(float dt) {
        targetHP = (float)player.integrity;
        float diff = targetHP - displayedHP;
        if (fabsf(diff) > 0.1f) {
            displayedHP += diff * HP_LERP_SPEED;
        }
        else {
            displayedHP = targetHP;
        }
        if (hpDamageFlash > 0.0f) {
            hpDamageFlash -= dt * 3.0f;
            if (hpDamageFlash < 0.0f) hpDamageFlash = 0.0f;
        }
    }

    void TriggerHPDamage() {
        hpDamageFlash = 1.0f;
    }

    void DrawAnimatedMenu() {
        float titlePulse = (float)(0.9 + 0.1 * sin(GetTime() * 2.0));
        int titleSize = (int)(56 * titlePulse);
        DrawTextCentered("CYBER DEFENDER", SCREEN_W / 2, 40, titleSize, currentPalette.accent);
        DrawTextCentered("Can you spot the scam?", SCREEN_W / 2, 105, 22, currentPalette.dim);

        int statY = 135;
        if (saveData.bestMoney > 0) {
            DrawTextCentered(TextFormat("BEST: $%d  |  RANK: %s", saveData.bestMoney, saveData.bestRank.c_str()),
                SCREEN_W / 2, statY, 16, currentPalette.warn);
            statY += 20;
        }
        if (saveData.perfectGames > 0) {
            DrawTextCentered(TextFormat("PERFECT GAMES: %d", saveData.perfectGames),
                SCREEN_W / 2, statY, 16, currentPalette.accent);
            statY += 20;
        }
        if (saveData.blitzHighScore > 0) {
            DrawTextCentered(TextFormat("BLITZ RECORD: %d", saveData.blitzHighScore),
                SCREEN_W / 2, statY, 16, currentPalette.warn);
            statY += 20;
        }
        int unlockedAch = 0;
        for (const auto& a : achievements) if (a.unlocked) unlockedAch++;
        if (unlockedAch > 0) {
            DrawTextCentered(TextFormat("ACHIEVEMENTS: %d / %d", unlockedAch, (int)achievements.size()),
                SCREEN_W / 2, statY, 16, Color{ 255, 215, 0, 255 });
            statY += 20;
        }

        struct MenuItem {
            std::string label;
            std::string key;
            bool enabled;
            Color color;
        };

        std::vector<MenuItem> items;
        items.push_back({ "START GAME", "ENTER", true, currentPalette.good });
        items.push_back({ "BLITZ MODE (60 sec)", "B", true, currentPalette.accent });
        items.push_back({ "SHOP", "S", true, currentPalette.warn });
        items.push_back({ "ACHIEVEMENTS", "A", true, Color{ 255, 215, 0, 255 } });
        items.push_back({ "TUTORIAL", "U", true, currentPalette.warn });
        if (saveData.expertUnlocked) {
            items.push_back({ "EXPERT MODE", "E", true, currentPalette.warn });
        }
        else {
            items.push_back({ "EXPERT MODE (locked)", "E", false, currentPalette.dim });
        }
        items.push_back({ TextFormat("THEME: %s [%d/%d]", THEMES[saveData.currentTheme].name.c_str(), saveData.currentTheme + 1, (int)THEMES.size()), "T", true, currentPalette.accent });
        items.push_back({ "QUIT", "F4", true, currentPalette.bad });

        int menuCount = (int)items.size();
        int startY = statY + 20;
        int itemHeight = 48;
        int spacing = 8;

        for (int i = 0; i < menuCount; i++) {
            const MenuItem& item = items[i];
            int y = startY + i * (itemHeight + spacing);
            bool selected = (i == menuSelection);

            float pulse = 0.0f;
            if (selected) pulse = (float)(0.5 + 0.5 * sin(GetTime() * 5.0));

            if (selected) {
                Rectangle bg = { 200.0f, (float)y - 4, (float)SCREEN_W - 400, (float)itemHeight + 8 };
                Color bgColor = currentPalette.panel;
                bgColor.a = (unsigned char)(180 + pulse * 60);
                DrawRectangleRounded(bg, 0.3f, 10, bgColor);

                Color glowColor = item.enabled ? item.color : currentPalette.dim;
                glowColor.a = (unsigned char)(100 + pulse * 155);
                DrawRectangleRoundedLines(bg, 0.3f, 10, 2.0f + pulse * 2.0f, glowColor);

                float arrowOffset = 15.0f - pulse * 10.0f;
                Color arrowColor = item.enabled ? item.color : currentPalette.dim;
                arrowColor.a = (unsigned char)(150 + pulse * 105);
                DrawText(">", (int)(bg.x + arrowOffset), y + 10, 26, arrowColor);
                DrawText("<", (int)(bg.x + bg.width - arrowOffset - 15), y + 10, 26, arrowColor);
            }

            int textSize = selected ? 22 : 18;
            Color textColor;
            if (!item.enabled) textColor = currentPalette.dim;
            else if (selected) textColor = WHITE;
            else textColor = item.color;

            if (selected && item.enabled) {
                Color textGlow = item.color;
                textGlow.a = (unsigned char)(80 + pulse * 120);
                DrawTextCentered(item.label, SCREEN_W / 2, y + 10, textSize + 2, textGlow);
            }
            DrawTextCentered(item.label, SCREEN_W / 2, y + 10, textSize, textColor);

            if (item.enabled) {
                Color keyColor = selected ? item.color : currentPalette.dim;
                DrawTextCentered("[" + item.key + "]", SCREEN_W / 2, y + 32, 12, keyColor);
            }
        }

        float hintPulse = (float)(0.7 + 0.3 * sin(GetTime() * 3.0));
        Color hintColor = currentPalette.dim;
        hintColor.a = (unsigned char)(255 * hintPulse);
        DrawTextCentered("UP/DOWN to navigate  |  ENTER to select  |  F4 to quit", SCREEN_W / 2, SCREEN_H - 25, 14, hintColor);
    }

    void Update() {
        float dt = GetFrameTime();
        if (bannerTimer > 0.0f) bannerTimer -= dt;
        if (glitchTimer > 0.0f) glitchTimer -= dt;
        if (achievementTimer > 0.0f) achievementTimer -= dt;
        if (menuAnimTimer > 0.0f) menuAnimTimer -= dt;
        if (soundIndicatorTimer > 0.0f) soundIndicatorTimer -= dt;

        UpdateShake(dt);
        UpdateHPAnimation(dt);
        UpdateFloatingTexts(dt);  // НОВОЕ

        UpdateParticles();
        UpdateCardAnimation(dt);
        UpdateCursor(dt);
        UpdateMatrixRain();

        if (state == ST_PLAY || state == ST_BLITZ) {
            player.totalTimePlayed += dt;
        }

        if (state == ST_MENU) {
            CheckKonamiCode();

            if (IsKeyPressed(KEY_UP)) {
                menuSelection--;
                if (menuSelection < 0) menuSelection = 7;
                PlaySoundSafe(soundClick, "click");
                menuAnimTimer = 0.3f;
            }
            if (IsKeyPressed(KEY_DOWN)) {
                menuSelection++;
                if (menuSelection > 7) menuSelection = 0;
                PlaySoundSafe(soundClick, "click");
                menuAnimTimer = 0.3f;
            }

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                menuButtonPressed = true;
                int itemY = 250 + menuSelection * 56;
                SpawnParticles(SCREEN_W / 2.0f, (float)itemY, currentPalette.good, 25, 6.0f);
                PlaySoundSafe(soundClick, "click");

                switch (menuSelection) {
                case 0: if (!saveData.tutorialCompleted) { state = ST_TUTORIAL; tutorialSlide = 0; }
                      else StartRun(); break;
                case 1: StartBlitz(); break;
                case 2: state = ST_SHOP; break;
                case 3: state = ST_ACHIEVEMENTS; break;
                case 4: state = ST_TUTORIAL; tutorialSlide = 0; break;
                case 5: if (saveData.expertUnlocked) { isExpertMode = true; StartRun(); } break;
                case 6: saveData.currentTheme = (saveData.currentTheme + 1) % (int)THEMES.size(); ApplyTheme(saveData.currentTheme); SaveGame(saveData); PlaySoundSafe(soundClick, "click"); break;
                case 7: CloseWindow(); break;
                }
                menuButtonPressed = false;
            }

            if (IsKeyPressed(KEY_B)) { menuSelection = 1; StartBlitz(); }
            if (IsKeyPressed(KEY_S)) { menuSelection = 2; state = ST_SHOP; PlaySoundSafe(soundClick, "click"); }
            if (IsKeyPressed(KEY_A)) { menuSelection = 3; state = ST_ACHIEVEMENTS; PlaySoundSafe(soundClick, "click"); }
            if (IsKeyPressed(KEY_U)) { menuSelection = 4; state = ST_TUTORIAL; tutorialSlide = 0; PlaySoundSafe(soundClick, "click"); }
            if (IsKeyPressed(KEY_E) && saveData.expertUnlocked) { menuSelection = 5; isExpertMode = true; StartRun(); }
            if (IsKeyPressed(KEY_T)) { menuSelection = 6; saveData.currentTheme = (saveData.currentTheme + 1) % (int)THEMES.size(); ApplyTheme(saveData.currentTheme); SaveGame(saveData); PlaySoundSafe(soundClick, "click"); }

            return;
        }

        if (state == ST_ACHIEVEMENTS) {
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_ENTER)) { state = ST_MENU; PlaySoundSafe(soundClick, "click"); }
            return;
        }

        if (state == ST_SHOP) {
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M)) { state = ST_MENU; PlaySoundSafe(soundClick, "click"); }
            for (int i = 0; i < 9; i++) if (IsKeyPressed(KEY_ONE + i)) BuyUpgrade(i);
            return;
        }

        if (state == ST_BLITZ) {
            blitzTimeLeft -= dt;
            if (blitzTimeLeft <= 0.0f) { blitzTimeLeft = 0.0f; EndBlitz(); return; }
            if (IsKeyPressed(KEY_ESCAPE)) { EndBlitz(); return; }
            if (cardAnimActive) return;
            if (IsKeyPressed(KEY_ONE))   ResolveBlitz(true);
            if (IsKeyPressed(KEY_TWO))   ResolveBlitz(false);
            if (IsKeyPressed(KEY_H) || IsKeyPressed(KEY_THREE)) UseHint();
            return;
        }

        if (state == ST_BLITZ_RESULT) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_B)) state = ST_MENU;
            return;
        }

        if (state == ST_TUTORIAL) {
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                tutorialSlide++;
                PlaySoundSafe(soundClick, "click");
                if (tutorialSlide >= 3) { saveData.tutorialCompleted = true; SaveGame(saveData); player.hints = TUTORIAL_HINTS; state = ST_MENU; }
            }
            if (IsKeyPressed(KEY_LEFT) && tutorialSlide > 0) { tutorialSlide--; PlaySoundSafe(soundClick, "click"); }
            if (IsKeyPressed(KEY_S)) { saveData.tutorialCompleted = true; SaveGame(saveData); state = ST_MENU; }
            if (IsKeyPressed(KEY_ESCAPE)) state = ST_MENU;
            return;
        }

        if (state == ST_GAMEOVER) {
            if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) { isExpertMode = false; StartRun(); }
            if (IsKeyPressed(KEY_ESCAPE)) state = ST_MENU;
            return;
        }

        if (state == ST_FEEDBACK) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) AdvanceAfterFeedback();
            return;
        }

        if (cardAnimActive) {
            timeLeft -= dt;
            if (timeLeft <= 0.0f) { timeLeft = 0.0f; OnTimeout(); }
            return;
        }

        timeLeft -= dt;
        if (timeLeft <= 0.0f) { timeLeft = 0.0f; OnTimeout(); return; }

        if (IsKeyPressed(KEY_ONE))   Resolve(true);
        if (IsKeyPressed(KEY_TWO))   Resolve(false);
        if (IsKeyPressed(KEY_H) || IsKeyPressed(KEY_THREE)) UseHint();
    }

    void Draw() {
        ClearBackground(currentPalette.bg);

        BeginMode2D(camera);
        DrawMatrixRain();

        if (state == ST_MENU) {
            DrawAnimatedMenu();
            DrawCustomCursor();
            if (!soundLoadStatus.empty()) DrawText(soundLoadStatus.c_str(), 10, SCREEN_H - 20, 11, Color{ 100, 255, 100, 200 });
            EndMode2D();
            return;
        }
        if (state == ST_TUTORIAL) { DrawTutorial(); DrawCustomCursor(); EndMode2D(); return; }
        if (state == ST_SHOP) { DrawShop(); DrawCustomCursor(); EndMode2D(); return; }
        if (state == ST_ACHIEVEMENTS) { DrawAchievements(); DrawCustomCursor(); EndMode2D(); return; }
        if (state == ST_BLITZ) { DrawBlitz(); RenderParticles(); RenderFloatingTexts(); DrawCustomCursor(); EndMode2D(); return; }
        if (state == ST_BLITZ_RESULT) { DrawBlitzResult(); DrawCustomCursor(); EndMode2D(); return; }

        DrawHUD(); DrawTimerBar(); DrawChallengeCard(); DrawButtons(); DrawBanner(); DrawFooter();

        if (glitchTimer > 0.0f) DrawGlitch();
        if (state == ST_FEEDBACK) DrawFeedback();
        if (state == ST_GAMEOVER) DrawGameOver();

        RenderParticles();
        RenderFloatingTexts();  // НОВОЕ: рисуем всплывающие тексты
        DrawCustomCursor();
        EndMode2D();

        if (achievementTimer > 0.0f && !newAchievementText.empty()) {
            DrawRectangle(0, 0, SCREEN_W, 60, Color{ 0, 0, 0, 200 });
            DrawTextCentered(newAchievementText, SCREEN_W / 2, 18, 24, Color{ 255, 215, 0, 255 });
        }

        if (soundIndicatorTimer > 0.0f && !lastSoundPlayed.empty()) {
            float alpha = soundIndicatorTimer / 0.8f;
            Color col = currentPalette.accent;
            col.a = (unsigned char)(255 * alpha);
            DrawText(("♪ " + lastSoundPlayed).c_str(), SCREEN_W - 110, 10, 16, col);
        }
    }

private:
    Player        player;
    GameState     state = ST_MENU;
    int           round = 0, lastIndex = -1;
    float         timeLeft = BASE_TIME, timeLimit = BASE_TIME, pendingTime = 0;
    bool          hintShown = false, bankrupt = false, isExpertMode = false;
    std::string   banner;
    float         bannerTimer = 0.0f, glitchTimer = 0.0f;
    SaveData      saveData;
    int           tutorialSlide = 0, konamiIndex = 0;
    float         blitzTimeLeft = BLITZ_TIME;
    int           blitzScore = 0;
    bool          feedbackGood = false;
    std::string   feedbackTitle;
    std::vector<std::string> feedbackLines;
    Challenge              cur;
    std::vector<Challenge> challenges;
    std::vector<RandomEvent> events;
    std::vector<Particle>  particles;
    std::vector<MatrixDrop> matrixDrops;
    std::vector<Upgrade>   upgrades;
    std::vector<Achievement> achievements;
    std::vector<FloatingText> floatingTexts;  // НОВОЕ
    std::mt19937           rng;
    Sound soundCorrect, soundWrong, soundNotify, soundClick, soundAchievement;
    bool  soundsLoaded = false;

    float cardAnimProgress = 1.0f;
    bool  cardAnimActive = false;
    float buttonsAnimProgress = 1.0f;

    Vector2 cursorPos = { SCREEN_W / 2.0f, SCREEN_H / 2.0f };
    Vector2 cursorTarget = { SCREEN_W / 2.0f, SCREEN_H / 2.0f };
    float cursorClickAnim = 0.0f;

    std::string newAchievementText = "";
    float achievementTimer = 0.0f;

    int menuSelection = 0;
    float menuAnimTimer = 0.0f;
    float menuPulse = 0.0f;
    bool menuButtonPressed = false;

    std::string soundLoadStatus = "";
    float soundIndicatorTimer = 0.0f;
    std::string lastSoundPlayed = "";

    float shakeIntensity = 0.0f;
    float shakeDuration = 0.0f;
    float shakeOffsetX = 0.0f;
    float shakeOffsetY = 0.0f;
    Camera2D camera = { { 0, 0 }, { 0, 0 }, 0.0f, 1.0f };

    float displayedHP = (float)MAX_INTEGRITY;
    float targetHP = (float)MAX_INTEGRITY;
    float hpDamageFlash = 0.0f;

    void BuyUpgrade(int index) {
        if (index < 0 || index >= (int)upgrades.size()) return;
        Upgrade& upg = upgrades[index];
        if (upg.owned) { banner = "ALREADY OWNED!"; bannerTimer = 2.0f; return; }
        if (player.money < upg.cost) { banner = "NOT ENOUGH MONEY!"; bannerTimer = 2.0f; PlaySoundSafe(soundWrong, "wrong"); return; }
        player.money -= upg.cost;
        upg.owned = true;
        saveData.upgradesOwned[index] = true;
        SaveGame(saveData);
        banner = "PURCHASED: " + upg.name + "!";
        bannerTimer = 3.0f;
        PlaySoundSafe(soundAchievement, "achievement");
        SpawnParticles(500.0f, 300.0f, currentPalette.good, 30, 6.0f);
        // НОВОЕ: всплывающий текст о покупке
        SpawnFloatingText(500.0f, 300.0f, "-" + std::string("$") + std::to_string(upg.cost), currentPalette.bad, 26, 1.5f);
        CheckAchievements();
    }

    void CheckKonamiCode() {
        if (IsKeyPressed(KEY_UP)) { if (konamiIndex == 0 || konamiIndex == 1) konamiIndex++; else konamiIndex = 0; }
        else if (IsKeyPressed(KEY_DOWN)) { if (konamiIndex == 2 || konamiIndex == 3) konamiIndex++; else konamiIndex = 0; }
        else if (IsKeyPressed(KEY_LEFT)) { if (konamiIndex == 4 || konamiIndex == 6) konamiIndex++; else konamiIndex = 0; }
        else if (IsKeyPressed(KEY_RIGHT)) { if (konamiIndex == 5 || konamiIndex == 7) konamiIndex++; else konamiIndex = 0; }
        else if (IsKeyPressed(KEY_B)) { if (konamiIndex == 8) konamiIndex++; else konamiIndex = 0; }
        else if (IsKeyPressed(KEY_A)) {
            if (konamiIndex == 9) { ActivateKonamiBonus(); konamiIndex = 0; }
            else konamiIndex = 0;
        }
    }

    void ActivateKonamiBonus() {
        if (!saveData.konamiUnlocked) {
            saveData.konamiUnlocked = true;
            player.money += 2000;
            banner = "KONAMI CODE ACTIVATED! +$2000 & GOLD THEME UNLOCKED!";
            bannerTimer = 5.0f;
            SaveGame(saveData);
            PlaySoundSafe(soundAchievement, "achievement");
            saveData.currentTheme = THEME_GOLD;
            ApplyTheme(THEME_GOLD);
            for (int i = 0; i < 5; i++) SpawnParticles((float)(200 + i * 150), (float)(200 + (i % 2) * 100), Color{ 255, 215, 0, 255 }, 40, 8.0f);
            CheckAchievements();
        }
        else {
            player.money += 2000;
            banner = "KONAMI CODE BONUS! +$2000";
            bannerTimer = 3.0f;
            PlaySoundSafe(soundAchievement, "achievement");
        }
    }

    void StartBlitz() {
        player.Reset();
        blitzTimeLeft = BLITZ_TIME;
        blitzScore = 0;
        hintShown = false;
        lastIndex = -1;
        particles.clear();
        floatingTexts.clear();
        state = ST_BLITZ;
        NextBlitzEvent();
    }

    void NextBlitzEvent() {
        int idx = RandInt(0, (int)challenges.size() - 1);
        if (challenges.size() > 1) while (idx == lastIndex) idx = RandInt(0, (int)challenges.size() - 1);
        lastIndex = idx;
        cur = challenges[idx];
        hintShown = false;
        StartCardAnimation();
    }

    void EndBlitz() {
        if (blitzScore > saveData.blitzHighScore) {
            saveData.blitzHighScore = blitzScore;
            SaveGame(saveData);
            PlaySoundSafe(soundAchievement, "achievement");
            for (int i = 0; i < 3; i++) SpawnParticles((float)(300 + i * 200), 350.0f, currentPalette.warn, 50, 7.0f);
        }
        CheckAchievements();
        state = ST_BLITZ_RESULT;
    }

    void ResolveBlitz(bool trusted) {
        bool good = (trusted && !cur.malicious) || (!trusted && cur.malicious);
        if (good) {
            PlaySoundSafe(soundCorrect, "correct");
            blitzScore++;
            player.streak++;
            SpawnParticles(500.0f, 300.0f, currentPalette.good, 20, 4.0f);
            // НОВОЕ: всплывающий текст в блице
            SpawnFloatingText(500.0f, 130.0f, "+1", currentPalette.good, 30, 1.0f);
            if (player.streak > 0 && player.streak % 5 == 0) SpawnParticles(500.0f, 300.0f, currentPalette.warn, 40, 6.0f);
        }
        else {
            PlaySoundSafe(soundWrong, "wrong");
            player.streak = 0;
            TriggerShake(10.0f, 0.3f);
            // НОВОЕ: красный всплывающий текст при ошибке
            SpawnFloatingText(500.0f, 130.0f, "WRONG!", currentPalette.bad, 30, 1.0f);
        }
        NextBlitzEvent();
    }

    int RandInt(int lo, int hi) { std::uniform_int_distribution<int> d(lo, hi); return d(rng); }
    bool Chance(int percent) { return RandInt(1, 100) <= percent; }

    void LoadData() {
        challenges = {
            { CH_EMAIL, "support@steam-help.ru", "Your Steam account has been locked!\nConfirm your identity here: http://steam-login.xyz/verify", true, "The domain 'steam-login.xyz' is not owned by Steam.", "Phishing: fake domain + fake urgency." },
            { CH_EMAIL, "boss@company.com", "Hi! Project call tomorrow at 3 PM.\nThe invite is already in your calendar.", false, "Internal company domain, no credential request.", "Legit: normal work message from an internal address." },
            { CH_EMAIL, "noreply@lottery-intl.com", "CONGRATULATIONS! You won an iPhone 15!\nClaim your prize: http://prize-win.net/claim", true, "You never entered any lottery. Free prize = bait.", "Phishing: classic 'you won a prize' scam." },
            { CH_EMAIL, "colleague@company.com", "November report is attached.\nPlease review it before the meeting.", false, "Known coworker, expected context, no links.", "Legit: ordinary internal communication." },
            { CH_EMAIL, "security@sber-bank-verify.ru", "Suspicious transaction detected!\nEnter your card PIN to cancel it: http://sberbank-secure.info", true, "A real bank never asks for a PIN by e-mail.", "Phishing: banks never request PINs or full card data." },
            { CH_EMAIL, "no-reply@accounts.google.com", "New sign-in to your account from Chrome on Windows.\nIf this was you, no action is needed.", false, "Real Google domain and no action requested.", "Legit: informational security notice." },
            { CH_EMAIL, "ceo@yourcompany-internal.net", "I am in a meeting right now.\nPlease buy $5000 in gift cards and send me the codes ASAP.", true, "Real CEO would never ask for gift cards by email.", "BEC (Business Email Compromise): spoofed executive email." },
            { CH_EMAIL, "hr@yourcompany.com", "Please review the updated remote work policy.\nDocument attached as PDF.", false, "Internal HR domain, expected HR communication.", "Legit: routine HR announcement." },
            { CH_EMAIL, "invoices@amaz0n-orders.com", "Your order #78231 was charged $1,299.\nIf this wasn't you, call our support: +1-800-555-0199", true, "Domain 'amaz0n-orders.com' uses zero instead of 'o'.", "Phishing: typosquatting of Amazon domain." },
            { CH_EMAIL, "security@linkedin.com", "Someone viewed your profile 5 times today.\nSee who it was: https://linkedin.com/viewers", false, "Real linkedin.com domain, no data requested.", "Legit: standard LinkedIn notification." },
            { CH_EMAIL, "recruiter@top-jobs.com", "We found your profile! $150k/year remote position.\nClick to apply: http://top-jobs-apply.ru/submit", true, "Unsolicited job offer with suspicious domain.", "Fake job offer: too good to be true salary." },
            { CH_EMAIL, "charity@help-children.org", "URGENT: Children need your help!\nDonate $50 now: http://help-children-donate.com", true, "Emotional manipulation + urgent donation request.", "Fake charity: verify before donating." },
            { CH_EMAIL, "crypto@bitcoin-invest.pro", "Guaranteed 300% returns in 30 days!\nInvest now: http://bitcoin-invest.pro/deposit", true, "Guaranteed high returns = classic scam.", "Cryptocurrency scam: no guaranteed returns exist." },
            { CH_EMAIL, "friend@facebook.com", "Hey! Check out this video of you!\nhttp://facebook-video-watch.ru/play", true, "Friends don't send suspicious links via email.", "Social engineering: fake friend message." },
            { CH_EMAIL, "admin@university.edu", "Your tuition payment is overdue.\nPay immediately to avoid suspension: http://university-pay.ru", true, "Universities use official .edu domains.", "Fake university: check official portal." },
            { CH_EMAIL, "it-support@yourcompany.com", "Hi, your password expires today.\nPlease verify your credentials: http://company-login.ru/verify", true, "IT never asks for passwords via email links.", "Spear phishing: fake IT department." },
            { CH_EMAIL, "legal@court-notice.ru", "You have been summoned to court.\nDownload the documents: http://court-docs.ru/case123", true, "Courts don't send summonses by email.", "Fake legal notice: scare tactic." },
            { CH_EMAIL, "noreply@netflix-billing.com", "Your Netflix subscription payment failed.\nUpdate your card: http://netflix-update.ru/pay", true, "Domain is not netflix.com.", "Fake subscription renewal: credential theft." },
            { CH_EMAIL, "delivery@fedex-tracking.net", "Your package couldn't be delivered.\nPay the $2.99 fee: http://fedex-fee.ru/pay", true, "FedEx uses fedex.com, not fedex-tracking.net.", "Fake delivery fee scam." },
            { CH_EMAIL, "security@paypal-verify.com", "Unusual activity on your PayPal account.\nConfirm your identity: http://paypal-confirm.ru/verify", true, "PayPal uses paypal.com only.", "Fake PayPal security alert." },
            { CH_CALL, "Unknown number", "Hello, this is your bank's security department.\nWe see a suspicious transfer. Read me the code from the SMS.", true, "Nobody legitimate ever needs your SMS code.", "Vishing: SMS code = account takeover." },
            { CH_CALL, "+1 (555) 019-22", "Hi, I'm Ivan from IT support.\nDictate your mail password, I need to fix your account.", true, "IT support never asks for your password.", "Vishing: password harvesting under a fake pretext." },
            { CH_CALL, "Courier service", "Hello, this is delivery. Order #4521.\nThe courier arrives in about 30 minutes.", false, "No money, no codes, no personal data requested.", "Legit: plain delivery notification." },
            { CH_CALL, "Family number (spoofed?)", "Mom, it's me! I'm in trouble.\nSend 50,000 to this number right now, I'll explain later.", true, "Urgency + money + 'don't tell anyone' = scam.", "Vishing: 'relative in trouble' scheme, possibly AI voice." },
            { CH_CALL, "+1-800-MICROSOFT", "This is Microsoft Support. We detected a virus on your PC.\nPlease download AnyDesk so we can fix it remotely.", true, "Microsoft never calls users proactively.", "Tech support scam: remote access tool = full PC takeover." },
            { CH_CALL, "IRS Tax Department", "You owe $4,800 in unpaid taxes.\nPay immediately with a prepaid Visa card or we will freeze your accounts.", true, "IRS never demands payment by prepaid card.", "Government impersonation scam." },
            { CH_CALL, "Your doctor's office", "Hello, this is Dr. Smith's clinic.\nYour prescription is ready. Please confirm your date of birth and insurance number.", false, "Clinics do verify patient identity by phone.", "Legit: routine medical call (verify by calling back)." },
            { CH_CALL, "Romance scammer", "I love you so much! I'm stuck abroad.\nPlease send $5000 for my flight ticket.", true, "Online romance + urgent money request = scam.", "Romance scam: never send money to online partners." },
            { CH_CALL, "Fake lawyer", "You've been selected for a $50,000 lawsuit settlement!\nPay $500 processing fee to claim it.", true, "You must pay to receive money = scam.", "Advance fee fraud: never pay to claim prizes." },
            { CH_CALL, "Tech support (new)", "Your computer is sending viruses to other PCs!\nWe need remote access to fix it immediately.", true, "Unsolicited tech support calls are always scams.", "Tech support scam: hang up and call official support." },
            { CH_CALL, "SIM swap attempt", "Hello, this is your mobile carrier.\nWe need to verify your account. What's your birth date and SSN?", true, "Carriers don't ask for SSN over the phone.", "SIM swapping: never give personal info to callers." },
            { CH_CALL, "Bank callback (spoofed)", "Hello, this is your bank calling back as requested.\nTo verify it's you, please read the 6-digit code from your SMS.", true, "Banks never ask for SMS codes even on callbacks.", "Vishing: fake callback to steal 2FA code." },
            { CH_CALL, "AI voice clone", "Hey, it's your brother. I lost my phone and wallet.\nCan you send $200 to this number? I'll pay you back tomorrow.", true, "Verify by calling the real number back.", "AI voice cloning scam: deepfake audio." },
            { CH_CALL, "Debt collector", "This is a legal notice. You owe $3,500 in unpaid bills.\nPay now via wire transfer or we will send police.", true, "Real debt collectors don't threaten police.", "Fake debt collector: intimidation scam." },
            { CH_CALL, "Survey scam", "Congratulations! You've been selected for a paid survey.\nJust provide your credit card for the $5 participation fee.", true, "Paid surveys never ask for credit cards.", "Survey scam: card data theft." },
            { CH_CALL, "Prize notification", "You've won a $10,000 shopping spree!\nTo claim, pay the $50 shipping fee first.", true, "You can't win a prize you didn't enter.", "Fake prize notification scam." },
            { CH_CALL, "Insurance renewal", "Your car insurance expires today.\nPlease provide your card number to renew over the phone.", true, "Insurance companies don't take cards over unsolicited calls.", "Fake insurance renewal scam." },
            { CH_CALL, "Utility company", "Your electricity will be shut off in 2 hours unless you pay now.\nWe accept prepaid cards only.", true, "Utility companies don't demand prepaid cards.", "Fake utility shut-off threat." },
            { CH_CALL, "Hotel reservation", "We're calling to confirm your hotel booking.\nPlease verify your credit card details.", false, "Hotels do sometimes call to verify bookings.", "Legit: verify by calling hotel back directly." },
            { CH_CALL, "School nurse", "Hello, this is the school nurse. Your child has a fever.\nPlease come pick them up.", false, "Schools do call parents about sick children.", "Legit: verify by calling school office." },
            { CH_LINK, "Link found in a message", "http://google.com-safe-login.com/auth", true, "The real domain is 'com-safe-login.com', not google.com.", "Malicious: brand name placed in a subdomain trick." },
            { CH_LINK, "Link found in a message", "https://github.com/user/project", false, "HTTPS + the real github.com domain.", "Safe: legitimate well-known host." },
            { CH_LINK, "Link found in a message", "http://vk-gift.ru/win", true, "Not the real VK domain, 'gift' bait, no HTTPS.", "Malicious: fake giveaway domain." },
            { CH_LINK, "Link found in a message", "https://en.cppreference.com/w/cpp", false, "Official C++ documentation site.", "Safe: trusted educational resource." },
            { CH_LINK, "Link found in a message", "http://192.168.13.77:8080/invoice.exe", true, "Raw IP + executable download = red flag.", "Malicious: direct malware payload." },
            { CH_LINK, "QR code on a parking meter", "https://pay-parking-city.info/scan?id=8821", true, "Real city parking uses official .gov domain.", "Quishing: fake QR code on physical object." },
            { CH_LINK, "Browser popup", "https://chrome-update-now.com/install", true, "Chrome updates only via the browser itself, not websites.", "Fake browser update: installs adware." },
            { CH_LINK, "Link in a news article", "https://www.bbc.com/news/world-65432100", false, "Real bbc.com domain, HTTPS, expected news URL.", "Safe: legitimate news source." },
            { CH_LINK, "SMS from 'DHL'", "http://dhl-parcel-fee.ru/pay?track=RU9921", true, "Real DHL uses dhl.com, not dhl-parcel-fee.ru.", "Smishing: SMS with malicious payment link." },
            { CH_LINK, "Link in a job posting", "https://drive.google.com/file/d/1AbC.../view", false, "Real Google Drive share link, HTTPS.", "Safe: standard file sharing (still verify the sender)." },
            { CH_LINK, "Fake WiFi hotspot", "http://free-airport-wifi.com/login", true, "Free WiFi login pages can steal credentials.", "Fake WiFi: use mobile data or VPN instead." },
            { CH_LINK, "Malicious browser extension", "https://chrome-extension-free-tools.com/install", true, "Only install extensions from official Chrome Web Store.", "Malicious extension: steals browsing data." },
            { CH_LINK, "Ransomware link", "http://free-movie-download.ru/get.exe", true, "Free movie downloads often contain ransomware.", "Ransomware: encrypts your files and demands payment." },
            { CH_LINK, "Deepfake video link", "http://viral-video-trending.com/watch", true, "Trending video links often lead to malware.", "Deepfake/malware: verify before clicking trending links." },
            { CH_LINK, "Fake software update", "http://adobe-flash-update.com/install", true, "Flash is discontinued; real updates come from official sources.", "Fake update: installs malware instead of updates." },
            { CH_LINK, "Shortened URL in DM", "https://bit.ly/3xYz9Qw", true, "Shortened URLs hide the real destination.", "Suspicious: never click shortened links from strangers." },
            { CH_LINK, "Fake login page", "http://facebook-login-secure.com/auth", true, "Facebook uses facebook.com only.", "Fake login page: credential harvesting." },
            { CH_LINK, "Fake CAPTCHA", "http://verify-human-now.com/captcha", true, "CAPTCHAs are served by the site itself, not external pages.", "Fake CAPTCHA: installs malware." },
            { CH_LINK, "Event ticket link", "http://tickets-concert-sale.ru/buy", true, "Real ticket vendors use official domains.", "Fake ticket scam: pay and get nothing." },
            { CH_LINK, "Coupon code link", "http://amazon-coupons-2024.com/deal", true, "Amazon coupons are on amazon.com only.", "Fake coupon: phishing site." }
        };
        events = {
            { "BONUS TIME",     "time",        5, "+5 seconds on the clock!" },
            { "DOUBLE SCORE",   "multiplier",  2, "Next answer gives x2 rewards!" },
            { "SYSTEM GLITCH",  "time",       -3, "-3 seconds! Screen unstable..." },
            { "FREE HINT",      "hint",        1, "+1 hint added!" },
            { "COMBO PAYOUT",   "money",     500, "+$500 bonus!" }
        };
    }

    void DrawTutorial() {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, currentPalette.bg);
        DrawTextCentered("TUTORIAL - CYBER THREAT BASICS", SCREEN_W / 2, 30, 36, currentPalette.accent);
        DrawTextCentered(TextFormat("Slide %d of 3", tutorialSlide + 1), SCREEN_W / 2, 75, 20, currentPalette.dim);
        Rectangle progBg = { 100.0f, 105.0f, (float)SCREEN_W - 200.0f, 8.0f };
        DrawRectangleRounded(progBg, 0.5f, 4, currentPalette.panel2);
        Rectangle progFill = progBg;
        progFill.width = progBg.width * ((float)(tutorialSlide + 1) / 3.0f);
        DrawRectangleRounded(progFill, 0.5f, 4, currentPalette.accent);
        Rectangle card = { 80.0f, 130.0f, (float)SCREEN_W - 160.0f, 450.0f };
        DrawPanel(card, currentPalette.panel, currentPalette.panel2);
        int contentX = (int)card.x + 30, contentY = (int)card.y + 30;
        if (tutorialSlide == 0) {
            DrawText("1. PHISHING EMAILS", contentX, contentY, 32, currentPalette.accent); contentY += 50;
            DrawText("What to look for:", contentX, contentY, 22, currentPalette.warn); contentY += 35;
            DrawText("> Urgent language: 'ACT NOW!'", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Fake sender domain", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Requests for passwords/PIN", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Suspicious links", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Too good to be true", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
        }
        else if (tutorialSlide == 1) {
            DrawText("2. VISHING (PHONE SCAMS)", contentX, contentY, 32, currentPalette.warn); contentY += 50;
            DrawText("What to look for:", contentX, contentY, 22, currentPalette.warn); contentY += 35;
            DrawText("> Asks for SMS codes", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Pressure tactics", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Payment via gift cards", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Spoofed numbers", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> AI voice clones", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
        }
        else {
            DrawText("3. MALICIOUS LINKS", contentX, contentY, 32, currentPalette.good); contentY += 50;
            DrawText("What to look for:", contentX, contentY, 22, currentPalette.warn); contentY += 35;
            DrawText("> Typosquatting (amaz0n)", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Subdomain tricks", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> No HTTPS", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> QR codes on objects", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
            DrawText("> Shortened URLs", contentX + 10, contentY, 18, currentPalette.text); contentY += 28;
        }
        float btnY = 600.0f;
        Rectangle btnPrev = { 100.0f, btnY, 200.0f, 50.0f };
        if (DrawButton(btnPrev, "PREV [LEFT]", currentPalette.dim, tutorialSlide > 0, "")) if (tutorialSlide > 0) tutorialSlide--;
        Rectangle btnNext = { 350.0f, btnY, 200.0f, 50.0f };
        if (DrawButton(btnNext, (tutorialSlide < 2) ? "NEXT [RIGHT]" : "FINISH [ENTER]", currentPalette.good, true, "")) {
            tutorialSlide++;
            if (tutorialSlide >= 3) { saveData.tutorialCompleted = true; SaveGame(saveData); player.hints = TUTORIAL_HINTS; state = ST_MENU; }
        }
        Rectangle btnSkip = { 600.0f, btnY, 200.0f, 50.0f };
        if (DrawButton(btnSkip, "SKIP [S]", currentPalette.bad, true, "")) { saveData.tutorialCompleted = true; SaveGame(saveData); state = ST_MENU; }
        DrawTextCentered("LEFT/RIGHT to navigate  |  ENTER to continue  |  S to skip  |  ESC to exit", SCREEN_W / 2, 670, 16, currentPalette.dim);
    }

    void DrawShop() {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, currentPalette.bg);
        DrawTextCentered("UPGRADE SHOP", SCREEN_W / 2, 30, 48, currentPalette.accent);
        DrawTextCentered("Spend your money on permanent upgrades", SCREEN_W / 2, 85, 20, currentPalette.dim);
        DrawTextCentered(TextFormat("YOUR MONEY: $%d", player.money), SCREEN_W / 2, 115, 26, currentPalette.good);
        int colWidth = 420;
        int startX1 = 60;
        int startX2 = SCREEN_W - colWidth - 60;
        int startY = 160;
        int itemHeight = 75;
        int spacing = 10;
        for (int i = 0; i < (int)upgrades.size(); i++) {
            const Upgrade& upg = upgrades[i];
            int col = (i < 5) ? 0 : 1;
            int row = (i < 5) ? i : (i - 5);
            int x = (col == 0) ? startX1 : startX2;
            int y = startY + row * (itemHeight + spacing);
            Rectangle card = { (float)x, (float)y, (float)colWidth, (float)itemHeight };
            Color cardColor = upg.owned ? Color{ 40, 60, 40, 255 } : currentPalette.panel;
            DrawPanel(card, cardColor, currentPalette.panel2);
            int keyNum = i + 1;
            DrawText(TextFormat("[%d]", keyNum), (int)card.x + 15, (int)card.y + 15, 20, currentPalette.dim);
            Color nameColor = upg.owned ? currentPalette.good : currentPalette.text;
            DrawText(upg.name.c_str(), (int)card.x + 50, (int)card.y + 15, 20, nameColor);
            DrawText(upg.description.c_str(), (int)card.x + 50, (int)card.y + 42, 14, currentPalette.dim);
            if (upg.owned) {
                DrawText("OWNED", (int)card.x + card.width - 100, (int)card.y + 28, 18, currentPalette.good);
            }
            else {
                Color priceColor = player.money >= upg.cost ? currentPalette.good : currentPalette.bad;
                DrawText(TextFormat("$%d", upg.cost), (int)card.x + card.width - 100, (int)card.y + 28, 18, priceColor);
            }
        }
        DrawTextCentered("Press [1-9] to buy  |  [ESC] or [M] to return", SCREEN_W / 2, SCREEN_H - 40, 18, currentPalette.dim);
    }

    void DrawAchievements() {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, currentPalette.bg);
        DrawTextCentered("ACHIEVEMENTS", SCREEN_W / 2, 30, 48, currentPalette.accent);
        int unlocked = 0;
        for (const auto& a : achievements) if (a.unlocked) unlocked++;
        DrawTextCentered(TextFormat("Unlocked: %d / %d", unlocked, (int)achievements.size()),
            SCREEN_W / 2, 85, 22, currentPalette.warn);
        Rectangle progBg = { 100.0f, 115.0f, (float)SCREEN_W - 200.0f, 10.0f };
        DrawRectangleRounded(progBg, 0.5f, 5, currentPalette.panel2);
        Rectangle progFill = progBg;
        progFill.width = progBg.width * ((float)unlocked / (float)achievements.size());
        DrawRectangleRounded(progFill, 0.5f, 5, currentPalette.good);
        int colWidth = 420;
        int startX1 = 60;
        int startX2 = SCREEN_W - colWidth - 60;
        int startY = 145;
        int itemHeight = 70;
        int spacing = 8;
        for (int i = 0; i < (int)achievements.size(); i++) {
            const Achievement& ach = achievements[i];
            int col = (i < 5) ? 0 : 1;
            int row = (i < 5) ? i : (i - 5);
            int x = (col == 0) ? startX1 : startX2;
            int y = startY + row * (itemHeight + spacing);
            Rectangle card = { (float)x, (float)y, (float)colWidth, (float)itemHeight };
            Color cardColor = ach.unlocked ? Color{ 50, 50, 80, 255 } : Color{ 30, 30, 40, 255 };
            Color borderColor = ach.unlocked ? Color{ 255, 215, 0, 255 } : currentPalette.panel2;
            DrawPanel(card, cardColor, borderColor);
            std::string icon = ach.unlocked ? "[V]" : "[ ]";
            Color iconColor = ach.unlocked ? currentPalette.good : currentPalette.dim;
            DrawText(icon.c_str(), (int)card.x + 15, (int)card.y + 15, 22, iconColor);
            Color nameColor = ach.unlocked ? Color{ 255, 215, 0, 255 } : currentPalette.dim;
            DrawText(ach.name.c_str(), (int)card.x + 50, (int)card.y + 12, 20, nameColor);
            DrawText(ach.description.c_str(), (int)card.x + 50, (int)card.y + 38, 14,
                ach.unlocked ? currentPalette.text : currentPalette.dim);
        }
        DrawTextCentered("Press [A] or [ESC] to return", SCREEN_W / 2, SCREEN_H - 40, 18, currentPalette.dim);
    }

    void StartRun() { Reset(); state = ST_PLAY; NextRound(); }

    void NextRound() {
        round++; hintShown = false;
        int idx = RandInt(0, (int)challenges.size() - 1);
        if (challenges.size() > 1) while (idx == lastIndex) idx = RandInt(0, (int)challenges.size() - 1);
        lastIndex = idx; cur = challenges[idx];
        MaybeRandomEvent();
        float baseTime = isExpertMode ? BASE_TIME * 0.6f : BASE_TIME;
        timeLimit = baseTime + (float)pendingTime;
        if (timeLimit < 5.0f) timeLimit = 5.0f;
        pendingTime = 0; timeLeft = timeLimit;
        if (isExpertMode) player.hints = 0;
        state = ST_PLAY;
        StartCardAnimation();
    }

    void MaybeRandomEvent() {
        if (!Chance(EVENT_CHANCE)) return;
        const RandomEvent& ev = events[RandInt(0, (int)events.size() - 1)];
        banner = "RANDOM EVENT: " + ev.name + "  -  " + ev.msg;
        bannerTimer = 3.0f;
        PlaySoundSafe(soundNotify, "notify");
        if (ev.effect == "time") { pendingTime += ev.value; if (ev.value < 0) glitchTimer = 0.6f; }
        else if (ev.effect == "multiplier") player.multiplier = ev.value;
        else if (ev.effect == "hint") player.hints += ev.value;
        else if (ev.effect == "money") {
            player.money += ev.value;
            // НОВОЕ: всплывающий текст при событии с деньгами
            SpawnFloatingText(500.0f, 200.0f, "+$" + std::to_string(ev.value), currentPalette.warn, 28, 1.8f);
        }
    }

    void UseHint() {
        if (hintShown) return;
        if (player.hints <= 0) { banner = "NO HINTS LEFT!"; bannerTimer = 1.5f; return; }
        player.hints--; hintShown = true; PlaySoundSafe(soundClick, "click");
    }

    void Resolve(bool trusted) {
        bool good = (trusted && !cur.malicious) || (!trusted && cur.malicious);
        ApplyResult(good, false);
    }

    void OnTimeout() { ApplyResult(false, true); }

    void ApplyResult(bool good, bool timeout) {
        std::string oldRank = player.RankName();
        int oldLevel = player.level;
        feedbackLines.clear(); feedbackGood = good;
        int penaltyMult = isExpertMode ? 2 : 1;

        float responseTime = BASE_TIME - timeLeft;
        if (responseTime < player.fastestResponse) player.fastestResponse = (int)responseTime;

        if (cur.type == CH_EMAIL) player.emailTotal++;
        else if (cur.type == CH_CALL) player.callTotal++;
        else if (cur.type == CH_LINK) player.linkTotal++;

        if (good) {
            PlaySoundSafe(soundCorrect, "correct");
            player.streak++;
            player.consecutiveCorrect++;
            if (player.consecutiveCorrect > player.maxConsecutiveCorrect) {
                player.maxConsecutiveCorrect = player.consecutiveCorrect;
            }
            player.totalCorrectInRun++;

            if (cur.type == CH_EMAIL) player.emailCorrect++;
            else if (cur.type == CH_CALL) player.callCorrect++;
            else if (cur.type == CH_LINK) player.linkCorrect++;

            SpawnParticles(500.0f, 300.0f, currentPalette.good, 25, 5.0f);
            SpawnParticles(500.0f, 300.0f, WHITE, 10, 3.0f);
            if (player.combo > 0 && (player.combo + 1) % 5 == 0) {
                for (int i = 0; i < 3; i++) {
                    SpawnParticles(200.0f + (float)i * 300, 250.0f, currentPalette.warn, 30, 7.0f);
                }
            }
            int baseMoney = (cur.type == CH_CALL) ? 250 : (cur.type == CH_EMAIL ? 200 : 150);
            int baseXP = (cur.type == CH_CALL) ? 15 : 10;
            float speed = timeLeft / timeLimit;
            int speedBonus = (speed > 0.6f) ? 100 : (speed > 0.3f ? 50 : 0);
            if (saveData.upgradesOwned[7]) {
                speedBonus = (int)(speedBonus * 1.2f);
                baseMoney = (int)(baseMoney * 1.2f);
            }
            int moneyGain = (baseMoney + speedBonus) * player.multiplier;
            int xpGain = baseXP * player.multiplier;
            if (saveData.upgradesOwned[4]) xpGain *= 2;
            player.money += moneyGain;
            player.combo++;
            player.bestCombo = std::max(player.bestCombo, player.combo);
            player.correct++;
            player.AddXP(xpGain);
            if (cur.type == CH_EMAIL && cur.malicious) player.detectedPhishing = true;
            if (cur.type == CH_CALL && cur.malicious) player.detectedCall = true;
            if (cur.type == CH_LINK && cur.malicious) player.detectedLink = true;
            if (!cur.malicious) player.detectedLegit = true;
            feedbackTitle = timeout ? "TOO SLOW" : "CORRECT!";
            feedbackLines.push_back(TextFormat("+$%d   + %d XP", moneyGain, xpGain));
            if (speedBonus > 0) feedbackLines.push_back(TextFormat("Speed bonus: +$%d", speedBonus * player.multiplier));
            if (player.multiplier > 1) feedbackLines.push_back(TextFormat("Multiplier applied: x%d", player.multiplier));
            if (player.combo > 0 && player.combo % 5 == 0) {
                player.money += 300; player.AddXP(50);
                feedbackLines.push_back(TextFormat("COMBO x%d!  +$300  +50 XP", player.combo));
            }

            // НОВОЕ: всплывающие тексты при заработке
            SpawnFloatingText(SCREEN_W / 2.0f, 130.0f, "+$" + std::to_string(moneyGain), currentPalette.good, 30, 1.5f);
            SpawnFloatingText(SCREEN_W / 2.0f + 150.0f, 160.0f, "+" + std::to_string(xpGain) + " XP", currentPalette.accent, 22, 1.5f);

            // Бонусный текст при комбо
            if (player.combo > 0 && player.combo % 5 == 0) {
                SpawnFloatingText(SCREEN_W / 2.0f, 100.0f, "COMBO x" + std::to_string(player.combo) + "!", Color{ 255, 215, 0, 255 }, 32, 2.0f);
            }
        }
        else {
            TriggerShake(12.0f, 0.35f);

            if (player.shieldActive) {
                player.shieldActive = false;
                banner = "SHIELD ABSORBED THE HIT!";
                bannerTimer = 2.0f;
                PlaySoundSafe(soundAchievement, "achievement");
                SpawnParticles(500.0f, 300.0f, currentPalette.accent, 40, 7.0f);
                state = ST_FEEDBACK;
                feedbackTitle = "SHIELD ACTIVATED!";
                feedbackLines.clear();
                feedbackLines.push_back("Your Shield absorbed this mistake!");
                feedbackLines.push_back("");
                feedbackLines.push_back(cur.explain);
                player.consecutiveCorrect = 0;
                return;
            }
            PlaySoundSafe(soundWrong, "wrong");
            player.streak = 0;
            player.consecutiveCorrect = 0;
            int penalty = timeout ? 250 : ((cur.type == CH_CALL) ? 400 : (cur.type == CH_EMAIL ? 300 : 350));
            penalty *= penaltyMult;
            int hpLoss = (timeout ? 15 : 25) * penaltyMult;
            player.money = std::max(0, player.money - penalty);
            player.integrity -= hpLoss;
            if (player.integrity < 0) player.integrity = 0;
            player.combo = 0; player.wrong++;
            feedbackTitle = timeout ? "TIME'S UP!" : "WRONG!";
            feedbackLines.push_back(TextFormat("-$%d   -%d HP   combo reset", penalty, hpLoss));

            TriggerHPDamage();

            // НОВОЕ: всплывающие тексты при потере
            SpawnFloatingText(SCREEN_W / 2.0f, 130.0f, "-$" + std::to_string(penalty), currentPalette.bad, 30, 1.5f);
            SpawnFloatingText(SCREEN_W / 2.0f + 150.0f, 160.0f, "-" + std::to_string(hpLoss) + " HP", currentPalette.hp, 22, 1.5f);
        }

        feedbackLines.push_back("");
        feedbackLines.push_back(cur.explain);

        std::string threatType;
        if (cur.type == CH_EMAIL) {
            threatType = cur.malicious ? "[PHISHING EMAIL]" : "[LEGITIMATE EMAIL]";
        }
        else if (cur.type == CH_CALL) {
            threatType = cur.malicious ? "[VISHING CALL]" : "[LEGITIMATE CALL]";
        }
        else {
            threatType = cur.malicious ? "[MALICIOUS LINK]" : "[SAFE LINK]";
        }
        feedbackLines.push_back("THREAT TYPE: " + threatType);

        if (player.level > oldLevel) feedbackLines.push_back(TextFormat("LEVEL UP!  You are now level %d", player.level));
        if (player.RankName() != oldRank) feedbackLines.push_back("NEW RANK: " + player.RankName());
        player.multiplier = 1; hintShown = false;
        if (player.money <= 0 || player.integrity <= 0) bankrupt = true;
        state = ST_FEEDBACK;
        CheckAchievements();
    }

    void AdvanceAfterFeedback() {
        if (bankrupt || round >= MAX_ROUNDS) {
            if (player.wrong == 0 && round == MAX_ROUNDS) {
                saveData.perfectGames++;
                PlaySoundSafe(soundAchievement, "achievement");
                for (int i = 0; i < 5; i++) {
                    SpawnParticles((float)(150 + i * 170), (float)(200 + (i % 2) * 150), currentPalette.accent, 40, 8.0f);
                }
            }
            if (player.money > saveData.bestMoney) {
                saveData.bestMoney = player.money;
                saveData.bestRank = player.RankName();
                if (!isExpertMode) saveData.expertUnlocked = true;
            }
            SaveGame(saveData);
            CheckAchievements();
            state = ST_GAMEOVER;
        }
        else NextRound();
    }

    void DrawStatsChart(int startX, int startY, int width, int height) {
        float emailPct = player.emailTotal > 0 ? (float)player.emailCorrect / player.emailTotal * 100.0f : 0.0f;
        float callPct = player.callTotal > 0 ? (float)player.callCorrect / player.callTotal * 100.0f : 0.0f;
        float linkPct = player.linkTotal > 0 ? (float)player.linkCorrect / player.linkTotal * 100.0f : 0.0f;

        auto getColor = [](float pct) -> Color {
            if (pct >= 70.0f) return Color{ 60, 220, 130, 255 };
            else if (pct >= 50.0f) return Color{ 255, 190, 60, 255 };
            else return Color{ 240, 70, 90, 255 };
            };

        int barWidth = width / 4;
        int spacing = (width - barWidth * 3) / 4;
        int maxBarHeight = height - 40;

        int emailBarHeight = (int)(maxBarHeight * emailPct / 100.0f);
        Rectangle emailBar = { (float)(startX + spacing), (float)(startY + maxBarHeight - emailBarHeight),
                              (float)barWidth, (float)emailBarHeight };
        DrawRectangleRounded(emailBar, 0.2f, 4, getColor(emailPct));
        DrawText(TextFormat("%.0f%%", emailPct), (int)emailBar.x + barWidth / 2 - 15, (int)emailBar.y - 20, 16, getColor(emailPct));
        DrawText("EMAIL", (int)emailBar.x + barWidth / 2 - 20, startY + maxBarHeight + 5, 14, currentPalette.dim);
        DrawText(TextFormat("(%d/%d)", player.emailCorrect, player.emailTotal),
            (int)emailBar.x + barWidth / 2 - 20, startY + maxBarHeight + 22, 12, currentPalette.dim);

        int callBarHeight = (int)(maxBarHeight * callPct / 100.0f);
        Rectangle callBar = { (float)(startX + spacing + barWidth + spacing), (float)(startY + maxBarHeight - callBarHeight),
                             (float)barWidth, (float)callBarHeight };
        DrawRectangleRounded(callBar, 0.2f, 4, getColor(callPct));
        DrawText(TextFormat("%.0f%%", callPct), (int)callBar.x + barWidth / 2 - 15, (int)callBar.y - 20, 16, getColor(callPct));
        DrawText("CALL", (int)callBar.x + barWidth / 2 - 15, startY + maxBarHeight + 5, 14, currentPalette.dim);
        DrawText(TextFormat("(%d/%d)", player.callCorrect, player.callTotal),
            (int)callBar.x + barWidth / 2 - 15, startY + maxBarHeight + 22, 12, currentPalette.dim);

        int linkBarHeight = (int)(maxBarHeight * linkPct / 100.0f);
        Rectangle linkBar = { (float)(startX + spacing + (barWidth + spacing) * 2), (float)(startY + maxBarHeight - linkBarHeight),
                             (float)barWidth, (float)linkBarHeight };
        DrawRectangleRounded(linkBar, 0.2f, 4, getColor(linkPct));
        DrawText(TextFormat("%.0f%%", linkPct), (int)linkBar.x + barWidth / 2 - 15, (int)linkBar.y - 20, 16, getColor(linkPct));
        DrawText("LINK", (int)linkBar.x + barWidth / 2 - 15, startY + maxBarHeight + 5, 14, currentPalette.dim);
        DrawText(TextFormat("(%d/%d)", player.linkCorrect, player.linkTotal),
            (int)linkBar.x + barWidth / 2 - 15, startY + maxBarHeight + 22, 12, currentPalette.dim);
    }

    void DrawChallengeCard() {
        Rectangle card = { 40.0f, 140.0f, (float)SCREEN_W - 80.0f, 290.0f };
        float easedProgress = EaseOutCubic(cardAnimProgress);
        float slideOffset = (1.0f - easedProgress) * 200.0f;
        float alpha = easedProgress;
        Rectangle animCard = card;
        animCard.x += slideOffset;
        Color panelAlpha = currentPalette.panel;
        panelAlpha.a = (unsigned char)(panelAlpha.a * alpha);
        Color borderAlpha = currentPalette.panel2;
        borderAlpha.a = (unsigned char)(borderAlpha.a * alpha);
        DrawPanel(animCard, panelAlpha, borderAlpha);
        const char* title = "INCOMING E-MAIL"; const char* label = "From:"; Color accent = currentPalette.accent;
        if (cur.type == CH_CALL) { title = "INCOMING CALL"; label = "Caller:"; accent = currentPalette.warn; }
        if (cur.type == CH_LINK) { title = "LINK CHECK"; label = "Source:"; accent = currentPalette.good; }
        Color accentAlpha = accent; accentAlpha.a = (unsigned char)(accent.a * alpha);
        Color dimAlpha = currentPalette.dim; dimAlpha.a = (unsigned char)(dimAlpha.a * alpha);
        Color textAlpha = currentPalette.text; textAlpha.a = (unsigned char)(textAlpha.a * alpha);
        DrawRectangle((int)animCard.x, (int)animCard.y, 6, (int)animCard.height, accentAlpha);
        DrawText(title, (int)animCard.x + 24, (int)animCard.y + 18, 22, accentAlpha);
        DrawText(TextFormat("%s %s", label, cur.from.c_str()), (int)animCard.x + 24, (int)animCard.y + 52, 18, dimAlpha);
        DrawRectangle((int)animCard.x + 24, (int)animCard.y + 80, (int)animCard.width - 48, 1, borderAlpha);
        DrawWrappedText(cur.body, (int)animCard.x + 24, (int)animCard.y + 98, (int)animCard.width - 48, 22, textAlpha);
        if (hintShown) {
            Rectangle hb = { animCard.x + 20.0f, animCard.y + animCard.height - 70.0f,
                             animCard.width - 40.0f, 54.0f };
            DrawPanel(hb, Color{ 30, 45, 55, (unsigned char)(255 * alpha) }, accentAlpha);
            DrawText("HINT:", (int)hb.x + 14, (int)hb.y + 8, 16, accentAlpha);
            DrawWrappedText(cur.hint, (int)hb.x + 70, (int)hb.y + 8, (int)hb.width - 90, 17, textAlpha);
        }
    }

    void DrawButtons() {
        float y = 458.0f, h = 66.0f, w = 280.0f;
        Rectangle b1 = { 40.0f, y, w, h }, b2 = { 360.0f, y, w, h }, b3 = { 680.0f, y, w, h };
        const char* trustLabel = "TRUST / OPEN"; const char* blockLabel = "BLOCK / DELETE";
        if (cur.type == CH_CALL) { trustLabel = "COMPLY"; blockLabel = "HANG UP"; }
        if (cur.type == CH_LINK) { trustLabel = "VISIT LINK"; blockLabel = "DO NOT VISIT"; }
        bool play = (state == ST_PLAY);
        float btn1Alpha = std::max(0.0f, (buttonsAnimProgress - 0.0f) / 0.33f);
        float btn2Alpha = std::max(0.0f, (buttonsAnimProgress - 0.33f) / 0.33f);
        float btn3Alpha = std::max(0.0f, (buttonsAnimProgress - 0.66f) / 0.34f);
        if (btn1Alpha > 0.0f) {
            Color origAccent = currentPalette.good;
            origAccent.a = (unsigned char)(origAccent.a * btn1Alpha);
            if (DrawButton(b1, trustLabel, origAccent, play && btn1Alpha >= 1.0f, "[1]") && play) Resolve(true);
        }
        if (btn2Alpha > 0.0f) {
            Color origAccent = currentPalette.bad;
            origAccent.a = (unsigned char)(origAccent.a * btn2Alpha);
            if (DrawButton(b2, blockLabel, origAccent, play && btn2Alpha >= 1.0f, "[2]") && play) Resolve(false);
        }
        if (btn3Alpha > 0.0f) {
            Color origAccent = currentPalette.accent;
            origAccent.a = (unsigned char)(origAccent.a * btn3Alpha);
            bool hintEnabled = play && player.hints > 0 && !hintShown && btn3Alpha >= 1.0f;
            std::string hintLabel = hintShown ? "HINT USED" : TextFormat("HINT (%d)", player.hints);
            if (DrawButton(b3, hintLabel, origAccent, hintEnabled, "[H]") && hintEnabled) UseHint();
        }
    }

    void DrawBlitz() {
        DrawRectangle(0, 0, SCREEN_W, 82, currentPalette.panel);
        DrawRectangle(0, 82, SCREEN_W, 2, currentPalette.accent);
        DrawText(TextFormat("TIME: %.1f", blitzTimeLeft), 20, 12, 26, blitzTimeLeft < 10.0f ? currentPalette.bad : currentPalette.good);
        DrawTextCentered(TextFormat("SCORE: %d", blitzScore), SCREEN_W / 2, 14, 28, currentPalette.accent);
        DrawTextRight(TextFormat("BEST: %d", saveData.blitzHighScore), SCREEN_W - 20, 14, 22, currentPalette.warn);
        float p = blitzTimeLeft / BLITZ_TIME;
        Rectangle bar = { 40.0f, 98.0f, (float)SCREEN_W - 80.0f, 12.0f };
        DrawRectangleRounded(bar, 0.5f, 6, currentPalette.panel2);
        Rectangle fill = bar; fill.width = bar.width * p;
        Color col = (p > 0.5f) ? currentPalette.good : (p > 0.25f ? currentPalette.warn : currentPalette.bad);
        if (fill.width > 2.0f) DrawRectangleRounded(fill, 0.5f, 6, col);
        DrawChallengeCard();
        DrawButtons();
        DrawText("1 - trust   |   2 - block   |   H - hint   |   ESC - quit", 40, SCREEN_H - 40, 16, currentPalette.dim);
    }

    void DrawBlitzResult() {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.88f));
        Rectangle p = { 180.0f, 110.0f, 640.0f, 480.0f };
        DrawPanel(p, currentPalette.panel, currentPalette.accent);
        DrawTextCentered("BLITZ COMPLETE!", SCREEN_W / 2, (int)p.y + 26, 40, currentPalette.accent);
        int y = (int)p.y + 100;
        DrawText(TextFormat("Score:        %d", blitzScore), (int)p.x + 60, y, 26, currentPalette.good); y += 50;
        DrawText(TextFormat("High Score:   %d", saveData.blitzHighScore), (int)p.x + 60, y, 22, currentPalette.warn); y += 50;
        if (blitzScore == saveData.blitzHighScore && blitzScore > 0) { DrawText("NEW RECORD!", (int)p.x + 60, y, 24, currentPalette.accent); y += 50; }
        DrawTextCentered("PRESS [B] or ENTER to return to menu", SCREEN_W / 2, (int)(p.y + p.height) - 40, 18, currentPalette.dim);
    }

    void DrawHUD() {
        DrawRectangle(0, 0, SCREEN_W, 82, currentPalette.panel);
        DrawRectangle(0, 82, SCREEN_W, 2, currentPalette.accent);
        DrawText(TextFormat("$ %d", player.money), 20, 12, 26, currentPalette.good);
        DrawTextCentered(TextFormat("ROUND %d / %d", round, MAX_ROUNDS), SCREEN_W / 2, 14, 22, currentPalette.text);
        DrawTextRight("RANK: " + player.RankName(), SCREEN_W - 20, 14, 22, currentPalette.warn);
        DrawText(TextFormat("XP %d   LVL %d", player.xp, player.level), 20, 50, 18, currentPalette.dim);
        Color streakColor = player.streak > 3 ? currentPalette.warn : currentPalette.dim;
        DrawText(TextFormat("STREAK: %d", player.streak), 300, 50, 18, streakColor);
        DrawText(TextFormat("HINTS: %d", player.hints), 420, 50, 18, player.hints > 0 ? currentPalette.accent : currentPalette.bad);
        DrawText(TextFormat("COMBO: x%d", player.combo), 570, 50, 18, player.combo > 0 ? currentPalette.warn : currentPalette.dim);
        if (player.multiplier > 1) DrawText(TextFormat("SCORE x%d", player.multiplier), 720, 50, 18, currentPalette.good);

        int minutes = (int)player.totalTimePlayed / 60;
        int seconds = (int)player.totalTimePlayed % 60;
        DrawText(TextFormat("TIME: %d:%02d", minutes, seconds), 880, 50, 16, currentPalette.dim);

        DrawTextRight(TextFormat("SCORE: %d/%d", player.correct, round), SCREEN_W - 20, 90, 16, currentPalette.text);

        Rectangle hpBg = { 810.0f, 68.0f, 170.0f, 14.0f };
        DrawRectangleRounded(hpBg, 0.5f, 6, currentPalette.panel2);
        float hpPct = displayedHP / (float)MAX_INTEGRITY;
        Rectangle hpFill = hpBg; hpFill.width = hpBg.width * hpPct;
        if (hpFill.width > 2.0f) {
            Color hpCol = hpPct > 0.5f ? currentPalette.good : (hpPct > 0.25f ? currentPalette.warn : currentPalette.hp);
            if (hpDamageFlash > 0.0f) {
                hpCol = Color{ 255, 50, 50, (unsigned char)(255 * hpDamageFlash) };
            }
            DrawRectangleRounded(hpFill, 0.5f, 6, hpCol);
        }
        DrawTextRight(TextFormat("HP %d/%d", (int)displayedHP, MAX_INTEGRITY), SCREEN_W - 20, 70, 14, currentPalette.hp);
        int prev = player.PrevRankThreshold(), next = player.NextRankThreshold();
        float p = (next > prev) ? (float)(player.xp - prev) / (float)(next - prev) : 1.0f;
        p = std::clamp(p, 0.0f, 1.0f);
        Rectangle bar = { 810.0f, 86.0f, 170.0f, 8.0f };
        DrawRectangleRounded(bar, 0.5f, 4, currentPalette.panel2);
        Rectangle fill = bar; fill.width = bar.width * p;
        if (fill.width > 2.0f) DrawRectangleRounded(fill, 0.5f, 4, currentPalette.warn);
    }

    void DrawTimerBar() {
        float p = (timeLimit > 0.0f) ? timeLeft / timeLimit : 0.0f;
        p = std::clamp(p, 0.0f, 1.0f);
        Rectangle bar = { 40.0f, 98.0f, (float)SCREEN_W - 80.0f, 12.0f };
        DrawRectangleRounded(bar, 0.5f, 6, currentPalette.panel2);
        Rectangle fill = bar; fill.width = bar.width * p;
        Color col = (p > 0.5f) ? currentPalette.good : (p > 0.25f ? currentPalette.warn : currentPalette.bad);
        if (fill.width > 2.0f) DrawRectangleRounded(fill, 0.5f, 6, col);
        DrawTextRight(TextFormat("%.1f s", timeLeft), SCREEN_W - 40, 114, 16, col);
    }

    void DrawBanner() {
        if (bannerTimer <= 0.0f || banner.empty()) return;
        unsigned char a = (unsigned char)(255 * std::min(1.0f, bannerTimer));
        Color bg = { 45, 35, 15, a }; Color fg = { 255, 190, 60, a };
        int tw = MeasureText(banner.c_str(), 19);
        Rectangle r = { (float)(SCREEN_W / 2 - tw / 2 - 18), 540.0f, (float)tw + 36.0f, 40.0f };
        DrawRectangleRounded(r, 0.3f, 8, bg); DrawRectangleLinesEx(r, 2.0f, fg);
        DrawTextCentered(banner, SCREEN_W / 2, (int)r.y + 11, 19, fg);
    }

    void DrawFooter() {
        std::string footer = "1 - trust   |   2 - block   |   H - hint   |   ENTER - continue   |   F4 - quit";
        if (isExpertMode) footer += "   [EXPERT MODE]";
        DrawText(footer.c_str(), 40, SCREEN_H - 40, 16, currentPalette.dim);
    }

    void DrawGlitch() {
        for (int i = 0; i < 12; i++) { int gy = RandInt(0, SCREEN_H); int gh = RandInt(2, 10); DrawRectangle(0, gy, SCREEN_W, gh, Color{ 240, 70, 90, 40 }); }
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Color{ 240, 70, 90, 25 });
    }

    void DrawFeedback() {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.78f));
        Rectangle p = { 150.0f, 150.0f, 700.0f, 400.0f };
        Color accent = feedbackGood ? currentPalette.good : currentPalette.bad;
        DrawPanel(p, currentPalette.panel, accent);
        DrawTextCentered(feedbackTitle, SCREEN_W / 2, (int)p.y + 26, 40, accent);
        DrawRectangle((int)p.x + 40, (int)p.y + 84, (int)p.width - 80, 2, accent);
        int y = (int)p.y + 106;
        for (const std::string& line : feedbackLines) {
            if (line.empty()) { y += 12; continue; }
            Color c = currentPalette.text;
            if (line.rfind("+$", 0) == 0 || line.rfind("COMBO", 0) == 0 || line.rfind("LEVEL", 0) == 0 || line.rfind("NEW RANK", 0) == 0) c = currentPalette.good;
            if (line.rfind("-$", 0) == 0 || line.rfind("-HP", 0) == 0) c = currentPalette.bad;
            if (line.find("THREAT TYPE:") != std::string::npos) {
                if (line.find("PHISHING") != std::string::npos || line.find("VISHING") != std::string::npos || line.find("MALICIOUS") != std::string::npos) {
                    c = currentPalette.bad;
                }
                else {
                    c = currentPalette.good;
                }
            }
            y = DrawWrappedText(line, (int)p.x + 40, y, (int)p.width - 80, 20, c);
        }
        DrawTextCentered(bankrupt ? "PRESS ENTER  -  SYSTEM COMPROMISED" : "PRESS ENTER TO CONTINUE", SCREEN_W / 2, (int)(p.y + p.height) - 40, 18, currentPalette.dim);
    }

    void DrawGameOver() {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.88f));
        Rectangle p = { 180.0f, 110.0f, 640.0f, 480.0f };
        DrawPanel(p, currentPalette.panel, currentPalette.accent);
        const char* goTitle = bankrupt ? "SYSTEM COMPROMISED" : "RUN COMPLETE";
        Color goColor = bankrupt ? currentPalette.bad : currentPalette.accent;
        if (isExpertMode) goTitle = "EXPERT RUN COMPLETE";
        DrawTextCentered(goTitle, SCREEN_W / 2, (int)p.y + 26, 40, goColor);
        int y = (int)p.y + 100;
        DrawText(TextFormat("Money:        $%d", player.money), (int)p.x + 60, y, 22, currentPalette.good); y += 36;
        DrawText(TextFormat("Experience:   %d XP", player.xp), (int)p.x + 60, y, 22, currentPalette.text); y += 36;
        DrawText(TextFormat("Level:        %d", player.level), (int)p.x + 60, y, 22, currentPalette.text); y += 36;
        DrawText(TextFormat("Final rank:   %s", player.RankName().c_str()), (int)p.x + 60, y, 22, currentPalette.warn); y += 36;
        if (player.wrong == 0 && round == MAX_ROUNDS) { DrawText("PERFECT GAME! No mistakes!", (int)p.x + 60, y, 24, currentPalette.accent); y += 36; }
        DrawText(TextFormat("Correct:      %d", player.correct), (int)p.x + 60, y, 22, currentPalette.good); y += 36;
        DrawText(TextFormat("Mistakes:     %d", player.wrong), (int)p.x + 60, y, 22, currentPalette.bad); y += 36;
        DrawText(TextFormat("Best combo:   x%d", player.bestCombo), (int)p.x + 60, y, 22, currentPalette.text); y += 36;

        int minutes = (int)player.totalTimePlayed / 60;
        int seconds = (int)player.totalTimePlayed % 60;
        DrawText(TextFormat("Total time:   %d:%02d", minutes, seconds), (int)p.x + 60, y, 22, currentPalette.accent); y += 36;

        DrawText("Accuracy by type:", (int)p.x + 60, y, 18, currentPalette.warn); y += 25;
        DrawStatsChart((int)p.x + 60, y, (int)p.width - 120, 100);
        y += 120;

        const char* verdict; Color vc;
        if (player.money >= 3500) { verdict = "OUTSTANDING - real security expert!"; vc = currentPalette.good; }
        else if (player.money >= 2000) { verdict = "GOOD JOB - solid awareness."; vc = currentPalette.accent; }
        else if (player.money >= 1000) { verdict = "NOT BAD - keep training."; vc = currentPalette.warn; }
        else { verdict = "WEAK - the scammers won this time."; vc = currentPalette.bad; }
        DrawTextCentered(verdict, SCREEN_W / 2, y, 20, vc);
        DrawTextCentered("R / ENTER - play again      ESC - menu", SCREEN_W / 2, (int)(p.y + p.height) - 40, 18, currentPalette.dim);
    }
};

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Cyber Defender v2.7.6 - raylib");
    SetTargetFPS(60);
    SetExitKey(KEY_F4);
    Game game;
    while (!WindowShouldClose()) { game.Update(); BeginDrawing(); game.Draw(); EndDrawing(); }
    CloseWindow();
    return 0;
}