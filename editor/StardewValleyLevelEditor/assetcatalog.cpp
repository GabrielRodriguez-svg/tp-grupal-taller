#include "assetcatalog.h"

namespace {
QList<PrefabDefinition> createCabinPrefabs() {
    QList<PrefabDefinition> prefabs;
    constexpr int prefabWidthTiles = 5;
    constexpr int prefabHeightTiles = 7;
    constexpr int columns = 3;
    constexpr int rows = 7;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            prefabs.append({QString("Cabin R%1 C%2").arg(row + 1).arg(column + 1),
                            column * prefabWidthTiles,
                            row * prefabHeightTiles,
                            prefabWidthTiles,
                            prefabHeightTiles,
                            {}});  // TODO: Add logicalTileIds for each prefab
        }
    }

    return prefabs;
}
}  // namespace

AssetCatalog::CategoryMap AssetCatalog::createDefault() {
    CategoryMap catalog;

    catalog.insert(
            "Ground",
            {// Row N°1
             SpritesheetRow{
                     {"Camino de Tierra", ":/DirtPath.png", "DIRT_PATH", {}},
                     {"Bordes del Suelo", ":/GroundBordered&Borders.png", "GROUND_BORDERED", {}}},

             // Row N°2
             SpritesheetRow{{"Suelo", ":/SimpleGround.png", "SIMPLE_GROUND", {}},
                            {"Esquinas del Suelo",
                             ":/GroundCornered&Corners.png",
                             "GROUND_CORNERS",
                             {}}}});

    catalog.insert("Vegetation", {});

    catalog.insert("Cavern", {});

    catalog.insert("Structures",
                   {// Row N°1
                    SpritesheetRow{{"Vallas", ":/Fences.png", "FENCES", {}}},

                    // Row N°2
                    SpritesheetRow{{"Cabins", ":/Cabins.png", "CABINS", createCabinPrefabs()}}});

    return catalog;
}
