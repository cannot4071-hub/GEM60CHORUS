# VST2 headers for JUCE

`pluginterfaces/vst2.x/` contains **Steinberg-layout** headers (`aeffect.h`,
`aeffectx.h`) so JUCE 7 can build the VST2 wrapper on Windows / Linux / macOS.

These are **not** the proprietary Steinberg VST2 SDK. They only define the
public binary interface JUCE needs.

For an independent clean-room VST 2.x description (different API names), see:

  `third_party/xaymar-vst2sdk/`  — [Xaymar/vst2sdk](https://github.com/Xaymar/vst2sdk) (BSD-3-Clause)

**Trademark note:** shipping a `.dll` that hosts load as VST2 does not grant
rights to use the “VST” name/logo in marketing without a Steinberg agreement.
