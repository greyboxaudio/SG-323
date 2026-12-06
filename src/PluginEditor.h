/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include "style.h"
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "MeterLamp.h"

//==============================================================================
/***/

class SG323AudioProcessorEditor : public juce::AudioProcessorEditor,
                                  public juce::Button::Listener,
                                  public juce::Timer
{
public:
  SG323AudioProcessorEditor(SG323AudioProcessor &);
  ~SG323AudioProcessorEditor() override;

  //==============================================================================
  void paint(juce::Graphics &) override;
  void resized() override;

  void buttonClicked(juce::Button *button) override;

  void timerCallback() override;

private:
  // This reference is provided as a quick way for your editor to
  // access the processor object that created it.
  double editorScale = 1.0;
  const int defaultWidth = 720;
  const int defaultHeight = 320;
  const float fontSizeLarge = 24.0f;
  const float fontSizeRegular = 16.0f;
  const int textBoxWidth = 100;
  const int textBoxHeight = 20;
  float fontSizeLargeScaled{};
  float fontSizeRegularScaled{};
  int textBoxWidthScaled{};
  int textBoxHeightScaled{};

  juce::Rectangle<int> headerArea0, headerArea1;
  juce::Rectangle<int> footerArea0, footerArea1;
  juce::Rectangle<int> mainArea0, mainArea1;
  juce::Rectangle<int> labelArea0;
  juce::Rectangle<int> imageArea0;
  juce::Rectangle<int> textArea0, textArea1, textArea2;
  juce::Rectangle<int> comboBoxArea0;

  juce::Colour stargateBgDark = juce::Colour(70, 74, 70);
  juce::Colour stargateHeader = juce::Colour(25, 25, 25);
  juce::Colour stargateGraphicsLight = juce::Colour(255, 255, 255);
  juce::Colour stargateTextLight = juce::Colour(255, 255, 255);
  juce::Colour stargateRed = juce::Colour(179, 26, 26);
  juce::Colour stargateBeige = juce::Colour(179, 148, 118);
  juce::Colour stargateBlue = juce::Colour(0, 102, 179);
  juce::Colour stargateDark = juce::Colour(35, 37, 35);

  lamp levelMeter;

  juce::Image companyLogo;
  CustomTextButton customTextButton;
  CustomToggleButton customToggleButton;
  BlueKnob blueKnob;
  RedKnob redKnob;
  WhiteKnob whiteKnob;
  RedBox redBox;
  CustomKnobLabel customKnobLabel;
  TextBoxSlider textBoxSlider;

  juce::ComboBox programBox;
  juce::Slider predelaySlider, decaySlider;
  juce::Slider lfdecaySlider, hfdecaySlider;
  juce::Slider inputGainSlider, outputGainSlider, mixSlider;

  juce::TextButton resizeButton, reverbClearButton;
  juce::ToggleButton vintageButton, noiseButton;
  juce::HyperlinkButton urlButton;

  juce::Label predelayLabel, decayLabel;
  juce::Label lfdecayLabel, hfdecayLabel;
  juce::Label inputGainLabel, outputGainLabel, mixLabel;

  ApplicationProperties applicationProperties;

  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> vintageButtonAttachment, noiseButtonAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> programBoxAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputGainSliderAttachment, outputGainSliderAttachment, mixSliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfdecaySliderAttachment, hfdecaySliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> predelaySliderAttachment, decaySliderAttachment;
  SG323AudioProcessor &audioProcessor;

#ifndef DEVBUILD
#else
  lamp rateLevelMeter;
  juce::Slider debugSlider;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> debugSliderAttachment;
#endif

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SG323AudioProcessorEditor)
};