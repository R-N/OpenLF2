// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OpenLF2 contributors

#include "openlf2/resources/game_folder.hpp"
#include "openlf2/core/files.hpp"
#include "openlf2/ports/digest.hpp"
#include "openlf2/resources/data_file.hpp"
#include <vector>

namespace openlf2 {
namespace {
constexpr std::size_t file_limit = 64 * 1024 * 1024;
constexpr std::size_t max_files = 20000;
// Combined Effort's lf2.exe (RaMMicHaeL's "lock") builds its data-file key at startup from the 37
// bytes of its DOS stub at file offset 0x4e, each XOR 0x0f.
constexpr std::size_t stub_key_offset = 0x4e;
constexpr char stub_key_mask = 0x0f;
// A description decoded with the right key is text; a wrong key leaves noise.
bool readable(std::span<const char> text) {
    std::size_t plain = 0;
    for (const char character : text) {
        const auto byte = static_cast<unsigned char>(character);
        if (byte == '\t' || byte == '\n' || byte == '\r' || (byte >= 32 && byte < 127)) ++plain;
    }
    return plain * 10 >= text.size() * 9;
}
}

Result<std::unique_ptr<GameFolder>> GameFolder::open(const std::filesystem::path& root) {
    std::error_code error;
    if (!std::filesystem::is_directory(root, error)) return fail(ErrorCode::io, "not a game folder: " + root.string());
    auto folder = std::make_unique<GameFolder>();
    std::filesystem::recursive_directory_iterator entry(root, std::filesystem::directory_options::skip_permission_denied, error);
    for (; !error && entry != std::filesystem::recursive_directory_iterator(); entry.increment(error)) {
        if (!entry->is_regular_file(error)) continue;
        // Names outside printable ASCII (translated readmes) are never referenced by the game.
        auto path = virtual_path(entry->path().lexically_relative(root).generic_string());
        if (!path) continue;
        if (folder->files_.size() == max_files) return fail(ErrorCode::limit, "too many files in " + root.string());
        if (!folder->files_.emplace(std::move(*path), entry->path()).second) {
            return fail(ErrorCode::format, "two files in " + root.string() + " differ only in case: " + entry->path().string());
        }
    }
    if (error) return fail(ErrorCode::io, "cannot list " + root.string() + ": " + error.message());
    if (const auto exe = folder->files_.find("lf2.exe"); exe != folder->files_.end()) {
        auto bytes = read_file(exe->second, file_limit);
        if (!bytes) return std::unexpected(bytes.error());
        folder->executable_ = std::move(*bytes);
    }

    std::vector<std::string> keys{std::string(data_file_key)};
    if (folder->executable_.size() >= stub_key_offset + data_file_key.size()) {
        std::string key(folder->executable_.data() + stub_key_offset, data_file_key.size());
        for (auto& character : key) character = static_cast<char>(character ^ stub_key_mask);
        keys.push_back(std::move(key));
    }
    std::string data;
    const std::string* probe = nullptr;
    for (const auto& [path, file] : folder->files_) {
        if (!path.ends_with(".dat") && !path.ends_with(".txt")) continue;
        if (path.ends_with(".dat") && (probe == nullptr || path == "data/stage.dat")) probe = &path;
        auto bytes = read_file(file, file_limit);
        if (!bytes) return std::unexpected(bytes.error());
        data.append(path).append(1, '\n').append(bytes->begin(), bytes->end());
    }
    folder->key_ = keys.front();
    if (probe != nullptr) {
        auto bytes = read_file(folder->files_.at(*probe), file_limit);
        if (!bytes) return std::unexpected(bytes.error());
        std::erase_if(keys, [&](const std::string& key) {
            auto decoded = decode_data_file(recode_data_file(*bytes, key));
            return !decoded || !readable(*decoded);
        });
        if (keys.empty()) return fail(ErrorCode::unsupported, *probe + ": unknown data-file encryption in " + root.string());
        folder->key_ = keys.front();
    }
    auto digest = sha256(std::span<const char>(data.data(), data.size()));
    if (!digest) return std::unexpected(digest.error());
    folder->data_digest_ = std::move(*digest);
    return folder;
}

std::filesystem::file_time_type GameFolder::modified(std::string_view path, std::error_code& error) const {
    const auto found = files_.find(path);
    if (found == files_.end()) {
        error = std::make_error_code(std::errc::no_such_file_or_directory);
        return {};
    }
    return std::filesystem::last_write_time(found->second, error);
}

Result<Bytes> GameFolder::read(std::string_view path) const {
    auto normalized = virtual_path(path);
    if (!normalized) return std::unexpected(normalized.error());
    const auto found = files_.find(*normalized);
    if (found == files_.end()) return fail(ErrorCode::io, "missing game folder file: " + *normalized);
    auto bytes = read_file(found->second, file_limit);
    if (!bytes || key_ == data_file_key || !normalized->ends_with(".dat")) return bytes;
    return recode_data_file(*bytes, key_);
}
}
