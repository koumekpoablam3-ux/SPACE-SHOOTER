#include "GameWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QFontMetrics>
#include <QtMath>

// ============================================================
//  CONSTANTS
// ============================================================
static constexpr float PLAYER_SPEED    = 400.0f;
static constexpr int   PLAYER_SHOOT_CD = 12;       // frames between shots
static constexpr int   RAPID_SHOOT_CD  = 5;
static constexpr int   SHIELD_DURATION = 300;       // frames (~5 sec at 60fps)
static constexpr int   RAPID_DURATION  = 480;       // ~8 sec
static constexpr int   TRIPLE_DURATION = 480;
static constexpr int   POWERUP_SPEED   = 120.0f;
static constexpr int   POWERUP_SIZE    = 24;
static constexpr float BULLET_SPEED    = 600.0f;
static constexpr float ENEMY_BULLET_SPEED = 300.0f;

// ============================================================
//  CONSTRUCTOR / DESTRUCTOR
// ============================================================
GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent)
    , m_timer(new QTimer(this))
    , m_state(GameState::Menu)
    , m_score(0)
    , m_highScore(0)
    , m_wave(0)
    , m_waveTimer(0)
    , m_enemiesRemaining(0)
    , m_waveEnemyCount(0)
    , m_waveSpawnTimer(0.0f)
    , m_waveAnnounce(false)
    , m_waveAnnounceTimer(0.0f)
    , m_shakeX(0), m_shakeY(0), m_shakeDuration(0)
    , m_gameTime(0.0f)
    , m_combo(0)
    , m_comboTimer(0.0f)
    , m_keyLeft(false), m_keyRight(false)
    , m_keyUp(false), m_keyDown(false)
    , m_keyShoot(false), m_keyPause(false)
{
    setFocusPolicy(Qt::StrongFocus);
    generateStars();
    m_highScore = loadHighScore();

    connect(m_timer, &QTimer::timeout, this, &GameWidget::gameLoop);
    m_timer->start(16); // ~60 FPS
    setMinimumSize(600, 700);
}

GameWidget::~GameWidget()
{
    delete m_timer;
}

// ============================================================
//  HIGH SCORE
// ============================================================
int GameWidget::loadHighScore()
{
    QFile file(HIGHSCORE_FILE);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        int hs = in.readLine().toInt();
        file.close();
        return hs;
    }
    return 0;
}

void GameWidget::saveHighScore(int score)
{
    QFile file(HIGHSCORE_FILE);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << score << "\n";
        file.close();
    }
}

// ============================================================
//  INIT
// ============================================================
void GameWidget::initGame()
{
    m_score = 0;
    m_wave = 0;
    m_waveTimer = 0;
    m_enemiesRemaining = 0;
    m_waveEnemyCount = 0;
    m_waveSpawnTimer = 0.0f;
    m_waveAnnounce = false;
    m_waveAnnounceTimer = 0.0f;
    m_gameTime = 0.0f;
    m_combo = 0;
    m_comboTimer = 0.0f;
    m_shakeX = 0; m_shakeY = 0; m_shakeDuration = 0;

    m_bullets.clear();
    m_enemies.clear();
    m_powerUps.clear();
    m_particles.clear();
    m_floatingTexts.clear();

    resetPlayer();
    m_state = GameState::Playing;
}

void GameWidget::resetPlayer()
{
    m_player.x = width() / 2.0f;
    m_player.y = height() - 100.0f;
    m_player.width = 48;
    m_player.height = 56;
    m_player.speed = PLAYER_SPEED;
    m_player.hp = 3;
    m_player.maxHp = 3;
    m_player.lives = 3;
    m_player.shieldActive = false;
    m_player.shieldTimer = 0;
    m_player.rapidFire = false;
    m_player.rapidFireTimer = 0;
    m_player.tripleShot = false;
    m_player.tripleShotTimer = 0;
    m_player.shootCooldown = 0;
    m_player.invincibleTimer = 0.0f;
    m_player.engineTimer = 0.0f;
}

void GameWidget::generateStars()
{
    m_stars.clear();
    for (int i = 0; i < 200; ++i) {
        Star s;
        s.x = QRandomGenerator::global()->bounded(2000);
        s.y = QRandomGenerator::global()->bounded(2000);
        // 3 layers of depth
        int layer = QRandomGenerator::global()->bounded(3);
        s.speed = 20.0f + layer * 40.0f;   // 20, 60, 100
        s.size  = 1 + layer;                 // 1, 2, 3
        s.brightness = 100 + layer * 60;     // 100, 160, 220
        m_stars.push_back(s);
    }
}

// ============================================================
//  GAME LOOP
// ============================================================
void GameWidget::gameLoop()
{
    float dt = 1.0f / 60.0f;

    updateStars(dt);

    if (m_state == GameState::Playing) {
        m_gameTime += dt;
        update(dt);
    }

    updateParticles(dt);
    updateFloatingTexts(dt);

        QWidget::update(); // trigger repaint
}

// ============================================================
//  UPDATE
// ============================================================
void GameWidget::update(float dt)
{
    updatePlayer(dt);
    updateBullets(dt);
    updateEnemies(dt);
    updatePowerUps(dt);
    updateWave(dt);
    updateCombo(dt);
    checkCollisions();

    // Screen shake decay
    if (m_shakeDuration > 0) {
        m_shakeDuration--;
        m_shakeX = QRandomGenerator::global()->bounded(-m_shakeDuration, m_shakeDuration + 1);
        m_shakeY = QRandomGenerator::global()->bounded(-m_shakeDuration, m_shakeDuration + 1);
    } else {
        m_shakeX = 0; m_shakeY = 0;
    }
}

// ---- Player ----
void GameWidget::updatePlayer(float dt)
{
    float dx = 0, dy = 0;
    if (m_keyLeft)  dx -= 1.0f;
    if (m_keyRight) dx += 1.0f;
    if (m_keyUp)    dy -= 1.0f;
    if (m_keyDown)  dy += 1.0f;

    // Normalize diagonal movement
    if (dx != 0 && dy != 0) {
        dx *= 0.7071f;
        dy *= 0.7071f;
    }

    m_player.x += dx * m_player.speed * dt;
    m_player.y += dy * m_player.speed * dt;

    // Clamp to screen
    m_player.x = qBound(float(m_player.width / 2),
                        m_player.x,
                        float(width() - m_player.width / 2));
    m_player.y = qBound(float(m_player.height / 2),
                        m_player.y,
                        float(height() - m_player.height / 2));

    // Power-up timers
    if (m_player.shieldActive) {
        m_player.shieldTimer--;
        if (m_player.shieldTimer <= 0) m_player.shieldActive = false;
    }
    if (m_player.rapidFire) {
        m_player.rapidFireTimer--;
        if (m_player.rapidFireTimer <= 0) m_player.rapidFire = false;
    }
    if (m_player.tripleShot) {
        m_player.tripleShotTimer--;
        if (m_player.tripleShotTimer <= 0) m_player.tripleShot = false;
    }

    // Shooting
    if (m_player.shootCooldown > 0) m_player.shootCooldown--;
    if (m_keyShoot && m_player.shootCooldown <= 0) {
        playerShoot();
        m_player.shootCooldown = m_player.rapidFire ? RAPID_SHOOT_CD : PLAYER_SHOOT_CD;
    }

    // Invincibility timer
    if (m_player.invincibleTimer > 0)
        m_player.invincibleTimer -= dt;

    // Engine trail
    m_player.engineTimer += dt;
    if (m_player.engineTimer > 0.03f) {
        m_player.engineTimer = 0;
        spawnTrail(m_player.x, m_player.y + m_player.height / 2,
                   QColor(255, 150 + QRandomGenerator::global()->bounded(100), 50));
    }
}

