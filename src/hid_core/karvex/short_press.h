// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace Core::HID::Karvex {

class MaskQueue {
public:
    static constexpr std::size_t kCapacity = 8;

    void Reset(std::uint64_t live = 0) {
        live_ = live;
        last_emitted_ = live;
        length_ = 0;
    }

    void Observe(std::uint64_t live) {
        if (live == live_) {
            return;
        }
        live_ = live;
        const std::uint64_t basis = length_ > 0 ? queue_[length_ - 1] : last_emitted_;
        if (live == basis) {
            return;
        }
        if (length_ < kCapacity) {
            queue_[length_++] = live;
            return;
        }
        queue_[kCapacity - 1] = live;
    }

    [[nodiscard]] std::uint64_t Sample() {
        if (length_ > 0) {
            last_emitted_ = queue_[0];
            for (std::size_t i = 1; i < length_; ++i) {
                queue_[i - 1] = queue_[i];
            }
            --length_;
            return last_emitted_;
        }
        last_emitted_ = live_;
        return last_emitted_;
    }

    [[nodiscard]] std::uint64_t Live() const {
        return live_;
    }

    [[nodiscard]] std::size_t Pending() const {
        return length_;
    }

private:
    std::uint64_t live_{};
    std::uint64_t last_emitted_{};
    std::array<std::uint64_t, kCapacity> queue_{};
    std::size_t length_{};
};

class KeyboardQueue {
public:
    void Reset() {
        for (auto& word : words_) {
            word.Reset();
        }
    }

    void ObserveWord(std::size_t index, std::uint64_t live) {
        words_[index].Observe(live);
    }

    [[nodiscard]] std::uint64_t SampleWord(std::size_t index) {
        return words_[index].Sample();
    }

private:
    std::array<MaskQueue, 4> words_{};
};

} // namespace Core::HID::Karvex
