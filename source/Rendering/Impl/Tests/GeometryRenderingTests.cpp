#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <thread>
#include <vector>
#include <span>

#include <gtest/gtest.h>
#include <imgui.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <Base/ExitScopeGuard.h>
#include <Engine/Impl/SimulationFacadeImpl.h>
#include <GLFW/glfw3.h>

#include <Rendering/Impl/Shaders/ShaderSources.h>
#include <Rendering/Impl/GeometryShaderExpansion.h>
#include <Rendering/Impl/Shader.h>
#include <Rendering/Impl/SimulationRenderer.h>
#include <Rendering/Impl/VulkanContext.h>
#include <Rendering/Impl/VulkanFrameRenderer.h>

namespace
{
    auto constexpr SIZE = 256;

    class GeometryRenderingTests : public ::testing::Test
    {
    protected:
        static void SetUpTestSuite()
        {
            ASSERT_EQ(glfwInit(), GLFW_TRUE);
            glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
            glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
            window = glfwCreateWindow(SIZE, SIZE, "ALIEN rendering tests", nullptr, nullptr);
            ASSERT_NE(window, nullptr);
            VulkanContext::get().setup(window, std::nullopt);
        }

        static void TearDownTestSuite()
        {
            VulkanContext::get().shutdown();
            if (window != nullptr)
            {
                glfwDestroyWindow(window);
                window = nullptr;
            }
            glfwTerminate();
        }

        void TearDown() override
        {
            auto& context = VulkanContext::get();
            context.releasePendingResources();
            for (auto& buffer : buffers)
            {
                context.destroyBuffer(buffer);
            }
            for (auto& image : images)
            {
                context.destroyImage(image);
            }
        }

        template <typename T>
        VkBuffer upload(std::span<T const> data)
        {
            auto buffer = VulkanContext::get().createBuffer(
                data.size_bytes(),
                VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                VulkanMemory::HostVisible);
            std::memcpy(buffer.mapped, data.data(), data.size_bytes());
            buffers.emplace_back(buffer);
            return buffer.buffer;
        }

        Shader createShader(ShaderSources::ShaderSource const& sources, bool expandGeometry = true)
        {
            auto shader = _Shader::createFromSource(sources.vertex, sources.fragment, sources.geometry, expandGeometry);
            shader->setVec2("viewportSize", {SIZE, SIZE});
            shader->setVec2("worldSize", {16.0f, 16.0f});
            shader->setVec2("rectUpperLeft", {0.0f, 0.0f});
            shader->setVec2("rectLowerRight", {16.0f, 16.0f});
            shader->setFloat("zoom", 16.0f);
            shader->setFloat("radius", 16.0f);
            shader->setFloat("renderScale", 1.0f);
            shader->setFloat("solidBrightness", 1.0f);
            shader->setFloat("lifetime", 0.1f);
            return shader;
        }

