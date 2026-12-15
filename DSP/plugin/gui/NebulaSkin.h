#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <memory>
#include <vector>

namespace nebulaskin
{
//==============================================================================
// skin.json (format "vdl-skin" v1, written by tools/position_to_skin.py). Only the first page is used.
struct ControlDef
{
    juce::String param, image;
    juce::Rectangle<int> bounds;   // one frame on the background
    bool reverse = false;
    bool invertDrag = false;         // INVERT_DRAG: upward drag decreases the host value
    bool isSwitch = false;         // SWITCH: click cycles; KNOB: drag (stepped if the param is discrete)
    int select = -1;               // SELECT: fixed choice index
    bool selectXor = false;         // SELECT XOR: toggle one of the two bits in a four-step choice
    bool isStepBtn = false;        // STEPBTN: 2-frame momentary button (up/down); each click = next step, wraps to the first
};

struct BypassDef
{
    juce::String onImage, offImage;   // on = bypass engaged
    juce::Point<int> pos;
    bool valid = false;
};

struct SequenceDef                    // image sequence drawn at one position (lamps, meters)
{
    juce::StringArray images;
    juce::Point<int> pos;
};

struct LampDef  : SequenceDef                                                   // frame follows a param
{
    juce::String param;
    juce::String strip;                // optional: ONE vertical strip instead of 'images' (LAMP <p> strip.png x y +xWyH)
    int frameW = 0, frameH = 0;        // frame size inside 'strip'
};
struct MeterDef : SequenceDef { juce::String source; std::vector<float> db; };  // frame follows a level

struct SkinDef
{
    juce::String background;
    std::vector<ControlDef> controls;
    BypassDef bypass;
    std::vector<LampDef> lamps;
    std::vector<MeterDef> meters;
    juce::StringArray warnings;       // non-fatal (e.g. extra pages ignored)

    static bool parse (const juce::MemoryBlock& skinJson, SkinDef& out, juce::String& error);
};

//==============================================================================
/** All skin files in memory. File names are matched case-insensitively. */
class SkinAssets
{
public:
    static std::unique_ptr<SkinAssets> fromFolder (const juce::File& dir);          // dev / live preview
    static std::unique_ptr<SkinAssets> fromZip (const void* data, size_t size);     // BinaryData

    /** Same, but all plugin instances share one decoded copy; freed when the last editor closes. */
    static std::shared_ptr<SkinAssets> sharedFromZip (const void* data, size_t size);

    const juce::MemoryBlock& json() const { return skinJson; }
    juce::Image image (const juce::String& name) const;

private:
    SkinAssets() = default;
    void add (const juce::String& name, const void* data, size_t size);

    juce::MemoryBlock skinJson;
    std::map<juce::String, juce::Image> images;   // key = lower-case file name
};

/** Returns human-readable errors; empty = skin is good to build. */
juce::StringArray validate (const SkinDef&, const SkinAssets&);

//==============================================================================
// Plugin parameter list (params.json): exported by the plugin, checked against the skin.
struct ParamInfo
{
    juce::String id, name, type;   // type: "float" | "choice" | "bool"
    int choices = 0;               // choice: number of options
    juce::StringArray values;
    float minimum = 0.0f, maximum = 1.0f, defaultValue = 0.0f;
    bool hostOnly = false;
    bool bypass = false;           // true for the plugin's bypass parameter
};

std::vector<ParamInfo> paramsFromProcessor (const juce::AudioProcessor&);   // live list from the plugin itself
juce::String paramsToJson (const juce::AudioProcessor&);
bool writeParamsJson (const juce::AudioProcessor&, const juce::File&);
bool loadParamsJson (const juce::File&, std::vector<ParamInfo>& out, juce::String& error);

struct CrossCheck { juce::StringArray errors, warnings; };
CrossCheck crossCheck (const SkinDef&, const SkinAssets&, const std::vector<ParamInfo>&);

/** A stepped strip may have N frames or 2N-1 (Nebula half-frame convention: frame 2i = step i). */
bool framesMatchSteps (int frames, int steps) noexcept;

//==============================================================================
/** Audio thread -> editor. Lock-free; call the push functions once per block.
    in/out: peak dBFS per channel, keeps the HIGHEST value since the editor last read it.
    gr: gain reduction in dB (0 = none, -10 = 10 dB), keeps the DEEPEST value since the last read. */
struct MeterSource
{
    enum Index { inL, inR, outL, outR, gr, numIndices };
    static constexpr float silence = -200.0f;

