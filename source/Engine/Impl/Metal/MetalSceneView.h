#pragma once

#include <span>

#include "MetalTypes.h"

namespace AlienMetal
{
    struct SceneView
    {
        std::span<Particle const> particles;
        std::span<Connection const> connections;
        std::span<ParticleProperties const> properties;
        std::span<ObjectEnergy const> objectEnergies;
        std::span<EnergyParticle const> energies;
        std::span<CellStateData const> cellStates;
        std::span<CreatureStateData const> creatureStates;
        std::span<NeuralStateData const> neuralStates;
        std::span<SignalCellData const> signalCells;
        std::span<SignalEntryData const> signalEntries;
        std::span<SensorCellData const> sensorCells;
        std::span<MuscleCellData const> muscleCells;
        std::span<GenomeStateData const> genomeStates;
        std::span<GenomeNodeTemplate const> genomeNodes;
        std::span<NeuralNetworkData const> neuralNetworks;
        std::span<GenomeGeneData const> genomeGenes;
        std::span<SignalEntryData const> genomeEntries;
        std::span<ConstructorNodeData const> genomeConstructors;
    };
}
