#include "NebulaSkin.h"
#include <cmath>
#include <set>

namespace nebulaskin
{
//==============================================================================
// skin.json parser
//==============================================================================
static juce::Point<int> posOf (const juce::var& o) { return { (int) o["x"], (int) o["y"] }; }

static juce::StringArray stringsOf (const juce::var& a)
{
    juce::StringArray s;
    if (auto* arr = a.getArray()) for (auto& e : *arr) s.add (e.toString());
    return s;
}

bool SkinDef::parse (const juce::MemoryBlock& bytes, SkinDef& out, juce::String& error)
{
    if (bytes.getSize() == 0) { error = "skin.json not found"; return false; }

    juce::var root;
    auto res = juce::JSON::parse (bytes.toString(), root);
    if (res.failed()) { error = "skin.json: " + res.getErrorMessage(); return false; }
    if (root["format"].toString() != "vdl-skin" || (int) root["version"] != 1)
        { error = "skin.json: not a vdl-skin version 1 file"; return false; }

    auto* pages = root["pages"].getArray();
    if (pages == nullptr || pages->isEmpty()) { error = "skin.json: no pages"; return false; }
    if (pages->size() > 1) out.warnings.add ("skin.json has " + juce::String (pages->size()) + " pages, only the first is used");

    auto& page = pages->getReference (0);
    out.background = page["background"].toString();

    auto* items = page["items"].getArray();
    if (items == nullptr) { error = "skin.json: page has no items"; return false; }

    for (auto& it : *items)
    {
        const auto type = it["type"].toString();
        if (type == "knob" || type == "switch" || type == "stepbtn")
        {
            ControlDef c;
            c.param = it["param"].toString();
            c.image = it["image"].toString();
            c.bounds = { (int) it["x"], (int) it["y"], (int) it["w"], (int) it["h"] };
            c.reverse = (bool) it["reverse"];
            c.invertDrag = (bool) it["invertDrag"];
            c.isSwitch = (type == "switch");
            c.isStepBtn = (type == "stepbtn");
            c.select = it.hasProperty ("select") ? (int) it["select"] : -1;
            c.selectXor = (bool) it["selectXor"];
            if (it.hasProperty ("select") && (! c.isStepBtn || c.select < 0))
            {
                error = "skin.json: invalid SELECT index or control type";
                return false;
            }
            out.controls.push_back (c);
        }
        else if (type == "bypass")
        {
            out.bypass.onImage  = it["on"].toString();
            out.bypass.offImage = it["off"].toString();
            out.bypass.pos      = posOf (it);
            out.bypass.valid    = true;
        }
        else if (type == "lamp")
        {
            LampDef l;
            l.param = it["param"].toString();
            l.strip = it["image"].toString();                  // strip lamp: "image" + frame size; else "frames" = file list
            if (l.strip.isNotEmpty()) { l.frameW = (int) it["w"]; l.frameH = (int) it["h"]; }
            else                      l.images = stringsOf (it["frames"]);
            l.pos = posOf (it);
            out.lamps.push_back (l);
        }
        else if (type == "meter")
        {
            MeterDef m;
            m.source = it["source"].toString();
            m.images = stringsOf (it["frames"]);
            m.pos = posOf (it);
            if (auto* d = it["db"].getArray()) for (auto& x : *d) m.db.push_back ((float) (double) x);
            out.meters.push_back (m);
        }
        else
        {
            error = "skin.json: unknown item type '" + type + "'";
            return false;
        }
    }
    return true;
}

//==============================================================================
// Assets
//==============================================================================
static juce::String keyOf (const juce::String& name)
{
    return name.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false).trim().toLowerCase();
}

void SkinAssets::add (const juce::String& name, const void* data, size_t size)
{
    auto key = keyOf (name);
    if (key == "skin.json") { skinJson.replaceAll (data, size); return; }
    if (key.endsWith (".png"))
    {
        auto img = juce::ImageFileFormat::loadFrom (data, size);   // decoded once, cached
        if (img.isValid()) images[key] = img;
    }
}

std::unique_ptr<SkinAssets> SkinAssets::fromFolder (const juce::File& dir)
{
    if (! dir.isDirectory()) return nullptr;
    std::unique_ptr<SkinAssets> a (new SkinAssets());
    for (auto& f : dir.findChildFiles (juce::File::findFiles, false))
    {
        juce::MemoryBlock mb;
        if (f.loadFileAsData (mb)) a->add (f.getFileName(), mb.getData(), mb.getSize());
    }
    return a;
}

