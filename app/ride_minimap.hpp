#pragma once

#include "ride_scene.hpp"

#include <tubecity/ride_view_model.hpp>
#include <QWidget>

namespace tubecity::ui {

class RideMinimap final : public QWidget {
public:
    explicit RideMinimap(std::shared_ptr<const SceneRoute> route, QWidget* parent = nullptr);
    void setFrame(const RideViewModel::Frame& frame);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::shared_ptr<const SceneRoute> route_;
    RideViewModel::Frame frame_;
};

}
