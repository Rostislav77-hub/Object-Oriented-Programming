#include "obj_loader.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <vector>

namespace {

bool ParseObjVertexIndex(const std::string& token, int totalVertices, int& outIndex) {
    size_t slashPos = token.find('/');
    std::string numPart = (slashPos == std::string::npos) ? token : token.substr(0, slashPos);
    if (numPart.empty()) return false;

    int rawIdx = 0;
    try {
        rawIdx = std::stoi(numPart);
    } catch (...) {
        return false;
    }

    int idx = (rawIdx > 0) ? (rawIdx - 1) : (totalVertices + rawIdx);
    if (idx < 0 || idx >= totalVertices) return false;
    outIndex = idx;
    return true;
}

} // namespace

std::unique_ptr<Mesh3D> ObjLoader::LoadFromFile(const std::wstring& path,
                                                std::wstring& outError) {
    std::filesystem::path fsPath(path);
    std::ifstream file(fsPath);
    if (!file.is_open()) {
        outError = L"Не вдалося відкрити файл для читання.";
        return nullptr;
    }

    std::vector<Vec3> verts;
    std::vector<Face> tris;
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream ss(line);
        ss.imbue(std::locale::classic());
        std::string tag;
        ss >> tag;

        if (tag == "v") {
            double x = 0.0, y = 0.0, z = 0.0;
            if (ss >> x >> y >> z) {
                verts.emplace_back(x, y, z);
            }
        } else if (tag == "f") {
            std::vector<int> poly;
            std::string tok;
            int totalVerts = static_cast<int>(verts.size());
            while (ss >> tok) {
                int idx = 0;
                if (ParseObjVertexIndex(tok, totalVerts, idx)) {
                    poly.push_back(idx);
                }
            }
            // Тріангуляція віялом для довільних багатокутників (3, 4 і більше вершин)
            for (size_t k = 1; k + 1 < poly.size(); ++k) {
                tris.push_back({ poly[0], poly[k], poly[k + 1] });
            }
        }
    }

    if (verts.empty() || tris.empty()) {
        outError = L"Файл не містить коректних вершин (v) або граней (f).";
        return nullptr;
    }

    std::wstring modelName = L"OBJ: " + fsPath.filename().wstring();
    return std::make_unique<ObjMesh>(modelName, std::move(verts), std::move(tris));
}

bool ObjLoader::SaveToFile(const Mesh3D& mesh,
                           const std::wstring& path,
                           std::wstring& outError) {
    std::filesystem::path fsPath(path);
    std::ofstream file(fsPath);
    if (!file.is_open()) {
        outError = L"Не вдалося створити файл для збереження.";
        return false;
    }

    file.imbue(std::locale::classic());
    file << "# Exported by RGR 3D Graphics Viewer (IM-55, Variant 15)\n";
    file << std::fixed << std::setprecision(6);

    for (const auto& v : mesh.GetVertices()) {
        file << "v " << v.x << ' ' << v.y << ' ' << v.z << '\n';
    }
    for (const auto& f : mesh.GetFaces()) {
        file << "f " << (f.i0 + 1) << ' ' << (f.i1 + 1) << ' ' << (f.i2 + 1) << '\n';
    }

    if (!file.good()) {
        outError = L"Помилка запису даних у файл.";
        return false;
    }
    return true;
}