#include "NomadsHighlight.h"
#include "NomadsResourcePatch.h"
#include "NomadsResourcePile.h"
#include "Components/MeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"

namespace
{
	/** Components we switched on carry this tag, so clearing never touches a component someone else set up. */
	const FName NomadsHighlightComponentTag(TEXT("NomadsHighlight"));

	void HighlightApplyToActor(AActor* Actor, ENomadsHighlight Level)
	{
		const bool bOn = Level != ENomadsHighlight::None;
		const int32 Stencil = Level == ENomadsHighlight::Selected ? FNomadsHighlight::SelectedStencil : FNomadsHighlight::HoverStencil;

		TInlineComponentArray<UMeshComponent*> Meshes(Actor);
		for (UMeshComponent* Mesh : Meshes)
		{
			if (bOn)
			{
				// Hidden parts (a base placeholder behind a display mesh, editor previews) must not write stencil.
				if (!Mesh->IsVisible() || Mesh->bHiddenInGame)
				{
					continue;
				}
				Mesh->ComponentTags.AddUnique(NomadsHighlightComponentTag);
				Mesh->SetRenderCustomDepth(true);
				Mesh->SetCustomDepthStencilValue(Stencil);
			}
			else if (Mesh->ComponentTags.Contains(NomadsHighlightComponentTag))
			{
				Mesh->SetRenderCustomDepth(false);
				Mesh->ComponentTags.Remove(NomadsHighlightComponentTag);
			}
		}
	}
}

void FNomadsHighlight::Apply(AActor* Actor, ENomadsHighlight Level)
{
	if (!IsValid(Actor))
	{
		return;
	}
	HighlightApplyToActor(Actor, Level);

	// A stockpile is its disc plus the piles standing on it (piles are separate actors owned by the patch).
	if (Actor->IsA<ANomadsResourcePatch>() && Actor->GetWorld())
	{
		for (TActorIterator<ANomadsResourcePile> It(Actor->GetWorld()); It; ++It)
		{
			if (It->GetOwner() == Actor)
			{
				HighlightApplyToActor(*It, Level);
			}
		}
	}
}
