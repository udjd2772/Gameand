#pragma once

#include "SoundboardModalCalibration.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <iterator>
#include <limits>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace gameand::physics
{
// Strict, versioned CSV interchange for measured normal-displacement modes.
// This is an offline import utility and is not called from the audio thread.
struct SoundboardModalMeasurementCsv
{
    struct Dataset
    {
        std::vector<SoundboardModalCalibration::ObservationPoint> observations;
        std::vector<SoundboardModalCalibration::MeasuredMode> measuredModes;
    };

    static bool read(std::istream& input, Dataset& dataset, std::string& error)
    {
        dataset = {};
        error.clear();

        std::vector<std::uint64_t> sensorIds;
        std::vector<std::uint64_t> modeIds;
        std::vector<std::vector<bool>> shapeSeen;
        bool headerSeen = false;
        bool shapesStarted = false;
        std::string line;
        std::size_t lineNumber = 0;

        const auto reject = [&](const char* reason)
        {
            dataset = {};
            error = "line " + std::to_string(lineNumber) + ": " + reason;
            return false;
        };

        while (std::getline(input, line))
        {
            ++lineNumber;
            if (lineNumber == 1 && line.size() >= 3
                && static_cast<unsigned char>(line[0]) == 0xef
                && static_cast<unsigned char>(line[1]) == 0xbb
                && static_cast<unsigned char>(line[2]) == 0xbf)
                line.erase(0, 3);

            trim(line);
            if (line.empty() || line.front() == '#')
                continue;

            if (!headerSeen)
            {
                if (line != "GAMEAND_MODAL_MEASUREMENTS,1")
                    return reject("expected GAMEAND_MODAL_MEASUREMENTS,1 header");
                headerSeen = true;
                continue;
            }

            const auto fields = split(line);
            if (fields.empty() || fields.front().empty())
                return reject("missing record type");

            if (fields[0] == "SENSOR")
            {
                if (fields.size() != 5 || shapesStarted || !modeIds.empty())
                    return reject("SENSOR requires five fields and must precede MODE/SHAPE records");
                std::uint64_t id = 0;
                double x = 0.0, y = 0.0, weight = 0.0;
                if (!parseId(fields[1], id) || !parseNumber(fields[2], x)
                    || !parseNumber(fields[3], y) || !parseNumber(fields[4], weight))
                    return reject("invalid SENSOR ID or numeric field");
                if (x < 0.0 || x > 1.0 || y < 0.0 || y > 1.0 || weight <= 0.0)
                    return reject("SENSOR coordinates must be normalized and weight must be positive");
                if (std::find(sensorIds.begin(), sensorIds.end(), id) != sensorIds.end())
                    return reject("duplicate SENSOR ID");
                for (const auto& existing : dataset.observations)
                    if (existing.normalizedX == x && existing.normalizedY == y)
                        return reject("duplicate physical SENSOR coordinates");
                sensorIds.push_back(id);
                dataset.observations.push_back({ x, y, weight });
            }
            else if (fields[0] == "MODE")
            {
                if (fields.size() != 3 || shapesStarted || dataset.observations.empty())
                    return reject("MODE requires three fields and follows all SENSOR records before SHAPE records");
                std::uint64_t id = 0;
                double frequency = 0.0;
                if (!parseId(fields[1], id) || !parseNumber(fields[2], frequency)
                    || frequency <= 0.0)
                    return reject("MODE ID and frequency must be valid and positive");
                if (std::find(modeIds.begin(), modeIds.end(), id) != modeIds.end())
                    return reject("duplicate MODE ID");
                modeIds.push_back(id);
                shapeSeen.emplace_back(dataset.observations.size(), false);
                SoundboardModalCalibration::MeasuredMode mode;
                mode.frequencyHz = frequency;
                mode.normalDisplacementMetres.assign(dataset.observations.size(), 0.0);
                dataset.measuredModes.push_back(std::move(mode));
            }
            else if (fields[0] == "SHAPE")
            {
                if (fields.size() != 4 || dataset.observations.size() < 2
                    || dataset.measuredModes.empty())
                    return reject("SHAPE requires four fields after SENSOR and MODE definitions");
                shapesStarted = true;
                std::uint64_t modeId = 0, sensorId = 0;
                double displacement = 0.0;
                if (!parseId(fields[1], modeId) || !parseId(fields[2], sensorId)
                    || !parseNumber(fields[3], displacement))
                    return reject("invalid SHAPE ID or displacement");
                const auto modeIt = std::find(modeIds.begin(), modeIds.end(), modeId);
                const auto sensorIt = std::find(sensorIds.begin(), sensorIds.end(), sensorId);
                if (modeIt == modeIds.end() || sensorIt == sensorIds.end())
                    return reject("SHAPE references an unknown MODE or SENSOR ID");
                const auto modeIndex = static_cast<std::size_t>(
                    std::distance(modeIds.begin(), modeIt));
                const auto sensorIndex = static_cast<std::size_t>(
                    std::distance(sensorIds.begin(), sensorIt));
                if (shapeSeen[modeIndex][sensorIndex])
                    return reject("duplicate SHAPE record for MODE/SENSOR pair");
                shapeSeen[modeIndex][sensorIndex] = true;
                dataset.measuredModes[modeIndex]
                    .normalDisplacementMetres[sensorIndex] = displacement;
            }
            else
                return reject("unknown record type");
        }

        if (input.bad())
            return reject("input stream read failure");
        if (!headerSeen)
            return reject("empty file or missing version header");
        if (dataset.observations.size() < 2 || dataset.measuredModes.empty())
            return reject("at least two SENSOR records and one MODE record are required");

        for (std::size_t mode = 0; mode < dataset.measuredModes.size(); ++mode)
        {
            double maximumMagnitude = 0.0;
            for (std::size_t sensor = 0; sensor < dataset.observations.size(); ++sensor)
            {
                if (!shapeSeen[mode][sensor])
                    return reject("each MODE must contain exactly one SHAPE for every SENSOR");
                maximumMagnitude = std::max(maximumMagnitude,
                    std::abs(dataset.measuredModes[mode].normalDisplacementMetres[sensor]));
            }
            if (maximumMagnitude == 0.0)
                return reject("zero-energy measured MODE shape");
        }
        return true;
    }

private:
    static void trim(std::string& value)
    {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
        {
            value.clear();
            return;
        }
        const auto last = value.find_last_not_of(" \t\r\n");
        value = value.substr(first, last - first + 1);
    }

    static std::vector<std::string> split(const std::string& line)
    {
        std::vector<std::string> fields;
        std::size_t start = 0;
        while (true)
        {
            const auto comma = line.find(',', start);
            auto field = line.substr(start,
                comma == std::string::npos ? std::string::npos : comma - start);
            trim(field);
            fields.push_back(std::move(field));
            if (comma == std::string::npos)
                break;
            start = comma + 1;
        }
        return fields;
    }

    static bool parseId(const std::string& text, std::uint64_t& value)
    {
        if (text.empty())
            return false;
        const auto result = std::from_chars(
            text.data(), text.data() + text.size(), value);
        return result.ec == std::errc{}
            && result.ptr == text.data() + text.size() && value != 0;
    }

    static bool parseNumber(const std::string& text, double& value)
    {
        if (text.empty())
            return false;
        const auto result = std::from_chars(
            text.data(), text.data() + text.size(), value,
            std::chars_format::general);
        return result.ec == std::errc{}
            && result.ptr == text.data() + text.size()
            && std::isfinite(value);
    }
};
} // namespace gameand::physics
