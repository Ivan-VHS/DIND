#pragma once

#include "animation_core.h"

#include <QPoint>
#include <QWidget>

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

class AnimationCanvas;

class AnimationWorkspace final : public QWidget {
public:
    explicit AnimationWorkspace(QWidget* parent = nullptr);
    ~AnimationWorkspace() override;

    AnimationWorkspace(const AnimationWorkspace&) = delete;
    AnimationWorkspace& operator=(const AnimationWorkspace&) = delete;

private:
    DindAnimationCore core_{};
    bool initialized_{false};
    bool drawing_{false};
    QPoint gesture_start_{};
    QPoint last_point_{};
    std::vector<int> lasso_x_;
    std::vector<int> lasso_y_;
    std::array<std::uint32_t, DIND_CANVAS_PIXELS> pixels_{};

    AnimationCanvas* canvas_{nullptr};
    class QLabel* status_{nullptr};
    class QLabel* frame_info_{nullptr};
    class QSlider* frame_slider_{nullptr};
    class QComboBox* layer_selector_{nullptr};
    class QTimer* playback_timer_{nullptr};

    void build_ui();
    void dispatch(const char* action_id);
    void handle_host_action(const char* action_id);
    void handle_pointer(int phase, const QPoint& point);
    void refresh_frame();
    void refresh_controls();
    void sync_playback_timer();
    void set_status(const QString& message);
};
