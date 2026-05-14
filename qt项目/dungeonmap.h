#ifndef DUNGEONMAP_H
#define DUNGEONMAP_H

#include <QPoint>
#include <QVector>

class DungeonMap
{
public:
    enum class TileType {
        Floor,
        Wall,
        Stairs
    };
    using Tile = TileType;

    DungeonMap();
    DungeonMap(int width, int height, TileType fillTile = TileType::Wall);

    int width() const;
    int height() const;
    void resize(int width, int height, TileType fillTile = TileType::Wall);
    void setTile(const QPoint &position, TileType tile);
    TileType tileAt(const QPoint &position) const;
    bool isInside(const QPoint &position) const;
    bool isWall(const QPoint &position) const;
    bool isStairs(const QPoint &position) const;
    bool isWalkable(const QPoint &position) const;

private:
    QVector<QVector<TileType>> m_tiles;
};

#endif // DUNGEONMAP_H
