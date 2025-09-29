/*
 * Copyright (c) 2023 - 2025 Chair for Design Automation, TUM
 * Copyright (c) 2025 Munich Quantum Software Company GmbH
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

#include "cliffordsynthesis/PeepholeOptimizer.hpp"

#include "cliffordsynthesis/PeepholeConfiguration.hpp"
#include "ir/operations/OpType.hpp"
#include "ir/operations/Operation.hpp"

#include <memory>
#include <vector>

namespace {

inline bool isSimple1QNoCtrl(const qc::Operation& op) {
  if (!op.isUnitary())
    return false;
  if (op.isControlled())
    return false;
  if (op.getTargets().size() != 1)
    return false;

  using qc::OpType;
  switch (op.getType()) {
  case OpType::X:
  case OpType::H:
  case OpType::Z:
  case OpType::S:
  case OpType::Sdg:
  case OpType::SX:
  case OpType::SXdg:
    return true;
  default:
    return false;
  }
}

inline bool cancelsPair(qc::OpType a, qc::OpType b) {
  using qc::OpType;
  // self-inverse
  if ((a == OpType::X && b == OpType::X) ||
      (a == OpType::H && b == OpType::H) || (a == OpType::Z && b == OpType::Z))
    return true;
  // inverses
  if ((a == OpType::S && b == OpType::Sdg) ||
      (a == OpType::Sdg && b == OpType::S) ||
      (a == OpType::SX && b == OpType::SXdg) ||
      (a == OpType::SXdg && b == OpType::SX))
    return true;
  return false;
}

inline bool isSelfInverseCtrl2Q(const qc::Operation& op) {
  if (!op.isUnitary() || !op.isControlled())
    return false;
  if (op.getControls().size() != 1)
    return false;
  if (op.getTargets().size() != 1)
    return false;
  using qc::OpType;
  return (op.getType() == OpType::X) || (op.getType() == OpType::Z);
}

inline bool sameCtrlTarget(const qc::Operation& a, const qc::Operation& b) {
  const auto qa = a.getTargets().front();
  const auto qb = b.getTargets().front();
  const auto ca = (*a.getControls().begin()).qubit;
  const auto cb = (*b.getControls().begin()).qubit;
  return qa == qb && ca == cb && a.getType() == b.getType();
}

// Self-inverse non-controlled 2q gate we safely cancel: SWAP.
inline bool isSelfInverse2QNoCtrl(const qc::Operation& op) {
  if (!op.isUnitary() || op.isControlled())
    return false;
  if (op.getTargets().size() != 2)
    return false;
  return op.getType() == qc::OpType::SWAP;
}

inline bool sameSwapTargets(const qc::Operation& a, const qc::Operation& b) {
  const auto& ta = a.getTargets();
  const auto& tb = b.getTargets();
  // treat pair equality ignoring order
  return ((ta[0] == tb[0] && ta[1] == tb[1]) ||
          (ta[0] == tb[1] && ta[1] == tb[0]));
}

} // namespace

namespace cs {

void PeepholeOptimizer::synthesize(const PeepholeConfiguration& config) {
  configuration = config;

  if (!initialCircuit) {
    resultCircuit = std::make_shared<qc::QuantumComputation>(0, 0);
    resultTableau = Tableau(0, /*includeDestabilizers=*/false);
    results = Results(*resultCircuit, resultTableau);
    return;
  }

  const auto& in = *initialCircuit;
  const auto nq = in.getNqubits();
  const auto ncb = in.getNcbits();

  std::vector<std::unique_ptr<qc::Operation>> outOps;
  outOps.reserve(in.getNops());

  for (const auto& it : in) {
    const auto& op = *it;

    if (isSimple1QNoCtrl(op) && !outOps.empty()) {
      const auto& last = *outOps.back();
      if (isSimple1QNoCtrl(last)) {
        const auto q_now = op.getTargets().front();
        const auto q_last = last.getTargets().front();
        if (q_now == q_last && cancelsPair(last.getType(), op.getType())) {
          // CANCEL both: drop the previous and skip the current
          outOps.pop_back();
          continue;
        }
      }
    }

    if (isSelfInverseCtrl2Q(op) && !outOps.empty()) {
      const auto& last = *outOps.back();
      if (isSelfInverseCtrl2Q(last) && sameCtrlTarget(last, op)) {
        outOps.pop_back();
        continue;
      }
    }

    if (isSelfInverse2QNoCtrl(op) && !outOps.empty()) {
      const auto& last = *outOps.back();
      if (isSelfInverse2QNoCtrl(last) && sameSwapTargets(last, op)) {
        outOps.pop_back();
        continue;
      }
    }

    outOps.emplace_back(op.clone());
  }

  auto rebuilt = std::make_shared<qc::QuantumComputation>(nq, ncb);
  for (auto& u : outOps) {
    rebuilt->emplace_back(std::move(u));
  }
  resultCircuit = std::move(rebuilt);

  resultTableau = Tableau(*resultCircuit,
                          /*begin=*/0,
                          /*end=*/std::numeric_limits<std::size_t>::max(),
                          /*includeDestabilizers=*/false);

  results = Results(*resultCircuit, resultTableau);
}

qc::QuantumComputation& PeepholeOptimizer::getResultCircuit() {
  if (!resultCircuit) {
    resultCircuit = initialCircuit
                        ? initialCircuit
                        : std::make_shared<qc::QuantumComputation>(0, 0);
  }
  return *resultCircuit;
}

Tableau& PeepholeOptimizer::getResultTableau() { return resultTableau; }

} // namespace cs
