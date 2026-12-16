#include "VisualizerCanvas.h"
#include "Shaders.h"
#include <algorithm>

VisualizerCanvas::VisualizerCanvas(AudioSyncVisualizerProcessor& processor)
    : proc(processor)
{
    setOpaque(true);
    openGLContext.setOpenGLVersionRequired(juce::OpenGLContext::openGL3_2);
    openGLContext.setRenderer(this);
    openGLContext.setContinuousRepainting(true);
    openGLContext.attachTo(*this);
}

VisualizerCanvas::~VisualizerCanvas()
{
    openGLContext.detach();
}

void VisualizerCanvas::resized()
{
    const float scale = static_cast<float>(openGLContext.getRenderingScale());
    glWidth.store(std::max(1, juce::roundToInt(getWidth() * scale)), std::memory_order_relaxed);
    glHeight.store(std::max(1, juce::roundToInt(getHeight() * scale)), std::memory_order_relaxed);
}

void VisualizerCanvas::newOpenGLContextCreated()
{
    using namespace juce::gl;

    startTimeSec = juce::Time::getMillisecondCounterHiRes() * 0.001;

    // Fullscreen quad (2 triangles)
    static constexpr float quadVerts[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
        -1.0f,  1.0f,
         1.0f, -1.0f,
         1.0f,  1.0f
    };

    glGenVertexArrays(1, &vaoId);
    glBindVertexArray(vaoId);

    glGenBuffers(1, &vboId);
    glBindBuffer(GL_ARRAY_BUFFER, vboId);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);

    // Compile Pass 1 (Scene) & Pass 2 (Post-FX) shaders
    auto compile = [this](std::unique_ptr<juce::OpenGLShaderProgram>& prog, const juce::String& fragSrc)
    {
        prog = std::make_unique<juce::OpenGLShaderProgram>(openGLContext);
        if (!prog->addVertexShader(VisualShaders::getVertexShader()) ||
            !prog->addFragmentShader(fragSrc) ||
            !prog->link())
        {
            DBG("GLSL Compile/Link Error: " + prog->getLastError());
            prog.reset();
        }
    };

    compile(sceneShader, VisualShaders::getSceneFragmentShader());
    compile(postShader,  VisualShaders::getPostFragmentShader());

    // Create 512x2 RGBA Audio Texture (Row 0 = Spectrum, Row 1 = Waveform)
    glGenTextures(1, &audioTexId);
    glBindTexture(GL_TEXTURE_2D, audioTexId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, AudioAnalyzer::numBins, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    uploadedImageVer = 0;
    hasUserImage = false;
}

