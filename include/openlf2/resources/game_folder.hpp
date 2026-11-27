// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OpenLF2 contributors

#pragma once
#include "openlf2/ports/resources.hpp"
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace openlf2 {
// An extracted LF2 game folder, such as a modification of the original (Combined Effort and other
// v1.9c/v2.0a mods), read in place over the verified v2.0a installer. Lookups are case-insensitive
// like the original's Windows paths. Data files are handed out in the original v2.0a encoding, so
// every reader decodes them alike whichever key the folder's lf2.exe uses.
class GameFolder final : public ResourceSource {
public:
    static Result<std::unique_ptr<GameFolder>> open(const std::filesystem::path& root);
    // Fails for paths the folder does not hold; see contains().
    Result<Bytes> read(std::string_view path) const override;
    [[nodiscard]] bool contains(std::string_view normalized_path) const { return files_.contains(normalized_path); }
    [[nodiscard]] std::filesystem::file_time_type modified(std::string_view normalized_path, std::error_code& error) const;
    [[nodiscard]] std::size_t file_count() const { return files_.size(); }
    // The folder's lf2.exe, empty when it has none.
    [[nodiscard]] const Bytes& executable() const { return executable_; }
    // SHA-256 over the text descriptions (*.dat, *.txt) that steer the simulation, for network identity.
    [[nodiscard]] const std::string& data_digest() const { return data_digest_; }
private:
    std::map<std::string, std::filesystem::path, std::less<>> files_;
    Bytes executable_;
    std::string key_;
    std::string data_digest_;
};
}
