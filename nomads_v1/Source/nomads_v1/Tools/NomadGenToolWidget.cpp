#include "NomadGenToolWidget.h"

#if WITH_EDITOR

#include "NomadGenSession.h"
#include "NomadGeneticsConfig.h"
#include "NomadsUnit.h"

#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Input/SComboButton.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Text/STextBlock.h"
#include "SEditorViewport.h"
#include "EditorViewportClient.h"
#include "PreviewScene.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	// Exclusive and additive traits get these colours everywhere in the window.
	const FLinearColor ExclusiveColor(1.0f, 0.65f, 0.2f);
	const FLinearColor AdditiveColor(0.3f, 0.8f, 1.0f);
	const FLinearColor DimColor(0.5f, 0.5f, 0.5f);

	FLinearColor KindColor(ENomadTraitKind Kind)
	{
		return Kind == ENomadTraitKind::Exclusive ? ExclusiveColor : AdditiveColor;
	}

	FString KindLabel(ENomadTraitKind Kind)
	{
		return Kind == ENomadTraitKind::Exclusive ? TEXT("exclusive") : TEXT("additive");
	}

	FString PartLabel(ENomadBodyPart Part)
	{
		return StaticEnum<ENomadBodyPart>()->GetDisplayNameTextByValue(static_cast<int64>(Part)).ToString();
	}

	TSharedRef<STextBlock> Label(const FString& Text, const FLinearColor& Color = FLinearColor::White)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(FSlateColor(Color));
	}
}

// ---------------------------------------------------------------------------
// 3D preview: the nomad's placeholder (a cylinder body + cube nose, sized from BP_NomadsUnit's capsule)
// ---------------------------------------------------------------------------

class SNomadPreviewViewport : public SEditorViewport, public FGCObject
{
public:
	SLATE_BEGIN_ARGS(SNomadPreviewViewport) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		PreviewScene = MakeUnique<FPreviewScene>(FPreviewScene::ConstructionValues());
		BuildNomad();
		SEditorViewport::Construct(SEditorViewport::FArguments());
	}

	virtual ~SNomadPreviewViewport() override
	{
		if (Client.IsValid())
		{
			Client->Viewport = nullptr;
		}
	}

	// FGCObject
	virtual void AddReferencedObjects(FReferenceCollector& Collector) override { Collector.AddReferencedObjects(Components); }
	virtual FString GetReferencerName() const override { return TEXT("SNomadPreviewViewport"); }

protected:
	virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override
	{
		Client = MakeShared<FEditorViewportClient>(nullptr, PreviewScene.Get(), SharedThis(this));
		const FVector Center(0.0f, 0.0f, HalfHeight);
		const FVector Position = Center + FVector(0.7f, -0.7f, 0.25f).GetSafeNormal() * HalfHeight * 5.0f;
		Client->SetViewLocation(Position);
		Client->SetViewRotation((Center - Position).Rotation());
		Client->SetViewMode(VMI_Lit);
		Client->SetRealtime(true);
		Client->bSetListenerPosition = false;
		return Client.ToSharedRef();
	}

private:
	void BuildNomad()
	{
		// Same dimensions as the real nomad: read them from BP_NomadsUnit's capsule (fallback: typical values).
		float Radius = 35.0f;
		HalfHeight = 90.0f;
		if (const UClass* UnitClass = LoadClass<ANomadsUnit>(nullptr, TEXT("/Game/Nomads/Blueprints/BP_NomadsUnit.BP_NomadsUnit_C")))
		{
			if (const ANomadsUnit* Unit = UnitClass->GetDefaultObject<ANomadsUnit>())
			{
				Radius = Unit->GetCapsuleComponent()->GetUnscaledCapsuleRadius();
				HalfHeight = Unit->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
			}
		}

		UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		const FLinearColor BodyColor(0.85f, 0.75f, 0.55f);

		auto AddPart = [this](UStaticMesh* Mesh, const FTransform& Transform, const FLinearColor& Color)
		{
			UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
			Comp->SetStaticMesh(Mesh);
			if (UMaterialInstanceDynamic* MID = Comp->CreateDynamicMaterialInstance(0))
			{
				MID->SetVectorParameterValue(TEXT("Color"), Color); // BasicShapeMaterial's colour parameter, as in the game
			}
			PreviewScene->AddComponent(Comp, Transform);
			Components.Add(Comp);
		};

		// Same maths as ANomadsUnit::FitPlaceholderToCapsule. The actor origin is the capsule centre, so lift by HalfHeight.
		AddPart(Cylinder, FTransform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, HalfHeight), FVector(Radius * 2.0f / 100.0f, Radius * 2.0f / 100.0f, HalfHeight * 2.0f / 100.0f)), BodyColor);
		AddPart(Cube, FTransform(FRotator::ZeroRotator, FVector(Radius, 0.0f, HalfHeight * 1.5f), FVector(Radius / 120.0f, Radius / 150.0f, Radius / 150.0f)), BodyColor * 0.4f);
	}

	TUniquePtr<FPreviewScene> PreviewScene;
	TSharedPtr<FEditorViewportClient> Client;
	TArray<TObjectPtr<UStaticMeshComponent>> Components;
	float HalfHeight = 90.0f;
};

