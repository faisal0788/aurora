// The hangar owns update actions. No download, dialog or restart is forced on a match.
void updatePanel() {
    using State = updates::State;
    const auto &info = updater.view();
    const auto state = info.state;
    const bool offer = state == State::Available, ready = state == State::Ready;
    const bool checking = state == State::Checking, downloading = state == State::Downloading;
    const bool busy = state == State::Installing || state == State::Restart;
    if (!updateOpen) {
        string label = offer         ? "Update available"
                       : ready       ? "Install update"
                       : downloading ? "Downloading update"
                                     : "Updates";
        commandKey(w - 239, 30, 200, 39, label, UpdateMenu, 0, offer || ready ? GoldKey : SteelKey);
        return;
    }
    buttons.clear();
    ui.rect(0, 0, w, h, Color(0x010a1c, .8f));
    const float l = w / 2 - 323, t = h / 2 - 201;
    commandPanel(l, t, 646, 402);
    text("TIDELINE    /    UPDATES", l + 29, t + 26, 14, 0x79ddff, true);
    text(string("Installed  ") + updates::version, l + 616, t + 26, 14, Dim, true, 2);
    string title = "Game updates";
    string line = "Check GitHub for the latest Tideline release.";
    if (checking)
        title = "Checking for updates…";
    if (state == State::Current)
        title = "You're up to date";
    if (state == State::Failed) {
        title = "Update unavailable";
        line = info.error;
    }
    if (state == State::Current)
        line = "You have the latest published version of Tideline.";
    if (offer)
        title = "Tideline " + info.release.number;
    if (downloading)
        title = "Downloading " + info.release.number;
    if (ready)
        title = "Ready to install";
    if (busy)
        title = "Installing update…";
    ui.text(title, l + 28, t + 56, 29, Light, true, 0, 584);
    if (offer || ready || downloading || busy) {
        for (int i = 0; i < 3; ++i) {
            ui.rect(l + 31, t + 118 + 27 * i, 5, 5, Teal);
            ui.text(info.release.notes[i], l + 49, t + 109 + 27 * i, 16, Light, false, 0, 559);
        }
        auto total = info.release.bytes;
        auto done = updater.progress();
        if (downloading || ready || busy) {
            ui.rect(l + 30, t + 200, 586, 6, Edge);
            ui.rect(l + 30, t + 200, 586 * float(done) / std::max<uint64_t>(1, total), 6, Teal);
        }
        string details;
        if (updater.package() == updates::Unmanaged)
            details = "Install the official package in a writable folder to use in-game updates.";
        else if (busy)
            details = "Tideline will restart automatically. Please keep the game open.";
        else if (ready)
            details = "Package verified. Restart to finish installing the update.";
        else if (downloading)
            details = done == total ? "Verifying package…"
                                    : to_string(done / 1000000) + " of " + to_string(total / 1000000) + " MB";
        else
            details =
                string(updates::names[updater.package()]) + "    /    " + to_string(total / 1000000) + " MB";
        ui.text(details, l + 30, t + 217, 15, Teal, true, 0, 584);
    } else {
        ui.text(line, l + 30, t + 119, 17, state == State::Failed ? Gold : Light, false, 0, 581);
        text("Downloads and installation always require your approval.", l + 30, t + 171, 15, Dim);
        text("You can keep playing offline.", l + 30, t + 200, 15, Dim);
    }
    ramp(l + 28, t + 257, 590, 1, Edge, 0x4381ab, true);
    if (busy)
        return;
    text("Check automatically at startup", l + 30, t + 277, 16, Light, true);
    commandKey(l + 513, t + 270, 102, 36, autoUpdates ? "On" : "Off", UpdateToggle, 0,
               autoUpdates ? BlueKey : SteelKey);
    commandKey(l + 30, t + 333, 133, 43, offer || ready ? "Later" : "Close", UpdateClose);
    if (checking || downloading)
        commandKey(l + 410, t + 333, 205, 43, "Cancel", UpdateCancel);
    else {
        commandKey(l + 174, t + 333, 222, 43, "GitHub releases", UpdateWeb);
        if (offer && updater.package() != updates::Unmanaged)
            commandKey(l + 410, t + 333, 205, 43, "Download update", UpdateDownload, 0, GoldKey);
        else if (ready)
            commandKey(l + 410, t + 333, 205, 43, "Install & restart", UpdateInstall, 0, GoldKey);
        else
            commandKey(l + 410, t + 333, 205, 43, "Check now", UpdateCheck, 0, BlueKey);
    }
}
