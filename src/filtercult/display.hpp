struct Display:widget::TransparentWidget {
    FilterCult* m=nullptr;
    static constexpr int N=4096, W=410;
    dsp::RealFFT fft{N};
    alignas(16) float in[N]{}, out[2*N]{};
    Sample history[N]{};
    int head=0;
    float traces[18][W+1]{};
    struct CurveState {
        std::array<float,COUNT> values{};
        bool gate=false,valid=false,visible=false;
    } previous[16];
    int channels=1,visibleCount=1,front=0,hoverDot=-1;
    int probeCursor=0;
    bool summed=false;
    int source=0;
    unsigned hidden=0;
    float rate=0;
    double last=-1;
    Channel probe;
    Tuning tuning;
    int binStart[W+1]{}, binEnd[W+1]{};
    float binFrac[W+1]{};

    static const std::array<float,N>& hannWindow() {
        static const auto w = [] {
            std::array<float,N> a{};
            for(int i=0;i<N;i++) a[i]=.5f-.5f*cosf(float(2*M_PI*i)/N);
            return a;
        }();
        return w;
    }

    void rebuildBins() {
        float bin=20.f*N/rate;
        for(int x=0;x<=W;x++){
            float next=std::min(float(N/2-2),20.f*N/rate*powf(1000.f,float(x+1)/W));
            int k=int(bin);
            binStart[x]=k;
            binFrac[x]=bin-k;
            binEnd[x]=int(std::ceil(next));
            bin=next;
        }
    }

    void transform(int t) {
        fft.rfft(in,out);
        auto magSq=[&](int i){float r=out[2*i],im=out[2*i+1];return r*r+im*im;};
        const float scale=t>=2?10.f:4.f/(5*N);
        const float offset=t>=2?48.f:72.f;
        const float mult=104.f/(t>=2?60.f:78.f);
        for(int x=0;x<=W;x++){
            int k=binStart[x];
            float amp=k?std::lerp(std::sqrt(magSq(k)),std::sqrt(magSq(k+1)),binFrac[x]):std::sqrt(magSq(1));
            float maxSq=amp*amp;
            for(int j=k+1;j<binEnd[x];j++)maxSq=std::max(maxSq,magSq(j));
            float db=10.f*log10f(std::max(1e-12f,maxSq*(scale*scale)));
            float h=std::clamp((db+offset)*mult,0.f,104.f);
            traces[t][x]=t>=2?h:std::max(h,traces[t][x]-4.f);
        }
    }
    void update(float* v,bool gate,int focus=0) {
        int n=m?m->voices.load(std::memory_order_acquire):1;
        unsigned mask=n>1?m->hidden.load():0;
        int next=n>1&&m->selected.load()<0?sumTag(n,mask):focus;
        if(next!=source||n!=channels){
            source=next;
            channels=n;
            summed=source<0;
            front=focus;
            // Do not blend samples or peak decay across different voices.
            head=0;
            std::fill_n(history,N,Sample{});
            for(int t=0;t<2;t++)std::fill_n(traces[t],W+1,0.f);
            last=-1;
        }
        if(mask!=hidden){hidden=mask;last=-1;}
        double now=system::getTime();
        if(now-last<1./30)return;
        last=now;
        float sr=APP->engine->getSampleRate();
        if(rate!=sr){
            rate=sr;probe.prepare(sr);
            rebuildBins();
            for(auto& cache:previous)cache.valid=false;
        }
        if(m){
            Sample batch[256];
            size_t got;
            while((got=m->scope.shiftBuffer(batch,256))>0){
                for(size_t i=0;i<got;i++){
                    if(batch[i].channel!=source)continue;
                    history[head]=batch[i];head=(head+1)%N;
                }
            }
            const auto& win=hannWindow();
            for(int t=0;t<2;t++){
                for(int i=0;i<N;i++){
                    auto a=history[(head+i)%N];
                    in[i]=(t?a.wet:a.dry)*win[i];
                }
                transform(t);
            }
        }
        visibleCount=summed?0:1;
        for(auto& cache:previous)cache.visible=false;
        int probeBudget=4;
        if(!summed)updateCurve(front,v,gate,probeBudget,true);
        for(int step=0;step<channels;step++){
            int ch=(probeCursor+step)%channels;
            if((hidden&(1u<<ch))||(!summed&&ch==front))continue;
            float values[COUNT];
            bool chGate=false;
            if(!m->view[ch].snapshot(values,chGate))continue;
            values[TYPE]=roundf(safeClamp(values[TYPE],0.f,float(ModeCount-1)));
            updateCurve(ch,values,chGate,probeBudget,false);
            if(previous[ch].visible)visibleCount++;
        }
        if(channels>0)probeCursor=(probeCursor+4)%channels;
    }
    static bool closeValues(const float* a,const std::array<float,COUNT>& b){
        if(a[TYPE]!=b[TYPE])return false;
        for(int i=1;i<COUNT;i++)
            if(std::abs(a[i]-b[i])>1e-4f)return false;
        return true;
    }
    void updateCurve(int ch,const float* v,bool gate,int& budget,bool priority){
        auto& cache=previous[ch];
        cache.visible=true;
        // Exact duplicates would hide one another. Prioritize the foreground.
        for(int j=0;j<channels;j++){
            if(j==ch)continue;
            auto& prior=previous[j];
            if(prior.visible&&prior.gate==gate&&closeValues(v,prior.values)){
                cache.visible=false;
                return;
            }
        }
        if(cache.valid&&gate==cache.gate&&closeValues(v,cache.values))return;
        if(!priority&&cache.valid&&budget<=0)return;
        if(!priority&&budget>0)--budget;
        oxo::s2::simd::ScopedNoDenormals noDenormals;
        cache.valid=true;cache.gate=gate;
        std::copy_n(v,COUNT,cache.values.begin());
        auto s=FilterCult::setting(v,gate,tuning);
        probe.reset();
        if(IsGateFilter(s.p.mode)||s.p.mode==kVowelXY)
            for(int i=0;i<int(rate*.012);i++)probe.tick(0,s);
        if(s.p.mode==kSampleHold) {
            // Align the test impulse with the first sample capture.
            int wait=std::min(int(rate),int(ceil(rate/(36*exp2(s.cutoff/12.7))))-1);
            for(int i=0;i<wait;i++)probe.tick(0,s);
        }
        for(int i=0;i<N;i++)in[i]=probe.tick(i==0?.1:0,s);
        transform(2+ch);
    }
    NVGcolor voiceColor(int ch) const {
        return paletteColor(voiceAccentIndex(m,ch),true);
    }
    void drawVoices(NVGcontext* g,float x,float y,float width,float height) const {
        for(int ch=channels-1;ch>=0;ch--){
            if((!summed&&ch==front)||!previous[ch].visible)continue;
            auto color=voiceColor(ch);
            color.a=summed?std::max(.58f,1.f-.026f*visibleCount):std::max(.32f,.78f-.035f*visibleCount);
            nvgBeginPath(g);
            for(int j=0;j<=W;j++){
                float value=y+height*(1-traces[2+ch][j]/104);
                if(j)nvgLineTo(g,x+width*j/W,value);else nvgMoveTo(g,x,value);
            }
            nvgStrokeWidth(g,summed?(visibleCount>6?1.25f:1.65f):(visibleCount>6?1.f:1.25f));
            nvgStrokeColor(g,color);nvgStroke(g);
        }
    }
    float dotPitch() const {return std::min(19.f,171.f/std::max(1,channels-1));}
    float dotX(int ch) const {return 205+(ch-.5f*(channels-1))*dotPitch();}
    void drawDots(NVGcontext* g) const {
        int selected=m->selected.load();
        for(int ch=0;ch<channels;ch++){
            float x=dotX(ch);
            auto color=voiceColor(ch);
            if(selected==ch){
                auto glow=color;
                glow.a=.16f;circle(g,x,40,9.5f,glow);
                glow.a=.38f;circle(g,x,40,6.6f,glow);
                circle(g,x,40,5.2f,rgb(0xffffff));
                circle(g,x,40,4.3f,color);
                circle(g,x,40,2.1f,rgb(0xffffff,210));
            }else{
                if(ch==hoverDot)circle(g,x,40,5.2f,rgb(0xffffff,180));
                color.a=m->view[ch].visible.load()||(!summed&&ch==front)?.92f:.42f;
                if(hidden&(1u<<ch)){
                    color.a=.8f;
                    circle(g,x,40,4.2f,color);
                    line(g,x-3.1f,43.1f,x+3.1f,36.9f,rgb(0),1.9f);
                }else circle(g,x,40,4.2f,color);
            }
        }
    }
    void drawLayer(const DrawArgs& args,int layer) override {
        if(layer!=1)return;
        auto g=args.vg;
        float v[COUNT];
        bool focusGate=true;
        int focus=m?m->foreground():0;
        if(m)m->view[focus].snapshot(v,focusGate);
        else for(int i=0;i<COUNT;i++)v[i]=defaults[i];
        for(int i=0;i<COUNT;i++)v[i]=safeClamp(v[i],0.f,i==TYPE?float(ModeCount-1):1.f);
        v[TYPE]=roundf(v[TYPE]);
        int mode=std::clamp(int(v[TYPE]),0,ModeCount-1);
        update(v,focusGate,focus);
        auto col=voiceColor(front),muted=rgb(0x989891),grid=rgb(0x343432);
        // Bright response, quieter outline and translucent fill for each accent.
        static const int tones[][3]={
            {0xff3727,0xe5334b,0xc8102e}, {0xffdf24,0xe6b42b,0xc68a0e},
            {0x4af87a,0x32c66a,0x12904a}, {0x679fff,0x527de6,0x274fc5},
            {0x25ffcf,0x1acaaa,0x009782}, {0xf47dff,0xd350e0,0x9b2eb7}
        };
        auto& tone=tones[voiceAccentIndex(m,front)];
        const auto response=rgb(tone[0]), input=rgb(0x929292), output=rgb(tone[1]);
        float hz=18*exp2f(10*v[CUT]);
        bool mixed=false;
        float low=hz,high=hz;
        constexpr int controls[]={RES,DRIVE,MIX};
        constexpr const char* names[]={"RES","DRIVE","MIX"};
        int minPct[3]{},maxPct[3]{};
        if(summed){
            low=1e6f;high=0;
            for(int ch=0;ch<channels;ch++){
                if(!previous[ch].visible)continue;
                const auto& values=previous[ch].values;
                float f=18*exp2f(10*values[CUT]);
                for(int i=0;i<3;i++){
                    int pct=std::lround(100*values[controls[i]]);
                    if(high==0)minPct[i]=maxPct[i]=pct;
                    else {
                        minPct[i]=std::min(minPct[i],pct);
                        maxPct[i]=std::max(maxPct[i],pct);
                    }
                }
                if(high==0)mode=int(values[TYPE]);
                mixed|=mode!=int(values[TYPE]);
                low=std::min(low,f);high=std::max(high,f);
            }
            if(!high){
                low=high=hz;
                for(int i=0;i<3;i++)minPct[i]=maxPct[i]=std::lround(100*v[controls[i]]);
            }
        }
        auto name=mixed?"Multiple types":modeName(mode);
        float nameSize=std::min(17.f,266.f/name.size());
        label(g,10,16,name,col,nameSize,NVG_ALIGN_LEFT,true);
        bool notes=m&&m->notes.load();
        auto freq=cutoffText(low,notes);
        if(high>low){
            auto shortPitch=[&](float f){
                if(notes){
                    auto text=cutoffText(f,true);
                    return text.substr(0,text.find(" "));
                }
                return f>=1000?string::f("%.2fk",f/1000):string::f("%.0f",f);
            };
            freq=shortPitch(low)+" - "+shortPitch(high);
            if(!notes&&high<1000)freq+=" Hz";
        }
        if(!summed&&(mode==kVowelXY||mode==kClassicDiode))
            label(g,318,16,string::f("CUT %.0f",127*v[CUT]),muted,10,NVG_ALIGN_RIGHT,true);
        label(g,420,16,freq,col,high>low?14:17,NVG_ALIGN_RIGHT,true);
        label(g,10,40,mixed?"MULTI":string::f("%02d/%d",mode+1,ModeCount),muted,10,NVG_ALIGN_LEFT,true);
        label(g,45,40,"IN",input,10,NVG_ALIGN_LEFT,true);
        label(g,63,40,"OUT",output,10,NVG_ALIGN_LEFT,true);
        if(channels>1){
            label(g,105,40,summed?"SUM":string::f("%d/%d",front+1,channels),col,9,NVG_ALIGN_RIGHT,true);
            drawDots(g);
        }
        if(summed){
            // Fixed columns keep the voice targets clear even at 16 channels.
            for(int i=0;i<3;i++){
                float x=319+42*i;
                auto value=minPct[i]==maxPct[i]?string::f("%d%%",minPct[i])
                    :string::f("%d-%d%%",minPct[i],maxPct[i]);
                label(g,x,34,names[i],muted,9,NVG_ALIGN_CENTER,true);
                label(g,x,46,value,col,10,NVG_ALIGN_CENTER,true);
            }
        }else{
            label(g,420,40,string::f("RES %.0f%% DRV %.0f%% MIX %.0f%%",100*v[RES],100*v[DRIVE],100*v[MIX]),col,channels>1?10:11,NVG_ALIGN_RIGHT,true);
        }
        auto xpos=[](float f){return 10+W*log10f(f/20)/3;};
        for(int f:{20,50,100,200,500,1000,2000,5000,10000,20000}){
            float x=xpos(f);
            line(g,x,55,x,180,grid,.6);
            label(g,x,190,f<1000?std::to_string(f):std::to_string(f/1000)+"k",muted,10,NVG_ALIGN_CENTER,true);
        }
        for(int i=0;i<=5;i++){
            float y=55+25.f*i;
            line(g,10,y,420,y,grid,.6);
            if(i<5)label(g,12,y+5,std::to_string(12-12*i),muted,8,NVG_ALIGN_LEFT,true);
        }
        for(int t:{1,0,2}){
            if(t==2){
                drawVoices(g,10,55,W,125);
                if(summed)continue;
            }
            nvgBeginPath(g);
            for(int x=0;x<=W;x++){
                float y=180-125.f/104*traces[t==2?2+front:t][x];
                if(!x)nvgMoveTo(g,10,y);else nvgLineTo(g,10+x,y);
            }
            if(t==2){
                nvgStrokeWidth(g,4.5);nvgStrokeColor(g,rgb(tone[0],45));nvgStroke(g);
            }
            nvgStrokeWidth(g,t==2?1.9:1);
            nvgStrokeColor(g,t==2?response:t?output:input);nvgStroke(g);
            if(t==1){
                nvgBeginPath(g);nvgMoveTo(g,10,180);
                for(int x=0;x<=W;x++)nvgLineTo(g,10+x,180-125.f/104*traces[t][x]);
                nvgLineTo(g,420,180);nvgClosePath(g);
                nvgFillColor(g,rgb(tone[2],125));nvgFill(g);
            }
        }
        if(!summed&&mode!=kVowelXY&&mode!=kClassicDiode)line(g,xpos(hz),173,xpos(hz),180,response,1.5);
    }
};