std::unique_ptr<SkinAssets> SkinAssets::fromZip (const void* data, size_t size)
{
    std::unique_ptr<SkinAssets> a (new SkinAssets());
    juce::MemoryInputStream in (data, size, false);
    juce::ZipFile zip (in);
    for (int i = 0; i < zip.getNumEntries(); ++i)
    {
        std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (i));
        if (s == nullptr) continue;
        juce::MemoryBlock mb;
        s->readIntoMemoryBlock (mb);
        a->add (zip.getEntry (i)->filename, mb.getData(), mb.getSize());
    }
    return a;
}

std::shared_ptr<SkinAssets> SkinAssets::sharedFromZip (const void* data, size_t size)
{
    static juce::CriticalSection lock;
    static std::map<const void*, std::weak_ptr<SkinAssets>> cache;

    const juce::ScopedLock sl (lock);
    if (auto s = cache[data].lock()) return s;

    std::shared_ptr<SkinAssets> s (fromZip (data, size).release());
    cache[data] = s;
    return s;
}

juce::Image SkinAssets::image (const juce::String& name) const
{
    auto it = images.find (keyOf (name));
    return it != images.end() ? it->second : juce::Image();
}

//==============================================================================
bool MeterSource::sourceIndices (const juce::String& s, int& a, int& b) noexcept
{
    if (s == "in")    { a = inL;  b = inR;  return true; }
    if (s == "in_l")  { a = b = inL;        return true; }
    if (s == "in_r")  { a = b = inR;        return true; }
    if (s == "out")   { a = outL; b = outR; return true; }
    if (s == "out_l") { a = b = outL;       return true; }
    if (s == "out_r") { a = b = outR;       return true; }
    if (s == "gr")    { a = b = gr;         return true; }
    return false;
}

bool framesMatchSteps (int frames, int steps) noexcept
{
    return steps >= 2 && (frames == steps || frames == 2 * steps - 1);
}

//==============================================================================
// Validation
//==============================================================================
static bool strictlyMonotonic (const std::vector<float>& d)
{
    if (d.size() < 2) return false;
    bool up = true, down = true;
    for (size_t i = 1; i < d.size(); ++i) { up = up && d[i] > d[i - 1]; down = down && d[i] < d[i - 1]; }
    return up || down;
}

juce::StringArray validate (const SkinDef& skin, const SkinAssets& assets)
{
    juce::StringArray errs;

    auto need = [&] (const juce::String& n) -> juce::Image
    {
        auto im = assets.image (n);
        if (im.isNull()) errs.add ("missing or unreadable PNG: '" + n + "'");
        return im;
    };

    juce::Image bg;
    if (skin.background.isEmpty()) errs.add ("no background");
    else bg = need (skin.background);

    auto inside = [&] (const juce::String& what, juce::Rectangle<int> r)
    {
        if (bg.isValid() && ! bg.getBounds().contains (r)) errs.add (what + ": outside the background");
    };

    for (auto& c : skin.controls)
    {
        const auto what = (c.isStepBtn ? "stepbtn '" : (c.isSwitch ? "switch '" : "knob '")) + c.param + "'";
        if (c.param.isEmpty()) errs.add (what + ": no param");
        auto im = need (c.image);
        if (im.isNull()) continue;
        if (c.bounds.isEmpty()) { errs.add (what + ": empty bounds"); continue; }
        if (im.getWidth() != c.bounds.getWidth())
            errs.add (what + ": strip width " + juce::String (im.getWidth()) + " != frame width " + juce::String (c.bounds.getWidth()));
        if (im.getHeight() % c.bounds.getHeight() != 0)
            errs.add (what + ": strip height " + juce::String (im.getHeight()) + " is not a multiple of frame height " + juce::String (c.bounds.getHeight()));
        else if (im.getHeight() / c.bounds.getHeight() < 2)
            errs.add (what + ": strip has only 1 frame");
        else if (c.isStepBtn && im.getHeight() / c.bounds.getHeight() != 2)
            errs.add (what + ": a stepbtn strip must have exactly 2 frames (up, down)");
        inside (what, c.bounds);
    }

    if (skin.bypass.valid)
    {
        auto on = need (skin.bypass.onImage);
        auto off = need (skin.bypass.offImage);
        if (on.isValid() && off.isValid() && on.getBounds() != off.getBounds()) errs.add ("bypass: on/off image sizes differ");
        if (on.isValid()) inside ("bypass", on.getBounds().withPosition (skin.bypass.pos));
    }

    auto checkSequence = [&] (const juce::String& what, const SequenceDef& s)
    {
        if (s.images.size() < 2) { errs.add (what + ": needs at least 2 images"); return; }
        juce::Image first;
        for (auto& n : s.images)
        {
            auto im = need (n);
            if (first.isNull()) first = im;
            else if (im.isValid() && im.getBounds() != first.getBounds()) { errs.add (what + ": image sizes differ ('" + n + "')"); break; }
        }
        if (first.isValid()) inside (what, first.getBounds().withPosition (s.pos));
    };

    for (auto& l : skin.lamps)
    {
        if (l.param.isEmpty()) errs.add ("lamp: no param");
        const auto what = "lamp '" + l.param + "'";
        if (l.strip.isEmpty()) { checkSequence (what, l); continue; }

        auto im = need (l.strip);
        if (im.isNull()) continue;
        if (l.frameW <= 0 || l.frameH <= 0) { errs.add (what + ": empty frame size"); continue; }
        if (im.getWidth() != l.frameW)
            errs.add (what + ": strip width " + juce::String (im.getWidth()) + " != frame width " + juce::String (l.frameW));
        if (im.getHeight() % l.frameH != 0)
            errs.add (what + ": strip height " + juce::String (im.getHeight()) + " is not a multiple of frame height " + juce::String (l.frameH));
        else if (im.getHeight() / l.frameH < 2)
            errs.add (what + ": strip has only 1 frame");
        inside (what, { l.pos.x, l.pos.y, l.frameW, l.frameH });
    }

    for (auto& m : skin.meters)
    {
        const auto what = "meter '" + m.source + "'";
        int a, b;
        if (! MeterSource::sourceIndices (m.source, a, b)) errs.add (what + ": unknown source (in in_l in_r out out_l out_r gr)");
        checkSequence (what, m);
        if (m.db.size() != (size_t) m.images.size())
            errs.add (what + ": " + juce::String ((int) m.db.size()) + " dB values for " + juce::String (m.images.size()) + " images");
        else if (! strictlyMonotonic (m.db))
            errs.add (what + ": dB values must be strictly increasing or decreasing");
    }
    return errs;
}

