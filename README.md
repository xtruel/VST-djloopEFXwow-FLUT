# Cassette404 - Lo-Fi VST Plugin

A vintage-inspired lo-fi audio effect plugin that emulates the warm, nostalgic sound of cassette tapes.

![Cassette404 Plugin](https://github.com/xtruel/VST-djloopEFXwow-FLUT/raw/main/screenshot.png)

## Features

- **Drive**: Add warmth and saturation to your audio
- **Head Bump**: Simulate tape head resonance effects  
- **Wow Depth**: Control the depth of wow flutter effects
- **Wow Rate**: Adjust the rate of wow flutter modulation
- **Flutter Depth**: Control tape flutter intensity
- **Flutter Rate**: Adjust flutter modulation speed
- **Mix**: Blend between dry and processed signal
- **Hiss**: Add authentic tape hiss noise
- **Scatter Controls**: Advanced modulation options

## Visual Design

The plugin features a retro cassette tape interface with:
- Bright red vintage-style panel
- Realistic cassette window with animated spools
- Dark, professional knobs with pink indicators
- Compact 600x350 pixel interface

## Building

### Prerequisites
- CMake 3.15 or higher
- Visual Studio 2019/2022 (Windows)
- JUCE Framework (included as submodule)

### Build Instructions

1. Clone the repository:
```bash
git clone https://github.com/xtruel/VST-djloopEFXwow-FLUT.git
cd VST-djloopEFXwow-FLUT
```

2. Initialize submodules:
```bash
git submodule update --init --recursive
```

3. Create build directory and configure:
```bash
mkdir build
cd build
cmake ..
```

4. Build the project:
```bash
cmake --build . --config Release
```

### Output Files

After building, you'll find:
- **VST3 Plugin**: `build/Cassette404_artefacts/Release/VST3/Cassette404.vst3`
- **Standalone App**: `build/Cassette404_artefacts/Release/Standalone/Cassette404.exe`

## Installation

### VST3 Plugin
Copy the `Cassette404.vst3` folder to your VST3 plugins directory:
- Windows: `C:\Program Files\Common Files\VST3\`
- macOS: `/Library/Audio/Plug-Ins/VST3/`

## Usage

1. Load the plugin in your DAW
2. Adjust the Drive and Head Bump for basic tape saturation
3. Use Wow and Flutter controls to add vintage tape modulation
4. Mix in some Hiss for authentic tape noise
5. Use the Mix control to blend with your original signal

## Technical Details

- **Format**: VST3
- **Sample Rates**: 44.1kHz - 192kHz
- **Bit Depth**: 32-bit floating point
- **Latency**: Zero latency processing
- **Parameters**: 8 main controls + scatter options

## License

This project is licensed under the GPL-3.0 License - see the LICENSE file for details.

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

## Support

If you encounter any issues or have questions, please open an issue on GitHub.

---

*Cassette404 - Bringing vintage tape warmth to your digital audio workflow.*