        std::vector<uint8_t> render(Shader const& shader, PipelineState state, VkBuffer vertices, uint64_t count, VkBuffer indices = VK_NULL_HANDLE)
        {
            auto& context = VulkanContext::get();
            auto target = context.createImage({SIZE, SIZE}, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
            images.emplace_back(target);
            auto readback = context.createBuffer(SIZE * SIZE * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, VulkanMemory::HostReadback);
            buffers.emplace_back(readback);
            state.colorFormat = target.format;
            context.submitAndWait(
                [&](VkCommandBuffer commandBuffer)
                {
                    VulkanContext::useImage(commandBuffer, target, ImageUsage::ColorAttachment);
                    VkRenderingAttachmentInfo attachment{
                        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                        .imageView = target.view,
                        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                        .clearValue = {},
                    };
                    VkRenderingInfo rendering{
                        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                        .renderArea = {{0, 0}, {SIZE, SIZE}},
                        .layerCount = 1,
                        .colorAttachmentCount = 1,
                        .pColorAttachments = &attachment,
                    };
                    vkCmdBeginRendering(commandBuffer, &rendering);
                    VkViewport viewport{0.0f, 0.0f, SIZE, SIZE, 0.0f, 1.0f};
                    VkRect2D scissor{{0, 0}, {SIZE, SIZE}};
                    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
                    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
                    shader->draw(commandBuffer, state, vertices, count, indices);
                    vkCmdEndRendering(commandBuffer);
                    VulkanContext::useImage(commandBuffer, target, ImageUsage::TransferSource);
                    VkBufferImageCopy copy{
                        .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                        .imageExtent = {SIZE, SIZE, 1},
                    };
                    vkCmdCopyImageToBuffer(commandBuffer, target.image, target.layout, readback.buffer, 1, &copy);
                });
            std::vector<uint8_t> result(SIZE * SIZE * 4);
            std::memcpy(result.data(), readback.mapped, result.size());
            return result;
        }

        static void expectVisible(std::vector<uint8_t> const& pixels)
        {
            size_t colored = 0;
            for (size_t i = 0; i < pixels.size(); i += 4)
            {
                if (pixels.at(i) != 0 || pixels.at(i + 1) != 0 || pixels.at(i + 2) != 0)
                {
                    ++colored;
                }
            }
            EXPECT_GT(colored, 10u);
            EXPECT_LT(colored, SIZE * SIZE);
        }

        void expectMatchesNative(
            ShaderSources::ShaderSource const& sources,
            PipelineState state,
            VkBuffer vertices,
            uint64_t count,
            VkBuffer indices = VK_NULL_HANDLE)
        {
            auto shader = createShader(sources);
            auto expanded = render(shader, state, vertices, count, indices);
            expectVisible(expanded);
            if (VulkanContext::get().isGeometryShaderSupported())
            {
                auto native = render(createShader(sources, false), state, vertices, count, indices);
                ASSERT_EQ(expanded.size(), native.size());
                for (size_t i = 0; i < expanded.size(); ++i)
                {
                    ASSERT_NEAR(expanded.at(i), native.at(i), 1) << "channel " << i;
                }
            }
        }

        inline static GLFWwindow* window = nullptr;
        std::vector<VulkanBuffer> buffers;
        std::vector<VulkanImage> images;
    };

    TEST_F(GeometryRenderingTests, IndexedLinesAndTriangles)
    {
        std::vector<ObjectVertexData> vertices{
            {{2.0f, 2.0f, 0.1f}, {1.0f, 0.2f, 0.1f}, 0, 0.0f, 0.0f},
            {{13.0f, 3.0f, 0.2f}, {0.2f, 1.0f, 0.1f}, 0, 0.0f, 0.0f},
            {{7.0f, 13.0f, 0.3f}, {0.1f, 0.2f, 1.0f}, 0, 0.0f, 0.0f},
        };
        std::vector<uint32_t> lineIndices{2, 0, 1, 2};
        std::vector<uint32_t> triangleIndices{2, 0, 1};
        auto buffer = upload(std::span<ObjectVertexData const>(vertices));
        expectMatchesNative(
            ShaderSources::Line,
            {.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST, .vertexLayout = VertexLayout::Objects},
            buffer,
            lineIndices.size(),
            upload(std::span<uint32_t const>(lineIndices)));
        expectMatchesNative(
            ShaderSources::Triangle,
            {.vertexLayout = VertexLayout::Objects},
            buffer,
            triangleIndices.size(),
            upload(std::span<uint32_t const>(triangleIndices)));
        std::vector<ObjectVertexData> flattened;
        for (auto index : lineIndices)
        {
            flattened.emplace_back(vertices.at(index));
        }
        auto lineState = PipelineState{.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST, .vertexLayout = VertexLayout::Objects};
        auto indexed = render(createShader(ShaderSources::Line), lineState, buffer, lineIndices.size(), upload(std::span<uint32_t const>(lineIndices)));
        auto direct = render(createShader(ShaderSources::Line), lineState, upload(std::span<ObjectVertexData const>(flattened)), flattened.size());
        EXPECT_EQ(indexed, direct);
    }

