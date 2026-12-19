// Included inside HarborOpening::FSet. Only the interaction footprints in
// AddProp take collision. All welded-on fittings stay on the parent assembly.
void Cot(USceneComponent* G)
{
    auto* Cushion=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Tube=[&](FVector A,FVector B,double Diameter,EColor Finish)
    {
        const FVector Run=B-A;
        Part(G,Finish,(A+B)*.5,{Diameter,Diameter,Run.Size()},Drum,FRotationMatrix::MakeFromZ(Run).Rotator());
    };

    // Two bent steel bed ends. The side facing the aisle is open for sitting.
    for (double Side : {-1.,1.})
    {
        const double X=Side*71;
        const double H=Side<0 ? 86. : 69.;
        Tube({X,-29,H},{X,29,H},4.6,Tin);
        for (double Edge : {-1.,1.})
        {
            const double Y=Edge*36;
            Tube({X,Y,2},{X,Y,H-7},4.8,Steel);
            Tube({X,Y,H-7},{X,Edge*29,H},4.7,Tin);
            Part(G,Tin,{X,Y,H-7},{4.8,4.8,4.8},Cushion);
            Part(G,Tin,{X,Edge*29,H},{4.7,4.7,4.7},Cushion);
            Part(G,Soot,{X,Y,3},{7,7,6},Drum);
            Part(G,Bolt,{X,Y,35},{6.6,6.6,9},Drum);
        }
        for (int I=-2; I<=2; ++I) Tube({X,I*12.,36},{X,I*12.,H},2.6,Steel);
        Part(G,Patina,{0,Side*35,33},{142,5,10});
        Part(G,Tin,{0,Side*36,37},{139,4,2});
        Part(G,Steel,{X,0,33},{5,72,9});
    }
    // A small battered footlocker under the bunk, peeking out from beneath it.
    Part(G,Hide,{-31,3,14},{58,56,26});
    Part(G,Patina,{-31,4,25},{60,58,7});
    for (double X : {-49.,-13.}) Part(G,Steel,{X,33,21},{5,3,12});
    Part(G,Soot,{-31,33,15},{19,4,4});
    Part(G,Tin,{-31,35,16},{16,2,2});
    Part(G,Patina,{0,0,35},{139,70,5});
    Part(G,Cloth,{0,0,42},{136,70,11});
    Part(G,Hide,{0,0,40},{137,71,1.2});
    Part(G,Cloth,{-2,0,46},{134,70,5});

    // Paired pillowcase seams, a dent in the centre and a folded-back blanket.
    auto Fold=[&](EColor Tone,FVector P,FVector Span,double Pitch,double Yaw,double Roll)
    {
        Part(G,Tone,P,Span,Cushion,FRotator(Pitch,Yaw,Roll));
    };
    Fold(Hide,{-48,-2,53},{43,67,15},-9,3,-2);
    Fold(Cloth,{-49,-1,55},{42,65,14},-10,4,-1);
    Fold(Cloth,{-49,-21,57},{40,27,14},-10,-7,-3);
    Fold(Cloth,{-50,17,57},{39,29,13},-12,9,4);
    Fold(Hide,{-40,1,61},{12,31,1.7},-7,-13,1);
    Part(G,Denim,{18,-2,50},{98,70,7},nullptr,FRotator(0,-2,0));
    Fold(Denim,{17,-3,52},{104,79,10},1,-2,0);
    Fold(Cloth,{-24,-1,55},{20,76,11},0,-5,-2);
    Fold(Denim,{-18,2,58},{14,75,12},2,-6,-2);
    Fold(Hide,{-8,-1,55},{19,78,9},0,-5,-1);
    Fold(Hide,{-7,-19,57},{18,34,11},5,6,1);
    Fold(Denim,{9,11,56},{30,57,8},-4,17,0);
    Fold(Denim,{23,-9,56},{23,60,10},-3,-19,2);
    Fold(Patina,{27,-14,57},{6,38,6},-4,-19,2);
    Fold(Denim,{44,-3,55},{31,67,9},4,3,-2);
    Fold(Cloth,{52,-8,56},{8,59,7},3,8,-1);
    Fold(Denim,{59,0,56},{16,68,11},-4,8,-3);
    // One side spills over the rail at the foot, away from the seated pelvis.
    for (int I=0; I<4; ++I)
    {
        const double X=28.+I*9;
        Fold(Denim,{X,34,45.+I},{22,13,25.-I*2},I*4.,-4,-13);
        Fold(Cloth,{X,37,39.+I},{13,6,3},I*3.,0,-7);
    }
}

