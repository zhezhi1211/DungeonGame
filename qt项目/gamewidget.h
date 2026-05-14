#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include "gamemanager.h"

#include <QPixmap>
#include <QTimer>
#include <QWidget>

class QPainter;

class GameWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GameWidget(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private:
    struct ArtAssets {
        QPixmap forestFar;
        QPixmap forestMid;
        QPixmap caveFar;
        QPixmap caveMid;
        QPixmap fortressFar;
        QPixmap fortressMid;
        QPixmap forestGround;
        QPixmap caveGround;
        QPixmap fortressGround;
        QPixmap panel;
        QPixmap frame;
        QPixmap barFrame;
        QPixmap slash;
        QPixmap magicSlash;
        QPixmap enhancedSlash;
        QPixmap dashTrail;
        QPixmap hitSpark;
        QPixmap portal;
        QPixmap starRift;
        QPixmap meteor;
        QPixmap crystalBurst;
        QPixmap rootSpike;
    };

    void loadAssets();
    QPixmap loadAsset(const QString &path) const;
    const QPixmap &stageFarAsset() const;
    const QPixmap &stageMidAsset() const;
    const QPixmap &stageGroundAsset() const;
    void drawTiledPixmap(QPainter &painter, const QPixmap &pixmap, const QRectF &target, float worldOffset = 0.0f) const;
    void drawBar(QPainter &painter, const QRect &rect, float ratio, const QColor &backColor, const QColor &leftColor, const QColor &rightColor) const;
    QPointF toScreen(const QPointF &world) const;
    QRectF toScreen(const QRectF &world) const;
    void drawMainMenu(QPainter &painter) const;
    void drawGame(QPainter &painter) const;
    void drawBackground(QPainter &painter) const;
    void drawPlatforms(QPainter &painter) const;
    void drawWaveLocks(QPainter &painter) const;
    void drawPortal(QPainter &painter) const;
    void drawPickups(QPainter &painter) const;
    void drawHazards(QPainter &painter) const;
    void drawTelegraphs(QPainter &painter) const;
    void drawProjectiles(QPainter &painter) const;
    void drawPlayer(QPainter &painter) const;
    void drawMonsters(QPainter &painter) const;
    void drawEffects(QPainter &painter, int layer) const;
    void drawFloatingTexts(QPainter &painter) const;
    void drawUI(QPainter &painter) const;
    void drawCenterMessage(QPainter &painter) const;
    void drawScreenFlash(QPainter &painter) const;
    void drawStageClear(QPainter &painter) const;
    void drawPaused(QPainter &painter) const;
    void drawGameOver(QPainter &painter) const;
    void drawVictory(QPainter &painter) const;

    GameManager m_gameManager;
    ArtAssets m_assets;
    QTimer m_timer;
    bool m_moveLeft = false;
    bool m_moveRight = false;
    bool m_moveDown = false;
    bool m_jumpPressed = false;
    bool m_jumpHeld = false;
    bool m_jumpReleased = false;
    bool m_attackPressed = false;
    bool m_skill1Pressed = false;
    bool m_skill2Pressed = false;
    bool m_skill3Pressed = false;
    bool m_skill4Pressed = false;
    float m_renderTime = 0.0f;
};

#endif // GAMEWIDGET_H
