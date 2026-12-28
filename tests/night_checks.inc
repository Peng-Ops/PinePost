// Exercise the new desks through their visible controls and the same timer
// slices the window uses during regular play.
static void orderChecks(){
    QTemporaryDir folder;CHECK(folder.isValid());auto path=folder.filePath("relay.json");
    {
        Window w(path);w.ticker.stop();w.resize(1280,720);w.show();refresh(w);
        key(w,Qt::Key_J);CHECK(w.overlay==M::Orders&&!w.completed());
        for(int ch=1;ch<=12;ch++){
            click(w,A::SelectOrder,ch);CHECK(exists(w,A::Leg,0)&&!exists(w,A::Leg,1));
            key(w,Qt::Key_3);CHECK(w.overlay==M::Orders);
            click(w,A::Leg,0);CHECK(w.onDuty());
            for(int k=0;k<3;k++){
                CHECK(w.leg==k&&w.relayStation==ch&&w.overlay==M::None);
                if(ch==7&&k==2){
                    CHECK(w.script().size()==4&&w.sample().budget==10);
                    click(w,A::Fast);CHECK(w.overlay==M::Failed&&w.failure.contains("药箱"));
                    click(w,A::Retry);
                }
                answer(w);click(w,A::Compare);CHECK(w.trials[0].count==w.trialCount());
                CHECK(deliveredLegs(w.dispatches[ch-1].stamps)==k);key(w,Qt::Key_Escape);
                click(w,A::Fast);CHECK(w.overlay==M::Done&&w.verdict.passed&&w.legTotal()==3*(ch-1)+k+1);
                CHECK(!w.completed()&&!w.expedites()&&!w.stars()&&!w.progress[0].visited);
                click(w,A::Next);
            }
            CHECK(w.overlay==M::Orders&&w.stamped()==ch);
        }
        click(w,A::SelectOrder,7);click(w,A::Leg,2);
        const auto old=w.dispatches[6].stamps[2];
        auto code=w.script();code.back().arg=6;w.apply(code);refresh(w);
        click(w,A::Fast);CHECK(w.overlay==M::Done&&w.dispatches[6].stamps[2]==old&&!w.firstClear);
        click(w,A::Orders);click(w,A::Title);
        CHECK(w.overlay==M::Title&&!w.onDuty());w.openProfiles();w.selectProfile(1);
        CHECK(w.stamped()==0&&w.legTotal()==0);w.openProfiles();w.selectProfile(0);
        CHECK(w.stamped()==12&&w.legTotal()==36&&!w.completed()&&w.canSave);
    }
    {
        Window w(path);w.ticker.stop();CHECK(w.stamped()==12&&!w.completed()&&w.canSave);
        w.enterLeg(7,2);CHECK(w.script().back().arg==6&&w.dispatches[6].stamps[2].back().arg==4);
        w.home();w.loadMission(id(P::Routes),true,false);CHECK(!w.onDuty()&&w.script().empty());
    }
}
static void clinicChecks(){
    Window w("");w.ticker.stop();w.resize(1280,720);w.show();w.loadMission(id(P::Balance),true,false);refresh(w);
    key(w,Qt::Key_F7);CHECK(w.overlay==M::Clinic);click(w,A::Study,3);
    CHECK(w.grouped()&&w.drill==3&&w.batch==0);
    w.apply({{O::Extract}});refresh(w);
    click(w,A::Fast);CHECK(w.overlay==M::Failed);click(w,A::Clinic);CHECK(w.overlay==M::Checking);
    key(w,Qt::Key_Escape);CHECK(w.overlay==M::Failed&&w.state.steps==1);
    click(w,A::Clinic);completeReview(w);CHECK(w.review.firstMiss[3]==0);
    CHECK(!w.review.reasons[3].isEmpty());click(w,A::TraceDrill,3);
    CHECK(w.overlay==M::Log&&w.state.steps==1&&w.history.size()==1&&!w.failure.isEmpty()&&!w.stars());
    click(w,A::SeekStep,0);CHECK(!w.state.steps&&!w.resolved&&w.failure.isEmpty());
    key(w,Qt::Key_F7);completeReview(w);
    key(w,Qt::Key_4,Qt::ControlModifier);CHECK(w.overlay==M::Log);
    key(w,Qt::Key_Escape);key(w,Qt::Key_F7);completeReview(w);
    click(w,A::Study,3);CHECK(w.batch==0&&w.script().size()==1);
    w.apply(w.level().example);refresh(w);
    key(w,Qt::Key_F7);completeReview(w);
    std::set<int> all;
    for(int i=0;i<drillCount;++i){
        const auto& indices=training().groups[i].indices;
        CHECK(!indices.empty()&&w.review.passed[i]==int(indices.size()));
        for(int j:indices)CHECK(all.insert(j).second&&training().labels[j]==i);
        std::printf("Training group %d: %d cases\n",i+1,int(indices.size()));
    }
    CHECK(all.size()==410);click(w,A::Study,0);
    for(int i=0;i<drillCount;++i){
        auto& ids=training().groups[i].indices;
        CHECK(w.drill==i&&w.batch==ids.front()&&w.script()==w.level().example);
        click(w,A::Sample);CHECK(w.batch==ids[1%ids.size()]);
        click(w,A::Compare);completeReview(w);CHECK(w.trials[0].count==int(ids.size()));
        click(w,A::TrialCase,0);CHECK(w.batch==ids[0]);
        click(w,A::Fast);completeReview(w);
        CHECK(w.overlay==M::Done&&w.verdict.checked==int(ids.size())&&!w.stars());
        click(w,A::Next);
    }
    CHECK(w.drill==drillCount);click(w,A::Fast);CHECK(w.overlay==M::Checking);
    w.pulse(16);CHECK(w.review.checked>0&&w.review.checked<410);refresh(w);
    click(w,A::CancelReview);CHECK(w.state.ended&&w.overlay==M::None&&!w.stars());
    click(w,A::Fast);completeReview(w);CHECK(w.verdict.checked==410&&w.overlay==M::Done&&!w.stars());
    click(w,A::Clinic);completeReview(w);click(w,A::Study,-1);
    CHECK(w.oneInput()&&w.script()==w.level().example);
    w.lab=false;w.changeLevel(id(P::Balance));w.apply(w.level().example);refresh(w);
    click(w,A::Step);click(w,A::Compare);CHECK(w.overlay==M::Checking);
    key(w,Qt::Key_Escape);CHECK(w.state.steps==1&&w.history.size()==1&&w.overlay==M::None);
    click(w,A::Clinic);completeReview(w);click(w,A::Study,5);click(w,A::Fast);completeReview(w);
    CHECK(!w.stars());click(w,A::Next);CHECK(!w.lab&&w.drill==-1);
    click(w,A::Fast);CHECK(w.overlay==M::Checking);key(w,Qt::Key_Escape);CHECK(!w.stars());
    click(w,A::Fast);completeReview(w);CHECK(w.verdict.checked==410&&w.stars()==3);
}
