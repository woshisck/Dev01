// Only diners use the two optional wings. Extensions move the end wall
// out by one 560 cm column. Seat ids remain stable if just one side is built.
namespace Dining
{
    constexpr int Tables=8, Stools=3, BarStart=Tables*Stools, Capacity=BarStart+2;
    inline V2 Centre(int I)
    {
        if(I<2)return Tavern().Tables[I];
        if(I<4)return {(I&1)?343.:-343.,-298};
        return {(I&1)?1080.:-1080.,I<6?-214.:252.};
    }
    inline bool Placed(const FState& D,int I)
    {
        return I<2?D.Placed[I]:I<4 || D.HasWing(I&1);
    }
    inline int Seats(const FState& D)
    {
        int Total=D.Placed[2]?2:0;
        for(int I=0;I<Tables;++I)if(Placed(D,I))Total+=Stools;
        return Total;
    }
    inline V2 Chair(int Slot)
    {
        if(Slot>=BarStart)return Tavern().Seats[Slot==BarStart?A:C];
        static const V2 Offsets[Stools]={{0,-113},{-101,42},{101,57}};
        return Centre(Slot/Stools)+Offsets[Slot%Stools];
    }
    inline double Face(int Slot)
    {
        if(Slot>=BarStart)return 90.;
        const V2 V=Centre(Slot/Stools)-Chair(Slot);
        return FMath::RadiansToDegrees(FMath::Atan2(V.Y,V.X));
    }
    // A shared centre aisle, two usable doorways per side, and sealed service
    // strips behind the cutaway cornices. Only installed objects block walking.
    template<typename F> void CellarWalls(const FState& D,F Add)
    {
        for(double Sign:{-1.,1.})
        {
            Add({Sign*149.,-532},{56,148});
            Add({Sign*149.,Atelier::Apron*.5},{56,Atelier::Apron*.5+201});
            Add({Sign*149.,532.+Atelier::Apron},{56,148});
            Add({Sign*583.,Atelier::Apron*.5},{436,Atelier::Apron*.5+48});
        }
        for(int I=0;I<4;++I)
        {
            const auto& Room=D.Shops.Sites[I];
            if(!Room.Open)
            {
                Add(Atelier::Centre(I),{462,317});continue;
            }
            const int Trade=Room.Trade();
            auto Place=[&](V2 P,V2 Extent){Add(Atelier::Move(Trade,I,P),Extent);};
            switch(Room.Bench)
            {
            case 0:
                Place({-813,-457},{163,158});Place({-887,-241},{79,161});
                Place({-447,-450},{217,184});break;
            case 1:
                Place({-427,371},{215,128});Place({-799,451},{158,142});
                Place(Herbs,{89,81});break;
            case 2:
                Place({811,-441},{151,170});Place({569,-310},{105,95});
                Place({852,-215},{92,86});Place({454,-528},{236,88});break;
            case 3:
                Place({443,336},{226,98});Place({421,721},{183,98});break;
            }
            switch(Room.Machine)
            {
            case 0:Place({-307,-139},{111,94});break;
            case 1:Place({-387,723},{194,95});break;
            case 2:Place({319,-134},{132,105});break;
            case 3:Place({780,585},{167,124});break;
            }
        }
    }
    template<typename F> void Obstacles(const FState& D,bool Free,F Add)
    {
        for(int I=0;I<2;++I)
        {
            const double Sign=I?1.:-1.;
            Add({Sign*632.,-31.},{66,115});
            Add({Sign*704.,509.},{101,70});
            Add({Sign*649.,-432.},{83,69});
            if(!D.HasWing(I))continue;
            Add({Sign*800.,0},{48,144});
            for(double K:{-1.,1.})Add({Sign*800.,K*444.},{48,121});
            Add({Sign*1080.,-482.},{198,89});
            Add({Sign*1244.,-8.},{79,71});
            Add({Sign*1257.,269.},{55,99});
            Add({Sign*1232.,489.},{108,71});
        }
        for(int I=0;I<Tables;++I)if(Placed(D,I))
        {
            Add(Centre(I),{108,102});
            for(int J=0;J<Stools;++J)Add(Chair(I*Stools+J),J?V2(57,58):V2(55,52));
        }
        if(D.Placed[2])
        {
            Add(Tavern().Tables[2],{390,101});
            for(int I:{A,C})Add(Tavern().Seats[I],{58,54});
        }
        if(Free)Add(Tavern().Trader,{63,65});
    }
}