// ---- Bullets ----
void GameWidget::updateBullets(float dt)
{
    for (auto &b : m_bullets) {
        b.x += b.vx * dt;
        b.y += b.vy * dt;
    }
    // Remove off-screen bullets
    m_bullets.erase(
        std::remove_if(m_bullets.begin(), m_bullets.end(),
            [this](const Bullet &b) {
                return b.y < -20 || b.y > height() + 20 ||
                       b.x < -20 || b.x > width() + 20;
            }),
        m_bullets.end());
}

// ---- Enemies ----
void GameWidget::updateEnemies(float dt)
{
    for (auto &e : m_enemies) {
        if (!e.alive) continue;
        e.timeAlive += dt;

        switch (e.type) {
        case EnemyType::Basic:
            e.x += e.vx * dt;
            e.y += e.vy * dt;
            break;
        case EnemyType::Fast:
            // Zigzag movement
            e.x += std::sin(e.timeAlive * 4.0f) * 200.0f * dt;
            e.y += e.vy * dt;
            break;
        case EnemyType::Tank:
            e.x += e.vx * dt;
            e.y += e.vy * dt;
            // Shoot at player
            e.shootTimer--;
            if (e.shootTimer <= 0) {
                enemyShoot(e);
                e.shootTimer = e.shootCooldown;
            }
            break;
        case EnemyType::Boss:
            // Boss moves slowly side to side
            if (e.y < 80) {
                e.y += 60.0f * dt;
            } else {
                e.x += std::sin(e.timeAlive * 1.5f) * 120.0f * dt;
            }
            // Boss shoots frequently
            e.shootTimer--;
            if (e.shootTimer <= 0) {
                enemyShoot(e);
                e.shootTimer = e.shootCooldown;
            }
            break;
        }

        // Bounce off walls for tanks and boss
        if (e.type == EnemyType::Tank || e.type == EnemyType::Boss) {
            if (e.x < e.width / 2) { e.x = e.width / 2; e.vx = std::abs(e.vx); }
            if (e.x > width() - e.width / 2) { e.x = width() - e.width / 2; e.vx = -std::abs(e.vx); }
        }
    }

    // Remove dead or off-screen enemies
    m_enemies.erase(
        std::remove_if(m_enemies.begin(), m_enemies.end(),
            [this](const Enemy &e) {
                if (!e.alive) return true;
                return e.y > height() + 60;
            }),
        m_enemies.end());
}

// ---- Power-ups ----
void GameWidget::updatePowerUps(float dt)
{
    for (auto &pu : m_powerUps) {
        if (!pu.alive) continue;
        pu.y += pu.vy * dt;
        pu.timeAlive += dt;
    }
    m_powerUps.erase(
        std::remove_if(m_powerUps.begin(), m_powerUps.end(),
            [this](const PowerUp &p) {
                if (!p.alive) return true;
                return p.y > height() + 40;
            }),
        m_powerUps.end());
}

// ---- Particles ----
void GameWidget::updateParticles(float dt)
{
    for (auto &p : m_particles) {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.life -= dt;
        // Gravity for explosion particles
        if (p.type == ParticleType::Explosion)
            p.vy += 200.0f * dt;
    }
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
            [](const Particle &p) { return p.life <= 0; }),
        m_particles.end());
}

// ---- Floating texts ----
void GameWidget::updateFloatingTexts(float dt)
{
    for (auto &ft : m_floatingTexts) {
        ft.y += ft.vy * dt;
        ft.life -= dt;
    }
    m_floatingTexts.erase(
        std::remove_if(m_floatingTexts.begin(), m_floatingTexts.end(),
            [](const FloatingText &ft) { return ft.life <= 0; }),
        m_floatingTexts.end());
}

// ---- Stars ----
void GameWidget::updateStars(float dt)
{
    for (auto &s : m_stars) {
        s.y += s.speed * dt;
        if (s.y > height()) {
            s.y = 0;
            s.x = QRandomGenerator::global()->bounded(width());
        }
        if (s.x > width()) s.x -= width();
    }
}

// ---- Combo ----
void GameWidget::updateCombo(float dt)
{
    if (m_combo > 0) {
        m_comboTimer -= dt;
        if (m_comboTimer <= 0) {
            m_combo = 0;
        }
    }
}

// ---- Wave system ----
void GameWidget::updateWave(float dt)
{
    // Announce new wave
    if (m_waveAnnounce) {
        m_waveAnnounceTimer -= dt;
        if (m_waveAnnounceTimer <= 0) {
            m_waveAnnounce = false;
        }
    }

    // If no enemies remain and none to spawn, start next wave
    if (m_enemiesRemaining <= 0 && m_enemies.empty()) {
        m_waveTimer++;
        if (m_waveTimer > 90) { // ~1.5 sec pause
            spawnWave();
        }
        return;
    }

    // Spawn enemies gradually
    if (m_enemiesRemaining > 0) {
        m_waveSpawnTimer -= dt;
        if (m_waveSpawnTimer <= 0) {
            // Decide enemy type based on wave
            int r = QRandomGenerator::global()->bounded(100);
            EnemyType type;

            if (m_wave % 5 == 0 && m_enemies.size() == 0 && m_waveSpawnTimer < -1.0f) {
                type = EnemyType::Boss;
            } else if (r < 50) {
                type = EnemyType::Basic;
            } else if (r < 80) {
                type = EnemyType::Fast;
            } else {
                type = EnemyType::Tank;
            }

            spawnEnemy(type);
            m_enemiesRemaining--;

            // Spawn interval decreases with waves
            float interval = qMax(0.3f, 1.2f - m_wave * 0.05f);
            m_waveSpawnTimer = interval;
        }
    }
}

