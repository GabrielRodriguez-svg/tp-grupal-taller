#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

#include "../common/tile_codec.h"

// TODO: Add to CMAKE?
// Runnable with: g++ -std=c++17 -I. -Icommon -Ibuild/_deps/json-src/include test_tile_codec.cpp
// ../common/tile_codec.cpp ../common/loader/json_manager.cpp -o test_tile_codec Then:
// ./test_tile_codec

void test_known_ids(const TileCodec& codec) {
    // 1. EMPTY
    assert(codec.encode("EMPTY") == 0);
    assert(codec.decode_string(0) == "");
    assert(codec.decode(0).tileset == nullptr);

    // 2. First and last tile from "ground" (10x4 = 40 tiles -> IDs 1..40)
    assert(codec.encode("ground:0,0") == 1);
    assert(codec.encode("ground:9,3") == 40);

    // 3. Exact border with next tileset with "dirt_path" (8x8 = 64 tiles -> IDs 41..104)
    assert(codec.encode("dirt_path:0,0") == 41);
    assert(codec.encode("dirt_path:3,5") == 84);  // 41 + (5 * 8 + 3)
    assert(codec.encode("dirt_path:7,7") == 104);
}

void test_exhaustive_roundtrip(const TileCodec& codec) {
    uint32_t expected_id = 1;

    // All "ground" tiles (0..9, 0..3)
    for (uint32_t y = 0; y < 4; ++y) {
        for (uint32_t x = 0; x < 10; ++x) {
            std::string original = "ground:" + std::to_string(x) + "," + std::to_string(y);
            uint32_t id = codec.encode(original);

            assert(id == expected_id);
            assert(codec.decode_string(id) == original);
            ++expected_id;
        }
    }

    // Tiles "dirt_path" (0..7, 0..7)
    for (uint32_t y = 0; y < 8; ++y) {
        for (uint32_t x = 0; x < 8; ++x) {
            std::string original = "dirt_path:" + std::to_string(x) + "," + std::to_string(y);
            uint32_t id = codec.encode(original);

            assert(id == expected_id);
            assert(codec.decode_string(id) == original);
            ++expected_id;
        }
    }
}

void test_error_handling(const TileCodec& codec) {
    auto expect_throw = [](auto fn) {
        bool threw = false;
        try {
            fn();
        } catch (const std::exception&) {
            threw = true;
        }
        assert(threw);
    };

    expect_throw([&] { codec.encode("ground:10,0"); });       // X fuera de rango (max 9)
    expect_throw([&] { codec.encode("dirt_path:0,8"); });     // Y fuera de rango (max 7)
    expect_throw([&] { codec.encode("fake_tileset:0,0"); });  // Inexistent tileset
    expect_throw([&] { codec.encode("bad_format"); });        // No ':' nor ','
    expect_throw([&] { codec.encode(""); });                  // Empty references are invalid
    expect_throw([&] { codec.encode("ground:1,2junk"); });    // Trailing data is invalid
    expect_throw([&] { codec.decode(999999); });              // ID out of range
}

int main() {
    TileCodec codec;
    codec.load_from_json("../common/tilesets.json");

    test_known_ids(codec);
    test_exhaustive_roundtrip(codec);
    test_error_handling(codec);

    std::cout << "Todas las pruebas de TileCodec pasaron correctamente.\n";
    return 0;
}
