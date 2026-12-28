#include "express.h"
#include "journey.h"
#include <QCoreApplication>
#include <set>
#include <cstdio>
using namespace post;
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    int limit=app.arguments().contains("--full")?9999:113,total=0;
    int bad=0;
    for(const auto& l:levels()){
        std::set<QString> seen;
        if(makeExpress(l,0).code||makeExpress(l,10000).code)return 1;
        int failed=0;
        for(int code=1;code<=limit;code++){
            auto parcel=makeExpress(l,code);
            if(parcel.code!=code){
                if(++failed<=3)std::fprintf(stderr,"Unsuitable express input: puzzle %d, code %d\n",int(l.puzzle),code);
                bad++;continue;
            }
            auto data=sampleText(l,parcel.input);
            if(code<=100)seen.insert(data);
            if(parcel.solution.empty()||parcel.solution.size()>maxLines)return 2;
            auto s=simulate(l,parcel.input,parcel.solution);
            if(!judge(l,parcel.input,s).isEmpty())return 3;
            if(code==37){
                auto other=makeExpress(l,37);
                if(data!=sampleText(l,other.input)||parcel.solution!=other.solution)return 4;
            }
            ++total;
        }
        if(seen.size()<15){std::fprintf(stderr,"Not enough variation: %d\n",int(l.puzzle));bad++;}
        if(failed)std::fprintf(stderr,"Puzzle %d, invalid codes: %d\n",int(l.puzzle),failed);
    }
    std::printf("Express deliveries decoded and solved: %d, failures: %d\n",total,bad);
    return bad?5:0;
}