// ============================================================
//  SPAWNING
// ============================================================
void GameWidget::spawnEnemy(EnemyType type)
{
    Enemy e;
    e.type = type;
    e.timeAlive = 0;
    e.alive = true;
    e.shootTimer = 0;

    switch (type) {
    case EnemyType::Basic:
        e.width = 36; e.height = 36;
        e.hp = 1; e.maxHp = 1;
        e.vx = (QRandomGenerator::global()->bounded(100) - 50) * 1.0f;
        e.vy = 100.0f + m_wave * 5.0f;
        e.shootCooldown = 9999; // doesn't shoot
        e.baseColor = QColor(220, 60, 60);
        e.accentColor = QColor(255, 120, 80);
        break;
    case EnemyType::Fast:
        e.width = 28; e.height = 28;
        e.hp = 1; e.maxHp = 1;
        e.vx = 0;
        e.vy = 200.0f + m_wave * 8.0f;
        e.shootCooldown = 9999;
        e.baseColor = QColor(60, 200, 60);
        e.accentColor = QColor(150, 255, 100);
        break;
    case EnemyType::Tank:
        e.width = 52; e.height = 48;
        e.hp = 3 + m_wave / 3; e.maxHp = e.hp;
        e.vx = (QRandomGenerator::global()->bounded(60) - 30) * 1.0f;
        e.vy = 60.0f + m_wave * 3.0f;
        e.shootCooldown = qMax(40, 90 - m_wave * 3);
        e.shootTimer = e.shootCooldown;
        e.baseColor = QColor(180, 100, 220);
        e.accentColor = QColor(220, 160, 255);
        break;
    case EnemyType::Boss:
        e.width = 120; e.height = 80;
        e.hp = 20 + m_wave * 5; e.maxHp = e.hp;
        e.vx = 0;
        e.vy = 40.0f;
        e.shootCooldown = qMax(15, 40 - m_wave);
        e.shootTimer = 60;
        e.baseColor = QColor(200, 40, 40);
        e.accentColor = QColor(255, 80, 80);
        break;
    }

    e.x = QRandomGenerator::global()->bounded(e.width, width() - e.width);
    e.y = -e.height;
    m_enemies.push_back(e);
}

void GameWidget::spawnWave()
{
    m_wave++;
    m_waveTimer = 0;
    m_waveAnnounce = true;
    m_waveAnnounceTimer = 2.0f;

    // Number of enemies increases with wave
    m_waveEnemyCount = 5 + m_wave * 2;
    if (m_wave % 5 == 0) m_waveEnemyCount = 1; // boss wave
    m_enemiesRemaining = m_waveEnemyCount;
    m_waveSpawnTimer = 0.5f;
}

void GameWidget::spawnPowerUp(float x, float y)
{
    PowerUp pu;
    pu.x = x; pu.y = y;
    pu.vy = POWERUP_SPEED;
    pu.size = POWERUP_SIZE;
    pu.timeAlive = 0;
    pu.alive = true;

    int r = QRandomGenerator::global()->bounded(100);
    if (r < 30)      pu.type = PowerUpType::Shield;
    else if (r < 55) pu.type = PowerUpType::RapidFire;
    else if (r < 80) pu.type = PowerUpType::TripleShot;
    else              pu.type = PowerUpType::ExtraLife;

    m_powerUps.push_back(pu);
}

void GameWidget::spawnExplosion(float x, float y, QColor color, int count)
{
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.x = x; p.y = y;
        float angle = QRandomGenerator::global()->bounded(360) * M_PI / 180.0f;
        float speed = 50.0f + QRandomGenerator::global()->bounded(250);
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.life = 0.4f + QRandomGenerator::global()->bounded(40) / 100.0f;
        p.maxLife = p.life;
        p.size = 2 + QRandomGenerator::global()->bounded(5);
        p.type = ParticleType::Explosion;
        // Vary color slightly
        int r = qBound(0, color.red()   + QRandomGenerator::global()->bounded(-40, 40), 255);
        int g = qBound(0, color.green() + QRandomGenerator::global()->bounded(-40, 40), 255);
        int b = qBound(0, color.blue()  + QRandomGenerator::global()->bounded(-40, 40), 255);
        p.color = QColor(r, g, b);
        m_particles.push_back(p);
    }
}

void GameWidget::spawnSparks(float x, float y, QColor color, int count)
{
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.x = x; p.y = y;
        float angle = QRandomGenerator::global()->bounded(360) * M_PI / 180.0f;
        float speed = 100.0f + QRandomGenerator::global()->bounded(200);
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.life = 0.2f + QRandomGenerator::global()->bounded(20) / 100.0f;
        p.maxLife = p.life;
        p.size = 1 + QRandomGenerator::global()->bounded(3);
        p.type = ParticleType::Spark;
        p.color = color;
        m_particles.push_back(p);
    }
}

void GameWidget::spawnTrail(float x, float y, QColor color)
{
    Particle p;
    p.x = x + QRandomGenerator::global()->bounded(-6, 6);
    p.y = y;
    p.vx = float(QRandomGenerator::global()->bounded(-20, 20));
    p.vy = 80.0f + QRandomGenerator::global()->bounded(60);
    p.life = 0.3f;
    p.maxLife = 0.3f;
    p.size = 2 + QRandomGenerator::global()->bounded(3);
    p.type = ParticleType::Trail;
    p.color = color;
    m_particles.push_back(p);
}

// ============================================================
//  SHOOTING
// ============================================================
void GameWidget::playerShoot()
{
    Bullet b;
    b.width = 4; b.height = 14;
    b.isPlayer = true;
    b.vy = -BULLET_SPEED;
    b.vx = 0;

    if (m_player.rapidFire) {
        b.color = QColor(255, 200, 50); // gold
    } else {
        b.color = QColor(100, 200, 255); // cyan
    }

    b.x = m_player.x;
    b.y = m_player.y - m_player.height / 2;
    m_bullets.push_back(b);

    if (m_player.tripleShot) {
        // Left bullet
        Bullet bl = b;
        bl.x = m_player.x - 14;
        bl.vx = -80.0f;
        m_bullets.push_back(bl);

        // Right bullet
        Bullet br = b;
        br.x = m_player.x + 14;
        br.vx = 80.0f;
        m_bullets.push_back(br);
    }
}

void GameWidget::enemyShoot(Enemy &enemy)
{
    // Aim at player
    float dx = m_player.x - enemy.x;
    float dy = m_player.y - enemy.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < 1) dist = 1;

    Bullet b;
    b.isPlayer = false;
    b.color = QColor(255, 100, 100);
    b.width = 5; b.height = 10;

    if (enemy.type == EnemyType::Boss) {
        // Boss fires 3 bullets in a spread
        for (int i = -1; i <= 1; ++i) {
            Bullet bb = b;
            bb.x = enemy.x;
            bb.y = enemy.y + enemy.height / 2;
            float spreadAngle = std::atan2(dy, dx) + i * 0.3f;
            bb.vx = std::cos(spreadAngle) * ENEMY_BULLET_SPEED;
            bb.vy = std::sin(spreadAngle) * ENEMY_BULLET_SPEED;
            bb.color = QColor(255, 50 + i * 50, 50);
            m_bullets.push_back(bb);
        }
    } else {
        b.x = enemy.x;
        b.y = enemy.y + enemy.height / 2;
        b.vx = (dx / dist) * ENEMY_BULLET_SPEED;
        b.vy = (dy / dist) * ENEMY_BULLET_SPEED;
        m_bullets.push_back(b);
    }
}

