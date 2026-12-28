static void yardChecks(){
    using T=yard::Tool;using K=yard::Kind;
    QTemporaryDir root;CHECK(root.isValid());
    QString path=root.filePath("操作记录.json");QJsonObject saved;
    {
        Window w(path);w.ticker.stop();w.resize(1366,768);w.show();refresh(w);
        click(w,A::Yard,7);CHECK(w.overlay==M::Yard);
        auto& book=w.experiments;
        auto act=[&](T action){
            click(w,A::YardMove,int(action));
            advanceTime(w,520);
        };
        auto tab=[&](K kind){
            click(w,A::YardTab,int(kind));CHECK(book.kind==kind&&!w.yardView.playing);
        };
        auto pick=[&](int k){click(w,A::YardPick,k);};
        auto centers=[&](){
            for(auto& h:w.hits){
                auto pos=w.local(visual(w,h.box.center()));
                CHECK(w.hit(pos)==h);
            }
        };
        for(int i=0;i<yard::count;i++){
            tab(K(i));CHECK(book.current().moves.empty());
            act(T::Demo);CHECK(book.current().pos==1);centers();
            for(auto& item:yard::station(K(i)).tools)CHECK(exists(w,A::YardMove,int(item.op)));
            click(w,A::YardBack);CHECK(!book.current().pos);
            click(w,A::YardStep);CHECK(book.current().pos==1);
        }
        auto& tree=book.current().board.tree;
        pick(5);act(T::DeleteNode);CHECK(!tree.nodes.count(5));
        auto keys=tree.keys();CHECK(!tree.audit(keys).isEmpty());
        pick(10);act(T::RotateLeft);CHECK(tree.root==15);
        pick(18);act(T::Paint);CHECK(tree.audit(keys).isEmpty());
        act(T::Scan);CHECK(book.current().pos==5);
        key(w,Qt::Key_Z,Qt::ControlModifier);CHECK(book.current().pos==4);
        key(w,Qt::Key_Y,Qt::ControlModifier);CHECK(book.current().pos==5);
        key(w,Qt::Key_Home);CHECK(tree.nodes.empty());
        click(w,A::YardPlay);advanceTime(w);CHECK(book.current().pos==1&&w.yardView.playing);
        key(w,Qt::Key_Space);CHECK(!w.yardView.playing&&book.current().pos==1);
        click(w,A::YardSpeed);CHECK(w.yardView.speed==2);
        click(w,A::YardPlay);for(int j=0;j<4;j++)advanceTime(w);
        CHECK(!w.yardView.playing&&tree.audit(keys).isEmpty()&&book.current().pos==5);
        tab(K::Archive);key(w,Qt::Key_5);act(T::Store);
        CHECK(book.current().board.leaves.size()==3&&book.current().board.values==Numbers({5,10}));
        pick(2);key(w,Qt::Key_1);key(w,Qt::Key_6);act(T::Range);
        CHECK(book.current().board.hits==Numbers({2,4,5,6,10,15}));
        tab(K::Heap);pick(2);act(T::Lift);act(T::Build);act(T::PopMax);
        CHECK(book.current().board.values.front()==7);
        tab(K::Hash);pick(14);act(T::Discard);pick(28);act(T::Find);
        CHECK(book.current().board.path==Numbers({0,1,2,3,4}));
        act(T::Stride);CHECK(book.current().board.stride);
        tab(K::Telegraph);act(T::Run);CHECK(book.current().board.hits==Numbers({1,3,5}));
        key(w,Qt::Key_B);act(T::Text);CHECK(book.current().board.values.back()==1);
        tab(K::Chain);pick(2);act(T::MoveFirst);act(T::Reverse);CHECK(book.current().board.values.back()==3);
        tab(K::Queue);act(T::Shuffle);CHECK(book.current().board.values.back()==7);
        key(w,Qt::Key_6);key(w,Qt::Key_3);act(T::Demo);
        CHECK(w.yardView.value==8);
        key(w,Qt::Key_Left);key(w,Qt::Key_Right);
        CHECK(w.yardView.value==8&&w.yardView.mark==-1);
        tab(K::Rail);pick(0);pick(4);act(T::Shortest);
        CHECK(book.current().board.path==Numbers({0,1,2,4}));
        tab(K::Chain);tab(K::Rail);
        CHECK(w.yardView.mark==0&&w.yardView.dest==4);
        act(T::Shortest);CHECK(book.current().board.path==Numbers({0,1,2,4}));
        click(w,A::YardEdge,1);CHECK(w.yardView.mark==0&&w.yardView.dest==2&&w.yardView.value==4);
        key(w,Qt::Key_7);act(T::Connect);CHECK(book.current().board.graph.at(1).w==7);
        for(auto [a,b]:std::array<std::pair<int,int>,3>{{{0,3},{0,4},{1,4}}}){
            pick(a);pick(b);act(T::Connect);
        }
        CHECK(book.current().board.graph.size()==10);centers();
        for(int i=0;i<10;i++)click(w,A::YardEdge,i);
        tab(K::Stack);key(w,Qt::Key_5);key(w,Qt::Key_9);key(w,Qt::Key_Return);
        CHECK(book.current().board.values.back()==59);
        click(w,A::YardSeek,1);act(T::Take);
        CHECK(book.current().moves.size()==2&&book.current().board.values.back()==3);
        for(int i=0;i<10;i++)click(w,A::YardMove,int(T::Look));
        CHECK(w.yardView.page==1);click(w,A::YardPage,-1);CHECK(w.yardView.page==0);
        click(w,A::YardPage,1);click(w,A::YardReset);CHECK(w.overlay==M::YardClear);
        key(w,Qt::Key_Escape);CHECK(w.overlay==M::Yard&&book.current().pos==12);
        click(w,A::YardReset);click(w,A::YardNew);CHECK(book.current().moves.empty());
        act(T::Take);CHECK(!w.yardView.error.isEmpty()&&book.current().moves.empty());
        key(w,Qt::Key_9);key(w,Qt::Key_1);act(T::Put);
        act(T::Clear);click(w,A::YardBack);CHECK(book.current().board.values==Numbers{91});
        saved=book.encode();key(w,Qt::Key_Escape);
        CHECK(w.canSave&&w.overlay==M::Title&&!w.completed()&&!w.legTotal()&&!w.stars());
        key(w,Qt::Key_P);key(w,Qt::Key_3);CHECK(w.slot==2);
        for(auto& sheet:book.entries)CHECK(sheet.moves.empty());
        key(w,Qt::Key_S);act(T::Demo);key(w,Qt::Key_Escape);
        key(w,Qt::Key_P);key(w,Qt::Key_1);CHECK(w.slot==0&&book.encode()==saved);
    }
    {
        Window w(path);w.ticker.stop();w.resize(896,504);w.show();refresh(w);
        CHECK(w.canSave&&w.experiments.encode()==saved);
        key(w,Qt::Key_S);key(w,Qt::Key_Right);CHECK(w.experiments.current().board.values.empty());
        key(w,Qt::Key_Tab);CHECK(w.experiments.kind==K::Queue);
        key(w,Qt::Key_Escape);click(w,A::ToLab,2);click(w,A::Yard);CHECK(w.overlay==M::Yard);
        key(w,Qt::Key_Home);key(w,Qt::Key_Space);CHECK(w.yardView.playing);
        click(w,A::Close);CHECK(w.overlay==M::Book&&!w.yardView.playing);
    }
}
