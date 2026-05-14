#ifndef DUNGEONGENERATOR_H
#define DUNGEONGENERATOR_H

#include "dungeonmap.h"

#include <QPoint>
#include <QRect>
#include <QVector>

class DungeonGenerator
{
public:
    struct Result {
        DungeonMap map;
        QPoint playerStart;
        QPoint stairsPosition;
        QVector<QPoint> monsterPositions;
    };

    Result generate(int width, int height, int dungeonLevel) const;

private:
    void carveRoom(DungeonMap &map, const QRect &room) const;
    void carveHorizontal(DungeonMap &map, int x1, int x2, int y) const;
    void carveVertical(DungeonMap &map, int y1, int y2, int x) const;
    QPoint randomFloorInRoom(const QRect &room) const;
};

#endif // DUNGEONGENERATOR_H
