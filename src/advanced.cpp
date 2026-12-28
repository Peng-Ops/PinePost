#include "game.h"
#include <algorithm>
#include <numeric>

namespace post {
using O=Op;
using P=Puzzle;
namespace {
int replacementOf(const Node& n){return n.left<0?n.right:n.left;}
void extract(State& s,int key){
    // Record the physical successor's old slot before transplant. The gap can
    // be a missing edge: storing only the cursor would lose its orientation.
    const auto& t=s.tree;
    int lost=key;
    if(t.nodes.at(key).left>=0&&t.nodes.at(key).right>=0){
        lost=t.nodes.at(key).right;
        while(t.nodes.at(lost).left>=0)lost=t.nodes.at(lost).left;
    }
    s.debt=!t.nodes.at(lost).red;
    s.gap=replacementOf(t.nodes.at(lost));
    s.gapParent=t.parent(lost);
    s.gapLeft=s.gapParent>=0&&t.nodes.at(s.gapParent).left==lost;
    if(lost!=key&&s.gapParent==key){s.gapParent=lost;s.gapLeft=false;}
    s.tree.erase(key);
    s.cursor=s.gap<0?s.gapParent:s.gap;
}
Numbers prefixTable(const Numbers& pattern){
    Numbers p(pattern.size(),0);
    for(size_t i=1;i<pattern.size();i++){
        int j=p[i-1];while(j>0&&pattern[j]!=pattern[i])j=p[j-1];
        if(pattern[j]==pattern[i])++j;
        p[i]=j;
    }
    return p;
}
}
QString roleName(int role){
    static const QStringList names{"补位 X","父 P","兄弟 S","近侄 N","远侄 F"};
    return names.value(role,"?");
}
int relative(const State& s,int role){
    if(role==Gap)return s.gap;
    int p=s.gapParent;
    if(p<0||!s.tree.nodes.count(p))return -1;
    if(role==Ancestor)return p;
    const Node& parent=s.tree.nodes.at(p);
    int b=s.gapLeft?parent.right:parent.left;
    if(role==Brother)return b;
    if((role!=Nephew&&role!=Distant)||b<0||!s.tree.nodes.count(b))return -1;
    const Node& n=s.tree.nodes.at(b);
    return s.gapLeft==(role==Nephew)?n.left:n.right;
}
void initAdvanced(const Level& l,const Sample& test,State& s){
    int n=int(s.a.size());
    switch(l.puzzle){
    case P::Splice:
        s.next.assign(n+1,-1);
        for(int i=0;i<n;i++)s.next.at(i?s.a[i-1]:0)=s.a[i];
        break;
    case P::ReverseLinks:
        for(int i=0;i<n;i++)s.next.push_back(i+1<n?i+1:-1);
        s.cursor=n?0:-1;break;
    case P::Prefix:
        s.cursor=1;s.table={0};s.out={0};break;
    case P::Match:s.cursor=0;s.table=prefixTable(s.b);break;
    case P::Compress:s.cursor=test.goal;s.next=s.a;break;
    case P::Breadth:s.queue={0};s.tried.insert(0);break;
    case P::Shortest:s.table.assign(towns,infinity);s.table[0]=0;break;
    case P::InsertSort:s.item=s.cursor=1;break;
    case P::Heap:s.item=s.cursor=n/2-1;break;
    case P::Hash:s.table.assign(7,-1);break;
    case P::BTree:
        s.pages.push_back(s.a);
        for(size_t i=0;i<s.b.size();i+=2)s.pages.push_back({s.b.at(i),s.b.at(i+1)});
        s.cursor=0;break;
    case P::BPlus:s.pages={s.a,s.b};s.table={s.b.front()};break;
    case P::Trie:
        s.cursor=0;
        s.addresses=std::make_shared<const AddressTrie>(test.words,test.goal);
        break;
    default:break;
    }
}
bool advancedOp(const Level& l,const Sample& test,Card c,State& s){
    const auto n=int(s.a.size());
    auto bad=[&](const QString& why){s.error=why;s.ended=true;};
    auto branch=[&](bool yes){
        if(yes){s.pc=c.arg;s.message=QString("跳到第 %1 行").arg(c.arg+1);}
        else s.message="条件不成立，继续";
    };
    auto peak=[&](size_t v){s.peak=std::max(s.peak,int(v));};
    auto node=[&](){
        if(s.cursor<0||!s.tree.nodes.count(s.cursor)){bad("游标在空节点，先判断是否需要返回。");return false;}
        return true;
    };
    auto valid=[&](int i){return i>=0&&i<n;};
    auto extent=[&](int i){return i>=0&&i<int(s.next.size());};
    auto isRed=[&](int role){int k=relative(s,role);return k>=0&&s.tree.nodes.count(k)&&s.tree.nodes.at(k).red;};
    auto currentKey=[&](){return s.item>=0&&s.item<int(s.pages.size())&&s.cursor>=0&&s.cursor<int(s.pages[s.item].size());};
    auto road=[&](){
        if(s.cursor<0||s.chosen<0||s.chosen>=int(test.graph.size())||s.neighbour<0){bad("先选中本站，再扫描到一位邻站。");return false;}
        return true;
    };
    if(l.puzzle==P::Balance && c.op!=O::Extract && c.op!=O::End && c.op!=O::Jump && s.tree.nodes.count(test.goal)){
        bad("先删除目标节点，才能确定补位点 X。");return true;
    }
    switch(c.op){
    case O::Zero:case O::Odd:case O::Open:
        if(!s.hand)bad("要先收信，才能检查手上的内容。");
        else branch(c.op==O::Zero?*s.hand==0:c.op==O::Odd?(*s.hand%2!=0):*s.hand=='(');
        break;
    case O::Sum:
        if(!s.hand)bad("手里没有可累加的票款。");
        else{s.counter+=*s.hand;s.hand.reset();s.message=QString("小计  %1").arg(s.counter);}
        break;
    case O::SendSum:s.out.push_back(s.counter);break;
    case O::Unlink:case O::Stitch:
        if(!extent(c.arg)||c.arg==s.held){bad("选中的车厢不在主链上。");break;}
        if(c.op==O::Unlink){
            if(s.held>=0)bad("夹子只能夹一节，先接回去。");
            else if(s.next[c.arg]<0)bad("这是尾部，后面已经没有车厢了。");
            else{s.held=s.next[c.arg];s.next[c.arg]=s.next[s.held];s.next[s.held]=-1;}
        }else{
            if(s.held<0)bad("夹子里没有车厢。");
            else{s.next[s.held]=s.next[c.arg];s.next[c.arg]=s.held;s.held=-1;}
        }
        break;
    case O::SaveNext:case O::ReverseLink:case O::MovePrev:
        if(!extent(s.cursor)){bad("C 是空指针，不能读写下一节。");break;}
        if(c.op==O::SaveNext)s.cached=s.next[s.cursor];
        if(c.op==O::ReverseLink)s.next[s.cursor]=s.prev;
        if(c.op==O::MovePrev)s.prev=s.cursor;
        break;
    case O::MoveNext:s.cursor=s.cached;break;
    case O::Nil:branch(s.cursor<0);break;
    case O::Enqueue:
        if(!s.hand)bad("手里没有信可入队。");
        else{s.queue.push_back(*s.hand);s.hand.reset();peak(s.queue.size());}
        break;
    case O::Dequeue:
        if(s.hand)bad("双手被占用，先处理手里的信。");
        else if(s.queue.empty()){
            if(s.a.empty()){s.ended=true;s.message="候车队已清空";}
            else bad("候车队还是空的。");
        }else{s.hand=s.queue.front();s.queue.erase(s.queue.begin());}
        break;
    case O::StackEmpty:branch(s.stack.empty());break;
    case O::Yes:case O::No:
        s.out={c.op==O::Yes?1:0};s.reported=true;s.ended=true;break;
    case O::EqualChar:{
        auto &pattern=l.puzzle==P::Match?s.b:s.a;
        if(!valid(s.cursor)||s.border<0||s.border>=int(pattern.size()))bad("比较越过了字符范围。命中整词后请先回退。");
        else{branch(pattern[s.border]==s.a[s.cursor]);++s.work;}
        break;
    }
    case O::Base:branch(!s.border);break;
    case O::Fallback:
        if(s.border<=0||s.border>int(s.table.size()))bad("j 没有更短的可用前缀，不能回退。");
        else s.border=s.table[s.border-1];
        break;
    case O::Grow:
        if(s.border>=(l.puzzle==P::Match?int(s.b.size()):s.cursor))bad("前缀不能比已读部分更长。");
        else ++s.border;
        break;
    case O::SaveBorder:
        if(!valid(s.cursor)||s.border>s.cursor)bad("无法把这个前缀写进表中。");
        else{s.out.push_back(s.border);s.table.push_back(s.border);if(++s.cursor>=n)s.ended=true;}
        break;
    case O::Matched:branch(s.border==int(s.b.size()));break;
    case O::EmitMatch:
        if(s.border!=int(s.b.size())||s.cursor+1<s.border)bad("还没匹配完整个模式。");
        else s.out.push_back(s.cursor+2-s.border);
        break;
    case O::AdvanceChar:if(++s.cursor>=n)s.ended=true;break;
    case O::HoldNode:
        if(node()){s.stack.push_back(s.cursor);peak(s.stack.size());}
        break;
    case O::TakeNode:
        if(s.stack.empty())bad("栈里没有可返回的节点。");
        else{s.cursor=s.stack.back();s.stack.pop_back();}
        break;
    case O::GoLeft:case O::GoRight:
        if(node())s.cursor=c.op==O::GoLeft?s.tree.nodes.at(s.cursor).left:s.tree.nodes.at(s.cursor).right;
        break;
    case O::CallLeft:case O::CallRight:case O::Child:case O::Peer:{
        if(!node())break;
        const auto& a=s.tree.nodes.at(s.cursor);
        int dest=(c.op==O::CallLeft||c.op==O::Child)?a.left:a.right;
        if(dest>=0){
            s.stack.push_back(s.cursor);s.trail.push_back(s.pc);s.pc=0;s.cursor=dest;peak(s.stack.size());
        }else s.message="这里为空，继续下一行";
        break;
    }
    case O::Return:
        if(s.stack.empty()){s.ended=true;s.message="已回到总局";}
        else{s.cursor=s.stack.back();s.stack.pop_back();s.pc=s.trail.back();s.trail.pop_back();}
        break;
    case O::RootTest:
        if(!extent(s.cursor))bad("游标不对应有效邮站。");
        else branch(s.next[s.cursor]==s.cursor);
        break;
    case O::Trace:
        if(!extent(s.cursor))bad("父指针无效。");
        else s.cursor=s.next[s.cursor];
        break;
    case O::MarkRoot:s.held=s.cursor;break;
    case O::Restart:s.cursor=test.goal;break;
    case O::Flatten:{
        if(!extent(s.held)||!extent(s.cursor)){bad("先找到并记下根。");break;}
        int p=s.next[s.cursor];s.next[s.cursor]=s.held;s.cursor=p;++s.work;
        break;
    }
    case O::TakeTown:
        if(s.queue.empty()){s.ended=true;s.message="所有站都已出队";}
        else{s.cursor=s.queue.front();s.queue.erase(s.queue.begin());s.item=0;s.neighbour=s.chosen=-1;++s.work;}
        break;
    case O::NextTown:{
        if(s.cursor<0){bad("还没有选取本站。");break;}
        const auto neighbours=sortedNeighbours(test.graph,s.cursor);
        bool done=s.item>=int(neighbours.size());s.neighbour=s.chosen=-1;
        if(!done){
            int id=s.chosen=neighbours[s.item++];auto& e=test.graph[id];
            s.neighbour=e.a==s.cursor?e.b:e.a;
        }
        branch(done);if(!done)s.message=QString("考察  %1").arg(edgeName(test.graph,s.chosen));
        break;
    }
    case O::Seen:if(road())branch(s.tried.count(s.neighbour));break;
    case O::BookTown:
        if(road()){
            if(s.tried.count(s.neighbour))bad("这个站已登记，重复入队会收到两次消息。");
            else{s.queue.push_back(s.neighbour);s.tried.insert(s.neighbour);s.links.insert(s.chosen);}
        }
        break;
    case O::Lightest:{
        int best=-1;
        for(int town=0;town<towns;++town)if(!s.tried.count(town)&&(best<0||s.table[town]<s.table[best]))best=town;
        if(best<0){s.ended=true;s.message="五站距离均已确定";}
        else{s.cursor=best;s.tried.insert(best);s.item=0;s.neighbour=s.chosen=-1;}
        break;
    }
    case O::Shorter:case O::Relax:
        if(road()){
            int alt=s.table[s.cursor]+test.graph[s.chosen].w;
            if(c.op==O::Shorter)branch(alt<s.table[s.neighbour]);
            else if(s.tried.count(s.neighbour))bad("邻站距离已经确定，不能再覆盖。");
            else{s.table[s.neighbour]=alt;++s.work;}
        }
        break;
case O::InPlace:
        if(!valid(s.cursor))bad("没有待插入的票。");
        else branch(!s.cursor||s.a[s.cursor-1]<=s.a[s.cursor]);
        break;
    case O::Slide:
        if(!valid(s.cursor)||s.cursor<1)bad("已经是最左一格。");
        else{std::swap(s.a[s.cursor],s.a[s.cursor-1]);--s.cursor;++s.work;}
        break;
    case O::NextItem:s.cursor=++s.item;if(s.item>=n)s.ended=true;break;
    case O::LargerChild:{
        if(!valid(s.cursor)){bad("没有当前父项。");break;}
        int a=s.cursor*2+1,b=a+1;
        s.chosen=!valid(a)?-1:(!valid(b)||s.a[a]>=s.a[b]?a:b);break;
    }
    case O::HasLarger:branch(valid(s.chosen)&&valid(s.cursor)&&s.a[s.chosen]>s.a[s.cursor]);break;
    case O::Sink:
        if(!valid(s.chosen)||!valid(s.cursor))bad("先挑一个非空孩子。");
        else{std::swap(s.a[s.cursor],s.a[s.chosen]);s.cursor=s.chosen;s.chosen=-1;++s.work;}
        break;
    case O::NextHeap:s.cursor=--s.item;s.chosen=-1;if(s.cursor<0)s.ended=true;break;
    case O::FirstAC:case O::FirstBC:{
        auto &head=c.op==O::FirstAC?s.a:s.b;
        branch(s.c.empty()||(!head.empty()&&head.front()<=s.c.front()));break;
    }
    case O::SetRun:case O::SmallRun:{
        if(s.stack.size()>=2){bad("一次只能合并两段。");break;}
        int pos=c.arg;
        if(c.op==O::SmallRun){
            if(s.stack.empty()&&std::count_if(s.a.begin(),s.a.end(),[](int x){return x>0;})==1){s.ended=true;break;}
            pos=-1;for(int i=0;i<n;i++)if(s.a[i]>0&&(pos<0||s.a[i]<s.a[pos]))pos=i;
        }
        if(!valid(pos)||s.a[pos]<=0)bad("这个位置没有归并段。");
        else{s.stack.push_back(s.a[pos]);s.a[pos]=0;s.cursor=pos;}
        break;
    }
    case O::Fuse:
        if(s.stack.size()!=2)bad("选满两段再合并。");
        else{
            int len=s.stack[0]+s.stack[1];s.work+=len;s.stack.clear();
            s.cursor=int(std::find(s.a.begin(),s.a.end(),0)-s.a.begin());s.a.at(s.cursor)=len;
            s.message=QString("本次写入  %1").arg(len);
        }
        break;
    case O::Boundary:s.out.push_back(s.lo+1);s.reported=true;s.ended=true;break;
    case O::HashStart:
        if(!s.hand)bad("先收一封信。");
        else{s.cursor=(*s.hand%7+7)%7;++s.work;}
        break;
    case O::Used:case O::Probe:case O::Deposit:
        if(!s.hand||s.cursor<0||s.cursor>=7){bad("先收信并算出散列地址。");break;}
        if(c.op==O::Used)branch(s.table[s.cursor]>=0);
        else if(c.op==O::Probe){s.cursor=(s.cursor+1)%7;++s.work;}
        else if(s.table[s.cursor]>=0)bad("这里已经有信了，试试后面的柜子。");
        else{s.table[s.cursor]=*s.hand;s.hand.reset();s.cursor=-1;}
        break;
    case O::IndexHit:branch(currentKey()&&s.pages[s.item][s.cursor]==test.goal);++s.work;break;
    case O::KeyLess:branch(!currentKey()||test.goal<s.pages[s.item][s.cursor]);break;
    case O::PageNext:
        if(!currentKey())bad("本页已到末尾。");
        else ++s.cursor;
        break;
    case O::Descend:
        if(s.item||s.cursor<0||s.cursor+1>=int(s.pages.size()))bad("当前页下方没有这个子页。");
        else{s.item=s.cursor+1;s.cursor=0;}
        break;
    case O::Report:
        if(!currentKey())bad("这里没有关键字。");
        else{s.out={s.pages[s.item][s.cursor]};s.reported=true;s.ended=true;}
        break;
    case O::Locate:s.cursor=int(std::upper_bound(s.table.begin(),s.table.end(),test.goal)-s.table.begin());break;
    case O::LeafAdd:{
        if(s.cursor<0||s.cursor>=int(s.pages.size())){bad("先定位叶页。");break;}
        if(s.reported){bad("新门牌已经插入过了。");break;}
        auto &a=s.pages[s.cursor];a.insert(std::lower_bound(a.begin(),a.end(),test.goal),test.goal);
        s.reported=true;++s.work;break;
    }
    case O::Overflow:
        if(s.cursor<0||s.cursor>=int(s.pages.size()))bad("先定位叶页。");
        else branch(s.pages[s.cursor].size()>pageSize);
        break;
    case O::SplitLeaf:{
        if(s.cursor<0||s.cursor>=int(s.pages.size())||s.pages[s.cursor].size()!=4){bad("只有满出来的四项叶页才需要平分。");break;}
        auto &a=s.pages[s.cursor];Numbers right(a.begin()+2,a.end());a.resize(2);
        s.cached=s.cursor;s.held=right[0];s.pages.insert(s.pages.begin()+s.cursor+1,right);++s.work;
        break;
    }
    case O::Publish:
        if(s.held<0||s.cached<0||s.cached>int(s.table.size()))bad("没有待复制到根页的分隔键。");
        else{s.table.insert(s.table.begin()+s.cached,s.held);s.held=s.cached=-1;}
        break;
    case O::WordEnd:case O::LetterDown:case O::CountWord:case O::NewWord:{
        auto prefix=test.words.value(test.goal+s.item);
        if(c.op==O::NewWord){
            s.cursor=0;s.border=0;
            if(test.goal+(++s.item)>=int(test.words.size()))s.ended=true;
        }else if(c.op==O::WordEnd)branch(s.border>=prefix.size());
        else if(c.op==O::LetterDown){
            if(s.border>=prefix.size())bad("已走到查询串的结尾。");
            else{
                s.cursor=s.addresses->child(s.cursor,prefix.at(s.border++));
                ++s.work;
                s.message=s.cursor<0?"未找到这一支":QString("此节点下有 %1 户").arg(s.addresses->count(s.cursor));
            }
        }else{
            if(s.border!=prefix.size()){bad("尚未读完这个前缀。");break;}
            s.out.push_back(s.addresses->count(s.cursor));
        }
        break;
    }
    case O::Extract:
        if(!s.tree.nodes.count(test.goal))bad("目标节点已经删掉了。");
        else{extract(s,test.goal);s.message=s.debt?"缺黑已标为 X":"删去红节点，无缺黑";}
        break;
    case O::Enough:branch(!s.debt||s.gapParent<0);break;
    case O::GapRed:branch(isRed(Gap));break;
    case O::BroRed:branch(isRed(Brother));break;
    case O::NearRed:branch(isRed(Nephew));break;
    case O::FarRed:branch(isRed(Distant));break;
    case O::PaintDark:case O::PaintLight:{
        if(c.arg<Gap||c.arg>Distant){bad("请先选择一个亲属关系。");break;}
        int k=relative(s,c.arg);
        if(k<0){
            if(c.op==O::PaintLight)bad("空叶只能是黑色。");
            else s.message="空叶保持黑色";
        }else{
            s.tree.nodes.at(k).red=c.op==O::PaintLight;s.cursor=k;
            s.message=QString("%1 %2").arg(roleName(c.arg),c.op==O::PaintLight?"染红":"染黑");
        }
        break;
    }
    case O::Inherit:{
        int k=relative(s,Brother);
        if(k<0)bad("没有非空兄弟可以继承颜色。");
        else{s.tree.nodes.at(k).red=isRed(Ancestor);s.cursor=k;}
        break;
    }
    case O::TurnParent:case O::TurnSibling:{
        bool parent=c.op==O::TurnParent;
        int key=relative(s,parent?Ancestor:Brother);
        int u=s.tree.rotate(key,parent?s.gapLeft:!s.gapLeft);
        if(u<0)bad(parent?"无法旋转父节点，请检查兄弟。":"无法旋转兄弟，请检查近侄。");
        else{s.cursor=u;++s.work;s.message=QString("%1 升为局部根").arg(u);}
        break;
    }
    case O::Bubble:
        if(s.gapParent<0)bad("缺口已经到根。");
        else{s.cursor=s.gap=s.gapParent;s.gapParent=s.tree.parent(s.gap);
            s.gapLeft=s.gapParent>=0&&s.tree.nodes.at(s.gapParent).left==s.gap;}
        break;
    default:return false;
    }
    return true;
}
} // namespace post
