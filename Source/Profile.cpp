#include "Profile.h"

juce::File Profile::file()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("TapeLab").getChildFile ("STRINX").getChildFile ("profile.xml");
}

void Profile::load()
{
    lang = juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("es") ? 1 : 0;      // idioma por defecto: el del sistema
    const auto f = file();
    if (! f.existsAsFile()) return;
    if (auto xml = juce::XmlDocument::parse (f))
        if (xml->hasTagName ("STRINX_PROFILE"))
        {
            done = xml->getBoolAttribute ("done", false);
            name = xml->getStringAttribute ("name");
            lang = juce::jlimit (0, 1, xml->getIntAttribute ("lang", lang));
            dark = xml->getBoolAttribute ("dark", true);
            scale = juce::jlimit (0.5f, 4.f, (float) xml->getDoubleAttribute ("scale", 1.0));
            lastVersion = xml->getStringAttribute ("lastVersion");
            extraFolders.clear();
            for (auto* e : xml->getChildWithTagNameIterator ("Folder")) extraFolders.add (e->getAllSubText());
        }
}

void Profile::save() const
{
    juce::XmlElement xml ("STRINX_PROFILE");
    xml.setAttribute ("done", done);
    xml.setAttribute ("name", name);
    xml.setAttribute ("lang", lang);
    xml.setAttribute ("dark", dark);
    xml.setAttribute ("scale", (double) scale);
    xml.setAttribute ("lastVersion", lastVersion);
    for (auto& fo : extraFolders) xml.createNewChildElement ("Folder")->addTextElement (fo);
    const auto f = file();
    f.getParentDirectory().createDirectory();
    xml.writeTo (f);
}
