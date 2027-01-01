#include "dind/animation_workspace.hpp"

#include "animation_controls.generated.h"

#include <QColor>
#include <QColorDialog>
#include <QComboBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSplitter>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>

#include <algorithm>
#include <cstring>
#include <utility>

namespace {

constexpr int kPointerPress = 0;
constexpr int kPointerMove = 1;
constexpr int kPointerRelease = 2;

QString qString(const char* value)
{
    return QString::fromUtf8(value != nullptr ? value : "");
}

QString formatToolName(const DindAnimationCore& core)
{
    return qString(dind_animation_tool_name(core.state.tool));
}

std::uint32_t currentColor(const DindAnimationCore& core, const char* actionId)
{
    if (std::strcmp(actionId, "color.secondary_pick") == 0)
        return core.state.secondary_color;
    if (std::strcmp(actionId, "onion.tint_previous") == 0)
        return core.state.previous_tint;
    if (std::strcmp(actionId, "onion.tint_next") == 0)
        return core.state.next_tint;
    return core.state.primary_color;
}

} // namespace

class AnimationCanvas final : public QWidget {
public:
    explicit AnimationCanvas(QWidget* parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(480, 270);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setToolTip(QStringLiteral("Draw on the frame. The canvas coordinates are mapped to 480 × 270 pixels."));
    }

    void setFrame(const QImage& image)
    {
        image_ = image;
        update();
    }

    void setPointerHandler(std::function<void(int, const QPoint&)> handler)
    {
        pointer_handler_ = std::move(handler);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#07090c"));
        if (image_.isNull()) {
            painter.setPen(QColor("#9ca6b2"));
            painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Animation frame unavailable"));
            return;
        }

        const QSize scaled = image_.size().scaled(size(), Qt::KeepAspectRatio);
        const QRect target(QPoint((width() - scaled.width()) / 2,
                                  (height() - scaled.height()) / 2), scaled);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        painter.drawImage(target, image_);
        painter.setPen(QPen(QColor("#d2b65d"), 1));
        painter.drawRect(target.adjusted(0, 0, -1, -1));
        target_ = target;
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() != Qt::LeftButton || !target_.contains(event->position().toPoint()))
            return;
        setFocus(Qt::MouseFocusReason);
        if (pointer_handler_) pointer_handler_(kPointerPress, toCanvas(event->position().toPoint()));
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        if ((event->buttons() & Qt::LeftButton) == 0 || !target_.isValid())
            return;
        const QPoint point = toCanvas(event->position().toPoint());
        if (pointer_handler_) pointer_handler_(kPointerMove, point);
    }

    void mouseReleaseEvent(QMouseEvent* event) override
    {
        if (event->button() != Qt::LeftButton)
            return;
        if (pointer_handler_) pointer_handler_(kPointerRelease, toCanvas(event->position().toPoint()));
    }

private:
    QImage image_;
    QRect target_;
    std::function<void(int, const QPoint&)> pointer_handler_;

    QPoint toCanvas(const QPoint& point) const
    {
        if (!target_.isValid() || target_.width() <= 0 || target_.height() <= 0)
            return {};
        const double x = static_cast<double>(point.x() - target_.left())
            * static_cast<double>(DIND_CANVAS_WIDTH) / static_cast<double>(target_.width());
        const double y = static_cast<double>(point.y() - target_.top())
            * static_cast<double>(DIND_CANVAS_HEIGHT) / static_cast<double>(target_.height());
        return {
            std::clamp(static_cast<int>(x), 0, static_cast<int>(DIND_CANVAS_WIDTH) - 1),
            std::clamp(static_cast<int>(y), 0, static_cast<int>(DIND_CANVAS_HEIGHT) - 1)
        };
    }
};

AnimationWorkspace::AnimationWorkspace(QWidget* parent) : QWidget(parent)
{
    dind_animation_init(&core_);
    initialized_ = dind_animation_validate(&core_) != 0;
    build_ui();
    refresh_frame();
    refresh_controls();

    playback_timer_ = new QTimer(this);
    connect(playback_timer_, &QTimer::timeout, this, [this] {
        if (dind_animation_tick(&core_) != 0)
            refresh_frame();
        else
            sync_playback_timer();
    });
    sync_playback_timer();
}

AnimationWorkspace::~AnimationWorkspace()
{
    if (initialized_)
        dind_animation_destroy(&core_);
}