    std::atomic<float> v[numIndices];

    MeterSource() noexcept { reset(); }
    void reset() noexcept
    {
        for (int i = 0; i < numIndices; ++i) v[i].store (i == gr ? 0.0f : silence, std::memory_order_relaxed);
    }

    void pushIn  (const juce::AudioBuffer<float>& b) noexcept { pushPair (b, inL, inR); }
    void pushOut (const juce::AudioBuffer<float>& b) noexcept { pushPair (b, outL, outR); }
    void pushIn  (float db) noexcept  { keepMax (v[inL], db);  keepMax (v[inR], db); }
    void pushOut (float db) noexcept  { keepMax (v[outL], db); keepMax (v[outR], db); }
    void pushGr  (float db) noexcept  { keepMin (v[gr], db); }

    /** Editor side: value since the last read, then reset. */
    float take (int i) noexcept { return v[i].exchange (i == gr ? 0.0f : silence, std::memory_order_relaxed); }

    /** "in" "in_l" "in_r" "out" "out_l" "out_r" "gr" -> indices (mono sources use both channels). */
    static bool sourceIndices (const juce::String& source, int& a, int& b) noexcept;

private:
    void pushPair (const juce::AudioBuffer<float>& buf, int l, int r) noexcept
    {
        const int n = buf.getNumSamples(), ch = buf.getNumChannels();
        if (ch <= 0 || n <= 0) return;
        const float pl = toDb (buf.getMagnitude (0, 0, n));
        const float pr = ch > 1 ? toDb (buf.getMagnitude (1, 0, n)) : pl;
        keepMax (v[l], pl);
        keepMax (v[r], pr);
    }
    static float toDb (float g) noexcept { return juce::Decibels::gainToDecibels (g, silence); }
    static void keepMax (std::atomic<float>& a, float x) noexcept
    {
        float cur = a.load (std::memory_order_relaxed);
        while (x > cur && ! a.compare_exchange_weak (cur, x, std::memory_order_relaxed)) {}
    }
    static void keepMin (std::atomic<float>& a, float x) noexcept
    {
        float cur = a.load (std::memory_order_relaxed);
        while (x < cur && ! a.compare_exchange_weak (cur, x, std::memory_order_relaxed)) {}
    }
};

//==============================================================================
class NebulaSkinEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    NebulaSkinEditor (juce::AudioProcessor&,
                      juce::AudioProcessorValueTreeState&,
                      MeterSource&,
                      std::shared_ptr<SkinAssets>);
    ~NebulaSkinEditor() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    MeterSource& meterSource;
    struct Sink { int a, b; std::function<void (float)> view; };
    std::vector<Sink> meterSinks;
    std::shared_ptr<SkinAssets> assets;
    juce::Image background;
    juce::String errorText;

    // order matters: attachments are destroyed before the widgets they point to
    std::vector<std::unique_ptr<juce::Component>> widgets;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> lampAtt;
    std::unique_ptr<juce::ButtonParameterAttachment> bypassAtt;
    juce::TooltipWindow tooltipWindow { this, 400 };   // hover text for STEPBTN (knobs/switches use the Slider value bubble)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NebulaSkinEditor)
};

//==============================================================================
/** What a plugin's createEditor() should return.
    Loads the embedded skin zip (shared between instances), and if the skin is broken:
    debug build = NebulaSkinEditor with the errors in red, release build = JUCE's generic editor. */
juce::AudioProcessorEditor* createSkinEditor (juce::AudioProcessor&,
                                              juce::AudioProcessorValueTreeState&,
                                              MeterSource&,
                                              const void* zipData, size_t zipSize);
} // namespace nebulaskin
