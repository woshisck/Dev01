    // Colours come from the painted bar and the blue glass of the Moon Gallery.
    // Geometry is in the same 1600 x 900 canvas as Hit(), including in ultrawide.
    uint32 Accent() const {return S.Inn()?0x85ead6:0xc1baff;}
    uint32 Lacquer() const {return S.Inn()?0x103738:0x222342;}
    uint32 SealInk() const {return S.Inn()?0x155454:0x41346c;}
    uint32 Enamel() const {return S.Inn()?0x20555a:0x393863;}
    uint32 Midnight() const {return S.Inn()?0x0a1e24:0x101226;}
    void Wash(double X,double Y,double W,double H,uint32 From,uint32 To,double Radius=0.,double Alpha=1.,double EndAlpha=-1.)
    {
        TArray<FSlateGradientStop> Stops;
        Stops.Reserve(2);
        Stops.Emplace(FVector2f(0,0),Tint(From,Alpha));
        Stops.Emplace(FVector2f(W*Scale,H*Scale),Tint(To,EndAlpha<0?Alpha:EndAlpha));
        const float R=float(Radius*Scale);
        FSlateDrawElement::MakeGradient(Out,++Layer,Rect(X,Y,W,H),MoveTemp(Stops),Orient_Horizontal,
            ESlateDrawEffect::None,FVector4f(R,R,R,R));
    }
    void Gem(double X,double Y,double R,uint32 Hue,double Opacity=1.)
    {
        Path({{X-R,Y},{X,Y-R},{X+R,Y},{X,Y+R},{X-R,Y}},Hue,1.45,Opacity);
        if(R>3.)Box(X-1.25,Y-1.25,2.5,2.5,Hue,Opacity,1.);
    }
    void Rule(double X,double Y,double H)
    {
        Box(X,Y,1,H,0xffdb94,.34);
        Box(X-1.5,Y+H*.5-2,4,4,0xe0b375,.95,2);
    }
    // Raised brass lip, lacquer core, fine gold leaf along the lit edge.
    void Plate(double X,double Y,double W,double H,bool Bright=false,double Radius=9.)
    {
        Box(X-1,Y+3,W+2,H+1,Shadow,.48,Radius+1);
        Wash(X,Y,W,H,Bright?Pale:0xe4bf89,Bright?0xcb8840:0x97643c,Radius);
        Wash(X+1.5,Y+1.5,W-3,H-3,Bright?Enamel():Lacquer(),Midnight(),Radius-1.5);
        Box(X+10,Y+3,W-20,1,Light,.17);
    }
    void Line(double X,double Y,double W,uint32 Color=Bronze)
    {
        const double Mid=X+W*.5;
        Box(X,Y,W*.5-10,1.25,Color,.66);
        Box(Mid+10,Y,W*.5-10,1.25,Color,.66);
        Gem(Mid,Y+.5,4.25,SealInk());
        for(double Sign:{-1.,1.})Box(Mid+Sign*11-1.5,Y-1,3,3,Color,.9,1.5);
    }
    void Paper(double X,double Y,double W,double H,double Alpha=1.,uint32 Shade=0xffffff)
    {
        const auto& Leaf=W>H*1.95?P.Artbook.Slip:P.Artbook.Leaf;
        FSlateDrawElement::MakeBox(Out,++Layer,Rect(X,Y,W,H),&Leaf.Brush,ESlateDrawEffect::None,Tint(Shade,Alpha));
    }
    void Notelet(double X,double Y,double W,double H)
    {
        Box(X-1,Y+4,W+2,H,Shadow,.55,6);
        Box(X+2,Y+2,W-4,H-1,0x864328,1,4);
        Paper(X,Y,W,H);
        Box(X+12,Y+6,W-24,1,0xb27b42,.57);
        Box(X+12,Y+H-7,W-24,1,0x985e39,.57);
        for(double L:{X+10,X+W-10})Gem(L,Y+H*.5,3.6,0x8d552f);
    }
    void Frame(double X,double Y,double W,double H,uint32 Fill=Bark,uint32 Edge=Bronze,double Radius=8,double Opacity=.97)
    {
        const bool DarkFace=Fill==Dark || Fill==Bark || Fill==Chestnut || Fill==Umber;
        const uint32 Face=DarkFace?(Fill==Umber?Enamel():Lacquer()):Fill;
        Box(X-1,Y+2,W+2,H+1,Shadow,.41,Radius+1);
        Box(X,Y,W,H,Edge,Opacity,Radius);
        if(DarkFace)Wash(X+1.5,Y+1.5,W-3,H-3,Face,Fill==Umber?Lacquer():Midnight(),Radius-1.5,Opacity);
        else if(Fill==Sand || Fill==Light || Fill==Ivory)
        {
            Box(X+1.5,Y+1.5,W-3,H-3,Fill,Opacity,Radius-1.5);
            Paper(X+2,Y+2,W-4,H-4,Opacity*(Fill==Light?.58:1.));
        }
        else Box(X+1.5,Y+1.5,W-3,H-3,Fill,Opacity,Radius-1.5);
    }
    void Sheet(double X,double Y,double W,double H)
    {
        Box(X-6,Y-1,W+12,H+11,Shadow,.47,16);
        Wash(X-2,Y-2,W+4,H+4,0xffe1a2,0xac743a,13);
        Wash(X,Y,W,H,Enamel(),Midnight(),11.);
        Box(X+4,Y+6,W-8,H-7,0xa46835,.94,5);
        Paper(X+5,Y+4,W-9,H-5,1.,0xf5e6ca);
        Paper(X+3,Y+1,W-6,H-5);
        for(double U:{X+14,X+W-14})Box(U,Y+25,1,H-50,0xaa7139,.39);
        for(double V:{Y+13,Y+H-15})Box(X+25,V,W-50,1,0xaa7139,.39);
        for(double U:{-1.,1.})for(double V:{-1.,1.})
        {
            const double L=X+(U==1?12:W-12),T=Y+(V==1?12:H-12);
            Path({{L,T+V*21},{L,T+V*9},{L+U*9,T},{L+U*21,T}},0x9e6b37,1.35,.85);
            Path({{L-U*3,T+V*8},{L+U*8,T+V*8},{L+U*8,T-V*3}},SealInk(),1.3,.85);
        }
        // A clasp made from the two house colours.
        const double Mid=X+W*.5;
        for(double U:{-1.,1.})
            Path({{Mid+U*43,Y+3},{Mid+U*19,Y+3},{Mid+U*12,Y+9},{Mid+U*4,Y+9}},0xc9954c,1.9);
        Box(Mid-9,Y-6,18,18,0xe6b665,1,9);
        Box(Mid-7.5,Y-4.5,15,15,Lacquer(),1,7.5);
        Gem(Mid,Y+3,4,Accent());
    }
    void Halo(double X,double Y,double W,double H,uint32 Color)
    {
        for(int I=3;I>0;--I)
            Box(X-I*2.,Y-I*2.,W+I*4.,H+I*4.,Color,(.085+.09*Wave)/I,9.+I);
    }
    void KeyFace(double X,double Y,double W,double H,bool Lead,bool Hot,bool Enabled)
    {
        const bool On=Lead && Enabled;
        if(On)Halo(X,Y,W,H,Sun);
        const uint32 TopEdge=!Enabled?0x837668:Hot?Light:On?0xfff3c8:0xe6be7f;
        const uint32 Ground=!Enabled?0x262634:On?0xc7883f:Hot?SealInk():Midnight();
        const uint32 Lit=!Enabled?0x403e48:On?Hot?0xfff7bf:0xffdc83:Hot?(S.Inn()?0x347779:0x575790):Enamel();
        Box(X,Y+3,W,H,Shadow,.56,8);
        Wash(X,Y,W,H,TopEdge,Enabled?(On?0xffc566:0x936039):0x605855,8);
        Wash(X+1.6,Y+1.6,W-3.2,H-3.2,Lit,Ground,6.5);
        Box(X+8,Y+3,W-16,1,Light,On?.64:Enabled?.24:.08);
        if(On)Paper(X+2,Y+2,W-4,H-4,.48,0xffdd91);
        if(On && W>=138)
            for(double U:{-1.,1.})Gem(X+W*.5+U*(W*.5-14),Y+H*.5,3.3,Ink,.76);
    }
    void Gauge(double X,double Y,double W,double Fraction,uint32 Hue)
    {
        const double Value=FMath::Clamp(Fraction,0.,1.)*W;
        Box(X-1,Y-1,W+2,11,0x97836b,.6,5.);
        Box(X,Y,W,9,0x0c111a,1,4.);
        if(Value>=2)Wash(X,Y,Value,9,Hue,Hue==Sun?0xba7326:0xc73d42,FMath::Min(4.,Value*.5));
        for(int I=1;I<5;++I)Box(X+W*I*.2,Y,1.5,9,Shadow,.56);
    }
    // The icon and its label share one hit rectangle. Art is loaded only in Fusion.
    void Tool(E Act,int Param,int Icon,const FString& Label,double X,double Y,double W,double H,bool Lead=false,bool Enabled=true)
    {
        const bool Hot=Hit(Enabled?Act:E::Block,X,Y,W,H,Param) && Enabled;
        const bool Ticket=Enabled && !Lead && !Hot;
        if(Ticket)
        {
            Box(X-1,Y+2,W+2,H+1,Shadow,.56,6);
            Box(X+1,Y+4,W-2,H-2,0xb37943,.96,5);
            Paper(X,Y,W,H);
            for(double T:{Y+6,Y+H-6})Box(X+9,T,W-18,1,0xb78957,.74);
        }
        else KeyFace(X,Y,W,H,Lead,Hot,Enabled);
        const double Left=Lead?19:9,Size=FMath::Min(H-13.,W*.265);
        Badge(Icon,X+Left,Y+(H-Size)*.5,Size,Size,Enabled?1.:.5);
        Text(Label,X+Left+Size+4,Y+H*.5-1,W-Left*2-Size-4,16,!Enabled?0xb6b3bd:Lead?Ink:Ticket?SealInk():Ivory,1,true);
    }