void AnimationWorkspace::build_ui()
{
    setObjectName(QStringLiteral("dindAnimationWorkspace"));
    setStyleSheet(QStringLiteral(R"(
        QWidget#dindAnimationWorkspace {
            background: #07090C;
            color: #F0F2F4;
            font-family: "Segoe UI", "Noto Sans", sans-serif;
            font-size: 10pt;
        }
        QSplitter::handle { background: #343B45; width: 3px; }
        QSplitter::handle:hover { background: #E4D24A; }
        QScrollArea { border: 0; background: transparent; }
        QGroupBox {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #1C232D, stop:0.12 #151A22, stop:1 #11151B);
            border: 1px solid #465260;
            border-top: 2px solid #707C89;
            border-radius: 10px;
            margin-top: 13px;
            padding-top: 10px;
            color: #E4D24A;
            font-weight: 700;
        }
        QPushButton#animationControlButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #303B48, stop:1 #1B222B);
            color: #F0F2F4;
            border: 1px solid #536171;
            border-top: 1px solid #8B98A6;
            border-radius: 8px;
            min-height: 40px;
            padding: 7px 10px;
            font-weight: 650;
        }
        QPushButton#animationControlButton:hover {
            background: #333D49;
            border-color: #E4D24A;
            color: #FFFFFF;
        }
        QPushButton#animationControlButton:pressed {
            background: #11161D;
            border-top-color: #343B45;
            padding-top: 9px;
        }
        QPushButton#animationControlButton:focus {
            border: 2px solid #E4D24A;
        }
        QSlider::groove:horizontal {
            height: 6px; background: #303A46; border-radius: 3px;
        }
        QSlider::sub-page:horizontal { background: #E4D24A; border-radius: 3px; }
        QSlider::handle:horizontal {
            width: 18px; margin: -7px 0; border-radius: 9px;
            background: #F5F6F7; border: 2px solid #E4D24A;
        }
        QComboBox {
            min-height: 38px; background: #171D25; color: #F0F2F4;
            border: 1px solid #465260; border-radius: 7px; padding: 5px 9px;
        }
        QComboBox:focus { border: 2px solid #E4D24A; }
    )"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);

    auto* header = new QHBoxLayout;
    auto* title = new QLabel(QStringLiteral("ANIMATION WORKSPACE"));
    title->setStyleSheet(QStringLiteral("color:#e4d24a;font-weight:800;letter-spacing:2px;"));
    header->addWidget(title);
    header->addStretch();
    status_ = new QLabel(QStringLiteral("Ready · native DIND animation core"));
    status_->setStyleSheet(QStringLiteral("color:#aeb4bd;"));
    header->addWidget(status_);
    root->addLayout(header);

    auto* split = new QSplitter(Qt::Horizontal, this);
    split->setChildrenCollapsible(false);
    root->addWidget(split, 1);

    auto* control_scroll = new QScrollArea(split);
    control_scroll->setWidgetResizable(true);
    control_scroll->setMinimumWidth(360);
    auto* control_host = new QWidget;
    auto* control_layout = new QVBoxLayout(control_host);
    control_layout->setContentsMargins(4, 4, 10, 4);
    control_layout->setSpacing(8);

    std::array<QGridLayout*, DIND_ANIMATION_GROUP_COUNT> grids{};
    std::array<QGroupBox*, DIND_ANIMATION_GROUP_COUNT> groups{};
    for (std::uint32_t group = 0; group < DIND_ANIMATION_GROUP_COUNT; ++group) {
        groups[group] = new QGroupBox(qString(DIND_ANIMATION_GROUPS[group]), control_host);
        groups[group]->setStyleSheet(QStringLiteral(
            "QGroupBox{background:#151A22;border:1px solid #465260;border-top:2px solid #707C89;"
            "border-radius:10px;margin-top:13px;padding-top:10px;color:#E4D24A;font-weight:700;}"
            "QGroupBox::title{subcontrol-origin:margin;left:10px;padding:0 4px;}"));
        grids[group] = new QGridLayout(groups[group]);
        grids[group]->setContentsMargins(9, 13, 9, 9);
        grids[group]->setHorizontalSpacing(7);
        grids[group]->setVerticalSpacing(6);
        control_layout->addWidget(groups[group]);
    }
    control_layout->addStretch(1);
    control_scroll->setWidget(control_host);
    split->addWidget(control_scroll);

    for (std::uint32_t index = 0; index < DIND_ANIMATION_CONTROL_COUNT; ++index) {
        const DindAnimationControl& control = DIND_ANIMATION_CONTROLS[index];
        auto* button = new QPushButton(qString(control.caption), groups[control.group_index]);
        button->setToolTip(QStringLiteral("%1\nShortcut: %2\nCapability: %3")
            .arg(qString(control.tooltip), qString(control.shortcut), qString(control.host_capability)));
        button->setObjectName(QStringLiteral("animationControlButton"));
        button->setMinimumHeight(44);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setAccessibleName(qString(control.caption));
        button->setAccessibleDescription(qString(control.tooltip));
        button->setProperty("actionId", qString(control.action_id));
        const std::uint32_t group = control.group_index;
        const int current = grids[group]->count();
        grids[group]->addWidget(button, current / 2, current % 2);
        const QByteArray action = QByteArray(control.action_id);
        connect(button, &QPushButton::clicked, this, [this, action] {
            dispatch(action.constData());
        });
    }

    auto* right = new QWidget(split);
    auto* right_layout = new QVBoxLayout(right);
    right_layout->setContentsMargins(8, 0, 0, 0);
    right_layout->setSpacing(8);

    auto* info = new QHBoxLayout;
    frame_info_ = new QLabel;
    frame_info_->setStyleSheet(QStringLiteral("color:#f4f4f4;font-weight:700;"));
    info->addWidget(frame_info_);
    info->addStretch();
    info->addWidget(new QLabel(QStringLiteral("60 Hz native drawing model")));
    right_layout->addLayout(info);

    canvas_ = new AnimationCanvas(right);
    canvas_->setStyleSheet(QStringLiteral(
        "background:#07090C;border:1px solid #536171;border-top:2px solid #7C8997;border-radius:8px;"));
    canvas_->setPointerHandler([this](int phase, const QPoint& point) {
        handle_pointer(phase, point);
    });
    right_layout->addWidget(canvas_, 1);

    auto* timeline = new QHBoxLayout;
    auto* timeline_label = new QLabel(QStringLiteral("FRAME"));
    timeline->addWidget(timeline_label);
    frame_slider_ = new QSlider(Qt::Horizontal, right);
    frame_slider_->setAccessibleName(QStringLiteral("Current animation frame"));
    frame_slider_->setMinimumHeight(44);
    frame_slider_->setRange(0, static_cast<int>(DIND_MAX_FRAMES) - 1);
    timeline->addWidget(frame_slider_, 1);
    connect(frame_slider_, &QSlider::valueChanged, this, [this](int frame) {
        if (!initialized_ || frame < 0 || static_cast<std::uint32_t>(frame) >= core_.state.frame_count)
            return;
        core_.state.playing = 0u;
        core_.state.current_frame = static_cast<std::uint32_t>(frame);
        refresh_frame();
        refresh_controls();
    });
    right_layout->addLayout(timeline);

    auto* layer_row = new QHBoxLayout;
    layer_row->addWidget(new QLabel(QStringLiteral("ACTIVE LAYER")));
    layer_selector_ = new QComboBox(right);
    layer_row->addWidget(layer_selector_, 1);
    connect(layer_selector_, &QComboBox::currentIndexChanged, this, [this](int layer) {
        if (layer < 0 || static_cast<std::uint32_t>(layer) >= core_.state.layer_count)
            return;
        core_.state.current_layer = static_cast<std::uint32_t>(layer);
        refresh_controls();
    });
    right_layout->addLayout(layer_row);

    auto* note = new QLabel(
        QStringLiteral("All 50 native animation commands are generated from the canonical Reaper control catalogue. "
                       "The Qt Workbench calls the same C animation core as the Win32 host."),
        right);
    note->setWordWrap(true);
    note->setStyleSheet(QStringLiteral("color:#929aa4;font-size:11px;"));
    right_layout->addWidget(note);

    split->addWidget(right);
    split->setStretchFactor(0, 2);
    split->setStretchFactor(1, 5);
    split->setSizes({430, 980});
}