// ---------------------------------------------------------------------------
// The window
// ---------------------------------------------------------------------------

TSharedRef<SWidget> UNomadGenToolWidget::RebuildWidget()
{
	if (!Session)
	{
		Session.Reset(NewObject<UNomadGenSession>(this));
		Session->Initialize(nullptr);
		Session->RandomiseName(); // start with a random nomad name; genes start empty
	}
	Session->OnGenesChanged.RemoveAll(this);
	Session->OnGenesChanged.AddUObject(this, &UNomadGenToolWidget::RefreshNomadPanels);
	Session->OnProbabilitiesReloaded.RemoveAll(this);
	Session->OnProbabilitiesReloaded.AddUObject(this, &UNomadGenToolWidget::RefreshProbabilityPanel);

	PreviewViewport = SNew(SNomadPreviewViewport);
	SlotsBox = SNew(SBox);
	PoolBox = SNew(SBox);
	ProbabilityBox = SNew(SBox);
	TraitsBox = SNew(SBox);
	RefreshNomadPanels();
	RefreshProbabilityPanel();
	RefreshTraitsPanel();

	// Tab buttons: the active one is blue. Clicking switches the page shown below.
	auto TabButton = [this](const TCHAR* Text, int32 Index) -> TSharedRef<SWidget>
	{
		return SNew(SButton).Text(FText::FromString(Text))
			.ButtonColorAndOpacity_Lambda([this, Index]() { return FSlateColor(ActiveTab == Index ? FLinearColor(0.3f, 0.5f, 1.0f) : FLinearColor(1.0f, 1.0f, 1.0f)); })
			.OnClicked_Lambda([this, Index]() { ActiveTab = Index; return FReply::Handled(); });
	};

	return SNew(SBorder)
		.Padding(8.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[TabButton(TEXT("Nomad"), 0)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[TabButton(TEXT("Slot Chances"), 1)]
				+ SHorizontalBox::Slot().AutoWidth()[TabButton(TEXT("All Traits"), 2)]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SWidgetSwitcher)
				.WidgetIndex_Lambda([this]() { return ActiveTab; })
				+ SWidgetSwitcher::Slot()[BuildNomadTab()]
				+ SWidgetSwitcher::Slot()[ProbabilityBox.ToSharedRef()]
				+ SWidgetSwitcher::Slot()[TraitsBox.ToSharedRef()]
			]
		];
}