void Stove(USceneComponent* G,UStaticMesh* Carp)
{
    // Salvaged range and a narrower pantry door share a patched sheet-metal top.
    Part(G,Soot,{0,0,45},{135,74,83});
    Part(G,Patina,{0,0,11},{139,78,8});
    for (double X : {-68.,19.,68.})
    {
        Part(G,Steel,{X,0,48},{5,79,78});
        for (double Z : {18.,80.})
            Part(G,Bolt,{X,40,Z},{2.6,2.6,1.6},Drum,FRotator(0,0,90));
    }
    Part(G,Stamped,{-24,39,39},{80,4,45});
    Part(G,Steel,{-24,39,74},{81,5,20});
    Part(G,Patina,{-42,41.3,35},{29,1,30},nullptr,FRotator(3,0,0));
    Part(G,Tin,{-24,42,55},{36,3,3});
    Part(G,Soot,{-24,42,51},{34,3,4});
    for (double X : {-55.,-35.,-15.,5.})
    {
        Part(G,Soot,{X,43,74},{10,10,5},Drum,FRotator(0,0,90));
        Part(G,Tin,{X,46,74},{7.5,7.5,3},Drum,FRotator(0,0,90));
        Part(G,Bolt,{X-1,48,76},{1.5,1,4},nullptr,FRotator(26,0,0));
    }
    Part(G,Stamped,{44,39,50},{42,5,67});
    Part(G,Patina,{45,42,69},{18,2,6});
    Part(G,Tin,{45,43,72},{20,2,2});
    for (int I=0; I<4; ++I) Part(G,Soot,{44,42,22.+4*I},{25,1.6,1.7});
    Part(G,Steel,{0,0,87},{144,84,5});
    Part(G,Patina,{-24,0,89.5},{84,78,2});
    Part(G,Tin,{43,0,89.5},{49,78,2});
    Part(G,Zinc,{0,42,88},{143,2,2});
    Part(G,Stamped,{0,-40,97},{142,3,17});
    for (double X : {-67.,16.,68.}) for (double Y : {-34.,36.})
        Part(G,Bolt,{X,Y,90.7},{2.5,2.5,1.4},Drum);

    // Blackened iron grate. The sloped sides leave an actual hollow frying surface.
    Part(G,Soot,{-24,0,92},{53,53,4},Drum);
    for (double S : {-1.,1.})
    {
        Part(G,Bolt,{-24+S*26,0,93},{4,65,5});
        Part(G,Bolt,{-24,S*29,93},{69,4,5});
        Part(G,Steel,{-24+S*17,0,95},{4,52,4});
    }
    Part(G,Soot,{-24,0,99},{34,34,7},Drum);
    Part(G,Bolt,{-24,0,102.4},{28,28,1.5},Drum);
    for (int I=0; I<14; ++I)
    {
        const double Yaw=I*(360./14.);
        const FVector Out=FRotator(0,Yaw,0).Vector();
        Part(G,Soot,FVector(-24,0,108)+Out*22.,{24,14.6,2.3},nullptr,FRotator(38,Yaw,0));
        Part(G,Steel,FVector(-24,0,115.5)+Out*31.,{2,14.7,1.8},nullptr,FRotator(0,Yaw,0));
    }
    for (double S : {-1.,1.})
    {
        for (double Y : {-7.,7.})
            Part(G,Bolt,{-24+S*34,Y,116},{12,3,3},nullptr,FRotator(S*23,0,0));
        Part(G,Soot,{-24+S*39,0,118},{4,19,4});
    }
    Part(G,Hide,{43,13,93.5},{43,46,6},nullptr,FRotator(0,-5,0));
    Part(G,Cloth,{43,13,96.6},{40,43,1},nullptr,FRotator(0,-5,0));
    Fish(G,Carp,{38,12,101},36,FRotator(0,75,0));
    Part(G,Zinc,{54,6,98},{7,22,1.5},nullptr,FRotator(0,-6,0));
    Part(G,Soot,{57,24,98},{4,15,3},nullptr,FRotator(0,-6,0));
    Part(G,Steel,{44,-24,94},{19,19,7},Drum);
    Part(G,Bone,{44,-24,99},{25,25,6},Drum);
    Part(G,Denim,{44,-24,102},{27,27,2},Drum);
    Part(G,Cloth,{44,-24,103},{23,23,1},Drum);
    Part(G,Hide,{41,-23,104},{12,9,1.2},Drum);
}