void AnimationWorkspace::dispatch(const char* action_id)
{
    if (!initialized_ || action_id == nullptr)
        return;
    if (std::strcmp(action_id, "layer.delete") == 0) {
        const auto choice = QMessageBox::question(
            this, QStringLiteral("Delete layer"),
            QStringLiteral("Delete the selected animation layer? This changes the current frame stack."),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (choice != QMessageBox::Yes)
            return;
    }

    const int result = dind_animation_dispatch(&core_, action_id);
    if (result == 1) {
        handle_host_action(action_id);
    } else if (result < 0) {
        set_status(QStringLiteral("Action is unavailable for the current frame/layer state: %1")
            .arg(qString(action_id)));
        return;
    } else {
        set_status(QStringLiteral("Executed %1").arg(qString(action_id)));
    }
    refresh_frame();
    refresh_controls();
    sync_playback_timer();
}

void AnimationWorkspace::handle_host_action(const char* action_id)
{
    const QString action = qString(action_id);
    if (action == QStringLiteral("color.primary_pick")
        || action == QStringLiteral("color.secondary_pick")
        || action == QStringLiteral("onion.tint_previous")
        || action == QStringLiteral("onion.tint_next")) {
        const std::uint32_t current = currentColor(core_, action_id);
        const QColor initial(
            static_cast<int>((current >> 16) & 255u),
            static_cast<int>((current >> 8) & 255u),
            static_cast<int>(current & 255u));
        const QColor selected = QColorDialog::getColor(initial, this, QStringLiteral("Choose animation colour"));
        if (!selected.isValid())
            return;
        const std::uint32_t rgb =
            (static_cast<std::uint32_t>(selected.red()) << 16)
            | (static_cast<std::uint32_t>(selected.green()) << 8)
            | static_cast<std::uint32_t>(selected.blue());
        if (action == QStringLiteral("color.secondary_pick"))
            dind_animation_set_color(&core_, 1, rgb);
        else if (action == QStringLiteral("onion.tint_previous"))
            dind_animation_set_onion_tint(&core_, 0, rgb);
        else if (action == QStringLiteral("onion.tint_next"))
            dind_animation_set_onion_tint(&core_, 1, rgb);
        else
            dind_animation_set_color(&core_, 0, rgb);
        set_status(QStringLiteral("Animation colour updated"));
        return;
    }

    if (action == QStringLiteral("project.save")) {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Save animation project"), QString(),
            QStringLiteral("DIND Animation (*.dindani)"));
        if (path.isEmpty())
            return;
        const QByteArray encoded = path.toUtf8();
        if (dind_animation_save(&core_, encoded.constData()))
            set_status(QStringLiteral("Animation project saved · %1").arg(path));
        else
            set_status(QStringLiteral("Could not save animation project"));
        return;
    }

    if (action == QStringLiteral("export.sequence")) {
        const QString path = QFileDialog::getExistingDirectory(
            this, QStringLiteral("Export image sequence"));
        if (path.isEmpty())
            return;
        const QByteArray encoded = path.toUtf8();
        if (dind_animation_export_sequence(&core_, encoded.constData()))
            set_status(QStringLiteral("Image sequence exported · %1").arg(path));
        else
            set_status(QStringLiteral("Image sequence export failed"));
        return;
    }

    if (action == QStringLiteral("export.video")) {
        QMessageBox::information(
            this, QStringLiteral("Video export not connected"),
            QStringLiteral("The shared C animation core can export image sequences. "
                           "The Qt Workbench video encoder is not yet connected; use Export Sequence for a lossless frame output."));
        set_status(QStringLiteral("Video encoding is not yet connected to the Qt host"));
    }
}

