#ifndef GAMEOBJECTS_H
#define GAMEOBJECTS_H

#include <QPointF>
#include <QRectF>
#include <QSet>
#include <QColor>
#include <QString>
#include <QVector>

enum class GameState {
    MainMenu,
    Playing,
    Paused,
    StageClear,
    GameOver,
    Victory
};

enum class PlayerState {
    Idle,
    Run,
    Jump,
    Fall,
    Attack1,
    Attack2,
    Attack3,
    Skill1,
    Skill2,
    Skill3,
    Skill4,
    Hurt,
    Dead
};

enum class MonsterState {
    Idle,
    Patrol,
    Chase,
    SkillStartup,
    SkillActive,
    SkillRecovery,
    Hurt,
    Stagger,
    Dead
};

enum class MonsterType {
    Slime,
    Goblin,
    Wolf,
    Mage,
    Boss
};

enum class AttackPhase {
    None,
    Startup,
    Active,
    Recovery
};

enum class PickupType {
    HpOrb,
    MpOrb,
    Coin,
    BigHpOrb,
    BigMpOrb
};

enum class EffectType {
    Slash,
    BigSlash,
    EnhancedSlash,
    DashTrail,
    HitSpark,
    Dust,
    LandingDust,
    JumpRing,
    PerfectDodgeFlash,
    StaggerStars,
    BossShockwave,
    WarningArea,
    PortalGlow,
    PickupGlow,
    LevelUpBurst,
    RuneExplosion,
    FireballTrail,
    ScreenFlash
};

enum class HazardType {
    IceSpike,
    FlameJet,
    ClampTrap
};

struct AttackData {
    QString name;
    float startup = 0.0f;
    float active = 0.0f;
    float recovery = 0.0f;
    int damage = 0;
    float knockbackX = 0.0f;
    float knockbackY = 0.0f;
    float hitstun = 0.0f;
    QRectF hitboxRight;
    QRectF hitboxLeft;
    int mpCost = 0;
    float cooldown = 0.0f;
    bool allowAirUse = true;
    int poiseDamage = 0;
};

struct MonsterSkill {
    QString name;
    float startup = 0.0f;
    float active = 0.0f;
    float recovery = 0.0f;
    float cooldown = 0.0f;
    int damage = 0;
    float range = 0.0f;
    float knockbackX = 0.0f;
    float knockbackY = 0.0f;
    QRectF hitboxRight;
    QRectF hitboxLeft;
    bool hasProjectile = false;
    bool hasWarning = true;
    QColor warningColor = QColor(255, 80, 40, 110);
    bool superArmorDuringStartup = false;
    bool superArmorDuringActive = false;
};

struct Player {
    QPointF position = QPointF(120.0, 620.0);
    QPointF velocity = QPointF(0.0, 0.0);
    QRectF hurtbox = QRectF(-18.0, -72.0, 36.0, 72.0);
    int hp = 120;
    int maxHp = 120;
    int mp = 60;
    int maxMp = 60;
    int level = 1;
    int exp = 0;
    int expToNextLevel = 100;
    int gold = 0;
    int attack = 18;
    int defense = 3;
    bool facingRight = true;
    bool onGround = false;
    PlayerState state = PlayerState::Idle;
    AttackPhase attackPhase = AttackPhase::None;
    float attackTimer = 0.0f;
    int comboStep = 0;
    float comboTimer = 0.0f;
    float comboWindow = 0.42f;
    float invincibleTimer = 0.0f;
    float hurtTimer = 0.0f;
    QSet<int> hitTargetsThisAction;

    int jumpCount = 0;
    int maxJumpCount = 2;
    float firstJumpSpeed = 560.0f;
    float secondJumpSpeed = 500.0f;
    bool jumpHeld = false;
    float coyoteTimer = 0.0f;
    float coyoteTimeMax = 0.12f;
    float jumpBufferTimer = 0.0f;
    float jumpBufferTimeMax = 0.12f;
    float acceleration = 2450.0f;
    float groundFriction = 2600.0f;
    float airControl = 0.78f;
    float maxRunSpeed = 295.0f;
    float skill1CooldownTimer = 0.0f;
    float skill2CooldownTimer = 0.0f;
    float skill3CooldownTimer = 0.0f;
    float skill4CooldownTimer = 0.0f;
    float perfectDodgeTimer = 0.0f;
    float perfectDodgeCooldownTimer = 0.0f;
    bool perfectDodgeTriggeredThisDash = false;
    float burnTimer = 0.0f;
    float burnTickTimer = 0.0f;
    int burnDamage = 0;
    float rootTimer = 0.0f;
    float sealTimer = 0.0f;
};

