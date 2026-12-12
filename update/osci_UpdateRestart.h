#pragma once

namespace osci {

// What an update says and offers once installed, by what the product is:
// one with plugins (osci-render, sosci) may be running inside a host, one
// without (osci-motion) is only ever the app.
struct UpdateRestart final {
    // Whether this build also makes plugins, not just the app.
    static constexpr bool productHasPlugins() {
#if (defined(JucePlugin_Build_VST3) && JucePlugin_Build_VST3) || (defined(JucePlugin_Build_AU) && JucePlugin_Build_AU) \
    || (defined(JucePlugin_Build_LV2) && JucePlugin_Build_LV2) || (defined(JucePlugin_Build_AAX) && JucePlugin_Build_AAX) \
    || (defined(JucePlugin_Build_VST) && JucePlugin_Build_VST) || (defined(JucePlugin_Build_CLAP) && JucePlugin_Build_CLAP)
        return true;
#else
        return false;
#endif
    }

    // Whether "Restart now" can start `executable`, just installed: on
    // Linux, where the update installs while the app runs, and only in the
    // app itself (a plugin can't restart its host).
    static bool available(const juce::File& executable);

    // Starts `executable` once this app has quit, then asks it to quit, as
    // its own Quit does (its state is saved first). False, and nothing
    // done, when it can't.
    static bool restart(const juce::File& executable);

    // Starts `executable` from a detached helper once process `pid` has
    // exited (or given up after `timeoutSeconds`). Linux only.
    static bool launchAfterExit(const juce::File& executable, int pid, int timeoutSeconds = 60);

    // What to restart to use an installed update: "Restart" when this app
    // can do it itself, else the plugin's host or `productName`.
    static juce::String restartWhat(const juce::String& productName, bool canRestart, bool runningAsPlugin);

    // The line under "Update installed", for `productName` at `version`.
    static juce::String installedDetail(const juce::String& productName, const juce::String& version, bool canRestart, bool runningAsPlugin);

private:
    UpdateRestart() = delete;
};

} // namespace osci
