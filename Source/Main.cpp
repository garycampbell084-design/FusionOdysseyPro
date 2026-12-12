#include <JuceHeader.h>
#include "FusionMainInterface.h"

class FusionDAWApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override
    {
        return "FusionOdysseyPro";
    }

    const juce::String getApplicationVersion() override
    {
        return "1.0.0";
    }

    void initialise(const juce::String&) override
    {
        mainWindow = std::make_unique<MainWindow>(
            getApplicationName()
        );
    }

    void shutdown() override
    {
        mainWindow = nullptr;
    }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow(juce::String name)
            : DocumentWindow(
                name,
                juce::Colours::black,
                DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);

            // Completion Item 1: FusionMainInterface is the
            // root window. It owns the single FusionSession;
            // MainComponent was retired in the same step.
            setContentOwned(
                new FusionMainInterface(),
                true
            );

            setResizable(true, true);

            // Fit the window to the actual screen (Gary's display is
            // 1280x720 - a fixed 1400x850 window runs off the edges and
            // hides the controls). Clamp to the usable area, then centre.
            auto userArea = juce::Desktop::getInstance()
                                .getDisplays()
                                .getPrimaryDisplay()->userArea;
            centreWithSize(juce::jmin(1400, userArea.getWidth() - 32),
                           juce::jmin(850, userArea.getHeight() - 32));
            setVisible(true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()
                ->systemRequestedQuit();
        }
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION(FusionDAWApplication)