void VisualizerCanvas::createOrResizeFBO(int w, int h)
{
    using namespace juce::gl;

    if (w == fboWidth && h == fboHeight && fboId != 0)
        return;

    if (fboTexId != 0) { glDeleteTextures(1, &fboTexId); fboTexId = 0; }
    if (fboId != 0)    { glDeleteFramebuffers(1, &fboId); fboId = 0; }

    fboWidth = w;
    fboHeight = h;

    glGenTextures(1, &fboTexId);
    glBindTexture(GL_TEXTURE_2D, fboTexId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);

    glGenFramebuffers(1, &fboId);
    glBindFramebuffer(GL_FRAMEBUFFER, fboId);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTexId, 0);

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void VisualizerCanvas::renderOpenGL()
{
    using namespace juce::gl;

    if (!sceneShader || !postShader)
        return;

    GLint prevFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);

    const int w = glWidth.load(std::memory_order_relaxed);
    const int h = glHeight.load(std::memory_order_relaxed);
    createOrResizeFBO(w, h);

    const auto params = proc.getVisualParamsSnapshot();
    auto& analyzer = proc.getAudioAnalyzer();
    analyzer.processAndPackTexture(params.inputGain, params.smoothing, params.beatThreshold);
    const auto metrics = analyzer.getMetrics();

    // Update audio texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, audioTexId);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, AudioAnalyzer::numBins, 2,
                    GL_RGBA, GL_UNSIGNED_BYTE, analyzer.getTextureBytes().data());

    // Update user uploaded image if changed
    const uint64_t curVer = proc.getImageVersion();
    if (curVer != uploadedImageVer)
    {
        uploadedImageVer = curVer;
        auto img = proc.getUploadedImageCopy();
        if (img.isValid())
        {
            userImageTex.loadImage(img);
            userImageW = static_cast<float>(img.getWidth());
            userImageH = static_cast<float>(img.getHeight());
            hasUserImage = true;
        }
        else
        {
            userImageTex.release();
            hasUserImage = false;
        }
    }

    const float elapsed = static_cast<float>(juce::Time::getMillisecondCounterHiRes() * 0.001 - startTimeSec);

    auto drawQuad = [this](juce::OpenGLShaderProgram& prog)
    {
        glBindVertexArray(vaoId);
        glBindBuffer(GL_ARRAY_BUFFER, vboId);
        const GLint loc = glGetAttribLocation(prog.getProgramID(), "a_pos");
        if (loc >= 0)
        {
            glEnableVertexAttribArray(static_cast<GLuint>(loc));
            glVertexAttribPointer(static_cast<GLuint>(loc), 2, GL_FLOAT, GL_FALSE, 0, nullptr);
            glDrawArrays(GL_TRIANGLES, 0, 6);
            glDisableVertexAttribArray(static_cast<GLuint>(loc));
        }
    };

    // ================= PASS 1: Scene + Depth =================
    glBindFramebuffer(GL_FRAMEBUFFER, fboId);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    sceneShader->use();
    sceneShader->setUniform("u_resolution", static_cast<float>(w), static_cast<float>(h));
    sceneShader->setUniform("u_time", elapsed);
    sceneShader->setUniform("u_rms",  metrics.rms);
    sceneShader->setUniform("u_peak", metrics.peak);
    sceneShader->setUniform("u_bass", metrics.bass);
    sceneShader->setUniform("u_mid",  metrics.mid);
    sceneShader->setUniform("u_high", metrics.high);
    sceneShader->setUniform("u_beat", metrics.beat);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, audioTexId);
    sceneShader->setUniform("u_audioTex", 0);

    glActiveTexture(GL_TEXTURE1);
    if (hasUserImage)
        userImageTex.bind();
    else
        glBindTexture(GL_TEXTURE_2D, 0);
    sceneShader->setUniform("u_userImageTex", 1);
    sceneShader->setUniform("u_hasImage", hasUserImage ? 1.0f : 0.0f);
    sceneShader->setUniform("u_imageRes", userImageW, userImageH);

    sceneShader->setUniform("u_laser",     params.laserAmount, params.laserSpeed, params.laserSpread);
    sceneShader->setUniform("u_bezier",    params.bezierAmount, params.bezierThickness, params.bezierHarmonics);
    sceneShader->setUniform("u_geometry",  params.geometryAmount, params.geometrySides, params.geometrySpin);
    sceneShader->setUniform("u_clouds",    params.cloudsAmount, params.cloudsDensity, params.cloudsSpeed);
    sceneShader->setUniform("u_image",     params.imageAmount, params.imageScale, params.imageWarp);
    sceneShader->setUniform("u_wireframe", params.wireframeAmount, params.wireframeDensity, params.wireframeTilt);
    sceneShader->setUniform("u_thunder",   params.thunderAmount, params.thunderBolts, params.thunderThresh);
    sceneShader->setUniform("u_fire",      params.fireAmount, params.fireHeight, params.fireTurbulence);
    sceneShader->setUniform("u_ripple",    params.rippleAmount, params.rippleFreq, params.rippleSpeed);

    drawQuad(*sceneShader);

    // ================= PASS 2: Full-Scene Post-FX =================
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));
    glViewport(0, 0, w, h);

    postShader->use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboTexId);
    postShader->setUniform("u_sceneTex", 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, audioTexId);
    postShader->setUniform("u_audioTex", 1);

    postShader->setUniform("u_resolution", static_cast<float>(w), static_cast<float>(h));
    postShader->setUniform("u_time", elapsed);
    postShader->setUniform("u_rms",  metrics.rms);
    postShader->setUniform("u_bass", metrics.bass);
    postShader->setUniform("u_mid",  metrics.mid);
    postShader->setUniform("u_high", metrics.high);
    postShader->setUniform("u_beat", metrics.beat);

    postShader->setUniform("u_brightness", params.masterBrightness);
    postShader->setUniform("u_hueShift",   params.masterHue);

    postShader->setUniform("u_dof",        params.dofAmount, params.dofFocalDepth, params.dofAperture);
    postShader->setUniform("u_lightLeaks", params.lightLeaksAmount, params.lightLeaksWarmth, params.lightLeaksSpeed);
    postShader->setUniform("u_solarize",   params.solarizeAmount, params.solarizeThresh, params.solarizeHue);
    postShader->setUniform("u_heatMap",    params.heatMapAmount, params.heatMapSens, params.heatMapPalette);
    postShader->setUniform("u_grains",     params.grainsAmount, params.grainsSize, params.grainsSpeed);

    drawQuad(*postShader);

    // Restore clean GL state for JUCE UI rendering
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void VisualizerCanvas::openGLContextClosing()
{
    releaseGLResources();
}

void VisualizerCanvas::releaseGLResources()
{
    using namespace juce::gl;

    sceneShader.reset();
    postShader.reset();
    userImageTex.release();

    if (audioTexId != 0) { glDeleteTextures(1, &audioTexId); audioTexId = 0; }
    if (fboTexId != 0)   { glDeleteTextures(1, &fboTexId); fboTexId = 0; }
    if (fboId != 0)      { glDeleteFramebuffers(1, &fboId); fboId = 0; }
    if (vboId != 0)      { glDeleteBuffers(1, &vboId); vboId = 0; }
    if (vaoId != 0)      { glDeleteVertexArrays(1, &vaoId); vaoId = 0; }
    fboWidth = fboHeight = 0;
}