// ============================================================
//  COLLISIONS
// ============================================================
void GameWidget::checkCollisions()
{
    // Player bullets vs enemies
    for (auto &b : m_bullets) {
        if (!b.isPlayer) continue;
        for (auto &e : m_enemies) {
            if (!e.alive) continue;
            if (rectOverlap(b.x, b.y, b.width, b.height,
                            e.x, e.y, e.width, e.height)) {
                e.hp--;
                b.vx = 0; b.vy = 0; b.y = -999; // mark for removal
                spawnSparks(b.x, b.y, e.accentColor, 5);

                if (e.hp <= 0) {
                    e.alive = false;
                    // Combo
                    m_combo++;
                    m_comboTimer = 2.0f;

                    int points = 0;
                    switch (e.type) {
                    case EnemyType::Basic:  points = 10;  break;
                    case EnemyType::Fast:   points = 25;  break;
                    case EnemyType::Tank:   points = 50;  break;
                    case EnemyType::Boss:   points = 500; break;
                    }

                    // Combo multiplier
                    int multiplier = qMin(m_combo, 10);
                    points *= multiplier;
                    m_score += points;

                    // Visual feedback
                    spawnExplosion(e.x, e.y, e.baseColor, e.type == EnemyType::Boss ? 60 : 20);
                    if (e.type == EnemyType::Boss) {
                        addScreenShake(15);
                        // Boss drops multiple power-ups
                        spawnPowerUp(e.x - 30, e.y);
                        spawnPowerUp(e.x + 30, e.y);
                    } else {
                        addScreenShake(4);
                    }

                    QString scoreText = "+" + QString::number(points);
                    if (multiplier > 1) scoreText += " x" + QString::number(multiplier);
                    addFloatingText(e.x, e.y, scoreText, QColor(255, 255, 100));

                    // Random power-up drop (15% chance for normal, 100% for tank)
                    int dropChance = (e.type == EnemyType::Tank) ? 100 : 15;
                    if (QRandomGenerator::global()->bounded(100) < dropChance) {
                        spawnPowerUp(e.x, e.y);
                    }
                } else {
                    // Damaged but not dead
                    addFloatingText(e.x, e.y - 20, "-1", QColor(255, 150, 150));
                }
                break; // one bullet hits one enemy
            }
        }
    }

    // Enemy bullets vs player
    if (m_player.invincibleTimer <= 0) {
        for (auto &b : m_bullets) {
            if (b.isPlayer) continue;
            if (rectOverlap(b.x, b.y, b.width, b.height,
                            m_player.x, m_player.y,
                            m_player.width, m_player.height)) {
                b.vx = 0; b.vy = 0; b.y = -999;

                if (m_player.shieldActive) {
                    // Shield absorbs hit
                    m_player.shieldActive = false;
                    m_player.shieldTimer = 0;
                    spawnSparks(m_player.x, m_player.y, QColor(100, 200, 255), 15);
                    addFloatingText(m_player.x, m_player.y - 30,
                                    "SHIELD!", QColor(100, 200, 255));
                    addScreenShake(3);
                } else {
                    m_player.hp--;
                    m_player.invincibleTimer = 1.5f;
                    spawnSparks(m_player.x, m_player.y, QColor(255, 200, 50), 10);
                    addScreenShake(8);

                    if (m_player.hp <= 0) {
                        m_player.lives--;
                        spawnExplosion(m_player.x, m_player.y, QColor(255, 200, 50), 40);
                        addScreenShake(15);

                        if (m_player.lives <= 0) {
                            // Game Over
                            m_state = GameState::GameOver;
                            if (m_score > m_highScore) {
                                m_highScore = m_score;
                                saveHighScore(m_highScore);
                            }
                        } else {
                            // Respawn
                            resetPlayer();
                            m_player.lives = m_player.lives; // keep remaining lives
                            m_player.invincibleTimer = 3.0f;
                        }
                    }
                }
                break;
            }
        }
    }

    // Enemies colliding with player
    if (m_player.invincibleTimer <= 0) {
        for (auto &e : m_enemies) {
            if (!e.alive) continue;
            if (rectOverlap(m_player.x, m_player.y,
                            m_player.width, m_player.height,
                            e.x, e.y, e.width, e.height)) {
                e.alive = false;
                spawnExplosion(e.x, e.y, e.baseColor, 15);

                if (m_player.shieldActive) {
                    m_player.shieldActive = false;
                    m_player.shieldTimer = 0;
                    addFloatingText(m_player.x, m_player.y - 30,
                                    "SHIELD!", QColor(100, 200, 255));
                } else {
                    m_player.hp -= 2;
                    m_player.invincibleTimer = 2.0f;
                    addScreenShake(10);

                    if (m_player.hp <= 0) {
                        m_player.lives--;
                        spawnExplosion(m_player.x, m_player.y, QColor(255, 200, 50), 40);
                        addScreenShake(15);

                        if (m_player.lives <= 0) {
                            m_state = GameState::GameOver;
                            if (m_score > m_highScore) {
                                m_highScore = m_score;
                                saveHighScore(m_highScore);
                            }
                        } else {
                            resetPlayer();
                            m_player.lives = m_player.lives;
                            m_player.invincibleTimer = 3.0f;
                        }
                    }
                }
                break;
            }
        }
    }

    // Player vs power-ups
    for (auto &pu : m_powerUps) {
        if (!pu.alive) continue;
        if (rectOverlap(m_player.x, m_player.y,
                        m_player.width, m_player.height,
                        pu.x, pu.y, pu.size, pu.size)) {
            pu.alive = false;

            switch (pu.type) {
            case PowerUpType::Shield:
                m_player.shieldActive = true;
                m_player.shieldTimer = SHIELD_DURATION;
                addFloatingText(pu.x, pu.y, "SHIELD!", QColor(100, 200, 255));
                break;
            case PowerUpType::RapidFire:
                m_player.rapidFire = true;
                m_player.rapidFireTimer = RAPID_DURATION;
                addFloatingText(pu.x, pu.y, "RAPID FIRE!", QColor(255, 200, 50));
                break;
            case PowerUpType::TripleShot:
                m_player.tripleShot = true;
                m_player.tripleShotTimer = TRIPLE_DURATION;
                addFloatingText(pu.x, pu.y, "TRIPLE SHOT!", QColor(50, 255, 50));
                break;
            case PowerUpType::ExtraLife:
                m_player.lives++;
                addFloatingText(pu.x, pu.y, "+1 LIFE!", QColor(255, 100, 100));
                break;
            }

            spawnSparks(pu.x, pu.y, QColor(255, 255, 255), 12);
        }
    }
}

bool GameWidget::rectOverlap(float ax, float ay, int aw, int ah,
                              float bx, float by, int bw, int bh) const
{
    return (ax - aw/2.0f < bx + bw/2.0f &&
            ax + aw/2.0f > bx - bw/2.0f &&
            ay - ah/2.0f < by + bh/2.0f &&
            ay + ah/2.0f > by - bh/2.0f);
}

