/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "roms.h"

//==============================================================================
SG323AudioProcessor::SG323AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if !JucePlugin_IsMidiEffect
#if !JucePlugin_IsSynth
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
                         ),
      apvts(*this, nullptr, "Parameters", createParameters())
#endif
{
}

SG323AudioProcessor::~SG323AudioProcessor()
{
}

//==============================================================================
const juce::String SG323AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SG323AudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool SG323AudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool SG323AudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double SG323AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int SG323AudioProcessor::getNumPrograms()
{
    return 1; // NB: some hosts don't cope very well if you tell them there are 0 programs,
    // so this should be at least 1, even if you're not really implementing programs.
}

int SG323AudioProcessor::getCurrentProgram()
{
    return 0;
}

void SG323AudioProcessor::setCurrentProgram(int index)
{
}

const juce::String SG323AudioProcessor::getProgramName(int index)
{
    return {"None"};
}

void SG323AudioProcessor::changeProgramName(int index, const juce::String &newName)
{
}

int calculateAddress(unsigned int rowInput, unsigned int columnInput)
{
    // calculate address row
    unsigned int bit6 = (rowInput & 0x40) >> 6;
    unsigned int MSB = (rowInput & 0x80) >> 7;
    unsigned int delayCarryOut = rowInput >> 8;
    unsigned int rowDelay = ((rowInput & 0x3f) << 1) | bit6 | (MSB << 7);
    // calculate address column
    bit6 = ((columnInput + delayCarryOut) & 0x40) >> 6;
    MSB = ((columnInput + delayCarryOut) & 0x80) >> 7;
    unsigned int columnDelay = (((columnInput + delayCarryOut) & 0x3f) << 1) | bit6 | (MSB << 7);
    return ((rowDelay) + (columnDelay * 256));
}

int countWriteAddress(int writeAddress)
{
    // advance write address & wraparound if < 0
    int writeAddressIncr = writeAddress - 1;
    if (writeAddressIncr < 0)
    {
        writeAddressIncr = 65535;
    }
    return writeAddressIncr;
}

float roundBits(float inputSample)
{
    int roundedSample = static_cast<int>(inputSample * 32768);
    float outputSample = static_cast<float>(roundedSample * 0.000030517578125); // = 1/32768
    return (outputSample);
}

int rngsus(float randomSample)
{
    int rateLevel{};
    int num1{};
    int num2{};
    int num3{};
    int num4{};
    if (randomSample >= 1.57774f)
    {
        num1 = 8;
    }
    if (randomSample >= 0.453635f)
    {
        num2 = 4;
    }
    if (randomSample >= 0.17486f)
    {
        num3 = 2;
    }
    if (randomSample >= 0.05296f)
    {
        num4 = 1;
    }
    rateLevel = num1 + num2 + num3 + num4;
    return (rateLevel);
}

