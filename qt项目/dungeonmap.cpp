#include "dungeonmap.h"

DungeonMap::DungeonMap()
{
    resize(80, 60);
}

DungeonMap::DungeonMap(int width, int height, TileType fillTile)
{
    resize(width, height, fillTile);
}

int DungeonMap::width() const
{
    return m_tiles.isEmpty() ? 0 : m_tiles.first().size();
}

int DungeonMap::height() const
{
    return m_tiles.size();
}

void DungeonMap::resize(int width, int height, TileType fillTile)
{
    m_tiles.clear();
    m_tiles.reserve(height);
    for (int y = 0; y < height; ++y) {
        QVector<TileType> row;
        row.fill(fillTile, width);
        m_tiles.append(row);
    }
}

void DungeonMap::setTile(const QPoint &position, TileType tile)
{
    if (isInside(position)) {
        m_tiles[position.y()][position.x()] = tile;
    }
}

DungeonMap::TileType DungeonMap::tileAt(const QPoint &position) const
{
    if (!isInside(position)) {
        return TileType::Wall;
    }
    return m_tiles[position.y()][position.x()];
}

bool DungeonMap::isInside(const QPoint &position) const
{
    return position.y() >= 0 && position.y() < height()
            && position.x() >= 0 && position.x() < width();
}

bool DungeonMap::isWall(const QPoint &position) const
{
    return tileAt(position) == TileType::Wall;
}

bool DungeonMap::isStairs(const QPoint &position) const
{
    return tileAt(position) == TileType::Stairs;
}

bool DungeonMap::isWalkable(const QPoint &position) const
{
    return isInside(position) && !isWall(position);
}
