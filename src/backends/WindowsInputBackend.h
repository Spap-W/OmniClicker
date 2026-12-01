#pragma once

#include "backends/InputBackend.h"

class WindowsInputBackend final : public InputBackend {
public:
    WindowsInputBackend() = default;
    ~WindowsInputBackend() override = default;

    QString name() const override;
    bool initialize(QString* error) override;
    BackendCapabilities capabilities() const override;
    bool click(const ClickSettings& settings, QString* error) override;
    std::optional<QPoint> currentPosition(QString* error) override;
};
