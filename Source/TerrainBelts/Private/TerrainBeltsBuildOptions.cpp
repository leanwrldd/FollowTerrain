#include "TerrainBeltsBuildOptions.h"

#include "Brushes/SlateColorBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogTerrainBeltsOptions, Log, All);

namespace TerrainBelts::BuildOptions
{
	namespace
	{
		struct FOptionInfo
		{
			FText Name;
			FText Description;
		};

		// One entry per EOption, in the same order. This is the list the panel shows.
		const FOptionInfo& GetInfo(EOption Option)
		{
			static const FOptionInfo Infos[] = {
				{
					INVTEXT("Follow Terrain"),
					INVTEXT("Belts, pipes, hypertubes and railway tracks drape over the ground in the Default, Straight and Curve build modes."),
				},
				{
					INVTEXT("Avoid Collisions"),
					INVTEXT("Like Follow Terrain, but belts, pipes and hypertubes also rise over buildings: foundations, machines, other belts and pipes. What a belt or pipe connects to is left alone. Railway tracks just follow the terrain."),
				},
				{
					INVTEXT("Attachments"),
					INVTEXT("Where a belt, lift, pipe or hypertube passes through a foundation or wall, the matching hole goes in with it: a floor hole for lifts and vertical pipes, a wall hole for belts and pipes. The holes are paid for with the rest."),
				},
			};
			static_assert(UE_ARRAY_COUNT(Infos) == static_cast<int32>(EOption::Num), "Every build option needs a name and description");
			return Infos[static_cast<int32>(Option)];
		}

		bool Enabled[static_cast<int32>(EOption::Num)] = {};

		constexpr int32 NumOptions = static_cast<int32>(EOption::Num);
		// Above the game's HUD widgets.
		constexpr int32 PanelZOrder = 100;

		const FLinearColor Accent = FLinearColor::FromSRGBColor(FColor(250, 149, 73));
		const FLinearColor PanelColor(0.012f, 0.013f, 0.016f, 0.94f);
		const FLinearColor RowSelectedColor(1.f, 1.f, 1.f, 0.07f);
		const FLinearColor TextColor(0.92f, 0.92f, 0.92f);
		const FLinearColor MutedTextColor(0.55f, 0.56f, 0.58f);
		const FLinearColor OffPillColor(0.16f, 0.17f, 0.19f);

		const FSlateBrush* WhiteBrush()
		{
			static const FSlateColorBrush Brush(FLinearColor::White);
			return &Brush;
		}

		const FButtonStyle& RowButtonStyle()
		{
			static const FSlateColorBrush Normal(FLinearColor::Transparent);
			static const FSlateColorBrush Hovered(FLinearColor(1.f, 1.f, 1.f, 0.05f));
			static const FSlateColorBrush Pressed(FLinearColor(1.f, 1.f, 1.f, 0.10f));
			static const FButtonStyle Style = FButtonStyle()
				.SetNormal(Normal)
				.SetHovered(Hovered)
				.SetPressed(Pressed)
				.SetDisabled(Normal)
				.SetNormalPadding(FMargin(0.f))
				.SetPressedPadding(FMargin(0.f));
			return Style;
		}

		class SBuildOptionsPanel : public SCompoundWidget
		{
		public:
			SLATE_BEGIN_ARGS(SBuildOptionsPanel) {}
				SLATE_ARGUMENT(TArray<FKey>, CloseKeys)
			SLATE_END_ARGS()

