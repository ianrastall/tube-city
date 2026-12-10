#pragma once

#include "ride_scene.hpp"

#include <tubecity/ride_view_model.hpp>

#include <QWindow>
#include <memory>

namespace tubecity::ui {

class RideViewport final : public QWindow {
    Q_OBJECT

public:
    explicit RideViewport(std::shared_ptr<const SceneRoute> route);
    ~RideViewport() override;
    void setFrame(const RideViewModel::Frame& frame);
    [[nodiscard]] QString rendererName() const;
    [[nodiscard]] bool hasSkyTextures() const;

signals:
    void renderingFailed(const QString& message);
    void framePresented(double cpuMs, int vertices);

protected:
    bool event(QEvent* event) override;
    void exposeEvent(QExposeEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void scheduleFrame();
    void render();

    struct Graphics;
    std::unique_ptr<Graphics> graphics_;
    std::shared_ptr<const SceneRoute> route_;
    RideViewModel::Frame frame_;
    bool failed_ = false;
    bool frameQueued_ = false;
};

}
