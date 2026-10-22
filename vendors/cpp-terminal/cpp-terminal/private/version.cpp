/*
 * cpp-terminal
 * C++ library for writing multi-platform terminal applications.
 *
 * SPDX-FileCopyrightText: 2019-2026 cpp-terminal
 *
 * SPDX-License-Identifier: MIT
 */

#include "cpp-terminal/version.hpp"

std::uint16_t Term::Version::major() noexcept {
    return 1;
}

std::uint16_t Term::Version::minor() noexcept {
    return 0;
}

std::uint16_t Term::Version::patch() noexcept {
    return 0;
}

std::string Term::Version::string() noexcept {
    return "1.0.0";
}

std::string Term::homepage() noexcept {
    return "https://github.com/jupyter-xeus/cpp-terminal";
}
