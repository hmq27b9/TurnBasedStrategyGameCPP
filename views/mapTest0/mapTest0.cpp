//views/mapTest0/mapTest0.cpp
#include "views/mapTest0/mapTest0.hpp"
#include <cassert>
#include <cstring>

MapData mapTest0::makeMapData() {
    MapData d;
    d.id          = "mapTest0";
    d.displayName = "mapTest0";
    d.width  = 20;
    d.height = 14;

    // The outer 2 rows/columns are kept clear: they are the deployment zones
    // for every orientation. Road tiles at the river are the "bridges".
    const char* rows[14] = {
        "....................",
        "....................",
        "..WW..^^^....HH.WW..",
        "..WW..^^.....HH.WW..",
        "....S.......SS......",
        "..H..W......W..H....",
        "..~~~~~~~RR~~~~~~~..",
        "..~~~~~~~RR~~~~~~~..",
        "..H..W......W..H....",
        "....S.......SS......",
        "..WW..HH.....^^.WW..",
        "..WW..HH.....^^^WW..",
        "....................",
        "....................",
    };
    for (int y = 0; y < d.height; ++y) {
        assert((int)std::strlen(rows[y]) == d.width);
        for (int x = 0; x < d.width; ++x)
            if (rows[y][x] != '.')
                d.terrain.push_back({ x, y, rows[y][x] });
    }
    return d;
}
