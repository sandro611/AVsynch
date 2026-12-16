#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_opengl/juce_opengl.h>
#include "PluginProcessor.h"
#include <atomic>
#include <memory>

#ifndef GLuint
using GLuint = unsigned int;
#endif

class VisualizerCanvas : public juce::Component,
                         private juce::OpenGLRenderer
{
public:
    explicit VisualizerCanvas(AudioSyncVisualizerProcessor& processor);
    ~VisualizerCanvas() override;

    void resized() override;
    void paint(juce::Graphics&) override {}

private:
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;

    void createOrResizeFBO(int w, int h);
    void releaseGLResources();

    AudioSyncVisualizerProcessor& proc;
    juce::OpenGLContext openGLContext;

    std::atomic<int> glWidth { 800 };
    std::atomic<int> glHeight { 600 };

    std::unique_ptr<juce::OpenGLShaderProgram> sceneShader;
    std::unique_ptr<juce::OpenGLShaderProgram> postShader;

    GLuint vaoId = 0;
    GLuint vboId = 0;
    GLuint audioTexId = 0;
    GLuint fboId = 0;
    GLuint fboTexId = 0;

    int fboWidth = 0;
    int fboHeight = 0;

    juce::OpenGLTexture userImageTex;

    uint64_t uploadedImageVer = 0;
    bool hasUserImage = false;

    float userImageW = 1.0f;
    float userImageH = 1.0f;

    double startTimeSec = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VisualizerCanvas)
};
