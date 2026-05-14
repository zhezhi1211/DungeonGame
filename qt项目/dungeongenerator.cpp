#include "dungeongenerator.h"

#include <QRandomGenerator>

DungeonGenerator::Result DungeonGenerator::generate(int width, int height, int dungeonLevel) const
{
    Result result;
    result.map = DungeonMap(width, height, DungeonMap::TileType::Wall);

    QVector<QRect> rooms;
    const int targetRoomCount = QRandomGenerator::global()->bounded(8, 13);
    int attempts = 0;

    while (rooms.size() < targetRoomCount && attempts < 180) {
        ++attempts;
        const int roomWidth = QRandomGenerator::global()->bounded(7, 14);
        const int roomHeight = QRandomGenerator::global()->bounded(5, 10);
        const int x = QRandomGenerator::global()->bounded(2, width - roomWidth - 2);
        const int y = QRandomGenerator::global()->bounded(2, height - roomHeight - 2);
        const QRect room(x, y, roomWidth, roomHeight);

        bool overlaps = false;
        for (const QRect &existing : rooms) {
            if (room.adjusted(-2, -2, 2, 2).intersects(existing)) {
                overlaps = true;
                break;
            }
        }

        if (!overlaps) {
            carveRoom(result.map, room);
            if (!rooms.isEmpty()) {
                const QPoint previousCenter = rooms.last().center();
                const QPoint currentCenter = room.center();
                if (QRandomGenerator::global()->bounded(2) == 0) {
                    carveHorizontal(result.map, previousCenter.x(), currentCenter.x(), previousCenter.y());
                    carveVertical(result.map, previousCenter.y(), currentCenter.y(), currentCenter.x());
                } else {
                    carveVertical(result.map, previousCenter.y(), currentCenter.y(), previousCenter.x());
                    carveHorizontal(result.map, previousCenter.x(), currentCenter.x(), currentCenter.y());
                }
            }
            rooms.append(room);
        }
    }

    if (rooms.isEmpty()) {
        const QRect fallbackRoom(4, 4, 10, 8);
        carveRoom(result.map, fallbackRoom);
        rooms.append(fallbackRoom);
    }

    result.playerStart = rooms.first().center();
    result.stairsPosition = rooms.last().center();
    result.map.setTile(result.stairsPosition, DungeonMap::TileType::Stairs);

    const int monsterCount = 3 + dungeonLevel;
    int monsterAttempts = 0;
    while (result.monsterPositions.size() < monsterCount && monsterAttempts < 300) {
        ++monsterAttempts;
        const int roomIndex = rooms.size() > 1
                ? QRandomGenerator::global()->bounded(1, rooms.size())
                : 0;
        const QPoint position = randomFloorInRoom(rooms[roomIndex]);
        if (!result.map.isWalkable(position)
                || result.map.isStairs(position)
                || position == result.playerStart
                || result.monsterPositions.contains(position)) {
            continue;
        }
        result.monsterPositions.append(position);
    }

    return result;
}

void DungeonGenerator::carveRoom(DungeonMap &map, const QRect &room) const
{
    for (int y = room.top(); y <= room.bottom(); ++y) {
        for (int x = room.left(); x <= room.right(); ++x) {
            map.setTile(QPoint(x, y), DungeonMap::TileType::Floor);
        }
    }
}

void DungeonGenerator::carveHorizontal(DungeonMap &map, int x1, int x2, int y) const
{
    const int start = qMin(x1, x2);
    const int end = qMax(x1, x2);
    for (int x = start; x <= end; ++x) {
        map.setTile(QPoint(x, y), DungeonMap::TileType::Floor);
    }
}

void DungeonGenerator::carveVertical(DungeonMap &map, int y1, int y2, int x) const
{
    const int start = qMin(y1, y2);
    const int end = qMax(y1, y2);
    for (int y = start; y <= end; ++y) {
        map.setTile(QPoint(x, y), DungeonMap::TileType::Floor);
    }
}

QPoint DungeonGenerator::randomFloorInRoom(const QRect &room) const
{
    const int x = QRandomGenerator::global()->bounded(room.left() + 1, room.right());
    const int y = QRandomGenerator::global()->bounded(room.top() + 1, room.bottom());
    return QPoint(x, y);
}