// ============================================================
//  EFFECTS
// ============================================================
void GameWidget::addScreenShake(int intensity)
{
    m_shakeDuration = intensity;
}

void GameWidget::addFloatingText(float x, float y, const QString &text, const QColor &color)
{
    FloatingText ft;
    ft.x = x;
    ft.y = y;
    ft.vy = -80.0f;
    ft.text = text;
    ft.color = color;
    ft.life = 1.5f;
    m_floatingTexts.push_back(ft);
}

// ============================================================
//  KEY EVENTS
// ============================================================
void GameWidget::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Left:
    case Qt::Key_Q:
        m_keyLeft = true; break;
    case Qt::Key_Right:
    case Qt::Key_D:
        m_keyRight = true; break;
    case Qt::Key_Up:
    case Qt::Key_Z:
        m_keyUp = true; break;
    case Qt::Key_Down:
    case Qt::Key_S:
        m_keyDown = true; break;
    case Qt::Key_Space:
        m_keyShoot = true; break;
    case Qt::Key_P:
    case Qt::Key_Escape:
        if (m_state == GameState::Playing)
            m_state = GameState::Paused;
        else if (m_state == GameState::Paused)
            m_state = GameState::Playing;
        break;
    case Qt::Key_Enter:
    case Qt::Key_Return:
        if (m_state == GameState::Menu || m_state == GameState::GameOver)
            initGame();
        break;
    }
}

void GameWidget::keyReleaseEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Left:
    case Qt::Key_Q:
        m_keyLeft = false; break;
    case Qt::Key_Right:
    case Qt::Key_D:
        m_keyRight = false; break;
    case Qt::Key_Up:
    case Qt::Key_Z:
        m_keyUp = false; break;
    case Qt::Key_Down:
    case Qt::Key_S:
        m_keyDown = false; break;
    case Qt::Key_Space:
        m_keyShoot = false; break;
    }
}

void GameWidget::resizeEvent(QResizeEvent *)
{
    // Reposition stars to fit new size
    for (auto &s : m_stars) {
        if (s.x > width()) s.x = QRandomGenerator::global()->bounded(width());
        if (s.y > height()) s.y = QRandomGenerator::global()->bounded(height());
    }
}

// ============================================================
//  PAINT EVENT
// ============================================================
void GameWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Apply screen shake
    if (m_shakeDuration > 0) {
        p.translate(m_shakeX, m_shakeY);
    }

    // Background
    QLinearGradient bgGrad(0, 0, 0, height());
    bgGrad.setColorAt(0, QColor(5, 5, 25));
    bgGrad.setColorAt(0.5, QColor(10, 10, 40));
    bgGrad.setColorAt(1, QColor(15, 5, 30));
    p.fillRect(rect(), bgGrad);

    drawStars(p);

    if (m_state == GameState::Menu) {
        drawMenuScreen(p);
    } else {
        drawParticles(p);
        drawPowerUps(p);
        drawBullets(p);
        drawEnemies(p);
        drawPlayer(p);
        drawFloatingTexts(p);
        drawHUD(p);

        if (m_state == GameState::Paused)  drawPauseScreen(p);
        if (m_state == GameState::GameOver) drawGameOverScreen(p);
    }
}

// ============================================================
//  DRAWING FUNCTIONS
// ============================================================

// ---- Stars ----
void GameWidget::drawStars(QPainter &p)
{
    for (const auto &s : m_stars) {
        int alpha = s.brightness + int(std::sin(m_gameTime * 2 + s.x) * 30);
        alpha = qBound(60, alpha, 255);
        QColor c(alpha, alpha, alpha + 20);
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(QPointF(s.x, s.y), s.size * 0.5f, s.size * 0.5f);
    }
}

// ---- Player ----
void GameWidget::drawPlayer(QPainter &p)
{
    if (m_state != GameState::Playing && m_state != GameState::Paused) return;

    // Blinking when invincible
    if (m_player.invincibleTimer > 0) {
        if (int(m_player.invincibleTimer * 10) % 2 == 0) return;
    }

    QColor bodyColor = QColor(50, 150, 255);
    QColor accent = QColor(130, 200, 255);

    if (m_player.rapidFire)   bodyColor = QColor(255, 200, 50);
    if (m_player.tripleShot)  accent = QColor(50, 255, 100);

    drawShip(p, m_player.x, m_player.y,
             m_player.width, m_player.height,
             bodyColor, accent, m_player.shieldActive);
}

void GameWidget::drawShip(QPainter &p, float x, float y, int w, int h,
                           const QColor &bodyColor, const QColor &accentColor,
                           bool shield)
{
    p.save();
    p.translate(x, y);

    // Engine glow
    QRadialGradient engineGlow(0, h * 0.4f, w * 0.4f);
    engineGlow.setColorAt(0, QColor(255, 200, 50, 180));
    engineGlow.setColorAt(0.5, QColor(255, 100, 20, 80));
    engineGlow.setColorAt(1, QColor(255, 50, 0, 0));
    p.setBrush(engineGlow);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(0, h * 0.4f), w * 0.35f, w * 0.35f + QRandomGenerator::global()->bounded(5));

    // Main body (triangle/ship shape)
    QPainterPath shipPath;
    shipPath.moveTo(0, -h / 2.0f);         // nose
    shipPath.lineTo(-w * 0.15f, -h * 0.1f); // left neck
    shipPath.lineTo(-w / 2.0f, h / 2.0f);   // left wing tip
    shipPath.lineTo(-w * 0.1f, h * 0.3f);   // left inner
    shipPath.lineTo(0, h * 0.4f);            // bottom center
    shipPath.lineTo(w * 0.1f, h * 0.3f);    // right inner
    shipPath.lineTo(w / 2.0f, h / 2.0f);    // right wing tip
    shipPath.lineTo(w * 0.15f, -h * 0.1f);  // right neck
    shipPath.closeSubpath();

    QLinearGradient bodyGrad(0, -h / 2, 0, h / 2);
    bodyGrad.setColorAt(0, accentColor);
    bodyGrad.setColorAt(1, bodyColor);
    p.setBrush(bodyGrad);
    p.setPen(QPen(accentColor.lighter(130), 1));
    p.drawPath(shipPath);

    // Cockpit
    QRadialGradient cockpit(0, -h * 0.15f, w * 0.12f);
    cockpit.setColorAt(0, QColor(200, 230, 255, 220));
    cockpit.setColorAt(1, QColor(100, 180, 255, 100));
    p.setBrush(cockpit);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(0, -h * 0.15f), w * 0.1f, h * 0.12f);

    // Shield bubble
    if (shield) {
        float pulse = std::sin(m_gameTime * 6) * 0.1f + 0.9f;
        QRadialGradient shieldGrad(0, 0, w * 0.9f * pulse);
        shieldGrad.setColorAt(0, QColor(100, 200, 255, 0));
        shieldGrad.setColorAt(0.7, QColor(100, 200, 255, 30));
        shieldGrad.setColorAt(0.9, QColor(100, 200, 255, 80));
        shieldGrad.setColorAt(1, QColor(150, 220, 255, 120));
        p.setBrush(shieldGrad);
        p.setPen(QPen(QColor(100, 200, 255, 150), 2));
        p.drawEllipse(QPointF(0, 0), w * 0.85f * pulse, h * 0.85f * pulse);
    }

    p.restore();
}

