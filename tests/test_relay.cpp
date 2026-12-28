#include "dispatch.h"
#include "journey.h"
#include <QCoreApplication>
#include <cstdio>
#include <algorithm>

using namespace post;
#define VERIFY(expr) do{if(!(expr)){std::fprintf(stderr,"Failure at line %d: %s\n",__LINE__,#expr);return 1;}}while(0)
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    int total=0,guards=0;
    for(int ch=1;ch<=12;ch++){
        Stamps marks{};
        for(int k=0;k<3;k++){
            if(k<2)VERIFY(!makeLeg(ch,k+1,marks));
            auto current=makeLeg(ch,k,marks);VERIFY(current);
            auto& l=*current;const auto& t=l.samples.front();
            auto result=verify(l,l.example);
            if(!result.passed)std::fprintf(stderr,"Station %d leg %d: %s\n",ch,k+1,qPrintable(result.reason));
            VERIFY(result.passed&&!verify(l,{}).passed);
            guards+=int(l.samples.size())-1;
            auto out=simulate(l,t,l.example);
            VERIFY(!handover(ch,k,t,out).isEmpty());
            if(ch==4&&k==2)VERIFY(out.out==Numbers({1,2}));
            if(ch==7&&k==2){
                VERIFY(t.budget==10&&t.deadline==7);
                VERIFY(!routeCheck(t,{0,2,4,6}).isEmpty());
                VERIFY(!routeCheck(t,{0,1,2,5}).isEmpty());
                VERIFY(!routeCheck(t,{0,1,4,5}).isEmpty());
                VERIFY(routeCheck(t,{0,2,4,5}).isEmpty()&&routeCheck(t,{0,2,5,6}).isEmpty());
                VERIFY(rescuePath(t,{0,2,5,6})==Numbers({0,1,2,4}));
                int successes=0;
                for(int m=0;m<128;++m){
                    std::set<int> edges;for(int i=0;i<7;++i)if(m&(1<<i))edges.insert(i);
                    if(routeCheck(t,edges).isEmpty()){
                        ++successes;VERIFY(weight(t.graph,edges)==10&&rescuePath(t,edges)==Numbers({0,1,2,4}));
                    }
                }
                VERIFY(successes==2);
            }
            if(ch==9&&k==1)VERIFY(t.a==Numbers({3,3,2})&&out.work==13);
            if(ch==11&&k==2)VERIFY(out.out==Numbers({4,5,10}));
            if(ch==12&&k==2)VERIFY(t.goal==9&&l.samples.size()==6);
            marks[k]=l.example;VERIFY(deliveredLegs(marks)==k+1&&validStamps(ch,marks));
            ++total;
        }
        marks[1].clear();VERIFY(!validStamps(ch,marks)&&!makeLeg(ch,2,marks));
        marks[1]={{Op::Jump,0}};VERIFY(!validStamps(ch,marks)&&!makeLeg(ch,2,marks));
    }
    std::printf("12 linked dispatches, %d stages, %d extra cases, 128 road subsets verified.\n",total,guards);
}
