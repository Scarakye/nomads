#include "NomadGenToolWidget.h"

#include "NomadGenSession.h"
#include "NomadGeneticsConfig.h"
#include "NomadsUnit.h"
#include "Appearance/NomadBipedLookup.h"
#include "Appearance/NomadBipedRig.h"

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
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"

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
// 3D preview: the assembled biped (same FNomadBipedRig the map units use), standing, at the capsule's size
// ---------------------------------------------------------------------------

// Tuning values for the preview. Console variables, so they can be changed live (type in the Editor console) without a rebuild.
static TAutoConsoleVariable<float> CVarPreviewOrbitSpeed(TEXT("Nomads.Preview.OrbitSpeed"), 0.3f,
	TEXT("Gen Tool preview: degrees the camera orbits per pixel of left/right-drag."));
static TAutoConsoleVariable<float> CVarPreviewPanSpeed(TEXT("Nomads.Preview.PanSpeed"), 0.002f,
	TEXT("Gen Tool preview: middle-drag pan, as a fraction of the camera distance per pixel."));
static TAutoConsoleVariable<float> CVarPreviewExposure(TEXT("Nomads.Preview.ExposureEV100"), 1.0f,
	TEXT("Gen Tool preview: fixed exposure (EV100). Higher = darker. Live."));
static TAutoConsoleVariable<float> CVarPreviewKeyLight(TEXT("Nomads.Preview.KeyLight"), 3.14f,
	TEXT("Gen Tool preview: brightness of the single directional key light (engine preview default 3.14)."));
static TAutoConsoleVariable<float> CVarPreviewSkyLight(TEXT("Nomads.Preview.SkyLight"), 1.0f,
	TEXT("Gen Tool preview: brightness of the soft ambient sky light that fills the shadow side."));

/**
 * Viewport client for the Gen Tool preview. Differs from the stock editor client in three ways:
 * 1. Ticks its own preview world every frame (Epic's mesh/material/animation previews all do this; the stock client does not).
 * 2. Fixed exposure instead of auto-exposure (auto-exposure brightened the mostly empty frame until the model blew out).
 * 3. Its own bounded orbit camera instead of the free-fly editor camera, so the model can never be lost.
 */
class FNomadPreviewClient : public FEditorViewportClient
{
public:
	FNomadPreviewClient(FPreviewScene* InScene, const TSharedRef<SEditorViewport>& InWidget, float InHalfHeight)
		: FEditorViewportClient(nullptr, InScene, InWidget)
		, HalfHeight(InHalfHeight)
	{
		ResetCamera();
	}

	/** Back to the default framed view (called by the Reset camera button and the F key). */
	void ResetCamera()
	{
		Target = DefaultTarget();
		Yaw = 135.0f;
		Pitch = -14.0f;
		Distance = HalfHeight * 5.0f;
		ApplyCamera();
	}

	virtual void Tick(float DeltaSeconds) override
	{
		FEditorViewportClient::Tick(DeltaSeconds);
		if (PreviewScene)
		{
			PreviewScene->GetWorld()->Tick(LEVELTICK_All, DeltaSeconds);
		}
		ExposureSettings.bFixed = true;
		ExposureSettings.FixedEV100 = CVarPreviewExposure.GetValueOnGameThread();
		ApplyCamera(); // after the base tick, so nothing else can move the camera
	}

	virtual bool InputKey(const FInputKeyEventArgs& Args) override
	{
		const FKey& Key = Args.Key;
		const bool bDown = Args.Event == IE_Pressed || Args.Event == IE_Repeat;

		// Mouse buttons: only used as "drag held" flags (read in InputAxis). Swallowed so the fly camera never starts.
		if (Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton || Key == EKeys::MiddleMouseButton)
		{
			return true;
		}
		if (Key == EKeys::MouseScrollUp || Key == EKeys::MouseScrollDown)
		{
			Zoom(Key == EKeys::MouseScrollUp ? 0.9f : 1.1f);
			return true;
		}
		if (Key == EKeys::W || Key == EKeys::S || Key == EKeys::A || Key == EKeys::D || Key == EKeys::Q || Key == EKeys::E || Key == EKeys::F)
		{
			if (bDown)
			{
				if (Key == EKeys::W) { Zoom(0.9f); }
				if (Key == EKeys::S) { Zoom(1.1f); }
				if (Key == EKeys::A) { Orbit(-10.0f, 0.0f); }
				if (Key == EKeys::D) { Orbit(10.0f, 0.0f); }
				if (Key == EKeys::Q) { Orbit(0.0f, -10.0f); }
				if (Key == EKeys::E) { Orbit(0.0f, 10.0f); }
				if (Key == EKeys::F) { ResetCamera(); }
			}
			return true;
		}
		return FEditorViewportClient::InputKey(Args);
	}

