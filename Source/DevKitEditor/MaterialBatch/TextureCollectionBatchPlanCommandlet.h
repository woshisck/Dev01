#pragma once

#include "Commandlets/Commandlet.h"
#include "TextureCollectionBatchPlanCommandlet.generated.h"

UCLASS()
class DEVKITEDITOR_API UTextureCollectionBatchPlanCommandlet : public UCommandlet
{
	GENERATED_BODY()
public:
	UTextureCollectionBatchPlanCommandlet();
	virtual int32 Main(const FString& Params) override;
};