// ---- Enemies ----
void GameWidget::drawEnemies(QPainter &p)
{
    for (const auto &e : m_enemies) {
        if (!e.alive) continue;
        if (e.type == EnemyType::Boss)
            drawBoss(p, e);
        else
            drawEnemyShip(p, e);
    }
}

void GameWidget::drawEnemyShip(QPainter &p, const Enemy &e)
{
    p.save();
    p.translate(e.x, e.y);

    float w = e.width / 2.0f;
    float h = e.height / 2.0f;

    QPainterPath path;
    if (e.type == EnemyType::Basic) {
        // Diamond shape
        path.moveTo(0, -h);
        path.lineTo(w, 0);
        path.lineTo(0, h);
        path.lineTo(-w, 0);
        path.closeSubpath();
    } else if (e.type == EnemyType::Fast) {
        // Narrow triangle pointing down
        path.moveTo(0, h);
        path.lineTo(-w, -h * 0.6f);
        path.lineTo(-w * 0.3f, -h * 0.2f);
        path.lineTo(0, -h);
        path.lineTo(w * 0.3f, -h * 0.2f);
        path.lineTo(w, -h * 0.6f);
        path.closeSubpath();
    } else { // Tank
        // Hexagon-like
        path.moveTo(0, -h);
        path.lineTo(w * 0.6f, -h * 0.6f);
        path.lineTo(w, 0);
        path.lineTo(w * 0.7f, h * 0.7f);
        path.lineTo(0, h);
        path.lineTo(-w * 0.7f, h * 0.7f);
        path.lineTo(-w, 0);
        path.lineTo(-w * 0.6f, -h * 0.6f);
        path.closeSubpath();
    }

    QLinearGradient grad(0, -h, 0, h);
    grad.setColorAt(0, e.accentColor);
    grad.setColorAt(1, e.baseColor);
    p.setBrush(grad);
    p.setPen(QPen(e.accentColor.lighter(120), 1));
    p.drawPath(path);

    // Eye / center detail
    p.setBrush(QColor(255, 255, 255, 180));
    p.setPen(Qt::NoPen);
    float eyeSize = (e.type == EnemyType::Tank) ? 6 : 4;
    p.drawEllipse(QPointF(0, 0), eyeSize, eyeSize);

    // Health bar for tanks
    if (e.type == EnemyType::Tank && e.hp < e.maxHp) {
        drawHealthBar(p, -w, -h - 12, e.width, 6,
                      float(e.hp) / float(e.maxHp),
                      QColor(50, 255, 50), QColor(80, 80, 80));
    }

    p.restore();
}

void GameWidget::drawBoss(QPainter &p, const Enemy &e)
{
    p.save();
    p.translate(e.x, e.y);

    float w = e.width / 2.0f;
    float h = e.height / 2.0f;

    // Boss body - large menacing shape
    QPainterPath body;
    body.moveTo(0, -h);
    body.lineTo(w * 0.4f, -h * 0.8f);
    body.lineTo(w, -h * 0.3f);
    body.lineTo(w * 0.9f, h * 0.3f);
    body.lineTo(w * 0.5f, h);
    body.lineTo(-w * 0.5f, h);
    body.lineTo(-w * 0.9f, h * 0.3f);
    body.lineTo(-w, -h * 0.3f);
    body.lineTo(-w * 0.4f, -h * 0.8f);
    body.closeSubpath();

    QLinearGradient grad(0, -h, 0, h);
    grad.setColorAt(0, QColor(255, 100, 50));
    grad.setColorAt(0.5, e.baseColor);
    grad.setColorAt(1, QColor(100, 20, 20));
    p.setBrush(grad);
    p.setPen(QPen(QColor(255, 150, 80), 2));
    p.drawPath(body);

    // Wings
    QPainterPath leftWing, rightWing;
    leftWing.moveTo(-w * 0.8f, -h * 0.2f);
    leftWing.lineTo(-w * 1.3f, h * 0.1f);
    leftWing.lineTo(-w * 1.1f, h * 0.5f);
    leftWing.lineTo(-w * 0.7f, h * 0.3f);
    leftWing.closeSubpath();

    rightWing.moveTo(w * 0.8f, -h * 0.2f);
    rightWing.lineTo(w * 1.3f, h * 0.1f);
    rightWing.lineTo(w * 1.1f, h * 0.5f);
    rightWing.lineTo(w * 0.7f, h * 0.3f);
    rightWing.closeSubpath();

    p.setBrush(QColor(180, 50, 50));
    p.drawPath(leftWing);
    p.drawPath(rightWing);

    // Boss eyes
    float eyePulse = std::sin(m_gameTime * 5) * 2;
    p.setBrush(QColor(255, 255, 0));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(-15, -h * 0.3f), 8 + eyePulse, 6 + eyePulse);
    p.drawEllipse(QPointF(15, -h * 0.3f), 8 + eyePulse, 6 + eyePulse);

    // Boss health bar
    drawHealthBar(p, -w, -h - 18, e.width, 10,
                  float(e.hp) / float(e.maxHp),
                  QColor(255, 50, 50), QColor(60, 60, 60));

    p.restore();
}

// ---- Bullets ----
void GameWidget::drawBullets(QPainter &p)
{
    for (const auto &b : m_bullets) {
        p.save();
        p.translate(b.x, b.y);

        if (b.isPlayer) {
            // Player bullet - glowing elongated shape
            QRadialGradient glow(0, 0, b.width * 2);
            glow.setColorAt(0, QColor(b.color.red(), b.color.green(), b.color.blue(), 150));
            glow.setColorAt(1, QColor(b.color.red(), b.color.green(), b.color.blue(), 0));
            p.setBrush(glow);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(0, 0), b.width * 2, b.height * 0.8f);

            p.setBrush(b.color);
            p.drawRoundedRect(-b.width / 2.0f, -b.height / 2.0f,
                              b.width, b.height, 2, 2);
        } else {
            // Enemy bullet - red orb
            QRadialGradient glow(0, 0, b.width * 2);
            glow.setColorAt(0, QColor(255, 150, 100, 180));
            glow.setColorAt(1, QColor(255, 50, 50, 0));
            p.setBrush(glow);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(0, 0), b.width * 2, b.width * 2);

            p.setBrush(b.color);
            p.drawEllipse(QPointF(0, 0), b.width / 2.0f, b.height / 2.0f);
        }

        p.restore();
    }
}