	virtual bool InputAxis(const FInputKeyEventArgs& Args) override
	{
		if (Args.Key != EKeys::MouseX && Args.Key != EKeys::MouseY)
		{
			return FEditorViewportClient::InputAxis(Args);
		}
		const float Delta = Args.AmountDepressed; // pixels; Y is positive when the mouse moves up
		const bool bX = Args.Key == EKeys::MouseX;
		if (Viewport && Viewport->KeyState(EKeys::MiddleMouseButton))
		{
			// Pan: drag the model around the screen. Target stays within 1.5 x half-height of the model's centre.
			const FRotator Rot(Pitch, Yaw, 0.0f);
			const FVector Move = (bX ? FRotationMatrix(Rot).GetUnitAxis(EAxis::Y) : FRotationMatrix(Rot).GetUnitAxis(EAxis::Z))
				* Delta * Distance * CVarPreviewPanSpeed.GetValueOnGameThread();
			Target = DefaultTarget() + (Target - Move - DefaultTarget()).GetClampedToMaxSize(HalfHeight * 1.5f);
		}
		else if (Viewport && (Viewport->KeyState(EKeys::LeftMouseButton) || Viewport->KeyState(EKeys::RightMouseButton)))
		{
			const float Deg = Delta * CVarPreviewOrbitSpeed.GetValueOnGameThread();
			Orbit(bX ? Deg : 0.0f, bX ? 0.0f : Deg);
		}
		return true; // mouse movement never reaches the stock (free-fly) camera
	}

private:
	FVector DefaultTarget() const { return FVector(0.0f, 0.0f, HalfHeight); }

	void Orbit(float DeltaYaw, float DeltaPitch)
	{
		Yaw = FRotator::NormalizeAxis(Yaw + DeltaYaw);
		Pitch = FMath::Clamp(Pitch + DeltaPitch, -80.0f, 60.0f);
		ApplyCamera();
	}

	void Zoom(float Factor)
	{
		Distance = FMath::Clamp(Distance * Factor, HalfHeight * 1.0f, HalfHeight * 10.0f);
		ApplyCamera();
	}

	/** Camera sits Distance away from Target, looking at it. Every input only changes Yaw/Pitch/Distance/Target, all clamped. */
	void ApplyCamera()
	{
		const FRotator Rot(Pitch, Yaw, 0.0f);
		SetViewLocation(Target - Rot.Vector() * Distance);
		SetViewRotation(Rot);
	}

	float HalfHeight;
	FVector Target = FVector::ZeroVector;
	float Yaw = 135.0f;
	float Pitch = -14.0f;
	float Distance = 450.0f;
};

class SNomadPreviewViewport : public SEditorViewport
{
public:
	SLATE_BEGIN_ARGS(SNomadPreviewViewport) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		PreviewScene = MakeUnique<FPreviewScene>(FPreviewScene::ConstructionValues());

		// Lighting: the default scene has a strong key light and a sky light with NO cubemap (= no ambient fill), which gave
		// the harsh bright/dark split. Give the sky a real cubemap (soft fill from all sides) and dim the key light.
		PreviewScene->SetLightBrightness(CVarPreviewKeyLight.GetValueOnGameThread());
		PreviewScene->SetLightDirection(FRotator(-45.0f, 135.0f, 0.0f));
		if (UTextureCube* Sky = LoadObject<UTextureCube>(nullptr, TEXT("/Engine/EditorMaterials/AssetViewer/EpicQuadPanorama_CC+EV1.EpicQuadPanorama_CC+EV1")))
		{
			PreviewScene->SetSkyCubemap(Sky);
		}
		PreviewScene->SetSkyBrightness(CVarPreviewSkyLight.GetValueOnGameThread());
		PreviewScene->UpdateCaptureContents();

