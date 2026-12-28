#include "lessons.h"
#include <algorithm>
#include <set>

namespace post::practice {
using P=Puzzle;
QString sampleGuide(P p){
    switch(p){
    case P::Fold:return "用空格隔开最多 8 个 0 至 99 的整数。空袋用 . 表示。";
    case P::Runner:return "填一行节点的值，允许重复。需要 1 至 8 项，范围 −99 至 99。";
    case P::MinStack:return "正数表示入栈，0 表示弹栈。最多 8 项，重量不超过 99。不能从空栈弹出。";
    case P::Cascade:return "输入最多 8 个英文字母，小写自动转为大写。用 . 表示空串。";
    case P::Huffman:return "填 2 至 6 个 1 至 99 的整数作为各叶子的权值。允许相同权值。";
    case P::Weighted:return "每行一对站号，先甲后乙，用空格分开。站号在 1 到 6 之间。共 1 至 8 对。";
    case P::Topo:return "每行一条有向边。先写先发的车，再写后发的车，用空格分开。编号 1 至 5，至多 8 条边，不可有环。";
    case P::Partition:return "输入 2 至 8 个 −99 至 99 的整数。末项作为基准。";
    case P::Selection:return "按到达顺序写 1 至 8 个 0 至 99 的整数，用空格分开。";
    case P::HashStride:return "最多 7 个 0 至 99 的编号。重复编号仍要存放在不同位置。空袋用 . 表示。";
    case P::Postings:return "每行一张倒排表，共两行。每张表内的编号要严格递增。每行最多 8 个 0 至 99 的编号，空表用 .。";
    case P::Fenwick:return "首行写 1 至 8 个站的原数。第二行依次填改动位置、增减量、查询右端。位置从 1 开始，数值范围 −99 至 99。";
    default:return {};
    }
}
QString toText(const Level& l,const Sample& t){
    auto row=[](const Numbers& n){
        QStringList a;for(int v:n)a<<QString::number(v);return a.empty()?QString("."):a.join(" ");
    };
    if(l.puzzle==P::Weighted||l.puzzle==P::Topo){
        QStringList pairs;for(size_t i=0;i<t.a.size();i++)pairs<<row({t.a[i],t.b[i]});return pairs.join('\n');
    }
    if(l.puzzle==P::Cascade)return t.a.empty()?QString("."):series(l,t.a,"");
    if(l.puzzle==P::Postings||l.puzzle==P::Fenwick)return row(t.a)+"\n"+row(t.b);
    return row(t.a);
}
QString parse(const Level& l,const QString& text,Sample& result){
    auto p=l.puzzle;auto lines=text.trimmed().toUpper().split('\n',Qt::SkipEmptyParts);
    if(lines.isEmpty())return "请先填写数据。";
    Sample t;
    bool pairs=p==P::Weighted||p==P::Topo,two=p==P::Postings||p==P::Fenwick;
    if(lines.size()>8||(!pairs&&lines.size()!=(two?2:1)))return "行数不符。请按上方说明分行输入。";
    if(p==P::Cascade){
        QString s=lines[0].trimmed();if(s==".")s.clear();
        if(s.size()>8)return "一行最多 8 个字母。";
        for(auto c:s){if(c<'A'||c>'Z')return "请使用英文字母。";t.a.push_back(c.unicode());}
        result=t;return {};
    }
    for(int i=0;i<lines.size();i++){
        Numbers a;
        auto str=lines[i].simplified();if(str.isEmpty())return "空行请用英文句点表示。";
        if(str!=".")for(const auto& token:str.split(' ')){
            bool ok=false;int k=token.toInt(&ok);
            if(!ok||k< -99||k>99)return "请使用 −99 至 99 的整数。";
            if(k<0&&p!=P::Partition&&p!=P::Runner&&p!=P::Fenwick)return "这里需要非负数。";
            a.push_back(k);
        }
        if(a.size()>8)return "每行最多填写 8 项。";
        if(pairs){
            int limit=p==P::Weighted?6:5;
            if(a.size()!=2||a[0]<1||a[1]<1||a[0]>limit||a[1]>limit)return QString("每行填一对 1 至 %1 的编号。").arg(limit);
            t.a.push_back(a[0]);t.b.push_back(a[1]);
        }else if(i)t.b=a;else t.a=a;
    }
    int n=int(t.a.size());
    if(p==P::MinStack){
        int count=0;for(int k:t.a){count+=k?1:-1;if(count<0)return "存在对空栈的弹出。";}
    }
    if(p==P::Huffman&&(n<2||n>6||*std::min_element(t.a.begin(),t.a.end())<1))return "需要 2 至 6 个非零正权值。";
    if(p==P::Topo){
        bool reach[6][6]={};
        for(int i=0;i<n;i++){
            if(reach[t.a[i]][t.b[i]])return "请去除重复的边。";
            reach[t.a[i]][t.b[i]]=true;
        }
        for(int k=1;k<=5;k++)for(int i=1;i<=5;i++)for(int j=1;j<=5;j++)
            reach[i][j]|=reach[i][k]&&reach[k][j];
        for(int i=1;i<=5;i++)if(reach[i][i])return "存在循环依赖，无法安排所有车次。";
    }
    if((p==P::Runner||p==P::Selection)&&!n)return "至少需要一项。";
    if(p==P::Partition&&n<2)return "请再增加一项。";
    if(p==P::HashStride&&n>7)return "柜子只有 7 个。";
    if(p==P::Postings)for(const auto& a:{t.a,t.b})
        if(!std::is_sorted(a.begin(),a.end())||std::adjacent_find(a.begin(),a.end())!=a.end())return "两张表都必须严格递增。";
    if(p==P::Fenwick){
        if(!n||t.b.size()!=3)return "第一行不能为空，第二行要有三个数。";
        if(t.b[0]<1||t.b[0]>n||t.b[2]<1||t.b[2]>n)return "改动位置或查询右端超出范围。";
    }
    result=std::move(t);return {};
}
} // namespace post::practice