// ---- Power-ups ----
void GameWidget::drawPowerUps(QPainter &p)
{
    for (const auto &pu : m_powerUps) {
        if (!pu.alive) continue;

        p.save();
        p.translate(pu.x, pu.y);

        float pulse = std::sin(pu.timeAlive * 5) * 3;
        float rot = pu.timeAlive * 2;
        p.rotate(rot);

        QColor color;
        QString symbol;
        switch (pu.type) {
        case PowerUpType::Shield:     color = QColor(80, 180, 255); symbol = "S"; break;
        case PowerUpType::RapidFire:  color = QColor(255, 200, 50); symbol = "R"; break;
        case PowerUpType::TripleShot:  color = QColor(50, 255, 100); symbol = "T"; break;
        case PowerUpType::ExtraLife:   color = QColor(255, 80, 80);  symbol = "+"; break;
        }

        // Glow
        QRadialGradient glow(0, 0, pu.size + pulse + 8);
        glow.setColorAt(0, QColor(color.red(), color.green(), color.blue(), 100));
        glow.setColorAt(1, QColor(color.red(), color.green(), color.blue(), 0));
        p.setBrush(glow);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(0, 0), pu.size + pulse + 8, pu.size + pulse + 8);

        // Diamond shape
        QPainterPath diamond;
        float s = pu.size + pulse;
        diamond.moveTo(0, -s);
        diamond.lineTo(s, 0);
        diamond.lineTo(0, s);
        diamond.lineTo(-s, 0);
        diamond.closeSubpath();

        p.setBrush(color);
        p.setPen(QPen(color.lighter(150), 2));
        p.drawPath(diamond);

        // Symbol
        p.setPen(Qt::white);
        QFont f("Arial", 14, QFont::Bold);
        p.setFont(f);
        p.drawText(QRectF(-s, -s, s * 2, s * 2), Qt::AlignCenter, symbol);

        p.restore();
    }
}

// ---- Particles ----
void GameWidget::drawParticles(QPainter &p)
{
    for (const auto &pt : m_particles) {
        float alpha = (pt.life / pt.maxLife) * 255;
        QColor c = pt.color;
        c.setAlpha(qBound(0, int(alpha), 255));
        p.setPen(Qt::NoPen);
        p.setBrush(c);

        float size = pt.size * (pt.life / pt.maxLife);
        p.drawEllipse(QPointF(pt.x, pt.y), size * 0.5f, size * 0.5f);
    }
}

// ---- Floating texts ----
void GameWidget::drawFloatingTexts(QPainter &p)
{
    for (const auto &ft : m_floatingTexts) {
        float alpha = (ft.life / 1.5f) * 255;
        QColor c = ft.color;
        c.setAlpha(qBound(0, int(alpha), 255));

        QFont f("Arial", 16, QFont::Bold);
        p.setFont(f);
        p.setPen(c);

        QFontMetrics fm(f);
        int tw = fm.horizontalAdvance(ft.text);
        p.drawText(QPointF(ft.x - tw / 2.0f, ft.y), ft.text);
    }
}

// ---- Health bar helper ----
void GameWidget::drawHealthBar(QPainter &p, float x, float y, int w, int h,
                                float ratio, const QColor &fg, const QColor &bg)
{
    ratio = qBound(0.0f, ratio, 1.0f);
    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawRoundedRect(QRectF(x, y, w, h), 2, 2);
    p.setBrush(fg);
    p.drawRoundedRect(QRectF(x, y, w * ratio, h), 2, 2);
}

// ---- HUD ----
void GameWidget::drawHUD(QPainter &p)
{
    QFont fontMain("Arial", 16, QFont::Bold);
    QFont fontSmall("Arial", 12);

    // Score
    p.setFont(fontMain);
    p.setPen(QColor(255, 255, 255));
    p.drawText(15, 30, "SCORE: " + QString::number(m_score));

    // High score
    p.setFont(fontSmall);
    p.setPen(QColor(180, 180, 180));
    p.drawText(15, 50, "HIGH SCORE: " + QString::number(m_highScore));

    // Wave
    p.setFont(fontMain);
    p.setPen(QColor(255, 200, 100));
    p.drawText(width() - 150, 30, "WAVE " + QString::number(m_wave));

    // Wave announcement
    if (m_waveAnnounce) {
        float alpha = qBound(0.0f, m_waveAnnounceTimer, 1.0f) * 255;
        QColor annColor(255, 255, 100, int(alpha));
        p.setPen(annColor);
        QFont bigFont("Arial", 32, QFont::Bold);
        p.setFont(bigFont);

        QString waveText = "WAVE " + QString::number(m_wave);
        if (m_wave % 5 == 0) waveText += " - BOSS!";

        QFontMetrics fm(bigFont);
        int tw = fm.horizontalAdvance(waveText);
        p.drawText((width() - tw) / 2, height() / 2 - 50, waveText);
    }

    // Lives (hearts)
    p.setFont(fontMain);
    p.setPen(QColor(255, 80, 80));
    QString livesStr = "";
    for (int i = 0; i < m_player.lives; ++i) livesStr += "\u2764 ";
    p.drawText(15, height() - 15, livesStr);

    // HP bar
    int hpBarW = 120;
    int hpBarH = 8;
    float hpRatio = float(m_player.hp) / float(m_player.maxHp);
    QColor hpColor = (hpRatio > 0.5f) ? QColor(50, 255, 50) :
                     (hpRatio > 0.25f) ? QColor(255, 200, 50) : QColor(255, 50, 50);
    drawHealthBar(p, 15, height() - 60, hpBarW, hpBarH, hpRatio, hpColor, QColor(60, 60, 60));

    p.setFont(fontSmall);
    p.setPen(QColor(200, 200, 200));
    p.drawText(15, height() - 38, "HP");

    // Active power-ups
    int puX = width() - 130;
    int puY = 45;
    p.setFont(fontSmall);

    if (m_player.shieldActive) {
        p.setPen(QColor(80, 180, 255));
        int secs = m_player.shieldTimer / 60;
        p.drawText(puX, puY, "SHIELD " + QString::number(secs) + "s");
        puY += 18;
    }
    if (m_player.rapidFire) {
        p.setPen(QColor(255, 200, 50));
        int secs = m_player.rapidFireTimer / 60;
        p.drawText(puX, puY, "RAPID " + QString::number(secs) + "s");
        puY += 18;
    }
    if (m_player.tripleShot) {
        p.setPen(QColor(50, 255, 100));
        int secs = m_player.tripleShotTimer / 60;
        p.drawText(puX, puY, "TRIPLE " + QString::number(secs) + "s");
        puY += 18;
    }

    // Combo counter
    if (m_combo > 1) {
        p.setFont(QFont("Arial", 18, QFont::Bold));
        float comboAlpha = qBound(0.0f, m_comboTimer / 0.5f, 1.0f) * 255;
        p.setPen(QColor(255, 255, 100, int(comboAlpha)));
        p.drawText(width() / 2 - 40, 30, "COMBO x" + QString::number(m_combo));
    }
}

