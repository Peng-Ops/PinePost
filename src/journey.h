#pragma once
#include <QString>
#include <QStringList>
#include "game.h"
namespace post {
struct Stop {
    QString name,time,topic;
    int speaker;
    QString arrival,reply,postscript,postmark;
};
const Stop& stop(int chapter);
QString speaker(int n);
QString jobTitle(int m);
QString where(int m);
int firstOf(int chapter);
int countIn(int chapter);
QString insight(Puzzle p);
QString prompt(Puzzle p);
QString workshopBrief(const Level& l,const Sample& s);
QString workshopHint(const Level& l,const Sample& s);
QString targetOf(const Level& l,const Sample& s);
QString sampleText(const Level& l,const Sample& s);
QString sampleGuide(const Level& l);
QString decodeSample(const Level& l,const QString& text,Sample& result);
} // namespace post
