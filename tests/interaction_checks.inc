// Included in Harness so the checks can use the same clicks as a player.
static void comparison(){
    Window w("");w.resize(1280,720);w.show();w.ticker.stop();w.loadMission(0,false,false);
    w.apply(w.level().example);refresh(w);
    auto& rec=w.record();
    for(int i=0;i<6;i++){rec.scripts[1].push_back({O::In});rec.scripts[1].push_back({O::Out});}
    rec.scripts[2]={{O::Empty,4},{O::In},{O::Out},{O::Jump,0},{O::End}};
    click(w,A::Step);click(w,A::Breakpoint,1);click(w,A::Compare);
    CHECK(w.overlay==M::Compare&&w.trials[0].count==6&&w.trials[0].work==19&&w.trials[0].total>19);
    CHECK(w.trials[1].count>0&&w.trials[1].count<6&&w.trials[1].firstError>0);
    CHECK(w.trials[2].count==6&&w.trials[2].work>19);
    int failed=w.trials[1].firstError;
    key(w,Qt::Key_F6);CHECK(w.state.steps==1&&w.state.hand==3&&w.breakLine==1&&!w.completed());
    key(w,Qt::Key_F6);click(w,A::TrialFocus,1);
    CHECK(w.batch==failed&&w.record().active==1&&!w.state.steps&&w.overlay==M::None);
    click(w,A::Fast);CHECK(w.overlay==M::Failed);click(w,A::Continue);
    key(w,Qt::Key_F6);click(w,A::TrialCase,3);
    CHECK(w.batch==1&&w.record().active==0&&w.breakLine==1);
    key(w,Qt::Key_F6);key(w,Qt::Key_C);
    CHECK(w.batch==w.trials[2].longest&&w.record().active==2&&!w.stars());
    for(int m=0;m<int(levels().size());m++){
        w.lab=false;w.changeLevel(m);w.apply(w.level().example);w.comparePrograms();completeReview(w);
        CHECK(w.trials[0].count==int(w.level().samples.size())&&w.trials[0].firstError==-1);
        CHECK(w.trials[0].work==workScore(w.level(),simulate(w.level(),w.level().samples.front(),w.script())));
        CHECK(w.trials[0].cases[w.trials[0].longest].steps==verify(w.level(),w.script()).maxSteps);
        if(w.level().puzzle==P::Balance){
            key(w,Qt::Key_End);CHECK(w.argPage==51&&exists(w,A::TrialCase,409*3)&&!exists(w,A::NextPage));
            key(w,Qt::Key_Home);CHECK(w.argPage==0&&!exists(w,A::PrevPage));
            key(w,Qt::Key_Right);CHECK(w.argPage==1);
            click(w,A::TrialCase,3*11);CHECK(w.batch==11&&w.overlay==M::None);
            click(w,A::Compare);completeReview(w);CHECK(w.argPage==1);
            key(w,Qt::Key_B);CHECK(w.record().active==1&&w.script().empty()&&w.batch==11);
        }
    }
    w.loadMission(0,true,false);w.showPacket();w.previewPacket(1024);w.signPacket();
    w.apply(w.sampleAnswer());refresh(w);click(w,A::Compare);
    CHECK(w.trials[0].count==1&&w.trials[1].cases.empty()&&!w.expedites());
    click(w,A::TrialCase,0);CHECK(w.orderId()==1024&&w.custom&&!w.expedites()&&!w.stars());
    click(w,A::Fast);CHECK(w.expedites()==1&&!w.stars());
}
static void specials(){
    QTemporaryDir folder;CHECK(folder.isValid());
    auto path=folder.filePath("express-夜邮.json");
    {
        Window w(path);w.ticker.stop();w.resize(1366,768);w.show();w.loadMission(0,true);refresh(w);
        click(w,A::Lab);w.editor->setPlainText("4 5 6");refresh(w);click(w,A::InputUse);
        CHECK(!w.orderId()&&w.custom);click(w,A::Packet);CHECK(w.overlay==M::Packet);
        auto initial=w.packetPreview.code;click(w,A::PacketRoll);CHECK(w.packetPreview.code!=initial);
        for(int i=0;i<4;i++)key(w,Qt::Key_0);
        CHECK(!w.packetPreview.code&&!exists(w,A::PacketLoad));key(w,Qt::Key_Return);CHECK(w.overlay==M::Packet);
        key(w,Qt::Key_1);key(w,Qt::Key_0);key(w,Qt::Key_2);key(w,Qt::Key_4);
        CHECK(w.packetPreview.code==1024);key(w,Qt::Key_Up);CHECK(w.packetPreview.code==2024);
        click(w,A::PacketChange,1);CHECK(w.packetPreview.code==1024);key(w,Qt::Key_Return);
        CHECK(w.custom&&w.orderId()==1024&&w.record().data=="4 5 6");
        click(w,A::SampleList);click(w,A::ExampleData);CHECK(!w.orderId()&&w.sample().a==Numbers({4,5,6}));
        click(w,A::Packet);key(w,Qt::Key_Escape);CHECK(w.sample().a==Numbers({4,5,6}));
        CHECK(!w.earned(7));
        for(int m=0;m<int(levels().size());m++){
            w.loadMission(m,true);refresh(w);key(w,Qt::Key_G);
            w.previewPacket(7103);refresh(w);click(w,A::PacketLoad);
            CHECK(w.orderId()==7103&&w.custom);
            click(w,A::Hint);click(w,A::Reveal,1);click(w,A::Reveal,2);click(w,A::Answer);
            CHECK(w.script()==w.sampleAnswer());click(w,A::Fast);
            CHECK(w.overlay==M::Done&&w.record().delivered==7103&&w.expedites()==m+1&&!w.stars()&&!w.seals());
            CHECK(w.specialUnlock==(m==firstOf(12)));
            click(w,A::Continue);
        }
        CHECK(w.earned(7)&&w.expressStations()==12);
        click(w,A::Packet);click(w,A::PacketRecall);CHECK(w.packetPreview.code==7103);
        click(w,A::Close);key(w,Qt::Key_I);click(w,A::Outfit,7);CHECK(w.outfit==7);key(w,Qt::Key_I);
        w.save();
    }
    Window reopened(path);reopened.ticker.stop();reopened.loadMission(0,true);
    CHECK(reopened.outfit==7&&reopened.expressStations()==12&&reopened.expedites()==int(levels().size()));
    CHECK(!reopened.completed()&&reopened.orderId()==7103&&reopened.record().data=="4 5 6");
    CHECK(reopened.sample().a==makeExpress(reopened.level(),7103).input.a);
    reopened.activate({A::Sample,0,{},{}});
    CHECK(!reopened.orderId()&&!reopened.custom&&reopened.record().delivered==7103);
}
static void longSheets(){
    Window w("");w.ticker.stop();w.resize(1280,720);w.show();w.loadMission(0,true);
    auto initial=Script(maxLines,Card{O::In});
    initial[0]={O::Jump,2};initial.back()={O::Jump,0};w.apply(initial);refresh(w);
    click(w,A::Add,int(O::Jump));CHECK(w.script()==initial);
    drag(w,A::Param,0,{1340,layout::first+layout::pitch*3+19});
    CHECK(w.script()[0].arg==3);click(w,A::Undo);CHECK(w.script()==initial&&w.scroll==0);
    auto origin=locate(w,A::Param,0);
    auto low=visual(w,{1322,853});
    QTest::mousePress(&w,Qt::LeftButton,Qt::NoModifier,origin);
    QTest::mouseMove(&w,low);CHECK(w.dragging);
    for(int i=0;i<42;i++){w.clock+=190;w.pulse(190);}
    refresh(w);CHECK(w.scroll==maxLines+1-layout::visible);
    auto dest=visual(w,{1331,layout::first+layout::pitch*9+19});
    QTest::mouseMove(&w,dest);
    QTest::mouseRelease(&w,Qt::LeftButton,Qt::NoModifier,dest);refresh(w);
    CHECK(w.script()[0].arg==47&&w.scroll>32);
    click(w,A::Breakpoint,42);
    int previous=w.scroll;
    click(w,A::Tab,1);CHECK(w.script().empty()&&w.scroll==0&&w.breakLine==-1);
    click(w,A::Add,int(O::In));click(w,A::Add,int(O::Out));click(w,A::Undo);
    click(w,A::Tab,0);CHECK(w.scroll==previous&&w.breakLine==42&&w.script()[0].arg==47);
    click(w,A::Undo);CHECK(w.script()==initial&&w.breakLine<0);
    click(w,A::Tab,1);click(w,A::Redo);CHECK(w.script()==w.level().starter);
    click(w,A::Tab,0);click(w,A::Redo);CHECK(w.script()[0].arg==47);
    key(w,Qt::Key_Home);CHECK(w.scroll==0&&w.selectedRow==0);
    QTest::mouseClick(&w,Qt::LeftButton,Qt::ControlModifier,locate(w,A::Param,0));refresh(w);
    CHECK(w.selectedRow==47&&w.overlay==M::None);
    key(w,Qt::Key_PageUp);CHECK(w.selectedRow==37);
    key(w,Qt::Key_PageDown);CHECK(w.selectedRow==47);
    key(w,Qt::Key_Home);
    auto old=w.script();drag(w,A::Param,0,{907,315});CHECK(w.script()==old);
    QTest::mousePress(&w,Qt::LeftButton,Qt::NoModifier,locate(w,A::Param,0));
    QTest::mouseMove(&w,low);CHECK(w.dragging);
    w.clock+=200;w.pulse(200);CHECK(w.scroll==1);
    key(w,Qt::Key_Escape);CHECK(!w.dragging&&w.scroll==0&&w.script()==old);
    QTest::mouseRelease(&w,Qt::LeftButton,Qt::NoModifier,low);refresh(w);
    CHECK(w.script()==old);
    key(w,Qt::Key_End);click(w,A::Fast);CHECK(w.overlay==M::Failed);
    click(w,A::Continue);click(w,A::Log);CHECK(w.overlay==M::Log&&w.state.steps<10);
}
static void experiments(){
    Window w("");w.ticker.stop();w.resize(1366,768);w.show();refresh(w);
    click(w,A::ToLab,2);CHECK(w.overlay==M::Book&&w.bookTab==1);
    click(w,A::Station,12);click(w,A::Choose,id(P::Erase));CHECK(w.lab&&w.selected<0);
    click(w,A::Node,5);click(w,A::Add,int(O::Erase));
    click(w,A::Node,10);click(w,A::Add,int(O::RotateL));
    click(w,A::Node,18);click(w,A::Add,int(O::Black));
    CHECK(w.script()==w.level().example);
    click(w,A::Step);CHECK(!w.state.tree.nodes.count(5));
    click(w,A::Proof);CHECK(w.overlay==M::Proof&&w.proofPath[0]==0&&w.proofPath[1]==3);
    click(w,A::ProofLeaf,1);CHECK(w.proofPath[0]==1&&w.proofSlot==1);
    click(w,A::ProofLeaf,0);CHECK(w.proofPath[1]==0&&w.proofSlot==0);
    key(w,Qt::Key_Tab);key(w,Qt::Key_Left);CHECK(w.proofSlot==1&&w.proofPath[1]==3);
    click(w,A::ProofChange,3);CHECK(w.proofPath[1]==0);
    click(w,A::ProofExtreme);CHECK(w.proofPath[0]==0&&w.proofPath[1]==3);
    key(w,Qt::Key_V);CHECK(w.overlay==M::None&&w.state.steps==1&&!w.state.tree.nodes.count(5));
    click(w,A::Step);CHECK(w.state.tree.root==15);
    click(w,A::Step);finish(w);CHECK(w.verdict.passed&&w.completed()==0);
    click(w,A::Retry);click(w,A::Clear);click(w,A::Blank);click(w,A::Lab);
    CHECK(w.editor->isVisible()&&w.editError.isEmpty());
    w.editor->setPlainText("10 5\n10 5 5 B\n5 . . B");refresh(w);
    CHECK(!w.editError.isEmpty()&&!exists(w,A::InputUse));
    QTest::keyClick(w.editor,Qt::Key_Return,Qt::ControlModifier);refresh(w);
    CHECK(w.overlay==M::Input&&!w.editError.isEmpty());
    click(w,A::InputReset);
    w.editor->setPlainText("10 18\n10 5 15 B\n5 . . B\n15 . 18 B\n18 . . R");
    refresh(w);CHECK(w.editError.isEmpty());
    QTest::keyClick(w.editor,Qt::Key_Return,Qt::ControlModifier);refresh(w);
    CHECK(w.custom&&w.sample().goal==18&&w.record().usingCustom);
    CHECK(workshopBrief(w.level(),w.sample()).contains("18"));
    click(w,A::Node,18);click(w,A::Add,int(O::Erase));click(w,A::Fast);
    CHECK(w.overlay==M::Done&&w.verdict.passed&&w.completed()==0);
    click(w,A::Continue);click(w,A::Sample);CHECK(!w.custom&&!w.record().data.isEmpty());
    click(w,A::SampleList);click(w,A::ExampleData);CHECK(w.custom&&w.sample().goal==18);
    click(w,A::Lab);w.editor->setPlainText("37 37\n37 . . B");refresh(w);click(w,A::InputUse);
    CHECK(w.toast.contains("第 01 行")&&w.toast.contains("18")&&w.script().at(0).arg==18);
    auto param=w.hit(w.local(locate(w,A::Param,0)));
    CHECK(param.tip.contains("点击重选"));
    click(w,A::Fast);CHECK(w.overlay==M::Failed&&w.failure.contains("18"));
    click(w,A::Retry);click(w,A::Param,0);click(w,A::Option,37);click(w,A::Fast);
    CHECK(w.overlay==M::Done&&w.state.tree.nodes.empty());click(w,A::Continue);
    key(w,Qt::Key_V);CHECK(w.overlay==M::Proof&&exists(w,A::ProofLeaf,0)&&!exists(w,A::ProofChange,0));
    key(w,Qt::Key_Escape);
    click(w,A::Lab);QTest::keyClick(w.editor,Qt::Key_Escape);refresh(w);CHECK(!w.editor->isVisible());
    click(w,A::Book);click(w,A::Choose,id(P::Balance));click(w,A::SampleList);
    for(int i=0;i<20;i++)click(w,A::NextPage);
    CHECK(!exists(w,A::NextPage));click(w,A::ChooseSample,409);CHECK(w.batch==409);
    click(w,A::Add,int(O::PaintDark));CHECK(w.overlay==M::Argument);
    click(w,A::Option,Distant);CHECK(w.script().back().arg==Distant);
    click(w,A::Param,0);click(w,A::Option,Nephew);CHECK(w.script().back().arg==Nephew);
    answer(w);click(w,A::Param,1);CHECK(w.argPage==1);
    click(w,A::PrevPage);click(w,A::Option,4);CHECK(w.script()[1].arg==4);click(w,A::Undo);
    click(w,A::Fast);CHECK(w.overlay==M::Done);
    click(w,A::Next);CHECK(w.overlay==M::Book);
    click(w,A::Station,7);click(w,A::Choose,id(P::Routes));
    click(w,A::Edge,0);click(w,A::Add,int(O::Add));CHECK(w.script().back().arg==0);
    click(w,A::Row,0);click(w,A::Edge,4);CHECK(w.script()[0].arg==4);
    click(w,A::Param,0);click(w,A::Option,3);CHECK(w.script()[0].arg==3);
    click(w,A::Book);click(w,A::Station,8);click(w,A::Choose,id(P::Sort));
    click(w,A::Pair,2);click(w,A::Add,int(O::Compare));CHECK(w.script()[0].arg==2);
    click(w,A::Param,0);click(w,A::Option,0);CHECK(w.script()[0].arg==0);
    click(w,A::Book);click(w,A::Station,5);click(w,A::Choose,id(P::Huffman));
    click(w,A::Node,3);click(w,A::Add,int(O::ChooseTree));CHECK(w.script().back().arg==3);
    click(w,A::Param,0);click(w,A::Option,5);CHECK(w.script().back().arg==5);
    click(w,A::Book);click(w,A::Station,2);click(w,A::Choose,id(P::Splice));
    click(w,A::Add,int(O::Unlink));click(w,A::Option,1);click(w,A::Node,5);click(w,A::Add,int(O::Stitch));
    CHECK(w.script()[0].arg==1&&w.script()[1].arg==5);
    click(w,A::Book);click(w,A::SwitchTab,0);click(w,A::Station,1);click(w,A::Choose,0);click(w,A::Skip);
    click(w,A::Add,int(O::Jump));click(w,A::ToLab);
    CHECK(w.lab&&w.overlay==M::Input&&w.script()==w.level().example);
    w.editor->setPlainText("3 -7 9 0 -1");refresh(w);click(w,A::InputUse);
    click(w,A::Fast);CHECK(w.overlay==M::Done&&w.completed()==0);
    click(w,A::Continue);click(w,A::Clear);click(w,A::Restore);
    key(w,Qt::Key_B);click(w,A::SwitchTab,0);click(w,A::Choose,0);
    click(w,A::ToLab);CHECK(w.lab&&w.overlay==M::Input&&w.script()==w.level().starter);
    click(w,A::Close);key(w,Qt::Key_B);click(w,A::SwitchTab,0);click(w,A::Choose,0);
    CHECK(!w.lab&&!w.custom&&w.script()==w.level().example);
    click(w,A::Clear);click(w,A::Restore);CHECK(w.script()==w.level().starter);
    // A six-letter unrolled program passes the visible input but fails another one.
    auto full=Script{};
    for(int i=0;i<6;i++){full.push_back({O::In});full.push_back({O::Out});}
    w.apply(full);refresh(w);click(w,A::Fast);CHECK(w.overlay==M::Failed&&w.wrongBatch>=0);
    int failed=w.wrongBatch;click(w,A::Inspect);CHECK(w.batch==failed&&w.script()==full&&!w.state.steps);
    w.apply(w.level().example);refresh(w);click(w,A::Fast);CHECK(w.overlay==M::Done&&w.completed()==1);
    click(w,A::Retry);
    for(int m=0;m<int(levels().size());++m){
        w.loadMission(m,true,false);w.apply(w.level().example);
        w.activate({A::ChooseSample,0,{},{}});refresh(w);key(w,Qt::Key_E);
        CHECK(w.editor->isVisible()&&w.editError.isEmpty());
        click(w,A::InputUse);CHECK(w.custom&&w.record().usingCustom);
        click(w,A::Fast);CHECK(w.overlay==M::Done&&w.completed()==1);
        click(w,A::Continue);
        // Inspect and replay a nontrivial checkpoint for every data structure.
        int total=w.state.steps;
        CHECK(int(w.history.size())==total);
        click(w,A::Log);CHECK(w.overlay==M::Log);
        int checkpoint=std::max(0,total-2);
        if(checkpoint>0&&(checkpoint-1)/8<w.argPage)click(w,A::PrevPage);
        click(w,A::SeekStep,checkpoint);CHECK(w.state.steps==checkpoint);
        click(w,A::Fast);CHECK(w.overlay==M::Done&&w.state.steps==total);
        click(w,A::Continue);
    }
    // The smallest supported viewport and an ultrawide letterbox retain all hot spots.
    for(auto size:{QSize(896,504),QSize(1280,720),QSize(1920,1080),QSize(1920,800),QSize(1216,950)}){
        w.resize(size);w.loadMission(id(P::Delivery),true);w.apply(w.level().starter);refresh(w);
        drag(w,A::Add,int(O::Jump),{1300,463});CHECK(w.script()==w.level().example);
        click(w,A::Param,2);click(w,A::Option,0);
        click(w,A::Fast);CHECK(w.overlay==M::Done);
        click(w,A::Retry);click(w,A::Lab);CHECK(w.rect().contains(w.editor->geometry()));
        click(w,A::Close);CHECK(!w.editor->isVisible());
    }
}
static void profiles(){
    QTemporaryDir root;CHECK(root.isValid());
    const auto path=root.filePath("test-档案.json");
    {
        Window w(path);w.ticker.stop();w.resize(1280,720);w.show();refresh(w);
        w.loadMission(0,false,false);w.apply(w.level().example);w.fastForward();w.home();refresh(w);
        key(w,Qt::Key_F11);CHECK(w.fullScreenChoice&&w.isFullScreen());
        click(w,A::Profiles);CHECK(w.previews[0].stars==3&&w.previews[1].status==SlotInfo::Empty);
        click(w,A::SelectProfile,1);CHECK(w.slot==1&&w.completed()==0&&w.script()==w.level().starter);
        CHECK(!w.fullScreenChoice&&!w.isFullScreen());
        key(w,Qt::Key_P);key(w,Qt::Key_1);CHECK(w.fullScreenChoice&&w.isFullScreen());
        key(w,Qt::Key_F11);CHECK(!w.fullScreenChoice&&!w.isFullScreen());
        key(w,Qt::Key_P);key(w,Qt::Key_2);
        w.loadMission(id(P::Erase),true);w.apply(w.level().example);w.home();refresh(w);
        key(w,Qt::Key_P);key(w,Qt::Key_3);CHECK(w.slot==2&&w.bench[id(P::Erase)].scripts[0].empty());
        key(w,Qt::Key_P);key(w,Qt::Key_2);CHECK(w.bench[id(P::Erase)].scripts[0]==levels()[id(P::Erase)].example);
    }
    {Window w(path);CHECK(w.slot==1&&w.completed()==0);w.openProfiles();w.selectProfile(0);CHECK(w.stars()==3);}
    QFile f(path);CHECK(f.open(QIODevice::ReadOnly));const auto original=f.readAll();f.close();
    auto put=[&](QString file,QByteArray bytes){
        QFile dst(file);CHECK(dst.open(QIODevice::WriteOnly)&&dst.write(bytes)==bytes.size());
    };
    auto doc=QJsonDocument::fromJson(original).object();
    for(const auto& key:{"route","workshop"})for(int k=0;k<3;k++){
        auto bad=doc;auto list=bad[key].toArray();
        if(!k)list.removeAt(6);
        if(k==1)list.replace(4,list.at(9));
        if(k==2){auto item=list.at(0).toObject();item["mission"]=982;list.replace(0,item);}
        bad[key]=list;put(path,QJsonDocument(bad).toJson());put(path+".bak",original);
        Window w(path);CHECK(w.canSave&&w.stars()==3&&w.completed()==1);
    }
    auto newer=doc;newer["version"]=33;
    put(path,QJsonDocument(newer).toJson());put(path+".bak",original);
    {Window w(path);CHECK(!w.canSave&&w.stars()==0);}
    {Window w(path);w.openProfiles();w.selectProfile(1);CHECK(w.slot==1&&w.canSave);w.openProfiles();w.selectProfile(0);CHECK(w.slot==1);}
    put(path+".active","1");
    for(int fault=0;fault<5;fault++){
        auto bad=doc;
        if(fault==0)bad.remove("orders");
        if(fault==1)bad.remove("yard");
        if(fault==2){
            auto y=bad["yard"].toObject();auto pages=y["sheets"].toArray();
            auto stack=pages[0].toObject();stack["moves"]=QJsonArray{QJsonArray{int(yard::Tool::Take),2,-1,-1}};
            stack["cursor"]=0;pages[0]=stack;y["sheets"]=pages;bad["yard"]=y;
        }
        if(fault==3){
            auto orders=bad["orders"].toArray();orders.replace(3,orders.at(1));bad["orders"]=orders;
        }
        if(fault==4){
            auto route=bad["route"].toArray();auto first=route[0].toObject();
            auto work=first["work"].toArray();work[1]=QJsonArray{QJsonArray{int(O::Jump),800}};
            first["work"]=work;route[0]=first;bad["route"]=route;
        }
        put(path,QJsonDocument(bad).toJson());put(path+".bak",original);
        Window w(path);CHECK(w.canSave&&w.stars()==3);
    }
    doc["version"]=3;doc.remove("yard");doc.remove("station");doc.remove("orders");
    auto legacy=QJsonDocument(doc).toJson();put(path,legacy);
    {Window w(path);CHECK(w.stars()==3);w.save();}
    QFile migrated(path+".v3");CHECK(migrated.open(QIODevice::ReadOnly)&&migrated.readAll()==legacy);
    CHECK(f.open(QIODevice::ReadOnly)&&QJsonDocument::fromJson(f.readAll())["version"].toInt()==4);f.close();
    {Window w(path);w.rate=2;put(path,"external");w.save();CHECK(!w.canSave);}
    CHECK(f.open(QIODevice::ReadOnly)&&f.readAll()=="external");
    // Two instances load the same empty desk. The second must not be able to
    // overwrite the first or abandon its own unsaved sandbox on slot change.
    auto same=root.filePath("双窗口.json");
    {
        Window first(same);Window second(same);
        first.openYard();first.yardDo(yard::Tool::Demo);
        second.openYard();second.yardDo(yard::Tool::Put);
        first.dismiss();second.dismiss();second.openProfiles();second.selectProfile(1);
        CHECK(first.canSave&&!second.canSave&&second.slot==0&&second.experiments.current().pos==1);
    }
    {Window recovered(same);CHECK(recovered.canSave&&recovered.experiments.current().board.values.size()==4);}
}
static void files(){
    QTemporaryDir root;CHECK(root.isValid());
    auto path=root.filePath("松果 邮局/模拟存档.json");
    {
        Window w(path);w.ticker.stop();w.sound=false;w.rate=3;w.musicVolume=7;w.ambientVolume=2;
        for(int m=0;m<countIn(1);++m){
            w.loadMission(m,false,false);w.apply(w.level().example);w.fastForward();
            CHECK(w.overlay==M::Done&&w.starNow==7);
        }
        CHECK(w.seals()==1&&w.earned(1)&&!w.earned(2));w.wear(1);w.souvenir=0;
        w.loadMission(id(P::Pairs),true);w.record().active=2;w.apply(w.level().example);
        w.showEditor();w.editor->setPlainText("-5 0 7 96");w.activate({A::InputUse,0,{},{}});
        CHECK(w.record().usingCustom&&w.lab);
        w.save();CHECK(w.canSave&&QFile::exists(path)&&QFile::exists(path+".bak"));
    }
    {
        Window w(path);w.ticker.stop();CHECK(!w.sound&&w.rate==3&&w.musicVolume==7&&w.ambientVolume==2);
        CHECK(w.completed()==countIn(1)&&w.outfit==1&&w.souvenir==0);
        w.activate({A::Start,0,{},{}});CHECK(w.overlay==M::Letter&&w.storyChapter==1);
        w.storyAdvance();CHECK(w.overlay==M::Story&&w.mission==firstOf(2)&&w.stampsRead==1);
        w.loadMission(id(P::Pairs),true);CHECK(w.custom&&w.sample().a==Numbers({-5,0,7,96}));
        CHECK(w.record().active==2&&w.script()==w.level().example);
        w.activate({A::Sample,0,{},{}});CHECK(!w.custom&&!w.record().data.isEmpty());
        w.activate({A::Charm,0,{},{}});CHECK(w.souvenir==-1);w.save();
    }
    {
        Window w(path);w.ticker.stop();w.loadMission(id(P::Pairs),true);
        CHECK(w.souvenir==-1&&!w.custom&&!w.record().data.isEmpty());
        w.activate({A::ExampleData,0,{},{}});CHECK(w.custom&&w.sample().a[3]==96);
    }
    QFile f(path);
    CHECK(f.open(QIODevice::WriteOnly));f.write("invalid archive");f.close();
    {
        Window w(path);w.ticker.stop();CHECK(w.canSave&&w.completed()==countIn(1));
        auto folder=QFileInfo(path).dir();auto damaged=folder.entryList({"*.damaged-*"},QDir::Files);
        CHECK(damaged.size()==1);QFile copy(folder.filePath(damaged[0]));
        CHECK(copy.open(QIODevice::ReadOnly)&&copy.readAll()=="invalid archive");
    }
    CHECK(f.open(QIODevice::ReadOnly));CHECK(QJsonDocument::fromJson(f.readAll()).isObject());f.close();
    auto protectedPath=root.filePath("corrupt.json");QFile invalid(protectedPath);
    CHECK(invalid.open(QIODevice::WriteOnly));invalid.write("broken");invalid.close();
    {Window w(protectedPath);w.ticker.stop();CHECK(!w.canSave);w.loadMission(0,false,false);w.apply(w.level().example);}
    CHECK(invalid.open(QIODevice::ReadOnly)&&invalid.readAll()=="broken");
}