void ViseBench(USceneComponent* G)
{
    // The bench is open below the vise. The lock hangs on the right drawer.
    for (double S : {-1.,1.})
    {
        for (double V : {-1.,1.})
        {
            Part(G,Steel,{66*S,V*34,44},{8,8,87});
            Part(G,Bolt,{66*S,V*34,3},{10,10,5});
        }
        Part(G,Patina,{S*66,0,20},{6,72,8});
    }
    Part(G,Stamped,{0,-34,37},{129,5,44});
    Part(G,Steel,{0,0,84},{140,78,9});
    Part(G,Stamped,{0,0,89},{144,84,4});
    Part(G,Tin,{0,41,88},{144,3,4});
    Part(G,Steel,{-33,1,91.4},{72,77,1.4});
    Part(G,Patina,{45,-20,91.4},{46,32,1.4});
    Part(G,Stamped,{44,-27,92.3},{31,13,.7},nullptr,FRotator(0,4,0));
    for (double X : {-65.,-1.,66.}) for (double Y : {-35.,36.})
        Part(G,Bolt,{X,Y,92},{2.8,2.8,1.7},Drum);
    Part(G,Soot,{39,0,43},{53,69,74});
    for (int I=0; I<2; ++I)
    {
        const double Z=I==0 ? 26. : 62.;
        Part(G,I==0 ? Patina : Stamped,{39,36,Z},{50,7,33});
        Part(G,Tin,{39,40,Z+12},{48,2,1.5});
        Part(G,Soot,{39,40,Z+7},{22,2,5});
        Part(G,Steel,{39,42,Z+8},{21,3,2});
        for (double X : {19.,59.})
            Part(G,Bolt,{X,40,Z-9},{2.8,2.8,1.7},Drum,FRotator(0,0,90));
    }
    Part(G,Steel,{39,40,56},{14,2,13});
    Part(G,Soot,{39,42,56},{8,3,6});

    // Cast-iron vise. Jaw faces are offset from the carriage and the tommy bar
    // slides through the boss, just clear of the edge of the worktop.
    Part(G,Soot,{-39,15,95},{38,38,6},Drum);
    Part(G,Patina,{-39,15,99},{31,31,6},Drum);
    Part(G,Bolt,{-39,22,107},{23,45,14});
    Part(G,Steel,{-39,5,113},{26,14,25});
    Part(G,Patina,{-39,29,113},{27,13,24});
    Part(G,Tin,{-39,12,122},{30,4,10});
    Part(G,Zinc,{-39,21,122},{30,4,10});
    Part(G,Steel,{-39,35,106},{13,32,13});
    Part(G,Soot,{-39,49,106},{16,16,9},Drum,FRotator(0,0,90));
    Part(G,Tin,{-39,55,106},{11,11,8},Drum,FRotator(0,0,90));
    Part(G,Zinc,{-43,55,98},{3,3,43},Drum,FRotator(26,0,0));
    Part(G,Steel,{-52.4,55,78.7},{6,6,6},Drum,FRotator(26,0,0));
    Part(G,Steel,{-33.6,55,117.3},{6,6,6},Drum,FRotator(26,0,0));
    // Open-ended spanner and a worn screwdriver lying beside the vise.
    Part(G,Tin,{9,6,93.3},{5,31,2.3},nullptr,FRotator(0,-29,0));
    Part(G,Tin,{17,20,93.3},{11,11,2.5},Drum);
    Part(G,Soot,{17,20,94.5},{6,6,1},Drum);
    for (double S : {-1.,1.})
        Part(G,Tin,{.5+S*4,-10-S*2,93.5},{4,10,3},nullptr,FRotator(0,-29+S*12,0));
    Part(G,Zinc,{33,4,93},{2,28,2},nullptr,FRotator(0,11,0));
    Part(G,Ochre,{29,24,94.5},{5,5,16},Drum,FRotator(0,11,90));
    Part(G,Bolt,{45,-20,102},{17,17,20},Drum);
    Part(G,Tin,{45,-20,112},{19,19,3},Drum);
    Part(G,Soot,{45,-20,113.5},{15,15,1},Drum);
    for (int I=0; I<3; ++I)
        Part(G,Steel,{40.+I*5,-20,118.+I*3},{3,3,19},Drum,FRotator(-18.+I*18,0,0));

    // A short splayed stool pushed partway underneath the bench.
    auto* Stool=Group({-11,55,0},G);
    Stool->SetRelativeRotation(FRotator(0,-8,0));
    for (double S : {-1.,1.})
    {
        for (double V : {-1.,1.})
        {
            const FVector Top(14*S,13*V,44);
            const FVector Bottom(19*S,18*V,1);
            Part(Stool,Steel,(Top+Bottom)*.5,{4,4,45},nullptr,FRotationMatrix::MakeFromZ(Top-Bottom).Rotator());
            Part(Stool,Bolt,Bottom,{5,5,3});
            Part(Stool,Bolt,{14*S,13*V,48},{2.5,2.5,1.5},Drum);
        }
        Part(Stool,Tin,{S*17,0,14},{3,33,3});
        Part(Stool,Steel,{0,S*16,14},{35,3,3});
    }
    Part(Stool,Patina,{0,0,42},{35,34,7});
    Part(Stool,Tin,{0,0,46},{38,37,4});
    Part(Stool,Soot,{0,0,48},{14,5,1});
}

