// In a conflict the Feishu 重点对照表 takes precedence over stage examples.
// One catalogue drives the inventory, hints, drag recipes, cauldron and notebook.
// Physical stacks are split at ten in the ribbon. The ledger keeps the total.
namespace Kitchen
{
    using I=EItem;
    constexpr int StackLimit=10,MeasureLimit=5,Window=7;
    static_assert(int(I::Wheat)<32);
    enum class EMethod : uint8 { Pair, Pot };
    enum class ESection : uint8 { Human, Monster, Spiked, Potion };
    enum class EBorder : uint8 { Plain, Blessing, Curse, Monster };
    struct FFormula
    {
        I Left,Right,Output;
        ESection Section;
        EMethod Method=EMethod::Pair;
        bool Matches(I L,I R)const{return (L==Left && R==Right) || (R==Left && L==Right);}
        constexpr bool Uses(I Ingredient)const{return Ingredient==Left || Ingredient==Right;}
        FString DragHint()const
        {
            const bool AddPotion=Section==ESection::Spiked;
            return FString::Printf(TEXT("把%s拖到%s上。"),Good(AddPotion?Left:Right).Name,Good(AddPotion?Right:Left).Name);
        }
    };
    constexpr FFormula BreadOrder{I::Bread,I::Ale,I::Stretch,ESection::Monster};
    constexpr FFormula DrinkOrder{I::WeakPotion,I::Ale,I::WeakAle,ESection::Spiked};
    constexpr bool TwoMugs=BreadOrder.Uses(I::Ale) && DrinkOrder.Uses(I::Ale);
    constexpr FFormula Formulas[]={
        {I::Bread,I::Apple,I::FruitBread,ESection::Human,EMethod::Pot},
        {I::Ale,I::Apple,I::FruitBeer,ESection::Human,EMethod::Pot},
        BreadOrder,DrinkOrder,
        {I::WeakPotion,I::Bread,I::WeakBread,ESection::Spiked},
        {I::WeakPotion,I::Stretch,I::WeakStretch,ESection::Spiked},
        {I::WeakPotion,I::FruitBread,I::WeakFruitBread,ESection::Spiked},
        {I::WeakPotion,I::FruitBeer,I::WeakFruitBeer,ESection::Spiked},
        {I::StickyPotion,I::Ale,I::StickyAle,ESection::Spiked},
        {I::StickyPotion,I::Bread,I::StickyBread,ESection::Spiked},
        {I::StickyPotion,I::Stretch,I::StickyStretch,ESection::Spiked},
        {I::StickyPotion,I::FruitBread,I::StickyFruitBread,ESection::Spiked},
        {I::StickyPotion,I::FruitBeer,I::StickyFruitBeer,ESection::Spiked},
        {I::Baby,I::Gelatin,I::WeakPotion,ESection::Potion,EMethod::Pot},
        {I::Baby,I::Apple,I::StickyPotion,ESection::Potion,EMethod::Pot}
    };
    inline const FFormula* Formula(I Result)
    {
        for(const auto& F:Formulas)if(F.Output==Result)return &F;
        return nullptr;
    }
    inline I Combine(I L,I R,EMethod Method)
    {
        for(const auto& F:Formulas)if(F.Method==Method && F.Matches(L,R))return F.Output;
        return I::None;
    }
    inline I Base(I Item)
    {
        const auto* F=Formula(Item);
        return F && F->Section==ESection::Spiked?F->Right:Item;
    }
    inline bool Drink(I Item){const I Type=Base(Item);return Type==I::Ale || Type==I::FruitBeer;}
    inline bool Food(I Item){const I Type=Base(Item);return Type==I::Bread || Type==I::Stretch || Type==I::FruitBread || Type==I::Apple;}
    inline bool Ingredient(I Item){return Drink(Item) || Food(Item) || Item==I::Baby || Item==I::Gelatin || Item==I::WeakPotion || Item==I::StickyPotion;}
    inline bool Weak(I Item){return Item==I::SealedPotion || Item==I::WeakPotion || Item==I::WeakAle || (Item>=I::WeakBread && Item<=I::WeakFruitBeer);}
    inline bool Sticky(I Item){return Item==I::StickyPotion || (Item>=I::StickyAle && Item<=I::StickyFruitBeer);}
    inline EBorder Border(I Item)
    {
        if(Weak(Item) || Sticky(Item))return EBorder::Curse;
        return Item==I::Stretch?EBorder::Monster:EBorder::Plain;
    }
    inline uint32 Bit(I Item){return Item>=I::Slime && Item<=I::Wheat?1u<<int(Item):0u;}
    struct FMeasure
    {
        I Type=I::None;
        int Total=0;
    };
    enum class EPage : uint8 { None, Notes, Letter, Cauldron, Discovery, Offering, CrystalHelp, Soon, Campaign };
}
