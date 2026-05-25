#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QPixmap>
#include <QKeyEvent>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <cmath>
#include <vector>
#include <algorithm>

// ============================================================
//  ENUMS
// ============================================================

enum class GameState {
    Menu,
    Playing,
    Paused,
    GameOver
};

enum class EnemyType {
    Basic,      // normal - goes straight down
    Fast,       // small & fast, zigzag
    Tank,       // big, takes many hits, shoots back
    Boss        // huge boss, appears every 5 waves
};

enum class PowerUpType {
    Shield,
    RapidFire,
    TripleShot,
    ExtraLife
};

enum class ParticleType {
    Explosion,
    Spark,
    Trail,
    StarCollect
};

// ============================================================
//  STRUCTURES
// ============================================================

struct Vec2 {
    float x, y;
};

// ---- Star (parallax background) ----
struct Star {
    float x, y;
    float speed;
    int size;
    int brightness;
};

// ---- Bullet ----
struct Bullet {
    float x, y;
    float vx, vy;
    int width, height;
    bool isPlayer;
    QColor color;
};

// ---- Enemy ----
struct Enemy {
    float x, y;
    float vx, vy;
    int width, height;
    int hp, maxHp;
    EnemyType type;
    int shootCooldown;
    int shootTimer;
    float timeAlive;
    QColor baseColor;
    QColor accentColor;
    bool alive;
};

// ---- Player ----
struct Player {
    float x, y;
    int width, height;
    float speed;
    int hp, maxHp;
    int lives;
    bool shieldActive;
    int shieldTimer;
    bool rapidFire;
    int rapidFireTimer;
    bool tripleShot;
    int tripleShotTimer;
    int shootCooldown;
    float invincibleTimer;
    float engineTimer;
};

// ---- Power-up ----
struct PowerUp {
    float x, y;
    float vy;
    int size;
    PowerUpType type;
    float timeAlive;
    bool alive;
};

// ---- Particle ----
struct Particle {
    float x, y;
    float vx, vy;
    float life;
    float maxLife;
    int size;
    ParticleType type;
    QColor color;
};

// ---- Floating text ----
struct FloatingText {
    float x, y;
    float vy;
    QString text;
    QColor color;
    float life;
};

// ============================================================
//  GAME WIDGET
// ============================================================

class GameWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GameWidget(QWidget *parent = nullptr);
    ~GameWidget();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void gameLoop();

private:
    // timers
    QTimer *m_timer;

    // game state
    GameState m_state;
    int m_score;
    int m_highScore;
    int m_wave;
    int m_waveTimer;
    int m_enemiesRemaining;
    int m_waveEnemyCount;
    float m_waveSpawnTimer;
    bool m_waveAnnounce;
    float m_waveAnnounceTimer;

    // entities
    Player m_player;
    std::vector<Bullet> m_bullets;
    std::vector<Enemy> m_enemies;
    std::vector<PowerUp> m_powerUps;
    std::vector<Particle> m_particles;
    std::vector<FloatingText> m_floatingTexts;
    std::vector<Star> m_stars;

    // input
    bool m_keyLeft, m_keyRight, m_keyUp, m_keyDown;
    bool m_keyShoot;
    bool m_keyPause;

    // screen shake
    int m_shakeX, m_shakeY;
    int m_shakeDuration;

    // game time
    float m_gameTime;

    // combo system
    int m_combo;
    float m_comboTimer;

    // high score file
    static constexpr const char* HIGHSCORE_FILE = "highscore.txt";

    // ==================== INIT ====================
    void initGame();
    void resetPlayer();
    void generateStars();
    int loadHighScore();
    void saveHighScore(int score);

    // ==================== GAME LOOP ====================
    void update(float dt);
    void updatePlayer(float dt);
    void updateBullets(float dt);
    void updateEnemies(float dt);
    void updatePowerUps(float dt);
    void updateParticles(float dt);
    void updateFloatingTexts(float dt);
    void updateStars(float dt);
    void updateWave(float dt);
    void updateCombo(float dt);

    // ==================== SPAWNING ====================
    void spawnEnemy(EnemyType type);
    void spawnWave();
    void spawnPowerUp(float x, float y);
    void spawnExplosion(float x, float y, QColor color, int count = 20);
    void spawnSparks(float x, float y, QColor color, int count = 8);
    void spawnTrail(float x, float y, QColor color);

    // ==================== SHOOTING ====================
    void playerShoot();
    void enemyShoot(Enemy &enemy);

    // ==================== COLLISIONS ====================
    void checkCollisions();
    bool rectOverlap(float ax, float ay, int aw, int ah,
                     float bx, float by, int bw, int bh) const;

    // ==================== EFFECTS ====================
    void addScreenShake(int intensity);
    void addFloatingText(float x, float y, const QString &text, const QColor &color);

    // ==================== DRAWING ====================
    void drawStars(QPainter &p);
    void drawPlayer(QPainter &p);
    void drawBullets(QPainter &p);
    void drawEnemies(QPainter &p);
    void drawPowerUps(QPainter &p);
    void drawParticles(QPainter &p);
    void drawFloatingTexts(QPainter &p);
    void drawHUD(QPainter &p);
    void drawMenuScreen(QPainter &p);
    void drawPauseScreen(QPainter &p);
    void drawGameOverScreen(QPainter &p);

    // helper drawing
    void drawShip(QPainter &p, float x, float y, int w, int h,
                  const QColor &bodyColor, const QColor &accentColor,
                  bool shield);
    void drawEnemyShip(QPainter &p, const Enemy &e);
    void drawBoss(QPainter &p, const Enemy &e);
    void drawHealthBar(QPainter &p, float x, float y, int w, int h,
                       float ratio, const QColor &fg, const QColor &bg);
};

#endif // GAMEWIDGET_H