void Trunk(USceneComponent* G)
{
    // A shipping trunk does double duty as the last clear surface for tea.
    Part(G,Patina,{0,0,33},{104,69,59});
    Part(G,Stamped,{0,35,31},{98,3,44});
    Part(G,Steel,{-53,0,31},{3,60,46});
    Part(G,Patina,{-55,0,33},{2,29,10});
    Part(G,Bolt,{-56,0,34},{2,22,6});
    Part(G,Tin,{-58,0,37},{4,25,3});
    Part(G,Hide,{20,37,25},{28,1,23},nullptr,FRotator(-4,0,0));
    Part(G,Steel,{18,38,28},{25,1.5,21},nullptr,FRotator(-4,0,0));
    Part(G,Tin,{-11,37,33},{31,2,11});
    Part(G,Patina,{-11,38.4,33},{28,1,8});
    Part(G,Soot,{-11,39,33},{24,1,4});
    Part(G,Steel,{0,0,7},{108,73,8});
    Part(G,Soot,{0,0,56},{108,74,5});
    Part(G,Steel,{0,0,62},{110,76,10});
    Part(G,Stamped,{0,0,67.2},{106,72,3.6});
    Part(G,Patina,{18,0,69.1},{48,68,.8});
    Part(G,Steel,{-31,-19,69.3},{35,28,1},nullptr,FRotator(0,-3,0));
    for (double S : {-1.,1.})
    {
        Part(G,Tin,{S*51,0,65},{6,76,8});
        Part(G,Steel,{S*50,35,32},{7,6,49});
        Part(G,Zinc,{S*34,39,55},{9,2,21});
        Part(G,Patina,{S*34,41,54},{7,3,11});
        Part(G,Bolt,{S*34,42,59},{4,4,11},Drum,FRotator(90,0,0));
        for (double Z : {14.,33.,50.})
            Part(G,Bolt,{S*50,39,Z},{2.6,2.6,1.6},Drum,FRotator(0,0,90));
        for (double Y : {-31.,31.})
        {
            Part(G,Soot,{S*47,Y,3},{13,11,6});
            Part(G,Bolt,{S*51,Y,69},{2.8,2.8,1.5},Drum);
        }
    }
    // Rolled enamel rim with a chipped edge and an aluminium mug.
    Part(G,Steel,{19,5,71},{22,22,4},Drum);
    Part(G,Cloth,{19,5,74},{29,29,5},Drum);
    Part(G,Bone,{19,5,78},{35,35,5},Drum);
    Part(G,Denim,{19,5,81},{36,36,2},Drum);
    Part(G,Cloth,{19,5,82},{32,32,1},Drum);
    Part(G,Hide,{18,4,82.5},{21,21,.6},Drum);
    Part(G,Bone,{18,4,82.9},{19,19,.45},Drum);
    Part(G,Soot,{6,16,81.6},{4,4,1.3},Drum);
    Part(G,Steel,{-25,-14,79},{17,17,20},Drum);
    Part(G,Zinc,{-25,-14,89},{19,19,2},Drum);
    Part(G,Soot,{-25,-14,90},{15,15,1},Drum);
    for (double Z : {73.,85.}) Part(G,Tin,{-38,-14,Z},{10,2.5,2.5});
    Part(G,Tin,{-42,-14,79},{2.5,2.5,13});
}

