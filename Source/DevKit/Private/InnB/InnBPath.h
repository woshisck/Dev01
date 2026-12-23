#pragma once

namespace InnB
{
// The local positions correspond to FStage::Tavern. Edges are tested against
// furniture footprints enlarged by the existing Harbor capsule's 35 cm radius.
struct FTavernPath
{
    struct FRect { double L,T,R,B; };
    static constexpr FRect Blocks[]={
        {-375,-193,-113,104},{113,-193,375,104},
        {-690,-415,-389,-104},{389,-415,690,-104},{389,123,690,415},{-355,173,355,361}
    };
    static FVector2D Safe(FVector2D P)
    {
        P.X=FMath::Clamp(P.X,-630.,630.);
        P.Y=FMath::Clamp(P.Y,-293.,329.);
        for (const auto& Box: Blocks)
        {
            if (P.X<=Box.L || P.Y<=Box.T || P.X>=Box.R || P.Y>=Box.B) continue;
            const double L=Box.L<-630?1e4:P.X-Box.L, T=Box.T<-293?1e4:P.Y-Box.T;
            const double R=Box.R>630?1e4:Box.R-P.X, B=Box.B>329?1e4:Box.B-P.Y;
            const double Gap=FMath::Min(FMath::Min(L,T),FMath::Min(R,B));
            if (Gap==L) P.X=Box.L-6;
            else if (Gap==R) P.X=Box.R+6;
            else if (Gap==T) P.Y=Box.T-6;
            else P.Y=Box.B+6;
        }
        return P;
    }
    static bool Clear(const FVector2D A,const FVector2D B)
    {
        for (const auto& Box:Blocks)
        {
            double Lo=0,Hi=1;
            const auto Cross=[&](double P,double V,double Min,double Max)
            {
                if (FMath::Abs(V)<1e-6) return P>Min && P<Max;
                const double I=(Min-P)/V,J=(Max-P)/V;
                Lo=FMath::Max(Lo,FMath::Min(I,J));Hi=FMath::Min(Hi,FMath::Max(I,J));
                return Lo<Hi;
            };
            if (Cross(A.X,B.X-A.X,Box.L,Box.R) && Cross(A.Y,B.Y-A.Y,Box.T,Box.B)) return false;
        }
        return true;
    }
    static TArray<FVector2D> Find(FVector2D From,FVector2D To)
    {
        const FVector2D Nodes[]={Safe(From),Safe(To),
            {-99,-218},{99,-218},{-93,132},{93,132},{-425,134},{374,140},
            {-435,-74},{435,-74},{-377,137},{-90,-76},{90,-76},
            {-549,126},{533,85},{-393,311}};
        constexpr int N=UE_ARRAY_COUNT(Nodes);
        double Dist[N];int Via[N];bool Closed[N]={};
        for(int i=0;i<N;i++){Dist[i]=1.e9;Via[i]=INDEX_NONE;}
        Dist[0]=0;
        for(int Step=0;Step<N;Step++)
        {
            int Best=INDEX_NONE;
            for(int i=0;i<N;i++)if (!Closed[i] && (Best<0 || Dist[i]<Dist[Best])) Best=i;
            if (Best<0 || Best==1 || Dist[Best]>=1.e9) break;
            Closed[Best]=true;
            for(int j=1;j<N;j++)
            {
                if (Closed[j]) continue;
                const double Cost=Dist[Best]+FVector2D::Distance(Nodes[Best],Nodes[j]);
                if (Cost<Dist[j] && Clear(Nodes[Best],Nodes[j])){Via[j]=Best;Dist[j]=Cost;}
            }
        }
        TArray<FVector2D> Out;
        if (Via[1]<0) return Out;
        for(int i=1;i>0;i=Via[i]) Out.Insert(Nodes[i],0);
        if (FVector2D::Distance(From,Nodes[0])>8) Out.Insert(Nodes[0],0);
        return Out;
    }
};
}
