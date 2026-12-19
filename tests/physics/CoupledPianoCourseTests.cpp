#include "CoupledPianoCourse.h"
#include "ModalPiano.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <chrono>
#include <cstdint>
#include <limits>

int main()
{
    using gameand::physics::CoupledPianoCourse;

    // Synchronized two-port reference: one course coordinate and one board
    // coordinate coupled by a lossless interface spring. The implicit-midpoint
    // update evaluates one shared midpoint force and applies its equal/opposite
    // impulse to both sides. This is an analytical reference fixture, not yet
    // a replacement for the production staggered interface.
    {
        constexpr double courseMass = 0.12;
        constexpr double boardMass = 0.045;
        constexpr double spring = 4.8e5;
        constexpr double dt = 1.0 / 48000.0;
        constexpr int samples = 4096;
        const auto reducedMass = courseMass * boardMass
            / (courseMass + boardMass);
        const auto omegaSquared = spring / reducedMass;
        double relativeDisplacement = 1.0e-4;
        double relativeVelocity = 0.0;
        const auto initialEnergy = 0.5 * reducedMass
                * relativeVelocity * relativeVelocity
            + 0.5 * spring * relativeDisplacement * relativeDisplacement;
        double maximumEnergyError = 0.0;
        double maximumPortWorkResidual = 0.0;
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto oldX = relativeDisplacement;
            const auto oldV = relativeVelocity;
            const auto c = 0.25 * dt * dt * omegaSquared;
            relativeDisplacement = ((1.0 - c) * oldX + dt * oldV)
                / (1.0 + c);
            relativeVelocity = oldV - 0.5 * dt * omegaSquared
                * (oldX + relativeDisplacement);

            const auto midpointForce = spring
                * 0.5 * (oldX + relativeDisplacement);
            const auto relativeIncrement = relativeDisplacement - oldX;
            const auto interfaceImpulse = midpointForce * dt;
            const auto midpointRelativeVelocity = relativeIncrement / dt;
            const auto portWork = interfaceImpulse
                * midpointRelativeVelocity;
            const auto potentialChange = 0.5 * spring
                * (relativeDisplacement * relativeDisplacement - oldX * oldX);
            const auto kineticChange = 0.5 * reducedMass
                * (relativeVelocity * relativeVelocity - oldV * oldV);
            const auto energy = 0.5 * reducedMass
                    * relativeVelocity * relativeVelocity
                + 0.5 * spring * relativeDisplacement * relativeDisplacement;
            maximumEnergyError = std::max(maximumEnergyError,
                std::abs(energy - initialEnergy));
            maximumPortWorkResidual = std::max(maximumPortWorkResidual,
                std::abs(kineticChange + portWork)
                    + std::abs(potentialChange - portWork));
            if (!std::isfinite(energy) || !std::isfinite(interfaceImpulse)
                || !std::isfinite(portWork))
                return 44;
        }
        std::printf("Synchronized two-coordinate midpoint reference: samples=%d initial-energy=%.12g J max-energy-drift=%.12g J max-port-work-residual=%.12g J\n",
            samples, initialEnergy, maximumEnergyError,
            maximumPortWorkResidual);
        if (maximumEnergyError > initialEnergy * 2.0e-11
            || maximumPortWorkResidual > initialEnergy * 2.0e-11)
        {
            std::fprintf(stderr,
                "FAILED: synchronized course/board reference did not preserve power-conjugate work\n");
            return 45;
        }
    }
    CoupledPianoCourse::Parameters p;
    p.sampleRate = 48000.0;
    p.feltRelaxationSeconds = 0.0; // isolate conservative mechanics in the lossless regression
    p.stringCount = 3;
    // This regression is deliberately lossless: energy drift must not be
    // confused with the physically expected decay caused by damping.
    p.bridgeLossPerSecond = 0.0;
    for (std::size_t i = 0; i < 3; ++i)
    {
        p.strings[i].lengthMetres = 0.3993;
        p.strings[i].tensionNewtons = 687.7;
        p.strings[i].linearDensityKgPerMetre = 0.0055;
        p.strings[i].bendingStiffnessNm2 = 0.00012;
        p.strings[i].sigma0PerSecond = 0.0;
        p.strings[i].sigma1MetresSquaredPerSecond = 0.0;
        p.strings[i].detuningRatio = 1.0 + (static_cast<double>(i) - 1.0) * 0.00035;
    }

    // Reject invalid integration-refinement settings rather than silently
    // falling back to a different numerical scheme.
    auto invalidOversampling = p;
    invalidOversampling.integrationOversampling = 17;
    CoupledPianoCourse invalidOversamplingModel;
    if (invalidOversamplingModel.prepare(invalidOversampling))
    {
        std::fprintf(stderr, "FAILED: out-of-range integration oversampling was accepted\n");
        return 12;
    }

    auto invalidFeltRelaxation = p;
    invalidFeltRelaxation.feltRelaxationSeconds = -0.001;
    CoupledPianoCourse invalidFeltModel;
    if (invalidFeltModel.prepare(invalidFeltRelaxation))
    {
        std::fprintf(stderr, "FAILED: negative felt relaxation was accepted\n");
        return 22;
    }

    // Exercise all valid piano-course cardinalities before the full unison case.
    for (std::size_t count = 1; count <= CoupledPianoCourse::maximumStrings; ++count)
    {
        auto topology = p;
        topology.stringCount = count;
        CoupledPianoCourse topologyModel;
        if (!topologyModel.prepare(topology) || topologyModel.activeModes(count - 1) < 4)
        {
            std::fprintf(stderr, "FAILED: valid course cardinality %zu was not prepared\n", count);
            return 9;
        }
        for (std::size_t unused = count; unused < CoupledPianoCourse::maximumStrings; ++unused)
            if (topologyModel.activeModes(unused) != 0)
                return 10;
    }

    CoupledPianoCourse course;
    if (!course.prepare(p) || course.activeModes(0) < 4 || course.internalSubsteps() < 1)
    {
        std::fprintf(stderr, "FAILED: prepare or mode allocation\n");
        return 1;
    }
    for (int factor = 2; factor <= 4; factor *= 2)
    {
        auto refined = p;
        refined.integrationOversampling = factor;
        CoupledPianoCourse refinedModel;
        if (!refinedModel.prepare(refined)
            || refinedModel.internalSubsteps() != course.internalSubsteps() * factor)
        {
            std::fprintf(stderr, "FAILED: internal substep count did not scale by %d\n", factor);
            return 13;
        }
    }

    // Verify the implementation's modal frequencies against the independent
    // stiff-string dispersion relation for every unison string and first modes.
    for (std::size_t s = 0; s < 3; ++s)
        for (std::size_t n = 1; n <= 8; ++n)
        {
            const auto& sp = p.strings[s];
            const auto k = static_cast<double>(n) * 3.14159265358979323846 / sp.lengthMetres;
            const auto expected = std::sqrt((sp.tensionNewtons / sp.linearDensityKgPerMetre) * k * k
                + (sp.bendingStiffnessNm2 / sp.linearDensityKgPerMetre) * k * k * k * k)
                * sp.detuningRatio / (2.0 * 3.14159265358979323846);
            const auto actual = course.modalFrequencyHz(s, n - 1);
            if (std::abs(actual - expected) > expected * 1.0e-12)
            {
                std::fprintf(stderr, "FAILED: modal frequency mismatch string=%zu mode=%zu expected=%.12g actual=%.12g\n", s, n, expected, actual);
                return 7;
            }
        }
    if (course.modalFrequencyHz(3, 0) != 0.0 || course.modalFrequencyHz(0, 99) != 0.0)
        return 8;

    // State-only restore must reproduce the same next sample without copying
    // the immutable modal coefficients on every coupling replay.
    {
        CoupledPianoCourse source, workspace;
        if (!source.prepare(p) || !workspace.prepare(p))
            return 46;
        source.setDissipationLedgerEnabled(true);
        workspace.setDissipationLedgerEnabled(true);
        source.strike(2.35);
        source.setExternalBoardPortState(1.7e-5, -0.013);
        for (int sample = 0; sample < 96; ++sample)
            (void) source.renderOneSample();
        source.release();
        source.setDamperContactTarget(0.42);
        if (!workspace.copyDynamicStateFrom(source))
        {
            std::fprintf(stderr, "FAILED: compatible course workspace rejected dynamic state restore\n");
            return 47;
        }
        const auto sourceContactAudit = source.lastSampleHammerContactEnergyAudit();
        const auto workspaceContactAudit = workspace.lastSampleHammerContactEnergyAudit();
        if (sourceContactAudit.finitePatchModalForceMismatchWorkJoules
                != workspaceContactAudit.finitePatchModalForceMismatchWorkJoules
            || sourceContactAudit.unilateralContactForceMismatchWorkJoules
                != workspaceContactAudit.unilateralContactForceMismatchWorkJoules
            || sourceContactAudit.feltPotentialRemovedAtForceSeparationJoules
                != workspaceContactAudit.feltPotentialRemovedAtForceSeparationJoules)
        {
            std::fprintf(stderr, "FAILED: dynamic-state restore lost hammer-contact energy audit snapshot\\n");
            return 70;
        }
        const auto sourceOutput = source.renderOneSample();
        const auto workspaceOutput = workspace.renderOneSample();
        const auto outputScale = std::max(
            std::abs(sourceOutput), std::abs(workspaceOutput));
        const auto energyScale = std::max(
            source.storedEnergyJoules(), workspace.storedEnergyJoules());
        if (std::abs(sourceOutput - workspaceOutput)
                > std::max(1.0e-15, outputScale * 1.0e-13)
            || std::abs(source.storedEnergyJoules() - workspace.storedEnergyJoules())
                > std::max(1.0e-18, energyScale * 1.0e-13)
            || source.bridgeContactForceNewtons()
                != workspace.bridgeContactForceNewtons()
            || source.hammerContactForceNewtons()
                != workspace.hammerContactForceNewtons()
            || source.lastSampleDissipationWorkJoules().totalJoules()
                != workspace.lastSampleDissipationWorkJoules().totalJoules())
        {
            std::fprintf(stderr, "FAILED: dynamic course restore changed the physical continuation\n");
            return 48;
        }
        std::printf("Dynamic course-state restore regression: continuation and force state match.\n");
    }

    // Compare the same physical initial-value problem at 1x, 2x and 4x
    // internal integration rates. The 4x trajectory is the numerical
    // reference; refinement must reduce the complete bridge-velocity error.
    constexpr std::size_t convergenceSamples = 2400;
    const auto renderTrajectory = [&](int oversampling)
    {
        auto parameters = p;
        parameters.integrationOversampling = oversampling;
        CoupledPianoCourse model;
        if (!model.prepare(parameters))
            return std::array<double, convergenceSamples> {};
        model.strike(2.0);
        std::array<double, convergenceSamples> trajectory {};
        for (std::size_t i = 0; i < convergenceSamples; ++i)
            trajectory[i] = model.renderOneSample();
        return trajectory;
    };
    const auto trajectory1x = renderTrajectory(1);
    const auto trajectory2x = renderTrajectory(2);
    const auto trajectory4x = renderTrajectory(4);
    double error1x = 0.0, error2x = 0.0, referenceNorm = 0.0;
    for (std::size_t i = 0; i < convergenceSamples; ++i)
    {
        const auto d1 = trajectory1x[i] - trajectory4x[i];
        const auto d2 = trajectory2x[i] - trajectory4x[i];
        error1x += d1 * d1;
        error2x += d2 * d2;
        referenceNorm += trajectory4x[i] * trajectory4x[i];
    }
    error1x = std::sqrt(error1x / std::max(referenceNorm, 1.0e-24));
    error2x = std::sqrt(error2x / std::max(referenceNorm, 1.0e-24));
    std::printf("Coupled-course temporal convergence (mechanics only): relative-error-1x=%.9g relative-error-2x=%.9g\n",
        error1x, error2x);
    if (!std::isfinite(error1x) || !std::isfinite(error2x)
        || error1x <= 1.0e-10 || error2x >= error1x * 0.8)
    {
        std::fprintf(stderr, "FAILED: refining the coupled-course time step did not converge\n");
        return 11;
    }

    // The shared soundboard advances once per output sample, while the
    // course resolves the interface force at its internal substeps. Verify
    // that the exported board load is the substep-integrated sample average,
    // not merely the final substep's instantaneous force.
    auto externalPortParameters = p;
    externalPortParameters.bridgeContactStiffnessNPerM = 4.8e5;
    externalPortParameters.bridgeContactDampingNsPerM = 2.5;
    CoupledPianoCourse externalPortCourse;
    if (!externalPortCourse.prepare(externalPortParameters))
        return 39;
    // strike() resets the complete course, including any previously
    // configured external port. Establish the port after striking so the
    // regression actually exercises the production external-board path.
    externalPortCourse.strike(2.0);
    externalPortCourse.setExternalBoardPortState(-1.0e-4, 1.0e-3);
    (void) externalPortCourse.renderOneSample();
    const auto sampleAverageReaction =
        externalPortCourse.bridgeContactForceSampleAverageNewtons();
    const auto coursePortWork = externalPortCourse.bridgeContactCoursePortWorkJoules();
    const auto boardPortWork = externalPortCourse.bridgeContactBoardPortWorkJoules();
    const auto relativePortWork = externalPortCourse.bridgeContactRelativePortWorkJoules();
    const auto workIdentityResidual = coursePortWork + boardPortWork + relativePortWork;
    if (!std::isfinite(sampleAverageReaction) || sampleAverageReaction <= 0.0
        || !std::isfinite(externalPortCourse.bridgeContactForceNewtons())
        || !std::isfinite(coursePortWork) || !std::isfinite(boardPortWork)
        || !std::isfinite(relativePortWork) || std::abs(boardPortWork) <= 1.0e-18
        || std::abs(workIdentityResidual) > 1.0e-12
            * std::max({1.0e-18, std::abs(coursePortWork),
                std::abs(boardPortWork), std::abs(relativePortWork)}))
    {
        std::fprintf(stderr, "FAILED: external bridge port work ledger identity was invalid\n");
        return 40;
    }

    // A tiny soundboard-port velocity beside the much larger course bridge
    // velocity used to be lost by reconstructing v_board as
    // v_course - (v_course - v_board). The work ledger must retain the exact
    // externally supplied velocity even under this scale separation.
    CoupledPianoCourse smallPortVelocityCourse;
    if (!smallPortVelocityCourse.prepare(externalPortParameters))
        return 43;
    smallPortVelocityCourse.strike(2.0);
    constexpr double smallBoardVelocity = 1.0e-8;
    smallPortVelocityCourse.setExternalBoardPortState(
        -1.0e-4, smallBoardVelocity);
    (void) smallPortVelocityCourse.renderOneSample();
    const auto smallVelocityAverageForce =
        smallPortVelocityCourse.bridgeContactForceSampleAverageNewtons();
    const auto smallVelocityMeasuredWork =
        smallPortVelocityCourse.bridgeContactBoardPortWorkJoules();
    const auto smallVelocityExpectedWork =
        smallVelocityAverageForce * smallBoardVelocity / externalPortParameters.sampleRate;
    if (!std::isfinite(smallVelocityMeasuredWork)
        || !std::isfinite(smallVelocityExpectedWork)
        || std::abs(smallVelocityMeasuredWork - smallVelocityExpectedWork)
            > 5.0e-12 * std::max(1.0e-30, std::abs(smallVelocityExpectedWork)))
    {
        std::fprintf(stderr,
            "FAILED: small external board velocity lost in port-work ledger; expected=%.12g J measured=%.12g J\n",
            smallVelocityExpectedWork, smallVelocityMeasuredWork);
        return 44;
    }

    // Full production-size sample ledger: one actual three-string course
    // coupled to the production 48-mode orthotropic soundboard. The course
    // stores its interface spring against the midpoint board state supplied
    // during the current sample; for the boundary energy balance below, replace
    // that term with the actual soundboard endpoint displacement on each side
    // of the sample. This preserves the physical spring energy at common times.
    {
        struct ProductionEnergyAudit
        {
            bool valid = false;
            int maximumIterations = 0;
            double maximumIterationForceResidual = 0.0;
            double maximumConvergedForceResidual = 0.0;
            double maximumGlobalResidualJoules = 0.0;
            double accumulatedAbsoluteGlobalResidualJoules = 0.0;
            double accumulatedSignedGlobalResidualJoules = 0.0;
            double accumulatedExplainedContactResidualJoules = 0.0;
            double maximumAdjustedResidualJoules = 0.0;
            double accumulatedAbsoluteAdjustedResidualJoules = 0.0;
            double maximumBoardCourseWorkMismatchJoules = 0.0;
            double accumulatedAbsoluteBoardCourseWorkMismatchJoules = 0.0;
            double totalCourseDissipationJoules = 0.0;
            double totalBoardDissipationJoules = 0.0;
        };

        const auto runProductionEnergyAudit = [&](int oversampling)
        {
            using Soundboard = gameand::physics::Soundboard;
            using ZoneForces = Soundboard::BridgeZoneForces;
            ProductionEnergyAudit result {};
            constexpr double bridgeContactStiffness = 4.8e5;
            constexpr double bridgeContactDamping = 0.0;
            constexpr double keyPosition = 48.0 / 87.0;
            constexpr int samples = 1024;
            constexpr int maximumPortIterations = 32;
            constexpr double portSolveRelativeTolerance = 1.0e-13;

            auto parameters = p;
            parameters.integrationOversampling = oversampling;
            parameters.bridgeContactStiffnessNPerM = bridgeContactStiffness;
            parameters.bridgeContactDampingNsPerM = bridgeContactDamping;
            parameters.boardModeCount = 0;
            parameters.feltRelaxationSeconds = 0.0;
            parameters.feltHysteresisRatio = 0.0;
            parameters.bridgeLossPerSecond = 0.0;
            for (auto& string : parameters.strings)
            {
                string.sigma0PerSecond = 0.0;
                string.sigma1MetresSquaredPerSecond = 0.0;
                string.damperStrength = 0.0;
            }

            CoupledPianoCourse courseModel, trialModel;
            Soundboard board;
            if (!courseModel.prepare(parameters)
                || !trialModel.prepare(parameters)
                || !board.prepare(parameters.sampleRate))
                return result;
            board.reset();
            board.setDiscreteEnergyLedgerEnabled(true);
            courseModel.setDissipationLedgerEnabled(true);
            trialModel.setDissipationLedgerEnabled(true);
            courseModel.strike(2.0);
            // strike() clears external port state; establish the initial board
            // endpoint only after the hammer launch.
            courseModel.setExternalBoardPortState(
                board.bridgeDisplacementAt(keyPosition),
                board.bridgeVelocityAt(keyPosition));

            const auto correctedCourseEnergy = [&](const CoupledPianoCourse& model)
            {
                const auto heldRelative = model.bridgeDisplacementMetres()
                    - model.boardPointDisplacementMetres();
                const auto boundaryRelative = model.bridgeDisplacementMetres()
                    - board.bridgeDisplacementAt(keyPosition);
                // storedEnergyJoules() contains the interface spring using the
                // held midpoint. Replace only that term with endpoint storage.
                return model.storedEnergyJoules()
                    + 0.5 * bridgeContactStiffness
                        * (boundaryRelative * boundaryRelative
                            - heldRelative * heldRelative);
            };

            ZoneForces previousForceGuess {};
            for (int sample = 0; sample < samples; ++sample)
            {
                const auto courseEnergyBefore = correctedCourseEnergy(courseModel);
                const auto boardEnergyBefore =
                    board.modalDiscreteStorageDiagnosticJoules();
                const auto boardWorkBefore =
                    board.modalDiscreteInputWorkDiagnosticJoules();
                const auto boardLossBefore =
                    board.modalDiscreteDissipationDiagnosticJoules();

                auto forceGuess = previousForceGuess;
                ZoneForces measuredForces {};
                ZoneForces previousForceInput {};
                ZoneForces previousResidual {};
                bool havePreviousResidual = false;
                bool converged = false;
                double forceResidual = 0.0;

                for (int iteration = 0; iteration < maximumPortIterations; ++iteration)
                {
                    const auto inputForces = forceGuess;
                    const auto portStates = board.nextSampleBridgePortStates(inputForces);
                    measuredForces.fill(0.0);
                    if (!trialModel.copyDynamicStateFrom(courseModel))
                        return result;
                    const auto portState = board.nextSamplePortStateAt(
                        keyPosition, portStates);
                    trialModel.setExternalBoardPortState(
                        portState.midpointDisplacementMetres,
                        portState.discreteVelocityMetresPerSecond);
                    (void) trialModel.renderOneSample();
                    Soundboard::distributeBridgeForce(measuredForces,
                        trialModel.bridgeContactForceSampleAverageNewtons(),
                        keyPosition);

                    ZoneForces residualVector {};
                    forceResidual = 0.0;
                    double forceScale = 1.0;
                    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
                    {
                        residualVector[zone] = measuredForces[zone] - inputForces[zone];
                        forceResidual = std::max(forceResidual,
                            std::abs(residualVector[zone]));
                        forceScale = std::max(forceScale, std::abs(measuredForces[zone]));
                    }
                    result.maximumIterations = std::max(result.maximumIterations,
                        iteration + 1);
                    result.maximumIterationForceResidual = std::max(
                        result.maximumIterationForceResidual, forceResidual);
                    if (forceResidual <= portSolveRelativeTolerance * forceScale)
                    {
                        result.maximumConvergedForceResidual = std::max(
                            result.maximumConvergedForceResidual, forceResidual);
                        converged = true;
                        break;
                    }

                    auto nextForceGuess = measuredForces;
                    if (havePreviousResidual)
                    {
                        double residualDotDifference = 0.0;
                        double residualDifferenceSquared = 0.0;
                        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
                        {
                            const auto difference =
                                residualVector[zone] - previousResidual[zone];
                            residualDotDifference += residualVector[zone] * difference;
                            residualDifferenceSquared += difference * difference;
                        }
                        if (residualDifferenceSquared > 1.0e-30)
                        {
                            const auto gamma = residualDotDifference
                                / residualDifferenceSquared;
                            if (std::isfinite(gamma) && std::abs(gamma) <= 2.0)
                            {
                                auto candidate = measuredForces;
                                double maximumCorrection = 0.0;
                                bool finiteCandidate = true;
                                for (std::size_t zone = 0;
                                     zone < Soundboard::bridgeZoneCount; ++zone)
                                {
                                    const auto inputDifference = inputForces[zone]
                                        - previousForceInput[zone];
                                    const auto correction = gamma
                                        * (inputDifference + residualVector[zone]
                                            - previousResidual[zone]);
                                    candidate[zone] -= correction;
                                    maximumCorrection = std::max(maximumCorrection,
                                        std::abs(correction));
                                    finiteCandidate = finiteCandidate
                                        && std::isfinite(candidate[zone]);
                                }
                                if (finiteCandidate
                                    && maximumCorrection <= 2.0 * forceResidual)
                                    nextForceGuess = candidate;
                            }
                        }
                    }
                    previousForceInput = inputForces;
                    previousResidual = residualVector;
                    havePreviousResidual = true;
                    forceGuess = nextForceGuess;
                }

                if (!converged || !courseModel.copyDynamicStateFrom(trialModel))
                    return result;

                for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
                {
                    const auto zonePosition = (static_cast<double>(zone) + 0.5)
                        / static_cast<double>(Soundboard::bridgeZoneCount);
                    board.addBridgeForce(measuredForces[zone], zonePosition);
                }
                (void) board.render();
                previousForceGuess = measuredForces;

                const auto courseEnergyAfter = correctedCourseEnergy(courseModel);
                const auto boardEnergyAfter =
                    board.modalDiscreteStorageDiagnosticJoules();
                const auto boardWorkAfter =
                    board.modalDiscreteInputWorkDiagnosticJoules();
                const auto boardLossAfter =
                    board.modalDiscreteDissipationDiagnosticJoules();
                const auto courseDissipation =
                    courseModel.lastSampleDissipationWorkJoules().totalJoules();
                const auto boardDissipation = boardLossAfter - boardLossBefore;
                const auto boardInputWork = boardWorkAfter - boardWorkBefore;
                const auto courseBoardWork =
                    courseModel.bridgeContactBoardPortWorkJoules();
                const auto boardCourseWorkMismatch = boardInputWork - courseBoardWork;

                const auto energyChange = courseEnergyAfter + boardEnergyAfter
                    - courseEnergyBefore - boardEnergyBefore;
                const auto globalResidual = energyChange
                    + courseDissipation + boardDissipation;
                const auto contactAudit =
                    courseModel.lastSampleHammerContactEnergyAudit();
                const auto explainedContactResidual =
                    contactAudit.explainedImpactResidualJoules();
                const auto adjustedResidual = globalResidual - explainedContactResidual;

                if (!std::isfinite(courseEnergyBefore)
                    || !std::isfinite(courseEnergyAfter)
                    || !std::isfinite(boardEnergyBefore)
                    || !std::isfinite(boardEnergyAfter)
                    || !std::isfinite(courseDissipation)
                    || !std::isfinite(boardDissipation)
                    || !std::isfinite(boardInputWork)
                    || !std::isfinite(courseBoardWork)
                    || !std::isfinite(globalResidual)
                    || !std::isfinite(explainedContactResidual)
                    || !std::isfinite(adjustedResidual))
                    return result;

                result.maximumGlobalResidualJoules = std::max(
                    result.maximumGlobalResidualJoules, std::abs(globalResidual));
                result.accumulatedAbsoluteGlobalResidualJoules +=
                    std::abs(globalResidual);
                result.accumulatedSignedGlobalResidualJoules += globalResidual;
                result.accumulatedExplainedContactResidualJoules +=
                    explainedContactResidual;
                result.maximumAdjustedResidualJoules = std::max(
                    result.maximumAdjustedResidualJoules, std::abs(adjustedResidual));
                result.accumulatedAbsoluteAdjustedResidualJoules +=
                    std::abs(adjustedResidual);
                result.maximumBoardCourseWorkMismatchJoules = std::max(
                    result.maximumBoardCourseWorkMismatchJoules,
                    std::abs(boardCourseWorkMismatch));
                result.accumulatedAbsoluteBoardCourseWorkMismatchJoules +=
                    std::abs(boardCourseWorkMismatch);
                result.totalCourseDissipationJoules += courseDissipation;
                result.totalBoardDissipationJoules += boardDissipation;
            }
            result.valid = true;
            return result;
        };

        const auto audit1x = runProductionEnergyAudit(1);
        const auto audit2x = runProductionEnergyAudit(2);
        const auto audit4x = runProductionEnergyAudit(4);
        for (const auto& audit : { audit1x, audit2x, audit4x })
            if (!audit.valid)
            {
                std::fprintf(stderr,
                    "FAILED: production course/48-mode board energy diagnostic did not "
                    "complete or produced a non-finite quantity\n");
                return 53;
            }

        std::printf(
            "Production 3-string/48-mode course-board sample energy audit "
            "(1024 samples; 1x/2x/4x):\n"
            "  max-global=%.9g/%.9g/%.9g J, accumulated-abs=%.9g/%.9g/%.9g J, "
            "accumulated-signed=%.9g/%.9g/%.9g J\n"
            "  explained-contact=%.9g/%.9g/%.9g J, max-adjusted=%.9g/%.9g/%.9g J, "
            "accumulated-adjusted-abs=%.9g/%.9g/%.9g J\n"
            "  max-board/course-work-mismatch=%.9g/%.9g/%.9g J, "
            "accumulated-work-mismatch-abs=%.9g/%.9g/%.9g J\n"
            "  course-loss=%.9g/%.9g/%.9g J, board-loss=%.9g/%.9g/%.9g J, "
            "max-fixed-point-iterations=%d/%d/%d, "
            "max-iteration-force-residual=%.9g/%.9g/%.9g N, "
            "max-converged-force-residual=%.9g/%.9g/%.9g N\n",
            audit1x.maximumGlobalResidualJoules,
            audit2x.maximumGlobalResidualJoules,
            audit4x.maximumGlobalResidualJoules,
            audit1x.accumulatedAbsoluteGlobalResidualJoules,
            audit2x.accumulatedAbsoluteGlobalResidualJoules,
            audit4x.accumulatedAbsoluteGlobalResidualJoules,
            audit1x.accumulatedSignedGlobalResidualJoules,
            audit2x.accumulatedSignedGlobalResidualJoules,
            audit4x.accumulatedSignedGlobalResidualJoules,
            audit1x.accumulatedExplainedContactResidualJoules,
            audit2x.accumulatedExplainedContactResidualJoules,
            audit4x.accumulatedExplainedContactResidualJoules,
            audit1x.maximumAdjustedResidualJoules,
            audit2x.maximumAdjustedResidualJoules,
            audit4x.maximumAdjustedResidualJoules,
            audit1x.accumulatedAbsoluteAdjustedResidualJoules,
            audit2x.accumulatedAbsoluteAdjustedResidualJoules,
            audit4x.accumulatedAbsoluteAdjustedResidualJoules,
            audit1x.maximumBoardCourseWorkMismatchJoules,
            audit2x.maximumBoardCourseWorkMismatchJoules,
            audit4x.maximumBoardCourseWorkMismatchJoules,
            audit1x.accumulatedAbsoluteBoardCourseWorkMismatchJoules,
            audit2x.accumulatedAbsoluteBoardCourseWorkMismatchJoules,
            audit4x.accumulatedAbsoluteBoardCourseWorkMismatchJoules,
            audit1x.totalCourseDissipationJoules,
            audit2x.totalCourseDissipationJoules,
            audit4x.totalCourseDissipationJoules,
            audit1x.totalBoardDissipationJoules,
            audit2x.totalBoardDissipationJoules,
            audit4x.totalBoardDissipationJoules,
            audit1x.maximumIterations, audit2x.maximumIterations,
            audit4x.maximumIterations,
            audit1x.maximumIterationForceResidual,
            audit2x.maximumIterationForceResidual,
            audit4x.maximumIterationForceResidual,
            audit1x.maximumConvergedForceResidual,
            audit2x.maximumConvergedForceResidual,
            audit4x.maximumConvergedForceResidual);
    }

    course.strike(2.0);
    const auto initial = course.storedEnergyJoules();
    double minEnergy = initial, maxEnergy = initial, peakForce = 0.0, peakBridge = 0.0;
    double peakBridgeDrive = 0.0;
    for (int i = 0; i < 24000; ++i)
    {
        course.renderOneSample();
        const auto e = course.storedEnergyJoules();
        if (!std::isfinite(e) || e < 0.0)
        {
            std::fprintf(stderr, "FAILED: non-finite or negative stored energy at sample %d\n", i);
            return 2;
        }
        minEnergy = std::min(minEnergy, e);
        maxEnergy = std::max(maxEnergy, e);
        peakForce = std::max(peakForce, course.hammerContactForceNewtons());
        peakBridge = std::max(peakBridge, std::abs(course.bridgeVelocityMetresPerSecond()));
        peakBridgeDrive = std::max(peakBridgeDrive, std::abs(course.bridgeDriveForceNewtons()));
    }
    const auto range = (maxEnergy - minEnergy) / std::max(initial, 1.0e-12);
    std::printf("Lossless coupled-course diagnostic (FAILED pending soundboard/radiation and piano validation): strings=3 modes=%zu/%zu/%zu substeps=%d initial-energy=%.9g range=%.9g peak-hammer-force=%.9g peak-bridge-velocity=%.9g peak-bridge-drive=%.9g\n",
        course.activeModes(0), course.activeModes(1), course.activeModes(2),
        course.internalSubsteps(), initial, range, peakForce, peakBridge, peakBridgeDrive);
    if (peakForce <= 0.0 || peakBridge <= 0.0 || peakBridgeDrive <= 0.0 || range > 0.02)
    {
        std::fprintf(stderr, "FAILED: contact, bridge motion, or lossless energy-convergence regression\n");
        return 3;
    }

    // After the hammer separates, the lossless course should exhibit
    // bounded discrete-time energy error. Measure that free-flight envelope
    // independently at 1x/2x/4x internal refinement so contact energy exchange
    // does not hide the integrator's long-term conservative behavior.
    const auto freeFlightEnergyRange = [&](int oversampling)
    {
        auto parameters = p;
        parameters.integrationOversampling = oversampling;
        CoupledPianoCourse model;
        if (!model.prepare(parameters))
            return std::numeric_limits<double>::quiet_NaN();
        model.strike(2.0);
        int contactSamples = 0;
        while (model.hammerContactActive() && contactSamples < 24000)
        {
            (void) model.renderOneSample();
            ++contactSamples;
        }
        if (model.hammerContactActive())
            return std::numeric_limits<double>::quiet_NaN();

        const auto referenceEnergy = model.storedEnergyJoules();
        if (!std::isfinite(referenceEnergy) || referenceEnergy <= 0.0)
            return std::numeric_limits<double>::quiet_NaN();
        auto minimumEnergy = referenceEnergy;
        auto maximumEnergy = referenceEnergy;
        for (int sample = 0; sample < 12000; ++sample)
        {
            (void) model.renderOneSample();
            const auto energy = model.storedEnergyJoules();
            if (!std::isfinite(energy) || energy < 0.0)
                return std::numeric_limits<double>::quiet_NaN();
            minimumEnergy = std::min(minimumEnergy, energy);
            maximumEnergy = std::max(maximumEnergy, energy);
        }
        return (maximumEnergy - minimumEnergy) / referenceEnergy;
    };
    const auto freeEnergyRange1x = freeFlightEnergyRange(1);
    const auto freeEnergyRange2x = freeFlightEnergyRange(2);
    const auto freeEnergyRange4x = freeFlightEnergyRange(4);
    std::printf("Lossless post-contact free-flight energy envelope: range-1x=%.9g range-2x=%.9g range-4x=%.9g\n",
        freeEnergyRange1x, freeEnergyRange2x, freeEnergyRange4x);
    if (!std::isfinite(freeEnergyRange1x) || !std::isfinite(freeEnergyRange2x)
        || !std::isfinite(freeEnergyRange4x))
    {
        std::fprintf(stderr, "FAILED: post-contact free-flight energy diagnostic was non-finite\n");
        return 41;
    }

    // Synchronized single-course / modal-board reference gate. Unlike the
    // production sample-held external port, these board modes are advanced
    // on the same internal substep grid as the course. The combined stored
    // energy includes both subsystems and the bridge-contact spring; in this
    // deliberately lossless case its bounded numerical envelope must shrink
    // under temporal refinement.
    const auto synchronizedBoardEnergyRange = [&](int oversampling)
    {
        auto parameters = p;
        parameters.integrationOversampling = oversampling;
        parameters.boardModeCount = 2;
        parameters.boardModes[0] = { 92.0, 0.0, 0.35, 0.8 };
        parameters.boardModes[1] = { 237.0, 0.0, 0.18, -0.35 };
        parameters.bridgeContactStiffnessNPerM = 4.8e5;
        parameters.bridgeContactDampingNsPerM = 0.0;
        CoupledPianoCourse model;
        if (!model.prepare(parameters))
            return std::numeric_limits<double>::quiet_NaN();
        model.strike(2.0);
        int contactSamples = 0;
        while (model.hammerContactActive() && contactSamples < 24000)
        {
            (void) model.renderOneSample();
            ++contactSamples;
        }
        if (model.hammerContactActive())
            return std::numeric_limits<double>::quiet_NaN();
        const auto referenceEnergy = model.storedEnergyJoules();
        if (!std::isfinite(referenceEnergy) || referenceEnergy <= 0.0)
            return std::numeric_limits<double>::quiet_NaN();
        auto minimumEnergy = referenceEnergy;
        auto maximumEnergy = referenceEnergy;
        for (int sample = 0; sample < 12000; ++sample)
        {
            (void) model.renderOneSample();
            const auto energy = model.storedEnergyJoules();
            if (!std::isfinite(energy) || energy <= 0.0)
                return std::numeric_limits<double>::quiet_NaN();
            minimumEnergy = std::min(minimumEnergy, energy);
            maximumEnergy = std::max(maximumEnergy, energy);
        }
        return (maximumEnergy - minimumEnergy) / referenceEnergy;
    };
    const auto synchronizedEnergyRange1x = synchronizedBoardEnergyRange(1);
    const auto synchronizedEnergyRange2x = synchronizedBoardEnergyRange(2);
    const auto synchronizedEnergyRange4x = synchronizedBoardEnergyRange(4);
    std::printf("Synchronized lossless course/board energy envelope: range-1x=%.9g range-2x=%.9g range-4x=%.9g\n",
        synchronizedEnergyRange1x, synchronizedEnergyRange2x, synchronizedEnergyRange4x);
    if (!std::isfinite(synchronizedEnergyRange1x)
        || !std::isfinite(synchronizedEnergyRange2x)
        || !std::isfinite(synchronizedEnergyRange4x)
        || synchronizedEnergyRange1x <= 0.0
        || synchronizedEnergyRange4x >= synchronizedEnergyRange1x * 0.9)
    {
        std::fprintf(stderr, "FAILED: synchronized course/board energy envelope did not improve under refinement\n");
        return 42;
    }

    // Measure the actual CoupledPianoCourse internal board-port spring
    // work against its stored interface potential. This is not the reduced
    // point-mass reference above: it retains the course's full string modal
    // state, shared bridge, and its own synchronized modal-board coordinates.
    // The trapezoidal port-work quadrature and velocity-Verlet position drift
    // need not close exactly at finite step size, so record the residual at
    // 1x/2x/4x rather than imposing an unmeasured conservation threshold.
    const auto synchronizedCoursePortWorkResidual = [&](int oversampling)
    {
        auto parameters = p;
        parameters.integrationOversampling = oversampling;
        parameters.boardModeCount = 2;
        parameters.boardModes[0] = { 92.0, 0.0, 0.35, 0.8 };
        parameters.boardModes[1] = { 237.0, 0.0, 0.18, -0.35 };
        parameters.bridgeContactStiffnessNPerM = 4.8e5;
        parameters.bridgeContactDampingNsPerM = 0.0;
        CoupledPianoCourse model;
        const auto invalid = std::numeric_limits<double>::quiet_NaN();
        if (!model.prepare(parameters))
            return std::array<double, 2> { invalid, invalid };
        model.strike(2.0);
        int contactSamples = 0;
        while (model.hammerContactActive() && contactSamples < 24000)
        {
            (void) model.renderOneSample();
            ++contactSamples;
        }
        if (model.hammerContactActive())
            return std::array<double, 2> { invalid, invalid };

        double maximumResidual = 0.0;
        double accumulatedAbsoluteResidual = 0.0;
        for (int sample = 0; sample < 12000; ++sample)
        {
            const auto oldRelative = model.bridgeDisplacementMetres()
                - model.boardPointDisplacementMetres();
            const auto oldSpringEnergy = 0.5
                * parameters.bridgeContactStiffnessNPerM
                * oldRelative * oldRelative;
            (void) model.renderOneSample();
            const auto newRelative = model.bridgeDisplacementMetres()
                - model.boardPointDisplacementMetres();
            const auto newSpringEnergy = 0.5
                * parameters.bridgeContactStiffnessNPerM
                * newRelative * newRelative;
            const auto portWork = model.bridgeContactRelativePortWorkJoules();
            const auto residual = (newSpringEnergy - oldSpringEnergy) - portWork;
            if (!std::isfinite(residual) || !std::isfinite(newSpringEnergy))
                return std::array<double, 2> { invalid, invalid };
            maximumResidual = std::max(maximumResidual, std::abs(residual));
            accumulatedAbsoluteResidual += std::abs(residual);
        }
        return std::array<double, 2> { maximumResidual, accumulatedAbsoluteResidual };
    };
    const auto coursePortWork1x = synchronizedCoursePortWorkResidual(1);
    const auto coursePortWork2x = synchronizedCoursePortWorkResidual(2);
    const auto coursePortWork4x = synchronizedCoursePortWorkResidual(4);
    for (const auto& result : { coursePortWork1x, coursePortWork2x, coursePortWork4x })
        if (!std::isfinite(result[0]) || !std::isfinite(result[1]))
            return 51;
    std::printf(
        "Full-course internal board-port spring work residual (max/accumulated absolute J): "
        "1x=%.9g/%.9g; 2x=%.9g/%.9g; 4x=%.9g/%.9g\n",
        coursePortWork1x[0], coursePortWork1x[1],
        coursePortWork2x[0], coursePortWork2x[1],
        coursePortWork4x[0], coursePortWork4x[1]);

    // This residual compares the exact change in the course's internal
    // bridge-contact spring potential with substep-integrated relative port
    // work. It is a local convergence check, not a global energy-conservation
    // claim. Refinement must reduce both worst-step and accumulated residuals.
    const auto maxResidualRatio2x = coursePortWork2x[0]
        / std::max(coursePortWork1x[0], 1.0e-30);
    const auto maxResidualRatio4x = coursePortWork4x[0]
        / std::max(coursePortWork2x[0], 1.0e-30);
    const auto accumulatedResidualRatio2x = coursePortWork2x[1]
        / std::max(coursePortWork1x[1], 1.0e-30);
    const auto accumulatedResidualRatio4x = coursePortWork4x[1]
        / std::max(coursePortWork2x[1], 1.0e-30);
    if (!(maxResidualRatio2x < 0.65 && maxResidualRatio4x < 0.65
        && accumulatedResidualRatio2x < 0.65
        && accumulatedResidualRatio4x < 0.65))
    {
        std::fprintf(stderr,
            "FAILED: internal board-port spring work residual did not converge; "
            "max ratios=%.9g/%.9g accumulated ratios=%.9g/%.9g\n",
            maxResidualRatio2x, maxResidualRatio4x,
            accumulatedResidualRatio2x, accumulatedResidualRatio4x);
        return 52;
    }
    std::printf(
        "Internal board-port spring work refinement ratios (2x/1x, 4x/2x): "
        "max=%.9g/%.9g accumulated=%.9g/%.9g\n",
        maxResidualRatio2x, maxResidualRatio4x,
        accumulatedResidualRatio2x, accumulatedResidualRatio4x);

    // The previous total energy residual did not reduce at 1x/2x/4x.
    // Split the same trajectory at the first no-force hammer sample so the
    // impact/contact residual can be distinguished from free-decay damping.
    // This remains a diagnostic only; no conservation tolerance is invented.
    {
        auto lossless = p;
        lossless.bridgeLossPerSecond = 0.0;
        lossless.feltHysteresisRatio = 0.0;
        lossless.boardModeCount = 0;
        lossless.bridgeContactStiffnessNPerM = 0.0;
        lossless.bridgeContactDampingNsPerM = 0.0;
        for (auto& string : lossless.strings)
        {
            string.sigma0PerSecond = 0.0;
            string.sigma1MetresSquaredPerSecond = 0.0;
            string.damperStrength = 0.0;
        }
        CoupledPianoCourse losslessModel;
        if (!losslessModel.prepare(lossless))
            return 65;
        losslessModel.setDissipationLedgerEnabled(true);
        losslessModel.strike(2.0);
        for (int sample = 0; sample < 128; ++sample)
            (void) losslessModel.renderOneSample();
        if (losslessModel.lastSampleDissipationWorkJoules().totalJoules() != 0.0)
        {
            std::fprintf(stderr, "FAILED: lossless course reported dissipated work\n");
            return 66;
        }

        struct DissipationRun
        {
            bool valid = false;
            int contactSamples = 0;
            double initialEnergy = 0.0;
            double energyAtSeparation = 0.0;
            double maximumSeparationHalfWidthMetres = 0.0;
            double finalEnergy = 0.0;
            CoupledPianoCourse::DissipationWorkBreakdown impactWork {};
            CoupledPianoCourse::HammerContactEnergyAudit contactAudit {};
            CoupledPianoCourse::DissipationWorkBreakdown freeFlightWork {};
            CoupledPianoCourse::DissipationWorkBreakdown work {};
            double impactResidual = 0.0;
            double freeFlightResidual = 0.0;
            double balanceResidual = 0.0;
        };
        const auto runDissipationAudit = [&](int oversampling)
        {
            auto parameters = p;
            parameters.integrationOversampling = oversampling;
            parameters.bridgeLossPerSecond = 0.35;
            parameters.feltRelaxationSeconds = 0.00025;
            parameters.feltHysteresisRatio = 0.2;
            parameters.boardModeCount = 2;
            parameters.boardModes[0] = { 92.0, 0.02, 0.35, 0.8 };
            parameters.boardModes[1] = { 237.0, 0.015, 0.18, -0.35 };
            parameters.bridgeContactStiffnessNPerM = 4.8e5;
            parameters.bridgeContactDampingNsPerM = 2.5;
            for (auto& string : parameters.strings)
            {
                string.sigma0PerSecond = 0.15;
                string.sigma1MetresSquaredPerSecond = 1.2e-7;
                string.damperStrength = 0.1;
            }
            CoupledPianoCourse model;
            DissipationRun result;
            if (!model.prepare(parameters))
                return result;
            model.setDissipationLedgerEnabled(true);
            model.strike(2.0);
            model.release();
            result.initialEnergy = model.storedEnergyJoules();
            const auto addWork = [](CoupledPianoCourse::DissipationWorkBreakdown& total,
                                    const CoupledPianoCourse::DissipationWorkBreakdown& step)
            {
                total.stringModalDampingJoules += step.stringModalDampingJoules;
                total.bridgeDampingJoules += step.bridgeDampingJoules;
                total.internalBoardModalDampingJoules +=
                    step.internalBoardModalDampingJoules;
                total.bridgeContactDashpotJoules += step.bridgeContactDashpotJoules;
                total.feltMemoryRelaxationJoules +=
                    step.feltMemoryRelaxationJoules;
            };
            const auto validStep = [](const CoupledPianoCourse::DissipationWorkBreakdown& step)
            {
                return std::isfinite(step.totalJoules()) && step.totalJoules() >= 0.0
                    && std::isfinite(step.stringModalDampingJoules)
                    && std::isfinite(step.bridgeDampingJoules)
                    && std::isfinite(step.internalBoardModalDampingJoules)
                    && std::isfinite(step.bridgeContactDashpotJoules)
                    && std::isfinite(step.feltMemoryRelaxationJoules)
                    && step.stringModalDampingJoules >= 0.0
                    && step.bridgeDampingJoules >= 0.0
                    && step.internalBoardModalDampingJoules >= 0.0
                    && step.bridgeContactDashpotJoules >= 0.0
                    && step.feltMemoryRelaxationJoules >= 0.0;
            };
            constexpr int maximumContactSamples = 24000;
            while (model.hammerContactActive()
                && result.contactSamples < maximumContactSamples)
            {
                (void) model.renderOneSample();
                const auto step = model.lastSampleDissipationWorkJoules();
                if (!validStep(step))
                    return result;
                addWork(result.impactWork, step);
                const auto audit = model.lastSampleHammerContactEnergyAudit();
                result.contactAudit.finitePatchModalForceMismatchWorkJoules +=
                    audit.finitePatchModalForceMismatchWorkJoules;
                result.contactAudit.unilateralContactForceMismatchWorkJoules +=
                    audit.unilateralContactForceMismatchWorkJoules;
                result.contactAudit.feltPotentialRemovedAtForceSeparationJoules +=
                    audit.feltPotentialRemovedAtForceSeparationJoules;
                ++result.contactSamples;
            }
            if (model.hammerContactActive())
                return result;
            result.energyAtSeparation = model.storedEnergyJoules();
            for (std::size_t string = 0; string < parameters.stringCount; ++string)
                result.maximumSeparationHalfWidthMetres = std::max(
                    result.maximumSeparationHalfWidthMetres,
                    model.hammerContactHalfWidthMetres(string));
            for (int sample = 0; sample < 12000; ++sample)
            {
                (void) model.renderOneSample();
                const auto step = model.lastSampleDissipationWorkJoules();
                if (!validStep(step))
                    return result;
                addWork(result.freeFlightWork, step);
            }
            result.work = result.impactWork;
            addWork(result.work, result.freeFlightWork);
            result.finalEnergy = model.storedEnergyJoules();
            result.impactResidual = result.energyAtSeparation
                - result.initialEnergy + result.impactWork.totalJoules();
            result.freeFlightResidual = result.finalEnergy
                - result.energyAtSeparation + result.freeFlightWork.totalJoules();
            result.balanceResidual = result.impactResidual
                + result.freeFlightResidual;
            result.valid = std::isfinite(result.initialEnergy)
                && std::isfinite(result.energyAtSeparation)
                && std::isfinite(result.maximumSeparationHalfWidthMetres)
                && std::isfinite(result.finalEnergy)
                && std::isfinite(result.impactResidual)
                && std::isfinite(result.freeFlightResidual)
                && std::isfinite(result.contactAudit.finitePatchModalForceMismatchWorkJoules)
                && std::isfinite(result.contactAudit.unilateralContactForceMismatchWorkJoules)
                && std::isfinite(result.contactAudit.feltPotentialRemovedAtForceSeparationJoules)
                && std::isfinite(result.balanceResidual)
                && result.initialEnergy > 0.0
                && result.work.stringModalDampingJoules > 0.0
                && result.work.bridgeDampingJoules > 0.0
                && result.work.internalBoardModalDampingJoules > 0.0
                && result.work.bridgeContactDashpotJoules > 0.0
                && result.work.feltMemoryRelaxationJoules > 0.0
                && std::isfinite(result.contactAudit.explainedImpactResidualJoules());
            return result;
        };
        const auto loss1x = runDissipationAudit(1);
        const auto loss2x = runDissipationAudit(2);
        const auto loss4x = runDissipationAudit(4);
        if (!loss1x.valid || !loss2x.valid || !loss4x.valid)
        {
            std::fprintf(stderr, "FAILED: modeled course dissipation ledger had a missing, negative or non-finite loss channel\n");
            std::fprintf(stderr,
                "Signed contact audit: 1x patch=%.12g clamp=%.12g removed=%.12g; "
                "2x patch=%.12g clamp=%.12g removed=%.12g; "
                "4x patch=%.12g clamp=%.12g removed=%.12g J\n",
                loss1x.contactAudit.finitePatchModalForceMismatchWorkJoules,
                loss1x.contactAudit.unilateralContactForceMismatchWorkJoules,
                loss1x.contactAudit.feltPotentialRemovedAtForceSeparationJoules,
                loss2x.contactAudit.finitePatchModalForceMismatchWorkJoules,
                loss2x.contactAudit.unilateralContactForceMismatchWorkJoules,
                loss2x.contactAudit.feltPotentialRemovedAtForceSeparationJoules,
                loss4x.contactAudit.finitePatchModalForceMismatchWorkJoules,
                loss4x.contactAudit.unilateralContactForceMismatchWorkJoules,
                loss4x.contactAudit.feltPotentialRemovedAtForceSeparationJoules);
            return 67;
        }
        std::printf(
            "Course dissipation and contact-energy audit (1x/2x/4x): "
            "impact-residual=%.9g/%.9g/%.9g J "
            "patch-work=%.9g/%.9g/%.9g J "
            "unilateral-force-work=%.9g/%.9g/%.9g J "
            "felt-potential-removed=%.9g/%.9g/%.9g J "
            "explained-impact-residual=%.9g/%.9g/%.9g J "
            "unexplained-impact-residual=%.9g/%.9g/%.9g J "
            "free-flight-residual=%.9g/%.9g/%.9g J "
            "total-residual=%.9g/%.9g/%.9g J\n",
            loss1x.impactResidual, loss2x.impactResidual, loss4x.impactResidual,
            loss1x.contactAudit.finitePatchModalForceMismatchWorkJoules,
            loss2x.contactAudit.finitePatchModalForceMismatchWorkJoules,
            loss4x.contactAudit.finitePatchModalForceMismatchWorkJoules,
            loss1x.contactAudit.unilateralContactForceMismatchWorkJoules,
            loss2x.contactAudit.unilateralContactForceMismatchWorkJoules,
            loss4x.contactAudit.unilateralContactForceMismatchWorkJoules,
            loss1x.contactAudit.feltPotentialRemovedAtForceSeparationJoules,
            loss2x.contactAudit.feltPotentialRemovedAtForceSeparationJoules,
            loss4x.contactAudit.feltPotentialRemovedAtForceSeparationJoules,
            loss1x.contactAudit.explainedImpactResidualJoules(),
            loss2x.contactAudit.explainedImpactResidualJoules(),
            loss4x.contactAudit.explainedImpactResidualJoules(),
            loss1x.impactResidual - loss1x.contactAudit.explainedImpactResidualJoules(),
            loss2x.impactResidual - loss2x.contactAudit.explainedImpactResidualJoules(),
            loss4x.impactResidual - loss4x.contactAudit.explainedImpactResidualJoules(),
            loss1x.freeFlightResidual, loss2x.freeFlightResidual,
            loss4x.freeFlightResidual, loss1x.balanceResidual,
            loss2x.balanceResidual, loss4x.balanceResidual);
    }
    // Distributed damper validation: compare the analytic finite-pad
    // dashpot projection against an independent calculation for the first mode.
    auto damperParameters = p;
    damperParameters.damperFallTimeSeconds = 0.015;
    damperParameters.strings[0].damperPosition = 0.14;
    damperParameters.strings[0].damperWidthMetres = 0.02;
    damperParameters.strings[0].damperStrength = 0.1;
    CoupledPianoCourse damperModel;
    if (!damperModel.prepare(damperParameters))
        return 31;
    const auto& damperString = damperParameters.strings[0];
    const auto z0 = std::sqrt(damperString.tensionNewtons
        * damperString.linearDensityKgPerMetre);
    const auto cDamper = 2.0 * z0 * damperString.damperStrength;
    const auto impedanceMatch = 2.0 * z0 / (cDamper + 2.0 * z0);
    const auto k1 = 3.14159265358979323846 / damperString.lengthMetres;
    const auto xDamper = damperString.damperPosition * damperString.lengthMetres;
    const auto padWidth = damperString.damperWidthMetres;
    const auto padAverage = 0.5 - std::cos(2.0 * k1 * xDamper)
        * std::sin(k1 * padWidth) / (2.0 * k1 * padWidth);
    const auto expectedDamperSigma = cDamper
        / (damperString.linearDensityKgPerMetre * damperString.lengthMetres)
        * padAverage * impedanceMatch * impedanceMatch;
    const auto measuredDamperSigma = damperModel.modalDamperDecayRatePerSecond(0, 0);
    if (!std::isfinite(measuredDamperSigma)
        || std::abs(measuredDamperSigma - expectedDamperSigma)
            > std::max(1.0e-12, expectedDamperSigma * 1.0e-10)
        || damperModel.modalDamperDecayRatePerSecond(0, 0)
            == damperModel.modalDamperDecayRatePerSecond(0, 1))
    {
        std::fprintf(stderr, "FAILED: distributed damper modal projection mismatch\n");
        return 32;
    }
    damperModel.strike(2.0);
    if (damperModel.damperContactAmount() != 0.0)
        return 33;
    damperModel.release();
    (void) damperModel.renderOneSample();
    const auto expectedContactAfterSample = 1.0
        - std::exp(-1.0 / (damperParameters.sampleRate
            * damperParameters.damperFallTimeSeconds));
    if (std::abs(damperModel.damperContactAmount() - expectedContactAfterSample)
        > 1.0e-10)
    {
        std::fprintf(stderr, "FAILED: damper fall time did not follow its exponential time constant\n");
        return 34;
    }
    auto undampedParameters = damperParameters;
    undampedParameters.strings[0].damperStrength = 0.0;
    CoupledPianoCourse undampedModel;
    if (!undampedModel.prepare(undampedParameters)
        || undampedModel.modalDamperDecayRatePerSecond(0, 0) != 0.0)
        return 35;

    // Half-pedal and sustain-pedal contact targets use separate lift/fall
    // time constants. A fully depressed pedal must lift a damper that has
    // already begun falling; releasing it must let the damper settle again.
    auto pedalParameters = p;
    pedalParameters.damperFallTimeSeconds = 0.015;
    pedalParameters.damperLiftTimeSeconds = 0.005;
    CoupledPianoCourse pedalCourse;
    if (!pedalCourse.prepare(pedalParameters))
        return 36;
    // prepare() starts with the damper fully seated (contact=1). Moving to
    // half-pedal (target=0.5) is therefore a lift and must use liftTime.
    pedalCourse.setDamperContactTarget(0.5);
    (void) pedalCourse.renderOneSample();
    const auto liftDecay = std::exp(-1.0 / (pedalParameters.sampleRate
        * pedalParameters.damperLiftTimeSeconds));
    const auto halfPedalExpected = 0.5 + 0.5 * liftDecay;
    if (std::abs(pedalCourse.damperContactAmount() - halfPedalExpected) > 1.0e-10)
    {
        std::fprintf(stderr, "FAILED: half-pedal lift did not follow its exponential time constant\n");
        return 37;
    }
    // Releasing the pedal returns the damper to the string with the separate
    // fall time constant; verify the exact one-sample exponential trajectory.
    pedalCourse.setDamperContactTarget(1.0);
    (void) pedalCourse.renderOneSample();
    const auto fallDecay = std::exp(-1.0 / (pedalParameters.sampleRate
        * pedalParameters.damperFallTimeSeconds));
    const auto reengagedExpected = 1.0
        + (halfPedalExpected - 1.0) * fallDecay;
    if (std::abs(pedalCourse.damperContactAmount() - reengagedExpected) > 1.0e-10)
    {
        std::fprintf(stderr, "FAILED: damper re-engagement did not follow its fall time constant\n");
        return 38;
    }

    // Note-off must increase course damping without resetting the bridge or
    // string state. Compare identical held/released trajectories after contact.
    CoupledPianoCourse heldCourse, releasedCourse;
    if (!heldCourse.prepare(p) || !releasedCourse.prepare(p))
        return 20;
    heldCourse.strike(2.0);
    releasedCourse.strike(2.0);
    for (int i = 0; i < 2400; ++i)
    {
        heldCourse.renderOneSample();
        releasedCourse.renderOneSample();
    }
    releasedCourse.release();
    for (int i = 0; i < 12000; ++i)
    {
        heldCourse.renderOneSample();
        releasedCourse.renderOneSample();
    }
    if (!(releasedCourse.storedEnergyJoules() < heldCourse.storedEnergyJoules()))
    {
        std::fprintf(stderr, "FAILED: note-off release damping did not reduce course energy\n");
        return 21;
    }

    // Stulov (1995, Sec. V) models the A3 hammer interacting with one
    // string of a three-string course. F0 is per-string, while the hammer
    // equation receives the sum of the individual string forces. Verify
    // that adding two identical strings triples the initial contact force;
    // this catches accidental division of F0 by the course string count.
    auto oneStringContactParameters = p;
    oneStringContactParameters.stringCount = 1;
    oneStringContactParameters.hammerGapMetres = 1.0e-6;
    oneStringContactParameters.feltForceScaleNewtons = 9430.0;
    oneStringContactParameters.feltCompressionScaleMetres = 1.075e-3;
    oneStringContactParameters.feltExponent = 3.40;
    oneStringContactParameters.feltHysteresisRatio = 0.0;
    oneStringContactParameters.feltRelaxationSeconds = 0.0;
    auto threeStringContactParameters = oneStringContactParameters;
    threeStringContactParameters.stringCount = 3;
    CoupledPianoCourse oneStringContact, threeStringContact;
    if (!oneStringContact.prepare(oneStringContactParameters)
        || !threeStringContact.prepare(threeStringContactParameters))
        return 25;
    oneStringContact.strike(5.0);
    threeStringContact.strike(5.0);
    for (int i = 0; i < 3; ++i)
    {
        oneStringContact.renderOneSample();
        threeStringContact.renderOneSample();
    }
    const auto oneStringForce = oneStringContact.hammerContactForceNewtons();
    const auto threeStringForce = threeStringContact.hammerContactForceNewtons();
    const auto forceRatio = threeStringForce / std::max(oneStringForce, 1.0e-12);
    std::printf("Per-string Stulov contact-force scaling: one-string=%.9g three-string=%.9g ratio=%.9g\n",
        oneStringForce, threeStringForce, forceRatio);
    if (!std::isfinite(forceRatio) || forceRatio < 2.7 || forceRatio > 3.3)
    {
        std::fprintf(stderr, "FAILED: per-string hammer felt force was diluted by course string count\n");
        return 26;
    }

    // The hammer does not excite a mathematical point: a finite circular
    // crown creates a symmetric contact segment. Its uniform-window modal
    // projection is the point shape multiplied by sinc(k*a), where a is the
    // geometric half-width sqrt(2*R*u-u^2). Check the dynamic width and exact
    // modal projection against an independent calculation.
    auto finiteWidthParameters = oneStringContactParameters;
    finiteWidthParameters.strings[0].hammerRadiusMetres = 11.0e-3;
    CoupledPianoCourse finiteWidthCourse;
    if (!finiteWidthCourse.prepare(finiteWidthParameters))
        return 27;
    if (finiteWidthCourse.hammerContactHalfWidthMetres(0) != 0.0)
        return 28;
    finiteWidthCourse.strike(5.0);
    for (int i = 0; i < 5; ++i)
        finiteWidthCourse.renderOneSample();
    const auto contactHalfWidth = finiteWidthCourse.hammerContactHalfWidthMetres(0);
    if (!std::isfinite(contactHalfWidth) || contactHalfWidth <= 0.0
        || contactHalfWidth >= finiteWidthParameters.strings[0].hammerRadiusMetres)
        return 29;
    const auto modeIndex = std::min<std::size_t>(20,
        finiteWidthCourse.activeModes(0) - 1);
    const auto waveNumber = static_cast<double>(modeIndex + 1)
        * 3.14159265358979323846 / finiteWidthParameters.strings[0].lengthMetres;
    const auto argument = waveNumber * contactHalfWidth;
    const auto expectedAverage = std::sin(argument) / argument;
    const auto pointShape = std::sin(static_cast<double>(modeIndex + 1)
        * 3.14159265358979323846 * finiteWidthParameters.strings[0].strikePosition);
    const auto measuredShape = finiteWidthCourse.modalHammerForceShape(0, modeIndex);
    if (std::abs(measuredShape - pointShape * expectedAverage)
        > std::max(1.0e-12, std::abs(pointShape) * 1.0e-10)
        || std::abs(measuredShape) >= std::abs(pointShape))
    {
        std::fprintf(stderr, "FAILED: finite hammer width did not apply the expected modal sinc window\n");
        return 30;
    }

    // The exponential hereditary felt memory must dissipate energy relative
    // to the elastic-contact reference while retaining finite unilateral force.
    auto elasticFeltParameters = p;
    auto relaxedFeltParameters = p;
    relaxedFeltParameters.feltRelaxationSeconds = 5.5e-6;
    relaxedFeltParameters.feltHysteresisRatio = 0.968;
    CoupledPianoCourse elasticFelt, relaxedFelt;
    if (!elasticFelt.prepare(elasticFeltParameters)
        || !relaxedFelt.prepare(relaxedFeltParameters))
        return 23;
    elasticFelt.strike(2.0);
    relaxedFelt.strike(2.0);
    for (int i = 0; i < 12000; ++i)
    {
        elasticFelt.renderOneSample();
        relaxedFelt.renderOneSample();
    }
    if (!(relaxedFelt.storedEnergyJoules() < elasticFelt.storedEnergyJoules())
        || !std::isfinite(relaxedFelt.hammerContactForceNewtons())
        || relaxedFelt.hammerContactForceNewtons() < 0.0)
    {
        std::fprintf(stderr, "FAILED: hereditary felt memory did not dissipate energy or force became invalid\n");
        return 24;
    }

    // A separate damped regression checks that positive losses remove energy;
    // it does not impose a lossless energy-range threshold on a damped system.
    p.bridgeLossPerSecond = 0.5;
    for (auto& string : p.strings)
        string.sigma0PerSecond = 0.2;
    CoupledPianoCourse damped;
    if (!damped.prepare(p))
    {
        std::fprintf(stderr, "FAILED: damped model prepare\n");
        return 4;
    }
    damped.strike(2.0);
    const auto dampedInitial = damped.storedEnergyJoules();
    for (int i = 0; i < 24000; ++i)
    {
        damped.renderOneSample();
        const auto e = damped.storedEnergyJoules();
        if (!std::isfinite(e) || e < 0.0 || e > dampedInitial * 1.02)
        {
            std::fprintf(stderr, "FAILED: damped energy became invalid or grew beyond tolerance at sample %d\n", i);
            return 5;
        }
    }
    const auto dampedFinal = damped.storedEnergyJoules();
    std::printf("Damped coupled-course diagnostic (FAILED pending physical calibration): initial-energy=%.9g final-energy=%.9g\n",
        dampedInitial, dampedFinal);
    if (dampedFinal >= dampedInitial)
    {
        std::fprintf(stderr, "FAILED: positive damping did not remove net energy\n");
        return 6;
    }

    // Six measured soundboard resonance frequencies/damping ratios inform
    // this test. Modal masses and point residues are synthetic fixtures, not
    // fitted values for a particular piano.
    auto coupled = p;
    coupled.bridgeLossPerSecond = 0.0;
    for (auto& string : coupled.strings)
    {
        string.sigma0PerSecond = 0.0;
        string.sigma1MetresSquaredPerSecond = 0.0;
    }
    coupled.bridgeContactStiffnessNPerM = 4.8e6;
    coupled.bridgeContactDampingNsPerM = 0.0;
    coupled.boardModeCount = 6;
    constexpr double boardFrequencies[6] = {75.0, 118.8, 145.3, 182.8, 242.2, 260.9};
    constexpr double boardShapes[6] = {0.72, -0.48, 0.61, -0.35, 0.28, 0.19};
    for (std::size_t i = 0; i < coupled.boardModeCount; ++i)
    {
        coupled.boardModes[i].frequencyHz = boardFrequencies[i];
        coupled.boardModes[i].dampingRatio = 0.0;
        coupled.boardModes[i].modalMassKg = 0.04;
        coupled.boardModes[i].bridgeShape = boardShapes[i];
    }
    CoupledPianoCourse coupledBoard;
    if (!coupledBoard.prepare(coupled))
    {
        std::fprintf(stderr, "FAILED: coupled bridge/board prepare\n");
        return 14;
    }
    coupledBoard.strike(2.0);
    const auto coupledInitial = coupledBoard.storedEnergyJoules();
    double coupledMin = coupledInitial, coupledMax = coupledInitial;
    double peakBoardVelocity = 0.0, peakContactForce = 0.0;
    for (int i = 0; i < 24000; ++i)
    {
        coupledBoard.renderOneSample();
        const auto energy = coupledBoard.storedEnergyJoules();
        if (!std::isfinite(energy) || energy < 0.0)
        {
            std::fprintf(stderr, "FAILED: coupled board energy invalid at sample %d\n", i);
            return 15;
        }
        coupledMin = std::min(coupledMin, energy);
        coupledMax = std::max(coupledMax, energy);
        peakBoardVelocity = std::max(peakBoardVelocity,
            std::abs(coupledBoard.boardPointVelocityMetresPerSecond()));
        peakContactForce = std::max(peakContactForce,
            std::abs(coupledBoard.bridgeContactForceNewtons()));
    }
    const auto coupledRange = (coupledMax - coupledMin) / std::max(coupledInitial, 1.0e-12);
    std::printf("Two-way bridge/soundboard modal-port diagnostic (FAILED pending measured modal residues and full piano validation): modes=%zu substeps=%d contact-stiffness=%.6g N/m energy-range=%.9g peak-board-velocity=%.9g m/s peak-contact-force=%.9g N\n",
        coupled.boardModeCount, coupledBoard.internalSubsteps(),
        coupled.bridgeContactStiffnessNPerM, coupledRange, peakBoardVelocity, peakContactForce);
    if (!std::isfinite(coupledRange) || coupledRange > 0.02
        || peakBoardVelocity <= 0.0 || peakContactForce <= 0.0)
    {
        std::fprintf(stderr, "FAILED: two-way bridge/board energy or transfer regression\n");
        return 16;
    }

    coupled.bridgeContactDampingNsPerM = 0.25;
    constexpr double measuredBoardDamping[6] = {0.04, 0.034, 0.019, 0.024, 0.025, 0.018};
    for (std::size_t i = 0; i < coupled.boardModeCount; ++i)
        coupled.boardModes[i].dampingRatio = measuredBoardDamping[i];
    CoupledPianoCourse coupledDamped;
    if (!coupledDamped.prepare(coupled))
    {
        std::fprintf(stderr, "FAILED: damped coupled board prepare\n");
        return 17;
    }
    coupledDamped.strike(2.0);
    const auto coupledDampedInitial = coupledDamped.storedEnergyJoules();
    for (int i = 0; i < 24000; ++i)
    {
        coupledDamped.renderOneSample();
        const auto energy = coupledDamped.storedEnergyJoules();
        if (!std::isfinite(energy) || energy < 0.0
            || energy > coupledDampedInitial * 1.02)
        {
            std::fprintf(stderr, "FAILED: damped coupled bridge/board energy grew at sample %d\n", i);
            return 18;
        }
    }
    const auto coupledDampedFinal = coupledDamped.storedEnergyJoules();
    std::printf("Damped two-way bridge/soundboard diagnostic (FAILED pending physical calibration): initial-energy=%.9g final-energy=%.9g\n",
        coupledDampedInitial, coupledDampedFinal);
    if (coupledDampedFinal >= coupledDampedInitial)
    {
        std::fprintf(stderr, "FAILED: coupled bridge/board damping did not remove energy\n");
        return 19;
    }

    // Production-style external shared-board port exchanges reciprocal force
    // without allocating a duplicate soundboard modal bank per active note.
    auto externalBoardParameters = coupled;
    externalBoardParameters.boardModeCount = 0;
    externalBoardParameters.bridgeContactStiffnessNPerM = 4.8e5;
    externalBoardParameters.bridgeContactDampingNsPerM = 2.5;
    CoupledPianoCourse externalBoardCourse;
    if (!externalBoardCourse.prepare(externalBoardParameters))
    {
        std::fprintf(stderr, "FAILED: external shared-board port prepare\n");
        return 20;
    }
    externalBoardCourse.strike(1.25);
    externalBoardCourse.setExternalBoardPortState(1.0e-5, 2.0e-3);
    for (int i = 0; i < 64; ++i)
        (void) externalBoardCourse.renderOneSample();
    if (!std::isfinite(externalBoardCourse.bridgeContactForceNewtons())
        || !std::isfinite(externalBoardCourse.boardPointDisplacementMetres())
        || !std::isfinite(externalBoardCourse.boardPointVelocityMetresPerSecond())
        || std::abs(externalBoardCourse.bridgeContactForceNewtons()) <= 0.0)
    {
        std::fprintf(stderr, "FAILED: external board port did not exchange finite reciprocal force\n");
        return 21;
    }
    // The bridge/board interface dashpot must remove relative-motion
    // energy for either sign of slip. Its instantaneous loss is c*(v_b-v_s)^2,
    // never negative; this explicit port diagnostic is separate from the
    // unresolved one-sample shared-board energy balance.
    const auto interfaceRelativeVelocity =
        externalBoardCourse.bridgeContactRelativeVelocityMetresPerSecond();
    const auto expectedInterfaceLoss = externalBoardParameters.bridgeContactDampingNsPerM
        * interfaceRelativeVelocity * interfaceRelativeVelocity;
    const auto measuredInterfaceLoss = externalBoardCourse.bridgeContactDissipationWatts();
    if (!std::isfinite(measuredInterfaceLoss) || measuredInterfaceLoss < 0.0
        || std::abs(measuredInterfaceLoss - expectedInterfaceLoss)
            > std::max(1.0e-14, expectedInterfaceLoss * 1.0e-10))
    {
        std::fprintf(stderr,
            "FAILED: bridge/board interface dashpot loss is not c times relative velocity squared; expected=%.12g W measured=%.12g W\n",
            expectedInterfaceLoss, measuredInterfaceLoss);
        return 41;
    }
    std::printf("External bridge/board interface dissipation: %.9g W (non-negative)\n",
        measuredInterfaceLoss);

    // The production external board port has no internal board modes,
    // but its bridge contact spring still stores potential energy. Verify
    // the course energy ledger includes that interface term at rest.
    auto externalEnergyParameters = externalBoardParameters;
    externalEnergyParameters.bridgeContactDampingNsPerM = 0.0;
    CoupledPianoCourse externalEnergyCourse;
    if (!externalEnergyCourse.prepare(externalEnergyParameters))
    {
        std::fprintf(stderr, "FAILED: external-port energy regression prepare\n");
        return 39;
    }
    constexpr double imposedBoardDisplacement = 1.0e-3;
    externalEnergyCourse.setExternalBoardPortState(imposedBoardDisplacement, 0.0);
    const auto expectedExternalSpringEnergy = 0.5
        * externalEnergyParameters.bridgeContactStiffnessNPerM
        * imposedBoardDisplacement * imposedBoardDisplacement;
    const auto measuredExternalSpringEnergy = externalEnergyCourse.storedEnergyJoules();
    if (std::abs(measuredExternalSpringEnergy - expectedExternalSpringEnergy)
        > expectedExternalSpringEnergy * 1.0e-12)
    {
        std::fprintf(stderr,
            "FAILED: external board-port spring energy missing from course ledger; expected=%.12g measured=%.12g\n",
            expectedExternalSpringEnergy, measuredExternalSpringEnergy);
        return 40;
    }
    std::printf("External shared-board port stored-energy regression: spring-energy=%.9g J\n",
        measuredExternalSpringEnergy);

    // External shared-board port must apply the equal-and-opposite spring
    // reaction in either direction. This is a focused sign/symmetry oracle:
    // a board displaced to +x pulls the course bridge toward +x, and vice
    // versa. It does not claim that the held one-sample port is globally
    // energy-conserving; that requires a synchronized shared-state solve.
    const auto probeExternalPortDirection = [&](double boardDisplacement)
    {
        auto parameters = externalBoardParameters;
        parameters.bridgeContactDampingNsPerM = 0.0;
        CoupledPianoCourse probe;
        if (!probe.prepare(parameters))
            return std::array<double, 2> {
                std::numeric_limits<double>::quiet_NaN(),
                std::numeric_limits<double>::quiet_NaN()
            };
        probe.setExternalBoardPortState(boardDisplacement, 0.0);
        (void) probe.renderOneSample();
        return std::array<double, 2> {
            probe.bridgeContactForceNewtons(),
            probe.bridgeDisplacementMetres()
        };
    };
    const auto positivePort = probeExternalPortDirection(1.0e-5);
    const auto negativePort = probeExternalPortDirection(-1.0e-5);
    if (!std::isfinite(positivePort[0]) || !std::isfinite(positivePort[1])
        || !std::isfinite(negativePort[0]) || !std::isfinite(negativePort[1])
        || positivePort[0] >= 0.0 || positivePort[1] <= 0.0
        || negativePort[0] <= 0.0 || negativePort[1] >= 0.0
        || std::abs(positivePort[0] + negativePort[0])
            > std::max(1.0e-10, std::abs(positivePort[0]) * 1.0e-8)
        || std::abs(positivePort[1] + negativePort[1])
            > std::max(1.0e-14, std::abs(positivePort[1]) * 1.0e-8))
    {
        std::fprintf(stderr,
            "FAILED: external bridge-port reaction is not antisymmetric; +F=%.12g +x=%.12g -F=%.12g -x=%.12g\n",
            positivePort[0], positivePort[1], negativePort[0], negativePort[1]);
        return 42;
    }
    std::printf("External bridge-port reciprocity sign/symmetry (mechanical-only): +F=%.9g N +x=%.9g m -F=%.9g N -x=%.9g m\n",
        positivePort[0], positivePort[1], negativePort[0], negativePort[1]);
    // Compare the course's substep-integrated board-port work with the
    // soundboard's exact discrete recurrence input-work ledger. These are
    // deliberately reported as separate quantities: the current production
    // processor holds the board state during course substeps, then advances
    // the board once using the sample-average contact force. A nonzero gap is
    // the measured partitioned-coupling residual, not a loss term to hide.
    auto partitionedParameters = externalBoardParameters;
    partitionedParameters.bridgeContactDampingNsPerM = 0.0;
    const auto runPartitionedPortLedger = [&](int oversampling)
    {
        auto parameters = partitionedParameters;
        parameters.integrationOversampling = oversampling;
        CoupledPianoCourse course;
        gameand::physics::Soundboard board;
        const auto invalid = std::numeric_limits<double>::quiet_NaN();
        if (!course.prepare(parameters) || !board.prepare(parameters.sampleRate))
            return std::array<double, 9> { invalid, invalid, invalid, invalid, invalid,
                invalid, invalid, invalid, invalid };
        board.setDiscreteEnergyLedgerEnabled(true);
        course.strike(1.25);
        constexpr double keyPosition = 0.5;
        constexpr auto bridgeZoneCount = gameand::physics::Soundboard::bridgeZoneCount;
        const auto bridgeZoneCoordinate = keyPosition
            * static_cast<double>(bridgeZoneCount) - 0.5;
        const auto bridgeZoneLow = static_cast<std::size_t>(
            std::floor(bridgeZoneCoordinate));
        const auto bridgeZoneHigh = std::min(
            bridgeZoneLow + 1, bridgeZoneCount - 1);
        const auto bridgeZoneFraction = bridgeZoneCoordinate
            - static_cast<double>(bridgeZoneLow);
        double courseBoardWork = 0.0;
        double predictedVelocityMismatchWork = 0.0;
        double projectedVelocitySquared = 0.0;
        double discreteVelocitySquared = 0.0;
        double velocityDifferenceSquared = 0.0;
        double maximumVelocityDifference = 0.0;
        std::size_t drivenSamples = 0;
        for (int sample = 0; sample < 4096; ++sample)
        {
            const auto heldBoardVelocity = board.bridgeVelocityAt(keyPosition);
            course.setExternalBoardPortState(
                board.bridgeDisplacementAt(keyPosition), heldBoardVelocity);
            (void) course.renderOneSample();
            courseBoardWork += course.bridgeContactBoardPortWorkJoules();
            const auto sampleAverageForce =
                course.bridgeContactForceSampleAverageNewtons();
            board.addBridgeForce(sampleAverageForce, keyPosition);
            (void) board.render();
            const auto forceConjugateVelocity =
                (1.0 - bridgeZoneFraction)
                    * board.modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(
                        bridgeZoneLow)
                + bridgeZoneFraction
                    * board.modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(
                        bridgeZoneHigh);
            predictedVelocityMismatchWork += sampleAverageForce
                * (forceConjugateVelocity - heldBoardVelocity)
                / parameters.sampleRate;

            // Compare the interpolated physical modal velocity projection
            // consumed by the next course step with the correspondingly
            // interpolated discrete-gradient velocity for this sample.
            const auto forceLow =
                board.modalBridgeForceLastSampleAtBridgeZoneNewtons(bridgeZoneLow);
            const auto forceHigh =
                board.modalBridgeForceLastSampleAtBridgeZoneNewtons(bridgeZoneHigh);
            const auto force = forceLow + forceHigh;
            if (force != 0.0)
            {
                const auto projectedVelocity = board.bridgeVelocityAt(keyPosition);
                const auto discreteVelocity = forceConjugateVelocity;
                const auto difference = discreteVelocity - projectedVelocity;
                if (!std::isfinite(projectedVelocity)
                    || !std::isfinite(discreteVelocity)
                    || !std::isfinite(difference))
                    return std::array<double, 9> {
                        invalid, invalid, invalid, invalid, invalid,
                        invalid, invalid, invalid, invalid
                    };
                projectedVelocitySquared += projectedVelocity * projectedVelocity;
                discreteVelocitySquared += discreteVelocity * discreteVelocity;
                velocityDifferenceSquared += difference * difference;
                maximumVelocityDifference = std::max(maximumVelocityDifference,
                    std::abs(difference));
                ++drivenSamples;
            }
        }
        const auto boardDiscreteInputWork =
            board.modalDiscreteInputWorkDiagnosticJoules();
        const auto residual = boardDiscreteInputWork - courseBoardWork;
        const auto divisor = drivenSamples > 0
            ? static_cast<double>(drivenSamples) : 1.0;
        return std::array<double, 9> {
            courseBoardWork, boardDiscreteInputWork, residual,
            predictedVelocityMismatchWork,
            residual - predictedVelocityMismatchWork,
            std::sqrt(projectedVelocitySquared / divisor),
            std::sqrt(discreteVelocitySquared / divisor),
            std::sqrt(velocityDifferenceSquared / divisor),
            maximumVelocityDifference
        };
    };
    const auto partitioned1x = runPartitionedPortLedger(1);
    const auto partitioned2x = runPartitionedPortLedger(2);
    const auto partitioned4x = runPartitionedPortLedger(4);
    for (const auto& ledger : {partitioned1x, partitioned2x, partitioned4x})
        for (const auto value : ledger)
            if (!std::isfinite(value))
            {
                std::fprintf(stderr,
                    "FAILED: partitioned course/board discrete-work diagnostic became non-finite\n");
                return 43;
            }
    std::printf(
        "Partitioned course/board work residual (not a conservation pass): "
        "1x course=%.9g J board=%.9g J residual=%.9g J; "
        "2x course=%.9g J board=%.9g J residual=%.9g J; "
        "4x course=%.9g J board=%.9g J residual=%.9g J\n",
        partitioned1x[0], partitioned1x[1], partitioned1x[2],
        partitioned2x[0], partitioned2x[1], partitioned2x[2],
        partitioned4x[0], partitioned4x[1], partitioned4x[2]);
    for (const auto& ledger : { partitioned1x, partitioned2x, partitioned4x })
        if (std::abs(ledger[4]) > 1.0e-12)
        {
            std::fprintf(stderr,
                "FAILED: partitioned work gap was not explained by the discrete-port velocity mismatch; remainder=%.12g J\n",
                ledger[4]);
            return 53;
        }
    std::printf(
        "Partitioned work-gap decomposition (measured / velocity-mismatch prediction / remainder, J): "
        "1x=%.9g/%.9g/%.9g; 2x=%.9g/%.9g/%.9g; 4x=%.9g/%.9g/%.9g\n",
        partitioned1x[2], partitioned1x[3], partitioned1x[4],
        partitioned2x[2], partitioned2x[3], partitioned2x[4],
        partitioned4x[2], partitioned4x[3], partitioned4x[4]);
    std::printf(
        "Partitioned port velocity comparison (RMS m/s; projected/discrete-gradient/difference, then max difference): "
        "1x=%.9g/%.9g/%.9g/%.9g; 2x=%.9g/%.9g/%.9g/%.9g; "
        "4x=%.9g/%.9g/%.9g/%.9g\n",
        partitioned1x[5], partitioned1x[6], partitioned1x[7], partitioned1x[8],
        partitioned2x[5], partitioned2x[6], partitioned2x[7], partitioned2x[8],
        partitioned4x[5], partitioned4x[6], partitioned4x[7], partitioned4x[8]);



    // Actual-course power-port fixed-point reference. The candidate board
    // velocity is the recurrence's exact force-conjugate discrete-gradient
    // velocity v = offset + compliance * F. Because interface damping makes
    // the course force depend on that velocity, solve the scalar port equation
    // by replaying a copy of the course from the same pre-sample state. Commit
    // the real course exactly once after convergence. This tests synchronized
    // power exchange only; the sample-held displacement and full spring-energy
    // balance remain separate open issues.
    {
        using gameand::physics::Soundboard;
        auto parameters = externalBoardParameters;
        parameters.bridgeContactDampingNsPerM = 2.5;
        CoupledPianoCourse course;
        Soundboard board;
        if (!course.prepare(parameters) || !board.prepare(parameters.sampleRate)
            || board.activeModeCount() != Soundboard::modeCount)
            return 54;
        board.setDiscreteEnergyLedgerEnabled(true);
        course.strike(1.25);
        constexpr std::size_t bridgeZone = 4;
        // A single-zone affine solve must use that zone's centre. Key
        // position 0.5 lies halfway between zones 3 and 4 and therefore
        // distributes the reaction over two independent board ports.
        constexpr double keyPosition =
            (static_cast<double>(bridgeZone) + 0.5)
            / static_cast<double>(Soundboard::bridgeZoneCount);
        double forceGuess = 0.0;
        double maximumFixedPointResidual = 0.0;
        double maximumPortWorkResidual = 0.0;
        int maximumIterations = 0;
        for (int sample = 0; sample < 4096; ++sample)
        {
            const auto boardDisplacement = board.bridgeDisplacementAt(keyPosition);
            board.requestDiscretePortAffineMapAtBridgeZone(bridgeZone);
            const auto offset =
                board.modalDiscretePortVelocityOffsetForNextSampleAtBridgeZoneMetresPerSecond(
                    bridgeZone);
            const auto compliance =
                board.modalDiscretePortVelocityComplianceAtBridgeZones(
                    bridgeZone, bridgeZone);
            double solvedForce = forceGuess;
            bool converged = false;
            double convergedForceResidual = std::numeric_limits<double>::infinity();
            int iteration = 0;
            for (; iteration < 32; ++iteration)
            {
                const auto candidateVelocity = offset + compliance * solvedForce;
                auto trial = course;
                trial.setExternalBoardPortState(boardDisplacement, candidateVelocity);
                (void) trial.renderOneSample();
                const auto measuredForce = trial.bridgeContactForceSampleAverageNewtons();
                if (!std::isfinite(measuredForce))
                    return 55;
                const auto residual = measuredForce - solvedForce;
                if (std::abs(residual) <= 1.0e-11
                    * std::max(1.0, std::abs(measuredForce)))
                {
                    convergedForceResidual = std::abs(residual);
                    solvedForce = measuredForce;
                    converged = true;
                    ++iteration;
                    break;
                }
                solvedForce = measuredForce;
            }
            maximumIterations = std::max(maximumIterations, iteration);
            maximumFixedPointResidual = std::max(maximumFixedPointResidual,
                convergedForceResidual);
            if (!converged)
            {
                std::fprintf(stderr,
                    "FAILED: actual-course power-port fixed point did not converge at sample %d; residual=%.12g N\n",
                    sample, maximumFixedPointResidual);
                return 56;
            }

            const auto solvedVelocity = offset + compliance * solvedForce;
            course.setExternalBoardPortState(boardDisplacement, solvedVelocity);
            (void) course.renderOneSample();
            const auto committedForce = course.bridgeContactForceSampleAverageNewtons();
            const auto forceResidual = std::abs(committedForce - solvedForce);
            maximumFixedPointResidual = std::max(maximumFixedPointResidual, forceResidual);
            if (forceResidual > 1.0e-10 * std::max(1.0, std::abs(committedForce)))
                return 57;
            const auto coursePortWork = course.bridgeContactBoardPortWorkJoules();
            // The affine next-sample offset is refreshed only for explicitly
            // requested zones. Request it before advancing the board so the
            // next fixed-point iteration uses the actual free-state offset.
            board.requestDiscretePortAffineMapAtBridgeZone(bridgeZone);
            board.addBridgeForce(committedForce, keyPosition);
            (void) board.render();
            const auto boardPortWork =
                board.modalDiscreteInputWorkLastSampleAtBridgeZoneJoules(bridgeZone);
            maximumPortWorkResidual = std::max(maximumPortWorkResidual,
                std::abs(boardPortWork - coursePortWork));
            forceGuess = committedForce;
        }
        std::printf(
            "Actual-course synchronized discrete power-port reference: "
            "max fixed-point force residual=%.9g N max port-work residual=%.9g J "
            "max iterations=%d\n",
            maximumFixedPointResidual, maximumPortWorkResidual, maximumIterations);
        if (maximumFixedPointResidual > 1.0e-9
            || maximumPortWorkResidual > 1.0e-12)
            return 58;
    }

    // Eight actual piano courses coupled simultaneously to the full board.
    // Unlike the reduced point-mass reference below, each port retains the
    // complete three-string stiff-string state and felt/bridge mechanics.
    // The board's exact affine discrete-gradient map is used to solve all
    // eight force-dependent port velocities together. This remains a test
    // reference: it does not alter the production sample-held audio path.
    {
        using gameand::physics::Soundboard;
        constexpr std::size_t zones = Soundboard::bridgeZoneCount;
        constexpr int samples = 4096;
        constexpr double forceTolerance = 1.0e-10;
        Soundboard board;
        if (!board.prepare(externalBoardParameters.sampleRate)
            || board.activeModeCount() != Soundboard::modeCount)
            return 59;
        board.setDiscreteEnergyLedgerEnabled(true);
        std::array<CoupledPianoCourse, zones> courses;
        std::array<double, zones> keyPositions {}, displacements {}, forces {};
        for (std::size_t zone = 0; zone < zones; ++zone)
        {
            auto parameters = externalBoardParameters;
            parameters.bridgeContactDampingNsPerM = 2.5;
            parameters.integrationOversampling = 2;
            if (!courses[zone].prepare(parameters))
                return 60;
            keyPositions[zone] = (static_cast<double>(zone) + 0.5)
                / static_cast<double>(zones);
            courses[zone].strike(1.0 + 0.05 * static_cast<double>(zone));
        }

        double maximumForceResidual = 0.0;
        double maximumPortWorkResidual = 0.0;
        int maximumIterations = 0;
        std::uint64_t totalIterations = 0;
        std::array<std::uint64_t, 33> iterationHistogram {};
        const auto solverBegin = std::chrono::steady_clock::now();
        for (int sample = 0; sample < samples; ++sample)
        {
            // The previous sample's converged port forces are a natural warm
            // start for this smooth sample-to-sample fixed-point system. The
            // first sample starts from zero; every later sample reuses the
            // committed force vector rather than restarting the solve cold.
            std::array<double, zones> offset {}, solvedForce = forces;
            for (std::size_t row = 0; row < zones; ++row)
            {
                displacements[row] = board.bridgeDisplacementAt(keyPositions[row]);
                board.requestDiscretePortAffineMapAtBridgeZone(row);
                offset[row] =
                    board.modalDiscretePortVelocityOffsetForNextSampleAtBridgeZoneMetresPerSecond(row);
            }

            bool converged = false;
            double residual = std::numeric_limits<double>::infinity();
            int iteration = 0;
            for (; iteration < 32; ++iteration)
            {
                std::array<double, zones> measuredForce {};
                residual = 0.0;
                for (std::size_t row = 0; row < zones; ++row)
                {
                    // Only this course is replayed for the current port trial.
                    // Copying the full eight-course array here multiplied the
                    // large modal-state copy cost by the number of zones.
                    auto trialCourse = courses[row];
                    auto velocity = offset[row];
                    for (std::size_t column = 0; column < zones; ++column)
                        velocity += board.modalDiscretePortVelocityComplianceAtBridgeZones(
                            row, column) * solvedForce[column];
                    trialCourse.setExternalBoardPortState(
                        displacements[row], velocity);
                    (void) trialCourse.renderOneSample();
                    measuredForce[row] =
                        trialCourse.bridgeContactForceSampleAverageNewtons();
                    if (!std::isfinite(measuredForce[row]))
                        return 61;
                    residual = std::max(residual,
                        std::abs(measuredForce[row] - solvedForce[row]));
                }
                solvedForce = measuredForce;
                if (residual <= forceTolerance)
                {
                    converged = true;
                    ++iteration;
                    break;
                }
            }
            maximumIterations = std::max(maximumIterations, iteration);
            totalIterations += static_cast<std::uint64_t>(iteration);
            ++iterationHistogram[static_cast<std::size_t>(iteration)];
            maximumForceResidual = std::max(maximumForceResidual, residual);
            if (!converged)
            {
                std::fprintf(stderr,
                    "FAILED: eight actual-course port solve did not converge at sample %d; residual=%.12g N\n",
                    sample, residual);
                return 62;
            }

            for (std::size_t zone = 0; zone < zones; ++zone)
            {
                auto velocity = offset[zone];
                for (std::size_t column = 0; column < zones; ++column)
                    velocity += board.modalDiscretePortVelocityComplianceAtBridgeZones(
                        zone, column) * solvedForce[column];
                courses[zone].setExternalBoardPortState(displacements[zone], velocity);
                (void) courses[zone].renderOneSample();
                const auto committedForce =
                    courses[zone].bridgeContactForceSampleAverageNewtons();
                maximumForceResidual = std::max(maximumForceResidual,
                    std::abs(committedForce - solvedForce[zone]));
                if (std::abs(committedForce - solvedForce[zone])
                    > 1.0e-9 * std::max(1.0, std::abs(committedForce)))
                    return 63;
                forces[zone] = committedForce;
            }

            for (std::size_t zone = 0; zone < zones; ++zone)
                board.addBridgeForce(forces[zone], keyPositions[zone]);
            (void) board.render();
            for (std::size_t zone = 0; zone < zones; ++zone)
            {
                const auto courseWork =
                    courses[zone].bridgeContactBoardPortWorkJoules();
                const auto boardWork =
                    board.modalDiscreteInputWorkLastSampleAtBridgeZoneJoules(zone);
                maximumPortWorkResidual = std::max(maximumPortWorkResidual,
                    std::abs(boardWork - courseWork));
            }
        }
        const auto solverEnd = std::chrono::steady_clock::now();
        const auto solverMilliseconds = std::chrono::duration<double, std::milli>(
            solverEnd - solverBegin).count();
        std::printf(
            "Eight actual-course/full-board synchronized power-port reference: "
            "samples=%d modes=%zu max-force-residual=%.9g N "
            "max-port-work-residual=%.9g J max-iterations=%d mean-iterations=%.6f "
            "solver-ms=%.3f\n",
            samples, board.activeModeCount(), maximumForceResidual,
            maximumPortWorkResidual, maximumIterations,
            static_cast<double>(totalIterations) / static_cast<double>(samples),
            solverMilliseconds);
        std::printf("Eight-port fixed-point iteration histogram (iterations:samples):");
        for (std::size_t count = 1; count < iterationHistogram.size(); ++count)
            if (iterationHistogram[count] != 0)
                std::printf(" %zu:%llu", count,
                    static_cast<unsigned long long>(iterationHistogram[count]));
        std::printf("\n");
        if (maximumForceResidual > 1.0e-9
            || maximumPortWorkResidual > 1.0e-12)
            return 64;
    }

    // Eight-port synchronized reference. Each course port is a point mass
    // connected to one board zone by a linear spring. The board side uses the
    // exact recurrence's discrete-gradient affine map (not instantaneous
    // geometric bridge velocity); a single simultaneous force vector is
    // solved against the full 8x8 compliance matrix before either subsystem
    // advances. This is a reduced energy-port reference, not production audio.
    {
        using gameand::physics::Soundboard;
        constexpr std::size_t zones = Soundboard::bridgeZoneCount;
        constexpr double sampleRate = 48000.0;
        constexpr double dt = 1.0 / sampleRate;
        constexpr int samples = 512;
        Soundboard board;
        if (!board.prepare(sampleRate))
            return 46;
        board.setDiscreteEnergyLedgerEnabled(true);
        if (board.activeModeCount() != Soundboard::modeCount)
            return 47;

        std::array<double, zones> mass {}, stiffness {}, relativePosition {}, velocity {};
        for (std::size_t z = 0; z < zones; ++z)
        {
            mass[z] = 0.12 + 0.01 * static_cast<double>(z);
            stiffness[z] = 4.8e5;
            relativePosition[z] = (z % 2 == 0 ? 1.0 : -1.0)
                * (1.0e-5 + static_cast<double>(z) * 0.2e-6);
            velocity[z] = (z % 2 == 0 ? -1.0 : 1.0)
                * (0.002 + static_cast<double>(z) * 0.0001);
        }
        const auto courseEnergy = [&]
        {
            double energy = 0.0;
            for (std::size_t z = 0; z < zones; ++z)
                energy += 0.5 * mass[z] * velocity[z] * velocity[z]
                    + 0.5 * stiffness[z] * relativePosition[z] * relativePosition[z];
            return energy;
        };
        double maximumPortWorkResidual = 0.0;
        double maximumCoupledEnergyResidual = 0.0;
        double maximumLinearSolveResidual = 0.0;
        double totalPredictedBoardWork = 0.0;
        double totalMeasuredBoardWork = 0.0;
        const auto initialTotalEnergy = courseEnergy()
            + board.modalDiscreteStorageDiagnosticJoules();

        for (int sample = 0; sample < samples; ++sample)
        {
            std::array<double, zones> offset {}, force {}, boardVelocity {};
            std::array<std::array<double, zones + 1>, zones> system {};
            // Request every port before rendering so Soundboard refreshes
            // the next-sample affine offsets for all eight zones. Without
            // this request mask, the test silently reads zero/stale offsets
            // while still applying forces to every zone.
            for (std::size_t zone = 0; zone < zones; ++zone)
                board.requestDiscretePortAffineMapAtBridgeZone(zone);

            for (std::size_t row = 0; row < zones; ++row)
            {
                offset[row] =
                    board.modalDiscretePortVelocityOffsetForNextSampleAtBridgeZoneMetresPerSecond(row);
                for (std::size_t column = 0; column < zones; ++column)
                {
                    const auto compliance =
                        board.modalDiscretePortVelocityComplianceAtBridgeZones(row, column);
                    system[row][column] = (row == column ? 1.0 : 0.0)
                        + 0.5 * dt * stiffness[row]
                            * (compliance + (row == column ? dt / (2.0 * mass[row]) : 0.0));
                }
                system[row][zones] = stiffness[row]
                    * (relativePosition[row] + 0.5 * dt * (velocity[row] - offset[row]));
            }

            // Deterministic partial-pivot Gaussian elimination for the small
            // dense 8x8 port system; no dynamic allocation is involved.
            for (std::size_t pivot = 0; pivot < zones; ++pivot)
            {
                auto best = pivot;
                for (std::size_t row = pivot + 1; row < zones; ++row)
                    if (std::abs(system[row][pivot]) > std::abs(system[best][pivot]))
                        best = row;
                if (!(std::abs(system[best][pivot]) > 1.0e-14))
                    return 48;
                if (best != pivot)
                    std::swap(system[best], system[pivot]);
                for (std::size_t row = pivot + 1; row < zones; ++row)
                {
                    const auto factor = system[row][pivot] / system[pivot][pivot];
                    for (std::size_t column = pivot; column <= zones; ++column)
                        system[row][column] -= factor * system[pivot][column];
                }
            }
            for (std::size_t reverse = 0; reverse < zones; ++reverse)
            {
                const auto row = zones - 1 - reverse;
                auto value = system[row][zones];
                for (std::size_t column = row + 1; column < zones; ++column)
                    value -= system[row][column] * force[column];
                force[row] = value / system[row][row];
                if (!std::isfinite(force[row]))
                    return 49;
            }

            double predictedBoardWork = 0.0;
            double beforeCourseEnergy = courseEnergy();
            const auto beforeBoardStorage = board.modalDiscreteStorageDiagnosticJoules();
            const auto beforeBoardWork = board.modalDiscreteInputWorkDiagnosticJoules();
            const auto beforeBoardDissipation = board.modalDiscreteDissipationDiagnosticJoules();
            for (std::size_t row = 0; row < zones; ++row)
            {
                boardVelocity[row] = offset[row];
                for (std::size_t column = 0; column < zones; ++column)
                    boardVelocity[row] +=
                        board.modalDiscretePortVelocityComplianceAtBridgeZones(row, column)
                        * force[column];
                const auto courseMidVelocity = velocity[row]
                    - dt * force[row] / (2.0 * mass[row]);
                const auto relativeMidVelocity = courseMidVelocity - boardVelocity[row];
                const auto nextRelativePosition = relativePosition[row]
                    + dt * relativeMidVelocity;
                const auto springForce = stiffness[row]
                    * 0.5 * (relativePosition[row] + nextRelativePosition);
                maximumLinearSolveResidual = std::max(maximumLinearSolveResidual,
                    std::abs(force[row] - springForce));
                predictedBoardWork += force[row] * boardVelocity[row] * dt;
                velocity[row] -= dt * force[row] / mass[row];
                relativePosition[row] = nextRelativePosition;
                board.addBridgeForce(force[row],
                    (static_cast<double>(row) + 0.5) / static_cast<double>(zones));
            }

            (void) board.render();
            const auto measuredBoardWork =
                board.modalDiscreteInputWorkDiagnosticJoules() - beforeBoardWork;
            const auto boardDissipation =
                board.modalDiscreteDissipationDiagnosticJoules() - beforeBoardDissipation;
            const auto boardStorageChange =
                board.modalDiscreteStorageDiagnosticJoules() - beforeBoardStorage;
            maximumPortWorkResidual = std::max(maximumPortWorkResidual,
                std::abs(measuredBoardWork - predictedBoardWork));
            const auto coupledEnergyResidual = (courseEnergy() - beforeCourseEnergy)
                + boardStorageChange + boardDissipation;
            maximumCoupledEnergyResidual = std::max(maximumCoupledEnergyResidual,
                std::abs(coupledEnergyResidual));
            totalPredictedBoardWork += predictedBoardWork;
            totalMeasuredBoardWork += measuredBoardWork;
        }

        std::printf(
            "Eight-port synchronized energy-port reference: modes=%zu samples=%d "
            "initial-energy=%.12g J port-work-residual=%.12g J "
            "coupled-step-residual=%.12g J spring-solve-residual=%.12g N "
            "predicted/measured-board-work=%.12g/%.12g J\n",
            board.activeModeCount(), samples, initialTotalEnergy,
            maximumPortWorkResidual, maximumCoupledEnergyResidual,
            maximumLinearSolveResidual, totalPredictedBoardWork, totalMeasuredBoardWork);
        if (!(initialTotalEnergy > 0.0)
            || maximumPortWorkResidual > initialTotalEnergy * 2.0e-10
            || maximumCoupledEnergyResidual > initialTotalEnergy * 2.0e-9
            || maximumLinearSolveResidual > 1.0e-9
            || std::abs(totalPredictedBoardWork - totalMeasuredBoardWork)
                > initialTotalEnergy * 2.0e-10)
        {
            std::fprintf(stderr,
                "FAILED: eight-port synchronized reference did not close its discrete energy ports\n");
            return 50;
        }
    }

    return 0;
}
