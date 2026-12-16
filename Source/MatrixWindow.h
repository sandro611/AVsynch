#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <vector>
#include <memory>

struct MatrixNode
{
    juce::String name;
    const char* paramId;     // the effect mix param
    juce::Colour colour;
    float x = 0.0f, y = 0.0f; // grid position (in grid cells)
    int gridW = 1, gridH = 1;
};

struct MatrixPatch
{
    int srcIndex = -1;
    int dstIndex = -1;
    int mode = 0;            // 0=AM, 1=FM, 2=Ring, 3=Invert, 4=Warp, 5=Colourize
    float depth = 0.5f;
};

class MatrixWindow : public juce::Component,
                     private juce::Timer
{
public:
    explicit MatrixWindow(AudioSyncVisualizerProcessor& processor);
    ~MatrixWindow() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    // Called by the editor's timer to apply modulation to the APVTS
    void applyMatrixModulation();

private:
    void timerCallback() override;
    void buildNodes();
    void paintGrid(juce::Graphics& g);
    void paintNodes(juce::Graphics& g);
    void paintCables(juce::Graphics& g);

    AudioSyncVisualizerProcessor& proc;
    juce::AudioProcessorValueTreeState& apvts;

    std::vector<MatrixNode> nodes;
    std::vector<MatrixPatch> patches;

    // Dragging state
    int dragNode = -1;
    int dragStartX = 0, dragStartY = 0;
    float dragStartNodeX = 0.0f, dragStartNodeY = 0.0f;

    // Cable creation state
    int pendingSrc = -1;
    juce::Point<float> pendingEnd;

    // Patch selection
    int selectedPatch = -1;

    // Per-node current output value (read from param)
    std::vector<float> nodeValues;
    // Per-node modulated value (written to param)
    std::vector<float> nodeModulated;

    juce::TextButton addPatchBtn { "Add Patch" };
    juce::ComboBox modeBox;
    juce::Slider depthSlider;
    juce::Label depthLbl;

    int mode = 0;
    float depth = 0.5f;

    static constexpr int gridCols = 12;
    static constexpr int gridRows = 8;
    static constexpr int cellSize = 64;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MatrixWindow)
};