//==============================================================================
// Widgets
//==============================================================================
namespace
{
class FilmstripKnob : public juce::Slider
{
public:
    FilmstripKnob (juce::Image s, bool switchMode, bool reverseFrames, bool invertDrag)
        : strip (std::move (s)), isSwitch (switchMode), reverse (reverseFrames), inverted (invertDrag)
    {
        setSliderStyle (juce::Slider::RotaryVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        setMouseDragSensitivity (200);
        if (isSwitch) setScrollWheelEnabled (false);
        setPopupDisplayEnabled (true, true, nullptr);   // value bubble (Hz, dB...) while dragging / hovering
    }

    double proportionOfLengthToValue (double proportion) override
    {
        return juce::Slider::proportionOfLengthToValue (inverted ? 1.0 - proportion : proportion);
    }

    double valueToProportionOfLength (double value) override
    {
        const auto proportion = juce::Slider::valueToProportionOfLength (value);
        return inverted ? 1.0 - proportion : proportion;
    }

    // frame = round(proportion * (frames-1)): N frames -> frame i, 2N-1 frames -> frame 2i
    void paint (juce::Graphics& g) override
    {
        const int fh = getHeight();
        const int frames = juce::jmax (1, strip.getHeight() / fh);
        const int i = juce::jlimit (0, frames - 1,
                                    juce::roundToInt ((float) valueToProportionOfLength (getValue()) * (float) (frames - 1)));
        g.drawImage (strip, 0, 0, getWidth(), fh, 0, (reverse ? frames - 1 - i : i) * fh, strip.getWidth(), fh);
    }

    // Switches: click cycles, no drag.
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (isSwitch) switchPressed = e.mods.isLeftButtonDown();
        else juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! isSwitch) juce::Slider::mouseDrag (e); }
    void mouseUp   (const juce::MouseEvent& e) override
    {
        if (! isSwitch) { juce::Slider::mouseUp (e); return; }
        const bool click = switchPressed && getLocalBounds().contains (e.getPosition());
        switchPressed = false;
        if (! click) return;
        auto r = getRange();
        const double step = getInterval() > 0.0 ? getInterval() : 1.0;
        double v = getValue() + step;
        if (v > r.getEnd() + 1.0e-6) v = r.getStart();
        juce::Slider::ScopedDragNotification gesture (*this);
        setValue (v, juce::sendNotificationSync);
    }

private:
    juce::Image strip;
    bool isSwitch;
    bool reverse;
    bool inverted;
    bool switchPressed = false;
};

// STEPBTN: 2-frame momentary push button (frame 0 = up, frame 1 = down). Each click advances a bool/choice param by one step and
// wraps to the first step after the last (Distressor-style mode button). The state is shown by a LAMP on the same param (optional)
// and/or by the hover tooltip (current value text).
class StepButton : public juce::Component, public juce::TooltipClient
{
public:
    StepButton (juce::Image s, juce::RangedAudioParameter& p, int choice, bool xorChoice)
        : strip (std::move (s)), param (p), select (choice), selectXor (xorChoice) {}

