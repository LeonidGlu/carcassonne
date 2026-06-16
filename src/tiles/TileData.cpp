#include "tiles/TileData.h"

namespace {
    constexpr TileType F = TileType::Field;
    constexpr TileType C = TileType::City;
    constexpr TileType R = TileType::Road;
    constexpr TileType M = TileType::Monastery;
    constexpr TileType X = TileType::Crossroad;
    constexpr TileType W = TileType::River;
}

const std::vector<TileData> RIVER_TILES = {
    {
        "RiverTile1",
        { W, F, F},
        { 1, 1, 1,
          1, 0, 0,
          1, 0, 2 }
    },

    {
        "RiverTile2",
        { C, R, W, F, F, F, F },
        { 3, 0, 4,
          2, 1, 2,
          5, 1, 6 }
    },

    {
        "RiverTile3",
        { W, R, M, F, F, F },
        { 3, 3, 3,
          0, 2, 0,
          4, 1, 5 }
    },

    {
        "RiverTile4",
        { W, R, F, F, F, F },
        { 2, 0, 3,
          0, 1, 1,
          4, 1, 5 }
    },

    {
        "RiverTile5",
        { W, C, F, F },
        { 2, 1, 1,
          0, 0, 1,
          3, 0, 1 }
    },

    {
        "RiverTile6", //2
        { W, F, F },
        { 1, 1, 1,
          0, 0, 0,
          2, 2, 2 }
    },

    {
        "RiverTile7",
        { W, C, C, F, F },
        { 3, 0, 4,
          1, 0, 2,
          3, 0, 4 }
    },

    {
        "RiverTile8",
        { W, R, R, X, F, F, F, F },
        { 4, 1, 5,
          0, 3, 0,
          6, 2, 7 }
    },

    {
        "StartRiver",
        { W, R, F, F, F },
        { 2, 1, 3,
          2, 1, 1,
          2, 0, 4 }
    },

    {
        "EndRiver",
        { W, M, F },
        { 2, 0, 2,
          2, 1, 2,
          2, 2, 2 }
    },
};

const std::vector<TileData> DEFAULT_TILES = {
    {
        "DefaultTile1", //9
        { R, F, F },
        { 1, 0, 2,
          0, 0, 2,
          2, 2, 2 }
    },

    {
        "DefaultTile2", //4
        { R, R, R, X, F, F, F },
        { 4, 0, 5,
          1, 3, 5,
          6, 2, 5 }
    },

    {
        "DefaultTile3", //8
        { R, F, F },
        { 1, 0, 2,
          1, 0, 2,
          1, 0, 2 }
    },

    {
        "DefaultTile4", //3
        { R, C, F, F },
        { 2, 0, 3,
          1, 1, 1,
          1, 1, 1 }
    },

    {
        "DefaultTile5", //3
        { R, R, R, X, F, F, F, C },
        { 4, 0, 5,
          1, 3, 7,
          6, 2, 5 }
    },

    {
        "DefaultTile6", //5
        { C, F },
        { 0, 1, 1,
          0, 1, 1,
          0, 1, 1 }
    },

    {
        "DefaultTile7",
        { R, R, R, R, X, F, F, F, F },
        { 5, 0, 6,
          1, 4, 2,
          7, 3, 8 }
    },

    {
        "DefaultTile8",
        { C },
        { 0, 0, 0,
          0, 0, 0,
          0, 0, 0 }
    },

    {
        "DefaultTile9", //2
        { C, C, F },
        { 2, 2, 0,
          2, 2, 0,
          1, 1, 1 }
    },

    {
        "DefaultTile10", //3
        { C, F, F },
        { 1, 0, 2,
          1, 0, 2,
          1, 0, 2 }
    },

    {
        "DefaultTile11", //6
        { C, F },
        { 0, 0, 0,
          1, 0, 0,
          1, 1, 0 }
    },

    {
        "DefaultTile12", //3
        { C, F },
        { 0, 0, 0,
          0, 0, 0,
          1, 1, 1 }
    },

    {
        "DefaultTile13", //5
        { C, R, F },
        { 2, 1, 1,
          0, 2, 1,
          0, 0, 2 }
    },

    {
        "DefaultTile14", //3
        { C, R, F },
        { 1, 1, 2,
          1, 2, 2,
          2, 0, 2 }
    },

    {
        "DefaultTile15", //4
        { F, M },
        { 0, 0, 0,
          0, 1, 0,
          0, 0, 0 }
    },

    {
        "DefaultTile16", //4
        { C, R, F, F },
        { 3, 1, 2,
          3, 1, 0,
          3, 1, 2 }
    },

    {
        "DefaultTile17", //3
        { C, R, F, F, F},
        { 2, 0, 3,
          1, 1, 3,
          4, 1, 3 }
    },

    {
        "DefaultTile18", //3
        { C, C, F },
        { 2, 2, 2,
          0, 2, 1,
          2, 2, 2 }
    },

    {
        "DefaultTile19", //2
        { F, M, R },
        { 0, 0, 0,
          0, 1, 0,
          0, 2, 0 }
    },

    //85

        
};