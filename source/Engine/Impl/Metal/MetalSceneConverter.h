#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include <Data/Descs.h>

#include "MetalTypes.h"
#include "MetalSceneView.h"

namespace AlienMetal
{
    struct SceneBuffers
    {
        std::vector<Particle> particles;
        std::vector<Connection> connections;
        std::vector<ParticleProperties> properties;
        std::vector<std::uint64_t> objectIds;
        std::vector<EnergyParticle> energies;
        std::vector<std::uint64_t> energyIds;
        std::vector<ObjectEnergy> objectEnergies;
        std::vector<CellStateData> cellStates;
        std::vector<CreatureStateData> creatureStates;
        std::vector<UInt> geneNodeCounts;
        std::vector<ConstructorGeneData> constructorGenes;
        std::vector<ConstructorNodeData> constructorNodes;
        std::vector<GenomeGeneData> genomeGenes;
        std::vector<GenomeNodeTemplate> genomeNodes;
        std::vector<SignalEntryData> genomeEntries;
        std::vector<GenomeStateData> genomeStates;
        std::vector<NeuralNetworkData> neuralNetworks;
        std::vector<NeuralStateData> neuralStates;
        std::vector<SignalCellData> signalCells;
        std::vector<SignalEntryData> signalEntries;
        std::vector<SensorCellData> sensorCells;
        std::vector<MuscleCellData> muscleCells;
        std::uint64_t nextEntityId = 1;
    };

    struct LiveSceneMetadata
    {
        std::vector<std::size_t> creatures;
        std::vector<std::size_t> genomes;
    };

    class MetalSceneConverter
    {
    public:
        static SceneBuffers toBuffers(ContentDesc const& description);
        static LiveSceneMetadata selectLiveMetadata(ContentDesc const& description);
        static ContentDesc getLiveScene(ContentDesc description);
        // Passing an rvalue transfers storage; callers must discard that source if conversion fails.
        static ContentDesc updateOwnedScene(
            ContentDesc description,
            SceneView const& view,
            std::span<std::uint64_t const> energyIds,
            bool allowObjectRemoval = false);
        static void updateScene(
            ContentDesc& description,
            std::span<Particle const> particles,
            std::span<Connection const> connections,
            std::span<ParticleProperties const> properties,
            std::span<ObjectEnergy const> objectEnergies,
            std::span<EnergyParticle const> energies,
            std::span<std::uint64_t const> energyIds,
            std::span<CellStateData const> cellStates = {},
            std::span<CreatureStateData const> creatureStates = {},
            std::span<NeuralStateData const> neuralStates = {},
            std::span<SignalCellData const> signalCells = {},
            std::span<SignalEntryData const> signalEntries = {},
            std::span<SensorCellData const> sensorCells = {},
            std::span<MuscleCellData const> muscleCells = {},
            bool allowObjectRemoval = false,
            std::span<GenomeStateData const> genomeStates = {},
            std::span<GenomeNodeTemplate const> genomeNodes = {},
            std::span<NeuralNetworkData const> neuralNetworks = {},
            std::span<GenomeGeneData const> genomeGenes = {},
            std::span<SignalEntryData const> genomeEntries = {},
            std::span<ConstructorNodeData const> genomeConstructors = {});
        static void updateEnergies(
            ContentDesc& description,
            std::span<EnergyParticle const> energies,
            std::span<std::uint64_t const> energyIds,
            bool allowNewParticles = false);
        static void updateObjectEnergies(ContentDesc& description, std::span<ObjectEnergy const> energies, std::span<std::uint64_t const> objectIds);
        static void updateDescription(ContentDesc& description, std::span<Particle const> particles, std::span<std::uint64_t const> objectIds);
        static void updateDescription(
            ContentDesc& description,
            std::span<Particle const> particles,
            std::span<Connection const> connections,
            std::span<std::uint64_t const> objectIds);

    private:
        static void updateObjectEnergiesAtIndices(ContentDesc& description, std::span<ObjectEnergy const> energies, std::span<UInt const> destinations);
        static void updateDescriptionAtIndices(
            ContentDesc& description,
            std::span<Particle const> particles,
            std::span<Connection const> connections,
            std::span<std::uint64_t const> objectIds,
            std::span<UInt const> destinations,
            bool reuseConnectionStorage = false);
    };
}
