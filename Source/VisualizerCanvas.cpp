#include "VisualizerCanvas.h"
#include "Shaders.h"
#include <algorithm>
#include <cstdio>

#if JUCE_WINDOWS
 #define AVSYNCH_POPEN  _popen
 #define AVSYNCH_PCLOSE _pclose
#else
 #define AVSYNCH_POPEN  popen
 #define AVSYNCH_PCLOSE pclose
#endif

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
    endExport();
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

void VisualizerCanvas::createExportFBO(int w, int h)
{
    using namespace juce::gl;

    if (w == exportFboW && h == exportFboH && exportFboId != 0)
        return;

    if (exportTexId != 0) { glDeleteTextures(1, &exportTexId); exportTexId = 0; }
    if (exportFboId != 0) { glDeleteFramebuffers(1, &exportFboId); exportFboId = 0; }

    exportFboW = w;
    exportFboH = h;

    glGenTextures(1, &exportTexId);
    glBindTexture(GL_TEXTURE_2D, exportTexId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glGenFramebuffers(1, &exportFboId);
    glBindFramebuffer(GL_FRAMEBUFFER, exportFboId);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, exportTexId, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void VisualizerCanvas::beginExport(int fps, double durationSec)
{
    exportFps = std::max(1, fps);
    exportDuration = std::max(0.5, durationSec);
    exportStartMs = juce::Time::getMillisecondCounterHiRes();

    exportFile = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                     .getChildFile("avsynch_export_1024.mp4");
    exportFile.deleteFile();

    juce::String cmd;
    cmd << "ffmpeg -y -f rawvideo -pix_fmt rgba -s " << exportWidth << "x" << exportHeight
        << " -r " << exportFps
        << " -i - -c:v libx264 -pix_fmt yuv420p -preset medium -crf 18 \""
        << exportFile.getFullPathName() << "\"";

    ffmpegPipe = AVSYNCH_POPEN(cmd.toRawUTF8(), "wb");
    exporting.store(ffmpegPipe != nullptr, std::memory_order_release);
}

void VisualizerCanvas::endExport()
{
    if (ffmpegPipe != nullptr)
    {
        AVSYNCH_PCLOSE(ffmpegPipe);
        ffmpegPipe = nullptr;
    }
    exporting.store(false, std::memory_order_release);
}

void VisualizerCanvas::drawPasses(int w, int h)
{
    using namespace juce::gl;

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

    const auto params = proc.getVisualParamsSnapshot();
    auto& analyzer = proc.getAudioAnalyzer();
    analyzer.processAndPackTexture(params.inputGain, params.smoothing, params.beatThreshold);
    const auto metrics = analyzer.getMetrics();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, audioTexId);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, AudioAnalyzer::numBins, 2,
                    GL_RGBA, GL_UNSIGNED_BYTE, analyzer.getTextureBytes().data());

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

    // Scene pass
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

    // Post pass — render to the supplied target FBO is done by the caller;
    // this function renders scene into fboId, then post into whatever is bound.
    // To keep both normal and export paths simple, the caller binds the final
    // framebuffer before calling us. For normal rendering that's prevFbo;
    // for export it's exportFboId. We therefore need to render post into the
    // current binding. So bind post target explicitly here:
    // (Handled by caller-provided target — see renderOpenGL / export code.)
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

    auto runPasses = [&](int targetW, int targetH, GLuint finalFbo)
    {
        const auto params = proc.getVisualParamsSnapshot();
        auto& analyzer = proc.getAudioAnalyzer();
        analyzer.processAndPackTexture(params.inputGain, params.smoothing, params.beatThreshold);
        const auto metrics = analyzer.getMetrics();

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, audioTexId);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, AudioAnalyzer::numBins, 2,
                        GL_RGBA, GL_UNSIGNED_BYTE, analyzer.getTextureBytes().data());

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

        // Scene pass -> fboId
        glBindFramebuffer(GL_FRAMEBUFFER, fboId);
        glViewport(0, 0, targetW, targetH);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);

        sceneShader->use();
        sceneShader->setUniform("u_resolution", static_cast<float>(targetW), static_cast<float>(targetH));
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

        // Post pass -> finalFbo
        glBindFramebuffer(GL_FRAMEBUFFER, finalFbo);
        glViewport(0, 0, targetW, targetH);

        postShader->use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboTexId);
        postShader->setUniform("u_sceneTex", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, audioTexId);
        postShader->setUniform("u_audioTex", 1);

        postShader->setUniform("u_resolution", static_cast<float>(targetW), static_cast<float>(targetH));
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
    };

    if (exporting.load(std::memory_order_acquire))
    {
        // Ensure the intermediate scene FBO matches the export resolution
        createOrResizeFBO(exportWidth, exportHeight);
        createExportFBO(exportWidth, exportHeight);

        runPasses(exportWidth, exportHeight, exportFboId);

        // Read back and feed FFmpeg (RGBA, flip vertically)
        std::vector<uint8_t> pixels(static_cast<size_t>(exportWidth) * exportHeight * 4);
        glBindFramebuffer(GL_FRAMEBUFFER, exportFboId);
        glReadPixels(0, 0, exportWidth, exportHeight, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

        const size_t rowBytes = static_cast<size_t>(exportWidth) * 4;
        std::vector<uint8_t> flipped(pixels.size());
        for (int y = 0; y < exportHeight; ++y)
            std::memcpy(flipped.data() + y * rowBytes,
                        pixels.data() + (exportHeight - 1 - y) * rowBytes, rowBytes);

        if (ffmpegPipe != nullptr)
            std::fwrite(flipped.data(), 1, flipped.size(), ffmpegPipe);

        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - exportStartMs;
        if (elapsedMs >= exportDuration * 1000.0)
            endExport();

        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));
    }
    else
    {
        runPasses(w, h, static_cast<GLuint>(prevFbo));
    }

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

    if (audioTexId != 0)  { glDeleteTextures(1, &audioTexId); audioTexId = 0; }
    if (fboTexId != 0)    { glDeleteTextures(1, &fboTexId); fboTexId = 0; }
    if (fboId != 0)       { glDeleteFramebuffers(1, &fboId); fboId = 0; }
    if (exportTexId != 0) { glDeleteTextures(1, &exportTexId); exportTexId = 0; }
    if (exportFboId != 0) { glDeleteFramebuffers(1, &exportFboId); exportFboId = 0; }
    if (vboId != 0)       { glDeleteBuffers(1, &vboId); vboId = 0; }
    if (vaoId != 0)       { glDeleteVertexArrays(1, &vaoId); vaoId = 0; }
    fboWidth = fboHeight = 0;
    exportFboW = exportFboH = 0;
}
