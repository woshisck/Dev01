// Included in HarborOpening::FSet. The hold uses the same grid and collision
// bounds as the day simulation. No decorative piece changes reachability.
void Room()
{
    auto* R=Root;
    Part(R,Void,{-82,-82,-119},{8200,8200,6})->SetCastShadow(false);
    Part(R,Soot,{-82.5,-82.5,-23},{1000,674,46},nullptr,FRotator::ZeroRotator,true);
    // The far side of the hull stays intact. Near walls are cut below the sightline.
    for (double S : {-1.,1.})
    {
        for (int i=0;i<2;++i)
        {
            const FVector At(-82.5+(i ? S*495 : 0),-82.5+(i ? 0 : S*330),116);
            const FVector Size=i ? FVector(17,680,250) : FVector(1000,17,250);
            auto* Boundary=Part(R,Soot,At,Size,nullptr,FRotator::ZeroRotator,true);
            Boundary->SetVisibility(false);
            Boundary->SetCastShadow(false);
            Part(R,Patina,{At.X,At.Y,-5},{Size.X+10,Size.Y+10,78});
            Part(R,Steel,{At.X,At.Y,34},{Size.X+14,Size.Y+14,5});
        }
    }
    FRandomStream Seed(425);
    // Alternating deck plates with narrow seams and a pair of real recessed drains.
    for(int Row=0;Row<8;++Row)
    {
        for(int Col=0;Col<12;++Col)
        {
            const double X=-536.25+Col*82.5, Y=-371.25+Row*82.5;
            Part(R,Seed.FRand()<.34f ? WetDark : Wet,{X,Y,.5},{81.6,81.6,.94});
        }
    }
    for(double X : {-337.,115.})
    {
        const double Y=X<0 ? 55. : -158.;
        Part(R,Steel,{X,Y,1.26},{318,42,.61});
        Part(R,Soot,{X,Y,1.7},{311,36,.65});
        for (int j=-20;j<=20;++j)
            Part(R,j%8 ? Patina : Steel,{X+j*7.45,Y,2.1},{j%8 ? 2.6:5.,35,1.7});
        for (double Sign : {-1.,1.}) Part(R,Steel,{X,Y+Sign*7,2.7},{308,2,1});
    }
    for (int i=0;i<6;++i)
    {
        const double X=-495.+i*165;
        Part(R,Patina,{X,253,-26},{160,16,105});
        Part(R,Steel,{X+80,259,-26},{9,12,109});
        Part(R,Steel,{X,258,-63},{162,7,6});
        for(double J : {-60.,60.}) Part(R,Bolt,{X+J,263,9},{4,4,4});
    }
    for(int i=0;i<4;++i)
    {
        const double Y=-330.+165*i;
        Part(R,Stamped,{-584,Y,-24},{16,160,107});
        Part(R,Steel,{-591,Y+80,-26},{12,9,109});
        Part(R,Patina,{-588,Y,-58},{8,160,8});
    }
    // Overlapping salvage sheets, along with the original frame left beneath.
    auto Bulkhead=[&](USceneComponent* Bay)
    {
        Part(Bay,Soot,{0,0,129},{165,16,260});
        double Z=30;
        for(int j=0;j<3;++j)
        {
            const double H=j==2 ? 249-Z : Seed.FRandRange(53.f,88.f);
            const double Split=Seed.FRandRange(-40.f,40.f);
            for (double S : {-1.,1.})
            {
                const double X=(S*80.+Split)*.5,W=80-S*Split-1.4;
                const EColor Tints[]={Stamped,Steel,Patina,Stamped,Stamped,Grain};
                Part(Bay,Tints[Seed.RandRange(0,5)],{X,10,Z+H/2},{W,5,H-1.3});
                for(double Corner : {-1.,1.})
                    Part(Bay,Bolt,{X+Corner*(W*.5-6),13,Z+H-6},{3.2,2.5,3.2},Drum,FRotator(0,0,90));
            }
            Z+=H;
        }
        Part(Bay,Patina,{-79,15,137},{11,20,239});
        Part(Bay,Steel,{0,4,253},{166,43,13});
        Part(Bay,Patina,{0,17,232},{163,18,14});
        Part(Bay,Bolt,{-78,26,222},{25,6,19});
        Part(Bay,Steel,{0,13,27},{163,13,22});
    };
    for(int j=0;j<6;++j) Bulkhead(Group({-495.+165*j,-417,0}));
    for (double Y : {-330.,-165.,165.})
    {
        auto* Bay=Group({417,Y,0});
        Bay->SetRelativeRotation(FRotator(0,90,0));
        Bulkhead(Bay);
    }
    // Cold service lines cross the overhead ribs. Couplings and a vertical
    // downpipe lead to the runoff channel along the rear of the room.
    for (double H : {200.,218.})
    {
        Part(R,Soot,{-87,-377,H},{11,11,974},Drum,FRotator(90,0,0));
        for (int j=0;j<9;++j)
            Part(R,Steel,{-541.+111*j,-377,H},{15,15,8},Drum,FRotator(90,0,0));
    }
    Part(R,Steel,{82,-378,109},{18,18,192},Drum);
    for(double Z : {34.,112.,193.}) Part(R,Bolt,{82,-378,Z},{23,23,9},Drum);
    Part(R,Patina,{80,-364,141},{33,33,18},Drum,FRotator(0,0,90));
    Part(R,Bone,{80,-354,141},{26,26,3},Drum,FRotator(0,0,90));
    Part(R,Soot,{77,-352,144},{2,3,15},nullptr,FRotator(40,0,0));
    Part(R,Ochre,{82,-361,79},{8,14,43},nullptr,FRotator(74,0,0));
    // Former locker bay. Two shelves of tins and a ventilated access cover.
    for(double X : {-491.,-20.,202.})
    {
        Part(R,Soot,{X,-397,147},{130,9,100});
        for (int j=0;j<2;++j)
        {
            const double Z=105.+j*42.;
            Part(R,Steel,{X,-379,Z},{131,36,5});
            Part(R,Tin,{X,-361,Z},{130,3,4});
            for(int k=0;k<5;++k)
            {
                const double U=X-49+24*k+Seed.FRandRange(-3.f,3.f);
                const double D=Seed.FRandRange(11.f,20.f),H=Seed.FRandRange(14.f,34.f);
                Part(R,(j+k)%2 ? Tin:Stamped,{U,-378,Z+H/2+3},{D,D,H},Drum);
                Part(R,(k+j)%3 ? Steel : Ochre,{U,-378,Z+H+4},{D+1,D+1,3},Drum);
            }
        }
    }
    // A shallow metal splashback and fitted lockers run behind the open
    // grid bays. Keep their faces behind the rear edge of a deployed cooker.
    for(double X : {0.,165.})
    {
        Part(R,Patina,{X,-392,50},{162,26,82});
        Part(R,Steel,{X,-389,93},{164,31,6});
        Part(R,Tin,{X,-374,91},{163,3,4});
        for (int j=-1;j<=1;++j)
        {
            const double U=X+j*53;
            Part(R,j==0 ? Steel : Stamped,{U,-378,49},{50,4,74});
            Part(R,Soot,{U,-375,75},{25,2,7});
            Part(R,Bolt,{U,-373,78},{24,3,3});
            for (double H : {17.,71.}) Part(R,Tin,{U+23,-375,H},{3,2,7});
        }
    }
    // Hooks on the wall beside the bunk. Layered sleeves and a frayed hem.
    Part(R,Steel,{-353,-386,160},{102,8,10});
    for(double X : {-385.,-358.,-331.}) Part(R,Tin,{X,-378,161},{4,15,4});
    for (int j=0;j<2;++j)
    {
        const double X=-378+j*34.,Y=-374+j*7.;
        const EColor Tone=j==0 ? Hide : Denim;
        Part(R,Tone,{X,Y,139},{39,9,36},nullptr,FRotator(0,3,-12));
        Part(R,Patina,{X,Y+3,156},{19,10,14},nullptr,FRotator(0,12,16));
        for (int k=-2;k<=2;++k)
        {
            Part(R,k==0 ? Patina : Tone,{X+8*k,Y+5+2*(k%2),110.+(k%2)*3.},
                {10,7,76.-k*3.},nullptr,FRotator(k*2,14*k,1));
        }
        for(double S : {-1.,1.})
            Part(R,Tone,{X+S*20,Y+7,122},{14,13,51},nullptr,FRotator(S*10,0,11));
    }
    // Side-wall utensil rail behind the serving counter.
    Part(R,Patina,{392,-166,170},{6,136,7});
    for(int j=-1;j<=1;++j)
    {
        const double Y=-166.+43*j;
        Part(R,Bolt,{385,Y,170},{15,4,4});
        Part(R,Steel,{380,Y,149},{5,6,42},nullptr,FRotator(0,0,6*j));
        Part(R,j ? Patina : Tin,{379,Y+4*j,120},{36,36,13},Drum,FRotator(90,0,0));
        Part(R,j ? Steel : Stamped,{372,Y+4*j,120},{28,28,2},Drum,FRotator(90,0,0));
    }
    Lamp(R,{275,-227,184},{.67f,.77f,.93f},2.34f,252);
    Part(R,Soot,{-302,-394,145},{104,10,62});
    for(int j=-3;j<=3;++j) Part(R,Patina,{-302,-386,145.+j*8},{100,9,4},nullptr,FRotator(0,0,22));
    for (double X : {-307.,187.})
    {
        Part(R,Soot,{X,-339,212},{84,26,13});
        Part(R,TubeLight,{X,-328,205},{4,4,66},Drum,FRotator(90,0,0));
        for(double S : {-1.,1.}) Part(R,Steel,{X+S*34,-329,206},{5,9,8});
        for(double S : {-1.,1.}) Part(R,Steel,{X+S*31,-358,219},{5,62,6});
        Lamp(R,{X,-295,177},{.67f,.8f,1.f},2.12f,326);
    }
    Lamp(R,{-410.,0,181},{.91f,.77f,.60f},1.85f,293);
    Lamp(R,{80.,63,239},{.6f,.76f,1.f},3.45f,406);
}

// Kitchen, vice and bed can share a frame without sharing any recipes.
void Hood(USceneComponent* G)
{
    Part(G,Patina,{-28,-37,172},{13,12,158});
    Part(G,Steel,{-28,-22,227},{31,31,67},Drum);
    for(double Z : {211.,249.}) Part(G,Bolt,{-28,-22,Z},{35,35,6},Drum);
    Part(G,Patina,{-28,-38,248},{31,31,40},Drum,FRotator(0,0,90));
    for(int I=0;I<6;++I)
        Part(G,I%2 ? Steel:Stamped,{-28,-11,200.-I*4.},{40.+I*10,33.+I*7,4.5});
    Part(G,Soot,{-28,-11,177},{94,70,5});
    Part(G,Tin,{-28,23,177},{92,3,4});
    Part(G,TubeLight,{-28,19,174},{51,4,2});
    Lamp(G,{-34,34,158},{.98f,.83f,.63f},1.65f,135);
}
