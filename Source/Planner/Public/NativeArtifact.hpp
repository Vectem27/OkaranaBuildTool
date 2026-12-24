#pragma once

#include <filesystem>

namespace OBT
{
    enum class NativeArtifactType
    {
        Unknown,
        HeaderFile,
        SourceFile,
        PrecompiledHeader, // Precompilation

        ModuleInterface, 
        Object,
        
        StaticLibrary, // Archive

        SharedLibrary, // Link
        Executable
    };

    struct NativeArtifact
    {
        std::string name;
        std::filesystem::path path;
        NativeArtifactType type{NativeArtifactType::Unknown};

        bool operator==(const NativeArtifact& other) const
        {
            return name == other.name;
        }
    };
}

namespace std
{
    template<>
    struct hash<OBT::NativeArtifact>
    {
        std::size_t operator()(const OBT::NativeArtifact& artifact) const
        {
            return std::hash<std::string>()(artifact.name);
        }
    };
}