void Pantry(USceneComponent* G)
{
    // Document locker against the starboard wall, opening to local -X.
    Part(G,Soot,{20,0,48},{55,105,90});
    Part(G,Steel,{20,0,8},{59,109,9});
    Part(G,Stamped,{20,55,50},{54,3,83});
    Part(G,Patina,{15,57,40},{31,2,43},nullptr,FRotator(-4,0,0));
    Part(G,Tin,{20,0,95},{60,112,6});
    Part(G,Steel,{20,23,98.2},{53,54,.8});
    for (double Y : {-52.,0.,52.})
    {
        Part(G,Steel,{-8,Y,50},{4,5,84});
        for (double Z : {18.,87.})
            Part(G,Bolt,{-10,Y,Z},{3,3,2},Drum,FRotator(90,0,0));
    }
    for (double S : {-1.,1.})
    {
        const double Y=26*S;
        Part(G,S<0 ? Stamped : Steel,{-7,Y,52},{4,45,77});
        Part(G,Patina,{-9.5,Y,50},{1,39,34});
        Part(G,S<0 ? Steel : Stamped,{-10,Y,50},{1.4,36,30});
        Part(G,Tin,{-11,Y,80},{3,22,9});
        Part(G,Cloth,{-13,Y,80},{1,18,6});
        Part(G,Hide,{-14,Y,80},{1,11,2});
        Part(G,Soot,{-12,S*9,55},{3,7,24});
        Part(G,Tin,{-15,S*9,55},{4,3,18});
        for (double Z : {26.,75.})
            Part(G,Bolt,{-11,49*S,Z},{5,5,12},Drum);
        for (int I=0; I<3; ++I)
            Part(G,Patina,{-10,Y,20.+I*4},{2.5,22,2});
        for (double X : {2.,39.})
        {
            Part(G,Bolt,{X,56,49.+S*34},{3,3,2},Drum,FRotator(0,0,90));
            Part(G,Bolt,{X,50*S,98},{3,3,1.8},Drum);
        }
    }
    // Ledger stays on the left, where the separate story prop can be picked up.
    for (int I=0; I<2; ++I)
    {
        const double X=9.+I*22;
        const double Y=33.+I*6;
        const double H=I==0 ? 24. : 33.;
        Part(G,I==0 ? Patina : Steel,{X,Y,99+H*.5},{18,18,H},Drum);
        Part(G,Tin,{X,Y,99+H},{20,20,4},Drum);
        Part(G,Bolt,{X,Y,102+H},{8,8,3},Drum);
        Part(G,Cloth,{X,Y,109},{18.3,18.3,6},Drum);
    }
}

