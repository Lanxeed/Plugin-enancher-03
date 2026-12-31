#include "PluginEditor.h"
#include "PluginProcessor.h"

namespace
{
bool writePng(const juce::Image& image, const juce::File& file)
{
    file.deleteFile();
    juce::FileOutputStream stream(file);
    if (! stream.openedOk())
        return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream(image, stream);
}

void pumpUi(int millis)
{
    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
        mm->runDispatchLoopUntil(millis);
}
}

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const juce::File outDir = argc > 1 ? juce::File(juce::String(argv[1]))
                                       : juce::File::getCurrentWorkingDirectory();
    outDir.createDirectory();

    DistraxProcessor processor;
    processor.setPlayConfigDetails(2, 2, 48000.0, 512);
    processor.prepareToPlay(48000.0, 512);

    std::unique_ptr<juce::AudioProcessorEditor> editorBase(processor.createEditor());
    auto* editor = dynamic_cast<DistraxEditor*>(editorBase.get());
    if (editor == nullptr)
        return 2;

    editor->setVisible(true);
    editor->addToDesktop(juce::ComponentPeer::windowIsTemporary);
    editor->toFront(true);
    pumpUi(120);

    const auto simple = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
    if (! writePng(simple, outDir.getChildFile("distrax03-ui-simple.png")))
        return 3;

    editor->showAdvancedPanel(true);
    pumpUi(120);

    const auto advanced = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
    if (! writePng(advanced, outDir.getChildFile("distrax03-ui-advanced.png")))
        return 4;

    editor->removeFromDesktop();
    return 0;
}
