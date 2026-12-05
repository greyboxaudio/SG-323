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
        g.setColour(Colours::black);
        if (level >= ceiling[3])
        {
            g.setColour(Colours::green.darker(0.5f));
        }
        if (level >= ceiling[2])
        {
            g.setColour(Colours::green.brighter(0.5f));
        }
        if (level >= ceiling[1])
        {
            g.setColour(Colours::yellow);
        }
        if (level >= ceiling[0])
        {
            g.setColour(Colours::red);
        }
        float scalingFactor = 0.75f;
        g.fillEllipse(juce::Rectangle<float>(bounds.getCentreX()-(bounds.getWidth()*scalingFactor*0.5f),bounds.getCentreY()-(bounds.getHeight()*scalingFactor*0.5f),bounds.getWidth()*scalingFactor,bounds.getHeight()*scalingFactor));
    }
    void setLevel(const float value){
        level = value;
    }
    void setReferenceLevel(const float value0, const float value1, const float value2, const float value3){
        ceiling[0] = value0;
        ceiling[1] = value1;
        ceiling[2] = value2;
        ceiling[3] = value3;
    }
private:
    float level{};
    float ceiling[4]{};
};