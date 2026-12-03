#pragma once

#include "axmol/axmol.h"

class FalkanaAppDelegate final : private ax::Application
{
public:
    FalkanaAppDelegate() = default;
    ~FalkanaAppDelegate() override = default;

    void applicationWillLaunch() override;
    bool applicationDidFinishLaunching() override;
    void applicationDidEnterBackground() override;
    void applicationWillEnterForeground() override;
    void applicationWillQuit() override;
};