// Separate Rack click targets prevent rapid clicks on different voices
// from being recognized as a double-click on one voice.
struct VoiceDot:widget::OpaqueWidget {
    Display* display=nullptr;
    int ch=0;
    void step() override {
        visible=display->m&&display->channels>1&&ch<display->channels;
        if(visible){
            box.size={display->dotPitch(),23};
            box.pos=display->box.pos.plus({display->dotX(ch)-box.size.x/2,29});
        }
        OpaqueWidget::step();
    }
    void onEnter(const EnterEvent&) override {display->hoverDot=ch;}
    void onLeave(const LeaveEvent&) override {
        if(display->hoverDot==ch)display->hoverDot=-1;
    }
    void onButton(const ButtonEvent& e) override {
        auto m=display->m;
        if(e.button==GLFW_MOUSE_BUTTON_RIGHT&&(e.mods&GLFW_MOD_CONTROL)){
            if(e.action==GLFW_PRESS)m->toggleVisibility(ch,e.mods&GLFW_MOD_ALT);
            e.consume(this);
        }else if(e.button==GLFW_MOUSE_BUTTON_LEFT){
            if(e.action==GLFW_PRESS){
                m->hidden.fetch_and(~(1u<<ch));
                m->selected=m->selected.load()==ch?-1:ch;
            }
            e.consume(this);
        }
    }
    void onDoubleClick(const DoubleClickEvent& e) override {
        display->m->visualSolo(ch);
        e.consume(this);
    }
};
// Separate target so a preceding click on a voice dot cannot count as
// the first click of the SUM gesture.
struct SumButton:widget::OpaqueWidget {
    FilterCult* m=nullptr;
    bool hover=false;
    SumButton(){box.size={24,20};}
    void step() override {
        visible=m&&m->voices.load()>1&&m->selected.load()<0;
        OpaqueWidget::step();
    }
    void onEnter(const EnterEvent&) override {hover=true;}
    void onLeave(const LeaveEvent&) override {hover=false;}
    void onDoubleClick(const DoubleClickEvent& e) override {
        if(m&&m->voices.load()>1&&m->selected.load()<0){
            m->hidden.store(0);
            e.consume(this);
        }
    }
    void drawLayer(const DrawArgs& args,int layer) override {
        if(layer==1&&hover)line(args.vg,4,16,20,16,accent(m,true),.8f);
    }
};
// Relative XY editing keeps the base controls independent of live CV offsets.
struct CurveDrag:widget::Widget {
    Display* display=nullptr;
    bool dragging=false,hover=false;
    float before[2]{};
    CurveDrag(){box.size={Display::W,125};}
    void onHover(const HoverEvent& e) override {e.consume(this);}
    void onEnter(const EnterEvent&) override {hover=true;}
    void onLeave(const LeaveEvent&) override {hover=false;}
    void onButton(const ButtonEvent& e) override {
        if(display->m&&e.button==GLFW_MOUSE_BUTTON_LEFT)e.consume(this);
    }
    void onDragStart(const DragStartEvent&) override {
        auto m=display->m;
        if(!m)return;
        dragging=true;
        before[0]=m->getParamQuantity(CUT)->getValue();
        before[1]=m->getParamQuantity(RES)->getValue();
    }
    void onDragMove(const DragMoveEvent& e) override {
        if(!dragging)return;
        Vec d=e.mouseDelta.div(getAbsoluteZoom());
        float speed=(APP->window->getMods()&GLFW_MOD_SHIFT)?.1f:1.f;
        // Match horizontal motion to the plot's three decades and ten cutoff octaves.
        auto move=[&](int id,float amount){
            if(amount==0)return;
            auto q=display->m->getParamQuantity(id);
            q->setValue(std::clamp(q->getValue()+speed*amount,0.f,1.f));
        };
        move(CUT,d.x*std::log2(1000.f)/(10*box.size.x));
        move(RES,-d.y/box.size.y);
    }
    void onDragEnd(const DragEndEvent&) override {
        if(!dragging)return;
        dragging=false;
        auto m=display->m;
        auto edit=new history::ComplexAction;
        edit->name="adjust filter curve";
        for(int i=0;i<2;i++){
            int id=i?RES:CUT;
            float after=m->getParamQuantity(id)->getValue();
            if(after==before[i])continue;
            auto change=new history::ParamChange;
            change->moduleId=m->id;change->paramId=id;
            change->oldValue=before[i];change->newValue=after;
            edit->push(change);
        }
        if(edit->isEmpty())delete edit;
        else APP->history->push(edit);
    }
    void drawLayer(const DrawArgs& args,int layer) override {
        auto m=display->m;
        if(layer!=1||!m||display->summed||(!hover&&!dragging))return;
        float cut=safeClamp(m->shown(CUT),0.f,1.f);
        float hz=18*exp2f(10*cut);
        float x=safeClamp(box.size.x*log10f(hz/20)/3,0.f,box.size.x);
        int xi=std::clamp(int(std::lround(x)),0,Display::W);
        float y=box.size.y-box.size.y/104*display->traces[2+display->front][xi];
        auto col=display->voiceColor(display->front);
        auto g=args.vg;
        circle(g,x,y,dragging?5:4,rgb(0x10100e));
        circle(g,x,y,dragging?3.6f:2.8f,col);
        circle(g,x,y,1.3f,rgb(0xffffff));
    }
};
