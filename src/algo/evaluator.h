#pragma once

#include "algo/fitness.h"
#include "algo/solution.h"

namespace algo {

// replay of a solution under benchmark rules with soft penalties instead of errors
class ReplayEvaluator final : public IFitness {
public:
    explicit ReplayEvaluator(CaseView caseViewRef) noexcept : caseView(caseViewRef) {}

    FitnessResult evaluate(const Solution& solution) const override;

private:
    CaseView caseView;
};

} // namespace algo
