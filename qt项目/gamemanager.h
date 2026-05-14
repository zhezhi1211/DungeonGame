#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include "gameobjects.h"

#include <QRectF>
#include <QStringList>
#include <QVector>

class GameManager
{
public:
    GameManager();

    GameState state() const;
    const Player &player() const;
    const QVector<Monster> &monsters() const;
    const QVector<Platform> &platforms() const;
    const QVector<EnvironmentalHazard> &hazards() const;
    const QVector<WaveZone> &waveZones() const;
    const QVector<Effect> &effects() const;
    const QVector<FloatingText> &floatingTexts() const;
    const QVector<Pickup> &pickups() const;
    const QVector<SkillProjectile> &skillProjectiles() const;
    const QStringList &battleLogs() const;
    const StageInfo &stage() const;
    QRectF portalRect() const;
    bool portalOpen() const;
    bool bossActive() const;
    const Monster *boss() const;
    float cameraX() const;
    float levelWidth() const;
    float levelHeight() const;
    int kills() const;
    int gold() const;
    int score() const;
    int currentStageIndex() const;
    QString playerStateName() const;
    QString stageClearText() const;
    float screenShakeTimer() const;
    float screenShakeIntensity() const;
    float screenFlashTimer() const;
    QColor screenFlashColor() const;
    QString centerMessage() const;
    float centerMessageTimer() const;
    float centerMessageMaxTimer() const;

    void setInput(const GameInput &input);
    void setViewWidth(float width);
    void startGame();
    void retryCurrentStage();
    void returnToMainMenu();
    void togglePause();
    void continueAfterStageClear();
    void update(float dt);

private:
    void resetAll();
    void loadStage(int stageIndex, bool preserveGrowth);
    StageInfo createStage(int stageIndex) const;
    void initStage1(StageInfo &stage) const;
    void initStage2(StageInfo &stage) const;
    void initStage3(StageInfo &stage) const;
    void buildStageActors();
    int spawnMonster(const MonsterSpawn &spawn);
    void configureMonster(Monster &monster, MonsterType type);
    void applyStageScaling(Monster &monster, int stageIndex);

    void updateInputAndPlayerState(float dt);
    void updatePhysics(float dt);
    void updatePlayerAction(float dt);
    void updateWaveZones();
    void updateMonsters(float dt);
    void updateMonsterActions(float dt);
    void updateSkillProjectiles(float dt);
    void updateHazards(float dt);
    void updateStatusEffects(float dt);
    void updateCombatDirector(float dt);
    void resolveHitboxes();
    void updatePickups(float dt);
    void updateEffects(float dt);
    void updateFloatingTexts(float dt);
    void updateCamera(float dt);
    void updateScreenFeedback(float dt);
    void checkGameOverOrVictory();

    void enterNextStage();
    void finishStage();
    void addExp(int amount);
    void levelUp();
    int expForMonster(const Monster &monster) const;
    int goldForMonster(const Monster &monster) const;
    void startPlayerAttack(int comboStep);
    void tryStartAttack();
    void tryStartSkill1();
    void tryStartSkill2();
    void tryStartSkill3();
    void tryStartSkill4();
    void setPlayerAction(PlayerState state, int comboStep, const QString &effectType);
    void performJump(bool doubleJump);
    void applyHorizontalControl(float dt);
    AttackData playerAttackData(PlayerState state) const;
    QRectF playerAttackHitbox() const;
    QRectF monsterAttackHitbox(const Monster &monster) const;
    QRectF worldHurtbox(const Player &player) const;
    QRectF worldHurtbox(const Monster &monster) const;
    QRectF pickupWorldHitbox(const Pickup &pickup) const;

    void applyDamageToMonster(int index, const AttackData &attack, float sourceX);
    void applyDamageToPlayer(const Monster &monster, const AttackData &attack);
    bool rollStunChance(const Monster &monster, const AttackData &attack) const;
    bool rollStatusChance(int chance, int salt) const;
    void triggerPerfectDodge();
    void triggerScreenShake(float intensity, float duration);
    void triggerScreenFlash(const QColor &color, float duration);
    void showCenterMessage(const QString &message, float duration = 1.8f);
    int maxSimultaneousThreats() const;
    int countActiveThreats(bool includeRecovery = false) const;
    bool bossUsingSkill() const;
    bool canMonsterUseSkill(const Monster &monster) const;
    float broadSkillRange(const Monster &monster) const;
    void registerThreat(const Monster &monster);
    void dropPickup(const Monster &monster);
    void transitionPlayerToLocomotion();
    void transitionMonsterToChase(Monster &monster);
    MonsterSkill chooseMonsterSkill(Monster &monster, float distance);
    void startMonsterSkill(Monster &monster, const MonsterSkill &skill);
    void updateMonsterSkillRects(Monster &monster);
    float hitstunScale(Monster &monster);
    void updatePlayerPhysics(float dt);
    void updateMonsterPhysics(Monster &monster, float dt);
    bool isActionState(PlayerState state) const;
    bool isPlayerControllable() const;
    void clampToBossBarrier(QPointF &position, QRectF hurtbox) const;
    bool bossBarrierActive() const;
    void addLog(const QString &message);

    GameState m_state = GameState::MainMenu;
    GameState m_previousStateBeforePause = GameState::Playing;
    Player m_player;
    StageInfo m_stage;
    QVector<Monster> m_monsters;
    QVector<Effect> m_effects;
    QVector<FloatingText> m_floatingTexts;
    QVector<Pickup> m_pickups;
    QVector<SkillProjectile> m_skillProjectiles;
    QStringList m_battleLogs;
    GameInput m_input;

    bool m_portalOpen = false;
    bool m_bossActive = false;
    bool m_bossPhase2Logged = false;
    bool m_doubleJumpHintShown = false;
    bool m_slimeTipShown = false;
    bool m_goblinTipShown = false;
    bool m_perfectDodgeTipShown = false;
    float m_startHintTimer = 4.0f;
    float m_stageClearTimer = 0.0f;
    QString m_stageClearText;
    int m_nextMonsterId = 1;
    int m_kills = 0;
    float m_cameraX = 0.0f;
    float m_viewWidth = 960.0f;
    float m_hitStopTimer = 0.0f;
    float m_mpRegenRemainder = 0.0f;
    float m_enemySkillLock = 0.0f;
    float m_mageSkillLock = 0.0f;
    float m_screenShakeTimer = 0.0f;
    float m_screenShakeIntensity = 0.0f;
    float m_screenFlashTimer = 0.0f;
    float m_screenFlashMaxTimer = 0.0f;
    QColor m_screenFlashColor = QColor(255, 255, 255, 0);
    QString m_centerMessage;
    float m_centerMessageTimer = 0.0f;
    float m_centerMessageMaxTimer = 0.0f;
    const float m_gravity = 1300.0f;
};

#endif // GAMEMANAGER_H
