#include "gamemanager.h"

#include <QRandomGenerator>
#include <QtGlobal>
#include <cmath>

namespace {
constexpr float GroundY = 620.0f;

bool horizontalOverlap(const QRectF &a, const QRectF &b)
{
    return a.right() > b.left() && a.left() < b.right();
}

float approach(float value, float target, float amount)
{
    if (value < target) {
        return qMin(value + amount, target);
    }
    return qMax(value - amount, target);
}

QString localizedLogMessage(const QString &message)
{
    if (message == "Game started") return "游戏开始";
    if (message == "Game Over") return "游戏结束";
    if (message == "Victory") return "胜利！";
    if (message == "Boss appeared") return "首领出现！";
    if (message == "Boss barrier raised") return "首领结界升起";
    if (message == "Portal opened") return "传送门已开启！";
    if (message == "Wave started") return "敌人出现";
    if (message == "Wave cleared") return "敌人已清理";
    if (message == "Not enough MP") return "法力不足";
    if (message == "Perfect Dodge!") return "完美闪避！";
    if (message == "Double Jump") return "二段跳";
    if (message == "Tip: Watch enemy startup and dodge.") return "提示：观察敌人前摇并闪避";
    if (message == "Tip: Heavy attacks can break guard.") return "提示：重攻击可破防";
    if (message == "Level Up! ATK increased.") return "升级！攻击力提升";
    if (message == "Counter Chance!") return "破绽出现！";
    if (message == "Boss staggered!") return "首领破韧！";
    if (message == "Monster defeated") return "敌人已击败";
    if (message == "Player hurt") return "受到伤害";
    if (message == "Skill used") return QString();

    if (message.startsWith("Retry Stage ")) {
        return QString("重试第 %1 关").arg(message.mid(QString("Retry Stage ").size()));
    }
    if (message.startsWith("Stage ") && message.contains(":")) {
        const QString n = message.section(' ', 1, 1).remove(':');
        if (message.contains("第 ")) return message.section(':', 1).trimmed();
        if (message.contains("Forgotten Forest")) return QString("第 %1 关：遗忘森林").arg(n);
        if (message.contains("Crystal Cave")) return QString("第 %1 关：水晶洞窟").arg(n);
        if (message.contains("Dark Fortress")) return QString("第 %1 关：黑暗堡垒").arg(n);
    }
    if (message.startsWith("Stage ") && message.endsWith(" Clear")) {
        const QString n = message.section(' ', 1, 1);
        return QString("第 %1 关完成！").arg(n);
    }
    if (message.contains("Phase 2")) {
        return "首领进入二阶段！";
    }
    if (message.contains("defeated")) {
        return "首领已被击败！";
    }
    return message;
}

bool isImportantLogMessage(const QString &message)
{
    return message.contains("关：")
            || message.contains("首领出现")
            || message.contains("二阶段")
            || message.contains("传送门")
            || message.contains("关完成")
            || message.contains("完美闪避")
            || message.contains("强化技能")
            || message.contains("升级")
            || message.contains("胜利")
            || message.contains("游戏结束");
}
}

GameManager::GameManager()
{
    resetAll();
    m_state = GameState::MainMenu;
}

GameState GameManager::state() const { return m_state; }
const Player &GameManager::player() const { return m_player; }
const QVector<Monster> &GameManager::monsters() const { return m_monsters; }
const QVector<Platform> &GameManager::platforms() const { return m_stage.platforms; }
const QVector<EnvironmentalHazard> &GameManager::hazards() const { return m_stage.hazards; }
const QVector<WaveZone> &GameManager::waveZones() const { return m_stage.waveZones; }
const QVector<Effect> &GameManager::effects() const { return m_effects; }
const QVector<FloatingText> &GameManager::floatingTexts() const { return m_floatingTexts; }
const QVector<Pickup> &GameManager::pickups() const { return m_pickups; }
const QVector<SkillProjectile> &GameManager::skillProjectiles() const { return m_skillProjectiles; }
const QStringList &GameManager::battleLogs() const { return m_battleLogs; }
const StageInfo &GameManager::stage() const { return m_stage; }
QRectF GameManager::portalRect() const { return m_stage.portalRect; }
bool GameManager::portalOpen() const { return m_portalOpen; }
bool GameManager::bossActive() const { return m_bossActive; }
float GameManager::cameraX() const { return m_cameraX; }
float GameManager::levelWidth() const { return m_stage.levelWidth; }
float GameManager::levelHeight() const { return m_stage.levelHeight; }
int GameManager::kills() const { return m_kills; }
int GameManager::gold() const { return m_player.gold; }
int GameManager::score() const { return m_kills * 100 + m_player.gold * 10 + m_player.level * 200; }
int GameManager::currentStageIndex() const { return m_stage.stageIndex; }
QString GameManager::stageClearText() const { return m_stageClearText; }

const Monster *GameManager::boss() const
{
    for (const Monster &monster : m_monsters) {
        if (monster.isBoss && monster.alive && monster.active) {
            return &monster;
        }
    }
    return nullptr;
}

QString GameManager::playerStateName() const
{
    switch (m_player.state) {
    case PlayerState::Idle: return "待机";
    case PlayerState::Run: return "奔跑";
    case PlayerState::Jump: return "跳跃";
    case PlayerState::Fall: return "下落";
    case PlayerState::Attack1: return "普攻一段";
    case PlayerState::Attack2: return "普攻二段";
    case PlayerState::Attack3: return "普攻三段";
    case PlayerState::Skill1: return "技能斩击";
    case PlayerState::Skill2: return "突进闪避";
    case PlayerState::Skill3: return "星陨裂隙";
    case PlayerState::Skill4: return "火焰冲波";
    case PlayerState::Hurt: return "受击";
    case PlayerState::Dead: return "倒下";
    }
    return "待机";
}

float GameManager::screenShakeTimer() const { return m_screenShakeTimer; }
float GameManager::screenShakeIntensity() const { return m_screenShakeIntensity; }
float GameManager::screenFlashTimer() const { return m_screenFlashTimer; }
QColor GameManager::screenFlashColor() const { return m_screenFlashColor; }
QString GameManager::centerMessage() const { return m_centerMessage; }
float GameManager::centerMessageTimer() const { return m_centerMessageTimer; }
float GameManager::centerMessageMaxTimer() const { return m_centerMessageMaxTimer; }

void GameManager::setInput(const GameInput &input)
{
    m_input = input;
}

void GameManager::setViewWidth(float width)
{
    m_viewWidth = width;
}

void GameManager::startGame()
{
    resetAll();
    m_state = GameState::Playing;
    addLog("Game started");
    addLog("Stage 1: Forgotten Forest");
}

void GameManager::retryCurrentStage()
{
    const int stageIndex = qBound(1, m_stage.stageIndex, 3);
    loadStage(stageIndex, true);
    m_player.hp = m_player.maxHp;
    m_player.mp = m_player.maxMp;
    m_state = GameState::Playing;
    addLog(QString("Retry Stage %1").arg(stageIndex));
}

void GameManager::returnToMainMenu()
{
    resetAll();
    m_state = GameState::MainMenu;
}

void GameManager::togglePause()
{
    if (m_state == GameState::Playing) {
        m_previousStateBeforePause = m_state;
        m_state = GameState::Paused;
    } else if (m_state == GameState::Paused) {
        m_state = m_previousStateBeforePause;
    }
}

void GameManager::continueAfterStageClear()
{
    if (m_state == GameState::StageClear) {
        enterNextStage();
    }
}

void GameManager::update(float dt)
{
    if (m_state == GameState::StageClear) {
        m_stageClearTimer -= dt;
        updateScreenFeedback(dt);
        updateEffects(dt);
        updateFloatingTexts(dt);
        if (m_stageClearTimer <= 0.0f) {
            enterNextStage();
        }
        return;
    }

    if (m_state != GameState::Playing) {
        return;
    }

    m_startHintTimer = qMax(0.0f, m_startHintTimer - dt);

    if (m_hitStopTimer > 0.0f) {
        m_hitStopTimer = qMax(0.0f, m_hitStopTimer - dt);
        updateScreenFeedback(dt);
        updateEffects(dt);
        updateFloatingTexts(dt);
        updateCamera(dt);
        return;
    }

    updateStatusEffects(dt);
    updateInputAndPlayerState(dt);
    updateCombatDirector(dt);
    updatePhysics(dt);
    updatePlayerAction(dt);
    updateWaveZones();
    updateMonsters(dt);
    updateMonsterActions(dt);
    updateSkillProjectiles(dt);
    updateHazards(dt);
    resolveHitboxes();
    updatePickups(dt);
    updateEffects(dt);
    updateFloatingTexts(dt);
    updateCamera(dt);
    updateScreenFeedback(dt);
    checkGameOverOrVictory();
}

void GameManager::resetAll()
{
    m_player = Player();
    m_kills = 0;
    m_slimeTipShown = false;
    m_goblinTipShown = false;
    m_perfectDodgeTipShown = false;
    loadStage(1, false);
    m_battleLogs.clear();
}

void GameManager::loadStage(int stageIndex, bool preserveGrowth)
{
    Player previous = m_player;
    m_stage = createStage(stageIndex);
    if (preserveGrowth) {
        const int minHp = qMax(int(previous.maxHp * 0.7f), previous.hp);
        m_player = previous;
        m_player.hp = qMin(m_player.maxHp, qMax(minHp, previous.hp));
        m_player.mp = m_player.maxMp;
    } else {
        m_player = Player();
    }

    m_player.position = m_stage.spawnPoint;
    m_player.velocity = QPointF();
    m_player.state = PlayerState::Idle;
    m_player.attackPhase = AttackPhase::None;
    m_player.onGround = false;
    m_player.jumpCount = 0;
    m_player.coyoteTimer = 0.0f;
    m_player.jumpBufferTimer = 0.0f;
    m_player.skill1CooldownTimer = 0.0f;
    m_player.skill2CooldownTimer = 0.0f;
    m_player.skill3CooldownTimer = 0.0f;
    m_player.skill4CooldownTimer = 0.0f;
    m_player.attackTimer = 0.0f;
    m_player.comboTimer = 0.0f;
    m_player.hurtTimer = 0.0f;
    m_player.invincibleTimer = 0.0f;
    m_player.perfectDodgeTimer = 0.0f;
    m_player.perfectDodgeCooldownTimer = 0.0f;
    m_player.perfectDodgeTriggeredThisDash = false;
    m_player.hitTargetsThisAction.clear();

    m_monsters.clear();
    m_effects.clear();
    m_floatingTexts.clear();
    m_pickups.clear();
    m_skillProjectiles.clear();
    m_input = GameInput();
    m_portalOpen = false;
    m_bossActive = false;
    m_bossPhase2Logged = false;
    m_doubleJumpHintShown = false;
    m_startHintTimer = 4.0f;
    m_stageClearTimer = 0.0f;
    m_stageClearText.clear();
    m_cameraX = 0.0f;
    m_hitStopTimer = 0.0f;
    m_mpRegenRemainder = 0.0f;
    m_enemySkillLock = 0.0f;
    m_mageSkillLock = 0.0f;
    m_screenShakeTimer = 0.0f;
    m_screenShakeIntensity = 0.0f;
    m_screenFlashTimer = 0.0f;
    m_screenFlashMaxTimer = 0.0f;
    m_screenFlashColor = QColor(255, 255, 255, 0);
    m_centerMessage.clear();
    m_centerMessageTimer = 0.0f;
    m_centerMessageMaxTimer = 0.0f;
    buildStageActors();
}

StageInfo GameManager::createStage(int stageIndex) const
{
    StageInfo stage;
    if (stageIndex == 2) {
        initStage2(stage);
    } else if (stageIndex == 3) {
        initStage3(stage);
    } else {
        initStage1(stage);
    }
    return stage;
}

