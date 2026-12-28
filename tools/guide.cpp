#include "journey.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStringConverter>
#include <QTextStream>
#include <cstdio>
using namespace post;
namespace {
QString clean(QString text){
    return text.replace("|","\\|").replace("\n"," ").simplified();
}
void write(const QString& path,const QString& contents,bool check){
    auto data=contents.toUtf8();
    if(check){
        QFile f(path);
        if(!f.open(QIODevice::ReadOnly)||f.readAll().replace("\r\n","\n")!=data)
            qFatal("Outdated game guide: %s",qPrintable(path));
        return;
    }
    QSaveFile f(path);
    if(!f.open(QIODevice::WriteOnly)||f.write(data)!=data.size()||!f.commit())qFatal("Could not write guide");
}
}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    if(argc<2){std::puts("guide <docs> [--check]");return 1;}
    QDir root(app.arguments().at(1));
    bool check=app.arguments().contains("--check");
    if(!check&&!root.mkpath("."))return 2;
    QString table,cards,lab;
    QTextStream out(&table),ops(&cards),input(&lab);
    const auto& list=levels();
    int tests=0;
    for(auto& l:list)tests+=int(l.samples.size());
    out<<"# 夜邮时刻表\n\n一共 12 站、"<<list.size()<<" 项委托、"<<tests<<" 组主线样例，共可获得 "<<list.size()*3<<" 颗星。\n\n"
       <<"一份程序通过本关全部样例，取得第一颗星。另两颗分别考查行数与效率，按表内上限独立判定。效率只看第一组标准样例。点击标题画面的「自由工坊」可直接选择任意关卡。\n\n"
       <<"[指令索引](CARDS.md) · [工坊数据册](SAMPLES.md) · [返回说明](../README.md)\n";
    ops<<"# 随车指令索引\n\n按首次出现的委托排序。同一张卡在不同关卡可以重复使用。参数栏写「行号」时，程序中的第一行为 01。\n\n"
       <<"|首见|指令|标记|参数|作用|\n|---|---|---|---|---|\n";
    input<<"# 工坊数据册\n\n按 E 打开当前关的编辑框，把对应小节中的数据粘贴进去。按 Ctrl + Enter 应用，Esc 取消。每节收录第一组标准数据，穿插需要多个空格或换行的格式。\n\n";
    QStringList type{"无","行号","节点或当前游标","线路","相邻位置","前驱编号","对象编号","相对位置"};
    std::set<Op> seen;
    for(int m=0;m<int(list.size());++m){
        const auto& l=list[m];
        auto& ch=stop(l.chapter);
        if(firstOf(l.chapter)==m){
            out<<"\n## "<<l.chapter<<"　"<<ch.name<<"　"<<ch.time<<"　"<<ch.topic<<"\n\n"
               <<"|委托|知识点|目标|样例|行数|效率|\n|---|---|---|---:|---:|---|\n";
        }
        out<<"|"<<jobTitle(m)<<"|"<<clean(l.topic)<<"|"<<clean(l.brief)<<"|"<<l.samples.size()<<"|"
           <<l.parLines<<"|"<<metric(l)<<" ≤ "<<l.parWork<<"|\n";
        input<<"## "<<jobTitle(m)<<"\n\n"<<sampleGuide(l)<<"\n\n```text\n"
             <<sampleText(l,l.samples.front())<<"\n```\n\n";
        for(auto op:l.palette)if(seen.insert(op).second){
            auto& d=def(op);
            ops<<"|"<<where(m)<<"|"<<clean(d.name)<<"|`"<<clean(d.code)<<"`|"<<type.at(int(d.arg))<<"|"<<clean(d.help)<<"|\n";
        }
    }
    out.flush();ops.flush();input.flush();
    write(root.filePath("LEVELS.md"),table,check);
    write(root.filePath("CARDS.md"),cards,check);
    write(root.filePath("SAMPLES.md"),lab,check);
    std::printf("Guide verified: %d missions, %d cases, %d distinct cards.\n",int(list.size()),tests,int(seen.size()));
}