TSharedRef<SWidget> UNomadGenToolWidget::BuildNomadTab()
{
	return
			SNew(SHorizontalBox)

			// Left: preview, name, big buttons
			+ SHorizontalBox::Slot().FillWidth(0.30f).Padding(0, 0, 8, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SNew(SBorder)[PreviewViewport.ToSharedRef()]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)[Label(TEXT("Name"))]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SEditableTextBox)
						.Text_Lambda([this]() { return Session ? FText::FromString(Session->NomadName) : FText::GetEmpty(); })
						.OnTextChanged_Lambda([this](const FText& NewText) { if (Session) { Session->NomadName = NewText.ToString(); } })
						.OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type) { if (Session) { Session->NomadName = NewText.ToString(); } })
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 0, 0)
					[
						SNew(SButton).Text(FText::FromString(TEXT("Random name")))
						.OnClicked_Lambda([this]() { if (Session) { Session->RandomiseName(); } return FReply::Handled(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SButton).HAlign(HAlign_Center).Text(FText::FromString(TEXT("Randomise All")))
						.OnClicked_Lambda([this]()
						{
							if (Session) { Session->RandomiseAll(); ShowMessage(TEXT("Rolled a new nomad with the configured chances."), false); }
							return FReply::Handled();
						})
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 0, 0)
					[
						SNew(SButton).Text(FText::FromString(TEXT("Clear All")))
						.OnClicked_Lambda([this]() { if (Session) { Session->ClearGenes(); } return FReply::Handled(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text_Lambda([this]() { return MessageText; })
					.ColorAndOpacity_Lambda([this]() { return FSlateColor(MessageColor); })
				]
				// Config edits (kind, slot counts) can make the nomad break the rules: say so, don't change it.
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text_Lambda([this]()
					{
						const TArray<FString> Problems = Session ? Session->ValidateNomad() : TArray<FString>();
						return Problems.Num() == 0 ? FText::GetEmpty()
							: FText::FromString(FString::Printf(TEXT("WARNING: nomad breaks the current rules (%d): %s"), Problems.Num(), *Problems[0]));
					})
					.ColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.5f, 0.2f)))
				]
			]

			// Middle: slots
			+ SHorizontalBox::Slot().FillWidth(0.30f).Padding(0, 0, 8, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 4)[Label(TEXT("SLOTS"))]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 4)[Label(TEXT("exclusive"), ExclusiveColor)]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 4)[Label(TEXT("additive"), AdditiveColor)]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 0, 4)[Label(TEXT("[D] = default slot"), DimColor)]
				]
				+ SVerticalBox::Slot().FillHeight(1.0f)[SlotsBox.ToSharedRef()]
			]

			// Right: pool
			+ SHorizontalBox::Slot().FillWidth(0.40f)
			[
				PoolBox.ToSharedRef()
			]
		;
}

void UNomadGenToolWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (Session)
	{
		Session->OnGenesChanged.RemoveAll(this);
		Session->OnProbabilitiesReloaded.RemoveAll(this);
	}
	PreviewViewport.Reset();
	SlotsBox.Reset();
	PoolBox.Reset();
	ProbabilityBox.Reset();
	TraitsBox.Reset();
}

void UNomadGenToolWidget::ShowMessage(const FString& Text, bool bError)
{
	MessageText = FText::FromString(Text);
	MessageColor = bError ? FLinearColor(1.0f, 0.35f, 0.35f) : FLinearColor(0.6f, 1.0f, 0.6f);
}

void UNomadGenToolWidget::RefreshNomadPanels()
{
	if (SlotsBox.IsValid())
	{
		SlotsBox->SetContent(BuildSlotsPanel());
	}
	if (PoolBox.IsValid())
	{
		PoolBox->SetContent(BuildPoolPanel());
	}
}

void UNomadGenToolWidget::RefreshTraitsPanel()
{
	if (TraitsBox.IsValid())
	{
		TraitsBox->SetContent(BuildTraitsPanel());
	}
}

void UNomadGenToolWidget::RefreshProbabilityPanel()
{
	if (ProbabilityBox.IsValid())
	{
		ProbabilityBox->SetContent(BuildProbabilityPanel());
	}
	RefreshTraitsPanel(); // also runs after Reset to saved, which changes both tabs
}

