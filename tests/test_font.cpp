#include "draw.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QRawFont>
#include <QTextLayout>
#include <set>
#include <cstdio>

// Offscreen with an empty system font directory. Check the actual font data
// instead of letting Qt silently substitute a developer machine's CJK font.
int main(int argc,char** argv){
    QApplication app(argc,argv);
    if(argc!=2)return 2;
    post::Window probe("");
    QFile file(":/rail/fusion.ttf");
    if(!file.open(QIODevice::ReadOnly))return 3;
    QRawFont font(file.readAll(),24);
    QFile symbols(":/rail/symbols.ttf");
    if(!symbols.open(QIODevice::ReadOnly))return 9;
    QRawFont supplement(symbols.readAll(),24);
    if(!font.isValid()||!supplement.isValid())return 4;
    QDir source(app.arguments().at(1));
    std::set<unsigned> chars;
    for(const auto& name:source.entryList({"*.cpp","*.h"},QDir::Files)){
        QFile f(source.filePath(name));
        if(!f.open(QIODevice::ReadOnly))return 5;
        for(auto ch:QString::fromUtf8(f.readAll()).toUcs4()){
            if(ch==0xfffd)return 6;
            if(ch>=0x80)chars.insert(ch);
        }
    }
    if(chars.size()<500)return 7;
    int missing=0;
    for(unsigned ch:chars)if(!font.supportsCharacter(ch)&&!supplement.supportsCharacter(ch)){
        std::fprintf(stderr,"Missing U+%04X\n",ch);++missing;
    }
    auto body=post::paint::font(20);
    if(!QFontMetrics(body).inFont(QChar(u'邮')))return 8;
    QString text;
    for(auto ch:chars)text+=QChar(char16_t(ch));
    for(int family:{0,1,2}){
        QTextLayout line(text,post::paint::font(24,true,family));
        line.beginLayout();
        auto run=line.createLine();run.setLineWidth(200000.);
        line.endLayout();
        int count=0;
        for(auto& row:line.glyphRuns()){
            if(row.glyphIndexes().contains(0u)){
                std::fprintf(stderr,"Missing shaped glyph with family %d (%s)\n",family,qPrintable(row.rawFont().familyName()));
                return 10;
            }
            count+=row.glyphIndexes().size();
        }
        if(count<text.size()-3)return 11;
    }
    std::printf("Bundled glyphs checked: %d distinct non-ASCII characters, %d missing. Body: %s\n",
        int(chars.size()),missing,qPrintable(body.family()));
    return missing?1:0;
}
