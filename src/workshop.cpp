#include "lessons.h"
#include <algorithm>
#include <functional>
#include <QRegularExpression>
namespace post {
namespace {
using P=Puzzle;
QString numbers(const Numbers& n){
    QStringList list;for(auto x:n)list<<QString::number(x);
    return list.isEmpty()?".":list.join(' ');
}
QString asWord(const Numbers& n){
    QString r;for(int ch:n)r+=QChar(ch);return r.isEmpty()?".":r;
}
QString slot(int id){return id<0?".":QString::number(id);}
bool strict(const Numbers& a){return std::is_sorted(a.begin(),a.end())&&std::adjacent_find(a.begin(),a.end())==a.end();}
QString treeSample(const Level& l,const QStringList& lines,Sample& s){
    auto row=[](QString t){return t.simplified().split(' ',Qt::SkipEmptyParts);};
    bool target=l.puzzle==P::Erase||l.fixedCursor()||l.puzzle==P::Splay;
    auto top=row(lines.front());
    if(top.size()!=(target?2:1))return target?"首行写根和目标两个编号。":"首行只写根编号。";
    auto read=[](const QString& token)->int{
        if(token==".")return -1;
        bool ok;auto k=token.toInt(&ok);return (ok&&k>=0&&k<=99)?k:-2;
    };
    s.tree.root=read(top[0]);if(target)s.goal=read(top[1]);
    if(lines.size()<2||lines.size()>16)return "树要有 1 至 15 个节点。";
    for(int k=1;k<lines.size();k++){
        auto r=row(lines[k]);
        if(r.size()!=4)return QString("第 %1 行需要编号、左孩子、右孩子和颜色。").arg(k+1);
        int key=read(r[0]),a=read(r[1]),b=read(r[2]);
        if(key<0||a< -1||b< -1||s.tree.nodes.count(key))return "节点编号须为 0 至 99 的不同整数。空孩子用英文句点。";
        if(r[3]!="R"&&r[3]!="B")return "颜色写 R 或 B。";
        s.tree.nodes[key]={a,b,r[3]=="R"};
    }
    if(s.tree.root<0||!s.tree.nodes.count(s.tree.root)||(target&&!s.tree.nodes.count(s.goal)))return "首行的编号没有在下面定义。";
    std::set<int> seen;int maxDepth=0;
    std::function<bool(int,int)> explore=[&](int id,int h){
        if(id==-1)return true;
        if(!s.tree.nodes.count(id)||!seen.insert(id).second)return false;
        maxDepth=std::max(maxDepth,h);
        const Node& a=s.tree.nodes.at(id);return explore(a.left,h+1)&&explore(a.right,h+1);
    };
    if(!explore(s.tree.root,1)||seen!=s.tree.keys())return "请检查环、缺失的孩子、多个父节点或脱离根的节点。";
    if(maxDepth>7)return "为方便查看，最多七层。";
    if(l.puzzle==P::ForestWalk&&s.tree.nodes.at(s.tree.root).right!=-1)return "总局没有兄弟，请把根的右指针设为空。";
    if(l.chapter==12&&s.tree.ordered()!=Numbers(seen.begin(),seen.end()))return "请输入一棵满足左小右大的二叉搜索树。";
    if(l.rb()&&target){
        auto msg=s.tree.audit(seen);if(!msg.isEmpty())return "删除前必须是合法红黑树。"+msg;
    }
    return {};
}
QString graphSample(const QStringList& lines,Sample& s){
    if(lines.size()<4||lines.size()>10)return "五个站之间需要 4 至 10 条不同的边。";
    std::set<std::pair<int,int>> pairs;std::set<int> ids;
    for(auto& line:lines){
        auto r=line.simplified().split(' ');
        if(r.size()!=3||r[0].size()!=1||r[1].size()!=1)return "一行一条边，例如 A B 3。";
        int a=r[0][0].unicode()-'A',b=r[1][0].unicode()-'A';
        if(a>b)std::swap(a,b);
        bool ok;int w=r[2].toInt(&ok);
        if(a<0||b>=towns||a==b||!pairs.emplace(a,b).second)return "端点用 A 至 E，不支持自环和重复边。";
        if(!ok||w<1||w>99)return "里程须为 1 至 99 的整数。";
        ids.insert(int(s.graph.size()));s.graph.push_back({a,b,w});
    }
    if(optimum(s.graph)<0)return "请让五个站彼此可达。";
    return {};
}
QString readText(const Level& l,const QStringList& lines,Sample& s){
    auto p=l.puzzle;
    if(lines.size()!=(p==P::Match?2:1))return "请检查电报行数。";
    for(int i=0;i<lines.size();i++){
        auto token=lines[i].trimmed();
        if(token==".")token.clear();
        if(token.size()>8)return "一行最多 8 个字符。";
        for(auto c:token){
            if(p==P::Brackets?(c!='('&&c!=')'):(c<'A'||c>'Z'))return p==P::Brackets?"只填写英文圆括号。":"只填写英文字母。";
            (i?s.b:s.a).push_back(c.unicode());
        }
    }
    if(p==P::Prefix&&s.a.size()<2)return "前缀表至少需要两个字母。";
    if(p==P::Match&&(s.a.empty()||s.b.empty()))return "电报和呼号都不能为空。";
    return {};
}
}
QString sampleText(const Level& l,const Sample& s){
    if(l.extended())return practice::toText(l,s);
    auto p=l.puzzle;QStringList rows;
    if(l.tree()){
        rows<<slot(s.tree.root)+(s.goal>=0?" "+slot(s.goal):"");
        for(auto& [k,v]:s.tree.nodes)rows<<QString("%1 %2 %3 %4").arg(k).arg(slot(v.left),slot(v.right),v.red?"R":"B");
    }else if(l.graph()){
        for(auto& e:s.graph)rows<<QString("%1 %2 %3").arg(QChar('A'+e.a)).arg(QChar('A'+e.b)).arg(e.w);
    }else if(l.text()){
        rows<<asWord(s.a);
        if(p==P::Match)rows<<asWord(s.b);
    }else if(p==P::Trie)rows<<s.words.mid(0,s.goal).join(' ')<<s.words.mid(s.goal).join(' ');
    else{
        rows<<numbers(s.a);
        if(l.merge()||p==P::BTree||p==P::BPlus||p==P::Splice)rows<<numbers(s.b);
        if(p==P::ThreeWay)rows<<numbers(s.c);
        if(p==P::Compress||p==P::Search||p==P::Lower||p==P::BTree||p==P::BPlus)rows<<QString::number(s.goal);
        if(p==P::Directory)rows<<numbers({s.goal,s.limit});
    }
    return rows.join('\n');
}
QString sampleGuide(const Level& l){
    if(l.extended())return practice::sampleGuide(l.puzzle);
    if(l.tree()){
        bool g=l.puzzle==P::Erase||l.fixedCursor()||l.puzzle==P::Splay;
        return (g?QString("首行写根编号和目标编号。"):QString("首行只写根编号。"))+"其余每行写节点编号、左孩子、右孩子、颜色 R 或 B。空孩子用 . 表示。最多 15 个节点。";
    }
    if(l.graph())return "每行写两个不同的站名和里程，用空格分隔。站名是 A 到 E，里程为 1 到 99，五站都要连通。";
    switch(l.puzzle){
    case P::Prefix:return "输入长度 2 到 8 的英文单词。小写会自动转大写。";
    case P::Match:return "第一行是电报，第二行是呼号。每行 1 至 8 个英文字母。";
    case P::Brackets:return "输入一行英文圆括号，最多八个。用 . 表示空串。";
    case P::Filter:return "输入一行英文字母，最多八个。用 . 表示空串。";
    case P::Splice:return "上行是初始车序，下行是目标车序。两行都使用从 1 到 n 的编号各一次，2 至 7 节。";
    case P::Compress:return "首行是各站的父指针，从站 0 开始，最多 7 项。根要指向自己。第二行是起点编号。";
    case P::Merge:case P::ThreeWay:return "一行一卷，卷内从小到大，用空格分开。用 . 表示空卷。总共至多 8 项。";
    case P::Runs:return "用空格隔开 2 至 6 个归并段长度，每段为 1 至 99。";
    case P::Search:return "首行递增，至多 8 项。第二行是要查找的现有门牌。";
    case P::Lower:return "首行从小到大，可重复，至多 8 项，空表用 . 表示。第二行是目标值。";
    case P::Hash:return "用空格隔开最多 7 个非负编号，每个至多两位。空袋用 . 表示。";
    case P::BTree:return "首行填两个根键。第二行是三个子页，每页两个键，合计六项。第三行填已有的目标键。";
    case P::Directory:return "首行是 2 至 8 个严格递增的门牌。第二行写范围下界和上界。";
    case P::BPlus:return "前两行各写 2 或 3 个键，整体严格递增。第三行是新键，范围 0 至 99。";
    case P::Trie:return "上行写 1 至 6 个不重复的英文地址，下行写 1 至 5 个查询前缀。用空格分开，每项至多四个字母。";
    case P::Pairs:return "输入偶数封信，用空格隔开。最多 8 封，允许负数。空袋用 . 表示。";
    default:return l.sort()?"用空格隔开 2 至 7 个两位以内的整数。":"最多八个两位以内的整数，用空格隔开。空袋用 . 表示。";
    }
}
QString decodeSample(const Level& l,const QString& text,Sample& out){
    if(text.size()>2048)return "数据太长了，请保留 2048 个字符以内。";
    if(l.extended())return practice::parse(l,text,out);
    auto lines=text.trimmed().toUpper().split('\n',Qt::SkipEmptyParts);
    if(lines.empty())return "请先写入数据。空袋用 . 表示。";
    Sample s;auto p=l.puzzle;
    if(l.tree()||l.graph()||l.text()){
        QString msg=l.tree()?treeSample(l,lines,s):l.graph()?graphSample(lines,s):readText(l,lines,s);
        if(!msg.isEmpty())return msg;
        if(p==P::Districts){
            std::set<int> same;
            for(int i=0;i<int(s.graph.size());i++)if((s.graph[i].a<3)==(s.graph[i].b<3))same.insert(i);
            if(!connected(s.graph,same,0,1)||!connected(s.graph,same,0,2)||!connected(s.graph,same,3,4))
                return "邮区内部需要互通。请检查 A、B、C 之间的路线，以及 D 到 E 的路线。";
        }
        out=std::move(s);return {};
    }
    if(p==P::Trie){
        if(lines.size()!=2)return "请输入两行。";
        auto words=lines[0].simplified().split(' ',Qt::SkipEmptyParts),prefixes=lines[1].simplified().split(' ',Qt::SkipEmptyParts);
        if(words.removeDuplicates()||words.size()>6||words.empty()||prefixes.empty()||prefixes.size()>5)return "需要 1 至 6 个不同地址和 1 至 5 个查询。";
        s.words=words+prefixes;s.goal=words.size();
        for(auto& word:s.words){
            if(word.size()>4)return "每个词最多四个字母。";
            for(auto a:word)if(a<'A'||a>'Z')return "请使用英文字母。";
        }
        if(AddressTrie(s.words,s.goal).size()>16)return "生成的树超过 16 个节点，请减少几个地址。";
        out=std::move(s);return {};
    }
    bool hasB=l.merge()||p==P::BTree||p==P::BPlus||p==P::Splice;
    bool g=p==P::Compress||p==P::Search||p==P::Lower||p==P::BTree||p==P::BPlus||p==P::Directory;
    if(lines.size()!=1+int(hasB)+int(g)+int(p==P::ThreeWay))return "行数不符。每一组填一行，空袋写 .。";
    for(int i=0;i<lines.size();i++){
        Numbers num;auto line=lines[i].simplified();
        if(line!=".")for(auto& part:line.split(' ')){
            bool ok;int k=part.toInt(&ok);
            if(!ok||k< -99||k>99)return "只接受 −99 到 99 的整数，用空格分隔。";
            num.push_back(k);
        }
        if(num.size()>8)return "一行最多 8 项。";
        if(i==0)s.a=num;
        else if(i==1&&hasB)s.b=num;
        else if(p==P::ThreeWay)s.c=num;
        else{
            if(num.size()!=(p==P::Directory?2u:1u))return "请检查末行的目标或区间。";
            s.goal=num[0];if(num.size()>1)s.limit=num[1];
        }
    }
    int n=int(s.a.size());
    if(l.sort()&&(n<2||n>7))return "邮袋的数量应为 2 至 7。";
    if(p==P::Pairs&&n%2)return "需要偶数封来信。";
    if(p==P::Splice){
        auto a=s.a,b=s.b;std::sort(a.begin(),a.end());std::sort(b.begin(),b.end());
        if(a!=b||n<2||n>7||a.front()!=1||a.back()!=n||!strict(a))return "两行都要是 1 到 n 的一个排列，最多七节。";
    }
    if(p==P::Compress){
        if(n<1||n>7||s.goal<0||s.goal>=n)return "父指针数量或起点编号不对。";
        for(int k:s.a)if(k<0||k>=n)return "父指针指向了不存在的站。";
        for(int k:s.a){
            int j=0;while(s.a[k]!=k&&j++<n)k=s.a[k];
            if(s.a[k]!=k)return "存在无法到根的环。";
        }
    }
    if(l.merge()){
        if(s.a.size()+s.b.size()+s.c.size()>8)return "所有纸带加起来最多 8 项。";
        for(auto& a:{s.a,s.b,s.c})if(!std::is_sorted(a.begin(),a.end()))return "各卷必须分别有序。";
    }
    if(p==P::Runs&&(n<2||n>6||*std::min_element(s.a.begin(),s.a.end())<=0))return "请输入 2 至 6 个正的归并段长度。";
    if(p==P::Hash&&(n>7||std::any_of(s.a.begin(),s.a.end(),[](int k){return k<0;})))return "最多 7 个非负编号。";
    if(p==P::Search&&(!strict(s.a)||!std::binary_search(s.a.begin(),s.a.end(),s.goal)))return "首行须严格递增，并包含目标。";
    if(p==P::Lower&&!std::is_sorted(s.a.begin(),s.a.end()))return "首行的门牌要从小到大。";
    if(p==P::Directory&&(!strict(s.a)||n<2||s.limit<s.goal))return "至少两条有序记录，下界不超过上界。";
    if(p==P::BTree){
        if(n!=2||s.b.size()!=6)return "根页两个键，子页共六个键。";
        auto sorted=s.b;sorted.insert(sorted.begin()+2,s.a[0]);sorted.insert(sorted.begin()+5,s.a[1]);
        if(!strict(sorted)||!std::binary_search(sorted.begin(),sorted.end(),s.goal))return "子页与根键排序不一致，或目标不存在。";
    }
    if(p==P::BPlus){
        if(n<2||n>3||s.b.size()<2||s.b.size()>3)return "两页各需 2 至 3 个键。";
        auto all=s.a;all.insert(all.end(),s.b.begin(),s.b.end());
        if(!strict(all)||all.front()<0||s.goal<0||std::binary_search(all.begin(),all.end(),s.goal))return "键需非负且严格递增。新键不能重复。";
    }
    out=std::move(s);return {};
}
} // namespace post