    TEST_F(GeometryRenderingTests, SelectedObjectsAndIndependentInstances)
    {
        std::vector<SelectedObjectVertexData> vertices{{{4.0f, 4.0f}}, {{12.0f, 12.0f}}};
        auto shader = createShader(ShaderSources::SelectedObject);
        auto buffer = upload(std::span<SelectedObjectVertexData const>(vertices));
        auto state = PipelineState{.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST, .vertexLayout = VertexLayout::SelectedObjects};
        auto pixels = render(shader, state, buffer, vertices.size());
        expectVisible(pixels);
        auto litNear = [&](int x, int y)
        {
            int lit = 0;
            for (int py = y - 12; py <= y + 12; ++py)
            {
                for (int px = x - 12; px <= x + 12; ++px)
                {
                    lit += pixels.at((py * SIZE + px) * 4 + 3) != 0 ? 1 : 0;
                }
            }
            return lit;
        };
        EXPECT_GT(litNear(64, 192), 10);
        EXPECT_GT(litNear(192, 64), 10);
        EXPECT_EQ(litNear(128, 128), 0);
        expectMatchesNative(ShaderSources::SelectedObject, state, buffer, vertices.size());
    }

    TEST_F(GeometryRenderingTests, ConnectionArrowStripsAndConditionalEmission)
    {
        for (auto weights : {std::array{0.0f, 0.0f}, std::array{1.0f, -0.5f}, std::array{-1.0f, 0.0f}})
        {
            std::vector<ConnectionArrowVertexData> vertices{
                {{3.0f, 5.0f}, {1.0f, 0.2f, 0.1f}, weights.at(0), weights.at(1)},
                {{13.0f, 11.0f}, {0.1f, 0.2f, 1.0f}, weights.at(0), weights.at(1)},
            };
            expectMatchesNative(
                ShaderSources::SelectedConnection,
                {.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST, .vertexLayout = VertexLayout::SelectedConnections},
                upload(std::span<ConnectionArrowVertexData const>(vertices)),
                vertices.size());
        }
    }

    TEST_F(GeometryRenderingTests, AttackEvents)
    {
        std::vector<AttackEventVertexData> vertices{{{3.0f, 5.0f}, {1.0f, 0.1f, 0.1f}}, {{13.0f, 11.0f}, {1.0f, 0.2f, 0.1f}}};
        expectMatchesNative(
            ShaderSources::AttackEvent,
            {.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST, .vertexLayout = VertexLayout::AttackEvents},
            upload(std::span<AttackEventVertexData const>(vertices)),
            vertices.size());
    }

    TEST_F(GeometryRenderingTests, LocationShapesAndIntegerAttributes)
    {
        for (auto shape : {0, 1})
        {
            std::vector<LocationVertexData> vertices{
                {{8.0f, 8.0f}, {0.2f, 0.5f, 0.8f}, shape, 3.0f, 2.0f, 1.0f, 0.8f, 0, 0.0f, 0.0f, 1},
            };
            expectMatchesNative(
                ShaderSources::Location,
                {.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST, .vertexLayout = VertexLayout::Locations},
                upload(std::span<LocationVertexData const>(vertices)),
                vertices.size());
        }
    }

