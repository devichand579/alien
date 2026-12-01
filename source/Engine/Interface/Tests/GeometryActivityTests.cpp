#include <gtest/gtest.h>

#include <Engine/Interface/SettingsForSimulation.h>
#include <Engine/Interface/SimulationGeometryExtractor.h>

class GeometryActivityTests : public ::testing::Test
{
protected:
    ContentDesc scene =
        ContentDesc().addCreature({ObjectDesc().id(1).pos({20, 20}).type(CellDesc().neuralActivity(NeuralActivityDesc().signals({2, 0, 0, 0, 0, 0, 0, 0})))});
    SettingsForSimulation settings{128, 128, {}, {}};
    GeometryRequest request{.visibleWorldRect = {{0, 0}, {128, 128}}};
    SimulationGeometryExtractor extractor;
    GeometryBuffers buffers = _HostGeometryBuffers::create();

    float activity(uint64_t timestep)
    {
        extractor.copy(buffers, scene, settings, timestep, request);
        return buffers->getCellData().at(0).activity;
    }
};

TEST_F(GeometryActivityTests, SceneUpdatesPreserveHistoryAndForgetRemovedOrReplacedCells)
{
    extractor.reset(scene);
    EXPECT_FLOAT_EQ(1, activity(0));
    scene._objects.at(0).getCellRef()._neuralActivity._signals.at(0) = 0;
    extractor.updateScene(scene);
    EXPECT_GT(activity(1), 0);
    EXPECT_LT(activity(1), 1);

    extractor.updateScene({});
    extractor.updateScene(scene);
    EXPECT_FLOAT_EQ(0, activity(1));

    auto cell = scene._objects.at(0);
    scene._objects.at(0)._type = SolidDesc();
    extractor.updateScene(scene);
    cell.getCellRef()._neuralActivity._signals.at(0) = 2;
    scene._objects.at(0) = cell;
    extractor.updateScene(scene);
    EXPECT_FLOAT_EQ(1, activity(1));
}

TEST_F(GeometryActivityTests, GeometryCopiesRetainOffscreenHistoryAndForgetMissingCells)
{
    EXPECT_FLOAT_EQ(1, activity(0));
    scene._objects.at(0).getCellRef()._neuralActivity._signals.at(0) = 0;
    auto visible = request;
    request.visibleWorldRect = {{80, 80}, {100, 100}};
    extractor.copy(buffers, scene, settings, 1, request);
    EXPECT_TRUE(buffers->getCellData().empty());
    request = visible;
    EXPECT_GT(activity(2), 0);
    EXPECT_LT(activity(2), 1);

    extractor.copy(buffers, {}, settings, 2, request);
    EXPECT_TRUE(buffers->getCellData().empty());
    EXPECT_FLOAT_EQ(0, activity(2));
}
