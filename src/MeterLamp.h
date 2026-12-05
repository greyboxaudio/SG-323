#pragma once

#include <JuceHeader.h>
//==============================================================================
class lamp : public juce::Component
{
public:
    void paint(Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour(juce::Colour(25, 25, 25));
        g.fillEllipse(bounds);
        g.setColour(Colours::green.darker(0.5f));
        if (level >= ceiling2)
        {
            g.setColour(Colours::green.brighter(0.5f));
        }
        if (level >= ceiling1)
        {
            g.setColour(Colours::yellow);
        }
        if (level >= ceiling0)
        {
            g.setColour(Colours::red);
        }
        float scalingFactor = 0.75f;
        g.fillEllipse(juce::Rectangle<float>(bounds.getCentreX()-(bounds.getWidth()*scalingFactor*0.5f),bounds.getCentreY()-(bounds.getHeight()*scalingFactor*0.5f),bounds.getWidth()*scalingFactor,bounds.getHeight()*scalingFactor));
    }
    void setLevel(const float value){
        level = value;
    }
private:
    float level{};
    const float ceiling0{0.0f};
    const float ceiling1{-6.0f};
    const float ceiling2{-36.0f};
};