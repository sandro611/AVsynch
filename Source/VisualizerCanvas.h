#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_opengl/juce_opengl.h>
#include "PluginProcessor.h"
#include <atomic>
#include <memory>
#include <vector>

class VisualizerCanvas : public juce::Component,
                         private juce::OpenGLRenderer
{
public:
    explicit VisualizerCanvas(AudioSyncVisualizerProcessor& processor);
    ~VisualizerCanvas() override;

    void resized() override;
    void paint(juce::Graphics&) override {}

    // Export: render fixed 1024x1024 frames into an MP4 via FFmpeg
    void beginExport(int fps, double durationSec);
    void endExport();
    bool isExporting() const noexcept { return exporting.load(std::memory_order_acquire); }
    juce::File getLastExportFile() const { return exportFile; }

private:
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;

    void createOrResizeFBO(int w, int h);
    void createExportFBO(int w, int h);
    void drawPasses(int w, int h);
    void releaseGLResources();

    AudioSyncVisualizerProcessor& proc;
    juce::OpenGLContext openGLContext;

    std::atomic<int> glWidth  { 800 };
    std::atomic<int> glHeight { 600 };

    std::unique_ptr<juce::OpenGLShaderProgram> sceneShader;
    std::unique_ptr<juce::OpenGLShaderProgram> postShader;

    juce::gl::GLuint vaoId = 0;
    juce::gl::GLuint vboId = 0;
    juce::gl::GLuint audioTexId = 0;
    juce::gl::GLuint fboId = 0;
    juce::gl::GLuint fboTexId = 0;
    int fboWidth = 0;
    int fboHeight = 0;

    juce::OpenGLTexture userImageTex;
    uint64_t uploadedImageVer = 0;
    bool hasUserImage = false;
    float userImageW = 1.0f;
    float userImageH = 1.0f;

    double startTimeSec = 0.0;

    // Export state
    std::atomic<bool> exporting { false };
    static constexpr int exportWidth  = 1024;
    static constexpr int exportHeight = 1024;
    int exportFps = 30;
    double exportDuration = 10.0;
    double exportStartMs = 0.0;
    juce::gl::GLuint exportFboId = 0;
    juce::gl::GLuint exportTexId = 0;
    int exportFboW = 0;
    int exportFboH = 0;
    juce::File exportFile;
    std::FILE* ffmpegPipe = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VisualizerCanvas)
};
