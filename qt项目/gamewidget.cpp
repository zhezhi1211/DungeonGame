#include "gamewidget.h"

#include <QCoreApplication>
#include <QDir>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

namespace {
QString localizedFloatingText(QString text)
{
    text.replace("Perfect Dodge!", "完美闪避！");
    text.replace("Enhanced Skill Ready!", "强化技能已就绪！");
    text.replace("Level Up!", "升级！");
    text.replace("Break!", "破韧！");
    text.replace("Counter!", "反击！");
    text.replace("HP", "生命");
    text.replace("MP", "法力");
    text.replace("Gold", "金币");
    text.replace("EXP", "经验");
    return text;
}

QString localizedSkillName(const QString &name)
{
    if (name == "Leap Slam") return "跳跃砸击";
    if (name == "Guard Counter") return "防御反击";
    if (name == "Pounce") return "扑击";
    if (name == "Ground Rune") return "地面法阵";
    if (name == "Fireball") return "火球";
    if (name == "Acid Spit") return "酸液喷吐";
    if (name == "Fire Bomb") return "火焰投弹";
    if (name == "Inferno Orb") return "炼狱火球";
    if (name == "Heavy Slam") return "重砸";
    if (name == "Root Strike") return "藤蔓突刺";
    if (name == "Slow Charge") return "冲撞";
    if (name == "Crystal Charge") return "水晶冲撞";
    if (name == "Crystal Wave") return "水晶波";
    if (name == "Shard Burst") return "碎晶爆发";
    if (name == "Abyss Slash") return "深渊斩";
    if (name == "Dark Shockwave") return "暗影冲击波";
    if (name == "Shadow Call") return "暗影召唤";
    if (name == "Thorn Eclipse") return "荆棘蚀日";
    if (name == "Crystal Rain") return "水晶坠雨";
    if (name == "Abyss Meteor") return "深渊陨星";
    return name;
}
}

void GameWidget::loadAssets()
{
    m_assets.forestFar = loadAsset("backgrounds/forest_far.png");
    m_assets.forestMid = loadAsset("backgrounds/forest_mid.png");
    m_assets.caveFar = loadAsset("backgrounds/cave_far.png");
    m_assets.caveMid = loadAsset("backgrounds/cave_mid.png");
    m_assets.fortressFar = loadAsset("backgrounds/fortress_far.png");
    m_assets.fortressMid = loadAsset("backgrounds/fortress_mid.png");
    m_assets.forestGround = loadAsset("tiles/forest_ground.png");
    m_assets.caveGround = loadAsset("tiles/cave_ground.png");
    m_assets.fortressGround = loadAsset("tiles/fortress_ground.png");
    m_assets.panel = loadAsset("ui/panel.png");
    m_assets.frame = loadAsset("ui/frame.png");
    m_assets.barFrame = loadAsset("ui/bar_frame.png");
    m_assets.slash = loadAsset("effects/slash.png");
    m_assets.magicSlash = loadAsset("effects/magic_slash.png");
    m_assets.enhancedSlash = loadAsset("effects/enhanced_slash.png");
    m_assets.dashTrail = loadAsset("effects/dash_trail.png");
    m_assets.hitSpark = loadAsset("effects/hit_spark.png");
    m_assets.portal = loadAsset("effects/portal.png");
    m_assets.starRift = loadAsset("effects/star_rift.png");
    m_assets.meteor = loadAsset("effects/meteor.png");
    m_assets.crystalBurst = loadAsset("effects/crystal_burst.png");
    m_assets.rootSpike = loadAsset("effects/root_spike.png");
}

QPixmap GameWidget::loadAsset(const QString &path) const
{
    QPixmap pixmap(QString(":/assets/%1").arg(path));
    if (!pixmap.isNull()) {
        return pixmap;
    }

    const QString appPath = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir::current().absoluteFilePath(QString("assets/%1").arg(path)),
        QDir(appPath).absoluteFilePath(QString("assets/%1").arg(path)),
        QDir(appPath).absoluteFilePath(QString("../../assets/%1").arg(path)),
        QDir(appPath).absoluteFilePath(QString("../../../assets/%1").arg(path))
    };
    for (const QString &candidate : candidates) {
        pixmap.load(candidate);
        if (!pixmap.isNull()) {
            return pixmap;
        }
    }
    return {};
}

const QPixmap &GameWidget::stageFarAsset() const
{
    const int stageIndex = m_gameManager.stage().stageIndex;
    if (stageIndex == 2) {
        return m_assets.caveFar;
    }
    if (stageIndex == 3) {
        return m_assets.fortressFar;
    }
    return m_assets.forestFar;
}

const QPixmap &GameWidget::stageMidAsset() const
{
    const int stageIndex = m_gameManager.stage().stageIndex;
    if (stageIndex == 2) {
        return m_assets.caveMid;
    }
    if (stageIndex == 3) {
        return m_assets.fortressMid;
    }
    return m_assets.forestMid;
}

const QPixmap &GameWidget::stageGroundAsset() const
{
    const int stageIndex = m_gameManager.stage().stageIndex;
    if (stageIndex == 2) {
        return m_assets.caveGround;
    }
    if (stageIndex == 3) {
        return m_assets.fortressGround;
    }
    return m_assets.forestGround;
}

void GameWidget::drawTiledPixmap(QPainter &painter, const QPixmap &pixmap, const QRectF &target, float worldOffset) const
{
    if (pixmap.isNull() || target.isEmpty()) {
        return;
    }
    const qreal tileWidth = pixmap.width();
    if (tileWidth <= 0.0) {
        return;
    }
    painter.save();
    painter.setClipRect(target);
    const qreal startX = target.left() - std::fmod(worldOffset, float(tileWidth));
    for (qreal x = startX - tileWidth; x < target.right() + tileWidth; x += tileWidth) {
        painter.drawPixmap(QRectF(x, target.top(), tileWidth, target.height()), pixmap, pixmap.rect());
    }
    painter.restore();
}

void GameWidget::drawBar(QPainter &painter, const QRect &rect, float ratio, const QColor &backColor,
                         const QColor &leftColor, const QColor &rightColor) const
{
    painter.fillRect(rect, backColor);
    QLinearGradient gradient(rect.topLeft(), rect.topRight());
    gradient.setColorAt(0.0, leftColor);
    gradient.setColorAt(1.0, rightColor);
    const int filledWidth = int(rect.width() * qBound(0.0f, ratio, 1.0f));
    painter.fillRect(QRect(rect.left(), rect.top(), filledWidth, rect.height()), gradient);
    painter.setPen(QPen(QColor(255, 255, 255, 90), 1));
    painter.drawRect(rect);
}

GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(980, 640);
    loadAssets();

    connect(&m_timer, &QTimer::timeout, this, [this]() {
        GameInput input;
        input.moveLeft = m_moveLeft;
        input.moveRight = m_moveRight;
        input.moveDown = m_moveDown;
        input.jumpPressed = m_jumpPressed;
        input.jumpHeld = m_jumpHeld;
        input.jumpReleased = m_jumpReleased;
        input.attackPressed = m_attackPressed;
        input.skill1Pressed = m_skill1Pressed;
        input.skill2Pressed = m_skill2Pressed;
        input.skill3Pressed = m_skill3Pressed;
        input.skill4Pressed = m_skill4Pressed;
        m_gameManager.setViewWidth(width());
        m_gameManager.setInput(input);
        m_gameManager.update(0.016f);
        m_renderTime += 0.016f;

        m_jumpPressed = false;
        m_jumpReleased = false;
        m_attackPressed = false;
        m_skill1Pressed = false;
        m_skill2Pressed = false;
        m_skill3Pressed = false;
        m_skill4Pressed = false;
        update();
    });
    m_timer.start(16);
}

void GameWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QFont baseFont("Microsoft YaHei");
    baseFont.setStyleHint(QFont::SansSerif);
    painter.setFont(baseFont);
    painter.fillRect(rect(), QColor(12, 14, 20));

    if (m_gameManager.state() == GameState::MainMenu) {
        drawMainMenu(painter);
        return;
    }

    drawGame(painter);
    if (m_gameManager.state() == GameState::Paused) {
        drawPaused(painter);
    } else if (m_gameManager.state() == GameState::StageClear) {
        drawStageClear(painter);
    } else if (m_gameManager.state() == GameState::GameOver) {
        drawGameOver(painter);
    } else if (m_gameManager.state() == GameState::Victory) {
        drawVictory(painter);
    }
}

void GameWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_gameManager.state() == GameState::MainMenu) {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            m_gameManager.startGame();
            update();
            return;
        }
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_gameManager.state() == GameState::StageClear) {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            m_gameManager.continueAfterStageClear();
            update();
            return;
        }
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_gameManager.state() == GameState::Paused) {
        if (event->key() == Qt::Key_P) {
            m_gameManager.togglePause();
            update();
            return;
        }
        if (event->key() == Qt::Key_M) {
            m_gameManager.returnToMainMenu();
            update();
            return;
        }
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_gameManager.state() == GameState::GameOver) {
        if (event->key() == Qt::Key_R) {
            m_moveLeft = m_moveRight = m_moveDown = false;
            m_jumpPressed = m_attackPressed = m_skill1Pressed = m_skill2Pressed = m_skill3Pressed = m_skill4Pressed = false;
            m_jumpHeld = m_jumpReleased = false;
            m_gameManager.retryCurrentStage();
            update();
            return;
        }
        if (event->key() == Qt::Key_M) {
            m_gameManager.returnToMainMenu();
            update();
            return;
        }
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_gameManager.state() == GameState::Victory) {
        if (event->key() == Qt::Key_R) {
            m_gameManager.startGame();
            update();
            return;
        }
        if (event->key() == Qt::Key_M) {
            m_gameManager.returnToMainMenu();
            update();
            return;
        }
        QWidget::keyPressEvent(event);
        return;
    }

    switch (event->key()) {
    case Qt::Key_A:
    case Qt::Key_Left:
        m_moveLeft = true;
        break;
    case Qt::Key_D:
    case Qt::Key_Right:
        m_moveRight = true;
        break;
    case Qt::Key_S:
    case Qt::Key_Down:
        m_moveDown = true;
        break;
    case Qt::Key_W:
    case Qt::Key_Space:
        m_jumpPressed = true;
        m_jumpHeld = true;
        break;
    case Qt::Key_J:
        m_attackPressed = true;
        break;
    case Qt::Key_K:
        m_skill1Pressed = true;
        break;
    case Qt::Key_L:
        m_skill2Pressed = true;
        break;
    case Qt::Key_U:
        m_skill3Pressed = true;
        break;
    case Qt::Key_I:
        m_skill4Pressed = true;
        break;
    case Qt::Key_P:
        m_gameManager.togglePause();
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
}

void GameWidget::keyReleaseEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        QWidget::keyReleaseEvent(event);
        return;
    }

    switch (event->key()) {
    case Qt::Key_A:
    case Qt::Key_Left:
        m_moveLeft = false;
        break;
    case Qt::Key_D:
    case Qt::Key_Right:
        m_moveRight = false;
        break;
    case Qt::Key_S:
    case Qt::Key_Down:
        m_moveDown = false;
        break;
    case Qt::Key_W:
    case Qt::Key_Space:
        m_jumpHeld = false;
        m_jumpReleased = true;
        break;
    default:
        QWidget::keyReleaseEvent(event);
        return;
    }
}

QPointF GameWidget::toScreen(const QPointF &world) const
{
    return QPointF(world.x() - m_gameManager.cameraX(), world.y());
}

QRectF GameWidget::toScreen(const QRectF &world) const
{
    return QRectF(world.x() - m_gameManager.cameraX(), world.y(), world.width(), world.height());
}

void GameWidget::drawMainMenu(QPainter &painter) const
{
    QLinearGradient gradient(0, 0, 0, height());
    gradient.setColorAt(0.0, QColor(18, 22, 34));
    gradient.setColorAt(1.0, QColor(6, 8, 12));
    painter.fillRect(rect(), gradient);

    QFont title = painter.font();
    title.setPointSize(36);
    title.setBold(true);
    painter.setFont(title);
    painter.setPen(QColor(238, 233, 220));
    painter.drawText(QRect(0, height() / 5, width(), 76), Qt::AlignCenter, "Fantasy Journey");

    QFont prompt = painter.font();
    prompt.setPointSize(17);
    prompt.setBold(true);
    painter.setFont(prompt);
    painter.setPen(QColor(226, 184, 88));
    painter.drawText(QRect(0, height() / 2 - 44, width(), 40), Qt::AlignCenter, "按 Enter 开始游戏");

    QFont help = painter.font();
    help.setPointSize(12);
    help.setBold(false);
    painter.setFont(help);
    painter.setPen(QColor(214, 220, 229));
    painter.drawText(QRect(0, height() / 2 + 8, width(), 260),
                     Qt::AlignCenter,
                     "操作说明：\nA / D：左右移动\nS / 下方向：下穿平台\nW / 空格：跳跃 / 二段跳\nJ：三段普通攻击\nK：技能斩击\nL：突进 / 闪避\nU：星陨裂隙\nI：火凤符\nP：暂停");
}

void GameWidget::drawGame(QPainter &painter) const
{
    const float shake = m_gameManager.screenShakeTimer() > 0.0f ? m_gameManager.screenShakeIntensity() : 0.0f;
    const QPointF shakeOffset(std::sin(m_renderTime * 91.0f) * shake,
                              std::cos(m_renderTime * 73.0f) * shake * 0.55f);
    painter.save();
    painter.translate(shakeOffset);
    drawBackground(painter);
    drawPlatforms(painter);
    drawWaveLocks(painter);
    drawPortal(painter);
    drawEffects(painter, 0);
    drawPickups(painter);
    drawHazards(painter);
    drawTelegraphs(painter);
    drawProjectiles(painter);
    drawMonsters(painter);
    drawPlayer(painter);
    drawEffects(painter, 1);
    drawFloatingTexts(painter);
    painter.restore();
    drawScreenFlash(painter);
    drawCenterMessage(painter);
    drawUI(painter);
}

