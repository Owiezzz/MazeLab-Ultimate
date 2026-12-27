#pragma once
#include "repository.hpp"

namespace mazelab {
class MapFile final : public MapRepository {
public:
    void save(const std::filesystem::path& file, const MazeMap& map) override;
    MazeSnapshot load(const std::filesystem::path& file) const override;
};
}
