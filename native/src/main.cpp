#include "dind/project.hpp"
#include "dind/animation_workspace.hpp"

#include <QAction>
#include <QApplication>
#include <QAudioOutput>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMediaPlayer>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTabWidget>
#include <QToolBar>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>
#include <QVideoWidget>
#include <QWidget>

#include <algorithm>
#include <functional>
#include <limits>
#include <QAbstractItemView>
#include <QPixmap>
#include <QStringList>

namespace {

QString makeId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString formatTime(qint64 milliseconds)
{
    const qint64 totalSeconds = std::max<qint64>(0, milliseconds / 1000);
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds / 60) % 60;
    const qint64 seconds = totalSeconds % 60;
    return QStringLiteral("%1:%2:%3")
        .arg(hours, 2, 10, QLatin1Char('0'))
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

class StudioWindow final : public QMainWindow {
public:
    StudioWindow()
        : project_(dind::ProjectDocument::createDefault()),
          player_(new QMediaPlayer(this)),
          audioOutput_(new QAudioOutput(this))
    {
        player_->setAudioOutput(audioOutput_);
        audioOutput_->setVolume(0.8f);
        buildUi();
        refreshAll();
        setWindowTitle(QStringLiteral("DIND — Video & Animation Studio"));
        resize(1440, 900);
    }

private:
    dind::Project project_;
    QString projectPath_;
    QString currentAssetId_;
    QMediaPlayer* player_;
    QAudioOutput* audioOutput_;
    QVideoWidget* videoWidget_{nullptr};
    QLabel* imagePreview_{nullptr};
    QStackedWidget* previewStack_{nullptr};
    QListWidget* mediaList_{nullptr};
    QTableWidget* timeline_{nullptr};
    QComboBox* trackSelector_{nullptr};
    QLineEdit* projectName_{nullptr};
    QLabel* playheadLabel_{nullptr};
    QLabel* mediaCountLabel_{nullptr};