void FilterTank(USceneComponent* G)
{
    // A banded pressure vessel on a shallow sump, with an external return line.
    // The outlet and the gauge both face the operator on local +Y.
    const FRotator Front(0,0,90);
    Part(G,Patina,{0,0,5},{60,60,10},Drum);
    Part(G,Steel,{1,-2,59},{49,49,103},Drum);
    Part(G,Stamped,{1,-2,67},{49.4,49.4,46},Drum);
    for (double Z : {16.,43.,92.,109.})
    {
        Part(G,Patina,{1,-2,Z},{52,52,5},Drum);
        Part(G,Bolt,{1,-2,Z+2.4},{53,53,1.3},Drum);
    }
    Part(G,Steel,{1,-2,113},{45,45,5},Drum);
    Part(G,Patina,{1,-2,117},{25,25,4},Drum);
    Part(G,Tin,{1,-2,120},{18,18,4},Drum);
    Part(G,Steel,{-26,-2,70},{6,6,108},Drum);
    Part(G,Steel,{-13,-2,124},{6,6,29},Drum,FRotator(90,0,0));
    Part(G,Stamped,{1,-2,124},{9,9,10},Drum);
    Part(G,Patina,{-26,-2,123},{8,8,9},Drum);
    for (double Z : {19.,57.,105.})
        Part(G,Bolt,{-26,-2,Z},{8,8,6},Drum);
    // Dial with a dark bezel, faded safe mark and a pointer.
    Part(G,Soot,{0,22,78},{21,21,8},Drum,Front);
    Part(G,Tin,{0,26,78},{19,19,3},Drum,Front);
    Part(G,Cloth,{0,27.7,78},{16.5,16.5,1},Drum,Front);
    Part(G,Ochre,{-4,28.5,83},{2,1,3},nullptr,FRotator(37,0,0));
    Part(G,Soot,{2,28.6,80},{1.4,1.2,9},nullptr,FRotator(45,0,0));
    Part(G,Bolt,{0,29,78},{3,3,1.8},Drum,Front);
    Part(G,Patina,{0,22,37},{15,15,7},Drum,Front);
    Part(G,Tin,{0,26,36},{7,7,7},Drum,Front);
    Part(G,Steel,{0,27,31},{7,7,11},Drum);
    Part(G,Bolt,{0,27,26},{8,8,4},Drum);
    Part(G,Steel,{0,26,43},{4,4,10},Drum);
    Part(G,Ochre,{0,26,49},{18,5,3},nullptr,FRotator(0,-7,0));
    Part(G,Bolt,{0,26,51},{4,4,2},Drum);
    Part(G,Cloth,{-13,18,58},{10,1.2,8},nullptr,FRotator(0,34,0));
}

