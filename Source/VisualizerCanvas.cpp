#include "VisualizerCanvas.h"
#include "Shaders.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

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
        -1.0f, -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,  1.0f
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

    if (fboTexId != 0)       { glDeleteTextures(1, &fboTexId); fboTexId = 0; }
    if (fboId != 0)          { glDeleteFramebuffers(1, &fboId); fboId = 0; }
    if (prevFrameTexId != 0) { glDeleteTextures(1, &prevFrameTexId); prevFrameTexId = 0; }
    if (prevFrameFboId != 0) { glDeleteFramebuffers(1, &prevFrameFboId); prevFrameFboId = 0; }

    fboWidth = w;
    fboHeight = h;

    auto makeFbo = [](GLuint& tex, GLuint& fbo, int fw, int fh)
    {
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, fw, fh, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);

        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
    };

    makeFbo(fboTexId, fboId, w, h);
    makeFbo(prevFrameTexId, prevFrameFboId, w, h);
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
    (void) w; (void) h;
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

    auto setCommon = [&](juce::OpenGLShaderProgram& p, int tw, int th, float elapsed, const AudioAnalyzer::Metrics& m, const VisualParamsSnapshot& pr)
    {
        p.setUniform("u_resolution", static_cast<float>(tw), static_cast<float>(th));
        p.setUniform("u_time", elapsed);
        p.setUniform("u_rms",  m.rms);
        p.setUniform("u_bass", m.bass);
        p.setUniform("u_mid",  m.mid);
        p.setUniform("u_high", m.high);
        p.setUniform("u_beat", m.beat);
        p.setUniform("u_reactSens", pr.reactSensitivity);
    };

    auto runPasses = [&](int targetW, int targetH, GLuint finalFbo, GLuint prevTex)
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

        glBindFramebuffer(GL_FRAMEBUFFER, fboId);
        glViewport(0, 0, targetW, targetH);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);

        sceneShader->use();
        setCommon(*sceneShader, targetW, targetH, elapsed, metrics, params);
        sceneShader->setUniform("u_peak", metrics.peak);
        sceneShader->setUniform("u_sceneRot", params.sceneRotateX, params.sceneRotateY, params.sceneRotateZ);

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
        sceneShader->setUniform("u_clouds",    params.cloudsAmount, params.cloudsDensity, params.cloudsSpeed);
        sceneShader->setUniform("u_image",     params.imageAmount, params.imageScale, params.imageWarp);
        sceneShader->setUniform("u_wireframe", params.wireframeAmount, params.wireframeDensity, params.wireframeTilt);
        sceneShader->setUniform("u_thunder",   params.thunderAmount, params.thunderBolts, params.thunderThresh);
        sceneShader->setUniform("u_fire",      params.fireAmount, params.fireHeight, params.fireTurbulence);

        sceneShader->setUniform("u_warp", params.warpAmount, params.warpScale, params.warpSpeed, params.warpHue);
        sceneShader->setUniform("u_turb", params.turbAmount, params.turbScale, params.turbOctaves, params.turbSpeed);
        sceneShader->setUniform("u_turbHue", params.turbHue);
        sceneShader->setUniform("u_lens", params.lensAmount, params.lensStrength, params.lensChromatic, params.lensHue);

        sceneShader->setUniform("u_decon", params.deconAmount, params.deconBlock, params.deconJitter, params.deconColor);
        sceneShader->setUniform("u_deconHue", params.deconHue);
        sceneShader->setUniform("u_mask", params.maskAmount, params.maskShape, params.maskSize, params.maskFeather);
        sceneShader->setUniform("u_maskX", params.maskInvert, params.maskHue);
        sceneShader->setUniform("u_wireWave", params.wireWaveAmount, params.wireWaveFreq, params.wireWaveSpeed);

        sceneShader->setUniform("u_laserContrast", params.laserContrast);
        sceneShader->setUniform("u_laserColor",    params.laserColorPick);
        sceneShader->setUniform("u_bezierContrast",params.bezierContrast);
        sceneShader->setUniform("u_cloudsX", params.cloudsSharpness, params.cloudsColorMix, params.cloudsLayers, params.cloudsContrast);
        sceneShader->setUniform("u_fireContrast",  params.fireContrast);

        sceneShader->setUniform("u_imageX",  params.imageContrast, params.imageSaturation, params.imageBlur, params.imageEdgeGlow);
        sceneShader->setUniform("u_imageX2", params.imageInvert, params.imageTint);
        sceneShader->setUniform("u_imageParallax", params.imageParallaxX, params.imageParallaxY, params.imageParallaxDepth);

        sceneShader->setUniform("u_laserHue",     params.laserHue);
        sceneShader->setUniform("u_bezierHue",    params.bezierHue);
        sceneShader->setUniform("u_cloudsHue",    params.cloudsHue);
        sceneShader->setUniform("u_wireframeHue", params.wireframeHue);
        sceneShader->setUniform("u_thunderHue",   params.thunderHue);
        sceneShader->setUniform("u_fireHue",      params.fireHue);

        drawQuad(*sceneShader);

        glBindFramebuffer(GL_FRAMEBUFFER, finalFbo);
        glViewport(0, 0, targetW, targetH);

        postShader->use();
        setCommon(*postShader, targetW, targetH, elapsed, metrics, params);
        postShader->setUniform("u_brightness", params.masterBrightness);
        postShader->setUniform("u_hueShift",   params.masterHue);
        postShader->setUniform("u_contrast",   params.masterContrast);
        postShader->setUniform("u_saturation", params.masterSaturation);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboTexId);
        postShader->setUniform("u_sceneTex", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, audioTexId);
        postShader->setUniform("u_audioTex", 1);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, prevTex);
        postShader->setUniform("u_prevFrameTex", 2);

        postShader->setUniform("u_dof",        params.dofAmount, params.dofFocalDepth, params.dofAperture);
        postShader->setUniform("u_lightLeaks", params.lightLeaksAmount, params.lightLeaksWarmth, params.lightLeaksSpeed);
        postShader->setUniform("u_solarize",   params.solarizeAmount, params.solarizeThresh, params.solarizeHue);
        postShader->setUniform("u_heatMap",    params.heatMapAmount, params.heatMapSens, params.heatMapPalette);
        postShader->setUniform("u_trails",     params.trailsAmount, params.trailsDecay);

        postShader->setUniform("u_glitch", params.glitchAmount, params.glitchBlock, params.glitchRGB);
        postShader->setUniform("u_glitchSpeed", params.glitchSpeed);
        postShader->setUniform("u_glitchHue",   params.glitchHue);

        postShader->setUniform("u_smear", params.smearAmount, params.smearDirection, params.smearLength);
        postShader->setUniform("u_smearHue", params.smearHue);

        postShader->setUniform("u_warp", params.warpAmount, params.warpScale, params.warpSpeed, params.warpHue);
        postShader->setUniform("u_turb", params.turbAmount, params.turbScale, params.turbOctaves, params.turbSpeed);
        postShader->setUniform("u_turbHue", params.turbHue);
        postShader->setUniform("u_lens", params.lensAmount, params.lensStrength, params.lensChromatic, params.lensHue);

        postShader->setUniform("u_kaleido", params.kaleidoAmount, params.kaleidoSegments, params.kaleidoRotation, params.kaleidoZoom);
        postShader->setUniform("u_kaleidoHue", params.kaleidoHue);

        postShader->setUniform("u_lightLeaksHue", params.lightLeaksHue);
        postShader->setUniform("u_heatMapHue",    params.heatMapHue);

        drawQuad(*postShader);
    };

    if (exporting.load(std::memory_order_acquire))
    {
        createOrResizeFBO(exportWidth, exportHeight);
        createExportFBO(exportWidth, exportHeight);

        runPasses(exportWidth, exportHeight, exportFboId, prevFrameTexId);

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
        runPasses(w, h, static_cast<GLuint>(prevFbo), prevFrameTexId);

        glBindFramebuffer(GL_FRAMEBUFFER, prevFrameFboId);
        glViewport(0, 0, w, h);

        const auto params = proc.getVisualParamsSnapshot();
        const auto metrics = proc.getAudioAnalyzer().getMetrics();
        const float elapsed = static_cast<float>(juce::Time::getMillisecondCounterHiRes() * 0.001 - startTimeSec);

        postShader->use();
        setCommon(*postShader, w, h, elapsed, metrics, params);
        postShader->setUniform("u_brightness", params.masterBrightness);
        postShader->setUniform("u_hueShift",   params.masterHue);
        postShader->setUniform("u_contrast",   params.masterContrast);
        postShader->setUniform("u_saturation", params.masterSaturation);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboTexId);
        postShader->setUniform("u_sceneTex", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, audioTexId);
        postShader->setUniform("u_audioTex", 1);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, prevFrameTexId);
        postShader->setUniform("u_prevFrameTex", 2);

        postShader->setUniform("u_dof",        params.dofAmount, params.dofFocalDepth, params.dofAperture);
        postShader->setUniform("u_lightLeaks", params.lightLeaksAmount, params.lightLeaksWarmth, params.lightLeaksSpeed);
        postShader->setUniform("u_solarize",   params.solarizeAmount, params.solarizeThresh, params.solarizeHue);
        postShader->setUniform("u_heatMap",    params.heatMapAmount, params.heatMapSens, params.heatMapPalette);
        postShader->setUniform("u_trails",     params.trailsAmount, params.trailsDecay);

        postShader->setUniform("u_glitch", params.glitchAmount, params.glitchBlock, params.glitchRGB);
        postShader->setUniform("u_glitchSpeed", params.glitchSpeed);
        postShader->setUniform("u_glitchHue",   params.glitchHue);

        postShader->setUniform("u_smear", params.smearAmount, params.smearDirection, params.smearLength);
        postShader->setUniform("u_smearHue", params.smearHue);

        postShader->setUniform("u_warp", params.warpAmount, params.warpScale, params.warpSpeed, params.warpHue);
        postShader->setUniform("u_turb", params.turbAmount, params.turbScale, params.turbOctaves, params.turbSpeed);
        postShader->setUniform("u_turbHue", params.turbHue);
        postShader->setUniform("u_lens", params.lensAmount, params.lensStrength, params.lensChromatic, params.lensHue);

        postShader->setUniform("u_kaleido", params.kaleidoAmount, params.kaleidoSegments, params.kaleidoRotation, params.kaleidoZoom);
        postShader->setUniform("u_kaleidoHue", params.kaleidoHue);

        postShader->setUniform("u_lightLeaksHue", params.lightLeaksHue);
        postShader->setUniform("u_heatMapHue",    params.heatMapHue);

        drawQuad(*postShader);
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));
    }

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);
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

    if (audioTexId != 0)      { glDeleteTextures(1, &audioTexId); audioTexId = 0; }
    if (fboTexId != 0)        { glDeleteTextures(1, &fboTexId); fboTexId = 0; }
    if (fboId != 0)           { glDeleteFramebuffers(1, &fboId); fboId = 0; }
    if (prevFrameTexId != 0)  { glDeleteTextures(1, &prevFrameTexId); prevFrameTexId = 0; }
    if (prevFrameFboId != 0)  { glDeleteFramebuffers(1, &prevFrameFboId); prevFrameFboId = 0; }
    if (exportTexId != 0)     { glDeleteTextures(1, &exportTexId); exportTexId = 0; }
    if (exportFboId != 0)     { glDeleteFramebuffers(1, &exportFboId); exportFboId = 0; }
    if (vboId != 0)           { glDeleteBuffers(1, &vboId); vboId = 0; }
    if (vaoId != 0)           { glDeleteVertexArrays(1, &vaoId); vaoId = 0; }
    fboWidth = fboHeight = 0;
    exportFboW = exportFboH = 0;
}
