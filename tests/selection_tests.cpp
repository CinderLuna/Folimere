#include "application/Editing.h"
#include "desktop/EditorZoom.h"
#include "desktop/FormattingToolbar.h"
#include "desktop/ManuscriptEditor.h"
#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QFileInfo>
#include <QFontDatabase>
#include <QImage>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTextTable>
#include <QtTest>

namespace
{
void prepare(QTextEdit &editor, const QString &text)
{
    QPalette palette;
    palette.setColor(QPalette::Base, QColor("#202122"));
    palette.setColor(QPalette::Text, QColor("#eeeeee"));
    palette.setColor(QPalette::Highlight, QColor("#2277dd"));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    editor.setPalette(palette);
    editor.setFont(QFont("Arial", 14));
    editor.resize(440, 200);
    editor.setPlainText(text);
    editor.show();
}
void select(QTextEdit &editor, int start, int end)
{
    auto cursor = editor.textCursor();
    cursor.setPosition(start);
    cursor.setPosition(end, QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
}
QImage render(QTextEdit &editor)
{
    editor.activateWindow();
    editor.setFocus();
    QCoreApplication::processEvents();
    QImage image(editor.viewport()->size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    editor.viewport()->render(&image);
    return image;
}
QRect inkBounds(const QImage &image)
{
    QRect bounds;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
        {
            const auto color = image.pixelColor(x, y);
            if (color.red() > 180 && color.green() > 180 && color.blue() > 180)
                bounds = bounds.united(QRect(x, y, 1, 1));
        }
    return bounds;
}
} // namespace
class SelectionTests : public QObject
{
    Q_OBJECT
  private slots:
    void initTestCase()
    {
#ifdef Q_OS_WIN
        const auto font = qEnvironmentVariable("WINDIR") + "/Fonts/arial.ttf";
        if (QFileInfo::exists(font))
            QVERIFY(QFontDatabase::addApplicationFont(font) >= 0);
#endif
    }
    void roundingIsVisibleWithoutEditingTheDocumentOrCursor()
    {
        QTextEdit native;
        folimere::ManuscriptEditor rounded;
        const QString text = "      a sample selection with spaces";
        prepare(native, text);
        prepare(rounded, text);
        select(native, 2, 20);
        select(rounded, 2, 20);
        QCoreApplication::processEvents();
        auto start = rounded.textCursor();
        start.setPosition(2);
        const auto corner = rounded.cursorRect(start).topLeft();
        const auto html = rounded.toHtml();
        const auto position = rounded.textCursor().position();
        const auto anchor = rounded.textCursor().anchor();
        const bool modified = rounded.document()->isModified();
        QSignalSpy documentChanged(rounded.document(), &QTextDocument::contentsChanged);
        QSignalSpy cursorChanged(&rounded, &QTextEdit::cursorPositionChanged);
        const auto plain = render(native), soft = render(rounded);
        QVERIFY(plain != soft);
        QCOMPARE(plain.pixelColor(corner), QColor("#2277dd"));
        const auto roundedCorner = soft.pixelColor(corner);
        const auto base = QColor("#202122");
        QVERIFY(qAbs(roundedCorner.red() - base.red()) + qAbs(roundedCorner.green() - base.green()) +
                    qAbs(roundedCorner.blue() - base.blue()) <
                16);
        QCOMPARE(soft.pixelColor(corner + QPoint(4, 4)), plain.pixelColor(corner + QPoint(4, 4)));
        QCOMPARE(rounded.toHtml(), html);
        QCOMPARE(rounded.textCursor().position(), position);
        QCOMPARE(rounded.textCursor().anchor(), anchor);
        QCOMPARE(rounded.document()->isModified(), modified);
        QCOMPARE(documentChanged.count(), 0);
        QCOMPARE(cursorChanged.count(), 0);
    }
    void wrappedAndScrolledSelectionsRetainNativeTextOperations()
    {
        folimere::ManuscriptEditor editor;
        QString text;
        for (int i = 0; i < 80; ++i)
            text += QString("Line %1: a sentence long enough to wrap inside the editor viewport.\n").arg(i);
        prepare(editor, text);
        select(editor, 4, text.size() - 20);
        editor.verticalScrollBar()->setValue(editor.verticalScrollBar()->maximum());
        const auto selection = editor.textCursor().selectedText();
        const auto html = editor.toHtml();
        render(editor);
        QCOMPARE(editor.textCursor().selectedText(), selection);
        QCOMPARE(editor.toHtml(), html);
        editor.insertPlainText("replacement");
        editor.undo();
        QCOMPARE(editor.toHtml(), html);
    }
    void bidirectionalTextKeepsNativeSelectionGeometry()
    {
        QTextEdit native;
        folimere::ManuscriptEditor rounded;
        const QString text = QString::fromUtf8("English \xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d English");
        prepare(native, text);
        prepare(rounded, text);
        select(native, 2, text.size() - 2);
        select(rounded, 2, text.size() - 2);
        QCoreApplication::processEvents();
        QCOMPARE(render(rounded), render(native));
    }
    void dpiZoomLeavesDocumentFormattingUntouched()
    {
        QTextEdit editor;
        prepare(editor, "Zoom test");
        editor.setHtml("<p style='font-size:20pt'>A zoom test with explicit formatting</p>");
        QCoreApplication::processEvents();
        const auto html = editor.toHtml();
        const int height = editor.cursorRect().height();
        QSignalSpy changed(editor.document(), &QTextDocument::contentsChanged);
        folimere::applyEditorZoom(editor.document(), 200, editor.logicalDpiX(), editor.logicalDpiY());
        QCoreApplication::processEvents();
        QVERIFY(editor.cursorRect().height() >= height * 1.8);
        QCOMPARE(editor.toHtml(), html);
        QCOMPARE(changed.count(), 0);
        folimere::applyEditorZoom(editor.document(), 100, editor.logicalDpiX(), editor.logicalDpiY());
        QCoreApplication::processEvents();
        QCOMPARE(editor.cursorRect().height(), height);
    }
    void zoomEnlargesRenderedGlyphs_data()
    {
        QTest::addColumn<QString>("html");
        QTest::newRow("default prose") << QString("<p>Ag</p>");
        QTest::newRow("explicit point font") << QString("<p style='font-size:20pt;color:#eeeeee'>Ag</p>");
    }
    void zoomEnlargesRenderedGlyphs()
    {
        QFETCH(QString, html);
        folimere::ManuscriptEditor editor;
        prepare(editor, "Ag");
        editor.setReadOnly(true);
        editor.setHtml(html);
        QCOMPARE(editor.viewport()->cursor().shape(), Qt::IBeamCursor);
        const auto original = editor.toHtml();
        const auto initial = inkBounds(render(editor));
        QVERIFY(!initial.isEmpty());
        folimere::applyEditorZoom(editor.document(), 200, editor.logicalDpiX(), editor.logicalDpiY());
        editor.setViewZoom(200);
        const auto enlarged = inkBounds(render(editor));
        QVERIFY2(enlarged.height() > initial.height() * 1.5,
                 "Zoom must enlarge rendered glyphs, not just line boxes.");
        QCOMPARE(editor.toHtml(), original);
        folimere::applyEditorZoom(editor.document(), 100, editor.logicalDpiX(), editor.logicalDpiY());
        editor.setViewZoom(100);
        QCOMPARE(inkBounds(render(editor)), initial);
    }
    void paragraphHeadingsEnlargePixelSizedTextAndUndoAsOneChange()
    {
        folimere::ManuscriptEditor editor;
        prepare(editor, "Ag");
        editor.setReadOnly(true);
        editor.setHtml("<p><span style='font-size:20px;color:#eeeeee;font-style:italic'>Ag</span></p>");
        auto cursor = editor.textCursor();
        cursor.movePosition(QTextCursor::End);
        editor.setTextCursor(cursor);
        const auto original = editor.toHtml();
        const auto initial = inkBounds(render(editor));
        folimere::FormattingToolbar toolbar;
        toolbar.setEditor(&editor);
        auto *h1 = toolbar.findChild<QAction *>("paragraphHeading1");
        auto *h2 = toolbar.findChild<QAction *>("paragraphHeading2");
        auto *body = toolbar.findChild<QAction *>("paragraphBody");
        editor.selectAll();
        h1->trigger();
        QCOMPARE(editor.textCursor().blockFormat().headingLevel(), 1);
        QCOMPARE(editor.currentCharFormat().fontPointSize(), 22.0);
        QVERIFY(!editor.currentCharFormat().hasProperty(QTextFormat::FontPixelSize));
        QVERIFY(editor.currentCharFormat().fontItalic());
        QVERIFY(h1->isChecked());
        const auto heading1 = inkBounds(render(editor));
        QVERIFY(heading1.height() > initial.height());
        editor.undo();
        QCOMPARE(editor.toHtml(), original);
        editor.selectAll();
        h2->trigger();
        const auto heading2 = inkBounds(render(editor));
        QCOMPARE(editor.textCursor().blockFormat().headingLevel(), 2);
        QCOMPARE(editor.currentCharFormat().fontPointSize(), 18.0);
        QVERIFY(heading2.height() > initial.height());
        QVERIFY(heading2.height() < heading1.height());
        editor.selectAll();
        body->trigger();
        QCOMPARE(editor.textCursor().blockFormat().headingLevel(), 0);
        QCOMPARE(editor.currentCharFormat().fontPointSize(), 14.0);
        QVERIFY(inkBounds(render(editor)).height() < heading2.height());
    }
    void headingPresetsPreserveExplicitBoldChoice()
    {
        folimere::ManuscriptEditor editor;
        prepare(editor, "Normal bold");
        QTextCursor bold(editor.document());
        bold.setPosition(7);
        bold.setPosition(11, QTextCursor::KeepAnchor);
        QTextCharFormat format;
        format.setFontWeight(QFont::Bold);
        bold.mergeCharFormat(format);
        folimere::FormattingToolbar toolbar;
        toolbar.setEditor(&editor);
        for (const auto &name : {"paragraphHeading1", "paragraphHeading2", "paragraphBody"})
        {
            editor.selectAll();
            auto *action = toolbar.findChild<QAction *>(name);
            action->trigger();
            QTextCursor probe(editor.document());
            probe.setPosition(3);
            QCOMPARE(probe.charFormat().fontWeight(), int(QFont::Normal));
            probe.setPosition(10);
            QCOMPARE(probe.charFormat().fontWeight(), int(QFont::Bold));
            editor.setTextCursor(probe);
            action->trigger();
            QCOMPARE(editor.currentCharFormat().fontWeight(), int(QFont::Bold));
            QVERIFY(action->isChecked());
            probe.setPosition(3);
            editor.setTextCursor(probe);
            action->trigger();
            QCOMPARE(editor.currentCharFormat().fontWeight(), int(QFont::Normal));
            QVERIFY(action->isChecked());
        }
    }
    void backwardSearchAndPlainImportPreserveTheirRequestedSemantics()
    {
        QTextDocument document;
        document.setPlainText("one two one");
        const auto matches = folimere::findMatches(document, "one", QTextDocument::FindBackward);
        QCOMPARE(matches.size(), 2);
        QCOMPARE(matches[0].start, 8);
        QCOMPARE(matches[1].start, 0);
        const QString text = "  first line  \r\n\r\nlast line  \r\n";
        const auto whole = folimere::importSections(text, false);
        QCOMPARE(whole, QStringList{"  first line  \n\nlast line  \n"});
        const auto split = folimere::importSections("  indented  \n***\n\nsecond  \n", true);
        QCOMPARE(split, (QStringList{"  indented  ", "\nsecond  \n"}));
        auto project = folimere::Project::blank();
        QString error;
        const auto ids = folimere::importPlainText(project, project.paths[0].id, project.scenes[0].id,
                                                   "Indented import", text, false, error);
        QCOMPARE(ids.size(), 1);
        QTextDocument imported;
        imported.setHtml(project.scene(ids[0])->html);
        QCOMPARE(imported.toPlainText(), whole[0]);
    }
    void fontSizeReplacesPixelOverridesOnlyInTheSelectedRuns()
    {
        folimere::ManuscriptEditor editor;
        prepare(editor, "");
        editor.setReadOnly(true);
        editor.setHtml("<p><span style='font-size:12px'>Outside </span><span "
                       "style='font-size:20px;font-style:italic'>Ag</span><span "
                       "style='font-size:20px;font-weight:bold'>Bx</span></p>");
        const auto original = editor.toHtml();
        select(editor, 8, 12);
        folimere::FormattingToolbar toolbar;
        toolbar.setEditor(&editor);
        auto *size = toolbar.findChild<QSpinBox *>("fontSize");
        QCOMPARE(size->value(), qRound(20 * 72.0 / editor.logicalDpiY()));
        const auto initialInk = inkBounds(render(editor));
        size->setValue(28);
        QVERIFY(inkBounds(render(editor)).height() > initialInk.height());
        QCOMPARE(editor.textCursor().selectionStart(), 8);
        QCOMPARE(editor.textCursor().selectionEnd(), 12);
        QTextCursor probe(editor.document());
        probe.setPosition(9);
        QCOMPARE(probe.charFormat().fontPointSize(), 28.0);
        QVERIFY(!probe.charFormat().hasProperty(QTextFormat::FontPixelSize));
        QVERIFY(probe.charFormat().fontItalic());
        probe.setPosition(11);
        QCOMPARE(probe.charFormat().fontWeight(), int(QFont::Bold));
        probe.setPosition(3);
        QCOMPARE(probe.charFormat().intProperty(QTextFormat::FontPixelSize), 12);
        editor.undo();
        QCOMPARE(editor.toHtml(), original);
        auto insertion = editor.textCursor();
        insertion.setPosition(9);
        editor.setTextCursor(insertion);
        toolbar.setEditor(&editor);
        const auto unchanged = editor.toHtml();
        size->setValue(30);
        QCOMPARE(editor.toHtml(), unchanged);
        QCOMPARE(editor.currentCharFormat().fontPointSize(), 30.0);
        QVERIFY(!editor.currentCharFormat().hasProperty(QTextFormat::FontPixelSize));
    }
    void paragraphStyleRespectsSelectionAndEmptyParagraphTyping()
    {
        folimere::ManuscriptEditor editor;
        prepare(editor, "First paragraph\nSecond paragraph");
        folimere::FormattingToolbar toolbar;
        toolbar.setEditor(&editor);
        select(editor, 2, 5);
        toolbar.findChild<QAction *>("paragraphHeading1")->trigger();
        QCOMPARE(editor.textCursor().selectionStart(), 2);
        QCOMPARE(editor.textCursor().selectionEnd(), 5);
        QTextCursor beginning(editor.document());
        QVERIFY(beginning.charFormat().fontPointSize() != 22.0);
        QCOMPARE(beginning.blockFormat().headingLevel(), 0);
        QTextCursor selected(editor.document());
        selected.setPosition(3);
        QCOMPARE(selected.charFormat().fontPointSize(), 22.0);
        QTextCursor following(editor.document());
        following.setPosition(8);
        QVERIFY(following.charFormat().fontPointSize() != 22.0);
        beginning.movePosition(QTextCursor::NextBlock);
        QCOMPARE(beginning.blockFormat().headingLevel(), 0);
        editor.clear();
        toolbar.setEditor(&editor);
        toolbar.findChild<QAction *>("paragraphHeading2")->trigger();
        editor.insertPlainText("New heading");
        QCOMPARE(editor.textCursor().blockFormat().headingLevel(), 0);
        QCOMPARE(editor.currentCharFormat().fontPointSize(), 18.0);
    }
    void unselectedStyleClicksOnlyChangeFutureTyping()
    {
        folimere::ManuscriptEditor editor;
        prepare(editor, "Existing words remain intact");
        auto cursor = editor.textCursor();
        cursor.setPosition(4);
        editor.setTextCursor(cursor);
        folimere::FormattingToolbar toolbar;
        toolbar.setEditor(&editor);
        const auto original = editor.toHtml();
        const bool modified = editor.document()->isModified();
        const bool undo = editor.document()->isUndoAvailable();
        QSignalSpy changes(editor.document(), &QTextDocument::contentsChanged);
        for (const auto &name : {"paragraphHeading1", "paragraphBody", "paragraphHeading2"})
        {
            toolbar.findChild<QAction *>(name)->trigger();
            QCOMPARE(editor.toHtml(), original);
            QCOMPARE(editor.textCursor().position(), 4);
            QVERIFY(!editor.textCursor().hasSelection());
            QCOMPARE(editor.document()->isModified(), modified);
            QCOMPARE(editor.document()->isUndoAvailable(), undo);
        }
        QCOMPARE(changes.count(), 0);
        QCOMPARE(editor.currentCharFormat().fontPointSize(), 18.0);
        editor.insertPlainText("Z");
        QTextCursor inserted(editor.document());
        inserted.setPosition(5);
        QCOMPARE(inserted.charFormat().fontPointSize(), 18.0);
        inserted.setPosition(3);
        QVERIFY(inserted.charFormat().fontPointSize() != 18.0);
        editor.undo();
        QCOMPARE(editor.toHtml(), original);
    }
};
QTEST_MAIN(SelectionTests)
#include "selection_tests.moc"
