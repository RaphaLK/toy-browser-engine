#include "paint/canvas.hpp"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace {

struct CliOptions {
    bool show_help = false;
    bool demo = false;
    int width = 800;
    int height = 600;
    std::optional<std::filesystem::path> input_path;
    std::optional<std::filesystem::path> output_path;
    std::optional<std::string> dump_stage;
};

void print_usage(std::ostream& out) {
    out << "Usage:\n"
        << "  toybrowser <page.html> -o <page.png> [--width=800] [--height=600]\n"
        << "  toybrowser <page.html> --dump=tokens|dom|style|layout|display-list\n"
        << "  toybrowser --demo -o <demo.png> [--width=300] [--height=200]\n";
}

bool parse_positive_int(std::string_view text, int& out) {
    int parsed = 0;
    const auto* begin = text.data();
    const auto* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, parsed);
    if (ec != std::errc{} || ptr != end || parsed <= 0) {
        return false;
    }
    out = parsed;
    return true;
}

bool parse_args(int argc, char** argv, CliOptions& opts, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            opts.show_help = true;
            return true;
        }
        if (arg == "--demo") {
            opts.demo = true;
            continue;
        }
        if (arg == "-o") {
            if (i + 1 >= argc) {
                error = "Missing output path after -o";
                return false;
            }
            opts.output_path = argv[++i];
            continue;
        }
        if (arg.starts_with("--dump=")) {
            opts.dump_stage = std::string(arg.substr(7));
            continue;
        }
        if (arg.starts_with("--width=")) {
            if (!parse_positive_int(arg.substr(8), opts.width)) {
                error = "Invalid --width value: " + std::string(arg.substr(8));
                return false;
            }
            continue;
        }
        if (arg.starts_with("--height=")) {
            if (!parse_positive_int(arg.substr(9), opts.height)) {
                error = "Invalid --height value: " + std::string(arg.substr(9));
                return false;
            }
            continue;
        }
        if (arg.starts_with("-")) {
            error = "Unknown option: " + std::string(arg);
            return false;
        }
        if (opts.input_path.has_value()) {
            error = "Unexpected extra positional argument: " + std::string(arg);
            return false;
        }
        opts.input_path = std::filesystem::path(arg);
    }
    return true;
}

int run_demo(const CliOptions& opts) {
    if (!opts.output_path.has_value()) {
        std::cerr << "Error: --demo requires -o <output.png>\n";
        return 1;
    }

    toy::paint::Canvas canvas(opts.width, opts.height, toy::Color{238, 238, 238, 255});
    // Centered-style card + overlapping translucent accent + clipped edge bar.
    canvas.fill_rect({20.0f, 20.0f, 180.0f, 120.0f}, toy::Color{30, 64, 175, 255});
    canvas.fill_rect({140.0f, 60.0f, 110.0f, 100.0f}, toy::Color{220, 38, 38, 180});
    canvas.fill_rect({-20.0f, 10.0f, 50.0f, 30.0f}, toy::Color{16, 185, 129, 255});

    std::string err;
    if (!canvas.write_png(*opts.output_path, &err)) {
        std::cerr << "Error: " << err << '\n';
        return 1;
    }
    return 0;
}

bool read_file_text(const std::filesystem::path& path, std::string& out, std::string& err) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        err = "Could not open input file: " + path.string();
        return false;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad()) {
        err = "Error reading input file: " + path.string();
        return false;
    }
    out = buffer.str();
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    CliOptions opts;
    std::string error;
    if (!parse_args(argc, argv, opts, error)) {
        std::cerr << "Error: " << error << "\n\n";
        print_usage(std::cerr);
        return 1;
    }

    if (opts.show_help || argc == 1) {
        print_usage(std::cout);
        return 0;
    }

    if (opts.demo) {
        return run_demo(opts);
    }

    if (!opts.input_path.has_value()) {
        std::cerr << "Error: missing input HTML file.\n\n";
        print_usage(std::cerr);
        return 1;
    }

    std::string html;
    if (!read_file_text(*opts.input_path, html, error)) {
        std::cerr << "Error: " << error << '\n';
        return 1;
    }

    if (opts.dump_stage.has_value()) {
        std::cerr << "Stage '--dump=" << *opts.dump_stage
                  << "' is not implemented yet (planned in Milestones 2-6).\n";
        return 2;
    }

    std::cerr << "HTML rendering is not implemented yet (planned in Milestones 2-6). "
              << "Try --demo -o out.png for Milestone 1 PNG output.\n";
    return 2;
}