    TEST_F(GeometryRenderingTests, TexturedOverlaysAndDetonations)
    {
        std::vector<uint8_t> texels(SIZE * SIZE * 4, 255);
        auto texture = VulkanContext::get().createSampledImage(texels.data(), {SIZE, SIZE});
        images.emplace_back(texture);
        std::vector<uint8_t> atlasPixels(512 * 512 * 4, 255);
        for (int y = 0; y < 512; ++y)
        {
            for (int x = 0; x < 512; ++x)
            {
                atlasPixels.at((y * 512 + x) * 4) = static_cast<uint8_t>((y / 20 + 1) * 8);
            }
        }
        auto atlas = VulkanContext::get().createSampledImage(atlasPixels.data(), {512, 512});
        images.emplace_back(atlas);
        for (auto stateAndRow : {std::array{(3 << 8) | 2, 2}, std::array{0, 14}, std::array{2 << 8, 16}})
        {
            std::vector<ObjectVertexData> vertices{{{3.0f, 8.0f, 0.1f}, {0.4f, 0.6f, 0.8f}, stateAndRow.at(0), 0.0f, 0.0f}};
            auto overlay = createShader(ShaderSources::CellTypeOverlay);
            overlay->setTexture("overlayTexture", atlas);
            auto pixels = render(
                overlay,
                {.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST, .vertexLayout = VertexLayout::Objects},
                upload(std::span<ObjectVertexData const>(vertices)),
                vertices.size());
            expectVisible(pixels);
            EXPECT_NEAR(pixels.at((128 * SIZE + 80) * 4), (stateAndRow.at(1) + 1) * 8, 1);
        }
        std::vector<std::array<float, 4>> detonations{{8.0f, 8.0f, 0.5f, 0.04f}};
        auto detonation = createShader(ShaderSources::DetonationEvent);
        detonation->setTexture("inputTexture1", texture);
        expectVisible(render(
            detonation,
            {.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST, .vertexLayout = VertexLayout::DetonationInstances},
            upload(std::span<std::array<float, 4> const>(detonations)),
            detonations.size()));
    }