//==============================================================================
void SG323AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
    auto delayBufferSize = sampleRate * 2.048;
    // set up filters
    lastSampleRate = static_cast<float>(sampleRate);
    inputGainSmooth.reset(sampleRate, smoothFast);
    outputGainSmooth.reset(sampleRate, smoothFast);
    highPassSmooth.reset(sampleRate, smoothFast);
    lowPassSmooth.reset(sampleRate, smoothFast);
    predelaySmooth.reset(sampleRate, smoothSlow);
    decaySmooth.reset(sampleRate, smoothSlow);
    mixSmooth.reset(sampleRate, smoothFast);
    summedPeakLevel.reset(sampleRate, smoothSlow);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    // assuming that outputchannels >= inputchannels
    spec.numChannels = getTotalNumOutputChannels();
    inputHighPass.prepare(spec);
    inputHighPass.reset();
    inputLowPass.prepare(spec);
    inputLowPass.reset();
    rngHighPass1.prepare(spec);
    rngHighPass1.reset();
    rngLowPass1.prepare(spec);
    rngLowPass1.reset();
    rngLowPass2.prepare(spec);
    rngLowPass2.reset();
    preEmphasis.prepare(spec);
    preEmphasis.reset();
    deEmphasis.prepare(spec);
    deEmphasis.reset();
    feedBackHighPass.prepare(spec);
    feedBackHighPass.reset();
    feedBackLowPass.prepare(spec);
    feedBackLowPass.reset();
    feedBackDip.prepare(spec);
    feedBackDip.reset();
    antiAliasFirstSection.prepare(spec);
    antiAliasFirstSection.reset();
    antiAliasSecondSection.prepare(spec);
    antiAliasSecondSection.reset();
    antiAliasThirdSection.prepare(spec);
    antiAliasThirdSection.reset();
    antiAlias2FirstSection.prepare(spec);
    antiAlias2FirstSection.reset();
    antiAlias2SecondSection.prepare(spec);
    antiAlias2SecondSection.reset();
    antiAlias2ThirdSection.prepare(spec);
    antiAlias2ThirdSection.reset();
    gainModule.prepare(spec);
    gainModule.reset();
    fractionalDelay.prepare(spec);
    fractionalDelay.reset();
    fractionalDelay.setMaximumDelayInSamples(static_cast<int>(delayBufferSize));
    fifoBuffer.setSize(1, fifoBufferSize);
    fifoBuffer.clear(0, 0, fifoBufferSize);
    modScale = lastSampleRate * 0.00003125f;          // scale modulation counter for samplerates > 32kHz
    modRateCeiling = static_cast<int>(16 * modScale); // scale counter ceiling for samplerates > 32kHz
    int IIR_sr{0};
    if (lastSampleRate == 48000.0)
    {
        IIR_sr = 1;
    }
    if (lastSampleRate == 88200.0)
    {
        IIR_sr = 2;
    }
    if (lastSampleRate == 96000.0)
    {
        IIR_sr = 3;
    }
    if (lastSampleRate == 176400.0)
    {
        IIR_sr = 4;
    }
    if (lastSampleRate == 192000.0)
    {
        IIR_sr = 5;
    }
    int IIR_base = IIR_sr * 18;
    for (int i = 0; i < 6; i++)
    {
        s1[i] = static_cast<float>(ellipticCoefficients[IIR_base + i]);
        s2[i] = static_cast<float>(ellipticCoefficients[IIR_base + 6 + i]);
        s3[i] = static_cast<float>(ellipticCoefficients[IIR_base + 12 + i]);
    }
    // store write address sequence
    for (int i = 0; i < 65536; i++)
    {
        int x = calculateAddress(nROW, nCOLUMN);
        writeAddressArray[x] = i;
        nROW = countWriteAddress(writeAddress) & 0xff;
        nCOLUMN = countWriteAddress(writeAddress) >> 8;
        writeAddress = countWriteAddress(writeAddress);
    };
    /*
    // attempt at crating the elliptic filters automatically
    auto coeffsArray = juce::dsp::FilterDesign<float>::designIIRLowpassHighOrderEllipticMethod(15000.0f, sampleRate, 0.1f, -0.5f, -50.0f);
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> antiAlias;
    antiAlias.prepare(spec);
    antiAlias.reset();
    for (int i = 0; i < coeffsArray.size(); i++)
    {
        *antiAlias.state = *coeffsArray[i];
        antiAlias.process(juce::dsp::ProcessContextReplacing<float>(audioBlock));
        antiAlias.reset();
    }
    */
    const float shelfGain0 = 4.0f;
    float shelfGain1 = 1.0f / shelfGain0;
    *rngHighPass1.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass(sampleRate, 106.0f);
    *rngLowPass1.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate, 452.0f);
    *rngLowPass2.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass(sampleRate, 3.1f);
    *preEmphasis.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(sampleRate, 4000.0f, 0.5f, shelfGain0);
    *deEmphasis.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(sampleRate, 4000.0f, 0.5f, shelfGain1);
    *feedBackHighPass.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass(sampleRate, 22.0f);
    *feedBackLowPass.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass(sampleRate, 18000.0f);
    *feedBackDip.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, 9000.0f, 0.5f, 0.85f);
    *antiAliasFirstSection.state = juce::dsp::IIR::Coefficients<float>(s1[0], s1[1], s1[2], s1[3], s1[4], s1[5]);
    *antiAliasSecondSection.state = juce::dsp::IIR::Coefficients<float>(s2[0], s2[1], s2[2], s2[3], s2[4], s2[5]);
    *antiAliasThirdSection.state = juce::dsp::IIR::Coefficients<float>(s3[0], s3[1], s3[2], s3[3], s3[4], s3[5]);
    *antiAlias2FirstSection.state = juce::dsp::IIR::Coefficients<float>(s1[0], s1[1], s1[2], s1[3], s1[4], s1[5]);
    *antiAlias2SecondSection.state = juce::dsp::IIR::Coefficients<float>(s2[0], s2[1], s2[2], s2[3], s2[4], s2[5]);
    *antiAlias2ThirdSection.state = juce::dsp::IIR::Coefficients<float>(s3[0], s3[1], s3[2], s3[3], s3[4], s3[5]);
}

