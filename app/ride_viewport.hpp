#pragma once

#include "ride_hud.hpp"

#include <tubecity/ride_view_model.hpp>

#include <QWindow>
#include <memory>

namespace tubecity::ui {

class RideViewport final : public QWindow {
    Q_OBJECT

public:
    explicit RideViewport(std::shared_ptr<const SceneRoute> route);
    ~RideViewport() override;
    void setFrame(const RideViewModel::Frame& frame, RideHud hud);
    void setLiftDepth(float meters);
    [[nodiscard]] float liftDepth() const noexcept { return liftDepth_; }
    [[nodiscard]] QString rendererName() const;
    [[nodiscard]] QSize renderingSize() const;
    [[nodiscard]] bool hasSkyTextures() const;
    [[nodiscard]] std::optional<LaneLabels> renderedLaneLabels() const;

signals:
    void renderingFailed(const QString& message);
    void framePresented(double cpuMs, int vertices);
    void laneRequested(int lane);

protected:
    bool event(QEvent* event) override;
    void exposeEvent(QExposeEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void scheduleFrame();
    void render();

    struct Graphics;
    std::unique_ptr<Graphics> graphics_;
    std::shared_ptr<const SceneRoute> route_;
    RideViewModel::Frame frame_;
    RideHud hud_;
    float liftDepth_ = 0;
    bool failed_ = false;
    bool frameQueued_ = false;
};

}