    void paint (juce::Graphics& g) override
    {
        const int fh = getHeight();
        g.drawImage (strip, 0, 0, getWidth(), fh, 0, (down ? 1 : 0) * fh, strip.getWidth(), fh);
    }

    juce::String getTooltip() override
    {
        return select >= 0 && param.getNumSteps() > 1 ? param.getText ((float) select / (float) (param.getNumSteps() - 1), 64)
                           : param.getCurrentValueAsText();
    }   // hover info = current step (needs the editor's TooltipWindow)

    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isLeftButtonDown()) setDown (true); }
    void mouseDrag (const juce::MouseEvent& e) override { if (down || e.mods.isLeftButtonDown()) setDown (getLocalBounds().contains (e.getPosition())); }
    void mouseExit (const juce::MouseEvent&) override   { setDown (false); }
    void mouseUp   (const juce::MouseEvent& e) override
    {
        const bool click = down && getLocalBounds().contains (e.getPosition());
        setDown (false);
        if (! click) return;

        const int n = param.getNumSteps();                     // bool = 2, choice = number of choices
        if (n < 2 || n > 1024) return;
        const int cur = juce::jlimit (0, n - 1, juce::roundToInt (param.getValue() * (float) (n - 1)));
        int next = (cur + 1) % n;
        if (select >= 0) next = selectXor ? (cur ^ select) : select;
        if (next >= n || next == cur) return;
        param.beginChangeGesture();
        param.setValueNotifyingHost ((float) next / (float) (n - 1));
        param.endChangeGesture();
    }

private:
    void setDown (bool d) { if (d != down) { down = d; repaint(); } }

    juce::Image strip;
    juce::RangedAudioParameter& param;
    int select;
    bool selectXor;
    bool down = false;
};

// Image shown = bypass engaged. Flip if the skin's "on" art means "processing".
constexpr bool kLitWhenBypassed = true;

class BypassLed : public juce::Button
{
public:
    BypassLed (juce::Image onImg, juce::Image offImg) : juce::Button ("bypass"), on (std::move (onImg)), off (std::move (offImg))
    {
        setClickingTogglesState (true);
    }
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        const bool lit = (getToggleState() == kLitWhenBypassed);
        g.drawImageAt (lit ? on : off, 0, 0);
    }
private:
    juce::Image on, off;
};

class SequenceView : public juce::Component
{
public:
    explicit SequenceView (std::vector<juce::Image> imgs) : images (std::move (imgs)) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override { if (idx < images.size()) g.drawImageAt (images[idx], 0, 0); }
    void show (size_t i) { i = juce::jmin (i, images.size() - 1); if (i != idx) { idx = i; repaint(); } }
    size_t count() const { return images.size(); }
private:
    std::vector<juce::Image> images;
    size_t idx = 0;
};

// One image per frame; frame dB values ascend (level meters) or descend (GR: 0, -1, ... -30).
// Picks the furthest frame the level has reached. Display falls back 20 dB/s.
class MeterView : public SequenceView
{
public:
    MeterView (std::vector<juce::Image> imgs, std::vector<float> db) : SequenceView (std::move (imgs))
    {
        sign = db.back() > db.front() ? 1.0f : -1.0f;
        for (auto d : db) thr.push_back (sign * d);    // always ascending inside
    }

    void setLevel (float valueDb)                      // 30 Hz, peak (in/out) or deepest GR since last call
    {
        const float s = sign * valueDb;
        shown = s > shown ? s : juce::jmax (s, shown - 20.0f / 30.0f);
        size_t n = 0;
        for (size_t i = 0; i < thr.size(); ++i)
            if (thr[i] <= shown) n = i;
        show (n);
    }

private:
    std::vector<float> thr;
    float sign = 1.0f, shown = -1.0e9f;
};
} // namespace

