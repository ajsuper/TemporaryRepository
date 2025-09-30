#include "core/ecs.h"
#include "core/math.h"
#include "core/log.h"

#include "graphics/fbo.h"
#include "graphics/render.h"
#include "graphics/shader.h"
#include "graphics/uniforms.h"
#include "graphics/user_input.h"
#include "graphics/window.h"
#include "graphics/scene.h"

//#include "utils/lod.h"
#include "utils/voxel_io.h"
#include "utils/voxel_management.h"
//#include "utils/voxel_math.h"

void error_callback(int error, const char* description) {
    std::cerr << "GLFW Error (" << error << "): " << description << std::endl;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) { 
    int width1, height1;
    glfwGetFramebufferSize(window, &width1, &height1);
    width1 = width1;
    height1 = height1;
    glViewport(0, 0, width1, height1);
}

void createScene(int xSize, int ySize, int zSize, int resolution, int scale) {
    int chunkScale = projv::utils::createChunkScaleFromVoxelScaleAndResolution(scale, resolution);
    int centerX = resolution/2;
    int centerY = resolution/2;
    int centerZ = resolution/2;
    int radius = resolution/2 - 10;

    std::vector<projv::ChunkHeader> chunkHeaders;
    projv::ChunkHeader chunkHeader = projv::utils::createChunkHeader(chunkHeaders, projv::core::vec3(0, 0, 0), scale, resolution);
    projv::VoxelBatch voxelBatch = projv::utils::createVoxelBatch();
    for(int i = 0; i < resolution; i++) {
        for(int j = 0; j < resolution; j++) {
            for(int k = 0; k < resolution; k++) {
                if(projv::core::distance(projv::core::vec3({i, j, k}), projv::core::vec3({centerX, centerY, centerZ})) < radius) {
                    projv::Voxel voxel = projv::utils::createVoxel({255, 255, 0}, projv::core::ivec3({i, j, k}));
                    projv::utils::addVoxelToVoxelBatch(voxel, voxelBatch);
                }
            }
        }
    }
    projv::Chunk chunk = projv::utils::createChunk(chunkHeader);
    projv::utils::moveVoxelBatchToChunk(voxelBatch, chunk);
    projv::utils::updateChunkFromItsVoxelBatch(chunk);
    projv::utils::writeChunkToDisk("./generatedScene", chunk);
}

struct globalFlags {
    bool updateScene;
};

void startup(projv::Application& app) {
   // Create global resources.
    projv::RenderInstance& renderInstance = projv::core::createGlobalResource<projv::RenderInstance>(app.world);
    projv::Scene& scene = projv::core::createGlobalResource<projv::Scene>(app.world);
    globalFlags& flags = projv::core::createGlobalResource<globalFlags>(app.world);
    //scene = generateScene({1, 1, 1}, 15);
    createScene(1, 1, 1, 256, 1);
    //auto vox_scene = load_vox_scene_with_groups("/home/amartin/Documents/3DModels/gallery/gallery.vox");
    //createChunk(vox_scene);
    scene = projv::utils::loadSceneFromDisk("./generatedScene");
    std::cout << "Scne chunik#:" << scene.chunks.size() << std::endl;
    flags.updateScene = true;

    // Assign global resources.
    renderInstance = projv::graphics::initializeRenderInstance(200, 200, "John");
    // Add our shader.
    GLuint rayMarcher = projv::graphics::compileVertexAndFragmentShaders("/home/amartin/Development/CPP/projectVDemos/NextOne/shaders/vertexShader.glsl", "/home/amartin/Development/CPP/projectVDemos/LODChange/shaders/fragmentShader.frag");
    GLuint copyColors = projv::graphics::compileVertexAndFragmentShaders("/home/amartin/Development/CPP/TerrainGenerationExperimentation/UsingFromGroundUp/shaders/vertexShader.glsl", "/home/amartin/Development/CPP/TerrainGenerationExperimentation/UsingFromGroundUp/shaders/copyColors.frag");
    projv::graphics::addShaderToRenderInstance(renderInstance, rayMarcher, "rayMarcher");
    projv::graphics::addShaderToRenderInstance(renderInstance, copyColors, "copyColors");

    // Set our callbacks.
    projv::graphics::setErrorCallback(error_callback); // Should have default callbacks that can be overwritten.
    projv::graphics::setFrameBufferSizeCallback(renderInstance, framebuffer_size_callback);
    // Add our window framebuffer.
    projv::FrameBuffer outputFrameBuffer = projv::graphics::createWindowFrameBufferObject();
    projv::FrameBuffer defaultFrameBuffer = projv::graphics::createDefaultFrameBufferObject(100, 100);
    projv::graphics::addFramebufferToRenderInstance(renderInstance, outputFrameBuffer, "outputFBO");
    projv::graphics::addFramebufferToRenderInstance(renderInstance, defaultFrameBuffer, "defaultFBO");

    projv::graphics::passSceneToOpenGL(scene);
}

