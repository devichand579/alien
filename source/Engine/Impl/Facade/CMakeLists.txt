add_library(EngineFacade ../SimulationFacadeImpl.cpp ../SimulationFacadeImpl.h)
target_link_libraries(EngineFacade PUBLIC EngineInterface)

if(TARGET GTest::GTest)
    add_executable(SimulationFacadeTests Tests/SimulationFacadeTests.cpp)
    target_link_libraries(SimulationFacadeTests PRIVATE EngineFacade GTest::GTest GTest::Main)
    add_test(NAME SimulationFacadeTests COMMAND SimulationFacadeTests)
endif()
