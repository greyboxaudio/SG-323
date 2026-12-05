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
  int defaultWidth = 720;
  int defaultHeight = 320;
  float fontSizeLarge = 24.0f;
  float fontSizeRegular = 16.0f;
  float fontSizeLargeScaled{};
  float fontSizeRegularScaled{};
  int textBoxWidth = 100;
  int textBoxHeight = 20;
  int textBoxWidthScaled{};
  int textBoxHeightScaled{};

  juce::Rectangle<int> headerArea0;
  juce::Rectangle<int> headerArea1;
  juce::Rectangle<int> footerArea0;
  juce::Rectangle<int> footerArea1;
  juce::Rectangle<int> mainArea0;
  juce::Rectangle<int> mainArea1;
  juce::Rectangle<int> labelArea0;
  juce::Rectangle<int> imageArea0;
  juce::Rectangle<int> textArea0;
  juce::Rectangle<int> textArea1;
  juce::Rectangle<int> textArea2;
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
  lamp rng1;
  lamp rng2;
  lamp rng4;
  lamp rng8;

  juce::Image companyLogo;
  CustomTextButton customTextButton;
  CustomToggleButton customToggleButton;
  BlueKnob blueKnob;
  RedKnob redKnob;
  WhiteKnob whiteKnob;
  RedBox redBox;
  CustomKnobLabel customKnobLabel;

  juce::ComboBox programBox;
  juce::Slider predelaySlider;
  juce::Slider decaySlider;
  juce::Slider mixSlider;
  juce::Slider lfdecaySlider;
  juce::Slider hfdecaySlider;
  juce::Slider inputGainSlider;
  juce::TextButton resizeButton;
  juce::TextButton reverbClearButton;
  juce::ToggleButton vintageButton;
  juce::ToggleButton noiseButton;
  juce::HyperlinkButton urlButton;

  juce::Label predelayLabel;
  juce::Label decayLabel;
  juce::Label mixLabel;
  juce::Label lfdecayLabel;
  juce::Label hfdecayLabel;
  juce::Label inputGainLabel;

  ApplicationProperties applicationProperties;

  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> programBoxAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decaySliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> predelaySliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixSliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfdecaySliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hfdecaySliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputGainSliderAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> vintageButtonAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> noiseButtonAttachment;
  SG323AudioProcessor &audioProcessor;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SG323AudioProcessorEditor)
};