    void buildUi()
    {
        setStyleSheet(QStringLiteral(
            "QMainWindow,QWidget{background:#090B0E;color:#F1F3F5;font-family:'Segoe UI',sans-serif;}"

            // Native stacked surfaces: restrained metal highlights, deep work
            // canvas and a clear active edge. No web runtime or faux blur.
            "QToolBar{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #1B2027,stop:1 #11151A);border:0;border-bottom:1px solid #3B424B;spacing:8px;padding:9px;}"
            "QToolButton,QPushButton{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #292F38,stop:1 #1B2027);border:1px solid #414A55;border-radius:9px;padding:8px 13px;color:#F4F6F8;min-height:28px;}"
            "QToolButton:hover,QPushButton:hover{border-color:#FFE06A;background:#303844;}"
            "QToolButton:pressed,QPushButton:pressed{background:#171C22;border-color:#D5B94A;}"
            "QToolButton:focus,QPushButton:focus,QLineEdit:focus,QComboBox:focus{border:2px solid #FFE06A;}"
            "QLineEdit,QComboBox,QListWidget,QTableWidget,QPlainTextEdit{background:#12171D;border:1px solid #343D47;border-radius:8px;padding:7px;selection-background-color:#6B5A24;}"
            "QHeaderView::section{background:#202731;color:#CAD2DB;border:0;border-bottom:1px solid #3A434E;padding:9px;font-weight:700;}"
            "QLabel#eyebrow{color:#E8CF68;font-size:10px;font-weight:700;letter-spacing:2px;}"
            "QPushButton#primary{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #FFE879,stop:1 #D7B842);color:#171717;border:1px solid #FFE879;font-weight:800;}"
            "QSplitter::handle{background:#343D47;}"
            "QTabWidget::pane{background:#10151B;border:1px solid #343D47;border-radius:10px;top:-1px;}"
            "QTabBar::tab{background:#171D24;color:#AEB8C3;border:1px solid #343D47;border-bottom:2px solid transparent;padding:10px 16px;margin-right:4px;border-top-left-radius:8px;border-top-right-radius:8px;}"
            "QTabBar::tab:selected{color:#FFE06A;background:#202731;border-bottom:2px solid #FFE06A;}"
            "QTabBar::tab:hover{color:#FFFFFF;border-color:#FFE06A;}"
            "QScrollBar:vertical{background:#0D1116;width:11px;margin:2px;border:0;}"
            "QScrollBar::handle:vertical{background:#39434F;min-height:28px;border-radius:5px;}"
            "QScrollBar::handle:vertical:hover{background:#697585;}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
        ));

        auto* toolbar = addToolBar(QStringLiteral("Project"));
        toolbar->setMovable(false);
        addToolbarAction(toolbar, QStringLiteral("New"), [this] { newProject(); });
        addToolbarAction(toolbar, QStringLiteral("Open"), [this] { openProject(); });
        addToolbarAction(toolbar, QStringLiteral("Save"), [this] { saveProject(); });
        addToolbarAction(toolbar, QStringLiteral("Import media"), [this] { importMedia(); });
        addToolbarAction(toolbar, QStringLiteral("Export project manifest"), [this] { exportManifest(); });

        auto* title = new QLineEdit(project_.name);
        title->setMaximumWidth(280);
        title->setPlaceholderText(QStringLiteral("Project name"));
        projectName_ = title;
        toolbar->addSeparator();
        toolbar->addWidget(new QLabel(QStringLiteral("PROJECT")));
        toolbar->addWidget(title);
        connect(title, &QLineEdit::editingFinished, this, [this] {
            const QString candidate = projectName_->text().trimmed();
            if (!candidate.isEmpty()) {
                project_.name = candidate;
                setWindowTitle(QStringLiteral("DIND — %1").arg(candidate));
            }
        });

        auto* root = new QSplitter(Qt::Horizontal, this);
        root->setChildrenCollapsible(false);
        root->addWidget(buildMediaPanel());
        root->addWidget(buildCenterPanel());
        root->addWidget(buildInspectorPanel());
        root->setStretchFactor(0, 2);
        root->setStretchFactor(1, 6);
        root->setStretchFactor(2, 2);
        root->setSizes({270, 850, 300});
        auto* workspaces = new QTabWidget(this);
        workspaces->setDocumentMode(true);
        workspaces->addTab(root, QStringLiteral("Production"));
        workspaces->addTab(new AnimationWorkspace(workspaces), QStringLiteral("Animation"));
        setCentralWidget(workspaces);

        auto* status = new QStatusBar(this);
        status->showMessage(QStringLiteral("LOCAL SESSION · source media stays in its original folders"));
        setStatusBar(status);

        connect(player_, &QMediaPlayer::positionChanged, this, [this](qint64 position) {
            if (playheadLabel_ != nullptr) {
                playheadLabel_->setText(QStringLiteral("PREVIEW POSITION · %1").arg(formatTime(position)));
            }
        });
        connect(player_, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString& message) {
                statusBar()->showMessage(QStringLiteral("Preview error: %1").arg(message), 8000);
            });
    }

