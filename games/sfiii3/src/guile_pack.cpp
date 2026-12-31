// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Guile's user-local visual package manifest. Strict parsing and path checks keep a bad pack from reaching the native
// renderer. The package files themselves are made locally and never committed.
#include "guile_pack.h"

#include <charconv>
#include <fstream>
#include <map>
#include <system_error>
#include <utility>

namespace cps3recomp::guile {

namespace {

constexpr size_t kManifestMax = 1u << 20, kLineMax = 4096, kAnimationMax = 128, kFramesMax = 4096;
constexpr int kAnchorMax = 2048;
constexpr uint32_t kImageDimensionMax = 2048, kImagePixelMax = 4u << 20;

uint32_t BigEndian32(const uint8_t *bytes) {
    return (static_cast<uint32_t>(bytes[0]) << 24) | (static_cast<uint32_t>(bytes[1]) << 16) |
           (static_cast<uint32_t>(bytes[2]) << 8) | bytes[3];
}

bool PngDimensions(const std::filesystem::path &file, uint16_t &width, uint16_t &height, std::string &error) {
    uint8_t header[24] = {};
    std::ifstream input(file, std::ios::binary);
    if (!input.read(reinterpret_cast<char *>(header), sizeof(header)) ||
        std::string(reinterpret_cast<const char *>(header), 8) != "\x89PNG\r\n\x1a\n" || BigEndian32(header + 8) != 13 ||
        std::string(reinterpret_cast<const char *>(header + 12), 4) != "IHDR") {
        error = "image is not a PNG with an IHDR header: " + file.filename().string();
        return false;
    }
    const uint32_t w = BigEndian32(header + 16), h = BigEndian32(header + 20);
    if (!w || !h || w > kImageDimensionMax || h > kImageDimensionMax || static_cast<uint64_t>(w) * h > kImagePixelMax) {
        error = "PNG dimensions are outside the supported range: " + file.filename().string();
        return false;
    }
    width = static_cast<uint16_t>(w);
    height = static_cast<uint16_t>(h);
    return true;
}

std::string Trim(std::string text) {
    const size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::string Lower(std::string text) {
    for (char &c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return text;
}

bool Identifier(const std::string &text) {
    if (text.empty() || text.size() > 48) {
        return false;
    }
    for (char c : text) {
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) {
            return false;
        }
    }
    return true;
}

bool Integer(const std::string &text, int min, int max, int &value) {
    if (text.empty()) {
        return false;
    }
    int parsed = 0;
    const char *begin = text.data(), *end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed);
    if (result.ec != std::errc{} || result.ptr != end || parsed < min || parsed > max) {
        return false;
    }
    value = parsed;
    return true;
}

bool Boolean(const std::string &text, bool &value) {
    const std::string lowered = Lower(text);
    if (lowered == "true") {
        value = true;
        return true;
    }
    if (lowered == "false") {
        value = false;
        return true;
    }
    return false;
}

bool PackageFile(const std::filesystem::path &root, const std::string &text, std::filesystem::path &out, std::string &error) {
    const std::filesystem::path relative(std::u8string(text.begin(), text.end()));
    if (text.empty() || text.size() > 240 || relative.is_absolute() || relative.has_root_name()) {
        error = "package file path must be relative";
        return false;
    }
    std::error_code ec;
    const std::filesystem::path file = std::filesystem::canonical(root / relative, ec);
    if (ec || !std::filesystem::is_regular_file(file, ec) || ec) {
        error = "package file is missing or unreadable: " + text;
        return false;
    }
    const std::filesystem::path inside = file.lexically_relative(root);
    if (inside.empty() || inside.is_absolute() || *inside.begin() == "..") {
        error = "package file escapes its folder: " + text;
        return false;
    }
    const auto size = std::filesystem::file_size(file, ec);
    if (ec || size > (64u << 20)) {
        error = "package file is too large: " + text;
        return false;
    }
    out = file;
    return true;
}

bool FrameValue(const std::string &text, const std::filesystem::path &root, Frame &frame, std::string &error) {
    const size_t first = text.find('|'), second = first == std::string::npos ? first : text.find('|', first + 1),
                 third = second == std::string::npos ? second : text.find('|', second + 1),
                 fourth = third == std::string::npos ? third : text.find('|', third + 1);
    if (first == std::string::npos || second == std::string::npos || third == std::string::npos || fourth != std::string::npos) {
        error = "frame must be image|duration|anchor_x|anchor_y";
        return false;
    }
    const std::string path = Trim(text.substr(0, first));
    int duration = 0, x = 0, y = 0;
    if (!Integer(Trim(text.substr(first + 1, second - first - 1)), 1, 255, duration) ||
        !Integer(Trim(text.substr(second + 1, third - second - 1)), -kAnchorMax, kAnchorMax, x) ||
        !Integer(Trim(text.substr(third + 1)), -kAnchorMax, kAnchorMax, y)) {
        error = "frame duration or anchor is out of range";
        return false;
    }
    if (!PackageFile(root, path, frame.image, error)) {
        return false;
    }
    if (Lower(frame.image.extension().string()) != ".png") {
        error = "animation frames must be PNG files: " + path;
        return false;
    }
    if (!PngDimensions(frame.image, frame.width, frame.height, error)) {
        return false;
    }
    frame.duration = static_cast<uint16_t>(duration);
    frame.anchorX = static_cast<int16_t>(x);
    frame.anchorY = static_cast<int16_t>(y);
    return true;
}

} // namespace

bool LoadPack(const std::filesystem::path &folder, Pack &pack, std::string &error) {
    pack = {};
    error.clear();
    std::error_code ec;
    const std::filesystem::path root = std::filesystem::canonical(folder, ec);
    if (ec || !std::filesystem::is_directory(root, ec) || ec) {
        error = "character package folder is missing or unreadable";
        return false;
    }
    std::filesystem::path manifest;
    if (!PackageFile(root, "character.ini", manifest, error)) {
        return false;
    }
    const uintmax_t size = std::filesystem::file_size(manifest, ec);
    if (ec || size > kManifestMax) {
        error = "character.ini is missing or too large";
        return false;
    }
    std::ifstream input(manifest);
    if (!input) {
        error = "character.ini cannot be opened";
        return false;
    }

    struct Section {
        std::map<std::string, std::string> values;
        std::vector<std::string> frames;
    };
    std::map<std::string, Section> sections;
    std::string current, line;
    size_t lineNumber = 0;
    while (std::getline(input, line)) {
        lineNumber++;
        if (line.size() > kLineMax) {
            error = "character.ini line is too long at line " + std::to_string(lineNumber);
            return false;
        }
        line = Trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        if (line.front() == '[' && line.back() == ']') {
            current = Lower(Trim(line.substr(1, line.size() - 2)));
            if (current != "character" && current.rfind("animation.", 0) != 0) {
                error = "unknown section at line " + std::to_string(lineNumber);
                return false;
            }
            if (current.rfind("animation.", 0) == 0 && !Identifier(current.substr(10))) {
                error = "invalid animation id at line " + std::to_string(lineNumber);
                return false;
            }
            if (sections.count(current)) {
                error = "duplicate section at line " + std::to_string(lineNumber);
                return false;
            }
            sections.emplace(current, Section{});
            continue;
        }
        const size_t eq = line.find('=');
        if (current.empty() || eq == std::string::npos) {
            error = "expected section or key=value at line " + std::to_string(lineNumber);
            return false;
        }
        const std::string key = Lower(Trim(line.substr(0, eq))), value = Trim(line.substr(eq + 1));
        Section &section = sections[current];
        if (key.empty() || value.empty()) {
            error = "empty key or value at line " + std::to_string(lineNumber);
            return false;
        }
        if (current.rfind("animation.", 0) == 0 && key == "frame") {
            section.frames.push_back(value);
        } else if (key == "frame" || !section.values.emplace(key, value).second) {
            error = "duplicate or misplaced key at line " + std::to_string(lineNumber);
            return false;
        }
    }
    if (!input.eof()) {
        error = "character.ini could not be read completely";
        return false;
    }
    if (!sections.count("character")) {
        error = "character.ini has no [character] section";
        return false;
    }
    const Section &character = sections.at("character");
    if (character.values.size() != 5 || !character.values.count("format") || !character.values.count("version") ||
        !character.values.count("id") || !character.values.count("name") || !character.values.count("portrait")) {
        error = "[character] must define format, version, id, name, and portrait";
        return false;
    }
    if (character.values.at("format") != "sf3-character" || character.values.at("version") != "1") {
        error = "unsupported character package format or version";
        return false;
    }
    const std::string id = Lower(character.values.at("id")), name = character.values.at("name");
    if (!Identifier(id) || name.empty() || name.size() > 64) {
        error = "character id or name is invalid";
        return false;
    }
    std::filesystem::path portrait;
    if (!PackageFile(root, character.values.at("portrait"), portrait, error)) {
        return false;
    }
    if (Lower(portrait.extension().string()) != ".png") {
        error = "portrait must be a PNG file";
        return false;
    }
    uint16_t portraitWidth = 0, portraitHeight = 0;
    if (!PngDimensions(portrait, portraitWidth, portraitHeight, error)) {
        return false;
    }

    if (sections.size() < 2 || sections.size() - 1 > kAnimationMax) {
        error = "package must have between 1 and 128 animations";
        return false;
    }
    size_t framesTotal = 0;
    std::vector<Animation> animations;
    animations.reserve(sections.size() - 1);
    for (const auto &[sectionName, section] : sections) {
        if (sectionName == "character") {
            continue;
        }
        if (section.values.size() != 1 || !section.values.count("loop") || section.frames.empty()) {
            error = "each animation must define loop and at least one frame: " + sectionName.substr(10);
            return false;
        }
        bool loop = false;
        if (!Boolean(section.values.at("loop"), loop)) {
            error = "animation loop must be true or false: " + sectionName.substr(10);
            return false;
        }
        framesTotal += section.frames.size();
        if (framesTotal > kFramesMax) {
            error = "package has too many animation frames";
            return false;
        }
        Animation animation;
        animation.id = sectionName.substr(10);
        animation.loop = loop;
        animation.frames.reserve(section.frames.size());
        for (const std::string &value : section.frames) {
            Frame frame;
            if (!FrameValue(value, root, frame, error)) {
                error += " in animation " + animation.id;
                return false;
            }
            animation.frames.push_back(std::move(frame));
        }
        animations.push_back(std::move(animation));
    }
    pack = {id, name, root, portrait, std::move(animations)};
    return true;
}

const Animation *FindAnimation(const Pack &pack, std::string_view id) {
    for (const Animation &animation : pack.animations) {
        if (animation.id == id) {
            return &animation;
        }
    }
    return nullptr;
}

const Frame *FrameAt(const Animation &animation, uint64_t tick) {
    if (animation.frames.empty()) {
        return nullptr;
    }
    uint64_t length = 0;
    for (const Frame &frame : animation.frames) {
        length += frame.duration;
    }
    if (!length) {
        return &animation.frames.back();
    }
    if (animation.loop) {
        tick %= length;
    } else if (tick >= length) {
        return &animation.frames.back();
    }
    for (const Frame &frame : animation.frames) {
        if (tick < frame.duration) {
            return &frame;
        }
        tick -= frame.duration;
    }
    return &animation.frames.back();
}

} // namespace cps3recomp::guile
