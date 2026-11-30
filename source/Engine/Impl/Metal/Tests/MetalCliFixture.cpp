#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#include <Persister/Interface/SerializerService.h>

namespace
{
    void require(bool value, std::string const& message)
    {
        if (!value)
        {
            throw std::runtime_error(message);
        }
    }

    void near(float actual, float expected, std::string const& field)
    {
        require(std::isfinite(actual) && std::abs(actual - expected) < 0.0005f, "Unexpected CLI output " + field);
    }

    SimulationDesc load(std::filesystem::path const& file)
    {
        SimulationDesc result;
        require(SerializerService::get().deserializeSimulationFromFiles(result, file), "Could not read fixture " + file.string());
        return result;
    }

    SimulationDesc fixture()
    {
        SimulationDesc result;
        result._timestep = 100;
        result._realTime = std::chrono::milliseconds(1234);
        result._worldSize = {128, 128};
        auto& parameters = result._simulationParameters;
        parameters.friction.baseValue = 0;
        parameters.innerFriction.value = 0;
        parameters.pressureStrength.value = 0;
        parameters.viscosityStrength.value = 0;
        parameters.cellDeathProbability.baseValue = ColorVector<float>::uniform(0);
        parameters.numLayers = 1;
        parameters.layerOrderNumbers[0] = 1;
        parameters.layerIds[0] = 1;
        parameters.layerPosition.layerValues[0] = {20, 20};
        parameters.layerVelocity.layerValues[0] = {0.5f, 0.25f};
        parameters.numSources = 1;
        parameters.sourceOrderNumbers[0] = 2;
        parameters.sourceIds[0] = 2;
        parameters.sourcePosition.sourceValues[0] = {40, 40};
        parameters.sourceVelocity.sourceValues[0] = {0.25f, 0.5f};
        result._mainData._objects = {
            ObjectDesc().pos({10, 10}).vel({0.5f, 0.25f}).type(SolidDesc().energy(10)),
            ObjectDesc().pos({30, 30}).type(FluidDesc().energy(20)),
            ObjectDesc().pos({50, 50}).type(FreeCellDesc().energy(30))};
        result._mainData.addCreature(
            {ObjectDesc().pos({70, 70}).type(CellDesc().usableEnergy(100))},
            CreatureDesc().lineageId(7).generation(5),
            GenomeDesc().applyMetaMutations(false).name("CLI fixture genome").genes({GeneDesc().name("Root").nodes({NodeDesc().color(3)})}));
        result._mainData.assignNewEntityIds();
        return result;
    }

    void verify(SimulationDesc const& input, SimulationDesc const& output, uint64_t steps)
    {
        require(output._timestep == input._timestep + steps, "Incorrect output timestep");
        require(output._worldSize == input._worldSize, "World dimensions changed");
        require(output._realTime >= input._realTime, "Real time moved backward");
        require(output._mainData._objects.size() == input._mainData._objects.size(), "Object population changed");
        require(output._mainData._creatures.size() == 1, "Creature metadata was lost");
        require(output._mainData._genomes == input._mainData._genomes, "Genome metadata changed");
        auto delta = static_cast<float>(steps) * input._simulationParameters.timestepSize.value;
        for (size_t i = 0; i < output._mainData._objects.size(); ++i)
        {
            auto const& before = input._mainData._objects.at(i);
            auto const& after = output._mainData._objects.at(i);
            require(before._id == after._id, "Object identity changed");
            near(after._pos.x, before._pos.x + before._vel.x * delta, "position.x");
            near(after._pos.y, before._pos.y + before._vel.y * delta, "position.y");
            near(after._vel.x, before._vel.x, "velocity.x");
            near(after._vel.y, before._vel.y, "velocity.y");
        }
        auto const& parameters = output._simulationParameters;
        near(parameters.layerPosition.layerValues[0].x, input._simulationParameters.layerPosition.layerValues[0].x + 0.5f * delta, "layer position");
        near(parameters.sourcePosition.sourceValues[0].y, input._simulationParameters.sourcePosition.sourceValues[0].y + 0.5f * delta, "source position");
        near(output._mainData._objects.at(3).getCellRef()._usableEnergy, 100, "cell energy");
        require(!output._statistics.colors.empty(), "Statistics history was not saved");
        require(output._statistics.lineages.contains(7), "Lineage statistics were not saved");
    }
}

int main(int argc, char** argv)
{
    try
    {
        require(argc >= 3, "Expected write/verify/compare and file arguments");
        auto mode = std::string(argv[1]);
        if ((mode == "write" || mode == "write-readback-workload") && argc == 3)
        {
            auto input = fixture();
            if (mode == "write-readback-workload")
            {
                for (int y = 0; y < 8; ++y)
                {
                    for (int x = 0; x < 32; ++x)
                    {
                        input._mainData._objects.push_back(ObjectDesc().pos({2.0f + 4 * x, 92.0f + 4 * y}).vel({0.1f, 0}).type(SolidDesc().energy(10)));
                    }
                }
                input._mainData.assignNewEntityIds();
            }
            require(SerializerService::get().serializeSimulationToFiles(argv[2], input), "Could not save CLI input fixture");
        }
        else if (mode == "verify" && argc == 5)
        {
            verify(load(argv[2]), load(argv[3]), std::stoull(argv[4]));
        }
        else if (mode == "compare" && argc == 4)
        {
            auto first = load(argv[2]);
            auto second = load(argv[3]);
            require(first._mainData == second._mainData, "Resumed deterministic scene differs from uninterrupted simulation");
            require(first._simulationParameters == second._simulationParameters, "Resumed parameters differ");
            require(first._timestep == second._timestep, "Resumed timestep differs");
        }
        else
        {
            throw std::invalid_argument("Invalid fixture command");
        }
        std::cout << "CLI fixture check passed\n";
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