    QWidget* buildMediaPanel()
    {
        auto* panel = new QWidget;
        auto* layout = new QVBoxLayout(panel);
        layout->setContentsMargins(12, 14, 12, 14);
        auto* kicker = new QLabel(QStringLiteral("PROJECT / MEDIA"));
        kicker->setObjectName(QStringLiteral("eyebrow"));
        layout->addWidget(kicker);
        layout->addWidget(new QLabel(QStringLiteral("Media library")));

        mediaCountLabel_ = new QLabel(QStringLiteral("0 assets"));
        mediaCountLabel_->setStyleSheet(QStringLiteral("color:#aeb4bd;font-size:11px;"));
        layout->addWidget(mediaCountLabel_);

        mediaList_ = new QListWidget;
        mediaList_->setSelectionMode(QAbstractItemView::SingleSelection);
        mediaList_->setSpacing(4);
        layout->addWidget(mediaList_, 1);

        auto* import = new QPushButton(QStringLiteral("+  Import media"));
        import->setObjectName(QStringLiteral("primary"));
        layout->addWidget(import);
        connect(import, &QPushButton::clicked, this, [this] { importMedia(); });
        connect(mediaList_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem* item) {
                if (item != nullptr) {
                    previewAsset(item->data(Qt::UserRole).toString());
                }
            });
        return panel;
    }

    QWidget* buildCenterPanel()
    {
        auto* panel = new QWidget;
        auto* layout = new QVBoxLayout(panel);
        layout->setContentsMargins(8, 14, 8, 12);

        auto* viewerHeading = new QHBoxLayout;
        auto* viewerTitle = new QLabel(QStringLiteral("PROGRAM VIEWER"));
        viewerTitle->setObjectName(QStringLiteral("eyebrow"));
        viewerHeading->addWidget(viewerTitle);
        viewerHeading->addStretch();
        viewerHeading->addWidget(new QLabel(QStringLiteral("1920 × 1080  ·  24 FPS")));
        layout->addLayout(viewerHeading);

        previewStack_ = new QStackedWidget;
        videoWidget_ = new QVideoWidget;
        videoWidget_->setMinimumSize(480, 270);
        videoWidget_->setStyleSheet(QStringLiteral("background:#050505;border:1px solid #34383e;"));
        imagePreview_ = new QLabel(QStringLiteral("Import media and double-click an asset to preview"));
        imagePreview_->setAlignment(Qt::AlignCenter);
        imagePreview_->setMinimumSize(480, 270);
        imagePreview_->setStyleSheet(QStringLiteral("background:#050505;color:#9ca3ad;border:1px solid #34383e;"));
        previewStack_->addWidget(videoWidget_);
        previewStack_->addWidget(imagePreview_);
        previewStack_->setCurrentWidget(imagePreview_);
        player_->setVideoOutput(videoWidget_);
        layout->addWidget(previewStack_, 5);

        auto* transport = new QHBoxLayout;
        auto* play = new QPushButton(QStringLiteral("▶  Play"));
        auto* stop = new QPushButton(QStringLiteral("■  Stop"));
        auto* addClip = new QPushButton(QStringLiteral("+  Add selected clip"));
        addClip->setObjectName(QStringLiteral("primary"));
        playheadLabel_ = new QLabel(QStringLiteral("PREVIEW POSITION · 00:00:00"));
        transport->addWidget(play);
        transport->addWidget(stop);
        transport->addWidget(playheadLabel_, 1);
        transport->addWidget(addClip);
        layout->addLayout(transport);
        connect(play, &QPushButton::clicked, this, [this] { player_->play(); });
        connect(stop, &QPushButton::clicked, this, [this] { player_->stop(); });
        connect(addClip, &QPushButton::clicked, this, [this] { addSelectedClip(); });

        auto* timelineHeader = new QHBoxLayout;
        auto* timelineTitle = new QLabel(QStringLiteral("TIMELINE"));
        timelineTitle->setObjectName(QStringLiteral("eyebrow"));
        timelineHeader->addWidget(timelineTitle);
        timelineHeader->addStretch();

        trackSelector_ = new QComboBox;
        trackSelector_->setMinimumWidth(140);
        timelineHeader->addWidget(trackSelector_);
        addTrackButton(timelineHeader, QStringLiteral("+ Video"), QStringLiteral("video"));
        addTrackButton(timelineHeader, QStringLiteral("+ Audio"), QStringLiteral("audio"));
        addTrackButton(timelineHeader, QStringLiteral("+ Animation"), QStringLiteral("animation"));
        layout->addLayout(timelineHeader);

        timeline_ = new QTableWidget(0, 4);
        timeline_->setHorizontalHeaderLabels({
            QStringLiteral("TRACK"), QStringLiteral("CLIP / ASSET"),
            QStringLiteral("START"), QStringLiteral("DURATION")
        });
        timeline_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        timeline_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        timeline_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        timeline_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        timeline_->verticalHeader()->hide();
        timeline_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        timeline_->setSelectionBehavior(QAbstractItemView::SelectRows);
        timeline_->setMinimumHeight(170);
        layout->addWidget(timeline_, 3);
        return panel;
    }

    QWidget* buildInspectorPanel()
    {
        auto* panel = new QWidget;
        auto* layout = new QVBoxLayout(panel);
        layout->setContentsMargins(12, 14, 12, 14);
        auto* kicker = new QLabel(QStringLiteral("INSPECTOR"));
        kicker->setObjectName(QStringLiteral("eyebrow"));
        layout->addWidget(kicker);
        layout->addWidget(new QLabel(QStringLiteral("Project settings")));
        layout->addWidget(new QLabel(QStringLiteral("Canvas size")));
        auto* size = new QLabel(QStringLiteral("1920 × 1080"));
        size->setStyleSheet(QStringLiteral("font-weight:700;font-size:16px;"));
        layout->addWidget(size);
        layout->addWidget(new QLabel(QStringLiteral("Frame rate")));
        auto* fps = new QLabel(QStringLiteral("24 FPS"));
        fps->setStyleSheet(QStringLiteral("font-weight:700;font-size:16px;"));
        layout->addWidget(fps);
        layout->addSpacing(18);
        auto* note = new QLabel(
            QStringLiteral("Native editor foundation\n\nMedia paths stay local. Project files use a versioned JSON contract. The current preview plays one selected source; multitrack compositing and final video rendering require the render-engine milestone."));
        note->setWordWrap(true);
        note->setStyleSheet(QStringLiteral("color:#aeb4bd;line-height:1.5;"));
        layout->addWidget(note);
        layout->addStretch();
        return panel;
    }

    void addToolbarAction(QToolBar* toolbar, const QString& title, const std::function<void()>& handler)
    {
        QAction* action = toolbar->addAction(title);
        connect(action, &QAction::triggered, this, [handler] { handler(); });
    }

    void addTrackButton(QHBoxLayout* layout, const QString& title, const QString& kind)
    {
        auto* button = new QPushButton(title);
        layout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, kind] {
            const int count = static_cast<int>(std::count_if(
                project_.tracks.cbegin(), project_.tracks.cend(),
                [&kind](const dind::Track& track) { return track.kind == kind; }));
            project_.tracks.append(dind::Track{
                makeId(),
                kind.left(1).toUpper() + kind.mid(1) + QStringLiteral(" %1").arg(count + 1),
                kind, false, false
            });
            refreshTrackSelector();
            refreshTimeline();
            statusBar()->showMessage(QStringLiteral("Track added: %1").arg(kind), 3000);
        });
    }

    void newProject()
    {
        player_->stop();
        project_ = dind::ProjectDocument::createDefault();
        projectPath_.clear();
        currentAssetId_.clear();
        projectName_->setText(project_.name);
        refreshAll();
        statusBar()->showMessage(QStringLiteral("New local project created"), 3000);
    }

    void openProject()
    {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("Open DIND project"), QString(),
            QStringLiteral("DIND Project (*.dind.json);;JSON files (*.json)"));
        if (path.isEmpty()) return;

        dind::Project loaded;
        QString error;
        if (!dind::ProjectDocument::load(path, &loaded, &error)) {
            QMessageBox::critical(this, QStringLiteral("Cannot open project"), error);
            return;
        }
        player_->stop();
        project_ = loaded;
        projectPath_ = path;
        currentAssetId_.clear();
        projectName_->setText(project_.name);
        refreshAll();
        statusBar()->showMessage(QStringLiteral("Project opened: %1").arg(QFileInfo(path).fileName()), 5000);
    }

    void saveProject()
    {
        if (projectPath_.isEmpty()) {
            projectPath_ = QFileDialog::getSaveFileName(
                this, QStringLiteral("Save DIND project"), project_.name + QStringLiteral(".dind.json"),
                QStringLiteral("DIND Project (*.dind.json)"));
            if (projectPath_.isEmpty()) return;
        }
        project_.name = projectName_->text().trimmed();
        QString error;
        if (!dind::ProjectDocument::save(project_, projectPath_, &error)) {
            QMessageBox::critical(this, QStringLiteral("Cannot save project"), error);
            return;
        }
        statusBar()->showMessage(QStringLiteral("Project saved atomically"), 5000);
    }

    void importMedia()
    {
        const QStringList paths = QFileDialog::getOpenFileNames(
            this, QStringLiteral("Import local media"), QString(),
            QStringLiteral("Media (*.mp4 *.mov *.mkv *.webm *.avi *.wav *.mp3 *.flac *.aac *.ogg *.m4a *.png *.jpg *.jpeg *.bmp *.webp *.tif *.tiff);;All files (*)"));
        if (paths.isEmpty()) return;

        int accepted = 0;
        for (const QString& path : paths) {
            const QFileInfo info(path);
            if (!info.exists() || !info.isFile()) continue;
            const dind::MediaKind kind = dind::ProjectDocument::mediaKindForPath(path);
            if (kind == dind::MediaKind::Unknown) continue;
            const bool duplicate = std::any_of(
                project_.assets.cbegin(), project_.assets.cend(),
                [&path](const dind::MediaAsset& asset) { return asset.path == path; });
            if (duplicate) continue;
            project_.assets.append(dind::MediaAsset{makeId(), info.absoluteFilePath(), kind, 0});
            ++accepted;
        }

        refreshAssets();
        statusBar()->showMessage(QStringLiteral("%1 media asset(s) added; source files were not copied").arg(accepted), 6000);
    }

    void exportManifest()
    {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Export project manifest"), project_.name + QStringLiteral(".dind-export.json"),
            QStringLiteral("DIND export manifest (*.dind-export.json)"));
        if (path.isEmpty()) return;

        QString error;
        if (!dind::ProjectDocument::save(project_, path, &error)) {
            QMessageBox::critical(this, QStringLiteral("Export failed"), error);
            return;
        }
        QMessageBox::information(this, QStringLiteral("Manifest exported"),
            QStringLiteral("The editable project manifest was exported. No video render was performed."));
    }

    void previewAsset(const QString& id)
    {
        const auto iterator = std::find_if(project_.assets.cbegin(), project_.assets.cend(),
            [&id](const dind::MediaAsset& asset) { return asset.id == id; });
        if (iterator == project_.assets.cend()) return;
        currentAssetId_ = id;

        if (iterator->kind == dind::MediaKind::Image) {
            QPixmap image(iterator->path);
            if (image.isNull()) {
                imagePreview_->setText(QStringLiteral("Image could not be decoded: %1").arg(iterator->path));
            } else {
                imagePreview_->setPixmap(image.scaled(
                    imagePreview_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
            previewStack_->setCurrentWidget(imagePreview_);
            player_->stop();
        } else {
            previewStack_->setCurrentWidget(videoWidget_);
            player_->setSource(QUrl::fromLocalFile(iterator->path));
            player_->pause();
        }
        statusBar()->showMessage(QStringLiteral("Preview source: %1").arg(QFileInfo(iterator->path).fileName()), 4000);
    }

    void addSelectedClip()
    {
        const QListWidgetItem* selectedAsset = mediaList_->currentItem();
        if (selectedAsset == nullptr) {
            statusBar()->showMessage(QStringLiteral("Select an asset in the media library first"), 4000);
            return;
        }
        const QString assetId = selectedAsset->data(Qt::UserRole).toString();
        const QString trackId = trackSelector_->currentData().toString();
        if (trackId.isEmpty()) {
            statusBar()->showMessage(QStringLiteral("Add a track before adding a clip"), 4000);
            return;
        }

        const auto asset = std::find_if(project_.assets.cbegin(), project_.assets.cend(),
            [&assetId](const dind::MediaAsset& value) { return value.id == assetId; });
        if (asset == project_.assets.cend()) return;

        qint64 start = 0;
        for (const dind::Clip& clip : project_.clips) {
            if (clip.trackId == trackId) {
                start = std::max(start, clip.positionMs + clip.durationMs);
            }
        }
        const qint64 duration = asset->durationMs > 0 ? asset->durationMs : 5000;
        project_.clips.append(dind::Clip{makeId(), assetId, trackId, start, duration});
        refreshTimeline();
        statusBar()->showMessage(QStringLiteral("Clip added to timeline; source duration may be adjusted after media probing"), 5000);
    }

    void refreshAssets()
    {
        mediaList_->clear();
        for (const dind::MediaAsset& asset : project_.assets) {
            const QString label = QStringLiteral("%1  ·  %2")
                .arg(QFileInfo(asset.path).fileName(),
                     dind::ProjectDocument::mediaKindName(asset.kind).toUpper());
            auto* item = new QListWidgetItem(label);
            item->setData(Qt::UserRole, asset.id);
            item->setToolTip(asset.path);
            mediaList_->addItem(item);
        }
        mediaCountLabel_->setText(QStringLiteral("%1 assets").arg(project_.assets.size()));
    }

    void refreshTrackSelector()
    {
        const QString oldId = trackSelector_->currentData().toString();
        trackSelector_->clear();
        for (const dind::Track& track : project_.tracks) {
            trackSelector_->addItem(track.name, track.id);
        }
        const int index = trackSelector_->findData(oldId);
        if (index >= 0) trackSelector_->setCurrentIndex(index);
    }

    void refreshTimeline()
    {
        const auto clip_count = project_.clips.size();
        if (clip_count > static_cast<decltype(clip_count)>(std::numeric_limits<int>::max())) {
            statusBar()->showMessage(QStringLiteral("The timeline exceeds the supported row count."), 8000);
            return;
        }
        const int row_count = static_cast<int>(clip_count);
        timeline_->setRowCount(row_count);
        for (int row = 0; row < row_count; ++row) {
            const dind::Clip& clip = project_.clips.at(row);
            const auto track = std::find_if(project_.tracks.cbegin(), project_.tracks.cend(),
                [&clip](const dind::Track& value) { return value.id == clip.trackId; });
            const auto asset = std::find_if(project_.assets.cbegin(), project_.assets.cend(),
                [&clip](const dind::MediaAsset& value) { return value.id == clip.assetId; });
            const QString trackName = track == project_.tracks.cend() ? QStringLiteral("Missing track") : track->name;
            const QString assetName = asset == project_.assets.cend() ? QStringLiteral("Missing asset") : QFileInfo(asset->path).fileName();
            timeline_->setItem(row, 0, new QTableWidgetItem(trackName));
            timeline_->setItem(row, 1, new QTableWidgetItem(assetName));
            timeline_->setItem(row, 2, new QTableWidgetItem(formatTime(clip.positionMs)));
            timeline_->setItem(row, 3, new QTableWidgetItem(formatTime(clip.durationMs)));
        }
    }

    void refreshAll()
    {
        refreshAssets();
        refreshTrackSelector();
        refreshTimeline();
    }
};

} // namespace

int main(int argc, char** argv)
{
    QApplication application(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QApplication::setApplicationName(QStringLiteral("DIND Studio"));
    StudioWindow window;
    window.show();
    return application.exec();
}
