// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/ProjectLibrary.h"
#include "desktop/MainWindow.h"
#include "desktop/ProjectLauncher.h"
#include <QApplication>
#include <QIcon>
#include <memory>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
#ifdef FOLIMERE_DEVTOOLS
#include "Inspector.h"
#endif

int main(int argc, char **argv)
{
#ifdef Q_OS_WIN
    SetDllDirectoryW(L"");
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName("Folimere");
    QApplication::setApplicationVersion(FOLIMERE_VERSION);
    QApplication::setOrganizationName("Cinderluna");
    QApplication::setStyle("Fusion");
    QApplication::setWindowIcon(QIcon(":/brand/folimere-icon.svg"));
    auto arguments = app.arguments();
    const bool devtools = arguments.removeAll("--devtools") > 0;
#ifdef FOLIMERE_DEVTOOLS
#ifdef FOLIMERE_DEVTOOLS_AUTOSTART
    const bool enableDevtools = true;
    Q_UNUSED(devtools);
#else
    const bool enableDevtools = devtools || qEnvironmentVariableIntValue("FOLIMERE_DEVTOOLS") == 1;
#endif
    if (enableDevtools)
        qtinspector::Inspector::install();
#else
    Q_UNUSED(devtools);
#endif
    app.setQuitOnLastWindowClosed(false);
    std::unique_ptr<folimere::MainWindow> window;
    bool explicitRequest = arguments.size() > 1;
    for (;;)
    {
        folimere::ProjectLauncher::Request request = folimere::ProjectLauncher::Request::Open;
        QString path, relocated;
        bool sample = false;
        if (explicitRequest)
        {
            sample = arguments.contains("--sample");
            if (!sample)
                path = arguments.at(1);
            explicitRequest = false;
        }
        else
        {
            folimere::ProjectLauncher launcher;
            if (launcher.exec() != QDialog::Accepted)
                return 0;
            request = launcher.request();
            path = launcher.selectedPath();
            relocated = launcher.relocatedFrom();
        }
        auto candidate = std::make_unique<folimere::MainWindow>();
        bool ready = false;
        if (sample)
        {
            candidate->loadProject(folimere::Project::sample());
            ready = true;
        }
        else if (request == folimere::ProjectLauncher::Request::Recovery)
            ready = candidate->reviewUnsavedRecovery();
        else if (request == folimere::ProjectLauncher::Request::Tutorial)
            ready = candidate->openTutorial();
        else
            ready = candidate->openPath(path);
        if (!ready)
            continue;
        if (!relocated.isEmpty())
            folimere::ProjectLibrary::forget(relocated);
        window = std::move(candidate);
        break;
    }
    app.setQuitOnLastWindowClosed(true);
    window->show();
    return app.exec();
}