struct Monster {
    int id = 0;
    MonsterType type = MonsterType::Slime;
    MonsterState state = MonsterState::Idle;
    QPointF position = QPointF(0.0, 620.0);
    QPointF spawnPosition = QPointF(0.0, 620.0);
    QPointF velocity = QPointF(0.0, 0.0);
    QRectF hurtbox = QRectF(-18.0, -48.0, 36.0, 48.0);
    int hp = 35;
    int maxHp = 35;
    int attack = 6;
    int defense = 0;
    bool facingRight = false;
    bool alive = true;
    bool active = false;
    bool isBoss = false;
    bool returning = false;
    float moveSpeed = 80.0f;
    float alertRange = 280.0f;
    float chaseRange = 480.0f;
    float returnRange = 650.0f;
    float attackRange = 55.0f;
    float attackTimer = 0.0f;
    AttackPhase attackPhase = AttackPhase::None;
    float hurtTimer = 0.0f;
    float invincibleTimer = 0.0f;
    float attackCooldownTimer = 0.0f;
    int bossPhase = 1;
    MonsterSkill currentSkill;
    float skillTimer = 0.0f;
    float skillCooldownTimer = 0.0f;
    QRectF warningRect;
    QRectF activeHitbox;
    bool skillDamageApplied = false;
    bool superArmor = false;
    int poise = 20;
    int maxPoise = 20;
    float poiseRecoverTimer = 0.0f;
    int recentHitCount = 0;
    float recentHitTimer = 0.0f;
    int lastSkillId = -1;
    int repeatedSkillCount = 0;
    float burnTimer = 0.0f;
    float burnTickTimer = 0.0f;
    int burnDamage = 0;
    float rootTimer = 0.0f;
    float sealTimer = 0.0f;
};

struct SkillProjectile {
    QString type;
    QPointF position;
    QPointF velocity;
    QRectF hitbox = QRectF(-16, -16, 32, 32);
    int damage = 1;
    float life = 2.0f;
    bool fromMonster = true;
    bool alive = true;
    QSet<int> hitTargets;
};

struct EnvironmentalHazard {
    HazardType type = HazardType::IceSpike;
    QRectF area;
    float warningTime = 0.8f;
    float activeTime = 0.25f;
    float cooldownTime = 2.0f;
    float timer = 0.0f;
    int damage = 8;
};

struct FloatingText {
    QString text;
    QPointF position;
    float life = 0.8f;
    float vy = -45.0f;
};

struct Effect {
    QString type;
    QRectF rect;
    float life = 0.2f;
    bool facingRight = true;
    EffectType effectType = EffectType::Slash;
    QPointF position;
    float maxLife = 0.0f;
    float rotation = 0.0f;
    float scale = 1.0f;
    float alpha = 1.0f;
    QColor color = QColor(255, 255, 255);
    int layer = 1;
};

struct WaveZone {
    QRectF area;
    bool triggered = false;
    bool cleared = false;
    bool locked = false;
    bool bossZone = false;
    QVector<int> monsterIds;
};

struct Pickup {
    QPointF position;
    QRectF hitbox = QRectF(-12.0, -12.0, 24.0, 24.0);
    PickupType type = PickupType::HpOrb;
    int value = 10;
    bool collected = false;
    float floatTimer = 0.0f;
};

struct MonsterSpawn {
    MonsterType type = MonsterType::Slime;
    float x = 0.0f;
    float y = 620.0f;
    bool isBoss = false;
};

struct Platform {
    QRectF rect;
    bool oneWay = true;
};

struct StageInfo {
    int stageIndex = 1;
    QString stageName;
    QString themeName;
    QString bossName;
    float levelWidth = 4800.0f;
    float levelHeight = 720.0f;
    QPointF spawnPoint = QPointF(120.0, 620.0);
    QVector<Platform> platforms;
    QVector<MonsterSpawn> monsterSpawns;
    QVector<EnvironmentalHazard> hazards;
    QVector<WaveZone> waveZones;
    QRectF bossArea;
    QRectF portalRect;
    QColor skyTop;
    QColor skyBottom;
    QColor platformTop;
    QColor platformBody;
};

struct GameInput {
    bool moveLeft = false;
    bool moveRight = false;
    bool moveDown = false;
    bool jumpPressed = false;
    bool jumpHeld = false;
    bool jumpReleased = false;
    bool attackPressed = false;
    bool skill1Pressed = false;
    bool skill2Pressed = false;
    bool skill3Pressed = false;
    bool skill4Pressed = false;
};

#endif // GAMEOBJECTS_H
