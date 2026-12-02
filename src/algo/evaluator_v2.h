#pragma once

#include <utility>

#include "algo/fitness.h"
#include "algo/solution.h"
#include "algo/v2_context.h"

namespace algo {

// replay of a v2 solution under benchmark rules with soft penalties instead of errors
class V2ReplayEvaluator final : public IFitness {
public:
    V2ReplayEvaluator(const V2Context& contextRef, CaseView caseViewRef) noexcept
        : context(contextRef), caseView(std::move(caseViewRef)) {}

    FitnessResult evaluate(const Solution& solution) const override;

private:
    const V2Context& context;
    CaseView caseView;
};

} // namespace algo