//==============================================================================
// Editor
//==============================================================================
NebulaSkinEditor::NebulaSkinEditor (juce::AudioProcessor& p,
                                    juce::AudioProcessorValueTreeState& apvts,
                                    MeterSource& meters,
                                    std::shared_ptr<SkinAssets> a)
    : juce::AudioProcessorEditor (p), meterSource (meters), assets (std::move (a))
{
    meterSource.reset();    // forget peaks from while the editor was closed

    SkinDef skin;
    juce::String err;
    if (assets == nullptr || ! SkinDef::parse (assets->json(), skin, err))
    {
        errorText = err.isEmpty() ? juce::String ("no skin assets") : err;
        setSize (640, 120);
        return;
    }

    auto problems = validate (skin, *assets);
    if (! problems.isEmpty())
    {
        errorText = problems.joinIntoString ("\n");
        setSize (640, 24 + 16 * problems.size());
        return;
    }

    background = assets->image (skin.background);
    setSize (background.getWidth(), background.getHeight());

    for (auto& c : skin.controls)
    {
        if (apvts.getParameter (c.param) == nullptr) { DBG ("skin: no parameter '" << c.param << "'"); continue; }
        if (c.isStepBtn)
        {
            auto b = std::make_unique<StepButton> (assets->image (c.image), *apvts.getParameter (c.param), c.select, c.selectXor);
            b->setBounds (c.bounds);
            addAndMakeVisible (*b);
            widgets.push_back (std::move (b));
            continue;
        }
        auto k = std::make_unique<FilmstripKnob> (assets->image (c.image), c.isSwitch, c.reverse, c.invertDrag);
        k->setBounds (c.bounds);
        addAndMakeVisible (*k);
        sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, c.param, *k));
        if (c.param == "fe1_low_f" || c.param == "fe1_mid_f" || c.param == "fe1_high_f")
        {
            auto* param = apvts.getParameter (c.param);
            k->textFromValueFunction = [param] (double value)
            {
                auto text = param->getText (param->convertTo0to1 ((float) value), 0);
                return text.endsWith (" Hz") ? text : text + " Hz";
            };
        }
        widgets.push_back (std::move (k));
    }

    if (skin.bypass.valid)
    {
        if (auto* bp = dynamic_cast<juce::RangedAudioParameter*> (p.getBypassParameter()))
        {
            auto on = assets->image (skin.bypass.onImage);
            auto led = std::make_unique<BypassLed> (on, assets->image (skin.bypass.offImage));
            led->setBounds (on.getBounds().withPosition (skin.bypass.pos));
            addAndMakeVisible (*led);
            bypassAtt = std::make_unique<juce::ButtonParameterAttachment> (*bp, *led);
            widgets.push_back (std::move (led));
        }
        else
        {
            DBG ("skin: processor has no bypass parameter (override getBypassParameter())");
        }
    }

    auto imagesOf = [this] (const SequenceDef& s)
    {
        std::vector<juce::Image> v;
        for (auto& n : s.images) v.push_back (assets->image (n));
        return v;
    };

    for (auto& l : skin.lamps)
    {
        auto* param = apvts.getParameter (l.param);
        if (param == nullptr) { DBG ("skin: no parameter '" << l.param << "' for lamp"); continue; }
        std::vector<juce::Image> imgs;
        juce::Rectangle<int> area;
        if (l.strip.isNotEmpty())                              // ONE vertical strip, sliced into frames
        {
            auto strip = assets->image (l.strip);
            for (int i = 0; i < strip.getHeight() / l.frameH; ++i)
                imgs.push_back (strip.getClippedImage ({ 0, i * l.frameH, l.frameW, l.frameH }));
            area = { l.pos.x, l.pos.y, l.frameW, l.frameH };
        }
        else
        {
            imgs = imagesOf (l);
            area = imgs.front().getBounds().withPosition (l.pos);
        }
        auto v = std::make_unique<SequenceView> (std::move (imgs));
        v->setBounds (area);
        addAndMakeVisible (*v);
        auto* raw = v.get();
        lampAtt.push_back (std::make_unique<juce::ParameterAttachment> (*param, [raw, param] (float value)
        {
            const float norm = param->convertTo0to1 (value);
            raw->show ((size_t) juce::roundToInt (norm * (float) (raw->count() - 1)));   // N or 2N-1 frames
        }));
        lampAtt.back()->sendInitialUpdate();
        widgets.push_back (std::move (v));
    }

    for (auto& m : skin.meters)
    {
        int ia = 0, ib = 0;
        MeterSource::sourceIndices (m.source, ia, ib);
        auto imgs = imagesOf (m);
        auto area = imgs.front().getBounds().withPosition (m.pos);
        auto v = std::make_unique<MeterView> (std::move (imgs), m.db);
        v->setBounds (area);
        addAndMakeVisible (*v);
        auto* raw = v.get();
        meterSinks.push_back ({ ia, ib, [raw] (float db) { raw->setLevel (db); } });
        widgets.push_back (std::move (v));
    }

    if (! meterSinks.empty()) startTimerHz (30);
}

NebulaSkinEditor::~NebulaSkinEditor() { stopTimer(); }

void NebulaSkinEditor::timerCallback()
{
    float now[MeterSource::numIndices];
    for (int i = 0; i < MeterSource::numIndices; ++i) now[i] = meterSource.take (i);

    for (auto& s : meterSinks)
        s.view (s.a == MeterSource::gr ? now[s.a] : juce::jmax (now[s.a], now[s.b]));   // mono "in"/"out" = louder channel
}

void NebulaSkinEditor::paint (juce::Graphics& g)
{
    if (errorText.isNotEmpty())
    {
        g.fillAll (juce::Colour (0xff1b1b1b));
        g.setColour (juce::Colours::orangered);
        g.setFont (13.0f);
        g.drawFittedText ("SKIN ERROR\n" + errorText, getLocalBounds().reduced (12), juce::Justification::topLeft, 40);
        return;
    }
    g.drawImageAt (background, 0, 0);
}

