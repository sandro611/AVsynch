#include "MatrixWindow.h"
#include "Parameters.h"
#include <cmath>

MatrixWindow::MatrixWindow(AudioSyncVisualizerProcessor& processor)
    : proc(processor), apvts(processor.getAPVTS())
{
    setOpaque(true);
    buildNodes();

    addPatchBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0284c7));
    addPatchBtn.onClick = [this]
    {
        if (pendingSrc < 0) return;
        // Start a cable from the pending source; next click on a node completes it
    };
    addAndMakeVisible(addPatchBtn);

    modeBox.addItemList({ "AM", "FM", "Ring", "Invert", "Warp", "Colourize" }, 1);
    modeBox.setSelectedId(1);
    modeBox.onChange = [this] { mode = modeBox.getSelectedItemIndex(); };
    addAndMakeVisible(modeBox);

    depthLbl.setText("Depth", juce::dontSendNotification);
    depthLbl.setColour(juce::Label::textColourId, juce::Colour(0xff94a3b8));
    addAndMakeVisible(depthLbl);

    depthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    depthSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
    depthSlider.setRange(0.0, 1.0, 0.001);
    depthSlider.setValue(0.5);
    depthSlider.onValueChange = [this] { depth = static_cast<float>(depthSlider.getValue()); };
    addAndMakeVisible(depthSlider);

    nodeValues.assign(nodes.size(), 0.0f);
    nodeModulated.assign(nodes.size(), 0.0f);

    startTimerHz(30);
}

MatrixWindow::~MatrixWindow()
{
    stopTimer();
}

void MatrixWindow::buildNodes()
{
    using namespace ParamIDs;
    nodes = {
        { "Laser",      laserAmount,      juce::Colour(0xff22d3ee), 1.0f, 1.0f, 2, 1 },
        { "Bezier",     bezierAmount,     juce::Colour(0xff22d3ee), 4.0f, 1.0f, 2, 1 },
        { "Wireframe",  wireframeAmount,  juce::Colour(0xff22d3ee), 7.0f, 1.0f, 2, 1 },
        { "Clouds",     cloudsAmount,     juce::Colour(0xffa78bfa), 1.0f, 3.0f, 2, 1 },
        { "Thunder",    thunderAmount,    juce::Colour(0xff22d3ee), 4.0f, 3.0f, 2, 1 },
        { "Fire",       fireAmount,       juce::Colour(0xfffbbf24), 7.0f, 3.0f, 2, 1 },
        { "Leaks",      lightLeaksAmount, juce::Colour(0xfffbbf24), 1.0f, 5.0f, 2, 1 },
        { "Image",      imageAmount,      juce::Colour(0xfffbbf24), 4.0f, 5.0f, 2, 1 },
        { "DOF",        dofAmount,        juce::Colour(0xffa78bfa), 7.0f, 5.0f, 2, 1 },
        { "Solarize",   solarizeAmount,   juce::Colour(0xfff472b6), 1.0f, 6.5f, 2, 1 },
        { "HeatMap",    heatMapAmount,    juce::Colour(0xfffbbf24), 4.0f, 6.5f, 2, 1 },
        { "Trails",     trailsAmount,     juce::Colour(0xff22d3ee), 7.0f, 6.5f, 2, 1 },
        { "Glitch",     glitchAmount,     juce::Colour(0xfff472b6), 1.0f, 2.0f, 2, 1 },
        { "Smear",      smearAmount,      juce::Colour(0xffa78bfa), 4.0f, 2.0f, 2, 1 },
        { "Warp",       warpAmount,       juce::Colour(0xffa78bfa), 7.0f, 2.0f, 2, 1 },
        { "Turb",       turbAmount,       juce::Colour(0xfff472b6), 1.0f, 4.0f, 2, 1 },
        { "Lens",       lensAmount,       juce::Colour(0xff22d3ee), 4.0f, 4.0f, 2, 1 },
        { "Kaleido",    kaleidoAmount,    juce::Colour(0xff22d3ee), 7.0f, 4.0f, 2, 1 },
    };
}

void MatrixWindow::timerCallback()
{
    // Update node values from current parameter values
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        if (auto* p = apvts.getRawParameterValue(nodes[i].paramId))
            nodeValues[i] = p->load(std::memory_order_relaxed);
    }

    // Recompute modulated values from patches
    nodeModulated = nodeValues;

    for (const auto& patch : patches)
    {
        if (patch.srcIndex < 0 || patch.dstIndex < 0) continue;
        if (patch.srcIndex >= static_cast<int>(nodeValues.size())) continue;
        if (patch.dstIndex >= static_cast<int>(nodeValues.size())) continue;

        const float src = nodeValues[static_cast<size_t>(patch.srcIndex)];
        const float dst = nodeModulated[static_cast<size_t>(patch.dstIndex)];
        float mod = dst;

        switch (patch.mode)
        {
            case 0: // AM
                mod = dst * (1.0f + src * patch.depth);
                break;
            case 1: // FM
                mod = dst + std::sin(src * 6.28318f) * patch.depth * 0.5f;
                break;
            case 2: // Ring
                mod = dst * src * 2.0f;
                break;
            case 3: // Invert
                mod = dst * (1.0f - src * patch.depth);
                break;
            case 4: // Warp
                mod = dst + (src - 0.5f) * patch.depth;
                break;
            case 5: // Colourize
                mod = dst + src * patch.depth * 0.3f;
                break;
        }

        nodeModulated[static_cast<size_t>(patch.dstIndex)] = juce::jlimit(0.0f, 1.5f, mod);
    }

    repaint();
}

