#pragma once

#include <QWidget>

namespace tubecity {
class MainViewModel;
}

namespace tubecity::ui {

[[nodiscard]] QString districtName(int district);

class RoutePreview final : public QWidget {
public:
    explicit RoutePreview(MainViewModel& viewModel, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const MainViewModel& viewModel_;
};

class RouteMap final : public QWidget {
public:
    explicit RouteMap(const MainViewModel& viewModel, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const MainViewModel& viewModel_;
};

}