//==============================================================================
// params.json + cross-check
//==============================================================================
std::vector<ParamInfo> paramsFromProcessor (const juce::AudioProcessor& proc)
{
    std::vector<ParamInfo> list;
    auto* bypass = proc.getBypassParameter();

    for (auto* p : proc.getParameters())
    {
        auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p);
        if (withId == nullptr) continue;

        const int steps = p->getNumSteps();
        const bool isBool = p->isBoolean();
        const bool isChoice = ! isBool && p->isDiscrete() && steps >= 2 && steps <= 32;

        ParamInfo i;
        i.id = withId->paramID;
        i.name = p->getName (64);
        i.type = isBool ? "bool" : (isChoice ? "choice" : "float");
        i.choices = isChoice ? steps : 0;
        i.bypass = (p == bypass);
        list.push_back (i);
    }
    return list;
}

juce::String paramsToJson (const juce::AudioProcessor& proc)
{
    juce::Array<juce::var> list;
    for (auto& i : paramsFromProcessor (proc))
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("id", i.id);
        o->setProperty ("name", i.name);
        o->setProperty ("type", i.type);
        if (i.type == "choice") o->setProperty ("choices", i.choices);
        if (i.bypass) o->setProperty ("bypass", true);
        list.add (juce::var (o));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("params", juce::var (list));
    return juce::JSON::toString (juce::var (root), false);
}

bool writeParamsJson (const juce::AudioProcessor& proc, const juce::File& f)
{
    return f.replaceWithText (paramsToJson (proc));
}

bool loadParamsJson (const juce::File& f, std::vector<ParamInfo>& out, juce::String& error)
{
    if (! f.existsAsFile()) { error = "params file not found: " + f.getFullPathName(); return false; }

    auto v = juce::JSON::parse (f);
    auto* arr = v["params"].getArray();
    if (arr == nullptr) { error = f.getFileName() + ": cannot parse, expected {\"params\": [ ... ]}"; return false; }

    juce::StringArray seen;
    for (auto& e : *arr)
    {
        ParamInfo p;
        p.id      = e["id"].toString();
        p.name    = e["name"].toString();
        p.type    = e["type"].toString().isEmpty() ? juce::String ("float") : e["type"].toString();
        p.choices = (int) e["choices"];
        p.values = stringsOf (e["values"]);
        p.minimum = e.hasProperty ("min") ? (float) e["min"] : 0.0f;
        p.maximum = e.hasProperty ("max") ? (float) e["max"] : 1.0f;
        p.defaultValue = e.hasProperty ("default") ? (float) e["default"]
                       : p.type == "float" ? (p.minimum + p.maximum) * 0.5f : 0.0f;
        p.hostOnly = (bool) e["hostOnly"];
        p.bypass  = (bool) e["bypass"];

        if (p.id.isEmpty())            { error = f.getFileName() + ": a param has no \"id\""; return false; }
        if (seen.contains (p.id))      { error = f.getFileName() + ": duplicate param id '" + p.id + "'"; return false; }
        seen.add (p.id);
        out.push_back (p);
    }
    return true;
}

