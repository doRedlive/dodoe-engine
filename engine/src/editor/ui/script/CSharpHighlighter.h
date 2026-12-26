// do@Redlive
#pragma once
#include "dopch.h"

#include <QSyntaxHighlighter>

#include <QHash>
#include <QRegularExpression>
#include <QString>
#include <QTextCharFormat>
#include <QVector>

#include "ui/script/ScriptLanguage.h"

class QTextDocument;

namespace cakery {

class CSharpHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    enum class Token {
        Plain,
        Comment,
        String,
        Number,
        Keyword,
        Type,
        Literal,
        Preprocessor,
        Attribute,
        TypeName,
        Function
    };

    explicit CSharpHighlighter(QTextDocument* document,
                               ScriptLanguage language = ScriptLanguage::CSharp);

protected:
    void highlightBlock(const QString& text) override;

private:
    enum BlockState {
        StateNormal = 0,
        StateBlockComment = 1,
        StateVerbatimString = 2,
        StateTripleSingle = 3,
        StateTripleDouble = 4
    };

    void highlightCSharpBlock(const QString& text);
    void highlightLuaBlock(const QString& text);
    void highlightPythonBlock(const QString& text);
    void formatRange(int start, int length, Token token);

    ScriptLanguage m_language;
    QHash<QString, Token> m_keywords;
    QTextCharFormat m_formats[11];
    QRegularExpression m_attributeRegex;
    QRegularExpression m_preprocessorRegex;
};

} // namespace cakery
