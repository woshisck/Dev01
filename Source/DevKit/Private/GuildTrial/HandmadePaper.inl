    // Deterministic paper stock in sRGB. Separate long and tall sheets retain
    // the fibre scale and avoid stretching the small illustrated atlas cutout.
    struct FPaper
    {
        TStrongObjectPtr<UTexture2D> Stock;
        FSlateBrush Brush;
        bool Press(int W,int H,uint32 Seed)
        {
            FRandomStream Random(Seed);
            TArray<FColor> Pixels;
            Pixels.SetNumUninitialized(W*H);
            auto Channel=[](double V){return uint8(FMath::Clamp(FMath::RoundToInt(V),0,255));};
            auto Grain=[](double X,double Y){return double(FMath::PerlinNoise2D(FVector2D(X,Y)));};
            auto Rag=[&](int I,int Offset)
            {
                return .9+1.65*Grain(I*.084,Offset+.22)+2.6*Grain(I*.022,Offset+.6)+Random.FRandRange(-.75f,.75f);
            };
            TArray<double> Left,Right,Top,Low;
            for(int Y=0;Y<H;++Y){Left.Add(Rag(Y,30));Right.Add(Rag(Y,22));}
            for(int X=0;X<W;++X){Top.Add(Rag(X,7));Low.Add(Rag(X,15));}
            for(int Y=0;Y<H;++Y)for(int X=0;X<W;++X)
            {
                const double U=X*.011+11.2,V=Y*.011+18.1;
                const double Fleck=Grain(U*10,V*10),Cloud=Grain(U,V);
                const double Edge=FMath::Min(FMath::Min(X-Left[Y],W-X-1-Right[Y]),FMath::Min(Y-Top[X],H-Y-1-Low[X]));
                const double Age=FMath::Clamp(1.-Edge/34.+.32*Cloud+.14*Fleck,0.,1.);
                const double Pulp=9.*Cloud+6.*Grain(U*3.2,V*3.2)+4.5*Fleck+
                    3.5*Grain(X*.064,Y*.61)+Random.FRandRange(-6.f,6.f);
                const double Stain=16.*Age*Age+22.*FMath::Max(0.,1.-Edge/5.)+
                    28.*FMath::Max(0.,Grain(U*1.8,V*.9)-.31);
                Pixels[Y*W+X]=FColor(Channel(246.+Pulp-Stain*.86),Channel(229.+Pulp-Stain*1.39),
                    Channel(193.+Pulp-Stain*1.74),Channel(255.*(Edge+.5)));
            }
            for(int I=0;I<W*H/36;++I)
            {
                const int X=Random.RandRange(1,W-17),Y=Random.RandRange(5,H-6);
                const double Slope=Random.FRandRange(-.28f,.28f);
                const int Steps=Random.RandRange(2,14);
                const int Strength=Random.FRand()<.45f?Random.RandRange(-21,-5):Random.RandRange(7,27);
                for(int K=0;K<Steps;++K)
                {
                    auto& Pixel=Pixels[(Y+FMath::RoundToInt(Slope*K))*W+X+K];
                    const double FiberDelta=Strength*FMath::Sin(PI*(K+1)/(Steps+1));
                    Pixel=FColor(Channel(Pixel.R+FiberDelta),Channel(Pixel.G+FiberDelta),Channel(Pixel.B+FiberDelta),Pixel.A);
                }
            }
            auto* Image=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,
                TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
            if(!Image)return false;
            Stock.Reset(Image);
            Image->SRGB=true;
            Image->Filter=TF_Bilinear;
            Image->AddressX=TA_Clamp;Image->AddressY=TA_Clamp;
            Image->UpdateResource();
            Brush.DrawAs=ESlateBrushDrawType::Image;
            Brush.ImageType=ESlateBrushImageType::FullColor;
            Brush.SetResourceObject(Image);
            Brush.SetImageSize(FVector2f(W,H));
            return true;
        }
    };
    FPaper Leaf,Slip;
