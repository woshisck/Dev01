// Four physical rooms, four unique trades. A room keeps its walls when the
// last item leaves. As in FChamber, each occupant has its own slot and can
// be returned independently. A trade has exactly one bench and at most one
// commissioned upgrade. The store is the set of owned items not on the floor.
namespace Atelier
{
    constexpr int Size=4, Upgrade=4, Pieces=8;
    constexpr double Apron=242., Pitch=616.+Apron;
    inline bool Site(int I){return I>=0 && I<Size;}
    inline bool Piece(int I){return I>=0 && I<Pieces;}
    inline int Kind(int Id){return Piece(Id)?Id%Size:-1;}
    inline bool NearRow(int Bay){return (Bay&1)!=0;}
    inline V2 Centre(int Bay){return {Bay<2?-564.:564.,NearRow(Bay)?308.+Apron:-308.};}
    inline V2 Mount(int Trade)
    {
        static const V2 Pads[]={{-307,-151},{-411,481+Apron},{319,-149},{771,343+Apron}};
        return Pads[Trade];
    }
    inline int At(V2 P)
    {
        for(int I=0;I<Size;++I)
        {
            const V2 D=P-Centre(I);
            if(FMath::Abs(D.X)<416. && FMath::Abs(D.Y)<306.)return I;
        }
        return -1;
    }
    inline V2 Move(int Trade,int Bay,V2 P)
    {
        if(!Site(Bay) || !Site(Trade))return P;
        const V2 Delta=P-Centre(Trade);
        return Centre(Bay)+V2((Bay<2)==(Trade<2)?Delta.X:-Delta.X,Delta.Y);
    }
    inline const TCHAR* Location(int I)
    {
        static const TCHAR* Corners[]={TEXT("左后"),TEXT("左前"),TEXT("右后"),TEXT("右前")};
        return Site(I)?Corners[I]:TEXT("储藏间");
    }
    inline const TCHAR* Title(int I)
    {
        static const TCHAR* Names[]={TEXT("烘焙间"),TEXT("酿酒间"),TEXT("锻造间"),TEXT("炼金间")};
        return Site(I)?Names[I]:TEXT("空房间");
    }
    inline const TCHAR* Label(int Id)
    {
        static const TCHAR* Names[]={TEXT("烘焙台"),TEXT("酿酒台"),TEXT("锻造台"),TEXT("炼金台"),
            TEXT("石磨"),TEXT("糖化槽"),TEXT("淬火池"),TEXT("蒸馏器")};
        return Piece(Id)?Names[Id]:TEXT("工位");
    }
}
struct FWorkroom
{
    bool Open=true;
    int Bench=-1,Machine=-1;
    int Trade()const{return Bench>=0?Bench:Machine;}
    int Slot(bool Advanced)const{return Advanced?Machine:Bench;}
    bool Empty()const{return Bench==-1 && Machine==-1;}
    bool Accepts(int Id)const
    {
        return Open && Atelier::Piece(Id) && Slot(Id>=Atelier::Upgrade)<0 &&
               (Empty() || Trade()==Atelier::Kind(Id));
    }
    bool operator==(const FWorkroom& Other)const
    {return Open==Other.Open && Bench==Other.Bench && Machine==Other.Machine;}
};
struct FWorkrooms
{
    FWorkroom Sites[4]={{true,0,-1},{true,1,-1},{true,2,-1},{true,3,-1}};
    int Find(int Id)const
    {
        if(Atelier::Piece(Id))for(int I=0;I<Atelier::Size;++I)
            if(Sites[I].Slot(Id>=4)==Atelier::Kind(Id))return I;
        return -1;
    }
    int SiteOf(int Trade)const
    {
        if(Atelier::Site(Trade))for(int I=0;I<Atelier::Size;++I)if(Sites[I].Trade()==Trade)return I;
        return -1;
    }
    V2 World(int Trade,V2 Point)const{return Atelier::Move(Trade,SiteOf(Trade),Point);}
    bool CanFit(int I,int Id)const
    {
        if(!Atelier::Site(I) || !Sites[I].Accepts(Id))return false;
        const int Assigned=SiteOf(Atelier::Kind(Id));
        return Assigned<0 || Assigned==I;
    }
    bool Put(int I,int Id)
    {
        if(!CanFit(I,Id))return false;
        (Id>=4?Sites[I].Machine:Sites[I].Bench)=Atelier::Kind(Id);
        return true;
    }
    bool Take(int I,int Id)
    {
        if(!Atelier::Site(I) || Find(Id)!=I)return false;
        (Id>=4?Sites[I].Machine:Sites[I].Bench)=-1;
        return true;
    }
    bool Sound(int Owned)const
    {
        for(int I=0;I<Atelier::Size;++I)
        {
            const auto& R=Sites[I];
            if(R.Empty())continue;
            if(!R.Open || !Atelier::Site(R.Trade()) || SiteOf(R.Trade())!=I ||
                (R.Bench!=-1 && R.Bench!=R.Trade()) || (R.Machine!=-1 && R.Machine!=R.Trade()) ||
                (R.Machine>=0 && (Owned&(1<<R.Machine))==0))return false;
        }
        return true;
    }
    bool operator==(const FWorkrooms& Other)const
    {
        for(int I=0;I<Atelier::Size;++I)if(!(Sites[I]==Other.Sites[I]))return false;
        return true;
    }
};