		BuildRig();
		SEditorViewport::Construct(SEditorViewport::FArguments());
	}

	virtual ~SNomadPreviewViewport() override
	{
		if (Client.IsValid())
		{
			Client->Viewport = nullptr;
		}
	}

	/** Shows these genes. Returns "Part / Trait" for every gene whose mesh is missing in the lookup. */
	TArray<FString> ShowGenes(const TArray<FNomadGene>& Genes, const FNomadMorphAppearance& Morph)
	{
		TArray<FString> Missing;
		Rig.Apply(Genes, Missing, Morph);
		return Missing;
	}

	bool HasLookup() const { return bHasLookup; }
	const FString& GetMorphStatus() const { return Rig.GetMorphStatus(); }

	void ResetCamera()
	{
		if (Client.IsValid())
		{
			Client->ResetCamera();
		}
	}

protected:
	virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override
	{
		Client = MakeShared<FNomadPreviewClient>(PreviewScene.Get(), SharedThis(this), HalfHeight);
		Client->SetViewMode(VMI_Lit);
		Client->SetRealtime(true);
		Client->ExposureSettings.bFixed = true;
		Client->ExposureSettings.FixedEV100 = CVarPreviewExposure.GetValueOnGameThread();

		// The tiny preview needs no Lumen GI/reflections or AO: the sky light's cubemap gives the soft fill.
		FEngineShowFlags& Flags = Client->EngineShowFlags;
		Flags.SetLumenGlobalIllumination(false);
		Flags.SetLumenReflections(false);
		Flags.SetAmbientOcclusion(false);
		Flags.SetDynamicShadows(false);
		Client->bSetListenerPosition = false;
		return Client.ToSharedRef();
	}

private:
	void BuildRig()
	{
		// Same height as the real nomad: read it from BP_NomadsUnit's capsule (fallback: typical value). Used for the camera.
		HalfHeight = 90.0f;
		if (const UClass* UnitClass = LoadClass<ANomadsUnit>(nullptr, TEXT("/Game/Nomads/Blueprints/BP_NomadsUnit.BP_NomadsUnit_C")))
		{
			if (const ANomadsUnit* Unit = UnitClass->GetDefaultObject<ANomadsUnit>())
			{
				HalfHeight = Unit->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
			}
		}

		const UNomadBipedLookup* Lookup = LoadObject<UNomadBipedLookup>(nullptr, NomadBiped::LookupPath);
		bHasLookup = Lookup != nullptr;
		// The preview's origin is the feet (the lookup's MeshOffset/MeshYaw are applied by the rig, as on the map).
		Rig.Build(GetTransientPackage(), Lookup, FTransform::Identity, [this](USkeletalMeshComponent* Comp, const FTransform& Transform)
		{
			PreviewScene->AddComponent(Comp, Transform);
		});
	}

	TUniquePtr<FPreviewScene> PreviewScene;
	TSharedPtr<FNomadPreviewClient> Client;
	FNomadBipedRig Rig;
	float HalfHeight = 90.0f;
	bool bHasLookup = false;
};

// ---------------------------------------------------------------------------
// The window
// ---------------------------------------------------------------------------

