/*
 * Copyright (c) 2023 - 2025 Chair for Design Automation, TUM
 * Copyright (c) 2025 Munich Quantum Software Company GmbH
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

// PeepholeOptimizer.hpp
#include "cliffordsynthesis/PeepholeConfiguration.hpp"
#include "cliffordsynthesis/Results.hpp"
#include "cliffordsynthesis/Tableau.hpp"
#include "ir/QuantumComputation.hpp"

#include <memory>

namespace cs {

class PeepholeOptimizer final {
public:
  PeepholeOptimizer() = default;

  PeepholeOptimizer(Tableau initial, Tableau target)
      : initialTableau(std::move(initial)), targetTableau(std::move(target)) {}

  explicit PeepholeOptimizer(qc::QuantumComputation& qc)
      : initialTableau(qc.getNqubits(), false),
        targetTableau(qc, 0, std::numeric_limits<std::size_t>::max(), false),
        initialCircuit(std::make_shared<qc::QuantumComputation>(qc)) {}

  ~PeepholeOptimizer() = default;

  void synthesize(const PeepholeConfiguration& config = {});

  [[nodiscard]] Results& getResults() { return results; };
  [[nodiscard]] qc::QuantumComputation& getResultCircuit();
  [[nodiscard]] Tableau& getResultTableau();

protected:
  Tableau initialTableau;
  Tableau targetTableau;
  std::shared_ptr<qc::QuantumComputation> initialCircuit;
  std::shared_ptr<qc::QuantumComputation> resultCircuit;
  Tableau resultTableau;
  PeepholeConfiguration configuration;
  Results results;
};

} // namespace cs
