#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include "paint/canvas.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

TEST_CASE("Canvas validates dimensions and initializes background") {
    CHECK_THROWS_AS(toy::paint::Canvas(0, 10), std::invalid_argument);
    CHECK_THROWS_AS(toy::paint::Canvas(10, -5), std::invalid_argument);

    toy::paint::Canvas canvas(4, 3, toy::colors::white);
    CHECK(canvas.width() == 4);
    CHECK(canvas.height() == 3);
    CHECK(canvas.pixel(0, 0) == toy::colors::white);
    CHECK(canvas.pixel(3, 2) == toy::colors::white);
    CHECK_THROWS_AS(canvas.pixel(-1, 0), std::out_of_range);
    CHECK_THROWS_AS(canvas.pixel(4, 0), std::out_of_range);
    CHECK_THROWS_AS(canvas.pixel(0, 3), std::out_of_range);
}

TEST_CASE("Canvas fill_rect draws exact bounds and clips off-canvas coordinates") {
    toy::paint::Canvas canvas(6, 5, toy::colors::white);

    // Partially off the top-left corner: only [0, 2) x [0, 2) should be painted.
    canvas.fill_rect({-2.0f, -1.0f, 4.0f, 3.0f}, toy::colors::red);
    CHECK(canvas.pixel(0, 0) == toy::colors::red);
    CHECK(canvas.pixel(1, 1) == toy::colors::red);
    CHECK(canvas.pixel(2, 0) == toy::colors::white);
    CHECK(canvas.pixel(0, 2) == toy::colors::white);

    // Partially off the bottom-right corner: only [4, 6) x [3, 5) should be painted.
    canvas.fill_rect({4.0f, 3.0f, 10.0f, 10.0f}, toy::colors::blue);
    CHECK(canvas.pixel(4, 3) == toy::colors::blue);
    CHECK(canvas.pixel(5, 4) == toy::colors::blue);
    CHECK(canvas.pixel(3, 3) == toy::colors::white);

    // Completely off-canvas or empty rects should be safe no-ops.
    canvas.fill_rect({-10.0f, -10.0f, 5.0f, 5.0f}, toy::colors::black);
    canvas.fill_rect({100.0f, 100.0f, 10.0f, 10.0f}, toy::colors::black);
    canvas.fill_rect({2.0f, 2.0f, 0.0f, 3.0f}, toy::colors::black);
    canvas.fill_rect({2.0f, 2.0f, 2.0f, -1.0f}, toy::colors::black);
    canvas.fill_rect({std::numeric_limits<float>::quiet_NaN(), 0.0f, 2.0f, 2.0f}, toy::colors::black);
    CHECK(canvas.pixel(2, 2) == toy::colors::white);
}

TEST_CASE("Canvas fill_rect alpha blends semi-transparent colors") {
    toy::paint::Canvas canvas(2, 2, toy::Color{0, 0, 0, 255});
    canvas.fill_rect({0.0f, 0.0f, 1.0f, 1.0f}, toy::Color{255, 0, 0, 128});
    const toy::Color blended = canvas.pixel(0, 0);
    CHECK(blended.r >= 127);
    CHECK(blended.r <= 129);
    CHECK(blended.g == 0);
    CHECK(blended.b == 0);
    CHECK(blended.a == 255);
}

TEST_CASE("Canvas write_png outputs a valid PNG signature") {
    toy::paint::Canvas canvas(20, 10, toy::colors::white);
    canvas.fill_rect({2.0f, 2.0f, 10.0f, 6.0f}, toy::colors::navy);

    const fs::path out_path = fs::temp_directory_path() / "toybrowser_canvas_test.png";
    fs::remove(out_path);

    std::string err;
    REQUIRE(canvas.write_png(out_path, &err));
    CHECK(err.empty());
    REQUIRE(fs::exists(out_path));

    std::ifstream in(out_path, std::ios::binary);
    std::array<unsigned char, 8> header{};
    in.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(header.size()));
    CHECK(in.gcount() == 8);
    const std::array<unsigned char, 8> png_magic{0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    CHECK(header == png_magic);

    fs::remove(out_path);
}
