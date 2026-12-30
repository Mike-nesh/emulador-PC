// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <mutex>
#include <vector>

namespace Core::Karvex {

class SequentialDetector {
public:
    void Reset();
    [[nodiscard]] bool Observe(std::size_t offset, std::size_t length);
    [[nodiscard]] std::size_t SequentialReads() const {
        return sequential_reads_;
    }

private:
    bool has_last_{};
    std::size_t last_offset_{};
    std::size_t last_length_{};
    std::size_t sequential_reads_{};
};

class IoReadahead {
public:
    static constexpr std::size_t kWindowBytes = 128 * 1024;
    static constexpr std::size_t kSequentialThreshold = 2;

    template <typename DiskRead>
    std::size_t Read(unsigned char* data, std::size_t length, std::size_t offset,
                     std::size_t file_size, DiskRead&& disk_read) {
        std::scoped_lock lock{mutex_};
        if (data == nullptr || length == 0 || offset >= file_size) {
            detector_.Observe(offset, 0);
            return 0;
        }

        const std::size_t available = file_size - offset;
        const std::size_t want = length < available ? length : available;

        if (CopyFromCache(data, want, offset)) {
            const bool sequential = detector_.Observe(offset, want);
            if (sequential && detector_.SequentialReads() >= kSequentialThreshold) {
                Prefetch(offset + want, file_size, disk_read);
            }
            return want;
        }

        const std::size_t got = disk_read(data, want, offset);
        const bool sequential = detector_.Observe(offset, got);
        if (got > 0 && sequential && detector_.SequentialReads() >= kSequentialThreshold) {
            Prefetch(offset + got, file_size, disk_read);
        }
        return got;
    }

    void Invalidate();

private:
    [[nodiscard]] bool CopyFromCache(unsigned char* data, std::size_t length,
                                     std::size_t offset) const;
    template <typename DiskRead>
    void Prefetch(std::size_t offset, std::size_t file_size, DiskRead& disk_read) {
        if (offset >= file_size) {
            cache_.clear();
            cache_offset_ = 0;
            return;
        }
        const std::size_t remain = file_size - offset;
        const std::size_t want = remain < kWindowBytes ? remain : kWindowBytes;
        cache_.resize(want);
        const std::size_t got = disk_read(cache_.data(), want, offset);
        if (got == 0) {
            cache_.clear();
            cache_offset_ = 0;
            return;
        }
        cache_.resize(got);
        cache_offset_ = offset;
    }

    mutable std::mutex mutex_;
    SequentialDetector detector_;
    std::vector<unsigned char> cache_;
    std::size_t cache_offset_{};
};

} // namespace Core::Karvex