void SG323AudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SG323AudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
#if !JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

void SG323AudioProcessor::updateFilter()
{
    *inputHighPass.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass(lastSampleRate, nextHighPassValue);
    *inputLowPass.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass(lastSampleRate, nextLowPassValue);
}

void SG323AudioProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midiMessages)
{
    float inputGainValue = *apvts.getRawParameterValue("INPUT");
    float outputGainValue = *apvts.getRawParameterValue("OUTPUT");
    float lfdecayValue = *apvts.getRawParameterValue("LFDECAY");
    float hfdecayValue = *apvts.getRawParameterValue("HFDECAY");
    float mixLevel = *apvts.getRawParameterValue("MIX") * 0.01f;
    float adjustablePreDelay = *apvts.getRawParameterValue("PREDELAY");
    float adjustableDecay = *apvts.getRawParameterValue("DECAY") * 0.01f;

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());
    // This is the place where you'd normally do the guts of your plugin's
    // audio processing...
    // Make sure to reset the state if your inner loop is processing
    // the samples and the outer loop is handling the channels.
    // Alternatively, you can process the samples with the channels
    // interleaved by keeping the same state.
    auto bufferSize = buffer.getNumSamples();
    // read program selection from the UI
    int rawProgramId = static_cast<int>(*apvts.getRawParameterValue("PROGRAM"));
    int programId = sgLookup[rawProgramId];
    // prepare audio buffers
    feedbackBuffer.setSize(1, bufferSize);
    randomBuffer.setSize(1, bufferSize);
    outputBuffer.setSize(totalNumOutputChannels, bufferSize);
    // reverb clear
    if (clearButtonState)
    {
        clearButtonState = false;
        fractionalDelay.reset();
        fifoBuffer.clear(0, 0, fifoBufferSize);
        inputHighPass.reset();
        inputLowPass.reset();
        rngHighPass1.reset();
        rngLowPass2.reset();
        rngLowPass2.reset();
        preEmphasis.reset();
        deEmphasis.reset();
        feedBackHighPass.reset();
        feedBackLowPass.reset();
        feedBackDip.reset();
        antiAliasFirstSection.reset();
        antiAliasSecondSection.reset();
        antiAliasThirdSection.reset();
    }
    // set up dsp elements
    juce::dsp::AudioBlock<float> monoBlock(monoBuffer);
    juce::dsp::AudioBlock<float> randomBlock(randomBuffer);
    juce::dsp::AudioBlock<float> outputBlock(outputBuffer);
    // update filters
    highPassSmooth.setTargetValue(lfdecayValue);
    nextHighPassValue = highPassSmooth.getNextValue();
    lowPassSmooth.setTargetValue(hfdecayValue);
    nextLowPassValue = lowPassSmooth.getNextValue();
    updateFilter();
    // clear buffers
    for (auto i = 0; i < totalNumInputChannels; ++i)
        monoBuffer.clear(i, 0, bufferSize);
    randomBuffer.clear(0, 0, bufferSize);
    feedbackBuffer.clear(0, 0, bufferSize);
    for (auto i = 0; i < totalNumOutputChannels; ++i)
        outputBuffer.clear(i, 0, bufferSize);
    // add input channels to monoBuffer
    monoBuffer.copyFrom(0, 0, buffer, 0, 0, bufferSize);
    if (totalNumInputChannels > 1)
    {
        for (auto i = 1; i < totalNumInputChannels; ++i)
        {
            monoBuffer.addFrom(0, 0, buffer, i, 0, bufferSize);
        }
        float summingGain = 1.0f / static_cast<float>(totalNumInputChannels);
        gainModule.setGainLinear(summingGain);
        gainModule.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    }
    float summingGain = 1 / totalNumInputChannels;
    gainModule.setGainLinear(summingGain);
    gainModule.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    // apply input gain
    inputGainSmooth.setTargetValue(inputGainValue);
    float nextInputGainValue = inputGainSmooth.getNextValue();
    gainModule.setGainDecibels(nextInputGainValue);
    gainModule.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    // copy & filter random Sample buffer
    randomBuffer.clear(0, 0, bufferSize);
    randomBuffer.copyFrom(0, 0, monoBuffer, 0, 0, bufferSize);
    gainModule.setGainLinear(2.45f);
    gainModule.process(juce::dsp::ProcessContextReplacing<float>(randomBlock));
    rngLowPass1.process(juce::dsp::ProcessContextReplacing<float>(randomBlock));
    rngHighPass1.process(juce::dsp::ProcessContextReplacing<float>(randomBlock));
    for (int i = 0; i < bufferSize; ++i)
    {
        float sample = randomBuffer.getSample(0, i);
        sample = abs(sample);
        randomBuffer.setSample(0, i, sample);
    }
    rngLowPass2.process(juce::dsp::ProcessContextReplacing<float>(randomBlock));
    // compensate gain
    gainModule.setGainLinear(1.5f);
    gainModule.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    // read peak level
    summedPeakLevel.skip(bufferSize);
    float magnitude = Decibels::gainToDecibels(monoBuffer.getMagnitude(0, bufferSize));
    if (magnitude < summedPeakLevel.getCurrentValue())
    {
        summedPeakLevel.setTargetValue(magnitude);
    }
    else
    {
        summedPeakLevel.setCurrentAndTargetValue(magnitude);
    }
    // pre-process input buffer
    preEmphasis.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    // sum input buffer & feedback buffer together
    abstractFifo.prepareToRead(bufferSize, start1, size1, start2, size2);
    if (size1 > 0)
    {
        monoBuffer.addFrom(0, 0, fifoBuffer, 0, start1, size1);
    }
    if (size2 > 0)
    {
        monoBuffer.addFrom(0, size1, fifoBuffer, 0, start2, size2);
    }
    abstractFifo.finishedRead(size1 + size2);
    // apply input filters
    inputHighPass.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    inputLowPass.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    // apply anti-aliasing filter
    antiAliasFirstSection.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    antiAliasSecondSection.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    antiAliasThirdSection.process(juce::dsp::ProcessContextReplacing<float>(monoBlock));
    // round samples to 16bit values
    bool vintageButtonState = *apvts.getRawParameterValue("VINTAGE");
    if (vintageButtonState == true)
    {
        for (int i = 0; i < bufferSize; ++i)
        {
            float sample = monoBuffer.getSample(0, i);
            sample = roundBits(sample);
            monoBuffer.setSample(0, i, sample);
        }
    }
    // generate white noise
    float noiseLevel = 0.00024f;
    float noiseLevelHalf = 0.00012f;
    bool noiseButtonState = *apvts.getRawParameterValue("NOISE");
    if (noiseButtonState == true)
    {
        for (int i = 0; i < bufferSize; ++i)
        {
            float sample = monoBuffer.getSample(0, i);
            sample += (random.nextFloat() * noiseLevel) - noiseLevelHalf;
            monoBuffer.setSample(0, i, sample);
        }
    }
    // calculate & process the delay taps
    auto *data = monoBuffer.getReadPointer(0);
    for (int i = 0; i < bufferSize; i++)
    {
        fractionalDelay.pushSample(0, data[i]);
        // calculate base address factors
        unsigned int gainBaseAddr = ((decayTime & 0x7) << 5) | (programId << 8) | ((decayTime & 0x8) << 9);
        unsigned int delayBaseAddr = ((preDelay & 0x7) << 6) | ((programId & 0x7) << 9) | ((preDelay & 0x8) << 9) | ((programId & 0x8) << 10);
        // calculate write tap (=test tap)
        int rowInput = nROW;
        int columnInput = nCOLUMN;
        long writePosition = static_cast<int>(calculateAddress(rowInput, columnInput));
        // calculate feedback taps
        unsigned int delayModAddress = delayModBaseAddr + 7;
        unsigned int delayAddress = delayBaseAddr + 16;
        unsigned int gainModContAddress = gainModContBaseAddr + 8;
        unsigned int gainAddress = gainBaseAddr + 8;
        float feedbackDelayGainMult = 0.305f;
        float feedbackOutputSample{};
        float feedbackDelayTime{};
        float feedbackDelayGain{};
        //
        predelaySmooth.setTargetValue(adjustablePreDelay);
        float nextPreDelayValue = predelaySmooth.getNextValue();
        int preDelayOffset = rawProgramId * 9;
        unsigned int modRateCount = rateLevel | (programId << 4);
        moddis = static_cast<bool>((modRateCountData[modRateCount] & 0x10) >> 4);
        //
        for (int d = 0; d < 15; d++)
        {
            rowInput = delayModData[delayModAddress + d] + nROW;
            if (moddis)
            {
                rowInput = nROW;
            }
            columnInput = delayData[delayAddress + d * 2] + nCOLUMN;
            delayTaps[1 + d] = calculateAddress(rowInput, columnInput);
            unsigned int gainModContOut = gainModControlData[gainModContAddress + d] & 0x7;
            unsigned int nGainModEnable = (gainModControlData[gainModContAddress + d] & 0x8) >> 3;
            unsigned int gainModAddress = gainModContOut | gainModBaseAddr;
            unsigned int gainModOut = gainModData[gainModAddress];
            unsigned int gainOut = (gainData[gainAddress + d] << 1) & 0xff;
            if (moddis)
            {
                nGainModEnable = 1;
            }
            if (gainModOut < gainOut && nGainModEnable == 0)
            {
                gainCeiling[1 + d] = gainModOut;
            }
            else
            {
                gainCeiling[1 + d] = gainOut;
            }
            unsigned int nGSN = gainData[gainAddress + d] >> 7;
            float feedbackGain{};
            if (nGSN == 0)
            {
                feedbackGain = gainCeiling[1 + d] * -0.00392156f; // = 1/255
            }
            else
            {
                feedbackGain = gainCeiling[1 + d] * 0.00392156f; // = 1/255
            }
            long readPosition = delayTaps[1 + d];
            int writeIndex = writeAddressArray[writePosition];
            int readIndex = writeAddressArray[readPosition];
            feedbackDelayTime = static_cast<float>(writeIndex - readIndex);
            if (feedbackDelayTime < 1)
            {
                feedbackDelayTime += 65536;
            }
            decaySmooth.setTargetValue(adjustableDecay);
            float nextDecayValue = decaySmooth.getNextValue();
            feedbackDelayTime *= 0.00003125f;
            feedbackDelayTime += (preDelayMod[preDelayOffset] * 0.01f * nextPreDelayValue);
            feedbackDelayGain = feedbackGain * (feedbackDelayGainMult * nextDecayValue);
            feedbackOutputSample += fractionalDelay.popSample(0, feedbackDelayTime * lastSampleRate, false) * feedbackDelayGain;
        }
        delayModAddress = delayBaseAddr + 45;
        delayAddress = delayBaseAddr + 46;
        gainAddress = gainBaseAddr + 23;
        for (int d = 0; d < 8; d++)
        {
            rowInput = delayData[delayModAddress + d * 2] + nROW;
            columnInput = delayData[delayAddress + d * 2] + nCOLUMN;
            delayTaps[16 + d] = calculateAddress(rowInput, columnInput);

            gainCeiling[16 + d] = (gainData[gainAddress + d] << 1) & 0xff;
            unsigned int nGSN = gainData[gainAddress + d] >> 7;
            if (nGSN == 0)
            {
                outputGainArray[d] = gainCeiling[16 + d] * -0.00392156f; // = 1/255
            }
            else
            {
                outputGainArray[d] = gainCeiling[16 + d] * 0.00392156f; // = 1/255
            }
            long readPosition = delayTaps[16 + d];
            int writeIndex = writeAddressArray[writePosition];
            int readIndex = writeAddressArray[readPosition];
            feedbackDelayTime = static_cast<float>(writeIndex - readIndex);
            if (feedbackDelayTime < 1)
            {
                feedbackDelayTime += 65536;
            }
            outputDelayArray[d] = feedbackDelayTime * 0.00003125f + (preDelayMod[preDelayOffset + 1 + d] * 0.01f * nextPreDelayValue);
        }
        feedbackBuffer.setSample(0, i, feedbackOutputSample);
        // process random sample
        float randomSample = randomBuffer.getSample(0, i);
        if (randomSample < 0)
        {
            randomSample *= -1.0f;
        }
        // scale randomSample by a certain amount
        float randomSampleMult = 8.0f;
        randomSample *= randomSampleMult;
        // calculate rateLVL value
        rateLevel = rngsus(randomSample);
        // mod rate counter
        modClockOut += 1;
        if (modClockOut == modRateCeiling)
        {
            modClockOut = static_cast<int>((modRateCountData[modRateCount] & 0xf) * modScale);
        }
        unsigned int modCarry = modClockOut + 1;
        if (modCarry >= modRateCeiling)
        {
            MCCK = 1;
        }
        else
        {
            MCCK = 0;
        }
        nROW = countWriteAddress(writeAddress) & 0xff;
        nCOLUMN = countWriteAddress(writeAddress) >> 8;
        writeAddress = countWriteAddress(writeAddress);
        if (MCCK == 1)
        {
            modCount += 1;
            if (modCount > 8191)
            {
                modCount = 0;
            }
            gainModContBaseAddr = (modCount & 0x1fc0) >> 1;
            gainModBaseAddr = (modCount & 0x1ff) << 3;
            delayModBaseAddr = (modCount & 0x1fc0) >> 1;
        }
        // calculate output taps
        float outputDelayGainMult = 0.5f;
        float leftOutputSample{};
        float rightOutputSample{};
        float outputDelayTime{};
        float outputDelayGain{};
        // left output taps
        for (int d = 0; d < 4; d++)
        {
            outputDelayTime = outputDelayArray[d];
            outputDelayGain = outputGainArray[d] * outputDelayGainMult;
            leftOutputSample += fractionalDelay.popSample(0, outputDelayTime * lastSampleRate, false) * outputDelayGain;
        }
        // right output taps
        for (int d = 4; d < 7; d++)
        {
            outputDelayTime = outputDelayArray[d];
            outputDelayGain = outputGainArray[d] * outputDelayGainMult;
            rightOutputSample += fractionalDelay.popSample(0, outputDelayTime * lastSampleRate, false) * outputDelayGain;
        }
        outputDelayTime = outputDelayArray[7];
        outputDelayGain = outputGainArray[7] * outputDelayGainMult;
        rightOutputSample += fractionalDelay.popSample(0, outputDelayTime * lastSampleRate, true) * outputDelayGain;
        // add left channel to outputBuffer
        int channel = 0;
        outputBuffer.setSample(channel, i, leftOutputSample);
        // add right channel to outputBuffer when running in stereo
        if (totalNumOutputChannels >= 2)
        {
            channel = 1;
            outputBuffer.setSample(channel, i, rightOutputSample);
        }
    }
    // pre-process feedback buffer
    if (vintageButtonState == true)
    {
        for (int i = 0; i < bufferSize; ++i)
        {
            float sample = feedbackBuffer.getSample(0, i);
            sample = roundBits(sample);
            feedbackBuffer.setSample(0, i, sample);
        }
    }
    juce::dsp::AudioBlock<float> feedbackBlock(feedbackBuffer);
    feedBackHighPass.process(juce::dsp::ProcessContextReplacing<float>(feedbackBlock));
    feedBackLowPass.process(juce::dsp::ProcessContextReplacing<float>(feedbackBlock));
    feedBackDip.process(juce::dsp::ProcessContextReplacing<float>(feedbackBlock));
    // write feedbackbuffer to fifo
    abstractFifo.prepareToWrite(bufferSize, start1, size1, start2, size2);
    if (size1 > 0)
    {
        fifoBuffer.copyFrom(0, start1, feedbackBuffer, 0, 0, size1);
    }
    if (size2 > 0)
    {
        fifoBuffer.copyFrom(0, start2, feedbackBuffer, 0, size1, size2);
    }
    abstractFifo.finishedWrite(size1 + size2);
    // process output taps
    if (vintageButtonState == true)
    {
        int channel = 0;
        for (int i = 0; i < bufferSize; ++i)
        {
            float sample = outputBuffer.getSample(channel, i);
            sample = roundBits(sample);
            outputBuffer.setSample(channel, i, sample);
        }
        if (totalNumOutputChannels >= 2)
        {
            channel = 1;
            for (int i = 0; i < bufferSize; ++i)
            {
                float sample = outputBuffer.getSample(channel, i);
                sample = roundBits(sample);
                outputBuffer.setSample(channel, i, sample);
            }
        }
    }
    // apply anti-aliasing filter
    antiAlias2FirstSection.process(juce::dsp::ProcessContextReplacing<float>(outputBlock));
    antiAlias2SecondSection.process(juce::dsp::ProcessContextReplacing<float>(outputBlock));
    antiAlias2ThirdSection.process(juce::dsp::ProcessContextReplacing<float>(outputBlock));
    // apply de-emphasis filter on output taps
    deEmphasis.process(juce::dsp::ProcessContextReplacing<float>(outputBlock));
    // copy dry signal & output buffer to main buffer
    mixSmooth.setTargetValue(mixLevel);
    float wetLevel = mixSmooth.getNextValue();
    float dryLevel = 1.0f - wetLevel;
    juce::dsp::AudioBlock<float> audioBlock(buffer);
    gainModule.setGainLinear(dryLevel);
    gainModule.process(juce::dsp::ProcessContextReplacing<float>(audioBlock));
    gainModule.setGainLinear(wetLevel);
    gainModule.process(juce::dsp::ProcessContextReplacing<float>(outputBlock));
    outputGainSmooth.setTargetValue(outputGainValue);
    float nextOutputGainValue = outputGainSmooth.getNextValue();
    gainModule.setGainDecibels(nextOutputGainValue + 1.0f);
    gainModule.process(juce::dsp::ProcessContextReplacing<float>(outputBlock));
    for (int channel = 0; channel < totalNumOutputChannels; ++channel)
    {
        buffer.addFrom(channel, 0, outputBuffer, channel, 0, bufferSize);
    }
}

