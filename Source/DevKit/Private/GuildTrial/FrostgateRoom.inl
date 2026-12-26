// The persistent room codes keep the original 0..6 order. Gameplay edits two
// independent sockets. Only the legacy save boundary and labels need a preset.
struct FChamber
{
    ERoom Shell;
    EItem Trap=EItem::None,Guardian=EItem::None;
    constexpr FChamber(ERoom Preset=ERoom::Broken) : Shell(Preset)
    {
        if(Preset==ERoom::Fire || Preset==ERoom::Mixed){Shell=ERoom::Floor;Trap=EItem::Fire;}
        if(Preset==ERoom::Slime || Preset==ERoom::Mixed){Shell=ERoom::Floor;Guardian=EItem::Slime;}
    }
    bool Fire()const{return Trap==EItem::Fire;}
    bool Slime()const{return Guardian==EItem::Slime;}
    bool Mixed()const{return Fire() && Slime();}
    bool Empty()const{return Shell==ERoom::Floor && Trap==EItem::None && Guardian==EItem::None;}
    bool Accepts(EItem Item)const
    {
        if(Shell!=ERoom::Floor)return false;
        if(Item==EItem::Fire)return Trap==EItem::None;
        if(Item==EItem::Slime)return Guardian==EItem::None;
        return Item==EItem::Coffer && Empty();
    }
    bool Remove(EItem Item)
    {
        if(Item==EItem::Fire && Fire())Trap=EItem::None;
        else if(Item==EItem::Slime && Slime())Guardian=EItem::None;
        else if(Item==EItem::Coffer && Shell==ERoom::Treasure)Shell=ERoom::Floor;
        else return false;
        return true;
    }
    ERoom Preset()const
    {
        return Mixed()?ERoom::Mixed:Fire()?ERoom::Fire:Slime()?ERoom::Slime:Shell;
    }
    bool operator==(const FChamber& Other)const
    {return Shell==Other.Shell && Trap==Other.Trap && Guardian==Other.Guardian;}
    bool operator!=(const FChamber& Other)const{return !(*this==Other);}
};