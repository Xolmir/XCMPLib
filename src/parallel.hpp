// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * parallel.hpp
 *   Bound per-image parallel work and join all tasks before returning.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#pragma once
#include <algorithm>
#include <array>
#include <cstdlib>
#ifndef __EMSCRIPTEN__
#include <future>
#include <thread>
#endif

namespace xcmp {
// The caller handles one share. Futures join before any captured data dies.
template <class Task> bool parallel_for(size_t count, Task task) {
#ifdef __EMSCRIPTEN__
    for (size_t i = 0; i < count; ++i)
        if (!task(i)) return false;
    return true;
#else
    size_t workers =
        std::min({count, size_t(12), size_t(std::max(1u, std::thread::hardware_concurrency()))});
    const char *limit = std::getenv("XCMP_THREADS");
    if (limit && *limit) {
        char *end;
        unsigned long cap = std::strtoul(limit, &end, 10);
        if (!*end && cap >= 1 && cap <= 12) workers = std::min(workers, size_t(cap));
    }
    auto run = [&](size_t first) {
        for (size_t i = first; i < count; i += workers)
            if (!task(i)) return false;
        return true;
    };
    std::array<std::future<bool>, 11> jobs;
    for (size_t i = 1; i < workers; ++i) {
        try {
            jobs[i - 1] = std::async(std::launch::async, run, i);
        } catch (const std::system_error &) {
            if (!run(i)) return false;
        }
    }
    bool ok = run(0);
    for (auto &job : jobs)
        if (job.valid() && !job.get()) ok = false;
    return ok;
#endif
}

}