    TEST_F(GeometryRenderingTests, StripWindingFlatValuesAndRestarts)
    {
        auto vertex = std::string_view(R"(
#version 450
layout(location = 0) in vec2 aPos;
void main()
{
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)");
        auto geometry = std::string_view(R"(
#version 450
layout(points) in;
layout(triangle_strip, max_vertices = 7) out;
out vec2 uv;
flat out int tag;
void main()
{
    vec2 center = gl_in[0].gl_Position.xy;
    tag = 1; uv = vec2(0.0, 0.0); gl_Position = vec4(center + vec2(-0.8, -0.8), 0.0, 1.0); EmitVertex();
    tag = 2; uv = vec2(1.0, 0.0); gl_Position = vec4(center + vec2( 0.8, -0.8), 0.0, 1.0); EmitVertex();
    tag = 3; uv = vec2(0.0, 1.0); gl_Position = vec4(center + vec2(-0.8,  0.8), 0.0, 1.0); EmitVertex();
    tag = 4; uv = vec2(1.0, 1.0); gl_Position = vec4(center + vec2( 0.8,  0.8), 0.0, 1.0); EmitVertex();
    EndPrimitive();
    tag = 5; uv = vec2(0.0); gl_Position = vec4(-0.2, -0.2, 0.0, 1.0); EmitVertex();
    tag = 6; uv = vec2(0.0); gl_Position = vec4( 0.2, -0.2, 0.0, 1.0); EmitVertex();
    tag = 7; uv = vec2(0.0); gl_Position = vec4( 0.0,  0.2, 0.0, 1.0); EmitVertex();
    EndPrimitive();
}
)");
        auto fragment = std::string_view(R"(
#version 450
in vec2 uv;
flat in int tag;
out vec4 color;
void main()
{
    color = vec4(uv, float(tag) / 8.0, gl_FrontFacing ? 1.0 : 0.0);
}
)");
        std::vector<SelectedObjectVertexData> vertices{{{0.0f, 0.0f}}};
        auto buffer = upload(std::span<SelectedObjectVertexData const>(vertices));
        auto sources = ShaderSources::ShaderSource{vertex, fragment, geometry};
        auto state = PipelineState{.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST, .vertexLayout = VertexLayout::SelectedObjects};
        auto pixels = render(createShader(sources), state, buffer, 1);
        auto pixel = [&](int x, int y, int channel) { return pixels.at((y * SIZE + x) * 4 + channel); };
        EXPECT_NEAR(pixel(64, 64, 0), 48, 1);
        EXPECT_NEAR(pixel(64, 64, 1), 48, 1);
        EXPECT_NEAR(pixel(64, 64, 2), 32, 1);
        EXPECT_NEAR(pixel(192, 192, 0), 208, 1);
        EXPECT_NEAR(pixel(192, 192, 1), 208, 1);
        EXPECT_NEAR(pixel(192, 192, 2), 64, 1);
        EXPECT_EQ(pixel(64, 64, 3), pixel(192, 192, 3));
        EXPECT_NEAR(pixel(128, 120, 2), 159, 1);
        EXPECT_EQ(pixel(5, 5, 3), 0);
        expectMatchesNative(sources, state, buffer, 1);
    }

    TEST_F(GeometryRenderingTests, CompleteRasterGraphAndLabelAtlas)
    {
        auto imguiContext = ImGui::CreateContext();
        ExitScopeGuard destroyContext([&] { ImGui::DestroyContext(imguiContext); });
        auto font = ImGui::GetIO().Fonts->AddFontDefault();
        unsigned char* pixels = nullptr;
        int width = 0;
        int height = 0;
        ImGui::GetIO().Fonts->GetTexDataAsAlpha8(&pixels, &width, &height);
        ASSERT_NE(pixels, nullptr);
        ExitScopeGuard shutdownRenderer([] { SimulationRenderer::get().shutdown(); });
        EXPECT_NO_THROW(SimulationRenderer::get().setup(font));
    }

    TEST_F(GeometryRenderingTests, LiveMetalScenePassesThroughTheCompleteRasterGraph)
    {
        auto facade = std::make_shared<_SimulationFacadeImpl>();
        _SimulationFacadeImpl::set(facade);
        ExitScopeGuard closeSimulation(
            [&]
            {
                facade->closeSimulation();
                _SimulationFacadeImpl::set(nullptr);
            });
        SimulationParameters parameters;
        parameters.friction.baseValue = 0;
        parameters.cellDeathProbability.baseValue = ColorVector<float>::uniform(0);
        facade->newSimulation(0, {128, 128}, parameters);
        auto imguiContext = ImGui::CreateContext();
        ExitScopeGuard destroyContext([&] { ImGui::DestroyContext(imguiContext); });
        auto font = ImGui::GetIO().Fonts->AddFontDefault();
        unsigned char* fontPixels = nullptr;
        int width = 0;
        int height = 0;
        ImGui::GetIO().Fonts->GetTexDataAsAlpha8(&fontPixels, &width, &height);
        ExitScopeGuard shutdownRenderer([] { SimulationRenderer::get().shutdown(); });
        SimulationRenderer::get().setup(font);
        RenderView view{.viewSize = {SIZE, SIZE}, .zoomFactor = 8, .visibleWorldRect = {{0, 0}, {32, 32}}};
        auto background = SimulationRenderer::get().renderPicture(view);
        auto content = ContentDesc().addCreature({
            ObjectDesc().id(101).pos({15, 15}).color(1).type(CellDesc().usableEnergy(180)),
            ObjectDesc().id(102).pos({16, 15}).color(2).type(CellDesc().usableEnergy(180)),
            ObjectDesc().id(103).pos({15.5f, 16}).color(3).type(CellDesc().usableEnergy(180)),
        });
        content.addConnection(101, 102).addConnection(102, 103).addConnection(103, 101);
        content._objects.push_back(ObjectDesc().id(104).pos({7, 8}).vel({0.5f, 0}).color(4).type(SolidDesc().energy(150)));
        content._objects.push_back(ObjectDesc().id(105).pos({23, 22}).color(5).type(FluidDesc().energy(120)));
        facade->setSimulationData(content);
        auto first = SimulationRenderer::get().renderPicture(view);
        EXPECT_EQ(SIZE * SIZE * PictureData::NumChannels, first.pixels.size());
        EXPECT_NE(background.pixels, first.pixels);
        facade->calcTimesteps(5);
        auto second = SimulationRenderer::get().renderPicture(view);
        EXPECT_NE(first.pixels, second.pixels);
        EXPECT_EQ(5, facade->getCurrentTimestep());
        auto data = facade->getSimulationData();
        auto moving = std::ranges::find(data._objects, uint64_t(104), &ObjectDesc::_id);
        ASSERT_NE(moving, data._objects.end());
        EXPECT_GT(moving->_pos.x, 8.0f);
        view.zoomFactor = 64;
        view.visibleWorldRect = {{14, 14}, {18, 18}};
        view.cellDetailOverlay = true;
        auto detail = SimulationRenderer::get().renderPicture(view);
        EXPECT_NE(second.pixels, detail.pixels);
        EXPECT_EQ(5, facade->getCurrentTimestep());
        if (auto directory = std::getenv("ALIEN_RENDER_TEST_OUTPUT_DIR"))
        {
            std::filesystem::create_directories(directory);
            auto save = [&](char const* name, PictureData const& picture)
            {
                auto path = std::filesystem::path(directory) / name;
                EXPECT_NE(
                    0,
                    stbi_write_png(
                        path.string().c_str(),
                        picture.resolution.x,
                        picture.resolution.y,
                        PictureData::NumChannels,
                        picture.pixels.data(),
                        picture.resolution.x * PictureData::NumChannels));
            };
            save("metal-scene-before.png", first);
            save("metal-scene-after.png", second);
            save("metal-scene-detail.png", detail);
        }
    }

    TEST_F(GeometryRenderingTests, RunningFramesConsumeBackgroundGeometryAndDiscardPreviousSessions)
    {
        auto facade = std::make_shared<_SimulationFacadeImpl>();
        _SimulationFacadeImpl::set(facade);
        ExitScopeGuard closeSimulation(
            [&]
            {
                facade->closeSimulation();
                _SimulationFacadeImpl::set(nullptr);
            });
        SimulationParameters parameters;
        parameters.friction.baseValue = 0;
        facade->newSimulation(0, {64, 64}, parameters);
        auto imguiContext = ImGui::CreateContext();
        ExitScopeGuard destroyContext([&] { ImGui::DestroyContext(imguiContext); });
        auto font = ImGui::GetIO().Fonts->AddFontDefault();
        unsigned char* pixels = nullptr;
        int width = 0;
        int height = 0;
        ImGui::GetIO().Fonts->GetTexDataAsAlpha8(&pixels, &width, &height);
        auto& renderer = SimulationRenderer::get();
        renderer.setup(font);
        ExitScopeGuard shutdownRenderer([&] { renderer.shutdown(); });
        RenderView view{.viewSize = {SIZE, SIZE}, .zoomFactor = 8, .visibleWorldRect = {{0, 0}, {32, 32}}};
        auto background = renderer.renderPicture(view);
        facade->setSimulationData(ContentDesc().objects({ObjectDesc().id(1).pos({16, 16}).type(SolidDesc())}));
        facade->setTpsRestriction(15);
        facade->runSimulation();
        auto& frames = VulkanFrameRenderer::get();
        frames.setup(window);
        ExitScopeGuard shutdownFrames([&] { frames.shutdown(); });
        bool observedObject = false;
        for (int i = 0; i < 12; ++i)
        {
            glfwPollEvents();
            frames.captureScene(0);
            renderer.draw(view);
            frames.render(nullptr);
            if (auto picture = frames.fetchCapturedScene())
            {
                observedObject |= picture->pixels != background.pixels;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        facade->pauseSimulation();
        EXPECT_TRUE(observedObject);
        facade->closeSimulation();
        facade->newSimulation(0, {64, 64}, parameters);
        for (int i = 0; i < 3; ++i)
        {
            frames.captureScene(0);
            renderer.draw(view);
            frames.render(nullptr);
        }
        auto cleared = frames.fetchCapturedScene();
        ASSERT_TRUE(cleared);
        EXPECT_EQ(background.pixels, cleared->pixels);
    }

    TEST(GeometryShaderExpansionTests, RejectsUnsupportedGeometryRatherThanDroppingIt)
    {
        EXPECT_THROW(
            GeometryShaderExpansion::translate(
                Shaders::SelectedObjectVS, "#version 450\nlayout(points) in;\nlayout(line_strip, max_vertices=2) out;\nvoid main(){}"),
            std::invalid_argument);
        EXPECT_THROW(
            GeometryShaderExpansion::translate(
                Shaders::SelectedObjectVS,
                "#version 450\nlayout(points) in;\nlayout(triangle_strip, max_vertices=4) out;\nout vec4 color;\nvoid main(){gl_Layer=1;}"),
            std::invalid_argument);
    }
}
