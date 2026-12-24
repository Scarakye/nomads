#include "NomadsIdButton.h"

void UNomadsIdButton::Init(int32 InId)
{
	Id = InId;
	OnClicked.AddUniqueDynamic(this, &UNomadsIdButton::HandleClicked);
}

void UNomadsIdButton::HandleClicked()
{
	OnIdClicked.ExecuteIfBound(Id);
}
