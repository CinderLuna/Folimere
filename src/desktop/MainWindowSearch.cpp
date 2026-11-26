// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#include "application/Search.h"
#include "desktop/MainWindow.h"
#include <QAbstractItemView>
#include <QAction>
#include <QCompleter>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QScopedValueRollback>
#include <QStandardItemModel>
#include <QTabBar>
#include <QTextDocument>
#include <QTextEdit>
#include <utility>

namespace folimere
{
namespace
{
class SearchCompleter : public QCompleter
{
    Q_OBJECT
  public:
    using QCompleter::QCompleter;
    // Selecting a result opens a scene; it must not replace the query with its
    // multiline display text and schedule a second unrelated search.
    QString pathFromIndex(const QModelIndex &index) const override
    {
        Q_UNUSED(index);
        auto *line = qobject_cast<QLineEdit *>(widget());
        return line ? line->text() : QString();
    }
};
} // namespace
void MainWindow::setupSearch()
{
    searchModel_ = new QStandardItemModel(this);
    searchModel_->setObjectName("projectSearchResults");
    searchCompleter_ = new SearchCompleter(searchModel_, this);
    searchCompleter_->setCompletionMode(QCompleter::UnfilteredPopupCompletion);
    searchCompleter_->setMaxVisibleItems(7);
    search_->setCompleter(searchCompleter_);
    searchCompleter_->popup()->setObjectName("searchResults");
    searchCompleter_->popup()->setMinimumWidth(430);
    searchTimer_.setSingleShot(true);
    searchTimer_.setInterval(180);
    connect(search_, &QLineEdit::textChanged, this,
            [this]
            {
                if (activatingSearchResult_)
                    return;
                searchCompleter_->popup()->hide();
                searchModel_->clear();
                searchTimer_.stop();
                if (!search_->text().isEmpty())
                    searchTimer_.start();
            });
    connect(&searchTimer_, &QTimer::timeout, this, &MainWindow::updateSearch);
    connect(searchCompleter_, qOverload<const QModelIndex &>(&QCompleter::activated), this,
            &MainWindow::openSearchHit);
    // QLineEdit also consumes activated(QString) after the index signal and
    // can reinsert the completed query (notably when opening a character).
    // Queue final cleanup after all completion handlers, including connections
    // QLineEdit may install on focus. Do not erase a newer, different query.
    connect(
        searchCompleter_, qOverload<const QString &>(&QCompleter::activated), this,
        [this](const QString &completed)
        {
            if (!search_->text().isEmpty() && search_->text() != completed)
                return;
            searchTimer_.stop();
            searchCompleter_->popup()->hide();
            const QScopedValueRollback<bool> activating(activatingSearchResult_, true);
            search_->clear();
        },
        Qt::QueuedConnection);
    auto *focus = new QAction("Search project", this);
    focus->setObjectName("searchProject");
    focus->setAutoRepeat(false);
    focus->setShortcut(QKeySequence("Ctrl+K"));
    addAction(focus);
    connect(focus, &QAction::triggered, this,
            [this]
            {
                search_->setFocus();
                search_->selectAll();
                if (!search_->text().isEmpty())
                    updateSearch();
            });
    connect(search_, &QLineEdit::returnPressed, this,
            [this]
            {
                if (!search_->text().trimmed().isEmpty() && !searchCompleter_->popup()->isVisible())
                {
                    searchTimer_.stop();
                    updateSearch();
                    if (searchModel_->rowCount())
                        openSearchHit(searchModel_->index(0, 0));
                }
            });
}
void MainWindow::updateSearch()
{
    searchModel_->clear();
    const auto query = search_->text().trimmed();
    if (query.size() < 2)
    {
        searchCompleter_->popup()->hide();
        return;
    }
    QVector<SearchEntry> entries;
    for (const auto &s : std::as_const(project_.scenes))
    {
        QString prose;
        if (documents_.contains(s.id))
            prose = documents_[s.id]->toPlainText();
        else
        {
            if (!searchTextCache_.contains(s.id))
            {
                QTextDocument document;
                document.setHtml(s.html);
                searchTextCache_[s.id] = document.toPlainText();
            }
            prose = searchTextCache_.value(s.id);
        }
        entries << SearchEntry{s.id, s.title, prose, s.synopsis, s.notes};
    }
    const auto hits = searchScenes(entries, query);
    const auto characterHits = searchCharacters(project_.characters, query);
    for (const auto &hit : characterHits)
    {
        auto *item = new QStandardItem(hit.title + "\nCharacter · " + hit.field + " · " + hit.excerpt);
        item->setData(hit.id, Qt::UserRole);
        item->setData(hit.field, Qt::UserRole + 1);
        item->setData(query, Qt::UserRole + 2);
        item->setData(true, Qt::UserRole + 3);
        item->setSizeHint(QSize(430, 64));
        searchModel_->appendRow(item);
    }
    for (const auto &hit : hits)
    {
        if (searchModel_->rowCount() >= 50)
            break;
        auto *item = new QStandardItem(hit.title + "\n" + hit.field + " · " + hit.excerpt);
        item->setData(hit.id, Qt::UserRole);
        item->setData(hit.field, Qt::UserRole + 1);
        item->setData(query, Qt::UserRole + 2);
        item->setSizeHint(QSize(430, 64));
        searchModel_->appendRow(item);
    }
    if (hits.isEmpty() && characterHits.isEmpty())
    {
        auto *item = new QStandardItem(
            "No matches across this project. Try another name or phrase (at least 2 characters).");
        item->setEnabled(false);
        searchModel_->appendRow(item);
    }
    if (search_->hasFocus())
    {
        searchCompleter_->setCompletionPrefix({});
        searchCompleter_->complete();
    }
}
void MainWindow::openSearchHit(const QModelIndex &index)
{
    const auto id = index.data(Qt::UserRole).toUuid();
    const bool characterHit = index.data(Qt::UserRole + 3).toBool();
    if (id.isNull() || (characterHit ? !project_.character(id) : !project_.scene(id)))
        return;
    const auto field = index.data(Qt::UserRole + 1).toString(),
               query = index.data(Qt::UserRole + 2).toString();
    searchCompleter_->popup()->hide();
    searchTimer_.stop();
    {
        // Keep Qt's textChanged observers alive (including clear-button fade),
        // suppressing only our own search refresh during result activation.
        const QScopedValueRollback<bool> activating(activatingSearchResult_, true);
        search_->clear();
    }
    if (characterHit)
    {
        openCharacter(id);
        return;
    }
    setView(0);
    selectScene(id, true);
    if (field == "Manuscript")
    {
        auto *editor = activeEditor();
        if (!editor)
            return;
        const auto cursor = editor->document()->find(query);
        if (!cursor.isNull())
        {
            editor->setTextCursor(cursor);
            editor->ensureCursorVisible();
        }
    }
    else if (field == "Notes" || field == "Synopsis")
    {
        setInspectorVisible(true);
        inspectorTabs_->setCurrentIndex(0);
        auto *editor = field == "Notes" ? notes_ : synopsis_;
        editor->setFocus();
        auto cursor = editor->textCursor();
        cursor.movePosition(QTextCursor::Start);
        editor->setTextCursor(cursor);
        editor->find(query);
    }
    else
    {
        setInspectorVisible(true);
        inspectorTabs_->setCurrentIndex(0);
        title_->setFocus();
        title_->selectAll();
    }
}
} // namespace folimere

#include "MainWindowSearch.moc"
