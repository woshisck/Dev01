// Local centimetres in the cell ledger are kept for saves, turn times and
// route costs. The two independent pitches come from the B mesh sockets.
namespace Vault
{
    inline bool Enabled()
    {
        static const bool Use=!FParse::Param(FCommandLine::Get(),TEXT("MoonGallery"));
        return Use;
    }
    constexpr double PitchX=900.,PitchY=580.,Stair=-253.;
    inline V2 Site(V2 P){return {P.X*(PitchX/Side),P.Y*(PitchY/Side)};}
    inline V2 Ledger(V2 P){return {P.X*(Side/PitchX),P.Y*(Side/PitchY)};}
    inline V2 Centre(int I){return Site(Cell(I));}
    inline V2 Socket(int L,int R)
    {
        return (Centre(L)+Centre(R))*.5+V2(L%Cols==R%Cols?Stair:0.,0.);
    }
    inline V2 Altar(){return Cell(Dais)+Ledger({86.,-22.});}
    // Four 12 cm risers. The octagonal platform is offset to the moon window,
    // so both the west and the north raid routes can reach the same throne.
    inline double DaisZ(V2 P)
    {
        const double X=FMath::Abs(P.X-86.5);
        if(P.Y< -168.)return 0.;
        for(int J=3;J>=0;--J)
        {
            const double Width=141.-J*15.,Front=57.-J*22.;
            if(X<=Width && P.Y<=Front && X+P.Y<=Width+Front-25.)
                return 12.*(J+1);
        }
        return 0.;
    }
    inline V2 ReturnSeal(){return Cell(Dais)+Ledger({-235.,93.});}
    inline V2 Guard(){return V2(-94.,19.);}
    inline V2 Plate(){return V2(182.6,27.4);}
    inline int Damage(int I)
    {
        constexpr int Type[Count]={0,0,1,2, 1,2,0,1, 1,2,3,4};
        return Type[I];
    }
    inline const TCHAR* Name(int I,const FChamber& R)
    {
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
    // In a longitudinal crossing the off-axis stair must remain straight for
    // a full metre either side of the shared wall. This mapping also supplies
    // the chevrons. It never moves a guest to another cell through a corner.
    inline V2 Walk(int L,int R,double T,double Lane)
    {
        const bool Vertical=L%Cols==R%Cols;
        const double Dir=R>L?1.:-1.;
        const V2 Start=Centre(L),End=Centre(R);
        const double Grip=Smooth((.5-FMath::Abs(T-.5))/.303);
        if(Vertical)
        {
            const double Stagger=Lane*.73*Dir;
            const double X=FMath::Lerp(0.,Stair,Grip)+Stagger*(1.-Grip*.26);
            return Ledger(FMath::Lerp(Start,End,T)+V2(X,0.));
        }
        const double Shift=Lane*.335*Dir*Grip;
        return Ledger(FMath::Lerp(Start,End,T)+V2(Shift,Lane*Dir*(.84-.21*Grip)));
    }
}
