/*
 * Copyright (c) 2023 - 2025 Chair for Design Automation, TUM
 * Copyright (c) 2025 Munich Quantum Software Company GmbH
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

#pragma once
#include "TargetMetric.hpp"

namespace cs {

struct PeepholeConfiguration {
  PeepholeConfiguration() = default;

  TargetMetric target = TargetMetric::Gates;
  std::size_t cliffordBlockSize = 0;
};

} // namespace cs
