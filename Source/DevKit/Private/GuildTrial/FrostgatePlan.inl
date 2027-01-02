// Local centimetres in the cell ledger are kept for saves, turn times and
// route costs. Only the explicitly selected Ward uses full-size 4 m bays.
namespace Vault
{
    inline bool Enabled()
    {
        static const bool Use=!FParse::Param(FCommandLine::Get(),TEXT("MoonGallery"));
        return Use;
    }
    inline bool Ash()
    {
        static const bool On=FParse::Param(FCommandLine::Get(),TEXT("AshWard")) &&
            FParse::Param(FCommandLine::Get(),TEXT("SlateRooms")) &&
            FParse::Param(FCommandLine::Get(),TEXT("FrostgatePractice")) && Enabled();
        return On;
    }
    inline const double PitchX=Ash()?1800.:900.,PitchY=Ash()?1410.:580.;
    // No raised bascule on Ash Ward's level crossings.
    inline const double Stair=Ash()?-2.*PitchX:-262.5;
    inline double West(int I) { return I==4 || I==6 ? 1000. : 600.; }
    inline double EastEdge(int I) { return I==1 || I==7 || I==9 ? 1000. : 600.; }
    inline bool InsideCut(int I,V2 P)
    {
        if(!Ash())return FMath::Abs(P.X)<453. && FMath::Abs(P.Y)<317.;
        return P.X>-West(I)-65. && P.X<EastEdge(I)+65. && FMath::Abs(P.Y)<665.;
    }
    inline V2 Site(V2 P){return {P.X*(PitchX/Side),P.Y*(PitchY/Side)};}
    inline V2 Ledger(V2 P){return {P.X*(Side/PitchX),P.Y*(Side/PitchY)};}
    inline V2 Centre(int I){return Site(Cell(I));}
    // In centimetres, UE Y points south. Each pairing is owned by its
    // northern or western cell. Both directions read the same threshold.
    inline V2 Offset(int L,int R)
    {
        constexpr double South[Count-Cols]={0.,-262.5,0.,-262.5,262.5,-262.5,0.,-262.5};
        constexpr double East[Count]={0.,-37.5,37.5,0., 0.,0.,0.,0., -25.,-37.5,-37.5,0.};
        const int I=FMath::Min(L,R);
        if(Ash())return L%Cols==R%Cols ? V2(400.*FMath::Sign(South[I]),0.) : V2::ZeroVector;
        return L%Cols==R%Cols ? V2(South[I],0.) : V2(0.,East[I]);
    }
    inline V2 Socket(int L,int R){return (Centre(L)+Centre(R))*.5+Offset(L,R);}
    // Cardinal order N/E/S/W. Sockets on the outer perimeter are solid
    // masonry except for the front door of the entry hall.
    inline int Peer(int I,int D)
    {
        if(D==0)return I>=Cols?I-Cols:INDEX_NONE;
        if(D==1)return I%Cols<Cols-1?I+1:INDEX_NONE;
        if(D==2)return I+Cols<Count?I+Cols:INDEX_NONE;
        return I%Cols>0?I-1:INDEX_NONE;
    }
    inline V2 Sill(int I,int D)
    {
        const V2 Ends[]={{0.,-212.5},{412.5,0.},{0.,212.5},{-412.5,0.}};
        const int J=Peer(I,D);
        const V2 Full[]={{0.,-600.},{EastEdge(I),0.},{0.,600.},{-West(I),0.}};
        return (Ash()?Full[D]:Ends[D])+(J<0?V2::ZeroVector:Offset(I,J));
    }
    inline bool MidGate(int I){return I>=Cols && Offset(I,I-Cols).X==0.;}
    inline double MouthX(bool Middle,int Slot)
    {
        return Middle?(Slot?281.25:-281.25):(Slot?279.8:-106.8);
    }
    inline V2 Altar(){return Cell(Dais)+Ledger(Ash()?V2(282.5,-283.):V2(86.,-22.));}
    // Four 12 cm risers. The octagonal platform is offset to the moon window,
    // so both the west and the north raid routes can reach the same throne.
    inline double DaisZ(V2 P)
    {
        const double Plinth=Ash() && P.X>=-5. && P.X<=817. && P.Y<=-157. ? 24. : 0.;
        if(Ash())P-=V2(196.5,-261.);
        const double X=FMath::Abs(P.X-86.5);
        if(P.Y< -168.)return Plinth;
        for(int J=3;J>=0;--J)
        {
            const double Width=141.-J*15.,Front=57.-J*22.;
            if(X<=Width && P.Y<=Front && X+P.Y<=Width+Front-25.)
                return Plinth+12.*(J+1);
        }
        return Plinth;
    }
    inline V2 ReturnSeal(){return Cell(Dais)+Ledger({-235.,93.});}
    inline V2 Guard(){return Ash()?V2(9.,36.):V2(-94.,19.);}
    inline V2 Plate(){return V2(182.6,27.4);}
    inline int Damage(int I)
    {
        constexpr int Type[Count]={0,0,1,2, 1,2,0,1, 1,2,3,4};
        return Type[I];
    }
    inline const TCHAR* Name(int I,const FChamber& R)
    {
        // Location and equipment are separate. The panel alongside this title
        // already shows the current state, including both fitted items.
        if(Enabled() && I>=0 && I<Count)
        {
            constexpr const TCHAR* Sites[]={
                TEXT("霜门前庭"),TEXT("坠钟楼"),TEXT("月窗哨厅"),TEXT("残像廊"),
                TEXT("断锁井"),TEXT("困兽室"),TEXT("伏牙廊"),TEXT("荆冠王座"),
                TEXT("断桥厅"),TEXT("军械室"),TEXT("坠笼机房"),TEXT("裂棺墓室")};
            static_assert(UE_ARRAY_COUNT(Sites)==Count);
            return Sites[I];
        }
        if(R.Shell==ERoom::Entry)return TEXT("霜门前庭");
        if(R.Shell==ERoom::Throne)return TEXT("荆冠王座");
        if(R.Shell==ERoom::Treasure)return TEXT("秘藏室");
        if(R.Shell==ERoom::Broken)
        {
            constexpr const TCHAR* Ruin[]={TEXT("坠钟楼"),TEXT("断桥厅"),TEXT("残像廊"),TEXT("坠笼机房"),TEXT("裂棺墓室")};
            return Ruin[Damage(I)];
        }
        if(I==4)return TEXT("断锁井");
        if(R.Slime())return TEXT("困兽室");
        if(R.Fire())return TEXT("伏牙廊");
        return I==9?TEXT("军械室"):TEXT("月窗哨厅");
    }
    inline double Smooth(double T)
    {
        T=FMath::Clamp(T,0.,1.);
        return T*T*(3.-2.*T);
    }
    // The lane through a crossing must remain straight for
    // a full metre either side of the shared wall. This mapping also supplies
    // the chevrons. It never moves a guest to another cell through a corner.
    inline V2 Walk(int L,int R,double T,double Lane)
    {
        const bool Vertical=L%Cols==R%Cols;
        const double Dir=R>L?1.:-1.;
        const V2 Start=Centre(L),End=Centre(R);
        const double Grip=Smooth((.5-FMath::Abs(T-.5))/(Ash()?.282:.303));
        if(Vertical)
        {
            const double Stagger=Lane*.73*Dir;
            const double X=Offset(L,R).X*Grip+Stagger*(1.-Grip*(Ash()?.438:.26));
            return Ledger(FMath::Lerp(Start,End,T)+V2(X,0.));
        }
        const double Shift=Lane*.335*Dir*Grip;
        return Ledger(FMath::Lerp(Start,End,T)+V2(Shift,Offset(L,R).Y*Grip+Lane*Dir*(.84-(Ash()?.304:.21)*Grip)));
    }
}
