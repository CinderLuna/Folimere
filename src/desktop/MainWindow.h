// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_MAINWINDOW_H
#define FOLIMERE_DESKTOP_MAINWINDOW_H
#include "story/Project.h"
#include <QHash>
#include <QMainWindow>
#include <QSet>
#include <QTimer>
#include <memory>
class QCloseEvent;
class QAction;
class QComboBox;
class QLabel;
class QLineEdit;
class QLockFile;
class QPlainTextEdit;
class QPushButton;
class QSplitter;
class QStackedWidget;
class QTabBar;
class QTextDocument;
class QTextEdit;
class QTreeWidget;
class QMenuBar;
class QShowEvent;
class QMenu;
class QModelIndex;
class QCompleter;
class QStandardItemModel;
class QListWidget;
class QTabWidget;
class QDockWidget;
class QVariantAnimation;
class QToolButton;
namespace folimere
{
class WriterPane;
class PathsView;
class FormattingToolbar;
class WindowHeader;
class TutorialCoach;
class ProofingController;
class MainWindow : public QMainWindow
{
    Q_OBJECT
  public:
    MainWindow();
    ~MainWindow() override;
    bool openPath(const QString &path);
    bool saveTo(const QString &path);
    const Project &project() const
    {
        return project_;
    }
    void loadProject(Project project);
    bool reviewUnsavedRecovery();
    bool openTutorial(bool fresh = false);
    static bool hasUnsavedRecovery();
    void showWelcome(bool firstLaunch = false);

  protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *object, QEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;

  private:
    friend class ProofingController;
    ProofingController *proofing_ = nullptr;
    void setupUi();
    void setupMenus();
    void setupHelp(QMenu *help);
    void setupKeyboardActions(QMenu *view);
    void showHelp(const QString &topic);
    void showTutorialChecklist();
    void showTutorialGuide(int step = -1);
    void newProject();
    void setSaveFailure(const QString &summary, const QString &details);
    void fileProblem(const QString &title, const QString &summary, const QString &details);
    QString requestTitle(QWidget *parent, const QString &caption, const QString &label,
                         const QString &initial, bool *accepted, qreal widthScale = 1.0);
    bool save(bool choosePath = false);
    bool mayDiscard();
    void changed();
    void rebuildNavigation();
    void updateProjectTitle();
    void selectScene(QUuid id, bool open = false);
    void updateInspector();
    void refreshViews();
    void updateCounts();
    void setView(int index);
    void addScene();
    void addChapter();
    void renameProject();
    void renameChapter();
    QUuid selectedChapter() const;
    void manageChapters();
    void duplicateScene();
    void deleteScene();
    void removeFromPath();
    void includeScene();
    void moveScene(int delta);
    void alternatePath();
    void renamePath();
    void assignChapter();
    void toggleSplit();
    void dockDocumentTab(WriterPane *source, QWidget *page, WriterPane *target, int position);
    void normalizeWriterPanes();
    void setInspectorVisible(bool visible, bool animated = false);
    void setupEditorZoom(QMenu *view);
    void setEditorZoom(int percent);
    void readChapter();
    void exportPath();
    void recover();
    void findText();
    void replaceText();
    void importText();
    void readManuscript();
    void writeRecovery(bool includeClean = false);
    void clearRecovery();
    void storeWorkspace();
    void restoreWorkspace();
    void syncDocuments();
    void updateWritingWidths();
    void updateFormattingActions();
    void updateCommandAvailability();
    void toggleFullScreen();
    void syncWindowsChrome();
    void applyTheme();
    void setupAppearanceMenus(QMenu *view);
    void setupSearch();
    void updateSearch();
    void openSearchHit(const QModelIndex &index);
    void setupCharacters();
    void refreshCharacters(bool updateAppearances = true);
    void refreshSceneCast();
    void openCharacter(QUuid id);
    void addCharacter();
    void deleteCharacter(QUuid id);
    void setLibrarySection(int index);
    QTextDocument *document(QUuid id);
    QTextEdit *activeEditor() const;
    Project project_;
    QUuid selected_, pathId_;
    QString filePath_;
    QByteArray fileDigest_;
    bool legacy_ = false, dirty_ = false, loading_ = false;
    std::unique_ptr<QLockFile> lock_;
    QHash<QUuid, QTextDocument *> documents_;
    QHash<QUuid, int> wordCounts_;
    QHash<QUuid, QSet<QUuid>> collapsedChapters_;
    QTimer autosave_, counts_, layoutTimer_;
    QTreeWidget *tree_, *outline_;
    QComboBox *pathChoice_, *draftStatus_, *chapterChoice_;
    QLineEdit *title_;
    QPlainTextEdit *synopsis_, *notes_;
    QLabel *projectTitle_, *membership_, *status_, *countLabel_;
    QTabBar *views_;
    QStackedWidget *pages_;
    QSplitter *writingSplit_;
    QWidget *inspector_;
    WriterPane *leftWriter_, *rightWriter_, *activeWriter_;
    PathsView *graph_;
    QAction *boldAction_, *italicAction_;
    QAction *undoAction_, *redoAction_;
    FormattingToolbar *formatting_;
    QSplitter *workspaceSplit_;
    QWidget *inspectorShell_;
    QPushButton *inspectorCollapse_;
    int inspectorWidth_ = 300;
    bool inspectorExpanded_ = true;
    QVariantAnimation *inspectorAnimation_ = nullptr;
    int editorZoom_ = 100;
    QToolButton *zoomReset_ = nullptr;
    QAction *zoomIn_ = nullptr, *zoomOut_ = nullptr;
    QTabBar *inspectorTabs_;
    QLabel *positionLabel_, *sceneWordCount_;
    QLineEdit *search_;
    QCompleter *searchCompleter_ = nullptr;
    QStandardItemModel *searchModel_ = nullptr;
    QTimer searchTimer_;
    QHash<QUuid, QString> searchTextCache_;
    bool activatingSearchResult_ = false;
    QAction *fullScreenAction_ = nullptr;
    WindowHeader *header_ = nullptr;
    QMenuBar *appMenu_ = nullptr;
    bool extendedHeader_ = false;
    bool restoreMaximized_ = false;
    bool inspectorBeforeSplit_ = true;
    Qt::WindowFlags windowedFlags_;
    QRect windowedGeometry_;
    QMetaObject::Connection safeMarginsConnection_, screenConnection_;
    int manuscriptMode_ = 0;
    QStackedWidget *navigatorPages_;
    QListWidget *characterList_, *sceneCast_;
    QLineEdit *characterFilter_;
    QTabWidget *characterTabs_;
    QWidget *characterWorkspace_ = nullptr;
    QLabel *characterEmpty_;
    QTimer recoveryTimer_;
    QString recoveryPath_;
    std::unique_ptr<QLockFile> recoveryLock_;
    QPushButton *saveActionButton_ = nullptr, *saveDetailsButton_ = nullptr;
    QString lastSaveError_;
    bool tutorialActive_ = false;
    QDockWidget *tutorialDock_ = nullptr;
    TutorialCoach *tutorialCoach_ = nullptr;
    bool recoveryCurrent_ = false;
};
} // namespace folimere

#endif // FOLIMERE_DESKTOP_MAINWINDOW_H