			void Construct(const FArguments& InArgs)
			{
				CloseKeys = InArgs._CloseKeys;

				TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
				for (int32 Index = 0; Index < NumOptions; ++Index)
				{
					Rows->AddSlot().AutoHeight()[MakeRow(Index)];
				}

				// The full-screen transparent border catches clicks outside the panel, which close it.
				ChildSlot
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush())
					.BorderBackgroundColor(FLinearColor::Transparent)
					.Padding(0.f)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(SBox)
						.WidthOverride(440.f)
						[
							SNew(SBorder)
							.BorderImage(WhiteBrush())
							.BorderBackgroundColor(PanelColor)
							.Padding(0.f)
							// Clicks on the panel itself, outside a row, don't count as clicking away.
							.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SBorder)
									.BorderImage(WhiteBrush())
									.BorderBackgroundColor(Accent)
									.Padding(FMargin(16.f, 9.f))
									[
										SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
										[
											SNew(STextBlock)
											.Text(INVTEXT("BUILD OPTIONS"))
											.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
											.ColorAndOpacity(FLinearColor(0.05f, 0.05f, 0.05f))
										]
										+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
										[
											SNew(STextBlock)
											.Text(INVTEXT("Esc to close"))
											.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
											.ColorAndOpacity(FLinearColor(0.05f, 0.05f, 0.05f, 0.75f))
										]
									]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f))
								[
									Rows
								]
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SBorder)
									.BorderImage(WhiteBrush())
									.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.03f))
									.Padding(FMargin(16.f, 7.f))
									[
										SNew(STextBlock)
										.Text(INVTEXT("Click an option, or press its number, to switch it on or off."))
										.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
										.ColorAndOpacity(MutedTextColor)
									]
								]
							]
						]
					]
				];
			}

			virtual bool SupportsKeyboardFocus() const override { return true; }

			virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& KeyEvent) override
			{
				const FKey Key = KeyEvent.GetKey();
				if (KeyEvent.IsRepeat())
				{
					return FReply::Handled();
				}
				if (Key == EKeys::Escape || CloseKeys.Contains(Key))
				{
					ClosePanel();
				}
				else if (Key == EKeys::Up || Key == EKeys::W)
				{
					Selected = (Selected + NumOptions - 1) % NumOptions;
				}
				else if (Key == EKeys::Down || Key == EKeys::S)
				{
					Selected = (Selected + 1) % NumOptions;
				}
				else if (Key == EKeys::Enter || Key == EKeys::SpaceBar)
				{
					Toggle(Selected);
				}
				else
				{
					static const FKey NumberKeys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
					for (int32 Index = 0; Index < NumOptions && Index < UE_ARRAY_COUNT(NumberKeys); ++Index)
					{
						if (Key == NumberKeys[Index])
						{
							Selected = Index;
							Toggle(Index);
						}
					}
				}
				// Swallow everything else, so no key falls through to the game while the panel is up.
				return FReply::Handled();
			}

			// Only clicks that no row handled get here: those landed outside the panel.
			virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
			{
				ClosePanel();
				return FReply::Handled();
			}

		private:
			TSharedRef<SWidget> MakeRow(int32 Index)
			{
				const EOption Option = static_cast<EOption>(Index);
				const FOptionInfo& Info = GetInfo(Option);
				return SNew(SButton)
					.ButtonStyle(&RowButtonStyle())
					.ContentPadding(0.f)
					.IsFocusable(false)
					.OnClicked_Lambda([this, Index]
					{
						Selected = Index;
						Toggle(Index);
						return FReply::Handled();
					})
					[
						SNew(SBorder)
						.BorderImage(WhiteBrush())
						.BorderBackgroundColor_Lambda([this, Index] { return Selected == Index ? RowSelectedColor : FLinearColor::Transparent; })
						.Padding(FMargin(16.f, 10.f))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(FMargin(0.f, 1.f, 12.f, 0.f))
							[
								SNew(SBox)
								.WidthOverride(22.f)
								.HeightOverride(22.f)
								[
									SNew(SBorder)
									.BorderImage(WhiteBrush())
									.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.08f))
									.HAlign(HAlign_Center)
									.VAlign(VAlign_Center)
									.Padding(0.f)
									[
										SNew(STextBlock)
										.Text(FText::AsNumber(Index + 1))
										.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
										.ColorAndOpacity(MutedTextColor)
									]
								]
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(STextBlock)
									.Text(Info.Name)
									.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
									.ColorAndOpacity(TextColor)
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 2.f, 0.f, 0.f))
								[
									SNew(STextBlock)
									.Text(Info.Description)
									.AutoWrapText(true)
									.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
									.ColorAndOpacity(MutedTextColor)
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(12.f, 0.f, 0.f, 0.f))
							[
								SNew(SBox)
								.WidthOverride(46.f)
								[
									SNew(SBorder)
									.BorderImage(WhiteBrush())
									.BorderBackgroundColor_Lambda([Option] { return BuildOptions::IsEnabled(Option) ? Accent : OffPillColor; })
									.HAlign(HAlign_Center)
									.Padding(FMargin(0.f, 3.f))
									[
										SNew(STextBlock)
										.Text_Lambda([Option] { return BuildOptions::IsEnabled(Option) ? INVTEXT("ON") : INVTEXT("OFF"); })
										.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
										.ColorAndOpacity_Lambda([Option] { return FSlateColor(BuildOptions::IsEnabled(Option) ? FLinearColor(0.05f, 0.05f, 0.05f) : MutedTextColor); })
									]
								]
							]
						]
					];
			}

			static void Toggle(int32 Index)
			{
				const EOption Option = static_cast<EOption>(Index);
				BuildOptions::SetEnabled(Option, !BuildOptions::IsEnabled(Option));
			}

			TArray<FKey> CloseKeys;
			int32 Selected = 0;
		};

		TSharedPtr<SBuildOptionsPanel> Panel;
		TWeakObjectPtr<APlayerController> PanelOwner;
		TWeakObjectPtr<UGameViewportClient> PanelViewport;
	}

	bool IsEnabled(EOption Option)
	{
		return Option < EOption::Num && Enabled[static_cast<int32>(Option)];
	}

	void SetEnabled(EOption Option, bool bEnabled)
	{
		if (Option >= EOption::Num || Enabled[static_cast<int32>(Option)] == bEnabled)
		{
			return;
		}
		Enabled[static_cast<int32>(Option)] = bEnabled;
		UE_LOG(LogTerrainBeltsOptions, Display, TEXT("%s %s"), *GetInfo(Option).Name.ToString(), bEnabled ? TEXT("enabled") : TEXT("disabled"));
	}

	bool IsPanelOpen()
	{
		return Panel.IsValid();
	}

	void ClosePanel()
	{
		if (!Panel.IsValid())
		{
			return;
		}
		// Keep the widget alive until this returns: we may be inside one of its own event handlers.
		const TSharedRef<SBuildOptionsPanel> Closing = Panel.ToSharedRef();
		Panel.Reset();
		if (UGameViewportClient* Viewport = PanelViewport.Get())
		{
			Viewport->RemoveViewportWidgetContent(Closing);
		}
		if (APlayerController* PlayerController = PanelOwner.Get())
		{
			PlayerController->SetInputMode(FInputModeGameOnly());
			PlayerController->SetShowMouseCursor(false);
			PlayerController->FlushPressedKeys();
		}
		PanelOwner.Reset();
		PanelViewport.Reset();
	}

	void TogglePanel(APlayerController* PlayerController, const UInputAction* OpenAction)
	{
		if (Panel.IsValid())
		{
			ClosePanel();
			return;
		}
		UWorld* World = PlayerController != nullptr ? PlayerController->GetWorld() : nullptr;
		UGameViewportClient* Viewport = World != nullptr ? World->GetGameViewport() : nullptr;
		if (Viewport == nullptr)
		{
			return;
		}

		TArray<FKey> CloseKeys;
		if (const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer(); LocalPlayer != nullptr && OpenAction != nullptr)
		{
			if (const UEnhancedInputLocalPlayerSubsystem* Input = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				CloseKeys = Input->QueryKeysMappedToAction(OpenAction);
			}
		}

		Panel = SNew(SBuildOptionsPanel).CloseKeys(CloseKeys);
		PanelOwner = PlayerController;
		PanelViewport = Viewport;
		Viewport->AddViewportWidgetContent(Panel.ToSharedRef(), PanelZOrder);

		// UI only, so clicks on the panel don't also place the hologram.
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(Panel);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		PlayerController->FlushPressedKeys();
		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);

		FVector2D ViewportSize;
		Viewport->GetViewportSize(ViewportSize);
		PlayerController->SetMouseLocation(FMath::RoundToInt(ViewportSize.X * 0.5), FMath::RoundToInt(ViewportSize.Y * 0.5));
	}

	void TickPanel(APlayerController* PlayerController, bool bCanShow)
	{
		if (!Panel.IsValid())
		{
			return;
		}
		if (!PanelViewport.IsValid() || !PanelOwner.IsValid())
		{
			// The world went away with the viewport; nothing left to restore.
			Panel.Reset();
			PanelOwner.Reset();
			PanelViewport.Reset();
			return;
		}
		if (PanelOwner.Get() == PlayerController && !bCanShow)
		{
			ClosePanel();
		}
	}

	FText HintLabel()
	{
		TArray<FText> On;
		for (int32 Index = 0; Index < NumOptions; ++Index)
		{
			if (IsEnabled(static_cast<EOption>(Index)))
			{
				On.Add(GetInfo(static_cast<EOption>(Index)).Name);
			}
		}
		if (On.IsEmpty())
		{
			return INVTEXT("Build Options");
		}
		return FText::Format(INVTEXT("Build Options: {0}"), FText::Join(INVTEXT(", "), On));
	}
}