void GameManager::initStage1(StageInfo &stage) const
{
    stage.stageIndex = 1;
    stage.stageName = "第 1 关：遗忘森林";
    stage.themeName = "Forest";
    stage.bossName = "森林守卫";
    stage.levelWidth = 4400;
    stage.levelHeight = 720;
    stage.spawnPoint = QPointF(120, GroundY);
    stage.skyTop = QColor(20, 37, 39);
    stage.skyBottom = QColor(8, 16, 15);
    stage.platformTop = QColor(89, 100, 67);
    stage.platformBody = QColor(58, 48, 38);
    stage.platforms = {
        {QRectF(0, 620, 4400, 100), false},
        {QRectF(420, 540, 260, 30), true},
        {QRectF(780, 500, 260, 30), true},
        {QRectF(1250, 540, 280, 30), true},
        {QRectF(1660, 500, 260, 30), true},
        {QRectF(2180, 535, 300, 30), true},
        {QRectF(3100, 540, 260, 30), true}
    };
    stage.hazards = {
        {HazardType::IceSpike, QRectF(1500, 392, 120, 228), 0.85f, 0.25f, 2.2f, 0.25f, 10},
        {HazardType::FlameJet, QRectF(2050, 560, 120, 60), 0.75f, 0.34f, 2.4f, 1.15f, 12},
        {HazardType::ClampTrap, QRectF(2420, 594, 86, 26), 0.55f, 0.42f, 2.6f, 0.9f, 7},
        {HazardType::IceSpike, QRectF(2820, 380, 130, 240), 0.80f, 0.25f, 2.0f, 1.8f, 12}
    };
    stage.monsterSpawns = {
        {MonsterType::Slime, 460}, {MonsterType::Slime, 560, 540}, {MonsterType::Slime, 660}, {MonsterType::Goblin, 790},
        {MonsterType::Slime, 900, 500}, {MonsterType::Goblin, 1010},
        {MonsterType::Slime, 1240}, {MonsterType::Goblin, 1350, 540}, {MonsterType::Slime, 1460}, {MonsterType::Goblin, 1580},
        {MonsterType::Slime, 1700, 500}, {MonsterType::Goblin, 1840}, {MonsterType::Slime, 2220}, {MonsterType::Goblin, 2360, 535},
        {MonsterType::Slime, 2480}, {MonsterType::Slime, 2600}, {MonsterType::Goblin, 2740}, {MonsterType::Slime, 2860}, {MonsterType::Goblin, 2980},
        {MonsterType::Boss, 3620, GroundY, true}
    };
    stage.waveZones = {
        {QRectF(360, 0, 760, 620)},
        {QRectF(1180, 0, 1180, 620)},
        {QRectF(3300, 0, 820, 620), false, false, false, true}
    };
    stage.waveZones[0].monsterIds = {1, 2, 3, 4, 5, 6};
    stage.waveZones[1].monsterIds = {7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    stage.waveZones[2].monsterIds = {20};
    stage.bossArea = stage.waveZones[2].area;
    stage.portalRect = QRectF(4180, 520, 80, 100);
}

void GameManager::initStage2(StageInfo &stage) const
{
    stage.stageIndex = 2;
    stage.stageName = "第 2 关：水晶洞窟";
    stage.themeName = "Cave";
    stage.bossName = "水晶巨兽";
    stage.levelWidth = 4700;
    stage.levelHeight = 720;
    stage.spawnPoint = QPointF(120, GroundY);
    stage.skyTop = QColor(21, 25, 54);
    stage.skyBottom = QColor(12, 8, 28);
    stage.platformTop = QColor(89, 127, 150);
    stage.platformBody = QColor(43, 45, 66);
    stage.platforms = {
        {QRectF(0, 620, 4700, 100), false},
        {QRectF(390, 535, 260, 30), true},
        {QRectF(760, 485, 280, 30), true},
        {QRectF(1220, 540, 280, 30), true},
        {QRectF(1600, 470, 280, 30), true},
        {QRectF(2050, 520, 320, 30), true},
        {QRectF(2600, 510, 300, 30), true},
        {QRectF(3120, 545, 260, 30), true}
    };
    stage.hazards = {
        {HazardType::IceSpike, QRectF(1160, 360, 130, 260), 0.75f, 0.28f, 1.9f, 0.4f, 13},
        {HazardType::FlameJet, QRectF(1880, 560, 140, 60), 0.65f, 0.38f, 2.1f, 1.0f, 14},
        {HazardType::ClampTrap, QRectF(2370, 594, 96, 26), 0.50f, 0.46f, 2.25f, 1.35f, 8},
        {HazardType::IceSpike, QRectF(2820, 360, 150, 260), 0.72f, 0.28f, 1.85f, 1.65f, 14}
    };
    stage.monsterSpawns = {
        {MonsterType::Wolf, 520}, {MonsterType::Goblin, 650, 535}, {MonsterType::Wolf, 790}, {MonsterType::Goblin, 930, 485}, {MonsterType::Wolf, 1060},
        {MonsterType::Mage, 1320, 540}, {MonsterType::Wolf, 1440}, {MonsterType::Goblin, 1560}, {MonsterType::Mage, 1700, 470}, {MonsterType::Wolf, 1840},
        {MonsterType::Wolf, 2050}, {MonsterType::Mage, 2180, 520}, {MonsterType::Goblin, 2310}, {MonsterType::Wolf, 2440}, {MonsterType::Mage, 2580, 510}, {MonsterType::Goblin, 2720}, {MonsterType::Wolf, 2860}, {MonsterType::Mage, 3000},
        {MonsterType::Boss, 3920, GroundY, true}
    };
    stage.waveZones = {
        {QRectF(430, 0, 760, 620)},
        {QRectF(1320, 0, 1320, 620)},
        {QRectF(3500, 0, 850, 620), false, false, false, true}
    };
    stage.waveZones[0].monsterIds = {1, 2, 3, 4, 5};
    stage.waveZones[1].monsterIds = {6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
    stage.waveZones[2].monsterIds = {19};
    stage.bossArea = stage.waveZones[2].area;
    stage.portalRect = QRectF(4480, 520, 80, 100);
}

void GameManager::initStage3(StageInfo &stage) const
{
    stage.stageIndex = 3;
    stage.stageName = "第 3 关：黑暗堡垒";
    stage.themeName = "Fortress";
    stage.bossName = "深渊领主";
    stage.levelWidth = 5200;
    stage.levelHeight = 720;
    stage.spawnPoint = QPointF(120, GroundY);
    stage.skyTop = QColor(42, 20, 30);
    stage.skyBottom = QColor(9, 7, 14);
    stage.platformTop = QColor(104, 62, 66);
    stage.platformBody = QColor(40, 36, 44);
    stage.platforms = {
        {QRectF(0, 620, 5200, 100), false},
        {QRectF(420, 540, 260, 30), true},
        {QRectF(830, 500, 260, 30), true},
        {QRectF(1280, 540, 300, 30), true},
        {QRectF(1700, 470, 280, 30), true},
        {QRectF(2150, 520, 320, 30), true},
        {QRectF(2650, 540, 300, 30), true},
        {QRectF(3150, 480, 300, 30), true},
        {QRectF(3650, 535, 260, 30), true},
        {QRectF(3970, 548, 220, 30), true},
        {QRectF(4240, 500, 260, 30), true},
        {QRectF(4550, 548, 230, 30), true},
        {QRectF(4370, 430, 190, 28), true}
    };
    stage.hazards = {
        {HazardType::FlameJet, QRectF(1120, 558, 135, 62), 0.65f, 0.38f, 1.9f, 0.3f, 15},
        {HazardType::IceSpike, QRectF(2060, 350, 150, 270), 0.70f, 0.28f, 1.75f, 1.0f, 15},
        {HazardType::ClampTrap, QRectF(2620, 594, 100, 26), 0.45f, 0.50f, 2.0f, 0.85f, 9},
        {HazardType::FlameJet, QRectF(3000, 558, 150, 62), 0.58f, 0.42f, 1.8f, 1.55f, 16}
    };
    stage.monsterSpawns = {
        {MonsterType::Goblin, 500}, {MonsterType::Wolf, 620, 540}, {MonsterType::Goblin, 740}, {MonsterType::Wolf, 860, 500}, {MonsterType::Goblin, 1000},
        {MonsterType::Mage, 1360, 540}, {MonsterType::Wolf, 1480}, {MonsterType::Mage, 1600}, {MonsterType::Goblin, 1740, 470}, {MonsterType::Wolf, 1880},
        {MonsterType::Goblin, 2320}, {MonsterType::Mage, 2440, 520}, {MonsterType::Wolf, 2560}, {MonsterType::Goblin, 2680, 540}, {MonsterType::Mage, 2820}, {MonsterType::Wolf, 2960}, {MonsterType::Goblin, 3100}, {MonsterType::Mage, 3220, 480}, {MonsterType::Wolf, 3340},
        {MonsterType::Boss, 4350, GroundY, true}
    };
    stage.waveZones = {
        {QRectF(420, 0, 780, 620)},
        {QRectF(1320, 0, 1400, 620)},
        {QRectF(2850, 0, 720, 620)},
        {QRectF(3920, 0, 900, 620), false, false, false, true}
    };
    stage.waveZones[0].monsterIds = {1, 2, 3, 4, 5};
    stage.waveZones[1].monsterIds = {6, 7, 8, 9, 10};
    stage.waveZones[2].monsterIds = {11, 12, 13, 14, 15, 16, 17, 18, 19};
    stage.waveZones[3].monsterIds = {20};
    stage.bossArea = stage.waveZones[3].area;
    stage.portalRect = QRectF(4980, 520, 80, 100);
}

void GameManager::buildStageActors()
{
    m_nextMonsterId = 1;
    for (const MonsterSpawn &spawn : m_stage.monsterSpawns) {
        spawnMonster(spawn);
    }
}

int GameManager::spawnMonster(const MonsterSpawn &spawn)
{
    Monster monster;
    monster.id = m_nextMonsterId++;
    monster.position = QPointF(spawn.x, spawn.y);
    monster.spawnPosition = monster.position;
    monster.isBoss = spawn.isBoss;
    configureMonster(monster, spawn.type);
    applyStageScaling(monster, m_stage.stageIndex);
    m_monsters.append(monster);
    return monster.id;
}

void GameManager::configureMonster(Monster &monster, MonsterType type)
{
    monster.type = type;
    monster.state = MonsterState::Idle;
    monster.active = false;
    monster.returning = false;
    monster.alive = true;
    monster.facingRight = false;
    switch (type) {
    case MonsterType::Slime:
        monster.maxHp = 72; monster.attack = 10; monster.defense = 0; monster.moveSpeed = 104;
        monster.alertRange = 360; monster.chaseRange = 600; monster.returnRange = 760; monster.attackRange = 58;
        monster.hurtbox = QRectF(-20, -34, 40, 34);
        monster.maxPoise = 24;
        break;
    case MonsterType::Goblin:
        monster.maxHp = 135; monster.attack = 15; monster.defense = 2; monster.moveSpeed = 154;
        monster.alertRange = 430; monster.chaseRange = 700; monster.returnRange = 840; monster.attackRange = 72;
        monster.hurtbox = QRectF(-18, -58, 36, 58);
        monster.maxPoise = 44;
        break;
    case MonsterType::Wolf:
        monster.maxHp = 118; monster.attack = 18; monster.defense = 1; monster.moveSpeed = 218;
        monster.alertRange = 460; monster.chaseRange = 740; monster.returnRange = 880; monster.attackRange = 76;
        monster.hurtbox = QRectF(-28, -42, 56, 42);
        monster.maxPoise = 38;
        break;
    case MonsterType::Mage:
        monster.maxHp = 125; monster.attack = 14; monster.defense = 2; monster.moveSpeed = 96;
        monster.alertRange = 500; monster.chaseRange = 720; monster.returnRange = 840; monster.attackRange = 280;
        monster.hurtbox = QRectF(-18, -62, 36, 62);
        monster.maxPoise = 48;
        break;
    case MonsterType::Boss:
        monster.maxHp = 500; monster.attack = 21; monster.defense = 4; monster.moveSpeed = 118;
        monster.alertRange = 700; monster.chaseRange = 9999; monster.returnRange = 9999; monster.attackRange = 110;
        monster.hurtbox = QRectF(-45, -126, 90, 126);
        monster.isBoss = true;
        monster.maxPoise = 160;
        break;
    }
    monster.hp = monster.maxHp;
    monster.poise = monster.maxPoise;
}

void GameManager::applyStageScaling(Monster &monster, int stageIndex)
{
    float hpScale = 1.0f;
    float attackScale = 1.0f;
    if (stageIndex == 2) {
        hpScale = 1.22f;
        attackScale = 1.22f;
    } else if (stageIndex == 3) {
        hpScale = 1.48f;
        attackScale = 1.42f;
        if (monster.type == MonsterType::Goblin) {
            monster.defense += 1;
        }
        if (monster.type == MonsterType::Mage || monster.type == MonsterType::Wolf) {
            monster.maxPoise += 8;
        }
    }
    if (monster.isBoss) {
        monster.maxHp += (stageIndex - 1) * 120;
        monster.attack += (stageIndex - 1) * 5;
    }
    monster.maxHp = int(monster.maxHp * hpScale);
    monster.hp = monster.maxHp;
    monster.attack = int(monster.attack * attackScale);
}

void GameManager::updateInputAndPlayerState(float dt)
{
    m_player.invincibleTimer = qMax(0.0f, m_player.invincibleTimer - dt);
    m_player.perfectDodgeCooldownTimer = qMax(0.0f, m_player.perfectDodgeCooldownTimer - dt);
    m_player.comboTimer = qMax(0.0f, m_player.comboTimer - dt);
    m_player.jumpBufferTimer = qMax(0.0f, m_player.jumpBufferTimer - dt);
    m_player.skill1CooldownTimer = qMax(0.0f, m_player.skill1CooldownTimer - dt);
    m_player.skill2CooldownTimer = qMax(0.0f, m_player.skill2CooldownTimer - dt);
    m_player.skill3CooldownTimer = qMax(0.0f, m_player.skill3CooldownTimer - dt);
    m_player.skill4CooldownTimer = qMax(0.0f, m_player.skill4CooldownTimer - dt);
    m_player.perfectDodgeTimer = qMax(0.0f, m_player.perfectDodgeTimer - dt);
    m_player.jumpHeld = m_input.jumpHeld;

    m_mpRegenRemainder += 3.0f * dt;
    const int mpRestore = int(m_mpRegenRemainder);
    if (mpRestore > 0) {
        m_player.mp = qMin(m_player.maxMp, m_player.mp + mpRestore);
        m_mpRegenRemainder -= mpRestore;
    }

    if (m_input.jumpPressed) {
        m_player.jumpBufferTimer = m_player.jumpBufferTimeMax;
    }
    if (m_input.jumpReleased && m_player.velocity.y() < 0.0f
            && m_player.state != PlayerState::Skill2
            && m_player.state != PlayerState::Hurt
            && m_player.state != PlayerState::Dead) {
        m_player.velocity.setY(m_player.velocity.y() * 0.45f);
    }

    if (m_player.comboTimer <= 0.0f && !isActionState(m_player.state)) {
        m_player.comboStep = 0;
    }

    if (m_player.state == PlayerState::Hurt || m_player.state == PlayerState::Dead) {
        return;
    }

    if (m_input.attackPressed) {
        tryStartAttack();
    }
    if (m_input.skill1Pressed) {
        tryStartSkill1();
    }
    if (m_input.skill2Pressed) {
        tryStartSkill2();
    }
    if (m_input.skill3Pressed) {
        tryStartSkill3();
    }
    if (m_input.skill4Pressed) {
        tryStartSkill4();
    }

    if ((isPlayerControllable() || m_player.state == PlayerState::Jump || m_player.state == PlayerState::Fall)
            && m_player.jumpBufferTimer > 0.0f) {
        if (m_player.onGround || m_player.coyoteTimer > 0.0f) {
            performJump(false);
        } else if (m_player.jumpCount < m_player.maxJumpCount) {
            performJump(true);
        }
    }

    applyHorizontalControl(dt);

    if (!isPlayerControllable()) {
        return;
    }

    if (!m_player.onGround) {
        m_player.state = m_player.velocity.y() < 0.0 ? PlayerState::Jump : PlayerState::Fall;
    } else {
        const bool moving = std::abs(m_player.velocity.x()) > 12.0f;
        m_player.state = moving ? PlayerState::Run : PlayerState::Idle;
    }
}

void GameManager::applyHorizontalControl(float dt)
{
    if (m_player.state == PlayerState::Hurt || m_player.state == PlayerState::Dead || m_player.state == PlayerState::Skill2) {
        return;
    }
    if (m_player.rootTimer > 0.0f) {
        m_player.velocity.setX(approach(m_player.velocity.x(), 0.0f, m_player.groundFriction * dt));
        return;
    }

    const int direction = (m_input.moveRight ? 1 : 0) - (m_input.moveLeft ? 1 : 0);
    if (direction != 0) {
        m_player.facingRight = direction > 0;
    }

    float accel = m_player.acceleration * (m_player.onGround ? 1.0f : m_player.airControl);
    if (isActionState(m_player.state)) {
        if (m_player.state == PlayerState::Skill3) {
            accel *= 0.42f;
        } else if (m_player.state == PlayerState::Skill1 || m_player.state == PlayerState::Skill4) {
            accel *= 0.32f;
        } else {
            accel *= 0.52f;
        }
    }

    if (direction != 0) {
        const float target = direction * m_player.maxRunSpeed;
        m_player.velocity.setX(approach(m_player.velocity.x(), target, accel * dt));
    } else if (m_player.onGround) {
        m_player.velocity.setX(approach(m_player.velocity.x(), 0.0f, m_player.groundFriction * dt));
    }
}

void GameManager::performJump(bool doubleJump)
{
    if (m_player.state == PlayerState::Hurt || m_player.state == PlayerState::Dead || m_player.state == PlayerState::Skill2) {
        return;
    }
    if (m_player.rootTimer > 0.0f) {
        return;
    }

    m_player.velocity.setY(doubleJump ? -m_player.secondJumpSpeed : -m_player.firstJumpSpeed);
    m_player.onGround = false;
    m_player.coyoteTimer = 0.0f;
    m_player.jumpBufferTimer = 0.0f;
    m_player.jumpCount = doubleJump ? 2 : 1;
    m_player.state = PlayerState::Jump;
    if (doubleJump) {
        m_effects.append(Effect{"doubleJump", QRectF(m_player.position.x() - 34, m_player.position.y() - 16, 68, 24), 0.26f, m_player.facingRight});
        if (!m_doubleJumpHintShown) {
            m_doubleJumpHintShown = true;
            addLog("Double Jump");
        }
    }
}

void GameManager::updatePhysics(float dt)
{
    const bool wasGrounded = m_player.onGround;
    updatePlayerPhysics(dt);
    if (m_player.onGround) {
        if (!wasGrounded && std::abs(m_player.velocity.y()) < 0.01f) {
            m_effects.append(Effect{"land", QRectF(m_player.position.x() - 26, m_player.position.y() - 10, 52, 14), 0.18f, m_player.facingRight});
        }
        m_player.jumpCount = 0;
        m_player.coyoteTimer = m_player.coyoteTimeMax;
    } else {
        m_player.coyoteTimer = qMax(0.0f, m_player.coyoteTimer - dt);
    }

    for (Monster &monster : m_monsters) {
        if (!monster.alive || !monster.active) {
            continue;
        }
        updateMonsterPhysics(monster, dt);
        if (monster.position.y() > m_stage.levelHeight + 180.0f) {
            monster.position = monster.spawnPosition;
            monster.velocity = QPointF();
        }
    }
}

void GameManager::updatePlayerPhysics(float dt)
{
    if (m_player.state != PlayerState::Skill2) {
        m_player.velocity.ry() += m_gravity * dt;
    } else {
        m_player.velocity.ry() += m_gravity * dt * 0.25f;
    }

    m_player.position.rx() += m_player.velocity.x() * dt;
    m_player.position.setX(qBound(-m_player.hurtbox.left(), m_player.position.x(), m_stage.levelWidth - m_player.hurtbox.right()));
    clampToBossBarrier(m_player.position, m_player.hurtbox);

    const QRectF previousRect = worldHurtbox(m_player);
    QPointF next = m_player.position;
    next.ry() += m_player.velocity.y() * dt;
    QRectF verticalRect = m_player.hurtbox.translated(next);
    m_player.onGround = false;

    for (const Platform &platform : m_stage.platforms) {
        if (!horizontalOverlap(verticalRect, platform.rect)) {
            continue;
        }
        if (platform.oneWay && m_input.moveDown
                && previousRect.bottom() <= platform.rect.top() + 6.0) {
            continue;
        }
        const bool landsOnTop = m_player.velocity.y() >= 0.0f
                && previousRect.bottom() <= platform.rect.top()
                && verticalRect.bottom() >= platform.rect.top();
        if (landsOnTop) {
            next.setY(platform.rect.top() - m_player.hurtbox.bottom());
            m_player.velocity.setY(0.0);
            m_player.onGround = true;
            verticalRect = m_player.hurtbox.translated(next);
        } else if (!platform.oneWay && m_player.velocity.y() < 0.0f
                   && previousRect.top() >= platform.rect.bottom()
                   && verticalRect.top() <= platform.rect.bottom()) {
            next.setY(platform.rect.bottom() - m_player.hurtbox.top());
            m_player.velocity.setY(0.0);
            verticalRect = m_player.hurtbox.translated(next);
        }
    }
    m_player.position.setY(next.y());
}

void GameManager::updateMonsterPhysics(Monster &monster, float dt)
{
    monster.velocity.ry() += m_gravity * dt;
    monster.position.rx() += monster.velocity.x() * dt;
    monster.position.setX(qBound(-monster.hurtbox.left(), monster.position.x(), m_stage.levelWidth - monster.hurtbox.right()));
    if (monster.isBoss) {
        clampToBossBarrier(monster.position, monster.hurtbox);
    }

    const QRectF previousRect = worldHurtbox(monster);
    QPointF next = monster.position;
    next.ry() += monster.velocity.y() * dt;
    QRectF verticalRect = monster.hurtbox.translated(next);
    for (const Platform &platform : m_stage.platforms) {
        if (!horizontalOverlap(verticalRect, platform.rect)) {
            continue;
        }
        const bool landsOnTop = monster.velocity.y() >= 0.0f
                && previousRect.bottom() <= platform.rect.top()
                && verticalRect.bottom() >= platform.rect.top();
        if (landsOnTop) {
            next.setY(platform.rect.top() - monster.hurtbox.bottom());
            monster.velocity.setY(0.0);
            verticalRect = monster.hurtbox.translated(next);
        }
    }
    monster.position.setY(next.y());
}

void GameManager::updatePlayerAction(float dt)
{
    if (m_player.state == PlayerState::Hurt) {
        m_player.hurtTimer -= dt;
        if (m_player.hurtTimer <= 0.0f) {
            transitionPlayerToLocomotion();
        }
        return;
    }

    if (!isActionState(m_player.state)) {
        return;
    }

    const AttackData attack = playerAttackData(m_player.state);
    m_player.attackTimer += dt;
    const float t = m_player.attackTimer;
    if (t < attack.startup) {
        m_player.attackPhase = AttackPhase::Startup;
    } else if (t < attack.startup + attack.active) {
        m_player.attackPhase = AttackPhase::Active;
    } else if (t < attack.startup + attack.active + attack.recovery) {
        m_player.attackPhase = AttackPhase::Recovery;
    } else {
        if (m_player.state == PlayerState::Attack3) {
            m_player.comboStep = 0;
            m_player.comboTimer = 0.0f;
        }
        transitionPlayerToLocomotion();
    }

    if (!m_player.onGround && m_player.state != PlayerState::Skill2 && m_player.velocity.y() > 0.0f) {
        m_player.velocity.setY(m_player.velocity.y() * 0.96f);
    }

    if (m_player.state == PlayerState::Skill2) {
        m_player.velocity.setX(m_player.facingRight ? 580.0f : -580.0f);
        m_effects.append(Effect{"dash", QRectF(m_player.position.x() - 45, m_player.position.y() - 68, 90, 58), 0.08f, m_player.facingRight});
    } else if (m_player.state == PlayerState::Skill3 && m_player.attackPhase == AttackPhase::Active) {
        m_player.velocity.setX(approach(m_player.velocity.x(), 0.0f, 2600.0f * dt));
    } else if (m_player.state == PlayerState::Skill4 && m_player.attackPhase == AttackPhase::Active) {
        m_player.velocity.setX((m_player.facingRight ? 1.0f : -1.0f) * 95.0f);
    }
}

void GameManager::updateWaveZones()
{
    const QRectF playerRect = worldHurtbox(m_player);
    for (WaveZone &zone : m_stage.waveZones) {
        if (!zone.triggered && zone.area.intersects(playerRect)) {
            zone.triggered = true;
            if (zone.bossZone) {
                zone.locked = true;
                m_bossActive = true;
                addLog("Boss appeared");
                addLog("Boss barrier raised");
                for (int id : zone.monsterIds) {
                    for (Monster &monster : m_monsters) {
                        if (monster.id == id) {
                            monster.active = true;
                            monster.state = MonsterState::Chase;
                        }
                    }
                }
            } else {
                addLog("Wave started");
                for (int id : zone.monsterIds) {
                    for (Monster &monster : m_monsters) {
                        if (monster.id == id && monster.alive) {
                            monster.active = true;
                            monster.returning = false;
                            monster.state = MonsterState::Chase;
                        }
                        if (monster.id == id && monster.type == MonsterType::Slime && !m_slimeTipShown) {
                            m_slimeTipShown = true;
                            addLog("Tip: Watch enemy startup and dodge.");
                        }
                        if (monster.id == id && monster.type == MonsterType::Goblin && !m_goblinTipShown) {
                            m_goblinTipShown = true;
                            addLog("Tip: Heavy attacks can break guard.");
                        }
                    }
                }
            }
        }

        if (zone.triggered && !zone.cleared) {
            bool allDead = true;
            for (int id : zone.monsterIds) {
                for (const Monster &monster : m_monsters) {
                    if (monster.id == id && monster.alive) {
                        allDead = false;
                    }
                }
            }
            if (allDead) {
                zone.cleared = true;
                zone.locked = false;
                if (!zone.bossZone) {
                    addLog("Wave cleared");
                    m_pickups.append(Pickup{QPointF(zone.area.center().x(), GroundY - 28), QRectF(-12, -12, 24, 24), PickupType::MpOrb, 12});
                }
            }
        }
    }
}

void GameManager::updateMonsters(float dt)
{
    for (Monster &monster : m_monsters) {
        if (!monster.alive) {
            continue;
        }

        const float playerDistance = std::abs(m_player.position.x() - monster.position.x());
        if (!monster.active && !monster.isBoss && playerDistance <= monster.alertRange) {
            monster.active = true;
            monster.returning = false;
            monster.state = MonsterState::Chase;
        }
        if (!monster.active) {
            continue;
        }

        monster.invincibleTimer = qMax(0.0f, monster.invincibleTimer - dt);
        monster.attackCooldownTimer = qMax(0.0f, monster.attackCooldownTimer - dt);
        monster.skillCooldownTimer = qMax(0.0f, monster.skillCooldownTimer - dt);
        monster.poiseRecoverTimer = qMax(0.0f, monster.poiseRecoverTimer - dt);
        monster.recentHitTimer = qMax(0.0f, monster.recentHitTimer - dt);
        if (monster.recentHitTimer <= 0.0f) {
            monster.recentHitCount = 0;
        }
        if (monster.poiseRecoverTimer <= 0.0f && monster.state != MonsterState::Stagger
                && monster.state != MonsterState::SkillStartup && monster.state != MonsterState::SkillActive) {
            if (monster.poise < monster.maxPoise) {
                monster.poise = qMin(monster.maxPoise, monster.poise + 1);
                monster.poiseRecoverTimer = 0.06f;
            }
        }

        if (monster.state == MonsterState::Hurt) {
            monster.hurtTimer -= dt;
            if (monster.hurtTimer <= 0.0f) {
                transitionMonsterToChase(monster);
            }
            continue;
        }

        if (monster.state == MonsterState::Stagger) {
            monster.hurtTimer -= dt;
            monster.velocity.setX(approach(monster.velocity.x(), 0.0f, 900.0f * dt));
            if (monster.hurtTimer <= 0.0f) {
                monster.poise = monster.maxPoise;
                monster.skillCooldownTimer = qMax(monster.skillCooldownTimer, monster.isBoss ? 0.55f : 0.25f);
                transitionMonsterToChase(monster);
            }
            continue;
        }

        if (monster.state == MonsterState::SkillStartup
                || monster.state == MonsterState::SkillActive
                || monster.state == MonsterState::SkillRecovery) {
            continue;
        }

        if (!monster.isBoss) {
            const float distanceFromSpawn = std::abs(monster.position.x() - monster.spawnPosition.x());
            if (playerDistance > monster.chaseRange && distanceFromSpawn > monster.returnRange * 0.35f) {
                monster.returning = true;
                monster.state = MonsterState::Patrol;
            }

            if (monster.returning) {
                const float dxSpawn = monster.spawnPosition.x() - monster.position.x();
                if (std::abs(dxSpawn) < 12.0f) {
                    monster.position.setX(monster.spawnPosition.x());
                    monster.velocity.setX(0.0f);
                    monster.returning = false;
                    monster.active = false;
                    monster.state = MonsterState::Idle;
                } else {
                    monster.facingRight = dxSpawn > 0.0f;
                    monster.velocity.setX(monster.facingRight ? monster.moveSpeed * 0.75f : -monster.moveSpeed * 0.75f);
                }
                continue;
            }
        }

        const float dx = m_player.position.x() - monster.position.x();
        const float distance = std::abs(dx);
        monster.facingRight = dx > 0.0f;
        if (monster.rootTimer > 0.0f) {
            monster.velocity.setX(approach(monster.velocity.x(), 0.0f, 1800.0f * dt));
            continue;
        }
        if (!monster.isBoss && monster.type != MonsterType::Mage
                && monster.attackCooldownTimer <= 0.0f
                && std::abs(dx) < 260.0f
                && m_player.position.y() < monster.position.y() - 70.0f
                && std::abs(monster.velocity.y()) < 1.0f) {
            monster.velocity.setY(monster.type == MonsterType::Wolf ? -560.0f : -470.0f);
            monster.attackCooldownTimer = monster.type == MonsterType::Wolf ? 0.75f : 1.05f;
            m_effects.append(Effect{"doubleJump", QRectF(monster.position.x() - 28, monster.position.y() - 12, 56, 18), 0.18f, monster.facingRight});
        }

        if (monster.skillCooldownTimer <= 0.0f && distance <= broadSkillRange(monster)
                && canMonsterUseSkill(monster)) {
            const MonsterSkill chosenSkill = chooseMonsterSkill(monster, distance);
            if (distance <= chosenSkill.range || monster.isBoss) {
                startMonsterSkill(monster, chosenSkill);
            }
        } else if (monster.type == MonsterType::Mage && distance < 120.0f) {
            monster.velocity.setX(monster.facingRight ? -monster.moveSpeed : monster.moveSpeed);
        } else if (distance <= monster.chaseRange || monster.isBoss) {
            monster.state = MonsterState::Chase;
            const float speedBoost = monster.type == MonsterType::Wolf ? 1.05f : 1.0f;
            monster.velocity.setX(monster.facingRight ? monster.moveSpeed * speedBoost : -monster.moveSpeed * speedBoost);
        } else {
            monster.velocity.setX(0.0f);
        }

        if (monster.isBoss && monster.bossPhase == 1 && monster.hp <= monster.maxHp / 2) {
            monster.bossPhase = 2;
            monster.moveSpeed += m_stage.stageIndex == 1 ? 25.0f : 40.0f;
            if (!m_bossPhase2Logged) {
                addLog(QString("%1 Phase 2").arg(m_stage.bossName));
                triggerScreenShake(4.0f, 0.16f);
                triggerScreenFlash(QColor(180, 60, 110, 80), 0.16f);
                m_effects.append(Effect{"phase2", worldHurtbox(monster).adjusted(-24, -24, 24, 24), 0.75f, monster.facingRight});
                m_bossPhase2Logged = true;
            }
        }
    }
}

void GameManager::updateMonsterActions(float dt)
{
    QVector<MonsterSpawn> pendingSummons;
    for (Monster &monster : m_monsters) {
        if (!monster.alive || (monster.state != MonsterState::SkillStartup
                               && monster.state != MonsterState::SkillActive
                               && monster.state != MonsterState::SkillRecovery)) {
            continue;
        }
        monster.skillTimer += dt;
        const MonsterSkill skill = monster.currentSkill;
        if (monster.skillTimer < skill.startup) {
            monster.state = MonsterState::SkillStartup;
            monster.superArmor = skill.superArmorDuringStartup;
            updateMonsterSkillRects(monster);
        } else if (monster.skillTimer < skill.startup + skill.active) {
            if (monster.state != MonsterState::SkillActive) {
                monster.skillDamageApplied = false;
                if (skill.hasProjectile) {
                    SkillProjectile projectile;
                    projectile.type = skill.name;
                    projectile.damage = skill.damage;
                    if (skill.name.contains("Rune") || skill.name.contains("Root")
                            || skill.name.contains("Eclipse") || skill.name.contains("Rain")
                            || skill.name.contains("Meteor")) {
                        projectile.position = monster.activeHitbox.isNull()
                                ? QPointF(m_player.position.x(), GroundY - 25.0)
                                : monster.activeHitbox.center();
                        projectile.velocity = QPointF();
                        projectile.life = skill.name.contains("Meteor") || skill.name.contains("Rain") || skill.name.contains("Eclipse") ? 0.30f : 0.22f;
                        projectile.hitbox = skill.name.contains("Meteor") || skill.name.contains("Rain") || skill.name.contains("Eclipse")
                                ? QRectF(-78, -92, 156, 112)
                                : QRectF(-58, -28, 116, 56);
                    } else if (skill.name.contains("Wave") || skill.name.contains("Shockwave")) {
                        projectile.position = monster.position + QPointF(monster.facingRight ? 88.0 : -88.0, -36.0);
                        projectile.velocity = QPointF(monster.facingRight ? 410.0 : -410.0, 0.0);
                        projectile.life = 1.15f;
                        projectile.hitbox = QRectF(-42, -28, 84, 56);
                    } else if (skill.name.contains("Fire Bomb") || skill.name.contains("Inferno")
                               || skill.name.contains("Acid")) {
                        projectile.position = monster.position + QPointF(monster.facingRight ? 34.0 : -34.0, -48.0);
                        projectile.velocity = QPointF(monster.facingRight ? 520.0 : -520.0, 0.0);
                        projectile.life = skill.name.contains("Inferno") ? 2.25f : 1.95f;
                        projectile.hitbox = skill.name.contains("Inferno") ? QRectF(-28, -24, 56, 48) : QRectF(-22, -18, 44, 36);
                    } else {
                        projectile.position = monster.position + QPointF(monster.facingRight ? 30.0 : -30.0, -48.0);
                        projectile.velocity = QPointF(monster.facingRight ? 340.0 : -340.0, 0.0);
                        projectile.life = 2.2f;
                        projectile.hitbox = QRectF(-16, -16, 32, 32);
                    }
                    m_skillProjectiles.append(projectile);
                    if (projectile.type.contains("Rune") || projectile.type.contains("Root")
                            || projectile.type.contains("Eclipse") || projectile.type.contains("Rain")
                            || projectile.type.contains("Meteor")) {
                        QString fx = "runeExplosion";
                        if (projectile.type.contains("Meteor")) {
                            fx = "meteor";
                        } else if (projectile.type.contains("Rain")) {
                            fx = "crystalBurst";
                        } else if (projectile.type.contains("Eclipse") || projectile.type.contains("Root")) {
                            fx = "rootSpike";
                        }
                        m_effects.append(Effect{fx, projectile.hitbox.translated(projectile.position).adjusted(-18, -22, 18, 18), 0.34f, monster.facingRight});
                    }
                }
                if (skill.name == "Shadow Call") {
                    int activeSummons = 0;
                    for (const Monster &other : m_monsters) {
                        if (!other.isBoss && other.alive && other.active
                                && std::abs(other.position.x() - monster.position.x()) < 760.0f) {
                            ++activeSummons;
                        }
                    }
                    const int summonCount = qMax(0, qMin(2 - activeSummons, monster.bossPhase == 2 ? 2 : 1));
                    for (int i = 0; i < summonCount; ++i) {
                        const float offset = (i == 0 ? -150.0f : 160.0f);
                        pendingSummons.append(MonsterSpawn{ i == 0 ? MonsterType::Goblin : MonsterType::Wolf,
                                                           float(qBound<qreal>(80.0, monster.position.x() + offset, m_stage.levelWidth - 80.0)),
                                                           GroundY,
                                                           false });
                    }
                }
            }
            monster.state = MonsterState::SkillActive;
            monster.superArmor = skill.superArmorDuringActive;
            updateMonsterSkillRects(monster);
            if (skill.name.contains("Pounce") || skill.name.contains("Charge") || skill.name.contains("Leap")) {
                monster.velocity.setX(monster.facingRight ? monster.moveSpeed * 3.1f : -monster.moveSpeed * 3.1f);
                m_effects.append(Effect{"dash", QRectF(monster.position.x() - 42, monster.position.y() - 54, 84, 46), 0.12f, monster.facingRight});
                if (skill.name.contains("Leap")) {
                    monster.velocity.setY(qMin(monster.velocity.y(), -120.0));
                }
                if (monster.isBoss) {
                    triggerScreenShake(2.2f, 0.08f);
                }
            }
        } else if (monster.skillTimer < skill.startup + skill.active + skill.recovery) {
            monster.state = MonsterState::SkillRecovery;
            monster.superArmor = false;
            monster.velocity.setX(approach(monster.velocity.x(), 0.0f, 1500.0f * dt));
            updateMonsterSkillRects(monster);
        } else {
            monster.skillCooldownTimer = monster.isBoss && monster.bossPhase == 2 ? skill.cooldown * 0.75f : skill.cooldown;
            if (monster.isBoss) {
                monster.skillCooldownTimer = qMax(monster.skillCooldownTimer, 0.25f);
            }
            monster.warningRect = QRectF();
            monster.activeHitbox = QRectF();
            monster.superArmor = false;
            transitionMonsterToChase(monster);
        }
    }
    for (const MonsterSpawn &spawn : pendingSummons) {
        const int id = spawnMonster(spawn);
        for (Monster &monster : m_monsters) {
            if (monster.id == id) {
                monster.active = true;
                monster.state = MonsterState::Chase;
                monster.hp = qMax(18, monster.hp / 2);
                monster.maxHp = monster.hp;
            }
        }
    }
}

void GameManager::updateCombatDirector(float dt)
{
    m_enemySkillLock = qMax(0.0f, m_enemySkillLock - dt);
    m_mageSkillLock = qMax(0.0f, m_mageSkillLock - dt);
}

void GameManager::updateSkillProjectiles(float dt)
{
    const QRectF playerRect = worldHurtbox(m_player);
    const QRectF dodgeRect = playerRect.adjusted(-28, -22, 28, 22);
    for (SkillProjectile &projectile : m_skillProjectiles) {
        if (!projectile.alive) {
            continue;
        }
        projectile.life -= dt;
        projectile.position += projectile.velocity * dt;
        const QRectF hitbox = projectile.hitbox.translated(projectile.position);
        if (projectile.fromMonster && hitbox.intersects(dodgeRect)) {
            if (m_player.state == PlayerState::Skill2 && m_player.perfectDodgeTimer > 0.0f) {
                triggerPerfectDodge();
                projectile.alive = false;
            } else if (hitbox.intersects(playerRect)) {
                Monster dummy;
                dummy.position = projectile.position;
                dummy.attack = projectile.damage;
                AttackData data;
                data.name = projectile.type;
                data.damage = projectile.damage;
                data.knockbackX = 220;
                data.knockbackY = -120;
                applyDamageToPlayer(dummy, data);
                projectile.alive = false;
            }
        } else if (!projectile.fromMonster) {
            AttackData data;
            data.name = projectile.type;
            data.damage = projectile.damage;
            data.knockbackX = 260.0f;
            data.knockbackY = projectile.type.contains("Phoenix") ? -190.0f : -90.0f;
            data.hitstun = 0.30f;
            data.poiseDamage = projectile.type.contains("Phoenix") ? 30 : 18;
            for (int i = 0; i < m_monsters.size(); ++i) {
                const Monster &monster = m_monsters[i];
                if (!monster.alive || !monster.active || projectile.hitTargets.contains(monster.id)) {
                    continue;
                }
                if (hitbox.intersects(worldHurtbox(monster))) {
                    projectile.hitTargets.insert(monster.id);
                    applyDamageToMonster(i, data, projectile.position.x());
                    m_effects.append(Effect{"firePop", hitbox.adjusted(-12, -12, 12, 12), 0.18f, projectile.velocity.x() >= 0.0f});
                }
            }
        }
        if (projectile.life <= 0.0f || projectile.position.x() < -200 || projectile.position.x() > m_stage.levelWidth + 200) {
            if (projectile.alive) {
                const bool fireLike = projectile.type.contains("Fireball")
                        || projectile.type.contains("Fire")
                        || projectile.type.contains("Inferno")
                        || projectile.type.contains("Phoenix")
                        || projectile.type.contains("Acid");
                m_effects.append(Effect{fireLike ? "firePop" : "runeExplosion",
                                        hitbox.adjusted(-8, -8, 8, 8), 0.20f, projectile.velocity.x() >= 0.0f});
            }
            projectile.alive = false;
        }
    }
    for (int i = m_skillProjectiles.size() - 1; i >= 0; --i) {
        if (!m_skillProjectiles[i].alive) {
            m_skillProjectiles.removeAt(i);
        }
    }
}

void GameManager::updateHazards(float dt)
{
    const QRectF playerRect = worldHurtbox(m_player);
    for (EnvironmentalHazard &hazard : m_stage.hazards) {
        const float cycle = hazard.warningTime + hazard.activeTime + hazard.cooldownTime;
        hazard.timer += dt;
        if (hazard.timer > cycle) {
            hazard.timer = std::fmod(hazard.timer, cycle);
        }
        const bool active = hazard.timer >= hazard.warningTime
                && hazard.timer < hazard.warningTime + hazard.activeTime;
        if (active && hazard.area.intersects(playerRect)) {
            Monster dummy;
            dummy.position = hazard.area.center();
            dummy.attack = hazard.damage;
            AttackData data;
            data.name = hazard.type == HazardType::FlameJet ? "Flame Jet"
                                                            : (hazard.type == HazardType::ClampTrap ? "Clamp Trap" : "Ice Spike");
            data.damage = hazard.damage;
            data.knockbackX = hazard.type == HazardType::FlameJet ? 180.0f : (hazard.type == HazardType::ClampTrap ? 40.0f : 90.0f);
            data.knockbackY = hazard.type == HazardType::FlameJet ? -210.0f : (hazard.type == HazardType::ClampTrap ? -60.0f : -120.0f);
            applyDamageToPlayer(dummy, data);
            if (hazard.type == HazardType::ClampTrap && m_player.rootTimer <= 0.05f) {
                m_player.rootTimer = qMax(m_player.rootTimer, 1.2f);
                m_floatingTexts.append(FloatingText{"缚足", m_player.position + QPointF(0, -104), 0.75f, -34.0f});
            }
        }
    }
}

void GameManager::updateStatusEffects(float dt)
{
    m_player.rootTimer = qMax(0.0f, m_player.rootTimer - dt);
    m_player.sealTimer = qMax(0.0f, m_player.sealTimer - dt);
    if (m_player.burnTimer > 0.0f) {
        m_player.burnTimer = qMax(0.0f, m_player.burnTimer - dt);
        m_player.burnTickTimer -= dt;
        if (m_player.burnTickTimer <= 0.0f) {
            m_player.burnTickTimer = 0.55f;
            m_player.hp -= qMax(1, m_player.burnDamage);
            m_floatingTexts.append(FloatingText{"灼烧", m_player.position + QPointF(0, -90), 0.65f, -30.0f});
            if (m_player.hp <= 0) {
                m_player.hp = 0;
                m_player.state = PlayerState::Dead;
            }
        }
    }

    for (int i = 0; i < m_monsters.size(); ++i) {
        Monster &monster = m_monsters[i];
        if (!monster.alive) {
            continue;
        }
        monster.rootTimer = qMax(0.0f, monster.rootTimer - dt);
        monster.sealTimer = qMax(0.0f, monster.sealTimer - dt);
        if (monster.burnTimer <= 0.0f) {
            continue;
        }
        monster.burnTimer = qMax(0.0f, monster.burnTimer - dt);
        monster.burnTickTimer -= dt;
        if (monster.burnTickTimer <= 0.0f) {
            monster.burnTickTimer = 0.55f;
            AttackData burn;
            burn.name = "灼烧";
            burn.damage = qMax(1, monster.burnDamage);
            burn.hitstun = 0.0f;
            burn.poiseDamage = 0;
            applyDamageToMonster(i, burn, m_player.position.x());
        }
    }
}

void GameManager::resolveHitboxes()
{
    if (m_player.attackPhase == AttackPhase::Active && isActionState(m_player.state)) {
        const AttackData attack = playerAttackData(m_player.state);
        const QRectF hitbox = playerAttackHitbox();
        for (int i = 0; i < m_monsters.size(); ++i) {
            const Monster &monster = m_monsters[i];
            if (!monster.alive || !monster.active || m_player.hitTargetsThisAction.contains(monster.id)) {
                continue;
            }
            if (hitbox.intersects(worldHurtbox(monster))) {
                m_player.hitTargetsThisAction.insert(monster.id);
                applyDamageToMonster(i, attack, m_player.position.x());
            }
        }
    }

    const QRectF playerRect = worldHurtbox(m_player);
    const QRectF dodgeRect = playerRect.adjusted(-30, -24, 30, 24);
    for (Monster &monster : m_monsters) {
        if (!monster.alive || !monster.active || monster.state != MonsterState::SkillActive
                || monster.skillDamageApplied || monster.currentSkill.hasProjectile) {
            continue;
        }
        const QRectF hitbox = monsterAttackHitbox(monster);
        if (hitbox.intersects(dodgeRect)) {
            if (m_player.state == PlayerState::Skill2 && m_player.perfectDodgeTimer > 0.0f) {
                triggerPerfectDodge();
                monster.skillDamageApplied = true;
            } else if (hitbox.intersects(playerRect)) {
                AttackData attack;
                attack.name = monster.currentSkill.name;
                attack.damage = monster.currentSkill.damage;
                attack.knockbackX = monster.currentSkill.knockbackX;
                attack.knockbackY = monster.currentSkill.knockbackY;
                applyDamageToPlayer(monster, attack);
                monster.skillDamageApplied = true;
            }
        }
    }
}

void GameManager::updatePickups(float dt)
{
    const QRectF playerRect = worldHurtbox(m_player);
    for (Pickup &pickup : m_pickups) {
        if (pickup.collected) {
            continue;
        }
        pickup.floatTimer += dt;
        if (pickupWorldHitbox(pickup).intersects(playerRect)) {
            pickup.collected = true;
            if (pickup.type == PickupType::HpOrb || pickup.type == PickupType::BigHpOrb) {
                const int before = m_player.hp;
                m_player.hp = qMin(m_player.maxHp, m_player.hp + pickup.value);
                m_floatingTexts.append(FloatingText{QString("+%1 HP").arg(m_player.hp - before), pickup.position});
            } else if (pickup.type == PickupType::MpOrb || pickup.type == PickupType::BigMpOrb) {
                const int before = m_player.mp;
                m_player.mp = qMin(m_player.maxMp, m_player.mp + pickup.value);
                m_floatingTexts.append(FloatingText{QString("+%1 MP").arg(m_player.mp - before), pickup.position});
            } else {
                m_player.gold += pickup.value;
                m_floatingTexts.append(FloatingText{QString("+%1 Gold").arg(pickup.value), pickup.position});
            }
        }
    }
    for (int i = m_pickups.size() - 1; i >= 0; --i) {
        if (m_pickups[i].collected) {
            m_pickups.removeAt(i);
        }
    }
}

void GameManager::updateEffects(float dt)
{
    for (Effect &effect : m_effects) {
        if (effect.maxLife <= 0.0f) {
            effect.maxLife = effect.life;
        }
        effect.life -= dt;
    }
    for (int i = m_effects.size() - 1; i >= 0; --i) {
        if (m_effects[i].life <= 0.0f) {
            m_effects.removeAt(i);
        }
    }
    while (m_effects.size() > 120) {
        m_effects.removeFirst();
    }
}

void GameManager::updateFloatingTexts(float dt)
{
    for (FloatingText &text : m_floatingTexts) {
        text.life -= dt;
        text.position.ry() += text.vy * dt;
    }
    for (int i = m_floatingTexts.size() - 1; i >= 0; --i) {
        if (m_floatingTexts[i].life <= 0.0f) {
            m_floatingTexts.removeAt(i);
        }
    }
    while (m_floatingTexts.size() > 40) {
        m_floatingTexts.removeFirst();
    }
}

void GameManager::updateCamera(float dt)
{
    float target = m_player.position.x() - m_viewWidth * 0.42f;
    if (bossBarrierActive()) {
        for (const WaveZone &zone : m_stage.waveZones) {
            if (zone.bossZone && zone.locked) {
                target = qBound(zone.area.left(), target, qMax(zone.area.left(), zone.area.right() - m_viewWidth));
            }
        }
    }
    target = qBound(0.0f, target, qMax(0.0f, m_stage.levelWidth - m_viewWidth));
    const float smoothing = qBound(0.08f, dt * 8.0f, 0.22f);
    m_cameraX += (target - m_cameraX) * smoothing;
}

void GameManager::updateScreenFeedback(float dt)
{
    m_screenShakeTimer = qMax(0.0f, m_screenShakeTimer - dt);
    if (m_screenShakeTimer <= 0.0f) {
        m_screenShakeIntensity = 0.0f;
    }
    m_screenFlashTimer = qMax(0.0f, m_screenFlashTimer - dt);
    m_centerMessageTimer = qMax(0.0f, m_centerMessageTimer - dt);
    if (m_centerMessageTimer <= 0.0f) {
        m_centerMessage.clear();
    }
}

void GameManager::checkGameOverOrVictory()
{
    if (m_player.hp <= 0 || m_player.position.y() > m_stage.levelHeight + 180.0f) {
        m_player.hp = qMax(0, m_player.hp);
        m_player.state = PlayerState::Dead;
        m_state = GameState::GameOver;
        addLog("Game Over");
        return;
    }

    if (m_portalOpen && m_stage.portalRect.intersects(worldHurtbox(m_player))) {
        if (m_stage.stageIndex >= 3) {
            m_state = GameState::Victory;
            addLog("Victory");
        } else {
            finishStage();
        }
    }
}

void GameManager::finishStage()
{
    m_state = GameState::StageClear;
    m_stageClearTimer = 1.8f;
    m_stageClearText = QString("第 %1 关完成！\n即将进入第 %2 关")
            .arg(m_stage.stageIndex)
            .arg(m_stage.stageIndex + 1);
    addLog(QString("Stage %1 Clear").arg(m_stage.stageIndex));
}

void GameManager::enterNextStage()
{
    const int nextStage = m_stage.stageIndex + 1;
    if (nextStage > 3) {
        m_state = GameState::Victory;
        return;
    }
    loadStage(nextStage, true);
    m_state = GameState::Playing;
    addLog(QString("Stage %1: %2").arg(m_stage.stageIndex).arg(m_stage.stageName));
}

void GameManager::addExp(int amount)
{
    m_player.exp += amount;
    m_floatingTexts.append(FloatingText{QString("+%1 EXP").arg(amount), m_player.position + QPointF(0, -110)});
    int guard = 0;
    while (m_player.exp >= m_player.expToNextLevel && guard < 20) {
        ++guard;
        levelUp();
    }
}

void GameManager::levelUp()
{
    m_player.exp -= m_player.expToNextLevel;
    m_player.expToNextLevel = int(m_player.expToNextLevel * 1.35f);
    ++m_player.level;
    m_player.maxHp += 15;
    m_player.maxMp += 5;
    m_player.attack += 3;
    if (m_player.level % 2 == 0) {
        ++m_player.defense;
    }
    m_player.hp = m_player.maxHp;
    m_player.mp = m_player.maxMp;
    m_floatingTexts.append(FloatingText{"Level Up!", m_player.position + QPointF(0, -130), 1.2f, -40.0f});
    m_effects.append(Effect{"levelUp", QRectF(m_player.position.x() - 58, m_player.position.y() - 112, 116, 126), 0.8f, m_player.facingRight});
    triggerScreenFlash(QColor(255, 220, 100, 80), 0.12f);
    addLog("Level Up! ATK increased.");
}

int GameManager::expForMonster(const Monster &monster) const
{
    if (monster.isBoss) {
        return 120;
    }
    switch (monster.type) {
    case MonsterType::Slime: return 20;
    case MonsterType::Goblin: return 30;
    case MonsterType::Wolf: return 35;
    case MonsterType::Mage: return 45;
    case MonsterType::Boss: return 120;
    }
    return 20;
}

int GameManager::goldForMonster(const Monster &monster) const
{
    if (monster.isBoss) {
        return 50;
    }
    switch (monster.type) {
    case MonsterType::Slime: return 4;
    case MonsterType::Goblin: return 7;
    case MonsterType::Wolf: return 8;
    case MonsterType::Mage: return 10;
    case MonsterType::Boss: return 50;
    }
    return 5;
}

void GameManager::startPlayerAttack(int comboStep)
{
    switch (comboStep) {
    case 1: setPlayerAction(PlayerState::Attack1, 1, "slash1"); break;
    case 2: setPlayerAction(PlayerState::Attack2, 2, "slash2"); break;
    default: setPlayerAction(PlayerState::Attack3, 3, "slash3"); break;
    }
}

void GameManager::tryStartAttack()
{
    if (m_player.state == PlayerState::Attack1 && m_player.comboTimer > 0.0f) {
        startPlayerAttack(2);
        return;
    }
    if (m_player.state == PlayerState::Attack2 && m_player.comboTimer > 0.0f) {
        startPlayerAttack(3);
        return;
    }
    if (m_player.state == PlayerState::Jump || m_player.state == PlayerState::Fall || isPlayerControllable()) {
        startPlayerAttack(1);
    }
}

void GameManager::tryStartSkill1()
{
    if (!(isPlayerControllable() || m_player.state == PlayerState::Jump || m_player.state == PlayerState::Fall)) {
        return;
    }
    if (m_player.skill1CooldownTimer > 0.0f) {
        return;
    }
    if (m_player.sealTimer > 0.0f) {
        addLog("封脉");
        return;
    }
    if (m_player.mp < 15) {
        addLog("Not enough MP");
        return;
    }
    m_player.mp -= 15;
    m_player.skill1CooldownTimer = 1.4f;
    setPlayerAction(PlayerState::Skill1, 0, "arc");
    addLog("Skill used");
}

void GameManager::tryStartSkill2()
{
    if (!(isPlayerControllable() || m_player.state == PlayerState::Jump || m_player.state == PlayerState::Fall)) {
        return;
    }
    if (m_player.skill2CooldownTimer > 0.0f) {
        return;
    }
    if (m_player.sealTimer > 0.0f) {
        addLog("封脉");
        return;
    }
    if (m_player.mp < 22) {
        addLog("Not enough MP");
        return;
    }
    m_player.mp -= 22;
    m_player.skill2CooldownTimer = m_player.level >= 3 ? 1.2f : 1.6f;
    setPlayerAction(PlayerState::Skill2, 0, "dash");
    m_player.perfectDodgeTimer = 0.18f;
    m_player.perfectDodgeTriggeredThisDash = false;
    m_player.invincibleTimer = qMax(m_player.invincibleTimer, 0.18f);
    addLog("Skill used");
}

void GameManager::tryStartSkill3()
{
    if (!(isPlayerControllable() || m_player.state == PlayerState::Jump || m_player.state == PlayerState::Fall)) {
        return;
    }
    if (m_player.skill3CooldownTimer > 0.0f) {
        return;
    }
    if (m_player.sealTimer > 0.0f) {
        addLog("封脉");
        return;
    }
    if (m_player.mp < 28) {
        addLog("Not enough MP");
        return;
    }
    m_player.mp -= 28;
    m_player.skill3CooldownTimer = m_player.level >= 4 ? 3.6f : 4.4f;
    setPlayerAction(PlayerState::Skill3, 0, "starRift");
    addLog("Skill used");
    showCenterMessage("星陨裂隙", 1.0f);
}

void GameManager::tryStartSkill4()
{
    if (!(isPlayerControllable() || m_player.state == PlayerState::Jump || m_player.state == PlayerState::Fall)) {
        return;
    }
    if (m_player.skill4CooldownTimer > 0.0f) {
        return;
    }
    if (m_player.sealTimer > 0.0f) {
        addLog("封脉");
        return;
    }
    if (m_player.mp < 20) {
        addLog("Not enough MP");
        return;
    }
    m_player.mp -= 20;
    m_player.skill4CooldownTimer = m_player.level >= 4 ? 2.4f : 3.0f;
    setPlayerAction(PlayerState::Skill4, 0, "flameWave");
    const qreal dir = m_player.facingRight ? 1.0 : -1.0;
    for (int i = 0; i < 3; ++i) {
        SkillProjectile bird;
        bird.type = "Phoenix Sigil";
        bird.fromMonster = false;
        bird.damage = m_player.attack + 16 + i * 3;
        bird.position = m_player.position + QPointF(dir * (34.0 + i * 16.0), -58.0 + (i - 1) * 18.0);
        bird.velocity = QPointF(dir * (560.0 + i * 55.0), (i - 1) * 38.0);
        bird.hitbox = QRectF(-26, -20, 52, 40);
        bird.life = 1.05f;
        m_skillProjectiles.append(bird);
        m_effects.append(Effect{"firePop", bird.hitbox.translated(bird.position).adjusted(-16, -16, 16, 16), 0.22f, m_player.facingRight});
    }
    addLog("Skill used");
    showCenterMessage("火凤符", 0.9f);
}

void GameManager::setPlayerAction(PlayerState state, int comboStep, const QString &effectType)
{
    m_player.state = state;
    m_player.attackTimer = 0.0f;
    m_player.attackPhase = AttackPhase::Startup;
    m_player.comboStep = comboStep;
    m_player.comboTimer = m_player.comboWindow;
    m_player.hitTargetsThisAction.clear();
    if (state == PlayerState::Skill2) {
        m_player.velocity.setX(0.0f);
    } else if (state == PlayerState::Skill3) {
        m_player.velocity.setX((m_player.facingRight ? 1.0f : -1.0f) * 120.0f);
    } else if (state == PlayerState::Skill4) {
        m_player.velocity.setX((m_player.facingRight ? 1.0f : -1.0f) * 150.0f);
    } else if (state == PlayerState::Skill1) {
        m_player.velocity.setX(m_player.velocity.x() * 0.45f);
    } else {
        m_player.velocity.setX(m_player.velocity.x() * 0.72f);
    }
    const AttackData attack = playerAttackData(state);
    const QRectF hitbox = (m_player.facingRight ? attack.hitboxRight : attack.hitboxLeft).translated(m_player.position);
    QString finalEffectType = effectType;
    if (state == PlayerState::Skill1) {
        triggerScreenFlash(QColor(90, 210, 255, 48), 0.10f);
        triggerScreenShake(2.4f, 0.08f);
    } else if (state == PlayerState::Skill3) {
        triggerScreenFlash(QColor(150, 90, 255, 60), 0.14f);
        triggerScreenShake(3.2f, 0.12f);
    } else if (state == PlayerState::Skill4) {
        triggerScreenFlash(QColor(255, 110, 55, 48), 0.10f);
        triggerScreenShake(2.6f, 0.09f);
    }
    m_effects.append(Effect{finalEffectType, hitbox,
                            state == PlayerState::Skill2 ? 0.12f
                                                          : (state == PlayerState::Skill3 ? 0.55f
                                                                                           : (state == PlayerState::Skill4 ? 0.38f : 0.24f)),
                            m_player.facingRight});
    if (state == PlayerState::Skill3) {
        const qreal dir = m_player.facingRight ? 1.0 : -1.0;
        for (int i = 0; i < 3; ++i) {
            const qreal offset = dir * (86.0 + i * 78.0);
            QRectF column(m_player.position.x() + offset - 34.0, m_player.position.y() - 210.0, 68.0, 220.0);
            m_effects.append(Effect{"riftColumn", column, 0.42f + i * 0.05f, m_player.facingRight});
        }
    }
}

AttackData GameManager::playerAttackData(PlayerState state) const
{
    AttackData data;
    const int skill1Bonus = m_player.level >= 2 ? 8 : 0;
    const qreal attack3Extra = m_player.level >= 4 ? 20.0 : 0.0;
    if (state == PlayerState::Attack1) {
        data = {"Attack1", 0.045f, 0.105f, 0.075f, m_player.attack, 180, -70, 0.17f,
                QRectF(8, -76, 112, 68), QRectF(-120, -76, 112, 68), 0, 0, true, 9};
    } else if (state == PlayerState::Attack2) {
        data = {"Attack2", 0.065f, 0.125f, 0.105f, m_player.attack + 5, 245, -100, 0.24f,
                QRectF(8, -82, 150, 76), QRectF(-158, -82, 150, 76), 0, 0, true, 15};
    } else if (state == PlayerState::Attack3) {
        data = {"Attack3", 0.09f, 0.18f, 0.18f, m_player.attack + 12, 345, -165, 0.32f,
                QRectF(0, -94, 198 + attack3Extra, 96), QRectF(-198 - attack3Extra, -94, 198 + attack3Extra, 96), 0, 0, true, 30};
    } else if (state == PlayerState::Skill1) {
        const qreal extraRange = 150.0;
        const int baseDamage = m_player.attack * 2 + skill1Bonus;
        data = {"Arc Slash",
                0.11f, 0.30f, 0.28f, baseDamage + 10, 430, -155, 0.50f,
                QRectF(-8, -150, 285 + extraRange, 148),
                QRectF(-277 - extraRange, -150, 285 + extraRange, 148), 15, 0, true, 52};
    } else if (state == PlayerState::Skill2) {
        data = {"Dash Break", 0.04f, 0.32f, 0.09f, m_player.attack * 2 + 12, 420, -100, 0.50f,
                QRectF(-10, -72, 95, 70), QRectF(-85, -72, 95, 70), 22, 0, true, 40};
    } else if (state == PlayerState::Skill3) {
        const int damage = m_player.attack * 3 + 22 + (m_player.level >= 4 ? 12 : 0);
        data = {"Star Rift", 0.10f, 0.34f, 0.11f, damage, 380, -310, 0.70f,
                QRectF(26, -230, 360, 236), QRectF(-386, -230, 360, 236), 32, 0, true, 82};
    } else if (state == PlayerState::Skill4) {
        const int damage = m_player.attack * 2 + 10 + (m_player.level >= 3 ? 6 : 0);
        data = {"Flame Wave", 0.09f, 0.26f, 0.20f, damage, 360, -80, 0.42f,
                QRectF(12, -92, 330, 96), QRectF(-342, -92, 330, 96), 20, 0, true, 56};
    }
    return data;
}

QRectF GameManager::playerAttackHitbox() const
{
    const AttackData attack = playerAttackData(m_player.state);
    return (m_player.facingRight ? attack.hitboxRight : attack.hitboxLeft).translated(m_player.position);
}

QRectF GameManager::monsterAttackHitbox(const Monster &monster) const
{
    if (!monster.activeHitbox.isNull()) {
        return monster.activeHitbox;
    }
    return (monster.facingRight ? monster.currentSkill.hitboxRight : monster.currentSkill.hitboxLeft).translated(monster.position);
}

QRectF GameManager::worldHurtbox(const Player &player) const
{
    return player.hurtbox.translated(player.position);
}

QRectF GameManager::worldHurtbox(const Monster &monster) const
{
    return monster.hurtbox.translated(monster.position);
}

QRectF GameManager::pickupWorldHitbox(const Pickup &pickup) const
{
    return pickup.hitbox.translated(pickup.position);
}

void GameManager::applyDamageToMonster(int index, const AttackData &attack, float sourceX)
{
    Monster &monster = m_monsters[index];
    const bool wasRecovery = monster.state == MonsterState::SkillRecovery;
    const bool wasStagger = monster.state == MonsterState::Stagger;
    int damage = qMax(1, attack.damage - monster.defense);
    int poiseDamage = attack.poiseDamage;
    if (wasStagger) {
        damage = int(damage * 1.15f);
    }
    if (wasRecovery) {
        poiseDamage = int(poiseDamage * (monster.isBoss ? 1.3f : 1.5f));
        m_floatingTexts.append(FloatingText{monster.isBoss ? "Break!" : "Counter!",
                                            monster.position + QPointF(0, -108), 0.75f, -36.0f});
        m_effects.append(Effect{"counterSpark", worldHurtbox(monster).adjusted(-12, -12, 12, 12), 0.22f, m_player.facingRight});
    }
    if (monster.type == MonsterType::Goblin && monster.state == MonsterState::SkillStartup
            && (m_player.state == PlayerState::Attack1 || m_player.state == PlayerState::Attack2)) {
        damage = qMax(1, damage / 2);
        poiseDamage = qMax(4, poiseDamage / 2);
    } else if (monster.type == MonsterType::Goblin && monster.state == MonsterState::SkillStartup
               && (m_player.state == PlayerState::Attack3 || m_player.state == PlayerState::Skill1)) {
        poiseDamage += 18;
    }
    monster.hp -= damage;
    monster.invincibleTimer = 0.12f;
    monster.velocity.setX(monster.position.x() >= sourceX ? attack.knockbackX : -attack.knockbackX);
    monster.velocity.setY(attack.knockbackY);
    const float scaledHitstun = attack.hitstun * hitstunScale(monster);
    monster.poise -= poiseDamage;
    monster.poiseRecoverTimer = 1.6f;
    const bool luckyStun = rollStunChance(monster, attack);
    if (!monster.superArmor && !monster.isBoss && monster.poise > 0 && !luckyStun) {
        monster.hurtTimer = scaledHitstun;
        monster.state = monster.hp <= 0 ? MonsterState::Dead : MonsterState::Hurt;
    } else if (monster.poise <= 0 || luckyStun) {
        if (monster.isBoss) {
            monster.hurtTimer = 0.55f;
            m_hitStopTimer = qMax(m_hitStopTimer, 0.10f);
        } else if (monster.type == MonsterType::Mage || monster.type == MonsterType::Wolf) {
            monster.hurtTimer = 0.48f;
        } else {
            monster.hurtTimer = 0.38f;
        }
        monster.state = MonsterState::Stagger;
        monster.velocity = QPointF();
        monster.superArmor = false;
        addLog(monster.isBoss ? "Boss staggered!" : "Counter Chance!");
        m_effects.append(Effect{"stagger", worldHurtbox(monster).adjusted(-8, -16, 8, 8), 0.8f, monster.facingRight});
        m_floatingTexts.append(FloatingText{luckyStun && !monster.isBoss ? "Stun!" : "Break!", monster.position + QPointF(0, -126), 0.9f, -38.0f});
        if (monster.isBoss) {
            monster.poise = qMax(1, monster.maxPoise / 2);
            monster.poiseRecoverTimer = 0.25f;
            triggerScreenShake(5.0f, 0.18f);
            triggerScreenFlash(QColor(255, 230, 130, 70), 0.10f);
        }
    }
    if (monster.hp <= 0) {
        monster.state = MonsterState::Dead;
    }
    monster.active = true;
    m_floatingTexts.append(FloatingText{QString("-%1").arg(damage), monster.position + QPointF(0, -80)});
    if (monster.hp > 0) {
        const int salt = monster.id + attack.damage + attack.name.size() * 7;
        if ((attack.name == "Phoenix Sigil" || attack.name == "Flame Wave")
                && rollStatusChance(attack.name == "Phoenix Sigil" ? 24 : 22, salt)) {
            monster.burnTimer = monster.isBoss ? 1.4f : 2.5f;
            monster.burnTickTimer = 0.25f;
            monster.burnDamage = qMax(2, m_player.attack / 5);
            m_floatingTexts.append(FloatingText{"灼烧", monster.position + QPointF(0, -112), 0.75f, -34.0f});
        }
        if (attack.name == "Star Rift" && rollStatusChance(monster.isBoss ? 15 : 20, salt + 5)) {
            monster.rootTimer = monster.isBoss ? 0.45f : 1.15f;
            m_floatingTexts.append(FloatingText{"缚足", monster.position + QPointF(0, -112), 0.75f, -34.0f});
        }
        if (attack.name == "Arc Slash" && rollStatusChance(monster.isBoss ? 15 : 18, salt + 11)) {
            monster.sealTimer = monster.isBoss ? 0.55f : 1.35f;
            m_floatingTexts.append(FloatingText{"封脉", monster.position + QPointF(0, -112), 0.75f, -34.0f});
        }
    }
    QString sparkType = "hitSpark";
    if (m_player.state == PlayerState::Skill1) {
        sparkType = "blueSpark";
    } else if (m_player.state == PlayerState::Attack3) {
        sparkType = "heavySpark";
    } else if (m_player.state == PlayerState::Skill2) {
        sparkType = "dashSpark";
    } else if (m_player.state == PlayerState::Skill3) {
        sparkType = "enhancedSpark";
    } else if (m_player.state == PlayerState::Skill4) {
        sparkType = "firePop";
    }
    m_effects.append(Effect{sparkType, worldHurtbox(monster).adjusted(-10, -10, 10, 10), 0.18f, m_player.facingRight});
    m_hitStopTimer = monster.isBoss ? 0.08f : 0.05f;
    if (monster.isBoss && (m_player.state == PlayerState::Attack3
                           || m_player.state == PlayerState::Skill1 || m_player.state == PlayerState::Skill3
                           || m_player.state == PlayerState::Skill4)) {
        triggerScreenShake(m_player.state == PlayerState::Skill3 ? 3.6f : (m_player.state == PlayerState::Skill1 ? 3.2f : 2.2f), 0.10f);
    }

    if (monster.hp <= 0) {
        monster.alive = false;
        monster.warningRect = QRectF();
        monster.activeHitbox = QRectF();
        monster.currentSkill = MonsterSkill();
        ++m_kills;
        m_player.gold += goldForMonster(monster);
        addExp(expForMonster(monster));
        addLog(monster.isBoss ? QString("%1 defeated").arg(m_stage.bossName) : "Monster defeated");
        dropPickup(monster);
        if (monster.isBoss) {
            m_portalOpen = true;
            m_bossActive = false;
            for (SkillProjectile &projectile : m_skillProjectiles) {
                projectile.alive = false;
            }
            triggerScreenShake(6.0f, 0.22f);
            triggerScreenFlash(QColor(255, 245, 190, 90), 0.16f);
            m_effects.append(Effect{"bossDefeat", worldHurtbox(monster).adjusted(-40, -40, 40, 40), 0.9f, monster.facingRight});
            for (WaveZone &zone : m_stage.waveZones) {
                if (zone.bossZone) {
                    zone.locked = false;
                    zone.cleared = true;
                }
            }
            addLog("Portal opened");
        }
    }
}

bool GameManager::rollStunChance(const Monster &monster, const AttackData &attack) const
{
    if (monster.isBoss || monster.superArmor || monster.state == MonsterState::Stagger || attack.damage <= 0) {
        return false;
    }
    int chance = 15;
    if (attack.name == "Attack3") {
        chance = 22;
    } else if (attack.name == "Arc Slash" || attack.name == "Star Rift" || attack.name == "Flame Wave") {
        chance = 25;
    }
    const int roll = qAbs((monster.id * 37 + m_kills * 17 + m_stage.stageIndex * 11
                          + int(m_player.position.x()) + int(m_player.attackTimer * 1000.0f))) % 100;
    return roll < chance;
}

bool GameManager::rollStatusChance(int chance, int salt) const
{
    Q_UNUSED(salt)
    const int boundedChance = qBound(0, chance, 30);
    return QRandomGenerator::global()->bounded(100) < boundedChance;
}

void GameManager::triggerScreenShake(float intensity, float duration)
{
    if (duration <= 0.0f) {
        return;
    }
    if (intensity >= m_screenShakeIntensity || m_screenShakeTimer <= 0.0f) {
        m_screenShakeIntensity = intensity;
        m_screenShakeTimer = qMax(m_screenShakeTimer, duration);
    }
}

void GameManager::triggerScreenFlash(const QColor &color, float duration)
{
    if (duration <= 0.0f) {
        return;
    }
    m_screenFlashColor = color;
    m_screenFlashTimer = duration;
    m_screenFlashMaxTimer = duration;
}

void GameManager::showCenterMessage(const QString &message, float duration)
{
    if (message.isEmpty()) {
        return;
    }
    m_centerMessage = message;
    m_centerMessageTimer = duration;
    m_centerMessageMaxTimer = duration;
}

void GameManager::triggerPerfectDodge()
{
    if (m_player.perfectDodgeTriggeredThisDash || m_player.perfectDodgeCooldownTimer > 0.0f) {
        return;
    }
    m_player.perfectDodgeTriggeredThisDash = true;
    m_player.perfectDodgeCooldownTimer = 0.6f;
    m_player.mp = qMin(m_player.maxMp, m_player.mp + 8);
    m_hitStopTimer = qMax(m_hitStopTimer, 0.06f);
    m_floatingTexts.append(FloatingText{"Perfect Dodge!", m_player.position + QPointF(0, -110), 1.0f, -38.0f});
    m_effects.append(Effect{"perfectDodge", worldHurtbox(m_player).adjusted(-20, -20, 20, 20), 0.28f, m_player.facingRight});
    triggerScreenFlash(QColor(170, 235, 255, 70), 0.08f);
    addLog("Perfect Dodge!");
    if (!m_perfectDodgeTipShown) {
        m_perfectDodgeTipShown = true;
        addLog("Perfect Dodge restores MP.");
    }
}

int GameManager::maxSimultaneousThreats() const
{
    if (m_bossActive || bossBarrierActive()) {
        return m_stage.stageIndex >= 3 ? 2 : 1;
    }
    if (m_stage.stageIndex >= 3) {
        return 4;
    }
    return m_stage.stageIndex >= 2 ? 3 : 3;
}

int GameManager::countActiveThreats(bool includeRecovery) const
{
    int count = 0;
    for (const Monster &monster : m_monsters) {
        if (!monster.alive || !monster.active) {
            continue;
        }
        const bool threatening = monster.state == MonsterState::SkillStartup
                || monster.state == MonsterState::SkillActive
                || (includeRecovery && monster.state == MonsterState::SkillRecovery);
        if (threatening) {
            ++count;
        }
    }
    return count;
}

bool GameManager::bossUsingSkill() const
{
    for (const Monster &monster : m_monsters) {
        if (!monster.alive || !monster.active || !monster.isBoss) {
            continue;
        }
        if (monster.state == MonsterState::SkillStartup
                || monster.state == MonsterState::SkillActive
                || monster.state == MonsterState::SkillRecovery
                || monster.state == MonsterState::Stagger) {
            return true;
        }
    }
    return false;
}

bool GameManager::canMonsterUseSkill(const Monster &monster) const
{
    if (!monster.alive || !monster.active || monster.state == MonsterState::Stagger) {
        return false;
    }
    if (monster.sealTimer > 0.0f) {
        return false;
    }
    if (!monster.isBoss) {
        if (bossUsingSkill() || m_enemySkillLock > 0.0f) {
            return false;
        }
        if (countActiveThreats(false) >= maxSimultaneousThreats()) {
            return false;
        }
        if (monster.type == MonsterType::Mage && m_mageSkillLock > 0.0f) {
            return false;
        }
        int activeCasters = 0;
        int activeMelee = 0;
        for (const Monster &other : m_monsters) {
            if (!other.alive || !other.active || other.id == monster.id) {
                continue;
            }
            const bool activeSkill = other.state == MonsterState::SkillStartup
                    || other.state == MonsterState::SkillActive;
            if (!activeSkill) {
                continue;
            }
            if (other.type == MonsterType::Mage) {
                ++activeCasters;
            } else {
                ++activeMelee;
            }
        }
        if (monster.type == MonsterType::Mage && activeCasters >= 1) {
            return false;
        }
        if ((monster.type == MonsterType::Wolf || monster.type == MonsterType::Goblin)
                && activeMelee >= maxSimultaneousThreats()) {
            return false;
        }
    }
    return countActiveThreats(false) < maxSimultaneousThreats() || monster.isBoss;
}

float GameManager::broadSkillRange(const Monster &monster) const
{
    if (monster.isBoss) {
        return 9999.0f;
    }
    switch (monster.type) {
    case MonsterType::Slime: return 360.0f;
    case MonsterType::Goblin: return 420.0f;
    case MonsterType::Wolf: return 235.0f;
    case MonsterType::Mage: return 540.0f;
    case MonsterType::Boss: return 9999.0f;
    }
    return 160.0f;
}

void GameManager::registerThreat(const Monster &monster)
{
    if (monster.isBoss) {
        m_enemySkillLock = qMax(m_enemySkillLock, 0.18f);
        return;
    }
    m_enemySkillLock = qMax(m_enemySkillLock, m_stage.stageIndex >= 2 ? 0.24f : 0.36f);
    if (monster.type == MonsterType::Mage) {
        m_mageSkillLock = qMax(m_mageSkillLock, m_stage.stageIndex >= 2 ? 0.85f : 1.0f);
    } else if (monster.type == MonsterType::Wolf) {
        m_enemySkillLock = qMax(m_enemySkillLock, 0.34f);
    }
}

void GameManager::applyDamageToPlayer(const Monster &monster, const AttackData &attack)
{
    if (m_player.invincibleTimer > 0.0f || m_player.state == PlayerState::Dead) {
        return;
    }
    const int damage = qMax(1, attack.damage - m_player.defense);
    m_player.hp -= damage;
    m_player.state = m_player.hp <= 0 ? PlayerState::Dead : PlayerState::Hurt;
    m_player.hurtTimer = 0.35f;
    m_player.invincibleTimer = 0.8f;
    m_player.velocity.setX(m_player.position.x() >= monster.position.x() ? 260.0f : -260.0f);
    m_player.velocity.setY(-180.0f);
    m_player.attackPhase = AttackPhase::None;
    const int salt = attack.damage + attack.name.size() * 13 + int(monster.position.x());
    if ((attack.name.contains("Fire") || attack.name.contains("Inferno")
         || attack.name.contains("Fireball") || attack.name.contains("Flame"))
            && rollStatusChance(attack.name.contains("Inferno") ? 26 : 22, salt)) {
        m_player.burnTimer = 2.2f;
        m_player.burnTickTimer = 0.35f;
        m_player.burnDamage = qMax(2, 3 + m_stage.stageIndex);
        m_floatingTexts.append(FloatingText{"灼烧", m_player.position + QPointF(0, -104), 0.75f, -34.0f});
    }
    if ((attack.name.contains("Root") || attack.name.contains("Rune")
         || attack.name.contains("Ice") || attack.name.contains("Crystal")
         || attack.name.contains("Clamp"))
            && rollStatusChance(20, salt + 9)) {
        m_player.rootTimer = 0.85f;
        m_floatingTexts.append(FloatingText{"缚足", m_player.position + QPointF(0, -104), 0.75f, -34.0f});
    }
    if ((attack.name.contains("Wave") || attack.name.contains("Shockwave")
         || attack.name.contains("Hex") || attack.name.contains("Abyss")
         || attack.name.contains("Acid"))
            && rollStatusChance(attack.name.contains("Acid") ? 18 : 15, salt + 17)) {
        m_player.sealTimer = 1.2f;
        m_floatingTexts.append(FloatingText{"封脉", m_player.position + QPointF(0, -104), 0.75f, -34.0f});
    }
    addLog("Player hurt");
}

void GameManager::dropPickup(const Monster &monster)
{
    if (monster.isBoss) {
        m_pickups.append(Pickup{monster.position + QPointF(-42, -40), QRectF(-14, -14, 28, 28), PickupType::BigHpOrb, 45});
        m_pickups.append(Pickup{monster.position + QPointF(0, -52), QRectF(-14, -14, 28, 28), PickupType::BigMpOrb, 35});
        m_pickups.append(Pickup{monster.position + QPointF(42, -40), QRectF(-13, -13, 26, 26), PickupType::Coin, 30});
        return;
    }

    const int chanceKey = (monster.id * 37 + m_kills * 11 + m_stage.stageIndex * 17) % 100;
    int dropChance = (monster.type == MonsterType::Wolf || monster.type == MonsterType::Mage) ? 62 : 42;
    if (chanceKey >= dropChance) {
        return;
    }
    PickupType type = PickupType::HpOrb;
    int value = 12;
    if (chanceKey % 5 == 0) {
        type = PickupType::Coin;
        value = 5 + m_stage.stageIndex * 2;
    } else if (monster.type == MonsterType::Mage || chanceKey % 2 == 1) {
        type = PickupType::MpOrb;
        value = 9 + m_stage.stageIndex;
    } else {
        value = 12 + m_stage.stageIndex * 2;
    }
    m_pickups.append(Pickup{monster.position + QPointF(0, -28), QRectF(-12, -12, 24, 24), type, value});
}

void GameManager::transitionPlayerToLocomotion()
{
    m_player.attackPhase = AttackPhase::None;
    m_player.hitTargetsThisAction.clear();
    if (!m_player.onGround) {
        m_player.state = m_player.velocity.y() < 0.0 ? PlayerState::Jump : PlayerState::Fall;
    } else {
        m_player.state = std::abs(m_player.velocity.x()) > 15.0f ? PlayerState::Run : PlayerState::Idle;
    }
}

void GameManager::transitionMonsterToChase(Monster &monster)
{
    monster.state = MonsterState::Chase;
    monster.attackPhase = AttackPhase::None;
    monster.attackTimer = 0.0f;
    monster.skillTimer = 0.0f;
    monster.skillDamageApplied = false;
    monster.superArmor = false;
}

MonsterSkill GameManager::chooseMonsterSkill(Monster &monster, float distance)
{
    MonsterSkill skill;
    const bool right = monster.facingRight;
    Q_UNUSED(right)
    if (monster.isBoss) {
        int skillId = 0;
        if (distance > 520.0f && monster.lastSkillId != 6
                && (monster.id + m_kills + m_stage.stageIndex) % 3 == 1) {
            skillId = 6;
        } else if (monster.bossPhase == 2 && monster.lastSkillId != 5 && distance > 180.0f
                && (monster.id + m_kills + m_stage.stageIndex) % 4 == 0) {
            skillId = 5;
        } else if (m_stage.stageIndex == 3 && monster.bossPhase == 2
                && monster.lastSkillId != 4 && distance > 260.0f && (monster.id + m_kills) % 3 == 0) {
            skillId = 4;
        } else if (distance < 150.0f) {
            skillId = 1;
        } else if (distance < 430.0f) {
            skillId = 2;
        } else {
            skillId = 3;
        }
        if (skillId == monster.lastSkillId && monster.repeatedSkillCount >= 2) {
            skillId = skillId == 1 ? 2 : 1;
        }
        monster.repeatedSkillCount = skillId == monster.lastSkillId ? monster.repeatedSkillCount + 1 : 1;
        monster.lastSkillId = skillId;
        if (skillId == 1) {
            const QString name = m_stage.stageIndex == 3 ? "Abyss Slash"
                                                         : (m_stage.stageIndex == 2 ? "Shard Burst" : "Heavy Slam");
            skill = {name,
                     m_stage.stageIndex == 1 ? 0.46f : 0.40f, 0.18f, 0.55f, 1.45f,
                     monster.attack + 10, 180, 410, -170,
                     QRectF(20, -124, m_stage.stageIndex == 2 ? 205 : 170, 116),
                     QRectF(m_stage.stageIndex == 2 ? -225 : -190, -124, m_stage.stageIndex == 2 ? 205 : 170, 116), false, true,
                     QColor(255, 80, 40, 120), true, true};
        } else if (skillId == 2) {
            skill = {m_stage.stageIndex == 2 ? "Crystal Charge" : "Slow Charge",
                     m_stage.stageIndex == 1 ? 0.42f : 0.34f, 0.30f, 0.58f, 1.65f, monster.attack + 7, 460, 430, -120,
                     QRectF(0, -110, 210, 96), QRectF(-210, -110, 210, 96), false, true,
                     QColor(255, 120, 40, 110), true, true};
        } else if (skillId == 4) {
            skill = {"Shadow Call",
                     0.70f, 0.12f, 0.65f, 3.4f, monster.attack + 4, 680, 150, -80,
                     QRectF(40, -96, 180, 90), QRectF(-220, -96, 180, 90), false, true,
                     QColor(135, 55, 210, 105), true, false};
        } else if (skillId == 5) {
            const QString name = m_stage.stageIndex == 1 ? "Thorn Eclipse"
                                                         : (m_stage.stageIndex == 2 ? "Crystal Rain" : "Abyss Meteor");
            skill = {name,
                     m_stage.stageIndex == 1 ? 0.72f : 0.62f, 0.24f, 0.60f, 3.1f, monster.attack + 11, 760, 250, -180,
                     QRectF(-80, -180, 160, 180), QRectF(-80, -180, 160, 180), false, true,
                     m_stage.stageIndex == 2 ? QColor(90, 200, 255, 115)
                                             : (m_stage.stageIndex == 3 ? QColor(210, 70, 255, 115)
                                                                        : QColor(120, 210, 90, 115)),
                     true, false};
        } else if (skillId == 6) {
            skill = {"Inferno Orb",
                     monster.bossPhase == 2 ? 0.44f : 0.56f, 0.16f, 0.46f, 2.35f,
                     monster.attack + 12, 820, 320, -120,
                     QRectF(35, -96, 300, 76), QRectF(-335, -96, 300, 76), true, true,
                     QColor(255, 86, 36, 120), true, false};
        } else {
            skill = {m_stage.stageIndex == 1 ? "Root Strike" : (m_stage.stageIndex == 2 ? "Crystal Wave" : "Dark Shockwave"),
                     m_stage.stageIndex == 1 ? 0.68f : 0.55f, 0.22f, 0.50f, 1.95f, monster.attack + 8, 720, 260, -90,
                     QRectF(40, -68, 260, 68), QRectF(-300, -68, 260, 68), true, true,
                     QColor(210, 55, 180, 100), true, false};
        }
        if (monster.bossPhase == 2) {
            skill.startup *= 0.88f;
            skill.cooldown *= 0.75f;
        }
        return skill;
    }

    switch (monster.type) {
    case MonsterType::Slime:
        if (distance > 155.0f && (monster.id + m_kills) % 3 == 0) {
            skill = {"Acid Spit", 0.46f, 0.12f, 0.40f, 1.95f, monster.attack + 4, 360, 190, -70,
                     QRectF(12, -52, 150, 42), QRectF(-162, -52, 150, 42), true, true,
                     QColor(120, 230, 75, 105), false, false};
        } else {
            skill = {"Leap Slam", 0.38f, 0.20f, 0.40f, 1.35f, monster.attack + 3, 145, 215, -95,
                     QRectF(8, -42, 76, 42), QRectF(-84, -42, 76, 42), false, true,
                     QColor(255, 130, 50, 110), false, false};
        }
        break;
    case MonsterType::Goblin:
        if (distance > 150.0f && (monster.id + m_stage.stageIndex + m_kills) % 3 == 1) {
            skill = {"Fire Bomb", 0.48f, 0.12f, 0.44f, 2.0f, monster.attack + 6, 420, 230, -90,
                     QRectF(18, -70, 170, 52), QRectF(-188, -70, 170, 52), true, true,
                     QColor(255, 95, 45, 110), false, false};
        } else {
            skill = {"Guard Counter", 0.30f, 0.18f, 0.42f, 1.45f, monster.attack + 5, 120, 285, -125,
                     QRectF(14, -64, 82, 58), QRectF(-96, -64, 82, 58), false, true,
                     QColor(255, 190, 60, 110), true, false};
        }
        break;
    case MonsterType::Wolf:
        skill = {"Pounce", 0.26f, 0.28f, 0.50f, 1.45f, monster.attack + 5, 235, 360, -125,
                 QRectF(10, -52, 94, 50), QRectF(-104, -52, 94, 50), false, true,
                 QColor(255, 80, 60, 110), false, false};
        break;
    case MonsterType::Mage:
        if ((monster.id + m_kills) % 2 == 0) {
            skill = {"Ground Rune", 0.68f, 0.20f, 0.58f, 2.35f, monster.attack + 6, 560, 210, -95,
                     QRectF(-55, -24, 110, 48), QRectF(-55, -24, 110, 48), true, true,
                     QColor(180, 70, 255, 100), false, false};
        } else {
            skill = {"Fireball", 0.40f, 0.14f, 0.46f, 1.75f, monster.attack + 4, 560, 250, -85,
                     QRectF(18, -58, 80, 44), QRectF(-98, -58, 80, 44), true, true,
                     QColor(255, 100, 60, 100), false, false};
        }
        break;
    case MonsterType::Boss:
        break;
    }
    return skill;
}

void GameManager::startMonsterSkill(Monster &monster, const MonsterSkill &skill)
{
    monster.currentSkill = skill;
    monster.state = MonsterState::SkillStartup;
    monster.skillTimer = 0.0f;
    monster.skillDamageApplied = false;
    monster.warningRect = QRectF();
    monster.activeHitbox = QRectF();
    monster.velocity.setX(0.0f);
    monster.superArmor = skill.superArmorDuringStartup;
    updateMonsterSkillRects(monster);
    registerThreat(monster);
}

void GameManager::updateMonsterSkillRects(Monster &monster)
{
    if (monster.currentSkill.name == "Ground Rune" || monster.currentSkill.name == "Root Strike"
            || monster.currentSkill.name == "Thorn Eclipse"
            || monster.currentSkill.name == "Crystal Rain"
            || monster.currentSkill.name == "Abyss Meteor") {
        if (monster.warningRect.isNull()) {
            const bool big = monster.currentSkill.name == "Thorn Eclipse"
                    || monster.currentSkill.name == "Crystal Rain"
                    || monster.currentSkill.name == "Abyss Meteor";
            monster.warningRect = big
                    ? QRectF(m_player.position.x() - 86.0, GroundY - 172.0, 172.0, 172.0)
                    : QRectF(m_player.position.x() - 60.0, GroundY - 48.0, 120.0, 48.0);
        }
        monster.activeHitbox = monster.warningRect;
        return;
    }
    const QRectF local = monster.facingRight ? monster.currentSkill.hitboxRight : monster.currentSkill.hitboxLeft;
    monster.warningRect = local.translated(monster.position);
    monster.activeHitbox = monster.warningRect;
}

float GameManager::hitstunScale(Monster &monster)
{
    monster.recentHitTimer = 1.0f;
    ++monster.recentHitCount;
    if (monster.recentHitCount <= 1) {
        return 1.0f;
    }
    if (monster.recentHitCount == 2) {
        return 0.75f;
    }
    if (monster.recentHitCount == 3) {
        return 0.55f;
    }
    return 0.40f;
}

bool GameManager::isActionState(PlayerState state) const
{
    return state == PlayerState::Attack1 || state == PlayerState::Attack2 || state == PlayerState::Attack3
            || state == PlayerState::Skill1 || state == PlayerState::Skill2
            || state == PlayerState::Skill3 || state == PlayerState::Skill4;
}

bool GameManager::isPlayerControllable() const
{
    return m_player.state != PlayerState::Hurt && m_player.state != PlayerState::Dead && !isActionState(m_player.state);
}

void GameManager::clampToBossBarrier(QPointF &position, QRectF hurtbox) const
{
    if (!bossBarrierActive()) {
        return;
    }
    for (const WaveZone &zone : m_stage.waveZones) {
        if (zone.bossZone && zone.locked) {
            const float left = zone.area.left() + 30.0f - hurtbox.left();
            const float right = zone.area.right() - 30.0f - hurtbox.right();
            position.setX(qBound(left, position.x(), right));
        }
    }
}

bool GameManager::bossBarrierActive() const
{
    for (const WaveZone &zone : m_stage.waveZones) {
        if (zone.bossZone && zone.locked) {
            return true;
        }
    }
    return false;
}

void GameManager::addLog(const QString &message)
{
    const QString display = localizedLogMessage(message);
    if (display.isEmpty()) {
        return;
    }
    if (!m_battleLogs.isEmpty() && m_battleLogs.last() == display) {
        return;
    }
    m_battleLogs.append(display);
    if (isImportantLogMessage(display)) {
        showCenterMessage(display);
    }
    while (m_battleLogs.size() > 3) {
        m_battleLogs.removeFirst();
    }
}