TSharedRef<SWidget> UNomadGenToolWidget::BuildSlotsPanel()
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	if (!Session)
	{
		return SNew(SScrollBox) + SScrollBox::Slot()[List];
	}

	bool bFirst = true;
	ENomadBodyPart LastPart = ENomadBodyPart::Head;
	for (const FNomadGenSlotView& View : Session->GetSlotViews())
	{
		if (bFirst || View.BodyPart != LastPart)
		{
			// Group heading when the group changes (parts come in enum order: Default parts first, then Extra).
			if (bFirst || GetPartGroup(View.BodyPart) != GetPartGroup(LastPart))
			{
				List->AddSlot().AutoHeight().Padding(0, bFirst ? 0 : 12, 0, 2)
				[
					Label(GetPartGroup(View.BodyPart) == ENomadPartGroup::Default ? TEXT("DEFAULT PARTS") : TEXT("EXTRA PARTS"), FLinearColor(0.5f, 0.8f, 1.0f))
				];
			}
			const int32 Total = Session->GetSlotCount(View.BodyPart);
			const int32 Default = Session->GetDefaultCount(View.BodyPart);
			List->AddSlot().AutoHeight().Padding(0, bFirst ? 0 : 8, 0, 2)
			[
				Label(FString::Printf(TEXT("%s  (%d slots, %d default)"), *PartLabel(View.BodyPart), Total, Default), FLinearColor(0.9f, 0.9f, 0.5f))
			];
			bFirst = false;
			LastPart = View.BodyPart;
		}

		const bool bSelected = SelectedSlot == View.SlotIndex && SelectedPart == View.BodyPart;
		const FString Prefix = FString::Printf(TEXT("%d %s  "), View.SlotIndex + 1, View.bDefault ? TEXT("[D]") : TEXT("   "));
		const FString Chance = View.bDefault ? FString() : FString::Printf(TEXT("  (%g%% to fill)"), View.FillChancePercent);

		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth()[Label(Prefix, DimColor)];
		if (View.bFilled)
		{
			const FString Name = Session->GetConfig() ? Session->GetConfig()->GetTraitDisplayName(View.TraitId).ToString() : View.TraitId.ToString();
			Row->AddSlot().AutoWidth()[Label(Name + TEXT(" [") + KindLabel(View.Kind) + TEXT("]"), KindColor(View.Kind))];
		}
		else
		{
			Row->AddSlot().AutoWidth()[Label(TEXT("- empty -"), DimColor)];
		}
		Row->AddSlot().AutoWidth()[Label(Chance, DimColor)];

		const ENomadBodyPart Part = View.BodyPart;
		const int32 SlotNo = View.SlotIndex; // not "Slot": that hides UWidget::Slot
		List->AddSlot().AutoHeight().Padding(0, 1)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(bSelected ? FLinearColor(0.3f, 0.5f, 1.0f) : FLinearColor(1.0f, 1.0f, 1.0f))
			.OnClicked_Lambda([this, Part, SlotNo]()
			{
				SelectedPart = Part;
				SelectedSlot = SlotNo;
				MessageText = FText::GetEmpty();
				RefreshNomadPanels();
				return FReply::Handled();
			})
			[Row]
		];
	}
	return SNew(SScrollBox) + SScrollBox::Slot()[List];
}

TSharedRef<SWidget> UNomadGenToolWidget::BuildPoolPanel()
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	if (!Session || SelectedSlot < 0)
	{
		List->AddSlot().AutoHeight()[Label(TEXT("POOL: click a slot to see every trait it can roll."), DimColor)];
		return SNew(SScrollBox) + SScrollBox::Slot()[List];
	}

	const bool bDefault = SelectedSlot < Session->GetDefaultCount(SelectedPart);
	List->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		Label(FString::Printf(TEXT("POOL: %s slot %d (%s). Click a trait to pick it."), *PartLabel(SelectedPart), SelectedSlot + 1, bDefault ? TEXT("default") : TEXT("extra")), FLinearColor(0.9f, 0.9f, 0.5f))
	];
	List->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		SNew(SButton).Text(FText::FromString(TEXT("Clear this slot")))
		.OnClicked_Lambda([this]() { if (Session) { Session->ClearSlot(SelectedPart, SelectedSlot); } return FReply::Handled(); })
	];

	for (const FNomadGenPoolView& View : Session->GetPoolViews(SelectedPart, SelectedSlot))
	{
		FString Text = FString::Printf(TEXT("%s%s [%s]  weight %g"), View.bSelected ? TEXT("> ") : TEXT(""), *View.DisplayName, *KindLabel(View.Kind), View.Weight);
		if (!View.bAllowed)
		{
			Text += TEXT("   BLOCKED: ") + View.BlockedReason;
		}
		const FName TraitId = View.TraitId;
		const FLinearColor Color = View.bAllowed ? KindColor(View.Kind) : KindColor(View.Kind) * 0.45f;
		List->AddSlot().AutoHeight().Padding(0, 1)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(View.bSelected ? FLinearColor(0.3f, 0.5f, 1.0f) : FLinearColor(1.0f, 1.0f, 1.0f))
			.OnClicked_Lambda([this, TraitId]()
			{
				if (Session)
				{
					FString Reason;
					if (Session->TryPickTrait(SelectedPart, SelectedSlot, TraitId, Reason))
					{
						ShowMessage(FString::Printf(TEXT("Picked %s."), *TraitId.ToString()), false);
					}
					else
					{
						ShowMessage(TEXT("Blocked: ") + Reason, true);
					}
				}
				return FReply::Handled();
			})
			[Label(Text, Color)]
		];
	}
	return SNew(SScrollBox) + SScrollBox::Slot()[List];
}