void GameWidget::drawBackground(QPainter &painter) const
{
    const StageInfo &stage = m_gameManager.stage();
    QLinearGradient sky(0, 0, 0, height());
    sky.setColorAt(0.0, stage.skyTop);
    sky.setColorAt(0.58, QColor((stage.skyTop.red() + stage.skyBottom.red()) / 2,
                                (stage.skyTop.green() + stage.skyBottom.green()) / 2,
                                (stage.skyTop.blue() + stage.skyBottom.blue()) / 2));
    sky.setColorAt(1.0, stage.skyBottom);
    painter.fillRect(rect(), sky);

    const float cam = m_gameManager.cameraX();
    const QPixmap &farAsset = stageFarAsset();
    const QPixmap &midAsset = stageMidAsset();
    if (!farAsset.isNull()) {
        painter.save();
        painter.setOpacity(0.72);
        drawTiledPixmap(painter, farAsset, QRectF(0, 96, width(), 360), cam * 0.20f);
        painter.restore();
    }
    if (!midAsset.isNull()) {
        painter.save();
        painter.setOpacity(0.78);
        drawTiledPixmap(painter, midAsset, QRectF(0, 245, width(), 320), cam * 0.50f);
        painter.restore();
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(stage.stageIndex == 1 ? QColor(24, 50, 42, 170)
                                           : (stage.stageIndex == 2 ? QColor(38, 42, 80, 180)
                                                                    : QColor(45, 25, 36, 190)));
    QPolygonF farMountains;
    farMountains << QPointF(-100 - cam * 0.18, 410) << QPointF(180 - cam * 0.18, 250)
                 << QPointF(460 - cam * 0.18, 410) << QPointF(760 - cam * 0.18, 230)
                 << QPointF(1100 - cam * 0.18, 410) << QPointF(width() + 120, 410)
                 << QPointF(width() + 120, height()) << QPointF(-100, height());
    painter.drawPolygon(farMountains);

    if (stage.stageIndex == 1) {
        painter.setPen(QPen(QColor(18, 44, 34, 170), 8));
        for (int x = -80; x < width() + 180; x += 135) {
            const float sx = x - std::fmod(cam * 0.22f, 135.0f);
            painter.drawLine(QPointF(sx, 430), QPointF(sx + 16, 318));
            painter.drawLine(QPointF(sx + 16, 350), QPointF(sx - 22, 388));
            painter.drawLine(QPointF(sx + 16, 360), QPointF(sx + 54, 396));
        }
    } else if (stage.stageIndex == 3) {
        painter.setBrush(QColor(28, 20, 30, 180));
        painter.setPen(Qt::NoPen);
        for (int x = -120; x < width() + 200; x += 260) {
            const float sx = x - std::fmod(cam * 0.2f, 260.0f);
            painter.drawRect(QRectF(sx, 308, 90, 138));
            painter.drawPolygon(QPolygonF{QPointF(sx - 10, 308), QPointF(sx + 45, 256), QPointF(sx + 100, 308)});
            painter.drawRect(QRectF(sx + 118, 342, 54, 104));
        }
    }

    painter.setBrush(stage.stageIndex == 1 ? QColor(32, 62, 44, 200)
                                           : (stage.stageIndex == 2 ? QColor(48, 52, 96, 210)
                                                                    : QColor(58, 36, 46, 220)));
    QPolygonF nearRocks;
    nearRocks << QPointF(-120 - cam * 0.35, 500) << QPointF(160 - cam * 0.35, 340)
              << QPointF(400 - cam * 0.35, 500) << QPointF(720 - cam * 0.35, 330)
              << QPointF(1060 - cam * 0.35, 500) << QPointF(width() + 160, 500)
              << QPointF(width() + 160, height()) << QPointF(-120, height());
    painter.drawPolygon(nearRocks);

    if (stage.stageIndex == 2) {
        painter.setBrush(QColor(106, 164, 220, 120));
        painter.setPen(QPen(QColor(150, 210, 245, 130), 2));
        for (int x = -120; x < width() + 240; x += 220) {
            const float sx = x - std::fmod(cam * 0.5f, 220.0f);
            painter.drawPolygon(QPolygonF{QPointF(sx, 560), QPointF(sx + 34, 455), QPointF(sx + 68, 560)});
        }
    } else if (stage.stageIndex == 3) {
        painter.setPen(QPen(QColor(156, 54, 66, 120), 2));
        for (int x = -60; x < width() + 120; x += 180) {
            const float sx = x - std::fmod(cam * 0.35f, 180.0f);
            painter.drawLine(QPointF(sx, 590), QPointF(sx + 80, 520));
        }
    }
}

void GameWidget::drawPlatforms(QPainter &painter) const
{
    for (const Platform &platform : m_gameManager.platforms()) {
        const QRectF r = toScreen(platform.rect);
        if (r.right() < -80 || r.left() > width() + 80) {
            continue;
        }
        const QPixmap &groundAsset = stageGroundAsset();
        if (!groundAsset.isNull()) {
            drawTiledPixmap(painter, groundAsset, r, platform.rect.left() - m_gameManager.cameraX());
            painter.fillRect(r, QColor(0, 0, 0, 44));
        } else {
            painter.fillRect(r, m_gameManager.stage().platformBody);
        }
        painter.fillRect(QRectF(r.left(), r.top(), r.width(), 8), m_gameManager.stage().platformTop);
        painter.fillRect(QRectF(r.left(), r.bottom() - 8, r.width(), 8), QColor(34, 29, 28));
        painter.setPen(QPen(QColor(76, 68, 60), 2));
        for (int x = int(r.left()) + 34; x < r.right(); x += 90) {
            painter.drawLine(QPointF(x, r.top() + 12), QPointF(x + 34, r.top() + 18));
        }
    }
}

void GameWidget::drawWaveLocks(QPainter &painter) const
{
    for (const WaveZone &zone : m_gameManager.waveZones()) {
        if (!zone.locked) {
            continue;
        }
        const float left = zone.area.left() - m_gameManager.cameraX();
        const float right = zone.area.right() - m_gameManager.cameraX();
        QLinearGradient barrierGradient(0, 80, 0, 620);
        barrierGradient.setColorAt(0.0, QColor(120, 190, 255, 30));
        barrierGradient.setColorAt(0.5, QColor(110, 175, 255, 150));
        barrierGradient.setColorAt(1.0, QColor(120, 190, 255, 30));
        painter.setPen(QPen(QBrush(barrierGradient), 8));
        painter.drawLine(QPointF(left, 80), QPointF(left, 620));
        painter.drawLine(QPointF(right, 80), QPointF(right, 620));
        painter.setPen(QColor(190, 225, 255));
        painter.drawText(QRectF(left, 104, right - left, 28), Qt::AlignCenter, "首领结界");
    }
}

void GameWidget::drawPortal(QPainter &painter) const
{
    if (!m_gameManager.portalOpen()) {
        return;
    }
    const QRectF portal = toScreen(m_gameManager.portalRect());
    const float pulse = 0.5f + 0.5f * std::sin(m_renderTime * 5.4f);
    QRadialGradient glow(portal.center(), portal.width() * (1.1 + pulse * 0.25));
    glow.setColorAt(0.0, QColor(108, 210, 255, 210));
    glow.setColorAt(1.0, QColor(80, 60, 190, 20));
    painter.setBrush(glow);
    painter.setPen(QPen(QColor(148, 228, 255, 190 + int(pulse * 50)), 3));
    painter.drawEllipse(portal.adjusted(-pulse * 5, -pulse * 8, pulse * 5, pulse * 8));
    if (!m_assets.portal.isNull()) {
        painter.save();
        painter.setOpacity(0.88);
        painter.drawPixmap(portal.adjusted(-18, -24, 18, 24), m_assets.portal, m_assets.portal.rect());
        painter.restore();
    }
    painter.setPen(QPen(QColor(255, 255, 255, 160), 2));
    painter.drawArc(portal.adjusted(14, 8, -14, -8), int((m_renderTime * 80.0f)) * 16, 260 * 16);
    painter.setPen(QPen(QColor(118, 110, 255, 150), 4));
    painter.drawArc(portal.adjusted(22, 16, -22, -16), int((-m_renderTime * 110.0f)) * 16, 220 * 16);
}

void GameWidget::drawPickups(QPainter &painter) const
{
    painter.setPen(Qt::NoPen);
    for (const Pickup &pickup : m_gameManager.pickups()) {
        if (pickup.collected) {
            continue;
        }
        const QPointF center = toScreen(pickup.position + QPointF(0, std::sin(pickup.floatTimer * 5.0f) * 5.0f));
        QColor color = QColor(230, 74, 88);
        if (pickup.type == PickupType::MpOrb || pickup.type == PickupType::BigMpOrb) {
            color = QColor(74, 142, 235);
        } else if (pickup.type == PickupType::Coin) {
            color = QColor(235, 198, 74);
        }
        QRadialGradient glow(center, 22);
        glow.setColorAt(0.0, QColor(255, 255, 255, 230));
        glow.setColorAt(0.35, color);
        glow.setColorAt(1.0, QColor(color.red(), color.green(), color.blue(), 20));
        painter.setBrush(glow);
        painter.drawEllipse(center, 18, 18);
    }
}

void GameWidget::drawHazards(QPainter &painter) const
{
    painter.save();
    for (const EnvironmentalHazard &hazard : m_gameManager.hazards()) {
        const float cycle = hazard.warningTime + hazard.activeTime + hazard.cooldownTime;
        const float t = std::fmod(hazard.timer, cycle);
        const bool warning = t < hazard.warningTime;
        const bool active = t >= hazard.warningTime && t < hazard.warningTime + hazard.activeTime;
        if (!warning && !active) {
            continue;
        }
        const QRectF r = toScreen(hazard.area);
        const float pulse = warning ? (0.45f + 0.55f * std::sin(m_renderTime * 12.0f)) : 1.0f;
        if (hazard.type == HazardType::IceSpike) {
            painter.setPen(QPen(QColor(160, 225, 255, active ? 220 : 140), active ? 3 : 2, warning ? Qt::DashLine : Qt::SolidLine));
            painter.setBrush(QColor(90, 185, 255, active ? 115 : int(42 + pulse * 42)));
            painter.drawRoundedRect(r, 6, 6);
            if (active) {
                painter.setBrush(QColor(220, 250, 255, 210));
                painter.setPen(QPen(QColor(130, 220, 255, 230), 2));
                for (int i = 0; i < 3; ++i) {
                    const qreal x = r.left() + r.width() * (0.25 + i * 0.25);
                    painter.drawPolygon(QPolygonF{QPointF(x - 13, r.top()), QPointF(x + 13, r.top()), QPointF(x, r.bottom())});
                }
            }
        } else if (hazard.type == HazardType::FlameJet) {
            painter.setPen(QPen(QColor(255, 150, 64, active ? 230 : 150), active ? 3 : 2, warning ? Qt::DashLine : Qt::SolidLine));
            painter.setBrush(QColor(255, 84, 32, active ? 125 : int(40 + pulse * 48)));
            painter.drawRoundedRect(r, 8, 8);
            if (active) {
                QLinearGradient flame(r.center().x(), r.bottom(), r.center().x(), r.top());
                flame.setColorAt(0.0, QColor(255, 230, 120, 230));
                flame.setColorAt(0.55, QColor(255, 84, 28, 185));
                flame.setColorAt(1.0, QColor(180, 28, 18, 30));
                painter.setBrush(flame);
                painter.setPen(Qt::NoPen);
                QPainterPath path;
                path.moveTo(r.left(), r.bottom());
                for (int i = 0; i <= 6; ++i) {
                    const qreal x = r.left() + r.width() * i / 6.0;
                    const qreal y = r.top() + 12 + std::sin(m_renderTime * 16.0 + i) * 10;
                    path.lineTo(x, y);
                }
                path.lineTo(r.right(), r.bottom());
                path.closeSubpath();
                painter.drawPath(path);
            }
        } else {
            painter.setPen(QPen(QColor(220, 210, 180, active ? 230 : 150), active ? 3 : 2, warning ? Qt::DashLine : Qt::SolidLine));
            painter.setBrush(QColor(80, 74, 64, active ? 175 : int(62 + pulse * 42)));
            painter.drawRoundedRect(r, 5, 5);
            painter.setPen(QPen(QColor(235, 220, 180, active ? 230 : 145), 3));
            const QPointF c = r.center();
            const qreal jaw = active ? 8.0 : 18.0;
            painter.drawLine(QPointF(c.x() - 34, c.y() + 8), QPointF(c.x() - jaw, c.y() - 10));
            painter.drawLine(QPointF(c.x() + 34, c.y() + 8), QPointF(c.x() + jaw, c.y() - 10));
            painter.drawLine(QPointF(c.x() - 24, c.y() + 9), QPointF(c.x() - jaw * 0.55, c.y() - 6));
            painter.drawLine(QPointF(c.x() + 24, c.y() + 9), QPointF(c.x() + jaw * 0.55, c.y() - 6));
        }
    }
    painter.restore();
}

void GameWidget::drawTelegraphs(QPainter &painter) const
{
    painter.save();
    painter.setPen(Qt::NoPen);
    for (const Monster &monster : m_gameManager.monsters()) {
        if (!monster.alive || !monster.active) {
            continue;
        }
        const bool startup = monster.state == MonsterState::SkillStartup;
        const bool active = monster.state == MonsterState::SkillActive
                && !monster.currentSkill.hasProjectile
                && !monster.activeHitbox.isNull();
        if (!startup && !active) {
            continue;
        }
        QRectF r = toScreen(startup ? monster.warningRect : monster.activeHitbox);
        QColor color = monster.currentSkill.warningColor;
        if (!color.isValid()) {
            color = QColor(255, 80, 40, 110);
        }
        const int pulse = int(34.0f + 24.0f * std::sin(m_renderTime * (monster.isBoss ? 11.0f : 8.0f)));
        painter.setBrush(QColor(color.red(), color.green(), color.blue(), startup ? 86 + pulse : 128));
        painter.drawRoundedRect(r, 6, 6);
        painter.setPen(QPen(QColor(color.red(), color.green(), color.blue(), 210), active ? 4 : 3,
                            startup ? Qt::DashLine : Qt::SolidLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(r.adjusted(2, 2, -2, -2), 6, 6);
        if (monster.isBoss) {
            painter.setPen(QPen(QColor(255, 235, 210, 170), 2));
            painter.drawLine(r.topLeft(), r.bottomRight());
            painter.drawLine(r.topRight(), r.bottomLeft());
        }
        if (startup) {
            painter.setPen(QColor(255, 220, 190));
            painter.drawText(r.adjusted(0, -22, 0, 0), Qt::AlignHCenter | Qt::AlignTop, localizedSkillName(monster.currentSkill.name));
        }
        painter.setPen(Qt::NoPen);
    }
    painter.restore();
}

void GameWidget::drawProjectiles(QPainter &painter) const
{
    painter.save();
    for (const SkillProjectile &projectile : m_gameManager.skillProjectiles()) {
        if (!projectile.alive) {
            continue;
        }
        const QRectF r = toScreen(projectile.hitbox.translated(projectile.position));
        if (projectile.type.contains("Rune") || projectile.type.contains("Root")) {
            painter.setPen(QPen(QColor(220, 88, 255, 190), 3));
            painter.setBrush(QColor(150, 64, 210, 90));
            painter.drawEllipse(r);
            painter.drawLine(r.center() + QPointF(-r.width() * 0.35, 0), r.center() + QPointF(r.width() * 0.35, 0));
            painter.drawLine(r.center() + QPointF(0, -r.height() * 0.35), r.center() + QPointF(0, r.height() * 0.35));
        } else if (projectile.type.contains("Wave") || projectile.type.contains("Shockwave")) {
            painter.setPen(QPen(QColor(180, 225, 255, 210), 3));
            const QColor wave = m_gameManager.stage().stageIndex == 3 ? QColor(80, 35, 110, 145) : QColor(78, 140, 220, 120);
            painter.setBrush(wave);
            painter.drawRoundedRect(r, 8, 8);
            painter.drawLine(r.topLeft() + QPointF(8, 8), r.bottomRight() - QPointF(8, 8));
            painter.drawPolygon(QPolygonF{r.bottomLeft(), r.center() + QPointF(-8, -24), r.bottomRight()});
        } else {
            painter.setPen(QPen(QColor(255, 120, 80, 80), 7));
            const QPointF tail(projectile.velocity.x() > 0 ? -28 : 28, 0);
            painter.drawLine(r.center(), r.center() + tail);
            const bool acid = projectile.type.contains("Acid");
            const bool phoenix = projectile.type.contains("Phoenix");
            const bool inferno = projectile.type.contains("Inferno") || projectile.type.contains("Fire Bomb");
            QRadialGradient glow(r.center(), qMax(r.width(), r.height()));
            glow.setColorAt(0.0, phoenix ? QColor(255, 255, 230, 245) : QColor(255, 245, 180, 240));
            glow.setColorAt(0.5, acid ? QColor(122, 235, 76, 210) : (phoenix ? QColor(255, 170, 48, 225) : QColor(255, 116, 74, 210)));
            glow.setColorAt(1.0, acid ? QColor(70, 190, 45, 20) : (phoenix ? QColor(210, 40, 20, 20) : QColor(255, 80, 40, 20)));
            painter.setPen(QPen(QColor(255, 205, 120), 2));
            painter.setBrush(glow);
            painter.drawEllipse(r.adjusted(inferno ? -9 : -5, inferno ? -9 : -5, inferno ? 9 : 5, inferno ? 9 : 5));
            if (phoenix) {
                painter.setPen(QPen(QColor(255, 232, 140, 190), 3, Qt::SolidLine, Qt::RoundCap));
                const qreal dir = projectile.velocity.x() >= 0 ? 1.0 : -1.0;
                painter.drawLine(r.center(), r.center() + QPointF(-dir * 36, -18));
                painter.drawLine(r.center(), r.center() + QPointF(-dir * 36, 18));
            }
        }
    }
    painter.restore();
}

void GameWidget::drawPlayer(QPainter &painter) const
{
    const Player &player = m_gameManager.player();
    QPointF p = toScreen(player.position);
    const float dir = player.facingRight ? 1.0f : -1.0f;
    const float runCycle = std::sin(m_renderTime * 12.5f);
    const float runStep = std::cos(m_renderTime * 12.5f);
    float lean = 0.0f;
    float bob = 0.0f;
    if (player.state == PlayerState::Idle) {
        bob = std::sin(m_renderTime * 3.0f) * 2.0f;
    } else if (player.state == PlayerState::Run) {
        bob = std::abs(runCycle) * 2.8f;
        lean = dir * (4.5f + std::abs(runStep) * 1.2f);
    } else if (player.state == PlayerState::Jump) {
        lean = dir * 2.0f;
        bob = -3.0f;
    } else if (player.state == PlayerState::Fall) {
        lean = -dir * 2.0f;
        bob = 3.0f;
    } else if (player.state == PlayerState::Attack1 || player.state == PlayerState::Attack2) {
        lean = dir * 7.0f;
    } else if (player.state == PlayerState::Attack3
               || player.state == PlayerState::Skill1 || player.state == PlayerState::Skill3
               || player.state == PlayerState::Skill4) {
        lean = dir * 10.0f;
    } else if (player.state == PlayerState::Hurt) {
        lean = -dir * 9.0f;
    } else if (player.state == PlayerState::Dead) {
        lean = -dir * 16.0f;
        bob = 12.0f;
    }
    p += QPointF(lean, bob);
    const bool flash = player.invincibleTimer > 0.0f && int(player.invincibleTimer * 20.0f) % 2 == 0;
    const QColor body = player.state == PlayerState::Hurt ? QColor(220, 80, 80) : QColor(78, 142, 218);
    if (flash) {
        painter.setOpacity(0.45);
    }

    if (player.burnTimer > 0.0f || player.rootTimer > 0.0f || player.sealTimer > 0.0f) {
        painter.save();
        painter.setOpacity(0.85);
        QString statusText;
        QColor statusColor;
        if (player.burnTimer > 0.0f) {
            statusText = "灼烧";
            statusColor = QColor(255, 92, 34);
        } else if (player.rootTimer > 0.0f) {
            statusText = "缚足";
            statusColor = QColor(90, 210, 255);
        } else {
            statusText = "封脉";
            statusColor = QColor(190, 108, 255);
        }
        painter.setPen(QPen(statusColor, 3));
        painter.setBrush(QColor(statusColor.red(), statusColor.green(), statusColor.blue(), 40));
        painter.drawEllipse(QRectF(p.x() - 28, p.y() - 80, 56, 86));
        painter.setPen(statusColor.lighter(140));
        QFont sf = painter.font();
        sf.setPointSize(10);
        sf.setBold(true);
        painter.setFont(sf);
        painter.drawText(QRectF(p.x() - 38, p.y() - 112, 76, 22), Qt::AlignCenter, statusText);
        painter.restore();
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(42, 62, 120));
    QPolygonF cape;
    if (player.facingRight) {
        cape << p + QPointF(-10, -58) << p + QPointF(-40 - runCycle * 5, -27 + std::abs(runStep) * 2) << p + QPointF(-8, -18);
    } else {
        cape << p + QPointF(10, -58) << p + QPointF(40 + runCycle * 5, -27 + std::abs(runStep) * 2) << p + QPointF(8, -18);
    }
    painter.drawPolygon(cape);

    painter.setBrush(body);
    painter.drawRoundedRect(QRectF(p.x() - 14, p.y() - 58, 28, 42), 5, 5);
    painter.setBrush(QColor(104, 176, 246, 150));
    painter.drawRoundedRect(QRectF(p.x() - 10, p.y() - 54, 20, 10), 4, 4);
    painter.setBrush(QColor(235, 198, 94));
    painter.drawEllipse(QRectF(p.x() - 5, p.y() - 36, 10, 10));
    QPointF hipL = p + QPointF(-8, -18);
    QPointF hipR = p + QPointF(8, -18);
    QPointF kneeL = p + QPointF(-9 + dir * runCycle * 4, -8 + std::abs(runStep) * 2);
    QPointF kneeR = p + QPointF(9 - dir * runCycle * 4, -8 + std::abs(runCycle) * 2);
    QPointF footL = p + QPointF(-13 + dir * runStep * 7, 2);
    QPointF footR = p + QPointF(11 - dir * runStep * 7, 2);
    if (player.state != PlayerState::Run) {
        kneeL = p + QPointF(-9, -8);
        kneeR = p + QPointF(9, -8);
        footL = p + QPointF(-14, 2);
        footR = p + QPointF(10, 2);
    }
    painter.setPen(QPen(QColor(32, 46, 88), 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawLine(hipL, kneeL);
    painter.drawLine(kneeL, footL);
    painter.drawLine(hipR, kneeR);
    painter.drawLine(kneeR, footR);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(22, 27, 48));
    painter.drawRoundedRect(QRectF(footL.x() - 6, footL.y() - 4, 14, 7), 3, 3);
    painter.drawRoundedRect(QRectF(footR.x() - 6, footR.y() - 4, 14, 7), 3, 3);
    painter.setPen(QPen(QColor(60, 86, 150), 5, Qt::SolidLine, Qt::RoundCap));
    const QPointF shoulder = p + QPointF(0, -48);
    if (player.state == PlayerState::Run) {
        painter.drawLine(shoulder + QPointF(-8, 0), p + QPointF((-16 - runStep * 5) * dir, -35 + runCycle * 2));
        painter.drawLine(shoulder + QPointF(8, 0), p + QPointF((18 + runStep * 5) * dir, -36 - runCycle * 2));
    } else {
        painter.drawLine(shoulder + QPointF(-8, 0), p + QPointF(-18 * dir, -34));
        painter.drawLine(shoulder + QPointF(8, 0), p + QPointF(18 * dir, -34));
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(230, 205, 174));
    painter.drawEllipse(QRectF(p.x() - 12, p.y() - 80, 24, 24));
    painter.setBrush(QColor(45, 42, 55));
    painter.drawRect(QRectF(p.x() - 13, p.y() - 79, 26, 9));
    painter.setBrush(QColor(22, 24, 32));
    painter.drawEllipse(QRectF(p.x() + dir * 4 - 2, p.y() - 70, 4, 4));
    painter.setPen(QPen(QColor(226, 232, 238), 4));
    QPointF swordEnd = p + QPointF(42 * dir, -34);
    if (player.state == PlayerState::Attack1) {
        swordEnd = p + QPointF(56 * dir, -40);
    } else if (player.state == PlayerState::Attack2) {
        swordEnd = p + QPointF(68 * dir, -33);
    } else if (player.state == PlayerState::Attack3 || player.state == PlayerState::Skill1) {
        swordEnd = p + QPointF(76 * dir, -24);
    } else if (player.state == PlayerState::Skill2) {
        swordEnd = p + QPointF(60 * dir, -42);
    } else if (player.state == PlayerState::Skill3) {
        swordEnd = p + QPointF(96 * dir, -84);
        painter.setPen(QPen(QColor(182, 116, 255, 180), 10, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(p + QPointF(-20 * dir, -18), p + QPointF(68 * dir, -92));
        painter.setPen(QPen(QColor(248, 252, 255), 4, Qt::SolidLine, Qt::RoundCap));
    } else if (player.state == PlayerState::Skill4) {
        swordEnd = p + QPointF(88 * dir, -38);
        painter.setPen(QPen(QColor(255, 120, 54, 180), 9, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(p + QPointF(-10 * dir, -28), p + QPointF(74 * dir, -38));
        painter.setPen(QPen(QColor(255, 242, 210), 4, Qt::SolidLine, Qt::RoundCap));
    }
    painter.drawLine(p + QPointF(10 * dir, -45), swordEnd);
    painter.setOpacity(1.0);
}

void GameWidget::drawMonsters(QPainter &painter) const
{
    for (const Monster &monster : m_gameManager.monsters()) {
        if (!monster.alive || !monster.active) {
            continue;
        }
        const QPointF p = toScreen(monster.position);
        QColor color;
        QSizeF size;
        switch (monster.type) {
        case MonsterType::Slime: color = QColor(74, 172, 104); size = QSizeF(50, 32); break;
        case MonsterType::Goblin: color = QColor(170, 82, 62); size = QSizeF(42, 58); break;
        case MonsterType::Wolf: color = QColor(126, 132, 138); size = QSizeF(66, 42); break;
        case MonsterType::Mage: color = QColor(143, 82, 184); size = QSizeF(42, 62); break;
        case MonsterType::Boss: color = QColor(64, 58, 74); size = QSizeF(110, 128); break;
        }
        if (monster.state == MonsterState::Hurt) {
            color = QColor(230, 82, 82);
        } else if (monster.state == MonsterState::Stagger) {
            color = int(m_renderTime * 12.0f) % 2 == 0 ? QColor(218, 178, 82) : color.darker(135);
        } else if (monster.state == MonsterState::SkillStartup) {
            color = color.lighter(126);
        } else if (monster.state == MonsterState::SkillRecovery) {
            color = color.darker(118);
        } else if (monster.isBoss && monster.bossPhase == 2) {
            color = color.lighter(118);
        }
        painter.setPen(QPen(QColor(28, 24, 28), 2));
        painter.setBrush(color);
        QRectF bodyRect(p.x() - size.width() / 2, p.y() - size.height(), size.width(), size.height());
        if (monster.burnTimer > 0.0f || monster.rootTimer > 0.0f || monster.sealTimer > 0.0f) {
            QString statusText;
            QColor statusColor;
            if (monster.burnTimer > 0.0f) {
                statusText = "灼烧";
                statusColor = QColor(255, 92, 34);
            } else if (monster.rootTimer > 0.0f) {
                statusText = "缚足";
                statusColor = QColor(90, 210, 255);
            } else {
                statusText = "封脉";
                statusColor = QColor(190, 108, 255);
            }
            painter.setPen(QPen(statusColor, monster.isBoss ? 4 : 3));
            painter.setBrush(QColor(statusColor.red(), statusColor.green(), statusColor.blue(), 38));
            painter.drawEllipse(QRectF(p.x() - size.width() * 0.55, p.y() - size.height() - 10,
                                       size.width() * 1.1, size.height() + 20));
            painter.setPen(statusColor.lighter(145));
            const QFont previousFont = painter.font();
            QFont statusFont = previousFont;
            statusFont.setPointSize(monster.isBoss ? 11 : 9);
            statusFont.setBold(true);
            painter.setFont(statusFont);
            painter.drawText(QRectF(p.x() - 38, p.y() - size.height() - 34, 76, 20), Qt::AlignCenter, statusText);
            painter.setFont(previousFont);
            painter.setPen(QPen(QColor(28, 24, 28), 2));
            painter.setBrush(color);
        }
        if (monster.type == MonsterType::Slime && monster.state == MonsterState::SkillStartup) {
            bodyRect.adjust(3, 10, -3, 0);
        } else if (monster.type == MonsterType::Wolf && monster.state == MonsterState::SkillStartup) {
            bodyRect.translate(0, 8);
        } else if (monster.state == MonsterState::SkillRecovery) {
            bodyRect.translate(0, 4);
        }
        painter.drawRoundedRect(bodyRect, 8, 8);
        if (monster.type == MonsterType::Slime) {
            painter.setBrush(color.lighter(125));
            painter.drawEllipse(QRectF(bodyRect.left() + 8, bodyRect.top() + 6, bodyRect.width() * 0.36, bodyRect.height() * 0.38));
            painter.setBrush(QColor(20, 48, 34));
            painter.drawEllipse(QRectF(p.x() - 13, p.y() - 22, 5, 5));
            painter.drawEllipse(QRectF(p.x() + 8, p.y() - 22, 5, 5));
        } else if (monster.type == MonsterType::Goblin) {
            painter.setBrush(QColor(95, 45, 36));
            painter.drawPolygon(QPolygonF{bodyRect.topLeft() + QPointF(6, 10), bodyRect.topLeft() + QPointF(-12, 18), bodyRect.topLeft() + QPointF(8, 22)});
            painter.drawPolygon(QPolygonF{bodyRect.topRight() + QPointF(-6, 10), bodyRect.topRight() + QPointF(12, 18), bodyRect.topRight() + QPointF(-8, 22)});
            painter.setPen(QPen(QColor(220, 180, 110), 3));
            painter.drawLine(p + QPointF(monster.facingRight ? 10 : -10, -36),
                             p + QPointF(monster.facingRight ? 34 : -34, -18));
        } else if (monster.type == MonsterType::Wolf) {
            painter.setBrush(color.darker(130));
            painter.drawPolygon(QPolygonF{QPointF(bodyRect.left() + 8, bodyRect.top() + 8),
                                          QPointF(bodyRect.left() + 18, bodyRect.top() - 10),
                                          QPointF(bodyRect.left() + 26, bodyRect.top() + 10)});
            painter.drawPolygon(QPolygonF{QPointF(bodyRect.right() - 8, bodyRect.top() + 8),
                                          QPointF(bodyRect.right() - 18, bodyRect.top() - 10),
                                          QPointF(bodyRect.right() - 26, bodyRect.top() + 10)});
            painter.setBrush(QColor(62, 68, 75));
            painter.drawEllipse(QRectF(p.x() + (monster.facingRight ? 22 : -34), p.y() - 34, 24, 18));
        } else if (monster.type == MonsterType::Mage) {
            painter.setBrush(QColor(70, 42, 116));
            painter.drawPolygon(QPolygonF{QPointF(p.x() - 22, p.y() - 54), QPointF(p.x(), p.y() - 86), QPointF(p.x() + 22, p.y() - 54)});
            painter.setPen(QPen(QColor(190, 116, 255), 3));
            painter.drawLine(p + QPointF(monster.facingRight ? 12 : -12, -42),
                             p + QPointF(monster.facingRight ? 34 : -34, -74));
        }
        if (monster.type == MonsterType::Boss) {
            if (monster.bossPhase == 2) {
                painter.setPen(QPen(QColor(210, 70, 120, 150), 5));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(bodyRect.adjusted(-8, -8, 8, 8), 10, 10);
            }
            painter.setBrush(QColor(34, 31, 42));
            painter.drawPolygon(QPolygonF{p + QPointF(-35, -126), p + QPointF(-18, -160), p + QPointF(-4, -126)});
            painter.drawPolygon(QPolygonF{p + QPointF(35, -126), p + QPointF(18, -160), p + QPointF(4, -126)});
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(245, 230, 210));
        painter.drawEllipse(QRectF(p.x() + (monster.facingRight ? 8 : -16), p.y() - size.height() + 14, 8, 8));
        if (monster.type == MonsterType::Goblin && monster.state == MonsterState::SkillStartup) {
            painter.setPen(QPen(QColor(238, 206, 100), 3));
            painter.setBrush(QColor(218, 174, 72, 70));
            painter.drawEllipse(QRectF(p.x() + (monster.facingRight ? 12 : -38), p.y() - 54, 26, 36));
        }
        if (monster.type == MonsterType::Mage && monster.state == MonsterState::SkillStartup) {
            const QPointF orb = p + QPointF(monster.facingRight ? 28 : -28, -50);
            QRadialGradient castGlow(orb, 22);
            castGlow.setColorAt(0.0, QColor(255, 235, 255, 230));
            castGlow.setColorAt(1.0, QColor(170, 80, 255, 20));
            painter.setBrush(castGlow);
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(orb, 22, 22);
        }
        if (monster.state == MonsterState::Stagger) {
            painter.setPen(QPen(QColor(255, 236, 110), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QRectF(p.x() - 24, p.y() - size.height() - 22, 48, 14));
            painter.drawText(QRectF(p.x() - 24, p.y() - size.height() - 42, 56, 22), Qt::AlignCenter, "眩晕");
        } else if (monster.state == MonsterState::SkillRecovery) {
            painter.setPen(QPen(QColor(210, 200, 180), 2));
            painter.drawLine(p + QPointF(-18, -size.height() - 8), p + QPointF(18, -size.height() - 8));
            painter.drawText(QRectF(p.x() - 34, p.y() - size.height() - 34, 68, 20), Qt::AlignCenter, "破绽");
        }
    }
}

void GameWidget::drawEffects(QPainter &painter, int layer) const
{
    for (const Effect &effect : m_gameManager.effects()) {
        if (effect.layer != layer) {
            continue;
        }
        QRectF r = toScreen(effect.rect);
        if (!effect.facingRight) {
            r.moveLeft(effect.rect.left() - m_gameManager.cameraX());
        }
        const float maxLife = effect.maxLife > 0.0f ? effect.maxLife : qMax(effect.life, 0.001f);
        const float progress = qBound(0.0f, 1.0f - effect.life / maxLife, 1.0f);
        const float fade = qBound(0.0f, 1.0f - progress, 1.0f) * effect.alpha;
        painter.save();
        painter.setOpacity(fade);
        auto drawEffectPixmap = [&](const QPixmap &pixmap, const QRectF &target) {
            if (pixmap.isNull()) {
                return false;
            }
            painter.save();
            if (!effect.facingRight) {
                painter.translate(target.center().x(), target.center().y());
                painter.scale(-1.0, 1.0);
                painter.translate(-target.center().x(), -target.center().y());
            }
            painter.drawPixmap(target, pixmap, pixmap.rect());
            painter.restore();
            return true;
        };
        if (effect.type == "arc") {
            drawEffectPixmap(m_assets.magicSlash, r.adjusted(-110, -62, 86, 52));
        }
        if (effect.type == "enhancedArc" && drawEffectPixmap(m_assets.enhancedSlash, r.adjusted(-34, -24, 34, 24))) {
            painter.restore();
            continue;
        }
        if (effect.type == "starRift") {
            drawEffectPixmap(m_assets.starRift, r.adjusted(-42, -42, 42, 28));
        }
        if (effect.type == "meteor" && drawEffectPixmap(m_assets.meteor, r.adjusted(-36, -68, 36, 28))) {
            painter.restore();
            continue;
        }
        if (effect.type == "crystalBurst" && drawEffectPixmap(m_assets.crystalBurst, r.adjusted(-34, -42, 34, 12))) {
            painter.restore();
            continue;
        }
        if (effect.type == "rootSpike" && drawEffectPixmap(m_assets.rootSpike, r.adjusted(-34, -28, 34, 10))) {
            painter.restore();
            continue;
        }
        if (effect.type == "dash" && drawEffectPixmap(m_assets.dashTrail, r.adjusted(-10, 0, 10, 0))) {
            painter.restore();
            continue;
        }
        if ((effect.type == "hitSpark" || effect.type == "heavySpark" || effect.type == "counterSpark"
             || effect.type == "blueSpark" || effect.type == "enhancedSpark" || effect.type == "dashSpark")
                && drawEffectPixmap(m_assets.hitSpark, r.adjusted(-12, -12, 12, 12))) {
            painter.restore();
            continue;
        }
        if ((effect.type == "slash1" || effect.type == "slash2" || effect.type == "slash3")
                && drawEffectPixmap(m_assets.slash,
                                    effect.type == "slash3"
                                            ? r.adjusted(-30, -24, 30, 24)
                                            : r.adjusted(-10, -10, 10, 10))) {
            painter.restore();
            continue;
        }
        if (effect.type == "arc") {
            QLinearGradient blade(r.topLeft(), r.bottomRight());
            blade.setColorAt(0.0, QColor(80, 220, 255, 40));
            blade.setColorAt(0.45, QColor(125, 245, 255, 150));
            blade.setColorAt(1.0, QColor(255, 255, 255, 60));
            painter.setPen(Qt::NoPen);
            painter.setBrush(blade);
            QPainterPath sweep;
            const QRectF wide = r.adjusted(-38 - progress * 26, -28 - progress * 10,
                                           44 + progress * 36, 22 + progress * 10);
            sweep.moveTo(wide.center());
            sweep.arcTo(wide, effect.facingRight ? -62 : 118, effect.facingRight ? 124 : -124);
            sweep.lineTo(wide.center());
            painter.drawPath(sweep);
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(210, 250, 255, 230), 12 + progress * 4, Qt::SolidLine, Qt::RoundCap));
            painter.drawArc(wide.adjusted(8, 8, -8, -8),
                            effect.facingRight ? -58 * 16 : 58 * 16,
                            effect.facingRight ? 116 * 16 : -116 * 16);
            painter.setPen(QPen(QColor(56, 168, 255, 190), 5 + progress * 3, Qt::SolidLine, Qt::RoundCap));
            painter.setBrush(Qt::NoBrush);
            painter.drawArc(wide.adjusted(-progress * 18, -progress * 10, progress * 18, progress * 10),
                            effect.facingRight ? -55 * 16 : 55 * 16,
                            effect.facingRight ? 110 * 16 : -110 * 16);
        } else if (effect.type == "enhancedArc") {
            painter.setPen(QPen(QColor(120, 245, 255, 230), 14));
            painter.setBrush(Qt::NoBrush);
            painter.drawArc(r.adjusted(-28 - progress * 16, -14, 28 + progress * 16, 14),
                            effect.facingRight ? -58 * 16 : 58 * 16,
                            effect.facingRight ? 116 * 16 : -116 * 16);
            painter.setPen(QPen(QColor(255, 244, 154, 180), 5));
            painter.drawArc(r.adjusted(-34, -18, 34, 18), effect.facingRight ? -50 * 16 : 50 * 16, effect.facingRight ? 100 * 16 : -100 * 16);
        } else if (effect.type == "flameWave") {
            QLinearGradient fire(r.topLeft(), r.topRight());
            fire.setColorAt(0.0, QColor(255, 245, 180, 35));
            fire.setColorAt(0.35, QColor(255, 118, 42, 175));
            fire.setColorAt(1.0, QColor(150, 30, 12, 30));
            painter.setPen(Qt::NoPen);
            painter.setBrush(fire);
            QPainterPath flame;
            const qreal wave = std::sin(progress * 3.1415926f);
            flame.moveTo(r.left(), r.bottom() - 12);
            for (int i = 0; i <= 8; ++i) {
                const qreal x = r.left() + r.width() * i / 8.0;
                const qreal y = r.center().y() + std::sin(i * 1.7 + progress * 7.0) * (18 + wave * 18);
                flame.lineTo(x, y);
            }
            flame.lineTo(r.right(), r.bottom() - 6);
            flame.lineTo(r.left(), r.bottom() - 6);
            painter.drawPath(flame);
            painter.setPen(QPen(QColor(255, 232, 140, 210), 5 + wave * 4, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(r.left() + 12, r.center().y(), r.right() - 12, r.center().y() - 8 * wave);
            painter.setPen(QPen(QColor(255, 80, 30, 150), 3, Qt::SolidLine, Qt::RoundCap));
            for (int i = 0; i < 5; ++i) {
                const qreal x = r.left() + 35 + i * r.width() / 6.0;
                painter.drawLine(QPointF(x, r.bottom() - 8), QPointF(x + (effect.facingRight ? 26 : -26), r.top() + 16 + i * 7));
            }
        } else if (effect.type == "dash") {
            painter.fillRect(r.adjusted(progress * 12, 18, -progress * 12, -18), QColor(104, 192, 255, 95));
            painter.setPen(QPen(QColor(190, 230, 255, 160), 3));
            painter.drawLine(r.topLeft(), r.bottomRight());
        } else if (effect.type == "perfectDodge") {
            painter.setPen(QPen(QColor(210, 248, 255, 210), 5));
            painter.setBrush(QColor(95, 205, 255, 65));
            painter.drawEllipse(r.adjusted(-progress * 22, -progress * 22, progress * 22, progress * 22));
            painter.drawLine(r.center() + QPointF(-34, 0), r.center() + QPointF(34, 0));
        } else if (effect.type == "stagger") {
            painter.setPen(QPen(QColor(255, 226, 88, 190), 4));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(r);
            painter.drawText(r.adjusted(0, -18, 0, 0), Qt::AlignCenter, "破韧");
        } else if (effect.type == "hitSpark" || effect.type == "heavySpark" || effect.type == "counterSpark"
                   || effect.type == "blueSpark" || effect.type == "enhancedSpark" || effect.type == "dashSpark") {
            QColor c = QColor(255, 226, 120);
            if (effect.type == "blueSpark") {
                c = QColor(95, 210, 255);
            } else if (effect.type == "enhancedSpark") {
                c = QColor(170, 255, 235);
            } else if (effect.type == "heavySpark" || effect.type == "counterSpark") {
                c = QColor(255, 190, 80);
            }
            const float len = effect.type == "heavySpark" || effect.type == "enhancedSpark" ? 42.0f : 28.0f;
            painter.setPen(QPen(c, effect.type == "enhancedSpark" ? 5 : 3));
            for (int i = 0; i < 6; ++i) {
                const float a = (i * 60.0f + progress * 45.0f) * 3.1415926f / 180.0f;
                painter.drawLine(r.center(), r.center() + QPointF(std::cos(a) * len * (1.0f - progress * 0.35f),
                                                                  std::sin(a) * len * (1.0f - progress * 0.35f)));
            }
        } else if (effect.type == "focusReady" || effect.type == "levelUp") {
            painter.setPen(QPen(effect.type == "levelUp" ? QColor(255, 218, 88, 210) : QColor(90, 245, 225, 210), 4));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(r.adjusted(-progress * 24, -progress * 24, progress * 24, progress * 24));
            painter.drawEllipse(r.adjusted(12 + progress * 6, 12 + progress * 6, -12 - progress * 6, -12 - progress * 6));
        } else if (effect.type == "phase2" || effect.type == "bossDefeat") {
            painter.setPen(QPen(effect.type == "phase2" ? QColor(220, 70, 130, 210) : QColor(255, 230, 160, 220), 5));
            painter.setBrush(QColor(180, 60, 120, effect.type == "phase2" ? 35 : 55));
            painter.drawRoundedRect(r.adjusted(-progress * 24, -progress * 24, progress * 24, progress * 24), 12, 12);
        } else if (effect.type == "starRift") {
            QLinearGradient rift(r.topLeft(), r.bottomRight());
            rift.setColorAt(0.0, QColor(80, 210, 255, 35));
            rift.setColorAt(0.45, QColor(180, 90, 255, 120));
            rift.setColorAt(1.0, QColor(255, 245, 255, 35));
            painter.setPen(QPen(QColor(220, 190, 255, 210), 5, Qt::SolidLine, Qt::RoundCap));
            painter.setBrush(rift);
            QPainterPath crack;
            const qreal x0 = effect.facingRight ? r.left() + r.width() * 0.12 : r.right() - r.width() * 0.12;
            crack.moveTo(x0, r.bottom());
            crack.cubicTo(x0 + (effect.facingRight ? 70 : -70), r.center().y() + 48,
                          x0 + (effect.facingRight ? 210 : -210), r.center().y() - 74,
                          x0 + (effect.facingRight ? 330 : -330), r.top() + 30);
            painter.drawPath(crack);
            painter.setPen(QPen(QColor(118, 235, 255, 150), 10 + progress * 8, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(r.bottomLeft() + QPointF(16, -10), r.bottomRight() + QPointF(-16, -10));
            painter.setPen(QPen(QColor(255, 255, 255, 130), 2));
            for (int i = 0; i < 5; ++i) {
                const qreal x = r.left() + 42 + i * (r.width() - 84) / 4.0;
                painter.drawLine(QPointF(x, r.bottom()), QPointF(x + std::sin(progress * 5 + i) * 26, r.top() + 40 + i * 12));
            }
        } else if (effect.type == "riftColumn") {
            QLinearGradient column(r.center().x(), r.bottom(), r.center().x(), r.top());
            column.setColorAt(0.0, QColor(90, 220, 255, 45));
            column.setColorAt(0.35, QColor(174, 90, 255, 160));
            column.setColorAt(1.0, QColor(255, 255, 255, 18));
            painter.setPen(QPen(QColor(210, 185, 255, 190), 3));
            painter.setBrush(column);
            painter.drawRoundedRect(r.adjusted(progress * 8, progress * 18, -progress * 8, 0), 10, 10);
            painter.setPen(QPen(QColor(255, 245, 255, 140), 2));
            painter.drawLine(r.bottomLeft() + QPointF(8, -4), r.topRight() + QPointF(-8, 16));
            painter.drawLine(r.bottomRight() + QPointF(-8, -4), r.topLeft() + QPointF(8, 20));
        } else if (effect.type == "runeExplosion" || effect.type == "firePop"
                   || effect.type == "meteor" || effect.type == "crystalBurst"
                   || effect.type == "rootSpike") {
            painter.setPen(QPen(effect.type == "firePop" ? QColor(255, 130, 70, 210) : QColor(210, 90, 255, 210), 4));
            painter.setBrush(QColor(170, 70, 230, 50));
            painter.drawEllipse(r.adjusted(-progress * 12, -progress * 12, progress * 12, progress * 12));
        } else if (effect.type == "doubleJump") {
            painter.setPen(QPen(QColor(210, 238, 255, 170), 4));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(r.adjusted(-progress * 18, -progress * 8, progress * 18, progress * 8));
        } else if (effect.type == "land") {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(210, 190, 155, 90));
            painter.drawEllipse(r.adjusted(-progress * 18, 0, progress * 18, 0));
        } else {
            painter.setPen(QPen(QColor(245, 226, 132, 180), 7));
            painter.drawLine(r.topLeft(), r.bottomRight());
        }
        painter.restore();
    }
}

void GameWidget::drawFloatingTexts(QPainter &painter) const
{
    QFont font = painter.font();
    font.setPointSize(11);
    font.setBold(true);
    painter.setFont(font);
    for (const FloatingText &text : m_gameManager.floatingTexts()) {
        QColor color = QColor(255, 226, 132);
        const QString display = localizedFloatingText(text.text);
        if (display.contains("生命")) {
            color = QColor(116, 238, 132);
        } else if (display.contains("法力") || display.contains("闪避")) {
            color = QColor(142, 222, 255);
        } else if (display.contains("升级") || display.contains("金币") || display.contains("破韧")) {
            color = QColor(255, 218, 86);
        } else if (display.contains("灼烧")) {
            color = QColor(255, 112, 48);
        } else if (display.contains("缚足")) {
            color = QColor(112, 220, 255);
        } else if (display.contains("封脉")) {
            color = QColor(202, 132, 255);
        } else if (display.startsWith("-")) {
            color = QColor(244, 235, 205);
        }
        painter.setPen(color);
        painter.drawText(QRectF(toScreen(text.position), QSizeF(96, 24)), Qt::AlignCenter, display);
    }
}

void GameWidget::drawUI(QPainter &painter) const
{
    const Player &player = m_gameManager.player();
    const QRect panel(16, 14, 500, 118);
    painter.save();
    if (!m_assets.panel.isNull()) {
        painter.setOpacity(0.92);
        painter.drawPixmap(panel, m_assets.panel, m_assets.panel.rect());
    } else {
        painter.setPen(QPen(QColor(225, 220, 205, 110), 1));
        painter.setBrush(QColor(18, 20, 26, 205));
        painter.drawRoundedRect(panel, 6, 6);
    }
    painter.restore();

    QFont uiFont = painter.font();
    uiFont.setPointSize(9);
    painter.setFont(uiFont);
    painter.setPen(QColor(235, 238, 242));
    painter.drawText(QRect(panel.left() + 14, panel.top() + 8, panel.width() - 28, 20),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     m_gameManager.stage().stageName);

    const int labelX = panel.left() + 14;
    const int barX = panel.left() + 64;
    const int valueX = panel.left() + 230;
    const int barW = 156;
    auto drawLabeledBar = [&](int row, const QString &label, float ratio, const QColor &back,
                              const QColor &left, const QColor &right, const QString &value) {
        const int y = panel.top() + 34 + row * 18;
        painter.setPen(QColor(222, 226, 232));
        painter.drawText(QRect(labelX, y - 3, 46, 16), Qt::AlignLeft | Qt::AlignVCenter, label);
        drawBar(painter, QRect(barX, y, barW, 11), ratio, back, left, right);
        painter.setPen(QColor(226, 230, 236));
        painter.drawText(QRect(valueX, y - 4, 82, 18), Qt::AlignLeft | Qt::AlignVCenter, value);
    };
    drawLabeledBar(0, "生命", float(player.hp) / qMax(1, player.maxHp),
                   QColor(48, 28, 32), QColor(220, 70, 70), QColor(150, 32, 50),
                   QString("%1/%2").arg(player.hp).arg(player.maxHp));
    drawLabeledBar(1, "法力", float(player.mp) / qMax(1, player.maxMp),
                   QColor(28, 34, 58), QColor(72, 150, 238), QColor(58, 82, 188),
                   QString("%1/%2").arg(player.mp).arg(player.maxMp));
    drawLabeledBar(2, "经验", float(player.exp) / qMax(1, player.expToNextLevel),
                   QColor(42, 38, 26), QColor(226, 180, 78), QColor(166, 110, 42),
                   QString("%1/%2").arg(player.exp).arg(player.expToNextLevel));
    painter.setPen(QColor(222, 226, 232));
    painter.drawText(QRect(panel.left() + 322, panel.top() + 32, 160, 18),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QString("等级 %1   金币 %2").arg(player.level).arg(player.gold));
    painter.drawText(QRect(panel.left() + 322, panel.top() + 54, 160, 18),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QString("击杀 %1").arg(m_gameManager.kills()));
    painter.drawText(QRect(panel.left() + 322, panel.top() + 76, 160, 18),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QString("K Lv.%1  L Lv.%2  U裂隙")
                             .arg(player.level >= 2 ? 2 : 1)
                             .arg(player.level >= 3 ? 2 : 1));

    if (const Monster *boss = m_gameManager.boss()) {
        const QRect bossBack(width() / 2 - 210, 146, 420, 18);
        painter.fillRect(bossBack, QColor(48, 28, 36));
        QLinearGradient bossGrad(bossBack.topLeft(), bossBack.topRight());
        bossGrad.setColorAt(0.0, boss->bossPhase == 2 ? QColor(218, 70, 128) : QColor(190, 54, 92));
        bossGrad.setColorAt(1.0, boss->bossPhase == 2 ? QColor(130, 32, 150) : QColor(122, 36, 74));
        painter.fillRect(QRect(bossBack.left(), bossBack.top(), bossBack.width() * boss->hp / boss->maxHp, bossBack.height()), bossGrad);
        painter.setPen(QPen(QColor(255, 230, 230, boss->bossPhase == 2 ? 210 : 120), boss->bossPhase == 2 ? 3 : 1));
        painter.drawRect(bossBack);
        painter.setPen(QColor(240, 220, 230));
        painter.drawText(QRect(bossBack.left(), bossBack.top() - 22, bossBack.width(), 20),
                         Qt::AlignCenter,
                         boss->bossPhase == 2
                                 ? QString("%1 - 二阶段").arg(m_gameManager.stage().bossName)
                                 : m_gameManager.stage().bossName);
    }

    const int logWidth = qMin(390, qMax(260, width() - panel.right() - 48));
    const QRect logRect(width() - logWidth - 24, 18, logWidth, 88);
    painter.setPen(QPen(QColor(215, 225, 235, 75), 1));
    painter.setBrush(QColor(8, 10, 14, 118));
    painter.drawRoundedRect(logRect, 6, 6);
    QFont logFont = painter.font();
    logFont.setPointSize(9);
    painter.setFont(logFont);
    painter.setPen(QColor(198, 208, 218));
    int y = logRect.top() + 18;
    for (const QString &log : m_gameManager.battleLogs()) {
        painter.drawText(QRect(logRect.left() + 12, y, logRect.width() - 24, 18), Qt::AlignLeft | Qt::AlignVCenter, log);
        y += 20;
    }
}

void GameWidget::drawCenterMessage(QPainter &painter) const
{
    if (m_gameManager.centerMessageTimer() <= 0.0f || m_gameManager.centerMessage().isEmpty()) {
        return;
    }
    const float maxTime = qMax(0.001f, m_gameManager.centerMessageMaxTimer());
    const float alphaRatio = qBound(0.0f, m_gameManager.centerMessageTimer() / qMin(maxTime, 0.45f), 1.0f);
    const QRect box(width() / 2 - 230, 96, 460, 54);
    painter.save();
    painter.setOpacity(alphaRatio);
    painter.setPen(QPen(QColor(235, 224, 190, 150), 1));
    painter.setBrush(QColor(10, 12, 18, 138));
    painter.drawRoundedRect(box, 8, 8);
    QFont font = painter.font();
    font.setPointSize(15);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(QColor(245, 232, 190));
    painter.drawText(box.adjusted(16, 0, -16, 0), Qt::AlignCenter, m_gameManager.centerMessage());
    painter.restore();
}

void GameWidget::drawScreenFlash(QPainter &painter) const
{
    if (m_gameManager.screenFlashTimer() <= 0.0f) {
        return;
    }
    QColor color = m_gameManager.screenFlashColor();
    const int alpha = qBound(0, int(color.alpha() * qMin(1.0f, m_gameManager.screenFlashTimer() / 0.18f)), 160);
    color.setAlpha(alpha);
    painter.fillRect(rect(), color);
}

void GameWidget::drawStageClear(QPainter &painter) const
{
    painter.fillRect(rect(), QColor(0, 0, 0, 155));
    painter.setPen(QColor(230, 244, 255));
    QFont font = painter.font();
    font.setPointSize(26);
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 128, width(), 74), Qt::AlignCenter, QString("第 %1 关完成！").arg(m_gameManager.currentStageIndex()));
    font.setPointSize(14);
    font.setBold(false);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 42, width(), 120),
                     Qt::AlignCenter,
                     QString("当前等级：%1\n金币数量：%2\n\n按 Enter 进入下一关")
                             .arg(m_gameManager.player().level)
                             .arg(m_gameManager.gold()));
}

void GameWidget::drawPaused(QPainter &painter) const
{
    painter.fillRect(rect(), QColor(0, 0, 0, 145));
    painter.setPen(QColor(238, 238, 230));
    QFont font = painter.font();
    font.setPointSize(32);
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 90, width(), 60), Qt::AlignCenter, "游戏暂停");
    font.setPointSize(13);
    font.setBold(false);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 8, width(), 90), Qt::AlignCenter, "按 P 继续游戏\n按 M 返回主菜单");
}

void GameWidget::drawGameOver(QPainter &painter) const
{
    painter.fillRect(rect(), QColor(0, 0, 0, 175));
    painter.setPen(QColor(245, 226, 226));
    QFont font = painter.font();
    font.setPointSize(32);
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 118, width(), 60), Qt::AlignCenter, "游戏结束");
    font.setPointSize(13);
    font.setBold(false);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 44, width(), 160),
                     Qt::AlignCenter,
                     QString("当前关卡：第 %1 关\n当前等级：%2\n击杀数量：%3\n金币数量：%4\n\n按 R 重试当前关\n按 M 返回主菜单")
                             .arg(m_gameManager.currentStageIndex())
                             .arg(m_gameManager.player().level)
                             .arg(m_gameManager.kills())
                             .arg(m_gameManager.gold()));
}

void GameWidget::drawVictory(QPainter &painter) const
{
    painter.fillRect(rect(), QColor(0, 0, 0, 165));
    painter.setPen(QColor(222, 246, 255));
    QFont font = painter.font();
    font.setPointSize(31);
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 156, width(), 54), Qt::AlignCenter, "胜利！");
    font.setPointSize(14);
    font.setBold(false);
    painter.setFont(font);
    painter.drawText(QRect(0, height() / 2 - 88, width(), 230),
                     Qt::AlignCenter,
                     QString("你通关了全部关卡\n\n最终等级：%1\n击杀数量：%2\n金币数量：%3\n最终得分：%4\n\n按 R 重新开始\n按 M 返回主菜单")
                             .arg(m_gameManager.player().level)
                             .arg(m_gameManager.kills())
                             .arg(m_gameManager.gold())
                             .arg(m_gameManager.score()));
}
