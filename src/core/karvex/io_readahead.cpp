// SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/karvex/io_readahead.h"

#include <algorithm>
#include <cstring>

namespace Core::Karvex {

void SequentialDetector::Reset() {
    has_last_ = false;
    last_offset_ = 0;
    last_length_ = 0;
    sequential_reads_ = 0;
}

bool SequentialDetector::Observe(std::size_t offset, std::size_t length) {
    bool sequential = false;
    if (has_last_ && last_length_ > 0) {
        const std::size_t last_end = last_offset_ + last_length_;
        sequential = offset >= last_offset_ && offset <= last_end;
    }
    if (sequential) {
        ++sequential_reads_;
    } else {
        sequential_reads_ = length > 0 ? 1 : 0;
    }
    has_last_ = true;
    last_offset_ = offset;
    last_length_ = length;
    return sequential;
}

void IoReadahead::Invalidate() {
    std::scoped_lock lock{mutex_};
    detector_.Reset();
    cache_.clear();
    cache_offset_ = 0;
}

bool IoReadahead::CopyFromCache(unsigned char* data, std::size_t length, std::size_t offset) const {
    if (cache_.empty() || offset < cache_offset_) {
        return false;
    }
    const std::size_t cache_end = cache_offset_ + cache_.size();
    if (offset >= cache_end) {
        return false;
    }
    const std::size_t skip = offset - cache_offset_;
    if (skip + length > cache_.size()) {
        return false;
    }
    std::memcpy(data, cache_.data() + skip, length);
    return true;
}

} // namespace Core::Karvex
