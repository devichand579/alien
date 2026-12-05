#pragma once

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <Data/Descs.h>

#include "SelectionShallowData.h"
#include "SelectionSceneSource.h"

class SimulationSelection
{
public:
    void clear();
    void retainLiveEntities(ContentDesc const& scene);
    void update(ContentDesc const& scene);
    void switchSelection(ContentDesc const& scene, IntVector2D const& worldSize, RealVector2D const& position, float radius);
    void swapSelection(ContentDesc const& scene, IntVector2D const& worldSize, RealVector2D const& position, float radius);
    void setSelection(ContentDesc const& scene, IntVector2D const& worldSize, RealVector2D const& start, RealVector2D const& end);

    void retainLiveEntities(SelectionSceneSource const& scene);
    void update(SelectionSceneSource const& scene);
    void switchSelection(SelectionSceneSource const& scene, IntVector2D const& worldSize, RealVector2D const& position, float radius);
    void swapSelection(SelectionSceneSource const& scene, IntVector2D const& worldSize, RealVector2D const& position, float radius);
    void setSelection(SelectionSceneSource const& scene, IntVector2D const& worldSize, RealVector2D const& start, RealVector2D const& end);
    SelectionShallowData getShallowData(SelectionSceneSource const& scene, IntVector2D const& worldSize, bool borderlessRendering) const;

    uint8_t getObjectSelection(uint64_t id) const;
    uint8_t getEnergySelection(uint64_t id) const;
    SelectionShallowData getShallowData(ContentDesc const& scene, IntVector2D const& worldSize, bool borderlessRendering) const;
    ContentDesc getSelectedData(ContentDesc const& scene, bool includeClusters) const;
    static ContentDesc getInspectedData(ContentDesc const& scene, std::vector<uint64_t> const& ids);

private:
    std::unordered_map<uint64_t, uint8_t> _objects;
    std::unordered_set<uint64_t> _energies;
};
