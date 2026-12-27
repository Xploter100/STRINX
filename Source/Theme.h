#pragma once
#include <JuceHeader.h>

// Colores del tema oscuro (por defecto) y claro. El verde es el acento del diseno de referencia.
struct Theme
{
    bool dark = true;
    juce::Colour bg()        const { return dark ? juce::Colour (0xff060807) : juce::Colour (0xffe9e9e4); }
    juce::Colour glow()      const { return dark ? juce::Colour (0xff17512c) : juce::Colour (0xffbfd8c4); }
    juce::Colour text()      const { return dark ? juce::Colour (0xfff2f2ee) : juce::Colour (0xff17191a); }
    juce::Colour textDim()   const { return dark ? juce::Colour (0xff9aa39d) : juce::Colour (0xff5b625e); }
    juce::Colour accent()    const { return juce::Colour (0xff2f8f4a); }
    juce::Colour accentDk()  const { return dark ? juce::Colour (0xff25683a) : juce::Colour (0xff2a7d42); }
    juce::Colour accentHi()  const { return juce::Colour (0xff4fd278); }
    juce::Colour barFill()   const { return dark ? juce::Colour (0xffe4e6e2) : juce::Colour (0xff2c302d); }
    juce::Colour panel()     const { return dark ? juce::Colour (0xff101411) : juce::Colour (0xffd8dad4); }
    juce::Colour line()      const { return dark ? juce::Colour (0x33ffffff) : juce::Colour (0x33000000); }
    juce::Colour keyWhite()  const { return dark ? juce::Colour (0xfff4f4f0) : juce::Colour (0xfffbfbf8); }
    juce::Colour keyBlack()  const { return dark ? juce::Colour (0xff0b0d0c) : juce::Colour (0xff24272a); }
};
