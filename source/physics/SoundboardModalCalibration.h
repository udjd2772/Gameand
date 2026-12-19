#pragma once

#include "ModalPiano.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace gameand::physics
{
// Offline comparison of measured real-valued modal shapes with the prepared
// Soundboard eigenmodes. This utility allocates memory and is not real-time.
struct SoundboardModalCalibration
{
    struct ObservationPoint
    {
        double normalizedX = 0.0;
        double normalizedY = 0.0;
        double weight = 1.0;
    };

    struct MeasuredMode
    {
        double frequencyHz = 0.0;
        // Normal displacement at each ObservationPoint. Sign and amplitude
        // are arbitrary because MAC is invariant to either.
        std::vector<double> normalDisplacementMetres;
    };

    struct Match
    {
        std::size_t measuredModeIndex = 0;
        std::size_t modelModeIndex = 0;
        double measuredFrequencyHz = 0.0;
        double modelFrequencyHz = 0.0;
        double relativeFrequencyError = 0.0;
        double modalAssuranceCriterion = 0.0;
    };

    struct Report
    {
        std::vector<Match> matches;
        double meanModalAssuranceCriterion = 0.0;
        double rmsRelativeFrequencyError = 0.0;
        double maximumAbsoluteRelativeFrequencyError = 0.0;
    };

    // Sensor-shape MAC determines a one-to-one assignment; frequencies are
    // deliberately scored separately, so a frequency-order crossing cannot
    // silently pair unrelated mode shapes. A low MAC exposes poor sensor
    // coverage or a structural-model mismatch rather than hiding it.
    static bool compare(const Soundboard& board,
        const std::vector<ObservationPoint>& observations,
        const std::vector<MeasuredMode>& measuredModes,
        Report& report)
    {
        report = {};
        const auto modelCount = board.activeModeCount();
        const auto measuredCount = measuredModes.size();
        if (modelCount == 0 || measuredCount == 0
            || measuredCount > modelCount || observations.size() < 2
            || observations.size() > std::numeric_limits<std::size_t>::max()
                / modelCount)
            return false;

        double maximumWeight = 0.0;
        for (std::size_t i = 0; i < observations.size(); ++i)
        {
            const auto& point = observations[i];
            if (!std::isfinite(point.normalizedX)
                || !std::isfinite(point.normalizedY)
                || !std::isfinite(point.weight)
                || point.normalizedX < 0.0 || point.normalizedX > 1.0
                || point.normalizedY < 0.0 || point.normalizedY > 1.0
                || point.weight <= 0.0)
                return false;
            maximumWeight = std::max(maximumWeight, point.weight);
            // A single physical location repeated with another weight is not
            // another independent observation and can falsely inflate MAC.
            for (std::size_t previous = 0; previous < i; ++previous)
                if (point.normalizedX == observations[previous].normalizedX
                    && point.normalizedY == observations[previous].normalizedY)
                    return false;
        }

        std::vector<double> measuredNorm(measuredCount, 0.0);
        for (std::size_t row = 0; row < measuredCount; ++row)
        {
            const auto& mode = measuredModes[row];
            if (!std::isfinite(mode.frequencyHz) || mode.frequencyHz <= 0.0
                || mode.normalDisplacementMetres.size() != observations.size())
                return false;
            for (const auto value : mode.normalDisplacementMetres)
            {
                if (!std::isfinite(value))
                    return false;
                measuredNorm[row] = std::max(measuredNorm[row], std::abs(value));
            }
            if (measuredNorm[row] == 0.0)
                return false;
        }

        std::vector<double> predicted(modelCount * observations.size(), 0.0);
        std::vector<double> predictedNorm(modelCount, 0.0);
        for (std::size_t mode = 0; mode < modelCount; ++mode)
        {
            const auto frequency = board.modalFrequency(mode);
            if (!std::isfinite(frequency) || frequency <= 0.0)
                return false;
            for (std::size_t point = 0; point < observations.size(); ++point)
            {
                const auto shape = board.modeShapeAt(mode,
                    observations[point].normalizedX,
                    observations[point].normalizedY);
                if (!std::isfinite(shape))
                    return false;
                predicted[mode * observations.size() + point] = shape;
                predictedNorm[mode] = std::max(predictedNorm[mode], std::abs(shape));
            }
        }

        std::vector<double> mac(measuredCount * modelCount, 0.0);
        for (std::size_t row = 0; row < measuredCount; ++row)
            for (std::size_t column = 0; column < modelCount; ++column)
            {
                if (predictedNorm[column] == 0.0)
                    continue;
                double dot = 0.0, measuredEnergy = 0.0, predictedEnergy = 0.0;
                for (std::size_t point = 0; point < observations.size(); ++point)
                {
                    const auto weight = observations[point].weight / maximumWeight;
                    const auto measured = measuredModes[row]
                        .normalDisplacementMetres[point] / measuredNorm[row];
                    const auto predictedValue = predicted[
                        column * observations.size() + point] / predictedNorm[column];
                    dot += weight * measured * predictedValue;
                    measuredEnergy += weight * measured * measured;
                    predictedEnergy += weight * predictedValue * predictedValue;
                }
                const auto denominator = measuredEnergy * predictedEnergy;
                if (denominator > 0.0 && std::isfinite(denominator))
                    mac[row * modelCount + column] = std::clamp(
                        dot * dot / denominator, 0.0, 1.0);
            }

        // Rectangular Hungarian assignment: every measured mode is paired
        // with a distinct model mode, while unused model modes are permitted.
        std::vector<double> u(measuredCount + 1, 0.0);
        std::vector<double> v(modelCount + 1, 0.0);
        std::vector<std::size_t> p(modelCount + 1, 0);
        std::vector<std::size_t> way(modelCount + 1, 0);
        const auto infinity = std::numeric_limits<double>::infinity();
        for (std::size_t i = 1; i <= measuredCount; ++i)
        {
            p[0] = i;
            std::size_t j0 = 0;
            std::vector<double> minimum(modelCount + 1, infinity);
            std::vector<bool> used(modelCount + 1, false);
            do
            {
                used[j0] = true;
                const auto i0 = p[j0];
                double delta = infinity;
                std::size_t j1 = 0;
                for (std::size_t j = 1; j <= modelCount; ++j)
                    if (!used[j])
                    {
                        const auto cost = 1.0 - mac[(i0 - 1) * modelCount + (j - 1)];
                        const auto current = cost - u[i0] - v[j];
                        if (current < minimum[j])
                        {
                            minimum[j] = current;
                            way[j] = j0;
                        }
                        if (minimum[j] < delta)
                        {
                            delta = minimum[j];
                            j1 = j;
                        }
                    }
                if (!std::isfinite(delta) || j1 == 0)
                    return false;
                for (std::size_t j = 0; j <= modelCount; ++j)
                {
                    if (used[j])
                    {
                        u[p[j]] += delta;
                        v[j] -= delta;
                    }
                    else
                        minimum[j] -= delta;
                }
                j0 = j1;
            }
            while (p[j0] != 0);

            do
            {
                const auto j1 = way[j0];
                p[j0] = p[j1];
                j0 = j1;
            }
            while (j0 != 0);
        }

        constexpr auto unassigned = std::numeric_limits<std::size_t>::max();
        std::vector<std::size_t> assignment(measuredCount, unassigned);
        for (std::size_t j = 1; j <= modelCount; ++j)
            if (p[j] != 0)
                assignment[p[j] - 1] = j - 1;

        Report candidate;
        candidate.matches.reserve(measuredCount);
        double squaredFrequencyError = 0.0;
        for (std::size_t row = 0; row < measuredCount; ++row)
        {
            const auto column = assignment[row];
            if (column == unassigned)
                return false;
            const auto modelFrequency = board.modalFrequency(column);
            const auto measuredFrequency = measuredModes[row].frequencyHz;
            const auto relativeError =
                (modelFrequency - measuredFrequency) / measuredFrequency;
            const auto criterion = mac[row * modelCount + column];
            if (!std::isfinite(relativeError) || !std::isfinite(criterion))
                return false;
            candidate.matches.push_back({
                row, column, measuredFrequency, modelFrequency,
                relativeError, criterion
            });
            candidate.meanModalAssuranceCriterion += criterion;
            squaredFrequencyError += relativeError * relativeError;
            candidate.maximumAbsoluteRelativeFrequencyError = std::max(
                candidate.maximumAbsoluteRelativeFrequencyError,
                std::abs(relativeError));
        }
        candidate.meanModalAssuranceCriterion
            /= static_cast<double>(measuredCount);
        candidate.rmsRelativeFrequencyError = std::sqrt(
            squaredFrequencyError / static_cast<double>(measuredCount));
        if (!std::isfinite(candidate.meanModalAssuranceCriterion)
            || !std::isfinite(candidate.rmsRelativeFrequencyError)
            || !std::isfinite(candidate.maximumAbsoluteRelativeFrequencyError))
            return false;
        report = std::move(candidate);
        return true;
    }
};
} // namespace gameand::physics
