// FA38_R1 5d585125 · TL_R4 1892b2b6 · MOJO_R1 97aa8f69 · colour70s_G0 b14ea21c · V-Strip Colour VST3 (DSP 4b): Palette mkII 3 slot FA38 -> Toneloc -> Mojo.
// Engine = ../../p4b/strip.h (MNA sản phẩm, productOpt). Hai kênh = hai Strip độc lập.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "strip.h"
#if VDL_HAS_SKIN
 #include "NebulaSkin.h"
#endif

class VStripProcessor : public juce::AudioProcessor {
 public:
  VStripProcessor();
  ~VStripProcessor() override = default;
  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  using juce::AudioProcessor::processBlock;
  void releaseResources() override {}
  void reset() override;
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "V-Strip Colour"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 1.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock& dest) override;
  void setStateInformation(const void* data, int size) override;
  juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }
  juce::AudioProcessorValueTreeState apvts;
#if VDL_HAS_SKIN
  nebulaskin::MeterSource meters;   // kit yêu cầu; mặt Palette không có đồng hồ
#endif
 private:
  static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
  strip::Cfg readCfg() const;
  static bool sameCfg(const strip::Cfg& a, const strip::Cfg& b);
  strip::Strip ch[2];
  strip::Cfg cur{};
  bool prepared = false, lastBypass = false;
  juce::AudioBuffer<float> dry;
  std::atomic<float> *pDrive[3] = {}, *pIn[3] = {}, *pMaster = nullptr, *pTrim = nullptr, *pSlo = nullptr, *pFit = nullptr, *pSym = nullptr, *pMojo = nullptr,
                     *pBypass = nullptr;
  juce::AudioParameterBool* bypassParam = nullptr;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VStripProcessor)
};
