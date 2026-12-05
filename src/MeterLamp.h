#pragma once

#include <JuceHeader.h>
//==============================================================================
class lamp : public juce::Component
{
public:
    void paint(Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour(Colours::green);
        if (level >= ceiling)
        {
            g.setColour(Colours::yellow);
        }
        g.fillEllipse(bounds);
    }
    void setLevel(const float value){
        level = value;
    }
    void setCeiling(const float value){
        ceiling = value;
    }
private:
    float level{-60.0f};
    float ceiling{-12.0f};
};