void MatrixWindow::applyMatrixModulation()
{
    // Write modulated values back to the parameters. Only do this for nodes that have at least one incoming patch.
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        bool hasIncoming = false;
        for (const auto& p : patches)
            if (p.dstIndex == static_cast<int>(i)) { hasIncoming = true; break; }

        if (!hasIncoming) continue;

        if (auto* param = apvts.getParameter(nodes[i].paramId))
        {
            const float norm = param->convertTo0to1(nodeModulated[i]);
            param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
        }
    }
}

void MatrixWindow::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b1120));
    paintGrid(g);
    paintCables(g);
    paintNodes(g);
}

void MatrixWindow::paintGrid(juce::Graphics& g)
{
    const int w = gridCols * cellSize;
    const int h = gridRows * cellSize;
    const int ox = (getWidth() - w) / 2;
    const int oy = (getHeight() - h) / 2 + 20;

    g.setColour(juce::Colour(0xff1e293b));
    for (int x = 0; x <= gridCols; ++x)
        g.drawLine(static_cast<float>(ox + x * cellSize), static_cast<float>(oy),
                   static_cast<float>(ox + x * cellSize), static_cast<float>(oy + h), 1.0f);
    for (int y = 0; y <= gridRows; ++y)
        g.drawLine(static_cast<float>(ox), static_cast<float>(oy + y * cellSize),
                   static_cast<float>(ox + w), static_cast<float>(oy + y * cellSize), 1.0f);

    g.setColour(juce::Colour(0xff334155));
    g.drawRect(ox, oy, w, h, 2.0f);
}

void MatrixWindow::paintNodes(juce::Graphics& g)
{
    const int w = gridCols * cellSize;
    const int h = gridRows * cellSize;
    const int ox = (getWidth() - w) / 2;
    const int oy = (getHeight() - h) / 2 + 20;

    for (size_t i = 0; i < nodes.size(); ++i)
    {
        const auto& n = nodes[i];
        auto r = juce::Rectangle<float>(
            static_cast<float>(ox) + n.x * cellSize,
            static_cast<float>(oy) + n.y * cellSize,
            n.gridW * cellSize - 6.0f,
            n.gridH * cellSize - 6.0f);

        g.setColour(juce::Colour(0xff111827));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(n.colour.withAlpha(0.8f));
        g.drawRoundedRectangle(r, 6.0f, 1.5f);

        // Output value bar
        const float v = nodeValues[i];
        const float barH = r.getHeight() * 0.35f;
        g.setColour(n.colour.withAlpha(0.6f));
        g.fillRect(r.getX() + 4.0f, r.getBottom() - barH - 4.0f,
                   (r.getWidth() - 8.0f) * juce::jlimit(0.0f, 1.0f, v), barH);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText(n.name, r.reduced(6, 2), juce::Justification::centred, true);
    }
}

