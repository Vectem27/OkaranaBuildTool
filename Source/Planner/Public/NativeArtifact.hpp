#pragma once

#include <filesystem>

namespace OBT
{
    enum class NativeArtifactType : uint8_t
    {
        Unknown = 0,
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
            return name == other.name && type == other.type && path == other.path;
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
            return std::hash<std::string>()(
                artifact.name + "Z:Z" + 
                std::to_string(static_cast<uint8_t>(artifact.type)) + "Z:Z" + 
                artifact.path.string());
        }
    };
}