TSharedRef<SWidget> UNomadGenToolWidget::RebuildWidget()
{
	if (!Session)
	{
		Session.Reset(NewObject<UNomadGenSession>(this));
		// The biped proof data (Cat/Dog/Rabbit on seven parts). If it does not exist yet, falls back to DA_NomadGenetics.
		Session->Initialize(LoadObject<UNomadGeneticsConfig>(nullptr, NomadBiped::ProofConfigPath));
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
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						Label(TEXT("Drag: orbit | Middle-drag: pan | Wheel, W/S: zoom | A/D, Q/E: turn | F: reset"), DimColor)
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton).Text(FText::FromString(TEXT("Reset camera")))
						.OnClicked_Lambda([this]() { if (PreviewViewport.IsValid()) { PreviewViewport->ResetCamera(); } return FReply::Handled(); })
					]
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
							// (No success message here: the preview refresh may have just named missing meshes in that line.)
							if (Session) { Session->RandomiseAll(); }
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
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[
					BuildMorphPanel()
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
				[
					SNew(SComboButton)
					.IsEnabled_Lambda([this]() { return Session && !Session->GetHeadSetOptions().IsEmpty(); })
					.ButtonContent()
					[
						SNew(STextBlock).Text_Lambda([this]()
						{
							return FText::FromString(FString(TEXT("Ears / horns: ")) +
								(Session ? Session->GetHeadSetStatus() : FString()));
						})
					]
					.OnGetMenuContent_Lambda([this]() -> TSharedRef<SWidget>
					{
						FMenuBuilder Menu(true, nullptr);
						if (Session)
						{
							for (const FName Id : Session->GetHeadSetOptions())
							{
								const FText Name = FText::FromString(Id.IsNone() ? FString(TEXT("Legacy")) : Id.ToString());
								Menu.AddMenuEntry(Name, FText::GetEmpty(), FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([this, Id]()
								{
									if (Session)
									{
										Session->SetHeadSet(Id);
									}
								})));
							}
						}
						return Menu.MakeWidget();
					})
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
	// Preview first: it follows every change of the genes (randomise, manual pick, clear). Missing meshes are named by part + trait.
	if (PreviewViewport.IsValid() && Session)
	{
		const TArray<FString> Missing = PreviewViewport->ShowGenes(Session->Genes, Session->Morph);
		if (!PreviewViewport->HasLookup())
		{
			ShowMessage(TEXT("No DA_NomadBipedLookup found (/Game/Nomads/Data): the preview stays empty."), true);
		}
		else if (Missing.Num() > 0)
		{
			ShowMessage(FString::Printf(TEXT("No mesh for: %s"), *FString::Join(Missing, TEXT(", "))), true);
		}
	}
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

TSharedRef<SWidget> UNomadGenToolWidget::BuildMorphPanel()
{
	const auto MakeSelector = [this](bool bPalette)
	{
		return SNew(SComboButton)
			.ButtonContent()
			[
				SNew(STextBlock).Text_Lambda([this, bPalette]()
				{
					const FName Id = Session ? (bPalette ? Session->Morph.PaletteId : Session->Morph.MarkingId) : NAME_None;
					return FText::FromString(Session ? Session->GetMorphLabel(bPalette, Id) : FString());
				})
			]
			.OnGetMenuContent_Lambda([this, bPalette]() -> TSharedRef<SWidget>
			{
				FMenuBuilder Menu(true, nullptr);
				if (Session)
				{
					for (const FName Id : Session->GetMorphOptions(bPalette))
					{
						const FText Name = FText::FromString(Session->GetMorphLabel(bPalette, Id));
						Menu.AddMenuEntry(Name, FText::GetEmpty(), FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([this, bPalette, Id]()
						{
							if (Session)
							{
								Session->SetPreviewMorph(bPalette ? Id : Session->Morph.PaletteId,
									bPalette ? Session->Morph.MarkingId : Id);
							}
						})));
					}
				}
				return Menu.MakeWidget();
			});
	};

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Label(TEXT("MORPH"))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[MakeSelector(true)]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(4, 0, 0, 0)[MakeSelector(false)]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
			{
				return FText::FromString(PreviewViewport.IsValid() ? PreviewViewport->GetMorphStatus() : FString());
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			SNew(SButton).Text(FText::FromString(TEXT("Use as morph default")))
			.OnClicked_Lambda([this]()
			{
				if (Session)
				{
					Session->SetDefaultMorph(Session->Morph.PaletteId, Session->Morph.MarkingId);
				}
				return FReply::Handled();
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SComboButton)
			.ButtonContent()[Label(TEXT("Morph roll weights"))]
			.OnGetMenuContent_Lambda([this]() -> TSharedRef<SWidget>
			{
				TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
				if (Session)
				{
					for (const bool bPalette : { true, false })
					{
						Rows->AddSlot().AutoHeight()[Label(bPalette ? TEXT("Palette") : TEXT("Marking"))];
						for (const FName Id : Session->GetMorphOptions(bPalette))
						{
							Rows->AddSlot().AutoHeight().Padding(2)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(1.0f)[Label(Session->GetMorphLabel(bPalette, Id))]
								+ SHorizontalBox::Slot().AutoWidth()
								[
									SNew(SBox).WidthOverride(75.0f)
									[
										SNew(SSpinBox<float>).MinValue(0.0f)
										.Value_Lambda([this, bPalette, Id]() { return Session ? Session->GetMorphWeight(bPalette, Id) : 0.0f; })
										.OnValueChanged_Lambda([this, bPalette, Id](float Value)
										{
											if (Session)
											{
												Session->SetMorphWeight(bPalette, Id, Value);
											}
										})
									]
								]
							];
						}
					}
				}
				return SNew(SBox).WidthOverride(250.0f)[Rows];
			})
		];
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