void AnimationWorkspace::handle_pointer(int phase, const QPoint& point)
{
    if (!initialized_)
        return;
    const auto tool = core_.state.tool;
    if (phase == kPointerPress) {
        gesture_start_ = point;
        last_point_ = point;
        lasso_x_.clear();
        lasso_y_.clear();
        lasso_x_.push_back(point.x());
        lasso_y_.push_back(point.y());

        if (tool == DIND_TOOL_FILL) {
            if (!dind_animation_fill(&core_, point.x(), point.y()))
                set_status(QStringLiteral("Fill rejected by layer or memory policy"));
            refresh_frame();
            refresh_controls();
            return;
        }
        drawing_ = tool == DIND_TOOL_PENCIL || tool == DIND_TOOL_BRUSH
            || tool == DIND_TOOL_ERASER || tool == DIND_TOOL_LINE;
        if (drawing_ && !dind_animation_begin_stroke(&core_)) {
            drawing_ = false;
            set_status(QStringLiteral("Layer is locked or drawing memory budget is exhausted"));
            return;
        }
        return;
    }

    if (phase == kPointerMove) {
        if (tool == DIND_TOOL_LASSO && lasso_x_.size() < 4096u) {
            lasso_x_.push_back(point.x());
            lasso_y_.push_back(point.y());
        }
        if (drawing_) {
            if (!dind_animation_draw_segment(
                    &core_, last_point_.x(), last_point_.y(), point.x(), point.y())) {
                set_status(QStringLiteral("Drawing operation rejected"));
            }
            last_point_ = point;
            refresh_frame();
        }
        return;
    }

    if (drawing_) {
        dind_animation_end_stroke(&core_);
    } else if (tool == DIND_TOOL_MOVE) {
        if (!dind_animation_move_layer(&core_, point.x() - gesture_start_.x(),
                                       point.y() - gesture_start_.y()))
            set_status(QStringLiteral("Layer move rejected"));
    } else if (tool == DIND_TOOL_ROTATE) {
        if (!dind_animation_rotate_layer(&core_))
            set_status(QStringLiteral("Layer rotation rejected"));
    } else if (tool == DIND_TOOL_RECT) {
        (void)dind_animation_set_selection(
            &core_, gesture_start_.x(), gesture_start_.y(), point.x(), point.y());
    } else if (tool == DIND_TOOL_LASSO) {
        lasso_x_.push_back(point.x());
        lasso_y_.push_back(point.y());
        if (!dind_animation_set_lasso_selection(
                &core_, lasso_x_.data(), lasso_y_.data(), lasso_x_.size()))
            set_status(QStringLiteral("Lasso selection rejected"));
    }
    drawing_ = false;
    refresh_frame();
    refresh_controls();
}