//==============================================================================
bool SG323AudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor *SG323AudioProcessor::createEditor()
{
    return new SG323AudioProcessorEditor(*this);
}

//==============================================================================
void SG323AudioProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    #ifndef IS_DEMO
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
    #endif
}

void SG323AudioProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    #ifndef IS_DEMO
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    #endif
}

float SG323AudioProcessor::getPeakValue() const
{
    return summedPeakLevel.getCurrentValue();
}
float SG323AudioProcessor::getRateLevelValue() const
{
    return static_cast<float>(rateLevel);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new SG323AudioProcessor();
}

juce::AudioProcessorValueTreeState::ParameterLayout SG323AudioProcessor::createParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    parameters.push_back(std::make_unique<juce::AudioParameterChoice>("PROGRAM", "Program",
                                                                      juce::StringArray("Plate 1", "Plate 2", "Chamber", "Small Hall", "Hall", "Large Hall", "Cathedral", "Canyon", "Reverb 9", "Reverb A", "Reverb B", "Delay C", "Delay D", "Delay E", "Delay F", "Reverb 0"), 3));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("PREDELAY", "Pre Delay", 0.0f, 100.0f, 0.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("DECAY", "Decay", 0.0f, 100.0f, 70.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("MIX", "Mix", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("LFDECAY", "Low Frequency Decay", 20.0f, 480.0f, 20.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("HFDECAY", "High Frequency Decay", 3000.0f, 16000.0f, 16000.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("INPUT", "Input Gain", -12.0f, 12.0f, 0.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("OUTPUT", "Output Gain", -12.0f, 12.0f, 0.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterBool>("VINTAGE", "Vintage", true));
    parameters.push_back(std::make_unique<juce::AudioParameterBool>("NOISE", "Noise", true));
#ifndef DEVBUILD
#else
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>("DEBUG", "Debug", -1.0f, 1.0f, 0.0f));
#endif
    return {parameters.begin(), parameters.end()};
}