#pragma once

#include <cstdint>
#include <memory>
#include <unordered_map>

#include <Data/Descs.h>

#include "GeometryBuffers.h"
#include "SettingsForSimulation.h"

struct GeometryObjectState
{
    uint8_t selected = 0;
    CellEvent event = CellEvent_No;
    uint8_t eventCounter = 0;
    RealVector2D eventPosition;
    uint8_t highlightIntensity = 0;
    float signal = 0;
};

class SimulationGeometryExtractor
{
public:
    SimulationGeometryExtractor();
    ~SimulationGeometryExtractor();
    SimulationGeometryExtractor(SimulationGeometryExtractor const& other);
    SimulationGeometryExtractor& operator=(SimulationGeometryExtractor const& other);
    SimulationGeometryExtractor(SimulationGeometryExtractor&& other) noexcept;
    SimulationGeometryExtractor& operator=(SimulationGeometryExtractor&& other) noexcept;

    void reset(ContentDesc const& scene = {});
    void updateScene(ContentDesc const& scene);
    void copy(
        GeometryBuffers const& buffers,
        ContentDesc const& scene,
        SettingsForSimulation const& settings,
        uint64_t timestep,
        GeometryRequest const& request,
        std::unordered_map<uint64_t, GeometryObjectState> const& states = {});

private:
    struct Workspace;
    struct RenderedActivity
    {
        uint8_t value = 0;
        bool live = false;
        uint16_t timestep = 0;
    };
    void clearLiveFlags();
    std::unordered_map<uint64_t, RenderedActivity> _activities;
    std::unique_ptr<Workspace> _workspace;
};