void Breaker(USceneComponent* G)
{
    // A small powered strip-down table. The fixed tool, perforated work tray
    // and oily scrap are kept below the rim of the adjacent full-height stove.
    Part(G,Patina,{0,0,36},{70,64,64});
    Part(G,Soot,{0,0,6},{75,68,9});
    for (double S : {-1.,1.})
    {
        Part(G,Steel,{S*35,0,37},{6,69,67});
        Part(G,Bolt,{S*35,35,16},{3,3,2},Drum,FRotator(0,0,90));
        Part(G,Bolt,{S*35,35,59},{3,3,2},Drum,FRotator(0,0,90));
    }
    Part(G,Stamped,{-11,32,38},{40,4,51});
    Part(G,Steel,{-11,34,56},{23,2,6});
    Part(G,Soot,{-11,35,55},{19,2,3});
    Part(G,Bolt,{20,32,43},{17,4,35});
    for (int I=0; I<4; ++I) Part(G,Soot,{20,34,33.+I*4},{12,2,1.8});
    Part(G,Ochre,{20,35,54},{8,8,3},Drum,FRotator(0,0,90));
    Part(G,Steel,{0,0,69},{78,73,6});
    Part(G,Patina,{-7,-5,72.5},{57,55,2});
    Part(G,Stamped,{17,-5,73},{33,54,2});
    for (int I=0; I<5; ++I)
        Part(G,Soot,{-31.+I*6,-4,73.6},{2,43,1});
    Part(G,Bolt,{-1,-31,75},{70,6,6});
    Part(G,Tin,{-1,31,74},{72,5,4});
    // Two rows of stripping teeth flank the slotted catch tray.
    for (double S : {-1.,1.})
    {
        Part(G,Steel,{-17,15*S,76},{32,5,6});
        Part(G,Bolt,{-17,11*S,78},{31,3,3});
    }
    Part(G,Hide,{-19,1,76},{14,18,5},nullptr,FRotator(0,-18,0));
    Part(G,Tin,{-15,1,79},{18,7,2},nullptr,FRotator(0,12,0));
    Part(G,Soot,{16,-13,76},{18,18,4},Drum);
    Part(G,Steel,{16,-13,79},{12,12,2},Drum);
    Part(G,Patina,{16,-13,80},{6,6,1},Drum);
    Part(G,Tin,{16,11,76},{26,3,3},nullptr,FRotator(0,32,0));
    Part(G,Hide,{25,17,77},{13,6,5},nullptr,FRotator(0,32,0));
}

void CarryBox(USceneComponent* G)
{
    // Detachable shipping case. Recessed handholds, two bent straps and a
    // paper inventory label distinguish it from the permanent storage trunk.
    Part(G,Patina,{0,0,32},{72,66,60});
    Part(G,Stamped,{0,0,36},{68,68,42});
    Part(G,Steel,{0,0,6},{77,71,8});
    Part(G,Soot,{0,0,61},{76,69,4});
    Part(G,Steel,{0,0,70},{77,71,14});
    Part(G,Stamped,{0,0,77},{72,67,3});
    Part(G,Hide,{-5,-15,78.6},{27,18,1},nullptr,FRotator(0,-9,0));
    Part(G,Cloth,{-4,-15,79.1},{22,14,1},nullptr,FRotator(0,-9,0));
    Part(G,Patina,{-7,-17,79.7},{12,1.5,.5},nullptr,FRotator(0,-9,0));
    Part(G,Soot,{0,34,43},{25,2,10});
    Part(G,Bolt,{0,35,48},{28,3,4});
    for (double S : {-1.,1.})
    {
        Part(G,Steel,{S*35,0,35},{5,69,53});
        Part(G,Patina,{S*37,1,44},{3,30,12});
        Part(G,Soot,{S*38,1,44},{2,23,7});
        Part(G,Bolt,{S*38,1,49},{2,28,3});
        Part(G,Bolt,{S*25,0,78},{6,72,4});
        Part(G,Steel,{S*25,33,43},{6,4,70});
        Part(G,Patina,{S*25,35,60},{10,2,18});
        Part(G,Tin,{S*25,36,62},{6,1,11});
        Part(G,Bolt,{S*25,35,67},{3,3,10},Drum,FRotator(90,0,0));
        for (double Y : {-28.,28.})
        {
            Part(G,Soot,{S*28,Y,2},{13,12,4});
            Part(G,Patina,{S*25,Y,79.5},{3,3,1.2},Drum);
        }
    }
}
