// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Karvex {

enum class LibrarySection { All, Favorites, Recents };
enum class LibrarySort { Alphabetical, Recent };
enum class VisualProfile { Custom, Original, Enhanced, Light };

struct PolicyGame {
    std::string title;
    std::string path;
    std::uint64_t program_id = 0;
    std::uint64_t play_time = 0;
    bool favorite = false;
};

struct ProfileValues {
    int resolution = 3;
    int anti_aliasing = 0;
    int scaling_filter = 0;
    int fsr_slider = 25;
    bool frame_gen = false;
};

inline std::string FoldAscii(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char ch : text) {
        out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
}

inline bool MatchesQuery(const PolicyGame& game, std::string_view query) {
    if (query.empty()) {
        return true;
    }
    const std::string folded = FoldAscii(query);
    return FoldAscii(game.title).find(folded) != std::string::npos ||
           FoldAscii(game.path).find(folded) != std::string::npos;
}

inline bool MatchesSection(const PolicyGame& game, LibrarySection section) {
    switch (section) {
    case LibrarySection::Favorites:
        return game.favorite;
    case LibrarySection::Recents:
        return game.play_time > 0;
    case LibrarySection::All:
    default:
        return true;
    }
}

inline bool GameLess(const PolicyGame& left, const PolicyGame& right, LibrarySort sort) {
    if (sort == LibrarySort::Recent) {
        if (left.play_time != right.play_time) {
            return left.play_time > right.play_time;
        }
    }
    const std::string left_title = FoldAscii(left.title);
    const std::string right_title = FoldAscii(right.title);
    if (left_title != right_title) {
        return left_title < right_title;
    }
    return left.path < right.path;
}

inline std::vector<std::size_t> FilterAndSort(const std::vector<PolicyGame>& games,
                                              LibrarySection section, LibrarySort sort,
                                              std::string_view query) {
    std::vector<std::size_t> indices;
    indices.reserve(games.size());
    for (std::size_t i = 0; i < games.size(); ++i) {
        if (MatchesSection(games[i], section) && MatchesQuery(games[i], query)) {
            indices.push_back(i);
        }
    }
    std::stable_sort(indices.begin(), indices.end(), [&](std::size_t a, std::size_t b) {
        return GameLess(games[a], games[b], sort);
    });
    return indices;
}

inline ProfileValues ValuesForProfile(VisualProfile profile) {
    ProfileValues values;
    switch (profile) {
    case VisualProfile::Enhanced:
        values.resolution = 3;
        values.anti_aliasing = 2;
        values.scaling_filter = 6;
        break;
    case VisualProfile::Light:
        values.resolution = 2;
        values.anti_aliasing = 0;
        values.scaling_filter = 0;
        break;
    case VisualProfile::Original:
    case VisualProfile::Custom:
    default:
        values.resolution = 3;
        values.anti_aliasing = 0;
        values.scaling_filter = 0;
        break;
    }
    values.fsr_slider = 25;
    values.frame_gen = false;
    return values;
}

inline VisualProfile DetectProfile(int resolution, int anti_aliasing, int scaling_filter,
                                   int fsr_slider, bool frame_gen) {
    if (frame_gen) {
        return VisualProfile::Custom;
    }
    if (resolution == 3 && anti_aliasing == 0 && scaling_filter == 0) {
        return VisualProfile::Original;
    }
    if (fsr_slider == 25 && resolution == 3 && anti_aliasing == 2 && scaling_filter == 6) {
        return VisualProfile::Enhanced;
    }
    if (resolution == 2 && anti_aliasing == 0 && scaling_filter == 0) {
        return VisualProfile::Light;
    }
    return VisualProfile::Custom;
}

inline int FsrDisplayPercent(int stored) {
    const int clamped = stored < 0 ? 0 : (stored > 200 ? 200 : stored);
    return ((200 - clamped) * 50 + 50) / 100;
}

inline int FsrStoredFromDisplay(int percent) {
    const int clamped = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
    return 200 - clamped * 2;
}

} // namespace Karvex