TSharedRef<SWidget> UNomadGenToolWidget::BuildSaveBar()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					return FText::FromString(Session && Session->HasUnsavedChanges() ? TEXT("* UNSAVED (the game still uses the saved values)") : TEXT("saved"));
				})
				.ColorAndOpacity_Lambda([this]()
				{
					return FSlateColor(Session && Session->HasUnsavedChanges() ? FLinearColor(1.0f, 0.5f, 0.2f) : DimColor);
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
			[
				SNew(SButton).Text(FText::FromString(TEXT("Save to asset")))
				.OnClicked_Lambda([this]()
				{
					if (Session)
					{
						const bool bOk = Session->SaveConfig();
						ShowMessage(bOk ? TEXT("Saved DA_NomadGenetics. The game now uses these values.") : TEXT("Save failed (see Output Log)."), !bOk);
					}
					return FReply::Handled();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(FText::FromString(TEXT("Reset to saved")))
				.OnClicked_Lambda([this]() { if (Session) { Session->ResetToSaved(); ShowMessage(TEXT("Everything reset to the saved values."), false); } return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(STextBlock).AutoWrapText(true)
			.Text_Lambda([this]() { return MessageText; })
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(MessageColor); })
		];
}

// Tab 2: per body part, slot counts, then every slot with its fill chance. Default = locked 100 %.
TSharedRef<SWidget> UNomadGenToolWidget::BuildProbabilityPanel()
{
	// Two columns: Default parts (left), Extra parts (right).
	TSharedRef<SVerticalBox> DefaultList = SNew(SVerticalBox);
	TSharedRef<SVerticalBox> ExtraList = SNew(SVerticalBox);
	DefaultList->AddSlot().AutoHeight().Padding(0, 0, 0, 2)[Label(TEXT("DEFAULT PARTS"), FLinearColor(0.5f, 0.8f, 1.0f))];
	ExtraList->AddSlot().AutoHeight().Padding(0, 0, 0, 2)[Label(TEXT("EXTRA PARTS"), FLinearColor(0.5f, 0.8f, 1.0f))];
	if (!Session)
	{
		return SNew(SScrollBox) + SScrollBox::Slot()[DefaultList];
	}

	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		if (!Session->GetConfig() || !Session->GetConfig()->FindRules(Part))
		{
			continue;
		}
		const int32 Total = Session->GetSlotCount(Part);
		const int32 Default = Session->GetDefaultCount(Part);
		TSharedRef<SVerticalBox> List = GetPartGroup(Part) == ENomadPartGroup::Default ? DefaultList : ExtraList;

		// Counts are applied on commit (the rows below change, so the tab redraws).
		List->AddSlot().AutoHeight().Padding(0, 8, 0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[Label(PartLabel(Part), FLinearColor(0.9f, 0.9f, 0.5f))]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)[Label(TEXT("slots"), DimColor)]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(60.0f)
				[
					SNew(SSpinBox<int32>).MinValue(0).MaxValue(20).MinSliderValue(0).MaxSliderValue(20).Value(Total)
					.OnValueCommitted_Lambda([this, Part](int32 NewValue, ETextCommit::Type)
					{
						if (Session) { Session->SetSlotCounts(Part, NewValue, Session->GetDefaultCount(Part)); RefreshProbabilityPanel(); }
					})
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 6, 0)[Label(TEXT("default"), DimColor)]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(60.0f)
				[
					SNew(SSpinBox<int32>).MinValue(0).MaxValue(20).MinSliderValue(0).MaxSliderValue(20).Value(Default)
					.OnValueCommitted_Lambda([this, Part](int32 NewValue, ETextCommit::Type)
					{
						if (Session) { Session->SetSlotCounts(Part, Session->GetSlotCount(Part), NewValue); RefreshProbabilityPanel(); }
					})
				]
			]
		];

		for (int32 Slot_ = 0; Slot_ < Total; ++Slot_)
		{
			const bool bDefault = Slot_ < Default;
			const int32 ExtraSlot = Slot_ - Default;
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			Row->AddSlot().AutoWidth().Padding(16, 0, 8, 0).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(90.0f)[Label(FString::Printf(TEXT("Slot %d %s"), Slot_ + 1, bDefault ? TEXT("[D]") : TEXT("")), DimColor)]
			];
			if (bDefault)
			{
				Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label(TEXT("100 %  (default: always fills)"), DimColor)];
			}
			else
			{
				Row->AddSlot().AutoWidth()
				[
					SNew(SBox).WidthOverride(80.0f)
					[
						SNew(SSpinBox<float>).MinValue(0.0f).MaxValue(100.0f).MinSliderValue(0.0f).MaxSliderValue(100.0f)
						.Value(Session->GetExtraChancePercent(Part, ExtraSlot))
						.OnValueChanged_Lambda([this, Part, ExtraSlot](float NewValue) { if (Session) { Session->SetExtraSlotChance(Part, ExtraSlot, NewValue); } })
						.OnValueCommitted_Lambda([this, Part, ExtraSlot](float NewValue, ETextCommit::Type)
						{
							if (Session) { Session->SetExtraSlotChance(Part, ExtraSlot, NewValue); RefreshNomadPanels(); }
						})
					]
				];
				Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0, 0, 0)[Label(TEXT("% to fill"), DimColor)];
			}
			List->AddSlot().AutoHeight().Padding(0, 1)[Row];
		}
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[BuildSaveBar()]
		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SScrollBox) + SScrollBox::Slot()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 12, 0)[DefaultList]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ExtraList]
			]
		];
}

