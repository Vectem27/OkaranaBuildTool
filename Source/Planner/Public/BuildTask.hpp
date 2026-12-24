#pragma once

#include "NativeArtifact.hpp"

#include <unordered_set>

namespace OBT
{
    using BuildTaskId = std::size_t;

    struct BuildTask
    {
        BuildTaskId id;

        std::unordered_set<NativeArtifact> inputArtifacts;
        std::unordered_set<NativeArtifact> outputArtifacts;
    };
}
