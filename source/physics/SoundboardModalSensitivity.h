#pragma once

#include "SoundboardModalCalibration.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace gameand::physics
{
// Offline, centered finite-difference sensitivities of coupled soundboard
// modal frequencies. Every perturbed spectrum is paired by spatial MAC, not
// by frequency index. This utility performs repeated eigensolves and is
// intentionally excluded from the real-time audio path.
struct SoundboardModalSensitivity
{
    enum class Parameter
    {
        PlateBendingRigidityScale,
        PlateArealDensityScale
    };

    struct ModeSensitivity
    {
        std::size_t referenceModeIndex = 0;
        std::size_t positivePerturbationModeIndex = 0;
        std::size_t negativePerturbationModeIndex = 0;
        double referenceFrequencyHz = 0.0;
        double positiveFrequencyHz = 0.0;
        double negativeFrequencyHz = 0.0;
        // Dimensionless d(ln f)/d(ln p), estimated by a symmetric difference.
        double logFrequencySensitivity = 0.0;
        double positivePerturbationMac = 0.0;
        double negativePerturbationMac = 0.0;
    };

    struct Report
    {
        Parameter parameter = Parameter::PlateBendingRigidityScale;
        double relativePerturbation = 0.0;
        double meanPositiveMac = 0.0;
        double meanNegativeMac = 0.0;
        double minimumModalAssuranceCriterion = 1.0;
        std::vector<ModeSensitivity> modes;
    };

    static bool evaluate(
        const CoupledOrthotropicPlateSoundboard::Parameters& parameters,
        const std::vector<SoundboardModalCalibration::ObservationPoint>& observations,
        Parameter parameter, double relativePerturbation, Report& report)
    {
        report = {};
        if (!std::isfinite(relativePerturbation)
            || relativePerturbation <= 0.0 || relativePerturbation >= 0.5)
            return false;

        auto positiveParameters = parameters;
        auto negativeParameters = parameters;
        const auto positiveScale = 1.0 + relativePerturbation;
        const auto negativeScale = 1.0 - relativePerturbation;
        if (!scaleParameter(positiveParameters, parameter, positiveScale)
            || !scaleParameter(negativeParameters, parameter, negativeScale))
            return false;

        Soundboard referenceBoard, positiveBoard, negativeBoard;
        if (!referenceBoard.prepare(parameters)
            || !positiveBoard.prepare(positiveParameters)
            || !negativeBoard.prepare(negativeParameters))
            return false;

        const auto modeCount = referenceBoard.activeModeCount();
        if (modeCount == 0 || positiveBoard.activeModeCount() != modeCount
            || negativeBoard.activeModeCount() != modeCount)
            return false;

        std::vector<SoundboardModalCalibration::MeasuredMode> referenceModes;
        referenceModes.reserve(modeCount);
        for (std::size_t mode = 0; mode < modeCount; ++mode)
        {
            SoundboardModalCalibration::MeasuredMode sampled;
            sampled.frequencyHz = referenceBoard.modalFrequency(mode);
            if (!std::isfinite(sampled.frequencyHz) || sampled.frequencyHz <= 0.0)
                return false;
            sampled.normalDisplacementMetres.reserve(observations.size());
            for (const auto& point : observations)
            {
                const auto shape = referenceBoard.modeShapeAt(
                    mode, point.normalizedX, point.normalizedY);
                if (!std::isfinite(shape))
                    return false;
                sampled.normalDisplacementMetres.push_back(shape);
            }
            referenceModes.push_back(std::move(sampled));
        }

        SoundboardModalCalibration::Report positiveMatches, negativeMatches;
        if (!SoundboardModalCalibration::compare(
                positiveBoard, observations, referenceModes, positiveMatches)
            || !SoundboardModalCalibration::compare(
                negativeBoard, observations, referenceModes, negativeMatches)
            || positiveMatches.matches.size() != modeCount
            || negativeMatches.matches.size() != modeCount)
            return false;

        const auto logStep = std::log1p(relativePerturbation)
            - std::log1p(-relativePerturbation);
        if (!std::isfinite(logStep) || logStep <= 0.0)
            return false;

        Report candidate;
        candidate.parameter = parameter;
        candidate.relativePerturbation = relativePerturbation;
        candidate.meanPositiveMac = positiveMatches.meanModalAssuranceCriterion;
        candidate.meanNegativeMac = negativeMatches.meanModalAssuranceCriterion;
        candidate.minimumModalAssuranceCriterion = 1.0;
        candidate.modes.reserve(modeCount);
        for (std::size_t referenceMode = 0; referenceMode < modeCount; ++referenceMode)
        {
            const auto& positive = positiveMatches.matches[referenceMode];
            const auto& negative = negativeMatches.matches[referenceMode];
            const auto positiveFrequency = positive.modelFrequencyHz;
            const auto negativeFrequency = negative.modelFrequencyHz;
            if (!std::isfinite(positiveFrequency) || positiveFrequency <= 0.0
                || !std::isfinite(negativeFrequency) || negativeFrequency <= 0.0)
                return false;
            const auto sensitivity = (std::log(positiveFrequency)
                - std::log(negativeFrequency)) / logStep;
            if (!std::isfinite(sensitivity))
                return false;
            candidate.minimumModalAssuranceCriterion = std::min(
                candidate.minimumModalAssuranceCriterion,
                std::min(positive.modalAssuranceCriterion,
                         negative.modalAssuranceCriterion));
            candidate.modes.push_back({
                referenceMode,
                positive.modelModeIndex,
                negative.modelModeIndex,
                referenceModes[referenceMode].frequencyHz,
                positiveFrequency,
                negativeFrequency,
                sensitivity,
                positive.modalAssuranceCriterion,
                negative.modalAssuranceCriterion
            });
        }
        if (!std::isfinite(candidate.meanPositiveMac)
            || !std::isfinite(candidate.meanNegativeMac)
            || !std::isfinite(candidate.minimumModalAssuranceCriterion))
            return false;
        report = std::move(candidate);
        return true;
    }

private:
    static bool scaleParameter(
        CoupledOrthotropicPlateSoundboard::Parameters& parameters,
        Parameter parameter, double factor)
    {
        if (!std::isfinite(factor) || factor <= 0.0)
            return false;
        switch (parameter)
        {
            case Parameter::PlateBendingRigidityScale:
            {
                auto& rigidity = parameters.plate.bendingRigidity;
                const auto scaleFinite = [factor](double& value)
                {
                    if (!std::isfinite(value))
                        return false;
                    value *= factor;
                    return std::isfinite(value);
                };
                if (!scaleFinite(rigidity.d11NewtonMetres)
                    || !scaleFinite(rigidity.d22NewtonMetres)
                    || !scaleFinite(rigidity.d12NewtonMetres)
                    || !scaleFinite(rigidity.d16NewtonMetres)
                    || !scaleFinite(rigidity.d26NewtonMetres)
                    || !scaleFinite(rigidity.d66NewtonMetres)
                    || !scaleFinite(rigidity.kirchhoffMixedNewtonMetres))
                    return false;
                return rigidity.d11NewtonMetres > 0.0
                    && rigidity.d22NewtonMetres > 0.0
                    && rigidity.d66NewtonMetres > 0.0;
            }
            case Parameter::PlateArealDensityScale:
                if (!std::isfinite(parameters.plate.arealDensityKgPerSquareMetre)
                    || parameters.plate.arealDensityKgPerSquareMetre <= 0.0)
                    return false;
                parameters.plate.arealDensityKgPerSquareMetre *= factor;
                return std::isfinite(
                    parameters.plate.arealDensityKgPerSquareMetre)
                    && parameters.plate.arealDensityKgPerSquareMetre > 0.0;
        }
        return false;
    }
};
} // namespace gameand::physics
