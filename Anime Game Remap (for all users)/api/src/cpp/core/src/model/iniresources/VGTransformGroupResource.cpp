// ##### Credits

// ===== Anime Game Remap (AG Remap) =====
// Authors: Albert Gold#2696, NK#1321
//
// if you used it to remap your mods pls give credit for "Albert Gold#2696" and "Nhok0169"
// Special Thanks:
//   nguen#2011 (for support)
//   SilentNightSound#7430 (for internal knowdege so wrote the blendCorrection code)
//   HazrateGolabi#1364 (for being awesome, and improving the code)

// ##### EndCredits

#include "AGRemapCore/model/iniresources/VGTransformGroupResource.h"

#include <cmath>
#include <filesystem>
#include <utility>

#include "AGRemapCore/model/buffers/BufValue.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/files/BlendFile.h"
#include "AGRemapCore/model/files/PositionFile.h"
#include "AGRemapCore/tools/files/FileService.h"


namespace AGRemapCore {

    namespace {
        bool readable(const std::string& path) {
            std::error_code error;
            return !path.empty() && std::filesystem::is_regular_file(FileService::strToPath(path), error);
        }

        using Vector = std::array<double, 3>;
        using Matrix = std::array<std::array<double, 3>, 3>;

        // the smallest determinant of a mean pose that is still solved: below it, the poses cancel out
        constexpr double MinDeterminant = 1e-9;

        Vector turned(const Matrix& matrix, const Vector& v) {
            Vector result{};
            for (std::size_t row = 0; row < 3; ++row) {
                for (std::size_t col = 0; col < 3; ++col) {
                    result[row] += matrix[row][col] * v[col];
                }
            }
            return result;
        }

        Vector cross(const Vector& a, const Vector& b) {
            return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
        }

        std::optional<Matrix> inverted(const Matrix& m) {
            const Matrix cofactors = {cross(m[1], m[2]), cross(m[2], m[0]), cross(m[0], m[1])};
            const double determinant = m[0][0] * cofactors[0][0] + m[0][1] * cofactors[0][1] + m[0][2] * cofactors[0][2];
            if (std::abs(determinant) < MinDeterminant) {
                return std::nullopt;
            }

            Matrix result{};
            for (std::size_t row = 0; row < 3; ++row) {
                for (std::size_t col = 0; col < 3; ++col) {
                    result[row][col] = cofactors[col][row] / determinant;
                }
            }
            return result;
        }

        bool moves(const VGTransform& transform) {
            const VGTransform none;
            return transform.rotation != none.rotation || transform.translation != none.translation;
        }
    }


    VGTransformGroupResource::VGTransformGroupResource(std::string name, VGTransformConfig config, bool isBuilt):
        RemapIniGroupedResource(std::move(name), std::unordered_map<std::string, std::unique_ptr<IniResource>>{}, nullptr, isBuilt),
        config(std::move(config)) {}


    std::optional<std::size_t> VGTransformGroupResource::transform(const std::vector<IniResource*>& members, const VGTransformConfig& config) {
        const IniFixResource* position = nullptr;
        const IniResource* blend = nullptr;
        for (const IniResource* member : members) {
            if (member == nullptr) {
                continue;
            }
            const auto* fixed = dynamic_cast<const IniFixResource*>(member);
            if (position == nullptr && member->type == config.positionType && fixed != nullptr && !fixed->fixedPath.empty()) {
                position = fixed;
            } else if (blend == nullptr && member->type == config.blendType) {
                blend = member;
            }
        }
        if (position == nullptr || !readable(position->srcPath)) {
            return std::nullopt;
        }

        // each vertex's (transform, weight)s, a group without a transform by the one that does nothing
        const VGTransform still;
        std::vector<std::vector<std::pair<const VGTransform*, double>>> shares;
        if (blend != nullptr && readable(blend->srcPath)) {
            BlendFile blendFile(blend->srcPath);
            const auto [weights, indices] = VGComponentSplit::readBlend(blendFile);
            shares.resize(weights.size());
            for (std::size_t i = 0; i < weights.size(); ++i) {
                bool isMoved = false;
                for (std::size_t slot = 0; slot < weights[i].size(); ++slot) {
                    if (weights[i][slot] <= 0.0) {
                        continue;
                    }
                    const auto found = config.transforms.find(indices[i][slot]);
                    shares[i].emplace_back(found == config.transforms.end() ? &still : &found->second, weights[i][slot]);
                    isMoved = isMoved || moves(*shares[i].back().first);
                }
                if (!isMoved) {
                    shares[i].clear();
                }
            }
        }

        std::size_t moved = 0;
        PositionFile positions(position->srcPath);
        positions.fix(position->fixedPath, {[&shares, &moved](const BufLineData& line, long long, double index, long long) {
            const auto vertex = static_cast<std::size_t>(index);
            if (vertex >= shares.size() || shares[vertex].empty()) {
                return line;
            }

            // the mean pose the vertex is skinned by, and the way back out of it
            Matrix turn{};
            Vector offset{};
            double total = 0.0;
            for (const auto& [transform, weight] : shares[vertex]) {
                total += weight;
                for (std::size_t row = 0; row < 3; ++row) {
                    offset[row] += weight * transform->pose[row][3];
                    for (std::size_t col = 0; col < 3; ++col) {
                        turn[row][col] += weight * transform->pose[row][col];
                    }
                }
            }
            const std::optional<Matrix> back = inverted(turn);
            if (!back.has_value()) {
                return line;
            }

            ++moved;
            BufLineData result = line;
            for (const char* key : {"POSITION", "NORMAL", "TANGENT"}) {
                std::vector<BufValue>& values = result.at(key);
                const std::array<double, 3> from = {bufValueAsFloat(values[0]), bufValueAsFloat(values[1]), bufValueAsFloat(values[2])};
                const bool isPosition = key == std::string("POSITION");
                Vector posed{};
                for (const auto& [transform, weight] : shares[vertex]) {
                    Vector whole = turned(transform->rotation, from);
                    if (isPosition) {
                        for (std::size_t axis = 0; axis < 3; ++axis) {
                            whole[axis] += transform->translation[axis];
                        }
                    }
                    for (std::size_t row = 0; row < 3; ++row) {
                        const std::array<double, 4>& pose = transform->pose[row];
                        posed[row] += weight * (pose[0] * whole[0] + pose[1] * whole[1] + pose[2] * whole[2] + (isPosition ? pose[3] : 0.0));
                    }
                }
                if (isPosition) {
                    for (std::size_t axis = 0; axis < 3; ++axis) {
                        posed[axis] -= offset[axis];
                    }
                }
                const Vector to = turned(*back, posed);

                // a direction only turns: a share of a turn shortens it, so its own length comes back
                const double length = std::hypot(to[0], to[1], to[2]);
                const double scale = isPosition || length == 0.0 ? 1.0 : std::hypot(from[0], from[1], from[2]) / length;
                for (std::size_t axis = 0; axis < 3; ++axis) {
                    values[axis] = to[axis] * scale;
                }
            }
            return result;
        }});
        return moved;
    }


    bool VGTransformGroupResource::_fix() {
        return transform(memberResources(), config).has_value();
    }
}