CrossCheck crossCheck (const SkinDef& skin, const SkinAssets& assets, const std::vector<ParamInfo>& params)
{
    CrossCheck r;
    std::map<juce::String, const ParamInfo*> byId;
    for (auto& p : params) byId[p.id] = &p;

    auto stepsCheck = [&] (const juce::String& what, int frames, const ParamInfo& info)
    {
        const int steps = info.type == "choice" ? info.choices : (info.type == "bool" ? 2 : 0);
        if (steps > 0 && ! framesMatchSteps (frames, steps))
            r.errors.add (what + ": " + juce::String (frames) + " frames but '" + info.id + "' has " + juce::String (steps)
                          + " steps (need " + juce::String (steps) + " or " + juce::String (2 * steps - 1) + ")");
        else if (steps == 0 && frames < 2)
            r.errors.add (what + ": '" + info.id + "' is continuous but has only " + juce::String (frames) + " frame");
    };

    std::set<std::pair<juce::String, int>> selectors;
    std::map<juce::String, bool> primaryControls;
    std::set<juce::String> selectedParams;
    std::map<juce::String, juce::String> usedBy;   // paramID -> control
    for (auto& c : skin.controls)
    {
        const auto what = (c.isStepBtn ? "stepbtn '" : (c.isSwitch ? "switch '" : "knob '")) + c.param + "'";
        auto it = byId.find (c.param);
        if (it == byId.end()) { r.errors.add (what + ": param not in params.json"); continue; }
        auto& info = *it->second;
        if (c.select >= 0)
        {
            if (! c.isStepBtn || info.type != "choice" || c.select >= info.choices)
                r.errors.add (what + ": SELECT index outside choice parameter");
            if (c.selectXor && (info.choices != 4 || (c.select != 1 && c.select != 2)))
                r.errors.add (what + ": SELECT XOR needs a four-step choice and index 1 or 2");
            selectedParams.insert (c.param);
            if (! selectors.emplace (c.param, c.select).second)
                r.errors.add (what + ": duplicate SELECT index");
            usedBy[c.param] = what;
            continue;
        }
        if (! primaryControls.emplace (c.param, c.isStepBtn).second) r.errors.add ("param '" + c.param + "' has two controls");
        usedBy[c.param] = what;
        if ((c.isSwitch || c.isStepBtn) && info.type == "float") r.errors.add (what + ": needs a choice or bool param");
        if (c.isStepBtn) continue;                             // 2 frames = up/down, not steps
        auto img = assets.image (c.image);
        if (img.isValid() && c.bounds.getHeight() > 0) stepsCheck (what, img.getHeight() / c.bounds.getHeight(), info);
    }

    for (const auto& id : selectedParams)
        if (const auto it = primaryControls.find (id); it != primaryControls.end() && ! it->second)
            r.errors.add ("param '" + id + "': SELECT can be combined with STEPBTN only");

    for (auto& l : skin.lamps)   // a lamp may show a param that also has a control
    {
        const auto what = "lamp '" + l.param + "'";
        auto it = byId.find (l.param);
        if (it == byId.end()) { r.errors.add (what + ": param not in params.json"); continue; }
        if (it->second->type == "float") r.warnings.add (what + ": param is continuous, frames are spread over its range");
        else
        {
            const int frames = l.strip.isEmpty() ? l.images.size()
                                                 : (l.frameH > 0 ? assets.image (l.strip).getHeight() / l.frameH : 0);
            stepsCheck (what, frames, *it->second);
        }
        if (usedBy.count (l.param) == 0) usedBy[l.param] = what;
    }

    bool hasBypassParam = false;
    for (auto& p : params)
    {
        if (p.bypass) { hasBypassParam = true; continue; }
        if (! p.hostOnly && usedBy.count (p.id) == 0)
            r.warnings.add ("param '" + p.id + "'" + (p.name.isNotEmpty() ? " (" + p.name + ")" : juce::String())
                            + " has no control in the skin");
    }
    if (skin.bypass.valid && ! hasBypassParam) r.warnings.add ("skin has a bypass button but params.json has no bypass param");
    if (! skin.bypass.valid && hasBypassParam) r.warnings.add ("plugin has a bypass param but the skin has no bypass button");
    return r;
}

//==============================================================================
// Debug only: the editor reads the skin from the SOURCE folder (VDL_SKIN_LIVE_DIR, set by vdl_gui_attach) and reloads it when a
// file changes, so a skin edit does not need a rebuild. Release builds never contain this code. Set the environment variable
// VDL_SKIN_EMBEDDED=1 to use the embedded skin in a Debug build.
//==============================================================================
#if JUCE_DEBUG && defined (VDL_SKIN_LIVE_DIR)
namespace
{
class LiveSkinEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    LiveSkinEditor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s, MeterSource& m, const juce::File& skinDir)
        : juce::AudioProcessorEditor (p), proc (p), apvts (s), meters (m), dir (skinDir)
    {
        loaded = pending = signature();
        reload();
        startTimer (250);
    }

    ~LiveSkinEditor() override { stopTimer(); }     // 'inner' (a member) is destroyed after this body, before the base class

    int reloadCount() const noexcept { return reloads; }

    void paint (juce::Graphics& g) override
    {
        if (notes.isEmpty()) return;
        auto r = getLocalBounds().removeFromBottom (noteHeight);
        g.setColour (juce::Colour (0xff1b1b1b));
        g.fillRect (r);
        g.setColour (juce::Colours::orangered);
        g.setFont (12.0f);
        g.drawFittedText (notes.joinIntoString ("\n"), r.reduced (6), juce::Justification::topLeft, 20);
    }

