#include "Building/YogBuildingDataAsset.h"

#include "Building/YogBuildingBase.h"

FIntPoint UYogBuildingDataAsset::GetFootprint() const
{
	if (!BuildingClass)
	{
		return FIntPoint::ZeroValue;
	}
	return BuildingClass->GetDefaultObject<AYogBuildingBase>()->Footprint;
}