void update(projv::Application& app) {
    static auto lastFrameTime = std::chrono::high_resolution_clock::now();
    static double frameTimeAccumulator = 0.0;

    auto currentFrameTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> frameDuration = currentFrameTime - lastFrameTime;
    lastFrameTime = currentFrameTime;
    double frameTimeMs = frameDuration.count() * 1000.0;
    projv::core::info("PROFILING: Frame time {}ms", frameTimeMs);

    // Get our shader.
    projv::RenderInstance& renderInstance = projv::core::getGlobalResource<projv::RenderInstance>(app.world);
    projv::Scene& scene = projv::core::getGlobalResource<projv::Scene>(app.world);
    globalFlags& flags = projv::core::getGlobalResource<globalFlags>(app.world);

    GLuint rayMarcher = projv::graphics::getShaderFromRenderInstance(renderInstance, "rayMarcher");
    projv::FrameBuffer& defaultFBO = projv::graphics::getFramebufferFromRenderInstance(renderInstance, "defaultFBO");

    int width, height;
    glfwGetFramebufferSize(renderInstance.window, &width, &height);
    glViewport(0, 0, width, height);

    double xpos, ypos;
    glfwGetCursorPos(renderInstance.window, &xpos, &ypos);
    int x = static_cast<int>(xpos);
    int y = height - static_cast<int>(ypos); // Flip y-coordinate as OpenGL's origin is bottom-left
    glBindFramebuffer(GL_READ_FRAMEBUFFER, defaultFBO.buffer);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    
    GLfloat pixel_color[2];
    glReadPixels(x, y, 1, 1, GL_RG, GL_FLOAT, pixel_color);
    
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    
    if(width != defaultFBO.width || height != defaultFBO.height) {
        defaultFBO = projv::graphics::createDefaultFrameBufferObject(width, height);
    }

    projv::graphics::moveCameraFromUserInput(renderInstance.window);
    projv::graphics::updateCameraInShader(rayMarcher);
    projv::graphics::updateResolutionInShader(rayMarcher, renderInstance.window);
}

void render(projv::Application& app) {
    glfwPollEvents(); // Processes inputs & window events.
    // Access global render state (window, shaders, FBOs).
    projv::RenderInstance& renderInstance = projv::core::getGlobalResource<projv::RenderInstance>(app.world);
    projv::Scene& scene = projv::core::getGlobalResource<projv::Scene>(app.world);
    globalFlags& flags = projv::core::getGlobalResource<globalFlags>(app.world);

    GLuint rayMarcher = projv::graphics::getShaderFromRenderInstance(renderInstance, "rayMarcher");
    GLuint copyColors = projv::graphics::getShaderFromRenderInstance(renderInstance, "copyColors");
    projv::FrameBuffer outputFBO = projv::graphics::getFramebufferFromRenderInstance(renderInstance, "outputFBO");
    projv::FrameBuffer defaultFBO = projv::graphics::getFramebufferFromRenderInstance(renderInstance, "defaultFBO");

    // Set our viewport based on the window size.
    int width, height;
    glfwGetFramebufferSize(renderInstance.window, &width, &height);
    glViewport(0, 0, width, height);

    // Render and swap buffers
    projv::graphics::renderFragmentShaderToTargetBuffer(renderInstance, rayMarcher, defaultFBO);
    projv::graphics::renderFragmentShaderToTargetBufferWithOneInputBuffer(renderInstance, copyColors, defaultFBO, outputFBO);

    glfwSwapInterval(4);
    glfwSwapBuffers(renderInstance.window);
}

int main() {
    projv::Application app = projv::core::createApp();
    projv::core::assignSystemStage(app, projv::SystemStage::Startup, startup);
    projv::core::assignSystemStage(app, projv::SystemStage::Update, update);
    projv::core::assignSystemStage(app, projv::SystemStage::Render, render);
    projv::core::runApplication(app);
    return 0;
}