// Tab 3: one row per pool entry (trait x body part). Name/kind edit the trait everywhere; weight and slot type edit the entry.
TSharedRef<SWidget> UNomadGenToolWidget::BuildTraitsPanel()
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	if (!Session)
	{
		return SNew(SScrollBox) + SScrollBox::Slot()[List];
	}

	auto FilterButton = [this](const FString& Text, int32& Filter, int32 Value) -> TSharedRef<SWidget>
	{
		int32* FilterPtr = &Filter;
		return SNew(SButton).Text(FText::FromString(Text))
			.ButtonColorAndOpacity_Lambda([FilterPtr, Value]() { return FSlateColor(*FilterPtr == Value ? FLinearColor(0.3f, 0.5f, 1.0f) : FLinearColor(1.0f, 1.0f, 1.0f)); })
			.OnClicked_Lambda([this, FilterPtr, Value]() { *FilterPtr = Value; RefreshTraitsPanel(); return FReply::Handled(); });
	};

	TSharedRef<SHorizontalBox> PartFilters = SNew(SHorizontalBox);
	PartFilters->AddSlot().AutoWidth().Padding(0, 0, 8, 0).VAlign(VAlign_Center)[Label(TEXT("Slot type:"), DimColor)];
	PartFilters->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[FilterButton(TEXT("All"), FilterPart, -1)];
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		PartFilters->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[FilterButton(PartLabel(Part), FilterPart, static_cast<int32>(Part))];
	}
	TSharedRef<SHorizontalBox> KindFilters = SNew(SHorizontalBox);
	KindFilters->AddSlot().AutoWidth().Padding(0, 0, 8, 0).VAlign(VAlign_Center)[Label(TEXT("Trait type:"), DimColor)];
	KindFilters->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[FilterButton(TEXT("All"), FilterKind, -1)];
	KindFilters->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[FilterButton(TEXT("Exclusive"), FilterKind, static_cast<int32>(ENomadTraitKind::Exclusive))];
	KindFilters->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[FilterButton(TEXT("Additive"), FilterKind, static_cast<int32>(ENomadTraitKind::Additive))];

	// Column header
	List->AddSlot().AutoHeight().Padding(0, 4, 0, 2)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(200.0f)[Label(TEXT("Name (all uses)"), DimColor)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(130.0f)[Label(TEXT("Slot type (move)"), DimColor)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(110.0f)[Label(TEXT("Trait type (click)"), DimColor)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(90.0f)[Label(TEXT("Weight"), DimColor)]]
		+ SHorizontalBox::Slot().AutoWidth()[Label(TEXT("Id"), DimColor)]
	];

	for (const FNomadGenTraitRow& Row : Session->GetTraitRows(FilterPart, FilterKind))
	{
		const FName TraitId = Row.TraitId;
		const ENomadBodyPart Part = Row.BodyPart;
		const ENomadTraitKind Kind = Row.Kind;

		List->AddSlot().AutoHeight().Padding(0, 1)
		[
			SNew(SHorizontalBox)
			// Name
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(200.0f)
				[
					SNew(SEditableTextBox).Text(FText::FromString(Row.DisplayName))
					.OnTextCommitted_Lambda([this, TraitId](const FText& NewText, ETextCommit::Type)
					{
						if (Session) { Session->SetTraitDisplayName(TraitId, NewText.ToString()); RefreshTraitsPanel(); }
					})
				]
			]
			// Slot type: dropdown of body parts; picking one moves this entry to that pool
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(130.0f)
				[
					SNew(SComboButton)
					.ButtonContent()[Label(PartLabel(Part))]
					.OnGetMenuContent_Lambda([this, TraitId, Part]() -> TSharedRef<SWidget>
					{
						FMenuBuilder Menu(true, nullptr);
						for (const ENomadBodyPart Target : TEnumRange<ENomadBodyPart>())
						{
							Menu.AddMenuEntry(FText::FromString(PartLabel(Target)), FText::GetEmpty(), FSlateIcon(),
								FUIAction(FExecuteAction::CreateLambda([this, TraitId, Part, Target]()
								{
									if (!Session) { return; }
									FString Reason;
									if (Session->MovePoolEntry(Part, TraitId, Target, Reason))
									{
										if (Part != Target) { ShowMessage(FString::Printf(TEXT("Moved %s to %s."), *TraitId.ToString(), *PartLabel(Target)), false); }
									}
									else
									{
										ShowMessage(TEXT("Not moved: ") + Reason, true);
									}
									RefreshTraitsPanel();
								})));
						}
						return Menu.MakeWidget();
					})
				]
			]
			// Kind: click toggles exclusive/additive
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(110.0f)
				[
					SNew(SButton).Text(FText::FromString(KindLabel(Kind)))
					.ButtonColorAndOpacity(KindColor(Kind))
					.OnClicked_Lambda([this, TraitId, Kind]()
					{
						if (Session)
						{
							Session->SetTraitKind(TraitId, Kind == ENomadTraitKind::Exclusive ? ENomadTraitKind::Additive : ENomadTraitKind::Exclusive);
							RefreshTraitsPanel();
						}
						return FReply::Handled();
					})
				]
			]
			// Weight (this pool only)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(90.0f)
				[
					SNew(SSpinBox<float>).MinValue(0.0f).MaxValue(1000.0f).MinSliderValue(0.0f).MaxSliderValue(10.0f).Value(Row.Weight)
					.OnValueChanged_Lambda([this, Part, TraitId](float NewValue) { if (Session) { Session->SetPoolWeight(Part, TraitId, NewValue); } })
					.OnValueCommitted_Lambda([this, Part, TraitId](float NewValue, ETextCommit::Type) { if (Session) { Session->SetPoolWeight(Part, TraitId, NewValue); } })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TraitId.ToString(), DimColor)]
		];
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[BuildSaveBar()]
		+ SVerticalBox::Slot().AutoHeight()[PartFilters]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[KindFilters]
		+ SVerticalBox::Slot().FillHeight(1.0f)[SNew(SScrollBox) + SScrollBox::Slot()[List]];
}

#endif // WITH_EDITOR
