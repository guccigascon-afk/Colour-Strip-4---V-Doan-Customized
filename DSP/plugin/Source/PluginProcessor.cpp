// FA38_R1 5d585125 · TL_R4 1892b2b6 · MOJO_R1 97aa8f69 · colour70s_G0 b14ea21c · tham số = mặt Palette mkII (drive/trim 21 nấc, IN, master) + công tắc trên board module.
// ID tham số: drive1..3, in1..3, master, trim (giữ như colourstrip3 70s), tlslo, tlfit, mojosym, mojomode (mới), bypass.
#include "PluginProcessor.h"
#if VDL_HAS_SKIN
 #include "VdlSkinData.h"
#endif

namespace {
juce::String detentText(int d, double dB) { return juce::String(d) + " (" + (dB >= 0 ? "+" : "") + juce::String(dB, 1) + " dB)"; }
}

juce::AudioProcessorValueTreeState::ParameterLayout VStripProcessor::makeLayout() {
  using namespace juce;
  AudioProcessorValueTreeState::ParameterLayout l;
  const int nd = pal::kDetents - 1;
  const char* slotName[3] = {"FA38", "Toneloc", "Mojo"};
  for (int k = 0; k < 3; ++k) {
    const String id = String(k + 1);
    l.add(std::make_unique<AudioParameterInt>(ParameterID{"drive" + id, 1}, String("Colour ") + id + " " + slotName[k] + " drive", 0, nd, 0,
        AudioParameterIntAttributes().withStringFromValueFunction([k](int d, int) { pal::Cfg c; c.knob[k] = d; return detentText(d, 20.0 * std::log10(pal::solve(c).G[k])); })));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"in" + id, 1}, String("Colour ") + id + " " + slotName[k] + " in", true));
  }
  l.add(std::make_unique<AudioParameterBool>(ParameterID{"master", 1}, "Master in", true));
  l.add(std::make_unique<AudioParameterInt>(ParameterID{"trim", 1}, "Output trim", 0, nd, pal::kTrimUnity,
      AudioParameterIntAttributes().withStringFromValueFunction([](int d, int) { pal::Cfg c; c.master = false; c.trim = d; return detentText(d, 20.0 * std::log10(pal::solve(c).T)); })));
  l.add(std::make_unique<AudioParameterBool>(ParameterID{"tlslo", 1}, "Toneloc SLO", false));          // jumper SLO (FST mặc định)
  l.add(std::make_unique<AudioParameterBool>(ParameterID{"tlfit", 1}, "Toneloc 2N5458 fit", true));    // lớp target-fit (UNVERIFIED), chưa ABX: giữ công tắc
  l.add(std::make_unique<AudioParameterBool>(ParameterID{"mojosym", 1}, "Mojo SYM", false));           // SW1: tắt = ASYM
  l.add(std::make_unique<AudioParameterBool>(ParameterID{"mojomode", 1}, "Mojo MOJO", false));         // SW2: tắt = GLUE
  l.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass", 1}, "Bypass", false));
  return l;
}

VStripProcessor::VStripProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", makeLayout()) {
  for (int k = 0; k < 3; ++k) { pDrive[k] = apvts.getRawParameterValue("drive" + juce::String(k + 1)); pIn[k] = apvts.getRawParameterValue("in" + juce::String(k + 1)); }
  pMaster = apvts.getRawParameterValue("master"); pTrim = apvts.getRawParameterValue("trim");
  pSlo = apvts.getRawParameterValue("tlslo"); pFit = apvts.getRawParameterValue("tlfit");
  pSym = apvts.getRawParameterValue("mojosym"); pMojo = apvts.getRawParameterValue("mojomode"); pBypass = apvts.getRawParameterValue("bypass");
  bypassParam = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter("bypass"));
}

bool VStripProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
  const auto& in = l.getMainInputChannelSet(); const auto& out = l.getMainOutputChannelSet();
  return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

