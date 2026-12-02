#include "SimulationFacade.h"

#include <Data/Descs.h>

SimulationFacade _SimulationFacade::_instance;

SimulationFacade _SimulationFacade::get()
{
    return _instance;
}

void _SimulationFacade::readSimulationData(std::function<void(ContentDesc const&)> const& reader)
{
    auto data = getSimulationData();
    reader(data);
}

void _SimulationFacade::setSimulationDataOwned(ContentDesc dataToUpdate)
{
    setSimulationData(dataToUpdate);
}
