#include "map_file.hpp"
#include "maze/board.hpp"
#include <fstream>
#include <random>
#include <locale>

namespace mazelab {
namespace fs = std::filesystem;

// 文件头保存格式版本和地图版本。每格用三位数字依次编码墙、地形、特征。
void MapFile::save(const fs::path& file, const MazeMap& map) {
    validate(map);
    auto temp = file;
    temp += ".tmp-" + std::to_string(std::random_device{}());
    if (!fs::create_directory(temp)) throw std::runtime_error("Cannot reserve temporary directory");
    auto data = temp / "map";
    try {
        std::ofstream out;
        out.exceptions(std::ios::badbit | std::ios::failbit);
        out.imbue(std::locale::classic());
        out.open(data, std::ios::binary);
        auto size = map.size();
        auto costs = map.costs();
        out << "MAZELAB 1 " << map.version() << ' ' << int(map.mode()) << '\n'
            << size.width << ' ' << size.height << '\n'
            << map.start().x << ' ' << map.start().y << ' '
            << map.goal().x << ' ' << map.goal().y << '\n'
            << costs.road << ' ' << costs.grass << ' ' << costs.mud << ' ' << costs.water << '\n';
        for (int y = 0; y < size.height; ++y) {
            for (int x = 0; x < size.width; ++x) {
                auto c = map.cell({x,y});
                out << int(c.wall) << int(c.terrain) << int(c.feature);
            }
            out << '\n';
        }
        out.close();
        fs::rename(data, file);
    } catch (...) {
        std::error_code ignored;
        fs::remove(data, ignored);
        fs::remove(temp, ignored);
        throw;
    }
    std::error_code ignored;
    fs::remove(temp, ignored);
}

// 先检查头部与尺寸，再分配网格。完整解码和可解性验证通过后才发布。
MazeSnapshot MapFile::load(const fs::path& file) const {
    std::ifstream in(file, std::ios::binary);
    in.imbue(std::locale::classic());
    if (!in) throw std::runtime_error("Cannot open map");
    std::string magic;
    int format, mode;
    std::uint64_t version;
    Size size;
    Position start, goal;
    Costs costs;
    in.width(9);
    if (!(in >> magic >> format) || magic != "MAZELAB" || format != 1 ||
        !(in >> version >> mode >> size.width >> size.height
             >> start.x >> start.y >> goal.x >> goal.y
             >> costs.road >> costs.grass >> costs.mud >> costs.water))
        throw std::invalid_argument("Invalid map header");
    auto board = std::make_shared<Board>(size, static_cast<Mode>(mode), start, goal, costs, version);
    for (int y = 0; y < size.height; ++y) {
        std::string row;
        in.width(3 * size.width + 1);
        if (!(in >> row) || row.size() != 3u * size.width)
            throw std::invalid_argument("Invalid map row");
        for (int x = 0; x < size.width; ++x) {
            auto i = 3 * x;
            if (row[i] < '0' || row[i] > '1' || row[i+1] < '0' || row[i+1] > '3' ||
                row[i+2] < '0' || row[i+2] > '2') throw std::invalid_argument("Invalid cell encoding");
            board->set({x,y}, {row[i] == '1', Terrain(row[i+1]-'0'), Feature(row[i+2]-'0')});
        }
    }
    in >> std::ws;
    if (!in.eof() || in.bad()) throw std::invalid_argument("Trailing map data or read error");
    validate(*board);
    return board;
}
}