void MatrixWindow::paintCables(juce::Graphics& g)
{
    const int w = gridCols * cellSize;
    const int h = gridRows * cellSize;
    const int ox = (getWidth() - w) / 2;
    const int oy = (getHeight() - h) / 2 + 20;

    auto nodeCentre = [&](int idx) -> juce::Point<float>
    {
        if (idx < 0 || idx >= static_cast<int>(nodes.size()))
            return { 0.0f, 0.0f };
        const auto& n = nodes[static_cast<size_t>(idx)];
        return {
            static_cast<float>(ox) + (n.x + n.gridW * 0.5f) * cellSize,
            static_cast<float>(oy) + (n.y + n.gridH * 0.5f) * cellSize
        };
    };

    for (size_t i = 0; i < patches.size(); ++i)
    {
        const auto& p = patches[i];
        const auto a = nodeCentre(p.srcIndex);
        const auto b = nodeCentre(p.dstIndex);

        const juce::Colour col = (static_cast<int>(i) == selectedPatch)
            ? juce::Colour(0xfff59e0b)
            : juce::Colour(0xff94a3b8);

        g.setColour(col.withAlpha(0.7f));

        // Bezier control points
        juce::Path path;
        path.startNewSubPath(a);
        const float dx = (b.x - a.x) * 0.5f;
        path.cubicTo(a.x + dx, a.y, b.x - dx, b.y, b.x, b.y);
        g.strokePath(path, juce::PathStrokeType(2.0f));

        // Arrowhead
        g.setColour(col);
        g.fillEllipse(b.x - 5.0f, b.y - 5.0f, 10.0f, 10.0f);

        // Mode label at midpoint
        const juce::Point<float> mid((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
        static const char* modeNames[] = { "AM", "FM", "Ring", "Invert", "Warp", "Colourize" };
        g.setFont(juce::FontOptions(9.0f));
        g.drawText(modeNames[juce::jlimit(0, 5, p.mode)],
                   static_cast<int>(mid.x) - 20, static_cast<int>(mid.y) - 12, 40, 12,
                   juce::Justification::centred, false);
    }
}

void MatrixWindow::resized()
{
    addPatchBtn.setBounds(getWidth() - 320, 8, 90, 24);
    modeBox.setBounds(getWidth() - 224, 8, 90, 24);
    depthLbl.setBounds(getWidth() - 130, 8, 40, 24);
    depthSlider.setBounds(getWidth() - 90, 8, 82, 24);
}

void MatrixWindow::mouseDown(const juce::MouseEvent& e)
{
    const int w = gridCols * cellSize;
    const int h = gridRows * cellSize;
    const int ox = (getWidth() - w) / 2;
    const int oy = (getHeight() - h) / 2 + 20;

    const int gx = static_cast<int>(std::floor((e.x - ox) / static_cast<float>(cellSize)));
    const int gy = static_cast<int>(std::floor((e.y - oy) / static_cast<float>(cellSize)));

    // Hit-test nodes
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        const auto& n = nodes[i];
        if (gx >= static_cast<int>(n.x) && gx < static_cast<int>(n.x + n.gridW) &&
            gy >= static_cast<int>(n.y) && gy < static_cast<int>(n.y + n.gridH))
        {
            if (e.mods.isRightButtonDown())
            {
                // Right-click: start a cable from this node
                pendingSrc = static_cast<int>(i);
                pendingEnd = e.position;
                return;
            }
            else if (e.mods.isCommandDown())
            {
                // Cmd-click: finish a cable to this node
                if (pendingSrc >= 0 && pendingSrc != static_cast<int>(i))
                {
                    MatrixPatch p;
                    p.srcIndex = pendingSrc;
                    p.dstIndex = static_cast<int>(i);
                    p.mode = mode;
                    p.depth = depth;
                    patches.push_back(p);
                    pendingSrc = -1;
                }
                return;
            }
            else
            {
                // Drag node
                dragNode = static_cast<int>(i);
                dragStartX = e.x;
                dragStartY = e.y;
                dragStartNodeX = n.x;
                dragStartNodeY = n.y;
                return;
            }
        }
    }

    pendingSrc = -1;
}

void MatrixWindow::mouseDrag(const juce::MouseEvent& e)
{
    if (dragNode >= 0)
    {
        const float dx = (e.x - dragStartX) / static_cast<float>(cellSize);
        const float dy = (e.y - dragStartY) / static_cast<float>(cellSize);
        auto& n = nodes[static_cast<size_t>(dragNode)];
        n.x = juce::jlimit(0.0f, static_cast<float>(gridCols - n.gridW), dragStartNodeX + dx);
        n.y = juce::jlimit(0.0f, static_cast<float>(gridRows - n.gridH), dragStartNodeY + dy);
        repaint();
    }
    else if (pendingSrc >= 0)
    {
        pendingEnd = e.position;
        repaint();
    }
}

void MatrixWindow::mouseUp(const juce::MouseEvent& e)
{
    if (dragNode >= 0)
    {
        dragNode = -1;
        return;
    }

    if (pendingSrc >= 0)
    {
        const int w = gridCols * cellSize;
        const int h = gridRows * cellSize;
        const int ox = (getWidth() - w) / 2;
        const int oy = (getHeight() - h) / 2 + 20;

        const int gx = static_cast<int>(std::floor((e.x - ox) / static_cast<float>(cellSize)));
        const int gy = static_cast<int>(std::floor((e.y - oy) / static_cast<float>(cellSize)));

        for (size_t i = 0; i < nodes.size(); ++i)
        {
            const auto& n = nodes[i];
            if (gx >= static_cast<int>(n.x) && gx < static_cast<int>(n.x + n.gridW) &&
                gy >= static_cast<int>(n.y) && gy < static_cast<int>(n.y + n.gridH) &&
                static_cast<int>(i) != pendingSrc)
            {
                MatrixPatch p;
                p.srcIndex = pendingSrc;
                p.dstIndex = static_cast<int>(i);
                p.mode = mode;
                p.depth = depth;
                patches.push_back(p);
                pendingSrc = -1;
                repaint();
                return;
            }
        }
    }
}