strip::Cfg VStripProcessor::readCfg() const {
  strip::Cfg c; const int nd = pal::kDetents - 1;
  for (int k = 0; k < 3; ++k) { c.pal.knob[k] = juce::jlimit(0, nd, (int)std::lround(pDrive[k]->load())); c.pal.eng[k] = pIn[k]->load() > 0.5f; }
  c.pal.master = pMaster->load() > 0.5f; c.pal.trim = juce::jlimit(0, nd, (int)std::lround(pTrim->load()));
  c.tlSlo = pSlo->load() > 0.5f; c.tlFit = pFit->load() > 0.5f; c.mojoSym = pSym->load() > 0.5f; c.mojoMojo = pMojo->load() > 0.5f;
  c.opt = strip::productOpt();
  return c;
}

bool VStripProcessor::sameCfg(const strip::Cfg& a, const strip::Cfg& b) {
  for (int k = 0; k < 3; ++k) if (a.pal.knob[k] != b.pal.knob[k] || a.pal.eng[k] != b.pal.eng[k]) return false;
  return a.pal.master == b.pal.master && a.pal.trim == b.pal.trim && a.tlSlo == b.tlSlo && a.tlFit == b.tlFit && a.mojoSym == b.mojoSym && a.mojoMojo == b.mojoMojo;
}

void VStripProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  cur = readCfg();
  for (auto& s : ch) s.prepare(sampleRate, cur);   // cấp phát + điểm DC + học thứ tự trụ: chỉ ở đây
  dry.setSize(2, juce::jmax(1, samplesPerBlock));
  lastBypass = pBypass->load() > 0.5f; prepared = true;
  setLatencySamples(0);                              // halfband IIR: không trễ nguyên mẫu
}

void VStripProcessor::reset() { for (auto& s : ch) s.reset(); }

void VStripProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
  juce::ScopedNoDenormals noDenormals;
  const int nIn = getTotalNumInputChannels(), n = buffer.getNumSamples(), nch = juce::jmin(buffer.getNumChannels(), nIn, 2);
  for (int c = nIn; c < getTotalNumOutputChannels(); ++c) buffer.clear(c, 0, n);
  if (!prepared || n == 0) return;
  const strip::Cfg nc = readCfg();
  if (!sameCfg(nc, cur)) { cur = nc; for (auto& s : ch) s.setConfig(cur); }
  const bool byp = pBypass->load() > 0.5f;
  if (byp && lastBypass) return;                      // bypass: vào = ra, engine đứng yên
  const bool fade = byp != lastBypass && n <= dry.getNumSamples();
  if (fade) for (int c = 0; c < nch; ++c) dry.copyFrom(c, 0, buffer, c, 0, n);
  const double v = strip::Strip::vfs(), iv = 1.0 / v;
  for (int c = 0; c < nch; ++c) {
    float* x = buffer.getWritePointer(c); strip::Strip& s = ch[c];
    for (int i = 0; i < n; ++i) {
      const double xi = std::isfinite(x[i]) ? (double)x[i] * v : 0.0;
      const double yo = s.run(xi) * iv;
      if (std::isfinite(yo)) x[i] = (float)yo;
      else { s.reset(); x[i] = 0.0f; }
    }
  }
  if (fade) {   // đổi bypass: trộn tuyến tính trong một block (tránh click)
    for (int c = 0; c < nch; ++c) {
      float* x = buffer.getWritePointer(c); const float* d = dry.getReadPointer(c);
      for (int i = 0; i < n; ++i) { const float g = (float)(i + 1) / (float)n, w = byp ? 1.0f - g : g; x[i] = w * x[i] + (1.0f - w) * d[i]; }
    }
  }   // block lớn hơn dự tính: đổi cứng ở block sau
  lastBypass = byp;
}

void VStripProcessor::getStateInformation(juce::MemoryBlock& dest) { if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest); }
void VStripProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size)) if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* VStripProcessor::createEditor() {
#if VDL_HAS_SKIN
  return nebulaskin::createSkinEditor(*this, apvts, meters, VdlSkinData::vdl_skin_zip, (size_t)VdlSkinData::vdl_skin_zipSize);
#else
  return new juce::GenericAudioProcessorEditor(*this);
#endif
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VStripProcessor(); }
