#include "BuildGraph.hpp"

#include <catch2/catch_test_macros.hpp>
#include <vector>

namespace
{
    OBT::NativeArtifact Artifact(const char* path)
    {
        return {.name = path, .path = path};
    }

    OBT::BuildTask Task(
        OBT::BuildTaskId id,
        std::unordered_set<OBT::NativeArtifact> inputs = {},
        std::unordered_set<OBT::NativeArtifact> outputs = {})
    {
        return {.id = id, .inputArtifacts = std::move(inputs), .outputArtifacts = std::move(outputs)};
    }
}

TEST_CASE("BuildGraph orders producers before consumers")
{
    OBT::BuildGraph graph;
    graph.AddTask(Task(1, {Artifact("middle")}, {Artifact("final")}));
    graph.AddTask(Task(2, {Artifact("source")}, {Artifact("middle")}));
    graph.AddTask(Task(3, {}, {Artifact("source")}));
    graph.AddTask(Task(0, {Artifact("external")}));

    REQUIRE(graph.GetDependencies(1) == std::unordered_set<OBT::BuildTaskId>{2});
    REQUIRE(graph.GetDependents(3) == std::unordered_set<OBT::BuildTaskId>{2});
    REQUIRE(graph.GetExecutionOrder() == std::vector<OBT::BuildTaskId>{0, 3, 2, 1});
}

TEST_CASE("BuildGraph counts multiple artifacts from one producer as one dependency")
{
    OBT::BuildGraph graph;
    graph.AddTask(Task(4, {}, {Artifact("a"), Artifact("b")}));
    graph.AddTask(Task(1, {Artifact("a"), Artifact("b")}));

    REQUIRE(graph.GetDependencies(1) == std::unordered_set<OBT::BuildTaskId>{4});
    REQUIRE(graph.GetExecutionOrder() == std::vector<OBT::BuildTaskId>{4, 1});
}

TEST_CASE("BuildGraph schedules a task after all of its producers")
{
    OBT::BuildGraph graph;
    graph.AddTask(Task(1, {Artifact("left"), Artifact("right")}));
    graph.AddTask(Task(3, {Artifact("root")}, {Artifact("right")}));
    graph.AddTask(Task(2, {Artifact("root")}, {Artifact("left")}));
    graph.AddTask(Task(4, {}, {Artifact("root")}));

    REQUIRE(graph.GetExecutionOrder() == std::vector<OBT::BuildTaskId>{4, 2, 3, 1});
}

TEST_CASE("BuildGraph detects cycles")
{
    OBT::BuildGraph graph;
    graph.AddTask(Task(1, {Artifact("b")}, {Artifact("a")}));
    graph.AddTask(Task(2, {Artifact("a")}, {Artifact("b")}));

    REQUIRE_THROWS_AS(graph.GetExecutionOrder(), std::runtime_error);
}

TEST_CASE("BuildGraph detects self dependencies")
{
    OBT::BuildGraph graph;
    graph.AddTask(Task(1, {Artifact("a")}, {Artifact("a")}));

    REQUIRE_THROWS_AS(graph.GetExecutionOrder(), std::runtime_error);
}

TEST_CASE("Replacing a task updates its produced artifacts")
{
    OBT::BuildGraph graph;
    graph.AddTask(Task(2, {}, {Artifact("old")}));
    graph.AddTask(Task(1, {Artifact("old"), Artifact("new")}));
    graph.AddTask(Task(2, {}, {Artifact("new")}));

    REQUIRE(graph.GetDependencies(1) == std::unordered_set<OBT::BuildTaskId>{2});
    REQUIRE(graph.GetExecutionOrder() == std::vector<OBT::BuildTaskId>{2, 1});

    graph.AddTask(Task(3, {}, {Artifact("old")}));
    REQUIRE(graph.GetDependencies(1) == std::unordered_set<OBT::BuildTaskId>{2, 3});
}

TEST_CASE("BuildGraph rejects conflicting producers without changing existing tasks")
{
    OBT::BuildGraph graph;
    graph.AddTask(Task(1, {}, {Artifact("a")}));
    graph.AddTask(Task(2, {}, {Artifact("b")}));

    REQUIRE_THROWS_AS(graph.AddTask(Task(2, {}, {Artifact("a")})), std::invalid_argument);
    REQUIRE(graph.GetTask(2).outputArtifacts.contains(Artifact("b")));
    graph.AddTask(Task(3, {Artifact("b")}));
    REQUIRE(graph.GetDependencies(3) == std::unordered_set<OBT::BuildTaskId>{2});
}

TEST_CASE("An empty BuildGraph has an empty execution order")
{
    OBT::BuildGraph graph;
    REQUIRE(graph.GetExecutionOrder().empty());
    REQUIRE_THROWS_AS(graph.GetTask(1), std::invalid_argument);
}