private:
    // every file except what the parser writes itself (otherwise every reload would trigger the next one)
    juce::int64 signature() const
    {
        juce::int64 h = 0;
        const bool generated = dir.getChildFile ("position.txt").existsAsFile();
        for (auto& f : dir.findChildFiles (juce::File::findFiles, false))
        {
            const auto n = f.getFileName();
            if (generated && (n.equalsIgnoreCase ("skin.json") || n.equalsIgnoreCase ("skin.files"))) continue;
            h += n.hashCode64() + f.getLastModificationTime().toMilliseconds() * 31 + f.getSize() * 131;
        }
        return h;
    }

    // reload only once the folder has been unchanged for one tick (exports write many files)
    void timerCallback() override
    {
        const auto sig = signature();
        if (sig != pending) { pending = sig; return; }
        if (pending != loaded) { loaded = pending; reload(); }
    }

    juce::StringArray runParser() const        // position.txt -> skin.json
    {
        if (! dir.getChildFile ("position.txt").existsAsFile()) return {};
       #ifdef VDL_SKIN_PARSER
        const juce::File script (VDL_SKIN_PARSER);
       #else
        const juce::File script;
       #endif
        if (! script.existsAsFile()) return { "ERROR: position_to_skin.py not found (VDL_SKIN_PARSER)" };

        for (auto* py : { "python", "python3", "py" })
        {
            juce::ChildProcess cp;
            if (! cp.start (juce::StringArray { py, script.getFullPathName(), dir.getFullPathName() })) continue;
            const auto output = cp.readAllProcessOutput();
            if (cp.getExitCode() == 0) return {};
            juce::StringArray lines;
            lines.addLines (output.trim());
            for (auto& l : lines) l = "ERROR: position.txt " + l;
            return lines;
        }
        return { "ERROR: Python not found (needed for position.txt)" };
    }

    void reload()
    {
        auto newNotes = runParser();
        auto a = SkinAssets::fromFolder (dir);
        if (a == nullptr) return;                                  // folder temporarily gone: keep what is on screen
        std::shared_ptr<SkinAssets> assets (a.release());

        SkinDef skin;
        juce::String err;
        if (SkinDef::parse (assets->json(), skin, err))            // on failure the editor itself shows the error
        {
            for (auto& w : skin.warnings) newNotes.add ("warn: " + w);
            if (validate (skin, *assets).isEmpty())                // skin vs this plugin's REAL parameters
            {
                auto cc = crossCheck (skin, *assets, paramsFromProcessor (proc));
                for (auto& e : cc.errors)   newNotes.add ("ERROR: " + e);
                for (auto& w : cc.warnings) newNotes.add ("warn: " + w);
            }
        }
        notes = newNotes;

        inner.reset();                                             // old editor first
        inner = std::make_unique<NebulaSkinEditor> (proc, apvts, meters, assets);
        addAndMakeVisible (*inner);
        inner->setTopLeftPosition (0, 0);
        noteHeight = notes.isEmpty() ? 0 : juce::jmin (220, 12 + 15 * notes.size());
        setSize (inner->getWidth(), inner->getHeight() + noteHeight);
        repaint();
        ++reloads;
    }

    juce::AudioProcessor& proc;
    juce::AudioProcessorValueTreeState& apvts;
    MeterSource& meters;
    juce::File dir;
    std::unique_ptr<NebulaSkinEditor> inner;
    juce::StringArray notes;
    int noteHeight = 0, reloads = 0;
    juce::int64 pending = 0, loaded = 0;
};
} // namespace
#endif

//==============================================================================
juce::AudioProcessorEditor* createSkinEditor (juce::AudioProcessor& p,
                                              juce::AudioProcessorValueTreeState& apvts,
                                              MeterSource& meters,
                                              const void* zipData, size_t zipSize)
{
   #if JUCE_DEBUG && defined (VDL_SKIN_LIVE_DIR)
    {
        const juce::File live (VDL_SKIN_LIVE_DIR);
        if (juce::SystemStats::getEnvironmentVariable ("VDL_SKIN_EMBEDDED", {}).isEmpty()
            && (live.getChildFile ("position.txt").existsAsFile() || live.getChildFile ("skin.json").existsAsFile()))
            return new LiveSkinEditor (p, apvts, meters, live);
    }
   #endif

    auto assets = SkinAssets::sharedFromZip (zipData, zipSize);

    SkinDef skin;
    juce::String err;
    juce::StringArray problems;
    if (! SkinDef::parse (assets->json(), skin, err)) problems.add (err);
    else
    {
        problems = validate (skin, *assets);
        if (problems.isEmpty())   // skin vs the plugin's real parameters (ids, step counts): a mismatch = broken UI
            problems.addArray (crossCheck (skin, *assets, paramsFromProcessor (p)).errors);
    }

    // debug: show problems in red so the developer sees them. release: never show errors to customers.
   #if JUCE_DEBUG
    const bool showErrors = true;
   #else
    const bool showErrors = false;
   #endif
    if (problems.isEmpty() || showErrors)
        return new NebulaSkinEditor (p, apvts, meters, assets);

    juce::Logger::writeToLog ("NebulaSkin: " + problems.joinIntoString ("; ") + " - falling back to the generic editor");
    return new juce::GenericAudioProcessorEditor (p);
}
} // namespace nebulaskin