// ---- Menu Screen ----
void GameWidget::drawMenuScreen(QPainter &p)
{
    // Semi-transparent overlay
    p.fillRect(rect(), QColor(0, 0, 0, 100));

    int cx = width() / 2;
    int cy = height() / 2;

    // Title
    QFont titleFont("Arial", 52, QFont::Bold);
    p.setFont(titleFont);

    // Title gradient
    QLinearGradient titleGrad(cx - 200, cy - 120, cx + 200, cy - 60);
    titleGrad.setColorAt(0, QColor(80, 150, 255));
    titleGrad.setColorAt(0.5, QColor(180, 120, 255));
    titleGrad.setColorAt(1, QColor(255, 80, 150));

    // Shadow
    p.setPen(QColor(0, 0, 0, 180));
    QFontMetrics fm(titleFont);
    int tw = fm.horizontalAdvance("SPACE SHOOTER");
    p.drawText(cx - tw / 2 + 3, cy - 73, "SPACE SHOOTER");

    // Title text with gradient pen
    p.setPen(QPen(QBrush(titleGrad), 2));
    p.drawText(cx - tw / 2, cy - 76, "SPACE SHOOTER");

    // Subtitle
    QFont subFont("Segoe UI", 16);
    p.setFont(subFont);
    p.setPen(QColor(150, 200, 255));
    QString sub = "par RODRIGUE";
    QFontMetrics fmSub(subFont);
    int stw = fmSub.horizontalAdvance(sub);
    p.drawText(cx - stw / 2, cy - 40, sub);

    // Menu options
    QFont menuFont("Arial", 22, QFont::Bold);

    // Pulsing "ENTER" text
    float pulse = std::sin(m_gameTime * 3) * 0.3f + 0.7f;
    int alpha = int(pulse * 255);
    p.setPen(QColor(255, 255, 255, alpha));
    p.setFont(menuFont);
    QString startText = "Appuyez sur ENTREE pour jouer";
    QFontMetrics fmMenu(menuFont);
    int mtw = fmMenu.horizontalAdvance(startText);
    p.drawText(cx - mtw / 2, cy + 30, startText);

    // Controls info
    QFont ctrlFont("Arial", 14);
    p.setFont(ctrlFont);
    p.setPen(QColor(180, 180, 180));
    QStringList controls = {
        "Fleches / ZQSD - Deplacer",
        "ESPACE - Tirer",
        "P / ECHAP - Pause"
    };
    for (int i = 0; i < controls.size(); ++i) {
        QString text = controls[i];
        QFontMetrics fmCtrl(ctrlFont);
        int ctw = fmCtrl.horizontalAdvance(text);
        p.drawText(cx - ctw / 2, cy + 80 + i * 25, text);
    }

    // Update game time for menu animations
    m_gameTime += 1.0f / 60.0f;

    // High score display
    if (m_highScore > 0) {
        QFont hsFont("Arial", 18, QFont::Bold);
        p.setFont(hsFont);
        p.setPen(QColor(255, 215, 0));
        QString hsText = "HIGH SCORE: " + QString::number(m_highScore);
        QFontMetrics fmHS(hsFont);
        int htw = fmHS.horizontalAdvance(hsText);
        p.drawText(cx - htw / 2, cy + 180, hsText);
    }
}

// ---- Pause Screen ----
void GameWidget::drawPauseScreen(QPainter &p)
{
    p.fillRect(rect(), QColor(0, 0, 0, 120));

    int cx = width() / 2;
    int cy = height() / 2;

    QFont bigFont("Arial", 42, QFont::Bold);
    p.setFont(bigFont);
    p.setPen(QColor(255, 255, 255));
    QString pauseText = "PAUSE";
    QFontMetrics fm(bigFont);
    int tw = fm.horizontalAdvance(pauseText);
    p.drawText(cx - tw / 2, cy - 10, pauseText);

    QFont smallFont("Arial", 18);
    p.setFont(smallFont);
    p.setPen(QColor(200, 200, 200));
    QString hint = "Appuyez sur P pour reprendre";
    QFontMetrics fm2(smallFont);
    int tw2 = fm2.horizontalAdvance(hint);
    p.drawText(cx - tw2 / 2, cy + 30, hint);
}

// ---- Game Over Screen ----
void GameWidget::drawGameOverScreen(QPainter &p)
{
    p.fillRect(rect(), QColor(0, 0, 0, 150));

    int cx = width() / 2;
    int cy = height() / 2;

    QFont goFont("Arial", 48, QFont::Bold);
    p.setFont(goFont);

    // Shadow
    p.setPen(QColor(0, 0, 0, 180));
    QString goText = "GAME OVER";
    QFontMetrics fm(goFont);
    int tw = fm.horizontalAdvance(goText);
    p.drawText(cx - tw / 2 + 3, cy - 63, goText);

    // Main text
    QLinearGradient goGrad(cx - 100, cy - 100, cx + 100, cy - 50);
    goGrad.setColorAt(0, QColor(255, 80, 80));
    goGrad.setColorAt(1, QColor(255, 200, 50));
    p.setPen(QPen(QBrush(goGrad), 2));
    p.drawText(cx - tw / 2, cy - 66, goText);

    // Score
    QFont scoreFont("Arial", 24, QFont::Bold);
    p.setFont(scoreFont);
    p.setPen(QColor(255, 255, 255));
    QString scoreText = "Score: " + QString::number(m_score);
    QFontMetrics fmScore(scoreFont);
    int stw = fmScore.horizontalAdvance(scoreText);
    p.drawText(cx - stw / 2, cy, scoreText);

    // Wave reached
    QFont waveFont("Arial", 18);
    p.setFont(waveFont);
    p.setPen(QColor(200, 200, 200));
    QString waveText = "Wave atteinte: " + QString::number(m_wave);
    QFontMetrics fmWave(waveFont);
    int wtw = fmWave.horizontalAdvance(waveText);
    p.drawText(cx - wtw / 2, cy + 30, waveText);

    // New high score?
    if (m_score >= m_highScore && m_score > 0) {
        QFont hsFont("Arial", 20, QFont::Bold);
        p.setFont(hsFont);
        float pulse = std::sin(m_gameTime * 4) * 0.3f + 0.7f;
        p.setPen(QColor(255, 215, 0, int(pulse * 255)));
        QString newHS = "NOUVEAU HIGH SCORE!";
        QFontMetrics fmHS(hsFont);
        int htw = fmHS.horizontalAdvance(newHS);
        p.drawText(cx - htw / 2, cy + 65, newHS);
    }

    // Restart hint
    float pulse = std::sin(m_gameTime * 3) * 0.3f + 0.7f;
    QFont restartFont("Arial", 18);
    p.setFont(restartFont);
    p.setPen(QColor(255, 255, 255, int(pulse * 255)));
    QString restart = "Appuyez sur ENTREE pour rejouer";
    QFontMetrics fmRestart(restartFont);
    int rtw = fmRestart.horizontalAdvance(restart);
    p.drawText(cx - rtw / 2, cy + 110, restart);

    // Update game time for animations
    m_gameTime += 1.0f / 60.0f;
}