void AnimationWorkspace::refresh_frame()
{
    if (!initialized_ || canvas_ == nullptr)
        return;
    if (!dind_animation_compose_view(&core_, pixels_.data())) {
        set_status(QStringLiteral("Could not compose the current animation frame"));
        return;
    }
    const QImage view(
        reinterpret_cast<const uchar*>(pixels_.data()),
        static_cast<int>(DIND_CANVAS_WIDTH),
        static_cast<int>(DIND_CANVAS_HEIGHT),
        static_cast<int>(DIND_CANVAS_WIDTH * sizeof(std::uint32_t)),
        QImage::Format_ARGB32);
    canvas_->setFrame(view.copy());
    if (frame_info_ != nullptr) {
        frame_info_->setText(QStringLiteral("Frame %1 / %2 · %3 · %4 fps")
            .arg(core_.state.current_frame + 1u)
            .arg(core_.state.frame_count)
            .arg(formatToolName(core_))
            .arg(core_.state.fps_numerator / std::max(1u, core_.state.fps_denominator)));
    }
    if (frame_slider_ != nullptr) {
        const QSignalBlocker blocker(frame_slider_);
        frame_slider_->setMaximum(static_cast<int>(core_.state.frame_count) - 1);
        frame_slider_->setValue(static_cast<int>(core_.state.current_frame));
    }
}

void AnimationWorkspace::refresh_controls()
{
    if (!initialized_)
        return;
    for (auto* button : findChildren<QPushButton*>()) {
        const QString action = button->property("actionId").toString();
        if (action.isEmpty())
            continue;
        const QByteArray encoded = action.toUtf8();
        button->setEnabled(dind_animation_action_enabled(&core_, encoded.constData()) != 0);
        const bool toggle = action.contains("toggle") || action == QStringLiteral("onion.enable_toggle")
            || action == QStringLiteral("transport.play_forward")
            || action == QStringLiteral("transport.play_backward");
        button->setCheckable(toggle);
        if (toggle)
            button->setChecked(dind_animation_action_active(&core_, encoded.constData()) != 0);
    }

    if (layer_selector_ != nullptr) {
        const QSignalBlocker blocker(layer_selector_);
        layer_selector_->clear();
        for (std::uint32_t layer = 0; layer < core_.state.layer_count; ++layer) {
            const DindLayer& item = core_.state.layers[layer];
            const QString label = QStringLiteral("%1 · %2%3")
                .arg(qString(item.name))
                .arg(item.visible ? QStringLiteral("Visible") : QStringLiteral("Hidden"))
                .arg(item.locked ? QStringLiteral(" · Locked") : QString());
            layer_selector_->addItem(label, static_cast<int>(layer));
        }
        layer_selector_->setCurrentIndex(static_cast<int>(core_.state.current_layer));
    }
}

void AnimationWorkspace::sync_playback_timer()
{
    if (playback_timer_ == nullptr)
        return;
    if (core_.state.playing == 0u) {
        playback_timer_->stop();
        return;
    }
    const std::uint32_t numerator = std::max(1u, core_.state.fps_numerator);
    const std::uint32_t denominator = std::max(1u, core_.state.fps_denominator);
    const int interval = std::max(1, static_cast<int>((1000u * denominator) / numerator));
    playback_timer_->start(interval);
}

void AnimationWorkspace::set_status(const QString& message)
{
    if (status_ != nullptr)
        status_->setText(message);
}
