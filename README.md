# SG-323
## Ursa Major Stargate 323 & Stargate 626 Emulation

This plugin is an authentic emulation of my Ursa Major Stargate 323 Reverb. It is based on over four years of work, which included a detailed analysis of the original circuit logic and filters, as well as eprom data.  
The commercial release is available on my store: https://store.greyboxaudio.com/products/sg-323-reverb  

This personal project is in no way affiliated or associated with Ursa Major Inc / Christopher Moore / Seven Woods Audio Inc / AKG.  
VST® is a registered trademark of Steinberg Media Technologies GmbH.

## Build It Yourself!
You can build the VST3, CLAP, AU & LV2 releases yourself!  
*AAX requires digital signing from PACE as well as Apple & Microsoft and can not be loaded into Pro Tools. If Pro Tools is your main DAW  you can use a third party plugin wrapper like the free [Waves StudioVerse Audio Effects](https://www.waves.com/plugins/studioverse-audio-effects) to load the VST3.*  

### Windows 11
#### Prerequisites
Download and install Git for Windows. You can leave all the settings at default. https://git-scm.com/downloads/win  
Download and install CMake. Make sure to check the "Add CMake to the PATH environment variable" during installation. https://cmake.org/download/#latest  
Download and install the Build Tools for Visual Studio 2026. Go to https://visualstudio.microsoft.com/downloads/, scroll to the 'All Downloads' section and expand the 'Tools for Visual Studio' section. After downloading and starting the Visual Studio Installer you need to select the 'Desktop development with C++' workload.
#### Build it (Intel/AMD)
Open a new Developer Command Prompt for Visual Studio  
```
git clone --recurse-submodules https://github.com/greyboxaudio/SG-323.git
cd .\SG-323\
cmake -B build
cmake --build build --target ALL_BUILD --config Release
```
The compiled plugins will be created in `.\build\SG323_artefacts\Release\`
#### Build it (Qualcomm Snapdragon/Nvidia N1X)
Open a new Developer Command Prompt for Visual Studio    
```pwsh
git clone --recurse-submodules https://github.com/greyboxaudio/SG-323.git
cd .\SG-323\  
cmake --preset arm64-x
cmake --build .\out\build\arm64-x\ --config Release 
cmake --preset arm64ec-x  
cmake --build .\out\build\arm64ec-x\ --config Release   
```
The compiled plugins will be created in `.\out\build\arm64ec-x\SG323_artefacts\Release\`
### macOS 27
#### Prerequisites
Download and install CMake https://cmake.org/download/#latest  
Open a terminal and install the Xcode command line tools: `xcode-select --install`
#### Build it
Open a new terminal and run the following commands  
```zsh
git clone --recurse-submodules https://github.com/greyboxaudio/SG-323.git
cd SG-323/
PATH="/Applications/CMake.app/Contents/bin":"$PATH"
cmake -B build -G Xcode -D CMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --target ALL_BUILD --config Release
```
The compiled plugins will be created in `build/SG323_artefacts/Release/`
### Linux
#### Prerequisites
Open a terminal and install basic development tools as well as dependencies for JUCE.  
```bash
# Ubuntu/Debian/Linux Mint/PopOS
sudo apt update
sudo apt install libasound2-dev libjack-jackd2-dev \
    ladspa-sdk \
    libcurl4-openssl-dev  \
    libfreetype-dev libfontconfig1-dev \
    libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libxi-dev \
    libwebkit2gtk-4.1-dev \
    libegl-dev \
    libglu1-mesa-dev mesa-common-dev
# Arch/Bazzite/SteamOS
sudo pacman -S base-devel
```
(You can find more information about the JUCE dependencies on linux here: https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md)
#### Build it
Open a new terminal and run the following commands  
```bash
git clone --recurse-submodules https://github.com/greyboxaudio/SG-323.git
cd SG-323/
cmake -B build
cmake --build build --target all --config Release
```
The compiled plugins will be created in `build/SG323_artefacts/Release/`
## Special thanks
Dr. Albert Gräf and his team at the Computer Music Research Group https://www.musikwissenschaft.uni-mainz.de/musikinformatik/  
Joshua Krosenbrink https://www.electroacousticlabs.com/en/home/  
Xenakios https://xenakios.wordpress.com/  
William Light https://github.com/wrl  
Florian Mrugalla https://github.com/Mrugalla  
Joshua Hodge and the whole Audio Programmer Community https://www.theaudioprogrammer.com/  