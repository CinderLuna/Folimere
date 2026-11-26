// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "desktop/ProofingController.h"
#include "desktop/MainWindow.h"
#include "desktop/ManuscriptEditor.h"
#include "desktop/Theme.h"
#include "desktop/WriterPane.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTabBar>
#include <QTextBlock>
#include <QTextDocument>
#include <QVBoxLayout>
#include <utility>

namespace folimere
{
class ProofingWorker final : public QObject
{
    Q_OBJECT
  public:
    ProofingEngine engine;
};
namespace
{
QString key(const QString &word)
{
    return word.normalized(QString::NormalizationForm_C).replace(QChar(0x2019), QChar('\'')).toCaseFolded();
}
QString occurrence(const SpellingIssue &issue)
{
    return QString::number(issue.start) + ":" + issue.word;
}
} // namespace
ProofingController::ProofingController(MainWindow *window, QStackedWidget *pages)
    : QObject(window), window_(window), worker_(new ProofingWorker)
{
    setObjectName("proofingController");
    worker_->moveToThread(&thread_);
    thread_.setObjectName("Folimere spelling worker");
    thread_.start();
    debounce_.setSingleShot(true);
    debounce_.setInterval(650);
    connect(&debounce_, &QTimer::timeout, this, [this] { start(false, false); });
    auto *content = new QWidget;
    content->setObjectName("proofingPanel");
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(14, 16, 14, 16);
    auto *form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapAllRows);
    projectLanguage_ = new QComboBox;
    projectLanguage_->setObjectName("proofingProjectLanguage");
    projectLanguage_->setAccessibleName("Project proofing language");
    sceneLanguage_ = new QComboBox;
    sceneLanguage_->setObjectName("proofingSceneLanguage");
    sceneLanguage_->setAccessibleName("Scene proofing language override");
    for (auto *combo : {projectLanguage_, sceneLanguage_})
    {
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(12);
    }
    form->addRow("Project language", projectLanguage_);
    form->addRow("This scene", sceneLanguage_);
    layout->addLayout(form);
    live_ = new QCheckBox("Check spelling while typing");
    live_->setObjectName("proofingWhileTyping");
    live_->setChecked(QSettings().value("proofing/live", true).toBool());
    layout->addWidget(live_);
    auto *import = new QPushButton("Install dictionary…");
    import->setObjectName("proofingInstallDictionary");
    layout->addWidget(import);
    auto *checks = new QHBoxLayout;
    auto *scene = new QPushButton("Check scene");
    scene->setObjectName("proofingCheckScene");
    auto *manuscript = new QPushButton("Check manuscript");
    manuscript->setObjectName("proofingCheckManuscript");
    checks->addWidget(scene);
    checks->addWidget(manuscript);
    layout->addLayout(checks);
    stop_ = new QPushButton("Cancel check");
    stop_->setObjectName("proofingCancel");
    stop_->setEnabled(false);
    layout->addWidget(stop_);
    message_ = new QLabel("Choose a language to enable local spelling checks.");
    message_->setObjectName("proofingMessage");
    message_->setWordWrap(true);
    layout->addWidget(message_);
    issues_ = new QListWidget;
    issues_->setObjectName("proofingIssues");
    issues_->setAccessibleName(
        "Spelling issues; select an issue for suggestions, activate to reveal in manuscript");
    issues_->setMinimumHeight(130);
    layout->addWidget(issues_, 1);
    auto *navigation = new QHBoxLayout;
    auto *previous = new QPushButton("Previous");
    auto *following = new QPushButton("Next");
    navigation->addWidget(previous);
    navigation->addWidget(following);
    layout->addLayout(navigation);
    suggestions_ = new QComboBox;
    suggestions_->setObjectName("proofingSuggestions");
    suggestions_->setAccessibleName("Spelling suggestions");
    suggestions_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    suggestions_->setMinimumContentsLength(12);
    layout->addWidget(suggestions_);
    replace_ = new QPushButton("Replace");
    replace_->setObjectName("proofingReplace");
    replace_->setEnabled(false);
    layout->addWidget(replace_);
    auto *once = new QPushButton("Ignore once");
    once->setObjectName("proofingIgnoreOnce");
    auto *project = new QPushButton("Ignore in this project");
    project->setObjectName("proofingIgnoreProject");
    auto *personal = new QPushButton("Add to personal dictionary");
    personal->setObjectName("proofingAddPersonal");
    layout->addWidget(once);
    layout->addWidget(project);
    layout->addWidget(personal);
    auto *vocabularyButton = new QPushButton("Project vocabulary…");
    vocabularyButton->setObjectName("proofingVocabulary");
    layout->addWidget(vocabularyButton);
    auto *personalWords = new QPushButton("Personal dictionary…");
    personalWords->setObjectName("proofingPersonalVocabulary");
    layout->addWidget(personalWords);
    connect(personalWords, &QPushButton::clicked, this,
            [this]
            {
                const auto lang = language(window_->selected_);
                if (lang == "none" || lang.isEmpty())
                {
                    message_->setText("Select a language before editing its personal dictionary.");
                    return;
                }
                QDialog dialog(window_);
                dialog.setWindowTitle("Personal dictionary — " + ProofingEngine::languageName(lang));
                dialog.resize(450, 380);
                auto *layout = new QVBoxLayout(&dialog);
                auto *label = new QLabel(
                    "Accepted words for this language, one per line. These stay on this computer.");
                label->setWordWrap(true);
                layout->addWidget(label);
                const auto name = "proofing/personal/" + lang;
                auto *words = new QPlainTextEdit(QSettings().value(name).toStringList().join('\n'));
                words->setAccessibleName("Personal dictionary, one word per line");
                layout->addWidget(words);
                auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
                layout->addWidget(buttons);
                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
                if (dialog.exec() == QDialog::Accepted)
                {
                    QStringList list;
                    for (auto word : words->toPlainText().split('\n', Qt::SkipEmptyParts))
                    {
                        word = word.trimmed();
                        if (!word.isEmpty() && word.size() <= 128 && !list.contains(word))
                            list << word;
                    }
                    QSettings settings;
                    settings.setValue(name, list);
                    settings.sync();
                    if (settings.status() != QSettings::NoError)
                    {
                        message_->setText("Could not save the personal dictionary.");
                        return;
                    }
                    reset();
                }
            });
    auto *scroll = new QScrollArea;
    scroll->setObjectName("proofingScroll");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(content);
    pages->addWidget(scroll);
    window_->inspectorTabs_->addTab("Proofing");
    connect(scene, &QPushButton::clicked, this, [this] { start(false); });
    connect(manuscript, &QPushButton::clicked, this, [this] { start(true); });
    connect(stop_, &QPushButton::clicked, this,
            [this]
            {
                cancel();
                message_->setText("Check cancelled. Completed results remain available.");
            });
    connect(previous, &QPushButton::clicked, this,
            [this] { issues_->setCurrentRow(qMax(0, issues_->currentRow() - 1)); });
    connect(following, &QPushButton::clicked, this,
            [this] { issues_->setCurrentRow(qMin(issues_->count() - 1, issues_->currentRow() + 1)); });
    connect(issues_, &QListWidget::currentRowChanged, this, [this] { selectIssue(); });
    connect(replace_, &QPushButton::clicked, this,
            [this]
            {
                QUuid id;
                SpellingIssue issue;
                if (currentIssue(id, issue) && suggestions_->count())
                    replace(id, issue, suggestions_->currentText());
            });
    for (const auto &pair : {qMakePair(once, 0), qMakePair(project, 1), qMakePair(personal, 2)})
        connect(pair.first, &QPushButton::clicked, this,
                [this, scope = pair.second]
                {
                    QUuid id;
                    SpellingIssue issue;
                    if (currentIssue(id, issue))
                        ignore(id, issue, scope);
                });
    connect(projectLanguage_, qOverload<int>(&QComboBox::activated), this,
            [this]
            {
                window_->project_.proofingLanguage = projectLanguage_->currentData().toString();
                window_->changed();
                reset();
            });
    connect(sceneLanguage_, qOverload<int>(&QComboBox::activated), this,
            [this]
            {
                if (auto *s = window_->project_.scene(window_->selected_))
                {
                    s->proofingLanguage = sceneLanguage_->currentData().toString();
                    window_->changed();
                    reset();
                }
            });
    connect(live_, &QCheckBox::toggled, this,
            [this](bool enabled)
            {
                QSettings().setValue("proofing/live", enabled);
                cancel();
                if (!enabled)
                {
                    reviews_.clear();
                    populate();
                    decorate();
                }
                else
                    debounce_.start();
            });
    connect(import, &QPushButton::clicked, this,
            [this]
            {
                const auto aff = QFileDialog::getOpenFileName(window_, "Install UTF-8 Hunspell affixes", {},
                                                              "Hunspell affixes (*.aff)");
                if (aff.isEmpty())
                    return;
                const auto dic = QFileDialog::getOpenFileName(window_, "Select matching Hunspell words",
                                                              QFileInfo(aff).absolutePath(),
                                                              "Hunspell dictionary (*.dic)");
                if (dic.isEmpty())
                    return;
                QString error;
                if (!ProofingEngine::installDictionary(aff, dic, error))
                    QMessageBox::warning(window_, "Dictionary not installed", error);
                else
                {
                    updateLanguages();
                    message_->setText("Dictionary installed. Select its language above. Keep the "
                                      "dictionary's license with your copy.");
                }
            });
    connect(vocabularyButton, &QPushButton::clicked, this,
            [this]
            {
                QDialog dialog(window_);
                dialog.setWindowTitle("Project vocabulary");
                dialog.resize(470, 420);
                auto *v = new QVBoxLayout(&dialog);
                auto *label = new QLabel("Accepted words, one per line. These travel with this project.");
                label->setWordWrap(true);
                v->addWidget(label);
                auto *words = new QPlainTextEdit(window_->project_.proofingWords.join('\n'));
                words->setAccessibleName("Project vocabulary, one word per line");
                v->addWidget(words);
                auto *names = new QPushButton("Add character names and aliases for review");
                v->addWidget(names);
                connect(names, &QPushButton::clicked, &dialog,
                        [this, words]
                        {
                            auto list = words->toPlainText().split('\n', Qt::SkipEmptyParts);
                            for (const auto &c : std::as_const(window_->project_.characters))
                                for (const auto &token : ProofingEngine::words(c.name + " " + c.aliases))
                                    if (!list.contains(token.word))
                                        list << token.word;
                            words->setPlainText(list.join('\n'));
                        });
                auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
                v->addWidget(buttons);
                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
                if (dialog.exec() == QDialog::Accepted)
                {
                    QStringList list;
                    for (auto word : words->toPlainText().split('\n', Qt::SkipEmptyParts))
                    {
                        word = word.trimmed();
                        if (!word.isEmpty() && word.size() <= 128 && !list.contains(word))
                            list << word;
                    }
                    if (list != window_->project_.proofingWords)
                    {
                        auto candidate = window_->project_;
                        candidate.proofingWords = list;
                        QString error;
                        if (!candidate.validate(error))
                        {
                            QMessageBox::warning(window_, "Vocabulary unchanged", error);
                            return;
                        }
                        window_->project_.proofingWords = list;
                        window_->changed();
                        reset();
                    }
                }
            });
    for (auto *pane : {window_->leftWriter_, window_->rightWriter_})
        connect(pane, &WriterPane::activated, this,
                [this] { QTimer::singleShot(0, this, [this] { refresh(); }); });
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, [this] { decorate(); });
    updateLanguages();
}
ProofingController::~ProofingController()
{
    cancel();
    thread_.quit();
    thread_.wait();
    delete worker_;
    worker_ = nullptr;
}
void ProofingController::addMenu(QMenu *edit)
{
    auto *menu = edit->addMenu("Proofing");
    menu->addAction("Check scene", QKeySequence(Qt::Key_F7), this,
                    [this]
                    {
                        showPanel();
                        start(false);
                    })
        ->setObjectName("checkSpelling");
    menu->addAction("Check manuscript", this,
                    [this]
                    {
                        showPanel();
                        start(true);
                    })
        ->setObjectName("checkManuscriptSpelling");
    auto *live = menu->addAction("Check spelling while typing");
    live->setCheckable(true);
    live->setChecked(live_->isChecked());
    connect(live, &QAction::toggled, live_, &QCheckBox::setChecked);
    connect(live_, &QCheckBox::toggled, live, &QAction::setChecked);
    menu->addAction("Language and dictionaries…", this,
                    [this]
                    {
                        showPanel();
                        projectLanguage_->setFocus();
                    });
    menu->addAction(
        "Third-party notices…", this,
        [this]
        {
            QDialog dialog(window_);
            dialog.setWindowTitle("Proofing notices");
            dialog.resize(640, 500);
            auto *layout = new QVBoxLayout(&dialog);
            auto *text = new QPlainTextEdit;
            text->setReadOnly(true);
            QString notices = "Hunspell 1.7.2 — Folimere Windows UTF-8 path patch. LGPL 2.1-or-later "
                              "option.\nhttps://github.com/hunspell/hunspell/tree/v1.7.2\n\n";
            for (const auto &path : {":/proofing/notices/license.hunspell", ":/proofing/notices/COPYING.MPL",
                                     ":/proofing/notices/COPYING.LESSER", ":/proofing/README_en_US.txt",
                                     ":/proofing/README_en_GB.txt", ":/proofing/license.txt"})
            {
                QFile file(path);
                if (file.open(QIODevice::ReadOnly))
                    notices += "\n\n" + QString::fromUtf8(file.readAll());
            }
            text->setPlainText(notices);
            layout->addWidget(text);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
            layout->addWidget(buttons);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            dialog.exec();
        });
}
void ProofingController::showPanel()
{
    window_->setInspectorVisible(true);
    window_->inspectorTabs_->setCurrentIndex(2);
    refresh();
}
QString ProofingController::language(QUuid id) const
{
    const auto *scene = window_->project_.scene(id);
    return scene && !scene->proofingLanguage.isEmpty() ? scene->proofingLanguage
                                                       : window_->project_.proofingLanguage;
}
QString ProofingController::text(QUuid id) const
{
    if (auto *doc = window_->documents_.value(id))
        return doc->toPlainText();
    if (const auto *s = window_->project_.scene(id))
    {
        QTextDocument doc;
        doc.setHtml(s->html);
        return doc.toPlainText();
    }
    return {};
}
QSet<QString> ProofingController::vocabulary(const QString &lang) const
{
    QSet<QString> accepted;
    for (const auto &word : std::as_const(window_->project_.proofingWords))
        accepted.insert(key(word));
    for (const auto &word : QSettings().value("proofing/personal/" + lang).toStringList())
        accepted.insert(key(word));
    return accepted;
}
void ProofingController::updateLanguages()
{
    const QSignalBlocker a(projectLanguage_), b(sceneLanguage_);
    projectLanguage_->clear();
    sceneLanguage_->clear();
    sceneLanguage_->addItem("Use project language", "");
    for (const auto &code : QStringList{"none"} + ProofingEngine::languages())
    {
        projectLanguage_->addItem(ProofingEngine::languageName(code), code);
        sceneLanguage_->addItem(ProofingEngine::languageName(code), code);
    }
    const auto project = window_->project_.proofingLanguage;
    if (projectLanguage_->findData(project) < 0)
        projectLanguage_->addItem(project + " (not installed)", project);
    projectLanguage_->setCurrentIndex(projectLanguage_->findData(project));
    const auto *scene = window_->project_.scene(window_->selected_);
    const auto override = scene ? scene->proofingLanguage : QString{};
    if (sceneLanguage_->findData(override) < 0)
        sceneLanguage_->addItem(override + " (not installed)", override);
    sceneLanguage_->setCurrentIndex(sceneLanguage_->findData(override));
    sceneLanguage_->setEnabled(scene);
}
void ProofingController::cancel()
{
    ++generation_;
    ++suggestionGeneration_;
    if (cancelled_)
        cancelled_->store(true);
    queue_.clear();
    debounce_.stop();
    stop_->setEnabled(false);
}
void ProofingController::reset()
{
    cancel();
    reviews_.clear();
    lastTexts_.clear();
    for (auto it = window_->documents_.cbegin(); it != window_->documents_.cend(); ++it)
        lastTexts_.insert(it.key(), it.value()->toPlainText());
    ignored_.clear();
    explicit_ = false;
    updateLanguages();
    populate();
    decorate();
    refresh();
    if (live_->isChecked())
        debounce_.start();
}
void ProofingController::selectionChanged()
{
    if (displayedPath_ != window_->pathId_)
    {
        const bool checking = stop_->isEnabled();
        cancel();
        reviews_.clear();
        manuscript_ = false;
        displayedPath_ = window_->pathId_;
        populate();
        decorate();
        if (checking)
            message_->setText("Reading path changed. Start a new review for this path.");
        if (live_->isChecked())
            debounce_.start();
    }
    updateLanguages();
    if (displayedScene_ != window_->selected_)
    {
        displayedScene_ = window_->selected_;
        if (!manuscript_)
            populate();
    }
}
void ProofingController::attachDocument(QUuid id, QTextDocument *document)
{
    lastTexts_[id] = document->toPlainText();
    connect(document, &QTextDocument::contentsChange, this,
            [this, id, document](int, int, int)
            {
                const auto current = document->toPlainText();
                if (current == lastTexts_.value(id))
                    return;
                lastTexts_[id] = current;
                ignored_.remove(id);
                invalidate(id);
            });
}
void ProofingController::invalidate(QUuid id)
{
    const bool checking = stop_->isEnabled();
    cancel();
    reviews_.remove(id);
    explicit_ = false;
    populate();
    decorate();
    if (checking)
        message_->setText("Text changed. Outdated results were discarded; run the review again when ready.");
    if (live_->isChecked())
        debounce_.start();
}
void ProofingController::refresh()
{
    updateLanguages();
    for (auto *pane : {window_->leftWriter_, window_->rightWriter_})
        for (int i = 0; i < pane->count(); ++i)
            if (auto *editor = pane->editorAt(i); editor && !editor->property("proofingConnected").toBool())
            {
                editor->setProperty("proofingConnected", true);
                editor->setContextMenuPolicy(Qt::CustomContextMenu);
                connect(editor, &QWidget::customContextMenuRequested, this,
                        [this, editor](QPoint p) { contextMenu(editor, p); });
                connect(editor, &QTextEdit::cursorPositionChanged, this, [this] { decorate(); });
                if (auto *manuscript = qobject_cast<ManuscriptEditor *>(editor))
                    connect(manuscript, &ManuscriptEditor::compositionChanged, this,
                            [this](bool composing)
                            {
                                if (!composing && live_->isChecked())
                                    debounce_.start();
                                decorate();
                            });
            }
    decorate();
    if (live_->isChecked() && !explicit_ && !stop_->isEnabled())
        debounce_.start();
}
void ProofingController::start(bool manuscript, bool explicitReview)
{
    for (auto *editor : window_->findChildren<ManuscriptEditor *>())
        if (editor->isComposing())
            return;
    cancel();
    explicit_ = explicitReview;
    manuscript_ = manuscript;
    if (explicit_)
    {
        reviews_.clear();
        populate();
    }
    if (manuscript)
    {
        if (const auto *path = window_->project_.path(window_->pathId_))
            for (const auto &entry : path->scenes)
                queue_ << entry.scene;
    }
    else
    {
        if (explicitReview)
            queue_ << window_->selected_;
        else
            for (auto *pane : {window_->leftWriter_, window_->rightWriter_})
                if (!pane->currentScene().isNull() && !queue_.contains(pane->currentScene()))
                    queue_ << pane->currentScene();
    }
    queue_.removeAll(QUuid{});
    completed_ = 0;
    skipped_ = 0;
    total_ = queue_.size();
    if (queue_.isEmpty())
    {
        message_->setText("No scenes to check in this scope.");
        decorate();
        return;
    }
    stop_->setEnabled(true);
    next();
}
void ProofingController::next()
{
    if (queue_.isEmpty())
    {
        stop_->setEnabled(false);
        decorate();
        populate();
        message_->setText(
            QString("%1 check complete: %2 spelling issue(s).%3")
                .arg(manuscript_ ? "Selected-path manuscript" : "Scene")
                .arg(issues_->count())
                .arg(issues_->count() ? " Select an issue for suggestions." : " No changes were made."));
        if (skipped_)
            message_->setText(message_->text() +
                              QString(" %1 scene(s) skipped: Do not check.").arg(skipped_));
        return;
    }
    const auto id = queue_.takeFirst();
    const auto lang = language(id);
    if (lang == "none" || lang.isEmpty())
    {
        ++completed_;
        ++skipped_;
        if (total_ == 1 && !manuscript_)
        {
            stop_->setEnabled(false);
            message_->setText("Choose a proofing language above. This scene is set to Do not check.");
            return;
        }
        const auto generation = generation_;
        QTimer::singleShot(0, this,
                           [this, generation]
                           {
                               if (generation == generation_)
                                   next();
                           });
        return;
    }
    const auto snapshot = text(id);
    const auto accepted = vocabulary(lang);
    const auto generation = generation_;
    const auto project = window_->project_.id;
    cancelled_ = std::make_shared<std::atomic_bool>(false);
    const auto cancelled = cancelled_;
    message_->setText(QString("Checking scene %1 of %2…").arg(completed_ + 1).arg(total_));
    QPointer<ProofingController> guard(this);
    auto *worker = worker_;
    QMetaObject::invokeMethod(
        worker,
        [guard, worker, generation, project, id, lang, snapshot, accepted, cancelled]
        {
            const auto result = worker->engine.check(snapshot, lang, accepted, cancelled.get());
            if (cancelled->load() || !guard)
                return;
            QMetaObject::invokeMethod(
                guard,
                [guard, generation, project, id, lang, snapshot, result]
                {
                    if (!guard || generation != guard->generation_ ||
                        project != guard->window_->project_.id || lang != guard->language(id) ||
                        snapshot != guard->text(id))
                        return;
                    if (!result.error.isEmpty())
                    {
                        guard->cancel();
                        guard->message_->setText(result.error);
                        return;
                    }
                    auto issues = result.issues;
                    for (int i = issues.size() - 1; i >= 0; --i)
                        if (guard->ignored_.value(id).contains(occurrence(issues[i])))
                            issues.removeAt(i);
                    guard->reviews_[id] = {snapshot, lang, issues};
                    ++guard->completed_;
                    guard->populate();
                    guard->decorate();
                    if (result.truncated)
                    {
                        guard->cancel();
                        guard->message_->setText(
                            "Showing the first 2,000 issues in this scene. Resolve these and check again.");
                        return;
                    }
                    guard->next();
                },
                Qt::QueuedConnection);
        },
        Qt::QueuedConnection);
}
void ProofingController::decorate()
{
    const auto color = ThemeManager::instance().isDark() ? QColor("#F18B82") : QColor("#B3261E");
    for (auto *pane : {window_->leftWriter_, window_->rightWriter_})
        for (int i = 0; i < pane->count(); ++i)
            if (auto *editor = pane->editorAt(i))
            {
                QList<QTextEdit::ExtraSelection> decorations;
                // One composition point: preserve decorations owned by other editor features.
                for (const auto &existing : editor->extraSelections())
                    if (!existing.format.property(QTextFormat::UserProperty + 71).toBool())
                        decorations << existing;
                const auto id = editor->property("sceneId").toUuid();
                const auto review = reviews_.constFind(id);
                auto *manuscript = qobject_cast<ManuscriptEditor *>(editor);
                if (review != reviews_.cend() && review->text == editor->toPlainText() &&
                    (!manuscript || !manuscript->isComposing()))
                {
                    for (const auto &issue : review->issues)
                    {
                        const int caret = editor->textCursor().position();
                        if (!explicit_ && editor->hasFocus() && !editor->textCursor().hasSelection() &&
                            caret >= issue.start && caret <= issue.start + issue.length)
                            continue;
                        QTextEdit::ExtraSelection selection;
                        selection.cursor = QTextCursor(editor->document());
                        selection.cursor.setPosition(issue.start);
                        selection.cursor.setPosition(issue.start + issue.length, QTextCursor::KeepAnchor);
                        selection.format.setUnderlineStyle(QTextCharFormat::SpellCheckUnderline);
                        selection.format.setUnderlineColor(color);
                        selection.format.setProperty(QTextFormat::UserProperty + 71, true);
                        decorations << selection;
                    }
                }
                editor->setExtraSelections(decorations);
            }
}
void ProofingController::populate()
{
    if (updating_)
        return;
    updating_ = true;
    const QSignalBlocker blocker(issues_);
    issues_->clear();
    suggestions_->clear();
    replace_->setEnabled(false);
    ++suggestionGeneration_;
    QList<QUuid> order;
    if (manuscript_)
    {
        if (const auto *path = window_->project_.path(window_->pathId_))
            for (const auto &entry : path->scenes)
                order << entry.scene;
    }
    else
        order << window_->selected_;
    for (const auto &id : order)
    {
        const auto *record = window_->project_.scene(id);
        if (!record)
            continue;
        const auto &scene = *record;
        const auto review = reviews_.constFind(scene.id);
        if (review == reviews_.cend())
            continue;
        for (int i = 0; i < review->issues.size(); ++i)
        {
            auto *item = new QListWidgetItem(review->issues[i].word + " — " + scene.title, issues_);
            item->setData(Qt::UserRole, scene.id);
            item->setData(Qt::UserRole + 1, i);
            item->setToolTip(item->text());
        }
    }
    updating_ = false;
}
bool ProofingController::currentIssue(QUuid &scene, SpellingIssue &issue) const
{
    const auto *item = issues_->currentItem();
    if (!item)
        return false;
    scene = item->data(Qt::UserRole).toUuid();
    const auto review = reviews_.constFind(scene);
    const int index = item->data(Qt::UserRole + 1).toInt();
    if (review == reviews_.cend() || index < 0 || index >= review->issues.size() ||
        review->text != text(scene))
        return false;
    issue = review->issues[index];
    return true;
}
void ProofingController::selectIssue()
{
    suggestions_->clear();
    replace_->setEnabled(false);
    QUuid id;
    SpellingIssue issue;
    if (!currentIssue(id, issue))
        return;
    reveal(id, issue);
    suggest(id, issue,
            [this](QStringList words)
            {
                suggestions_->clear();
                suggestions_->addItems(words);
                replace_->setEnabled(!words.isEmpty());
            });
}
void ProofingController::reveal(QUuid id, const SpellingIssue &issue)
{
    if (!window_->project_.scene(id))
        return;
    window_->setView(0);
    window_->selectScene(id, true);
    if (auto *editor = window_->activeEditor())
    {
        QTextCursor cursor(editor->document());
        cursor.setPosition(issue.start);
        cursor.setPosition(issue.start + issue.length, QTextCursor::KeepAnchor);
        editor->setTextCursor(cursor);
        editor->ensureCursorVisible();
    }
}
void ProofingController::suggest(QUuid id, const SpellingIssue &issue,
                                 std::function<void(QStringList)> completed)
{
    const auto serial = ++suggestionGeneration_;
    const auto generation = generation_;
    const auto snapshot = text(id), lang = language(id);
    auto *worker = worker_;
    QPointer<ProofingController> guard(this);
    QMetaObject::invokeMethod(
        worker,
        [guard, worker, id, issue, lang, snapshot, serial, generation, completed]
        {
            QString error;
            const auto words = worker->engine.suggestions(issue.word, lang, error);
            if (!guard)
                return;
            QMetaObject::invokeMethod(
                guard,
                [guard, id, snapshot, serial, generation, words, error, completed]
                {
                    if (!guard || generation != guard->generation_ ||
                        serial != guard->suggestionGeneration_ || snapshot != guard->text(id))
                        return;
                    if (!error.isEmpty())
                        guard->message_->setText(error);
                    completed(words);
                },
                Qt::QueuedConnection);
        },
        Qt::QueuedConnection);
}
void ProofingController::replace(QUuid id, const SpellingIssue &issue, const QString &replacement)
{
    const auto current = text(id);
    if (!reviews_.contains(id) || reviews_.value(id).text != current)
        return;
    if (replacement.isEmpty() || current.mid(issue.start, issue.length) != issue.word)
        return;
    auto *document = window_->document(id);
    if (!document)
        return;
    QTextCursor cursor(document);
    cursor.setPosition(issue.start);
    cursor.setPosition(issue.start + 1, QTextCursor::KeepAnchor);
    const auto format = cursor.charFormat();
    cursor.setPosition(issue.start);
    cursor.setPosition(issue.start + issue.length, QTextCursor::KeepAnchor);
    cursor.beginEditBlock();
    cursor.insertText(replacement, format);
    cursor.endEditBlock();
    reveal(id, {issue.start, int(replacement.size()), replacement});
}
void ProofingController::ignore(QUuid id, const SpellingIssue &issue, int scope)
{
    if (!reviews_.contains(id) || reviews_.value(id).text != text(id) ||
        text(id).mid(issue.start, issue.length) != issue.word)
        return;
    if (scope == 0)
        ignored_[id].insert(occurrence(issue));
    else if (scope == 1)
    {
        if (!window_->project_.proofingWords.contains(issue.word))
        {
            auto candidate = window_->project_;
            candidate.proofingWords << issue.word;
            QString error;
            if (!candidate.validate(error))
            {
                message_->setText("The word was not added: " + error);
                return;
            }
            window_->project_.proofingWords << issue.word;
            window_->changed();
        }
    }
    else
    {
        QSettings settings;
        const auto name = "proofing/personal/" + language(id);
        auto words = settings.value(name).toStringList();
        if (!words.contains(issue.word))
            words << issue.word;
        settings.setValue(name, words);
        settings.sync();
        if (settings.status() != QSettings::NoError)
        {
            message_->setText("Could not save the personal dictionary. The project text is unchanged.");
            return;
        }
    }
    if (scope == 0)
    {
        auto &review = reviews_[id];
        for (int i = review.issues.size() - 1; i >= 0; --i)
            if (occurrence(review.issues[i]) == occurrence(issue))
                review.issues.removeAt(i);
    }
    else
        for (auto it = reviews_.begin(); it != reviews_.end(); ++it)
        {
            if (scope == 2 && it->language != language(id))
                continue;
            for (int i = it->issues.size() - 1; i >= 0; --i)
                if (key(it->issues[i].word) == key(issue.word))
                    it->issues.removeAt(i);
        }
    // Invalidate in-flight work carrying an older vocabulary snapshot.
    cancel();
    populate();
    decorate();
}
void ProofingController::contextMenu(QTextEdit *editor, QPoint position)
{
    auto *menu = editor->createStandardContextMenu(position);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto id = editor->property("sceneId").toUuid();
    const int at = editor->cursorForPosition(position).position();
    const auto review = reviews_.constFind(id);
    if (review != reviews_.cend() && review->text == editor->toPlainText())
        for (const auto &issue : review->issues)
            if (at >= issue.start && at < issue.start + issue.length)
            {
                auto *first = menu->actions().isEmpty() ? nullptr : menu->actions().first();
                auto *suggestions = new QMenu("Spelling: " + issue.word, menu);
                menu->insertMenu(first, suggestions);
                menu->insertSeparator(first);
                auto *waiting = suggestions->addAction("Looking up suggestions…");
                waiting->setEnabled(false);
                QPointer<QMenu> submenu(suggestions);
                suggest(id, issue,
                        [this, submenu, id, issue](QStringList words)
                        {
                            if (!submenu)
                                return;
                            submenu->clear();
                            if (words.isEmpty())
                                submenu->addAction("No suggestions")->setEnabled(false);
                            for (const auto &word : words)
                                submenu->addAction(word, this,
                                                   [this, id, issue, word] { replace(id, issue, word); });
                            submenu->addSeparator();
                            submenu->addAction("Ignore once", this,
                                               [this, id, issue] { ignore(id, issue, 0); });
                            submenu->addAction("Ignore in this project", this,
                                               [this, id, issue] { ignore(id, issue, 1); });
                            submenu->addAction("Add to personal dictionary", this,
                                               [this, id, issue] { ignore(id, issue, 2); });
                        });
                break;
            }
    menu->popup(editor->viewport()->mapToGlobal(position));
}
} // namespace folimere

#include "ProofingController.moc"
