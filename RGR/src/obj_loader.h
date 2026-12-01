#pragma once
#include "mesh.h"
#include <memory>
#include <string>

class ObjLoader {
public:
    static std::unique_ptr<Mesh3D> LoadFromFile(const std::wstring& path,
                                                std::wstring& outError);

    static bool SaveToFile(const Mesh3D& mesh,
                           const std::wstring& path,
                           std::wstring& outError);
};