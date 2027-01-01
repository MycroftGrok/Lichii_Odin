// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <filesystem>
#include "common/common_types.h"

namespace QtCommon::Path {
// Uses the host KDE XDG portal for Toolbox sessions before Qt desktop fallbacks.
bool OpenDirectory(const std::filesystem::path& path, QObject* parent);
bool OpenShaderCache(u64 program_id, QObject* parent);
}
